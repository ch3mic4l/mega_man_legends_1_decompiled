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


# m7-dualpath1fix1: the code-only entry's tools (tools/mjs/code_entry.py) go through the same verified resolver; no default
# /mjs/data/mml/bin link any more. Synthetic trees only.
import code_entry  # noqa: E402


@pytest.fixture
def tools_world(tmp_path):
    source = tree(tmp_path / 'source', {'gcc-2.7.2-psx/cc1': b'synthetic cc1', 'dumpsxiso': b'synthetic tool'})
    store = tmp_path / 'store'
    store.mkdir()
    name = game_data.publish(source, 'tools-bin', store)
    home, work = tmp_path / 'home', tmp_path / 'work'
    work.mkdir()
    return home, work, name, store / name, source


def code_tools(monkeypatch, home, work, env):
    monkeypatch.setattr(game_data, 'MASTERS', home)
    lines = []
    return code_entry.tools_dir({'MJS_INPUTS': str(work), **env}, log=lines.append), lines


def test_code_entry_takes_the_verified_home_bin(tools_world, monkeypatch):
    home, work, name, _copy, source = tools_world
    tree(home / 'bin', {p.relative_to(source).as_posix(): p.read_bytes() for p in source.rglob('*') if p.is_file()})
    found, lines = code_tools(monkeypatch, home, work, {'MML_TOOLS_BIN_SUM': name})
    assert found == home / 'bin' and lines == [f'game-entry: verified {name} at {home / "bin"} (home)']


def test_code_entry_takes_the_staged_copy(tools_world, monkeypatch):
    home, work, name, copy, _source = tools_world
    staged = stage(copy, work)
    found, _lines = code_tools(monkeypatch, home, work, {'MML_TOOLS_BIN': name})
    assert found == staged


@pytest.mark.parametrize('case', ['bad-hash', 'missing', 'no-name', 'bad-name'])
def test_code_entry_tools_gap(tools_world, monkeypatch, case):
    home, work, name, copy, source = tools_world
    env = {'MML_TOOLS_BIN_SUM': name}
    if case == 'bad-hash':
        tree(home / 'bin', {'gcc-2.7.2-psx/cc1': b'tampered cc1', 'dumpsxiso': b'synthetic tool'})
        (stage(copy, work) / 'dumpsxiso').write_bytes(b'tampered')
    elif case == 'no-name':
        env = {}
    elif case == 'bad-name':
        env = {'MML_TOOLS_BIN_SUM': 'disc-' + 'a' * 64}
    found, lines = code_tools(monkeypatch, home, work, env)
    assert found is None and len(lines) == 1 and lines[0].startswith('MJS GAP: no verified tools-bin')


def test_code_entry_has_no_unverified_default():
    text = (ROOT / 'tools/mjs/code_entry.py').read_text()
    assert '/mjs/data/mml/bin' not in text
    assert "tools = tools_dir(os.environ" in text and 'if tools is None:\n        return 2' in text


def test_share_names_match_what_the_publisher_names(tmp_path):
    home = tmp_path / 'home'
    trees = {'disks': DISC, 'extract': {'us/disc/a': b'a'}, 'bin': {'cc1': b'c'}, 'expected': {'x.o': b'o'}}
    for folder, files in trees.items():
        tree(home / folder, files)
    store = tmp_path / 'store'
    store.mkdir()
    published = [game_data.publish(home / game_data.ITEMS[p], p, store) for p in game_data.PREFIXES]
    assert game_data.share_names(home) == published


def test_the_committed_pin_is_well_formed():
    names = game_data.pinned()
    assert [n.rsplit('-', 1)[0] for n in names] == list(game_data.PREFIXES)
