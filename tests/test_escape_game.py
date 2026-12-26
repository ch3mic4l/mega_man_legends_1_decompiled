"""tests/escape_game.py plays in a job of its own; here: its judge, on the marks of a real run (MJS 261225-112534-eb8427, 261225-115514-5ed603)."""
from pathlib import Path
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import escape_game as escape
import test_options_live as live

SCRIPT = "?play =in .60 =map Escape .60 =out Escape .60 =start"
WANT = "map 8 0000000000 = out 3 0000000000 = start 4 97* +"
ROW = "{kind} {name} pass=9 main={main} ops={ops} leaves=00 card=00000000 act=0 x={x} z=24671 text=0 moves={moves}"
MARKS = (("in", 3, "0000000000", 12), ("map", 8, "0000000000", 12), ("out", 3, "0000000000", 12), ("start", 4, "9700950000", 14), ("end", 4, "9700950000", 14))


def run(code=0, same_card=True, told="", x=6177, **changed):
    """A run's lines; NAME=(main, ops, moves) for one mark that is unlike the real one, NAME=None for one that is missing."""
    rows = [(n, *changed.get(n, rest)) for n, *rest in MARKS if changed.get(n, rest) is not None]
    text = "".join(ROW.format(kind="mark", name=n, main=main, ops=ops, moves=moves, x=x) + "\n" for n, main, ops, moves in rows)
    r = live.Live(text + told, "", code)
    r.script, r.same_card = SCRIPT, same_card
    return r


def test_the_real_run_passes():
    assert escape.judge(WANT, run()) == [] and escape.judge(WANT, run(), run()) == []


@pytest.mark.parametrize("fault, told", [
    ({"code": 7}, "exit 7"), ({"end": None}, "no mark ['end']"), ({"out": None}, "no mark ['out']"), ({"told": "window closed\n"}, "the window was closed"),
    ({"same_card": False}, "the card was written"), ({"out": (8, "0000000000", 12)}, "at out state 8"),
    ({"out": (3, "9700000000", 12)}, "at out state 3, windows 9700000000"), ({"map": (8, "0000000000", 13)}, "at map state 8, windows 0000000000, texts 12 -> 13"),
    ({"start": (4, "9700950000", 12)}, "at start state 4, windows 9700950000, texts 12 -> 12")])
def test_a_run_that_goes_another_way_is_told(fault, told):
    assert told in " ".join(escape.judge(WANT, run(**fault)))
    assert "Triangle: " in escape.judge(WANT, run(), run(**fault))[0]


def test_another_state_than_with_triangle_is_told_up_to_the_start_menu():
    assert escape.judge(WANT, run(), run(x=6178))[0].startswith("at in: x 6177, with Triangle 6178")
    assert escape.judge("", run(), run(start=(3, "0000000000", 12))) == []
    assert "at out: moves 12, with Triangle 13" in escape.judge("", run(), run(out=(3, "0000000000", 13)))[0]


def test_only_triangle_may_move_him_as_play_goes_on():
    """MJS 261225-121310-4df34a: Triangle still down as he comes back from the card screen makes him kick, from 6177 to 6150."""
    kicked, moved = run(), run()
    for name in ("out", "start", "end"):
        kicked.marks[name]["x"] = "6150"
        moved.marks[name]["x"] = "6150"
    assert escape.judge(WANT, run(), kicked) == []
    assert "at out: x 6150, with Triangle 6177" in escape.judge(WANT, moved, run())[0]
    kicked.marks["map"]["x"] = "6150"       # not in play
    assert "at map: x 6177, with Triangle 6150" in escape.judge(WANT, run(), kicked)[0]
    kicked.marks["map"]["x"], kicked.marks["out"]["act"] = "6177", "7"
    assert "at out: act 0, with Triangle 7" in escape.judge(WANT, run(), kicked)[0]


def test_every_place_says_what_it_wants():
    for name, (_, script, want) in escape.PLACES.items():
        order = escape.re.findall(r"(?<= )=(\w+)", " " + script)
        assert len(set(order)) == len(order) and "end" not in order, name
        rows = escape.table(want)
        assert rows and all(len(r) == 4 and r[3] in "+=" and order.index(r[0]) > 0 for r in rows), name
        after = order[order.index(rows[0][0]):]
        assert [r[0] for r in rows] == after or name in ("question", "words", "shop"), name


def test_every_fault_has_one_site_and_a_place():
    source = (escape.places.ROOT / escape.SOURCE).read_text()
    for name, (case, site, change) in escape.FAULTS.items():
        assert source.count(site) == 1 and change != site and case in escape.PLACES, name


def test_a_failed_place_fails_the_job(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(escape.live, "build", lambda folder: None)
    monkeypatch.setattr(escape, "PLACES", {"a": (None, SCRIPT, WANT), "b": (None, SCRIPT, WANT)})
    monkeypatch.setattr(escape, "play", lambda folder, program, name, place, card, back: run(code=7 * (name == "b" and back == "escape")))
    assert escape.main(tmp_path, "a") == 0 and escape.main(tmp_path, "a", "b") == 1
    assert "b FAIL Escape: exit 7" in capsys.readouterr().out
    for args in (("--fault", "a"), ("--random",), ("--other",)):
        with pytest.raises(SystemExit):
            escape.main(tmp_path, *args)
