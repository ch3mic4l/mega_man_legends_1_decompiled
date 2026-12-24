"""Manifest subsets, capture provenance and ownership of the native replay timeout."""
import json
import math
import os
from pathlib import Path
import subprocess
import sys

import pytest

PC = Path(__file__).resolve().parents[1] / 'tools/pc'
sys.path[:0] = [str(PC / 'win'), str(PC)]
import release_check
import release_replay as replay


def test_only_replays_producers_once_in_order():
    entries = [{'id': 'root'}, {'id': 'other'}, {'id': 'card', 'start': 'root'},
               {'id': 'a', 'start': 'card'}, {'id': 'b', 'start': 'card'}]
    assert replay.selected(entries, 'b,a,root') == [entries[i] for i in (0, 2, 3, 4)]
    with pytest.raises(ValueError, match='unknown milestone'):
        replay.selected(entries, 'typo')


def test_missing_side_continues_compare(monkeypatch, tmp_path, capsys):
    entries = [{'id': 'a'}, {'id': 'b'}]
    monkeypatch.setattr(release_check, 'load', lambda: ({'milestones': entries}, []))
    monkeypatch.setattr(release_check, 'revision', lambda: 'test')
    paths = []
    for side in ('linux', 'windows'):
        folder = tmp_path / side
        folder.mkdir()
        paths.append(folder / 'results.json')
        paths[-1].write_text(json.dumps(dict(revision='test', dirty=[],
                                              results=[{**e, 'pass': True} for e in entries])))
        for e in entries:
            (folder / (e['id'] + '.hash')).write_text('{"checkpoints":[{"frame":1}]}')
            if side == 'linux' or e['id'] == 'b':
                (folder / (e['id'] + '.side')).write_text(side)
    assert replay.compare(*paths) == 1
    output = capsys.readouterr().out
    assert 'a | NOT_RUN | windows: missing or wrong capture' in output
    assert 'b | PASS | 1 checkpoints' in output


def test_native_timeout_belongs_to_mjs(monkeypatch, tmp_path):
    monkeypatch.setattr(sys, 'argv', ['release_replay.py', 'windows', '--dir', 'test'])
    monkeypatch.setattr(release_check, 'dirty', lambda: [])
    monkeypatch.setattr(release_check, 'load', lambda **kw: ({'milestones': [{'id': 'a'}]}, []))
    monkeypatch.setattr(replay, 'prepare', lambda a: a.dir)  # a.exe: the default developer exe (no --zip)
    monkeypatch.setenv(replay.SIDE, '')
    monkeypatch.setenv(replay.FOLDER, '')

    def run(doc, args):
        assert math.isinf(args.timeout)
        press = tmp_path / 'route.press'
        return replay.play(['--press-file', str(press), '--chd', 'test.chd'])

    def step(label, folder, commands, **kwargs):
        assert kwargs['limit'] == '30m'
        assert any(r'bin\pc_game.exe' in line for line in commands)
        return 1, ['timed out']

    monkeypatch.setattr(release_check, 'run_local', run)
    monkeypatch.setattr(replay.remote.win, 'step', step)
    assert replay.main() == 1


@pytest.mark.parametrize('scratch', [False, True])
def test_windows_replay_brings_back_the_2_0_card(monkeypatch, tmp_path, scratch):
    # 2.0 saves beside the card it is given: that file comes back, under the name release_check reads
    monkeypatch.setenv(replay.SIDE, 'windows')
    monkeypatch.setenv(replay.FOLDER, 'test')
    given = tmp_path / 'release-run-1-second.mcd'
    seen = {}

    def step(label, folder, commands, *, inputs, outputs, **kwargs):
        seen.update(outputs)
        name = tmp_path.name + '-route'
        assert inputs[f'build/{name}.card1.mcd'] == given and f'--card1 build/{name}.card1.mcd' in commands[-1]
        return 0, []

    monkeypatch.setattr(replay.remote.win, 'step', step)
    replay.play(['--press-file', str(tmp_path / 'route.press'), '--chd', 'test.chd', '--card1', str(given), *['--card1-scratch'] * scratch])
    cards = {target: local for target, local in seen.items() if target.endswith('.mcd')}
    assert cards == ({} if scratch else {f'build/{tmp_path.name}-route.card1-2.0.mcd': tmp_path / 'release-run-1-second-2.0.mcd'})


def test_the_replay_starts_as_a_program_without_yaml(tmp_path):
    # release_check starts the replay like pc_game, by its `env python3` line: a Python without the project's packages
    (tmp_path / 'yaml.py').write_text("raise ModuleNotFoundError('No module named yaml')")
    env = {**os.environ, 'PYTHONPATH': str(tmp_path), replay.SIDE: 'windows', replay.FOLDER: 'test'}
    p = subprocess.run([str(replay.THIS), '--press-file', str(tmp_path / 'not a name.press')], env=env, capture_output=True, text=True, timeout=60)
    assert (p.returncode, p.stderr) == (1, 'release-replay: invalid replay name\n')


def test_zip_exe_is_gated_and_checked(monkeypatch, tmp_path, capsys):
    # m7-winproof1: --zip replays the release zip's own program (Mega Man Legends.exe since m7-rel10name1, staged as pc_game.exe);
    # the archive passes dist.py's gate first
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import test_pc_dist as t
    t.invented_texts.__wrapped__(monkeypatch)
    monkeypatch.setenv('HOME', str(tmp_path / 'builder-home'))
    files = t.windows_files()
    zip_path = t.windows_zip(tmp_path, files)
    exe = replay.from_zip(zip_path, tmp_path / 'scratch')
    assert exe.name == 'pc_game.exe' and exe.read_bytes() == files['Mega Man Legends.exe']
    mtime = exe.stat().st_mtime_ns
    assert replay.from_zip(zip_path, tmp_path / 'scratch') == exe and exe.stat().st_mtime_ns == mtime
    assert 'sha256' in capsys.readouterr().out
    files['Mega Man Legends.exe'] += str(t.dist.ROOT).encode()
    bad = tmp_path / 'bad'
    bad.mkdir()
    with pytest.raises(t.dist.Refusal, match='holds the build path'):
        replay.from_zip(t.windows_zip(bad, files), tmp_path / 'scratch')


@pytest.mark.parametrize('extra, charged', [([], True), (['--no-stage-setup-charge'], False)])
def test_replay_loads_the_charged_manifest_by_default(monkeypatch, extra, charged):
    # m7-winproof1: release_check.run_local's summary reads doc['_charged'] when the charge is on (m7-cdcharge5's default);
    # the replay loads the manifest the same way, so the summary and results.json are written
    monkeypatch.setattr(sys, 'argv', ['release_replay.py', 'linux', '--only', 'boot-title', *extra])
    monkeypatch.setattr(release_check, 'dirty', lambda: [])
    seen = {}

    def run(doc, args):
        seen.update(charged=doc['_charged'], flag=args.stage_setup_charge)
        return 0

    monkeypatch.setattr(release_check, 'run_local', run)
    assert replay.main() == 0
    assert seen['flag'] is charged and isinstance(seen['charged'], list if charged else type(None))
