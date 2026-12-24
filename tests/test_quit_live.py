"""Real SDL event loop and disc, including the stopped-clock question."""
import os
from pathlib import Path

import pytest

from test_options_live import ROOT, WRAPS, NEW_GAME, PROMPT, TEXT, build_game, play


@pytest.fixture(scope="module")
def quit_game(tmp_path_factory):
    probe = "\n".join((ROOT / "tests" / name).read_text() for name in ("pc_options_live.c", "pc_quit_live.c"))
    return build_game(tmp_path_factory.mktemp("quit"), probe, [*WRAPS, "pc_video_pump"])


@pytest.mark.parametrize("case", ["keyboard", "pad", "start", "save"])
def test_confirm(quit_game, tmp_path, monkeypatch, case):
    shots = Path(os.environ.get("QUIT_SHOTS", tmp_path)) / case
    options = ["--scale", "2"]
    if case == "keyboard":
        script = "title~Return .45 !title =title Escape:90 .65 =alive Escape .65 Escape .65 Escape .65"
        answers = "ncey"
    elif case == "pad":
        script = "*pad title~Return .45 !title Right_Shift .65 =alive Right_Shift .65"
        answers = "cy"
    else:
        if case == "save":
            options.append("--save-anywhere")
        script = (NEW_GAME + PROMPT + TEXT + "play~Right,Z .30 Escape:90 ?menu .30 =alive !menu "
                  "Escape ?play .65 =closed Escape ?menu .30 Up Up .10 !quit Z .65 =back Z .65")
        answers = "ey"
    monkeypatch.setenv("ANSWERS", answers)
    run = play(quit_game, tmp_path, script, *options, shots=shots, timeout=300)
    print(run.text[-3000:], run.errors[-800:])
    assert run.code == 0 and "pc_game: window closed" in run.text
    assert run.text.count("question open ") == run.text.count("answer send ") == len(answers)
    assert "alive" in run.marks and "end" not in run.marks
    if case in ("start", "save"):
        assert [run.marks[k]["main"] for k in ("alive", "closed", "back")] == ["4", "3", "4"]
    else:
        assert "Select   Quit game" in run.marks["alive"]["overlay"]
