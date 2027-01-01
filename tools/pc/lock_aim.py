"""What the lock-on button does to the shots, in the real game. Run in a disposable MJS checkout after building pc_game.

    lock_aim.py CASE...          plays the cases and judges them; `all` is every case
    lock_aim.py --survey CASE... the same runs, their table only: nothing is judged (how the fault was reproduced)
    lock_aim.py --twins SEED...  random play, each seed with and without the lock-on button
    lock_aim.py --original SEED... random holds at random places, each seed in 2.0 and in the original
    lock_aim.py --wild SEED...   random play with mouse and keys, real enemies, START and a lost focus in it, judged; odd seeds in the first ruin, even at a boss
    lock_aim.py --shop           makes the card of the City Hall save by its press files, then Continue, a shop and START's equipment pages with the button held
    lock_aim.py --fault          breaks the program on purpose (the checkout's source): passes when the check goes red, each fault of FAULTS

The definition (judge), kept by a model of its own from the events of tests/pc_lock_live.c, never from aim.c:
    OWN     the player's pitch, up negative as in the game: 0 at a spawn point, less the look (up positive) of every pass in which the game read the pad
            for him, within +-0x200. Nothing else moves it: the keyboard's or mouse's lock-on button, a target and the end of either do not. A gamepad's L2
            or R2 sets it to 0 when the first of them goes down, R2 also when L2 is down already, and it is 0 in every pass in which the lock follows a target while one is held.
    START   a lock after a step without one sets out from 0: its first step is the game's own, 4 at most.
    LOCKED  from the aim stance's step with a target up to the next pass that reads the pad, or that ends without having read it.
    A shot asks for its pitch: locked, it is told the game's own +0x108; else OWN. The crosshair says the same, and his heading.
TWIN (twins): the same script with and without the lock-on key gives the same OWN on every pass, and the same shot pitch wherever neither is locked.
HOLD (same_hold): at the same staged place the game's own pitch +0x108 takes the same steps in every pass of the hold as in the original (scheme 1.0, where
R2 alone locks).
ORIGINAL (same_play): a player who never moves the look, or moves it only while the lock follows a target (sideways), and holds only with a target gets the original's game: on every pass the same place, heading, pitch, action,
camera and target, and the same shots in flight."""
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
import crosshair_join as join  # noqa: E402
import original  # noqa: E402

WRAPS = ("pc_hook_player_input", "pc_hook_aim_pitch", "pc_hook_player_placed", "Camera_get_shot_pitch", "Nearobj_pick_nearest")
FIELDS = ("n main stage scene window kind act held fire life x y z yaw g108 target type tx ty tz gauge campitch camaim mx my mz on cyaw cpitch choice page pad off vx vz").split()
SIZES = {"G": 2, "H": 1, "Y": 3, "A": 2, "S": 1, "Z": 0, "K": 9, "T": 9, "P": len(FIELDS)}
LIMIT = 0x200
SKATE = 0x03         # his action on the Jet Skates
L2, R2 = 0x0100, 0x0200      # the buttons of button layout 0 in the record's held word and in the mask of the pressed keys and buttons (pad)
HELD_LISTS = 10                      # so many passes a list of answers must be up in play with the lock-on button held


def read(text):
    """The log as (kind, numbers) in order; a P row as a dict. Any other line, a torn one and a missing pass are refused."""
    out, last = [], None
    if not text.endswith("\n"):
        raise ValueError("the log ends inside a line")
    for line in text.splitlines():
        kind, *v = line.split(" ")
        if kind not in SIZES or len(v) != SIZES[kind]:
            raise ValueError(f"unparsed: {line[:80]!r}")
        v = [int(x) for x in v]
        if kind == "P":
            row = dict(zip(FIELDS, v))
            if last is not None and row["n"] != last + 1:
                raise ValueError(f"missing passes between {last} and {row['n']}")
            last = row["n"]
            out.append((kind, row))
        else:
            out.append((kind, v))
    if last is None:
        raise ValueError("no pass in the log")
    return out


def judge(log):
    """Every shot, every crosshair and every step of the stance against the model. Returns one dict a pass; raises with the first wrong one."""
    own, locked, lock_pitch, read_pad, shots, wrong, out = 0, False, 0, False, [], [], []
    pad, manual = 0, False      # the gamepad's L2 and R2 while held; the stance's last step had no target
    for kind, v in log:
        if kind == "Z":
            own = 0
        elif kind == "G":
            press = v[0] & v[1] & ~pad
            if press & R2 or press and not pad:
                own = 0
            pad = (pad | v[0]) & v[1]
        elif kind == "H":
            own = max(-LIMIT, min(LIMIT, own - v[0]))
            read_pad, locked = True, False
        elif kind == "A":
            locked, lock_pitch = v[0] == 1, v[1]
            if not locked:
                shots.append(("the stance", v[1], own))
            elif manual and abs(v[1]) > 4:
                shots.append(("the lock's first step", v[1], 0))
            if locked and pad:
                own = 0
            manual = not locked
        elif kind == "S":
            shots.append(("a shot", v[0], lock_pitch if locked else own))
        elif kind == "P":
            if not read_pad:
                locked = False
            if v["on"]:
                now = lock_pitch if locked else own
                if v["main"] == 3 and read_pad:
                    shots += [("the crosshair", v["cpitch"], now), ("the crosshair's heading", v["cyaw"], v["yaw"])]
                wrong += [(v["n"], v["act"], *s) for s in shots if s[1] != s[2]]
            else:
                own = 0
            out.append({**v, "own": own, "locked": locked, "read": read_pad, "shots": [s[1] for s in shots if s[0] == "a shot"]})
            read_pad, shots = False, []
    if wrong:
        n, act, what, got, want = wrong[0]
        raise ValueError(f"{len(wrong)} wrong pitches, first at pass {n} (action {act:#x}): {what} has {got}, the definition says {want}")
    return out


def flights(log):
    """Each shot of his from its first row to its last: launch pitch (from its first two places: the velocity of a shot not launched yet is an
    earlier shot's; None: it never moved), places, the pass it was first seen in."""
    live, out, now = {}, [], {}
    for kind, v in log:
        if kind == "T":
            now[v[0]] = v
        elif kind == "P":
            for slot, t in now.items():
                f = live.get(slot)
                if f is None or f["type"] != t[1]:
                    if not any(t[6:9]):
                        continue
                    f = live[slot] = {"type": t[1], "n": v["n"], "way": [], "pitch": None,
                                      "foe": (v["tx"], v["ty"], v["tz"]) if v["target"] else None}
                    out.append(f)
                f["way"].append(tuple(t[3:6]))
                if f["pitch"] is None and (long := math.dist(f["way"][0], f["way"][-1])):
                    f["pitch"] = round(math.asin((f["way"][-1][1] - f["way"][0][1]) / long) * 4096 / math.tau)
            for slot in [s for s in live if s not in now]:
                del live[slot]
            now = {}
    return out


def miss(flight, foe):
    """How near the flight came to the target's place; between two rows it flew straight."""
    best = 1e9
    for a, b in zip(flight["way"], flight["way"][1:] or flight["way"]):
        way = [q - p for p, q in zip(a, b)]
        long = sum(x * x for x in way)
        t = min(1, max(0, sum((f - p) * x for f, p, x in zip(foe, a, way)) / long)) if long else 0
        best = min(best, math.dist(foe, [p + t * x for p, x in zip(a, way)]))
    return best


def survey(name, log):
    """The run in stretches of the same buttons, step and target: the pitches, and what became of the shots."""
    out, shots, step = [], flights(log), -1
    for kind, v in log:
        if kind == "A":
            step = v[0]
        elif kind == "P":
            if v["main"] == 3 and v["kind"] == 1 and v["scene"] == 0:
                key = (bool(v["held"] & R2), bool(v["held"] & L2), step, v["target"], v["stage"])
                if not out or out[-1]["key"] != key:
                    out.append({"key": key, "rows": []})
                out[-1]["rows"].append(v)
            step = -1
    for s in out:
        a, b = s["rows"][0], s["rows"][-1]
        mine = [f for f in shots if a["n"] <= f["n"] <= b["n"]]
        r2, l2, step, target, stage = s["key"]
        where = "-"
        if target:
            flat = math.hypot(a["tx"] - a["x"], a["tz"] - a["z"])
            turn = (round(math.atan2(a["x"] - a["tx"], a["z"] - a["tz"]) * 4096 / math.tau) - a["yaw"] + 0x800) % 0x1000 - 0x800
            where = f"{target:08x}/{a['type']} {flat:.0f} away, {a['ty'] - a['y']:+d} down, at {turn:+d}"
        near = [miss(f, f["foe"]) for f in mine if f["foe"]]
        print(f"  {name} {a['n']}-{b['n']} st{stage:02x} {'R2' if r2 else '--'}{'L2' if l2 else '--'} act {a['act']:#x}..{b['act']:#x} "
              f"step {('none', 'own', 'LOCK')[step + 1]} target {where} | +108 {a['g108']}..{b['g108']} crosshair {a['cpitch']}..{b['cpitch']} yaw {a['yaw']}..{b['yaw']} | "
              f"{len(mine)} shots pitch {[f['pitch'] for f in mine][:12]} fell {[f['way'][-1][1] - f['way'][0][1] for f in mine][:6]} "
              f"flew {[round(math.dist(f['way'][0], f['way'][-1])) for f in mine][:6]}" + (f" miss {[round(x) for x in near][:8]}" if near else ""))


def holds(log):
    """The long holds with a target: the game's own pitch after each step of the stance, pass by pass."""
    out, step, before = [], -1, -1
    for kind, v in log:
        if kind == "A":
            step = v[0]
            if step == 1:
                if before != 1:
                    out.append([])
                out[-1].append(v[1])
        elif kind == "P":
            before, step = step, -1
    return [h for h in out if len(h) >= 40]


def same_hold(name, mine, original, places):
    """Every place's hold takes the original's steps, as long as both last."""
    a, b = holds(mine), holds(original)
    if not len(a) == len(b) == places:
        raise ValueError(f"{name}: {len(a)} and {len(b)} holds, {places} places")
    for i, (x, y) in enumerate(zip(a, b)):
        for n, (p, q) in enumerate(zip(x, y)):
            if p != q:
                raise ValueError(f"{name}: hold {i}, pass {n}: the game's pitch is {p}, the original's {q}")
    if sum(map(any, a)) < 3:
        raise ValueError(f"{name}: too few holds move the pitch")
    print(f"{name} hold PASS: {places} places, {sum(min(map(len, h)) for h in zip(a, b))} passes with the original's pitch steps")


BUTTONS = {"held", "pad", "on", "cyaw", "cpitch"}      # all that may differ: L2 is held too, and the crosshair is 2.0's


def same_play(name, mine, original):
    """Each pass of the two runs, and each shot in flight, is the same but for BUTTONS."""
    def passes(log):
        out, shots = [], []
        for kind, v in log:
            if kind == "T":
                shots.append(v)
            elif kind == "P":
                out.append(({k: x for k, x in v.items() if k not in BUTTONS}, shots))
                shots = []
        return out
    a, b = passes(mine), passes(original)
    if len(a) != len(b):
        raise ValueError(f"{name}: {len(a)} against {len(b)} passes")
    for (x, s), (y, r) in zip(a, b):
        wrong = [f"{k} {x[k]}, the original's {y[k]}" for k in x if x[k] != y[k]] + ([f"shots {s}, the original's {r}"] if s != r else [])
        if wrong:
            raise ValueError(f"{name}: unlike the original at pass {x['n']}: {'; '.join(wrong)}")
    locked = [sum(kind == "A" and v[0] == 1 for kind, v in log) for log in (mine, original)]
    flying = sum(len(s) for _, s in a)
    if min(locked) < 40 or flying < 20:
        raise ValueError(f"{name}: {locked} passes locked and {flying} places of shots prove nothing")
    print(f"{name} original PASS: {len(a)} passes the same, {locked[0]} locked, {len({x['yaw'] for x, _ in a})} headings, {flying} places of shots")


# --- the cases: name -> (script, arguments, scheme) ---
PLACES = {"near": (250, 0, 0), "far": (1500, 0, 0), "lower": (400, 0, 300), "low_near": (120, 0, 200), "higher": (700, 0, -400), "over": (0, 0, -300), "same": (0, 0, 0),
          "under": (0, 0, 150), "behind": (-600, 0, 0), "behind_low": (-250, 0, 200), "side": (0, 700, 100)}
START = "*pad .1400 *calm .4 "


def geometry(names, lock="+2+1", fire="A", aim="*stick:0,0 "):
    """Each place: a hold with shots, let go, shots standing, shots running, the stance without the lock."""
    s = START + "*foe:none " + aim
    for name in names:
        s += f"={name} *foe:%d,%d,%d {lock} .16 {lock}+{fire} .40 - .4 +{fire} .24 - .4 +Up .6 +Up+{fire} .16 - .6 +2 .4 +2+{fire} .16 - .20 *foe:none .4 " % PLACES[name]
    return s


def mouse(names):
    """The user's own settings and devices: keyboard and mouse, the right button holding R2 and L2, run and shoot."""
    s = ".1400 *calm .4 *foe:none *look:3,-20 .6 "
    for name in names:
        s += f"={name} *foe:%d,%d,%d *right:1 .16 *down .40 *up .4 *right:0 .4 *down .20 *up .4 *look:0,7 +W .6 *down .16 *up .4 - .6 *foe:none " % PLACES[name]
    return s


def natural(on):
    """The enemies the route meets, a long hold and taps, standing and running."""
    lock = "+2+1" if on else "+2"
    s = "*pad .1400 "
    for _ in range(6):
        s += f"{lock} .3 - .12 +A .16 - .10 {lock}+A .40 - .6 +Up+A .20 - .10 +Z+A .30 - .10 "
    return s


def weapon(slot, lock="+2+1"):
    """A special weapon (Triangle): at a low target, let go, standing, running. One a run: its program must not go while its shots are up."""
    return START + (f"*foe:none *weapon:{slot} .90 *foe:300,0,250 {lock} .16 {lock}+S .60 - .10 +S .40 - .10 +Up .6 +Up+S .24 - .10 *foe:none .30 ")


def switch(lock="+2+1"):
    """The nearest target changes in the hold: the game has none for its 24 passes (Nearobj_pick_nearest), then the next one."""
    return START + f"*foe:120,0,200 {lock} .16 {lock}+A .24 *foe:none .24 *foe:700,0,0 .40 *foe:700,0,-300 .30 - .4 +A .20 - .10 "


def kill(lock="+2+1"):
    """The enemies the route meets, shot in a long hold until none is left, and on."""
    return f"*pad .1400 *look:0,30 .4 {lock} .10 {lock}+A .400 - .4 +A .30 - .10 +Up+A .20 - .10 "


def devices(on):
    """L2 alone (the quick turn), the keys, the stick; a tap of every length; a target that dies in the hold; hold in a jump; R2 after L2."""
    s = START + "*foe:300,0,250 *look:0,-15 .4 +1 .20 - .20 +A .10 - .10 +1+A .30 - .20 "
    s += "".join(f"+2+1 .{n} - .3 +A .12 - .12 " for n in (1, 2, 3, 5, 8, 13))
    s += "+2+1 .20 +2+1+A .20 *foe:none .20 *foe:300,0,250 .20 *look:0,25 .10 *stick:0,12000 .20 *stick:0,0 .10 - .10 +A .20 - .20 "
    s += "+Up+Z .4 +2+1 .6 +2+1+A .30 - .20 +Up+Z .4 +1+A .30 - .30 +A .16 - .10 "
    s += "*foe:none .4 +1 .6 *look:0,20 .4 +1+2 .10 +1+2+A .20 - .20 "      # L2, the look, then R2
    return s


def keys(on):
    """No pad: the keys of 2.0 (2 the stance, Q L2, F fire) and the mouse's right button, through START, the Options screen and a lost focus."""
    s = ".1400 *calm .4 *foe:300,0,250 *look:0,-30 .6 +2+Q .20 +2+Q+F .20 - .4 +F .20 - .4 "
    s += "*right:1 .20 menu~Return .20 play~Return .10 *down .16 *up .4 *right:0 .4 *down .16 *up .4 "
    s += "*right:1 .20 menu~Return .25 *right:0 .10 play~Return .4 *down .16 *up .4 "
    s += "*right:1 .20 menu~Return .25 *right:0 .4 W W W .12 Space ?options .20 *right:1 *look:0,90 .4 *right:0 .4 E ?menu .10 *right:1 .4 play~Return .10 *right:0 .6 *down .16 *up .4 "
    s += "*right:1 .20 *focus:0 .20 *right:0 .4 *focus:1 .6 *down .16 *up .4 *right:1 .10 *right:0 .4 *down .16 *up .10 "
    return s


def saving():
    """The save screen of save anywhere, entered out of a hold and left into one."""
    return (".1400 *calm .4 *foe:300,0,250 *look:0,-30 .4 *right:1 .20 menu~Return .25 *right:0 .4 W W W .12 Space ?main6 *right:1 *look:0,60 .60 *right:0 .4 E .60 *right:1 .4 "
            "play~E .10 *down .16 *up .4 *right:0 .6 *down .16 *up .10")


def pages():
    """Each line of START, opened with the button held in play and let go or pressed again on the page."""
    s = ".1400 *calm .4 *foe:300,0,250 *look:0,-30 .4 "
    for n in range(5):
        s += f"*right:1 .20 menu~Return .60 {'S ' * n}Space .40 {'*right:0 ' if n % 2 else ''}*look:0,40 .20 play~E,Return {'*right:1 ' if n % 2 else ''}.10 *right:0 .4 *down .16 *up .6 "
    return s


def shop(card):
    """Continue with the button held through the title and the load; the walk is the recording's (1.0), then the talk, the lists and START's pages again in 2.0."""
    lines = (ROOT / "config/pc_play_road_stage10_shop.press").read_text().splitlines(True)
    cut = ROOT / "build/pc/lock-card/shop.press"         # with its cd: presses, which join.route leaves out: they are the Continue
    cut.write_text("".join(x for x in lines if x.startswith("cd:") or x.startswith("pass:") and int(x[5:].split()[0]) < 10740))
    return {"shop": ("*right:1 ?game ?play .30 *right:0 .4 *scheme:0 ?text *scheme:1 *look:0,-20 *right:1 *look:0,30 ?choice .20 *right:0 .10 *right:1 ?main4 .200 *right:0 .30 *right:1 "
                     "*look:0,25 ?play .10 *right:0 .4 *right:1 *foe:300,0,250 .20 *right:0 .10",
                     ["--press-file", str(cut), "--card1", str(card), "--card1-scratch"], "2.0")}


def city_card():
    """The card of the City Hall save, made by the release checker from its press files and their parents'."""
    import scheme_game
    folder = ROOT / "build/pc/lock-card"
    folder.mkdir(parents=True, exist_ok=True)
    scheme_game.ROAD = "card-cityhall-unforged-heal"
    return scheme_game.road_card(folder)[0].resolve()


def broken():
    """A text and a scene that begin while the lock follows a target: the button held through them, let go in them; the look moves in each.

    The texts are two of the first ruin that close on Space (others, 0 and 12 among them, stay up for good, with or without the button)."""
    s = ".1400 *calm .4 *foe:300,0,250 *look:0,-30 .4 "
    for begin, end in [("*talk:0,2 ?text", "play~Space"), ("*talk:2,3 ?text", "play~Space"), ("*hands:64", "*hands:0"), ("*hands:32", "*hands:0")]:
        for let_go in ("", "*right:0 "):
            s += f"*right:1 .20 {begin} .4 *look:0,20 .10 {let_go}.10 {end} .10 *right:0 .6 *down .16 *up .10 "
    return s


def scene():
    """New Game: the button held into and out of the scene, a text box, the first door."""
    return ("*right:1 .200 *right:0 title~Return .30 Return ?game *right:1 scene~Space .60 *look:0,40 .10 free~Space .10 *down .10 *up *right:0 .4 *look:3,-20 .6 *right:1 .10 free~Space "
            "*right:0 text~W *right:1 .20 *foe:200,0,200 .10 *right:0 play~D,Space .20 *down .16 *up .10")


DEATH = join.route("death", 1395) if (ROOT / "config/pc_play_death.press").is_file() else []
KEEN = ["--option", "game.run_and_shoot=on"]
CASES = {
    "geometry1": (geometry(list(PLACES)[:6]), DEATH + KEEN, "2.0"), "geometry2": (geometry(list(PLACES)[6:]), DEATH + KEEN, "2.0"),
    "original1": (geometry(list(PLACES)[:6], "+2"), DEATH, "1.0"), "original2": (geometry(list(PLACES)[6:], "+2"), DEATH, "1.0"),
    "mouse1": (mouse(list(PLACES)[:6]), DEATH + KEEN, "2.0"), "mouse2": (mouse(list(PLACES)[6:]), DEATH + KEEN, "2.0"),
    **{f"weapon{n}": (weapon(n), DEATH + KEEN, "2.0") for n in range(2, 14)}, **{f"weapon{n}_original": (weapon(n, "+2"), DEATH, "1.0") for n in range(2, 14)},
    "switch": (switch(), DEATH + KEEN, "2.0"), "switch_original": (switch("+2"), DEATH, "1.0"),
    "kill": (kill(), DEATH + KEEN, "2.0"), "kill_original": (kill("+2"), DEATH, "1.0"),
    "saving": (saving(), DEATH + KEEN + ["--option", "game.save_anywhere=on"], "2.0"),
    "skates": (START + "*foe:300,0,250 *look:0,-15 .4 *skates +X .60 +X+Up .30 +X+Up+2+1 .20 +X+2+1+A .30 +X+Up .20 +X+Up+A .20 - .4 +A .20 - .20 +2+1 .20 +X+2+1 .20 +X+1+A .20 - .20 +A .20 - .20",
               DEATH + KEEN, "2.0"),
    # nobody presses anything but the lock: the title's demos
    "demo": ("*right:1 *look:0,40 .5000 *right:0 .4", [], "2.0"),
    "devices": (devices(True), DEATH + KEEN, "2.0"), "keys": (keys(True), DEATH + KEEN, "2.0"),
    "pages": (pages(), DEATH + KEEN, "2.0"),
    # the first ruin's question ("read again?"): the recording's answer comes 60 passes later; the button is held into it, let go and pressed again in it
    "question": (".1300 *look:0,-20 *right:1 ?choice *look:0,40 .20 *right:0 .6 *right:1 ?play .10 *calm *foe:300,0,250 .20 *down .16 *up .4 *right:0 .6 *down .16 *up .10",
                 (join.route("death", 1395, (1339, 60)) if DEATH else []) + KEEN, "2.0"),
    "broken": (broken(), DEATH + KEEN, "2.0"),
    "scene": (scene(), KEEN + ["--option", "game.fast_loading=on"], "2.0"),
    # hit once on the route, then his life is 1: the next hit throws him out of the hold, GAME OVER
    "dying": (".1347 *look:0,-20 ?act12 *life:1 *right:1 .30 *right:0 .2 *right:1 ?main9 .60 *right:0 .30", join.route("death") + KEEN, "2.0"),
    # recorded in scheme 1.0: 2.0 comes on at the place itself
    # a lock, let go before the door's button comes, and pressed again before the door takes the pad
    "area": (".3966 *scheme:1 *look:0,-20 *right:1 .8 *right:0 .11 *right:1 ?main2 ?play .20 *right:0 .6 *foe:300,0,250 *right:1 .30 *right:0 .6",
             join.route("area2", 4000, (3966, 24)) + KEEN, "1.0"),
    # into the town, where he has no weapon
    "stage": (".32646 *scheme:1 *look:0,-20 *right:1 .6 *right:0 ?main1 *right:1 ?stage4 .40 *foe:300,0,250 .20 *right:0 .10 *down .10 *up .10", join.route("stage4") + KEEN, "1.0"),
    "boss": (".11000 *scheme:1 *look:0,-20 " + "*right:1 .16 *down .40 *up .4 *right:0 .4 *down .20 *up .4 +W .6 *down .16 *up .4 - .4 +S .10 - .6 " * 6,
             join.route("kattelox", 11000) + KEEN, "1.0"),
    "natural": (natural(True), DEATH + KEEN, "2.0"), "natural_original": (natural(False), DEATH, "1.0")}


def held_cases(seeds):
    """2.0 without run and shoot, which the original has not."""
    kinds = [("", "+2+1", "2.0"), ("r2", "+2", "2.0"), ("_original", "+2", "1.0")]      # a gamepad's R2 locks on alone, as the original's
    return {f"held{n}{kind}": (held_play(int(n), lock), DEATH, scheme) for n in seeds for kind, lock, scheme in kinds}


PAIRS = [("geometry1", "original1", 6), ("geometry2", "original2", 5), ("mouse1", "original1", 6), ("mouse2", "original2", 5)]


def dice(seed, lock):
    """Random play in the first ruin with staged targets; `lock` False: the same without the lock-on key (a gamepad's button levels his aim: judge)."""
    rng = random.Random(seed)
    s = START
    for _ in range(70):
        s += rng.choice(("*foe:none ", *["*foe:%d,%d,%d " % (rng.randrange(-900, 1500), rng.randrange(-900, 900), rng.randrange(-500, 500))] * 3, "", "", ""))
        press = rng.random() < .5       # drawn in both runs: everything else stays the same
        s += f"*key:Q:{int(press and lock)} *key:2:{int(rng.random() < .6)} "
        s += rng.choice(("", f"*look:{rng.randrange(-90, 91)},{rng.randrange(-60, 61)} ", f"*look:0,{rng.randrange(-60, 61)} "))
        if rng.random() < .1:
            s += f"*stick:0,{rng.randrange(-20000, 20000)} .5 *stick:0,0 "
        s += f"+{'+'.join(rng.sample(['Up', 'Down', 'Left', 'Z', 'A', 'A', 'S'], rng.choice((1, 2))))} .{rng.randrange(1, 22)} - .{rng.randrange(1, 9)} "
    return s + "*key:Q:0 *key:2:0 .20 +A .20 - .10"


def held_play(seed, lock):
    """Holds of random length at random places, with shots standing, running and jumping between them; the look stays still and every hold has a target."""
    rng = random.Random(1000 + seed)
    s = START + "*foe:none *stick:0,0 "
    for _ in range(36):
        s += "*foe:%d,%d,%d " % (rng.randrange(-900, 1500), rng.randrange(-900, 900), rng.randrange(-400, 400))
        s += rng.choice(("", "", "+Up+Z .5 ")) + f"{lock} .{rng.randrange(1, 40)} {lock}+A .{rng.randrange(1, 40)} - .{rng.randrange(1, 9)} "
        s += rng.choice(("", "+A .12 - .4 ", "+Up .9 - .4 ", "+Up+A .14 - .4 ", "+Z .4 +A .10 - .20 "))
    return s + "- .20"


def sideways(seed, kind):
    """Holds of one staged target each, standing. Once locked the look goes sideways as fast as the device can, to either side, and rests again before the
    button is let go. Every word takes one pass and .N one more than N, so the three scripts keep step. `kind`: a gamepad's stick with R2, the mouse with its
    right button, or the original, where nothing looks."""
    rng = random.Random(4000 + seed)
    s = START + "*foe:none *stick:0,0 "
    for _ in range(24):
        s += "*foe:%d,%d,%d " % (rng.randrange(-900, 1500), rng.randrange(-900, 900), rng.randrange(-400, 400))
        n, side, y = rng.randrange(20, 60), rng.choice((-1, 1)), rng.randrange(-32767, 32768)
        s += "*right:1 .40 +A " if kind == "mouse" else "+2 .40 +2+A "
        s += {"stick": f"*stick:{32767 * side},{y} .1 " + ".1 " * (n - 1), "mouse": f"*look:{400 * side},0 " * (2 * n + 1), "original": "*stick:0,0 " + ".1 " * n}[kind]
        s += "*stick:0,0 - .2 *right:0 .40 " if kind == "mouse" else "*stick:0,0 +2 .2 - .40 "
        s += rng.choice(("", "+A .12 - .24 ", "+Up .9 - .24 ", "+Up+A .14 - .24 "))
    return s + "- .20"


def side_cases(seeds):
    fast = ["--option", "controls.stick_sensitivity=10"]
    kinds = [("stick", fast, "2.0"), ("mouse", [], "2.0"), ("original", [], "1.0")]
    return {f"side{n}{'_' if kind == 'original' else ''}{kind}": (sideways(int(n), kind), DEATH + options, scheme) for n in seeds for kind, options, scheme in kinds}


def wild(seed):
    """Anything a player at mouse and keyboard may do with the right button, in any order."""
    rng = random.Random(2000 + seed)
    s = ".1400 *look:0,-20 " if seed % 2 else ".11000 *scheme:1 *look:0,-20 "
    for _ in range(60):
        s += "*life:0 " + rng.choice(("", "", "", "*right:1 ", "*right:1 ", "*right:0 "))
        s += rng.choice(("", f"*look:{rng.randrange(-200, 201)},{rng.randrange(-60, 61)} ")) + rng.choice(("*down ", "*up ", ""))
        what = rng.random()
        if what < .08:
            s += f"menu~Return .{rng.randrange(1, 20)} {rng.choice(('*right:0 ', '*right:1 ', ''))}*look:0,{rng.randrange(-60, 61)} play~Return "
        elif what < .13:
            s += f"*focus:0 .{rng.randrange(1, 12)} *focus:1 "
        elif what < .4:
            s += "*foe:%d,%d,%d " % (rng.randrange(-900, 1500), rng.randrange(-900, 900), rng.randrange(-500, 500))
        elif what < .6:
            s += rng.choice(("*foe:none ", "*foe:real ", "*foe:real "))
        s += f"+{'+'.join(rng.sample(['W', 'S', 'A', 'D', 'Space', 'E', 'Q', '2', 'F', 'Left_Shift'], rng.choice((1, 1, 2, 3))))} .{rng.randrange(1, 26)} - .{rng.randrange(1, 14)} "
    return s + "*up *right:0 .20 *down .10 *up .10"


def twins(name, with_lock, without):
    """The player's own pitch is the same on every pass; so is the shot's and the crosshair's where the game followed no target in either run."""
    if len(with_lock) != len(without):
        raise ValueError(f"{name}: {len(with_lock)} against {len(without)} passes")
    free = 0
    for a, b in zip(with_lock, without):
        if b["locked"]:
            raise ValueError(f"{name}: the run without the button locked on at pass {b['n']}")
        if a["read"] != b["read"] or a["own"] != b["own"]:
            raise ValueError(f"{name}: twins: first difference at pass {a['n']}: own {a['own']} with the button, {b['own']} without")
        if a["on"] and a["read"] and not a["locked"]:
            free += 1
            told = {*a["shots"], *b["shots"], a["cpitch"], b["cpitch"]}
            if told != {a["own"]}:
                raise ValueError(f"{name}: twins: pass {a['n']}: pitches {sorted(told)}, his own is {a['own']}")
    locked = sum(a["locked"] for a in with_lock)
    if locked < 40 or free < 200:
        raise ValueError(f"{name}: {locked} passes locked and {free} free prove nothing")
    print(f"{name} twins PASS: {locked} passes locked, {free} free, {sum(len(a['shots']) for a in with_lock)} shots asked")


AIM = "src/pc/features/aim/aim.c"
HOLD_FAULT = "lock steps unlike the original's"
TURN_FAULT = "lock turns him unlike the original's"
HEADING_FAULT = "heading rewritten without a look"
SIDE_FAULT = "the look turns him out of the lock"
COMPARED = (HOLD_FAULT, TURN_FAULT, HEADING_FAULT, SIDE_FAULT)     # the judge does not see these: a run beside the original's does
FAULTS = {
    "pitch left where the lock put it": [("        locked = 1;\n", "        locked = 1;\n        aim_pitch = REC16(rec, REC_AIM_PITCH);\n")],
    "look lost during the lock": [("    used = 1;\n    locked = 0;", "    int was = locked;\n    used = 1;\n    locked = 0;"),
                                  ("aim_pitch - pc_input_look_y()", "aim_pitch - (was ? 0 : pc_input_look_y())")],
    "up is down": [("aim_pitch - pc_input_look_y()", "aim_pitch + pc_input_look_y()")],
    "the lock sets out from his own pitch": [("        REC16(rec, REC_AIM_PITCH) = REC16(rec, REC_LOCK_PITCH_SPEED) = 0;\n", "")],
    "a gamepad's press leaves the old pitch": [("pad_lock == 0)) aim_pitch = 0;", "pad_lock == 0)) aim_pitch += 0;")],
    "R2 after L2 levels nothing": [("(press & pl->btn_aim) || ", "")],
    "the stick moves his pitch unseen in the lock": [("        if (pad_lock) aim_pitch = 0;\n", "")],
    "lock without a target": [("    used = 1;\n    locked = 0;", "    used = 1;")],
    "crosshair keeps the player's pitch": [("    out->pitch = shot_pitch();", "    out->pitch = aim_pitch;")],
    HOLD_FAULT: [("        locked = 1;\n", "        REC16(rec, REC_AIM_PITCH) += 1;\n        locked = 1;\n")],
    TURN_FAULT: [("        locked = 1;\n", "        ((PL_WORK *)rec)->rot.y += 1;\n        locked = 1;\n")],
    SIDE_FAULT: [("    if (looked) pl->rot.y = heading;\n", "")],
    HEADING_FAULT: [("        if (pc_input_look_x() != 0) pl->rot.y", "        pl->rot.y")]}


# what a run must have shown, or it is no test of its name: a pass that fits
NEED = {"saving": lambda p: p["main"] == 6, "keys": lambda p: p["main"] == 4, "scene": lambda p: p["scene"],
        "dying": lambda p: p["main"] == 9, "stage": lambda p: p["stage"] == 4, "skates": lambda p: p["read"] and p["act"] == SKATE,
        "pages": lambda p: p["main"] == 4, "shop": lambda p: p["choice"], "question": lambda p: p["choice"], "broken": lambda p: p["window"]}
UNARMED = ("stage", "shop")      # no weapon there: the crosshair says the pitch
PAGES = 4                        # so many of START's steps (Start_menu_step's first byte) `pages` must open


def lists(rows):
    """The stretches in which a list waits for his answer. In play: the game's own state 3, after the first pass in which the pad moved him. The load screen of
    Continue has lists of its own before that."""
    out, played, last = [], False, None
    for p in rows:
        played = played or p["main"] == 3 and p["read"]
        now = (p["choice"], played and p["main"] == 3)
        if p["choice"] and now != last:
            out.append({"op": p["choice"], "play": now[1], "first": p["n"], "held": 0})
        if p["choice"]:
            out[-1]["last"] = p["n"]
            out[-1]["held"] += p["pad"] & (L2 | R2) == L2 | R2
        last = now
    return out


def out_of_lock(rows):
    """The passes in play in which a text came up, and those in which the pad was taken from him without one, right after a pass that ended locked."""
    texts, taken = [], []
    for a, b in zip(rows, rows[1:]):
        if a["locked"] and b["main"] == 3:
            if b["window"] and not a["window"]:
                texts.append(b["n"])
            elif a["read"] and not b["read"] and not b["window"]:
                taken.append(b["n"])
    return texts, taken


def shown(name, rows):
    """The run has the state it is named for, and his own shots after it (but for GAME OVER)."""
    at = [i for i, p in enumerate(rows) if NEED[name](p)]
    if not at or name != "dying" and name not in UNARMED and not any(p["shots"] for p in rows[at[-1]:]):
        raise ValueError(f"{name}: the run never came to what it is to show, or no shot came after it (acts {sorted({p['act'] for p in rows})})")
    steps = sorted({p["page"] for p in rows if p["main"] == 4})
    if name == "pages" and len(steps) < PAGES:
        raise ValueError(f"pages: START showed its steps {steps} only")
    if name == "shop" and not steps:
        raise ValueError("shop: START was never open")
    if name == "broken":
        texts, taken = out_of_lock(rows)
        print(f"broken: a text came up out of a lock at passes {texts}, the pad was taken out of one at passes {taken}")
        if len(texts) < 4 or len(taken) < 4:
            raise ValueError(f"broken: {len(texts)} texts and {len(taken)} scenes began in a lock, 4 of each are asked for")
    spans = lists(rows)
    held = sum(s["held"] for s in spans if s["play"])
    for s in spans:
        print(f"{name}: list {s['op']:#x} {'in play' if s['play'] else 'not in play'}, passes {s['first']}-{s['last']}, button held in {s['held']}")
    if name in ("shop", "question") and held < HELD_LISTS:
        raise ValueError(f"{name}: a list of answers was up in play with the button held in {held} passes only")
    print(f"{name} shown: {len(at)} passes, first {rows[at[0]]['n']}, last {rows[at[-1]]['n']}" + (f", START steps {steps}" if steps else ""))


def plays_alike(name, mine, original):
    try:
        same_play(name, mine, original)
    except ValueError as exc:
        print(f"  {exc}")
        return False
    return True


def faults(folder):
    """Each fault, built and played in turn, must turn the judge red in `devices` (a gamepad's lock, which levels his own pitch in every pass) or in `dice1` (random
    play with the lock-on key, which leaves it to him); HOLD_FAULT: the comparison of `geometry1` with the original;
    TURN_FAULT and HEADING_FAULT: random holds against the original's; SIDE_FAULT: the look sideways in the lock, stick and mouse, against the original's;
    the program without them is green first. All are played before a fault that stayed green ends it."""
    cases, green = {**CASES, "dice1": (dice(1, True), DEATH + KEEN, "2.0")}, []
    source = (ROOT / AIM).read_text()
    try:
        for name, edits in {"none": [], **FAULTS}.items():
            text = source
            for old, new in edits:
                if text.count(old) != 1:
                    raise RuntimeError(f"fault {name}: {text.count(old)} sites")
                text = text.replace(old, new)
            (ROOT / AIM).write_text(text)
            join.make(name)
            here = folder / name.replace(" ", "-").replace("'", "")
            game = join.build(here, "pc_lock_live.c", WRAPS)
            wanted = ["devices", "dice1"] * (name not in COMPARED) + ["geometry1", "original1"] * (name in ("none", HOLD_FAULT))
            wanted += ["held2", "held2_original"] * (name in ("none", TURN_FAULT, HEADING_FAULT))
            wanted += ["side1stick", "side1mouse", "side1_original"] * (name in ("none", SIDE_FAULT))
            logs = {n: play(game, here, n, cases[n]) for n in wanted}
            try:
                for n in ("devices", "dice1"):
                    if n in logs:
                        try:
                            judge(logs[n])
                        except ValueError as exc:
                            raise ValueError(f"{n}: {exc}") from exc
                if "held2" in logs:
                    same_play(name, logs["held2"], logs["held2_original"])
                red = [n for n in ("side1stick", "side1mouse") if n in logs and not plays_alike(n, logs[n], logs["side1_original"])]
                if red:
                    raise ValueError(f"{' and '.join(red)} unlike the original") if len(red) == 2 or not edits else RuntimeError(f"fault {name}: only {red[0]} is red")
                if "geometry1" in logs:
                    same_hold(name, logs["geometry1"], logs["original1"], 6)
            except ValueError as exc:
                if not edits:
                    raise RuntimeError(f"red without a fault: {exc}") from exc
                print(f"fault {name}: RED: {exc}")
            else:
                if edits:
                    green.append(name)
                print(f"fault {name}: NOT RED" if edits else "without a fault: green")
    finally:
        (ROOT / AIM).write_text(source)
    if green:
        raise RuntimeError(f"the check stayed green with {len(green)} faults: {'; '.join(green)}")


def play(game, folder, name, case, **more):
    """One run; MORE: other variables of the probe. What the game printed stays in NAME.out."""
    from test_options_live import DISC, DUMMY
    script, args, scheme = case
    log, home = folder / f"{name}.log", folder / f"home-{name}"
    log.unlink(missing_ok=True)
    home.mkdir(parents=True, exist_ok=True)
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, "LIVE_LOG": str(log), **more}
    if "--press-file" in args:      # beside a window only the recorder takes a press file
        args = ["--jev-record", "--jev-log", str((folder / f"{name}.pad").relative_to(ROOT)), *args]
    done = subprocess.run(original.checked([str(game), "--play", "--no-launcher", "--chd", str(DISC), *([] if "--card1" in args else ["--no-card1"]), "--no-audio", "--scale", "2",
                                            *original.options(renderer="original", cd_timing="--cd-timing" in args), *args, "--option", f"controls.scheme={scheme}"]),
                          cwd=ROOT, env=env, capture_output=True, text=True, timeout=1500)
    (folder / f"{name}.out").write_text(done.stdout + done.stderr)
    if done.returncode:
        raise ValueError(f"{name}: exit {done.returncode}\n{done.stdout[-500:]}\n{done.stderr[-800:]}")
    return read(log.read_text())


CASES |= held_cases([1, 2]) | side_cases([1])
if __name__ == "__main__":
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    mode = sys.argv.pop(1) if sys.argv[1].startswith("--") else ""
    here = ROOT / "build/pc/lock"
    if mode not in ("", "--survey", "--twins", "--original", "--wild", "--shop", "--fault"):
        raise SystemExit(__doc__)
    if mode == "--fault":
        faults(here)
        raise SystemExit(0)
    names = list(CASES) if sys.argv[1:] == ["all"] else sys.argv[1:]
    if mode == "--twins":
        CASES = {f"dice{seed}{'' if lock else '-without'}": (dice(int(seed), lock), DEATH + KEEN, "2.0") for seed in names for lock in (True, False)}
        names = list(CASES)
    if mode == "--original":
        CASES = held_cases(names) | side_cases(names)
        names = list(CASES)
    if mode == "--shop":
        CASES = shop(city_card())
        names = list(CASES)
    if mode == "--wild":
        CASES = {f"wild{n}": (wild(int(n)), (DEATH if int(n) % 2 else join.route("kattelox", 11000)) + KEEN, "2.0" if int(n) % 2 else "1.0") for n in names}
        names = list(CASES)
    program = join.build(here, "pc_lock_live.c", WRAPS)
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {n: pool.submit(play, program, here, n, CASES[n]) for n in names}
    bad, judged, logs = 0, {}, {}
    for n in names:
        try:
            played = logs[n] = runs[n].result()
            if mode in ("", "--survey"):
                survey(n, played)
            if mode != "--survey":
                judged[n] = judge(played)
                p = judged[n]
                print(f"{n} PASS: {len(p)} passes, {sum(x['locked'] for x in p)} locked, {sum(len(x['shots']) for x in p if x['locked'])} + "
                      f"{sum(len(x['shots']) for x in p if not x['locked'])} shots asked in the lock and outside, {sum(not x['read'] for x in p)} passes without the pad")
                if n in NEED:
                    shown(n, p)
                if mode == "--wild" and (sum(x["locked"] for x in p) < 40 or sum(len(x["shots"]) for x in p) < 10):
                    raise ValueError("too little happened to prove anything")
            if n.endswith("-without") and n[:-8] in judged:
                twins(n[:-8], judged[n[:-8]], judged[n])
        except ValueError as exc:
            print(f"{n} FAIL {exc}")
            bad = 1
    for n in names if mode != "--survey" else ():
        other = re.sub("(r2|stick|mouse)$", "", n) + "_original"
        if n.startswith(("held", "side", "weapon")) and n in logs and other in logs:
            try:
                same_play(n, logs[n], logs[other])
            except ValueError as exc:
                print(f"{n} original FAIL {exc}")
                bad = 1
    for n, other, places in PAIRS if mode in ("", "--survey") else ():
        if n in logs and other in logs:
            try:
                same_hold(n, logs[n], logs[other], places)
            except ValueError as exc:
                print(f"{n} hold FAIL {exc}")
                bad = 1
    raise SystemExit(bad)
