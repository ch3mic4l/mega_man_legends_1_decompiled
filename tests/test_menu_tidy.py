"""The judges of tests/menu_tidy_game.py (m7-menutidy20a): each is given a run as the game would print it, sound and with one thing wrong, and
has to name the fault. No disc and no program: the real runs are the job's (docs/commands/pc.md)."""
import random
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import menu_tidy_game as mt
from test_options_live import Live

BASE = dict(vblank=7, main=3, stage=0, scene="0/00", title=0, x=10, y=-1, z=20, yaw=0, pitch=0, act=1, fire="00", pad="0000", seen="0000", moves=0, text=0,
            page=0, row=-1, sub=0, crosshair="1/1", sets=0, clocks=0, sights=0, sight=0, full=0, overlay="[]", drawn="[]", high="[]")


def run(marks, twin=()):
    """A run's output: marks as (name, {field: value}), twin lines as (memory, picture) per pass."""
    out = [f"twin {n + 1} {m:016x} {p:016x} 00000001 {m:016x} {m:016x}" for n, (m, p) in enumerate(twin)]
    for at, (name, fields) in enumerate(marks):
        row = {**BASE, "pass": 100 * (at + 1), **fields}
        out.append(f"mark {name} " + " ".join(f"{k}={v}" for k, v in row.items()))
    return Live("\n".join(out) + "\n", "", 0)


MENU = [("start", dict(main=4, sets=700)), ("card", dict(main=6, sets=900)), ("list", dict(main=2, sets=1500)), ("start2", dict(main=4, sets=2000))]
WANTED = [name for name, _ in MENU]


def changed(marks, name, **fields):
    return [(n, {**f, **fields} if n == name else f) for n, f in marks]


def test_a_run_without_a_clock_passes_and_each_fault_is_named():
    assert mt.clock_faults(run(MENU), WANTED) == []
    assert mt.clock_faults(run(changed(MENU, "start2", clocks=1)), WANTED) == ["1 of 2000 lists hold a play time"]              # in some pass between the marks
    assert mt.clock_faults(run(changed(MENU, "card", overlay="[Play time 00:01:02|]")), WANTED) == ["mark card: 'Play time 00:01:02' is drawn"]
    assert mt.clock_faults(run(changed(MENU, "start", overlay="[Save|Real time 00:01:02|]")), WANTED) == ["mark start: 'Real time 00:01:02' is drawn"]
    assert mt.clock_faults(run(changed(MENU, "start2", full=3)), WANTED) == ["3 lists were too long to judge"]
    assert mt.clock_faults(run(MENU[:3]), WANTED) == ["no mark start2"]                                                        # it never came back to START
    assert mt.clock_faults(run([(n, {**f, "sets": 90}) for n, f in MENU]), WANTED)[0].startswith("only 90 lists")              # too short to say anything
    assert mt.clock_faults(Live("", "", 0), WANTED)[-1] == "no mark with the lists' counts: nothing was looked at"
    assert mt.clock_faults(run([(n, {k: v for k, v in f.items() if k != "sets"}) for n, f in MENU]), WANTED) == ["only 0 lists were handed to the window, fewer than 600: the run was too short to say anything"]
    # the game's own time in a text box is no line of ours only if it is not in the layer: a line there with a time is refused whatever it is called
    assert mt.clock_faults(run(changed(MENU, "list", overlay="[Clear time 01:02:03|]")), WANTED) == ["mark list: 'Clear time 01:02:03' is drawn"]


END_ON = [("in", dict(stage=21, sets=100)), ("e1", dict(stage=21, sets=300)),
          ("e2", dict(stage=21, sets=500, clocks=40, overlay="[Real time 00:00:07 (imported)|]")),
          ("e3", dict(stage=21, sets=700, clocks=240, overlay="[Real time 00:00:07 (imported)|]")), ("e4", dict(stage=1, sets=900, clocks=260))]
END_OFF = [(n, {**f, "clocks": 0, "overlay": "[]"}) for n, f in END_ON]


def test_the_endings_line_is_wanted_with_the_option_and_refused_without():
    assert mt.ending_faults(run(END_ON), run(END_OFF), 21) == []
    plain = changed(changed(END_ON, "e2", overlay="[Real time 01:00:00|]"), "e3", overlay="[Real time 01:00:00|]")
    assert mt.ending_faults(run(plain), run(END_OFF), 21) == []                                     # a save of 2.0's own: no "(imported)"
    assert mt.ending_faults(run(END_OFF), run(END_OFF), 21) == ["option on: no mark has the line Real time HH:MM:SS"]
    assert mt.ending_faults(run(END_ON), run(END_ON), 21)[0].startswith("option off: lists, with a time")
    assert "option off: mark e2: 'Real time 00:00:07 (imported)' is drawn" in mt.ending_faults(run(END_ON), run(END_ON), 21)
    assert mt.ending_faults(run(changed(END_ON, "e2", stage=3)), run(END_OFF), 21)[0] == "option on: mark e2 has the line in stage 3, not 21"
    assert mt.ending_faults(run(changed(END_ON, "e1", clocks=5)), run(END_OFF), 21) == ["option on: mark e1 before the clear-time screen already counts a list with a time"]
    assert mt.ending_faults(run(changed(END_ON, "e1", overlay="[Play time 00:00:07|]")), run(END_OFF), 21) == ["option on: another line with a time, e1: 'Play time 00:00:07'"]
    assert mt.ending_faults(run(END_ON), run(END_OFF[:4]), 21)[0] == "the two runs have other marks: ['e4']"
    assert mt.ending_faults(run(END_ON), run(changed(END_OFF, "e3", stage=1)), 21) == ["option off: mark e3 is in stage 1, the other run in 21"]
    assert mt.ending_faults(run(END_ON), run(changed(END_OFF, "e4", clocks=1)), 21) == ["option off: lists, with a time, with a mark, too long: (900, 1, 0, 0)"]


SAMPLE_ON = "[36;92;60;Crosshair color|200;92;30;White|40;190;150;The color of the aiming mark. Works at once.|]"
SAMPLE_OFF = "[36;92;60;Crosshair color|200;92;30;White|40;190;90;Crosshair is off|]"


def pair(passes=1600):
    rng = random.Random(7)
    lines = [(rng.getrandbits(64), rng.getrandbits(64)) for _ in range(passes)]
    on = [("begin", dict(sets=10, sights=4)), ("preview1", dict(main=4, page=1, row=5, sets=900, sights=500, sight=1, drawn=SAMPLE_ON)), ("end", dict(sets=1700, sights=1100, sight=1))]
    off = [("begin", dict(sets=10, crosshair="0/0")), ("preview1", dict(main=4, page=1, row=5, sets=900, crosshair="0/0", drawn=SAMPLE_OFF)), ("end", dict(sets=1700, crosshair="0/0"))]
    return lines, on, off


def test_the_twins_of_the_crosshair_pass_and_each_fault_is_named():
    lines, on, off = pair()
    good = mt.twin_faults(run(on, lines), run(off, lines), ["preview1"])
    assert good == []
    other = list(lines)
    other[700] = (other[700][0] ^ 1, other[700][1])         # one bit of the game's memory on one pass
    assert mt.twin_faults(run(on, lines), run(off, other), ["preview1"])[0].startswith("first differing pass 701: ")
    other = list(lines)
    other[1599] = (other[1599][0], other[1599][1] ^ 1)      # the game's picture on the last pass
    assert mt.twin_faults(run(on, lines), run(off, other), ["preview1"])[0].startswith("first differing pass 1600: ")
    assert mt.twin_faults(run(on, lines), run(off, lines[:-1]), ["preview1"]) == ["1600 passes with the crosshair and 1599 without, want the same number and at least 1500"]
    assert mt.twin_faults(run(on, lines[:900]), run(off, lines[:900]), ["preview1"])[0].startswith("900 passes with the crosshair and 900 without")
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", sights=1), lines), ["preview1"]) == ["crosshair off: an aiming mark in 1 of 1700 lists"]
    assert mt.twin_faults(run(changed(on, "end", sights=20), lines), run(off, lines), ["preview1"]) == ["the twin with the crosshair shows a mark in 20 lists only: the script does not aim"]
    # a place where nobody aims (a shop, the demo) asks for no mark in the on twin; one in the off twin is refused all the same, and so is a short run
    assert mt.twin_faults(run(changed(on, "end", sights=0), lines), run(off, lines), ["preview1"], aims=0) == []
    assert mt.twin_faults(run(changed(on, "end", sights=0), lines), run(changed(off, "end", sights=1), lines), ["preview1"], aims=0) == ["crosshair off: an aiming mark in 1 of 1700 lists"]
    assert mt.twin_faults(run(changed(on, "end", sights=29), lines), run(off, lines), ["preview1"], aims=30) == ["the twin with the crosshair shows a mark in 29 lists only: the script does not aim"]
    # (the helper's marks stand at passes 100, 200 and 300: 299 lines also stop before the last of them, which each run is told first)
    assert mt.twin_faults(run(on, lines[:299]), run(off, lines[:299]), passes=300, aims=0) == [
        "the twin lines with the crosshair end at pass 299, before the last mark's pass 300: the end of the run was not compared",
        "the twin lines without end at pass 299, before the last mark's pass 300: the end of the run was not compared",
        "299 passes with the crosshair and 299 without, want the same number and at least 300"]
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", yaw=4), lines), ["preview1"]) == ["mark end: yaw is 0 with the crosshair and 4 without"]
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", pitch=-3), lines), ["preview1"]) == ["mark end: pitch is 0 with the crosshair and -3 without"]
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", fire="01"), lines), ["preview1"]) == ["mark end: fire is 00 with the crosshair and 01 without"]
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", sets=1699), lines), ["preview1"]) == ["lists handed to the window: 1700 and 1699, too long to judge 0 and 0"]
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", crosshair="1/0"), lines), ["preview1"])[0].startswith("the Crosshair row as in force/stored at the marks: ")
    assert mt.twin_faults(run(on, lines), run(off[:2], lines), ["preview1"])[0] == "other marks: ['end']"
    # the sample: a mark left in it, the reason missing, the on twin greyed, a visit that never came to the rows, a visit that never happened
    assert mt.twin_faults(run(on, lines), run(changed(off, "preview1", sight=1), lines), ["preview1"]) == ["mark preview1, crosshair off: the sample has 1 marks, the reason is drawn"]
    assert mt.twin_faults(run(on, lines), run(changed(off, "preview1", drawn=SAMPLE_ON), lines), ["preview1"]) == ["mark preview1, crosshair off: the sample has 0 marks, the reason is not drawn"]
    assert mt.twin_faults(run(changed(on, "preview1", sight=0), lines), run(off, lines), ["preview1"]) == ["mark preview1, crosshair on: the sample has 0 marks, the reason is not drawn"]
    assert mt.twin_faults(run(changed(on, "preview1", drawn="[36;92;60;Control scheme|]"), lines), run(off, lines), ["preview1"]) == ["mark preview1: not on the Controls page with the mark's rows drawn"]
    assert mt.twin_faults(run(on, lines), run(off, lines), ["preview1", "preview2"]) == ["no mark preview2"]


PAGE = dict(drawn="[136;32;48;Options|40;64;84;Control scheme|28;64;12;#|40;76;54;Crosshair|40;190;200;Shows the aiming mark. Works at once.|]", high="[12.0|12.0|12.0|12.0|12.0|]")


def test_the_page_judge_names_what_is_missing_what_is_there_and_what_lies_outside():
    assert mt.page_faults(PAGE, ["Control scheme", "Crosshair"], ["Key bindings"]) == []
    assert mt.page_faults(PAGE, ["Crosshair color"]) == ["'Crosshair color' is not drawn"]
    assert mt.page_faults(PAGE, [], ["Crosshair"]) == ["'Crosshair' is drawn"]
    wide = dict(PAGE, drawn=PAGE["drawn"].replace("40;190;200;", "40;190;260;"))
    assert mt.page_faults(wide, []) == ["'Shows the aiming mark. Works at once.' reaches from x 40 to 300, outside 28..292"]
    low = dict(PAGE, drawn=PAGE["drawn"].replace("40;76;54;Crosshair", "40;172;54;Crosshair"))       # a tenth row drawn below a window of nine lines
    assert mt.page_faults(low, []) == ["'Crosshair' at y 172, 12 high, lies in none of the three windows"]
    out = dict(PAGE, drawn=PAGE["drawn"].replace("28;64;12;#", "14;64;12;#"))                        # the cursor's picture left of the window
    assert mt.page_faults(out, []) == ["'#' reaches from x 14 to 26, outside 28..292"]
    assert mt.page_faults(dict(PAGE, high="[12.0|]"), [])[0].startswith("the page's drawing cannot be read")
    assert mt.page_faults({}, [])[0].startswith("the page's drawing cannot be read")


def test_both_twins_have_to_reach_the_last_marks_pass():
    """Finding 1 of the review of m7-menutidy20afix1: two runs that lost the same end were compared up to where they stopped, and passed. The
    marks are lines of their own with their pass, so the last of them says where the twin lines have to reach, in each run."""
    lines, on, off = pair()
    on, off = changed(on, "end", **{"pass": 1600}), changed(off, "end", **{"pass": 1600})
    assert mt.twin_faults(run(on, lines), run(off, lines), ["preview1"]) == []                      # as a real run ends: the last line is the last mark's pass
    short = "the twin lines {} end at pass 1599, before the last mark's pass 1600: the end of the run was not compared"
    unequal = "1600 passes with the crosshair and 1599 without, want the same number and at least 1500"
    assert mt.twin_faults(run(on, lines[:-1]), run(off, lines[:-1]), ["preview1"]) == [short.format("with the crosshair"), short.format("without")]
    assert mt.twin_faults(run(on, lines), run(off, lines[:-1]), ["preview1"]) == [short.format("without"), unequal]
    assert mt.twin_faults(run(on, lines[:-1]), run(off, lines), ["preview1"]) == [short.format("with the crosshair"), unequal.replace("1600 passes with the crosshair and 1599", "1599 passes with the crosshair and 1600")]
    # the nearest cases that are whole: a run whose last mark is a pass earlier, with a line fewer; and lines after the last mark
    early = [changed(side, "end", **{"pass": 1599}) for side in (on, off)]
    assert mt.twin_faults(run(early[0], lines[:-1]), run(early[1], lines[:-1]), ["preview1"]) == []
    assert mt.twin_faults(run(early[0], lines), run(early[1], lines), ["preview1"]) == []
    # the bound is the LAST mark's, whichever line of the run it stands in
    late = changed(off, "begin", **{"pass": 1601})
    assert mt.twin_faults(run(on, lines), run(late, lines), ["preview1"])[0] == "the twin lines without end at pass 1600, before the last mark's pass 1601: the end of the run was not compared"
    # a mark whose pass cannot be read gives no bound: that is said, never taken as reached
    assert mt.twin_faults(run(on, lines), run(changed(off, "end", **{"pass": "x"}), lines), ["preview1"])[0] == "a mark of the run without has no pass: where its twin lines have to end is not known"
    text = re.sub(r" pass=1600\b", "", run(on, lines).text)
    assert " pass=" not in text.splitlines()[-1] and text.count(" pass=") == 2
    assert mt.twin_faults(Live(text, "", 0), run(off, lines), ["preview1"])[0] == "a mark of the run with the crosshair has no pass: where its twin lines have to end is not known"


def gmark(rows, cursor, **more):
    """The Graphics page at a mark with the cursor on rows[cursor]: the heading, nine rows from the top (or the last nine) and the help line."""
    first = len(rows) - 9 if cursor >= 9 else 0
    drawn = ["136;32;48;Options", "40;32;60;Graphics"]
    drawn += [f"40;{62 + 12 * n};90;{label}" for n, (_, label) in enumerate(rows[first:first + 9])]      # the list window: 62, 108 high
    drawn += [f"28;{62 + 12 * (cursor - first)};12;#", "40;190;200;What the row does. Works at once."]
    return {"page": "2", "row": str(rows[cursor][0]), "drawn": "[" + "|".join(drawn) + "|]", "high": "[" + "12.0|" * len(drawn) + "]", **more}


def round_the_page(rows, total=11):
    return {f"g{k}": gmark(rows, k % len(rows)) for k in range(total + 2)}


def test_the_graphics_page_judge_wants_the_tables_rows_once_round_and_the_upscalers_two():
    """The rows are the agreed table's (ids 9 to 19 on the page, the newest two ids elsewhere); a program without the renderer leaves five out."""
    rows, fewer = mt.graphics_rows()
    labels = [label for _, label in rows]
    assert labels == ["Display", "Renderer", "Resolution", "Smooth edges", "Upscaler", "Upscaler quality", "Frame rate", "Fix flicker", "Steady models", "Scaling", "Filter"]
    assert [label for _, label in fewer] == ["Display", "Upscaler", "Upscaler quality", "Fix flicker", "Scaling", "Filter"]
    assert [i for i, _ in rows] == list(range(9, 20))
    for page in (rows, fewer):
        good = round_the_page(page)
        assert mt.graphics_faults(good, rows, fewer) == []
        assert mt.graphics_faults({k: v for k, v in good.items() if k != "g12"}, rows, fewer) == ["no mark g12"]          # the cursor did not come round
        assert mt.graphics_faults({}, rows, fewer) == [f"no mark g{k}" for k in range(13)]
        assert mt.graphics_faults({**good, "g3": dict(good["g3"], page="1")}, rows, fewer) == ["mark g3: page 1, not 2 (Graphics)"]
        up = labels.index("Upscaler") if page is rows else 1
        # the quality row left out of the page, the two the other way round, a row twice, the cursor stuck at the end
        for name, other in (("without the quality", page[:up + 1] + page[up + 2:]), ("swapped", page[:up] + [page[up + 1], page[up]] + page[up + 2:]),
                            ("twice", page[:up + 1] + page[up:])):
            found = mt.graphics_faults(round_the_page(other), rows, fewer)
            assert len(found) == 1 and found[0].startswith("the cursor's rows ["), (name, found)
        stuck = {**good, **{f"g{k}": good[f"g{len(page) - 1}"] for k in range(len(page), 13)}}
        assert mt.graphics_faults(stuck, rows, fewer)[0].startswith("the cursor's rows [")
        # a row under the cursor that is not drawn; the upscaler's label gone from the top; a text out of its window; a drawing that cannot be read
        gone = dict(good[f"g{up + 1}"], drawn=good[f"g{up + 1}"]["drawn"].replace("Upscaler quality", "Upscaler quantity"))
        assert mt.graphics_faults({**good, f"g{up + 1}": gone}, rows, fewer) == [f"g{up + 1}: 'Upscaler quality' is not drawn"]
        assert mt.graphics_faults({**good, "g0": dict(good["g0"], drawn=good["g0"]["drawn"].replace(";Upscaler|", ";Upscale|"))}, rows, fewer) == ["g0: 'Upscaler' is not drawn"]
        wide = dict(good["g2"], drawn=good["g2"]["drawn"].replace("40;190;200;", "40;190;260;"))
        assert mt.graphics_faults({**good, "g2": wide}, rows, fewer) == ["g2: 'What the row does. Works at once.' reaches from x 40 to 300, outside 28..292"]
        assert mt.graphics_faults({**good, "g4": dict(good["g4"], high="[12.0|]")}, rows, fewer)[0].startswith("g4: the page's drawing cannot be read")
        assert mt.graphics_faults({**good, "g5": {k: v for k, v in good["g5"].items() if k != "row"}}, rows, fewer)[0].startswith("the cursor's rows [")
    # a table that lost one of the two rows, or has the quality elsewhere, is refused before any mark is read
    assert mt.graphics_faults(round_the_page(rows), [r for r in rows if r[1] != "Upscaler quality"], fewer)[0].startswith("the table's Graphics rows have no ['Upscaler quality']")
    assert mt.graphics_faults(round_the_page(rows), rows, [r for r in fewer if r[1] != "Upscaler"])[0].startswith("the table's Graphics rows have no ['Upscaler']")
    moved = [r for r in rows if r[1] != "Upscaler quality"] + [r for r in rows if r[1] == "Upscaler quality"]
    assert mt.graphics_faults(round_the_page(moved), moved, fewer)[0].startswith("the table's Graphics rows have no []")


@pytest.mark.parametrize("make,seeds", [(mt.mouse_script, mt.MOUSE_SEEDS), (mt.pad_script, mt.PAD_SEEDS)])
def test_the_random_scripts_are_fixed_by_their_seeds_and_never_change_a_row(make, seeds):
    """The same seed gives the same script; two seeds differ; each visits the Controls page, where it only moves the cursor (a press to the side
    there would change a row in the one twin and not in the greyed other, which is no fault of the crosshair)."""
    import player_start_game as psg
    scripts = [make(seed, psg) for seed in seeds]
    assert scripts == [make(seed, psg) for seed in seeds] and len(set(scripts)) == len(seeds)
    for script in scripts:
        visits = script.split("?options")[1:]
        assert len(visits) >= 2 and script.count("=preview") == len(visits) and script.endswith("=end")
        for visit in visits:
            page = visit.split("?menu")[0].split()
            keys = psg.KEYS["on" if make is mt.mouse_script else "off"]
            assert set(page) <= {".30", ".20", "2", keys["D"], keys["TRI"]} | {w for w in page if w[0] in "=!"}, page


def test_the_fight_is_fixed_by_its_seed_and_has_every_move():
    """The boss place's random fight: the same seed the same words, another seed other words; quick turns, the special weapon's button, the
    lock-on button, shots and its six marks are in it, and no word that opens a menu or changes a row."""
    import player_start_game as psg
    keys = psg.KEYS["on"]
    a = mt.fight(mt.FIGHT, keys)
    assert a == mt.fight(mt.FIGHT, keys) != mt.fight(mt.FIGHT + 1, keys)
    words = a.split()
    assert [w for w in words if w[0] == "="] == [f"=f{i}" for i in range(6)] and [w for w in words if w[0] == "!"] == [f"!f{i}" for i in range(6)]
    for start in (keys["L2"] + ":", keys["TRI"] + ":", "*mb:3:1", "*down", "Space:"):
        assert any(w.startswith(start) for w in words), start
    assert not any("Return" in w or "~" in w or w[0] in "?%@" for w in words)
    assert set(mt.PLACES) <= set(psg.PLACES) and all(isinstance(aims, int) for aims, _, _ in mt.PLACES.values())
    assert {n: (aims, seen) for n, (aims, seen, _) in mt.PLACES.items() if aims or seen} == {"boss": (100, ("f1", "f3", "f5"))}     # the one armed place


# --- m7-menutidy20afix1: a twin line that is not whole or not in its place, both sides of the ending, scheme 1.0, a special weapon in his hand ---

def spoiled(lines, at, text):
    """A run's output with the twin line of pass `at` replaced by `text` (None: taken out)."""
    out = run([], lines).text.splitlines()
    out[at - 1:at] = [] if text is None else [text]
    return "\n".join(out) + "\n"


def with_marks(text, marks):
    return Live(text + run(marks).text, "", 0)


@pytest.mark.parametrize("text,why", [
    ("twin 701 invalid", "a twin line that cannot be read, after pass 700: 'twin 701 invalid'"),                 # the review's own probe
    ("twin 701 00000000000000aa 00000000000000bb 00000001 00000000000000aa", "a twin line that cannot be read, after pass 700"),       # a field short
    ("twins 701", "a twin line that cannot be read, after pass 700"),
    (None, "the twin line after pass 700 is of pass 702: a line is missing, there twice or out of its order"),
    ("twin 700 00000000000000aa 00000000000000bb 00000001 00000000000000aa 00000000000000aa", "the twin line after pass 700 is of pass 700"),   # doubled
    ("twin 702 00000000000000aa 00000000000000bb 00000001 00000000000000aa 00000000000000aa", "the twin line after pass 700 is of pass 702"),   # out of order
])
def test_a_twin_line_that_is_not_whole_or_not_in_its_place_is_refused_in_both_twins_alike(text, why):
    """Review finding 3: the same damage in both runs gave two equal, shorter lists, and the pair passed with pass 701 never compared."""
    lines, on, off = pair()
    bad = spoiled(lines, 701, text)
    for a, b in ((with_marks(bad, on), with_marks(bad, off)), (with_marks(bad, on), run(off, lines)), (run(on, lines), with_marks(bad, off))):
        found = mt.twin_faults(a, b, ["preview1"])
        assert len(found) == 1 and found[0].startswith(why) and found[0].endswith(": nothing was compared"), found
        assert mt.passes(a if a.text.startswith(bad) else b) == "unreadable"
    assert mt.twin_faults(with_marks(spoiled(lines, 701, lines and run([], lines).text.splitlines()[700]), on), run(off, lines), ["preview1"]) == []   # the line put back
    first = spoiled(lines, 1, None)             # the first pass is 1: a run that begins later lost its start
    assert mt.twin_faults(with_marks(first, on), with_marks(first, off), ["preview1"])[0].startswith("the twin line after pass 0 is of pass 2")


def test_the_ending_counts_its_lists_on_both_sides():
    """Review finding 4: a list too long to judge in the run with the option was not looked at."""
    assert mt.ending_faults(run(changed(END_ON, "e4", full=1)), run(END_OFF), 21) == ["option on: lists, with a time, with a mark, too long: (900, 260, 0, 1)"]
    assert mt.ending_faults(run(END_ON), run(changed(END_OFF, "e4", full=1)), 21) == ["option off: lists, with a time, with a mark, too long: (900, 0, 0, 1)"]
    assert mt.ending_faults(run(changed(END_ON, "e4", sets=899)), run(END_OFF), 21) == ["lists handed to the window: 899 with the option and 900 without"]
    nothing = Live(re.sub(r" sets=\d+", "", run(END_ON).text), "", 0)         # no mark says how many lists there were
    assert " sets=" in run(END_ON).text and " sets=" not in nothing.text
    assert "option on: lists, with a time, with a mark, too long: None" in mt.ending_faults(nothing, run(END_OFF), 21)
    assert mt.ending_faults(run(END_ON), run(END_OFF), 21) == []


OLD_SAMPLE = "[36;92;60;Crosshair color|200;92;30;White|40;190;120;Needs control scheme 2.0|]"


def old_pair():
    lines, _, _ = pair()
    on = [("begin", dict(sets=10)), ("preview1", dict(main=4, page=1, row=5, sets=900, sights=300, sight=1, drawn=OLD_SAMPLE)), ("end", dict(sets=1700, sights=300))]
    off = [(n, {**f, "crosshair": "1/0"}) for n, f in on]
    return lines, on, off


def test_scheme_1_0_with_the_row_stored_off_is_judged_by_its_own_counts():
    """The row is greyed there and reads On: in force 1, stored 0. No mark in play in either twin, the default mark in the sample of both."""
    lines, on, off = old_pair()
    judge = lambda a, b: mt.twin_faults(run(a, lines), run(b, lines), ["preview1"], aims=0, scheme="1.0")       # noqa: E731
    assert judge(on, off) == []
    assert mt.twin_faults(run(on, lines), run(off, lines), ["preview1"], aims=0)[0] == "crosshair off: an aiming mark in 300 of 1700 lists"      # scheme 2.0's rule refuses it
    stored = [(n, {**f, "crosshair": "0/0"}) for n, f in off]       # the row really off under 1.0: the fallback is gone
    assert judge(on, stored) == ["the Crosshair row as in force/stored at the marks: ['0/0', 'on:1/1'], want 1/1 in the one twin and 1/0 in the other"]
    assert judge(on, on)[0].startswith("the Crosshair row as in force/stored at the marks: ['1/1', 'on:1/1']")      # the file's line was not read
    assert judge(on, changed(off, "end", sights=299)) == ["scheme 1.0: a mark in 300 lists with the row on and in 299 with it stored off: the stored value does something"]
    assert judge(on, changed(off, "end", sight=1)) == ["scheme 1.0, mark end, crosshair off: 1 aiming marks outside the Controls page"]
    assert judge(changed(on, "begin", sight=1), off) == ["scheme 1.0, mark begin, crosshair on: 1 aiming marks outside the Controls page"]
    assert judge(on, changed(off, "preview1", sight=0)) == ["mark preview1, scheme 1.0, crosshair off: the sample has 0 marks, the scheme's reason is drawn, the row's own is not"]
    assert judge(on, changed(off, "preview1", drawn=SAMPLE_OFF)) == ["mark preview1, scheme 1.0, crosshair off: the sample has 1 marks, the scheme's reason is not drawn, the row's own is"]
    assert judge(changed(on, "preview1", drawn=SAMPLE_ON), off) == ["mark preview1, scheme 1.0, crosshair on: the sample has 1 marks, the scheme's reason is not drawn, the row's own is not"]
    assert mt.twin_faults(run(on, lines), run(off, lines), ["preview1"], aims=0, scheme="3.0") == ["no control scheme '3.0': ['1.0', '2.0']"]


def test_a_fights_mark_inside_the_weapons_action_is_the_weapons_own_and_one_outside_it_must_show_the_sight():
    # the real run (MJS 261230-042638-31a038, armed slot 9, the Blade Arm): `f1:3/26/00/1 ... f3:3/26/41/0` with the crosshair, every mark 0 without
    fight = [(f"f{i}", dict(stage=26, sight=1)) for i in range(5)]
    blade, dark = changed(fight, "f3", fire="41", sight=0), [(n, {**f, "sight": 0}) for n, f in fight]
    assert mt.fight_mark_faults(run(fight), run(dark)) == []
    assert mt.fight_mark_faults(run(blade), run(dark)) == []
    assert mt.fight_mark_faults(run(changed(blade, "f3", sight=1)), run(dark)) == []                   # in the action with a mark: the weapon reaches something
    # the nearest cases it still refuses: no mark outside the action, bit 0x40 not set, both marks in the action, a mark missing, the off twin's
    assert mt.fight_mark_faults(run(changed(fight, "f3", sight=0)), run(dark)) == ["mark f3, crosshair on: the picture has 0 aiming marks"]
    assert mt.fight_mark_faults(run(changed(fight, "f3", fire="01", sight=0)), run(dark)) == ["mark f3, crosshair on: the picture has 0 aiming marks"]
    assert mt.fight_mark_faults(run(changed(fight, "f3", fire="bf", sight=0)), run(dark)) == ["mark f3, crosshair on: the picture has 0 aiming marks"]
    assert mt.fight_mark_faults(run(changed(fight, "f1", sight=2)), run(dark)) == ["mark f1, crosshair on: the picture has 2 aiming marks"]
    assert mt.fight_mark_faults(run(changed(blade, "f1", fire="41")), run(dark)) == ["the weapon's action ran at every one of the marks ['f1', 'f3']: no mark of the plain sight was looked at"]
    assert mt.fight_mark_faults(run([m for m in blade if m[0] != "f1"]), run(dark)) == ["no mark f1"]
    assert mt.fight_mark_faults(run(changed(fight, "f3", fire="4")), run(dark)) == ["mark f3: fire is '4': it cannot be said whether the weapon's action ran"]
    assert mt.fight_mark_faults(run(blade), run(changed(dark, "f3", fire="41", sight=1))) == ["mark f3, crosshair off: the picture has 1 aiming marks"]
    assert mt.fight_mark_faults(run(blade), run(changed(dark, "f0", sight=1))) == ["mark f0, crosshair off: the picture has 1 aiming marks"]


def hand(slot, shots=(), acts=(), movie=(), first=True):
    """The lines of tests/pc_menu_tidy_live.c for a run: shots as (pass, type, slot in use), acts as (pass, slot, aiming marks)."""
    out = ["tidy hand pass=1 slot=0 chosen=0 allowed=0 armed=0 energy=0", f"tidy hand pass=40 slot={slot} chosen={slot} allowed=1 armed={int(slot > 0)} energy=96"] if first else []
    out += [f"tidy shot pass={p} type={t} slot={s}" for p, t, s in shots]
    out += [f"tidy action pass={p} slot={s} fire=c0 sight={n}" for p, s, n in acts]
    out += [f"tidy movie pass={p}" for p in movie]
    return Live("\n".join(out) + "\n", "", 0)


def test_a_fight_counts_only_with_a_shot_of_the_weapon_in_his_hand_in_both_twins():
    shots, acts = [(500, 136, 8), (640, 129, 8), (700, 136, 8)], [(498, 8, 1), (499, 8, 1), (500, 8, 0)]
    dark = [(p, s, 0) for p, s, _ in acts]
    assert mt.armed_faults(hand(8, shots, acts), hand(8, shots, dark), 8) == []
    assert mt.armed_faults(hand(0, [(500, 128, 0)], [(499, 0, 1)]), hand(0, [(500, 128, 0)], [(499, 0, 0)]), 0) == []        # nothing equipped: the kick
    # zero shots of its own: none at all, only the buster's, another weapon's, its type while another slot is in use
    for none in ([], [(640, 129, 8)], [(500, 135, 8)], [(500, 136, 7)]):
        found = mt.armed_faults(hand(8, none, acts), hand(8, none, dark), 8)
        assert len(found) == 1 and found[0].startswith("slot 8: 0 shots of its own type 136 with the crosshair and 0 without, want 1 in each"), found
    assert mt.armed_faults(hand(8, shots, acts), hand(8, shots[1:2], dark), 8)[0].startswith("slot 8: 2 shots of its own type 136 with the crosshair and 0 without")
    assert mt.armed_faults(hand(8, shots[1:2], acts), hand(8, shots, dark), 8)[0].startswith("slot 8: 0 shots of its own type 136 with the crosshair and 2 without")
    assert mt.armed_faults(hand(8, shots, acts), hand(8, shots, dark), 8, least=3)[0].startswith("slot 8: 2 shots of its own type 136 with the crosshair and 2 without, want 3")
    assert mt.armed_faults(hand(8, shots, acts), hand(8, shots[:2] + [(701, 136, 8)], dark), 8) == ["slot 8: other shots with the crosshair than without: 3 and 3"]
    assert mt.armed_faults(hand(8, shots, acts), hand(8, shots, dark[:2]), 8) == ["slot 8: the special weapon's action ran in other passes with the crosshair than without: 3 and 2"]
    assert mt.armed_faults(hand(8, shots), hand(8, shots), 8) == ["slot 8: its action ran in no pass"]
    assert mt.armed_faults(hand(8, shots, dark), hand(8, shots, dark), 8) == ["slot 8: with the crosshair, no pass of the weapon's action had an aiming mark in the picture"]
    assert mt.armed_faults(hand(8, shots, acts), hand(8, shots, acts), 8) == ["slot 8: crosshair off: an aiming mark while the weapon's action ran, in 2 passes, first 498"]
    # a line that cannot be read, a run nobody looked at
    broken = Live(hand(8, shots, acts).text.replace("type=136", "type=", 1), "", 0)
    assert mt.armed_faults(broken, hand(8, shots, dark), 8) == ["a tidy line that cannot be read: 'tidy shot pass=500 type= slot=8': no shot was counted"]
    assert mt.armed_faults(hand(8, shots, acts), Live("tidy shots pass=1\n", "", 0), 8)[0].startswith("a tidy line that cannot be read: 'tidy shots pass=1'")
    assert mt.armed_faults(hand(8, shots, acts, first=False), hand(8, shots, dark), 8) == ["no tidy hand line: nothing looked at what he has in his hand: no shot was counted"]
    assert mt.armed_faults(Live("", "", 0), Live("", "", 0), 8)[0].startswith("no tidy hand line")


@pytest.mark.parametrize("line", ["tidy hand pass=1 slot=0 chosen=0 allowed=0 armed=0 energy=0", "tidy hand pass=9 slot=13 chosen=13 allowed=-1 armed=1 energy=-1",
                                  "tidy shot pass=3 type=141 slot=13", "tidy action pass=3 slot=13 fire=4f sight=2", "tidy movie pass=7"])
def test_each_line_of_the_hand_is_read(line):
    kind = line.split()[1]
    got = mt.tidy("tidy hand pass=1 slot=0 chosen=0 allowed=0 armed=0 energy=0\n" + line + "\n")[kind][-1]
    assert list(got) == list(mt.TIDY[kind]) and got["pass"] == int(line.split("pass=")[1].split()[0])
    assert got.get("fire", 0x4f) == 0x4f and got.get("allowed", 0) in (0, -1)


@pytest.mark.parametrize("line", ["tidy", "tidy hand", "tidy hand pass=1 slot=0 chosen=0 allowed=0 armed=0", "tidy hand pass=1 slot=0 chosen=0 allowed=0 armed=0 energy=0 more=1",
                                  "tidy shot pass=3 slot=13 type=141", "tidy shot pass=x type=141 slot=13", "tidy action pass=3 slot=13 fire=4 sight=2",
                                  "tidy action pass=3 slot=13 fire=zz sight=2", "tidy film pass=7", "tidying up", "tidy shot  pass=3 type=141 slot=13"])
def test_a_line_of_the_hand_in_another_form_is_refused(line):
    with pytest.raises(ValueError, match="a tidy line that cannot be read"):
        mt.tidy("tidy hand pass=1 slot=0 chosen=0 allowed=0 armed=0 energy=0\n" + line + "\n")


def test_a_movie_is_refused_until_there_is_a_twin_inside_one():
    assert mt.movie_faults({"on": hand(8), "off": hand(8)}) == []
    assert mt.movie_faults({"on": hand(8), "off": hand(8, movie=[77, 78])}) == ["off: a 24-bit picture (a movie) in 2 passes, first 77: the crosshair's twin inside a movie is owed now"]
    assert mt.movie_faults({"on": Live("", "", 0)}) == ["on: no tidy hand line: nothing looked at what he has in his hand"]


def test_a_place_is_reached_only_with_its_marks_fields():
    there = run([("map", dict(main=7)), ("question", dict(main=4, overlay="[Quit the game?|> No|Yes|]"))])
    wants = {"map": {"main": "7"}, "question": {"main": "4", "overlay": lambda o: "Quit the game?" in o}}
    assert mt.reached(there, wants) == []
    assert mt.reached(run([("map", dict(main=3))]), {"map": {"main": "7"}}) == ["mark map: main is '3', not '7'"]
    assert mt.reached(run([("map", dict(main=7))]), wants) == ["no mark question"]
    assert mt.reached(run([("question", dict(main=4, overlay="[Save|]"))]), {"question": wants["question"]}) == ["mark question: overlay is '[Save|]'"]
    assert mt.reached(run([("map", dict(main=7))]), {"map": {"depth": "1"}}) == ["mark map: depth is None, not '1'"]


def test_the_armed_fight_is_fixed_by_its_seed_and_the_slots_are_the_games_twelve_and_none():
    import player_start_game as psg
    keys = psg.KEYS["on"]
    a = mt.armed_fight(mt.FIGHT, keys)
    assert a == mt.armed_fight(mt.FIGHT, keys) != mt.armed_fight(mt.FIGHT + 1, keys)
    words = a.split()
    assert [w for w in words if w[0] == "="] == [f"=f{i}" for i in range(5)]
    assert sum(w.startswith(keys["TRI"] + ":") for w in words) >= 5 and sum(w == "+" + keys["TRI"] for w in words) >= 3      # taps and holds of the weapon's button
    assert not any("Return" in w or "~" in w or w[0] in "?%@" for w in words)
    assert sorted(mt.WEAPONS) == [0, *range(2, 14)]         # Start_down_menu_step writes 0 or 2..13; 1 is the buster
    import velocity_play
    assert {k: v for k, v in mt.WEAPONS.items()} == {k: name for k, (name, _) in velocity_play.HANDLERS.items()}


def test_the_scheme_1_0_script_is_fixed_by_its_seed_and_only_moves_the_cursor_on_the_page():
    import test_options_live as live
    a = mt.old_script(mt.OLD_SEED, live)
    assert a == mt.old_script(mt.OLD_SEED, live) != mt.old_script(mt.OLD_SEED + 1, live)
    visits = a.split("?options")[1:]
    assert len(visits) >= 2 and a.count("=preview") == len(visits) and a.endswith("=end")
    for visit in visits:
        page = visit.split("?menu")[0].split()
        assert set(page) <= {".30", ".20", "2", "Down", "S"} | {w for w in page if w[0] in "=!"}, page
    assert "*look" not in a and "*down" not in a and "controls." not in a      # 1.0's keys only; the row comes from the settings file


# --- through the real entry: main() as `tests/menu_tidy_game.py FOLDER PART` starts it, the game replaced by a program that says what a real
# run said (tests/data/menu_tidy: the mark lines of MJS 261230-025440-849329 and 261230-025443-f5daa4, runs of the real game at 04816ae729;
# graphics.txt: the Graphics run of MJS 261230-082755-e42bed at c0b7cd1ce7, a program without the High resolution renderer: six rows)
# and can be told to leave out a picture or to end with another code. Each test changes that one thing and names the finding it must give.

DATA = Path(__file__).resolve().parent / "data/menu_tidy"
STAND_IN = """#!{python}
import os, re, sys
from pathlib import Path
plan, name = Path({plan!r}), Path(os.environ["HOME"]).name
said = plan / (name + ".txt")
sys.stdout.write(said.read_text() if said.is_file() else "")
settings = Path(os.environ["XDG_CONFIG_HOME"]) / "mml-pc/config-2.0.ini"
if (plan / (name + ".ini")).is_file():          # what the real program leaves in its settings file
    settings.parent.mkdir(parents=True, exist_ok=True)
    settings.write_text((plan / (name + ".ini")).read_text())
if (plan / (name + ".edit")).is_file():         # a row the Options screen saved
    old, new = (plan / (name + ".edit")).read_text().split()
    settings.write_text(settings.read_text().replace(old, new))
left = (plan / (name + ".nopic")).read_text().split() if (plan / (name + ".nopic")).is_file() else []
for picture in re.findall(r"(?<= )!(\\w+)", " " + os.environ.get("LIVE", "")):
    if picture not in left and os.environ.get("LIVE_SHOTS"):
        Path(os.environ["LIVE_SHOTS"], picture + ".png").write_bytes(b"a picture")
sys.exit(int((plan / (name + ".exit")).read_text()) if (plan / (name + ".exit")).is_file() else 0)
"""
SAID = {"pages": ("pages", "graphics", "play-on", "play-off"), "oldfile": ("oldfile-on", "oldfile-off"), "menus": ("menus-on", "menus-off"), "ending": ("ending-on", "ending-off")}


@pytest.fixture
def world(tmp_path, monkeypatch):
    """(folder, plan, play): play(part) runs main(folder, part) with the stand-in for the game and gives ("" or the command's last word, what it printed)."""
    import types
    plan, folder = tmp_path / "plan", tmp_path / "run"
    plan.mkdir()
    for names in SAID.values():
        for name in names:
            (plan / f"{name}.txt").write_text((DATA / f"{name}.txt").read_text())
    (plan / "pages.ini").write_text("[options]\n")
    for value in ("on", "off"):
        (plan / f"oldfile-{value}.edit").write_text("game.run_and_shoot=off game.run_and_shoot=on")
    game = tmp_path / "stand-in"
    game.write_text(STAND_IN.format(python=sys.executable, plan=str(plan)))
    game.chmod(0o755)
    monkeypatch.setattr(mt, "build", lambda folder: game)
    chain = types.SimpleNamespace(calls=[], fails=None)

    def prepare(names, jobs, timeout, program):     # tools/pc/skip_compare.py prepare: the release check's chain of replays, then the route's command
        chain.calls.append(names)
        if chain.fails:
            raise chain.fails
        return {mt.ROUTE: {"frames": 79686}}, None, None, {mt.ROUTE: [str(program), "--jev-log", "a", "--jev-step", "1", "--jev-top", "x"]}
    monkeypatch.setitem(sys.modules, "skip_compare", types.SimpleNamespace(prepare=prepare))

    def play(*parts):
        import io
        from contextlib import redirect_stdout
        out = io.StringIO()
        try:
            with redirect_stdout(out):
                mt.main(str(folder), *parts)
        except SystemExit as e:
            assert e.code not in (0, None), "a refusal has to end the command with a code that is not 0"
            return str(e.code), out.getvalue()
        return "", out.getvalue()
    return types.SimpleNamespace(folder=folder, plan=plan, play=play, chain=chain)


@pytest.mark.parametrize("part", sorted(SAID))
def test_the_parts_pass_on_what_the_real_runs_said(world, part):
    """The sound case of every test below: the kept lines of the real runs, through main(), give `ok` and the last line."""
    bad, out = world.play(part)
    assert bad == "" and f"menu_tidy: {part} ok" in out and out.rstrip().endswith("menu_tidy: every part as it has to be"), (bad, out[-800:])


@pytest.mark.parametrize("part,child,label", [("pages", "pages", "pages"), ("pages", "graphics", "pages, Graphics"), ("pages", "play-on", "play on"), ("pages", "play-off", "play off"),
                                              ("oldfile", "oldfile-on", "oldfile on"), ("oldfile", "oldfile-off", "oldfile off"),
                                              ("menus", "menus-on", "menus on"), ("menus", "menus-off", "menus off"),
                                              ("ending", "ending-on", "ending: on"), ("ending", "ending-off", "ending: off")])
def test_each_run_of_the_game_that_ends_with_another_code_is_a_finding(world, part, child, label):
    """Contract row (c): the only thing changed is that child's exit status (3); what it printed and drew is the sound run's."""
    (world.plan / f"{child}.exit").write_text("3")
    bad, out = world.play(part)
    assert bad.startswith("menu_tidy: NOT DONE:") and f"{label}: exit 3" in bad and f"menu_tidy: {part} NOT OK" in out, (bad, out[-400:])
    assert len(bad.splitlines()) == 2, bad      # that finding and no other
    assert "every part as it has to be" not in out


@pytest.mark.parametrize("part,child,picture,finding", [("pages", "pages", "row", "pages: no picture row"), ("pages", "graphics", "g0", "pages, Graphics: no picture g0"),
                                                       ("pages", "graphics", "g5", "pages, Graphics: no picture g5"), ("pages", "play-off", "aim", "play off: no picture aim"),
                                                       ("menus", "menus-on", "slot", "menus on: no picture slot"), ("ending", "ending-on", "e48", "ending: on: no picture e48"),
                                                       ("ending", "ending-off", "e62", "ending: off: no picture e62")])
def test_a_required_picture_that_is_missing_is_a_finding(world, part, child, picture, finding):
    """Contract row (b): the run is the sound one, only that picture was not written."""
    (world.plan / f"{child}.nopic").write_text(picture)
    bad, out = world.play(part)
    assert bad.splitlines() == ["menu_tidy: NOT DONE:", "  " + finding] and f"menu_tidy: {part} NOT OK" in out, (bad, out[-400:])


def test_the_release_checks_chain_and_the_build_that_fail_are_findings(world, monkeypatch):
    """Contract row (c), the other children: the chain of replays that makes the ending's card (tools/pc/skip_compare.py prepare, which raises
    what its children ended with), and the compiler and linker of the player's program (tests/test_pc_overlay.py build: an assertion)."""
    import subprocess
    world.chain.fails = subprocess.CalledProcessError(2, ["tools/pc/release_check.py"])
    bad, out = world.play("ending")
    assert bad.splitlines()[1].startswith("  ending: stopped by CalledProcessError: Command '['tools/pc/release_check.py']' returned non-zero exit status 2") and "ending NOT OK" in out
    world.chain.fails = RuntimeError("a start card is not to be trusted: x/results.json")
    assert "ending: stopped by RuntimeError: a start card is not to be trusted" in world.play("ending")[0]
    world.chain.fails = None

    def broken(folder):
        raise AssertionError("gcc: error: probe.c: 1 error generated")
    monkeypatch.setattr(mt, "build", broken)
    bad, out = world.play("pages")
    assert bad.startswith("menu_tidy: NOT DONE: the player's program was not built: AssertionError: gcc: error") and "pages" not in out


def test_a_cards_maker_that_fails_is_a_finding_of_its_part(world, monkeypatch):
    """Contract row (c): the developer runs that make a place's card (tests/player_start_game.py dev: check=True). The stand-in ends them with 5."""
    import player_start_game as psg
    (world.plan / f"{Path.home().name}.exit").write_text("5")       # dev() runs with the caller's own HOME
    monkeypatch.setattr(psg, "DEV", [str(world.folder.parent / "stand-in")])
    monkeypatch.setattr(psg, "CARDS", world.folder / "cards")
    monkeypatch.setenv("XDG_CONFIG_HOME", str(world.folder / "config"))
    for part in ("armed:8", "rest:island", "places"):
        bad, out = world.play(part)
        assert bad.splitlines()[1].startswith(f"  {part.split(':')[0]}: stopped by CalledProcessError") and "returned non-zero exit status 5" in bad, bad
        assert f"menu_tidy: {part} NOT OK" in out


@pytest.mark.parametrize("words,why", [(["nosuch"], "no part ['nosuch']"), (["pages", "Pages"], "no part ['Pages']"), (["twin:41x"], "['41x'] after a part's colon: want numbers"),
                                       (["armed:map"], "['map'] after a part's colon: want numbers")])
def test_an_unknown_part_is_refused_before_anything_is_built_or_run(tmp_path, words, why):
    """Contract row (f), as the job starts it: the command itself. Nothing is built for a list with a name it does not know."""
    import subprocess
    p = subprocess.run([sys.executable, str(Path(mt.__file__)), str(tmp_path / "run"), *words], capture_output=True, text=True, timeout=120)
    assert p.returncode == 1 and p.stderr.strip().startswith("menu_tidy: NOT DONE: ") and why in p.stderr, (p.returncode, p.stderr)
    assert p.stdout == "" and not (tmp_path / "run").exists()


def test_an_unknown_slot_or_situation_is_a_finding_and_each_known_name_is_a_part(world):
    assert world.play("armed:1")[0].splitlines()[1] == "  armed: no special weapon slot [1]: [0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13]"
    assert world.play("armed:14")[0].splitlines()[1].startswith("  armed: no special weapon slot [14]")
    assert world.play("rest:movie")[0].splitlines()[1] == "  rest: no situation ['movie']: ['island', 'map', 'old', 'opening', 'quit']"
    assert sorted(mt.PARTS) == ["armed", "ending", "menus", "oldfile", "pages", "places", "rest", "twin"] and set(mt.NAMED) <= set(mt.PARTS)


# --- the clock after an ending (the brief's item 4, a look only): the timer's own code driven by the hooks in the game's order

@pytest.fixture(scope="module")
def clock(tmp_path_factory):
    import subprocess
    root, out = Path(__file__).resolve().parents[1], tmp_path_factory.mktemp("clock") / "clock"
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime",
                        "tests/pc_menu_tidy_clock.c", "src/pc/features/play_timer.c", "src/pc/card/mcd.c", "-o", str(out)], cwd=root, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr

    def story(*words):
        p = subprocess.run([str(out), *words], capture_output=True, text=True, timeout=60)
        assert p.returncode == 0, p.stderr
        return {line.split()[0]: line.split()[1:] for line in p.stdout.splitlines()}
    return story


def test_after_an_ending_the_title_has_the_cards_time_and_no_card_ever_gets_less_than_it_held(clock):
    """The kept run: loaded 02:11:39, the ending's screen 02:24:55, the title 02:11:39 again. The 13:16 are on no card because no save was made
    in them, as with the game's own counter (Continue takes the card's, src/main/memcard_save.c:813; New Game zeroes it, :956)."""
    a = clock("plain")
    assert a["loaded"][:2] == ["02:11:39", "7899000"] and a["ending"][:2] == a["screen"][:2] == ["02:24:55", "8695000"]      # it stands still on the screen
    assert a["title"] == ["02:11:39", "7899000", "imported=1", "playing=0", "finished=0"] and a["title-save"] == ["0"]     # nothing can store the title's value
    assert a["continue"][:2] == ["02:11:39", "7899000"] and a["later"][:2] == ["02:11:40", "7900000"]        # what the card holds, and it counts on
    b = clock("saved")              # a save 6:40 after the load: the card holds 02:18:19 from then on
    assert b["saved"][:2] == ["02:18:19", "8299000"] and b["ending"][:2] == ["02:24:55", "8695000"]
    assert b["title"][:2] == b["continue"][:2] == ["02:18:19", "8299000"]           # never less than the card holds
    c = clock("late")               # a save with the ending's screen up (the game offers none): it would hold the screen's value
    assert c["late"][:2] == c["title"][:2] == c["continue"][:2] == ["02:24:55", "8695000"]
    for way in ("plain", "saved", "late"):
        n = clock(way, "new")
        assert n["new"] == ["00:00:00", "0", "imported=0", "playing=1", "finished=0"] and n["later"][:2] == ["00:00:01", "1000"]
