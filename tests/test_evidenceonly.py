"""tools/evidenceonly.py: evidence-only dispositions (SESSLOG-Q2). Synthetic reviews; no MJS submission."""
import importlib.util
import json
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('evidenceonly', ROOT / 'tools/evidenceonly.py')
ev = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ev)

REVIEW = """# m7-demo r1 review

1. **[P2] class=rule Keep the unsigned load raw.** `src/ovl/st1d/text_801033E4.c:402`: restore BASE; see `include/ovl/st1d_decls.h:74`.

2. **[P2] class=lint Reportlint H6 on the first submission.** `.team/m7-demo-r1-report.md:1`:
   `[H6] commit {sha} make check submitted late`; mentions make pc-check in passing.

3. **[P2] class=rule — The accessor check was submitted after its descendant.** `/home/u/MML1/.team/m7-demo-r1-report.md:75`.

4. **[P3] class=docs** `docs/claims.md:12` keeps a stale state.

5. **[P2] class=code Parser drops rows.** `.team/m7-demo-r1-report.md:3` and the tool's test.

6. **[P2] class=lint Mergetests range missing ([H7]).** `.team/m7-demo-r1-report.md:9`.

7. **[P3] class=docs** `docs/naming/st02.md:40` names the wrong field.

VERDICT: CHANGES REQUESTED
REVIEW: DONE
"""


def write(tmp_path, sha='0' * 10):
    path = tmp_path / 'm7-demo-r1-review.md'
    path.write_text(REVIEW.format(sha=sha))
    return path


def test_classifies_by_cited_locations(tmp_path):
    found = {f['n']: f for f in ev.parse(write(tmp_path).read_text())}
    assert [n for n, f in found.items() if f['evidence']] == [2, 3, 4, 6]
    assert not found[1]['evidence'] and not found[7]['evidence']
    assert not found[5]['evidence']  # class code never is evidence-only
    assert [c[0] for c in found[2]['checks']] == ['make check']  # heading only, not the body's pc-check
    assert [c[0] for c in found[3]['checks']] == ['make check']
    assert found[4]['checks'] == []
    assert [c[0] for c in found[6]['checks']] == ['mergetests-range']


def test_source_files_and_listing(tmp_path, capsys):
    review = write(tmp_path)
    assert ev.main([str(review), '--source-files']) == 0
    assert capsys.readouterr().out.split() == ['include/ovl/st1d_decls.h', 'src/ovl/st1d/text_801033E4.c']
    assert ev.main([str(review)]) == 0
    assert 'evidenceonly: 4 evidence-only, 3 need a change' in capsys.readouterr().out
    only = tmp_path / 'only.md'
    only.write_text('1. **[P2] class=lint X1 claim.** `.team/r-report.md:5`.\nVERDICT: APPROVE\n')
    assert ev.main([str(only), '--source-files']) == 0
    assert capsys.readouterr().out == ''


def test_submit_records_and_exit_codes(tmp_path, monkeypatch, capsys):
    head = subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip()
    review = write(tmp_path, sha=head[:12])
    report = tmp_path / 'report.md'
    report.write_text('# report\nbody\nSTATUS: DONE\n')
    calls = []

    def fake_run(argv, **kwargs):
        calls.append(argv)
        return subprocess.CompletedProcess(argv, 0, 'mjs-submit: rev=x\n261208-000000-abcdef\n', '')

    monkeypatch.setattr(ev, 'SUBMIT', fake_run)
    states = iter(['green'] * 10)
    monkeypatch.setattr(ev, 'mjs_state', lambda job_id: next(states))
    # Finding 1 needs a change and mergetests has no --base: exit 4 (pending), recorded above STATUS.
    assert ev.main([str(review), '--submit', 'HEAD', '--record', str(report)]) == 4
    text = report.read_text()
    assert text.rstrip().endswith('STATUS: DONE')
    assert text.count(ev.BEGIN) == 1 and 'needs a change' in text and 'needs --base' in text
    assert f'`make check` at `{head[:10]}`' in text and 'MJS ID 261208-000000-abcdef (green)' in text
    assert len(calls) == 1  # findings 2 and 3 name the same check at the same revision: one job
    assert '--home-only' in calls[0] and '-d' in calls[0]
    assert calls[0][calls[0].index('--key') + 1] == f'mml-evonly-demo-r1-review-make-check-{head[:10]}'
    # Rerun with --base: the block is replaced, not duplicated; a red result exits 3.
    monkeypatch.setattr(ev, 'mjs_state', lambda job_id: 'red')
    assert ev.main([str(review), '--submit', 'HEAD', '--base', 'HEAD~1', '--record', str(report)]) == 3
    assert report.read_text().count(ev.BEGIN) == 1 and '(red)' in report.read_text()


def test_all_green_evidence_only_exits_zero_and_bad_rev(tmp_path, monkeypatch):
    review = tmp_path / 'r.md'
    review.write_text('1. **[P2] class=rule Check submitted after the next commit.** `.team/x-report.md:3`.\n')
    monkeypatch.setattr(ev, 'SUBMIT', lambda argv, **k: subprocess.CompletedProcess(argv, 0, '261208-000000-000001\n', ''))
    monkeypatch.setattr(ev, 'mjs_state', lambda job_id: 'green')
    assert ev.main([str(review), '--submit', 'HEAD']) == 0
    monkeypatch.setattr(ev, 'SUBMIT', lambda argv, **k: subprocess.CompletedProcess(argv, 1, '', 'refused\n'))
    assert ev.main([str(review), '--submit', 'HEAD']) == 5  # submission failure is an MJS gap, not a red check
    assert ev.main([str(review), '--submit', 'no-such-rev-xyz']) == 2


# Real-shaped `mjs status ID --json` records (fields as MJS prints them; cmd/argv/cwd left out).
def _status(state, active=False, exit=None, reason=None, started=1796151508.0, cancel=False):
    return {'id': '261208-000000-abcdef', 'group': None, 'name': 'mml-evonly-x', 'cancel_requested': cancel,
            'state': state, 'active': active, 'node': 'chris-ubuntu', 'ran_on': None, 'key': 'mml-evonly-x',
            'exit': exit, 'reason': reason, 'cpus': 8, 'mem': '12G', 'mem_mb': 12288, 'timeout': 3600.0,
            'time_s': 3600.0, 'priority': 0, 'submitted': 1796151505.0, 'started': started,
            'ended': None if active else 1796151657.0}


STATUS_CASES = {
    'green': (_status('done', exit=0), 'green', 0),
    'queued': (_status('queued', active=True, started=None), 'pending', 4),
    'running': (_status('running', active=True), 'pending', 4),
    'command failure': (_status('failed', exit=1, reason='exit code 1'), 'red', 3),
    'lost': (_status('lost', reason='host farm unreachable for 994s'), 'gap', 6),
    'cancelled': (_status('cancelled', reason='cancelled', started=None), 'gap', 6),
    'cancelled while running': (_status('cancelled', reason='cancelled', cancel=True), 'gap', 6),
    'start failure': (_status('failed', started=None, reason="start failed: Unable to find image "
                                                           "'localhost/mml-job:1da2f8b3db81a77b' locally"), 'gap', 6),
    'input missing': (_status('failed', started=None, reason='input missing: /home/u/.cache/x'), 'gap', 6),
    'timeout': (_status('failed', exit=124, reason='timeout'), 'gap', 6),
    'out of memory': (_status('failed', exit=137, reason='out of memory (limit 64M)'), 'gap', 6),
    'no state': (None, 'unknown', 5),
}



@pytest.mark.parametrize('case', sorted(STATUS_CASES))
def test_mjs_state_from_status_json(case, tmp_path, monkeypatch):
    """Only a command that ran and exited non-zero is red; lost/cancelled/start failures are an MJS GAP (exit 6)."""
    data, state, code = STATUS_CASES[case]
    real = subprocess.check_output

    def fake_check_output(argv, **kwargs):  # only the `mjs status` call is fed; git runs for real
        if argv[0] != 'mjs':
            return real(argv, **kwargs)
        assert argv[1:] == ['status', '261208-000000-abcdef', '--json']
        if data is None:
            raise subprocess.CalledProcessError(1, argv)
        return json.dumps(data) + '\n'

    monkeypatch.setattr(subprocess, 'check_output', fake_check_output)
    assert ev.mjs_state('261208-000000-abcdef') == state
    review = tmp_path / 'r.md'
    review.write_text('1. **[P2] class=rule Check submitted after the next commit.** `.team/x-report.md:3`.\n'
                      '\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    monkeypatch.setattr(ev, 'SUBMIT', lambda argv, **k: subprocess.CompletedProcess(argv, 0, '261208-000000-abcdef\n', ''))
    report = tmp_path / 'report.md'
    report.write_text('# report\nSTATUS: DONE\n')
    assert ev.main([str(review), '--submit', 'HEAD', '--record', str(report)]) == code
    if state == 'gap':
        assert 'MJS GAP' in report.read_text() and '(red)' not in report.read_text()
