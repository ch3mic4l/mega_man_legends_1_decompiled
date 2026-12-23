"""Synthetic regression controls for the four mergeharden1 carried findings."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

import ready_clock
from orch_mjs import conflict

from test_orch_automerge import Fake, TIPS
from test_orch_mergetests import repo, git, mergetip

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/orch')]
import orch_automerge as am
import mergetests as mt


class ReadyFake(Fake):
    untitled = None

    def tip(self, tip):
        if self.on_show:
            self.on_show(self)
        return next((dict(t) for t in self.tips if t['id'] == tip), None)

    def load_untitled(self):
        return dict(self.untitled or {})

    def save_untitled(self, d):
        self.untitled = dict(d)


def test_untitled_tip_is_said_once_across_service_restarts(tmp_path):
    sh = ReadyFake([dict(TIPS[1], title='', state='open', status='ready')])
    assert 'has no title' in am.step(sh, 'mml', 'm')[0]
    restarted = ReadyFake(sh.tips)
    restarted.untitled = sh.untitled
    assert am.step(restarted, 'mml', 'm') is None
    restarted.tips = []
    assert am.step(restarted, 'mml', 'm') is None
    restarted.tips = sh.tips
    assert 'has no title' in am.step(restarted, 'mml', 'm')[0]
    restarted.tips[0]['title'] = 'repaired'
    assert 'merged' in am.step(restarted, 'mml', 'm')[0]
    assert restarted.ran[-1][-1] == 'repaired'


@pytest.mark.parametrize('edit', ['title', 'state', 'status', 'rev', 'gone'])
def test_untitled_event_rechecks_live_tip(edit):
    sh = ReadyFake([dict(TIPS[1], title='', state='open', status='ready')])
    def changed(s):
        if edit == 'gone':
            s.tips = []
        else:
            s.tips[0][edit] = {'title': 'now titled', 'state': 'merged', 'status': 'held', 'rev': '3' * 40}[edit]
    sh.on_show = changed
    assert am.step(sh, 'mml', 'm') is None
    assert not sh.ran


def test_untitled_state_is_persisted_by_shell(tmp_path):
    sh = am.Shell(tmp_path)
    sh.save_untitled({'t7': ['lane6', '1' * 40, 'open', 'ready', '']})
    assert am.Shell(tmp_path).load_untitled() == sh.load_untitled()


def test_cap_keeps_names_before_sigint_teardown(tmp_path, monkeypatch, capsys):
    """SIGINT makes pytest finish an active node; its pre-interrupt identity must survive."""
    monkeypatch.setenv('MERGETESTS_WORKERS', '0')
    monkeypatch.setenv('TMPDIR', str(tmp_path))
    node = 'tests/test_synthetic.py::test_cut[has spaces]'
    script = tmp_path / 'fake_pytest.py'
    script.write_text('import os, json, signal, time\n'
                      'p = os.environ["MERGETESTS_EVENTS"]\n'
                      f'n = {node!r}\n'
                      'def event(k):\n    with open(p, "a") as f: f.write(json.dumps([k,n])+"\\n")\n'
                      'def stop(*a):\n    event("finish")\n    raise SystemExit(130)\n'
                      'signal.signal(signal.SIGINT, stop)\nevent("start")\ntime.sleep(600)\n')
    ready_clock.popen_ready(monkeypatch, mt, ready_clock.started_nodes(node))
    rc, out, err, capped, events = mt.run_call([sys.executable, str(script)], 0.5)
    monkeypatch.setattr(mt, 'changed_paths', lambda base: ['tests/test_synthetic.py'])
    monkeypatch.setattr(mt, 'git', lambda *a: 'tests/test_synthetic.py')
    monkeypatch.chdir(tmp_path)
    (tmp_path / 'tests').mkdir()
    (tmp_path / 'tests/test_synthetic.py').write_text('')
    monkeypatch.setattr(mt, 'run_call', lambda *a: (rc, out, err, capped, events))
    assert mt.main(['--base', 'B', '--cap', '10']) == 0  # preserve the inconclusive cap exit
    text = capsys.readouterr().out
    assert 'cut off' in text and node in text and 'not known' not in text
    assert 'test files passed' not in text


@pytest.mark.parametrize('conflicted', [False, True])
@pytest.mark.parametrize('malformed', [False, True])
@pytest.mark.parametrize('copies_gap', ['\n', ''], ids=['t234', 'adjacent'])
def test_claims_union_drops_exact_copies_and_keeps_both_sides(repo, conflicted, malformed, copies_gap):
    r, fake, tmp = repo
    for name in ('claimslint.py',):
        shutil.copyfile(ROOT / 'tools' / name, r / 'tools' / name)
    shutil.copyfile(ROOT / 'tools/orch/docunion.py', r / 'tools/orch/docunion.py')
    (r / 'docs').mkdir()
    header = '# Claims\n\n| lane | scope | state |\n|---|---|---|\n'
    common = '| lane1 | common | open |\n'
    ours = '| lane2 | ours | open |\n'
    theirs = '| lane3 | theirs | open |\n'
    if malformed:
        theirs = '| lane3 | missing state |\n'
    p = r / 'docs/claims.md'
    p.write_text(header + common)
    if not conflicted:
        (r / '.gitattributes').write_text('docs/claims.md merge=union\n')
    git(r, 'add', '.')
    git(r, 'commit', '-qm', 'claims base')
    git(r, 'checkout', '-qb', 'lane')
    # Keep the original t234 shape (copies after a blank line) and adjacent copies.
    p.write_text(header + theirs + common + copies_gap + common)
    git(r, 'commit', '-qam', 'lane claims')
    tip = git(r, 'rev-parse', 'HEAD').strip()
    git(r, 'checkout', '-q', 'master')
    p.write_text(header + ours + common)
    git(r, 'commit', '-qam', 'master claims')
    res = mergetip(r, fake, tmp, tip, MERGETESTS_WORKERS='0')
    if malformed:
        assert res.returncode == 1 and 'claimslint' in res.stdout
        assert conflict(r).is_dir()
        return
    assert res.returncode == 0, res.stdout + res.stderr
    assert p.read_text().count(common) == 1
    assert ours in p.read_text() and theirs in p.read_text()
    lint = subprocess.run([sys.executable, str(ROOT / 'tools/claimslint.py'), str(p)], capture_output=True, text=True)
    assert lint.returncode == 0, lint.stderr


def test_demotecheck_documents_shallow_flag_overrides():
    import demotecheck
    units = demotecheck.Units.__new__(demotecheck.Units)
    units.compiler = {'src/main/synthetic.c': 'main'}
    units.compilers = {'default': {'g': 0, 'cpp': {'flags': ['-DDEFAULT']}},
                       'units': {'main': {'cpp': {'flags': ['-DUNIT']},
                                           'files': {'src/main/synthetic.c': {'cpp': {'flags': ['-DFILE']}}}}}}
    assert units.flags('src/main/synthetic.c') == ['-DFILE']
    del units.compilers['units']['main']['files']
    assert units.flags('src/main/synthetic.c') == ['-DUNIT']
    assert 'whole `cpp` block' in demotecheck.__doc__
    assert 'unit defaults apply to\nevery file' not in demotecheck.__doc__


@pytest.mark.parametrize('boundary', ['\n', '## Second table\n', 'Another table follows.\n'])
def test_claims_dedup_preserves_separate_tables(tmp_path, boundary):
    """Synthetic tables: repeated headers, separators and rows belong to each table."""
    source = (ROOT / 'tools/orch/merge_candidate.sh').read_text()
    function = source.split('claims_dedup() {', 1)[1].split('\n}', 1)[0]
    header = '| lane | scope | state |\n|---|---|---|\n'
    row = '| synthetic | shared | open |\n'
    path = tmp_path / 'claims.md'
    path.write_text(header + row + row + boundary + header + row + row)
    result = subprocess.run(['bash', '-c', 'S=$2\nclaims_dedup() {' + function + '\n}\nclaims_dedup "$1"',
                             'dedup-test', str(path), str(tmp_path)], capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    assert path.read_text() == header + row + boundary + header + row
