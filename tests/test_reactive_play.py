"""tools/pc/reactive_play.py's own verdicts (m7-reactive20a): the parts that decide without the game. The game's side is the MJS
GPU job of tools/pc/reactive_play.sh (docs/commands/pc.md); the lines have the form tests/vk_reactive_capture.h prints."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tools")]

import reactive_play as rp  # noqa: E402

R = "R {} 0 0 320 240 0 0 00000000000000aa 00000000000000bb 5000 {}"
FLOORS = (0, 25)


def played(passes=4):
    return "\n".join(R.format(p, 10*p) for p in range(1, passes+1)) + "\n"


def mark(p, moved=500, low=(0, 25), fresh=0, known=700):
    return f"M {p} 3 {fresh} 0 {known} 0 0 0 300 0 600 {moved} 40 9 {low[0]} {low[1]} 120"


def marked(*lines):
    return "\n".join(lines) + "\n"


def test_twins_name_the_first_pass_and_field_that_differ():
    a, b = rp.table(played(), 4), rp.table(played(), 4)
    rp.twins(a, b, rp.FIELDS, "x")
    for i, name in enumerate(rp.FIELDS[1:], 1):
        bad = [row.copy() for row in b]
        bad[2][i] += "1"
        bad[3][i] += "1"
        with pytest.raises(ValueError, match=f"{name} differs first at pass 3"):
            rp.twins(a, bad, rp.FIELDS, "x")
    bad = [row[:-1] + ["7"] for row in b]
    rp.twins(a, bad, rp.FIELDS[:9], "on")       # the draws are not asked for there
    with pytest.raises(ValueError, match="4 passes against 3"):
        rp.twins(a, b[:3], rp.FIELDS, "x")
    with pytest.raises(ValueError, match="0 passes against 0"):
        rp.twins([], [], rp.FIELDS, "x")


@pytest.mark.parametrize("text", ["", played(3), played(5), played().replace("R 3 ", "R 2 "), played().replace("R 2 0 0 320", "R 2 0 320")])
def test_a_missing_repeated_or_short_pass_line_is_refused(text):
    with pytest.raises(ValueError, match="R line"):
        rp.table(text, 4)


def test_marks_hold_every_pixel_without_a_vector_to_the_floor():
    rows = rp.marks(marked("M 1 none", mark(2), mark(3)), 3, FLOORS)
    assert sorted(rows) == [2, 3] and rows[2][10] == 500 and rows[2][11] == 40
    with pytest.raises(ValueError, match="pass 3: transparency 24 below 25"):
        rp.marks(marked("M 1 none", mark(2), mark(3, low=(0, 24))), 3, FLOORS)
    with pytest.raises(ValueError, match="pass 2: reactive 11 below 12"):
        rp.marks(marked("M 1 none", mark(2, low=(11, 0)), mark(3, low=(12, 0))), 3, (12, 0))


@pytest.mark.parametrize("lines", [(), ("M 1 none", mark(2)), ("M 1 none", mark(2), mark(2)), ("M 1 none", mark(2), mark(3) + " 1"),
                                   ("M 1 none", mark(2), "M 3")])
def test_a_missing_repeated_or_other_mask_line_is_refused(lines):
    with pytest.raises(ValueError, match="M line"):
        rp.marks(marked(*lines), 3, FLOORS)


def test_a_run_whose_passes_all_have_no_mask_is_refused():
    with pytest.raises(ValueError, match="no pass with a mask"):
        rp.marks(marked("M 1 none", "M 2 none", "M 3 none"), 3, FLOORS)


def test_the_stretch_is_unbroken_and_has_the_most_movement_at_its_end():
    text = [mark(p, moved=1000 if 60 <= p <= 70 else 10) for p in range(1, 101)]
    rows = rp.marks(marked(*text), 100, FLOORS)
    assert rp.stretch(rows, 10) == (1000, 70)
    cut = rp.marks(marked(*text[:49], mark(50, fresh=1), *text[50:]), 100, FLOORS)
    assert rp.stretch(cut, 10)[0] == 10         # 35..70 holds the cut
    hole = rp.marks(marked(*text[:49], "M 50 none", *text[50:]), 100, FLOORS)
    assert rp.stretch(hole, 10)[0] == 10
    other = rp.marks(marked(*text[:49], *(mark(p, moved=1000 if p <= 70 else 10, known=701) for p in range(50, 101))), 100, FLOORS)
    assert rp.stretch(other, 10)[0] == 10       # another picture size from 50 on
    assert rp.stretch({p: rows[p] for p in range(1, rp.STRETCH)}, 10) == (0, 0)


@pytest.mark.parametrize("text, good", [("0 25 12 0", True), ("0 0 12 0", False), ("0 25 0 0", False), ("0 25 12", False), ("0 256 12 0", False)])
def test_the_floors_name_a_mark_for_each_version(monkeypatch, text, good):
    monkeypatch.setattr(rp.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, text + " \n", ""))
    if good:
        assert rp.floors_of() == [(0, 25), (12, 0)]
    else:
        with pytest.raises(ValueError, match="floors|both be empty"):
            rp.floors_of()


def test_the_fields_and_lengths_are_the_captures_and_the_replays():
    """written in three files: the capture's line, the replay's picture count, this tool"""
    capture, replay = (ROOT / "tests/vk_reactive_capture.h").read_text(), (ROOT / "tools/pc/reactive_upscale.cpp").read_text()
    assert 'printf("R ' + " ".join(["%u"]*5 + ["%d"]*2 + ["%016llx"]*2 + ["%zu", "%llu"]) + '\\n"' in capture
    assert f"FRAMES = {rp.STRETCH}," in replay


def test_the_verdict_needs_every_group_and_a_replay_of_each_kind():
    good = {"boss": (0, "replayed effect\ngroup boss: PASS\n"), "scene": (0, "replayed figure\ngroup scene: PASS\n")}
    rp.verdict(["boss", "scene"], True, good)
    for bad in ({"boss": good["boss"]}, {**good, "scene": (1, good["scene"][1])}, {**good, "scene": (0, "replayed figure\n")},
                {**good, "scene": (0, good["boss"][1])}):
        with pytest.raises(ValueError, match="failed groups .*scene"):
            rp.verdict(["boss", "scene"], False, bad)
    with pytest.raises(ValueError, match="each kind"):
        rp.verdict(["boss", "scene"], True, {**good, "scene": (0, "group scene: PASS\n")})
    rp.verdict(["scene"], False, {"scene": (0, "group scene: PASS\n")})
