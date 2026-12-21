"""The farm-first guard of tools/mjs/run.py (m7-mjsfarmfirst1; user FARMFIRST-1211; m7-dualpath1, user 2026-12-13: the disc and
tools are on the farm too, so an explicit --home-only run is refused with the plain-route line unless a row with another reason,
--home-reason or missing game inputs keeps it home): synthetic commands and a fake submit only, no MJS calls, no disc.
docs/mjs.md, "Farm-first check"."""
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
GAME = [Path(f'/mjs/runs/mml-gamedata/{p}-{c * 64}') for p, c in zip(('disc', 'extract', 'tools-bin', 'expected'), 'abcd')]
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
    monkeypatch.setattr(runner, 'game_paths', lambda sha: GAME)
    # the submission record (tools/commitorder.py) runs git through the faked subprocess.run: keep it out of `calls`
    monkeypatch.setattr(runner, 'record_submission', lambda *a: None)
    # m7-dualpath1fix1: the home route stages its entry scripts into the game store: a private one (farm hosts have no
    # /mjs/runs/mml-gamedata, and a test never writes the real store)
    (tmp_path / 'store').mkdir()
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path / 'store')
    return calls


def run(*argv):
    return runner.main(['HEAD', *argv])


PLAIN = ".venv/bin/python tools/mjs/run.py HEAD -d -c 4 -m 8G -t 1h -n mml-x-lint --key mml-x-lint-k --priority 40 -- "


def refused_line(err):
    assert 'farm-first: refused, nothing submitted' in err
    return next(v.strip() for v in err.splitlines() if v.strip().startswith('.venv/bin/python tools/mjs/run.py HEAD'))


def test_refuses_disc_free_home_command_when_game_inputs_exist(submitted, capsys):
    # subrec137 pccheck2's form: `make -j4; make pc-check`
    assert run('--home-only', *OPTS, '--', 'bash', '-ec', 'make -j4; make pc-check') == 2
    assert submitted == []  # nothing submitted
    err = capsys.readouterr().err
    assert 'farm-first: refused, nothing submitted' in err
    assert refused_line(err) == PLAIN + "bash -ec 'make -j4; make pc-check'"


def test_implicit_route_is_private(submitted, capsys, monkeypatch):
    assert run("--dry-run", *OPTS, "--", "make", "check") == 0
    assert submitted == [] and "home-only=no game-data=yes" in capsys.readouterr().out


def test_other_options_are_kept(submitted, capsys):
    assert run('--home-only', *OPTS, '-e', 'X=1', '--', 'ninja') == 2
    assert refused_line(capsys.readouterr().err) == PLAIN.replace(' --priority', ' -e X=1 --priority') + 'ninja'


@pytest.mark.parametrize('command', [
    'nice make check', 'make -j8 disc', 'make extract', 'make hygiene', 'make pc-test-quick', 'nice -n 19 make pc-san-test',
    'set -o pipefail; make mergetests-range BASE=abc', 'make pc-data', 'ls disks/us', 'cat extract/disc.xml',
    '.venv/bin/python tools/mjs/codesnap.py verify-split --rev X', 'bash tools/orch/mjs_checks.sh gate X',
    '.venv/bin/python tools/pc/untested_functional.py --check', '.venv/bin/python tools/mjs/sanparts.py disc',
])
def test_disc_rows_are_dropped(submitted, capsys, command):
    # m7-dualpath1: these rows kept a job home only because the disc or tools were home-only; the plain route runs them
    assert run('--home-only', *OPTS, '--', 'bash', '-ec', command) == 2
    assert submitted == [] and refused_line(capsys.readouterr().err).startswith(PLAIN)


@pytest.mark.parametrize('command', [
    '.venv/bin/python tools/permute_farm.py --mjs-worker /mjs/runs/mml-permute/x',
    '.venv/bin/python tools/pc/functest_mjs.py --build /r --rev X --san',
    '.venv/bin/python tools/pc/pc_farm_build.py --mjs-worker /r',
])
def test_kept_row_goes_home(submitted, capsys, command):
    assert run('--home-only', *OPTS, '--', 'bash', '-ec', command) == 0
    assert len(submitted) == 1 and submitted[0].count('--home-only') == 1
    assert 'mjs-submit: home: caller-routed worker (' in capsys.readouterr().err


@pytest.mark.parametrize('action', ['produce', 'produce-split'])
def test_snapshot_home(submitted, capsys, action):
    assert run('--home-only', *OPTS, '--', '.venv/bin/python', 'tools/mjs/codesnap.py', action, '--rev', SHA) == 0
    assert len(submitted) == 1 and submitted[0].count('--home-only') == 1
    assert '--game-data' not in submitted[0]
    assert 'home: codesnap produce (gap: publishes to /mjs/runs' in capsys.readouterr().err


@pytest.mark.parametrize('action', ['produce', 'produce-split'])
@pytest.mark.parametrize('route', [[], ['--game-data'], ['--code-portable'], ['--code-only']])
def test_snapshot_refused(submitted, capsys, action, route):
    command = f'make expected && .venv/bin/python tools/mjs/codesnap.py {action} --rev {SHA}'
    assert run(*route, *OPTS, '--', 'bash', '-ec', command) == 2
    assert submitted == []
    err = capsys.readouterr().err
    assert '--game-data refused' in err and 'Use --home-only' in err


def test_snapshot_dry_run_with_revision_first(submitted):
    assert run('--game-data', '--dry-run', *OPTS, '--', 'tools/mjs/codesnap.py', '--rev', SHA, 'produce') == 2


def test_worker_can_still_request_game_data(submitted, capsys):
    assert run('--game-data', '--dry-run', *OPTS, '--', 'tools/permute_farm.py', '--mjs-worker', '/r') == 0
    assert 'home-only=no game-data=yes' in capsys.readouterr().out


def test_logo_row_is_dropped(submitted, capsys, tmp_path):
    (tmp_path / 'src/logo').mkdir(parents=True)
    (tmp_path / 'src/logo/logo.c').write_text('void func_80012345(void) {}\n')
    assert run('--home-only', *OPTS, '--', 'tools/diff.py', 'func_80012345') == 2
    assert 'mjs-submit: home: LOGO (' not in capsys.readouterr().err


def test_every_row_has_a_reason():
    import farmfirst
    rows = [r[0::2] for r in farmfirst.HOME_TARGETS + farmfirst.HOME_PATTERNS + farmfirst.FALLBACK_PATTERNS]
    assert rows and all(reason.startswith('gap') for _name, reason in rows)  # no row is kept for the data's place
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


def test_no_game_inputs_keeps_home(submitted, capsys, monkeypatch):
    monkeypatch.setattr(runner, 'game_paths', lambda sha: None)
    assert run('--home-only', *OPTS, '--', 'make', 'pc-check') == 0
    assert len(submitted) == 1
    assert 'mjs-submit: home: no published game inputs for bbbbbbbbbbbb' in capsys.readouterr().err


def test_a_failing_game_input_lookup_keeps_home(submitted, capsys, monkeypatch):
    def broken(*a, **kw):
        raise IndexError('list index out of range')
    monkeypatch.setattr(runner, 'game_paths', broken)
    assert run('--home-only', *OPTS, '--', 'make', 'pc-check') == 0
    assert len(submitted) == 1
    assert 'lookup for bbbbbbbbbbbb failed (IndexError: list index out of range); kept home' in capsys.readouterr().err


def test_mixed_command_goes_home_with_a_split_hint(submitted, capsys):
    assert run('--home-only', *OPTS, '--', 'bash', '-ec',
               'tools/permute_farm.py --mjs-worker /r && echo x=${PIPESTATUS[0]}; make pc-check') == 0
    assert len(submitted) == 1
    err = capsys.readouterr().err
    assert 'mjs-submit: home: caller-routed worker (' in err
    hint = next(v for v in err.splitlines() if 'mjs-submit: split:' in v)
    assert 'PIPESTATUS' not in hint
    assert hint.endswith('could run on the plain route: make pc-check (submit it as its own job without --home-only; '
                         'not split automatically)')


def test_pc_check_is_not_check(submitted):
    assert run('--home-only', *OPTS, '--', 'make', 'pc-check', 'shift-check') == 2


def test_servbot_snapshot_is_kept_on_the_plain_line(submitted, capsys, monkeypatch):
    monkeypatch.setattr(runner, 'servbot_snapshot', lambda: ['-e', 'MML_SERVBOT_TASKS=/x'])
    assert run('--home-only', '--servbot-snapshot', *OPTS, '--', '.venv/bin/python', 'tools/namepreflight.py') == 2
    line = refused_line(capsys.readouterr().err)
    assert line == PLAIN.replace(' -- ', ' --servbot-snapshot -- ') + '.venv/bin/python tools/namepreflight.py'


def test_map_is_not_judged(submitted):
    assert runner.main(['--map', 'HEAD', '--home-only', *OPTS, '--', 'ninja']) == 0


def test_dry_run_is_judged_too(submitted):
    assert run('--home-only', '--dry-run', *OPTS, '--', 'ninja') == 2


def test_gate_home_half_uses_private_inputs():
    import gate
    plain = gate.run_argv('commit', 'm7-x-r1', SHA, 'tools/routelint.py', 'home')
    assert "--game-data" in plain and "--home-reason" not in plain
    assert '--home-reason' not in gate.run_argv('tip', 'm7-x-r1', SHA, 'make check\nmake hygiene', 'home')
    assert '--home-reason' not in gate.run_argv('tip', 'm7-x-r1', SHA, 'tools/routelint.py', 'code')
