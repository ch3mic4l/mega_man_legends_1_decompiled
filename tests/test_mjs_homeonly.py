"""Home-data routing controls: synthetic inputs and fake submission only, no MJS calls."""
import importlib.util
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
spec = importlib.util.spec_from_file_location('homeonly_runner', ROOT / 'tools/mjs/run.py')
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)
SHA = 'a' * 40
REAL_RECIPE = runner.game_data.recipe  # the fixture stubs it; the reuse test needs the real key


def has_home_path(text):
    # Absolute paths may follow shell quotes, whitespace or an env assignment.
    # A relative source path such as tools/mjs/portable_gte.sh is harmless.
    return bool(re.search(r'(?<![\w./-])/(?:mjs|opt)(?=/|\b)', text)
                or re.search(r'(?<![\w.-])\.\.(?=/|\b)', text))


@pytest.mark.parametrize('text,expected', [
    ('tools/mjs/portable_gte.sh', False),
    ('sh tools/mjs/portable_entry.sh', False),
    ('/mjs/data/mml/disks', True), ('DATA=/mjs', True),
    ('"/opt/mml/entry.sh"', True), ('../disks', True),
    ('tools/../disks', True),
])
def test_home_path_boundaries(text, expected):
    assert has_home_path(text) == expected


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
    # the home route under test, on any host: no published game inputs, so the farm-first guard (m7-mjsfarmfirst1; since
    # m7-dualpath1 it refuses a --home-only run the plain route could take) never refuses
    monkeypatch.setattr(runner.codesnap, 'resolve', lambda *a, **kw: None)
    # (patched at the index, not game_paths, so a test's own recipe/inputs still route it)
    monkeypatch.setattr(runner.game_data, 'recipe', lambda sha: 'synthetic-key')
    monkeypatch.setattr(runner.game_data, 'inputs', lambda key: None)
    # the home route stages the helper's entry scripts (game_scripts) into the store: a synthetic one here
    (tmp_path / 'store').mkdir()
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path / 'store')
    return calls


PIN = runner.game_data.pinned()
PIN_ENV = [f'{var}={name}' for var, name in zip(('MML_DISC', 'MML_EXTRACT', 'MML_TOOLS_BIN_SUM', 'MML_EXPECTED'), PIN)]


def assert_home_entry(args, command):
    """m7-dualpath1fix1: a home job runs the staged verified entry with the pinned names, never the baked one."""
    assert args.count('--home-only') == 1 and '--game-data' not in args and '--portable' in args
    assert args[args.index('--') + 1:] == ['./game/entry.sh', SHA, *command]
    assert '/opt/mml/entry.sh' not in args
    pins = [args[i + 1] for i, v in enumerate(args) if v == '-e' and args[i + 1].startswith(('MML_DISC=', 'MML_EXTRACT=',
                                                                                          'MML_TOOLS_BIN', 'MML_EXPECTED='))]
    assert pins == PIN_ENV
    staged = [Path(args[i + 1]) for i, v in enumerate(args) if v == '--input']
    assert [p.name for p in staged] == ['game', 'game_data.py'] and all(p.exists() for p in staged)


@pytest.mark.parametrize('mode', [[], ['--map']])
@pytest.mark.parametrize('flags', [['--home-only'], ['--home-only', '--home-only'], ['--home-o']])
def test_disc_entry_always_declares_once(submitted, mode, flags):
    assert runner.main([*mode, 'HEAD', *flags, '-d', '-c', '1', '-m', '1G', '-t', '60',
                        '--key', 'synthetic-key', '--', 'true']) == 0
    args = submitted[0]
    assert args[:2] == ['mjs', 'map' if mode else 'run']
    assert_home_entry(args, ['true'])


@pytest.mark.parametrize('flag', ['--home-only', '--home-o', '--home-only=true'])
def test_kind_refuses_home_only_even_without_portable(submitted, flag):
    with pytest.raises(ValueError, match='portable kind refuses --home-only'):
        runner.main(['HEAD', '--kind', 'pc-gte-unit', flag, '--', *runner.portable.GTE_COMMAND])
    assert not submitted


def test_portable_submission_has_no_home_data(submitted, tmp_path, monkeypatch):
    bundle = tmp_path / 'synthetic-bundle'
    monkeypatch.setattr(runner.portable, 'bundle', lambda *a: (bundle, 'b' * 64))
    monkeypatch.setattr(runner.portable, 'submitted', lambda *a: 0)
    assert runner.main(['HEAD', '--kind', 'pc-gte-unit', '--portable', '-d', '-c', '1',
                        '-m', '1G', '-t', '60', '--key', 'synthetic-portable',
                        '--', *runner.portable.GTE_COMMAND]) == 0
    args = submitted[0]
    assert '--portable' in args and '--home-only' not in args
    # --input is a submitting-host path, copied by MJS before the worker runs.
    # A host scratch directory may contain "mjs" without requiring shared data.
    worker_args = [arg for i, arg in enumerate(args)
                   if i == 0 or args[i - 1] != '--input']
    assert args[args.index('--input') + 1] == str(bundle)
    assert not any(has_home_path(str(arg)) for arg in worker_args)
    # The actual named entry, not just its argv, has no shared-data references.
    for script in ('portable_entry.sh', 'portable_gte.sh'):
        assert not has_home_path((ROOT / 'tools/mjs' / script).read_text())


def test_code_only_keeps_its_snapshot_route(submitted, tmp_path, monkeypatch):
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path)
    monkeypatch.setattr(runner.game_data, 'recipe', lambda sha: pytest.fail('unexpected index lookup'))
    # the fixture's lookup finds nothing (home route); the code-only route needs this synthetic revision snapshot found
    monkeypatch.setattr(runner.codesnap, 'resolve', lambda *a, **kw: (tmp_path, 'b' * 64, 'revision'))
    monkeypatch.setattr(runner.code_entry, 'bootstrap', lambda *a: ['synthetic-code-entry'])
    assert runner.main(['HEAD', '--code-only', '--', 'true']) == 0
    assert '--game-data' in submitted[0] and '--home-only' not in submitted[0]
    assert '/opt/mml/entry.sh' not in submitted[0]
    # m7-dualpath1fix1: the code entry verifies the bin it links against the pinned tools name
    assert [v for v in submitted[0] if v.startswith('MML_TOOLS_BIN')] == ['MML_TOOLS_BIN_SUM=' + PIN[2]]


@pytest.mark.parametrize('flags,expected', [([], 'no'), (['--home-only', '--home-reason', 'synthetic'], 'yes'), (['--code-only'], 'no'),
    (['--kind', 'pc-gte-unit', '--portable', '-c', '1', '-m', '1G', '-t', '60', '--key', 'dry'], 'no')])
def test_dry_run_discloses_home_requirement(submitted, capsys, flags, expected, monkeypatch):
    monkeypatch.setattr(runner, 'game_paths', lambda sha: ['synthetic'])
    command = runner.portable.GTE_COMMAND if '--kind' in flags else ['true']
    assert runner.main(['HEAD', *flags, '--dry-run', '--', *command]) == 0
    assert 'home-only=' + expected in capsys.readouterr().out
    assert not submitted


def test_abbreviation_guard_knows_home_only():
    assert '--home-only' in runner.MJS_LONG_OPTIONS
    assert runner.mjs_option('--home-o') == '--home-only'
    assert runner.mjs_option('--ho') == 'ambiguous'  # --host versus --home-only


@pytest.mark.parametrize('mode', [[], ['--map']])
@pytest.mark.parametrize('target', ['check', 'hygiene', 'pc-test', 'pc-test-quick', 'pc-san-test',
                                    'release-check', 'build/us/logo.elf'])
def test_private_image_routes(submitted, tmp_path, monkeypatch, mode, target):
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path)
    paths = [tmp_path / (prefix + '-' + '1' * 64) for prefix in runner.game_data.PREFIXES]
    monkeypatch.setattr(runner.game_data, 'recipe', lambda sha: 'key')
    monkeypatch.setattr(runner.game_data, 'inputs', lambda key: paths)
    for flags in ([], ['--game-data'], ['--game-d', '--game-data']):
        assert runner.main([*mode, 'HEAD', *flags, '--', 'make', target]) == 0
        args = submitted[-1]
        assert args[:2] == ['mjs', 'map' if mode else 'run']
        assert args.count('--game-data') == 1 and '--home-only' not in args
        assert '--portable' in args and '--image' in args
        assert args[args.index('--') + 1:] == ['./game/entry.sh', SHA, 'make', target]
        assert [args[i+1] for i, v in enumerate(args) if v == "--input"][-3:] == list(map(str, [paths[0], paths[1], paths[3]]))
        # m7-dualpath1: the tools tree is not staged, only named so the entry verifies the bin it links
        assert not any("tools-bin-" in args[i+1] for i, v in enumerate(args) if v == "--input")
        assert [v for v in args if v.startswith('MML_TOOLS_BIN')] == ['MML_TOOLS_BIN_SUM=' + paths[2].name]


def test_private_timeout_records_accepted_job(submitted, tmp_path, monkeypatch):
    records = []
    monkeypatch.setattr(runner, 'record_submission', lambda *row: records.append(row))
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path)
    monkeypatch.setattr(runner, 'game_paths', lambda sha: [tmp_path / p for p in runner.game_data.PREFIXES])

    def accepted(args, **kwargs):
        assert kwargs['cwd'] == Path.cwd()
        assert '--game-data' in args and '--input' in args
        assert args[args.index('--priority') + 1] == '2'
        raise subprocess.TimeoutExpired(args, 300, stderr=b'mjs: job 261213-010203-abcdef\n')

    monkeypatch.setattr(runner.subprocess, 'run', accepted)
    assert runner.main(['HEAD', '-d', '-c', '1', '-m', '1G', '-t', '60', '--key', 'synthetic',
                        '--priority', '2', '--', 'true']) == 0
    assert records == [('261213-010203-abcdef', SHA, ['./game/entry.sh', SHA, 'true'])]


def test_merge_entry_inputs_survive_publisher_change(submitted, tmp_path, monkeypatch):
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path)
    folder, module = runner.game_scripts(SHA)
    assert (folder / 'entry.sh').stat().st_mode & 0o111
    monkeypatch.setattr(runner, 'ROOT', tmp_path / 'next-candidate')
    assert runner.game_scripts(SHA) == (folder, module)
    module.write_bytes(b'changed')
    with pytest.raises(ValueError, match='cache mismatch'):
        runner.game_scripts(SHA)


@pytest.mark.parametrize('flag', ['--home-o', '--code-only', '--code-portable'])
def test_private_conflict(submitted, flag):
    with pytest.raises(ValueError, match='--game-data'):
        runner.main(['HEAD', flag, '--game-data', '--', 'true'])
    assert not submitted


@pytest.mark.parametrize('mode', [[], ['--map']])
def test_missing_index_uses_staged_entry(submitted, monkeypatch, capsys, mode):
    monkeypatch.setattr(runner.game_data, 'recipe', lambda sha: 'key')
    monkeypatch.setattr(runner.game_data, 'inputs', lambda key: None)
    assert runner.main([*mode, 'HEAD', '--dry-run', '--game-data', '--', 'make', 'check']) == 0
    preview = capsys.readouterr().out
    assert 'home-only=yes' in preview and 'home route; staged game entry' in preview and '/opt/mml' not in preview
    assert 'game-data=yes' not in preview and not submitted
    assert runner.main([*mode, 'HEAD', '--game-data', '--', 'make', 'check']) == 0
    args, = submitted
    assert_home_entry(args, ['make', 'check'])
    assert capsys.readouterr().err.count('MJS GAP: game inputs missing (key key); fell back to --home-only') == 1


def test_makefile_only_commit_reuses_index(tmp_path, monkeypatch, submitted):
    data = runner.game_data
    for name in [*('disks/' + p for p in data.DISC), 'bin/dumpsxiso']:
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.touch()
    trees = {'before': {'Makefile': 'old'}, 'after': {'Makefile': 'new'}}

    def read(args, **kwargs):
        if args[1] == 'ls-tree':
            return repr([trees[args[3]].get(p) for p in args[5:]]).encode()
        return b'invented pins'

    monkeypatch.setattr(runner.subprocess, 'check_output', read)
    key = REAL_RECIPE('before', tmp_path, tmp_path)
    after = REAL_RECIPE('after', tmp_path, tmp_path)
    assert key == after
    monkeypatch.setattr(data, 'STORE', tmp_path)
    monkeypatch.setattr(data, 'recipe', lambda sha: after)
    monkeypatch.setattr(data, 'inputs', lambda k: [tmp_path / p for p in data.PREFIXES] if k == key else None)
    assert runner.main(['HEAD', '--', 'make', 'check']) == 0
    assert './game/entry.sh' in submitted[-1]


def test_publisher_bootstrap_runs_the_verified_entry(submitted):
    """The bootstrap case: the publisher (game_data.prepare) is a --home-only job with no index; it gets the pinned names."""
    assert runner.main(['HEAD', '--home-only', '--home-reason', 'publisher verifies extracted disc files against home masters',
                        '-d', '-c', '2', '-m', '4G', '-t', '2h', '--key', 'k', '--',
                        '.venv/bin/python', 'tools/mjs/game_data.py', '--produce', 'f' * 64]) == 0
    assert_home_entry(submitted[0], ['.venv/bin/python', 'tools/mjs/game_data.py', '--produce', 'f' * 64])


def test_no_route_reaches_the_baked_entry():
    """The baked /opt/mml/entry.sh (unverified /mjs/data/mml links) is never a job command any more."""
    text = (ROOT / 'tools/mjs/run.py').read_text()
    assert "['/opt/mml/entry.sh'" not in text and '"/opt/mml/entry.sh"' not in text


def test_a_malformed_pin_file_is_refused(tmp_path):
    bad = tmp_path / 'pins.json'
    for data in ('[]', '["disc-x", "extract-x", "tools-bin-x", "expected-x"]',
                 '[' + ', '.join(f'"{p}-{"0" * 64}"' for p in reversed(runner.game_data.PREFIXES)) + ']'):
        bad.write_text(data)
        with pytest.raises(ValueError, match='bad game input pin file'):
            runner.game_data.pinned(bad)
