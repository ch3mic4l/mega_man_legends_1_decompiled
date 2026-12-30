"""Browse for a memory card in the launcher (page "Memory cards"), and a card from an emulator through it into the game.

The launcher is the built one, driven as a player drives it (pc_launcher_demo --player steps:..., the built-in file list): by mouse,
by Tab and Enter, by a gamepad's d-pad. What it says under each field is what the game's card host will do at the start
(src/pc/card/card_look.c; pc_cardtest holds the twin of the two). The cards are made here: a raw 131,072-byte image, also in the
layout DuckStation formats a card to (docs/pc-card.md, "Cards from an emulator"), under the names it gives a per-game card.

Needs build/pc/pc_launcher_demo; the last part needs build/pc/pc_game and the disc too. CARD_BROWSE_REQUIRED=1 (the task's own
job) makes a missing program or disc a failure instead of a skip.
"""
import hashlib
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import original  # noqa: E402

BUILD = ROOT / "build/pc"
DEMO = BUILD / "pc_launcher_demo"
GAME = BUILD / "pc_game"
DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
REQUIRED = os.environ.get("CARD_BROWSE_REQUIRED") == "1"
SIZE, BLOCK, FRAME = 131072, 8192, 128
US = "BASLUS-00603-DASH00"
# a per-game card as DuckStation names it (the game's title, "_" and the slot from 1) and a folder with what a path can hold
DUCK = "Mega Man Legends (USA)_1.mcd"
DUCK20 = "Mega Man Legends (USA)_1-2.0.mcd"
FOLDER = "Spiele [PS1] é 日本"


def need(*paths):
    missing = [str(p) for p in paths if not p.exists()]
    if missing and REQUIRED:
        pytest.fail("missing: " + ", ".join(missing))
    if missing:
        pytest.skip("missing: " + ", ".join(missing))


def seal(frame):
    x = 0
    for b in frame[:FRAME - 1]:
        x ^= b
    frame[FRAME - 1] = x
    return bytes(frame)


def card(names=(), duck=False):
    """A formatted card with one one-block file per name. duck: as DuckStation formats one (every byte 0xFF first; the header frame; 15
    free directory frames; 20 broken-sector frames of 0xFFFFFFFF; zeros to frame 62; the header again in frame 63; the blocks stay 0xFF)."""
    img = bytearray(b"\xff" * SIZE if duck else bytes(SIZE))
    head = bytearray(FRAME)
    head[0:2] = b"MC"
    img[0:FRAME] = seal(head)
    for k in range(1, 16):
        f = bytearray(FRAME)
        f[0] = 0xA0
        f[8:10] = b"\xff\xff"
        if k <= len(names):
            f[0] = 0x51
            f[4:8] = BLOCK.to_bytes(4, "little")
            f[10:10 + len(names[k - 1])] = names[k - 1].encode()
        img[k * FRAME:(k + 1) * FRAME] = seal(f)
    for k in range(16, 36):
        f = bytearray(FRAME)
        f[0:4] = b"\xff" * 4
        f[8:10] = b"\xff\xff"
        img[k * FRAME:(k + 1) * FRAME] = seal(f)
    img[36 * FRAME:63 * FRAME] = bytes(27 * FRAME)
    img[63 * FRAME:64 * FRAME] = img[0:FRAME]
    return bytes(img)


def duck_layout(ours):
    """The files of a card of ours on a card as DuckStation formats one: the directory frames, and the blocks that are in use."""
    img = bytearray(card(duck=True))
    img[FRAME:16 * FRAME] = ours[FRAME:16 * FRAME]
    for k in range(1, 16):
        if ours[k * FRAME] in (0x51, 0x52, 0x53):
            img[k * BLOCK:(k + 1) * BLOCK] = ours[k * BLOCK:(k + 1) * BLOCK]
    return bytes(img)


def tree(top):
    """{relative name: sha1} of every file under `top` (a link: where it leads)"""
    out = {}
    for p in sorted(top.rglob("*")):
        if p.is_symlink():
            out[str(p.relative_to(top))] = "-> " + os.readlink(p)
        elif p.is_file():
            out[str(p.relative_to(top))] = hashlib.sha1(p.read_bytes()).hexdigest()
    return out


def home_of(tmp_path, settings=""):
    """A player's folders: HOME/config/mml-pc holds the settings (1.0's ways of play, tools/pc/original.py), HOME/config/FOLDER the cards."""
    home = tmp_path / "home"
    (home / "config/mml-pc").mkdir(parents=True)
    (home / "config" / FOLDER).mkdir()
    (home / "config/mml-pc/config-2.0.ini").write_text(settings + original.CONFIG)
    return home, home / "config" / FOLDER


def launcher(home, steps, nav="mouse", picks=(), typed="", used="1"):
    """One walk through the launcher's window. {key: value} of what the demo prints; the walk must have reached its end."""
    env = {**os.environ, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software", "HOME": str(home),
           "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "MML_LAUNCHER_TEST_NAV": nav,
           "MML_LAUNCHER_TEST_PICK": "\n".join(picks), "MML_LAUNCHER_TEST_TYPE": typed, "MML_LAUNCHER_TEST_USED": used}
    p = subprocess.run([str(DEMO), "--player", "steps:" + steps], cwd=ROOT, env=env, capture_output=True, text=True, timeout=120)
    said = dict(line.split("=", 1) for line in p.stdout.splitlines() if "=" in line)
    assert p.returncode == 0 and "result" in said, (steps, nav, p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    return said


# The way to a card in FOLDER from where the list opens (the settings' folder): up once, into FOLDER, the file.
def pick(slot, name):
    return ("Cards,BrowseCard1,BrowseUp,CardFile,CardFile" if slot == 1 else "Cards,Card2,BrowseCard2,BrowseUp,CardFile,CardFile",
            (FOLDER, name))


@pytest.mark.parametrize("nav", ["mouse", "keyboard", "gamepad"])
@pytest.mark.parametrize("slot", [1, 2])
def test_browse_picks_a_card(tmp_path, nav, slot):
    """Browse beside card 1 and card 2, by each way of input: the file's full path is in that field, and under it what the card holds."""
    need(DEMO)
    home, cards = home_of(tmp_path)
    (cards / DUCK).write_bytes(card([US, "BASLUS-00603-DASH02", "BASLUS-00604-DASH00"], duck=True))
    (cards / "other.mcd").write_bytes(card())
    before = tree(home)
    steps, picks = pick(slot, DUCK)
    said = launcher(home, steps + ",Quit", nav, picks)
    assert said["result"] == "Quit"
    assert said["card%d" % slot] == str(cards / DUCK), said
    assert said["card%d" % (3 - slot)] == "" and said["card2_on"] == str(slot - 1)
    note = said["note%d" % slot]
    assert note.startswith("This card holds 2 Mega Man Legends saves (US version).") and '"%s"' % DUCK20 in note and "unchanged" in note, note
    assert said["note%d" % (3 - slot)] == "" and said["card_message"] == ""
    assert tree(home) == before        # looking is all it did: no 2.0 card, no lock, the picked file as it was


@pytest.mark.parametrize("nav", ["keyboard", "gamepad"])
@pytest.mark.parametrize("slot", [1, 2])
def test_focus_is_back_on_browse(tmp_path, nav, slot):
    """With keys or a gamepad the focus is on Browse again when the list has closed: the confirm key alone, with no move before it,
    opens the list again (now in the chosen card's folder), and the other card there is chosen. A focus left on the vanished list
    would press nothing, and the walk would never find the second file."""
    need(DEMO)
    home, cards = home_of(tmp_path)
    (cards / DUCK).write_bytes(card([US], duck=True))
    (cards / "other.mcd").write_bytes(card())
    before = tree(home)
    steps, picks = pick(slot, DUCK)
    said = launcher(home, steps + ",Press,CardFile,Quit", nav, picks + ("other.mcd",))
    assert said["result"] == "Quit" and said["card%d" % slot] == str(cards / "other.mcd"), said
    assert said["note%d" % slot].startswith("There is no Mega Man Legends save from the US version on this card."), said
    assert tree(home) == before
    with pytest.raises(AssertionError, match="Unknown MML_LAUNCHER_TEST script"):       # a mouse has no focus to press on: the word is refused, not skipped
        launcher(home, steps + ",Press,CardFile,Quit", "mouse", picks + ("other.mcd",))


# name in FOLDER, its bytes, the 2.0 file beside it (None: none), whether Start refuses it, words the line under the field must hold
MADE = card([US])
CASES = {
    "saves": (DUCK, card([US], duck=True), None, False, ["This card holds 1 Mega Man Legends save (US version).", DUCK20, "leaves this file unchanged"]),
    "no US save": ("eu.mcd", card(["BESLES-00603-DASH00"]), None, False,
                   ["There is no Mega Man Legends save from the US version on this card.", "It can still be used", "eu-2.0.mcd"]),
    "blank": ("blank.mcr", card(duck=True), None, False, ["There is no Mega Man Legends save from the US version on this card.", "blank-2.0.mcr"]),
    "not formatted": ("raw.bin", b"\x5a" * SIZE, None, False, ["not a formatted", "raw-2.0.bin"]),
    "2.0 card kept": ("kept.mcd", MADE, card(), False, ['"kept-2.0.mcd" is already beside this file', "keeps playing on that card",
                                                        "Neither file is overwritten"]),
    "short": ("short.mcd", MADE[:-1], None, True, ["This file is 131071 bytes.", "exactly 131,072 bytes (128 KB)"]),
    "long": ("long.mcd", MADE + b"\0", None, True, ["This file is 131073 bytes.", "exactly 131,072 bytes (128 KB)"]),
    "gme": ("dex.gme", b"123-456-STD" + bytes(3893) + MADE, None, True, ["A .gme file is not a raw memory card", "Export it as a raw 128 KB memory card"]),
    "vmp": ("psp.vmp", bytes(0x80) + MADE, None, True, ["A .vmp file is not a raw memory card", "Export it as a raw 128 KB memory card"]),
    "psv": ("one.psv", bytes(0x84) + MADE[:BLOCK], None, True, ["A .psv file is not a raw memory card", "Export it as a raw 128 KB memory card"]),
    "own": ("mine-2.0.mcd", MADE, None, True, ["is one of 2.0's own card files (its name ends in -2.0)", "Choose the card without -2.0"]),
    "2.0 name taken": ("taken.mcd", MADE, b"not a card", True, ['"taken-2.0.mcd" beside this card', "2.0 does not touch it"]),
}


@pytest.mark.parametrize("case", sorted(CASES))
def test_picked_and_typed_say_the_same(tmp_path, case):
    """Each kind of file, chosen in the list and typed into the field: one line under the field for both, with the words a player needs;
    a refusal is marked as one. Nothing in the folders changes either way."""
    need(DEMO)
    name, data, beside, refused, words = CASES[case]
    home, cards = home_of(tmp_path)
    (cards / name).write_bytes(data)
    if beside is not None:
        stem, dot, ext = name.rpartition(".")
        (cards / (stem + "-2.0." + ext)).write_bytes(beside)
    before = tree(home)
    steps, picks = pick(1, name)
    picked = launcher(home, steps + ",Quit", "mouse", picks)
    typed = launcher(home, "Cards,Card1,Quit", "mouse", typed=str(cards / name))
    assert picked["card1"] == typed["card1"] == str(cards / name), (picked, typed)
    assert picked["note1"] == typed["note1"], (picked["note1"], typed["note1"])
    note = picked["note1"]
    assert note.startswith("refused: ") == refused, note
    for word in words:
        assert word in note, (word, note)
    for brand in ("Sony", "PlayStation", "DexDrive", "DuckStation", str(home)):
        assert brand not in note, note        # plain words, no maker's name, no path of the machine
    assert tree(home) == before


def test_list_shows_cards_only(tmp_path):
    """The list offers card images: a disc's .bin (not a card's size) and other files are not in it, so a walk that asks for one ends at
    its frame limit, naming the step; the same walk for the .bin of a card's size beside it arrives."""
    need(DEMO)
    home, cards = home_of(tmp_path)
    (cards / "track.bin").write_bytes(bytes(2352 * 16))
    (cards / "notes.txt").write_bytes(b"x")
    (cards / "card.bin").write_bytes(card())
    steps, picks = pick(1, "card.bin")
    assert launcher(home, steps + ",Quit", picks=picks)["card1"] == str(cards / "card.bin")
    for name in ("track.bin", "notes.txt"):
        env_steps, picks = pick(1, name)
        with pytest.raises(AssertionError) as failed:
            launcher(home, env_steps + ",Quit", picks=picks)
        assert "frame limit" in str(failed.value) and "at step 5 of 6" in str(failed.value), str(failed.value)[-600:]


def with_disc(tmp_path, cards_lines=""):
    need(DEMO, GAME, DISC)
    return home_of(tmp_path, "[game]\ndisc=%s\n%s" % (DISC, cards_lines))


@pytest.mark.parametrize("slot", [1, 2])
def test_start_stays_on_a_refused_card(tmp_path, slot):
    """Start with a card that cannot be used: the window stays, on the Memory cards page, and says which card and why; nothing is saved.
    With the file replaced by a card, the same walk starts."""
    home, cards = with_disc(tmp_path)
    (cards / "short.mcd").write_bytes(MADE[:-1])
    settings = home / "config/mml-pc/config-2.0.ini"
    before = settings.read_bytes()
    steps, picks = pick(slot, "short.mcd")
    said = launcher(home, steps + ",Start,Quit", picks=picks, used="3")
    assert said["result"] == "Quit", said
    assert said["said"].startswith("Card %d: This file is 131071 bytes." % slot), said["said"]
    assert settings.read_bytes() == before
    (cards / "short.mcd").write_bytes(MADE)
    said = launcher(home, steps + ",Start", picks=picks, used="3")
    assert said["result"] == "Start", said
    assert ("card%s=%s" % ("1" if slot == 1 else "2_path", cards / "short.mcd")) in settings.read_text()


# the mode of NAME-2.0, the words under the field, the words of the start's own refusal
NO_ACCESS = {
    "unreadable": (0o000, "cannot be read, so the game cannot play on it"),
    "write-only": (0o200, "cannot be read, so the game cannot play on it"),
    "read-only": (0o444, "is read-only, so the game cannot save on it"),
}


@pytest.mark.parametrize("slot", [1, 2])
@pytest.mark.parametrize("case", sorted(NO_ACCESS))
def test_start_stays_on_a_20_card_without_access(tmp_path, case, slot):
    """A good card with its 2.0 copy beside it, full size, which this user cannot read (or cannot write): the line under the field is a
    refusal that names the 2.0 copy, Start stays in the launcher and saves nothing, and both files are as they were. The game itself,
    given the same card, refuses it too (the card host: what the look answers for). With the access back, the same walk starts."""
    if os.geteuid() == 0:
        if REQUIRED:
            pytest.fail("NOT RUN: the job runs as root, which a file's mode does not stop")
        pytest.skip("root reads and writes past a file's mode")
    mode, words = NO_ACCESS[case]
    home, cards = with_disc(tmp_path)
    chosen, copy = cards / "kept.mcd", cards / "kept-2.0.mcd"
    chosen.write_bytes(MADE)
    copy.write_bytes(card([US, "BASLUS-00603-DASH01"]))
    settings = home / "config/mml-pc/config-2.0.ini"
    before, files = settings.read_bytes(), tree(home)
    stamp = (copy.stat().st_mtime_ns, chosen.stat().st_mtime_ns)
    steps, picks = pick(slot, "kept.mcd")
    os.chmod(copy, mode)
    try:
        said = launcher(home, steps + ",Start,Quit", picks=picks, used="3")
        typed = launcher(home, "Cards,Card1,Quit", typed=str(chosen)) if slot == 1 else None
        rc, err = start_only(home, slot, chosen)
        assert sorted(p.name for p in cards.iterdir()) == ["kept-2.0.mcd", "kept.mcd"]        # no lock, no temporary file
        assert stat_mode(copy) == mode
    finally:
        os.chmod(copy, 0o644)
    note = said["note%d" % slot]
    assert said["result"] == "Quit", said
    assert note.startswith('refused: 2.0\'s own card "kept-2.0.mcd" beside this file ') and words in note, note
    assert said["said"].startswith('Card %d: 2.0\'s own card "kept-2.0.mcd"' % slot), said["said"]
    assert typed is None or typed["note1"] == note, (typed, note)
    assert str(home) not in note
    assert settings.read_bytes() == before and tree(home) == files
    assert (copy.stat().st_mtime_ns, chosen.stat().st_mtime_ns) == stamp
    assert rc != 0 and "kept-2.0.mcd: the card file is not readable and writable" in err, (rc, err[-800:])
    said = launcher(home, steps + ",Start", picks=picks, used="3")
    assert said["result"] == "Start" and "keeps playing on that card" in said["note%d" % slot], said
    rc, err = start_only(home, slot, chosen)
    assert rc == 0, (rc, err[-800:])


# m7-cardbrowse20afix2: the folder that loses the right to be read (write and search stay): the card's own, and the one above it
SHUT = ("parent", "above")


@pytest.mark.parametrize("slot", [1, 2])
@pytest.mark.parametrize("case", SHUT)
def test_start_stays_on_a_folder_without_read(tmp_path, case, slot):
    """A good card and its 2.0 copy in a folder that this user can write to and search but not read (mode 0333), or below such a
    folder: both files can still be read and written, yet the game's start cannot open the folder. The line under the field is a
    refusal that names the folder, Start stays in the launcher and saves nothing, nothing in the folders changes, and the game itself,
    given the same card, refuses it for that reason. Before and after, with the folder readable, the same card starts (the control)."""
    if os.geteuid() == 0:
        if REQUIRED:
            pytest.fail("NOT RUN: the job runs as root, which a folder's mode does not stop")
        pytest.skip("root opens a folder past its mode")
    home, cards = with_disc(tmp_path)
    inner = cards / "inner"
    inner.mkdir()
    chosen, copy = inner / "kept.mcd", inner / "kept-2.0.mcd"
    chosen.write_bytes(MADE)
    copy.write_bytes(card([US, "BASLUS-00603-DASH01"]))
    shut = inner if case == "parent" else cards
    settings = home / "config/mml-pc/config-2.0.ini"
    steps = ("Cards,BrowseCard1,BrowseUp,CardFile,CardFile,CardFile" if slot == 1 else
             "Cards,Card2,BrowseCard2,BrowseUp,CardFile,CardFile,CardFile")
    picks = (FOLDER, "inner", "kept.mcd")
    typed = None
    if slot == 1:                                   # the path typed into the field of a launcher that knows no card yet
        os.chmod(shut, 0o333)
        try:
            typed = launcher(home, "Cards,Card1,Quit", typed=str(chosen))
        finally:
            os.chmod(shut, 0o755)
    # the control: the folder readable, the walk starts and the game takes the card
    said = launcher(home, steps + ",Start", picks=picks, used="3")
    assert said["result"] == "Start" and "keeps playing on that card" in said["note%d" % slot], said
    rc, err = start_only(home, slot, chosen)
    assert rc == 0, (rc, err[-800:])
    before, files = settings.read_bytes(), tree(home)
    stamp = (copy.stat().st_mtime_ns, chosen.stat().st_mtime_ns)
    os.chmod(shut, 0o333)
    try:
        assert os.access(shut, os.W_OK | os.X_OK) and not os.access(shut, os.R_OK)
        assert chosen.read_bytes() == MADE          # the files themselves are open to this user: only the folder is not
        said = launcher(home, "Cards,Start,Quit", used="3")
        rc, err = start_only(home, slot, chosen)
        assert stat_mode(shut) == 0o333
    finally:
        os.chmod(shut, 0o755)
    note = said["note%d" % slot]
    words = 'refused: The folder "%s" on the way to this card cannot be opened for reading' % shut.name
    assert said["result"] == "Quit", said
    assert note.startswith(words), note
    assert said["said"].startswith('Card %d: The folder "%s" on the way to this card cannot be opened' % (slot, shut.name)), said["said"]
    assert typed is None or typed["note1"] == note, (typed, note)
    assert str(home) not in note
    assert settings.read_bytes() == before and tree(home) == files
    assert (copy.stat().st_mtime_ns, chosen.stat().st_mtime_ns) == stamp
    assert rc != 0 and "cannot open the directory" in err and "Permission denied" in err, (rc, err[-800:])
    said = launcher(home, "Cards,Start", used="3")
    assert said["result"] == "Start" and "keeps playing on that card" in said["note%d" % slot], said
    rc, err = start_only(home, slot, chosen)
    assert rc == 0, (rc, err[-800:])


def stat_mode(path):
    return path.stat().st_mode & 0o777


def start_only(home, slot, chosen):
    """The player's program given the card on its command line, for a few passes: its exit status and what it said. A card the card
    host refuses ends it before the first pass (a setup error)."""
    env = {**os.environ, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software", "HOME": str(home),
           "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data")}
    p = subprocess.run([str(GAME), "--play", "--headless", "--no-launcher", "--no-audio", "--card%d" % slot, str(chosen), "--frames", "30"],
                       cwd=ROOT, env=env, capture_output=True, text=True, timeout=300)
    return p.returncode, p.stderr


CONTINUE = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN", "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
            "--press", "cd:9+1300", "CROSS", "--press", "cd:9+1500", "CROSS", "--frames", "8000"]


def game(home):
    """The player's program with the settings the launcher saved (disc and cards from them), pressing Continue and the first save."""
    env = {**os.environ, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software", "HOME": str(home),
           "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data")}
    p = subprocess.run([str(GAME), "--play", "--headless", "--no-launcher", "--no-audio", "--trace-state", *CONTINUE], cwd=ROOT, env=env,
                       capture_output=True, text=True, timeout=600)
    return p.returncode, p.stdout, p.stderr


def continued(out):
    return "stage=4 " in out and "main state 3 step 2" in out


@pytest.fixture(scope="module")
def own_save(tmp_path_factory):
    """A card with one US save, made by this build's game in a folder of its own (tools/pc/game_run.py --save-at: the game's own save
    writer at the market's arrival point)."""
    need(DEMO, GAME, DISC)
    name = "cardbrowse-%d.mcd" % os.getpid()
    made = BUILD / "cards" / name
    try:
        subprocess.run([sys.executable, "tools/pc/game_run.py", "--timeout", "150", "--trace-state", "--press", "cd:9+400", "START",
                        "--press", "cd:9+700", "CROSS", "--frames", "10000", "--save-at", "pass:8000", "0", "--save-card", name,
                        "--save-stage", "4", "--save-entry", "0", "--save-pos=-3584,-1,3072,2048"], cwd=ROOT, check=True, timeout=240,
                       capture_output=True)
        data = made.read_bytes()
    finally:
        for p in (made, made.with_name(name.replace(".mcd", "-2.0.mcd"))):
            p.unlink(missing_ok=True)
    assert len(data) == SIZE and data[FRAME] == 0x51 and data[FRAME + 10:FRAME + 22] == b"BASLUS-00603", data[FRAME:FRAME + 32]
    return data


@pytest.mark.parametrize("nav", ["mouse", "gamepad"])
def test_emulator_card_to_continue(tmp_path, own_save, nav):
    """A card in DuckStation's layout and under its per-game name, holding a save of this build: chosen with Browse, started, and the
    game's Continue loads it. 2.0 plays on NAME-2.0 beside it; the chosen file keeps every byte."""
    home, cards = with_disc(tmp_path)
    duck = duck_layout(own_save)
    assert duck != own_save and duck[16 * FRAME:16 * FRAME + 4] == b"\xff" * 4 and duck[15 * BLOCK:] == b"\xff" * BLOCK
    (cards / DUCK).write_bytes(duck)
    steps, picks = pick(1, DUCK)
    said = launcher(home, steps + ",Start", nav, picks)
    assert said["result"] == "Start" and said["card1"] == str(cards / DUCK), said
    assert said["note1"].startswith("This card holds 1 Mega Man Legends save (US version)."), said["note1"]
    assert not (cards / DUCK20).exists()                 # the launcher made nothing
    rc, out, err = game(home)
    assert rc == 0 and continued(out), (rc, [line for line in out.splitlines() if "state" in line][-12:], err[-1500:])
    assert (cards / DUCK).read_bytes() == duck           # the picked file: unchanged
    assert (cards / DUCK20).stat().st_size == SIZE
    # the next look says where play goes on, and a second start keeps that card
    kept = (cards / DUCK20).read_bytes()
    said = launcher(home, "Cards,Quit")
    assert said["note1"].startswith('"%s" is already beside this file' % DUCK20), said["note1"]
    rc, out, err = game(home)
    assert rc == 0 and continued(out), (rc, err[-1500:])
    assert (cards / DUCK).read_bytes() == duck and (cards / DUCK20).read_bytes()[:16 * FRAME] == kept[:16 * FRAME]


def test_existing_20_card_is_kept(tmp_path, own_save):
    """NAME-2.0 is there already, blank; NAME holds the save. The page says the 2.0 card is kept; the start plays on it, so Continue
    finds no save, and neither file is overwritten. (Without the blank 2.0 card the same walk continues: the test above.)"""
    home, cards = with_disc(tmp_path)
    blank = card()
    (cards / DUCK).write_bytes(duck_layout(own_save))
    (cards / DUCK20).write_bytes(blank)
    steps, picks = pick(1, DUCK)
    said = launcher(home, steps + ",Start", picks=picks)
    assert said["result"] == "Start" and "keeps playing on that card" in said["note1"], said
    rc, out, err = game(home)
    assert rc == 0 and not continued(out), (rc, err[-1500:])
    assert (cards / DUCK).read_bytes() == duck_layout(own_save)
    assert (cards / DUCK20).read_bytes() == blank


def test_damaged_save_does_not_continue(tmp_path, own_save):
    """The same card with one byte of the save's data changed: the walk is the same up to Continue, and the game does not load it. This
    is what tells that `continued` reads the save that came through the picker and not a state the run reaches anyway."""
    home, cards = with_disc(tmp_path)
    duck = bytearray(duck_layout(own_save))
    duck[BLOCK + 0x400] ^= 0xFF
    (cards / DUCK).write_bytes(bytes(duck))
    steps, picks = pick(1, DUCK)
    said = launcher(home, steps + ",Start", picks=picks)
    assert said["result"] == "Start", said
    rc, out, err = game(home)
    assert rc == 0 and not continued(out), (rc, [line for line in out.splitlines() if "state" in line][-12:])
    assert (cards / DUCK).read_bytes() == bytes(duck)
