"""The verdict of tools/pc/crosshair_foes.py on small logs written by hand: the game's sphere walk, the shots' tracks, broken logs."""
import ast
import gzip
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import crosshair_foes as foes  # noqa: E402

SHOT, FOE = 0x4000, 0x8000   # classes 2 and 4, bits 13 to 15 of the flags
JOIN = 0x200
MASKS = [0xFF] * 8
VALUE = 0x01000000


def row(flags, ident, at, value=VALUE):
    return (flags, ident, *at, value)


def pair(flags, ident, first, second, value=VALUE):
    return [row(flags, ident, first, value), row(flags, ident, second, value)]


@pytest.mark.parametrize("merge, mark", [(1, 0), (2, 1), (3, 1)])
def test_the_grazing_pair_of_the_review(merge, mark):
    # radius 32 from x = 0 to 100 past a sphere of radius 32 at (25, 60): only weight 2 meets it, and merge bits 1 never try that
    rows = pair(SHOT | merge << 9 | 8, 0x10, (0, 0, 0), (100, 0, 0)) + [row(FOE | 8, 0x20, (25, 60, 0))]
    assert foes.marked_by(rows, MASKS, 0x10) == mark


def test_merge_bits_set_the_weights():
    assert [list(foes.weights(m << 9)) for m in range(4)] == [[0], [0, 4, 8], [0, 2, 4, 6, 8], list(range(9))]


@pytest.mark.parametrize("sign", [1, -1])
def test_division_goes_to_zero_on_both_sides(sign):
    # half way the shot is 8.5 away along x, 8 after C's division; the radii add up to 8. Floor or fractions would miss on one side or both.
    rows = pair(SHOT | JOIN | 1, 0x10, (6 * sign, 6, 0), (11 * sign, -6, 0)) + [row(FOE | 1, 0x20, (0, 0, 0))]
    assert foes.marked_by(rows, MASKS, 0x10) == 1
    apart = pair(SHOT | JOIN | 1, 0x10, (6 * sign, 6, 0), (12 * sign, -6, 0)) + [row(FOE | 1, 0x20, (0, 0, 0))]
    assert foes.marked_by(apart, MASKS, 0x10) == 0


def test_the_first_points_decide_the_box():
    rows = pair(SHOT | JOIN | 8, 0x10, (65, 0, 0), (0, 0, 0)) + [row(FOE | 8, 0x20, (0, 0, 0))]
    assert foes.marked_by(rows, MASKS, 0x10) == 0
    rows[0] = row(SHOT | JOIN | 8, 0x10, (64, 0, 0))
    assert foes.marked_by(rows, MASKS, 0x10) == 1


def test_a_call_moves_the_first_index_on():
    # the first foe's call moves the shot's index to its second row; that row walks on to the next foe's first
    far, near = row(FOE | 8, 0x20, (900, 0, 0)), row(FOE | 8, 0x21, (0, 0, 0), 0x02000000)
    shot = pair(SHOT | JOIN | 8, 0x10, (0, 0, 0), (0, 500, 0))
    assert foes.marked_by(shot + [near, far], MASKS, 0x10) == 2
    assert foes.marked_by(shot + [far, near], MASKS, 0x10) == 0


def test_class_masks_ids_and_values_count():
    shot = pair(SHOT | JOIN | 8, 0x10, (0, 0, 0), (0, 0, 0))
    foe = row(FOE | 8, 0x20, (0, 0, 0))
    assert foes.marked_by(shot + [foe], [0] * 8, 0x10) == 0
    assert foes.marked_by(shot + [row(FOE | 8, 0x10, (0, 0, 0))], MASKS, 0x10) == 0
    assert foes.marked_by(shot + [row(FOE | 8, 0x20, (0, 0, 0), 0x00FFFFFF)], MASKS, 0x10) == 0


def test_a_broken_table_is_refused():
    with pytest.raises(ValueError, match="without its second"):
        foes.marked_by([row(SHOT | 8, 0x10, (0, 0, 0)), row(FOE | JOIN | 8, 0x20, (0, 0, 0))], MASKS, 0x10)
    with pytest.raises(ValueError, match="broken TABLE"):
        foes.spheres_table(["1,2,3,4,5"])


# ---- tracks ----

def log():
    """Two shots of weapon 2 in slots 0 and 1, passes 10 to 20; the charge goes down once for each."""
    out = ["WEAPON 2"]
    for t in range(10, 21):
        out.append(f"PLAY {t} 1")
        out.append(f"CHARGE {t} {200 - (t >= 12) - (t >= 14)} 200")
        for k, first, end in ((0, 12, 15), (1, 14, 18)):
            if t == first:
                out.append(f"TAKEN {t} {k} 130")
            if first <= t <= end:
                out.append(f"SHOT {t} {k} {int(t > first)} 0 0 0 0 0 0 {16 + k}")
            if t == end + 1:
                out.append(f"SPARK {t} {k} 0 0 0 0")
    return out


PASSES = list(range(10, 21))


def tracked(lines):
    shots = foes.tracks(lines, PASSES)
    return shots, foes.count_launches(lines, shots, PASSES)


def test_tracks_of_a_whole_log():
    assert tracked(log()) == ([(12, 0, 15), (14, 1, 18)], 2)


@pytest.mark.parametrize("gone, says", [
    (["SHOT 12 0"], "no row of it"),
    (["SHOT 13 0"], "unfinished"),
    (["SHOT 15 0"], "unfinished"),
    (["SPARK 16 0"], "unfinished"),
    (["TAKEN 12 0"], "of no launch"),
    (["TAKEN 12 0", "SHOT 12 0"], "of no launch"),
    (["SHOT 12 0", "SHOT 13 0", "SHOT 14 0", "SHOT 15 0", "SPARK 16 0"], "no row of it"),
    (["TAKEN 12 0", "SHOT 12 0", "SHOT 13 0", "SHOT 14 0", "SHOT 15 0"], "of no launch"),
    (["TAKEN 12 0", "SHOT 12 0", "SHOT 13 0", "SHOT 14 0", "SHOT 15 0", "SPARK 16 0"], "charge went down by 1"),
    (["CHARGE 13"], "CHARGE: not one row"),
    (["WEAPON"], "0 WEAPON rows"),
])
def test_a_deleted_row_is_refused(gone, says):
    with pytest.raises(ValueError, match=says):
        tracked(foes.without(log(), *gone))


@pytest.mark.parametrize("extra, says", [
    ("SHOT 13 0 1 0 0 0 0 0 0 16", "two rows SHOT"),
    ("SHOT 17 0 1 0 0 0 0 0 0 16", "of no launch"),
    ("SHOT 19 1 0 0 0 0 0 0 0 17", "a launch row in pass 19"),
    ("SPARK 16 0 0 0 0 0", "two rows SPARK"),
    ("SPARK 19 5 0 0 0 0", "of no launch"),
    ("TAKEN 17 3 130", "no row of it"),
    ("CHARGE 13 199 200", "CHARGE: not one row"),
])
def test_a_row_too_many_is_refused(extra, says):
    with pytest.raises(ValueError, match=says):
        tracked(log() + [extra])


def test_a_launch_row_in_the_middle_is_refused():
    with pytest.raises(ValueError, match="a launch row in pass 13"):
        tracked([x.replace("SHOT 13 0 1", "SHOT 13 0 0") for x in log()])


def test_other_effects_of_the_pool_are_no_shots():
    assert len(tracked(log() + ["TAKEN 17 3 131"])[0]) == 2


def test_a_shot_from_before_the_measured_passes():
    lines = [x for x in log() if int(x.split()[1]) >= 13 or x.startswith(("TAKEN", "WEAPON"))]
    passes = list(range(13, 21))
    assert foes.tracks(lines, passes) == [(14, 1, 18)]
    with pytest.raises(ValueError, match="of no launch"):
        foes.tracks(foes.without(lines, "TAKEN 12 0"), passes)


def test_weapon_1_fills_up_again():
    lines = [x.replace("WEAPON 2", "WEAPON 1").replace(" 130", " 129") for x in log()]
    assert tracked(lines)[1] == 2
    filled = [x if not x.startswith("CHARGE") or int(x.split()[1]) < 14 else f"CHARGE {x.split()[1]} 200 200" for x in lines]
    assert tracked(filled)[1] == 1
    with pytest.raises(ValueError, match="without end"):
        tracked([x.replace("CHARGE 15 198", "CHARGE 15 32767") for x in lines])


# ---- kept logs and the command line ----

def test_a_kept_log_of_another_run_is_refused(tmp_path, monkeypatch):
    monkeypatch.setattr(foes, "JUDGE", tmp_path)
    with pytest.raises(ValueError, match="no kept log"):
        foes.kept("a", "1")
    with gzip.open(tmp_path / "a.log.gz", "wt") as out:
        out.write("KEPT 1\nSTATE 0 0\n")
    assert foes.kept("a", "1") == ["STATE 0 0"]
    with pytest.raises(ValueError, match="other sources"):
        foes.kept("a", "2")


def test_the_digest_of_a_kept_log_holds_every_input(monkeypatch):
    monkeypatch.chdir(ROOT)
    first = foes.digest(["game"], {"SLOT": "1"}, None)
    others = [foes.digest(["game", "x"], {"SLOT": "1"}, None), foes.digest(["game"], {"SLOT": "2"}, None), foes.digest(["game"], {"SLOT": "1"}, ["1 2 3"])]
    for name in ("PROBE", "MARK"):
        with monkeypatch.context() as m:
            m.setattr(foes, name, "x")
            others.append(foes.digest(["game"], {"SLOT": "1"}, None))
    assert foes.digest(["game"], {"SLOT": "1"}, None) == first
    assert len({first, *others}) == len(others) + 1


@pytest.mark.parametrize("args", [
    ["--part", "3/2"], ["--part", "0/3"], ["--part"], ["--random", "0"], ["--random"], ["--judge", "/no/such/folder"], ["--keep"],
    ["--sheet"], ["--survey", "13"], ["--part", "1/2", "--routes"], ["--random", "3", "--routes"], ["--weapons", "3"], ["--weapons"], ["--weapons", "1", "--tops"], ["--other"]])
def test_other_arguments_print_the_usage(args, tmp_path):
    proc = subprocess.run([sys.executable, str(ROOT / "tools/pc/crosshair_foes.py"), *args], cwd=tmp_path, capture_output=True, text=True, timeout=60)
    assert proc.returncode == 1 and proc.stderr.startswith("usage: ")


# ---- the launch row, and where the mark belongs ----

def two_in_one_slot(second="0"):
    """Two shots in slot 0, the first left with mark 5, the second launched with `second` in its row."""
    return ["WEAPON 2", "TAKEN 12 0 130", "SHOT 12 0 0 0 0 0 0 0 0 16", "SHOT 13 0 1 0 0 0 5 0 0 16", "SPARK 14 0 0 0 0 0",
            "TAKEN 16 0 130", f"SHOT 16 0 0 0 0 0 {second} 0 0 16", "SHOT 17 0 1 0 0 0 0 0 0 16", "SPARK 18 0 0 0 0 0"]


def left_in_slots(lines, tables=None):
    live = {key: list(map(int, data)) for key, data in foes.keyed(lines, "SHOT").items()}
    tables = {t: [(tables or {}).get(t, [])] for t in PASSES}
    return foes.leftovers(lines, foes.tracks(lines, PASSES), live, MASKS, tables)


def fields(rows):
    return [",".join(map(str, r)) for r in rows]


def test_a_shot_that_registers_once_more_as_it_is_freed_may_be_marked_then():
    lines = [x.replace("SHOT 13 0 1 0 0 0 5", "SHOT 13 0 1 0 0 0 0") for x in two_in_one_slot()]
    shot = pair(SHOT | JOIN | 8, 16, (0, 0, 0), (0, 0, 0))
    assert left_in_slots(lines) == {(16, 0): 0}
    assert left_in_slots(lines, {14: fields(shot + [row(FOE | 8, 0x20, (0, 0, 0), 0x04000000)])}) == {(16, 0): 4}
    assert left_in_slots(lines, {14: fields(shot + [row(FOE | 8, 0x20, (900, 0, 0), 0x04000000)])}) == {(16, 0): 0}


def test_a_launch_row_holds_what_the_slot_was_left_with():
    assert left_in_slots(two_in_one_slot()) == {(16, 0): 5}
    assert left_in_slots(two_in_one_slot() + ["TAKEN 15 0 131"]) == {}   # another effect had the slot in between
    assert left_in_slots(two_in_one_slot() + ["TAKEN 15 1 131"]) == {(16, 0): 5}


def ended(flight, left, **more):
    return dict(dict(t=1, flight=flight, left=left, end=flight[-1], on_map=True, solid=0, slot=1), **more)


def spans(line):
    return pytest.approx(line[0], abs=0.01), pytest.approx(line[1], abs=0.01)


def test_a_wall_met_head_on_is_a_point_but_for_whole_units():
    assert foes.contact(ended([(0, 0, 0), (100, 0, 0)], (60, 0, 0))) == spans(((58, 0, 0), (62, 0, 0)))


def test_a_grazed_wall_is_met_along_the_way_that_near_to_it():
    # z falls 4 in 100, the wall at 1249 is crossed at x = -939: two units aside are 50 along the way
    flight = [(-1263, -213, 1263), (-1263, -213, 1263), (-1164, -218, 1258), (-1064, -222, 1254), (-964, -226, 1250), (-864, -231, 1246)]
    near, far = foes.contact(ended(flight, (-864, -231, 1249)))
    assert -995 < near[0] < -985 and -894 < far[0] < -884
    # it does not reach back behind the muzzle
    assert foes.contact(ended([(0, 0, 0), (0, 0, 0), (200, 0, 2)], (200, 0, 1)))[0][0] > -0.001


@pytest.mark.parametrize("left", [(60, 4, 0), (100, -5, 0), (100, 15, 0), (100, 10, 0)])
def test_uneven_ground_gives_the_last_step(left):
    # pushed along two axes, back past the step's start, on past its end, not at all
    assert foes.contact(ended([(0, 0, 0), (100, 10, 0)], left)) == ((0, 0, 0), (100, 10, 0))


VIEW = [4096, 0, 0, 0, 0, 4096, 0, 0, 0, 0, 4096, 0, 100, 0, 0, 0]   # one pixel for each unit at depth 100


@pytest.mark.parametrize("mark, off", [((5, 0), 0), ((5, 3), 3), ((-4, 3), 5), ((13, 4), 5)])
def test_the_distance_to_a_step_counts_past_its_ends(mark, off):
    assert foes.off_line(mark, VIEW, ((0, 0, 100), (10, 0, 100))) == pytest.approx(off)


def test_the_distance_to_a_point():
    assert foes.off_line((3, 4), VIEW, ((0, 0, 100),) * 2) == pytest.approx(5)


# ---- a shot that a foe came to meet: where it would have ended had nobody moved ----

def struck(foe_at, points, wall=None, **more):
    """A straight shot, 100 units a pass along x, met at x = 200; at its launch the only foe stood at foe_at."""
    flight = [(0, 0, 0), (0, 0, 0), (100, 0, 0), (200, 0, 0)]
    own = [[], *(pair(SHOT | JOIN | 8, 0x10, at, before) for before, at in zip(flight, flight[1:]))]
    at = ("64", "1152", "32", "4", *map(str, foe_at), "01000000", "0")
    shot = dict(nudged={}, ahead_nudged={}, calm=False, strayed=[], asked=None, flown=None, stood=None, t=1, k=0, flight=flight, own=own, end=flight[-1], struck=1, solid=0, on_map=False, rest=False, foe=at, near=[at], aims=[None], masks=MASKS, ident=0x10, slot=10, life=60, left_steps=40, answer="free", play=True, passes=3,
                launch=[row(FOE | 8, 0x40, foe_at)], place=1, ahead=None if points is None else (points, wall))
    return dict(shot, **more)


ON = [(200 + 100 * n, 0, 0) for n in range(12)]
WALL = ((430, 0, 0), (433, 0, 0))


def test_a_foe_farther_on_stops_the_shot_where_it_stood():
    # eleven steps on: the check before this one looked eight steps on and called such a mark wrong
    assert foes.expected(struck((1300, 0, 0), ON), 10) == ((1300, 0, 0),) * 2


def test_the_wall_before_that_foe_stops_the_shot():
    assert foes.expected(struck((1300, 0, 0), ON[:4], WALL), 10) == WALL
    assert foes.expected(struck((500, 0, 0), ON[:4], WALL), 10) == ((500, 0, 0),) * 2   # the mark is asked for before the map


def test_the_map_counts_in_the_step_a_foe_came_to_meet():
    here = ((140, 0, 0), (143, 0, 0))
    assert foes.expected(struck((400, 0, 0), ON[:1], here), 10) == here


def test_a_straight_shot_met_before_its_first_step_flies_on():
    shot = struck((400, 0, 0), [(100 * n, 0, 0) for n in range(12)])
    shot = dict(shot, flight=[(0, 0, 0)] * 2, own=[[], pair(SHOT | JOIN | 8, 0x10, (0, 0, 0), (0, 0, 0))], end=(0, 0, 0), passes=1)
    assert foes.expected(shot, 10) == ((400, 0, 0),) * 2


@pytest.mark.parametrize("points, says", [(None, "no AHEAD row"), (ON[1:], "starts elsewhere"), (ON[:1] * 5, "stands still"), (ON, "no telling")])
def test_a_way_on_that_tells_nothing_is_refused(points, says):
    with pytest.raises(ValueError, match=says):
        foes.expected(struck((9000, 0, 0), points), 10)


@pytest.mark.parametrize("line", ["AHEAD 5 0", "AHEAD 5 0 1,2", "AHEAD 5 0 1,2,3 B,1,2", "AHEAD 5 0 B,1,2,3,4,5,6", "AHEAD 5 0 1,2,3 S,1,2", "AHEAD 5 0 S,1,2,3", "AHEAD 5 0 1,2,3\nAHEAD 5 0 1,2,3"])
def test_a_broken_ahead_row_is_refused(line):
    with pytest.raises(ValueError):
        foes.ways_on(line.split("\n"))


def test_an_ahead_row():
    assert foes.ways_on(["AHEAD 5 0 1,2,3 4,5,6 B,1,2,3,4,5,6"]) == {(5, 0): ([(1, 2, 3), (4, 5, 6)], ((1, 2, 3), (4, 5, 6)))}
    assert foes.ways_on(["AHEAD 5 0 1,2,3 S,4,5,6"]) == {(5, 0): ([(1, 2, 3)], ((4, 5, 6),) * 2)}


FLOWN = [(0, 0, 0), (100, 0, 0), (200, 0, 0)]
STOOD = [(100 * n, -n, 0) for n in range(61)]   # as the probe gives it: 60 steps at the standing foe


def homing(home, stood, ahead=(ON, None), **more):
    """The same shot of weapon 1, steering to a foe at `home` that stood at `stood` at its launch; another one met it."""
    foe = lambda at: ("65", "1152", "32", "4", *map(str, at), "01000000", "0")
    shot = struck((0, 900, 0), *ahead)
    return dict(shot, aims=[home] * 3, flown=FLOWN, stood=STOOD, asked=stood, near=[*shot["near"], foe(stood)], foes=[[foe(stood)]] + [[foe(home)]] * 4,
                launch=[*shot["launch"], row(FOE | 8, 0x41, stood)], place=2, **more)


MOVED = (1500, 5, 0), (1500, 0, 0)


def test_who_follows_a_moved_foe():
    assert not foes.follows(homing((1500, 0, 0), (1500, 0, 0)))
    assert foes.follows(homing(*MOVED))
    assert not foes.follows(struck((900, 0, 0), ON))


def test_the_point_read_in_the_last_pass_led_no_step():
    shot = homing((1500, 0, 0), (1500, 0, 0))
    assert not foes.follows(dict(shot, aims=[*shot["aims"][:-1], (1500, 5, 0)]))


def test_a_steering_shot_is_judged_as_far_as_its_foe_stood():
    assert foes.expected(homing(*MOVED), 1) == ((1500, -15, 0),) * 2


def test_the_map_answers_for_the_flight_at_the_standing_foe():
    shot = homing(*MOVED)
    assert foes.expected(dict(shot, answer=(4, WALL)), 1) == WALL
    assert foes.expected(dict(shot, answer=(20, WALL)), 1) == ((1500, -15, 0),) * 2   # behind the foe
    assert foes.expected(dict(shot, answer=(15, WALL)), 1) == ((1500, -15, 0),) * 2   # in the same step: the foe's mark comes first
    assert foes.expected(dict(shot, life=6, stood=STOOD[:7]), 1) == ((600, -6, 0),) * 2   # its range ends before both


def test_a_shot_met_before_its_first_step_is_judged_by_its_flight():
    # weapon 1 in stage 29: the foe it steered to came to meet it at the muzzle, the sight ended one step on, where that foe had stood
    shot = homing((40, 5, 0), (200, 0, 0))
    first = dict(shot, flight=shot["flight"][:2], own=shot["own"][:2], end=(0, 0, 0), aims=[(40, 5, 0)], foes=shot["foes"][:3], passes=1, flown=FLOWN[:1])
    assert not foes.follows(first) and foes.steers_elsewhere(first, 1)
    assert foes.standing_home(first) == (200, 0, 0)
    assert foes.expected(first, 1) == ((200, -2, 0),) * 2


@pytest.mark.parametrize("more, says", [
    (dict(answer=None), "no answer"), (dict(flown=None), "no answer"), (dict(stood=None), "no answer"), (dict(asked=None), "no answer"),
    (dict(asked=(1500, 5, 0)), "the answer is for a foe at"), (dict(aims=[(1500, 6, 0)] * 3), "no foe is there"),
    (dict(life=6, stood=STOOD[:7], answer=(9, WALL)), "an answer for step 9"),
    (dict(flown=FLOWN[:2]), "computed once more"), (dict(flown=[*FLOWN[:2], (200, 0, 1)]), "computed once more"),
    (dict(stood=STOOD[1:]), "a flight of 59 steps"), (dict(stood=STOOD[:60]), "a flight of 59 steps")])
def test_a_steering_shot_without_its_facts_is_refused(more, says):
    with pytest.raises(ValueError, match=says):
        foes.expected(dict(homing(*MOVED), **more), 1)


def test_a_solid_object_stops_the_standing_flight():
    # weapon 8 in stage 20: the check asked the map only, and the shot met the door
    door = (4, ((395, -4, 0),) * 2)
    assert foes.expected(dict(homing(*MOVED), answer=door), 1) == door[1]
    assert foes.expected(dict(homing(*MOVED), answer=(20, door[1])), 1) == ((1500, -15, 0),) * 2


def turned(foe_at, slot, **more):
    """A shot of weapon 2 or 8 that steered to nothing; the launch the sight shows flies along STOOD."""
    shot = struck(foe_at, ON, slot=slot, flown=FLOWN, stood=STOOD, asked=(0, 0, 0), rest=True)
    return dict(shot, **more)


def test_every_shot_of_weapons_2_and_8_is_judged_by_the_flight_the_sight_shows():
    still = homing((1500, 0, 0), (1500, 0, 0), rest=True)
    assert foes.steers_elsewhere(still, 8) and not foes.steers_elsewhere(still, 1)
    assert foes.steers_elsewhere(turned((900, 0, 0), 2), 2) and not foes.steers_elsewhere(struck((900, 0, 0), ON), 10)
    # the real one, turned aside, met a foe the other flies past, and the other way round (stage 19 seed 88, the ruin seed 5)
    assert foes.expected(turned((900, 64, 0), 8, answer=(12, WALL)), 8) == WALL
    assert foes.expected(turned((900, -73, 0), 8, answer=(12, WALL)), 8) == ((900, -9, 0),) * 2


def test_weapon_2_meets_a_foe_a_step_earlier():
    assert foes.expected(turned((900, 0, 0), 8), 8) == ((900, -9, 0),) * 2
    assert foes.expected(turned((900, 0, 0), 2), 2) == ((800, -8, 0),) * 2


def test_a_flight_may_end_where_it_starts():
    # weapon 8 in stage 19: launched with the muzzle in a wall
    here = ((0, 0, 0),) * 2
    assert foes.expected(turned((900, 0, 0), 8, answer=(0, here)), 8) == here


def test_an_object_that_moved_is_told():
    one, two = ["224", "5", "-1", "1", "2", "3"], ["224", "5", "-1", "1", "2", "4"]
    assert foes.strayed([one], [one]) == [] == foes.strayed([], [])
    assert foes.strayed([one], [two]) == [(1, 2, 3), (1, 2, 4)]
    assert foes.strayed([one], []) == [(1, 2, 3)] == foes.strayed([], [one])


@pytest.mark.parametrize("at, near", [((1000, 499, 0), True), ((1000, 501, 0), False), ((-501, 0, 0), False), ((1950, 0, 0), True), ((2100, 0, 0), False)])
def test_no_verdict_with_a_moved_solid_object_near_a_flight_that_was_not_flown(at, near):
    straight = [(100 * n, 0, 0) for n in range(61)]
    for shot, slot in ((dict(homing(*MOVED), stood=straight), 1), (struck((1500, 0, 0), [(200 + 100 * n, 0, 0) for n in range(16)]), 10)):
        shot = dict(shot, strayed=[at])
        if near:
            with pytest.raises(ValueError, match="no telling, the solid object"):
                foes.expected(shot, slot)
        else:
            assert foes.expected(shot, slot) == ((1500, 0, 0),) * 2


def test_the_questions_name_the_foe_as_it_stood(monkeypatch):
    shot = homing(*MOVED)
    monkeypatch.setattr(foes, "launches", lambda lines: lines)
    assert foes.questions([dict(shot, life=8), struck((900, 0, 0), ON)], 1) == ["4 0 8 1500,0,0"]
    assert foes.questions([dict(shot, life=8, play=False)], 1) == []
    assert foes.questions([turned((900, 0, 0), 2, life=8)], 2) == ["4 0 8 0,0,0"]
    for life in (0, -1, 65):
        with pytest.raises(ValueError, match=f"a range of {life}"):
            foes.questions([dict(shot, life=life)], 1)
    with pytest.raises(ValueError, match="no foe is there"):
        foes.questions([dict(shot, aims=[(1, 2, 3)] * 3)], 1)
    with pytest.raises(ValueError, match="was not there at the launch"):
        foes.questions([dict(shot, near=shot["near"][:1])], 1)


def test_a_standing_foe_met_elsewhere_than_the_walk_says_is_refused():
    # the walk of this file and the game's must agree where nothing moved; a foe that jumped away since is no such case (stage 19, weapon 8)
    early = struck((100, 0, 0), ON)
    with pytest.raises(ValueError, match="a standing foe was met at"):
        foes.expected(dict(early, calm=True, rest=True), 10)
    assert foes.expected(dict(early, rest=True), 10) == ((100, 0, 0),) * 2


def test_what_counts_as_a_foe_that_moved():
    one = ("64", "1152", "80", "4", "1", "2", "3", "05880000", "0")
    assert foes.placed([one]) == foes.placed([(*one[:7], "05880040", "0")])
    assert foes.placed([one]) != foes.placed([(*one[:4], "2", *one[5:])])


@pytest.mark.parametrize("line", ["STOOD 5 0 1,2", "STOOD 5 0 1,2,3 4", "STOOD 5 0 1,2,3\nSTOOD 5 0 1,2,3"])
def test_a_broken_flight_row_is_refused(line):
    with pytest.raises(ValueError):
        foes.flights(line.split("\n"), "STOOD")


def test_a_flight_row():
    assert foes.flights(["STOOD 5 0 1,2,3 4,5,6", "FLOWN 5 0 7,8,9"], "STOOD") == {(5, 0): [(1, 2, 3), (4, 5, 6)]}


@pytest.mark.parametrize("row", [["-2"], ["3"], ["3", "1,2,3"], ["-3", "1,2,3,4,5,6"], ["-1", "1,2,3,4,5,6"], ["3", "S"], ["3", "S", "1,2"], ["-2", "S", "1,2,3"], ["3", "B", "1,2,3"], []])
def test_a_broken_answer_is_refused(row):
    with pytest.raises((ValueError, IndexError)):
        foes.answered(row)


def test_an_answer():
    assert foes.answered(["-1"]) == "free"
    assert foes.answered(["3", "1,2,3,4,5,6"]) == (3, ((1, 2, 3), (4, 5, 6)))
    assert foes.answered(["3", "S", "4,5,6"]) == (3, ((4, 5, 6),) * 2)


# ---- the range ----

def test_a_shot_ends_with_its_range():
    # the shot of weapon 1 at the boss, seed 7: nine steps left, the wall lay farther on
    assert foes.expected(struck((9000, 0, 0), ON, WALL, left_steps=3), 10) == ((500, 0, 0),) * 2
    assert foes.expected(struck((9000, 0, 0), ON, WALL, left_steps=11), 10) == WALL
    assert foes.expected(struck((9000, 0, 0), ON, None, left_steps=11), 10) == ((1300, 0, 0),) * 2
    assert foes.expected(struck((500, 0, 0), ON, WALL, left_steps=3), 10) == ((500, 0, 0),) * 2
    with pytest.raises(ValueError, match="no telling"):
        foes.expected(struck((9000, 0, 0), ON, None, left_steps=-1), 10)


# ---- an object that takes a shot onto its top without a hit ----

def test_the_step_after_a_nudge_starts_where_the_object_put_the_shot():
    past, onto = turned((970, 54, 0), 8, answer=(12, WALL)), {9: (930, 80, 0)}
    assert foes.expected(past, 8) == WALL
    assert foes.expected(dict(past, nudged=onto), 8) == ((1000, -10, 0),) * 2
    way = [(100 * n, -n, 0) for n in range(2, 13)]
    shot = struck((970, 54, 0), way, WALL, end=way[0])
    shot = dict(shot, flight=[*shot["flight"][:-1], way[0]], own=[*shot["own"][:-1], pair(SHOT | JOIN | 8, 0x10, way[0], (100, 0, 0))])
    assert foes.expected(shot, 10) == WALL
    assert foes.expected(dict(shot, ahead_nudged={7: (930, 80, 0)}), 10) == ((1000, -10, 0),) * 2


def test_a_flight_without_its_nudges_row_is_refused():
    with pytest.raises(ValueError, match="no answer for the flight"):
        foes.expected(turned((900, 0, 0), 8, nudged=None), 8)
    with pytest.raises(ValueError, match="no AHEADNUDGED row"):
        foes.expected(struck((1300, 0, 0), ON, ahead_nudged=None), 10)


def test_the_nudges_of_a_flight():
    assert foes.nudges(["NUDGED 5 0", "NUDGED 6 0 3,1,2,3 5,4,5,6"], "NUDGED") == {(5, 0): {}, (6, 0): {3: (1, 2, 3), 5: (4, 5, 6)}}


@pytest.mark.parametrize("line", ["NUDGED 5 0 1,2,3", "NUDGED 5 0 3,1,2,3 3,1,2,3", "NUDGED 5 0 5,1,2,3 3,1,2,3", "NUDGED 5 0\nNUDGED 5 0"])
def test_a_broken_nudges_row_is_refused(line):
    with pytest.raises(ValueError):
        foes.nudges(line.split("\n"), "NUDGED")


def test_marks_off_counts_every_mark_that_must_be_refused():
    clean = {(1, 0): (100, 100), (2, 0): (100, 100), (3, 0): None, (4, 0): (100, 100), (5, 0): None}
    broken = {(1, 0): (105, 100), (2, 0): (106, 100), (3, 0): (100, 100), (4, 0): None, (5, 0): None}
    assert set(foes.marks_off(clean, broken, 5.3)) == {(2, 0), (3, 0), (4, 0)}
    with pytest.raises(ValueError, match="not the same shots"):
        foes.marks_off(clean, {key: broken[key] for key in list(broken)[1:]}, 5.3)


def doubled(source):
    """The names a module's top level defines twice: the later one silently takes the earlier one's calls."""
    names = [n.name for n in ast.parse(source).body if isinstance(n, (ast.FunctionDef, ast.ClassDef))]
    return sorted({n for n in names if names.count(n) > 1})


def test_no_function_takes_the_name_of_another():
    assert doubled("def a(): pass\ndef b(): pass\ndef a(x): pass\n") == ["a"]
    assert doubled(Path(foes.__file__).read_text(encoding="utf-8")) == []


# ---- the streams of a whole log ----

FIRST, LAST = 48, 72   # the measured passes; the run starts at pass 0


def sealed(lines):
    """The log with the ROWS rows its probe would have written, one after each pass's rows."""
    out, rows = [], {}
    for line in lines:
        tag, t = line.split(" ")[0], line.split(" ")[1]
        rows.setdefault(tag, []).append(line)
        out.append(line)
        if line.startswith("END "):
            out.pop()
            del rows["END"]
            out.append(f"ROWS {t}" + "".join(f" {name} {len(got)} {sum(x.count(' ') for x in got)}" for name, got in rows.items()))
            rows = {}
    return out


def whole_log(slot=1, steering=True):
    """A run of weapon `slot` as the probe writes it, every stream in it: three shots straight along z at 100 a pass. The one of pass 50 is met by a foe that
    came to it, that of 56 is stopped by a solid object, that of 62 by the map; the first two in passes that overlap with none."""
    kind, ends = 128 + slot, {(50, 0): ("foe", 53), (56, 1): ("solid", 59), (62, 0): ("map", 65)}
    out = []
    for t in range(LAST + 1):
        def say(tag, *data):
            out.append(" ".join(map(str, (tag, t, *data))))
        # what the game did since the row of the pass before: the steps of that pass and its tests, by the game's own order
        before = [(a, k, how, end) for (a, k), (how, end) in ends.items() if a < t <= end + 1]
        for a, k, how, end in before:
            u = t - 1
            if u > a:
                if how == "solid" and u == end:
                    out.append(f"SOLIDHIT {u} {k} 5 1")
                if how == "map" and u == end:
                    out.append(f"MAPHIT {u} {k} 0 0 {1000 + 100 * (u - a - 1)}")
                if slot in foes.STEERS:
                    out.append(f"AIMS {u} {k} " + ("1 0 0 9000" if steering and how != "map" else "0"))
        for (a, k) in ends:
            if a == t:
                say("TAKEN", k, kind)
        if t == 55:
            say("TAKEN", 7, 40)   # an effect of another kind
        if t in (47, 49, 60):
            say("LOOK", 3, -1)
        if t < FIRST:
            say("STATE", f"{t:x}")
            say("END")
            continue
        here = {(a, k): (how, end) for (a, k), (how, end) in ends.items() if a <= t <= end}
        foe_at = (0, 0, 1200) if t >= 53 and t < 55 else (0, 0, 9000)   # it jumps into the way of the first shot, then back
        spheres = []
        for (a, k), (how, end) in here.items():
            if t > a:
                z = 1000 + 100 * (t - a - 1)
                spheres += [row(SHOT | JOIN | 8, 16 + k, (0, 0, z)), row(SHOT | JOIN | 8, 16 + k, (0, 0, max(z - 100, 1000)))]
        spheres.append(row(FOE | 8, 0x40, foe_at))
        say("PLAY", 1)
        say("MARK", 1, 0, 0, "1.5", len(spheres), 1, 0, 0, 9000)
        say("WALL", 1, 0, 0, 0, 0, 9000)
        say("STATE", f"{t:x}")
        if t % 50 == 0:
            say("PLACE", 0, 1, 2, 3, 4)
        say("VIEW", *VIEW_ROW)
        say("CHARGE", 200 - sum(a <= t for a, _ in ends), 250)
        if t == FIRST:
            out.append(f"WEAPON {slot}")
            say("MASKS", *[255] * 8)
        say("TABLE", *fields(spheres))
        for (a, k), (how, end) in ends.items():
            if a + 1 < t <= end + 1:
                if a + 1 == t - 1:
                    out.append(f"RESTS {t - 1} {k} 0 1")
                out.append(f"TOUCH {t - 1} {k} {int(how == 'solid' and t - 1 == end)}")
            z = 1000 + 100 * (min(t, end) - a - 1)
            if t == end + 1:
                say("SPARK", k, 0, 0, z, int(how == "solid"))
            if (a, k) not in here:
                continue
            if t == a:
                say("PATH", "0,0,1000", "0,0,1100")
                say("SHOT", k, 0, 0, 0, 1000, int(a == 62), 0, 0, 16 + k)   # what the first shot left in the slot
                continue
            struck = int(how == "foe" and t == end)
            say("SHOT", k, 1, 0, 0, z, struck, 0, 128, 16 + k)
            if t == a + 1:
                say("MODE", k, 0, 0)
            say("LIFE", k, -1 if slot == 10 else 30 - (t - a))
            if struck and slot in (1, 10):
                say("AHEAD", k, *(f"0,0,{z + 100 * n}" for n in range(4)), f"B,0,0,{z + 350},0,0,{z + 353}")
                say("AHEADNUDGED", k)
        say("FOE", 64, 1152, 32, 4, *foe_at, "01000000", 0)
        if here or t % 50 == 0:
            say("SOLID", 5, 1, -1, 0, 0, 5000)
        say("END")
    return sealed(out)


VIEW_ROW = [4096, 0, 0, 0, 0, 4096, 0, 0, 0, 0, 4096, 0, 100, 0, 0, 0]
LOGGED = {slot: whole_log(slot) for slot in (1, 10)}


@pytest.mark.parametrize("slot", [1, 10])
def test_a_whole_log_is_read(slot):
    shots = foes.launches(LOGGED[slot])
    assert [(s["t"], s["k"], s["passes"], s["struck"], s["solid"], s["on_map"]) for s in shots] == [(50, 0, 3, 1, 0, False), (56, 1, 3, 0, 5, False), (62, 0, 3, 0, 0, True)]
    home = (0, 0, 9000) if slot == 1 else None
    assert [s["aims"] for s in shots] == [[home] * 3, [home] * 3, [None] * 3]


STREAMS = sorted({x.split(" ")[0] for log in LOGGED.values() for x in log})


def faults(lines, tag):
    """Every row of the stream deleted, doubled and broken, and every two neighbours of other passes exchanged."""
    at = [n for n, x in enumerate(lines) if x.startswith(tag + " ")]
    for n in at:
        yield f"{lines[n]} deleted", lines[:n] + lines[n + 1:]
        yield f"{lines[n]} doubled", lines[:n + 1] + lines[n:]
        yield f"{lines[n]} broken", lines[:n] + [lines[n] + "x"] + lines[n + 1:]
        yield f"{lines[n]} cut", lines[:n] + [lines[n].rsplit(" ", 1)[0]] + lines[n + 1:]
    for a, b in zip(at, at[1:]):
        if lines[a].split()[1] != lines[b].split()[1]:
            out = list(lines)
            out[a], out[b] = lines[b], lines[a]
            yield f"{lines[a]} and {lines[b]} exchanged", out


def test_the_log_here_has_every_stream_of_the_first_replay():
    assert set(STREAMS) == set(foes.FORMS) - set(foes.ANSWERS) - {"TOPSET", "WHOLE"}
    said = {m for m in foes.re.findall(r'foe_say\("([A-Z]+) %', foes.PROBE)} | set(foes.re.findall(r'foe_points\("([A-Z]+)"', foes.PROBE)) | {"ROWS"}
    assert said == set(foes.FORMS)


@pytest.mark.parametrize("tag", STREAMS)
def test_no_row_of_any_stream_is_lost_doubled_broken_or_out_of_order(tag):
    tried = 0
    for lines in LOGGED.values():
        for what, broken in faults(lines, tag):
            with pytest.raises(ValueError):
                foes.launches(broken)
                pytest.fail(f"accepted: {what}")
            tried += 1
    assert tried


@pytest.mark.parametrize("line, says", [("TOPSET 5 1 2 3 box 1 2 3 4 top 5", None), ("TOPSET 5 1 2 3 box 1 2 3 top 5", "broken TOPSET"), ("WHOLE 0 9 0 1 5 5", None), ("WHOLE 0 9 0 1 5", "broken WHOLE"),
                                        ("SHOTS 5 1", "no row of a known name"), ("pc_game: any words 5", None), ("Mega Man Legends 2.0 build", None),
                                        ("3a", "no row of a known name"), (" 5 1", "no row of a known name"), ("", "no row of a known name"), ("pc_gam", "no row of a known name")])
def test_the_forms_of_the_other_rows(line, says):
    if says is None:
        return foes.formed([line])
    with pytest.raises(ValueError, match=says):
        foes.formed([line])


def test_the_streams_of_routes_and_tops_are_counted_too():
    log = sealed(["STATE 0 0", "END 0", "TOPSET 1 1 2 3 box 1 2 3 4 top 5", "WHOLE 0 0 0 1 5 5", "STATE 1 0", "END 1", "WHOLE 1 1 0 2 5 5", "STATE 2 0", "END 2"])
    foes.whole(log)
    for tag in ("TOPSET", "WHOLE", "STATE", "ROWS"):
        for what, broken in faults(log, tag):
            with pytest.raises(ValueError):
                foes.whole(broken)
                pytest.fail(f"accepted: {what}")


@pytest.mark.parametrize("tag", STREAMS)
def test_a_row_torn_in_two_is_refused_wherever_it_tears(tag):
    # torn inside its last number, the first piece still has the row's form and its count of fields
    for lines in LOGGED.values():
        at = [n for n, x in enumerate(lines) if x.startswith(tag + " ")]
        for n in {at[0], at[-1]} if at else ():
            for cut in range(1, len(lines[n])):
                with pytest.raises(ValueError):
                    foes.launches(lines[:n] + [lines[n][:cut], lines[n][cut:]] + lines[n + 1:])
                    pytest.fail(f"accepted: {lines[n]} torn at {cut}")


@pytest.mark.parametrize("ident", [0x40, 0x41])   # a second sphere of the same object, or another object
def test_two_foes_of_a_pass_may_stand_in_either_order(ident):
    lines = list(LOGGED[1])
    for n, x in enumerate(lines):   # another foe far off in each pass, after the first
        f = x.split(" ")
        if f[0] == "TABLE":
            lines[n] += " " + ",".join(map(str, row(FOE | 8, ident, (3000, 0, 9000))))
        elif f[0] == "MARK":
            f[6] = str(int(f[6]) + 1)
            lines[n] = " ".join(f)
        elif f[0] == "FOE":
            f[2], f[6:9] = str(ident), ["3000", "0", "9000"]
            lines[n] = x + "\n" + " ".join(f)
    lines = sealed([x for part in lines for x in ("END " + part.split()[1] if part.startswith("ROWS ") else part).split("\n")])
    at = next(n for n, x in enumerate(lines) if x.startswith("FOE "))
    turned = list(lines)
    for n, x in enumerate(lines[:-1]):
        if x.startswith("FOE ") and lines[n + 1].startswith("FOE ") and turned[n] == x:
            turned[n], turned[n + 1] = lines[n + 1], x
    assert turned != lines and foes.launches(turned) == foes.launches(lines)   # all it tells of a shot, the place of a sphere among its object's too
    with pytest.raises(ValueError, match="FOE"):   # the nearest that is refused: one of the two twice, the other gone
        foes.launches(lines[:at] + [lines[at]] * 2 + lines[at + 2:])


@pytest.mark.parametrize("broken", ["STATE", "STATE 3", "STATE 7f", "STATE 3 0 0", "STATE x 0"])
def test_a_state_row_that_is_not_whole_is_a_finding(broken):
    log = [f"STATE {t} {t:x}" for t in range(6)]
    assert foes.states(log, 6) == [f"{t:x}" for t in range(6)]
    with pytest.raises(ValueError, match="a broken STATE row"):
        foes.states([*log[:3], broken, *log[4:]], 6)


def test_the_order_inside_one_pass_is_free():
    lines = LOGGED[1]
    want = foes.launches(lines)
    ends = [n for n, x in enumerate(lines) if x.startswith("ROWS ")]
    turned_round = [x for a, b in zip([-1, *ends], ends) for x in [*lines[a + 1:b][::-1], lines[b]]]
    assert turned_round != lines and foes.launches(turned_round) == want


AIMED = [x for x in LOGGED[1] if x.startswith("AIMS ")]


@pytest.mark.parametrize("what, gone", [("one", AIMED[1:2]), ("a shot's", AIMED[:3]), ("a shot's without a home", AIMED[6:]), ("all", AIMED)])
def test_a_missing_steering_row_is_named(what, gone):
    first = gone[0].split()
    with pytest.raises(ValueError, match=rf"shot \d+ slot {first[2]}, pass {first[1]}: no AIMS row"):
        foes.launches([x for x in LOGGED[1] if x not in gone])


@pytest.mark.parametrize("new, says", [
    ([AIMED[1]] * 2, "two rows AIMS 52 0: shot 50 slot 0, pass 52"), (["AIMS 52 0"], "broken AIMS row of shot 50 slot 0, pass 52"), (["AIMS 52 0 2"], "broken AIMS row"),
    (["AIMS 52 0 0 1 2 3"], "broken AIMS row"), (["AIMS 52 0 1 2 3"], "broken AIMS row"), (["AIMS 52 0 -1718 -450 -1614"], "broken AIMS row"), ([AIMED[1], "AIMS 52 5 0"], "slot 5, pass 52, of no launch: a AIMS row too many")])
def test_a_steering_row_that_is_none_is_named(new, says):
    at = LOGGED[1].index(AIMED[1])
    with pytest.raises(ValueError, match=says):
        foes.launches(LOGGED[1][:at] + new + LOGGED[1][at + 1:])


@pytest.mark.parametrize("tag, says", [("SHOT", "SHOT: a row of pass"), ("SPARK", "SPARK: a row of pass"), ("TAKEN", "TAKEN: a row of pass")])
def test_the_first_and_last_rows_exchanged_are_told_by_name(tag, says):
    lines = list(LOGGED[10])
    at = [n for n, x in enumerate(lines) if x.startswith(tag + " ")]
    lines[at[0]], lines[at[-1]] = lines[at[-1]], lines[at[0]]
    with pytest.raises(ValueError, match=says):
        foes.launches(lines)


def test_a_log_of_an_older_probe_is_a_gap(monkeypatch):
    old = {slot: [x for x in log if not x.startswith("ROWS ")] for slot, log in LOGGED.items()}
    for log in old.values():
        with pytest.raises(ValueError, match="GAP: no ROWS rows"):
            foes.launches(log)
    monkeypatch.setattr(foes, "OLD", True)
    with pytest.raises(ValueError, match="GAP: weapon 1 steers"):
        foes.launches(old[1])
    with pytest.raises(ValueError, match="GAP: weapon 1 steers"):
        foes.whole([x.replace(" 1 0 0 9000", " 0 0 9000") for x in old[1]])
    assert len(foes.launches(old[10])) == 3
    # what its rows still prove of each other
    for tag in set(STREAMS) - {"ROWS", "AIMS", "LOOK", "TAKEN", "RESTS"}:
        for what, broken in faults(old[10], tag):
            if any(x in what for x in (" deleted", " broken", " exchanged")):
                with pytest.raises(ValueError):
                    foes.launches(broken)
                    pytest.fail(f"accepted: {what}")


ANSWERED = ["FLOWN 53 0 0,0,1000 0,0,1100", "ASKED 53 0 0,0,9000", "NUDGED 53 0", "STOOD 53 0 0,0,1000 0,0,1100", "ANSWER 53 0 -1"]


def test_each_question_has_its_five_rows_once():
    shot = dict(t=50, passes=3, k=0, play=True)
    foes.replied(ANSWERED, [shot], 2)
    foes.replied([], [dict(shot, play=False)], 2)
    foes.replied(ANSWERED[::-1], [shot], 2)
    for n in range(5):
        with pytest.raises(ValueError, match="no answer for the flight"):
            foes.replied(ANSWERED[:n] + ANSWERED[n + 1:], [shot], 2)
        with pytest.raises(ValueError, match="two rows"):
            foes.replied(ANSWERED + ANSWERED[n:n + 1], [shot], 2)
        with pytest.raises(ValueError, match="too many"):
            foes.replied(ANSWERED + [ANSWERED[n].replace(" 53 ", " 60 ")], [shot], 2)
        with pytest.raises(ValueError, match="broken"):
            foes.formed([ANSWERED[n] + "x"])
        with pytest.raises(ValueError, match="a row of pass 53 after one of pass 60"):
            foes.formed([ANSWERED[n].replace(" 53 ", " 60 "), ANSWERED[n]])


def test_the_second_replay_is_checked_whole(monkeypatch):
    # its rows are taken over only after its own ROWS were held against them
    monkeypatch.setattr(foes, "questions", lambda lines, slot: ["q"])
    first, again = ["STATE 0 0"], sealed(["STATE 0 0", *ANSWERED, "END 0"])
    monkeypatch.setattr(foes, "play", lambda *a, asked=(), **o: again if asked else first)
    assert foes.run("ruin", 2) == first + ANSWERED
    for n, line in enumerate(again):
        if line in ANSWERED:
            with pytest.raises(ValueError, match="the probe wrote"):
                foes.whole(again[:n] + again[n + 1:])


def test_a_kept_log_that_is_cut_off_is_refused(tmp_path, monkeypatch):
    monkeypatch.setattr(foes, "JUDGE", tmp_path)
    packed = gzip.compress(b"KEPT 1\n" + b"".join(b"STATE %d %x\n" % (n, n * n) for n in range(500)))
    for data in (packed[:len(packed) // 2], packed[:200] + bytes(40) + packed[240:]):
        (tmp_path / "a.log.gz").write_bytes(data)
        with pytest.raises((ValueError, OSError)):
            foes.kept("a", "1")


# ---- every child's exit status ----

CHILDREN = {   # what starts it: the word its command holds, and the call
    "a replay": ("--press-file", lambda: foes.play("ruin", 1)),
    "a card": ("--save-card", lambda: foes.make_card("14@0,1,2,3,4")),
    "a route": ("--press-file", lambda: foes.routes()),
    "a chain": ("--press-file", lambda: foes.chain("chain.txt")),
    "the sources' names": ("rev-parse", lambda: foes.digest([], {}, None)),
    "the symbols of an overlay": ("mipsel-linux-gnu-nm", lambda: foes.named_table("x Table_a[", [foes.re.compile(r"x (\w+)\[")], "st14 table")),
}


@pytest.mark.parametrize("what", CHILDREN)
def test_a_child_that_fails_is_told(what, monkeypatch, tmp_path):
    word, call = CHILDREN[what]
    met = []

    def run(cmd, check=False, stdout=None, **_):
        # its output is that of a run that went well: only the exit status tells
        met.append(any(word in str(part) for part in cmd))
        good = "pc_game: saved card result 0\n80100000 D Table_a\n" + "".join(f"STATE {t} 0\n" for t in range(9000))
        if hasattr(stdout, "write"):
            stdout.write(good)
        done = subprocess.CompletedProcess(cmd, 7 if met[-1] else 0, good, good)
        if check:
            done.check_returncode()
        return done
    monkeypatch.setattr(foes.subprocess, "run", run)
    monkeypatch.setattr(foes, "LOGS", tmp_path)
    monkeypatch.setattr(foes.base, "patch", lambda *_: None)
    monkeypatch.setattr(foes.base, "compile_game", lambda: None)
    monkeypatch.setattr(foes.base, "BUILD", tmp_path)
    monkeypatch.setenv("GAME_WORK", "1")
    monkeypatch.chdir(ROOT)
    with pytest.raises((ValueError, subprocess.CalledProcessError), match=r"exit (status )?7|not saved"):
        call()
    assert any(met)


@pytest.mark.parametrize("sights, says", [("0 0", "0 sights, 0 at a target: nothing was tried"), ("5 0", "5 sights, 0 at a target: nothing was tried")])
def test_a_route_without_a_sight_at_a_target_is_no_pass(sights, says, monkeypatch, tmp_path):
    def run(cmd, stdout, **_):
        passes = int(cmd[cmd.index("--frames") + 1])
        rows = [x for t in range(passes + 1) for x in (*([f"WHOLE 0 9 0 1 {sights}"] if t == passes else []), f"STATE {t} 0", f"END {t}")]
        stdout.write("\n".join(sealed(rows)) + "\n")
        return subprocess.CompletedProcess(cmd, 0)
    monkeypatch.setattr(foes.subprocess, "run", run)
    monkeypatch.setattr(foes, "LOGS", tmp_path)
    monkeypatch.setattr(foes, "ROUTES", {"death": 50})
    with pytest.raises(ValueError, match=says):
        foes.routes()
