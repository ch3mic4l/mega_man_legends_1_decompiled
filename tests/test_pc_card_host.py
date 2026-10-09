"""The memory cards' host side from the outside (M7 task 19, T4; docs/pc-card.md, "Memory card", "T4: host side"): what the automated tools pass to
`pc_game` (tools/pc/game_run.py's `card_args`), and the real `pc_game` with `HOME`/`XDG_DATA_HOME` pointed at a scratch directory under build/: a
run that names card 1 as a scratch card, or none, creates nothing; the default creates the user's card there; the option errors exit 2. The file
and write-back cases are in `pc_cardtest` (src/pc/cardtest/host_test.c). Needs `make pc-game`'s program (skipped without it); no game data."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import check_hygiene  # noqa: E402
import frame_run  # noqa: E402,F401
import game_run  # noqa: E402
import ramhash_run  # noqa: E402,F401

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
    card = home / "xdg" / "mml-port" / "cards" / "card1.mcd"
    assert card.stat().st_size == 131072 and files(home) == [
        "xdg", "xdg/mml-port", "xdg/mml-port/cards", "xdg/mml-port/cards/card1.mcd", "xdg/mml-port/cards/card1.mcd.lock"]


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


# --- the card generator (T9a): --save-at confines its card to this repository's build/ ----------------------------------------------------

SAVE = ("--save-at", "pass:8000", "0", "--save-stage", "5", "--frames", "1")


def tree(path):
    return sorted((str(p.relative_to(path)), p.is_symlink()) for p in path.rglob("*"))


@needs_game
def test_save_at_refuses_a_card_outside_build_and_creates_nothing(home):
    outside = home.parent.parent.parent.parent / "mml-save-at-outside"        # a sibling of the repository: not under build/
    before = tree(home)
    for card in (str(outside / "x.mcd"), "/tmp/mml-save-at-test.mcd", str(home / ".." / ".." / ".." / "x.mcd")):
        p = run(home, "--card1", card, *SAVE)
        assert p.returncode == 2 and "--save-at --card1" in p.stderr, (card, p.stderr)
    assert tree(home) == before
    assert not outside.exists() and not Path("/tmp/mml-save-at-test.mcd").exists()


@needs_game
def test_save_at_refuses_a_path_redirected_out_of_build(home, tmp_path):
    (home / "inside").mkdir()
    target = tmp_path / "target"
    target.mkdir()
    (home / "redirect").symlink_to(target)                                    # a directory link out of build/
    (home / "inside" / "card.mcd").symlink_to(tmp_path / "victim.mcd")        # a card file that is a link
    before = tree(home)
    for card in (home / "redirect" / "x.mcd", home / "inside" / "card.mcd"):
        p = run(home, "--card1", str(card), *SAVE)
        assert p.returncode == 2 and "--save-at --card1" in p.stderr, (card, p.stderr)
    assert tree(home) == before                                              # no card, lock or temporary file anywhere
    assert list(target.iterdir()) == [] and not (tmp_path / "victim.mcd").exists()


@needs_game
def test_save_at_refuses_a_scratch_or_absent_card(home):
    before = tree(home)
    p = run(home, "--card1", str(home / "a.mcd"), "--card1-scratch", *SAVE)
    assert p.returncode == 2 and "real card" in p.stderr
    p = run(home, "--no-card1", *SAVE)
    assert p.returncode == 2 and "real card" in p.stderr
    p = run(home, *SAVE)                                                     # no --card1: the user's default card would be written
    assert p.returncode == 2 and "real card" in p.stderr
    assert tree(home) == before


@needs_game
def test_save_at_wrapper_declares_the_options_and_refuses_a_scratch_card(home):
    p = subprocess.run([sys.executable, str(ROOT / "tools" / "pc" / "game_run.py"), "--save-at", "pass:8000", "0", "--frames", "1"],
                       capture_output=True, text=True, timeout=60, cwd=ROOT)
    assert p.returncode == 2 and "unrecognized arguments" not in p.stderr, p.stderr          # the default scratch card is refused by the program
    assert "pc-game: setup error" in p.stdout
