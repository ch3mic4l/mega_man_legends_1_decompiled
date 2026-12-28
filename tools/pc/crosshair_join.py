"""The crosshair in the real game, the mouse's and the right stick's: every picture of a run is judged. Run in a disposable MJS checkout after building pc_game.

    crosshair_join.py CASE...            each case with the option on, and its twins ("all": every named case; randomN, stick_randomN: any seed)
    crosshair_join.py --renderer vulkan CASE...   the same with the Vulkan renderer (a build with MML_VK=1), which must run to the end
    crosshair_join.py --fault NAME...    breaks the program, the recorded walk or the case's own script on purpose (the checkout's files): passes
                                         when the check goes red, and red where the fault's row says (FAULTS, AT, NAVIGATION)
    crosshair_join.py --judge DIR CASE   the checks again on the logs of an earlier run ($GAME_WORK/logs of its job): needs no game

The definition, picture by picture (judge): the crosshair is on the picture when that picture shows a pass in which the game read the pad for him,
the mouse looked last or he aims with the stick (below), he has a weapon in this area and his action lets him shoot sooner or later (ACTIONS), and nothing has hidden it since; it stands where a buster shot of that
pass would end: at the first thing of the map in its way, else at its full range; where a target (an enemy, an object) stops or bends the shot before
that (the F row: the game's two target tests as src/pc/features/aim/targets.c traces them said so), its place is not judged
here but by tools/pc/crosshair.py against real shots (counted and printed). Where a target STOPS it, the F row has the place of the stop and the mark must be
there when that place is in the picture, and must not when it is outside (a target that jumps at him is soon below the picture's border); within EDGE of the
border either is taken (counted and printed). Where a target only bends it, the mark must be there; where the map's own place is then outside the picture or
within EDGE of its border, the end may be inside or outside: neither count is refused (counted and printed)
(where the way only brushes a wall, anywhere from the first place blocked one unit beside it, GRAZE, to the last place of the stopped step that a way one unit beside it still gets to, SLIP: the game tests whole units, so a way that rounds its points otherwise may stop sooner or get further along such a wall; counted. At a wall met squarely both are the stop itself, give or take a unit). Hidden: outside play, with Options or the Skip prompt open, without the window's focus, in scheme 1.0. Exceptions, each counted
and printed: a picture that is black all over, and a place within EDGE pixels of the picture's border.
THE STICK (m7-padcross20a; the user, 2026-12-25: "while aiming only"): while the mouse did not look last and a gamepad is plugged in, he aims in a pass in which
the game read the pad for him and the right stick was out of its dead zone, or he stood in the aim stance (action 0xE), or a weapon's action ran (the fire bits);
the crosshair is due for that pass and for the TAIL passes of the game loop after it (one second), whatever those passes are, and for no other: not while
he only walks. A pass in scheme 1.0 forgets that he aimed. Without a gamepad the mouse's rule is the only one.
TWIN: a run with the crosshair left out of the program has the same game memory on every pass and the same game picture on every vblank.

tests/pc_crosshair_live.c writes the log this reads; nothing in it comes from crosshair.c. The page comes from the game's PutDrawEnv, the length of
a shot from measured launches (tools/pc/crosshair.py: 18 steps of 25600/256) and the game's own map test at each step, the list of actions from the
game's action table."""
from concurrent.futures import ThreadPoolExecutor
import gzip
import math
import os
from pathlib import Path
import random
import re
import subprocess
import sys
import threading

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import original

SHOT = 18 * 100       # a shot nothing stops
KINDS = (0, 1, 2, 3)   # the mode byte: Actor_mode_handlers has four entries (not set up, in play, out of life, posed by a scene)
TOLERANCE, EDGE = 2.5, 4.0
TAIL = 30             # passes the stick's crosshair stays after the last pass he aimed in: "about one second" (the user's answer), at the game's 30 passes a second
STANCE = 0x0E         # the aim stance in the game's action table
# The action byte (+9): name, can a new shot start in it (its first step asks Actor_try_weapon_request), is the crosshair shown.
ACTIONS = {
    0x00: ("stand", True, True), 0x01: ("walk", True, True), 0x02: ("turn in place, run", True, True), 0x03: ("skate", False, False),
    0x04: ("held turn", True, True), 0x05: ("quick turn", False, True), 0x06: ("side step", True, True), 0x07: ("jump", True, True),
    0x08: ("jump, landing", True, True), 0x09: ("leap sideways", False, True), 0x0A: ("pushed off a wall", False, True),
    0x0B: ("light hit", False, False), 0x0C: ("thrown on his back", False, False), 0x0D: ("hangs from a ledge", False, False),
    0x0E: ("aim stance", True, True), 0x0F: ("held pose, then thrown", False, False), 0x10: ("held for a scene", False, False),
    0x11: ("pose 0x33", False, False), 0x12: ("pose 0x34", False, False), 0x13: ("pose 0x35", False, False), 0x14: ("pose 0x36", False, False)}
GET_UP = (0x25, 0x29)      # the animations action 0x0C starts as it hands over to action 8

P_FIELDS = "n ram main stage scene kind act anim pad mouse fire yaw pitch life locked x z reach graze slip armed stick pads scheme".split()
GEOMETRY = 18      # muzzle 3, view 9, move 3, screen distance and centre 3; the row ends with "no PutDrawEnv follows"
V_FIELDS = "vblank n y w h deep black bars cx cy spread main kind act anim options skip owner focus scheme window scene armed list demo rgb".split()
P_FLAGS = "pad mouse locked armed stick pads scheme".split()
V_FLAGS = "deep black spread options skip focus scheme window armed demo".split()


def shows(kind, act, anim):
    """His action's part of the definition."""
    if kind not in KINDS:
        raise ValueError(f"no such mode {kind}")
    if kind != 1:
        return False
    if act not in ACTIONS:
        raise ValueError(f"no such action {act:#x}")
    return ACTIONS[act][2] and not (act == 8 and anim in GET_UP)


def flags(row, names, line):
    for name in names:
        if row[name] not in (0, 1):
            raise ValueError(f"{name} is neither 0 nor 1: {line[:80]}")


def read(text):
    """The log as ('P'|'D'|'V', row) in order. Every line must parse, no pass and no picture may be missing, and between two passes the game sets
    its draw page once, or not at all where the row says so. What the LOGO program sets before the first pass is no row."""
    out, last, sent, waits = [], {}, None, None
    for line in text.splitlines():
        kind, *v = line.split()
        if kind == "F" and len(v) in (2, 5):
            if "P" not in last or waits is None or int(v[0]) != last["P"] or v[1] not in ("0", "1") or len(v) == 5 and v[1] != "1":
                raise ValueError(f"an F that belongs to no pass: {line[:80]}")
            waits["stop"] = [int(x) for x in v[2:]] or None      # where a target stopped the trace
            waits["foe"], waits = int(v[1]), None
            continue
        if kind == "P" and waits is not None:
            raise ValueError(f"missing F after pass {last['P']}")
        if kind == "P":
            if len(v) != len(P_FIELDS) + GEOMETRY + 1:
                raise ValueError(f"unparsed: {line[:80]}")
            row = {k: (x if k == "ram" else int(x)) for k, x in zip(P_FIELDS, v)}
            row["geometry"] = [int(x) for x in v[len(P_FIELDS):-1]]
            flags(row, P_FLAGS, line)
            if v[-1] not in ("0", "1"):
                raise ValueError(f"the last word is neither 0 nor 1: {line[-80:]}")
            if not -1 <= row["reach"] <= SHOT:
                raise ValueError(f"no such reach {row['reach']}: {line[:80]}")
            if row["reach"] < 0 and row["graze"] != -1 or row["reach"] >= 0 and not (0 <= row["graze"] <= row["reach"] and row["reach"] - row["graze"] < 100):
                raise ValueError(f"no such graze {row['graze']} at reach {row['reach']}: {line[:80]}")
            # slip: none without a reach; the reach itself where nothing stopped the shot or its launch is blocked; else from the stop to the end of the stopped step
            if row["slip"] != row["reach"] and not (0 < row["reach"] < SHOT and row["reach"] < row["slip"] <= (row["reach"] + 99) // 100 * 100):
                raise ValueError(f"no such slip {row['slip']} at reach {row['reach']}: {line[:80]}")
            step = row["n"]
            row["foe"], row["stop"], waits = 0, None, row      # the last pass of a run ends before its F
            if sent:
                raise ValueError(f"missing D after pass {last['P']}")
            sent = v[-1] == "0"
        elif kind == "V":
            if len(v) != len(V_FIELDS):
                raise ValueError(f"unparsed: {line[:80]}")
            row = {k: (x if k == "rgb" else int(x)) for k, x in zip(V_FIELDS, v)}
            flags(row, V_FLAGS, line)
            if row["owner"] not in (0, 1, 2):
                raise ValueError(f"no such owner {row['owner']}: {line[:80]}")
            step = row["vblank"]
        elif kind == "D" and len(v) == 2:
            row = {"n": int(v[0]), "y": int(v[1])}
            if sent is None:
                continue
            if not sent or row["n"] != last["P"] + 1:
                raise ValueError(f"a D of pass {row['n']} too many after pass {last['P']}")
            step, sent = row["n"], False
        else:
            raise ValueError(f"unparsed: {line[:80]}")
        if kind != "D" and kind in last and step != last[kind] + 1:
            raise ValueError(f"missing {kind} between {last[kind]} and {step}")
        last[kind] = step
        out.append((kind, row))
    if set(last) != {"P", "D", "V"}:
        raise ValueError(f"only {sorted(last)} in the log")
    return out


def place(row, far="reach", end=None):
    """Where a buster shot of this pass ends on the 320 x 240 picture, or None behind the camera; far="graze": where its way first brushes the wall, far="slip": the last place of the stopped step a way beside it gets to;
    end: where that place of the game's world is on the picture."""
    g = row["geometry"]
    muzzle, view, move, (h, ox, oy) = g[:3], g[3:12], g[12:15], g[15:]
    yaw, pitch = (row[k] * math.tau / 4096 for k in ("yaw", "pitch"))
    # Projectile_init_homing: (0, 0, -1) turned by RotMatrixYXZ, whose [1][2] is minus the pitch's sine; y grows downwards, so a positive pitch shoots down
    way = (-math.sin(yaw) * math.cos(pitch), math.sin(pitch), -math.cos(yaw) * math.cos(pitch))
    if row["reach"] < 0:
        raise ValueError(f"pass {row['n']}: a crosshair is due and the log has no reach")
    if end is None:
        end = [m + row[far] * d for m, d in zip(muzzle, way)]
    x, y, z = (sum(view[3 * i + j] * end[j] for j in range(3)) / 4096 + move[i] for i in range(3))
    return (ox / 65536 + h * x / z, oy / 65536 + h * y / z) if z > 0 else None


def off_line(at, one, two):
    """How far `at` is from the line between two places."""
    way = (two[0] - one[0], two[1] - one[1])
    long = way[0] ** 2 + way[1] ** 2
    t = min(1, max(0, ((at[0] - one[0]) * way[0] + (at[1] - one[1]) * way[1]) / long)) if long else 0
    return math.dist(at, (one[0] + t * way[0], one[1] + t * way[1]))


def told(source):
    """The pass a wrong picture shows, in the words of the rule."""
    if source is None:
        return "none"
    return " ".join(f"{k}={source[k]}" for k in ("n", "pad", "mouse", "stick", "pads", "aimed", "age", "by", "act", "fire", "yaw", "pitch", "locked", "reach", "graze", "slip", "foe"))


def judge(log):
    """Judges every picture; returns the pictures with what was expected. Raises on the first wrong one, with how many there are."""
    out, wrong = judged(log)
    if wrong:
        raise ValueError(told_wrong(out, wrong))
    return out


def judged(log):
    """Every picture with what was expected, and the wrong ones among them."""
    page, sent, hidden, wrong, out = {}, None, -1, [], []
    fire, old_act = 0, None
    age = TAIL + 1      # passes since he last aimed; TAIL + 1: longer ago than the stick's crosshair stays, or never
    for i, (kind, row) in enumerate(log):
        if kind == "P":
            able = shows(row["kind"], row["act"], row["anim"]) if row["main"] == 3 else False
            if row["main"] == 3 and row["pad"] and row["fire"] and not fire and not able and old_act == row["act"]:
                raise ValueError(f"pass {row['n']}: a shot started in action {row['act']:#x}, which has none in the table")
            fire, old_act = row["fire"], row["act"]
            if row["stick"] and not (row["pads"] and row["scheme"]):
                raise ValueError(f"pass {row['n']}: the stick looked without a gamepad or in scheme 1.0")
            row["aimed"] = bool(row["pad"] and (row["stick"] or row["act"] == STANCE or row["fire"]))
            age = TAIL + 1 if not row["scheme"] else 0 if row["aimed"] else min(age + 1, TAIL + 1)
            row["age"] = age
            row["by"] = "mouse" if row["mouse"] else "stick" if row["pads"] and age <= TAIL else ""
            sent = (i, row, row["main"] == 3 and row["pad"] and row["by"] and row["armed"] and able)
            if not sent[2]:
                hidden = i
        elif kind == "D":
            page[row["y"]] = sent
        else:
            able = shows(row["kind"], row["act"], row["anim"]) if row["main"] == 3 else False
            now = (able and row["armed"] and row["scheme"] and row["focus"] and not row["options"] and not row["skip"] and row["owner"] != 2)
            if not now:
                hidden = i
            at, source, aims = page.get(row["y"]) or (-1, None, False)
            due = bool(now and aims and at > hidden)
            spot = place(source) if due else None
            stop = due and source["stop"] is not None      # a target stopped the trace: the mark stands there, in the picture or outside it
            mark = place(source, end=source["stop"]) if stop else spot
            want, unsure = 0, False
            if mark is not None and not row["deep"] and (row["w"], row["h"]) == (320, 240):
                border = min(mark[0], 320 - mark[0], mark[1], 240 - mark[1])
                want, unsure = 4 * (border > 0), abs(border) <= EDGE or bool(row["black"])
                if source["foe"] and not stop and border <= EDGE:      # bent by a target, it ends before the place the map gives: that place outside the picture says nothing of it
                    want, unsure = 4, True
            got = (row["cx"] / 100 + 160, row["cy"] / 100 + 120)
            foe = bool(due and source["foe"])      # a target in the trace's way: where the mark stands, the map does not say
            off = math.dist(got, spot) if row["bars"] and spot and not foe else 0.0
            brushed = off > TOLERANCE and source["graze"] < source["slip"]
            slipped = brushed and off_line(got, spot, place(source, "graze") or spot) > TOLERANCE      # right only by the stretch behind the stop
            if brushed:
                off = off_line(got, place(source, "slip") or spot, place(source, "graze") or spot)
            seen = dict(row, want=want, spot=spot, at=got, off=off, unsure=unsure, source=source, brushed=brushed, slipped=slipped and off <= TOLERANCE, foe=foe, stop=bool(stop))
            out.append(seen)
            if row["spread"] or row["bars"] not in (0, 4) or (row["bars"] != want and not unsure) or off > TOLERANCE:
                wrong.append(seen)
    return out, wrong


def told_wrong(out, wrong):
    w = wrong[0]
    spot = "none" if w["spot"] is None else "(%.1f, %.1f)" % w["spot"]
    where = {}
    for x in wrong:
        where[f"{x['kind']}/{x['act']:#x}"] = where.get(f"{x['kind']}/{x['act']:#x}", 0) + 1
    return (f"{len(wrong)} of {len(out)} pictures wrong, first at pass {w['n']} vblank {w['vblank']}: {w['bars']} bars at "
            f"({w['at'][0]:.1f}, {w['at'][1]:.1f}), expected {w['want']} at {spot}; main={w['main']} kind={w['kind']} "
            f"act={w['act']:#x} anim={w['anim']:#x}; all by mode/action: {where}; its pass: {told(w['source'])}")


def twin(a, b):
    """The same memory on every pass and the same picture on every vblank."""
    for kind, key in (("P", "ram"), ("V", "rgb")):
        one, two = ([(r["n"], r[key]) for k, r in log if k == kind] for log in (a, b))
        for left, right in zip(one, two):
            if left != right:
                raise ValueError(f"twin: first {key} difference at pass {left[0]}")
        if len(one) != len(two):
            raise ValueError(f"twin: {len(one)} against {len(two)} {key} rows")


# --- what each case must have gone through, in pictures: a case that did not get there fails ---
def drawn(p):
    return p["bars"] == 4


def after(pics, test):
    """The crosshair was on a picture, then came the situation, then it was on one again."""
    first = next((i for i, p in enumerate(pics) if drawn(p)), len(pics))
    last = max((i for i, p in enumerate(pics) if i > first and test(p)), default=None)
    return last is not None and any(map(drawn, pics[last:]))


def acts(*which):
    return lambda p: p["main"] == 3 and p["kind"] == 1 and p["act"] in which


def unarmed(p):
    return p["main"] == 3 and not p["armed"]


def bare(test):
    return lambda pics: sum(map(test, pics)) > 0 and not any(drawn(p) for p in pics if test(p))


def shown(test):
    return lambda pics: any(drawn(p) for p in pics if test(p))


def moved_places(pics):
    """Twenty closed menus or more after which the first crosshair stood elsewhere than the last one before (20 pixels)."""
    far = 0
    before = None
    gap = False
    for i, p in enumerate(pics):
        if drawn(p):
            if gap and before and max(math.dist(before, q["at"]) for q in pics[i:i + 12] if drawn(q)) >= 20:
                far += 1
            before, gap = p["at"], False
        elif p["options"]:
            gap = True
    print("  menus closed with the crosshair elsewhere:", far)
    return far >= 15


HIT = {"thrown or hit: none": bare(acts(0xB, 0xC)), "getting up: none": bare(lambda p: acts(8)(p) and p["anim"] in GET_UP),
       "back after a hit": lambda pics: any(drawn(p) for p in pics[next(i for i, p in enumerate(pics) if acts(0xB, 0xC)(p)):])}
DEATH = {**HIT, "out of life, before GAME OVER: none": bare(lambda p: p["main"] == 3 and p["kind"] == 2), "GAME OVER: none": bare(lambda p: p["main"] == 9)}
TOWN = {"without a weapon: none": bare(lambda p: unarmed(p) and p["scheme"] and p["source"] and p["source"]["by"] != "" and p["source"]["pad"])}
LOAD = {"through a load": lambda pics: after(pics, lambda p: p["main"] in (1, 2))}


def menus(on):
    rng = random.Random(71237)
    s = "*pad title~Return .30 Return ?game scene~Z .60 Return .30 free~Z play~Z .40 *look:0,-60 .8 "
    for i in range(22):
        sign = 1 if i % 2 else -1
        s += f".{rng.randrange(6, 25)} =play{i} menu~Return .25 Up Up Up .12 Z ?options .{rng.randrange(20, 45)} =open{i} S ?menu .{rng.randrange(8, 30)} "
        s += f"play~Return *look:{sign * rng.randrange(60, 200)},{-sign * 120} .{rng.randrange(6, 14)} "
        if on and i == 20:
            s += "*scheme:0 .10 =old *scheme:1 .10 =new *look:1,0 .10 *stick:0,-20000 .10 =stick *stick:0,0 .6 *look:0,1 .10 "
    return s, [], {"Options open: none": bare(lambda p: p["options"]), "START open: none": bare(lambda p: p["main"] == 4),
                   "elsewhere after the menu": moved_places, "scheme 1.0: none": bare(lambda p: not p["scheme"])}


ROUTES = threading.Lock()


def route(name, cut=None, wait=(0, 0)):
    """A press file, or its presses before pass `cut`; wait=(P, N): those from pass P on come N passes later."""
    path = ROOT / f"config/pc_play_{name}.press"
    if cut is None:
        return ["--press-file", str(path)]
    short = ROOT / f"build/pc/join/{name}-{cut}{'-{}-{}'.format(*wait) if wait[1] else ''}.press"
    short.parent.mkdir(parents=True, exist_ok=True)
    lines = []
    for at, what in (x[5:].split(None, 1) for x in path.read_text().splitlines() if x.startswith("pass:")):
        if int(at) < cut:
            lines.append(f"pass:{int(at) + (wait[1] if int(at) >= wait[0] else 0)} {what}\n")
    with ROUTES:        # the case's runs start together: none may read the file half written, or lose it while it reads
        if not short.exists() or short.read_text() != "".join(lines):
            short.write_text("".join(lines))
    return ["--press-file", str(short)]


def death(on):
    return (".1347 *look:1,0 .30 =aim !aim ?hit .3 =hit !hit ?stand .12 =stand !stand ?main9 .60 =over", route("death"), DEATH)


def scene(on, skip=True):
    s = "*pad title~Return .30 Return ?game scene~Z .160 *look:3,0 .20 =scene !scene "
    s += "Return .30 =fade !fade " if skip else ""
    # the scene ends in a load: the mouse is free there and what it is moved looks nowhere (m7-titlemouse20a), so the look that shows the crosshair
    # before the text waits until he is in hand (?hand: six passes of play)
    s += "free~Z .30 ?hand .4 *look:2,-20 .8 =free !free text~Up =text !text .10 *look:2,10 .30 =boxed @8~A:140 play~Right,Z .20 =play "
    s += "*focus:0 .12 =away *look:40,40 .6 *focus:1 .12 =back *look:3,0 .12 =again"
    need = {"scene: none": bare(lambda p: p["main"] == 3 and p["scene"] and p["owner"] != 2), "after the scene": lambda pics: any(
                drawn(p) for p in pics[max(i for i, p in enumerate(pics) if p["scene"]):]),
            "text box": lambda pics: after(pics, lambda p: p["window"] and p["main"] == 3 and not p["scene"]),
            "no focus: none": bare(lambda p: not p["focus"]), "back with the focus": lambda pics: after(pics, lambda p: not p["focus"])}
    if skip:
        need["opening: no prompt"] = lambda pics: bool(pics) and not any(p["skip"] for p in pics)
    return s, ["--option", f"game.skip_cutscenes={'on' if skip else 'off'}"], need


def scene_prompt(on):
    """Keep the opening walk and focus checks in scene(). The scene after the boss still takes Start for the prompt."""
    s = "*pad .13700 " + ("*scheme:1 " if on else "") + "*look:3,0 ?scene .20 Return .30 =prompt !prompt .20 Z:120 ?free .30 ?hand *look:3,0 .20"
    return s, route("kattelox", 13700) + ["--option", "game.skip_cutscenes=on"], {
        "Skip prompt: none": bare(lambda p: p["skip"] and p["scene"] and p["scheme"])}


def moves(on):
    s = ("*pad .1400 *look:1,0 .6 +2 .16 =stance +2+1 .50 =lock !lock +2 .10 - .10 +Down .8 +Down+X .20 =turned - .20 +Left .8 +Left+X .20 - .20 +Right .8 +Right+X .12 - .20 "
         "Z:12 .40 +Up .6 +Up+Z .20 +Up .20 - .20 +X+Left .20 - .16 +A .20 - .20 *skates +X .60 =skate +X+Up .30 - .60 =end0")
    return s, route("death", 1395), {
        "locked on": shown(lambda p: acts(0xE)(p) and p["source"] is not None and p["source"]["locked"]), "aim stance": shown(acts(0xE)),
        "quick turn": shown(acts(5)), "jump": shown(acts(7)), "walk or run": shown(acts(1, 2)), "skates: none": bare(acts(3)),
        "back after the skates": lambda pics: after(pics, acts(3))}


def boss(on):
    """A boss: the first ruin's, in the middle of its fight (the Kattelox route's presses before pass 11000; it dies near pass 13930 there). The route was
    recorded in scheme 1.0, so 2.0 comes at the place. Then the stance with the lock-on, shots at it, a look up and to the sides, a walk and a jump."""
    s = (".11005 " + ("*scheme:1 " if on else "") + "*look:1,0 .10 =room !room +2 .16 +2+1 .50 =lock !lock +2+A .40 =fire !fire - .20 *look:0,-30 .8 A:6 .30 "
         "+Up .30 - .10 *look:40,0 .10 +A .40 - .40 +Left .20 +Left+Z .20 - .30 *look:-40,10 .10 +2 .30 +2+A .30 - .40 =end")
    return s, route("kattelox", 11000), {
        "in the fight, the pad read": shown(src(lambda s: s["pad"])), "the aim stance": shown(acts(0xE)),
        "the boss in the shot's way, marked": lambda pics: any(drawn(p) for p in pics if p["foe"]),
        "walking in the fight": shown(acts(1, 2))}


def dice(seed):
    def case(on):
        rng = random.Random(seed)
        s = "*pad .1400 *look:1,0 .4 "
        for _ in range(260):
            keys = "+".join(rng.sample(["Up", "Down", "Left", "Right", "Z", "A", "X", "1", "2", "S"], rng.choice((1, 1, 2, 2, 3))))
            s += f"{keys}:{rng.randrange(1, 24)} "
            s += rng.choice(("", "", f"*look:{rng.randrange(-90, 91)},{rng.randrange(-60, 61)} "))
            if rng.random() < .05:
                s += f"*stick:{rng.randrange(-20000, 20000)},0 .4 *stick:0,0 .3 *look:1,1 "
            if rng.random() < .04:
                s += f"*focus:0 .{rng.randrange(1, 9)} *focus:1 "
        return s, route("death", 1395), {"crosshair": shown(lambda p: True), "actions": lambda pics: len({p["act"] for p in pics if p["main"] == 3 and p["n"] > 1400}) >= 6}
    return case


def area(on):
    # both sides have weapons (the game sets them again after the load; before the door they are staged).
    # he waits before the door with the crosshair up: opening it takes the pad from him three passes after the press
    return (".3966 " + ("*scheme:1 " if on else "") + "*arm:1 *look:1,0 .12 =door !door ?main2 ?play *look:3,-3 .20 =there !there",
            route("area2", 4000, (3966, 24)), LOAD)


def stage(on):
    return ".32646 " + ("*scheme:1 " if on else "") + "*arm:1 *look:1,0 .1 ?main1 ?stage4 .40 *look:3,-3 .20 =bare !bare *arm:1 .20 =city !city", route("stage4"), {**LOAD, **TOWN}


# --- the right stick's crosshair (the definition's THE STICK) ---
HOLD = "*stick:0,-8300"     # just out of the dead zone of 8000: he aims, and the pitch moves one unit in about 95 passes


def src(test):
    """A picture's test by the pass it shows: the P row the judge took its place and its rule from."""
    return lambda p: p["source"] is not None and p["main"] == 3 and p["source"]["main"] == 3 and bool(test(p["source"]))


def stick_due(s):
    return s["by"] == "stick"


def walks_only(s):
    """The pad is read, a gamepad is there, the mouse does not look, he walks or runs and has not aimed for longer than the tail."""
    return s["pad"] and s["pads"] and s["scheme"] and not s["mouse"] and s["age"] > TAIL and s["act"] in (1, 2) and s["armed"]


STICK = {"stick held: shown": shown(src(lambda s: stick_due(s) and s["stick"])),
         "aim stance, stick at rest: shown": shown(src(lambda s: stick_due(s) and s["act"] == STANCE and not s["stick"])),
         "firing, stick at rest, no stance: shown": shown(src(lambda s: stick_due(s) and s["fire"] and not s["stick"] and s["act"] != STANCE)),
         "the second after: shown": shown(src(lambda s: stick_due(s) and not s["aimed"] and s["age"] >= TAIL - 2)),
         "only walking: none": bare(src(walks_only)),
         "standing, long after: none": bare(src(lambda s: s["pad"] and s["pads"] and not s["mouse"] and s["age"] > TAIL and s["act"] == 0 and s["armed"])),
         "the mouse again: shown while he walks": shown(src(lambda s: s["mouse"] and s["age"] > TAIL and s["act"] in (1, 2))),
         "the stick after the mouse: none while he walks": lambda pics: after(pics, src(lambda s: s["mouse"])) and bare(src(walks_only))(
             pics[max(i for i, p in enumerate(pics) if src(lambda s: s["mouse"])(p)):]),
         "START opened in the tail: none in it": bare(lambda p: p["main"] == 4),
         "aimed up and down": lambda pics: {-1, 1} <= {(p["source"]["pitch"] > 40) - (p["source"]["pitch"] < -40) for p in pics if drawn(p) and src(stick_due)(p)}}


def stick(on):
    """The tour of the rule: nothing has looked yet and he walks; the stick; its tail; walking and jumping after it; the stance; a shot and a burst;
    up and down; the mouse and back; just out of the dead zone and just inside it; START within the tail and the stick moved in the menu (he has not
    aimed by that: none after it); no focus."""
    s = ("*pad .1400 *stick:0,0 .40 =rest +Up .40 =walk !walk - .10 "
         "*stick:20000,0 .12 =held !held *stick:0,0 .20 =tail !tail .40 =gone !gone +Up .30 +Up+Z .20 - .30 =walked "
         "+2 .30 =stance !stance - .50 =unstance A:6 .10 =shot !shot .50 =shotgone +A .60 =burst !burst - .50 +Up .20 - "
         "*stick:0,-20000 .8 *stick:0,0 .4 +Up .20 =up !up - .40 *stick:0,20000 .16 *stick:0,0 .10 =down !down .50 "
         "*look:5,0 .10 +Up .60 =mouse !mouse - *stick:-20000,0 .6 *stick:0,0 .12 =back +Up .60 =backwalk !backwalk - "
         "*stick:9000,0 .40 =slight *stick:0,0 .50 *stick:7000,0 .40 =dead *stick:0,0 .10 "
         "*stick:20000,0 .6 *stick:0,0 .5 menu~Return .10 *stick:20000,0 .20 *stick:0,0 .20 play~Return .30 =aftermenu +2 .10 - .4 *focus:0 .10 =away *focus:1 .30 =focus "
         "A:6 .10 +Up .50 - .10 =end")
    return s, route("death", 1395), STICK


def no_pad(on):
    """The keyboard alone, no gamepad: the stance and shots show nothing; the mouse's rule is the only one."""
    s = ".1400 2:30 .20 A:6 .30 +A .40 - .20 +Up .30 - =bare !bare *look:4,0 .10 2:30 .20 +Up .40 - =mouse !mouse"
    return s, route("death", 1395), {
        "no gamepad, stance or shots: none": bare(src(lambda s: not s["pads"] and not s["mouse"] and s["pad"] and (s["act"] == STANCE or s["fire"]))),
        "the mouse: shown": shown(src(lambda s: not s["pads"] and s["mouse"]))}


def held(case, drop=(), **more):
    """A mouse case played with the stick: a gamepad from the start, the stick held just out of its dead zone where the mouse first moved (so he aims
    in every pass that reads the pad) and put there again wherever the mouse moved later; the case's own needs but those named, and `more`."""
    def play(on):
        script, args, need = case(on)
        words, first = [], True
        for word in script.split():
            if word.startswith("*look:"):
                word, first = HOLD, False
            words.append(word)
        if first:
            raise ValueError("no look to hold the stick at")
        if "*pad" not in words:
            words.insert(0, "*pad")
        return " ".join(words) + " ", args, {**{k: v for k, v in need.items() if k not in drop}, **more,
                                             "by the stick": shown(src(stick_due)), "never by the mouse": lambda pics: not any(src(lambda s: s["mouse"])(p) for p in pics)}
    return play


def stick_dice(seed):
    def case(on):
        rng = random.Random(seed)
        s = "*pad *questions .1400 "
        for _ in range(240):
            keys = "+".join(rng.sample(["Up", "Down", "Left", "Right", "Z", "A", "X", "1", "2", "S"], rng.choice((1, 1, 1, 2, 2, 3))))
            s += f"{keys}:{rng.randrange(1, 24)} "
            roll = rng.random()
            if roll < .30:      # a push of the stick of any length, also one pass, also inside the dead zone
                s += f"*stick:{rng.choice((0, 7000, 9000, 20000, 32767)) * rng.choice((-1, 1))},{rng.choice((0, 0, 7000, 12000, 30000)) * rng.choice((-1, 1))} "
                s += f".{rng.randrange(0, 12)} *stick:0,0 "
            elif roll < .50:    # nothing for longer or shorter than the tail
                s += f".{rng.randrange(20, 45)} "
            elif roll < .55:
                s += f"*look:{rng.randrange(-90, 91)},{rng.randrange(-60, 61)} .{rng.randrange(1, 40)} *stick:0,{rng.choice((-9000, 9000))} .2 *stick:0,0 "
            elif roll < .59:
                s += f"*focus:0 .{rng.randrange(1, 9)} *focus:1 "
            elif roll < .62:
                # START by its button alone, opened and closed: no state is waited for, because START does not open over a text he walked into and
                # not every text ends at a button (the run would end there, exit 7). Where the first press opened nothing the second may: the keys
                # that follow are then pressed in START, which is a menu like the others (a Quit question is answered: *questions)
                s += f"Return:4 .{rng.randrange(4, 50)} Return:4 .20 "
        return s, route("death", 1395), {
            "by the stick": shown(src(stick_due)), "only walking: none": bare(src(walks_only)),
            "the tail's last pass and the first after it": lambda pics: {TAIL, TAIL + 1} <= {p["source"]["age"] for p in pics if src(lambda s: s["pads"] and not s["mouse"])(p)},
            "actions": lambda pics: len({p["act"] for p in pics if p["main"] == 3 and p["n"] > 1400}) >= 6}
    return case


# --- the places a player reaches right after aiming with the stick, each really opened (m7-padcross20afix1). The game's own state says so in every
# picture's row: its main state (7 the stage's map, 6 the save screen, 4 START), the text command that waits for an answer, the title's demo ---
def fresh(pics, place):
    """The pictures after the last one of `place` whose passes come before he aims again: what the visit itself left of the stick's second."""
    out, since = [], False
    for p in pics:
        if place(p):
            since = True
        elif since and p["source"] is not None and p["source"]["main"] == 3 and p["source"]["aimed"]:
            since = False
        if since and not place(p):
            out.append(p)
    return out


def visits(pics, place):
    """How often the place came up."""
    return sum(place(p) and not place(q) for q, p in zip([{"main": 0, "list": 0, "demo": 0, "window": 0}] + pics, pics))


def opened(place, pictures, times=1):
    """The place was really open: so many pictures of it, in so many visits, and none of them with a crosshair."""
    return lambda pics: sum(map(place, pics)) >= pictures and visits(pics, place) >= times and not any(drawn(p) for p in pics if place(p))


def anew(pics, place):
    """After the place: a picture of a pass past the stick's second, without the mark, and a later one with the mark by the stick. So the second
    had run out and he had to aim again; a mark that only went on from before the visit does not count."""
    been = gone = False
    for p in pics:
        been = been or place(p)
        gone = gone or been and not drawn(p) and src(lambda s: s["pad"] and s["pads"] and not s["mouse"] and s["age"] > TAIL)(p)
        if gone and drawn(p) and src(stick_due)(p):
            return True
    return False


def chart(on):
    """The stage's map, SELECT in play (the game's main state 7; START has no map page: src/main/game_states.c Game_play_state). He aims and opens it
    at once and closes it at once: the rest of the stick's second is on the pictures after it. He aims, opens it and looks at it for longer than the
    second, the stick moved in it: none after it until he aims again. Out of the stance; then START the same way."""
    s = ("*pad .1400 *stick:0,0 .40 *stick:20000,0 .12 =aim !aim *stick:0,0 .2 ?play Right_Shift:3 ?main7 =map !map .2 Right_Shift:3 ?play .40 =short "
         "*stick:20000,0 .12 *stick:0,0 .3 main7~Right_Shift .30 *stick:0,20000 .30 =long !long *stick:0,0 .10 play~Right_Shift .60 =after !after "
         "+2 .20 =stance - .2 main7~Right_Shift .4 Right_Shift:3 ?play .50 =third "
         "*stick:0,-20000 .10 *stick:0,0 .40 *stick:20000,0 .8 *stick:0,0 .2 Return:3 ?main4 .50 play~Return .40 =start +Up .40 - .10 =end")
    return s, route("death", 1395), CHART


IN_MAP = lambda p: p["main"] == 7       # noqa: E731
CHART = {
    "the map really open, none in it": opened(IN_MAP, 60, 3),
    "back from the map inside the stick's second: shown": lambda pics: any(drawn(p) and src(lambda s: stick_due(s) and not s["aimed"])(p) for p in fresh(pics, IN_MAP)),
    "back from the map after the second: none": lambda pics: bare(src(lambda s: s["pad"] and s["pads"] and not s["mouse"] and s["age"] > TAIL and s["armed"]))(fresh(pics, IN_MAP)),
    "aimed again after the map: shown": lambda pics: anew(pics, IN_MAP),
    "START after it: none in it": bare(lambda p: p["main"] == 4), "by the stick": shown(src(stick_due)),
    "never by the mouse": lambda pics: not any(src(lambda s: s["mouse"])(p) for p in pics)}


def chart_dice(seed):
    """The map with random input: twelve times he pushes the stick any way for any time, lets it go or holds it, opens the map at once or late,
    stays in it for less or more than the stick's second (the stick moved in it or not) and closes it. Every picture is judged by the rule; the
    map was open twelve times, and both ways back from it came up."""
    def case(on):
        rng = random.Random(seed)
        s = "*pad .1400 *stick:0,0 .40 "
        kinds = ["short"] * 3 + ["long"] * 3 + ["any"] * 6      # both ways back come up in every seed (seed 1 of the first form had no short one)
        rng.shuffle(kinds)
        for kind in kinds:
            x, y = (rng.choice((0, 7000, 9000, 20000, 32767)) * rng.choice((-1, 1)), rng.choice((0, 0, 7000, 12000, 30000)) * rng.choice((-1, 1)))
            if kind == "short":     # let go, the map at once and for a moment: the rest of the second is left after it
                s += (f"*stick:{x if abs(x) >= 20000 else 20000},{y} .{rng.randrange(6, 14)} *stick:0,0 .{rng.choice((1, 2))} ?play Right_Shift:3 ?main7 "
                      f".{rng.choice((1, 2, 4))} Right_Shift:3 ?play .{rng.choice((35, 45))} ")
                continue
            if kind == "long":      # the map for longer than the second, then in hand without the stick
                s += f"*stick:{x or 20000},{y} .{rng.randrange(1, 14)} *stick:0,0 .2 main7~Right_Shift .{rng.choice((32, 45, 70))} "
                if rng.random() < .5:
                    s += f"*stick:{rng.choice((-20000, 0, 20000))},{rng.choice((-20000, 20000))} .{rng.randrange(1, 20)} "
                s += f"*stick:0,0 .2 play~Right_Shift .{rng.randrange(10, 50)} "
                continue
            s += f"*stick:{x or 20000},{y} .{rng.randrange(1, 14)} "
            held = rng.random() < .4
            s += "" if held else f"*stick:0,0 .{rng.choice((0, 1, 2, 3, 10, 28, 29, 30, 31, 40))} "
            s += f"main7~Right_Shift .{rng.choice((1, 2, 5, 20, 27, 28, 29, 30, 31, 32, 45, 70))} "
            if rng.random() < .5:
                s += f"*stick:{rng.choice((-20000, 0, 20000))},{rng.choice((-20000, 20000))} .{rng.randrange(1, 20)} "
            s += ("" if rng.random() < .3 else "*stick:0,0 .2 ") + f"play~Right_Shift .{rng.randrange(1, 50)} *stick:0,0 .{rng.choice((2, 35))} "
        return s + "=end", route("death", 1395), {
            "the map twelve times, none in it": opened(IN_MAP, 100, 12),
            "back from the map inside the stick's second: shown": CHART["back from the map inside the stick's second: shown"],
            "back from the map after the second: none": lambda pics: any(not drawn(p) and src(lambda s: s["pad"] and s["pads"] and not s["mouse"] and s["age"] > TAIL and s["armed"])(p)
                                                                         for p in fresh(pics, IN_MAP)),
            "by the stick": shown(src(stick_due)), "never by the mouse": CHART["never by the mouse"]}
    return case


def saving(on):
    """The save screen (the game's main state 6), from START with "Save anywhere" on: he aims, opens it within the stick's second, moves the stick
    in it and leaves it; none in it, none after it until he aims again."""
    s = ("*pad .1400 *stick:0,0 .40 *stick:20000,0 .12 =aim *stick:0,0 .3 menu~Return .25 Up Up Up .12 Z ?main6 .30 =save !save *stick:0,20000 .40 *stick:0,0 .4 "
         "S .60 play~S,Return .50 =back !back *stick:20000,0 .12 *stick:0,0 .40 =again +Up .40 - .10 =end")
    place = lambda p: p["main"] == 6
    return s, route("death", 1395) + ["--option", "game.save_anywhere=on"], {
        "the save screen really open, none in it": opened(place, 60),
        "back from the save screen after the second: none": lambda pics: len(fresh(pics, place)) > 0 and not any(map(drawn, fresh(pics, place))),
        "aimed again after it: shown": lambda pics: after(pics, place), "START: none in it": bare(lambda p: p["main"] == 4),
        "by the stick": shown(src(stick_due)), "never by the mouse": lambda pics: not any(src(lambda s: s["mouse"])(p) for p in pics)}


CITY = []       # the card of the City Hall save (tools/pc/lock_aim.py city_card), made once by main() for the cases of CARD


def city(passes):
    """Continue from the City Hall card, then the recorded walk into the Junk Shop (config/pc_play_road_stage10_shop.press) up to pass `passes`;
    0: the Continue's own presses alone."""
    if not CITY:
        raise ValueError("no card: these cases run from main(), which makes it")
    lines = (ROOT / "config/pc_play_road_stage10_shop.press").read_text().splitlines(True)
    cut = ROOT / f"build/pc/join/city-{passes}.press"
    text = "".join(x for x in lines if x.startswith("cd:") or x.startswith("pass:") and int(x[5:].split()[0]) < passes)
    with ROUTES:
        cut.parent.mkdir(parents=True, exist_ok=True)
        if not cut.exists() or cut.read_text() != text:
            cut.write_text(text)
    return ["--press-file", str(cut), "--card1", str(CITY[0]), "--card1-scratch"]


def said(pics):
    """The text commands that waited for an answer, for the report."""
    ops = sorted({p["list"] for p in pics if p["list"]})
    print("  lists of answers up in play, by their text command:", " ".join(f"{op:#x}:{sum(p['list'] == op for p in pics)}" for op in ops) or "none")
    return len(ops) > 0


SPOIL = {}      # case: a planted fault of the case's own script (FAULTS, SCRIPT), for the run that must go red
IN_TEXT = lambda p: p["main"] == 3 and p["window"]       # noqa: E731


def live_entry(pics):
    """A text opened while the stick's second was running (m7-padcross20afix2): the last picture before the text has the crosshair by the stick,
    the pass the text's first picture shows is no more than TAIL passes after the last one he aimed in, and that first picture has no crosshair.
    Every opening of a text is printed; not one such opening is a failure, and so is a crosshair on the first picture of one."""
    live = []
    for before, first in zip(pics, pics[1:]):
        if not IN_TEXT(first) or IN_TEXT(before):
            continue
        was, now = before["source"], first["source"]
        marked = drawn(before) and src(stick_due)(before)
        running = now is not None and bool(now["pads"] and now["scheme"]) and not now["mouse"] and now["age"] <= TAIL
        print(f"  a text opens at vblank {first['vblank']}: the picture before it (pass {was['n'] if was else 'none'}) has "
              f"{'the crosshair by the stick' if marked else 'no crosshair by the stick'} ({before['bars']} bars); the text's first picture shows pass "
              f"{now['n'] if now else 'none'}, {now['age'] if now else 'no'} passes after the last one he aimed in (the second: {TAIL}), with {first['bars']} bars; "
              f"he stands at x={now['x'] if now else '?'} z={now['z'] if now else '?'} yaw={now['yaw'] if now else '?'}")
        if marked and running:
            live.append(first)
    print(f"  texts opened with the stick's second running: {len(live)}, of these with a crosshair on the first picture: {sum(map(drawn, live))}")
    return len(live) > 0 and not any(map(drawn, live))


def shop(on):
    """Continue, the recorded walk into the Junk Shop (scheme 1.0, as it was recorded). In the shop, in hand, before the recording's step to the
    counter (UP at pass 7500) and its word to the shopkeeper (CIRCLE at 7512): scheme 2.0, the buster in his hand and the right stick pushed up
    and let go, so the stick's second is running as the first text comes up. The stick goes up, not sideways: a look to the side turns him
    (src/pc/features/aim/aim.c pc_aim_player_input adds it to his heading), a look up moves the pitch of his shots alone, and of the pad's
    buttons scheme 2.0 takes only the two turn buttons away, which the recording does not press there: UP and CIRCLE walk him to the counter and
    speak as in 1.0. Then, as in m7-padcross20afix1: the stick moved inside the open text and held through the lists of the shop (what to do,
    what to buy, the questions) and START's pages (the recording equips what it bought), and still held when he is in hand again."""
    two = "*scheme:1 .2 " if on else ""
    fault = SPOIL.get("stick_shop")
    aim = "*stick:0,-20000 .8 =aim !aim *stick:0,0 ?text =opened .3 "
    if fault == "the stick only in the open text":      # m7-padcross20afix1's order, which its review refused: 2.0 and the stick once a text is open
        aim, two = "?text " + two, ""
    s = (f"*pad .7478 ?play =shop {two}*arm:1 {aim}*stick:20000,0 .6 =text !text ?choice .10 =choice !choice ?main4 .30 =start !start ?play *arm:1 .12 =back !back "
         "*stick:0,0 .50 =gone *stick:0,20000 .10 *stick:0,0 .40 =end")
    if fault == "the mouse looks":
        s += " *look:3,0 .6 =mouse"
    talk = lambda p: IN_TEXT(p) and not p["list"]
    answers = lambda p: p["main"] == 3 and p["list"] != 0
    return s, city(10740), {
        "a text up: none": opened(talk, 30),
        "into the text with the stick's second running: shown before it, none on its first picture": live_entry,
        "a list of answers up (the shop's, a question's): none": lambda pics: said(pics) and opened(answers, 30)(pics),
        "START after the shop: none": opened(lambda p: p["main"] == 4, 30),
        "back in hand after the shop, the stick held: shown": lambda pics: any(
            drawn(p) and src(stick_due)(p) for p in pics[max((i for i, p in enumerate(pics) if p["main"] == 4 or answers(p)), default=len(pics)):]),
        "never by the mouse": lambda pics: not any(src(lambda s: s["mouse"])(p) for p in pics)}


def resume(on):
    """Continue: the stick held from the title on, through the card's list and the load; shown from the first pass that reads the pad for him
    with a weapon (in the town the buster is put into his hand: *arm), none before."""
    s = "*pad *stick:0,-8300 ?game =game ?play .30 =in !in *arm:1 .40 =armed !armed +Up .30 - *stick:0,0 .50 =gone =end"
    if SPOIL.get("stick_continue") == "the mouse looks":
        s += " *look:3,0 .6 =mouse"
    return s, city(0), {
        "in hand after Continue, no weapon yet: none": bare(lambda p: unarmed(p) and src(lambda s: s["pad"] and s["stick"])(p)),
        "with the buster: shown": shown(src(lambda s: stick_due(s) and s["stick"] and s["armed"])),
        "never by the mouse": lambda pics: not any(src(lambda s: s["mouse"])(p) for p in pics)}


DEMO_STAGE = 7      # STAGE_ATTRACT_DEMO, the stage Title_toggle_stage (src/main/game.c) chooses beside the title's own, 1


def demo(on):
    """The title's demo: nobody presses anything, the stick is held from the start; PRESS START gives way to the demo and comes back. The demo's
    pictures are those the title shows in its other stage's turn while the game plays the demo's stage (the P row's stage, 7): at least 200,
    and none with a crosshair. Whatever the rule gives for each picture is judged like everywhere."""
    def mine(pics):
        return [p for p in pics if p["demo"] and p["main"] == 3 and p["source"] is not None and p["source"]["stage"] == DEMO_STAGE]

    def played(pics):
        turn = [p for p in pics if p["demo"] and p["main"] == 3]
        print(f"  the title's demo: {len(mine(pics))} pictures in play in stage {DEMO_STAGE} (the title's other turn: {len(turn)} pictures, in the stages "
              f"{sorted({p['source']['stage'] for p in turn if p['source'] is not None})}), the pad read for him in {sum(src(lambda s: s['pad'])(p) for p in mine(pics))}, "
              f"the stick looking in {sum(src(lambda s: s['stick'])(p) for p in mine(pics))}, with crosshair {sum(map(drawn, mine(pics)))}; "
              f"24-bit pictures (a film) in the whole run: {sum(p['deep'] for p in pics)}")
        return len(mine(pics)) >= 200
    return "*pad *stick:0,-8300 ?front =press ?demo .300 =demo !demo ?front .20 =again", [], {
        "the demo played": played, "the demo's pictures: none": lambda pics: not any(map(drawn, mine(pics)))}


class Cases(dict):
    """The named cases, and randomN / stick_randomN / stick_map_randomN for any N: the random scripts of another seed."""
    def __missing__(self, name):
        chart_seed = re.fullmatch(r"stick_map_random(\d+)", name)
        if chart_seed:
            return chart_dice(int(chart_seed[1]))
        seed = re.fullmatch(r"(stick_)?random(\d+)", name)
        if not seed:
            raise KeyError(name)
        return stick_dice(int(seed[2]) + 10) if seed[1] else dice(int(seed[2]))


BACK = {"back after Options": lambda pics: after(pics, lambda p: p["options"])}
CASES = Cases({"stick": stick, "no_pad": no_pad, "stick_menus": held(menus, drop=("elsewhere after the menu",), **BACK), "stick_death": held(death),
         "scene_prompt": scene_prompt, "stick_scene_prompt": held(scene_prompt),
         "stick_scene": held(scene), "stick_scene_seen": held(lambda on: scene(on, False)), "stick_moves": held(moves), "stick_area": held(area),
         "stick_stage": held(stage), "stick_boss": held(boss), "stick_random1": stick_dice(11), "stick_random2": stick_dice(12), "stick_random3": stick_dice(13),
         "menus": menus, "death": death, "scene": scene, "scene_seen": lambda on: scene(on, False), "moves": moves, "area": area, "stage": stage, "boss": boss,
         "random1": dice(1), "random2": dice(2), "random3": dice(3), "corner": dice(4102),      # corner: in a jump the shot's way is blocked, free and blocked again within one step
         "stick_map": chart, "stick_save": saving, "stick_shop": shop, "stick_continue": resume, "stick_demo": demo,
         "brush": dice(31)})        # brush: he stands at a wall and fires along it; the mark gets past a place where the whole units of the probe's way are stopped (SLIP)
CARD = ("stick_shop", "stick_continue")      # Continue from the City Hall card
LATE_ON = ("area", "stage", "boss", "stick_area", "stick_stage", "stick_boss", "stick_shop", "scene_prompt", "stick_scene_prompt")      # the routes were recorded in scheme 1.0: 2.0 comes at the place itself

FRONT, MARK = "src/pc/game/frontend.c", "src/pc/features/aim/crosshair.c"
NO_SHOT = "static int no_shot_for_long(void) {\n    const PL_WORK *pl = (const PL_WORK *)Player_work;\n"
DROP = "    pc_crosshair_clear();\n    sight[0].count = sight[1].count = 0;\n"
CLEAR = "void pc_crosshair_clear(void) {\n    memset(marks, 0, sizeof(marks));"
LOST = "    if (!aim.shown) {\n        memset(marks, 0, sizeof(marks));"
AIM, INPUT = "src/pc/features/aim/aim.c", "src/pc/features/input/input.c"
SHOWN = "(pc_input_look_mouse() || (pc_input_stick_there() && aim_age <= STICK_TAIL))"
# The planted faults of the shop, Continue and the demo (m7-padcross20afix2). SCRIPT: not a file but the case's own script (SPOIL).
SCRIPT = "the case's script"
WALK = "config/pc_play_road_stage10_shop.press"
# the recording's presses from the first one after its word to the shopkeeper (CIRCLE at pass 7512) to the cut of the case's walk (city(10740))
AFTER_TALK = "".join(x for x in (ROOT / WALK).read_text().splitlines(True) if x.startswith("pass:") and 7512 < int(x[5:].split()[0]) < 10740)
LAYER = "static const PcOverlay *crosshair_layer(void) {\n    static PcOverlay between;\n    const PcDisplayArea *area = &shown_area;\n\n"
# what is up, by the game's text windows: 0 none, 1 a text, 2 a text command that waits for an answer (the list of src/pc/features/skip)
WINDOWS = ('#include "mojislot.h"\n#include "ps1ptr.h"\nextern MojiSlot Moji_work[];\nstatic int fault_window(void) {\n    int up = 0;\n\n'
           "    for (int i = 0; i < 5; i++) {\n        int op;\n\n        if (!(Moji_work[i].flags >> 31)) continue;\n        if (up == 0) up = 1;\n"
           "        op = Moji_work[i].w6C != 0 ? *PS1_P(u8, Moji_work[i].w6C) : 0;\n        for (int k = 0; k < pc_skip_wait_count; k++) {\n"
           "            if (op != 0 && pc_skip_waits[k].press && pc_skip_waits[k].op == op) up = 2;\n        }\n    }\n    return up;\n}\n\n")
# the window's layer gives a mark in the middle of the picture while the condition holds ({0}: sets `since`, {1}: the condition)
MARK_IF = ("    {{\n        extern s8 Game_work[];\n        static int since;\n\n        {0}\n        if ({1}) {{\n"
           "            pc_overlay_clear(&sight[0], NULL);\n            pc_crosshair_mark(&sight[0], (PcOverlayPlace){{PC_OVERLAY_CENTRE, 0, 0}});\n"
           "            return &sight[0];\n        }}\n    }}\n")
FAULTS = {
    # the right stick's crosshair: each breaks one word of its rule
    "stick always": ("stick", [(AIM, SHOWN, "(pc_input_look_mouse() || pc_input_stick_there())")]),
    "stick never": ("stick", [(AIM, SHOWN, "pc_input_look_mouse()")]),      # the program before m7-padcross20a
    "tail short": ("stick", [(AIM, "#define STICK_TAIL 30 ", "#define STICK_TAIL 29 ")]),
    "tail long": ("stick", [(AIM, "#define STICK_TAIL 30 ", "#define STICK_TAIL 31 ")]),
    "no stance": ("stick", [(AIM, "pc_input_look_stick() || player->f09 == ACT_AIM_STANCE || ", "pc_input_look_stick() || ")]),
    "no shot": ("stick", [(AIM, " || (player->f174 & WEAPON_ACTION) != 0);", ");")]),
    "no stick": ("stick", [(AIM, "(pc_input_look_stick() || player->f09", "(player->f09")]),
    "clock stops": ("stick", [(AIM, "    else if (aim_age <= STICK_TAIL) aim_age++;", "    else if (used && aim_age <= STICK_TAIL) aim_age++;")]),
    "scheme keeps it": ("stick_menus", [(AIM, "    player = NULL;\n    aim_age = STICK_TAIL + 1;\n", "    player = NULL;\n")]),
    "boss: stick never": ("stick_boss", [(AIM, SHOWN, "pc_input_look_mouse()")]),
    # the pass after the scheme came on in the middle of a shot (the boss cases) is one he aimed in: its picture has the mark
    "first pass late": ("stick_boss", [(AIM, "    if (aimed()) aim_age = 0;", "    if (in_play && aimed()) aim_age = 0;")]),
    # the stage's map (m7-padcross20afix1): the stick's second must run out while he reads it, nothing may be drawn over it, and a run
    # that never gets the map open is no pass (NAVIGATION: the player waits for the game's main state 7 and gives up, exit 7)
    "map: the clock stops in it": ("stick_map", [(AIM, "    else if (aim_age <= STICK_TAIL) aim_age++;",
                                                  "    else if (aim_age <= STICK_TAIL) {\n        extern s8 Game_work[];\n        if (Game_work[0] != 7) aim_age++;\n    }")]),
    # the window's layer gives a mark while the map is up. (The rule alone told "in play" in the map, aim.c `in_play = used || Game_work[0] == 7`,
    # stayed green in MJS 261226-111238-95f58f: more than the rule's word hides it there.)
    "map: shown in it": ("stick_map", [(FRONT, "    const PcDisplayArea *area = &shown_area;\n\n    if (!pc_aim_on() ||",
                                        "    const PcDisplayArea *area = &shown_area;\n\n    {\n        extern s8 Game_work[];\n        if (pc_aim_on() && Game_work[0] == 7) {\n"
                                        "            pc_overlay_clear(&sight[0], NULL);\n            pc_crosshair_mark(&sight[0], (PcOverlayPlace){PC_OVERLAY_CENTRE, 0, 0});\n"
                                        "            return &sight[0];\n        }\n    }\n    if (!pc_aim_on() ||")], "main=7"),
    "map: never opens": ("stick_map", [("src/main/game_states.c", "                if (Map_overlay_flags != 0) {", "                if (0) {")]),
    # the save screen: for 250 passes of play (main state 3) after the game's main state 6 the stick's second does not run out, so the mark is
    # there when he is back in play although he aimed long before; and the window's layer gives a mark while the save screen is up. (He comes back from the save screen
    # into START, where the second runs out with the sound game's own counts: four faults that only stopped or restarted the clock at the save
    # screen stayed green, MJS 261226-120130-50b3e0, 261226-130123-759dad, 261226-143040-b21739, 261226-145532-743a07; the trace of the last,
    # 261226-154228-9704b2, has the restart at pass 1661 and the age past the second at 1730, before the case's mark `back` in play at 1788. This one lasts into play.)
    "save: the second is held after it": ("stick_save", [(AIM, "    if (aimed()) aim_age = 0;\n",
                                                         "    {\n        extern s8 Game_work[];\n        static int held;\n\n"
                                                         "        if (Game_work[0] == 6) held = 250;\n        else if (held && Game_work[0] == 3) {\n"
                                                         "            held--;\n            aim_age = 0;\n        }\n    }\n"
                                                         "    if (aimed()) aim_age = 0;\n")], "main=3"),
    "save: shown in it": ("stick_save", [(FRONT, "    const PcDisplayArea *area = &shown_area;\n\n    if (!pc_aim_on() ||",
                                         "    const PcDisplayArea *area = &shown_area;\n\n    {\n        extern s8 Game_work[];\n        if (pc_aim_on() && Game_work[0] == 6) {\n"
                                         "            pc_overlay_clear(&sight[0], NULL);\n            pc_crosshair_mark(&sight[0], (PcOverlayPlace){PC_OVERLAY_CENTRE, 0, 0});\n"
                                         "            return &sight[0];\n        }\n    }\n    if (!pc_aim_on() ||")], "main=6"),
    # --- the shop, Continue and the demo (m7-padcross20afix2): one fault for each check of the three cases; where each must be red: AT, NAVIGATION ---
    # the recording never speaks to the shopkeeper: the player waits for the text (and no list comes either). Or it presses nothing once it has
    # spoken: the greeting's list comes by itself and stays, and the player waits for START
    "shop: he never speaks": ("stick_shop", [(WALK, "pass:7512 CIRCLE,4\n", "")]),
    "shop: START never comes": ("stick_shop", [(WALK, AFTER_TALK, "")]),
    "shop: the stick only in the open text": ("stick_shop", [(SCRIPT, "stick_shop", "the stick only in the open text")]),
    "shop: the second is over at the text": ("stick_shop", [(AIM, "#define STICK_TAIL 30 ", "#define STICK_TAIL 10 ")]),
    "shop: shown as the text opens": ("stick_shop", [(FRONT, LAYER, WINDOWS + LAYER + MARK_IF.format("since = pc_aim_on() && Game_work[0] == 3 && fault_window() == 1 ? since + 1 : 0;", "since >= 1 && since <= 2"))]),
    "shop: shown in the text": ("stick_shop", [(FRONT, LAYER, WINDOWS + LAYER + MARK_IF.format("since = pc_aim_on() && Game_work[0] == 3 && fault_window() == 1 ? since + 1 : 0;", "since > 8"))]),
    "shop: shown over a list": ("stick_shop", [(FRONT, LAYER, WINDOWS + LAYER + MARK_IF.format("since = pc_aim_on() && Game_work[0] == 3 && fault_window() == 2;", "since"))]),
    "shop: shown in START": ("stick_shop", [(FRONT, LAYER, LAYER + MARK_IF.format("since = pc_aim_on() && Game_work[0] == 4;", "since"))]),
    # once START has been open he never aims again by the program's word
    "shop: never again after START": ("stick_shop", [(AIM, "    out->shown = aim_on() && in_play && player != NULL &&\n",
                                                      "    extern s8 Game_work[];\n    static int dead;\n\n    if (Game_work[0] == 4) dead = 1;\n"
                                                      "    out->shown = !dead && aim_on() && in_play && player != NULL &&\n")]),
    "shop: the mouse looks": ("stick_shop", [(SCRIPT, "stick_shop", "the mouse looks")]),
    "continue: shown without a weapon": ("stick_continue", [(FRONT, "    if (pl->f170 == 0 && pl->f171 == 0) return 1;", "    if (0) return 1;")]),
    "continue: never by the stick": ("stick_continue", [(AIM, SHOWN, "pc_input_look_mouse()")]),
    "continue: the mouse looks": ("stick_continue", [(SCRIPT, "stick_continue", "the mouse looks")]),
    # the title's other turn plays the title's own stage again: no demo
    "demo: never comes": ("stick_demo", [("src/main/game.c", "        Game_stage[0] = STAGE_ATTRACT_DEMO;\n", "        Game_stage[0] = STAGE_TITLE;\n")]),
    "demo: shown in it": ("stick_demo", [(FRONT, LAYER, '#include "taskrec.h"\n' + LAYER + MARK_IF.format(
        "since = pc_aim_on() && Game_work[0] == 3 && Title_task_rec.b.state == 2 && Title_task_rec.b.stage_toggle == 0;", "since"))]),
    "no gamepad": ("no_pad", [(AIM, SHOWN, "(pc_input_look_mouse() || aim_age <= STICK_TAIL)")]),
    # a mark where a target stops the shot is lost (the judge has the stop's place from the F row); the mouse turns the look while the window has it free
    "target mark lost": ("moves", [(MARK, "        hit = pc_targets_stop(pos, point, previous);\n        if (hit) break;",
                                    "        hit = pc_targets_stop(pos, point, previous);\n        if (hit) { point[1] = 30000; break; }")]),
    "free mouse looks": ("menus", [(INPUT, "        if (captured) {\n            motion_x += event->motion.xrel;", "        if (1) {\n            motion_x += event->motion.xrel;"),
                                   (INPUT, "    captured = capture;\n    motion_x = motion_y = 0.0f;\n", "    captured = capture;\n")]),
    "town": ("stage", [(FRONT, "    if (pl->f170 == 0 && pl->f171 == 0) return 1;", "    if (0) return 1;")]),
    # the mark at the end of the step a wall stops, not at the first blocked place in it: behind the wall, where no way beside the shot's gets to
    "step's end": ("brush", [(MARK, "                if (Map_probe_move_blocked((u8 *)sample, (u8 *)previous, box, 0x10)) break;", "                if (0) break;")]),
    "through walls": ("menus", [(MARK, "        if (hit || n == steps) break;", "        hit = 0;\n        if (n == steps) break;")]),
    "hit": ("death", [(FRONT, NO_SHOT, NO_SHOT + "    if (pl->kind == 1 && (pl->f09 == 0x0B || pl->f09 == 0x0C)) return 0;\n")]),
    "getup": ("death", [(FRONT, "return PLW_U8(0xAC) == 0x25 || PLW_U8(0xAC) == 0x29;", "return 0;")]),
    # action 0xC hides it before the mode byte does: both must go for the mode's part to show
    "dying": ("death", [(FRONT, "if (pl->kind != 1) return 1;", ""), (FRONT, "    case 0x0C: ", "    case 0x0C: if (pl->life <= 0) return 0; return 1; ")],
              "'2/0x0'"),
    "skates": ("moves", [(FRONT, "    case 0x03: ", "    case 0xFF: ")]),
    "one page kept": ("menus", [(MARK, CLEAR, CLEAR.replace("sizeof(marks)", "sizeof(marks[0])")), (MARK, LOST, LOST.replace("sizeof(marks)", "sizeof(marks[0])"))]),
    "options": ("menus", [(FRONT, DROP, ""), (FRONT, "    if (!pc_aim_on() || pc_options_screen_up() || pc_options_screen_overlay() != NULL ||\n        pc_skip_state().show != PC_SKIP_HIDDEN || "
                           "!pc_input_mouse_captured() || no_shot_for_long()) {", "    if (no_shot_for_long()) {"),
                          (MARK, CLEAR, CLEAR.split("\n")[0]), (MARK, LOST, "    if (!aim.shown) {")]),
    "one page late": ("menus", [(FRONT, "return &sight[area->y / 256];", "return &sight[1 - area->y / 256];")]),
    "ahead of the picture": ("menus", [("src/pc/game/pc_main.c", "    pc_crosshair_capture();\n", ""),
                                       ("src/pc/game/pc_main.c", "    pc_frontend_sight_pass(); ", "    pc_crosshair_capture();\n    pc_frontend_sight_pass(); ")])}


# faults that are red because the player never got to the place: what the run's error must say (its exit code and the state it waited for)
NAVIGATION = {"map: never opens": ("exit 7", "stuck", "main7"), "shop: he never speaks": ("exit 7", "stuck ?text"),
              "shop: START never comes": ("exit 7", "stuck ?main4")}
# faults that must be red at a check of their case's own (the names of CASES[case]'s needs that fail, all of them and no other), and whether the
# rule of the pictures (judge) is red with it: the run is played to its end and both are looked at
TEXT_NONE, ENTRY, LIST_NONE = "a text up: none", "into the text with the stick's second running: shown before it, none on its first picture", "a list of answers up (the shop's, a question's): none"
AT = {
    "shop: the stick only in the open text": ([ENTRY], False),
    "shop: the second is over at the text": ([ENTRY], True),
    "shop: shown as the text opens": ([TEXT_NONE, ENTRY], True),
    "shop: shown in the text": ([TEXT_NONE], True),
    "shop: shown over a list": ([LIST_NONE], True),
    "shop: shown in START": (["START after the shop: none"], True),
    "shop: never again after START": (["back in hand after the shop, the stick held: shown"], True),
    "shop: the mouse looks": (["never by the mouse"], False),
    "continue: shown without a weapon": (["in hand after Continue, no weapon yet: none"], True),
    "continue: never by the stick": (["with the buster: shown"], True),
    "continue: the mouse looks": (["never by the mouse"], False),
    "demo: never comes": (["the demo played"], False),
    "demo: shown in it": (["the demo's pictures: none"], True)}


def build(folder, live="pc_crosshair_live.c",
          wraps=("pc_video_present", "PutDrawEnv", "pc_hook_player_input", "pc_crosshair_capture", "pc_crosshair_draw", "pc_crosshair_clear",
                 "pc_targets_stop", "pc_targets_steer")):
    """The game with the scripted player and the probe tests/`live`, which defines what the lines below declare."""
    from test_options_live import WRAPS, build_game
    source = (ROOT / "tests/pc_options_live.c").read_text()
    for site, text in [
            ("static char *words[8000];", "static void watch(const PcOverlay *o);\nstatic void before_pass(void), after_pass(void);\nstatic int extra(const char *word, int first), "
             "extra_state(const char *state, int *is);\nstatic char *words[8000];"),
            ("    __real_pc_video_set_overlay(v, o);", "    watch(o);\n    __real_pc_video_set_overlay(v, o);"),
            ("    __real_pc_hook_frame();", "    before_pass();\n    __real_pc_hook_frame();\n    after_pass();"),
            ('    fprintf(stderr, "live: no state %s\\n", state);', '    if (extra_state(state, &i)) return i;\n    fprintf(stderr, "live: no state %s\\n", state);'),
            ("    int free = Game_work[0] == 3", "    int i, free = Game_work[0] == 3"),
            ("    if (word[0] == '=') {", "    if (extra(word, first)) return 1;\n    if (word[0] == '=') {")]:
        if source.count(site) != 1:
            raise ValueError(f"probe site {site!r}")
        source = source.replace(site, text)
    folder.mkdir(parents=True, exist_ok=True)
    # The player has its own wrap of pc_video_present (WRAPS). A probe that wraps it too (pc_crosshair_live.c) gets the player's as
    # live_present (LIVE_OWN_PRESENT) and calls it; a probe without one (pc_lock_live.c) leaves the player's in place.
    own = "#define LIVE_OWN_PRESENT 1\n" if "pc_video_present" in wraps else ""
    return build_game(folder, own + source + (ROOT / "tests" / live).read_text(), WRAPS + [w for w in wraps if w not in WRAPS])


RENDERER = []      # --renderer vulkan: not empty, and record() asks original.options for that renderer

VK_START_RE = re.compile(r"pc_game: renderer=vulkan \((.+)\)")
VK_WINDOW_RE = re.compile(r"pc_game: video=\S+ renderer=vulkan \((.+)\)")
VK_SDL_RE = re.compile(r"pc_game: video=\S+ renderer=(\S+) startup=\S+")
VK_END_RE = re.compile(r"gpu_select: renderer=vulkan \((.+)\) frames=(\d+) commands=(\d+) fallbacks=(\d+)")
VK_FALLBACK_RE = re.compile(
    r"Vulkan (?:cannot start|stopped)|using the (?:standard|original) renderer|not shown through Vulkan|pc_game: Vulkan: .+; started again on "
)


def judge_renderer(text):
    """For `--renderer vulkan`: checks that both drawing and window presentation started and stayed on Vulkan without falling back.
    Returns (problems, summary_line)."""
    problems, starts, windows, ends, order = [], [], [], [], []
    for raw in text.splitlines():
        line = raw.rstrip()
        for kind, regex, to in (("start", VK_START_RE, starts), ("window", VK_WINDOW_RE, windows), ("end", VK_END_RE, ends)):
            m = regex.fullmatch(line)
            if m:
                to.append((line, m))
                order.append(kind)
                break
        else:
            if VK_SDL_RE.fullmatch(line):
                problems.append(f"window fell back to non-Vulkan renderer: {line}")
            elif re.search(r"(?:pc_game: |gpu_select: |video=\S+ )renderer=", line):
                problems.append(f"unexpected renderer line: {line[:160]}")
        if VK_FALLBACK_RE.search(line):
            problems.append(f"fell back: {line[:200]}")
    for what, found in (("start of drawing", starts), ("window presenter", windows), ("end of drawing", ends)):
        if len(found) != 1:
            problems.append(f"{len(found)} lines for {what}, not 1")
    if len(starts) == 1 and len(windows) == 1 and len(ends) == 1 and order != ["start", "window", "end"]:
        problems.append(f"renderer lines out of order: {' -> '.join(order)}, not start -> window -> end")
    for _, m in ends:
        if int(m[2]) == 0 or int(m[3]) == 0:
            problems.append("no frame was drawn on Vulkan")
        if m[4] != "0":
            problems.append(f"{m[4]} fallbacks to the original renderer")
    summary = starts[0][0] if starts else ""
    return problems, summary


def record(game, folder, case, on=True, mark=True):
    """One run: its log, read."""
    from test_options_live import DISC, DUMMY, Live
    name = f"{case}-{'on' if on else 'off'}{'' if mark else '-twin'}"
    script, args, _ = CASES[case](on)
    log = folder / f"{name}.log"
    log.unlink(missing_ok=True)
    scheme = "2.0" if on and case not in LATE_ON else "1.0"
    shots = Path(os.environ["GAME_WORK"]) / "shots" / name
    home = folder / f"home-{name}"
    for path in (shots, home):
        path.mkdir(parents=True, exist_ok=True)
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script,
           "LIVE_SHOTS": str(shots), "LIVE_LOG": str(log), **({} if mark else {"MARK_OFF": "1"})}
    if "--press-file" in args:      # beside a window only the recorder takes a press file
        args = ["--jev-record", "--jev-log", str((folder / f"{name}.pad").relative_to(ROOT)), *args]
    done = subprocess.run(original.checked([str(game), "--play", "--no-launcher", "--chd", str(DISC), *([] if "--card1" in args else ["--no-card1"]), "--no-audio", "--scale", "2",
                                            *original.options(renderer="vulkan" if RENDERER else "original"), *args, "--option", f"controls.scheme={scheme}"]),
                          cwd=ROOT, env=env, capture_output=True, text=True, timeout=6000)
    run = Live(done.stdout, done.stderr, done.returncode)
    if run.code:
        lines = [x[:240] + (" ... " + x[-360:] if len(x) > 600 else x[240:]) for x in run.text.splitlines() if x.startswith(("mark", "stuck", "state"))][-6:]
        raise ValueError(f"{name}: exit {run.code}\n" + "\n".join(lines) + "\n" + run.errors[-600:])
    if RENDERER:
        problems, summary = judge_renderer(run.text + "\n" + run.errors)
        if problems:
            raise ValueError(f"{name}: {problems}")
        print(" ", name, summary)
    for line in run.text.splitlines():
        if line.startswith("mark ") and on and mark:
            print(" ", line.split(" options=")[0][:150], " ".join(x for x in line.split() if x.startswith(("yaw", "pitch", "act"))))
    text = log.read_text()
    kept = Path(os.environ["GAME_WORK"]) / "logs"
    kept.mkdir(exist_ok=True)
    (kept / f"{name}.log.gz").write_bytes(gzip.compress(text.encode(), 6))
    return read(text)


def test(game, folder, case, twins=True):
    runs = [(True, True), *([(True, False), (False, True), (False, False)] if twins else [])]
    with ThreadPoolExecutor(len(runs)) as pool:
        logs = [job.result() for job in [pool.submit(record, game, folder, case, *r) for r in runs]]
    verdict(case, logs, twins)


def verdict(case, logs, twins=True):
    log = logs[0]
    pics = judge(log)
    bars = [p for p in pics if drawn(p)]
    stopped = [p for p in bars if p["source"] and p["source"]["reach"] < SHOT]
    print(f"{case}: the map stops the shot on {len(stopped)} of these pictures, nearest {min((p['source']['reach'] for p in stopped), default=SHOT)} units")
    print(f"{case}: {len(pics)} pictures judged, crosshair on {len(bars)}, largest error {max((p['off'] for p in bars), default=0):.2f} px, "
          f"brushing a wall {sum(p['brushed'] for p in bars)} (behind the probe's stop {sum(p['slipped'] for p in bars)}), unsure {sum(p['unsure'] for p in pics)} (black {sum(p['unsure'] and p['black'] for p in pics)})")
    print(f"  a target in the shot's way (its place is crosshair.py's to judge, not the map's): {sum(p['foe'] for p in pics)} pictures, "
          f"with crosshair {sum(drawn(p) for p in pics if p['foe'])}; stopped by it {sum(p['stop'] for p in pics)}, of these outside the picture so no mark "
          f"{sum(p['stop'] and not p['want'] and not p['unsure'] for p in pics)}; at the border or bent to a place the map has outside it, so the mark may be missing: "
          f"{sum(p['foe'] and p['unsure'] and not p['black'] for p in pics)}")
    table = {}
    for p in pics:
        if p["main"] == 3 and p["scheme"] and p["armed"] and not p["scene"]:
            n = table.setdefault((p["kind"], p["act"]), [0, 0])
            n[0] += 1
            n[1] += drawn(p)
    print("  mode/action: pictures, with crosshair:", " ".join(f"{k}/{a:#x}:{n},{m}" for (k, a), (n, m) in sorted(table.items())))
    by = [p for p in pics if p["source"] and p["source"]["main"] == 3 and p["source"]["pad"]]
    idle = [p for p in by if p["source"]["pads"] and p["source"]["scheme"] and not p["source"]["mouse"] and p["source"]["age"] > TAIL]
    print(f"  the pad read: {len(by)} pictures; by the mouse {sum(p['source']['by'] == 'mouse' for p in by)} (crosshair {sum(drawn(p) for p in by if p['source']['by'] == 'mouse')}), "
          f"by the stick {sum(p['source']['by'] == 'stick' for p in by)} (crosshair {sum(drawn(p) for p in by if p['source']['by'] == 'stick')}; in its tail "
          f"{sum(p['source']['by'] == 'stick' and not p['source']['aimed'] for p in by)}), a gamepad and not aiming {len(idle)} (crosshair {sum(map(drawn, idle))})")
    town = [p for p in pics if unarmed(p) and p["scheme"] and not p["scene"]]
    print(f"  without a weapon (a town): {len(town)} pictures, with crosshair {sum(map(drawn, town))}")
    states = {}
    for p in pics:
        n = states.setdefault(p["main"], [0, 0])
        n[0] += 1
        n[1] += drawn(p)
    print("  the game's main state: pictures, with crosshair:", " ".join(f"{k}:{n},{m}" for k, (n, m) in sorted(states.items())))
    missing, needs = missed(case, pics)
    if missing:
        raise ValueError(f"{case}: not gone through: {missing}")
    print(f"  gone through ({len(needs)}): {'; '.join(needs)}")
    if twins:
        twin(log, logs[1])
        off = logs[2]
        if any(p["bars"] for k, p in off if k == "V"):
            raise ValueError(f"{case}: a crosshair with the option off")
        twin(off, logs[3])
        print(f"{case}: twins equal, on {sum(k == 'P' for k, _ in log)} passes, off {sum(k == 'P' for k, _ in off)}; none drawn with the option off")
    print(f"{case} PASS")


def missed(case, pics):
    """The names of the case's needs that these pictures do not meet, and the needs."""
    needs = CASES[case](True)[2]
    return [name for name, seen in needs.items() if not seen(pics)], needs


def make(name):
    """The game's objects as the source is now."""
    made = subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"], cwd=ROOT, capture_output=True, text=True)
    if made.returncode:
        raise RuntimeError(f"fault {name} does not build:\n{made.stdout[-2000:]}")


SOUND = set()       # the cases this process has played green with the sound program (which every fault leaves behind, rebuilt)


def fault(name):
    """The case must be green, then breaks the source, the walk or the script, rebuilds, and wants it red where the fault's row says."""
    case, edits, *names = FAULTS[name]
    if sum(name in table for table in (AT, NAVIGATION)) > 1 or (name in AT and names):
        raise RuntimeError(f"fault {name}: more than one row says where it must be red")
    folder = ROOT / "build/pc/join" / ("fault-" + name.replace(" ", "-").replace(":", ""))
    make(name)
    if case in CARD and not CITY:
        import lock_aim
        CITY.append(lock_aim.city_card())
    if case not in SOUND:
        try:
            test(build(folder / "sound"), folder / "sound", case, twins=False)
        except ValueError as exc:
            raise RuntimeError(f"fault {name} proves nothing, the program is red without it: {exc}") from exc
        SOUND.add(case)
    spoiled = {key: value for path, key, value in edits if path == SCRIPT}
    edits = [edit for edit in edits if edit[0] != SCRIPT]
    kept = {path: (ROOT / path).read_text() for path, _, _ in edits}
    try:
        for path, old, new in edits:
            text = (ROOT / path).read_text()
            if text.count(old) != 1:
                raise RuntimeError(f"fault {name}: {text.count(old)} sites in {path}")
            (ROOT / path).write_text(text.replace(old, new))
        if set(spoiled) - {case} or any(SPOIL.get(key) for key in spoiled):
            raise RuntimeError(f"fault {name}: its script fault is another case's, or one is already set: {spoiled} {SPOIL}")
        SPOIL.update(spoiled)
        make(name)
        if name in AT:
            # played to its end: which of the case's own checks refuse it, and whether the rule of the pictures does
            want, red = AT[name]
            try:
                log = record(build(folder), folder, case)
            except ValueError as exc:
                raise RuntimeError(f"fault {name}: red, but before the case's checks {want} were asked: {exc}") from exc
            pics, wrong = judged(log)
            gone, needs = missed(case, pics)
            if set(want) - set(needs):
                raise RuntimeError(f"fault {name}: {case} has no check {sorted(set(want) - set(needs))}")
            rule = told_wrong(pics, wrong) if wrong else "green"
            if gone != [need for need in needs if need in want] or bool(wrong) != red:
                raise RuntimeError(f"fault {name}: not red at {want} alone with the pictures' rule {'red' if red else 'green'}: not gone through: {gone}; the pictures' rule: {rule}")
            print(f"fault {name}: RED: {case}: not gone through: {gone}; the pictures' rule: {rule}")
            return
        try:
            test(build(folder), folder, case, twins=False)
        except ValueError as exc:
            if name in NAVIGATION:
                if any(x not in str(exc) for x in NAVIGATION[name]):
                    raise RuntimeError(f"fault {name}: red, but not by {NAVIGATION[name]}: {exc}") from exc
            elif " pictures wrong" not in str(exc) and "exit 10" not in str(exc):
                raise
            if any(x not in str(exc) for x in names):
                raise RuntimeError(f"fault {name}: red, but not at {names}: {exc}") from exc
            print(f"fault {name}: RED: {exc}")
        else:
            raise RuntimeError(f"fault {name}: the check stayed green")
    finally:
        for key in spoiled:
            SPOIL.pop(key, None)
        for path, text in kept.items():
            (ROOT / path).write_text(text)
        make(name)      # the program too: a case run after the faults must not play the last fault's (MJS 261226-120130-50b3e0 did)


if __name__ == "__main__":
    if sys.argv[1:3] == ["--renderer", "vulkan"]:
        RENDERER[:] = sys.argv[1:3]
        del sys.argv[1:3]
    if sys.argv[1] == "--judge":
        sys.exit(verdict(sys.argv[3], [read(gzip.decompress((Path(sys.argv[2]) / f"{sys.argv[3]}-{x}.log.gz").read_bytes()).decode())
                                       for x in ("on", "on-twin", "off", "off-twin")]))
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    if sys.argv[1] == "--fault":
        for each in sys.argv[2:]:
            fault(each)
    else:
        here = ROOT / "build/pc/join"
        program = build(here)
        bad = []
        names = list(CASES) if sys.argv[1:] == ["all"] else sys.argv[1:]
        for opening in ("scene", "stick_scene"):
            if opening in names and opening + "_prompt" not in names:
                names.append(opening + "_prompt")
        if any(each in CARD for each in names):
            import lock_aim
            CITY.append(lock_aim.city_card())
        for each in names:
            try:
                test(program, here, each)
            except ValueError as exc:
                print(f"{each} FAIL {exc}")
                bad.append(each)
        raise SystemExit(f"failed: {bad}" if bad else 0)
