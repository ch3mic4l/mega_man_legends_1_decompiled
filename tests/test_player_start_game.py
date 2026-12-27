"""tests/player_start_game.py plays in a job of its own; here: a place that was not played to its end is told, never passed."""
from pathlib import Path
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import player_start_game as places
import test_options_live as live

SCRIPT = "?play =in !in .30 =end"


def result(folder, code=0, marks=("in", "end"), pictures=("in",)):
    folder.mkdir(exist_ok=True)
    for name in pictures:
        (folder / f"{name}.png").write_bytes(b"png")
    return places.faults(live.Live("".join(f"mark {m} pass=1\n" for m in marks), "", code), SCRIPT, folder)


def test_a_run_to_its_end_has_no_fault(tmp_path):
    assert result(tmp_path) == []


@pytest.mark.parametrize("fault, told", [({"code": 7}, "exit 7"), ({"marks": ("in",)}, "no mark end"), ({"marks": ("end",)}, "no mark in"),
                                         ({"pictures": ()}, "no picture in")])
def test_a_run_that_stopped_is_told(tmp_path, fault, told):
    assert result(tmp_path, **fault) == [told]


STILL = "away pass=50 ms=1500 took=1510 passes=1 waits=7 rel=0 cursor=1\n"


@pytest.mark.parametrize("line, told", [(STILL, []), ("", ["1 times away, 0 told"]), (STILL.replace("passes=1 ", "passes=90 "), ["away: the game went on without the focus"]),
                                        (STILL.replace("took=1510", "took=20"), ["away: the game went on before the focus was back"]),
                                        (STILL.replace("rel=0", "rel=1"), ["away: the mouse was not free without the focus"])])
def test_a_window_left_must_have_stood_still(tmp_path, line, told):
    assert places.faults(live.Live(line + "mark focus pass=51\n", "", 0), "*away:1500 .30 =focus", tmp_path) == told


def test_one_stuck_place_fails_the_whole_job(tmp_path, monkeypatch):
    monkeypatch.setattr(places.live, "build", lambda folder: None)
    monkeypatch.setattr(places, "PLACES", {"a": (None, SCRIPT), "b": (None, SCRIPT)})
    monkeypatch.setattr(places, "one", lambda job: (job[2], job[3], live.Live("", "", 0), ["exit 7"] if job[2:4] == ("b", "on") else []))
    with pytest.raises(SystemExit, match="NOT DONE: b on: exit 7"):
        places.main(tmp_path, "a", "b")
    places.main(tmp_path, "a")
