"""Synthetic [X4] evidence and negative controls; no game inputs or builds."""
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import reportlint as rp

BRIEF = 'Checks: `tools/subreclint.py --range BASE..TIP`\n'
JOB = '261208-120000-abcdef'


def git(tree, *args):
    return subprocess.run(['git', '-c', 'user.name=t', '-c', 'user.email=t@t', *args], cwd=tree,
                          check=True, capture_output=True, text=True).stdout.strip()


@pytest.fixture
def case(tmp_path):
    git(tmp_path, 'init', '-q')
    (tmp_path / 'a').write_text('base')
    git(tmp_path, 'add', 'a')
    git(tmp_path, 'commit', '-qm', 'base')
    base = git(tmp_path, 'rev-parse', 'HEAD')
    (tmp_path / 'a').write_text('tip')
    git(tmp_path, 'commit', '-qam', 'tip')
    tip = git(tmp_path, 'rev-parse', 'HEAD')
    return tmp_path, base, tip


def evidence(case, count=0, rev=None, output=None, state='done'):
    tree, base, tip = case
    rev = rev or tip
    output = output or (''.join(f'src/a.c:{n} T.x +0x4 lh M33: reader missing\n' for n in range(1, count + 1))
                        + f'subreclint: {count} finding(s)')
    folder = tree / '.team'
    folder.mkdir(exist_ok=True)
    (folder / 'm7-x-r1-subreclint.txt').write_text(
        '# checksummary: record v1\n# check: tools/subreclint.py\n# label: tip\n'
        f'# command: tools/subreclint.py --range {base}..{rev}\n# rev: {rev}\n'
        f'# range: {base}..{rev}\n# dirty: 0\n# exit: {int(count > 0)}\n'
        f'# mjs job: {JOB}\n# mjs state: {state}\n# ---\n{output}\n')
    return f'## Checks\n{output}\n- range `{base}..{rev}`; MJS ID: {JOB}\n'


def check(case, body, brief=BRIEF):
    tree, base, tip = case
    text = f'# m7-x r1\nReview range: `{base}..{tip}`\n{body}\nTested: {tip}\nSTATUS: DONE\n'
    runs = rp.Runs(tree, 'm7-x-r1', text, (base, tip), tip)
    return rp.subrec_evidence(tree, base, tip, text.splitlines(), brief, runs)


def test_zero_at_tip(case):
    assert check(case, evidence(case)) == []


@pytest.mark.parametrize('change', ['missing', 'wrong-rev', 'no-job', 'bad-summary', 'outside-checks',
                                   'tool-error', 'unparsed', 'wrong-base', 'unfinished', 'count-mismatch'])
def test_unproven(case, change):
    tree, base, tip = case
    body = evidence(case, rev=base if change == 'wrong-rev' else None,
                    state='running' if change == 'unfinished' else 'done')
    if change == 'missing':
        body = '## Checks\nnone\n'
    elif change == 'no-job':
        body = body.replace(JOB, 'other-job')
    elif change == 'bad-summary':
        body = body.replace('finding(s)', 'findings')
    elif change == 'outside-checks':
        body = body.replace('## Checks', '## Notes')
    elif change == 'tool-error':
        body += 'subreclint: error: missing ELF\n'
    elif change == 'unparsed':
        body = evidence(case, count=1, output='unparsed\nsubreclint: 1 finding(s)')
    elif change == 'wrong-base':
        body = body.replace(f'{base}..', f'{tip}..')
    elif change == 'count-mismatch':
        body = evidence(case, count=2, output='src/a.c:1 T.x +0x4 lh M33: reader missing\nsubreclint: 2 finding(s)')
    assert any(r == 'X4' for r, _, _ in check(case, body))


def test_two_dispositions(case):
    body = evidence(case, count=2) + '\n## Dispositions\nsrc/a.c:1: kept raw: second reader unproven\n'
    assert check(case, body)
    body += 'src/a.c:2: kept raw: signedness unproven\n'
    assert check(case, body) == []
    assert check(case, body.replace('signedness unproven', ''))


def test_fixed_disposition(case):
    tip = case[2]
    body = evidence(case, count=1) + f'\n## Dispositions\nsrc/a.c:1: fixed in {tip}: restore raw access\n'
    assert check(case, body) == []
    assert check(case, body.replace(tip + ': restore', 'f' * 40 + ': restore'))


def test_brief_opt_in(case):
    assert check(case, '## Checks\nnone\n', 'Checks: `make check`\n') == []
    assert check(case, '## Checks\nnone\n', 'Mention tools/subreclint.py in prose\n') == []


def test_template_triggers_both_rules(case, monkeypatch):
    tree, base, tip = case
    monkeypatch.setattr(rp.protectlint, 'range_findings', lambda *a, **k: (['protected'], [], {'protected': 1, 'files': 1}))
    monkeypatch.setattr(rp.protectlint, 'fmt', lambda r: 'src/a.c:1 frozen')
    brief = BRIEF.rstrip() + ' `tools/protectlint.py --range BASE..TIP`\n'
    assert rp.protected_lines(tree, base, tip, 1, brief)[0][0][0] == 'X3'
    assert check(case, '## Checks\nnone\n', brief)[0][0] == 'X4'


def test_mjs_record_command_range_and_log_wrapper(case):
    body = evidence(case)
    path = case[0] / '.team/m7-x-r1-subreclint.txt'
    raw = path.read_text().replace(f'# range: {case[1]}..{case[2]}', '# range: ')
    path.write_text(raw.replace('# ---\n', '# ---\nmjs-entry: starting\n') + 'mjs-entry: exit=0\n')
    assert check(case, body) == []
    path.write_text(raw.replace(f'--range {case[1]}..{case[2]}', '--range unknown..unknown'))
    assert check(case, body)


def test_lint_integration(case, monkeypatch):
    tree, base, tip = case
    brief = BRIEF.rstrip() + ' `tools/protectlint.py --range BASE..TIP`\n'
    monkeypatch.setattr(rp.protectlint, 'range_findings', lambda *a, **k: (['x'], [], {'protected': 1, 'files': 1}))
    monkeypatch.setattr(rp.protectlint, 'fmt', lambda r: 'src/a.c:1 protected')
    text = f'# m7-x r1\nReview range: `{base}..{tip}`\n## Checks\nnone\nTested: {tip}\nSTATUS: DONE\n'
    rules = {r for r, _, _ in rp.lint_text(text, brief, tree)}
    assert {'X3', 'X4'} <= rules
