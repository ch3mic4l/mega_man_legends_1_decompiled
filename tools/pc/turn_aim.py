"""Does he stay as the game turned him? The quick turn and the game's other turns, in scheme 2.0 beside the original. Run in a disposable MJS checkout
after building pc_game.

    turn_aim.py CASE...          plays the cases, each in 2.0 and in scheme 1.0, and compares them; `all` is every case
    turn_aim.py --fight SEED... boss and standing weapons, both devices and schemes
    turn_aim.py --random SEED... random moves, quick turns, holds of the lock-on button and looks, compared the same way
    turn_aim.py --acts CASE...   only what he did in the runs, in which passes: nothing is compared
    turn_aim.py --fault          breaks the program on purpose (the checkout's source): passes when the check goes red, each fault of FAULTS

The definition (same_turns), one for all of them: the same input without the look, played in scheme 1.0, gives the same heading on every pass; the look to
the side of every pass in which the game read the pad for him comes on top, and stays. The turn's offset +0x116 and his action are the same, and the
crosshair has his heading. Without any look the place, the view and the camera's place are the same too; with one, the view stands behind him as the
original's does once he rests (REST passes).
Exceptions: a pass in which the lock-on follows a target takes no look and sets the heading to the target's, and a spawn point to its own; the looks count anew from there.
The lock-on button is L2 with R2 in 2.0 and R2 alone in the original, where L2 with R2 is the stance without the lock.
The looks are the input layer's, the headings the game's record in two runs: nothing is asked of aim.c but the crosshair, which is only compared."""
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import random
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import crosshair_join as join  # noqa: E402
import lock_aim as lock  # noqa: E402

QUICK, THROWN = 5, 0xC      # his actions
REST = 24                   # so many passes without a button or a look until the view stands still behind him
SIDES = {0x400: "left", 0x800: "back", 0xC00: "right"}
UP, SECONDS2 = 0x10, 60      # the pad's Up; passes in two seconds
NEAR = 24                   # a walk's least length: the corridor's walls end some after 30 (a pass is 36), and one unit aside is then still 2 degrees
KEYS = {"Up": "W", "Down": "S", "Left": "A", "Right": "D", "X": "Left_Shift", "1": "Q", "2": "2", "Z": "Space", "A": "F", "E": "E"}      # 2.0's keys for 1.0's
SAME = ("main", "stage", "scene", "kind", "act", "off", "window")
STILL = ("x", "y", "z", "vx", "vz", "campitch", "camaim", "g108", "life")


def wrap(angle):
    return (angle + 0x800) % 0x1000 - 0x800


def passes(log):
    """One dict a pass: the P row, `looks` (the look to the side the game took), `locked` (the lock-on followed a target), `placed`, `read`, `raw` (the game had
    left his heading outside 0..0xFFF, as its own turns do: the same direction, but not the same number for its next step). His heading must
    change by the look alone in the 2.0 hook, and not at all between the end of a pass and the hook of the next."""
    out, looks, read, locked, placed, last, hook = [], 0, False, False, False, None, (0, 0, 0)
    for kind, v in log:
        if kind == "Y":
            look, before, after = v
            now = out[-1] if out else None
            if last is not None and not placed and now["read"] and (before - last) % 0x1000:
                raise ValueError(f"after pass {now['n']}: heading {last} became {before % 0x1000} before the pad was read")
            looks, read = look, True
            hook = (look, before, after)
        elif kind == "A":
            locked = v[0] == 1
        elif kind == "Z":
            placed = True
        elif kind == "P":
            if read:
                look, before, after = hook
                want = look if v["on"] else 0
                if wrap(after - before - want) or want == 0 and after != before:
                    raise ValueError(f"pass {v['n']}: the look is {want}, the heading went from {before} to {after}")
                if v["on"] and v["main"] == 3 and v["cyaw"] != v["yaw"]:
                    raise ValueError(f"pass {v['n']}: the crosshair's heading is {v['cyaw']}, his {v['yaw']}")
            out.append({**v, "looks": looks if v["on"] else 0, "raw": read and not 0 <= hook[1] < 0x1000, "read": read, "locked": locked, "placed": placed})
            last = v["yaw"]
            looks, read, locked, placed = 0, False, False, False
    return out


def turns(rows):
    """Each quick turn as (first pass, last pass, side, heading before, after)."""
    out = []
    for a, b in zip(rows, rows[1:]):
        if b["act"] == QUICK and a["act"] != QUICK:
            out.append([b["n"], None, SIDES.get(a["off"], hex(a["off"])), a["yaw"], None])
        elif a["act"] == QUICK and b["act"] != QUICK and out:
            out[-1][1], out[-1][4] = a["n"], a["yaw"]
    return [tuple(t) for t in out if t[1] is not None]


def away(rows):
    """The stretches in which the game kept the pad from him: (last pass with it, first pass with it again, heading at each, in a quick turn at the first)."""
    out, last = [], None
    for p in rows:
        if p["read"]:
            if last and p["n"] > last["n"] + 1:
                out.append((last["n"], p["n"], last["yaw"], p["yaw"], last["act"] == QUICK))
            last = p
    return out


def let_go(rows):
    """How often the lock-on button was let go in a quick turn."""
    return sum(bool(a["pad"] & lock.R2 and not b["pad"] & lock.R2 and a["act"] == b["act"] == QUICK) for a, b in zip(rows, rows[1:]))


def walks(rows):
    """After each quick turn: (heading before, the heading that side asks for, his two seconds later, the way he then went with Up held, how far), None without
    such a walk. The turn's last step comes after its action, so the heading asked for is worked out from the side (his turn offset). The way is measured from
    where he stood to where he came, so it asks neither the heading nor the camera; he looks along -x and -z, as view() has it."""
    out, done = [], turns(rows)
    offs = {name: off for off, name in SIDES.items()}
    for (_, end, side, before, _), until in zip(done, [t[0] for t in done[1:]] + [rows[-1]["n"] + 1]):
        rest = [p for p in rows if end < p["n"] < until]
        up = [p for p in rest if p["pad"] == UP]
        if side not in offs or len(rest) <= SECONDS2 or not up:
            out.append(None)
            continue
        x, z = up[-1]["x"] - up[0]["x"], up[-1]["z"] - up[0]["z"]
        out.append((before, (before - offs[side]) % 0x1000, rest[SECONDS2 - 1]["yaw"] % 0x1000, round(math.atan2(-x, -z) * 0x1000 / math.tau) % 0x1000, round(math.hypot(x, z))))
    return out


def ahead(name, rows):
    """He goes where he now looks: the way within 6 degrees of the heading the turn's side asks for, after every turn that has a walk."""
    seen = [w for w in walks(rows) if w]
    print(f"  {name}: (heading before the turn, asked for, two seconds later, the way he then walked, how far) {seen}")
    for before, asked, later, way, far in seen:
        if far < NEAR or later != asked or abs(wrap(way - asked)) > 0x40:
            raise ValueError(f"{name}: turned from {before}, asked for {asked}, two seconds later {later}, walked {far} towards {way}")
    return len(seen)


def view(p):
    return round(math.atan2(-p["vx"], -p["vz"]) * 0x1000 / math.tau)


def same_turns(name, mine, original):
    """The definition of the head of this file, pass by pass. Returns what it compared."""
    if len(mine) != len(original):
        raise ValueError(f"{name}: {len(mine)} against {len(original)} passes")
    looked = any(p["looks"] for p in mine)
    ahead, still, rests, free, was_on = 0, 0, 0, 0, False
    for a, b in zip(mine, original):
        n = a["n"]
        if b["on"]:
            raise ValueError(f"{name}: pass {n}: scheme 2.0 is on in the original")
        was_on = was_on or a["on"]
        wrong = [f"{k} {a[k]}, the original's {b[k]}" for k in SAME if a[k] != b[k]]
        if a["locked"] != b["locked"]:
            wrong.append(f"locked {a['locked']}, the original {b['locked']}")
        ahead += a["looks"]
        if looked and a["locked"]:
            ahead = a["yaw"] - b["yaw"]
        elif a["placed"]:
            ahead = 0
        elif wrap(a["yaw"] - b["yaw"] - ahead):
            wrong.append(f"heading {a['yaw']}, the original's {b['yaw']} and looks of {wrap(ahead)}")
        else:
            free += 1
        if not looked:
            wrong += [f"{k} {a[k]}, the original's {b[k]}" for k in STILL if a[k] != b[k]]
        still = still + 1 if not a["looks"] and not a["held"] and not b["held"] and a["act"] == 0 and a["main"] == 3 else 0
        if still > REST:
            rests += 1
            if abs(wrap(view(a) - a["yaw"] - view(b) + b["yaw"])) > 2:
                wrong.append(f"at rest the view is {wrap(view(a) - a['yaw'])} off his heading, the original's {wrap(view(b) - b['yaw'])}")
        if wrong:
            near = [f"    {k}: " + ", ".join(f"{p[k]}" for p in run[max(0, n - run[0]['n'] - 6):n - run[0]['n'] + 3]) for run in (mine, original)
                    for k in ("n", "act", "off", "yaw", "looks", "pad", "held", "read", "window", "x", "y", "z", "target")]
            raise ValueError(f"{name}: unlike the original at pass {n} (action {a['act']:#x}): {'; '.join(wrong)}\n" + "\n".join(near))
    if not was_on or not rests:
        raise ValueError(f"{name}: scheme 2.0 was never on, or he never rested: it proves nothing")
    done = turns(mine)
    moved = sum(p["looks"] != 0 for p in mine)
    print(f"{name} PASS: {len(mine)} passes, {free} headings free of the lock compared, {rests} at rest, {sum(p['locked'] for p in mine)} locked, {moved} with a look, "
          f"quick turns {({s: sum(t[2] == s for t in done) for s in sorted({t[2] for t in done})})}")
    gone = away(mine)
    raw = sum(p["raw"] for p in mine)
    print(f"  {name}: {raw} hooks with a heading the game left outside 0..0xFFF; without the pad (last pass with it, next, heading at each, in a quick turn) {gone[-12:]}")
    return {"raw": raw, "cut": sum(g[4] for g in gone), "turns": done, "looks": moved, "in_turn": sum(p["looks"] != 0 and p["act"] == QUICK for p in mine), "locked": sum(p["locked"] for p in mine)}


# --- the scripts: a list of words with the lock-on button as LOCK; 1.0's keys, which script() turns into each scheme's ---
CALM = "*calm .4 *foe:none .2 "
# With a look the two runs walk and see different ways: held at one place, no wall is in the way of one of them alone, and a view that takes longer to
# draw does not move a press into another pass.
PIN = "*pin *now "


def script(text, new, pad):
    """The words for one scheme."""
    out = []
    for word in text.split():
        if word[0] == "+":
            keys = [k for part in word[1:].split("+") for k in ((["2", "1"] if new else ["2"]) if part == "LOCK" else [part])]
            keys = list(dict.fromkeys(keys))
            if new and not pad:
                keys = [KEYS[k] for k in keys]
            word = "+" + "+".join(keys)
        elif "~" in word and new and not pad:
            state, keys = word.split("~")
            word = f"{state}~" + ",".join(KEYS.get(k, k) for k in keys.split(","))
        elif word[:3] in ("M1:", "M0:"):      # the turn's button on the mouse, for 2.0 alone: a player's binding
            word = f"*mb:4:{word[1]}" if new else f"+{word[3:]}{'+X' if word[1] == '1' else ''}"
        elif word == "*scheme":
            word = f"*scheme:{int(new)}"
        out.append(word)
    return " ".join(out)


def quick():
    """Every direction with either button, tapped and held, out of a first step and out of a run."""
    s = CALM
    for run in (1, 3, 9, 16):
        for side in ("Left", "Right", "Down"):
            for button in ("X", "1"):
                for held in (1, 4, 14):
                    s += f"+{side} .{run} +{side}+{button} .{held} - .{12 if held < 14 else 40} "
    return s + "+X+Left .16 - .30 +1 .10 - .30 +Up .8 +Up+X .16 - .30 +Left+Down .4 +Left+Down+X .12 - .40 "


STICK = {"Left": "*left:-32767,0 ", "Right": "*left:32767,0 ", "Down": "*left:0,32767 ", "Up": "*left:0,-32767 "}


def walking(by):
    """A quick turn, two seconds of rest, then forward: by the "keys", with the turn's button on the "mouse", or the way given by the left "stick". The turn comes
    out of a first step and out of a run, its keys tapped or held on for two seconds. He is held in the middle of the corridor while he turns, and walks back
    afterwards: a wall may end a walk (NEAR), but not before it shows its way. (L2 beside a way turns nobody, in 1.0 neither: nothing calls Actor_try_snap_turn.)"""
    s = CALM
    for run, held in ((3, 4), (16, 4), (3, 60), (16, 60)):
        for side in ("Left", "Right", "Down"):
            if by == "stick":      # the button is let go first, the stick 20 passes later
                s += f"*pin {STICK[side]}.{run} +X .{held} - .20 *left:0,0 .66 *pin:0 {STICK['Up']}.8 *left:0,0 .40 {STICK['Down']}.8 *left:0,0 .40 "
                continue
            turn = f"M1:{side} .{held} M0:{side} -" if by == "mouse" else f"+{side}+X .{held} -"
            s += f"*pin +{side} .{run} {turn} .66 *pin:0 +Up .8 - .40 +Down .8 - .40 "
    return s


def looking(stick):
    """The look before, in and after the turn; the mouse, or the right stick for so many passes."""
    s, rng = CALM + PIN, random.Random(5 + stick)
    for side in ("Left", "Right", "Down") * 2:
        for button in ("X", "1"):
            for when in (0, 1, 2, 3):
                x = rng.choice((-1, 1)) * (rng.randrange(9000, 32000) if stick else rng.randrange(20, 300))
                go = f"*stick:{x},0 .2 *stick:0,0 " if stick else f"*look:{x},0 "
                s += f"{go if when == 0 else ''}+{side} .3 +{side}+{button} .2 {go if when in (1, 3) else ''}.4 - {go if when in (2, 3) else ''}.40 "
    return s


def locking():
    """The lock-on button pressed in the turn and held, pressed and let go in it, let go right before it; a target at each side."""
    s = CALM + "*foe:600,300,0 +LOCK .4 - .8 *foe:600,-300,0 +LOCK .8 - .8 "       # from 0 to both sides: below 0 the game leaves the heading negative
    for side in ("Left", "Right", "Down"):
        for button in ("X", "1"):
            for foe in ("500,300,0", "-400,-200,100"):
                s += (f"*foe:{foe} +{side} .5 +{side}+{button} .2 +LOCK .24 - .30 +{side} .5 +{side}+{button} .1 +LOCK .2 - .30 "
                      f"+LOCK .20 +{side} .3 +{side}+{button} .12 - .30 +LOCK+{side} .20 +{side}+{button} .12 - *foe:none .30 ")
    return s


def lock_look():
    """The mouse moved in the turn, the lock-on button pressed and let go in the same turn, and the mouse moved on in it."""
    s, rng = CALM + PIN, random.Random(77)
    for foe in ("400,-500,0", "-300,600,50", "none"):
        for side in ("Left", "Right", "Down"):
            for held in ("", ".0 ", ".1 "):     # the turn has seven passes, and each word takes one
                a, b, c = (rng.choice((-1, 1)) * rng.randrange(30, 300) for _ in "abc")
                s += (f"*foe:{foe} +{side} .3 +{side}+X *look:{a},0 +{side}+LOCK {held}*look:{b},0 +{side} *look:{c},0 .1 - .40 ")
    return s


# what takes the pad from him, and gives it back: START, a text of the first ruin, the bits a scene and a door's walk set, a lost focus
CUTS = ("menu~Return *look:150,0 .20 play~Return", "*talk:0,2 ?text *look:150,0 .20 play~Z", "*hands:64 .10 *look:150,0 .20 *hands:0", "*hands:32 .10 *look:150,0 .20 *hands:0",
        "*focus:0 .20 *focus:1")


def cut():
    """The quick turn cut off in its first passes by each of CUTS, to every side."""
    s = CALM + PIN
    for what in CUTS:
        for side in ("Left", "Right", "Down"):
            s += f"+{side} .4 +{side}+X .3 - {what} .40 *look:60,0 .10 "
    return s


def dice(seed):
    """Random directions, buttons, lengths, looks and holds, in one order for both schemes; from seed 100 on also what takes the pad from him."""
    rng = random.Random(3000 + seed)
    s = CALM + PIN
    for _ in range(60):
        side = rng.choice(("Left", "Right", "Down", "Left", "Right", "Down", "Up"))
        look = lambda: rng.choice(("", "", f"*look:{rng.randrange(-400, 401)},{rng.randrange(-40, 41)} "))  # noqa: E731
        s += f"{look()}+{side} .{rng.randrange(1, 9)} {look()}+{side}+{rng.choice('X1')} .{rng.randrange(1, 9)} {look()}"
        what = rng.random()
        if what < .2:
            s += f"*foe:{rng.randrange(-900, 900)},{rng.randrange(-900, 900)},{rng.randrange(-300, 300)} +LOCK .{rng.randrange(1, 24)} "
        elif what < .3:
            s += f"+LOCK .{rng.randrange(1, 9)} "
        elif what < .4:
            s += f"+Z .{rng.randrange(1, 6)} "
        elif what < .55 and seed >= 100:
            s += f"- {rng.choice(CUTS)} "
        s += f"- {look()}.{rng.randrange(1, 40)} *foe:none "
    return s + "- .60 "


AT = {"pad": "*pad .1400 *stick:0,0 ", "keys": ".1400 "}
NEW_GAME = "title~Return .30 Return ?game scene~Z .60 free~Z play~Z .60 *foe:none "
TURN = "+Left .4 +Left+X .10 - .50 *look:70,0 .40 "
# name -> (script, arguments, the pad is plugged in, 2.0 from the start; else *scheme sets it)
CASES = {
    "quick_pad": (AT["pad"] + quick(), join.route("death", 1395), True, True), "quick_keys": (AT["keys"] + quick(), join.route("death", 1395), False, True),
    "walk_pad": (AT["pad"] + walking("keys"), join.route("death", 1395), True, True), "walk_keys": (AT["keys"] + walking("keys"), join.route("death", 1395), False, True),
    "walk_mouse": (AT["keys"] + walking("mouse"), join.route("death", 1395), False, True), "walk_stick": (AT["pad"] + walking("stick"), join.route("death", 1395), True, True),
    "mouse": (AT["keys"] + looking(False), join.route("death", 1395), False, True), "stick": (AT["pad"] + looking(True), join.route("death", 1395), True, True),
    "lock_pad": (AT["pad"] + locking(), join.route("death", 1395), True, True), "lock_keys": (AT["keys"] + locking(), join.route("death", 1395), False, True),
    "lock_look": (AT["keys"] + lock_look(), join.route("death", 1395), False, True),
    "cut": (AT["keys"] + cut(), join.route("death", 1395), False, True),
    # the game's other turns: thrown on his back, a door into another area, another stage, New Game's scene
    "hit": (".1340 *scheme ?act12 ?act0 .60 *calm " + TURN, join.route("death", 1395), False, False),
    "door": (".3960 ?main2 *scheme ?play .60 *calm *foe:none " + TURN, join.route("area2", 4000, (3966, 24)), False, False),
    "stage": (".32640 *scheme ?main1 ?stage4 .60 " + TURN, join.route("stage4"), False, False),
    "scene": ("*pad " + NEW_GAME + TURN, [], True, True)} if (ROOT / "config/pc_play_death.press").is_file() else {}


def dice_case(seed):
    return (AT["pad" if seed % 2 else "keys"] + dice(seed), join.route("death", 1395), bool(seed % 2), True)


NEED = {"quick_pad": lambda f, p: all(sum(t[2] == s for t in f["turns"]) >= 6 for s in SIDES.values()), "mouse": lambda f, p: f["in_turn"] >= 6,
        "lock_look": lambda f, p: f["in_turn"] >= 18 and let_go(p) >= 18,
        "cut": lambda f, p: f["cut"] >= 9 and len(f["turns"]) >= 12,
        "lock_pad": lambda f, p: f["locked"] >= 200 and len(f["turns"]) >= 12 and f["raw"], "hit": lambda f, p: any(x["act"] == THROWN and x["on"] for x in p),
        "door": lambda f, p: any(x["main"] == 2 and x["on"] for x in p) and f["turns"], "stage": lambda f, p: any(x["placed"] and x["on"] for x in p),
        "scene": lambda f, p: any(x["scene"] and x["on"] for x in p) and f["looks"]}
WALKS = 12      # the turns of walking(), each with its walk
NEED |= {"quick_keys": NEED["quick_pad"], "stick": NEED["mouse"], "lock_keys": NEED["lock_pad"]}


def compare(name, mine, original):
    mine, original = passes(mine), passes(original)
    found = same_turns(name, mine, original)
    if name in NEED and not NEED[name](found, mine):
        raise ValueError(f"{name}: the run never came to what it is to show: turns {found['turns']}, {found['in_turn']} looks in one, {found['locked']} locked, "
                         f"the lock-on button let go in one {let_go(mine)} times, "
                         f"{found['cut']} cut off, {found['raw']} headings outside 0..0xFFF")
    if name.startswith("walk") and (ahead(name, mine), ahead(name + " in 1.0", original)) != (WALKS,) * 2:
        raise ValueError(f"{name}: not every turn was followed by a walk")
    print(f"  {name}: {found['in_turn']} looks in a turn, the lock-on button let go in one {let_go(mine)} times")
    return found


SEEN = "+Left .3 +Left+X .12 - .40 {} .24 - .40 "      # the steps of the observation this tool was written for


def seen(game, folder):
    """The observation itself (m7-schemedefault20a): after a quick turn the heading fell back "under 2.0" when both triggers went down. The turn stays; what
    moves him is the lock-on, which 2.0 has on L2 with R2 and the original on R2 alone."""
    foes = ("*foe:900,-300,0", "*foe:real")
    ways = (("2.0, L2 R2", True, "+1+2"), ("1.0, L2 R2", False, "+1+2"), ("1.0, R2", False, "+2"))
    route = join.route("death", 1395)
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {(foe, name): pool.submit(lock.play, game, folder, f"seen{i}{k}", (f"{AT['pad']}{foe} {SEEN.format(buttons)}", route, "2.0" if new else "1.0"))
                for i, foe in enumerate(foes) for k, (name, new, buttons) in enumerate(ways)}
    for foe in foes:
        at = {}
        for name, _, _ in ways:
            rows = passes(runs[foe, name].result())
            start, end, side, before, after = turns(rows)[0]
            rest = [p for p in rows if p["n"] > end and p["act"] == 0][30]
            held = [p for p in rows if p["n"] > end and p["pad"] & lock.R2]
            at[name] = (after, rest["yaw"], held[-1]["yaw"], rows[-1]["yaw"], sum(p["locked"] for p in rows))
            print(f"seen, {foe}, {name}: heading {before} before the turn, {after} after it, {rest['yaw']} at rest, {held[-1]['yaw']} with the triggers down, "
                  f"{rows[-1]['yaw']} at the end; locked in {at[name][4]} passes; view {view(rest) % 0x1000} at rest")
        new, both, one = at.values()
        if not (new[:2] == both[:2] == one[:2] and new[2:] == one[2:] and new[4]):
            raise ValueError(f"seen, {foe}: {at}")
        if both[4] or both[2] != both[1]:
            raise ValueError(f"seen, {foe}: L2 with R2 locked on in the original: {both}")


READ = "    player = pl;\n}\n\nvoid pc_aim_stance_pitch"
TOP = "    used = 1;\n    locked = 0;"
FAULTS = {
    "heading rewritten without a look": ("lock_pad", [("        if (pc_input_look_x() != 0) pl->rot.y", "        pl->rot.y")]),
    "springs back after the turn": ("quick_keys", [(TOP, "    static int turning;\n    static s16 kept;\n    if (pl->f09 == 5) turning = 1;\n    else {\n        if (turning) pl->rot.y = kept;\n"
                                                    "        turning = 0;\n        kept = pl->rot.y;\n    }\n" + TOP)]),
    "the look is lost in the turn": ("mouse", [("        if (pc_input_look_x() != 0) pl->rot.y", "        if (pc_input_look_x() != 0 && pl->f09 != 5) pl->rot.y")]),
    "the look is taken back after the turn": ("stick", [("        if (pc_input_look_x() != 0) pl->rot.y", "        static int sum;\n        if (pl->f09 == 5) sum += pc_input_look_x();\n"
                                                         "        else if (sum != 0) { pl->rot.y -= (s16)sum; sum = 0; }\n        if (pc_input_look_x() != 0) pl->rot.y")]),
    "the crosshair keeps the heading of the pass's start": ("quick_pad", [(READ, "    player = pl;\n    seen_yaw = pl->rot.y & 0xFFF;\n}\n\nvoid pc_aim_stance_pitch"),
                                                                           ("static PL_WORK *player; ", "static s32 seen_yaw;\nstatic PL_WORK *player; "),
                                                                           ("player != NULL ? player->rot.y & 0xFFF : 0", "seen_yaw")]),
    "the lock does not turn him": ("lock_pad", [("        locked = 1;\n", "        locked = 1;\n        pl_yaw_back(rec);\n"), ("static int option_on;\n",
                                                "static int option_on;\nstatic s16 entry_yaw;\nstatic void pl_yaw_back(void *rec) { ((PL_WORK *)rec)->rot.y = entry_yaw; }\n"),
                                                (READ, "    entry_yaw = pl->rot.y;\n" + READ)]),
    "the lock-on button let go in the turn takes it back": ("lock_look", [(TOP, "    static s16 kept;\n    static int down;\n    int now = REC16(rec, REC_INPUT) & 0x200;\n"
                                                                            "    if (pl->f09 != 5) kept = pl->rot.y;\n    else if (down && !now) pl->rot.y = kept;\n    down = now;\n" + TOP)]),
    "two seconds later he looks the old way again": ("walk_keys", [(TOP, "    static int since = 999;\n    static s16 kept;\n    if (pl->f09 == 5) since = 0;\n    else if (since == 999) kept = pl->rot.y;\n"
                                                                    "    else if (++since == 40) { pl->rot.y = kept; since = 999; }\n" + TOP)]),
    "forward goes the way he looked before the turn": ("walk_stick", [(TOP, "    static int turned;\n    static s16 kept;\n    if (pl->f09 == 5) turned = 1;\n    else if (!turned) kept = pl->rot.y;\n"
                                                                      "    else if (REC16(rec, REC_INPUT) & 0x10) { pl->rot.y = kept; turned = 0; }\n" + TOP)]),
    "a turn by the mouse's button does not stay": ("walk_mouse", [(TOP, "    static int turning;\n    static s16 kept;\n    if (pl->f09 == 5) turning = 1;\n    else {\n"
                                                                   "        if (turning) pl->rot.y = kept;\n        turning = 0;\n        kept = pl->rot.y;\n    }\n" + TOP)]),
    "thrown, he turns back": ("hit", [(TOP, "    static int thrown;\n    static s16 kept;\n    if (pl->f09 == 0xC) thrown = 1;\n    else {\n        if (thrown) pl->rot.y = kept;\n"
                                       "        thrown = 0;\n        kept = pl->rot.y;\n    }\n" + TOP)]),
    "cut off, the turn is taken back": ("cut", [(TOP, "    static s16 kept;\n    if (pl->f09 != 5) kept = pl->rot.y;\n    else if (!in_play) pl->rot.y = kept;\n" + TOP)]),
    **{f"turned round when the pad comes back ({case})": (case, [(TOP, "    if (!in_play) pl->rot.y ^= 0x800;\n" + TOP)]) for case in ("door", "scene")}}


def run(game, folder, name, case, new):
    text, args, pad, whole = case
    if name.endswith("walk_mouse") and new:
        settings = folder / f"home-{name}/config/mml-pc/config-2.0.ini"
        settings.parent.mkdir(parents=True, exist_ok=True)
        settings.write_text("[mouse]\ncircle=x1\n")
    return lock.play(game, folder, f"{name}{'' if new else '_original'}", (script(text, new, pad), args, "2.0" if new and whole else "1.0"))


def faults(folder):
    """Each fault must turn its case red; the same case without it is green. The programs are built one after the other, then all runs go side by side."""
    source = (ROOT / lock.AIM).read_text()
    wanted = sorted({case for case, _ in FAULTS.values()})
    games = {}
    try:
        for i, (name, edits) in enumerate({"none": [], **{name: edits for name, (_, edits) in FAULTS.items()}}.items()):
            text = source
            for site, change in edits:
                if text.count(site) != 1:
                    raise RuntimeError(f"fault {name}: {text.count(site)} sites of {site!r}")
                text = text.replace(site, change)
            (ROOT / lock.AIM).write_text(text)
            join.make(name)
            games[name] = folder / f"fault{i}", join.build(folder / f"fault{i}", "pc_lock_live.c", lock.WRAPS)
    finally:
        (ROOT / lock.AIM).write_text(source)
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        def start(name, case, new):
            return pool.submit(run, games[name][1], games[name][0], case, CASES[case], new)
        old, new = ({case: start("none", case, side) for case in wanted} for side in (False, True))
        broken = {name: start(name, case, True) for name, (case, _) in FAULTS.items()}
    for case in wanted:
        compare(case, new[case].result(), old[case].result())
    bad = 0
    for name, (case, _) in FAULTS.items():
        log = broken[name].result()     # a run that did not end is no red
        try:
            compare(case, log, old[case].result())
        except ValueError as exc:
            print(f"fault {name}: RED: {exc}", flush=True)
        else:
            print(f"fault {name}: the check stayed GREEN", flush=True)
            bad = 1
    return bad


def acts(name, rows):
    """What he did, in which passes: to find a run that shows a move."""
    out = {}
    for p in rows:
        if p["main"] == 3 and p["kind"] == 1:
            out.setdefault(p["act"], []).append(p["n"])
    print(name, {f"{a:#x}": f"{len(n)} passes from {n[0]}" for a, n in sorted(out.items())})


DIRECTIONS = ("Left", "Down", "Right")


def fight(seed, slot, pad, new, modes, directions):
    """The first ruin's big actor (slot 0 here), or a single equipped weapon in the first room."""
    rng = random.Random(seed)
    if slot:
        route = lock.DEATH
        text = AT["pad" if pad else "keys"] + CALM + (f"*weapon:{slot} .90 " if slot > 1 else "")
    else:
        route = join.route("kattelox", 11000)
        text = ".11000 " + ("*pad .4 " if pad else "") + "*scheme .4 "
    setting = f"*fight:{int(new)}"
    text = text.replace("*scheme", setting) if not slot else text + setting + " "
    mouse = new and not pad
    fire = ("*down" if mouse else "+A") if slot <= 1 else ("+E" if mouse else "+S")
    stop = "*up" if fire == "*down" else "-"
    for held in modes:
        for side in rng.sample(directions, len(directions)):
            text += f"+{side} .{rng.randint(3, 5)} +{side}+X "
            if slot:
                text += "*foe:500,150,0 "
            text += ("- *right:1 " if mouse else "- +LOCK ") + (".25 " if held else "")
            release = "*right:0" if mouse else "-"
            if held:
                text += ("*down" if mouse and slot <= 1 else "+E" if mouse else "+LOCK+" + fire[1:]) + " .20 " + (stop if mouse else "+LOCK") + f" {release} "
            else:
                text += f"{release} .24 {fire} .20 {stop} "
            text += ("*foe:none " if slot else "") + ".85 "
    return script(text, new, pad), route, "2.0" if slot and new else "1.0"


def fight_options(name, slot, pad, mine, original):
    # A .N word consumes N+1 passes. The pad adds plug and neutral stick
    # in the room, plug and .4 before switching at the boss.
    entry = (1411 + 2 * pad + 92 * (slot > 1)) if slot else (11001 + 6 * pad)
    for log, value in ((mine, 1), (original, 0)):
        settings = [(i, v) for i, (k, v) in enumerate(log) if k == "O"]
        print(name, "entry scheme run fast save timer skip mash drops", [v for _, v in settings])
        if len(settings) != 1 or settings[0][1] != [entry] + [value] * 8:
            raise ValueError(f"{name}: wrong fight settings {settings}")
        i = settings[0][0]
        # P is sampled before pc_hook_frame increments the counter, O after.
        if not i or log[i-1][0] != "P" or log[i-1][1]["n"] != entry - 1:
            raise ValueError(f"{name}: settings out of order at {entry}")


def buster_transition(name, mine, original):
    """On the keys approach pc_run_end restores bit 7 for two walking passes."""
    for log, expected in ((mine, [128, 128, 128]), (original, [128, 0, 0])):
        edge = [(v["n"], v["act"], v["fire"]) for k, v in log if k == "P" and 11006 <= v["n"] <= 11008]
        if edge != list(zip(range(11006, 11009), (0, 2, 2), expected)):
            raise ValueError(f"{name}: wrong buster transition {edge}")
    return [(k, dict(v, fire=0) if k == "P" and v["n"] in (11007, 11008) else v) for k, v in mine]


def check_fight(name, slot, modes, mine, original, directions=DIRECTIONS, *, pad=True):
    """Same turn, weapon action, shot positions and velocities at every pass, including after release."""
    for log in (mine, original):
        lock.judge(log)
    rows = passes(mine)
    found = same_turns(name, rows, passes(original))
    if not slot and not pad:
        mine = buster_transition(name, mine, original)

    shots = [[(k, v if k == "T" else (v["n"], v["fire"], v["target"])) for k, v in log if k in ("T", "P")] for log in (mine, original)]
    for i, (x, y) in enumerate(zip(*shots, strict=True)):
        if x != y:
            raise ValueError(f"{name}: shot record {i}: {x} vs {y}")


    # T rows immediately precede the P row of the same pass. Count a new
    # effect in this attack, never a projectile left over from the route.
    previous, current, launches = set(), set(), set()
    for k, v in mine:
        if k == "T" and v[1] == 128 + max(1, slot):
            current.add(v[0])
        elif k == "P":
            if current - previous:
                launches.add(v["n"])
            previous, current = current, set()
    start = 1400 if slot else 11000
    turns_seen = [t for t in found["turns"] if t[0] > start]
    seen = []
    for i, (a, b, side, _, _) in enumerate(turns_seen):
        end = turns_seen[i+1][0] if i+1 < len(turns_seen) else rows[-1]["n"] + 1
        during = [p for p in rows if a <= p["n"] <= b]
        after = [p for p in rows if b < p["n"] < end]
        held = bool(during[-1]["pad"] & lock.R2)
        targets = {p["type"] for p in after if p["locked"]}
        shots_at = sorted(n for n in launches if b < n < end)
        print(name, a, side, "held", held, "targets", sorted(targets), "launch", shots_at)
        if held:
            if not targets or (not slot and 2 not in targets):
                raise ValueError(f"{name}: no lock after {a}")
        elif let_go(during) != 1:
            raise ValueError(f"{name}: no release in turn at {a}")
        if not shots_at or not any(p["fire"] == (128 if slot <= 1 else 64) and p["n"] <= shots_at[0] for p in after):
            raise ValueError(f"{name}: missing fresh shot after {a}")
        seen.append((side, held))
    expected = [("back" if side == "Down" else side.lower(), held) for held in modes for side in directions]
    if sorted(seen) != sorted(expected):
        raise ValueError(f"{name}: incomplete turns {seen}, expected {expected}")


def fights(game, here, seeds):
    os.environ["BOSS_PROBE"] = "1"
    lock.SIZES.update(O=9, B=2)
    bad = 0
    # Restart before the boss can interrupt the next turn or the earlier effects
    # already on the ground can prevent a new launch.
    cases = [(slot, (held,), (side,)) for slot in (0, 9, 11) for held in (False, True) for side in DIRECTIONS]
    cases += [(slot, (False, True), DIRECTIONS) for slot in range(1, 14) if slot not in (9, 11)]
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        for seed in seeds:
            for slot, modes, directions in cases:
                jobs = {}
                for pad in (False, True):
                    name = f"fight{seed}_{slot}_{directions[0]}_{int(modes[0])}_{'pad' if pad else 'keys'}"
                    jobs[pad] = name, [pool.submit(lock.play, game, here, name + str(new), fight(seed, slot, pad, new, modes, directions)) for new in (True, False)]
                for pad, (name, pair) in jobs.items():
                    try:
                        logs = [job.result() for job in pair]
                        fight_options(name, slot, pad, *logs)
                        check_fight(name, slot, modes, *logs, directions=directions, pad=pad)
                    except ValueError as exc:
                        print(name, "FAIL", exc, flush=True)
                        bad = 1
    return bad


# BOSS_BEGIN
def charged():
    import release_check as rc
    doc, warnings = rc.load(charged=True)
    if warnings:
        print("release warnings", warnings)
    entries = {e["id"]: e for e in doc["milestones"]}
    key = "seg_lake_earned_mb_maingate_through"
    route = []
    while key != "new_game":
        e = entries[key]
        if e in route:
            raise ValueError(key)
        route.append(e)
        key = e.get("start", "new_game")
    if len(route) != 38:
        raise ValueError("changed release chain")
    return route[::-1]


def earn(first, stop):
    """Keep each verified intermediate card in this private game-data job's output."""
    import release_check as rc
    from types import SimpleNamespace
    import shutil
    route = charged()
    work = ROOT / "build/pc/earn"
    work.mkdir(parents=True, exist_ok=True)
    folder = ROOT / "build/pc/cards"
    folder.mkdir(exist_ok=True)
    cards = {e["id"]: folder / (e["id"] + ".mcd") for e in route if e.get("card")}
    inputs = Path(os.environ["MJS_INPUTS"])
    if first:
        key = route[first-1]["id"]
        shutil.copyfile(inputs / f"earned{first-1}" / cards[key].name, cards[key])
    out = inputs / f"earned{stop-1}"
    out.mkdir(exist_ok=True)
    a = SimpleNamespace(program=ROOT / "build/pc/pc_game", cue=None, chd=None, cd_timing="cpu", timeout=1500)
    with rc.gr.smoke.terminate_guard() as guard:
        for i in range(first, stop):
            e = route[i]
            result = rc.run_one(e, a, work, cards, guard)
            print("LINK", i, e["id"], result["seconds"], result["detail"], flush=True)
            if not result["pass"]:
                raise ValueError((work / (e["id"]+".log")).read_text(errors="replace")[-800:])
            shutil.copyfile(cards[e["id"]], out / (e["id"] + ".mcd"))
    return 0


def encounter(cut, pad, new):
    text = (f".4600 *pad .{cut-4596} " if pad else f".{cut} ") + f"*fight:{int(new)} .4 "
    if cut in RIDES:
        return script(text + "+A .50 +A+Left .25 - *stick:18000,0 .20 *stick:0,0 .20 +Return .6 - .80 +Return .6 - .80 +Right_Shift .6 - .80 +Right_Shift .6 - .80 ", new, pad)
    mouse = new and not pad
    lock_on, release = ("*right:1", "*right:0") if mouse else ("+LOCK", "-")
    look = "*stick:16000,0 .2 *stick:0,0" if pad else "*look:30,0 .2 .0"
    if not new:
        look = ".4"
    fire = "*down" if mouse else "+LOCK+A"
    stop = "*up" if mouse else "+LOCK"
    text += f"{lock_on} .22 {fire} .14 {look} .20 {stop} .6 {release} .12 "
    text += ("*down .15 *up" if mouse else "+A .15 -") + " .14 "
    text += ("+Up *down .30 *up -" if mouse else "+Up +Up+A .30 +Up -") + " .20 "
    text += f"+Left .3 +Left+X .2 - .24 {look} .8 *weapon:2 .90 "
    text += (("+E" if mouse else "+S") + " .30 - .60 ") * 3
    return script(text, new, pad)


RIDES = {31120, 27140, 28900}
PLACES = {
    "waves": (9, 31120, 11, 2),
    "boat": (11, 27140, 11, 2),
    "lakecraft": (11, 28900, 11, 3),
    "lake": (17, 12012, 20, 4),
    "clozer": (26, 6612, 19, 7),
    "air": (29, 18600, 23, 3),
    "air3": (30, 11300, 23, 3),
    "air4": (30, 21300, 23, 3),
    "giant": (31, 19770, 25, 0),
    "street1": (33, 5550, 29, 0),
    "street2": (34, 5500, 29, 1),
    "street3": (35, 5500, 29, 2),
    "gate": (36, 19310, 26, 1),
    "juno": (37, 9780, 26, 15),
    "final": (37, 20300, 26, 15),
    "ruin": (0, 11000, 0, 3),
    "robots": (1, 9240, 5, 1),
    "bonne": (1, 32060, 5, 1),
    "raid": (2, 10000, 6, 2),
    "hall": (2, 28040, 6, 2),
    "woods": (4, 9950, 10, 0),
    "bomb": (4, 11536, 10, 0),
    "guards": (6, 19840, 12, 0),
}


def approach(here, name):
    import release_check as rc
    link, cut, _, _ = PLACES[name]
    if not link:
        return join.route("kattelox", cut)
    route = charged()
    e = route[link]
    source, = Path(os.environ["MJS_INPUTS"]).glob("earned*/" + e["start"] + ".mcd")
    prefix = []
    for p in e["_presses"]:
        spec = p["spec"]
        if spec.startswith("pass:"):
            left = cut - int(spec[5:])
            if left <= 0:
                continue
            p = dict(p, hold=min(left, p.get("hold", rc.pressscript.DEFAULT_HOLD)))
        elif not spec.startswith("cd:"):
            raise ValueError(spec)
        prefix.append(p)
    path = here / (name + ".press")
    path.write_text(rc.pressscript.format_script(prefix, min_hold=rc.MIN_HOLD))
    card = here / (name + ".mcd")
    card.write_bytes(source.read_bytes())
    return ["--press-file", str(path), "--card1", str(card), "--card1-scratch", "--no-card2"]


def observe(name, pad, new, log):
    _, cut, stage, area = PLACES[name]
    start = cut + 1 + 6 * pad
    settings = [v for k, v in log if k == "O"]
    print(name, pad, new, "options", settings)
    if settings != [[start] + [int(new)] * 8]:
        raise ValueError("fight options")
    rows = [p for p in lock.judge(log) if p["n"] >= start]
    status = [v for k, v in log if k == "B"]
    places = [(p["stage"], b[0]) for p, b in zip(rows, status[-len(rows):], strict=True)]
    if places[0] != (stage, area):
        raise ValueError(f"wrong arena {places[0]}")
    shots = [(f["n"], f["type"], f["pitch"]) for f in lock.flights(log) if f["n"] >= start]
    print("shots", shots, "turns", turns(rows), "end", rows[-1]["n"], places[-1])
    print("state", [(p["n"], p["act"], p["fire"], p["locked"], p["type"], p["life"], p["gauge"])
                    for p in rows[:200:10]])
    print("targets", sorted({(p["target"], p["type"], b[1], p["ty"]-p["y"])
                             for p, b in zip(rows[:90], status[-len(rows):]) if p["locked"]})[:20])
    print("coverage", [(f["n"], f["type"], p["locked"], p["act"], p["held"] & UP,
                        p["x"], p["z"], p["shots"]) for f in lock.flights(log)
                       for p in rows if p["n"] == f["n"]])
    if cut in RIDES:
        print("ride", name, sorted({(p["main"], p["page"], p["act"], p["fire"], p["pad"]) for p in rows})[:40])
        if len(rows) < 450:
            raise ValueError("ride ended early")
        return []
    frames, effects, arena = [], [], None
    # The target pointer survives knockback. Use the stance hook to identify
    # actual lock, and attribute a projectile to the stance at its birth.
    stance = {p["n"]: p["locked"] for p in rows}
    previous, tracked = set(), set()
    for k, v in log:
        if k == "T":
            effects.append(v)
        elif k == "B":
            if arena is not None:
                raise ValueError("duplicate arena")
            arena = v
        elif k == "P":
            if arena is None:
                raise ValueError("missing arena")
            n = v["n"]
            current = {t[0] for t in effects}
            tracked &= current
            if start + 8 <= n < start + 72:
                locked = stance[n]
                if locked:
                    tracked |= current - previous
                frames.append((n, v["target"], arena, (locked, v["g108"] if locked else None),
                               [t for t in effects if t[0] in tracked]))
            previous = current
            effects, arena = [], None
    if len(frames) != 64 or len(rows) < 500:
        raise ValueError("short encounter")
    print("lock window", [(n, t, b) for i, (n, t, b, _, _) in enumerate(frames)
                          if not i or (t, b) != frames[i-1][1:3]])
    return frames


def compare_window(mine, original):
    for a, b in zip(mine, original, strict=True):
        if a != b:
            raise ValueError(f"lock differs {a} vs {b}")
    if not any(a[3][0] and a[4] for a in original):
        raise ValueError("no targeted projectile")


def bosses(game, here, names):
    lock.SIZES.update(O=9, B=2)
    bad = 0
    for name in names:
        args = approach(here, name)
        cut = PLACES[name][1]
        if cut in RIDES:
            try:
                observe(name, True, True, lock.play(game, here, name, (encounter(cut, True, True), args, "1.0")))
            except ValueError as exc:
                print(name, "FAIL", exc)
                bad = 1
            continue
        for pad in (True, False):
            with ThreadPoolExecutor(2) as pool:
                jobs = [pool.submit(lock.play, game, here, f"{name}{pad}{new}",
                                    (encounter(cut, pad, new), args, "1.0")) for new in (True, False)]
                pair = []
                for new, job in zip((True, False), jobs):
                    try:
                        log = job.result()
                        pair.append(observe(name, pad, new, log))
                        if new:
                            entered = False
                            for i, (k, v) in enumerate(log):
                                if k == "O":
                                    entered = True
                                elif k == "S" and entered:
                                    try:
                                        lock.judge(log[:i] + [("S", [v[0] + 228])] + log[i+1:])
                                    except ValueError as fault:
                                        print("20 degrees down", fault)
                                    else:
                                        raise ValueError("missed bad pitch")
                                    break
                        else:
                            if len(pair) != 2:
                                raise ValueError("missing twin")
                            compare_window(*pair)
                            print(name, pad, "same lock window")
                    except ValueError as exc:
                        print(name, pad, new, "FAIL", exc, flush=True)
                        bad = 1
    return bad


def main(args):
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    mode = args.pop(0) if args and args[0].startswith("--") else ""
    here = ROOT / "build/pc/turn"
    if mode == "--fight" and args:
        if args[0] == "earn":
            return earn(*map(int, args[1:]))
        os.environ["BOSS_PROBE"] = "1"
        if args[0] in PLACES:
            return bosses(join.build(here, "pc_lock_live.c", lock.WRAPS), here, args)
        return fights(join.build(here, "pc_lock_live.c", lock.WRAPS), here, list(map(int, args)))
    if mode == "--fault" and not args:
        return faults(here)
    if mode not in ("", "--random", "--acts") or not args:
        raise SystemExit(__doc__)
    cases = {f"random{n}": dice_case(int(n)) for n in args} if mode == "--random" else {n: CASES[n] for n in args if n != "seen"} if args != ["all"] else CASES
    game = join.build(here, "pc_lock_live.c", lock.WRAPS)
    bad = 0
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {(n, new): pool.submit(run, game, here, n, c, new) for n, c in cases.items() for new in (True, False)}
        for n in cases:
            try:
                mine, original = runs[n, True].result(), runs[n, False].result()
                if mode == "--acts":
                    acts(n, passes(mine))
                    acts(n + " in 1.0", passes(original))
                    continue
                found = compare(n, mine, original)
                print(f"  {n}: (first pass, last, side, heading before, after) {found['turns'][:6]}")
            except ValueError as exc:
                print(f"{n} FAIL {exc}")
                bad = 1
    if mode == "" and args[0] in ("all", "seen"):
        try:
            seen(game, here)
            print("seen PASS")
        except (ValueError, IndexError) as exc:
            print(f"seen FAIL {exc!r}")
            bad = 1
    return bad


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
