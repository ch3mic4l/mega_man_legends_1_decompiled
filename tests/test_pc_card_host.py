"""The memory cards' host side from the outside (M7 task 19, T4; docs/pc-card.md, "Memory card", "T4: host side"): what the automated tools pass to
`pc_game` (tools/pc/game_run.py's `card_args`), and the real `pc_game` with `HOME`/`XDG_DATA_HOME` pointed at a scratch directory under build/: a
run that names card 1 as a scratch card, or none, creates nothing; the default creates the user's card there; the option errors exit 2. The file
and write-back cases are in `pc_cardtest` (src/pc/cardtest/host_test.c). Needs `make pc-game`'s program (skipped without it); no game data."""
import builtins
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import check_hygiene  # noqa: E402
import frame_run  # noqa: E402,F401
import game_run  # noqa: E402
import ramhash_run  # noqa: E402,F401

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its tests share build/pc/card-host-test (removed and made again by a fixture) and build/pc/cards (compared whole), so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = pytest.mark.xdist_group("pc_card_host_cards")

PROGRAM = ROOT / "build" / "pc" / "pc_game"
needs_game = pytest.mark.skipif(not PROGRAM.is_file(), reason="run `make pc-game` first")
WORK = ROOT / "build" / "pc" / "card-host-test"


def test_card_args_are_a_scratch_card_under_build():
    got = game_run.card_args([], "x", root=Path("/r"))
    assert got == ["--card1", "/r/build/pc/cards/x.mcd", "--card1-scratch"]
    for own in ("--card1", "--no-card1", "--card1-scratch"):
        assert game_run.card_args(["--frames", "5", own], "x") == []


def test_every_automated_runner_names_its_card():
    for tool in ("game_run.py", "frame_run.py", "ramhash_run.py"):
        assert "card_args" in (ROOT / "tools" / "pc" / tool).read_text(), tool


def test_the_foreign_card_formats_are_forbidden_in_the_repository():
    for ext in (".mcd", ".mcr", ".gme", ".vmp", ".psv"):
        assert ext in check_hygiene.FORBIDDEN_EXTS


def run(home, *args):
    env = {"MML_PC_MISSING": "abort", "HOME": str(home), "XDG_DATA_HOME": str(home / "xdg")}
    return subprocess.run([str(PROGRAM), *args], capture_output=True, text=True, timeout=30, env=env)


def files(home):
    return sorted(str(p.relative_to(home)) for p in home.rglob("*"))


@pytest.fixture
def home():
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    yield WORK
    shutil.rmtree(WORK, ignore_errors=True)


@needs_game
def test_an_automated_run_creates_no_file(home):
    p = run(home, *game_run.card_args([], "card-host-test", root=home), "--frames", "1")
    assert p.returncode == 0, p.stderr
    assert files(home) == []                                    # not the scratch card's file, not its directory, not the user's card
    p = run(home, "--no-card1", "--frames", "1")
    assert p.returncode == 0 and files(home) == []
    p = run(home, "--no-card1", "--no-card2", "--frames", "1")
    assert p.returncode == 0 and files(home) == []


@needs_game
def test_the_default_card_is_created_in_the_data_directory(home):
    p = run(home, "--frames", "1")
    assert p.returncode == 0, p.stderr
    card = home / "xdg" / "mml-port" / "cards" / "card1-2.0.mcd"
    assert card.stat().st_size == 131072 and files(home) == [
        "xdg", "xdg/mml-port", "xdg/mml-port/cards", "xdg/mml-port/cards/card1-2.0.mcd", "xdg/mml-port/cards/card1-2.0.mcd.lock"]


@needs_game
def test_the_option_errors_exit_two_with_a_message(home):
    cases = [(["--card2-scratch"], "needs --card2"), (["--no-card1", "--card1", "x.mcd"], "excludes"),
             (["--card1", "x.psv"], "not supported"), (["--card1", str(home / "short.mcd")], "131072")]
    (home / "short.mcd").write_bytes(b"x" * 100)
    for args, text in cases:
        p = run(home, *args, "--frames", "1")
        assert p.returncode == 2 and text in p.stderr, (args, p.returncode, p.stderr)
    assert not (home / "x.psv").exists()


# ---- fix round r2: outputs against the cards' files, rejected inputs leave nothing -------------------------------------------------------------

def snapshot(base):
    """every file under `base` with its size and bytes' hash: what a refused run must leave exactly as it was"""
    import hashlib
    return {str(p.relative_to(base)): (p.stat().st_size, hashlib.sha1(p.read_bytes()).hexdigest()) if p.is_file() else None
            for p in sorted(base.rglob("*"))}


def make_card(path, fill=b"\x00"):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(fill * 131072)
    return path


COLLISIONS = [                                  # (cards, output options naming files by the placeholders X, N, LOCK, TMP, Y)
    (["--card1", "X"], ["--ramhash", "X"]),
    (["--card1", "X"], ["--ramhash", "LOCK"]),
    (["--card1", "X"], ["--ramhash", "TMP"]),
    (["--card1", "X"], ["--ramhash", "Y", "--ramlines", "X"]),
    (["--card1", "X"], ["--ramhash", "Y", "--ramlines", "LOCK"]),
    (["--card1", "X"], ["--dump-frame", "1", "X"]),
    (["--card1", "X"], ["--dump-frame", "1", "LOCK"]),
    (["--card1", "X"], ["--dump-frame", "1", "TMP"]),
    (["--card1", "X"], ["--dump-at", "pass:1", "X"]),
    (["--card1", "X"], ["--dump-gpu-at", "pass:9", "X"]),
    (["--card1", "X"], ["--dump-frame", "2", "Y", "--dump-frame", "1", "X"]),
    (["--card1", "X", "--card1-scratch"], ["--ramhash", "X"]),                  # a scratch card's file is the user's too
    (["--card1", "X", "--card1-scratch"], ["--dump-frame", "1", "X"]),
    (["--card1", "N", "--card1-scratch"], ["--dump-frame", "1", "N"]),          # a scratch card of a file that is not there
    (["--card1", "Y", "--card2", "X"], ["--ramhash", "X"]),                     # the second slot's file
    (["--card1", "Y", "--card2", "X"], ["--ramhash", "Y", "--ramlines", "X.lock"]),
    (["--card1", "Y", "--card2", "X", "--card2-scratch"], ["--dump-frame", "1", "X"]),
]


@needs_game
@pytest.mark.parametrize("cards,outs", COLLISIONS, ids=[" ".join(c + o) for c, o in COLLISIONS])
def test_an_output_on_a_card_file_is_refused_before_anything_is_made(home, cards, outs):
    sub = {"X": str(home / "x.mcd"), "N": str(home / "none.mcd"), "LOCK": str(home / "x.mcd.lock"), "TMP": str(home / "x.mcd.tmp"),
           "Y": str(home / "y.mcd"), "X.lock": str(home / "x.mcd.lock")}
    make_card(home / "x.mcd", b"\x11")
    make_card(home / "y.mcd", b"\x22")
    before = snapshot(home)
    args = [sub.get(a, a) for a in cards + outs]
    p = run(home, *args, "--frames", "1")
    assert p.returncode == 2 and "setup error" in p.stderr, (args, p.returncode, p.stderr)
    assert snapshot(home) == before                      # no card, lock, temporary, picture or result made, none replaced or truncated


@needs_game
def test_an_output_next_to_a_card_is_not_refused(home):
    make_card(home / "x.mcd", b"\x11")
    p = run(home, "--card1", str(home / "x.mcd"), "--card1-scratch", "--dump-frame", "1", str(home / "other.png"), "--exit-after-dumps",
            "--frames", "1")
    assert p.returncode in (0, 1), p.stderr              # (1: the run ended before vblank 1, a message of its own)
    assert "setup error" not in p.stderr


@needs_game
def test_two_cards_may_not_share_their_files(home):
    make_card(home / "a.mcd")
    before = snapshot(home)
    for second in ("a.mcd.tmp", "a.mcd.lock", "a.mcd"):
        p = run(home, "--card1", str(home / "a.mcd"), "--card2", str(home / second), "--frames", "1")
        assert p.returncode == 2 and "setup error" in p.stderr, (second, p.stderr)
        assert snapshot(home) == before
    (home / "b.mcd").hardlink_to(home / "a.mcd")
    before = snapshot(home)
    p = run(home, "--card1", str(home / "a.mcd"), "--card2", str(home / "b.mcd"), "--frames", "1")
    assert p.returncode == 2 and "same card file" in p.stderr
    assert snapshot(home) == before


@needs_game
def test_a_rejected_card_leaves_no_sidecar_and_no_new_default_card(home):
    (home / "short.mcd").write_bytes(b"x")
    (home / "foreign.vmp").write_bytes(b"\0PMV" + b"\0" * 100)
    before = snapshot(home)
    cases = [(["--card1", str(home / "short.mcd")], "131072"),                              # no short.mcd.lock
             (["--card2", str(home / "short.mcd")], "131072"),
             (["--card2", str(home / "foreign.vmp")], "not supported"),                     # the default card 1 is not made either
             (["--card1", str(home / "new" / "dir" / "c.mcd"), "--card2", str(home / "short.mcd")], "131072"),   # nor card 1's directories
             (["--card1", str(home / "new" / "c.mcd"), "--card2", str(home / "foreign.vmp")], "not supported")]
    for args, text in cases:
        p = run(home, *args, "--frames", "1")
        assert p.returncode == 2 and text in p.stderr, (args, p.returncode, p.stderr)
        assert snapshot(home) == before, args
    assert not (home / "xdg").exists() and not (home / "new").exists()


# ---- fix round r3: a name of one card on the way to the other's ---------------------------------------------------------------------------------

WAY = [("card.mcd", "card.mcd.tmp/other.mcd"), ("card.mcd", "card.mcd.lock/other.mcd"), ("card.mcd", "card.mcd/other.mcd")]


@needs_game
@pytest.mark.parametrize("first,second", WAY + [(b, a) for a, b in WAY], ids=[f"{a} {b}" for a, b in WAY + [(b, a) for a, b in WAY]])
def test_a_card_name_on_the_way_to_the_other_is_refused_in_the_plan(home, first, second):
    d = home / "d"
    d.mkdir()
    before = snapshot(home)
    p = run(home, "--card1", str(d / first), "--card2", str(d / second), "--frames", "1")
    assert p.returncode == 2 and "setup error" in p.stderr and "directory on the way" in p.stderr, (p.returncode, p.stderr)
    assert snapshot(home) == before                      # no lock, no directory, no card; the default card 1 is not made either
    assert not (home / "xdg").exists()


def test_a_card_notice_before_the_stop_line_is_still_a_stop():
    import signal
    out = ("pc_game: card 1: NOT SAVED, x (the card keeps its changes in memory and is written again at the next card call and at exit)\n"
           "pc_game: card 1 was a scratch card: 1 card call(s) changed it and the changes were NOT saved\n"
           "pc_missing_func: func_80012345 (0x80012345, 64 bytes asm)\n  thread: 0x00000000 (the scheduler/main thread)\n  from: main\n")
    ok, msg = game_run.classify(-signal.SIGABRT, out)
    assert ok and msg.startswith("pc-game: stopped at pc_missing_func: func_80012345"), msg
    ok, msg = game_run.classify(-signal.SIGABRT, out + "pc_game: card 1: the last changes are NOT saved (x)\n")
    assert not ok                                          # after the stop line only the stub's own lines are allowed: the notice comes first


# --- the card generator (T9a): --save-at --save-card NAME, one plain name in build/pc/cards/ -------------------------------------------------
# The program opens build/, pc/, cards/ from the repository root one component at a time without following a link and makes the card relative to
# that descriptor (card_host.c pc_cardhost_plan_new). The cases that need a link on the way, a name planted between the plan and the create or a
# swap after the plan are in pc_cardtest (host_test.c, test_plan_new, on a scratch root with deterministic hooks); here the real program and the
# wrapper on the real build/: the names it refuses, an existing one, the option combinations, and that nothing is made outside build/pc/cards/.

SAVE = ("--save-at", "pass:8000", "0", "--save-stage", "5", "--frames", "1")
CARDS = ROOT / "build" / "pc" / "cards"
TEST_NAME = "save-card-test.mcd"


def listing(path):
    return sorted(p.name for p in path.iterdir()) if path.is_dir() else None


# Every path component of every card name these tests pass (and the directories on the way to the cards), and the suffixes of a card and its
# companions: the only names a card-host run could make in the repository root, build/ or build/pc. Other test files make and remove their own
# scratch names there while the gate's pytest shards run in parallel (build/pc/ramhash-test-run, build/pc/tmpXXXXXXXX, build/us-pytest-fix, ...;
# m7-gateflake1), so a whole listing of those directories is not stable; build/pc/cards/ is written by this file alone and is compared whole.
CARD_RUN_NAMES = frozenset({"build", "pc", "cards", "x.mcd", "a", "b.mcd", "sub", "newdir", "review-outside", "y.mcd", "fresh", "card.mcd", "z.mcd",
                            "mml-save-card-test.mcd", TEST_NAME})
CARD_RUN_SUFFIXES = (".mcd", ".lock", ".tmp", ".gme")


def card_run_names(path):
    """the names in PATH a card-host run could have made (None when PATH is not a directory)"""
    names = listing(path)
    return None if names is None else [n for n in names if n in CARD_RUN_NAMES or n.endswith(CARD_RUN_SUFFIXES) or n.startswith("save-card-test")]


def outside_state():
    """what a refused run must leave as it was: the names it could make in the repository root, build/ and build/pc, all of build/pc/cards, and /tmp's test name"""
    return (card_run_names(ROOT), card_run_names(ROOT / "build"), card_run_names(ROOT / "build" / "pc"), listing(CARDS),
            Path("/tmp/mml-save-card-test.mcd").exists())


def test_outside_state_ignores_other_tests_scratch_names_and_sees_a_card_name():
    """m7-gateflake1: another shard's scratch name in build/pc does not change the state; a card-like name there does"""
    pc = ROOT / "build" / "pc"
    if not pc.is_dir():
        pytest.skip("build/pc first")
    before = outside_state()
    scratch = Path(tempfile.mkdtemp(prefix="gateflake-scratch-", dir=pc))
    try:
        assert outside_state() == before
    finally:
        scratch.rmdir()
    fd, made = tempfile.mkstemp(prefix="gateflake-", suffix=".mcd", dir=pc)
    os.close(fd)
    try:
        assert outside_state() != before
    finally:
        os.unlink(made)


@pytest.fixture
def generated():
    names = [TEST_NAME, TEST_NAME + ".lock", TEST_NAME + ".tmp"]
    for n in names:
        (CARDS / n).unlink(missing_ok=True)
    yield
    for n in names:
        (CARDS / n).unlink(missing_ok=True)


@needs_game
def test_save_card_refuses_anything_but_a_plain_name_and_creates_nothing(home, generated):
    before = outside_state()
    bad = ["../x.mcd", "a/b.mcd", "/tmp/mml-save-card-test.mcd", "..", ".", "build/pc/cards/x.mcd", "x.mcd.tmp", "x.mcd.lock", "x.gme", "", "sub/"]
    for name in bad:
        p = run(home, "--save-card", name, *SAVE)
        assert p.returncode == 2 and "--save-card" in p.stderr, (name, p.returncode, p.stderr)
    assert outside_state() == before
    assert files(home) == []


@needs_game
def test_save_card_refuses_an_existing_name_and_changes_nothing(home, generated):
    CARDS.mkdir(parents=True, exist_ok=True)
    (CARDS / TEST_NAME).write_bytes(b"not a card")
    before = outside_state()
    p = run(home, "--save-card", TEST_NAME, *SAVE)
    assert p.returncode == 2 and "exists already" in p.stderr, p.stderr
    assert (CARDS / TEST_NAME).read_bytes() == b"not a card" and outside_state() == before
    (CARDS / TEST_NAME).unlink()
    (CARDS / TEST_NAME).symlink_to(home / "elsewhere.mcd")                       # a link (here dangling) at the name: also an existing name
    p = run(home, "--save-card", TEST_NAME, *SAVE)
    assert p.returncode == 2 and "exists already" in p.stderr, p.stderr
    assert not (home / "elsewhere.mcd").exists() and (CARDS / TEST_NAME).is_symlink()


@needs_game
def test_save_card_option_combinations(home, generated):
    before = outside_state()
    cases = [(["--save-at", "pass:8000", "0"], "--save-card"),                                      # no card named: the user's default would be written
             (["--save-card", TEST_NAME], "needs --save-at"),
             (["--save-card", TEST_NAME, "--card1", str(home / "a.mcd"), *SAVE], "no --card1"),
             (["--save-card", TEST_NAME, "--card1-scratch", *SAVE], "no --card1"),
             (["--save-card", TEST_NAME, "--no-card1", *SAVE], "no --card1")]
    for args, text in cases:
        p = run(home, *args, "--frames", "1")
        assert p.returncode == 2 and text in p.stderr, (args, p.returncode, p.stderr)
    assert outside_state() == before and files(home) == []


@needs_game
def test_save_card_makes_a_new_card_in_the_cards_directory_only(home, generated):
    before = outside_state()
    p = run(home, "--save-card", TEST_NAME, *SAVE)                    # --frames 1 ends before the moment: the blank card is the whole effect
    assert p.returncode == 0, p.stderr
    assert (CARDS / TEST_NAME).stat().st_size == 131072 and (CARDS / (TEST_NAME + ".lock")).is_file()
    assert files(home) == []                                            # not the user's data directory
    after = outside_state()
    assert after[:3] == before[:3] and set(after[3]) - set(before[3] or []) == {TEST_NAME, TEST_NAME + ".lock"}
    p = run(home, "--save-card", TEST_NAME, *SAVE)                    # the same name again: never overwritten
    assert p.returncode == 2 and "exists already" in p.stderr


@needs_game
def test_save_card_from_seeds_the_new_card_and_never_writes_the_seed(home, generated):
    """m7-pcplay20: --save-card-from CARD starts the new card as a copy of CARD (a route that Continues from CARD saves on); CARD is only read"""
    before = outside_state()
    p = run(home, "--save-card-from", str(home / "seed.mcd"), *SAVE)                # no --save-card
    assert p.returncode == 2 and "--save-card-from needs --save-card" in p.stderr, p.stderr
    (home / "short.mcd").write_bytes(b"not a card")
    p = run(home, "--save-card", TEST_NAME, "--save-card-from", str(home / "short.mcd"), *SAVE)
    assert p.returncode == 2 and "--save-card-from" in p.stderr, p.stderr
    p = run(home, "--save-card", TEST_NAME, "--save-card-from", str(home / "missing.mcd"), *SAVE)
    assert p.returncode == 2 and "--save-card-from" in p.stderr, p.stderr
    assert outside_state() == before                                             # refused before anything was made
    seed = bytes((i * 7 + 3) & 0xFF for i in range(131072))                      # any 128 KiB image: the copy is byte for byte
    (home / "seed.mcd").write_bytes(seed)
    p = run(home, "--save-card", TEST_NAME, "--save-card-from", str(home / "seed.mcd"), *SAVE)   # --frames 1: the copy is the whole effect
    assert p.returncode == 0, p.stderr
    assert (CARDS / TEST_NAME).read_bytes() == seed and (home / "seed.mcd").read_bytes() == seed


@needs_game
def test_save_options_several_saves_are_checked_before_anything_is_made(home, generated):
    """T9i: --save-at up to five times, distinct INDEXes, increasing pass moments; --save-stage once or once per --save-at"""
    before = outside_state()
    two = ["--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1", "--save-card", TEST_NAME]
    cases = [(["--save-at", "pass:8000", "0", "--save-at", "pass:8200", "0", "--save-card", TEST_NAME], "INDEX twice"),
             (["--save-at", "pass:8200", "0", "--save-at", "pass:8000", "1", "--save-card", TEST_NAME], "increasing order"),
             (["--save-at", "pass:8000", "0", "--save-at", "pass:8000", "1", "--save-card", TEST_NAME], "increasing order"),
             ([w for k in range(6) for w in ("--save-at", f"pass:{8000 + 100 * k}", str(k % 5))] + ["--save-card", TEST_NAME], "at most 5"),
             ([*two, "--save-stage", "5", "--save-stage", "3", "--save-stage", "4"], "at most 5 times|once per --save-at"),
             (["--save-at", "pass:8000", "0", "--save-card", TEST_NAME, "--save-stage", "5", "--save-stage", "3"], "once per --save-at"),
             ([*two, "--save-stage", "128"], "0..127"),
             (["--save-stage", "5", "--save-card", TEST_NAME], "needs --save-at"),
             # --save-entry (the entry D_800C1B61[0] the save holds) is checked as --save-stage is
             ([*two, "--save-entry", "128"], "--save-entry is not 0..127"),
             ([*two, "--save-entry", "-1"], "--save-entry is not 0..127"),
             ([*two, "--save-entry", "x"], "--save-entry is not 0..127"),
             ([*two, "--save-entry", "0", "--save-entry", "1", "--save-entry", "2"], "--save-entry once"),
             (["--save-at", "pass:8000", "0", "--save-card", TEST_NAME, "--save-entry", "0", "--save-entry", "1"], "--save-entry once"),
             ([*two, *[w for _ in range(6) for w in ("--save-entry", "0")]], "--save-entry at most 5 times"),
             (["--save-entry", "0", "--save-card", TEST_NAME], "--save-entry needs --save-at"),
             # --save-pos X,Y,Z,ANG (the player's position and angle the save holds, m7-stagecard1): four s16 integers, given as --save-stage is
             *[([*two, "--save-pos", bad], "--save-pos is not X,Y,Z,ANG") for bad in ("1,2,3", "1,2,3,4,5", "1,,3,4", "1,2,3,x", "32768,0,0,0",
                                                                                    "0,-32769,0,0", "", "1, 2,3,4", "1,2,3,4,", "\t1,2,3,4", "+1,2,3,4")],
             ([*two, "--save-pos", "0,0,0,0", "--save-pos", "1,1,1,1", "--save-pos", "2,2,2,2"], "--save-pos once"),
             ([*two, *[w for _ in range(6) for w in ("--save-pos", "0,0,0,0")]], "--save-pos at most 5 times"),
             (["--save-pos", "0,-1,0,0", "--save-card", TEST_NAME], "--save-pos needs --save-at"),
             # --save-car STAGE,AREA (where the support car is parked in the save, m7-pcsave1): two integers 0..127, given as --save-stage is
             *[([*two, "--save-car", bad], "--save-car is not STAGE,AREA") for bad in ("3", "3,1,0", "3,", ",1", "128,1", "3,128", "-1,1", "3,-1",
                                                                                   "", "3, 1", " 3,1", "+3,1", "x,1", "3,1x")],
             ([*two, "--save-car", "3,1", "--save-car", "5,0", "--save-car", "6,0"], "--save-car once"),
             ([*two, *[w for _ in range(6) for w in ("--save-car", "3,1")]], "--save-car at most 5 times"),
             (["--save-car", "3,1", "--save-card", TEST_NAME], "--save-car needs --save-at")]
    for args, text in cases:
        p = run(home, *args, "--frames", "1")
        assert p.returncode == 2 and any(t in p.stderr for t in text.split("|")), (args, p.returncode, p.stderr)
    assert outside_state() == before and files(home) == []
    # the accepted forms: one --save-stage for both saves, one per save, none; --frames 1 ends before the first moment: the blank card is the effect
    for stages in ([], ["--save-stage", "5"], ["--save-stage", "5", "--save-stage", "3"], ["--save-entry", "0"], ["--save-entry", "0", "--save-entry", "2"],
                   ["--save-stage", "18", "--save-entry", "0"], ["--save-stage", "6", "--save-entry", "0", "--save-pos", "0,-1,0,0"],
                   ["--save-pos", "-32768,32767,-1,2048", "--save-pos", "512,-1,-9728,2048"], ["--save-car", "3,1"],
                   ["--save-car", "0,0", "--save-car", "127,127"]):
        for n in (TEST_NAME, TEST_NAME + ".lock"):
            (CARDS / n).unlink(missing_ok=True)
        p = run(home, *two, *stages, "--frames", "1")
        assert p.returncode == 0 and (CARDS / TEST_NAME).stat().st_size == 131072, (stages, p.stderr)


def test_the_wrapper_passes_several_saves_on_in_order(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1", "--save-card", "x.mcd",
                                               "--save-stage", "5", "--save-stage", "3"])
    assert "--card1" not in extra and "--card1-scratch" not in extra
    start = extra.index("--save-at")
    assert extra[start:start + 12] == ["--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1", "--save-card", "x.mcd", "--save-stage", "5",
                                       "--save-stage", "3"][:12]
    assert extra.count("--save-at") == 2 and extra.count("--save-stage") == 2


def test_the_wrapper_passes_save_entry_on(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1", "--save-card", "x.mcd",
                                               "--save-stage", "18", "--save-entry", "0", "--save-entry", "2"])
    assert "--card1" not in extra and "--card1-scratch" not in extra
    assert extra.count("--save-entry") == 2 and extra[extra.index("--save-entry"):][:4] == ["--save-entry", "0", "--save-entry", "2"]
    none, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-card", "x.mcd"])
    assert "--save-entry" not in none                                  # the default is unchanged: nothing is passed on


def test_the_wrapper_passes_save_pos_on(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1", "--save-card", "x.mcd",
                                               "--save-stage", "6", "--save-pos", "0,-1,0,0", "--save-pos", "512,-1,-9728,2048"])
    assert "--card1" not in extra and "--card1-scratch" not in extra
    assert extra.count("--save-pos") == 2 and extra[extra.index("--save-pos"):][:4] == ["--save-pos", "0,-1,0,0", "--save-pos", "512,-1,-9728,2048"]
    none, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-card", "x.mcd"])
    assert "--save-pos" not in none


@needs_game
def test_save_entry_sets_the_entry_byte_of_the_save(home, generated):
    """--save-entry N (the title-controller entry D_800C1B61[0] the save holds; the scripted New Game path leaves 1): a save made with it differs from the default
    save in the entry byte (1 -> N) and the checksum bytes and nowhere else, for one value for both saves of a run and for one value per save; every
    checksum of every card is valid (tools/pc/savesum_check.py, which shares no code with the game); the log says the stage and the saves"""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import savesum_check

    def made(*opts, two=False):
        for n in (TEST_NAME, TEST_NAME + ".lock"):
            (CARDS / n).unlink(missing_ok=True)
        saves = ["--save-at", "pass:8000", "0"] + (["--save-at", "pass:8200", "1"] if two else [])
        p = run_wrapper("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "10000", *saves, "--save-card", TEST_NAME,
                        "--save-stage", "18", *opts)
        assert p.returncode == 0, (p.stdout, p.stderr)
        data = (CARDS / TEST_NAME).read_bytes()
        assert all(not bad for _, bad in savesum_check.check_card(data))
        return data

    def diff(a, b):
        return [(i, a[i], b[i]) for i in range(len(a)) if a[i] != b[i]]

    base = made()
    for entry in (0, 3):
        d = diff(base, made("--save-entry", str(entry)))
        assert [(x, y) for _, x, y in d if (x, y) == (1, entry)] == [(1, entry)], d       # the entry byte, 1 -> N, exactly once
        assert len(d) <= 8 and all(0x2000 <= i < 0x4000 for i, _, _ in d), d               # plus checksum bytes, all in the first save's block
    base2 = made(two=True)
    for opts, want in ((("--save-entry", "3"), (3, 3)), (("--save-entry", "3", "--save-entry", "0"), (3, 0))):
        d = diff(base2, made(*opts, two=True))
        entries = sorted((x, y) for _, x, y in d if x == 1 and y in want)
        assert entries == sorted((1, w) for w in want), (opts, d)                           # one entry byte per save, each 1 -> its own N
        assert {i // 0x2000 for i, _, _ in d} == {1, 2}, d                                  # blocks 1 and 2 only: the directory and header are as before


@needs_game
def test_two_saves_in_one_run_make_one_card_with_two_files(home, generated):
    """the generator's second use (T9i): the game's own save code, twice in one run (stage 5 at pass 8000 into file 0, stage 3 at pass 8200 into file 1),
    one new card with both files; the live Game_stage is put back between the saves (the run goes on to the second moment)"""
    p = run_wrapper("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "10000", "--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1",
                    "--save-card", TEST_NAME, "--save-stage", "5", "--save-stage", "3")
    assert p.returncode == 0, (p.stdout, p.stderr)
    log = (ROOT / "build" / "pc" / "pc_game.log").read_text()
    assert log.count("pc_game: saved ") == 2 and "DASH00" in log and "DASH01" in log and "result 0" in log, log[-1500:]
    out = subprocess.run([sys.executable, str(ROOT / "tools" / "pc" / "mcd_inspect.py"), "inspect", str(CARDS / TEST_NAME)], capture_output=True, text=True).stdout
    assert "BASLUS-00603-DASH00" in out and "BASLUS-00603-DASH01" in out and "2 used, 13 free" in out, out


@needs_game
def test_a_save_while_a_cd_read_streams_keeps_its_image(home, generated):
    """m7-pcplay21: Card_file_write waits a VSync (func_80064A7C), and while a CD read is streaming (here the stage load of a Continue, cd:10+5,
    a save no player can make) the sector ring the image is built in is refilled before the write. --save-at writes from its own copy: the saved
    file keeps its "SC" header and every checksum (before the fix this save had sector data at the header and 22 bad checksum bytes)"""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import savesum_check

    seed = TEST_NAME.replace(".mcd", "-seed.mcd")
    try:
        for n in (seed, seed + ".lock"):
            (CARDS / n).unlink(missing_ok=True)
        p = run_wrapper("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "10000", "--save-at", "pass:8000", "0",
                        "--save-card", seed, "--save-stage", "10")
        assert p.returncode == 0, (p.stdout, p.stderr)
        cont = []                                                    # the Continue presses (the load screen, file 0)
        for moment, button in (("cd:9+400", "START"), ("cd:9+700", "DOWN"), ("cd:9+800", "CROSS"), ("cd:9+1100", "CROSS"), ("cd:9+1300", "CROSS"),
                               ("cd:9+1500", "CROSS")):
            cont += ["--press", moment, button]
        p = run_wrapper(*cont, "--frames", "7000", "--save-at", "cd:10+5", "1", "--save-card", TEST_NAME, "--save-card-from", str(CARDS / seed))
        assert p.returncode == 0, (p.stdout, p.stderr)
        assert "saved BASLUS-00603-DASH01 on card 1 at pass=" in (ROOT / "build" / "pc" / "pc_game.log").read_text()
        data = (CARDS / TEST_NAME).read_bytes()
        assert data[0x4000:0x4004] == bytes((0x53, 0x43, 0x11, 0x01))  # file 1's header, block 2
        assert [(name, bad) for name, bad in savesum_check.check_card(data)] == [("BASLUS-00603-DASH00", []), ("BASLUS-00603-DASH01", [])]
    finally:
        for n in (seed, seed + ".lock"):
            (CARDS / n).unlink(missing_ok=True)


def run_wrapper(*args):
    return subprocess.run([sys.executable, str(ROOT / "tools" / "pc" / "game_run.py"), *args], capture_output=True, text=True, timeout=120, cwd=ROOT)


@needs_game
def test_save_card_wrapper_passes_the_options_on_and_makes_no_directory(home, generated):
    before = outside_state()
    # a bare --save-at: the wrapper adds no default scratch card, the program asks for the card name
    p = run_wrapper("--save-at", "pass:8000", "0", "--frames", "1")
    assert p.returncode == 2 and "unrecognized arguments" not in p.stderr and "--save-card" in p.stdout, (p.stdout, p.stderr)
    # names the wrapper once made directories for (a `..` path with an absent component, a new directory): the program refuses, nothing is made
    for name in ("newdir/../x.mcd", "../review-outside/../build/pc/cards/y.mcd", "fresh/card.mcd", "build/pc/cards/z.mcd"):
        p = run_wrapper("--save-at", "pass:8000", "0", "--save-card", name, "--frames", "1")
        assert p.returncode == 2 and "pc-game: setup error" in p.stdout, (name, p.stdout, p.stderr)
    p = run_wrapper("--save-at", "pass:8000", "0", "--save-card", TEST_NAME, "--card1-scratch", "--frames", "1")
    assert p.returncode == 2 and "no --card1" in p.stdout
    assert outside_state() == before
    assert not (ROOT / "review-outside").exists() and not (CARDS / "newdir").exists() and not (CARDS / "fresh").exists()
    # a good name goes through the wrapper unchanged
    p = run_wrapper("--save-at", "pass:8000", "0", "--save-card", TEST_NAME, "--frames", "1")
    assert p.returncode == 0 and (CARDS / TEST_NAME).stat().st_size == 131072, (p.stdout, p.stderr)


# a root that does not exist and is never created: `game_run.main` is given it, and every filesystem method of pathlib it could use is replaced for the duration of one call
SYNTH_ROOT = Path("/synthetic-game-run-root")
# the filesystem methods of pathlib.Path; those `main` needs are answered below without touching anything, every other one fails the test
FS_METHODS = ("stat", "lstat", "exists", "is_file", "is_dir", "is_symlink", "is_mount", "is_junction", "is_socket", "is_fifo", "is_block_device", "is_char_device",
              "resolve", "absolute", "readlink", "mkdir", "touch", "unlink", "rmdir", "rename", "replace", "chmod", "lchmod", "symlink_to", "hardlink_to", "samefile",
              "iterdir", "glob", "rglob", "walk", "open", "read_text", "read_bytes", "write_text", "write_bytes", "owner", "group", "expanduser")


# the `os` functions that reach the filesystem; during `capture_forwarded` each one raises and is recorded
RAW_FS_CALLS = ("stat", "lstat", "fstat", "open", "access", "listdir", "scandir", "mkdir", "makedirs", "unlink", "remove", "rmdir", "rename", "replace",
                "readlink", "symlink", "link", "chmod", "utime", "truncate", "realpath", "getcwd")


def capture_forwarded(monkeypatch, argv):
    """`game_run.main(argv)` on a synthetic root with no filesystem at all: the program/file checks, the path resolution, the directory creation and the log read are
    scoped mocks (recorded in `fs`), every other pathlib filesystem method raises, `disc_args` returns nothing and `run` only records the arguments it is given
    (it writes no log); argparse's translation lookup (`gettext`, which would `os.stat` the locale catalog) is the identity, and the `os` and `open` calls
    underneath are refused and recorded for the whole call, so the call makes no filesystem operation of any kind; returns the forwarded arguments and the list
    of mocked operations"""
    seen, fs, raw = [], [], []
    program, log = SYNTH_ROOT / "build" / "pc" / "pc_game", SYNTH_ROOT / "build" / "pc" / "pc_game.log"

    def forbidden(name):
        def refuse(self, *a, **kw):
            raise AssertionError(f"unexpected filesystem access: Path.{name}({self})")
        return refuse

    def is_file(self):
        fs.append(("is_file", self))
        return self == program

    def resolve(self, strict=False):
        fs.append(("resolve", self))
        assert self.is_absolute() and ".." not in self.parts
        return self

    def is_symlink(self):
        fs.append(("is_symlink", self))
        return False

    def mkdir(self, *a, **kw):
        fs.append(("mkdir", self))

    def read_text(self, *a, **kw):
        fs.append(("read_text", self))
        assert self == log
        return ""

    def raw_forbidden(name):
        def refuse(*a, **kw):
            raw.append((name, a[:1]))
            raise AssertionError(f"unexpected filesystem access: {name}{a[:1]}")
        return refuse

    def fake_run(program_, timeout, log_, extra, *rest, **kw):
        seen.append(list(extra))
        return True, "pc-game: exited with status 0"

    with monkeypatch.context() as m:
        for name in FS_METHODS:
            m.setattr(Path, name, forbidden(name))
        m.setattr(Path, "is_file", is_file)
        m.setattr(Path, "resolve", resolve)
        m.setattr(Path, "is_symlink", is_symlink)
        m.setattr(Path, "mkdir", mkdir)
        m.setattr(Path, "read_text", read_text)
        m.setattr(game_run, "ROOT", SYNTH_ROOT)
        m.setattr(game_run, "disc_args", lambda cue, extra, root=None: [])
        m.setattr(game_run, "run", fake_run)
        m.setattr(game_run.argparse, "_", lambda text: text)
        m.setattr(game_run.argparse, "ngettext", lambda one, many, n: one if n == 1 else many)
        for name in RAW_FS_CALLS:
            if hasattr(os, name):
                m.setattr(os, name, raw_forbidden("os." + name))
        m.setattr(builtins, "open", raw_forbidden("open"))
        assert game_run.main(argv) == 0
    assert not raw, raw                                 # nothing reached the operating system, even if `main` swallowed the refusal
    assert len(seen) == 1
    assert {op for op, _ in fs} <= {"is_file", "resolve", "is_symlink", "mkdir", "read_text"}
    assert all(str(p).startswith(str(SYNTH_ROOT)) for _, p in fs)       # nothing outside the synthetic root was even asked about
    return seen[0], fs


def test_the_forwarding_helper_touches_no_filesystem(monkeypatch):
    """the helper's own control: the synthetic root is never made, the mocked operations are the ones main performs, and a stray filesystem call fails"""
    _, fs = capture_forwarded(monkeypatch, ["--frames", "5"])
    assert {op for op, _ in fs} == {"is_file", "resolve", "is_symlink", "mkdir", "read_text"}
    with monkeypatch.context() as m:
        m.setattr(Path, "exists", lambda self: (_ for _ in ()).throw(AssertionError("unexpected filesystem access")))
        with pytest.raises(AssertionError, match="unexpected filesystem access"):
            SYNTH_ROOT.exists()


def test_the_forwarding_helper_refuses_the_underlying_os_and_open_calls(monkeypatch):
    """the no-filesystem control below the Path mocks: a stray `os.stat` or `open` inside `main` (here a stand-in for the locale lookup argparse
    makes when its translation is not mocked) fails the helper and is recorded, and the guards are gone again afterwards"""
    real_stat, real_open = os.stat, builtins.open
    for name, call in (("os.stat", lambda: os.stat("/")), ("open", lambda: open("/dev/null"))):
        def stray(self, *a, **kw):
            call()
            return None
        with monkeypatch.context() as m:
            m.setattr(game_run, "card_args", lambda *a, **kw: stray(None))
            with pytest.raises(AssertionError, match="unexpected filesystem access"):
                capture_forwarded(monkeypatch, ["--frames", "5"])
    assert os.stat is real_stat and builtins.open is real_open


def test_the_ordinary_invocation_gets_the_default_scratch_card(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5"])
    assert extra[extra.index("--card1") + 1].endswith("/build/pc/cards/game_run.mcd")
    assert extra.count("--card1") == 1 and extra.count("--card1-scratch") == 1


@pytest.mark.parametrize("forwarded", [
    ["--save-at", "pass:8000", "0"],
    ["--save-card", "x.mcd"],
    ["--save-at", "pass:8000", "0", "--save-card", "x.mcd"],
    ["--save-card", "x.mcd", "--save-at", "pass:8000", "0"],
])
def test_save_options_after_the_separator_get_no_default_card_and_pass_on_unchanged(monkeypatch, forwarded):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--", *forwarded])
    assert "--card1" not in extra and "--card1-scratch" not in extra
    start = extra.index(forwarded[0])
    assert extra[start:start + len(forwarded)] == forwarded


@pytest.mark.parametrize("own", [
    ["--save-at", "pass:8000", "0"],
    ["--save-card", "x.mcd"],
])
def test_each_save_option_alone_suppresses_the_default_card_in_both_spellings(monkeypatch, own):
    after, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--", *own])
    assert "--card1" not in after and "--card1-scratch" not in after
    parsed, _ = capture_forwarded(monkeypatch, ["--frames", "5", *own])
    assert "--card1" not in parsed and "--card1-scratch" not in parsed
    assert all(w in parsed for w in own)


@needs_game
def test_save_card_options_after_the_separator_get_no_default_card(home, generated):
    """the program's own --save-at/--save-card given after `--` (forwarded arguments, not the wrapper's parsed options) also suppress the
    default scratch card: the program sees them, no --card1 is added, and nothing is made outside build/pc/cards/"""
    before = outside_state()
    # a bare forwarded --save-at: no default card is added, so the program itself asks for the card name
    p = run_wrapper("--frames", "1", "--", "--save-at", "pass:8000", "0")
    assert p.returncode == 2 and "--save-card" in p.stdout and "no --card1" not in p.stdout, (p.stdout, p.stderr)
    # forwarded --save-card with a refused name: the program's refusal, no default scratch card file made
    p = run_wrapper("--frames", "1", "--", "--save-at", "pass:8000", "0", "--save-card", "a/b.mcd")
    assert p.returncode == 2 and "pc-game: setup error" in p.stdout, (p.stdout, p.stderr)
    assert outside_state() == before
    # a good forwarded name makes exactly that card, the same as the wrapper's own spelling
    p = run_wrapper("--frames", "1", "--", "--save-at", "pass:8000", "0", "--save-card", TEST_NAME)
    assert p.returncode == 0 and (CARDS / TEST_NAME).stat().st_size == 131072, (p.stdout, p.stderr)


# ---- T9l: `--state-at MOMENT STATE SUB` ---------------------------------------------------------------------------------------------------

@needs_game
def test_state_at_refuses_bad_words_and_makes_nothing(home):
    """the grammar (the unit test in pc_padtest has the full table): a bad moment, STATE or SUB, a second --state-at, a missing word: exit 2, one message"""
    before = outside_state()
    cases = [(["--state-at", "pass:0", "6", "0"], "--state-at: the moment"), (["--state-at", "pass:5", "256", "0"], "STATE is not 0..255"),
             (["--state-at", "pass:5", "6", "-1"], "SUB is not 0..255"), (["--state-at", "pass:5", "6x", "0"], "STATE is not 0..255"),
             (["--state-at", "pass:5", "6", "0", "--state-at", "pass:6", "6", "0"], "--state-at once"),
             (["--frames", "1", "--state-at", "pass:5", "6"], "unknown or incomplete")]                 # the third word missing: the end of the arguments
    for args, text in cases:
        p = run(home, "--no-card1", *args, *([] if args[0] == "--frames" else ["--frames", "1"]))
        assert p.returncode == 2 and text in p.stderr and "setup error" in p.stderr, (args, p.returncode, p.stderr)
    assert outside_state() == before and files(home) == []


@needs_game
def test_state_at_reports_what_it_wrote_once_and_the_run_goes_on(home):
    p = run(home, "--no-card1", "--state-at", "pass:3", "6", "0", "--frames", "6")
    assert p.returncode == 0 and "frames 6 reached" in p.stdout, (p.stdout, p.stderr)
    lines = [ln for ln in p.stdout.splitlines() if ln.startswith("pc_game: state-at ")]
    assert len(lines) == 1 and lines[0].startswith("pc_game: state-at state 6 sub 0 (screen record zeroed) at pass=3 "), lines
    p = run(home, "--no-card1", "--state-at", "pass:3", "4", "1", "--frames", "6")                  # another state: the two bytes only
    lines = [ln for ln in p.stdout.splitlines() if ln.startswith("pc_game: state-at ")]
    assert p.returncode == 0 and len(lines) == 1 and lines[0].startswith("pc_game: state-at state 4 sub 1 at pass=3 "), (p.stdout, p.stderr)
    p = run(home, "--no-card1", "--state-at", "pass:50", "6", "0", "--frames", "6")                 # a moment the run ends before: never written
    assert p.returncode == 0 and "state-at" not in p.stdout
    assert files(home) == []


# ---- T9q: `--support-at MOMENT` ----------------------------------------------------------------------------------------------------------

@needs_game
def test_support_at_refuses_bad_words_and_a_state_other_than_3(home):
    """a bad moment, a second --support-at, a missing word: exit 2, one message; and a run that is not in state 3 at the moment (the first passes are the
    boot, state 0) is a setup error that names the state and writes nothing; a moment the frame bound cuts off is exit 1 with a message that the request was never written"""
    before = outside_state()
    cases = [(["--support-at", "pass:0"], "--support-at: the moment"), (["--support-at", "9000"], "--support-at: the moment"),
             (["--support-at", "pass:5", "--support-at", "pass:6"], "--support-at once"), (["--frames", "1", "--support-at"], "unknown or incomplete")]
    for args, text in cases:
        p = run(home, "--no-card1", *args, *([] if args[0] == "--frames" else ["--frames", "1"]))
        assert p.returncode == 2 and text in p.stderr and "setup error" in p.stderr, (args, p.returncode, p.stderr)
    p = run(home, "--no-card1", "--support-at", "pass:3", "--frames", "6")
    assert p.returncode == 2 and "pc_game: setup error: --support-at: the game is in state " in p.stderr and "not in state 3" in p.stderr, (p.stdout, p.stderr)
    assert "support-at request" not in p.stdout
    p = run(home, "--no-card1", "--support-at", "pass:50", "--frames", "6")                         # a moment the run ends before: never written, and said so (exit 1)
    assert p.returncode == 1 and "pc_game: frames 6 reached" in p.stdout and "support-at request" not in p.stdout, (p.returncode, p.stdout, p.stderr)
    assert "pc_game: --support-at pass:50: the run ended at pass 6\n" in p.stderr, p.stderr
    assert "the request was never written and the SUPPORT screen was never entered" in p.stderr, p.stderr
    assert outside_state() == before and files(home) == []


def test_the_wrapper_passes_support_at_on_and_adds_the_default_card(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--support-at", "pass:9000"])
    i = extra.index("--support-at")
    assert extra[i:i + 2] == ["--support-at", "pass:9000"] and extra.count("--support-at") == 1
    assert "--card1-scratch" in extra


def test_the_wrapper_passes_state_at_on_and_adds_the_default_card(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--state-at", "pass:9000", "6", "0"])
    i = extra.index("--state-at")
    assert extra[i:i + 4] == ["--state-at", "pass:9000", "6", "0"] and extra.count("--state-at") == 1
    assert "--card1-scratch" in extra                      # unlike the save options, it is not a card generator: the scratch card is still the default


@needs_game
def test_the_save_screen_walk_writes_a_valid_save_and_the_cancelled_ones_write_nothing(home, generated):
    """T9l: `--state-at pass:7000 6 0` after the Continue presses, then presses at the save screen (the card choice, a slot, Yes / No), on a card the game's own
    save code made: a new slot gets a second file (the first untouched, every checksum of both valid by tools/pc/savesum_check.py, which shares no code with the
    game), the occupied slot is rewritten in place (same directory, only its own block changes), and a No at the question leaves every byte as it was"""
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import savesum_check
    walk = TEST_NAME + ".walk"
    active = TEST_NAME + "-2.0.walk"
    walk_names = [name + suffix for name in (walk, active) for suffix in ("", ".lock", ".tmp")]
    for n in walk_names:
        (CARDS / n).unlink(missing_ok=True)
    cont = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN", "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
            "--press", "cd:9+1300", "CROSS", "--press", "cd:9+1500", "CROSS", "--state-at", "pass:7000", "6", "0"]
    try:
        p = run_wrapper("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "10000", "--save-at", "pass:8000", "0", "--save-card", TEST_NAME,
                        "--save-stage", "5")
        assert p.returncode == 0, (p.stdout, p.stderr)
        base = (CARDS / TEST_NAME).read_bytes()
        assert savesum_check.check_card(base) == [("BASLUS-00603-DASH00", [])]

        (CARDS / walk).write_bytes(base)

        def walked(presses):
            # Start every walk from the same existing 2.0 card, excluding first-import changes.
            (CARDS / active).write_bytes(base)
            q = run_wrapper("--card1", f"build/pc/cards/{walk}", "--frames", "11500", *cont, *presses)
            assert q.returncode == 0 and "presses: all" in q.stdout and "stopped" not in q.stdout, (q.stdout, q.stderr)
            log = (ROOT / "build" / "pc" / "pc_game.log").read_text()
            assert log.count("pc_game: state-at state 6 sub 0 (screen record zeroed) at pass=7000 ") == 1, log[-1500:]
            assert "pc_game: progress 11500\n" in log, log[-1500:]
            assert (CARDS / walk).read_bytes() == base
            return (CARDS / active).read_bytes()

        # card 1, the empty second slot, Yes: DASH01 is new, DASH00 is as it was
        new = walked(["--press", "pass:9000", "CROSS", "--press", "pass:9250", "DOWN", "--press", "pass:9400", "CROSS", "--press", "pass:9900", "CROSS"])
        assert savesum_check.check_card(new) == [("BASLUS-00603-DASH00", []), ("BASLUS-00603-DASH01", [])]
        assert new[:2 * 128] == base[:2 * 128] and new[0x2000:0x4000] == base[0x2000:0x4000] and new[0x4000:0x4000 + 0x1F00] != bytes(0x1F00)
        assert [n for n, _ in savesum_check.entries(new)] == ["BASLUS-00603-DASH00", "BASLUS-00603-DASH01"]
        # card 1, the occupied first slot, Yes: the directory is the same, only block 1's save changed, and it is valid
        over = walked(["--press", "pass:9000", "CROSS", "--press", "pass:9250", "CROSS", "--press", "pass:9900", "CROSS"])
        assert savesum_check.check_card(over) == [("BASLUS-00603-DASH00", [])]
        assert over[:0x2000] == base[:0x2000] and over[0x4000:] == base[0x4000:] and over[0x2000:0x4000] != base[0x2000:0x4000]
        # the same slot, No: nothing written
        assert walked(["--press", "pass:9000", "CROSS", "--press", "pass:9250", "CROSS", "--press", "pass:9850", "RIGHT", "--press", "pass:9900", "CROSS"]) == base
        # Cancel at the card choice, and Memory card 2 with no card 2: nothing written
        assert walked(["--press", "pass:9000", "DOWN", "--press", "pass:9100", "DOWN", "--press", "pass:9200", "CROSS"]) == base
        assert walked(["--press", "pass:9000", "DOWN", "--press", "pass:9250", "CROSS"]) == base
    finally:
        for n in walk_names:
            (CARDS / n).unlink(missing_ok=True)


def test_the_wrapper_passes_save_car_on(monkeypatch):
    extra, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-at", "pass:8200", "1", "--save-card", "x.mcd",
                                               "--save-car", "3,1", "--save-car", "5,0"])
    assert "--card1" not in extra and "--card1-scratch" not in extra
    assert extra.count("--save-car") == 2 and extra[extra.index("--save-car"):][:4] == ["--save-car", "3,1", "--save-car", "5,0"]
    none, _ = capture_forwarded(monkeypatch, ["--frames", "5", "--save-at", "pass:8000", "0", "--save-card", "x.mcd"])
    assert "--save-car" not in none
