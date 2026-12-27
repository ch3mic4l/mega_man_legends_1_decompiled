"""The judge of tools/pc/crosshair_join.py on logs made up here: what it must accept, and each fault it must refuse. Needs neither the game nor the disc."""
from concurrent.futures import ThreadPoolExecutor
import math
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import crosshair_join as join

YAW = [0, 20, 40, 60, 80, 100, 120, 140]     # he turns on every pass, so each page has a place of its own


def spot(yaw):
    """By hand: 1800 units ahead, the camera 3600 behind the muzzle's axis, screen distance 320."""
    a = yaw * math.tau / 4096
    return 160 + 320 * (-1800 * math.sin(a)) / (3600 - 1800 * math.cos(a)), 120.0


def log(change=None, passes=len(YAW)):
    """One picture a pass, of the page the pass before drew. change(n, p, v) may spoil pass n's row or its picture's."""
    lines = []
    for n in range(passes):
        p = dict(n=n, ram=f"{n:x}", main=3, stage=0, scene=0, kind=1, act=0, anim=0, pad=1, mouse=1, fire=0, yaw=YAW[n % len(YAW)], pitch=0, life=9, locked=0, x=0, z=0,
                 reach=1800, armed=1, stick=0, pads=0, scheme=1)
        x, y = spot(YAW[(n - 1) % len(YAW)]) if n else (160, 120)
        v = dict(vblank=n, n=n, y=256 * ((n + 1) % 2), w=320, h=240, deep=0, black=0, bars=4 if n else 0, cx=round((x - 160) * 100), cy=round((y - 120) * 100),
                 spread=0, main=3, kind=1, act=0, anim=0, options=0, skip=0, owner=0, focus=1, scheme=1, window=0, scene=0, armed=1, list=0, demo=0, rgb=f"{n:x}")
        if change:
            change(n, p, v)
        p.setdefault("graze", p["reach"])
        p.setdefault("slip", p["reach"])
        lines.append("P " + " ".join(str(p[k]) for k in join.P_FIELDS) + " 0 0 0 4096 0 0 0 4096 0 0 0 4096 0 0 3600 320 10485760 7864320 0")
        lines.append(f"F {n} {p.get('foe', 0)}" + "".join(f" {x}" for x in p.get("stop", ())))
        lines.append(f"D {n + 1} {256 * (n % 2)}")
        lines.append("V " + " ".join(str(v[k]) for k in join.V_FIELDS))
    return "\n".join(lines)


def judged(change=None, passes=len(YAW)):
    return join.judge(join.read(log(change, passes)))


# --- the right stick's crosshair: due for the pass he aims in and the 30 after it. A picture shows the pass before it, and has the mark only when
# the pass it comes with is due too (what hides it hides the page before as well): aimed in pass 2, the marks are on pictures 3 to 32 ---
AIMS = {"stick": dict(stick=1), "stance": dict(act=0xE), "buster": dict(fire=0x80), "special": dict(fire=0x40)}


def stick_run(aim, first=3, last=32, at=2, **every):
    """The mouse never looked, a gamepad is in; he aims in pass `at` alone. The marks are on pictures first..last."""
    def change(n, p, v):
        p.update(mouse=0, pads=1)
        p.update(every)
        if n == at:
            p.update(aim)
        if n == at + 1 and "act" in aim:
            v.update(act=aim["act"])        # the picture's own row has his action of the pass before it
        v.update(bars=4 if first <= n <= last else 0)
    return change


@pytest.mark.parametrize("aim", AIMS.values(), ids=list(AIMS))
def test_the_stick_shows_it_for_the_pass_he_aims_in_and_thirty_more(aim):
    assert join.TAIL == 30 and join.STANCE == 0xE
    pics = judged(stick_run(aim), 40)
    assert [p["bars"] for p in pics] == [0] * 3 + [4] * 30 + [0] * 7
    assert [p["source"]["age"] for p in pics[3:35]] == list(range(31)) + [31]


@pytest.mark.parametrize("first,last,what", [(3, 33, "pass 33 .* 4 bars .* expected 0"), (3, 31, "pass 32 .* 0 bars .* expected 4"),
                                             (2, 32, "pass 2 .* 4 bars .* expected 0"), (4, 32, "pass 3 .* 0 bars .* expected 4")])
@pytest.mark.parametrize("aim", AIMS.values(), ids=list(AIMS))
def test_a_stick_mark_one_pass_too_long_or_too_short_is_refused(aim, first, last, what):
    with pytest.raises(ValueError, match="1 of 40 pictures wrong, first at " + what):
        judged(stick_run(aim, first, last), 40)


def test_only_walking_with_the_stick_shows_none():
    walk = lambda n, p, v: (p.update(mouse=0, pads=1, act=1 + n % 2), v.update(act=1 + (n - 1) % 2 if n else 0, bars=0))      # noqa: E731
    assert not any(p["bars"] for p in judged(walk, 40))
    with pytest.raises(ValueError, match="1 of 40 pictures wrong, first at pass 9 .* 4 bars .* expected 0"):
        judged(lambda n, p, v: (walk(n, p, v), n == 9 and v.update(bars=4)), 40)


@pytest.mark.parametrize("every,why", [(dict(pads=0), "no gamepad"), (dict(pad=0), "the pad not read")])
@pytest.mark.parametrize("aim", [AIMS["stance"], AIMS["buster"]], ids=["stance", "buster"])
def test_aiming_counts_only_with_a_gamepad_and_the_pad_read(aim, every, why):
    judged(stick_run(aim, 1, 0, **every), 40)
    with pytest.raises(ValueError, match="pictures wrong, first at pass 3 .* 4 bars .* expected 0"):
        judged(stick_run(aim, **every), 40)


def test_the_stick_without_a_gamepad_or_in_scheme_1_0_is_no_log():
    for less in (dict(pads=0), dict(scheme=0)):
        with pytest.raises(ValueError, match="pass 2: the stick looked without a gamepad or in scheme 1.0"):
            judged(lambda n, p, v: (p.update(mouse=0, pads=1), n == 2 and p.update(stick=1, **less), v.update(bars=0)), 40)


def test_the_tail_runs_through_passes_that_do_not_read_the_pad_and_a_scheme_1_0_pass_ends_it():
    """Aimed in pass 2; passes 5 to 9 read no pad (a text): none on their pictures nor on the first after them, then back until picture 32.
    The same with pass 5 in scheme 1.0: none ever again."""
    def text(n, p, v):
        stick_run(AIMS["stance"])(n, p, v)
        if 5 <= n <= 9:
            p.update(pad=0)
        v.update(bars=4 if n in (3, 4) or 11 <= n <= 32 else 0)
    assert sum(p["bars"] == 4 for p in judged(text, 40)) == 24

    def old(n, p, v):
        stick_run(AIMS["stance"])(n, p, v)
        if n == 5:
            p.update(scheme=0)
            v.update(scheme=0)
        v.update(bars=4 if n in (3, 4) else 0)
    judged(old, 40)
    with pytest.raises(ValueError, match="pictures wrong, first at pass 7 .* 4 bars .* expected 0"):
        judged(lambda n, p, v: (old(n, p, v), n >= 7 and v.update(bars=4)), 40)


def test_the_mouse_shows_it_with_a_gamepad_in_whatever_he_does():
    pics = judged(lambda n, p, v: p.update(pads=1), 40)
    assert [p["bars"] for p in pics] == [0] + [4] * 39 and {p["source"]["by"] for p in pics[1:]} == {"mouse"}


def test_the_stick_cases_need_what_they_are_named_for():
    """A run by the mouse alone has gone through none of the stick's situations; a run that aimed once and walked has gone through those it shows."""
    mouse = judged(lambda n, p, v: p.update(pads=1), 40)
    assert not any(seen(mouse) for name, seen in join.STICK.items() if name != "START opened in the tail: none in it" and "mouse again" not in name)
    held = judged(stick_run(AIMS["stick"], act=1), 40)
    assert join.STICK["stick held: shown"](held[:5]) and join.STICK["the second after: shown"](held) and join.STICK["only walking: none"](held)
    assert not join.STICK["aim stance, stick at rest: shown"](held) and not join.STICK["firing, stick at rest, no stance: shown"](held)
    assert not join.STICK["only walking: none"](held[3:30])     # no picture long after he aimed: not gone through


def test_a_mouse_case_played_with_the_stick_holds_it_where_the_mouse_moved():
    script, args, need = join.held(lambda on: ("*pad .5 *look:3,0 .4 =a *look:0,-2 .4 *stick:0,0 .2 *look:1,1 ", ["x"], {"kept": 1, "dropped": 2}), drop=("dropped",), more=3)(True)
    assert script == f"*pad .5 {join.HOLD} .4 =a {join.HOLD} .4 *stick:0,0 .2 {join.HOLD} " and args == ["x"]
    assert set(need) == {"kept", "more", "by the stick", "never by the mouse"}
    assert join.held(lambda on: (".5 *look:3,0 ", [], {}))(True)[0] == f"*pad .5 {join.HOLD} "
    with pytest.raises(ValueError, match="no look to hold the stick at"):
        join.held(lambda on: ("*pad .5 ", [], {}))(True)
    assert join.HOLD == "*stick:0,-8300" and 8300 ** 2 > 8000 ** 2


def test_a_right_run_is_accepted():
    pics = judged()
    assert [p["bars"] for p in pics] == [0] + [4] * 7 and max(p["off"] for p in pics) < 0.1
    assert len({round(p["at"][0]) for p in pics[1:]}) == 7      # the places differ, so a wrong page cannot pass


def test_a_place_of_another_pass_is_refused():
    def late(n, p, v):
        if n > 1:
            v["cx"] = round((spot(YAW[n - 2])[0] - 160) * 100)
    with pytest.raises(ValueError, match="6 of 8 pictures wrong"):
        judged(late)


@pytest.mark.parametrize("pitch", [40, -40])
def test_the_pitch_has_the_sign_of_the_games_launch(pitch):
    """By hand from Projectile_init_homing: the shot's y speed is the pitch's sine and y grows downwards. The other way up is refused."""
    a = abs(pitch) * math.tau / 4096
    down = 320 * 1800 * math.sin(a) / (3600 - 1800 * math.cos(a)) * (1 if pitch > 0 else -1)
    assert abs(down) > 19

    def tilt(way):
        def change(n, p, v):
            p.update(yaw=0, pitch=pitch)
            v.update(cx=0, cy=round(way * down * 100) if n else 0)
        return change
    assert max(p["off"] for p in judged(tilt(1))) < 0.1
    with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
        judged(tilt(-1))


@pytest.mark.parametrize("bars", [0, 1, 3, 5, 8])
def test_a_missing_or_extra_bar_is_refused(bars):
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(lambda n, p, v: n == 5 and v.update(bars=bars))


def test_bars_that_do_not_share_a_centre_are_refused():
    with pytest.raises(ValueError, match="1 of 8 pictures wrong"):
        judged(lambda n, p, v: n == 5 and v.update(spread=1))


HIDERS = [dict(armed=0), dict(options=1), dict(skip=1), dict(focus=0), dict(scheme=0), dict(owner=2), dict(main=4), dict(main=9), dict(kind=2), dict(kind=3),
          *(dict(act=a) for a in (3, 0xB, 0xC, 0xD, 0xF, 0x10, 0x11, 0x12, 0x13, 0x14)), dict(act=8, anim=0x25), dict(act=8, anim=0x29)]


@pytest.mark.parametrize("why", HIDERS, ids=str)
def test_a_crosshair_kept_through_what_hides_it_is_refused(why):
    with pytest.raises(ValueError, match="pictures wrong, first at pass 4 .* 4 bars .* expected 0"):
        judged(lambda n, p, v: n == 4 and v.update(why))


@pytest.mark.parametrize("why", HIDERS, ids=str)
def test_the_old_place_after_what_hid_it_is_refused(why):
    """Hidden on picture 4; picture 5 shows the page drawn before that: it must stay empty until a pass drawn since is shown."""
    def hide(n, p, v):
        if n == 4:
            v.update(why, bars=0)
            p.update({k: x for k, x in why.items() if k in p})
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(hide)


@pytest.mark.parametrize("act", [0, 1, 2, 4, 5, 6, 7, 8, 9, 0xA, 0xE])
def test_no_crosshair_in_an_action_that_keeps_it_is_refused(act):
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(lambda n, p, v: (p.update(act=act), v.update(act=act), n == 5 and v.update(bars=0)))


def test_an_action_outside_the_table_is_refused():
    with pytest.raises(ValueError, match="no such action 0x15"):
        judged(lambda n, p, v: p.update(act=0x15))


def test_a_shot_in_an_action_without_one_is_refused():
    with pytest.raises(ValueError, match="a shot started in action 0xb"):
        judged(lambda n, p, v: (p.update(act=0xB, fire=0x40 * (n > 3)), v.update(act=0xB, bars=0)))


def test_a_mark_past_what_stops_the_shot_is_refused():
    """By hand: a wall 900 units ahead, the camera 3600 behind. The mark on the wall is right, the mark at the shot's full range is not."""
    def wall(at):
        def change(n, p, v):
            p.update(yaw=100, reach=900)
            a = 100 * math.tau / 4096
            v.update(cx=round(100 * 320 * (-at * math.sin(a)) / (3600 - at * math.cos(a))) if n else 0)
        return change
    assert max(p["off"] for p in judged(wall(900))) < 0.1
    with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
        judged(wall(1800))


def test_the_mark_may_stand_where_the_way_brushes_a_wall_and_nowhere_else():
    """By hand: the shot stops 987 units out, a point one unit beside its way at 912. Right from there to the stop; 10 units nearer or further are 3 pixels or more."""
    def seen(at, **row):
        def change(n, p, v):
            p.update(yaw=64, reach=987, **row)
            a = 64 * math.tau / 4096
            v.update(cx=round(100 * 320 * (-at * math.sin(a)) / (1200 - at * math.cos(a))) if n else 0)
        text = log(change).replace(" 0 0 3600 320 ", " 0 0 1200 320 ")
        return join.judge(join.read(text))
    for at in (912, 950, 987):
        assert max(p["off"] for p in seen(at, graze=912)) < 0.1
    assert sum(p["brushed"] for p in seen(912, graze=912)) == 7 and not any(p["brushed"] for p in seen(987, graze=912))
    for at, graze in ((902, 912), (997, 912), (912, 987), (950, 987)):
        with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
            seen(at, graze=graze)
    # the other side: a way a unit beside the shot's gets to 1000, the end of the stopped step. Right from the stop to there, and counted
    for at in (987, 1000):
        assert max(p["off"] for p in seen(at, slip=1000)) < 0.1
    assert [sum(p[k] for p in seen(1000, slip=1000)) for k in ("brushed", "slipped")] == [7, 7]
    assert [sum(p[k] for p in seen(912, graze=912, slip=1000)) for k in ("brushed", "slipped")] == [7, 0]
    assert not any(p["brushed"] for p in seen(987, slip=1000))
    for at, slip in ((1010, 1000), (1000, 990), (997, 987), (977, 1000)):
        with pytest.raises(ValueError, match="7 of 8 pictures wrong"):
            seen(at, slip=slip)


@pytest.mark.parametrize("slip, reach", [(1001, 987), (986, 987), (-1, 987), (0, 987), (1801, 1800), (1700, 1800), (1, 0), (0, -1), (301, 300)])
def test_a_slip_outside_the_stopped_step_is_refused(slip, reach):
    with pytest.raises(ValueError, match=f"no such slip {slip} at reach {reach}"):
        join.read(log(lambda n, p, v: n == 4 and p.update(slip=slip, reach=reach, graze=reach)))
    for slip, reach in ((987, 987), (1000, 987), (300, 300), (1, 1), (100, 1), (0, 0), (1800, 1800), (-1, -1)):
        join.read(log(lambda n, p, v: n == 4 and p.update(slip=slip, reach=reach, graze=reach)))


@pytest.mark.parametrize("graze, reach", [(901, 900), (800, 900), (-1, 900), (0, -1)])
def test_a_graze_outside_the_stopped_step_is_refused(graze, reach):
    with pytest.raises(ValueError, match=f"no such graze {graze} at reach {reach}"):
        join.read(log(lambda n, p, v: n == 4 and p.update(graze=graze, reach=reach)))
    join.read(log(lambda n, p, v: n == 4 and p.update(graze=801, reach=900)))


def test_a_town_case_needs_a_picture_where_the_mark_was_due_but_for_the_weapon():
    town = join.TOWN["without a weapon: none"]
    assert not town(judged())
    gone = lambda n, p, v: n > 3 and (p.update(armed=0), v.update(armed=0, bars=0))      # noqa: E731
    assert town(judged(gone))
    assert not town(judged(lambda n, p, v: (gone(n, p, v), p.update(mouse=0), v.update(bars=0))))


def test_a_due_mark_without_a_reach_is_an_error():
    with pytest.raises(ValueError, match="pass 3: a crosshair is due and the log has no reach"):
        judged(lambda n, p, v: n == 3 and p.update(reach=-1))
    judged(lambda n, p, v: n == 3 and p.update(reach=-1, pad=0) or n in (3, 4) and v.update(bars=0))      # none is due


@pytest.mark.parametrize("kind", [0, 1, 2, 3])
def test_the_four_modes_are_known(kind):
    judged(lambda n, p, v: (p.update(kind=kind), v.update(kind=kind, bars=4 if n and kind == 1 else 0)))


@pytest.mark.parametrize("row", ["P", "V"])
@pytest.mark.parametrize("more", [{}, dict(options=1), dict(scheme=0)], ids=str)
@pytest.mark.parametrize("kind", [-1, 4, 255])
def test_an_unknown_mode_is_refused_also_with_no_bars(row, more, kind):
    """Pass 4 has no crosshair, so only the mode itself is wrong; whatever else hides it does not excuse the mode."""
    with pytest.raises(ValueError, match=f"no such mode {kind}"):
        judged(lambda n, p, v: n == 4 and (v.update(bars=0, **more), (p if row == "P" else v).update(kind=kind)))


@pytest.mark.parametrize("word", ["2", "-1", "00", "x"])
def test_a_last_word_other_than_0_or_1_does_not_excuse_a_missing_draw_page(word):
    lines = log().splitlines()      # four rows a pass: P, F, D, V
    lines[12] = lines[12][:-1] + word
    del lines[14]
    with pytest.raises(ValueError, match="the last word is neither 0 nor 1"):
        join.read("\n".join(lines))


@pytest.mark.parametrize("field", join.P_FLAGS + join.V_FLAGS)
@pytest.mark.parametrize("value", [-1, 2])
def test_a_flag_other_than_0_or_1_is_refused(field, value):
    for good in (0, 1):
        join.read(log(lambda n, p, v: n == 4 and (p if field in join.P_FLAGS else v).update({field: good})))
    with pytest.raises(ValueError, match=f"{field} is neither 0 nor 1"):
        join.read(log(lambda n, p, v: n == 4 and (p if field in join.P_FLAGS else v).update({field: value})))


@pytest.mark.parametrize("change, what", [(dict(owner=3), "no such owner 3"), (dict(owner=-1), "no such owner -1"), (dict(reach=1801), "no such reach 1801"),
                                          (dict(reach=-2), "no such reach -2")], ids=str)
def test_an_owner_or_a_reach_out_of_range_is_refused(change, what):
    with pytest.raises(ValueError, match=what):
        join.read(log(lambda n, p, v: n == 4 and (v if "owner" in change else p).update(change)))


@pytest.mark.parametrize("n, what", [(12, "an F that belongs to no pass"), (13, "missing F after pass 3"), (14, "missing D"), (15, "missing V")])
def test_a_missing_row_is_refused(n, what):
    lines = log().splitlines()
    del lines[n]
    with pytest.raises(ValueError, match=what):
        join.read("\n".join(lines))


def test_a_draw_page_set_twice_is_refused():
    lines = log().splitlines()
    with pytest.raises(ValueError, match="too many after pass 3"):
        join.read("\n".join(lines[:15] + [lines[14]] + lines[15:]))


def test_no_draw_page_is_needed_only_where_the_game_sets_none():
    lines = log().splitlines()
    lines[12] = lines[12][:-1] + "1"
    with pytest.raises(ValueError, match="too many after pass 3"):
        join.read("\n".join(lines))
    del lines[14]
    join.read("\n".join(["D 0 0", "D 0 256"] + lines))      # and what comes before the first pass is not the game's


@pytest.mark.parametrize("line", ["V 1 2 3", "P 1 2", "D 4", "D 4 0 1", "X 1 2", "V " + "x " * 24, "F 7 2", "F 6 0", "F 7", "F 7 0\nF 7 0", "F 7 0 1 2 3", "F 7 1 1 2", "F 7 1 1 2 3 4",
                                  "F 7 1 1 2 x"])
def test_a_line_it_cannot_parse_is_refused(line):
    with pytest.raises(ValueError):
        join.read(log() + "\n" + line)


@pytest.mark.parametrize("keep", ["", "PF", "PFD", "PFV", "DV", "PDV"])
def test_a_log_without_a_kind_of_row_is_refused(keep):
    with pytest.raises(ValueError, match="only|missing D|missing F"):
        join.read("\n".join(x for x in log().splitlines() if x[0] in keep))


def test_the_twin_finds_one_word_of_memory_one_picture_and_a_short_run():
    a = join.read(log())
    join.twin(a, join.read(log()))
    for change, what in ((lambda n, p, v: n == 6 and p.update(ram="ff"), "ram difference at pass 6"), (lambda n, p, v: n == 6 and v.update(rgb="ff"), "rgb difference at pass 6")):
        with pytest.raises(ValueError, match=what):
            join.twin(a, join.read(log(change)))
    with pytest.raises(ValueError, match="8 against 7"):
        join.twin(a, join.read(log(passes=7)))


# --- the stage's map (the game's main state 7): the passes in it read no pad, their pictures and their rows say 7 ---
def map_run(first, last, again=None):
    """Aimed in pass 2 with the stick, the map from pass `first` to `last`, aimed once more in pass `again`."""
    def change(n, p, v):
        p.update(mouse=0, pads=1, act=1)
        if n in (2, again):
            p.update(stick=1)
        if first <= n <= last:
            p.update(pad=0, main=7)
            v.update(main=7)
        tail = any(a is not None and a < n <= a + 30 for a in (2, again))
        v.update(bars=4 if tail and not first <= n <= last + 1 else 0)
    return change


def test_the_map_case_needs_the_map_open_and_both_ways_back_from_it():
    short, long = judged(map_run(5, 9), 60), judged(map_run(5, 40, 45), 90)
    inside, later, again = (join.CHART[k] for k in ("back from the map inside the stick's second: shown", "back from the map after the second: none",
                                                    "aimed again after the map: shown"))
    assert [p["n"] for p in join.fresh(short, join.IN_MAP)] == list(range(10, 60))
    assert [p["n"] for p in join.fresh(long, join.IN_MAP)] == list(range(41, 46))       # until the picture of the pass he aims in again
    assert inside(short) and not inside(long)       # only the short visit left some of the second
    assert later(long) and again(long) and not again(short)
    assert not inside(judged(stick_run(AIMS["stick"], act=1), 40)) and not later(judged(stick_run(AIMS["stick"], act=1), 40))      # never in the map
    assert join.visits(short, join.IN_MAP) == 1 and join.visits(short + long, join.IN_MAP) == 2
    assert join.opened(join.IN_MAP, 5)(short) and not join.opened(join.IN_MAP, 6)(short) and not join.opened(join.IN_MAP, 5, 2)(short)
    marked = [dict(p, bars=4) if p["n"] == 7 else p for p in short]
    assert not join.opened(join.IN_MAP, 5)(marked)      # a crosshair over the map


def test_a_crosshair_over_the_map_or_one_kept_after_a_long_look_at_it_is_refused():
    with pytest.raises(ValueError, match="1 of 60 pictures wrong, first at pass 7 .* 4 bars .* expected 0 .*main=7"):
        judged(lambda n, p, v: (map_run(5, 9)(n, p, v), n == 7 and v.update(bars=4)), 60)
    with pytest.raises(ValueError, match="pictures wrong, first at pass 42 .* 4 bars .* expected 0"):       # the clock stood still in the map
        judged(lambda n, p, v: (map_run(5, 40)(n, p, v), n >= 42 and n <= 60 and v.update(bars=4)), 90)
    with pytest.raises(ValueError, match="pictures wrong, first at pass 11 .* 0 bars .* expected 4"):       # the map ended the second
        judged(lambda n, p, v: (map_run(5, 9)(n, p, v), n > 9 and v.update(bars=0)), 60)


def test_the_lists_and_the_demo_are_read_from_the_pictures_rows():
    pics = judged(lambda n, p, v: (n in (3, 4) and v.update(list=0x8E, window=1), n in (2, 3, 4) and v.update(bars=0), n in (2, 3) and p.update(pad=0), n == 6 and v.update(demo=1)))
    assert [p["list"] for p in pics[3:5]] == [0x8E, 0x8E] and pics[6]["demo"] == 1 and pics[5]["demo"] == 0
    assert {"stick_continue", "stick_demo", "stick_map", "stick_save", "stick_shop"} <= set(join.CASES) and set(join.CARD) <= set(join.CASES)
    assert all(case in join.CASES for case, *_ in join.FAULTS.values()) and set(join.NAVIGATION) <= set(join.FAULTS)
    one, two = (join.CASES[name](True)[0] for name in ("stick_map_random1", "stick_map_random2"))
    assert one != two and one == join.CASES["stick_map_random1"](True)[0] and one.count("main7") == 12
    for script in (one, two):       # in every seed three short looks (the map at once, closed at once) and nine others, three of them long by plan
        assert script.count("Right_Shift:3 ?main7") == 3 and script.count("main7~Right_Shift") == script.count("play~Right_Shift") == 9
    with pytest.raises(KeyError):
        join.CASES["stick_map_random"]


def test_a_case_that_did_not_get_there_is_no_pass():
    pics = judged()
    assert not join.bare(join.acts(0xB))(pics) and not join.after(pics, join.acts(0xB)) and not join.shown(join.acts(0xE))(pics)
    assert not join.moved_places(pics)


def test_what_came_before_the_first_crosshair_is_not_gone_through():
    """The load at the start of every run is not the load the case is about; a later one with a crosshair on both sides is."""
    load = lambda p: p["main"] in (1, 2)                                                # noqa: E731
    rows = lambda *bars: [dict(bars=b, main=m) for b, m in bars]                        # noqa: E731
    assert not join.after(rows((0, 1), (4, 3), (4, 3)), load)
    assert not join.after(rows((0, 1), (4, 3), (0, 1), (0, 3)), load)
    assert join.after(rows((0, 1), (4, 3), (0, 1), (4, 3)), load)


def test_a_cut_route_is_never_seen_half_written():
    """The runs of a case start together and write the same file: a reader finds it whole every time."""
    args = join.route("death", 1395)
    whole = Path(args[1]).read_text()
    assert whole.startswith("pass:235 START,6\n") and max(int(x[5:].split()[0]) for x in whole.splitlines()) < 1395
    with ThreadPoolExecutor(5) as pool:
        writers = [pool.submit(lambda: [join.route("death", 1395) for _ in range(200)]) for _ in range(4)]
        reads = 0
        while not all(w.done() for w in writers) or reads < 200:
            assert Path(args[1]).read_text() == whole
            reads += 1
        for w in writers:
            w.result()


def test_a_fault_starts_from_the_sound_game_not_from_the_fault_before_it(monkeypatch, tmp_path):
    """The made-up game is what its source was when ninja last ran: without a build after a fault is taken back, the next fault and every case
    played after the faults find the game broken (MJS 261226-120130-50b3e0: three sound cases red after a fault that had stayed green)."""
    source, game = tmp_path / "source.c", tmp_path / "game"
    source.write_text("sound")

    def ninja(cmd, **_):
        assert cmd[0] == "ninja"
        game.write_text(source.read_text())
        return subprocess.CompletedProcess(cmd, 0, "", "")

    def test(program, folder, case, twins):
        if game.read_text() != "sound" and case != "deaf":
            raise ValueError("1 of 8 pictures wrong")
    monkeypatch.setattr(join, "ROOT", tmp_path)
    monkeypatch.setattr(join, "SOUND", set())
    monkeypatch.setattr(join.subprocess, "run", ninja)
    monkeypatch.setattr(join, "build", lambda folder: folder)
    monkeypatch.setattr(join, "test", test)
    monkeypatch.setattr(join, "FAULTS", {"one": ("case", [("source.c", "sound", "broken")]), "blind": ("case", [("source.c", "sound", "sound")]),
                                         "unseen": ("deaf", [("source.c", "sound", "broken")])})
    join.fault("one")
    assert source.read_text() == "sound" and game.read_text() == "sound" and join.SOUND == {"case"}
    join.fault("one")       # the sound run of its case is not played again in this process: the fault before left the sound game, rebuilt
    with pytest.raises(RuntimeError, match="the check stayed green"):
        join.fault("blind")
    with pytest.raises(RuntimeError, match="the check stayed green"):       # its case did not see it: the game is sound again all the same
        join.fault("unseen")
    assert source.read_text() == "sound" and game.read_text() == "sound"
    monkeypatch.setattr(join.subprocess, "run", lambda cmd, **_: subprocess.CompletedProcess(cmd, 1, "no", ""))
    with pytest.raises(RuntimeError, match="does not build"):
        join.fault("one")


def test_a_route_can_wait_before_its_last_presses():
    """By hand from the press file: the door's two presses of passes 3967 and 3973 come 24 later, those before stay, and the plain cut is another file."""
    late, plain = (Path(join.route("area2", 4000, *w)[1]) for w in (((3966, 24),), ()))
    assert late != plain and plain.read_text().endswith("pass:3961 L1,4\npass:3967 CIRCLE,4\npass:3973 CIRCLE,4\n")
    assert late.read_text() == plain.read_text().replace("pass:3967 ", "pass:3991 ").replace("pass:3973 ", "pass:3997 ")


def at_yaw(yaw, n5):
    """He looks at `yaw` on every pass; picture 5 is spoiled with n5."""
    def change(n, p, v):
        p.update(yaw=yaw)
        v.update(cx=round((spot(yaw)[0] - 160) * 100) if n else 0)
        if n == 5:
            v.update({k: v[k] + x if k == "cx" else x for k, x in n5.items()})
    return change


def test_a_missing_crosshair_is_excused_only_at_the_very_border():
    """EDGE is 4 pixels: by hand, the last heading nearer than that to the left border is excused and counted, the one before it is not."""
    near = next(y for y in range(1, 700) if spot(y)[0] <= 4)
    assert spot(near - 1)[0] > 4 and spot(near)[0] > 3
    assert [p["unsure"] for p in judged(at_yaw(near, dict(bars=0)))].count(True) == 7
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(at_yaw(near - 1, dict(bars=0)))


def test_the_place_may_be_off_by_the_tolerance_and_no_more():
    """TOLERANCE is 2.5 pixels, also on a black picture and at the border, where only the count is excused."""
    near = next(y for y in range(1, 700) if spot(y)[0] <= 4)
    for yaw, more in ((60, {}), (60, dict(black=1)), (near, {})):
        judged(at_yaw(yaw, dict(cx=240, **more)))
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
            judged(at_yaw(yaw, dict(cx=260, **more)))


def test_a_black_picture_excuses_only_itself():
    assert [p["unsure"] for p in judged(lambda n, p, v: n == 5 and v.update(bars=0, black=1))] == [False] * 5 + [True] + [False] * 2
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 6"):
        judged(lambda n, p, v: (n == 5 and v.update(black=1), n == 6 and v.update(bars=0)))


WRONG = ValueError("3 of 9 pictures wrong, first at pass 4; all by mode/action: {'1/0xb': 3}")
FAULT_RUNS = [      # the source, which build fails (0: none; 1: the sound game's, 2: the broken one's), what the runs without and with the fault raise, the modes it must name, what comes of it
    ("old", 0, [None, WRONG], [], None), ("old", 0, [None, WRONG], ["'1/0xb'"], None), ("old", 0, [None, ValueError("menus-on: exit 10\n")], [], None),
    ("old", 0, [WRONG], [], "proves nothing"), ("new", 0, [None], [], "0 sites"), ("old old", 0, [None], [], "2 sites"), ("old", 1, [], [], "does not build"), ("old", 2, [None], [], "does not build"),
    ("old", 0, [None, None], [], "stayed green"), ("old", 0, [None, WRONG], ["'2/0x0'"], "red, but not at"),
    ("old", 0, [None, ValueError("menus: not gone through: ['x']")], [], "not gone through"), ("old", 0, [None, ValueError("menus-on: exit 7\n")], [], "exit 7")]


@pytest.mark.parametrize("source, code, runs, names, what", FAULT_RUNS)
def test_a_planted_fault_counts_only_when_the_check_goes_red_for_it(tmp_path, monkeypatch, capsys, source, code, runs, names, what):
    """Each way a fault can prove nothing ends in an error, and the source is put back every time."""
    (tmp_path / "a.c").write_text(source)
    seen = []

    def run(*_, **__):
        seen.append((tmp_path / "a.c").read_text())
        result = runs[len(seen) - 1]
        if result:
            raise result
    monkeypatch.setattr(join, "ROOT", tmp_path)
    monkeypatch.setattr(join, "SOUND", set())
    monkeypatch.setitem(join.FAULTS, "x", ("menus", [("a.c", "old", "new")], *names))
    monkeypatch.setattr(join, "build", lambda folder: None)
    monkeypatch.setattr(join, "test", run)
    made = []
    monkeypatch.setattr(join.subprocess, "run", lambda *_, **__: made.append(1) or join.subprocess.CompletedProcess([], len(made) == code, "", ""))
    if what:
        with pytest.raises((RuntimeError, ValueError), match=what):
            join.fault("x")
    else:
        join.fault("x")
        assert "fault x: RED" in capsys.readouterr().out and seen == ["old", "new"]
    assert (tmp_path / "a.c").read_text() == source and len(seen) == len(runs)


# --- the shop, Continue and the demo (m7-padcross20afix2): a text opened with the stick's second running, and a fault for each of their checks ---
def text_run(first, last, aimed=2, mark_first=False, **every):
    """Aimed with the stick in pass `aimed`, a text up in the passes first..last (they read no pad; their pictures say `window`)."""
    def change(n, p, v):
        p.update(mouse=0, pads=1)
        p.update(every)
        if n == aimed:
            p.update(stick=1)
        if first <= n <= last:
            p.update(pad=0)
            v.update(window=1)
        tail = aimed < n <= aimed + 30 and not every.get("mouse")
        v.update(bars=4 if (tail and not first <= n <= last + 1) or (mark_first and n == first) or (every.get("mouse") and n and not first <= n <= last + 1) else 0)
    return change


def pictures(change, passes=60):
    return join.judged(join.read(log(change, passes)))[0]


@pytest.mark.parametrize("change, live, what", [
    (text_run(10, 20), True, "the picture before it (pass 8) has the crosshair by the stick (4 bars); the text's first picture shows pass 9, 7 passes after"),
    # by hand: aimed in pass 2, the last mark is on picture 32, which shows pass 31; the text's first picture 33 shows pass 32, the 30th after it
    (text_run(33, 40), True, "shows pass 32, 30 passes after the last one he aimed in (the second: 30), with 0 bars"),
    (text_run(34, 40), False, "the picture before it (pass 32) has no crosshair by the stick (0 bars)"),       # one pass later: the second is over
    (text_run(45, 50), False, "has no crosshair by the stick"),                             # long after: m7-padcross20afix1's shop
    (text_run(10, 20, mark_first=True), False, "of these with a crosshair on the first picture: 1"),
    (text_run(10, 20, mouse=1), False, "has no crosshair by the stick (4 bars)"),           # the mouse's crosshair is not the stick's second
    (text_run(70, 80), False, "texts opened with the stick's second running: 0")])          # no text at all in these 60 passes
def test_a_text_must_open_while_the_sticks_second_runs(capsys, change, live, what):
    assert join.live_entry(pictures(change)) is live
    assert what in capsys.readouterr().out


def test_one_text_opened_in_the_second_is_enough_and_each_opening_is_printed(capsys):
    def change(n, p, v):
        text_run(10, 14)(n, p, v)
        if 50 <= n <= 55:
            p.update(pad=0)
            v.update(window=1, bars=0)
    assert join.live_entry(pictures(change, 70))
    out = capsys.readouterr().out
    assert out.count("a text opens at vblank") == 2 and "texts opened with the stick's second running: 1, of these with a crosshair on the first picture: 0" in out


NEW_CASES = ("stick_shop", "stick_continue", "stick_demo")


def test_every_check_of_the_shop_continue_and_the_demo_has_its_fault(monkeypatch):
    """The needs are read from the cases themselves and compared with the fault table by name: a check without a fault is red here, and so is a
    fault that names a check its case does not have."""
    monkeypatch.setattr(join, "CITY", ["card"])
    for case in NEW_CASES:
        needs = set(join.CASES[case](True)[2])
        named = [need for name, (wants, _) in join.AT.items() if join.FAULTS[name][0] == case for need in wants]
        assert set(named) == needs, (case, needs ^ set(named))
    assert {join.FAULTS[name][0] for name in join.AT} == set(NEW_CASES) and set(join.AT) <= set(join.FAULTS)
    assert not set(join.AT) & set(join.NAVIGATION) and all(len(join.FAULTS[name]) == 2 for name in join.AT)
    assert len([name for name in join.FAULTS if join.FAULTS[name][0] in NEW_CASES]) == 15 and len(join.AT) == 13
    assert {name: join.NAVIGATION[name] for name in join.NAVIGATION if join.FAULTS[name][0] in NEW_CASES} == {
        "shop: he never speaks": ("exit 7", "stuck ?text"), "shop: START never comes": ("exit 7", "stuck ?main4")}


def test_every_fault_has_its_one_site_in_the_real_source():
    """Each planted fault's place, read from the checkout's own files: there once (fault() refuses it otherwise, after the sound run)."""
    count = 0
    for name, (case, edits, *_) in join.FAULTS.items():
        for path, old, new in edits:
            if path == join.SCRIPT:
                assert old == case and new, name
                continue
            assert (ROOT / path).read_text().count(old) == 1 and old != new, (name, path)
            count += 1
    assert count >= 40


def test_the_walks_faults_cut_the_recording_where_he_speaks():
    """From the press file itself: he speaks with CIRCLE at pass 7512, steps to the counter at 7500 and presses nothing between the shop's door
    (7174) and that; what follows his word runs from 7700 to the case's cut."""
    walk = (ROOT / join.WALK).read_text()
    presses = [int(x[5:].split()[0]) for x in walk.splitlines() if x.startswith("pass:")]
    assert [n for n in presses if 7174 < n <= 7512] == [7500, 7512] and "pass:7500 UP,4\npass:7512 CIRCLE,4\npass:7700 CROSS,4\n" in walk
    assert join.AFTER_TALK.startswith("pass:7700 CROSS,4\n") and join.AFTER_TALK.endswith("pass:10736 START,4\n") and walk.count(join.AFTER_TALK) == 1
    assert len(join.AFTER_TALK.splitlines()) == len([n for n in presses if 7512 < n < 10740])


def test_the_shop_aims_in_play_before_the_text_and_its_script_faults_do_not(monkeypatch):
    monkeypatch.setattr(join, "CITY", ["card"])
    on, off = (join.CASES["stick_shop"](x)[0] for x in (True, False))
    # scheme 2.0, the buster and the stick up (never sideways before he speaks: that would turn him), let go, and only then the text; then the stick in the open text
    assert on.startswith("*pad .7478 ?play =shop *scheme:1 .2 *arm:1 *stick:0,-20000 .8 =aim !aim *stick:0,0 ?text =opened .3 *stick:20000,0 .6 =text !text ?choice ")
    assert off == on.replace("*scheme:1 .2 ", "") and "*look" not in on
    monkeypatch.setitem(join.SPOIL, "stick_shop", "the stick only in the open text")
    late = join.CASES["stick_shop"](True)[0]
    assert late.startswith("*pad .7478 ?play =shop *arm:1 ?text *scheme:1 .2 *stick:20000,0 .6 =text ") and "*stick:0,-20000" not in late
    monkeypatch.setitem(join.SPOIL, "stick_shop", "the mouse looks")
    assert join.CASES["stick_shop"](True)[0] == on + " *look:3,0 .6 =mouse"
    plain = join.CASES["stick_continue"](True)[0]
    monkeypatch.setitem(join.SPOIL, "stick_continue", "the mouse looks")
    assert join.CASES["stick_continue"](True)[0] == plain + " *look:3,0 .6 =mouse" and "*look" not in plain


def test_the_demo_is_the_demos_stage_and_has_no_crosshair(capsys):
    played, none = join.CASES["stick_demo"](True)[2].values()
    row = lambda stage, bars=0, demo=1: dict(demo=demo, main=3, bars=bars, deep=0, source=dict(stage=stage, main=3, pad=0, stick=0))        # noqa: E731
    assert played([row(7)] * 200) and none([row(7)] * 200)
    assert not played([row(7)] * 199) and not played([row(1)] * 300)        # the title's own stage in the demo's turn is no demo
    assert "0 pictures in play in stage 7 (the title's other turn: 300 pictures, in the stages [1])" in capsys.readouterr().out
    assert not played([row(7, demo=0)] * 300)
    assert not none([row(7)] * 200 + [row(7, bars=4)]) and none([row(1, bars=4)] * 3)


AT_RUNS = [      # what the faulty run's pictures do, the fault's row, what comes of it
    (dict(), (["second"], False), "RED: made: not gone through: ['second']; the pictures' rule: green"),
    (dict(), (["first"], False), "not red at"),                              # another check than the one named
    (dict(), (["first", "second"], False), "not red at"),                    # one of the two named stayed green
    (dict(third=False), (["second"], False), "not red at"),                  # a check beside the named one is red too
    (dict(), (["second"], True), "not red at"),                              # the pictures' rule was to be red with it
    (dict(wrong=True), (["second"], False), "not red at"),                   # and is red where it was to stay green
    (dict(wrong=True), (["second"], True), "RED: made: not gone through: ['second']; the pictures' rule: 1 of 8 pictures wrong, first at pass 5"),
    (dict(second=True), (["second"], False), "not red at"),                  # the check stayed green
    (dict(), (["fourth"], False), "has no check"),
    (dict(stuck=True), (["second"], False), "red, but before the case's checks")]


@pytest.mark.parametrize("run, row, what", AT_RUNS)
def test_a_fault_of_a_named_check_is_red_at_that_check_alone(tmp_path, monkeypatch, capsys, run, row, what):
    """fault() with a row in AT: the faulty run is played to its end; the checks that refuse it must be the named ones, all and no other, and
    the pictures' rule red or green as the row says. The script's fault is set for that run alone."""
    (tmp_path / "a.c").write_text("old")
    seen = []

    def record(game, folder, case):
        seen.append(((tmp_path / "a.c").read_text(), dict(join.SPOIL)))
        if run.get("stuck"):
            raise ValueError("made-on: exit 7\nstuck ?text pass=9")
        return join.read(log((lambda n, p, v: n == 5 and v.update(bars=0)) if run.get("wrong") else None))
    needs = {"first": lambda pics: True, "second": lambda pics: run.get("second", False), "third": lambda pics: run.get("third", True)}
    monkeypatch.setattr(join, "ROOT", tmp_path)
    monkeypatch.setattr(join, "SOUND", set())
    monkeypatch.setitem(join.CASES, "made", lambda on: ("", [], needs))
    monkeypatch.setitem(join.FAULTS, "x", ("made", [("a.c", "old", "new"), (join.SCRIPT, "made", "spoiled")]))
    monkeypatch.setitem(join.AT, "x", row)
    monkeypatch.setattr(join, "build", lambda folder: None)
    monkeypatch.setattr(join, "test", lambda *a, **kw: seen.append(("sound", (tmp_path / "a.c").read_text(), dict(join.SPOIL))))
    monkeypatch.setattr(join, "record", record)
    monkeypatch.setattr(join.subprocess, "run", lambda *_, **__: join.subprocess.CompletedProcess([], 0, "", ""))
    if what.startswith("RED"):
        join.fault("x")
        assert f"fault x: {what}" in capsys.readouterr().out
    else:
        with pytest.raises(RuntimeError, match=what):
            join.fault("x")
    # the sound run had neither fault; the faulty run both; nothing is left of either
    assert seen == [("sound", "old", {}), ("new", {"made": "spoiled"})] and (tmp_path / "a.c").read_text() == "old" and join.SPOIL == {}


def test_a_fault_with_two_rows_or_anothers_script_is_refused(tmp_path, monkeypatch):
    (tmp_path / "a.c").write_text("old")
    monkeypatch.setattr(join, "ROOT", tmp_path)
    monkeypatch.setattr(join, "SOUND", {"menus"})
    monkeypatch.setattr(join, "build", lambda folder: None)
    monkeypatch.setattr(join.subprocess, "run", lambda *_, **__: join.subprocess.CompletedProcess([], 0, "", ""))
    monkeypatch.setitem(join.FAULTS, "x", ("menus", [("a.c", "old", "new")]))
    monkeypatch.setitem(join.AT, "x", (["Options open: none"], True))
    monkeypatch.setitem(join.NAVIGATION, "x", ("exit 7",))
    with pytest.raises(RuntimeError, match="more than one row"):
        join.fault("x")
    monkeypatch.delitem(join.NAVIGATION, "x")
    monkeypatch.setitem(join.FAULTS, "x", ("menus", [("a.c", "old", "new")], "'1/0xb'"))
    with pytest.raises(RuntimeError, match="more than one row"):
        join.fault("x")
    monkeypatch.setitem(join.FAULTS, "x", ("menus", [(join.SCRIPT, "stick_shop", "the mouse looks")]))
    with pytest.raises(RuntimeError, match="another case's"):
        join.fault("x")
    assert join.SPOIL == {} and (tmp_path / "a.c").read_text() == "old"


@pytest.mark.parametrize("spoil", ["", "static char *words[8000]; static char *words[8000];"])
def test_a_probe_that_no_longer_fits_the_player_is_refused(tmp_path, monkeypatch, spoil):
    """A site of tests/pc_options_live.c that is gone, or there twice, is an error, not a probe with a part missing."""
    (tmp_path / "tests").mkdir()
    (tmp_path / "tests/pc_options_live.c").write_text((ROOT / "tests/pc_options_live.c").read_text().replace("static char *words[8000];", spoil))
    monkeypatch.setattr(join, "ROOT", tmp_path)
    with pytest.raises(ValueError, match="probe site 'static char"):
        join.build(tmp_path / "out")


@pytest.mark.parametrize("body, what", [("exit 7", "exit 7"), ("kill -9 $$", "exit -9"), ("exit 0", None)])
def test_a_game_that_failed_or_left_no_log_is_refused(tmp_path, monkeypatch, body, what):
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    game = tmp_path / "game"
    game.write_text(f"#!/bin/sh\n{body}\n")
    game.chmod(0o755)
    (tmp_path / "menus-on.log").write_text(log())      # an earlier run's log must not be read as this one's
    with pytest.raises(ValueError if what else FileNotFoundError, match=what):
        join.record(game, tmp_path, "menus")


# --- a target in the shot's way (the F row): the map does not say where the mark stands, so only that it is there is judged ---
def test_a_target_in_the_way_excuses_the_place_of_that_picture_and_nothing_else():
    """Picture 5 shows pass 4. Its mark 30 pixels from the map's place: refused; with a target in pass 4's trace: accepted and counted; the target in
    another pass's trace excuses nothing; and with the target the mark must still be there, whole, and not be there when none is due."""
    away = at_yaw(60, dict(cx=3000))
    def foe(at, inner=away):
        return lambda n, p, v: (inner(n, p, v), n == at and p.update(foe=1))
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
        judged(away)
    assert [p["foe"] for p in judged(foe(4))] == [False] * 5 + [True] + [False] * 2
    for other in (3, 5):
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
            judged(foe(other))
    for spoiled in (dict(bars=0), dict(bars=3), dict(spread=1)):
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
            judged(foe(4, at_yaw(60, spoiled)))
    with pytest.raises(ValueError, match="pictures wrong"):       # no mark is due where the pad was not read, target or not
        judged(foe(4, lambda n, p, v: (at_yaw(60, {})(n, p, v), n == 4 and p.update(pad=0))))


def test_a_target_before_a_place_outside_the_picture_excuses_the_count_of_that_picture_and_nothing_else():
    """He looks so far left that the map's place is 8 pixels and more outside the picture (by hand, spot()): no mark is due. One on picture 5 is
    refused; with a target in pass 4's trace it is accepted and counted, and so is none; a broken mark is still refused, and the target of
    another pass excuses nothing."""
    out = next(y for y in range(1, 900) if spot(y)[0] < -8)
    assert spot(out - 1)[0] >= -8 and spot(out)[0] > -9

    def run(foe, bars, spread=0):
        def change(n, p, v):
            p.update(yaw=out)
            v.update(bars=0, cx=0, cy=0)
            if n == foe:
                p.update(foe=1)
            if n == 5:
                v.update(bars=bars, cx=-9000 if bars else 0, spread=spread)
        return change
    judged(run(None, 0))
    with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5 vblank 5: 4 bars .* expected 0"):
        judged(run(None, 4))
    for bars in (4, 0):
        pics = judged(run(4, bars))
        assert [p["unsure"] for p in pics] == [False] * 5 + [True] + [False] * 2 and pics[5]["foe"] and pics[5]["want"] == 4
    for other in (3, 5):
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
            judged(run(other, 4))
    for bars, spread in ((3, 0), (4, 1), (8, 0)):
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5"):
            judged(run(4, bars, spread))


def test_a_target_that_stops_the_shot_outside_the_picture_excuses_a_missing_mark_and_inside_it_does_not():
    """The F row's place of the stop, by hand: the camera 3600 behind the muzzle, screen distance 320, so (0, y, -900) is on the picture at
    120 + 320 y / 2700 from its top: y 700 at 203 (inside), 1100 at 250.4 (10 below the border), 1030 at 242.1 (within EDGE of it). Picture 5 shows
    pass 4. Inside, the mark must be there, wherever (its place is not judged); outside there must be none; at the border either is taken and
    counted; the stop of another pass excuses nothing; a stop behind the camera has no mark."""
    def run(stop, bars, at=4):
        def change(n, p, v):
            if n == at:
                p.update(foe=1, stop=stop)
            if n == 5:
                v.update(bars=bars, cx=3000 if bars else 0, cy=0)
        return change
    for y in (0, 700):
        pic = judged(run((0, y, -900), 4))[5]
        assert pic["foe"] and pic["stop"] and pic["want"] == 4 and not pic["unsure"]
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5 vblank 5: 0 bars .* expected 4"):
            judged(run((0, y, -900), 0))
    for out in ((0, 1100, -900), (0, -1100, -900), (2000, 0, -900), (0, 0, -3700)):
        pic = judged(run(out, 0))[5]
        assert pic["foe"] and pic["stop"] and pic["want"] == 0 and not pic["unsure"]
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5 vblank 5: 4 bars .* expected 0"):
            judged(run(out, 4))
    for bars in (0, 4):
        assert judged(run((0, 1030, -900), bars))[5]["unsure"]
    for other in (3, 5):       # picture 5 has the map's place of pass 4 then: no mark there is refused (the other pass's own picture, rightly bare, is not)
        def bare(n, p, v, change=run((0, 1100, -900), 0, at=other), own=other + 1):
            change(n, p, v)
            if n == own:
                v.update(bars=0, cx=0, cy=0)
        with pytest.raises(ValueError, match="1 of 8 pictures wrong, first at pass 5 vblank 5: 0 bars .* expected 4"):
            judged(bare)
    assert [p["stop"] for p in judged(run((0, 0, -900), 4))] == [False] * 5 + [True] + [False] * 2


def test_the_last_pass_of_a_run_may_end_before_its_f_row_and_no_other():
    lines = log().splitlines()
    assert lines[-3].startswith("F 7 ")
    join.read("\n".join(lines[:-3] + lines[-2:]))


VK_GOOD = (
    "pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n"
    "pc_game: video=offscreen renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n"
    "gpu_select: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits)) frames=12 commands=180 fallbacks=0\n"
)


def test_judge_renderer_accepts_good_vulkan_log():
    problems, summary = join.judge_renderer(VK_GOOD)
    assert problems == [] and summary == "pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))"


@pytest.mark.parametrize("text, want", [
    # Real fallback: Vulkan GPU cannot start -> original renderer (renderer_opt.c:117 + video.c:239 + gpu_select.c:2364)
    ("pc_game: Vulkan cannot start: no Vulkan driver; using the original renderer\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "gpu_select: renderer=original frames=12 commands=180 fallbacks=0\n",
     "using the original renderer"),
    # Real fallback: crash-guard skipped Vulkan -> original renderer (renderer_opt.c:138)
    ("pc_game: the last start with the High resolution renderer did not finish; using the original renderer\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "gpu_select: renderer=original frames=12 commands=180 fallbacks=0\n",
     "using the original renderer"),
    # Real fallback: window presenter cannot start on Vulkan -> standard SDL renderer (video.c:144 + video.c:239 + render_scale.c:257)
    ("pc_game: renderer=vulkan (llvmpipe)\n"
     "pc_game: Vulkan cannot start: the window has no Vulkan surface; using the standard renderer\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "pc_game: the window shows the picture at the original size: it is not shown through Vulkan\n"
     "gpu_select: renderer=vulkan (llvmpipe) frames=12 commands=180 fallbacks=0\n",
     "window fell back to non-Vulkan renderer"),
    # Window fell back to software without printing Vulkan cannot start (previously missed by vk_shadow.judge_switch)
    ("pc_game: renderer=vulkan (llvmpipe)\n"
     "pc_game: video=offscreen renderer=software startup=default\n"
     "gpu_select: renderer=vulkan (llvmpipe) frames=12 commands=180 fallbacks=0\n",
     "window fell back to non-Vulkan renderer"),
    # Real fallback: Vulkan presenter stopped mid-run (video.c:151)
    (VK_GOOD + "pc_game: Vulkan stopped: device lost; using the standard renderer\n", "Vulkan stopped"),
    # Real fallback: device lost and restarted (video_vk.c:99)
    (VK_GOOD + "pc_game: Vulkan: device lost; started again on llvmpipe\n", "started again on"),
    # Real fallback: non-zero gpu_select fallbacks
    (VK_GOOD.replace("fallbacks=0", "fallbacks=1"), "1 fallbacks"),
    # Zero frames drawn
    (VK_GOOD.replace("frames=12", "frames=0"), "no frame was drawn"),
    # Missing start line
    ("\n".join(VK_GOOD.splitlines()[1:]), "0 lines for start of drawing"),
    # Missing window line
    ("\n".join([VK_GOOD.splitlines()[0], VK_GOOD.splitlines()[2]]), "0 lines for window presenter"),
    # Out of order
    ("\n".join([VK_GOOD.splitlines()[1], VK_GOOD.splitlines()[0], VK_GOOD.splitlines()[2]]), "out of order"),
    # Unexpected renderer line
    (VK_GOOD + "pc_game: renderer=other\n", "unexpected renderer line"),
])
def test_judge_renderer_refuses_fallbacks_and_bad_logs(text, want):
    problems, _ = join.judge_renderer(text)
    assert problems and want in "; ".join(problems), problems


def test_record_with_vulkan_refuses_fallback_and_accepts_good_log(tmp_path, monkeypatch):
    monkeypatch.setenv("GAME_WORK", str(tmp_path))
    monkeypatch.setattr(join, "RENDERER", ["--renderer", "vulkan"])
    game = tmp_path / "game"
    err_file = tmp_path / "fake.err"
    good_log = log()
    game.write_text(
        "#!/bin/sh\n"
        "cat > \"$LIVE_LOG\" <<'EOF'\n" + good_log + "\nEOF\n"
        f"cat '{err_file}' >&2\n"
    )
    game.chmod(0o755)
    err_file.write_text(VK_GOOD)
    assert join.record(game, tmp_path, "menus")
    fallback_err = (
        "pc_game: renderer=vulkan (llvmpipe)\n"
        "pc_game: video=offscreen renderer=software startup=default\n"
        "gpu_select: renderer=vulkan (llvmpipe) frames=12 commands=180 fallbacks=0\n"
    )
    err_file.write_text(fallback_err)
    with pytest.raises(ValueError, match="window fell back to non-Vulkan renderer"):
        join.record(game, tmp_path, "menus")
