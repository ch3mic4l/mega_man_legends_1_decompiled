"""The memory cards' host side from the outside (M7 task 19, T4; docs/pc-port.md, "Memory card", "T4: host side"): what the automated tools pass to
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
