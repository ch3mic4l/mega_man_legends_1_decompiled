"""What the lock-on button does to the shots, in the real game. Run in a disposable MJS checkout after building pc_game.

    lock_aim.py CASE...          plays the cases and judges them; `all` is every case
    lock_aim.py --survey CASE... the same runs, their table only: nothing is judged (how the fault was reproduced)
    lock_aim.py --twins SEED...  random play, each seed with and without the lock-on button
    lock_aim.py --fault          breaks the program on purpose (the checkout's source): passes when the check goes red, each fault of FAULTS

The definition (judge), kept by a model of its own from the events of tests/pc_lock_live.c, never from aim.c:
    OWN     the player's pitch: 0 at a spawn point, plus the look of every pass in which the game read the pad for him, within +-0x200. Nothing else
            moves it: the lock-on button, a target and the end of either do not.
    LOCKED  from the aim stance's step with a target up to the next pass that reads the pad, or that ends without having read it.
    A shot asks for its pitch: locked, it is told the game's own +0x108; else OWN. The crosshair says the same, and his heading.
TWIN (twins): the same script with and without the lock-on button gives the same OWN on every pass, and the same shot pitch wherever neither is locked.
The runs with scheme 1.0 are the original: R2 alone locks there. They are the comparison for how near a locked shot comes to its target."""
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import random
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import crosshair_join as join  # noqa: E402

WRAPS = ("pc_hook_player_input", "pc_hook_aim_pitch", "pc_hook_player_placed", "Camera_get_shot_pitch", "Nearobj_pick_nearest")
FIELDS = ("n main stage scene window kind act held fire life x y z yaw g108 target type tx ty tz gauge campitch camaim mx my mz on cyaw cpitch").split()
SIZES = {"H": 1, "A": 2, "S": 1, "Z": 0, "T": 9, "P": len(FIELDS)}
LIMIT = 0x200
L2, R2 = 0x0100, 0x0200      # the buttons of button layout 0 in the record's held word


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
    for kind, v in log:
        if kind == "Z":
            own = 0
        elif kind == "H":
            own = max(-LIMIT, min(LIMIT, own + v[0]))
            read_pad, locked = True, False
        elif kind == "A":
            locked, lock_pitch = v[0] == 1, v[1]
            if not locked:
                shots.append(("the stance", v[1], own))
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
    """Each shot of his from its first row to its last: launch pitch (from its velocity), places, the pass it was first seen in."""
    live, out, now = {}, [], {}
    for kind, v in log:
        if kind == "T":
            now[v[0]] = v
        elif kind == "P":
            for slot, t in now.items():
                f = live.get(slot)
                if f is None or f["type"] != t[1]:
                    speed = math.hypot(*t[6:9])
                    if not speed:
                        continue
                    f = live[slot] = {"type": t[1], "n": v["n"], "way": [], "pitch": round(math.asin(t[7] / speed) * 4096 / math.tau),
                                      "foe": (v["tx"], v["ty"], v["tz"]) if v["target"] else None}
                    out.append(f)
                f["way"].append(tuple(t[3:6]))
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


def weapons(slots, lock="+2+1"):
    """Every special weapon (Triangle): at a low target, let go, standing, running."""
    s = START + "*foe:none "
    for slot in slots:
        s += (f"=weapon{slot} *weapon:{slot} .70 *foe:300,0,250 {lock} .16 {lock}+S .50 - .10 +S .30 - .10 +Up .6 +Up+S .16 - .10 *foe:none .30 ")
    return s


def devices(on):
    """L2 alone (the quick turn), the keys, the stick; a tap of every length; a target that dies in the hold; hold in a jump."""
    s = START + "*foe:300,0,250 *look:0,-15 .4 +1 .20 - .20 +A .10 - .10 +1+A .30 - .20 "
    s += "".join(f"+2+1 .{n} - .3 +A .12 - .12 " for n in (1, 2, 3, 5, 8, 13))
    s += "+2+1 .20 +2+1+A .20 *foe:none .20 *foe:300,0,250 .20 *look:0,25 .10 *stick:0,12000 .20 *stick:0,0 .10 - .10 +A .20 - .20 "
    s += "+Up+Z .4 +2+1 .6 +2+1+A .30 - .20 +Up+Z .4 +1+A .30 - .30 +A .16 - .10 "
    return s


def keys(on):
    """No pad: the keys of 2.0 (2 the stance, Q L2, F fire) and the mouse's right button, through START, the Options screen and a lost focus."""
    s = ".1400 *calm .4 *foe:300,0,250 *look:0,-30 .6 +2+Q .20 +2+Q+F .20 - .4 +F .20 - .4 "
    s += "*right:1 .20 menu~Return .20 play~Return .10 *down .16 *up .4 *right:0 .4 *down .16 *up .4 "
    s += "*right:1 .20 menu~Return .25 *right:0 .10 play~Return .4 *down .16 *up .4 "
    s += "*right:1 .20 menu~Return .25 Up Up .12 Space ?options .20 *look:0,90 .4 LShift .20 play~Return .10 *right:0 .6 *down .16 *up .4 "
    s += "*right:1 .20 *focus:0 .20 *right:0 .4 *focus:1 .6 *down .16 *up .4 *right:1 .10 *right:0 .4 *down .16 *up .10 "
    return s


def scene():
    """New Game: the button held into and out of the scene, a text box, the first door."""
    return ("title~Return .30 Return ?game *right:1 scene~Space .60 *look:0,40 .10 free~Space .10 *down .10 *up *right:0 .4 *look:3,-20 .6 *right:1 .10 free~Space "
            "*right:0 text~W *right:1 .20 *foe:200,0,200 .10 *right:0 play~D,Space .20 *down .16 *up .10")


DEATH = join.route("death", 1395) if (ROOT / "config/pc_play_death.press").is_file() else []
KEEN = ["--option", "game.run_and_shoot=on"]
CASES = {
    "geometry1": (geometry(list(PLACES)[:6]), DEATH + KEEN, "2.0"), "geometry2": (geometry(list(PLACES)[6:]), DEATH + KEEN, "2.0"),
    "original1": (geometry(list(PLACES)[:6], "+2"), DEATH, "1.0"), "original2": (geometry(list(PLACES)[6:], "+2"), DEATH, "1.0"),
    "mouse1": (mouse(list(PLACES)[:6]), DEATH + KEEN, "2.0"), "mouse2": (mouse(list(PLACES)[6:]), DEATH + KEEN, "2.0"),
    "weapons1": (weapons(range(2, 8)), DEATH + KEEN, "2.0"), "weapons2": (weapons(range(8, 14)), DEATH + KEEN, "2.0"),
    "devices": (devices(True), DEATH + KEEN, "2.0"), "keys": (keys(True), DEATH + KEEN, "2.0"),
    "scene": (scene(), KEEN + ["--option", "game.fast_loading=on"], "2.0"),
    # the last enemies of the route: he dies in the hold, GAME OVER, the title
    "dying": (".1347 *look:0,-20 *right:1 ?act12 .3 *right:0 ?act0 .4 *right:1 .30 *right:0 .4 *right:1 ?main9 .60 *right:0 .30", join.route("death") + KEEN, "2.0"),
    # recorded in scheme 1.0: 2.0 comes on at the place itself
    "area": (".3966 *scheme:1 *look:0,-20 .20 *right:1 ?main2 ?play .20 *right:0 .6 *foe:300,0,250 *right:1 .30 *right:0 .6", join.route("area2", 4000, (3966, 24)) + KEEN, "1.0"),
    "boss": (".11000 *scheme:1 *look:0,-20 " + "*right:1 .16 *down .40 *up .4 *right:0 .4 *down .20 *up .4 +W .6 *down .16 *up .4 - .4 +S .10 - .6 " * 6,
             join.route("kattelox", 11000) + KEEN, "1.0"),
    "natural": (natural(True), DEATH + KEEN, "2.0"), "natural_original": (natural(False), DEATH, "1.0")}


def dice(seed, lock):
    """Random play in the first ruin with staged targets; `lock` False: the same without the lock-on button."""
    rng = random.Random(seed)
    s = START
    for _ in range(70):
        s += rng.choice(("*foe:none ", *["*foe:%d,%d,%d " % (rng.randrange(-900, 1500), rng.randrange(-900, 900), rng.randrange(-500, 500))] * 3, "", "", ""))
        press = rng.random() < .5       # drawn in both runs: everything else stays the same
        s += f"*l2:{int(press and lock)} *r2:{int(rng.random() < .6)} "
        s += rng.choice(("", f"*look:{rng.randrange(-90, 91)},{rng.randrange(-60, 61)} ", f"*look:0,{rng.randrange(-60, 61)} "))
        if rng.random() < .1:
            s += f"*stick:0,{rng.randrange(-20000, 20000)} .5 *stick:0,0 "
        s += f"+{'+'.join(rng.sample(['Up', 'Down', 'Left', 'Z', 'A', 'A', 'S'], rng.choice((1, 2))))} .{rng.randrange(1, 22)} - .{rng.randrange(1, 9)} "
    return s + "*l2:0 *r2:0 .20 +A .20 - .10"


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
FAULTS = {
    "pitch left where the lock put it": [("        locked = 1;\n", "        locked = 1;\n        aim_pitch = REC16(rec, REC_AIM_PITCH);\n")],
    "look lost during the lock": [("    used = 1;\n    locked = 0;", "    int was = locked;\n    used = 1;\n    locked = 0;"),
                                  ("aim_pitch + pc_input_look_y()", "aim_pitch + (was ? 0 : pc_input_look_y())")],
    "lock without a target": [("    used = 1;\n    locked = 0;", "    used = 1;")],
    "crosshair keeps the player's pitch": [("    out->pitch = shot_pitch();", "    out->pitch = aim_pitch;")]}


def faults(folder):
    """Each fault, built and played in turn, must turn the judge of `devices` red; the program without them is green first."""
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
            log = play(join.build(here, "pc_lock_live.c", WRAPS), here, "devices", CASES["devices"])
            try:
                judge(log)
            except ValueError as exc:
                if not edits:
                    raise RuntimeError(f"red without a fault: {exc}") from exc
                print(f"fault {name}: RED: {exc}")
            else:
                if edits:
                    raise RuntimeError(f"fault {name}: the check stayed green")
                print("without a fault: green")
    finally:
        (ROOT / AIM).write_text(source)


def play(game, folder, name, case):
    from test_options_live import DISC, DUMMY
    script, args, scheme = case
    log, home = folder / f"{name}.log", folder / f"home-{name}"
    log.unlink(missing_ok=True)
    home.mkdir(parents=True, exist_ok=True)
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, "LIVE_LOG": str(log)}
    if "--press-file" in args:      # beside a window only the recorder takes a press file
        args = ["--jev-record", "--jev-log", str((folder / f"{name}.pad").relative_to(ROOT)), *args]
    done = subprocess.run([str(game), "--play", "--no-launcher", "--chd", str(DISC), *([] if "--card1" in args else ["--no-card1"]), "--no-audio", "--scale", "2", *args,
                           "--option", f"controls.scheme={scheme}"], cwd=ROOT, env=env, capture_output=True, text=True, timeout=1500)
    if done.returncode:
        raise ValueError(f"{name}: exit {done.returncode}\n{done.stdout[-500:]}\n{done.stderr[-800:]}")
    return read(log.read_text())


if __name__ == "__main__":
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    mode = sys.argv.pop(1) if sys.argv[1].startswith("--") else ""
    here = ROOT / "build/pc/lock"
    if mode not in ("", "--survey", "--twins", "--fault"):
        raise SystemExit(__doc__)
    if mode == "--fault":
        faults(here)
        raise SystemExit(0)
    names = list(CASES) if sys.argv[1:] == ["all"] else sys.argv[1:]
    if mode == "--twins":
        CASES = {f"dice{seed}{'' if lock else '-without'}": (dice(int(seed), lock), DEATH + KEEN, "2.0") for seed in names for lock in (True, False)}
        names = list(CASES)
    program = join.build(here, "pc_lock_live.c", WRAPS)
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {n: pool.submit(play, program, here, n, CASES[n]) for n in names}
    bad, judged = 0, {}
    for n in names:
        try:
            played = runs[n].result()
            if mode != "--twins":
                survey(n, played)
            if mode != "--survey":
                judged[n] = judge(played)
                print(f"{n} PASS: {len(judged[n])} passes")
            if n.endswith("-without") and n[:-8] in judged:
                twins(n[:-8], judged[n[:-8]], judged[n])
        except ValueError as exc:
            print(f"{n} FAIL {exc}")
            bad = 1
    raise SystemExit(bad)
