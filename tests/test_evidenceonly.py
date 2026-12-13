"""tools/evidenceonly.py: evidence-only dispositions (SESSLOG-Q2). Synthetic reviews; no MJS submission."""
import importlib.util
import json
import re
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
    # heading and body together (review slrules1fix1 r1 #1): the body's pc-check is required too
    assert [c[0] for c in found[2]['checks']] == ['make check', 'make pc-check']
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
    only.write_text('1. **[P2] class=lint X1 claim.** `.team/r-report.md:5`.\nVERDICT: APPROVE\nREVIEW: DONE\n')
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
    # findings 2 and 3 name the same `make check` at the same revision: one job; finding 2's body adds pc-check
    assert [c[-1].split('; ', 1)[1] for c in calls] == ['make check', 'make pc-check']
    assert '--game-data' in calls[0] and '-d' in calls[0]
    assert calls[0][calls[0].index('--key') + 1] == f'mml-evonly-demo-r1-review-make-check-{head[:10]}'
    # Rerun with --base: the block is replaced, not duplicated; a red result exits 3.
    monkeypatch.setattr(ev, 'mjs_state', lambda job_id: 'red')
    assert ev.main([str(review), '--submit', 'HEAD', '--base', 'HEAD~1', '--record', str(report)]) == 3
    assert report.read_text().count(ev.BEGIN) == 1 and '(red)' in report.read_text()


def test_all_green_evidence_only_exits_zero_and_bad_rev(tmp_path, monkeypatch):
    review = tmp_path / 'r.md'
    review.write_text('1. **[P2] class=rule Check submitted after the next commit.** `.team/x-report.md:3`.\n'
                      'VERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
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


FOOTER = '\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n'
BROKEN = {
    'empty': '',
    'truncated': REVIEW.split('6. **')[0],  # cut mid-review: no verdict, no REVIEW: DONE
    'verdict only': '1. **[P2] class=rule Check late.** `.team/x-report.md:3`.\nVERDICT: CHANGES REQUESTED\n',
    'bullet format': '- **[P2] class=rule** Check late. `.team/x-report.md:3`.' + FOOTER,
    'no class tag': '1. **[P2] Check late.** `src/game/a.c:12`.' + FOOTER,
    'bare severity': '1. P2 code: parser drops rows, `tools/x.py:4`.' + FOOTER,
    'second finding unrecognised': ('1. **[P2] class=rule Check late.** `.team/x-report.md:3`.\n\n'
                                    '2) [P2] (code) The parser drops rows. `tools/x.py:4`.' + FOOTER),
    'unknown class': '1. **[P2] class=style Check late.** `.team/x-report.md:3`.' + FOOTER,
    'numbering gap': ('1. **[P2] class=rule Check late.** `.team/x-report.md:3`.\n'
                      '3. **[P2] class=rule Other.** `.team/x-report.md:4`.' + FOOTER),
    'empty finding': '1. **[P2] class=rule**' + FOOTER,
    'changes without findings': 'Looks wrong somewhere.' + FOOTER,
}


@pytest.mark.parametrize('case', sorted(BROKEN))
def test_unparsed_review_is_an_error(case, tmp_path, monkeypatch, capsys):
    """Empty, truncated or unrecognised reviews exit 2 in every mode: never 0, never an empty --source-files."""
    review = tmp_path / 'r.md'
    review.write_text(BROKEN[case])
    monkeypatch.setattr(ev, 'SUBMIT', lambda argv, **k: pytest.fail('a broken review must submit nothing'))
    assert ev.main([str(review), '--source-files']) == 2
    assert ev.main([str(review)]) == 2
    assert ev.main([str(review), '--submit', 'HEAD']) == 2
    assert 'review not parsed' in capsys.readouterr().err


def test_valid_zero_finding_review(tmp_path, monkeypatch, capsys):
    """A complete review with no finding is valid: exit 0, nothing to submit, no source file."""
    review = tmp_path / 'r.md'
    review.write_text('# m7-x r1 review\n\nEvidence:\n- MJS 261208-075625-9008be done exit 0; reportlint [P3] none.\n'
                      '\nVERDICT: APPROVE\nREVIEW: DONE\n')
    monkeypatch.setattr(ev, 'SUBMIT', lambda argv, **k: pytest.fail('nothing to submit'))
    assert ev.main([str(review), '--source-files']) == 0
    assert capsys.readouterr().out == ''
    assert ev.main([str(review), '--submit', 'HEAD']) == 0
    assert ev.main([str(review)]) == 0
    assert 'evidenceonly: 0 evidence-only, 0 need a change' in capsys.readouterr().out


def test_review_m7_slrules1_r1_shape_parses():
    """The shape of a real review (findings, an evidence section of bullets, footer) is complete."""
    text = ('''# m7-slrules1 r1 review

Reviewed `/home/u/MML1-lane6`, range `a5b31bf5e5..e27f517b14`.

1. **[P2] class=code Require a resolved check.** `tools/evidenceonly.py:70-71,178-180`: only the heading is searched.

2. **[P2] class=code Reject reviews whose findings could not be parsed.** `tools/evidenceonly.py:147-151`: empty.

Evidence and scope:
- Verified MJS `261208-074552-c03aae`: done, exit 0.
- Reportlint: 0 findings; four unchecked claim notes (U1/X2).
''' + FOOTER)
    found = ev.parse(text)
    assert [f['n'] for f in found] == [1, 2] and ev.validate(text, found) == []


def _fed(monkeypatch, status):
    """Feed `mjs status` one JSON record (git runs for real); return the list of submitted argvs."""
    real, calls = subprocess.check_output, []

    def fake_check_output(argv, **kwargs):
        return real(argv, **kwargs) if argv[0] != 'mjs' else json.dumps(status) + '\n'

    monkeypatch.setattr(subprocess, 'check_output', fake_check_output)
    monkeypatch.setattr(ev, 'SUBMIT', lambda argv, **k: calls.append(argv) or
                        subprocess.CompletedProcess(argv, 0, '261208-000000-abcdef\n', ''))
    return calls


RESOLVE = {  # heading + body -> (exit with a pending job / without any job, the command submitted or None)
    'command only in body': ('1. **[P2] class=rule Missing required validation.** `.team/x-report.md:3`: the body\n'
                             '   requires `make check` at TIP before STATUS.', 4, 'make check'),
    'unsupported in heading': ('1. **[P2] class=rule `make pc-test` was not run at the tip.** `.team/x-report.md:3`.',
                               7, None),
    'unsupported in body': ('1. **[P2] class=rule Missing evidence.** `.team/x-report.md:3`: needs `make pc-test`\n'
                            '   at TIP.', 7, None),
    'lint not run by this tool': ('1. **[P2] class=lint Devicelint range not run.** `.team/x-report.md:3`.', 7, None),
    'no check named': ('1. **[P2] class=rule Wrong wording.** `.team/x-report.md:3`: say it plainly.', 7, None),
    'unknown revision': ('1. **[P2] class=rule make check submitted late.** `.team/x-report.md:3` at `deadbeef0123`.',
                         7, None),
}


@pytest.mark.parametrize('case', sorted(RESOLVE))
def test_unresolved_check_never_exits_zero(case, tmp_path, monkeypatch, capsys):
    """A finding's required check must be resolved and green: body commands count, unsupported ones block (exit 7)."""
    text, code, command = RESOLVE[case]
    review = tmp_path / 'r.md'
    review.write_text(text + '\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    calls = _fed(monkeypatch, STATUS_CASES['queued'][0])
    assert ev.main([str(review), '--submit', 'HEAD']) == code
    assert [c[-1].split('; ', 1)[1] for c in calls] == ([command] if command else [])
    if command:  # green evidence, and only green evidence, gives 0
        _fed(monkeypatch, STATUS_CASES['green'][0])
        assert ev.main([str(review), '--submit', 'HEAD']) == 0
    else:
        assert 'UNRESOLVED' in capsys.readouterr().out


def test_p3_without_check_is_carried(tmp_path, monkeypatch):
    review = tmp_path / 'r.md'
    review.write_text('1. **[P3] class=docs Wording.** `.team/x-report.md:3`.\n\nVERDICT: APPROVE\nREVIEW: DONE\n')
    assert _fed(monkeypatch, STATUS_CASES['green'][0]) == []
    assert ev.main([str(review), '--submit', 'HEAD']) == 0


def test_listing_names_unsupported_checks(tmp_path, capsys):
    review = tmp_path / 'r.md'
    review.write_text(RESOLVE['unsupported in heading'][0] + '\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    assert ev.main([str(review)]) == 0
    assert 'make pc-test (unsupported)' in capsys.readouterr().out


def test_make_targets_read_whole():
    """`make pc-test` is not `make pc`; `make pc-check` and `make pc-san-test` stay supported."""
    assert ev.checks_named('run `make pc-test` at TIP')[1] == ['make pc-test']
    checks, unsupported = ev.checks_named('`make pc-check` and `make pc-san-test`; make sure it is green')
    assert [c[0] for c in checks] == ['make pc-check', 'make pc-san-test'] and unsupported == []


UNION = {  # review slrules1fix1 r1 #1: heading AND body requirements count (the union)
    'heading make check, body unsupported make pc-test': (
        '1. **[P2] class=rule Missing make check and validation evidence.** `.team/x-report.md:3`: the body requires\n'
        '   `make check` and `make pc-test` at TIP.', ['make check'], ['make pc-test']),
    'heading make check, body supported make hygiene': (
        '1. **[P2] class=rule Missing make check evidence.** `.team/x-report.md:3`: the body also requires\n'
        '   `make hygiene` at TIP.', ['make check', 'make hygiene'], []),
}


@pytest.mark.parametrize('case', sorted(UNION))
def test_heading_and_body_requirements_union(case, tmp_path, monkeypatch, capsys):
    """Every check named in the heading or the body is required: an unsupported one = unresolved (exit 7, nothing
    submitted for it, never 0 on the other check's green); a second supported one is submitted and must be green."""
    text, supported, unsupported = UNION[case]
    found = ev.parse(text + '\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    assert [c[0] for c in found[0]['checks']] == supported and found[0]['unsupported'] == unsupported
    review = tmp_path / 'r.md'
    review.write_text(text + '\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    code = ev.main([str(review), '--submit', 'HEAD'])
    if unsupported:
        assert code == 7 and 'UNRESOLVED' in capsys.readouterr().out
    else:
        assert code == 0 and sorted(c[-1].split('; ', 1)[1] for c in calls) == ['make check', 'make hygiene']
        _fed(monkeypatch, STATUS_CASES['queued'][0])
        assert ev.main([str(review), '--submit', 'HEAD']) == 4  # one check not green yet: never 0


@pytest.mark.parametrize('target', ['make check-extra', 'make checks', 'make check_all', 'make pc-check-full',
                                    'pc-checker', 'tools/claimslint2.py'])
def test_command_tokens_match_whole(target, tmp_path, monkeypatch, capsys):
    """Review slrules1fix1 r1 #2: a command that starts with a supported name is a different, unsupported command:
    unresolved (exit 7), never satisfied by the supported command's green job."""
    assert ev.checks_named(f'requires `{target}` at TIP') == ([], [target])
    review = tmp_path / 'r.md'
    review.write_text(f'1. **[P2] class=rule Missing evidence.** `.team/x-report.md:3`: explicitly requires `{target}`'
                      ' at TIP.\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    assert ev.main([str(review), '--submit', 'HEAD']) == 7 and calls == []
    assert 'UNRESOLVED' in capsys.readouterr().out


def test_prose_aliases_stay_separate():
    """Diagnostic codes still name their check, prose `make sure` is no command, and exact names still match."""
    assert [c[0] for c in ev.checks_named('reportlint [H6]: make sure the per-commit check is green')[0]] == \
        ['make check']
    assert ev.checks_named('make sure it is done') == ([], [])
    checks, unsupported = ev.checks_named('`tools/claimslint.py`, `mergetests-range` and Make Check')
    assert [c[0] for c in checks] == ['make check', 'mergetests-range', 'claimslint'] and unsupported == []


@pytest.mark.parametrize('target', ['make check.extra', 'tools/claimslint.py-extra', 'claimslint.extra',
                                    'pc-check.extra', 'make hygiene.extra', 'make pc-san-test.x',
                                    'tools/branchclash.py.bak', 'make check/extra', 'claimslint.py-extra'])
def test_command_tokens_read_complete(target, tmp_path, monkeypatch, capsys):
    """Review slrules1fix2 r1 #1: the token is read COMPLETE, punctuation that belongs to it included, before it is
    compared: `make check.extra` is not `make check`, `tools/claimslint.py-extra` is not `tools/claimslint.py` (every
    scanner branch: make target, script, bare lint name). Unresolved (exit 7), nothing substituted or submitted."""
    checks, unsupported = ev.checks_named(f'requires `{target}` at TIP')
    assert checks == [] and len(unsupported) == 1 and unsupported[0].endswith(target.split('/')[-1])
    review = tmp_path / 'r.md'
    review.write_text(f'1. **[P2] class=rule Missing evidence.** `.team/x-report.md:3`: explicitly requires `{target}`'
                      ' at TIP.\n\nVERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    assert ev.main([str(review), '--submit', 'HEAD']) == 7 and calls == []
    assert 'UNRESOLVED' in capsys.readouterr().out


@pytest.mark.parametrize('text, check', [
    ('the body requires make check.', 'make check'), ('run make check, then report', 'make check'),
    ('(make check) at TIP', 'make check'), ('`make check`. Then', 'make check'), ('make check."', 'make check'),
    ('ran tools/claimslint.py.', 'claimslint'), ('ran claimslint.py, green', 'claimslint'),
    ('`tools/claimslint.py`).', 'claimslint'), ('make pc-check. Done', 'make pc-check'),
    ('pc-san-test.', 'make pc-san-test'), ('make hygiene; then', 'make hygiene'),
])
def test_prose_punctuation_after_supported_name(text, check, tmp_path, monkeypatch):
    """Punctuation that ends a sentence or clause after a supported name is prose: the check still resolves."""
    checks, unsupported = ev.checks_named(text)
    assert [c[0] for c in checks] == [check] and unsupported == []
    review = tmp_path / 'r.md'
    review.write_text(f'1. **[P2] class=rule Missing evidence.** `.team/x-report.md:3`: {text}\n\n'
                      'VERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    assert ev.main([str(review), '--submit', 'HEAD']) == 0 and len(calls) == 1


# Review slrules1fix3 r1 #1, closed by rule: every character TOKEN_TAIL_RE accepts at a token end, for a make target,
# a tools/*.py script and a bare *.py name, inside and outside backticks. `/`, `-` and a word char are part of the
# token (unsupported, exit 7, nothing submitted); only ONE `.` before a sentence end is dropped (supported).
TOKEN_END = {  # end char -> (supported?, token suffix as read)
    '.': (True, ''), '/': (False, '/'), '-': (False, '-'), 'x': (False, 'x'), '_': (False, '_'), '9': (False, '9'),
}
# (stem, unsupported token prefix as read, supported check): a bare `claimslint.py` + suffix keeps its bare form (only a
# complete `name.py` is read as `tools/name.py`).
TOKEN_STEMS = [('make check', 'make check', 'make check'), ('tools/claimslint.py', 'tools/claimslint.py', 'claimslint'),
               ('claimslint.py', 'claimslint.py', 'claimslint')]


def _review(tmp_path, body):
    review = tmp_path / 'r.md'
    review.write_text(f'1. **[P2] class=rule Missing evidence.** `.team/x-report.md:3`: explicitly requires {body}\n\n'
                      'VERDICT: CHANGES REQUESTED\nREVIEW: DONE\n')
    return review


@pytest.mark.parametrize('quoted', [True, False], ids=['backticks', 'bare'])
@pytest.mark.parametrize('stem, token, check', TOKEN_STEMS, ids=[s[0] for s in TOKEN_STEMS])
@pytest.mark.parametrize('char', sorted(TOKEN_END))
def test_token_end_characters(char, stem, token, check, quoted, tmp_path, monkeypatch, capsys):
    """Verdict, token, exit code and output for each token-end character (rule of review slrules1fix3 r1 #1)."""
    supported, suffix = TOKEN_END[char]
    word = stem + char
    body = f'`{word}` at TIP' if quoted else f'{word} at TIP'
    checks, unsupported = ev.checks_named(body)
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    code = ev.main([str(_review(tmp_path, body)), '--submit', 'HEAD'])
    out = capsys.readouterr().out
    if supported:
        assert [c[0] for c in checks] == [check] and unsupported == []
        assert code == 0 and len(calls) == 1 and 'UNRESOLVED' not in out
    else:
        assert checks == [] and unsupported == [token + suffix]
        assert code == 7 and calls == []
        assert f'`{token + suffix}`: not a check this tool runs: UNRESOLVED' in out


@pytest.mark.parametrize('body, token', [
    ('`make check/` at TIP', 'make check/'), ('`tools/claimslint.py-` at TIP', 'tools/claimslint.py-'),
    ('`claimslint/` at TIP', 'claimslint/'),
], ids=['make check/', 'tools/claimslint.py-', 'claimslint/'])
def test_review_slrules1fix3_repros(body, token, tmp_path, monkeypatch, capsys):
    """The reviewer's three repros (MJS 261208-164851-ebd66a): read whole, exit 7, NO substituted submission."""
    assert ev.checks_named(body) == ([], [token])
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    assert ev.main([str(_review(tmp_path, body)), '--submit', 'HEAD']) == 7 and calls == []
    assert f'`{token}`: not a check this tool runs: UNRESOLVED' in capsys.readouterr().out


@pytest.mark.parametrize('body, check, command', [
    ('`make check` at TIP', 'make check', 'make check'),
    ('`tools/claimslint.py` at TIP', 'claimslint', '.venv/bin/python tools/claimslint.py'),
    ('`claimslint` at TIP', 'claimslint', '.venv/bin/python tools/claimslint.py'),
    ('make check. Then report', 'make check', 'make check'),
    ('`make check.`', 'make check', 'make check'),
], ids=['make check', 'tools/claimslint.py', 'claimslint', 'make check. sentence', 'make check. in backticks'])
def test_neighbouring_supported_forms(body, check, command, tmp_path, monkeypatch, capsys):
    """The neighbouring forms the tool already supported still resolve: one job with the row's command, exit 0."""
    checks, unsupported = ev.checks_named(body)
    assert [c[0] for c in checks] == [check] and unsupported == []
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    assert ev.main([str(_review(tmp_path, body)), '--submit', 'HEAD']) == 0
    assert [c[-1].split('; ', 1)[1] for c in calls] == [command]
    assert 'UNRESOLVED' not in capsys.readouterr().out


@pytest.mark.parametrize('body, token', [
    ('make check.. at TIP', 'make check..'), ('make check./ at TIP', 'make check./'),
    ('make check., then', 'make check.'), ('make check.; then', 'make check.'), ('make check.: x', 'make check.'),
    ('make check... at TIP', 'make check...'), ('`make check-`.', 'make check-'), ('pc-check-, then', 'pc-check-'),
    ('make pc-check/ at TIP', 'make pc-check/'), ('make hygiene- now', 'make hygiene-'),
])
def test_only_one_sentence_dot_dropped(body, token, tmp_path, monkeypatch, capsys):
    """A dot is dropped only alone and before end, blank or a closing quote/bracket; anything else stays whole."""
    assert ev.checks_named(body) == ([], [token])
    calls = _fed(monkeypatch, STATUS_CASES['green'][0])
    assert ev.main([str(_review(tmp_path, body)), '--submit', 'HEAD']) == 7 and calls == []
    assert 'UNRESOLVED' in capsys.readouterr().out


# m7-mjsfarmfirst1fix1 (review m7-mjsfarmfirst1 r1 #1): a disc-free evidence check leaves home when a code-only snapshot
# resolves; a check with a disc need (a tools/mjs/farmfirst.py row) uses private inputs; no snapshot -> private inputs with the
# stated reason. evidenceonly never synthesizes --home-reason (that override is for a real disc need the table misses).
SNAP = (Path('/mjs/runs/mml-codesnap/split-' + 'c' * 64), 'd' * 64, 'split')


def _submit_one(monkeypatch, name, found):
    calls = []

    def fake_run(argv, **kwargs):
        calls.append(argv)
        return subprocess.CompletedProcess(argv, 0, '261212-130000-abcdef\n', 'mjs-submit: prep 261212-120000-000aaa\n')

    def fake_resolve(rev, root=None):
        if isinstance(found, Exception):
            raise found
        return found

    monkeypatch.setattr(ev, 'SUBMIT', fake_run)
    monkeypatch.setattr(ev.codesnap, 'resolve', fake_resolve)
    row = next(c for c in ev.CHECKS if c[0] == name)
    job = (name, 'a' * 40, row[3], row[4], row[5], row[6])
    result = ev.submit(job, 'demo-r1-review', False)
    assert len(calls) == 1
    return calls[0], result


def test_pc_check_with_snapshot_goes_code_portable(monkeypatch):
    argv, (job_id, detail) = _submit_one(monkeypatch, 'make pc-check', SNAP)
    assert '--code-portable' in argv and '--home-only' not in argv and '--home-reason' not in argv
    # same resources, key and command as the home route had
    assert argv[argv.index('-c') + 1] == '8' and argv[argv.index('-m') + 1] == '12G' and argv[argv.index('-t') + 1] == '1h'
    assert argv[argv.index('--key') + 1] == 'mml-evonly-demo-r1-review-make-pc-check-' + 'a' * 10
    assert '-d' in argv and argv[-3:] == ['bash', '-ec', 'set -o pipefail; make pc-check']
    assert job_id == '261212-130000-abcdef'  # the child job on stdout, never the preparation job on stderr
    assert 'code-portable' in detail


def test_disc_check_keeps_private_route(monkeypatch):
    argv, (job_id, detail) = _submit_one(monkeypatch, 'make check', SNAP)
    assert '--game-data' in argv and '--code-portable' not in argv and '--home-reason' not in argv
    assert 'game-data' in detail and 'make check' in detail


@pytest.mark.parametrize('found', [None, OSError('snapshot store unreadable')])
def test_no_snapshot_goes_private_with_stated_reason(monkeypatch, found):
    argv, (job_id, detail) = _submit_one(monkeypatch, 'make pc-check', found)
    assert '--game-data' in argv and '--code-portable' not in argv and '--home-reason' not in argv
    assert 'no code-only snapshot' in detail if found is None else 'lookup failed' in detail


def test_no_synthesized_home_reason():
    assert not hasattr(ev, 'EVIDENCE_HOME_REASON')
    # an argument literal ('--home-reason' or "--home-reason"), not prose: the route docstring says why it is never passed
    assert not re.search(r'''['"]--home-reason['"]''', Path(ROOT / 'tools/evidenceonly.py').read_text())
