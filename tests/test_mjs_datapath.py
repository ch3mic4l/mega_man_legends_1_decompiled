"""The job inputs' dual path (m7-dualpath1, user 2026-12-13): tools/mjs/game_data.py resolves each input from the home share
(or its farm mirror) first, then the copy MJS staged from its farm cache; only a verified copy counts. Synthetic trees only, no
disc, no MJS. docs/mjs.md, "Data paths"."""
import hashlib
import os
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import game_data  # noqa: E402


def tree(folder, files):
    for rel, data in files.items():
        (folder / rel).parent.mkdir(parents=True, exist_ok=True)
        (folder / rel).write_bytes(data)
    return folder


DISC = {'us/MEGAMAN_LEGENDS.chd': b'synthetic chd', 'us/MML.bin': b'synthetic bin', 'us/MML.cue': b'synthetic cue'}


@pytest.fixture
def world(tmp_path):
    """(home share, job folder, the published disc name, its staged farm-cache copy): the same synthetic disc files."""
    source = tree(tmp_path / 'source', DISC)
    store = tmp_path / 'store'
    store.mkdir()
    name = game_data.publish(source, 'disc', store)
    home, work = tmp_path / 'home', tmp_path / 'work'
    work.mkdir()
    return home, work, name, store / name


def stage(copy, work):
    """MJS's --input copy of the farm-cache folder into the job folder (by base name)."""
    target = work / copy.name
    for path in sorted(copy.rglob('*')):
        dest = target / path.relative_to(copy)
        if path.is_dir():
            dest.mkdir(parents=True)
        else:
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(path.read_bytes())
    return target


def test_home_only(world):
    home, work, name, _copy = world
    tree(home / 'disks', DISC)
    assert game_data.resolve(name, work, home) == home / 'disks'


def test_farm_only(world):
    home, work, name, copy = world
    staged = stage(copy, work)
    assert game_data.resolve(name, work, home) == staged


def test_both_takes_home_first(world):
    home, work, name, copy = world
    tree(home / 'disks', DISC)
    stage(copy, work)
    lines = []
    assert game_data.resolve(name, work, home, log=lines.append) == home / 'disks'
    assert lines == [f'game-entry: verified {name} at {home / "disks"} (home)']


def test_neither_is_a_gap(world):
    home, work, name, _copy = world
    with pytest.raises(LookupError) as error:
        game_data.resolve(name, work, home)
    assert str(error.value).startswith('MJS GAP: no verified disc at ')
    assert f'{home / "disks"} (missing)' in str(error.value) and f'{work / name} (missing)' in str(error.value)


def test_farm_copy_with_a_bad_hash_is_refused(world):
    home, work, name, copy = world
    staged = stage(copy, work)
    (staged / 'us/MML.cue').write_bytes(b'tampered cue')
    with pytest.raises(LookupError) as error:
        game_data.resolve(name, work, home)
    assert 'MJS GAP: no verified disc' in str(error.value) and 'manifest mismatch' in str(error.value)


def test_a_bad_home_copy_falls_through_to_the_farm_copy(world):
    home, work, name, copy = world
    tree(home / 'disks', {**DISC, 'us/MML.cue': b'other cue'})
    staged = stage(copy, work)
    assert game_data.resolve(name, work, home) == staged


def test_an_extra_home_file_does_not_verify(world):
    home, work, name, _copy = world
    tree(home / 'disks', {**DISC, 'us/extra': b'x'})
    with pytest.raises(LookupError, match='digest differs'):
        game_data.resolve(name, work, home)


def test_tools_links_hash_as_their_flattened_copy(tmp_path):
    # the share's bin holds MinGW aliases (links inside the tree); its published tools-bin copy is flattened (stage_tools)
    share = tree(tmp_path / 'home/bin', {'mingw/usr/bin/gcc-real': b'compiler', 'gcc-2.7.2-psx/cc1': b'cc1'})
    os.symlink('gcc-real', share / 'mingw/usr/bin/x86_64-w64-mingw32-gcc')
    os.symlink('mingw/usr', share / 'usr-alias')
    flat = tmp_path / 'flat'
    game_data.stage_tools(share, flat)
    store = tmp_path / 'store'
    store.mkdir()
    name = game_data.publish(flat, 'tools-bin', store)
    assert game_data.tree_manifest(share) == game_data.manifest(store / name)[:]
    assert game_data.resolve(name, tmp_path / 'work', tmp_path / 'home') == share


def test_a_link_out_of_the_tree_does_not_verify(tmp_path):
    share = tree(tmp_path / 'home/bin', {'a': b'a'})
    tree(tmp_path / 'outside', {'secret': b's'})
    os.symlink(tmp_path / 'outside/secret', share / 'b')
    name = 'tools-bin-' + hashlib.sha256(b'whatever').hexdigest()
    with pytest.raises(LookupError, match='link leaves the tree'):
        game_data.resolve(name, tmp_path / 'work', tmp_path / 'home')


def test_link_free_tree_manifest_is_manifest(world):
    _home, _work, _name, copy = world
    assert game_data.tree_manifest(copy) == game_data.manifest(copy)


def test_cli_prints_paths_or_a_gap(world, capsys):
    home, work, name, copy = world
    stage(copy, work)
    assert game_data.resolve_main([name], work, home) == 0
    out, err = capsys.readouterr()
    assert out == f'{work / name}\n' and '(farm copy)' in err
    assert game_data.resolve_main(['disc-' + 'e' * 64], work, home) == 2
    out, err = capsys.readouterr()
    assert out == '' and err.startswith('MJS GAP: no verified disc at ')
    assert game_data.resolve_main(['bogus'], work, home) == 2
    assert capsys.readouterr().err.startswith('MJS GAP: invalid game input name')


def test_entry_resolves_every_input_and_links_the_results():
    text = (ROOT / 'tools/mjs/game/entry.sh').read_text()
    assert 'game_data.py" --resolve "${names[@]}" --work "$inputs") || exit 2' in text
    for link in ('ln -s "$bin_dir" bin', 'ln -s "$disc_dir" disks', 'cp -R "$extract_dir" "$scratch/extract"',
                 'export MML_EXPECTED_MASTER="$expected_dir"'):
        assert link in text
    assert 'ln -s /mjs/data/mml/bin bin' not in text  # no unverified tools link left


def test_run_passes_the_tools_name(monkeypatch, tmp_path):
    import importlib.util
    spec = importlib.util.spec_from_file_location('dualpath_runner', ROOT / 'tools/mjs/run.py')
    runner = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(runner)
    names = [tmp_path / f'{p}-{c * 64}' for p, c in zip(game_data.PREFIXES, 'abcd')]
    monkeypatch.setattr(runner, 'game_paths', lambda sha: names)
    monkeypatch.setattr(runner, 'game_scripts', lambda sha: (tmp_path / 'game', tmp_path / 'game_data.py'))
    options = runner.game_options('f' * 40)
    assert options[options.index('MML_TOOLS_BIN_SUM=' + names[2].name) - 1] == '-e'
    assert str(names[2]) not in options  # named for verification, not staged
