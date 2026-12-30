"""tools/pc/reactive_play.py's own verdicts (m7-reactive20a): the parts that decide without the game. The game's side is the MJS
GPU job of tools/pc/reactive_play.sh (docs/commands/pc.md); the lines have the form tests/vk_reactive_capture.h prints."""
import re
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
    assert 'printf("J %u %d %.6f %.6f %d %d\\n"' in capture      # what rp.shifts reads: seven words a line


def shift_lines(label, **other):
    """The replay's `shift:` lines of a group as the card run printed them (MJS 261229-170213-183e05: only the boss's effect stretch
    has pixels at rest with a known vector); other: "figure_31"="..." replaces one, None leaves it out."""
    lines = []
    for what in ("effect", "figure"):
        answer = "asked" if (label, what) == ("boss", "effect") else "no ground"
        for version in ("2.3", "3.1"):
            word = other.get(f"{what}_{version.replace('.', '')}", answer)
            if word is not None:
                lines.append(f"{label + '-' + what:<12} {version} shift: {word}")
    return "\n".join(lines) + "\n"


def test_the_verdict_needs_every_group_and_a_replay_of_each_kind():
    good = {"boss": (0, shift_lines("boss") + "replayed effect\ngroup boss: PASS\n"),
            "scene": (0, shift_lines("scene") + "replayed figure\ngroup scene: PASS\n")}
    rp.verdict(["boss", "scene"], True, good)
    for bad in ({"boss": good["boss"]}, {**good, "scene": (1, good["scene"][1])}, {**good, "scene": (0, shift_lines("scene") + "replayed figure\n")},
                {**good, "scene": (0, good["boss"][1])}):
        with pytest.raises(ValueError, match="failed groups .*scene"):
            rp.verdict(["boss", "scene"], False, bad)
    with pytest.raises(ValueError, match="each kind"):
        rp.verdict(["boss", "scene"], True, {**good, "scene": (0, shift_lines("scene") + "group scene: PASS\n")})
    rp.verdict(["scene"], False, {"scene": (0, shift_lines("scene") + "group scene: PASS\n")})
    rp.verdict(["window"], False, {"window": (0, "group window: PASS\n")})        # no replay, no shift line


@pytest.mark.parametrize("label,other,why", [
    ("boss", {"effect_31": "no ground"}, "expected"),       # a stretch that had ground lost it: the rule would no longer be asked
    ("boss", {"figure_31": "asked"}, "expected"),           # the entrance has no pixel with a vector; as it was before 12-28
    ("scene", {"effect_23": "asked"}, "expected"),          # the scripted scene has no pixel with a vector
    ("boss", {"effect_23": None}, "expected"),              # a version's line is missing
    ("scene", {"figure_31": "no ground\nscene-figure 3.1 shift: no ground"}, "two shift lines"),
    ("boss", {"figure_23": "not asked"}, "expected"),       # an answer the list does not know
])
def test_the_shift_rule_is_asked_exactly_where_the_list_says(label, other, why):
    rp.shifts_asked(label, shift_lines(label))
    with pytest.raises(ValueError, match=why):
        rp.shifts_asked(label, shift_lines(label, **other))
    if why == "expected":
        with pytest.raises(ValueError, match="expected"):
            rp.verdict([label], False, {label: (0, shift_lines(label, **other) + f"group {label}: PASS\n")})
    with pytest.raises(ValueError, match="expected"):
        rp.shifts_asked(label, "")


def test_the_shift_lines_are_the_replays_own():
    replay = (ROOT / "tools/pc/reactive_upscale.cpp").read_text()
    assert 'std::printf("%-12s %s shift: %s\\n", name, name_of(version), shift ? "asked" : "no ground");' in replay
    assert set(rp.GROUND.values()) == {"asked", "no ground"} and {g for g, _ in rp.GROUND} == set(rp.REPLAYED)


def test_a_failed_stretch_fails_the_group_with_every_reason():
    rp.stretches_done([])
    with pytest.raises(ValueError, match="scene effect: .* ended with 1; scene figure: .* ended with 1"):
        rp.stretches_done(["scene effect: the replay ended with 1", "scene figure: the replay ended with 1"])
    with pytest.raises(ValueError, match="boss figure"):
        rp.stretches_done(["boss figure: the replay ended with 1"])


def moving(first=3, last=12, begun="1", same=(), still=(), anew=()):
    """R and J lines of a run with the moving sample point: Halton-like shifts, the colour another than played()'s"""
    lines = []
    for p in range(1, last+1):
        colour = "00000000000000bb" if p in still else f"{0xcc00 + p:016x}"
        lines.append(f"R {p} 0 0 320 240 0 0 00000000000000aa {colour} 5000 {10*p}")
        if p >= first:
            k = p - 1 if p in same else p
            cut = "1 512" if p in anew else "0 0"
            lines.append(f"J {p} {begun} {(k % 8)/8 - .4375:.6f} {(k % 9)/9 - .4:.6f} {cut}")
    return "\n".join(lines) + "\n"


def sixth(cut):
    """moving() with pass 6's reset and cuts replaced (its J line ends in them; the R line of pass 7 follows it)"""
    text, n = re.subn(r"^(J 6 .*) 0 0$", rf"\1 {cut}", moving(), flags=re.M)
    assert n == 1
    return text


def test_the_moving_sample_point_is_refused_unless_every_pass_has_its_own_shift_and_picture():
    ref = rp.table(played(12), 12)
    assert rp.shifts(moving(), ref, 3, 12) == "10 passes, 10 different shifts, 0 begin anew, the picture another than the standing run's in 10"
    # two cuts one after the other (the scripted scene's stretch, MJS 261227-004316-f9be15): the second picture begins anew with the first shift again
    longer = rp.table(played(13), 13)
    assert rp.shifts(moving(last=13, same=(7,), anew=(6, 7)), longer, 3, 13).startswith("11 passes, 10 different shifts, 2 begin anew,")
    with pytest.raises(ValueError, match="pass 7 has the shift .* of the pass before and does not begin anew"):
        rp.shifts(moving(last=13, same=(7,), anew=(6,)), longer, 3, 13)
    with pytest.raises(ValueError, match="pass 6: reset 1 with cuts 0"):  # a reset without a cut, or a cut without one
        rp.shifts(sixth("1 0"), ref, 3, 12)
    with pytest.raises(ValueError, match="pass 6: reset 0 with cuts 16"):
        rp.shifts(sixth("0 16"), ref, 3, 12)
    with pytest.raises(ValueError, match="pass 3: its picture was not begun with a shift"):
        rp.shifts(moving(begun="0"), ref, 3, 12)
    with pytest.raises(ValueError, match="pass 2: no J line"):           # a stretch that begins before the shifts do
        rp.shifts(moving(), ref, 2, 12)
    with pytest.raises(ValueError, match="pass 3: no J line"):           # a run without the moving sample point
        rp.shifts(played(12), ref, 3, 12)
    with pytest.raises(ValueError, match="the shifts repeat"):           # a pass with the shift of the pass before
        rp.shifts(moving(same=(7,)), ref, 3, 12)
    with pytest.raises(ValueError, match="the shifts repeat"):           # fewer than eight different ones
        rp.shifts(moving(), ref, 3, 9)
    with pytest.raises(ValueError, match="pass 5: shift"):               # outside half a pixel
        rp.shifts(moving().replace("\nJ 5 1 ", "\nJ 5 1 0.75 0.1 0 0\nX "), ref, 3, 12)
    with pytest.raises(ValueError, match="standing run's in all but 5 passes"):     # the picture did not move in half of them
        rp.shifts(moving(still=range(3, 8)), ref, 3, 12)
    assert "in 6" in rp.shifts(moving(still=range(3, 7)), ref, 3, 12)
    # a stretch alone (--stretch) has no standing run: the shifts are held to the same rules, the picture is not compared
    assert rp.shifts(moving(still=range(3, 8)), None, 3, 12) == "10 passes, 10 different shifts, 0 begin anew, not held against a standing run"
    with pytest.raises(ValueError, match="the shifts repeat"):
        rp.shifts(moving(same=(7,)), None, 3, 12)
    with pytest.raises(ValueError, match="pass 3: its picture was not begun with a shift"):
        rp.shifts(moving(begun="0"), None, 3, 12)


def test_a_pass_with_a_24_bit_picture_is_refused():
    rows = rp.table(played(6), 6)
    assert rp.no_movie(rows, "x") == 6
    rows[3][rp.FIELDS.index("movie")] = "1"
    with pytest.raises(ValueError, match=r"x: a 24-bit picture \(a movie\) at pass \['4'\], 1 passes"):
        rp.no_movie(rows, "x")


def jump_lines(heights):
    return "".join(f"jump {p} 0 {heights(p)}\n" for p in range(5700, 6121))


def test_the_jump_needs_a_take_off_and_a_landing(capsys):
    """the game's height grows downwards: in the air it is below the ground's number"""
    air = lambda p: -900 if 5815 <= p <= 5840 else -700      # noqa: E731
    samples = rp.jumped("R 1\n" + jump_lines(air), "x")
    assert len(samples) == 421 and samples[110] == (5810, 0, -700)
    assert "jump ground -700 peak 5815 -900 landed 5841" in capsys.readouterr().out
    for heights, told in ((lambda p: -700, "no takeoff"), (lambda p: -900 if p >= 5815 else -700, "no landing"),
                          (lambda p: -700 + p % 7, "unstable jump start")):
        with pytest.raises(ValueError, match=told):
            rp.jumped(jump_lines(heights), "x")
    with pytest.raises(ValueError, match="x: no jump line"):
        rp.jumped(played(), "x")
    with pytest.raises(ValueError, match="jump gap"):
        rp.jumped(jump_lines(air).replace("jump 5900 0 -700\n", ""), "x")
    assert 'printf("jump %u %u %d\\n"' in (ROOT / "tests/vk_reactive_capture.h").read_text()


def test_a_quit_is_one_only_when_the_question_was_asked_and_the_program_ended_in_the_menu():
    states = {p: (4 if p >= 820 else 3, 0, 1, 2, 3) for p in range(1, 893)}
    text = "R 1\npc_game: window closed\nquestion-stops 9\n"
    assert rp.quit_run(states, text, 960, True) == (892, 9)
    for change, told in ((lambda s, t: (s, t.replace("pc_game: window closed\n", "")), "did not end by the question: 0 closing lines, 892 passes of 960"),
                         (lambda s, t: ({**s, **{p: s[1] for p in range(893, 961)}}, t), "did not end by the question: 1 closing lines, 960 passes"),
                         (lambda s, t: (s, t.replace("question-stops 9", "question-stops 0")), "never asked"),
                         (lambda s, t: (s, t.replace("question-stops 9\n", "")), "never asked"),
                         (lambda s, t: ({**s, 892: s[1]}, t), "last pass 892 is in main state 3")):
        with pytest.raises(ValueError, match=told):
            rp.quit_run(*change(states, text), 960, True)
    full = {p: (4 if p >= 820 else 3, 0, 1, 2, 3) for p in range(1, 961)}
    assert rp.quit_run(full, "question-stops 9\n", 960, False) == (960, 9)
    with pytest.raises(ValueError, match="the answer No ended the game"):
        rp.quit_run(states, text, 960, False)


def test_the_quit_keys_are_the_window_drivers_and_answer_inside_the_question():
    """Up twice and OK between the driver's START and its second START; Yes needs Right before OK, No has none"""
    import steady_window_game as swg
    assert all(0 < after < swg.RESUME - swg.PAUSE for after, _, _ in (*rp.QUIT_KEYS, rp.NO_AFTER))
    assert [k for _, k, down in rp.QUIT_KEYS if down] == ["Up", "Up", "Z"]
    assert [(k, d) for _, k, d in rp.YES] == [("Z", 0), ("Right", 1), ("Right", 0), ("Z", 1)] and "Right" not in [k for _, k, _ in rp.NO]
    assert [s for s, _, _ in rp.YES] == sorted(s for s, _, _ in rp.YES) and rp.YES[-1][0] >= 8
    source = (ROOT / "tests/steady_window_game.py").read_text()
    assert 'gdb.Breakpoint("pc_video_question_buttons")' in source and 'print(f"question-stops {asked}")' in source
    front = (ROOT / "src/pc/game/frontend.c").read_text()
    assert front.count("pc_video_question_buttons(") == 1 and "if (yes) close_window();" in front


def test_the_replays_sheets_become_pictures_and_a_broken_one_is_refused(tmp_path, monkeypatch):
    wrote = []
    monkeypatch.setenv("MJS_JOB_ID", "job-1")
    monkeypatch.setattr(rp.v.sp, "write_png", lambda dest, w, h, rgb: wrote.append((str(dest), w, h, rgb)))
    assert rp.sheets(tmp_path) == 0
    (tmp_path / "scene-effect-3.1.ppm").write_bytes(b"P6\n2 1\n255\n" + bytes(range(6)))
    assert rp.sheets(tmp_path) == 1
    assert wrote == [("/mjs/jobs/job-1/reactive-scene-effect-3.1.png", 2, 1, bytes(range(6)))]
    (tmp_path / "cut.ppm").write_bytes(b"P6\n2 1\n255\n" + bytes(5))       # planted: a picture cut short
    with pytest.raises(ValueError, match="5 bytes for 2x1"):
        rp.sheets(tmp_path)
    (tmp_path / "cut.ppm").write_bytes(b"P5\n2 1\n255\n" + bytes(6))
    with pytest.raises(ValueError, match="no P6 picture"):
        rp.sheets(tmp_path)
