"""Manifest subsets, capture provenance and ownership of the native replay timeout."""
import json
import math
from pathlib import Path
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
    monkeypatch.setattr(release_check, 'load', lambda: ({'milestones': [{'id': 'a'}]}, []))
    monkeypatch.setattr(replay, 'prepare', lambda a: a.dir)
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
