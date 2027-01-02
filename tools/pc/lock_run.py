"""Running while locked on (src/pc/features/lock_run.h), in the real game. Run in a disposable MJS --game-data checkout after building pc_game.

    lock_run.py --survey CASE...    plays the cases and prints every stretch of one action, target and buttons; judges nothing
    lock_run.py --steps SEED...     the same random walk twice, with the lock button and without it: on every pass he is at the same place, in the same
                                    action and the same picture of it. The second run is given the first one's headings (LIVE_TURN), for the lock turns him and
                                    the walk goes by his heading: what is compared is the movement. In the first ruin, and in the town of stage 10 (no weapon)
    lock_run.py --fight SEED...     random fights with the lock and movement, against the real enemies of two ruins: he is never left standing while a direction
                                    is held, never moves further in a pass than he can, and can walk on at the end
    lock_run.py --view              a target all round: the view stays at one distance, behind his heading, and never turns back and forth; he faces it, or turns as fast as the stance
    lock_run.py --through [NAME...] he runs locked on INTO each situation of SITUATIONS (a text, a scene, START, the save screen, a special weapon, the kick, a door, a boss, ...):
                                    it must come out of such a run, and after it he runs locked on again, lets go and walks, with no view of the stance left up
    lock_run.py --rate              how many of his shots hit, standing and moving enemies: standing and running with the lock, running without it
    lock_run.py --base REV          fixed seeds of play where nothing may have changed (Run and shoot off, scheme 1.0, the game's own Lock-On setting off, the
                                    lock without a step, steps without the lock): the program of REV's src/ and include/ beside this one, memory on every pass
    lock_run.py --pictures WORD...  the pictures in between at 60 FPS while he runs locked on in the first fight (frame_rate_play.py --pixels; WORDs are more of
                                    its arguments). Needs make pc-vk-game. The same presses are played with the probe first: he must move in the lock there
    lock_run.py --settings [NAME..] the plays of PLACES (the first enemy, several enemies, a town, mouse and keys) under each of SETTINGS: the player's own (High at 4x, smooth
                                    edges, steady models, 60 FPS) without and with the crosshair, and Original at 30 FPS. The game's memory is the same on every pass, so what
                                    the other checks say holds under each. Needs make pc-vk-game and a graphics card (gpu_run.py)
    lock_run.py --fault             breaks the checkout's lock_run.c once for each of FAULTS: passes when the named assertion of the named check refuses each, and the same
                                    play passes that check without the fault
"""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import random
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import compare_guard  # noqa: E402
import gpu_run  # noqa: E402
import lock_aim  # noqa: E402
import lock_shots  # noqa: E402

CAMERA = "f04 follow lock mode state ticks heading pitch distance hx hy hz x y z fx fz anim frame yaw".split()
SIZES = {**lock_shots.SIZES, "L": 2, "C": len(CAMERA)}
WRAPS = (*lock_shots.WRAPS, "pc_hook_lock_run_begin", "Camera_scene_step")
LOCK = "+2"
WAYS = {"forward": "+Up", "back": "+Down", "left": "+Left", "right": "+Right"}
STANCE, GROUND, PASSING = 0x0E, (1, 2, 6), (5, 7, 8, 9)
UP, RIGHT, DOWN, LEFT = 0x10, 0x20, 0x40, 0x80
FASTEST = 64            # units of a pass: his run is 32, a jump's start on the run more
ROOT_PASSES = 3         # the stance is left in the pass the direction comes; a pad press may take two passes to reach the game
TURN = 0x800
LOCK_TURN = 0x80        # the stance's turn towards a target in one pass (Actor_turn_heading)


def read(text):
    lock_aim.SIZES.update(SIZES)
    return lock_aim.read(text)


def passes(log, name):
    """The passes of play: the P row with the C and L rows of the same pass in it. Exactly one C row in each: the camera's step runs once a pass."""
    out, now = [], {}
    for kind, v in log:
        if kind in "CL":
            if kind in now:
                raise ValueError(f"{name}: two {kind} rows in one pass")
            now[kind] = v
        elif kind == "P":
            if v["main"] == 3 and v["kind"] == 1:
                if "C" not in now:
                    raise ValueError(f"{name}: pass {v['n']} has no C row")
                row = dict(zip(CAMERA, now["C"]))
                out.append({**v, "cam": row, "turn": now.get("L")})
            now = {}
    if not out:
        raise ValueError(f"{name}: no pass of play")
    return out


def turn(a, b):
    return (b - a + TURN) % (2 * TURN) - TURN


def asked(held):
    """A direction the game takes: left and right together are none."""
    side = held & (LEFT | RIGHT)
    return bool(held & (UP | DOWN)) or side in (LEFT, RIGHT)


def around(p, i, before=6, after=3):
    """The passes round a refused one, for the one who reads the refusal."""
    return "".join(f"\n    {x['n']} main {x['main']} act {x['act']:#x} held {x['held']:#06x} fire {x['fire']:#x} at {x['x']},{x['y']},{x['z']} yaw {x['yaw']} target {x['target']:#x} at {x['tx']},{x['ty']},{x['tz']} "
                   f"stage {x['stage']:#x} view {(x['cam']['state'], x['cam']['distance'], x['cam']['fx'] >> 16, x['cam']['fz'] >> 16) if x['cam'] else None}" for x in p[max(0, i - before):i + after + 1])


# --- the judges -------------------------------------------------------------------------------------------------------------------------------------------

def same_steps(name, locked, free):
    """Every pass of both runs: place, the unrounded place, action and, while he moves, the picture of the movement."""
    a, b = passes(locked, name), passes(free, f"{name} without")
    if [x["n"] for x in a] != [x["n"] for x in b]:
        raise ValueError(f"{name}: {len(a)} passes with the lock and {len(b)} without are not the same ones")
    followed = sum(kind == "A" and v[0] == 1 for kind, v in locked)
    moved = ways = walked = 0
    far = [0, 0]
    for i, (x, y) in enumerate(zip(a, b)):
        if y["held"] & lock_aim.R2:
            raise ValueError(f"{name}: the lock button is held at pass {y['n']} of the run without it")
        if x["held"] & ~lock_aim.R2 != y["held"]:
            raise ValueError(f"{name}: pass {x['n']}: the presses differ: {x['held']:#x} with the lock, {y['held']:#x} without it{around(a, i)}\n  without:{around(b, i)}")
        # left and right together with the walk key: the game begins a side step and ends it on the spot, over and over; with the lock he stands in the stance
        neither = x["held"] & (UP | DOWN | LEFT | RIGHT) == LEFT | RIGHT and {x["act"], y["act"]} <= {0, 6, STANCE}
        act, other = (0, 0) if neither else (0 if x["act"] == STANCE else x["act"], y["act"])
        one, two = ((act_, p["x"], p["y"], p["z"], p["cam"]["fx"], p["cam"]["fz"], *((p["cam"]["anim"], p["cam"]["frame"]) if act in GROUND + PASSING else ())) for act_, p in ((act, x), (other, y)))
        if one != two:
            raise ValueError(f"{name}: pass {x['n']}: with the lock {one}, without it {two} (action, place, unrounded place, picture){around(a, i)}\n  without:{around(b, i)}")
        if x["held"] & lock_aim.R2 and x["act"] in GROUND:
            moved += 1
            walked += x["act"] != 2
            for k, p in enumerate((a, b)):
                if i and p[i]["n"] == p[i - 1]["n"] + 1:
                    far[k] += math.dist(place_of(p[i]), place_of(p[i - 1]))
            ways |= 1 << (x["held"] >> 4 & 15)
    if moved < 200 or bin(ways).count("1") < 6 or walked < 20:
        raise ValueError(f"{name}: {moved} passes moving with the lock held, {bin(ways).count('1')} directions, {walked} walking: too few to say anything")
    return f"{name} PASS: {len(a)} passes the same, {moved} of them moving with the lock button held in {bin(ways).count('1')} directions ({far[0] / moved:.2f} units a pass, {far[1] / moved:.2f} without it), {walked} walking, {followed} with a target; actions with the button held {sorted({x['act'] for x in a if x['held'] & lock_aim.R2})}"


def not_stuck(name, log, free=60):
    """A fight: never in the stance for longer than a press takes while a direction is held and nothing else plants him; no step longer than he can; at the
    end, without the lock, he walks. After a quick turn the game itself lets him stand until the direction that turned him is pressed anew (Actor_action_snap_turn sets
    +0x0B, Actor_action_choose_idle then asks for a fresh press), with or without the lock: those passes are counted apart."""
    p, still, before, locked, moved, blocked, hurt, cuts = passes(log, name), 0, None, 0, 0, 0, 0, 0
    turned, waits = None, 0     # the one direction held since a quick turn
    slides(name, p)
    for i, x in enumerate(p):
        known = before is not None and x["n"] == p[i - 1]["n"] + 1      # the first pass of play, and the first after a scene or a load, have no step to measure
        cuts += before is not None and not known
        step = math.dist((x["cam"]["fx"], x["cam"]["fz"]), before) / 65536 if known else 0
        before = x["cam"]["fx"], x["cam"]["fz"]
        if step > FASTEST:
            raise ValueError(f"{name}: pass {x['n']}: a step of {step:.0f} units in action {x['act']:#x}{around(p, i)}")
        hurt += x["act"] in (0xB, 0xC)
        want = x["held"] & lock_aim.R2 and asked(x["held"]) and not x["window"]
        way = x["held"] & (UP | DOWN | LEFT | RIGHT)
        if x["act"] == 5:
            turned = way if way in (DOWN, LEFT, RIGHT) else None
        elif way != turned or x["act"] != 0:
            turned = None
        waits += turned is not None and x["act"] == 0
        still = still + 1 if want and x["act"] in (0, STANCE) and turned is None else 0
        if still > ROOT_PASSES:
            raise ValueError(f"{name}: pass {x['n']}: a direction held for {still} passes with the lock and he stands (action {x['act']:#x}){around(p, i)}")
        if want and x["act"] in GROUND:
            locked += 1
            moved += known and step >= 8
            blocked += known and step < 8
    end = p[-free:]
    way = sum(math.dist((a["cam"]["fx"], a["cam"]["fz"]), (b["cam"]["fx"], b["cam"]["fz"])) for a, b in zip(end, end[1:])) / 65536
    followed = sum(kind == "A" and v[0] == 1 for kind, v in log)
    if way < 300:
        raise ValueError(f"{name}: at the end he moves {way:.0f} units in {free} passes")
    if locked < 200 or followed < 100:
        raise ValueError(f"{name}: {locked} passes moving with the lock and {followed} with a target: too few to say anything")
    return f"{name} PASS: {len(p)} passes, {locked} moving with the lock ({moved} a step, {blocked} against something, {cuts} stretches without play between, {waits} standing after a quick turn), {followed} with a target, hit in {hurt}, {way:.0f} units walked at the end"


def bearing(x):
    """The heading at which he faces the target."""
    return round(math.atan2(x["x"] - x["tx"], x["z"] - x["tz"]) * 2 * TURN / math.tau) % (2 * TURN)


def steady(name, log, jumps=0):
    """A target that stands still: in the lock the view keeps one distance and its place on him, looks along his heading, and it and he never turn back and forth: he
    turns the other way only after the keys or the target are others than in the two passes before, or where his own way round the target bends (a wall). Moving, he faces the target, or turns to it as fast as the stance does.
    In a jump, which has a heading of its own, the view stays on him too."""
    p, seen, flips, most, last, before, faced, shown, jumped = passes(log, name), 0, 0, 0, 0, None, 0, None, 0
    for i, x in enumerate(p):
        c, locked = x["cam"], x["held"] & lock_aim.R2 and x["target"] and x["act"] in (*GROUND, 0, STANCE) and x["cam"]["state"] == 3
        # the pass in which a jump or a quick turn ends began in it, without the lock: a shot leaves level in it, and the crosshair says so
        ended = i and p[i - 1]["n"] + 1 == x["n"] and p[i - 1]["act"] in PASSING
        if locked and (x["cpitch"], x["cyaw"]) != (0 if ended else x["g108"], x["yaw"]):
            raise ValueError(f"{name}: pass {x['n']}: the crosshair is at {x['cpitch']}, {x['cyaw']} and the lock at {x['g108']}, {x['yaw']}{around(p, i)}")
        up = x["held"] & lock_aim.R2 and x["target"] and x["act"] in (*GROUND, *PASSING, 0, STANCE) and c["state"] == 3
        if up and shown:
            b = shown["cam"]
            if c["ticks"] < 0 and b["ticks"] < 0:       # the view has come up
                if c["distance"] != b["distance"]:
                    raise ValueError(f"{name}: pass {x['n']}: the view's distance goes from {b['distance']} to {c['distance']}")
                at, on = (c["hx"], c["hz"], c["heading"]), (x["x"], x["z"], (x["yaw"] + TURN) % (2 * TURN))
                if at != on:
                    raise ValueError(f"{name}: pass {x['n']}: the view is at {at} and he at {on}{around(p, i)}")
                jumped += x["act"] in (7, 8)
        shown = x if up else None
        if locked and before:
            by = turn(before["yaw"], x["yaw"])
            most = max(most, abs(by))
            if x["act"] in GROUND and before["act"] in GROUND:
                beside = turn(x["yaw"], bearing(x))
                if abs(beside) > 4 and by != math.copysign(LOCK_TURN, beside):
                    raise ValueError(f"{name}: pass {x['n']}: the target is {beside:+d} beside his heading and he turns {by:+d}{around(p, i)}")
                faced += abs(beside) <= 4
            if by * last < 0:
                flips += 1
                near = p[i - 2:i + 1]
                # on the target in all three, his way round it may bend (a wall, another step of the movement): then, and only then, the bearing turns back
                on = all(abs(turn(q["yaw"], bearing(q))) <= 4 for q in near)
                one, two = ((b["x"] - a["x"], b["z"] - a["z"]) for a, b in zip(near, near[1:]))
                bent = on and math.dist(one, two) > 8
                same = len({(q["held"] & (UP | DOWN | LEFT | RIGHT | lock_aim.R2), q["target"]) for q in near}) == 1 and all(
                    math.dist((a["tx"], a["tz"]), (b["tx"], b["tz"])) < 100 for a, b in zip(near, near[1:]))
                if min(abs(by), abs(last)) > 8 and same and not bent:
                    raise ValueError(f"{name}: pass {x['n']}: he turns {last:+d} and {by:+d} in two passes on end{around(p, i)}")
            last, seen = by, seen + 1
        else:
            last = 0
        before = x if locked else None
    if seen < 200 or faced < 100 or jumped < jumps:
        raise ValueError(f"{name}: {seen} passes in the lock, {faced} of them moving and facing the target, {jumped} in a jump: too few to say anything")
    return f"{name} PASS: {seen} passes in the lock, {faced} moving and facing the target, the most he turned in one {most}, turned the other way {flips} times, {jumped} in a jump"


def every(log):
    """All passes, menus too: the P row, whether the game read the pad for him, and the view where the camera's step ran."""
    out, cam, got = [], None, False
    for kind, v in log:
        if kind == "H":
            got = True
        elif kind == "C":
            cam = dict(zip(CAMERA, v))
        elif kind == "P":
            out.append({**v, "read": got, "cam": cam})
            cam, got = None, False
    return out


def in_lock_run(x):
    return bool(x["main"] == 3 and x["kind"] == 1 and x["read"] and x["cam"] and x["cam"]["state"] == 3 and x["held"] & lock_aim.R2 and asked(x["held"]) and x["act"] in GROUND)


def place_of(x):
    return x["cam"]["fx"] / 65536, x["cam"]["fz"] / 65536


def sliding(x):
    return bool(x["main"] == 3 and x["kind"] == 1 and x["cam"] and x["act"] == 2 and x["cam"]["anim"] == 0)


def slides(name, p, own=()):
    """In the run his legs run: its first phase asks for one of its own pictures (4 to 10), and then it is 1. Picture 0 is the one he stands in.
    OWN: the passes in which he does so in the same play without the lock button: after a text that ended a run the same way the game itself runs him in that picture."""
    for i, x in enumerate(p):
        if sliding(x) and x["n"] not in own:
            raise ValueError(f"{name}: pass {x['n']}: he runs in the picture of standing{around(p, i)}")


def through(name, log, own=()):
    """The situation begins out of a locked run (SITUATIONS: what shows it, how many passes before it the run may end), and is over without a trace of it. OWN: slides()."""
    _, event, near, times, goes_on = SITUATIONS[name]
    p = every(log)
    slides(name, p, own)
    runs = [i for i, x in enumerate(p) if in_lock_run(x)]
    begun = [i for i in range(1, len(p)) if event(p[i]) and not event(p[i - 1])]
    if near is None:        # the list of New Game's first text comes before he may move: the button and a direction are held while it is up instead
        out_of = [i for i in begun if sum(bool(event(x) and x["pad"] & lock_aim.R2 and asked(x["pad"])) for x in p[i:i + 20]) >= 10]
    else:
        out_of = [i for i in begun if any(i - near <= r < i for r in runs)]
    if len(out_of) < times:
        raise ValueError(f"{name}: it began {len(begun)} times, {len(out_of)} of them out of a run in the lock ({len(runs)} passes of it); {times} are asked for")
    left = most = 0
    for x in p:
        idle = x["main"] == 3 and x["kind"] == 1 and x["read"] and not x["window"] and x["cam"] and x["cam"]["state"] == 3 and x["act"] != STANCE and not x["held"] & lock_aim.R2
        left = left + 1 if idle else 0
        most = max(most, left)
        if left > ROOT_PASSES:
            raise ValueError(f"{name}: pass {x['n']}: the button is up and the lock's view stays (action {x['act']:#x})")
    told = f"{name} PASS: {len(out_of)} of {len(begun)} times out of a run in the lock, {len(runs)} passes of it"
    if not goes_on:
        return told
    last = max(i for i in range(len(p)) if event(p[i]))
    again = [r for r in runs if r > last]
    if len(again) < 10:
        raise ValueError(f"{name}: after it he runs locked on in {len(again)} passes only")
    after = [x for x in p[again[-1] + 1:] if x["main"] == 3 and x["read"] and x["cam"] and not x["held"] & lock_aim.R2]
    way = sum(math.dist(place_of(a), place_of(b)) for a, b in zip(after, after[1:]))
    if way < 300:
        raise ValueError(f"{name}: at the end he walks {way:.0f} units without the button")
    return told + f", {len(again)} after it, then {way:.0f} units walked without the button"


def pushes(log, bit=0x40):
    """How far a special weapon (BIT 0x40 of his action byte) or the kick of one without a buster (0x80) moves him by itself, pass by pass of its action: the longest step in each."""
    out, n, before = {}, 0, None
    for x in every(log):
        n = n + 1 if x["fire"] & bit and x["main"] == 3 and x["cam"] else 0
        if n and before:
            out[n] = max(out.get(n, 0), math.dist(place_of(x), place_of(before)))
        before = x if x["cam"] else before
    return out


def planted(name, log, standing, bit=0x40):
    """A special weapon, or the kick, stops him, whatever direction is held: from the fourth pass of its action on he stays where he is, or goes no further than the weapon
    itself pushes him in the same pass when it is fired out of the stance with no direction (STANDING, another play)."""
    own = pushes(standing, bit)
    if len(own) < 5:
        raise ValueError(f"{name}: {len(own)} passes of the weapon in the play that stands: nothing to compare with")
    p, n, stood, before = every(log), 0, 0, None
    for i, x in enumerate(p):
        n = n + 1 if x["fire"] & bit and x["main"] == 3 and x["cam"] else 0
        if n > 4 and asked(x["held"]) and x["act"] not in (0xB, 0xC):
            step = math.dist(place_of(x), place_of(before))
            if step > 1 + max(own.get(k, 0) for k in (n - 1, n, n + 1)):
                raise ValueError(f"{name}: pass {x['n']}: he moves {step:.0f} units in pass {n} of the weapon's action (action {x['act']:#x}){around(p, i, 12, 12)}")
            stood += 1
        before = x if x["cam"] else before
    if stood < 10:
        raise ValueError(f"{name}: {stood} passes of the weapon with a direction held: too few to say anything")
    return f"{stood} passes of the weapon stood, {max(v for k, v in own.items() if k > 3):.0f} units the most it pushes him"


def fate(f):
    """What became of a shot; of one that left in the lock also how it was aimed (lock_shots.verdict)."""
    if any(m[0] == "B" for m in f["met"]):
        return "hit"
    if f["lock"]:
        what, how = lock_shots.verdict(f)
        return f"{what.split()[0]} {how}"
    return "range" if f["full"] else "other" if f["met"] else "map"


def rate(name, log):
    """Hits of 100 shots, by what he did when the shot left, and what became of the others."""
    fired = [f for f in lock_shots.shots(log) if bool(f["run"] & lock_aim.R2) == ("free" not in name)]
    hit = sum(any(m[0] == "B" for m in f["met"]) for f in fired)
    moving = sum(f["moving"] for f in fired)
    if len(fired) < 30:
        raise ValueError(f"{name}: {len(fired)} shots: too few to say anything")
    return f"{name}: {hit} of {len(fired)} shots hit an enemy: {100 * hit / len(fired):.0f} of 100; he moved at {moving}; {dict(Counter(map(fate, fired)).most_common())}"


# --- the plays -------------------------------------------------------------------------------------------------------------------------------------------

def staged(lock):
    """Open ground, a target that stays where it is: each way with the button, stop, fire on the run, stop."""
    s = lock_aim.START
    for name, way in WAYS.items():
        s += f"={name} *foe:600,0,0 {lock or '.1'} .20 {way}{lock} .30 {way}{lock}+A .30 {lock or '-'} .20 - .10 *foe:none .10 "
    return s


def round_it(seed):
    """All round one target, near and far, with stops; no direction towards it for long."""
    rng, s = random.Random(3000 + seed), lock_aim.START
    for _ in range(12):
        s += "*foe:%d,%d,%d +2 .24 " % (rng.randrange(300, 1200), rng.randrange(-300, 300), rng.randrange(-200, 200))
        for _ in range(3):
            s += f"{rng.choice(('+Left', '+Right', '+Down+Left', '+Down+Right', '+Down'))}+2{rng.choice(('', '+A'))} .{rng.randrange(8, 30)} " + rng.choice(("", "+2 .8 "))
        way = rng.choice(("+Left", "+Right"))
        s += f"{way}+2 .6 {way}+2+Z .4 {way}+2 .24 +2 .6 - .8 "
    return s


def first(way):
    """The first enemy of a New Game, shot at while he goes this way."""
    return lock_shots.NEW + "?lock " + f"*life:0 {way}{LOCK} .20 {way}{LOCK}+A .60 {LOCK} .20 - .10 " * 3


DIRECTIONS = ("Up", "Up", "Down", "Left", "Right", "Left", "Right", "Up+Left", "Up+Right", "Down+Left", "Down+Right", "Left+Right", "Up+Down")


def walk(seed, lock, staging=True):
    """Random steps: every direction, the walk key (X here), the stick half way, jumps, quick turns, shots, and the button down and up in between. One word takes one pass in both runs."""
    rng, s = random.Random(seed), "*now "
    for _ in range(60):
        if staging:
            s += rng.choice(("*foe:none ", *["*foe:%d,%d,%d " % (rng.randrange(-900, 1200), rng.randrange(-900, 900), rng.randrange(-300, 300))] * 5))
        held = rng.random() < .75       # drawn in both runs
        for _ in range(rng.randrange(1, 4)):        # the last of them decides how he is left
            ways, jump, fire, stick, slow = rng.choice(DIRECTIONS).split("+") if rng.random() < .85 else [], rng.random() < .1, rng.random() < .4, rng.random() < .15, rng.random() < .25
            # the stance knows no jump, as at any time, so he jumps only while he moves; and press() of the probe takes four keys
            jump &= not stick and bool(ways) and ways != ["Left", "Right"]
            slow &= not jump
            keys = [*ways, *(["2"] if held and lock else ()), *(["Z"] if jump else ()), *(["X"] if slow else ()), *(["A"] if fire and len(ways) + jump + slow < 3 else ())]
            s += f"*left:{rng.randrange(-32767, 32768) if stick else 0},{rng.randrange(-32767, 32768) if stick else 0} "
            s += ("+" + "+".join(keys) if keys else "-") + f" .{rng.randrange(1, 40)} "
            if ways == ["Left", "Right"] and slow:      # without the lock he side steps on the spot, and the game takes a pass to end that step
                s += "*left:0,0 - .2 "
        # the button let go in the stance: the game takes a pass to leave it, with or without this feature, so no direction comes in that same pass
        s += "*left:0,0 " + rng.choice(("- .2 " if not ways or ways == ["Left", "Right"] else "", "- .8 ", "- .14 "))
    return s + "*left:0,0 - .30"


def fight(seed):
    """Random steps in a fight, mostly with the button held; at the end he walks off without it."""
    rng, s = random.Random(5000 + seed), "*tough "
    for _ in range(50):
        s += "*life:0 "
        if rng.random() < .25:
            s += f"+{rng.choice(('Up', 'Up', 'Up+Left', 'Up+Right', 'Left', 'Right'))} .{rng.randrange(6, 40)} "
        for _ in range(rng.randrange(1, 5)):
            s += f"+{rng.choice(DIRECTIONS)}+2{rng.choice(('', '+A', '+A', '+A', '+Z', '+X'))} .{rng.randrange(3, 30)} "
        s += rng.choice(("", "+2 .12 ", "+2+A .20 ", "- .8 "))
    return s + "- .30 *life:0 +Up .14 +Left .14 +Down .14 +Right .14"


CARD = "*pad title~Return .30 +Down .4 - .20 free~Z .10 play~Right,Z .10 "
RATES = {"stand": ("", ""), "sides": ("+Left", "+Right"), "along": ("+Up", "+Down"), "round-left": ("+Left", "+Left"), "round-right": ("+Right", "+Right")}


def rates():
    """The first enemy of a New Game, not hurt by the shots. Two directions in turn keep him where he met it; each run again without the lock, from the heading it gave."""
    out = {}
    for still in ("*still ", ""):
        for name, (one, two) in RATES.items():
            for lock, how in ((LOCK, ""), ("", "-free"), (LOCK, "-stop")) if one else ((LOCK, ""),):
                s = lock_shots.NEW + "?lock *tough " + still
                for _ in range(20):
                    if how == "-stop":      # the same way round, and every shot from a stop on it
                        s += "*life:0 +2 .24 " + "".join(f"{way}{LOCK} .{n} +2 .8 +2+A .8 +2 .2 " for way, n in ((one, 12), (two, 24), (one, 12))) + "- .4 "
                    else:
                        s += f"*life:0 +2 .24 {one}{lock}+A .12 {two}{lock}+A .24 {one}{lock}+A .12 - .4 "
                out[f"{'standing' if still else 'moving'}-{name}{how}"] = (s, lock_shots.PLAYER)
    return out


OUT = "*foe:600,0,0 *right:1 +D .30 +W .20 *right:0 - .6 +A .16 +S .16 - .10"      # after the situation: a run in the lock, then steps without it


def mouse_run(what, before=".1400 *calm .4 "):
    """Mouse and keys: he circles a target to the right, WHAT happens with both still held, and it is over."""
    return before + f"*foe:600,0,0 *right:1 +D .20 {what} " + OUT


def kick(way="+Right"):
    """He has no buster, as in a town: its button is the kick, twice out of the run and once out of its first steps, where the run itself lets no weapon begin."""
    return (lock_aim.START + "*unarmed *foe:600,0,0 .30 " + f"{way}+2 .20 {way}+2+A .30 {way}+2 .40 " * 2 + f"- .30 *foe:600,0,0 {way}+2 .3 {way}+2+A .30 {way}+2 .30 "
            + "- .30 *foe:600,0,0 +Left+2 .30 - .6 +Up .16 +Down .16 - .10")


def special(slot, way="+Right"):
    """The special weapon in the run, twice, then the buster's. Triangle and the stick's directions on a gamepad."""
    return (lock_aim.START + f"*foe:none *weapon:{slot} .90 *foe:600,0,0 " + f"{way}+2 .20 {way}+2+S .50 {way}+2 .40 " * 2 + "- .30 *foe:600,0,0 +Left+2 .30 - .6 +Up .16 +Down .16 - .10")


def _situations():
    """name -> (script, arguments, scheme), what shows the situation, so many passes before it the run may have ended, how often, whether play goes on."""
    route, keen, death = lock_aim.join.route, lock_aim.KEEN, lock_aim.DEATH
    text, taken, menu, save = (lambda x: x["window"] and x["main"] == 3), (lambda x: x["main"] == 3 and not x["read"] and not x["window"]), (lambda x: x["main"] == 4), (lambda x: x["main"] == 6)
    over = (lambda x: x["main"] == 9)
    out = {
        "text": ((mouse_run("*talk:0,2 ?text .20 - play~Space .10 *right:0 .6 *foe:600,0,0 *right:1 +D .20 *talk:2,3 ?text .20 - play~Space .10"), death + keen, "2.0"), text, 3, 2, True),
        "scene": ((mouse_run("*hands:64 .30 *hands:0 .30 *hands:64 .20 *right:0 .10 *hands:0 .10"), death + keen, "2.0"), taken, 3, 2, True),
        "doorwalk": ((mouse_run("*hands:32 .30 *hands:0 .30 *hands:32 .20 *right:0 .10 *hands:0 .10"), death + keen, "2.0"), taken, 3, 2, True),
        "start": ((mouse_run("menu~Return .30 play~Return .20 menu~Return .25 *right:0 .10 play~Return .20"), death + keen, "2.0"), menu, 3, 2, True),
        "save": ((mouse_run("menu~Return .25 - *right:0 .4 W W W .12 Space ?main6 .60 E .60 play~E .10"), death + keen + ["--option", "game.save_anywhere=on"], "2.0"), save, 400, 1, True),
        "focus": ((mouse_run("*focus:0 .20 *right:0 .4 *focus:1 .10"), death + keen, "2.0"), lambda x: not x["held"] & lock_aim.R2, 3, 2, False),
        "question": ((".1300 *right:1 ?choice +D .20 - *right:0 .6 ?play .10 *calm " + OUT, (route("death", 1395, (1339, 60)) if death else []) + keen, "2.0"), lambda x: x["choice"] and x["main"] == 3, None, 1, True),
        "gameover": ((mouse_run("*gameover ?main9 .60 *right:0 .30").partition("?main9")[0] + "?main9 .60 - *right:0 .30", death + keen, "2.0"), over, 3, 1, False),
        # hit once on the route, then his life is 1 and he runs about locked on until the next hit
        "dying": ((".1347 ?act12 *life:1 ?play *right:1 " + "+W .20 +D .20 +A .20 " * 4 + "+W ?main9 .60 - *right:0 .30", route("death") + keen, "2.0"), over, 400, 1, False),
        # the recording has led him to the door; he runs at it locked on, and its button comes at pass 3991, in the run. Without an enemy: to one he would turn.
        # The game walks him through the door and reads no pad for 80 passes, then it loads
        "door": ((".3966 *scheme:1 *calm .8 *right:1 +W ?main2 - ?play .30 *right:0 .4 " + OUT, route("area2", 4000, (3966, 24)) + keen, "1.0"), lambda x: x["main"] == 2, 90, 1, True),
        "boss": ((".11000 *scheme:1 " + "*life:0 *right:1 +D .20 *down .30 +A .30 +S .16 *up +W .10 *right:0 - .6 " * 6 + "*life:0 *right:1 +D .20 *right:0 +S .20 +A .20 - .10", route("kattelox", 11000) + keen, "1.0"),
                 lambda x: in_lock_run(x) and x["target"], 400, 4, False),     # five runs at it, each but the first out of another
        "skates": ((lock_aim.START + "*foe:600,0,0 +Up+2 .20 *skates - .6 +X .60 +X+Up .30 +X+Up+2 .20 +2 .20 - .60 *foe:600,0,0 +Left+2 .30 - .6 +Up .16 +Down .16 - .10", death + keen, "2.0"),
                   lambda x: x["act"] == lock_aim.SKATE and x["main"] == 3, 30, 1, True)}
    out["kick"] = ((kick(), death + keen, "2.0"), lambda x: x["fire"] & 0x80 and x["main"] == 3, 6, 3, True)
    for n in range(2, 14):
        out[f"weapon{n}"] = ((special(n), death + keen, "2.0"), lambda x: x["fire"] & 0x40 and x["main"] == 3, 6, 1, True)
    return out


SITUATIONS = _situations()


def unchanged(seed):
    """Play in which nothing may differ from the older program: name -> (script, arguments, scheme)."""
    rng = random.Random(7000 + seed)
    stance = lock_aim.START
    for _ in range(40):
        stance += "*foe:%d,%d,%d " % (rng.randrange(-900, 1500), rng.randrange(-900, 900), rng.randrange(-400, 400))
        stance += f"- .24 +2 .{rng.randrange(4, 40)} +2+{rng.choice(('A', 'A', 'S', 'Z', 'X', 'A+Z'))} .{rng.randrange(2, 30)} +2 .{rng.randrange(2, 20)} - .24 +{rng.choice(DIRECTIONS)} .{rng.randrange(4, 20)} "
    # the area's own enemies and the game's own choice of them, or a target staged by hand and no enemy: among them it may find no free record
    real, calm = "*pad .1400 *life:0 " + walk(seed, True, staging=False), "*pad .1400 *calm *life:0 " + walk(seed, True)
    return {"run-and-shoot-off": (calm, lock_aim.DEATH, "2.0"), "run-and-shoot-off-real": (real, lock_aim.DEATH, "2.0"),
            "scheme-1.0": (real, lock_aim.DEATH + lock_aim.KEEN, "1.0"), "scheme-1.0-off": (calm, lock_aim.DEATH, "1.0"),
            "lock-on-setting-off": (calm.replace("*life:0 ", "*life:0 *lockon:0 ", 1), lock_aim.DEATH + lock_aim.KEEN, "2.0"),
            "stance": (stance + "- .30", lock_aim.DEATH + lock_aim.KEEN, "2.0"),
            "no-lock": ("*pad .1400 *calm *life:0 " + walk(seed, False), lock_aim.DEATH + lock_aim.KEEN, "2.0")}


CASES = {"staged": (staged(LOCK), lock_aim.DEATH + lock_aim.KEEN, "2.0"), "staged_free": (staged(""), lock_aim.DEATH + lock_aim.KEEN, "2.0"),
         **{f"first_{name}": (first(way), lock_shots.PLAYER) for name, way in {"stand": "", **WAYS}.items()}}


# --- the runs ------------------------------------------------------------------------------------------------------------------------------------------

def play(game, here, name, case, **more):
    return (lock_aim.play if len(case) == 3 else lock_shots.play)(game, here, name, case, **more)


def program(folder):
    """lock_shots.py's program with the probe of the movement behind its own two."""
    folder.mkdir(parents=True, exist_ok=True)
    probe = folder / "probe.c"
    probe.write_text("".join((ROOT / f"tests/{n}.c").read_text() for n in ("pc_lock_live", "pc_hits_live", "pc_lock_run_live")))
    return lock_shots.join.build(folder, probe, WRAPS)


def steps(game, here, name, script, args):
    """The run with the lock, then the one without it that is given its headings."""
    locked = play(game, here, name, (script(True), *args))
    turns = here / f"{name}.turns"
    turns.write_text("".join("%d %d\n" % tuple(v) for kind, v in locked if kind == "L"))
    free = play(game, here, f"{name}-free", (script(False), *args), LIVE_TURN=str(turns))
    return same_steps(name, locked, free)


def place(name):
    """The arguments that start a play at a spawn point of the disc, from a card saved there."""
    return lock_shots.areas({name})[f"{name}-pad".replace("/", "+")][1]


PICTURES = (1540, 1735)     # the passes whose pictures in between are compared


def press_lines():
    """The death route up to the first fight, then the lock with left and right in turn, and shots now and then: with more of them the enemy is soon dead, and with
    longer ways, or others, it is out of the lock's reach (MJS 270101-173608-65bed8: he runs locked on from pass 1538 to 1737)."""
    lines = Path(lock_aim.DEATH[1]).read_text().splitlines()
    at = 1480
    for keys, count in [("L2+R2", 10), *[(f"L2+R2+{('LEFT', 'RIGHT')[i % 2]}{'+SQUARE' if i >= 13 and i % 4 == 0 else ''}", 12) for i in range(36)]]:
        lines.append(f"pass:{at} {keys},{count}")
        at += count
    return "\n".join(lines) + "\n"


def pictures(here, more):
    press, moments = here / "lock_run.press", here / "moments.yaml"
    here.mkdir(parents=True, exist_ok=True)
    press.write_text(press_lines())
    moments.write_text('moments:\n  - {name: locked-run, spec: "pass:1760", what: "the first fight, running locked on"}\n')
    script = str(press.relative_to(ROOT))       # frame_rate_play.py takes no other
    log = play(program(here), here, "pictures", (".1750", ["--press-file", script, *lock_aim.KEEN], "2.0"))
    first, last = PICTURES
    there = [x for x in passes(log, "pictures") if first <= x["n"] <= last]
    locked = sum(bool(x["held"] & lock_aim.R2 and x["target"] and x["act"] in GROUND) for x in there)
    print(f"pictures: in passes {first} to {last} he moves with the lock in {locked} of {len(there)}", flush=True)
    if locked < 150:
        raise ValueError(f"pictures: too few to say anything: {Counter((hex(x['held']), x['act'], bool(x['target'])) for x in there).most_common(12)}")
    return subprocess.run([sys.executable, str(ROOT / "tools/pc/frame_rate_play.py"), "--moments", str(moments), "--press-file", script, "--pixels", f"{first}:{last}", "--expect", "blend",
                           "--option", "controls.scheme=2.0", "--option", "game.run_and_shoot=on", *more], cwd=ROOT).returncode


HIGH = {"graphics.renderer": "high", "graphics.resolution": "4x", "graphics.smooth_edges": "on", "graphics.steady_models": "on", "graphics.frame_rate": "60"}
SETTINGS = {"player": {**HIGH, "controls.crosshair": "off"}, "crosshair": {**HIGH, "controls.crosshair": "on"},
            "original": {"graphics.renderer": "original", "graphics.frame_rate": "30", "controls.crosshair": "off"}}


def places():
    """name -> script, arguments. Each press is read in the pass it is made in (*now): how long a picture takes must not move it."""
    return {"first": ("*now " + lock_shots.NEW + "?lock " + fight(2), []), "several": ("*now " + CARD + fight(1), place("14/6")),
            "town": (CARD + walk(1, True, staging=False), place("10/0")), "mouse": ("*now " + mouse_run("*right:0 .4 *right:1 +S .20 +A .20 *down .20 *up .4 +W .10", ".1400 *calm .4 "), lock_aim.DEATH)}


def same_play(name, sides):
    """SIDES: setting -> (log, what the game printed). Memory on every pass, the place and heading of every pass of play; the renderer asked for has drawn to the end."""
    if set(sides) != set(SETTINGS):
        raise ValueError(f"{name}: played under {sorted(sides)}")
    found, runs = {}, 0
    for setting, (log, out) in sides.items():
        high = SETTINGS[setting]["graphics.renderer"] == "high"
        if high != ("pc_game: renderer=vulkan" in out) or re.search(r"Vulkan (cannot start|stopped)|cannot start; the game goes on", out):
            raise ValueError(f"{name} {setting}: it was not drawn by the {'High' if high else 'Original'} renderer")
        rows = [(n, ram) for n, ram, _ in memory(out)]
        runs = sum(map(in_lock_run, every(log)))
        if len(rows) < 1000 or runs < 50:
            raise ValueError(f"{name} {setting}: {len(rows)} passes, {runs} of them running locked on: too few to say anything")
        found[setting] = rows
    one, *others = found
    for other in others:
        first = differs(found[one], found[other])
        if first is not None:
            raise ValueError(f"{name}: the game's memory under {one} and {other} differs from pass {first}")
    return f"{name} PASS: {len(found[one])} passes with the same memory under {', '.join(found)}, {runs} of them running locked on"


def settings(game, here, name, case):
    script, args = case
    sides = {}      # several windows on one hidden screen: only one of them has the focus, so none may wait for it
    for setting, options in SETTINGS.items():
        words = [w for key, value in {"controls.scheme": "2.0", "game.run_and_shoot": "on", "game.pause_background": "off", **options}.items() for w in ("--option", f"{key}={value}")]
        log = play(game, here / setting, name, (script, [*args, *words]), LIVE_TWIN="1", **gpu_run.program_screen())     # "offscreen" on a card never ends
        out = (here / setting / f"{name}.out").read_text()
        wrong = gpu_run.check_run(out, ["--window", *words], f"{name} {setting}")        # the play has a window, as the player's has
        if wrong:
            raise ValueError(f"{name} {setting}: {wrong}")
        sides[setting] = (log, out)
    return same_play(name, sides)


TWIN = re.compile(r"^twin (\d+) ([0-9a-f]{16}) ([0-9a-f]{16}) ", re.M)


def memory(text):
    """The checksums of the game's memory and picture, pass by pass."""
    rows = [(int(n), ram, vram) for n, ram, vram in TWIN.findall(text)]
    if [n for n, *_ in rows] != list(range(rows[0][0], rows[0][0] + len(rows)) if rows else []):
        raise ValueError("a pass is missing or there twice")
    return rows


def differs(one, two):
    """The first pass in which two runs of one script are not the same."""
    first = next((a[0] for a, b in zip(one, two) if a != b), None)
    if first is None and len(one) != len(two):
        return max(one, two, key=len)[min(len(one), len(two))][0]       # the pass one of them lacks
    return first


def base(rev, seeds, here, pool):
    """REV's program and this one play the same scripts; both with the same probe."""
    try:
        subprocess.run(["git", "checkout", "-q", rev, "--", "src", "include"], cwd=ROOT, check=True)
        new = subprocess.run(["git", "diff", "--name-only", "--diff-filter=A", rev, "HEAD", "--", "src", "include"], cwd=ROOT, check=True, capture_output=True, text=True).stdout.split()
        for path in new:
            (ROOT / path).unlink()
        subprocess.run(["git", "diff", "--quiet", rev, "--", "src", "include"], cwd=ROOT, check=True)      # REV's own files and no others
        configure()
        lock_shots.join.make("base")
        old = lock_shots.program(here / "base")
    finally:
        subprocess.run(["git", "checkout", "-q", "HEAD", "--", "src", "include"], cwd=ROOT, check=True)
    configure()
    lock_shots.join.make("none")
    now = lock_shots.program(here / "now")
    cases = {f"{name}-{seed}": case for seed in seeds for name, case in unchanged(seed).items()}
    guard, sides = compare_guard.Guard("lock_run --base", "passes"), {}
    for name, case in cases.items():
        for side, game in (("base", old), ("now", now)):
            out = here / side / f"{name}.out"
            began = compare_guard.Started(out)
            sides[name, side] = (game, out, began, pool.submit(play, game, here / side, name, case, LIVE_TWIN="1"))
    bad = 0
    for name in cases:
        pair = []
        for side in ("base", "now"):
            game, out, began, run = sides[name, side]
            log = run.result()
            rows = memory(out.read_text())
            pair.append(compare_guard.Side(f"{name} {side}", rows, program=game, how=(side,), log=out.read_text(), output=out, began=began, end=(rows[-1][0] if rows else None, passes_end(log))))
        first = differs(*(s.data for s in pair))
        if first is not None:
            print(f"{name} FAIL: memory or picture differ from pass {first}")
            bad = 1
        guard.pair(name, *pair, same_output="nothing may have changed here" if first is None else "")
        print(f"{name}: {guard.count[name]} passes, {'the same' if first is None else 'NOT the same'}")
    print(guard.done(list(cases)) + (": all the same" if not bad else ": NOT all the same"))
    return bad


def passes_end(log):
    """The number the last LIVE_TWIN line must have. The probe ends at the top of a pass: there it writes the P row of the pass that is over, with the number of
    passes completed before this top, and then, one pass counted more, the twin line with that number and one."""
    return max(v["n"] for kind, v in log if kind == "P") + 2


def configure():
    subprocess.run([sys.executable, str(ROOT / "tools/pc/configure_pc.py")], cwd=ROOT, check=True, capture_output=True)


def survey(name, log):
    last, n = None, 0
    before = None
    for kind, v in log:
        if kind != "P" or v["main"] != 3 or v["kind"] != 1:
            continue
        step = math.dist((v["x"], v["z"]), before) if before else 0
        before = v["x"], v["z"]
        key = v["act"], v["target"], v["held"]
        if key != last or n % 10 == 0:
            bearing = round(math.atan2(v["x"] - v["tx"], v["z"] - v["tz"]) * 4096 / math.tau) % 4096 if v["target"] else -1
            print(f"{name} {v['n']} act {v['act']:#x} held {v['held']:#06x} fire {v['fire']:#x} at {v['x']},{v['y']},{v['z']} step {step:.1f} yaw {v['yaw']} "
                  f"bearing {bearing} off {v['off']:#x} +108 {v['g108']} cam {v['campitch']}/{v['camaim']} target {v['target']:08x}")
        last, n = key, n + 1


def work(mode, names, here, pool, game=None):
    """name -> a run that returns the line to print; a judge that refuses raises ValueError."""
    game = game or program(here)
    if mode == "--steps":
        ruin, town = (lock_aim.DEATH + lock_aim.KEEN, "2.0"), (place("10/0"),)
        plays = {f"ruin{n}": ((lambda lock, n=int(n): lock_aim.START + walk(n, lock)), ruin) for n in names}
        plays |= {f"town{n}": ((lambda lock, n=int(n): CARD + walk(n, lock, staging=False)), town) for n in names[:3]}
        return {n: pool.submit(steps, game, here, n, *case) for n, case in plays.items()}
    if mode == "--fight":
        starts = [(lock_shots.NEW + "?lock ", lock_shots.PLAYER), (CARD, place("14/6"))]
        plays = {f"fight{n}": (starts[int(n) % 2][0] + fight(int(n)), starts[int(n) % 2][1]) for n in names}
        return {n: pool.submit(lambda n=n, case=case: not_stuck(n, play(game, here, n, case))) for n, case in plays.items()}
    if mode == "--view":
        plays = {f"view{n}": (round_it(int(n)), lock_aim.DEATH + lock_aim.KEEN, "2.0") for n in names or (1, 2, 3)}
        return {n: pool.submit(lambda n=n, case=case: steady(n, play(game, here, n, case), 20)) for n, case in plays.items()}
    if mode == "--through":
        def one(n):
            log = play(game, here, n, SITUATIONS[n][0])
            if n == "kick":
                return through(n, log) + ", " + planted(n, log, play(game, here, "kick-stands", (kick(""), *SITUATIONS[n][0][1:])), 0x80)
            if n == "text":
                script, *how = SITUATIONS[n][0]
                free = every(play(game, here, "text-free", (script.replace("*right:1", "*right:0"), *how)))
                if any(x["held"] & lock_aim.R2 for x in free if x["main"] == 3):
                    raise ValueError("text-free: the lock button is held in the play without it")
                own = {x["n"] for x in free if sliding(x)}
                return through(n, log, own) + f", {len(own)} passes of a run in the picture of standing without the lock too"
            if not n.startswith("weapon"):
                return through(n, log)
            return through(n, log) + ", " + planted(n, log, play(game, here, f"{n}-stands", (special(int(n[6:]), ""), *SITUATIONS[n][0][1:])))
        return {n: pool.submit(one, n) for n in names or SITUATIONS}
    if mode == "--settings":
        found = places()        # once: each call saves the cards it names anew
        return {n: pool.submit(settings, game, here, n, found[n]) for n in names or found}
    if mode == "--rate":
        return {n: pool.submit(lambda n=n, case=case: rate(n, play(game, here, n, case))) for n, case in rates().items() if not names or n in names}
    cases = {**{n: case for n, (case, *_) in SITUATIONS.items()}, **rates(), **CASES}
    return {n: pool.submit(play, game, here, n, cases[n]) for n in names or CASES}


RUN = "src/pc/features/lock_run.c"
# what is broken -> (file, the text, what stands there instead), the check and its play, and the words of the assertion that must refuse it
FAULTS = {
    "the movement sees the aim button": ((RUN, "    REC16(rec, HELD) &= (u16)~p->btn_aim;\n", ""), "--fight", "1", "passes with the lock and he stands"),
    "the lock does not turn him": ((RUN, "    Actor_action_aim_target(rec);\n", "    { s16 was = p->rot.y; Actor_action_aim_target(rec); p->rot.y = was; }\n"), "--view", "1", "beside his heading and he turns"),
    "the view stays behind": ((RUN, "        Camera_set_aim_pitch((s16)REC16(Player_work, AIM_PITCH), 0x15E);\n", ""), "--view", "1", "the view is at"),
    "the view stays up": ((RUN, "    if (Camera_work.state == AIM_VIEW) Camera_reset_aim_view();\n", ""), "--through", "start", "the button is up and the lock's view stays"),
    "the lock pushes him": ((RUN, "    s8 flags = p->f174;\n", "    s8 flags = p->f174;\n    p->fix.x += 0x100;\n"), "--steps", "1", "(action, place, unrounded place, picture)"),
    "a weapon does not stop him": ((RUN, " || (view && ground(p->f09) && plants_him(rec))", ""), "--through", "weapon2", "of the weapon's action"),
    "a weapon leaves the old way in the record": ((RUN, "REC16(rec, MOVE_WAY) = REC16(rec, MOVE_ANGLE) = ", ""), "--through", "weapon2", "he runs in the picture of standing"),
    "no weapon after the first steps": ((RUN, "                Actor_action_set_flag0(rec);\n", ""), "--through", "kick", "3 are asked for"),
    "on without Run and shoot": ((RUN, "if (!option_on || ", "if ("), "--base", "run-and-shoot-off", "memory or picture differ from pass"),
    "the game's Lock-On setting is not asked": ((RUN, " || Game_manual_aim_forced[0] != 0", ""), "--base", "lock-on-setting-off", "memory or picture differ from pass"),
    "the stance is left without a direction": ((RUN, "        if (!go) return;\n", ""), "--base", "stance", "memory or picture differ from pass")}


def same_memory(old, new, here, name):
    """One script of --base in two programs."""
    rows = []
    for side, game in (("clean", old), ("broken", new)):
        play(game, here / side, name, unchanged(1)[name], LIVE_TWIN="1")
        rows.append(memory((here / side / f"{name}.out").read_text()))
    if min(map(len, rows)) < 1000:
        raise ValueError(f"{name}: {[len(r) for r in rows]} passes: too few to say anything")
    first = differs(*rows)
    if first is not None:
        raise ValueError(f"{name}: memory or picture differ from pass {first}")
    return f"{name} PASS: {len(rows[0])} passes the same"


def faults(here, pool):
    """Each check first on the program as it is, where it must pass, then on one with a fault, which its named assertion must refuse."""
    clean, runs, bad = program(here / "none"), {}, 0

    def check(game, folder, mode, name):
        if mode == "--base":
            return pool.submit(same_memory, clean, game, folder, name)
        return next(iter(work(mode, [name], folder, pool, game).values()))      # with --steps the first is the ruin's
    # two faults may share a play: it runs once, for two runs at once would write one log
    good = {(mode, name): check(clean, here / "none" / f"{mode}-{name}", mode, name) for mode, name in dict.fromkeys((mode, name) for _, mode, name, _ in FAULTS.values())}
    for k, (what, ((file, old, new), mode, name, _)) in enumerate(FAULTS.items()):
        source = (ROOT / file).read_text()
        if source.count(old) != 1:
            raise SystemExit(f"fault {what}: {source.count(old)} sites in {file}")
        try:
            (ROOT / file).write_text(source.replace(old, new))
            lock_shots.join.make(what)
            game = program(here / f"fault{k}")
        finally:
            (ROOT / file).write_text(source)
        runs[what] = check(game, here / f"fault{k}", mode, name)
    for (mode, name), run in good.items():
        try:
            print(f"no fault: {mode} {run.result()}", flush=True)
        except (ValueError, subprocess.SubprocessError) as exc:
            bad = 1
            print(f"no fault: {mode} {name} FAIL: {exc}", flush=True)
    for what, run in runs.items():
        _, mode, name, says = FAULTS[what]
        try:
            said = f"green: {run.result()}"
        except (ValueError, subprocess.SubprocessError) as exc:
            said = str(exc).partition("\n")[0]
        caught = says in said and not said.startswith("green")
        bad |= not caught
        print(f"fault {what}: {mode} {name}: {'caught' if caught else 'NOT CAUGHT'}: {said}", flush=True)
    print(f"lock_run --fault: {len(FAULTS)} faults, {'FAIL' if bad else 'PASS'}")
    return int(bad)


def main(words):
    mode = words[0] if words else ""
    if mode not in ("--survey", "--steps", "--fight", "--view", "--through", "--rate", "--base", "--pictures", "--settings", "--fault") or mode in ("--steps", "--fight", "--base") and len(words) < 2:
        raise SystemExit(__doc__)
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    here, bad = ROOT / f"build/pc/lock-run{mode}", 0
    lock_aim.SIZES.update(SIZES)
    if mode == "--pictures":
        return pictures(here, words[1:])
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        if mode == "--fault":
            return faults(here, pool)
        if mode == "--base":
            return base(words[1], [int(n) for n in words[2:] or (1, 2)], here, pool)
        runs = work(mode, words[1:], here, pool)
        for n, run in runs.items():
            try:
                done = run.result()
                if mode != "--survey":
                    print(done)
                    continue
                survey(n, done)
                if n.startswith(("first", "standing", "moving")):
                    lock_shots.table(n, done)
            except (ValueError, subprocess.TimeoutExpired) as exc:
                print(f"{n} FAIL {exc}")
                bad = 1
    print(f"lock_run {mode}: {len(runs)} plays, {'FAIL' if bad else 'PASS' if mode != '--survey' else 'nothing judged'}")
    return bad


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
