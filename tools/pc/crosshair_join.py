"""The mouse crosshair in the real game: every picture of a run is judged. Run in a disposable MJS checkout after building pc_game.

    crosshair_join.py CASE...            each case with the option on, and its twins
    crosshair_join.py --renderer vulkan CASE...   the same with the Vulkan renderer (a build with MML_VK=1), which must run to the end
    crosshair_join.py --fault NAME...    breaks the program on purpose (the checkout's source): passes when the check goes red
    crosshair_join.py --judge DIR CASE   the checks again on the logs of an earlier run ($GAME_WORK/logs of its job): needs no game

The definition, picture by picture (judge): the crosshair is on the picture when that picture shows a pass in which the game read the pad for him,
the mouse looked last, he has a weapon in this area and his action lets him shoot sooner or later (ACTIONS), and nothing has hidden it since; it stands where a buster shot of that
pass would end: at the first thing of the map in its way, else at its full range
(where the way only brushes a wall, anywhere from the first place blocked one unit beside it, GRAZE; counted). Hidden: outside play, with Options or the Skip prompt open, without the window's focus, in scheme 1.0. Exceptions, each counted
and printed: a picture that is black all over, and a place within EDGE pixels of the picture's border.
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
# The action byte (+9): name, can a new shot start in it (its first step asks Actor_try_weapon_request), is the crosshair shown.
ACTIONS = {
    0x00: ("stand", True, True), 0x01: ("walk", True, True), 0x02: ("turn in place, run", True, True), 0x03: ("skate", False, False),
    0x04: ("held turn", True, True), 0x05: ("quick turn", False, True), 0x06: ("side step", True, True), 0x07: ("jump", True, True),
    0x08: ("jump, landing", True, True), 0x09: ("leap sideways", False, True), 0x0A: ("pushed off a wall", False, True),
    0x0B: ("light hit", False, False), 0x0C: ("thrown on his back", False, False), 0x0D: ("hangs from a ledge", False, False),
    0x0E: ("aim stance", True, True), 0x0F: ("held pose, then thrown", False, False), 0x10: ("held for a scene", False, False),
    0x11: ("pose 0x33", False, False), 0x12: ("pose 0x34", False, False), 0x13: ("pose 0x35", False, False), 0x14: ("pose 0x36", False, False)}
GET_UP = (0x25, 0x29)      # the animations action 0x0C starts as it hands over to action 8

P_FIELDS = "n ram main stage scene kind act anim pad mouse fire yaw pitch life locked x z reach graze armed".split()
GEOMETRY = 18      # muzzle 3, view 9, move 3, screen distance and centre 3; the row ends with "no PutDrawEnv follows"
V_FIELDS = "vblank n y w h deep black bars cx cy spread main kind act anim options skip owner focus scheme window scene armed rgb".split()
P_FLAGS = "pad mouse locked armed".split()
V_FLAGS = "deep black spread options skip focus scheme window armed".split()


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
    out, last, sent = [], {}, None
    for line in text.splitlines():
        kind, *v = line.split()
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
            step = row["n"]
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


def place(row, far="reach"):
    """Where a buster shot of this pass ends on the 320 x 240 picture, or None behind the camera; far="graze": where its way first brushes the wall."""
    g = row["geometry"]
    muzzle, view, move, (h, ox, oy) = g[:3], g[3:12], g[12:15], g[15:]
    yaw, pitch = (row[k] * math.tau / 4096 for k in ("yaw", "pitch"))
    # Projectile_init_homing: (0, 0, -1) turned by RotMatrixYXZ, whose [1][2] is minus the pitch's sine; y grows downwards, so a positive pitch shoots down
    way = (-math.sin(yaw) * math.cos(pitch), math.sin(pitch), -math.cos(yaw) * math.cos(pitch))
    if row["reach"] < 0:
        raise ValueError(f"pass {row['n']}: a crosshair is due and the log has no reach")
    end = [m + row[far] * d for m, d in zip(muzzle, way)]
    x, y, z = (sum(view[3 * i + j] * end[j] for j in range(3)) / 4096 + move[i] for i in range(3))
    return (ox / 65536 + h * x / z, oy / 65536 + h * y / z) if z > 0 else None


def off_line(at, one, two):
    """How far `at` is from the line between two places."""
    way = (two[0] - one[0], two[1] - one[1])
    long = way[0] ** 2 + way[1] ** 2
    t = min(1, max(0, ((at[0] - one[0]) * way[0] + (at[1] - one[1]) * way[1]) / long)) if long else 0
    return math.dist(at, (one[0] + t * way[0], one[1] + t * way[1]))


def judge(log):
    """Judges every picture; returns the pictures with what was expected. Raises on the first wrong one, with how many there are."""
    page, sent, hidden, wrong, out = {}, None, -1, [], []
    fire, old_act = 0, None
    for i, (kind, row) in enumerate(log):
        if kind == "P":
            able = shows(row["kind"], row["act"], row["anim"]) if row["main"] == 3 else False
            if row["main"] == 3 and row["pad"] and row["fire"] and not fire and not able and old_act == row["act"]:
                raise ValueError(f"pass {row['n']}: a shot started in action {row['act']:#x}, which has none in the table")
            fire, old_act = row["fire"], row["act"]
            sent = (i, row, row["main"] == 3 and row["pad"] and row["mouse"] and row["armed"] and able)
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
            spot = place(source) if now and aims and at > hidden else None
            want, unsure = 0, False
            if spot is not None and not row["deep"] and (row["w"], row["h"]) == (320, 240):
                border = min(spot[0], 320 - spot[0], spot[1], 240 - spot[1])
                want, unsure = 4 * (border > 0), abs(border) <= EDGE or bool(row["black"])
            got = (row["cx"] / 100 + 160, row["cy"] / 100 + 120)
            off = math.dist(got, spot) if row["bars"] and spot else 0.0
            brushed = off > TOLERANCE and source["graze"] < source["reach"]
            if brushed:
                off = off_line(got, spot, place(source, "graze") or spot)
            seen = dict(row, want=want, spot=spot, at=got, off=off, unsure=unsure, source=source, brushed=brushed)
            out.append(seen)
            if row["spread"] or row["bars"] not in (0, 4) or (row["bars"] != want and not unsure) or off > TOLERANCE:
                wrong.append(seen)
    if wrong:
        w = wrong[0]
        spot = "none" if w["spot"] is None else "(%.1f, %.1f)" % w["spot"]
        where = {}
        for x in wrong:
            where[f"{x['kind']}/{x['act']:#x}"] = where.get(f"{x['kind']}/{x['act']:#x}", 0) + 1
        raise ValueError(f"{len(wrong)} of {len(out)} pictures wrong, first at pass {w['n']} vblank {w['vblank']}: {w['bars']} bars at "
                         f"({w['at'][0]:.1f}, {w['at'][1]:.1f}), expected {w['want']} at {spot}; main={w['main']} kind={w['kind']} "
                         f"act={w['act']:#x} anim={w['anim']:#x}; all by mode/action: {where}")
    return out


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
TOWN = {"without a weapon: none": bare(lambda p: unarmed(p) and p["scheme"] and p["source"] and p["source"]["mouse"] and p["source"]["pad"])}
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
    s = "*pad title~Return .30 Return ?game scene~Z .60 *look:3,0 .20 =scene !scene "
    s += "Return .30 =prompt !prompt Z:120 .10 " if skip else ""
    s += "free~Z .30 =free !free *look:2,-20 .8 free~Z text~Up =text !text .10 *look:2,10 .30 =boxed @8~A:140 play~Right,Z .20 =play "
    s += "*focus:0 .12 =away *look:40,40 .6 *focus:1 .12 =back *look:3,0 .12 =again"
    need = {"scene: none": bare(lambda p: p["main"] == 3 and p["scene"] and p["owner"] != 2), "after the scene": lambda pics: any(
                drawn(p) for p in pics[max(i for i, p in enumerate(pics) if p["scene"]):]),
            "text box": lambda pics: after(pics, lambda p: p["window"] and p["main"] == 3 and not p["scene"]),
            "no focus: none": bare(lambda p: not p["focus"]), "back with the focus": lambda pics: after(pics, lambda p: not p["focus"])}
    if skip:
        need["Skip prompt: none"] = bare(lambda p: p["skip"])
    return s, ["--option", f"game.skip_cutscenes={'on' if skip else 'off'}"], need


def moves(on):
    s = ("*pad .1400 *look:1,0 .6 +2 .16 =stance +2+1 .50 =lock !lock +2 .10 - .10 +Down .8 +Down+X .20 =turned - .20 +Left .8 +Left+X .20 - .20 +Right .8 +Right+X .12 - .20 "
         "Z:12 .40 +Up .6 +Up+Z .20 +Up .20 - .20 +X+Left .20 - .16 +A .20 - .20 *skates +X .60 =skate +X+Up .30 - .60 =end0")
    return s, route("death", 1395), {
        "locked on": shown(lambda p: acts(0xE)(p) and p["source"] is not None and p["source"]["locked"]), "aim stance": shown(acts(0xE)),
        "quick turn": shown(acts(5)), "jump": shown(acts(7)), "walk or run": shown(acts(1, 2)), "skates: none": bare(acts(3)),
        "back after the skates": lambda pics: after(pics, acts(3))}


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


CASES = {"menus": menus, "death": death, "scene": scene, "scene_seen": lambda on: scene(on, False), "moves": moves, "area": area, "stage": stage,
         "random1": dice(1), "random2": dice(2), "random3": dice(3), "corner": dice(4102)}      # corner: in a jump the shot's way is blocked, free and blocked again within one step
LATE_ON = ("area", "stage")      # the routes were recorded in scheme 1.0: 2.0 comes at the place itself

FRONT, MARK = "src/pc/game/frontend.c", "src/pc/features/aim/crosshair.c"
NO_SHOT = "static int no_shot_for_long(void) {\n    const PL_WORK *pl = (const PL_WORK *)Player_work;\n"
DROP = "    pc_crosshair_clear();\n    sight[0].count = sight[1].count = 0;\n"
CLEAR = "void pc_crosshair_clear(void) {\n    memset(marks, 0, sizeof(marks));"
LOST = "    if (!aim.shown) {\n        memset(marks, 0, sizeof(marks));"
FAULTS = {
    "town": ("stage", [(FRONT, "    if (pl->f170 == 0 && pl->f171 == 0) return 1;", "    if (0) return 1;")]),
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


def build(folder, live="pc_crosshair_live.c",
          wraps=("pc_video_present", "PutDrawEnv", "pc_hook_player_input", "pc_crosshair_capture", "pc_crosshair_draw", "pc_crosshair_clear")):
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


RENDERER = []      # --renderer vulkan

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
    done = subprocess.run([str(game), "--play", "--no-launcher", "--chd", str(DISC), "--no-card1", "--no-audio", "--scale", "2", *RENDERER, *original.options(), *args,
                           "--option", f"controls.scheme={scheme}"], cwd=ROOT, env=env, capture_output=True, text=True, timeout=6000)
    run = Live(done.stdout, done.stderr, done.returncode)
    if run.code:
        lines = [x[:240] for x in run.text.splitlines() if x.startswith(("mark", "stuck", "state"))][-6:]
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
          f"brushing a wall {sum(p['brushed'] for p in bars)}, unsure {sum(p['unsure'] for p in pics)} (black {sum(p['unsure'] and p['black'] for p in pics)})")
    table = {}
    for p in pics:
        if p["main"] == 3 and p["scheme"] and p["armed"] and not p["scene"]:
            n = table.setdefault((p["kind"], p["act"]), [0, 0])
            n[0] += 1
            n[1] += drawn(p)
    print("  mode/action: pictures, with crosshair:", " ".join(f"{k}/{a:#x}:{n},{m}" for (k, a), (n, m) in sorted(table.items())))
    town = [p for p in pics if unarmed(p) and p["scheme"] and not p["scene"]]
    print(f"  without a weapon (a town): {len(town)} pictures, with crosshair {sum(map(drawn, town))}")
    missing = [name for name, seen in CASES[case](True)[2].items() if not seen(pics)]
    if missing:
        raise ValueError(f"{case}: not gone through: {missing}")
    if twins:
        twin(log, logs[1])
        off = logs[2]
        if any(p["bars"] for k, p in off if k == "V"):
            raise ValueError(f"{case}: a crosshair with the option off")
        twin(off, logs[3])
        print(f"{case}: twins equal, on {sum(k == 'P' for k, _ in log)} passes, off {sum(k == 'P' for k, _ in off)}; none drawn with the option off")
    print(f"{case} PASS")


def make(name):
    """The game's objects as the source is now. A fault before this one was taken back in the source only."""
    made = subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", "build/pc/pc_game"], cwd=ROOT, capture_output=True, text=True)
    if made.returncode:
        raise RuntimeError(f"fault {name} does not build:\n{made.stdout[-2000:]}")


def fault(name):
    """The case must be green, then breaks the source, rebuilds, and wants it red for the crosshair's sake."""
    case, edits, *names = FAULTS[name]
    folder = ROOT / "build/pc/join" / ("fault-" + name.replace(" ", "-"))
    make(name)
    try:
        test(build(folder / "sound"), folder / "sound", case, twins=False)
    except ValueError as exc:
        raise RuntimeError(f"fault {name} proves nothing, the program is red without it: {exc}") from exc
    kept = {path: (ROOT / path).read_text() for path, _, _ in edits}
    try:
        for path, old, new in edits:
            text = (ROOT / path).read_text()
            if text.count(old) != 1:
                raise RuntimeError(f"fault {name}: {text.count(old)} sites in {path}")
            (ROOT / path).write_text(text.replace(old, new))
        make(name)
        try:
            test(build(folder), folder, case, twins=False)
        except ValueError as exc:
            if " pictures wrong" not in str(exc) and "exit 10" not in str(exc):
                raise
            if any(x not in str(exc) for x in names):
                raise RuntimeError(f"fault {name}: red, but not at {names}: {exc}") from exc
            print(f"fault {name}: RED: {exc}")
        else:
            raise RuntimeError(f"fault {name}: the check stayed green")
    finally:
        for path, text in kept.items():
            (ROOT / path).write_text(text)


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
        for each in sys.argv[1:]:
            try:
                test(program, here, each)
            except ValueError as exc:
                print(f"{each} FAIL {exc}")
                bad.append(each)
        raise SystemExit(f"failed: {bad}" if bad else 0)
