"""Settings that are not ours to write stay as they are through everything a player does (m7-inimsg20afix1, finding 1): the real
launcher's Start, an option switched in the game's Options screen, a key bound on its Key bindings page, and the game's own start.

The 2.0 settings name is a link to a made-up memory card, a link to the 1.0 settings, or the 1.0 name is a link to it. Each way of saving
is first shown to write in a twin folder with a plain file (the control: without it "nothing changed" would prove nothing), then run on
the links, where every name, byte, inode and time of change under the made-up home must be as before and the game must go on.
tests/pc_options_live.c is the player (tests/test_options_live.py); the launcher is build/pc/pc_launcher_demo --player, which makes the
calls pc_main.c makes. Needs `make pc` and the disc."""
import re
import subprocess
import tempfile
from pathlib import Path

import pytest

from test_bindings_page import HELD_OPEN, TITLE
from test_options_live import build, ok, original, play
from test_pc_overlay import BUILD, DISC, DUMMY, ROOT
from test_start_messages import CARD, SAME, UNTOUCHED, changed, stays, tree

DEMO = BUILD / "pc_launcher_demo"
pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DEMO.is_file() or not DISC.is_file(), reason="make pc and the disc first")

OLD_KEYS = ["--option", "controls.scheme=1.0"]         # a player without settings has the 2.0 keys; the scripts below press 1.0's
# the Game page's first row switched (to the side that changes it), the screen left: the options are saved when it closes
OPTION = "title~Return .30 Down Down Z ?options .30 1 .20 {} .20 S ?title .20"
BINDING = TITLE + HELD_OPEN + "Z .10 I .20 =up .20"     # Up gets the key I: saved at once


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return build(tmp_path_factory.mktemp("nowrite"))


def folder(home):
    path = home / "config/mml-pc"
    path.mkdir(parents=True)
    return path


def card_link(home):
    """No settings can be read: the game plays as a new player does."""
    card = home / "cards/made-up.mcd"
    card.parent.mkdir(parents=True)
    card.write_bytes(CARD)
    (folder(home) / "config-2.0.ini").symlink_to(card)
    return stays("it is not a text file", "it is a link")


def link_to_1_0(home, text=original.CONFIG):
    (folder(home) / "config.ini").write_text(text)
    (home / "config/mml-pc/config-2.0.ini").symlink_to("config.ini")
    return SAME


def link_from_1_0(home, text=original.CONFIG):
    (folder(home) / "config-2.0.ini").write_text(text)
    (home / "config/mml-pc/config.ini").symlink_to("config-2.0.ini")
    return SAME


LINKS = {"a link to a made-up card": card_link, "a link to the 1.0 settings": link_to_1_0, "the 1.0 name is a link to the 2.0 file": link_from_1_0}


def settings_tree(home):
    """The made-up home without the data folder, where the game keeps its cards."""
    return {name: what for name, what in tree(home).items() if name and not name.startswith("data")}


@pytest.mark.parametrize("way", ["an option in the Options screen", "a key on the Key bindings page"])
@pytest.mark.parametrize("name", LINKS)
def test_options_and_bindings_write_nothing_through_a_link(game, tmp_path, name, way):
    new = name == "a link to a made-up card"            # that game has no settings: a new player's, with every Game option on
    script = OPTION.format("Left" if new else "Right") if way.startswith("an option") else BINDING
    more = OLD_KEYS if new else []
    # the control: the same game and presses, the settings a plain file (or none): the file is written
    control = tmp_path / "control"
    ok(play(game, control, script, *more, new=new))
    text = (control / "config/mml-pc/config-2.0.ini").read_text()
    if way.startswith("an option"):
        assert re.search(r"^game\.run_and_shoot\s*=\s*" + ("off" if new else "on"), text, re.M), text
    else:
        assert re.search(r"^up\s*=\s*I\s*$", text, re.M), text
    home = tmp_path / "home"
    notice = LINKS[name](home)
    before = settings_tree(home)
    run = ok(play(game, home, script, *more))
    assert f"pc_game: {notice}" in run.errors and "could not be saved" not in run.errors and "were not saved" not in run.errors, run.errors[-900:]
    assert settings_tree(home) == before, changed(before, settings_tree(home))


def launcher(home, script):
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data")}
    p = subprocess.run([str(DEMO), "--player", script], cwd=home, env=env, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0, (p.stdout[-900:], p.stderr[-900:])
    return dict(line.split("=", 1) for line in p.stdout.splitlines() if "=" in line), p.stderr


@pytest.mark.parametrize("name", LINKS)
def test_the_launchers_start_writes_nothing_through_a_link(tmp_path, name):
    new = name == "a link to a made-up card"
    chosen = f"[game]\ndisc={DISC}\n[audio]\nvolume=35\n"
    script = "browse-start" if new else "start"         # without settings the player picks the disc in the built-in file list
    control = tmp_path / "control"
    if new:
        folder(control)
        (control / "config/mml-pc/MML.chd").symlink_to(DISC)
    else:
        (folder(control) / "config-2.0.ini").write_text(chosen)
    got, _ = launcher(control, script)
    assert got["result"] == "Start" and got["open"] == "0" and got["unsaved"] == ""
    assert "recent1=" in (control / "config/mml-pc/config-2.0.ini").read_text()        # Start saved the choice
    home = tmp_path / "home"
    notice = LINKS[name](home) if new else LINKS[name](home, chosen)
    if new:
        (home / "config/mml-pc/MML.chd").symlink_to(DISC)
    before = settings_tree(home)
    got, err = launcher(home, script)
    # one sentence, at the start and above the Start button; Start itself has nothing to add and plays
    assert got["open"] == "1" and got["notice"] == notice and got["shown"] == notice and got["unsaved"] == "" and got["result"] == "Start", got
    assert Path(got["disc"]).resolve() == DISC.resolve() and (new or got["loaded_volume"] == "35")
    assert settings_tree(home) == before, changed(before, settings_tree(home))


def start(home, *args):
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data")}
    return subprocess.run([str(BUILD / "pc_game"), "--play", "--headless", "--no-audio", "--frames", "3", *args], cwd=ROOT, env=env,
                          capture_output=True, text=True, timeout=600)


@pytest.mark.parametrize("name", LINKS)
def test_the_game_starts_and_keeps_every_file(tmp_path, name):
    """Finding 2: the two settings names being one file is no conflict of outputs, in either direction; the game reads the good settings."""
    home = tmp_path / "home"
    new = name == "a link to a made-up card"
    notice = LINKS[name](home) if new else LINKS[name](home, f"[game]\ndisc={DISC}\n[launcher]\nskip=1\n")
    before = settings_tree(home)
    for _ in range(2):
        p = start(home, *(["--chd", str(DISC)] if new else []))         # with the links the disc comes from the settings read through them
        assert p.returncode == 0 and "pc_game: frames 3 reached" in p.stdout, (p.stdout[-600:], p.stderr[-900:])
        assert p.stderr.count(f"pc_game: {notice}") == 1 and UNTOUCHED in p.stderr
        assert settings_tree(home) == before, changed(before, settings_tree(home))
    assert any((home / "data").rglob("*.mcd*")) or any((home / "data").rglob("*card*")), sorted(map(str, (home / "data").rglob("*")))


@pytest.mark.parametrize("which", ["config-2.0.ini", "config.ini"])
@pytest.mark.parametrize("name", ["plain files", "the 1.0 name is a link to the 2.0 file", "a link to the 1.0 settings"])
def test_an_output_that_is_a_settings_file_is_still_refused(name, which):
    """The nearest conflicts that must stay refused: another output of the run named as the 2.0 or the 1.0 settings file, also when the
    two are one file. (An output lies under the program's folder, so the made-up home does too.)"""
    # --audio-wav accepts outputs only under build/, so pytest's tmp_path would test the wrong refusal.
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="start-nowrite-") as directory:
        home = Path(directory)
        text = f"[game]\ndisc={DISC}\n"
        if name == "plain files":
            (folder(home) / "config-2.0.ini").write_text(text)
            (home / "config/mml-pc/config.ini").write_text(text)
        else:
            LINKS[name](home, text)
        before = settings_tree(home)
        p = start(home, "--audio-wav", str(home / "config/mml-pc" / which))
        assert p.returncode == 2 and "frames 3 reached" not in p.stdout, (p.returncode, p.stdout[-400:], p.stderr[-600:])
        if name == "plain files":
            want = "the file is also one of the player settings" if which == "config-2.0.ini" else "the file is also one of the 1.0 player settings"
            assert f"pc_game: setup error: --audio-wav: {want}" in p.stderr, p.stderr[-600:]
        else:       # a link's own name may be refused as a link before the comparison: refused either way, by the output's own check
            assert "pc_game: setup error: --audio-wav: " in p.stderr, p.stderr[-600:]
        assert settings_tree(home) == before
