"""N2 observation only. Run after make and make pc in an MJS game-data job.
'prepare' relinks the test probe and saves the plain tip. Then build BASE in
the same job and run this script's saved copy with 'compare'. No input card
is modified. Continue uses forged stage numbers like ssweep.sh.
"""
from collections import Counter
import os
import math
from pathlib import Path
import random
import statistics
import subprocess
import sys
import time

WORK = Path("build/n2")
DISC = "disks/us/MEGAMAN_LEGENDS.chd"
GAME = Path("build/pc/pc_game")
START = ["--press", "cd:9+400", "START,6"]
SPAWN_STAGES = (5, 3, 4)
SPAWN_SYMBOLS = {stage: f"St{stage:02x}_entry_spawn_lists" for stage in SPAWN_STAGES}
NEW = START + ["--press", "cd:9+700", "CROSS,6"]
LOAD = START + [arg for p in (700, 800, 1100, 1300, 1500)
                for arg in ("--press", f"cd:9+{p}", "DOWN,6" if p == 700 else "CROSS,6")]


def prepare():
    import shutil
    sys.path.insert(0, str(Path("tests").resolve()))
    import test_pc_overlay as overlay
    WORK.mkdir(parents=True, exist_ok=True)
    code = '#define N2_GAME 1\n#undef NDEBUG\n' + Path("tests/pc_interp_history.c").read_text()
    if hasattr(overlay, "link_probe"):
        overlay.link_probe(WORK, code, ["pc_hook_frame"])
    else:
        overlay.build_game(WORK, code, ["pc_hook_frame"])
    shutil.copy2(GAME, WORK / "off")
    shutil.copy2(__file__, WORK / "run.py")


def samples(text, expected):
    lines = [x for x in text.splitlines() if x.startswith("S ")]
    if len(lines) != expected:
        raise ValueError(f"incomplete trace: {len(lines)} vs {expected}")
    for i, line in enumerate(lines, 1):
        if not line.startswith(f"S pass={i} ") or " rand_calls=" not in line:
            raise ValueError(f"missing state at pass {i}")
    return lines


def summarize(text, target, end):
    groups = {}
    peak = [0, 0]
    last = 0
    for row in text.splitlines():
        if not row.startswith("N2"):
            continue
        fields = row.split()
        if fields[0] != "N2" or len(fields) < 14:
            raise ValueError(row)
        frame, stage, scene, moved, count, matrices, lost, stores, total, found, exact = map(int, fields[1:12])
        worst, line = float(fields[12]), int(fields[13])
        misses = Counter()
        for f in fields[14:]:
            k, v = map(int, f.split("="))
            if k in misses or v <= 0 or k not in {0, *range(1, 9), *range(11, 27), *range(42, 47)}:
                raise ValueError(row)
            misses[k] = v
        if (not math.isfinite(worst) or worst != 0 or bool(found) != (line > 0)
                or scene not in (0, 1) or moved not in (0, 1)
                or not 0 <= matrices <= count or (count and not matrices)):
            raise ValueError(row)
        if (frame != last + 1 or lost or stores or total != found + sum(misses.values()) or
                not 0 <= exact <= found <= total <= count):
            raise ValueError(row)
        last = frame
        peak = [max(peak[0], count), max(peak[1], matrices)]
        if not moved or not total or stage != target:
            continue
        g = groups.setdefault(scene, [0, 0, 0, 0, Counter(), (-1, 0, 0)])
        for i, v in enumerate((1, total, found, exact)):
            g[i] += v
        g[4].update(misses)
        if found and worst > g[5][0]:
            g[5] = (worst, frame, line)
    if last != end:
        raise ValueError(f"incomplete history {last} vs {end}")
    # Bucket zero counts resolved, unverified corners without an old link.
    print("resolved, unverified", sum(g[4][0] for g in groups.values()))
    print("target", target, "peak", peak, "by scene", groups, flush=True)
    if not groups or not any(g[2] for g in groups.values()):
        raise ValueError("no camera twin")
    if any(g[2] != g[3] for g in groups.values()):
        raise ValueError("projection differs")
    return bool(groups.get(1, [0, 0, 0])[2])


def run(game, args, end, log=None, compare=False):
    cmd = [game, "--chd", DISC, "--no-audio", "--no-card2", "--frames", str(end), *args]
    if log:
        cmd += ["--jev-log", log, "--jev-from", "1", "--jev-step", "1", "--jev-foe"]
    env = dict(os.environ)
    env.pop("N2_COMPARE", None)
    if compare:
        env["N2_COMPARE"] = "1"
    start = time.monotonic()
    p = subprocess.run(cmd, capture_output=True, text=True, env=env, timeout=600)
    elapsed = (time.monotonic() - start) * 1e6 / end
    complete = f"pc_game: frames {end} reached" in p.stdout
    if "--save-at" in args:
        complete = any(row.startswith("pc_game: saved ") and "at pass=8000 " in row
                       and row.endswith("result 0") for row in p.stdout.splitlines())
    if p.returncode or not complete:
        raise RuntimeError((cmd, p.returncode, p.stdout[-400:], p.stderr[-800:]))
    if compare:
        print(next(row for row in p.stdout.splitlines() if row.startswith("history bytes ")))
    return elapsed, p.stdout


def twin(name, args, end, target):
    for mode, binary in (("base", GAME), ("off", WORK/"off"), ("on", WORK/"probe")):
        path = WORK / f"{name}-{mode}.jev"
        _, text = run(binary, args, end, path, mode == "on")
        rows = samples(path.read_text(), end+1)
        if mode == "base":
            reference, original = rows, path
        else:
            for i, (a, b) in enumerate(zip(reference, rows), 1):
                if a != b:
                    raise ValueError(f"{name} {mode} first difference pass {i}")
            subprocess.run([sys.executable, "tools/statecmp.py", "lines", original, path], check=True)
    print(name, "identical states", len(rows), flush=True)
    return summarize(text, target, end)


def spawn_args(stage):
    # Only the player spawn in area zero is needed for the three comparison stages.
    import re
    sys.path.insert(0, str(Path("tools/pc").resolve()))
    from stage_spawns import Overlay, elf_symbols

    name = f"st{stage:02x}"
    sym = SPAWN_SYMBOLS.get(stage, f"St{stage:02x}_entry_spawn_lists")
    symbols = Path(f"config/symbols.us.ovl.{name}.txt").read_text()
    matches = re.findall(rf"^{re.escape(sym)} = (0x[\da-fA-F]+);", symbols, re.M)
    if len(matches) != 1:
        raise ValueError(f"{name}: expected 1 symbol {sym}, found {len(matches)}")
    addr = int(matches[0], 16)
    base = Path("build/us/ovl") / name
    syms = elf_symbols(base.with_suffix(".elf"))
    if addr not in syms:
        raise ValueError(f"{name}: missing spawn symbol {sym} (0x{addr:08X}) in ELF")
    overlay = Overlay(stage, base.with_suffix(".bin").read_bytes(), syms, None, addr)
    points = [p for p in overlay.player_spawns() if p[0] == 0]
    if len(points) != 1:
        raise ValueError(f"{name}: expected 1 area-0 player spawn from {sym}, found {len(points)}")
    return ["--save-entry", "0", "--save-pos", ",".join(map(str, points[0][1:]))]


def compare():
    spawns = {stage: spawn_args(stage) for stage in SPAWN_STAGES}
    args = ["--no-card1", "--press-file", "config/pc_play_area2.press"]
    times = {"off": [], "probe": []}
    for _ in range(5):
        for label in times:
            times[label].append(round(run(WORK/label, args, 4060)[0], 3))
    for label, values in times.items():
        print(label, "us/pass", values, "median", statistics.median(values), "spread", max(values)-min(values), flush=True)
    cut = twin("ruin", args, 4060, 0)
    rng = random.Random(20261222)
    script = WORK / "random.press"
    def presses(start, stop):
        return "".join(f"pass:{p} {rng.choice(['UP','LEFT','RIGHT','DOWN','CROSS','SQUARE','R1','L1'])},8\n"
                       for p in range(start, stop, 12))
    intro = "".join(row for row in Path(args[-1]).read_text().splitlines(True)
                    if row.startswith("pass:") and int(row.split(":")[1].split()[0]) < 1500)
    script.write_text(intro + presses(1500, 2592))
    cut |= twin("random", ["--no-card1", "--press-file", script], 2600, 0)
    script.write_text(presses(5300, 8492))
    for stage, spawn in spawns.items():
        card = Path(f"build/pc/cards/n2-{stage}.mcd")
        card.parent.mkdir(parents=True, exist_ok=True)
        print("forged stage", stage, spawn, flush=True)
        _, text = run(GAME, [*NEW, "--save-at", "pass:8000", "0", "--save-card", card.name,
                             "--save-stage", str(stage), *spawn], 10000)
        if not card.is_file() or "result 0" not in text:
            raise ValueError("missing forged card")
        cut |= twin(f"stage{stage}", ["--card1", card, "--card1-scratch", *LOAD,
                                     "--press-file", script], 8500, stage)
    if not cut:
        raise ValueError("no matched moving scene")


if __name__ == "__main__":
    {"prepare": prepare, "compare": compare}[sys.argv[1]]()
