"""`tools/mjs/run.py --gpu` (m7-gpujobs20a): the job on the home graphics card. Synthetic inputs and fake submission, no MJS calls;
the staged entry itself is run for its input checks."""
import os
from pathlib import Path
import shutil
import subprocess

import pytest

from test_mjs_homeonly import PIN_ENV, SHA, runner, submitted  # noqa: F401

ROOT = Path(__file__).resolve().parents[1]
GOOD = ['--gpu', '-d', '-c', '4', '-m', '8G', '-t', '30m', '--key', 'k']


@pytest.fixture
def gpu(submitted, monkeypatch):  # noqa: F811
    monkeypatch.setattr(runner, 'gpu_image_tag', lambda: 'synthetic-gpu-image')
    return submitted


def mjs_calls(calls):
    return [c for c in calls if c[:1] == ['mjs']]


def test_the_job(gpu):
    assert runner.main(['HEAD', *GOOD, '--', 'make', 'x']) == 0
    args, = mjs_calls(gpu)
    at = args.index('--')
    assert args[:4] == ['mjs', 'run', '--image', 'synthetic-gpu-image']
    assert args[:at].count('--gpu') == 1 and '--game-data' in args[:at]
    assert '--portable' not in args and '--home-only' not in args
    assert args[at + 1:] == ['bash', '-c', runner.GPU_BOOTSTRAP, 'gpu-entry', SHA, 'make', 'x']


def test_the_inputs_are_the_home_routes(gpu):
    """Nothing the home route checks is missing here: the same entry scripts and the same pinned names."""
    home = runner.home_inputs()
    assert runner.main(['HEAD', *GOOD, '--', 'true']) == 0
    args, = mjs_calls(gpu)
    text = '\0'.join(args)
    assert home[0] == '--portable' and '\0'.join(home[1:]) in text
    assert [args[i + 1] for i, v in enumerate(args) if v == '-e' and args[i + 1] in PIN_ENV] == PIN_ENV
    assert '/opt/mml/entry.sh' not in args


@pytest.mark.parametrize('extra', [['--portable'], ['--home-only'], ['--game-data'], ['--when', 'farm-open'], ['--when=farm-open'],
                                   ['--input', 'x'], ['--porta'], ['--code-only'], ['--code-portable'], ['--kind', 'commit'],
                                   ['--home-reason', 'x']])
def test_the_farm_routes_are_refused(gpu, extra):
    with pytest.raises(ValueError, match='--gpu'):
        runner.main(['HEAD', *GOOD, *extra, '--', 'true'])
    assert mjs_calls(gpu) == []


@pytest.mark.parametrize('options', [
    ['--gpu', '-c', '4', '-m', '8G'],                                           # no time limit
    ['--gpu', '-c', '9', '-m', '8G', '-t', '5m'], ['--gpu', '-c', '0', '-t', '5m'], ['--gpu', '-t', '5m'],
    [*GOOD, '--gpu'], ['--gpu=1', *GOOD[1:]], ['--map', *GOOD],
    [*GOOD, '--host', 'x'], [*GOOD, '--image', 'x'], [*GOOD, '--os', 'windows'], [*GOOD, '-C', '/mjs'], [*GOOD, '--post', 'x'],
    *([*GOOD, '-e', name + '=x'] for name in ('MML_DISC', 'MML_EXTRACT', 'MML_EXPECTED', 'MML_TOOLS_BIN_SUM', 'MML_GAME_DISKS', 'GAME_WORK',
                                              'MML_CARD', 'MML_CARD_LEDGER')),
    [*GOOD, '--env=MML_DISC=x'],
])
def test_what_else_is_refused(gpu, options):
    mode, options = (options[:1], options[1:]) if options[0] == '--map' else ([], options)
    with pytest.raises(ValueError, match='--gpu'):
        runner.main([*mode, 'HEAD', *options, '--', 'true'])
    assert mjs_calls(gpu) == []


@pytest.mark.parametrize('option, name', [('--vk-kit', 'tools-vkkit-'), ('--fsr-kit', 'tools-fsrkit-')])
def test_a_kept_kit_is_refused_and_not_dropped(gpu, option, name, tmp_path, monkeypatch):
    (tmp_path / (name + '0' * 16)).mkdir()
    monkeypatch.setattr(runner.game_data, 'STORE', tmp_path)
    with pytest.raises(ValueError, match=f'--gpu refuses {option}'):
        runner.main(['HEAD', *GOOD, option, name + '0' * 16, '--', 'true'])
    assert mjs_calls(gpu) == []


def test_an_own_variable_passes(gpu):
    assert runner.main(['HEAD', *GOOD, '-e', 'V14_GPU=1', '--', 'true']) == 0
    assert 'V14_GPU=1' in mjs_calls(gpu)[0]


def test_dry_run_submits_nothing(gpu, capsys):
    assert runner.main(['HEAD', '--dry-run', *GOOD, '--', 'true']) == 0
    assert mjs_calls(gpu) == [] and 'gpu=yes' in capsys.readouterr().out


def test_a_refused_submission_is_not_sent_again(gpu, monkeypatch):
    """The user can switch the card off at any time: MJS's answer is passed on, once."""
    real = runner.subprocess.run

    def refuse(args, **kw):
        done = real(args, **kw)
        return subprocess.CompletedProcess(args, 1, '') if args[:1] == ['mjs'] else done
    monkeypatch.setattr(runner.subprocess, 'run', refuse)
    assert runner.main(['HEAD', *GOOD, '--', 'true']) == 1
    assert len(mjs_calls(gpu)) == 1


def test_other_images_do_not_change(monkeypatch):
    """The hidden screen is a layer of its own: the farm's and every other job's image tag does not depend on it."""
    one, own = runner.image_tag(), runner.gpu_image_tag()
    real = Path.read_bytes
    monkeypatch.setattr(Path, 'read_bytes', lambda p: real(p) + (b'# x' if p.name == 'Containerfile.gpu' else b''))
    assert runner.image_tag() == one and runner.gpu_image_tag() != own


@pytest.mark.parametrize('var', ['MML_DISC', 'MML_EXTRACT', 'MML_EXPECTED', 'MML_TOOLS_BIN_SUM'])
def test_the_entry_refuses_an_unverified_input(tmp_path, var):
    """The real staged entry, started the GPU job's way from another folder: a name no verified folder has ends the job before CMD."""
    work, here = tmp_path / 'work', tmp_path / 'cwd'
    here.mkdir()
    shutil.copytree(ROOT / 'tools/mjs/game', work / 'game')
    shutil.copy(ROOT / 'tools/mjs/game_data.py', work)
    env = {**os.environ, **dict(p.split('=', 1) for p in PIN_ENV), var: var.lower() + '-planted', 'MJS_INPUTS': str(work),
           'MJS_SCRATCH': str(tmp_path), 'TMPDIR': str(tmp_path), 'MJS_CPUS': '1'}
    p = subprocess.run(['bash', '-c', runner.GPU_BOOTSTRAP, 'gpu-entry', SHA, 'touch', str(tmp_path / 'ran')], cwd=here, env=env,
                       capture_output=True, text=True, timeout=120)
    assert p.returncode != 0 and not (tmp_path / 'ran').exists()
    assert 'MJS GAP' in p.stdout + p.stderr, p.stdout + p.stderr
