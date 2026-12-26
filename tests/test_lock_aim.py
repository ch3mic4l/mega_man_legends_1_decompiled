"""The judge of tools/pc/lock_aim.py on logs made up here: what it must accept, and each fault it must refuse. Needs neither the game nor the disc."""
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import lock_aim as lock


def row(n, **change):
    p = dict.fromkeys(lock.FIELDS, 0) | dict(n=n, main=3, kind=1, on=1, yaw=700, cyaw=700) | change
    return "P " + " ".join(str(p[k]) for k in lock.FIELDS)


def log(change=None):
    """By hand: he looks to 30, a lock takes the shots to 40 and 90 while he moves his own by 5, then it ends in the stance and he walks."""
    passes = [["H -30", "S 30", row(0, cpitch=30)], ["H 0", "A 1 40", "S 40", row(1, cpitch=40, g108=40, target=9)],
              ["H -5", "A 1 90", "S 90", row(2, cpitch=90, g108=90, target=9)], ["H 0", "A 0 35", "S 35", row(3, cpitch=35, g108=35)],
              ["H 0", "S 35", row(4, cpitch=35)]]
    if change:
        change(passes)
    return "\n".join(x for p in passes for x in p) + "\n"


def judged(change=None):
    return lock.judge(lock.read(log(change)))


def test_a_right_run_is_accepted():
    out = judged()
    assert [(p["own"], p["locked"], p["shots"]) for p in out] == [(30, False, [30]), (30, True, [40]), (35, True, [90]), (35, False, [35]), (35, False, [35])]


@pytest.mark.parametrize("at, i, line, says", [
    (4, 1, "S 90", "a shot has 90, the definition says 35"),                    # the pitch stays where the lock put it
    (4, 1, "S 30", "a shot has 30, the definition says 35"),                    # the look during the lock is lost
    (2, 2, "S 35", "a shot has 35, the definition says 90"),                    # the lock does not reach the shots
    (3, 1, "A 0 90", "the stance has 90, the definition says 35"),              # the target is gone, the stance keeps its pitch
    (2, 3, row(2, cpitch=35, target=9), "the crosshair has 35, the definition says 90"),
    (4, 2, row(4, cpitch=35, cyaw=690), "the crosshair's heading has 690, the definition says 700")])
def test_a_wrong_pitch_is_refused(at, i, line, says):
    def change(passes):
        passes[at][i] = line
    with pytest.raises(ValueError, match=says):
        judged(change)


def pad_log(*passes):
    return "\n".join(x for n, p in enumerate(passes) for x in (*p[:-1], row(n, cpitch=p[-1]))) + "\n"


def test_a_gamepads_button_levels_his_aim():
    """Looks up to -30; the press levels it, the stick moves it on, a lock keeps it at 0 and sets out from there; let go, nothing is levelled."""
    good = [["G 0 0", "H 30", "S -30", -30], ["G 512 512", "H 0", "A 0 0", "S 0", 0], ["G 512 512", "H 7", "A 0 -7", -7], ["G 512 512", "H 9", "A 1 4", "S 4", 4],
            ["G 0 512", "H 9", "A 0 -9", -9], ["G 0 0", "H 1", "S -10", -10]]
    out = lock.judge(lock.read(pad_log(*good)))
    assert [p["own"] for p in out] == [-30, 0, -7, 0, -9, -10]
    for n, bad, says in [(1, ["G 512 512", "H 0", "A 0 -30", -30], "the stance has -30, the definition says 0"),
                         (1, ["G 0 512", "H 0", "A 0 0", 0], "the stance has 0, the definition says -30"),      # the keyboard's R2 levels nothing
                         (3, ["G 512 512", "H 9", "A 1 -11", "S -11", -11], "the lock's first step has -11"),
                         (4, ["G 0 512", "H 9", "A 0 -25", -25], "the stance has -25, the definition says -9")]:
        with pytest.raises(ValueError, match=says):
            lock.judge(lock.read(pad_log(*good[:n], bad, *good[n + 1:])))


def test_the_stances_button_levels_also_when_it_comes_second():
    """L2, the stick, then R2: level again. The other way round L2 levels nothing."""
    for first, both in ((256, 0), (512, -7)):
        rows = [[f"G {first} {first}", "H 7", -7], ["G 768 768", "H 0", both]]
        assert [p["own"] for p in lock.judge(lock.read(pad_log(*rows)))] == [-7, both]
        with pytest.raises(ValueError):
            lock.judge(lock.read(pad_log(rows[0], [*rows[1][:-1], -7 - both])))


def test_a_lock_ends_with_a_pass_that_does_not_read_the_pad():
    """A scene in the hold: the shot of the pass right after is still the lock's, the next is his own."""
    def scene(shot):
        def change(passes):
            passes[3:] = [["S 90", row(3)], [f"S {shot}", row(4)]]
        return change
    judged(scene(35))
    with pytest.raises(ValueError, match="the definition says 35"):
        judged(scene(90))


def test_the_pitch_has_the_games_limits_and_starts_at_nought_at_a_spawn_point():
    def change(passes):
        passes[:] = [["H -600", "S 512", row(0, cpitch=512)], ["H 10", "S 502", row(1, cpitch=502)], ["Z", "H 0", "S 0", row(2)]]
    assert [p["own"] for p in judged(change)] == [512, 502, 0]


@pytest.mark.parametrize("spoil, says", [
    (lambda t: t.replace("A 1 40", "A 1"), "unparsed"), (lambda t: t.replace("S 40", "Q 40"), "unparsed"), (lambda t: t[:-1], "ends inside a line"),
    (lambda t: "\n".join(x for x in t.split("\n") if not x.startswith("P 2 ")), "missing passes"), (lambda t: "S 1\n", "no pass"),
    (lambda t: t.replace("S 40", "S 4x"), "invalid literal")])
def test_a_damaged_log_is_refused(spoil, says):
    with pytest.raises(ValueError, match=says):
        lock.read(spoil(log()))


def passes(locks, own=35, **change):
    return [dict(n=n, own=own, locked=n in locks, read=True, on=1, shots=[own if n not in locks else 90], cpitch=own if n not in locks else 90) | change for n in range(300)]


def hold_log(steps):
    """Three holds of 41 passes to `steps`, a pass without the stance after each."""
    out, n = [], 0
    for to in steps:
        for g in [min(i * 4, to) for i in range(41)]:
            out += ["H 0", f"A 1 {g}", row(n)]
            n += 1
        out += ["H 0", row(n)]
        n += 1
    return lock.read("\n".join(out) + "\n")


def test_the_hold_is_the_originals():
    lock.same_hold("x", hold_log((40, 80, 120)), hold_log((40, 80, 120)), 3)
    for a, b, says in [((40, 80, 121), (40, 80, 120), "hold 2, pass 31: the game's pitch is 121, the original's 120"), ((40, 80), (40, 80, 120), "2 and 3 holds, 3 places"),
                       ((0, 0, 40), (0, 0, 40), "too few holds")]:
        with pytest.raises(ValueError, match=says):
            lock.same_hold("x", hold_log(a), hold_log(b), 3)


def test_a_shot_not_launched_yet_has_no_pitch_of_its_own():
    """The first row still holds the last shot's velocity; the way says where it goes: 100 forward, 100 down."""
    rows = ["T 2 129 0 0 0 0 0 -9000 -9000", row(0), "T 2 129 1 0 0 0 0 100 -100", row(1), "T 2 129 1 0 100 -100 0 100 -100", row(2), "T 3 129 1 0 0 0 0 5 0", row(3)]
    assert [f["pitch"] for f in lock.flights(lock.read("\n".join(rows) + "\n"))] == [512, None]


def test_twins():
    lock.twins("x", passes(range(50)), passes(()))
    for a, b, says in [(passes(range(50), own=90), passes(()), "own 90 with the button, 35 without"), (passes(range(50)), passes(range(1)), "without the button locked on"),
                       (passes(range(3)), passes(()), "prove nothing"), (passes(range(50)), passes(())[:-1], "300 against 299"),
                       (passes(range(50))[:-1] + [passes(())[-1] | {"cpitch": 90}], passes(()), r"pitches \[35, 90\]")]:
        with pytest.raises(ValueError, match=says):
            lock.twins("x", a, b)


def test_the_twin_script_differs_in_the_button_alone():
    a, b = (lock.dice(5, on).split() for on in (True, False))
    assert len(a) == len(b) and {(x, y) for x, y in zip(a, b) if x != y} == {("*key:Q:1", "*key:Q:0")}


def test_the_sideways_scripts_take_as_many_passes_and_move_the_look_in_the_lock_alone():
    stick, mouse, still = (lock.sideways(3, kind) for kind in ("stick", "mouse", "original"))

    def presses(script):
        """(pass, held) of every change of the lock-on and the fire button, and the passes in all: as pc_options_live.c's step() counts them."""
        n, right, out = 0, False, [(0, frozenset())]
        keys = frozenset()
        for w in script.split():
            if w[0] == "+" or w == "-":
                keys = frozenset(w[1:].split("+")) - {""}
            right = w == "*right:1" or right and w != "*right:0"
            held = keys | ({"2"} if right else set())
            if held != out[-1][1]:
                out.append((n, held))
            n += int(w[1:]) + 1 if w[0] == "." else 1
        return out, n
    assert presses(stick) == presses(mouse) == presses(still) and len(presses(still)[0]) > 100
    assert "*stick:32767" in stick and "*stick:-32767" in stick and "*look:" not in stick
    assert "*look:400" in mouse and "*look:-400" in mouse and not any(w.startswith("*stick:") and w != "*stick:0,0" for w in (mouse + still).split())
    assert "*look:" not in still and "*right" not in still


def test_a_flight_and_its_miss():
    """By hand: 100 units a pass level along -z, past a target 30 below the way."""
    text = "\n".join(f"T 2 129 1 0 0 {-100 * n} 0 0 -25600\n{row(n, target=5, ty=30, tz=-250)}" for n in range(5)) + "\n" + row(5) + "\n"
    shot, = lock.flights(lock.read(text))
    assert shot["pitch"] == 0 and shot["way"][-1] == (0, 0, -400) and lock.miss(shot, shot["foe"]) == 30


def play_log(change=None, passes=60):
    """A hold with a shot in flight, as a list of lines."""
    lines = []
    for n in range(passes):
        lines += ["H 0", "A 1 40", f"T 2 129 1 0 0 {-n} 0 0 -9", row(n, g108=40, target=9)]
    if change:
        change(lines)
    return lock.read("\n".join(lines) + "\n")


def test_the_play_is_the_originals():
    lock.same_play("x", play_log(lambda s: s.__setitem__(7, row(1, g108=40, target=9, held=0x300, on=0, cyaw=1, cpitch=5))), play_log())
    for at, line, says in [(7, row(1, g108=40, target=9, yaw=701), "pass 1: yaw 701, the original's 700"), (7, row(1, g108=41, target=9), "pass 1: g108 41"),
                           (7, row(1, g108=40, target=9, camaim=1), "pass 1: camaim 1"), (6, "T 2 129 1 0 5 -1 0 0 -9", "pass 1: shots"), (6, "H 0", "pass 1: shots")]:
        with pytest.raises(ValueError, match=says):
            lock.same_play("x", play_log(lambda s: s.__setitem__(at, line)), play_log())
    with pytest.raises(ValueError, match="60 against 59"):
        lock.same_play("x", play_log(), play_log(passes=59))
    with pytest.raises(ValueError, match="prove nothing"):
        lock.same_play("x", play_log(passes=39), play_log(passes=39))


def test_the_original_presses_the_same_but_for_the_lock_button():
    a, b = lock.held_play(3, "+2+1"), lock.held_play(3, "+2")
    assert a != b and a.replace("+2+1", "+2") == b


def test_a_case_must_show_what_it_is_named_for():
    p = dict(n=1, act=0, read=True, shots=[], main=3, stage=0, window=0, scene=0, choice=0, page=0, pad=0)
    menu, shot, skate = p | {"main": 4}, p | {"shots": [5]}, p | {"act": 3}
    lock.shown("keys", [p, menu, shot])
    lock.shown("skates", [skate, shot])
    lock.shown("dying", [p, p | {"main": 9}])
    for name, rows in [("keys", [p, shot]), ("keys", [shot, menu, p]), ("skates", [skate | {"read": False}, shot]), ("dying", [p]), ("shop", [p | {"window": 1}, menu])]:
        with pytest.raises(ValueError, match="never came"):
            lock.shown(name, rows)
    opened = [menu | {"page": n} for n in (0, 1, 2, 5)]
    lock.shown("pages", [*opened, shot])
    with pytest.raises(ValueError, match="only"):
        lock.shown("pages", [*opened[:3], shot])
    answers = [p | {"read": False, "choice": 0x97, "pad": 0x300}] * lock.HELD_LISTS
    lock.shown("shop", [p, *answers, menu])
    lock.shown("question", [p, *answers, shot])
    # the load screen's list before he is in play, one button of the two, a list of START's pages, one pass too few
    for rows in [[*answers, p], [p, *[a | {"pad": 0x200} for a in answers]], [p, *[a | {"pad": 0x100} for a in answers]], [p, *[a | {"main": 4} for a in answers]],
                 [p, *answers[1:]], [p | {"read": False}, *answers, p], [p | {"main": 6}, *answers]]:
        for name in ("shop", "question"):
            with pytest.raises(ValueError, match="in play with the button held in [09] passes only"):
                lock.shown(name, [*rows, menu, shot])
    with pytest.raises(ValueError, match="never open"):
        lock.shown("shop", [p, *answers, shot])


def test_the_lists_of_a_run():
    p = dict(n=0, main=6, read=False, choice=0, pad=0)
    rows = [p | {"n": n} | more for n, more in enumerate([{"choice": 0xD9, "pad": 0x300}, {"main": 3, "read": True}, {"main": 3, "choice": 0x97}, {"main": 3, "choice": 0x97, "pad": 0x300}, {},
                                                          {"main": 3, "choice": 0x97, "pad": 0x300}])]
    assert [(s["op"], s["play"], s["first"], s["last"], s["held"]) for s in lock.lists(rows)] == [(0xD9, False, 0, 0, 1), (0x97, True, 2, 3, 1), (0x97, True, 5, 5, 1)]


def test_a_text_and_a_scene_must_begin_in_a_lock():
    p = dict(act=0, read=True, shots=[], main=3, stage=0, window=0, scene=0, choice=0, page=0, pad=0, locked=False)
    lock_on, text, gone, shot = p | {"locked": True}, p | {"window": 1}, p | {"read": False}, p | {"shots": [5]}

    def run(*parts):
        return [row | {"n": n} for n, row in enumerate([*parts, shot])]
    good = [lock_on, text, p, lock_on, gone, p] * 4
    assert lock.out_of_lock(run(*good)) == ([1, 7, 13, 19], [4, 10, 16, 22])
    lock.shown("broken", run(*good))
    # one text or one scene of the four outside a lock; START instead of a scene; a text that was up before the lock
    for spoilt in ([p, text, p, lock_on, gone, p], [lock_on, text, p, p, gone, p], [lock_on, text, p, lock_on, gone | {"main": 4}, p], [lock_on | {"window": 1}, text, p, lock_on, gone, p]):
        with pytest.raises(ValueError, match="began in a lock"):
            lock.shown("broken", run(*good[6:], *spoilt))
