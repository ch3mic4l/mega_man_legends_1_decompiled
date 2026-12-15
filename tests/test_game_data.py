"""F79 producer and entry controls, invented inputs only."""
import os
from pathlib import Path
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/mjs'))
import game_data as game


@pytest.mark.parametrize('prefix', game.PREFIXES)
def test_publish_once_and_check_content(tmp_path, prefix):
    source = tmp_path / 'source'
    source.mkdir()
    payload = source / 'invented'
    payload.write_bytes(b'one')
    name = game.publish(source, prefix, tmp_path)
    path = tmp_path / name
    stamp = path.stat().st_ino
    assert game.publish(source, prefix, tmp_path) == name
    assert path.stat().st_ino == stamp
    payload.write_bytes(b'two')
    other = game.publish(source, prefix, tmp_path)
    assert other != name
    game.verify(path, name)
    assert not (path / 'invented').stat().st_mode & 0o222
    (path / 'extra').write_bytes(b'unlisted')
    with pytest.raises(ValueError, match='manifest mismatch'):
        game.verify(path, name)
    (path / 'extra').unlink()
    (path / 'SHA256SUMS').chmod(0o644)
    (path / 'SHA256SUMS').write_text('invented')
    with pytest.raises(ValueError, match='manifest mismatch'):
        game.verify(path, name)
    (source / 'link').symlink_to(payload)
    with pytest.raises(ValueError, match='plain files'):
        game.publish(source, prefix, tmp_path)


def test_recipe_changes(tmp_path, monkeypatch):
    (tmp_path / 'extract/us').mkdir(parents=True)
    (tmp_path / 'expected').mkdir()
    for name in [*('disks/' + path for path in game.DISC), 'bin/dumpsxiso']:
        p = tmp_path / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(b'first')
    monkeypatch.setattr(game.subprocess, 'check_output', lambda args, **kw: args[3].encode())
    assert set(game.EXTRACT_INPUTS) == {'config/disc.us.yaml', 'tools/disc/verify.py', 'tools/mkpsxiso'}
    one = game.recipe('A', tmp_path, tmp_path)
    (tmp_path / 'Makefile').write_text('unrelated change')
    (tmp_path / 'bin/other').touch()
    assert one == game.recipe('A', tmp_path, tmp_path)
    assert one != game.recipe('B', tmp_path, tmp_path)
    (tmp_path / 'disks' / game.DISC[0]).write_bytes(b'changed')
    assert one != game.recipe('A', tmp_path, tmp_path)


def test_warm_prepare_submits_nothing(tmp_path, monkeypatch):
    monkeypatch.setattr(game, 'STORE', tmp_path)
    monkeypatch.setattr(game.subprocess, 'check_output', lambda *a, **kw: 'a' * 40)
    monkeypatch.setattr(game, 'recipe', lambda sha: 'key')
    monkeypatch.setattr(game, 'inputs', lambda key: [tmp_path / 'a', tmp_path / 'b'])
    monkeypatch.setattr(game.subprocess, 'call', lambda *a, **kw: pytest.fail('unexpected submit'))
    assert game.prepare('HEAD') == 0


def test_checked_bootstrap_is_home_only(tmp_path, monkeypatch):
    calls = []
    monkeypatch.setattr(game, 'STORE', tmp_path)
    monkeypatch.setattr(game.subprocess, 'check_output', lambda *a, **kw: 'a' * 40)
    monkeypatch.setattr(game, 'recipe', lambda sha: 'b' * 64)
    monkeypatch.setattr(game, 'inputs', lambda key: None)
    monkeypatch.setattr(game.subprocess, 'call', lambda argv, **kw: calls.append(argv) or 0)
    assert game.prepare('HEAD', 50, check_first=True) == 0
    argv, = calls
    assert '--home-only' in argv and '--game-data' not in argv
    assert argv[argv.index('--priority') + 1] == '50'
    assert argv[-2:] == ['--produce', 'b' * 64]
    assert 'make check && exec "$@"' in argv


def test_tool_aliases_become_plain_files(tmp_path):
    source = tmp_path / 'bin'
    headers = source / 'headers'
    headers.mkdir(parents=True)
    (headers / 'sample').write_text('invented')
    (source / 'include').symlink_to('headers')
    (source / 'alias').symlink_to('headers/sample')
    dest = tmp_path / 'staged'
    game.stage_tools(source, dest)
    assert (dest / 'include/sample').read_text() == (dest / 'alias').read_text() == 'invented'
    assert game.manifest(dest).count(b'\n') == 3
    (source / 'escape').symlink_to(dest / 'alias')
    with pytest.raises(ValueError, match='invalid tools alias'):
        game.stage_tools(source, tmp_path / 'unsafe')


def test_next_producer_cleans_only_abandoned_payload(tmp_path, monkeypatch):
    stale = tmp_path / 'tmpabandoned'
    payload = stale / ('extract-' + 'a' * 64)
    payload.mkdir(parents=True)
    (payload / 'partial').touch()
    payload.chmod(0o555)
    other = tmp_path / 'tmpactive' / 'entry'
    other.mkdir(parents=True)
    link = tmp_path / 'tmplink'
    link.symlink_to(other)
    monkeypatch.setattr(game, 'publish_inputs', lambda key, store: None)
    game.produce('key', tmp_path)
    assert not stale.exists()
    assert other.exists() and link.is_symlink()


def test_game_entry_functest_build_rerun_safe(tmp_path):
    """A requeued --game-data functest build into an existing job folder must not fail mkdir under set -e."""
    entry = Path(__file__).resolve().parents[1] / 'tools/mjs/game/entry.sh'
    text = entry.read_text()
    assert subprocess.run(['bash', '-n', str(entry)], capture_output=True, text=True).returncode == 0
    root_block = text.split('exec setpriv', 1)[0]
    assert 'mkdir -p functest-build' in root_block
    assert '\n        mkdir functest-build\n' not in root_block
    work = tmp_path / 'work'
    (work / 'functest-build').mkdir(parents=True)
    scratch = tmp_path / 'scratch'
    scratch.mkdir()
    env = dict(os.environ, MJS_CPUS='1', TMPDIR=str(scratch), GAME_WORK=str(work))
    res = subprocess.run(
        ['bash', str(entry), 'a' * 40, '.venv/bin/python', 'tools/pc/functest_mjs.py', '--build',
         '/mjs/runs/mml-functest/build-' + 'a' * 24],
        cwd=work, env=env, capture_output=True, text=True,
    )
    assert 'File exists' not in res.stderr and 'cannot create directory' not in res.stderr
