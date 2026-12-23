"""Game-data job only. Install in the disposable clone, rebuild pc_game, then run.

The input probe replaces only the window capture condition for headless
motion. Game routes retain scripted input until the named boss takeover.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import yaml
from scheme_game import DISC, PREFIX, ROAD

LAKE = "card-cardon-chapter4"
CITY = "card-cityhall-unforged-heal"
GAME = "build/pc/pc_game"


def splice(path, old, new):
    p = Path(path)
    source = p.read_text()
    if source.count(old) != 1:
        raise ValueError(old)
    p.write_text(source.replace(old, new))


def install():
    if not os.environ.get("MJS_JOB_ID"):
        raise RuntimeError("requires disposable job clone")
    main = "src/pc/game/pc_main.c"
    # The normal headless main has no SDL dependency. Give the probe the
    # same installed headers and build ordering as the SDL input tests.
    flags = '(["-DPC_GAME_LAUNCHER"] if with_launcher else []))'
    splice("tools/pc/configure_pc.py", flags,
           flags[:-1] + ' + [f"-I{sdl_install}/include"], order_only=sdl_stamp[1])')
    hook = "static void on_input_pass(const PcPassEvent *ev) {"
    splice(main, hook, '#include "../../../tests/scheme_probe.h"\n' + hook)
    where = "    if (trace_state) {\n        static int last_main"
    splice(main, where, "    probe_pass(ev->pass);\n" + where)
    splice("src/pc/features/input/input.c", "if (captured) {", "if (captured || focused) {")


def cards(work):
    rows = yaml.safe_load(Path("config/release_milestones.yaml").read_text())["milestones"]
    by_id = {r["id"]: r for r in rows}
    chain = []
    name = LAKE
    while name != "new_game":
        chain.append(by_id[name])
        name = by_id[name].get("start", "new_game")
    config = work / "chain.yaml"
    config.write_text(yaml.safe_dump(dict(version=1, milestones=chain[::-1])))
    folder = Path("build/pc/cards")
    old = set(folder.glob("release-*.mcd"))
    subprocess.run([sys.executable, "tools/pc/release_check.py", "--no-build", "--jobs", "1",
                    "--chd", DISC, "--config", config], check=True)
    made = set(folder.glob("release-*.mcd")) - old
    result = {}
    for key in (CITY, ROAD, LAKE):
        result[key], = [p for p in made if p.name.endswith("-" + key + ".mcd")]
    return result


def replay(work, label, script, end, card=None, first=0, layout=0, extra=()):
    press = work / (label + ".press")
    press.write_text(script)
    args = [GAME, "--chd", DISC, "--no-audio", "--no-card2", "--frames", str(end),
            "--press-file", press, "--trace-state", *extra]
    args += ["--card1", card, "--card1-scratch"] if card else ["--no-card1"]
    env = dict(os.environ, SCHEME_START=str(first), SCHEME_LAYOUT=str(layout))
    if label == "door":
        env["SCHEME_DOOR"] = "1"
    if label == "name":
        env["SCHEME_NAME"] = "1"
    result = subprocess.run(args, env=env,
                            stdout=subprocess.PIPE, text=True, check=True)
    if label == "door":
        return parsed(result.stdout, "DOOR ", first, end+2)
    if label == "lake":
        samples = parsed(result.stdout, "CLICK ", 57000, first)
        radio = [r for r in samples if r[4] and not r[5] and not r[9] & 0x60]
        if ([r[0] for r in radio] != list(range(57050, 57197))
                or any(r[-3:] != (0, 32768, 32768) for r in radio)):
            raise ValueError(("radio click", radio[:1], radio[-1:]))
        print("radio click", radio[0], radio[-1], len(radio))
    prefix = "HOLD " if first else "CLICK "
    return parsed(result.stdout, prefix, first or 1, end+2)


def parsed(output, prefix, start, stop):
    rows = [tuple(map(int, line.split()[1:])) for line in output.splitlines() if line.startswith(prefix)]
    if not rows or [r[0] for r in rows] != list(range(start, stop)):
        raise ValueError((prefix, len(rows), rows[:1], rows[-1:]))
    return rows


def holds(rows, stage, layout):
    side = 1024 if layout else 128
    for tick, actual, msg, ask, flags, pad, look, fire, lock, bit, x, z in rows:
        # The lake cut-in takes control two passes after the line closes.
        # Still require the same held pad through the entire cut-in sample.
        scripted = 0x40 if stage == 11 and tick >= 57374 else 0
        if (actual != stage or ask or flags & 0x60 != scripted
                or pad != (0x8300 | side) or bit != side):
            raise ValueError(("hold", tick, actual, msg, ask, flags, pad, bit))
    active = [r for r in rows if r[2]] if stage == 11 else rows
    if not active or (stage == 11 and [r[0] for r in active] != list(range(57234, 57372))):
        raise ValueError("missing radio boundary")
    counts = [sum(bool(r[i]) for r in active) for i in (6, 7, 8)]
    positions = len({r[-2:] for r in active})
    print("boss", stage, layout, rows[0][0], rows[-1][0], "active", len(active),
          "look/fire/lock", counts, "positions", positions)
    if not all(counts) or positions < 2:
        raise ValueError("no look, shot, lock or movement")


def door(rows, held):
    # One sample in play on either side of both loads. Compare the
    # single down with the fresh-click run, including stage and mode.
    if (rows[0][2] != 3 or rows[-1][2] != 3 or rows[0][1] == rows[-1][1]
            or {r[2] for r in rows[1:-1]} != {1, 2} or len(held) != len(rows)):
        raise ValueError(("door boundary", rows[0], rows[-1], len(held)))
    for sample, actual in zip(rows, held):
        if sample[-3:] != (0, 32768, 32768) or actual != (*sample[:3], 32768):
            raise ValueError(("door mask", sample, actual))


def run(work):
    failures = []
    seen = set()

    def clicks(label, script, end, card=None, extra=()):
        rows = replay(work, label, script, end, card, extra=extra)
        states = {}
        owner = 16384
        for t, stage, mode, sub, msg, ask, wait, name, items, flags, off, on, alt in rows:
            if off or on != alt or on not in (16384, 32768):
                raise ValueError(("click", label, t, off, on, alt))
            if mode in (1, 2):
                if on != owner:
                    raise ValueError(("load owner", label, t, owner, on))
            elif (mode != 3 or ask) and on != 16384:
                raise ValueError(("menu", label, t, on))
            owner = on
            states.setdefault((mode, sub), t)
            cases = {"question": ask, "wait": wait and mode == 3 and not ask,
                     "list": items and msg > 1, "name": name, "map": mode in (7, 8),
                     "START": mode == 4, "save": mode == 6,
                     "shop": label == "shop" and 5200 < t < 8400 and ask and mode == 3}
            for key, hit in cases.items():
                if hit and (key, on) not in seen:
                    print(label, key, t, stage, mode, sub, msg, flags, off, on, alt, "list op", items)
                    seen.add((key, on))
                    if on != 16384:
                        failures.append((key, t, on))
        print(label, "first mode/step", states)
        return rows

    clicks("barrier", Path("config/pc_play_area2_barrier.press").read_text(), 6802)
    try:
        clicks("name", Path("config/pc_play_area2_barrier.press").read_text(), 1100)
    except subprocess.CalledProcessError as error:
        print("name", error)
        failures.append("name")
    for n in (0, 1, 2, 3, 4):
        script = PREFIX + "pass:740 START,6\n" + "".join(f"pass:{1240+i*100} DOWN,6\n" for i in range(n))
        clicks(f"page{n}", script + "pass:1750 CROSS,6\n", 2450)
    made = cards(work)
    shop = Path("config/pc_play_road_stage10_shop.press").read_text()
    load = "".join(s for s in shop.splitlines(True) if s.startswith("cd:"))
    route = clicks("shop", shop, 11000, made[CITY])
    start = next(i for i, r in enumerate(route) if r[0] > 5200 and r[2] == 1 and route[i-1][2] == 3)
    stop = next(i for i in range(start, len(route)) if route[i][2] == 3)
    sample = route[start-1:stop+1]
    held = replay(work, "door", shop, sample[-1][0]-1, made[CITY], sample[0][0])
    door(sample, held)
    print("door held and fresh", held[0], held[1], next(r for r in held if r[2] == 2), held[-1], len(held))
    for fault, fresh, trial in (
            ("missing", sample, held[:-1]),
            ("lost fire", sample, [held[0], (*held[1][:3], 0), *held[2:]]),
            ("fresh Cross", [sample[0], (*sample[1][:-2], 16384, 16384), *sample[2:]], held)):
        try:
            door(fresh, trial)
        except ValueError as error:
            print("rejected", fault, error)
        else:
            raise ValueError(("undetected", fault))
    clicks("map", load + "pass:7000 SELECT,6\n", 8100, made[CITY])
    save = load + "pass:7000 START,6\n" + "".join(f"pass:{7500+i*100} DOWN,6\n" for i in range(5))
    clicks("save", save + "pass:8200 CROSS,6\n", 10400, made[CITY], ("--save-anywhere",))
    lake = Path("config/pc_play_seg_lake_chained.press").read_text()
    woods = Path("config/release_inputs/charged/cdphase3-route-woods_boss_mines.press").read_text()
    for label, script, card, first, end, stage, layout in (
            ("lake", lake, LAKE, 57210, 57390, 11, 1),
            ("woods", woods, ROAD, 7336, 7440, 10, 0),
            ("mines", woods.split("pass:7336 ")[0], ROAD, 7336, 7440, 10, 1)):
        rows = []
        try:
            rows = replay(work, label, script, end, made[card], first, layout)
            print(label, "transitions", [r for i, r in enumerate(rows)
                  if not i or r[2:6] != rows[i-1][2:6]])
            holds(rows, stage, layout)
        except ValueError as error:
            print(label, error, rows[:1], rows[-1:])
            failures.append(label)
    missing = set("question wait list name map START save shop".split()) - {k for k, v in seen}
    if failures or missing:
        raise ValueError((failures, missing))


if __name__ == "__main__":
    if sys.argv[1:] == ["--install"]:
        install()
    else:
        with tempfile.TemporaryDirectory(dir="build") as directory:
            run(Path(directory))
