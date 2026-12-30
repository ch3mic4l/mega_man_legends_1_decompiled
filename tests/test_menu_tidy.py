"""The judges of tests/menu_tidy_game.py (m7-menutidy20a): each is given a run as the game would print it, sound and with one thing wrong, and
has to name the fault. No disc and no program: the real runs are the job's (docs/commands/pc.md)."""
import random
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
    assert mt.twin_faults(run(on, lines[:299]), run(off, lines[:299]), passes=300, aims=0) == ["299 passes with the crosshair and 299 without, want the same number and at least 300"]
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
