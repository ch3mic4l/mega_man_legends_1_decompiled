"""Reusable orchestration helpers: synthetic files/repos, no live queue calls."""
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(os.environ.get('SLCMD_ROOT', Path(__file__).resolve().parents[1]))
TOOLS = ROOT / 'tools/orch'


def run(name, *args, **kwargs):
    command = ['bash'] if name.endswith('.sh') else [sys.executable]
    return subprocess.run(command + [str(TOOLS / name), *map(str, args)], capture_output=True, text=True, **kwargs)


@pytest.mark.parametrize('name', ['mkbrief.py', 'lanerebuild.py', 'fixround.sh', 'fixround-sol.sh'])
def test_help_without_side_effects(name, tmp_path):
    result = run(name, '--help', cwd=tmp_path, env={**os.environ, 'MML_REPO': str(tmp_path / 'absent')})
    assert result.returncode == 0, result.stderr
    assert 'usage:' in result.stdout.lower()
    assert list(tmp_path.iterdir()) == []


def test_mkbrief_writes_pair_and_protects_existing(tmp_path):
    team = tmp_path / 'team'
    obligations = tmp_path / 'obligations.md'
    obligations.write_text('Required evidence table.')
    spec = tmp_path / 'spec.py'
    spec.write_text("brief('demo', None, 'Test title', 'Do work.', 'pytest', 'Inspect work.', False)\n")
    result = run('mkbrief.py', spec, '--team-dir', team, '--obligations', obligations)
    assert result.returncode == 0, result.stderr
    task = team / 'm7-demo-r1-task.md'
    review = team / 'm7-demo-r1-review-task.md'
    text = task.read_text()
    assert 'Do work.' in text and 'Required evidence table.' in text
    assert 'Codex GPT-6.1 Sol medium' in text
    assert str(team / 'm7-demo-r1-report.md') in text
    assert str(task) in review.read_text()
    assert 'Claude Opus' in review.read_text()
    before = {p.name: p.read_bytes() for p in team.iterdir()}
    assert run('mkbrief.py', spec, '--team-dir', team, '--obligations', obligations).returncode != 0
    assert before == {p.name: p.read_bytes() for p in team.iterdir()}
    spec.write_text("brief('../escape', None, 'x', 'x', 'x', 'x', False)\n")
    assert run('mkbrief.py', spec, '--team-dir', team, '--obligations', obligations).returncode != 0
    assert not (tmp_path / 'm7-escape-r1-task.md').exists()


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args], text=True).strip()


def test_lanerebuild_preserves_tip_tree_metadata_and_worktree(tmp_path):
    repo = tmp_path / 'repo'
    repo.mkdir()
    git(repo, 'init', '-q', '-b', 'lane')
    git(repo, 'config', 'user.name', 'Synthetic Tester')
    git(repo, 'config', 'user.email', 'tester@example.invalid')
    commits = []
    for n in range(4):
        (repo / 'file').write_text(str(n))
        git(repo, 'add', 'file')
        git(repo, 'commit', '-qm', f'change {n}')
        commits.append(git(repo, 'rev-parse', 'HEAD'))
    base, start, end, tip = commits
    result = run('lanerebuild.py', tip, start, end, 'demo', '--repo', repo,
                 '--write', 'refs/rebuild/demo')
    assert result.returncode == 0, result.stderr
    new = git(repo, 'rev-parse', 'refs/rebuild/demo')
    assert git(repo, 'rev-parse', f'{new}^' + '^') == base
    assert git(repo, 'rev-parse', f'{new}^{{tree}}') == git(repo, 'rev-parse', f'{tip}^{{tree}}')
    assert git(repo, 'show', '-s', '--format=%B%x00%an%x00%ae%x00%aI%x00%cn%x00%ce%x00%cI', new) == git(repo, 'show', '-s', '--format=%B%x00%an%x00%ae%x00%aI%x00%cn%x00%ce%x00%cI', tip)
    assert git(repo, 'rev-parse', 'HEAD') == tip
    assert git(repo, 'status', '--porcelain', '--untracked-files=no') == ''
    mapping = (repo / '.team/orch/rebuild-map-demo.txt').read_text()
    assert f'{tip} {new}' in mapping
    # Repeating the plan is deterministic and writes no branch/ref.
    again = run('lanerebuild.py', tip, start, end, 'demo', '--repo', repo)
    assert again.returncode == 0 and new in again.stdout
    bad = run('lanerebuild.py', tip, end, start, 'demo', '--repo', repo, '--write', 'refs/rebuild/bad')
    assert bad.returncode != 0
    assert 'refs/rebuild/bad' not in git(repo, 'for-each-ref', '--format=%(refname)')
    assert run('lanerebuild.py', tip, start, end, 'demo', '--repo', repo, '--write', 'refs/heads/lane').returncode != 0
    assert git(repo, 'rev-parse', 'HEAD') == tip


@pytest.mark.parametrize('name', ['fixround.sh', 'fixround-sol.sh'])
def test_fixround_writes_brief_with_stub_queue_only(name, tmp_path, monkeypatch):
    monkeypatch.setenv('MML_INTEGRATION_BRANCH', 'some-int')
    repo = tmp_path / 'repo'
    team = repo / '.team'
    (team / 'orch').mkdir(parents=True)
    (team / 'orch/stale-claim-rule.md').write_text('header\n' * 4 + 'Rule text.\n')
    (team / 'orch/mkreview.sh').write_text('printf "Review template\\n" > ".team/m7-$1-r1-review-task.md"\n')
    work = tmp_path / 'work.md'
    work.write_text('Repair the named finding.\n')
    bin_dir = tmp_path / 'bin'
    bin_dir.mkdir()
    queue = bin_dir / 'servbot'
    queue.write_text('#!/bin/bash\n[[ $1 == show ]] && exit 1\nprintf "%s\\n" "$*" >> "$MML_REPO/queue-calls"\necho recorded\n')
    queue.chmod(0o755)
    env = {**os.environ, 'MML_REPO': str(repo), 'PATH': str(bin_dir) + os.pathsep + os.environ['PATH'], 'NOFARM': '1'}
    args = ('demo', 'lane3', str(repo), 'mml-coder3', 'lane3', '.team/review.md', '100', work)
    result = run(name, *args, cwd=tmp_path, env=env)
    assert result.returncode == 0, result.stderr
    brief = (team / 'm7-demo-r1-task.md').read_text()
    assert 'Repair the named finding.' in brief
    assert '`git merge --no-edit some-int`' in brief and 'a commit subject on some-int' in brief
    assert 'commit subject on some-int' in (team / 'm7-demo-r1-review-task.md').read_text()
    assert 'never demote' in brief
    assert 'make mergetests-range BASE=<BASE>' in brief  # [C7] in both scripts (slcmd1 review P3 6)
    calls = (repo / 'queue-calls').read_text().splitlines()
    assert len(calls) == 2 and all(line.startswith('add mml-m7-demo-r1') for line in calls)
    # the review's model is an alias without a version, so a model switch keeps finding a reviewer (m7-switch20a)
    assert f"--model {'opus' if name == 'fixround-sol.sh' else 'codex'} --role review" in calls[1]
    before = (team / 'm7-demo-r1-task.md').read_bytes()
    assert run(name, *args, cwd=tmp_path, env=env).returncode != 0
    assert (team / 'm7-demo-r1-task.md').read_bytes() == before
    assert (repo / 'queue-calls').read_text().splitlines() == calls


@pytest.mark.parametrize('name', ['fixround.sh', 'fixround-sol.sh'])
def test_fixround_stops_when_the_integration_branch_cannot_be_read(name, tmp_path):
    """tools/branches.py exits 2 on a malformed setting: no brief, no queue call."""
    repo = tmp_path / 'repo'
    (repo / '.team/orch').mkdir(parents=True)
    bin_dir = tmp_path / 'bin'
    bin_dir.mkdir()
    queue = bin_dir / 'servbot'
    queue.write_text('#!/bin/bash\n[[ $1 == show ]] && exit 1\necho "$*" >> "$MML_REPO/queue-calls"\n')
    queue.chmod(0o755)
    work = tmp_path / 'work.md'
    work.write_text('Repair.\n')
    env = {**os.environ, 'MML_REPO': str(repo), 'PATH': str(bin_dir) + os.pathsep + os.environ['PATH'], 'MML_INTEGRATION_BRANCH': 'bad..ref'}
    result = run(name, 'demo', 'lane3', repo, 'mml-coder3', 'lane3', '.team/review.md', '100', work, cwd=tmp_path, env=env)
    assert result.returncode == 2 and 'invalid integration branch' in result.stderr
    assert not (repo / 'queue-calls').exists() and not list((repo / '.team').glob('m7-*'))


@pytest.mark.parametrize('name', ['fixround.sh', 'fixround-sol.sh'])
@pytest.mark.parametrize('source', [False, True])
def test_fixround_evidence_only_brief(name, source, tmp_path):
    """No finding cites a source file -> the short evidence-only brief (sesslog 12-07 item 2), never 'restore to BASE'."""
    repo = tmp_path / 'repo'
    team = repo / '.team'
    (team / 'orch').mkdir(parents=True)
    (team / 'orch/stale-claim-rule.md').write_text('header\n' * 4 + 'Rule text.\n')
    (team / 'orch/mkreview.sh').write_text('printf "Review template\\n" > ".team/m7-$1-r1-review-task.md"\n')
    review = team / 'review.md'
    cite = '`src/game/a.c:12`' if source else '`.team/m7-x-r1-report.md:4`'
    review.write_text(f'1. **[P2] class=rule Check submitted late.** {cite}.\n'
                      '2. **[P2] class=docs Wrong field name.** `docs/naming/st02.md:40`.\nVERDICT: CHANGES REQUESTED\n'
                      'REVIEW: DONE\n')
    work = tmp_path / 'work.md'
    work.write_text('Answer finding 2.\n')
    bin_dir = tmp_path / 'bin'
    bin_dir.mkdir()
    queue = bin_dir / 'servbot'
    queue.write_text('#!/bin/bash\n[[ $1 == show ]] && exit 1\necho recorded\n')
    queue.chmod(0o755)
    env = {**os.environ, 'MML_REPO': str(repo), 'PATH': str(bin_dir) + os.pathsep + os.environ['PATH']}
    result = run(name, 'demo', 'lane3', str(repo), 'mml-coder3', 'lane3', '.team/review.md', '100', work,
                 cwd=tmp_path, env=env)
    assert result.returncode == 0, result.stderr
    brief = (team / 'm7-demo-r1-task.md').read_text()
    assert 'Answer finding 2.' in brief
    assert ('evidence-only round' in brief) is not source
    assert ('restore the reviewed change to BASE' in brief) is source
    assert ('Rule text.' in brief) is source
    assert ('evidence-only fix round' in (team / 'm7-demo-r1-review-task.md').read_text()) is not source


@pytest.mark.parametrize('name', ['fixround.sh', 'fixround-sol.sh'])
def test_fixround_truncated_review_gets_full_brief(name, tmp_path):
    """A review evidenceonly.py cannot parse (no footer: truncated) never gets the evidence-only brief."""
    repo = tmp_path / 'repo'
    team = repo / '.team'
    (team / 'orch').mkdir(parents=True)
    (team / 'orch/stale-claim-rule.md').write_text('header\n' * 4 + 'Rule text.\n')
    (team / 'orch/mkreview.sh').write_text('printf "Review template\\n" > ".team/m7-$1-r1-review-task.md"\n')
    (team / 'review.md').write_text('1. **[P2] class=rule Check submitted late.** `.team/m7-x-r1-report.md:4`.\n'
                                    '2. **[P2] class=code The parser')
    work = tmp_path / 'work.md'
    work.write_text('Fix it.\n')
    bin_dir = tmp_path / 'bin'
    bin_dir.mkdir()
    queue = bin_dir / 'servbot'
    queue.write_text('#!/bin/bash\n[[ $1 == show ]] && exit 1\necho recorded\n')
    queue.chmod(0o755)
    env = {**os.environ, 'MML_REPO': str(repo), 'PATH': str(bin_dir) + os.pathsep + os.environ['PATH']}
    result = run(name, 'demo', 'lane3', str(repo), 'mml-coder3', 'lane3', '.team/review.md', '100', work,
                 cwd=tmp_path, env=env)
    assert result.returncode == 0, result.stderr
    brief = (team / 'm7-demo-r1-task.md').read_text()
    assert 'evidence-only round' not in brief and 'restore the reviewed change to BASE' in brief


def _line_repo(tmp_path, n=4):
    repo = tmp_path / 'repo'
    repo.mkdir()
    git(repo, 'init', '-q', '-b', 'lane')
    git(repo, 'config', 'user.name', 'Synthetic Tester')
    git(repo, 'config', 'user.email', 'tester@example.invalid')
    commits = []
    for k in range(n):
        (repo / 'file').write_text(str(k))
        git(repo, 'add', 'file')
        git(repo, 'commit', '-qm', f'change {k}')
        commits.append(git(repo, 'rev-parse', 'HEAD'))
    return repo, commits


def test_lanerebuild_validation_survives_python_O(tmp_path):
    """slcmd1 review P3 5: the checks are SystemExit, not assert, so `python -O` still refuses a red run with a merge."""
    repo, (base, start) = _line_repo(tmp_path, 2)
    git(repo, 'checkout', '-q', '-b', 'side', base)
    (repo / 'side').write_text('s')
    git(repo, 'add', 'side')
    git(repo, 'commit', '-qm', 'side')
    git(repo, 'checkout', '-q', 'lane')
    git(repo, 'merge', '-q', '--no-edit', 'side')
    (repo / 'file').write_text('end')
    git(repo, 'commit', '-qam', 'end')
    end = git(repo, 'rev-parse', 'HEAD')
    result = subprocess.run([sys.executable, '-O', str(TOOLS / 'lanerebuild.py'), end, start, end, 'demo',
                             '--repo', repo, '--write', 'refs/rebuild/demo'], capture_output=True, text=True)
    assert result.returncode != 0
    assert 'lanerebuild: ' in result.stderr
    assert 'refs/rebuild/demo' not in git(repo, 'for-each-ref', '--format=%(refname)')


def test_lanerebuild_map_goes_to_main_checkout_from_a_worktree(tmp_path):
    """slcmd1 review P3 5: --repo a lane worktree writes the map under the main checkout's .team/orch."""
    repo, (base, start, end, tip) = _line_repo(tmp_path)
    wt = tmp_path / 'lanewt'
    git(repo, 'worktree', 'add', '-q', '-b', 'lanewt', str(wt), tip)
    result = run('lanerebuild.py', tip, start, end, 'demo', '--repo', wt, '--write', 'refs/rebuild/demo')
    assert result.returncode == 0, result.stderr
    assert (repo / '.team/orch/rebuild-map-demo.txt').is_file()
    assert not (wt / '.team').exists()


def test_lanerebuild_map_of_a_long_task_is_cut(tmp_path):
    """m7-smalltools20a: two long tasks, two map files."""
    repo, (_base, start, end, tip) = _line_repo(tmp_path)
    for last in '12':
        result = run('lanerebuild.py', tip, start, end, 'x' * 250 + last, '--repo', repo, '--write', 'refs/rebuild/demo' + last)
        assert result.returncode == 0, result.stderr
    maps = list((repo / '.team/orch').iterdir())
    assert len(maps) == 2 and all(p.name.startswith('rebuild-map-xxx') and len(p.name) <= 180 for p in maps)


@pytest.mark.parametrize('n, code', [(180, 0), (181, 2)])
@pytest.mark.parametrize('name', ['fixround.sh', 'fixround-sol.sh', '../mkreview.sh'])
def test_the_shell_writers_refuse_a_name_over_the_limit(name, n, code, tmp_path):
    """m7-smalltools20a: .team/orch/mkreview.sh spells the name itself, so nothing is cut; at the limit the script goes on (and
    stops at the next check: no queue, no brief)."""
    long = 'x' * (n - len('m7--r1-review-task.md'))
    bin_dir = tmp_path / 'bin'
    bin_dir.mkdir()
    (bin_dir / 'servbot').write_text('#!/bin/bash\nexit 0\n')          # `show` finds the task: NAME TAKEN
    (bin_dir / 'servbot').chmod(0o755)
    env = {**os.environ, 'MML_REPO': str(tmp_path), 'PATH': str(bin_dir) + os.pathsep + os.environ['PATH']}
    args = [long, tmp_path] if 'mkreview' in name else [long, 'lane3', tmp_path, 'p', 'lane3', 'r.md', '1', 'w.md']
    result = run(name, *args, cwd=tmp_path, env=env)
    assert result.returncode != 0 and (f'name of {n} bytes' in result.stderr) == (code == 2), result.stderr
    if 'mkreview' not in name:
        assert ('NAME TAKEN' in result.stdout) == (code == 0)
    assert [p.name for p in tmp_path.iterdir()] == ['bin']
