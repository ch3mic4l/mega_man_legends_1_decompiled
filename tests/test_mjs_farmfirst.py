"""The farm-first guard of tools/mjs/run.py (m7-mjsfarmfirst1; user FARMFIRST-1211): synthetic commands and a fake submit only,
no MJS calls, no disc. docs/mjs.md, "Farm-first check"."""
import importlib.util
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
spec = importlib.util.spec_from_file_location('farmfirst_runner', ROOT / 'tools/mjs/run.py')
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)
SHA = 'b' * 40
FOUND = (Path('/mjs/runs/mml-codesnap/split-' + 'c' * 64), 'd' * 64, 'split')
OPTS = ['-d', '-c', '4', '-m', '8G', '-t', '1h', '-n', 'mml-x-lint', '--key', 'mml-x-lint-k']


@pytest.fixture
def submitted(tmp_path, monkeypatch):
    calls = []
    monkeypatch.setattr(runner, 'ROOT', tmp_path)
    monkeypatch.setattr(runner, 'SHARE', tmp_path / 'share')
    (tmp_path / 'requirements.txt').write_bytes(b'invented pins')
    monkeypatch.setattr(runner, 'git', lambda *a: SHA)
    monkeypatch.setattr(runner, 'image_tag', lambda: 'synthetic-image')
    monkeypatch.setattr(runner, 'publish', lambda *a: None)
    monkeypatch.setattr(runner, 'submodules', lambda *a: iter(()))
    monkeypatch.setattr(runner.verdicts, 'publish_rev', lambda *a: (None, []))
    monkeypatch.setattr(runner.subprocess, 'check_output', lambda *a, **kw: b'invented pins')
    monkeypatch.setattr(runner.subprocess, 'run', lambda args, **kw:
                        calls.append(args) or subprocess.CompletedProcess(args, 0, 'job-synthetic\n'))
    monkeypatch.setattr(runner.codesnap, 'resolve', lambda *a, **kw: FOUND)
    # the submission record (tools/commitorder.py) runs git through the faked subprocess.run: keep it out of `calls`
    monkeypatch.setattr(runner, 'record_submission', lambda *a: None)
    return calls


def run(*argv):
    return runner.main(['HEAD', *argv])


def test_refuses_disc_free_home_command_when_a_snapshot_resolves(submitted, capsys):
    # subrec137 pccheck2's form: `make -j4; make pc-check` needs no disc (the code-only graph builds it)
    assert run('--home-only', *OPTS, '--', 'bash', '-ec', 'make -j4; make pc-check') == 2
    assert submitted == []  # nothing submitted
    err = capsys.readouterr().err
    assert 'farm-first: refused, nothing submitted' in err
    line = next(v.strip() for v in err.splitlines() if 'tools/mjs/run.py HEAD --code-portable' in v)
    # -d/-c/-m/-t/-n/--key kept, --home-only gone, the command kept as one shell word
    assert line == (".venv/bin/python tools/mjs/run.py HEAD --code-portable -d -c 4 -m 8G -t 1h -n mml-x-lint "
                    "--key mml-x-lint-k --priority 40 -- bash -ec 'make -j4; make pc-check'")   # m7-mjsdefprio1's default


def test_refuses_implied_home_route_too(submitted, capsys):
    # no --home-only: run.py's nonportable /opt/mml/entry.sh route is home all the same
    assert run(*OPTS, '--', '.venv/bin/python', 'tools/formlint.py', '--range', 'A..B') == 2
    assert submitted == [] and '--code-portable' in capsys.readouterr().err


def test_dropped_options_are_named(submitted, capsys):
    assert run('--home-only', *OPTS, '-e', 'X=1', '--', 'ninja') == 2
    assert '(dropped, the portable route refuses them: -e X=1)' in capsys.readouterr().err


@pytest.mark.parametrize('row,command', [
    ('make check', 'nice make check'),
    ('make check', 'make -j8 disc'),
    ('make extract', 'make extract'),
    ('make hygiene', 'make hygiene'),
    ('make pc-test', 'make pc-test-quick'),
    ('make pc-san-test', 'nice -n 19 make pc-san-test'),
    ('make mergetests-range', 'set -o pipefail; make mergetests-range BASE=abc'),
    ('make pc-game', 'make pc-data'),
    ('disc path', 'ls disks/us'),
    ('disc path', 'cat extract/disc.xml'),
    ('codesnap produce', '.venv/bin/python tools/mjs/codesnap.py produce-split --rev X'),
    ('integration checks', 'bash tools/orch/mjs_checks.sh gate X'),
    ('disc scripts', '.venv/bin/python tools/pc/untested_functional.py --check'),
    ('disc scripts', '.venv/bin/python tools/mjs/sanparts.py disc'),
    ('caller-routed worker', '.venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/x'),
    ('caller-routed worker', '.venv/bin/python tools/pc/functest_mjs.py --build /r --rev X --san'),
    ('caller-routed worker', '.venv/bin/python tools/pc/pc_farm_build.py --mjs-worker /r'),
])
def test_each_table_row_goes_home(submitted, capsys, row, command):
    assert run('--home-only', *OPTS, '--', 'bash', '-ec', command) == 0
    assert len(submitted) == 1 and submitted[0].count('--home-only') == 1
    assert f'mjs-submit: home: {row} (' in capsys.readouterr().err


def test_logo_row(submitted, capsys, tmp_path):
    (tmp_path / 'src/logo').mkdir(parents=True)
    (tmp_path / 'src/logo/logo.c').write_text('void func_80012345(void) {}\n')
    assert run('--home-only', *OPTS, '--', 'tools/diff.py', 'func_80012345') == 0
    assert 'mjs-submit: home: LOGO (' in capsys.readouterr().err


def test_every_row_has_a_reason():
    import farmfirst
    rows = [r[0::2] for r in farmfirst.HOME_TARGETS] + [r[0::2] for r in farmfirst.HOME_PATTERNS] + [farmfirst.LOGO_ROW]
    assert all(reason.startswith(('disc', 'gap')) for _name, reason in rows)
    assert len({name for name, _r in rows}) == len(rows)


def test_home_reason_overrides_and_is_kept_with_the_job(submitted, capsys):
    assert run('--home-only', '--home-reason', 'reads  a disc dump', *OPTS, '--', 'ninja') == 0
    args = submitted[0]
    assert args.count('MML_HOME_REASON=reads a disc dump') == 1
    assert args[args.index('MML_HOME_REASON=reads a disc dump') - 1] == '-e'
    assert 'mjs-submit: home: --home-reason reads a disc dump' in capsys.readouterr().err


@pytest.mark.parametrize('route', ['--code-portable', '--code-only'])
def test_home_reason_is_for_the_home_route_only(submitted, route):
    with pytest.raises(ValueError, match='--home-reason is for the home route only'):
        run(route, '--home-reason', 'x', *OPTS, '--', 'ninja')


def test_home_reason_needs_text(submitted):
    with pytest.raises(ValueError, match='--home-reason requires'):
        run('--home-only', '--home-reason', ' ', *OPTS, '--', 'ninja')


def test_no_snapshot_keeps_home(submitted, capsys, monkeypatch):
    monkeypatch.setattr(runner.codesnap, 'resolve', lambda *a, **kw: None)
    assert run('--home-only', *OPTS, '--', 'make', 'pc-check') == 0
    assert len(submitted) == 1
    assert 'mjs-submit: home: no code-only snapshot for bbbbbbbbbbbb' in capsys.readouterr().err


def test_a_failing_snapshot_lookup_keeps_home(submitted, capsys, monkeypatch):
    # m7-mjsfarmfirst1 r1's home job: codesnap.split_digest raised IndexError on a faked `git ls-tree`; the guard must not crash
    def broken(*a, **kw):
        raise IndexError('list index out of range')
    monkeypatch.setattr(runner.codesnap, 'resolve', broken)
    assert run('--home-only', *OPTS, '--', 'make', 'pc-check') == 0
    assert len(submitted) == 1
    assert 'lookup for bbbbbbbbbbbb failed (IndexError: list index out of range); kept home' in capsys.readouterr().err


def test_mixed_command_goes_home_with_a_split_hint(submitted, capsys):
    assert run('--home-only', *OPTS, '--', 'bash', '-ec', 'make check && make pc-check') == 0
    assert len(submitted) == 1
    err = capsys.readouterr().err
    assert 'mjs-submit: home: make check (' in err
    assert 'mjs-submit: split: the part after make check could run code-portable: make pc-check' in err


def test_parameter_expansion_is_no_split_part(submitted, capsys):
    # m7-mjsfarmfirst1 r1's own home job printed `PIPESTATUS[0]` as a movable part
    assert run('--home-only', *OPTS, '--', 'bash', '-c',
               'make hygiene 2>&1 | tail -n 15; echo hygiene rc=${PIPESTATUS[0]}; ninja') == 0
    hint = next(v for v in capsys.readouterr().err.splitlines() if 'mjs-submit: split:' in v)
    assert 'PIPESTATUS' not in hint and hint.endswith(': ninja (submit it as its own --code-portable job; not split automatically)')


def test_orchestrator_hand_merge_recipe_goes_home(submitted, capsys):
    assert run('--home-only', *OPTS, '--', 'bash', '-ec',
               'make check && make pc-check && make pc && make mergetests-range BASE=x') == 0
    assert 'make pc-check ; make pc' in capsys.readouterr().err


def test_pc_check_is_not_check(submitted):
    assert run('--home-only', *OPTS, '--', 'make', 'pc-check', 'shift-check') == 2


def test_servbot_snapshot_stays_home(submitted, capsys, monkeypatch):
    monkeypatch.setattr(runner, 'servbot_snapshot', lambda: ['-e', 'MML_SERVBOT_TASKS=/x'])
    assert run('--home-only', '--servbot-snapshot', *OPTS, '--', '.venv/bin/python', 'tools/namepreflight.py') == 0
    assert '--servbot-snapshot (gap:' in capsys.readouterr().err


def test_map_is_not_judged(submitted):
    assert runner.main(['--map', 'HEAD', '--home-only', *OPTS, '--', 'ninja']) == 0


def test_dry_run_is_judged_too(submitted):
    assert run('--home-only', '--dry-run', *OPTS, '--', 'ninja') == 2


def test_gate_home_half_without_disc_check_states_a_reason():
    import gate
    plain = gate.run_argv('commit', 'm7-x-r1', SHA, 'tools/routelint.py', 'home')
    assert plain[plain.index('--home-reason') + 1] == gate.HOME_HALF_REASON
    assert '--home-reason' not in gate.run_argv('tip', 'm7-x-r1', SHA, 'make check\nmake hygiene', 'home')
    assert '--home-reason' not in gate.run_argv('tip', 'm7-x-r1', SHA, 'tools/routelint.py', 'code')
