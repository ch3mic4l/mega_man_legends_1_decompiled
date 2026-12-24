"""2.0 "Drops last longer" in the real game (docs/pc-port.md, "Drops last longer"). Run inside an MJS game job, from the checkout:

    build/tip_game   pc_game of the revision under test
    build/base_game  pc_game of BASE (src/ and include/ of the integration branch the task started from), the control

`explore` prints what the sprays of each type row give at the test's standing place; `check` runs the cases and exits 1 on
the first that fails. The expected numbers (150 passes lying, a blink of 30 to 37, twice that with the option on) are the
brief's and the original's, none is read from the feature's code. No card, RAM or disc data leaves the job.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import random
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, "tools/pc")
import drop_trace  # noqa: E402

TIP, BASE = "build/tip_game", "build/base_game"
ROUTE = Path("config/pc_play_area2.press")
STAND = 740     # open ground of the first ruin (tests/run_shoot_game.py's checkpoint): the player stands there when the presses end
ON = ("--option", "game.long_drops=on")
SCRATCH = Path("build/long-drops")


def prefix(before):
    return "".join(line for line in ROUTE.read_text().splitlines(True)
                   if not line.startswith("pass:") or int(line.split(":")[1].split()[0]) < before)


def play(name, frames, *args, binary=TIP, presses=None, dumps=None, env=None, check=True):
    """One headless run. Returns its folder: trace (the drop trace, the tip only), jev (the state lines of every pass), jev.<pass>.ram."""
    folder = SCRATCH / name
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    (folder / "input.press").write_text(presses if presses is not None else ROUTE.read_text())
    cmd = [binary, "--chd", "disks/us/MEGAMAN_LEGENDS.chd", "--no-card1", "--no-audio", "--frames", str(frames),
           "--press-file", str(folder / "input.press"), "--jev-log", str(folder / "jev"), "--jev-step", "1", *args]
    if dumps:
        cmd += ["--jev-ramdump", dumps]
    if binary == TIP:
        cmd += ["--drop-trace", str(folder / "trace")]
    done = subprocess.run(cmd, capture_output=True, text=True, env=env)
    (folder / "out.txt").write_text(done.stdout + done.stderr)
    if check and done.returncode != 0:
        raise SystemExit(f"long_drops_game: FAIL: {name}: pc_game exit {done.returncode}: {(done.stdout + done.stderr)[-600:]}")
    return folder


def states(folder):
    """pass -> the Jev state line of that pass (stage, place, life, mode, the count of rand() calls, ...)."""
    found = {}
    for line in (folder / "jev").read_text(errors="replace").splitlines():
        m = re.match(r"S pass=(\d+) ", line)
        if m:
            found[int(m.group(1))] = line
    return found


def fact(line, name):
    m = re.search(rf"\b{name}=(-?\d+)", line)
    if not m:
        raise SystemExit(f"long_drops_game: FAIL: no {name}= in the state line {line[:120]!r}")
    return int(m.group(1))


def trace_lines(folder):
    """pass -> the trace's text after the pass and vblank numbers (use, full, gave, the drops' bytes)."""
    found = {}
    for line in (folder / "trace").read_text().splitlines():
        m = re.match(r"pass (\d+) vb \d+ (.*)", line)
        if m:
            found[int(m.group(1))] = m.group(2)
    return found


def drops(folder):
    got, closing = drop_trace.read(str(folder / "trace"))
    return got, closing


def ram(folder, number):
    data = (folder / f"jev.{number}.ram").read_bytes()
    if len(data) != 0x200000:
        raise SystemExit(f"long_drops_game: FAIL: {folder}: the RAM of pass {number} has {len(data)} bytes")
    return hashlib.sha256(data).hexdigest()


def spec(row, count=16):
    return f"{count | row << 8 | count << 16 | row << 24:x}"


def explore():
    def one(job):
        row, dx = job
        folder = play(f"explore-{row}-{dx}", STAND + 420, "--drop-spray", f"{STAND + 20}:{spec(row)}:{dx}", presses=prefix(STAND))
        got, closing = drops(folder)
        kinds = sorted({(d["kind"], d["size"]) for d in got})
        ends = sorted({d["end"] for d in got})
        last = states(folder)[STAND + 400]
        return (f"row {row} dx {dx}: {len(got)} drops, kinds and sizes {kinds}, ends {ends}, waits {sorted({d['wait'] for d in got})}, pool high "
                f"{closing['high']}, full {closing['full']}; at {STAND + 400}: hp {fact(last, 'hp')} stage {fact(last, 'stage')} x {fact(last, 'x')} z {fact(last, 'z')}")
    jobs = [(row, 300) for row in range(16)] + [(0, dx) for dx in (0, 150, 600, -300)]
    with ThreadPoolExecutor(4) as pool:
        for line in pool.map(one, jobs):
            print(line, flush=True)
    # the route as recorded: which drops its fights leave, and how they end
    folder = play("explore-route", 4400)
    got, closing = drops(folder)
    for d in got:
        print(f"route: drop slot {d['slot']} from {d['from']} rest {d['rest']} kind {d['kind']} size {d['size']} wait {d['wait']} blink {d['blink']} "
              f"still {d['still']} end {d['end']}")
    print(f"route: pool high {closing['high']} at {closing['at']}, full {closing['full']}, {closing['passes']} passes")
    for number in (STAND, 1400, 1700, 2000, 2400, 3000, 3400, 4000, 4390):
        line = states(folder).get(number, "")
        print(f"route: pass {number}: {line[:230]}")


if __name__ == "__main__":
    SCRATCH.mkdir(parents=True, exist_ok=True)
    try:
        sys.exit({"explore": explore}[sys.argv[1]]())
    finally:
        if "--keep" not in sys.argv:
            shutil.rmtree(SCRATCH, ignore_errors=True)
