"""Record the card path in a disposable MJS checkout after make pc.

For elapsed times use gpu_run.py -- .venv/bin/python tools/pc/fast_card.py --window.
"""
import functools
import operator
import random
import re
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import gpu_run
from compare_guard import Guard, Side, Started
from fast_loading import CONTINUE, PROGRAM
from savesum_check import seal

CARDS = Path("build/pc/cards")


def game(args):
    run = subprocess.run([PROGRAM, "--no-card2", *args], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         env=gpu_run.child_env(dict(os.environ, MML_CARD_TIMING="1", SDL_AUDIO_DRIVER="dummy"), args))
    if run.returncode:
        print(run.stdout[-2000:])
        run.check_returncode()
    issue = gpu_run.check_run(run.stdout, args, "fast_card")
    if issue:
        raise RuntimeError(issue)
    return run.stdout


def seed(name):
    game(["--no-audio", "--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS",
          "--frames", "8100", "--save-at", "pass:8000", "0", "--save-card", name,
          "--save-stage", "4", "--save-entry", "0", "--save-pos", "-3584,-1,3072,2048"])
    return (CARDS / name).read_bytes()


def fill(source, count, rescue):
    card = bytearray(source)
    if rescue:
        # Woods mission finished, final cue missed. Continue should set flag 0x10.
        card[0x2384] |= 2
        card[0x2382] &= 0x7f
        card[0x2000:0x3f00] = seal(card[0x2000:0x3f00])
    for i in range(1, count):
        frame = card[128:256]
        frame[10:29] = f"BASLUS-00603-DASH{i:02}".encode()
        frame[127] = functools.reduce(operator.xor, frame[:127])
        card[128*(i+1):128*(i+2)] = frame
        card[8192*(i+1):8192*(i+2)] = card[8192:16384]
    return card


def press(start, gap, keys):
    return [a for i, key in enumerate(keys) for a in ("--press", f"pass:{start+i*gap}", key)]


def route(folder, source, count, fast, window):
    label = f"{folder.name}-{count}-{fast}"
    print("route", label, flush=True)
    original = CARDS / (label + ".mcd")
    original.write_bytes(fill(source, count, count == 15))
    frames = 9750
    log = folder / (label + ".jev")
    saved = CARDS / (label + "-2.0.mcd")
    began = Started(saved)
    points = (5200, 7800, 9600)
    args = ["--card1", original, "--trace-state", "--save-anywhere", "--option", "game.fast_loading=" + fast,
            "--frames", str(frames), "--jev-log", folder / (label + ".jev"), "--jev-step", "1",
            *CONTINUE, *press(6100, 60, ["START"] + ["DOWN"]*5 + ["CROSS"]),
            *press(6700, 150, ["CROSS"]*4 + ["DOWN", "DOWN", "CROSS"]),
            "--state-at", "pass:8300", "6", "0", *press(8500, 150, ["CROSS"]*4 + ["DOWN", "DOWN", "CROSS"])]
    if not window:
        rng = random.Random(20270101 + count)
        args += ["--jev-ramdump", ",".join(map(str, points)),
                 *press(5300, 40, rng.choices(["LEFT", "RIGHT", "UP", "DOWN"], k=10))]
    out = game(args + (["--renderer", "vulkan", "--window", "--jev-record"] if window else ["--no-audio"]))
    last = None
    for line in out.splitlines():
        if line.startswith("card-time "):
            fields = line.split()
            key = fields[4:8] + fields[9:]
            if last != key and int(fields[1]) >= 3500:
                print(line)
            last = key
        elif "save rescue:" in line or "stage visit" in line or " down at pass=" in line or "frames " in line:
            print(line)
    print(out[-1200:], flush=True)
    if f"pc_game: frames {frames} reached" not in out:
        raise ValueError("early exit")
    data = saved.read_bytes()
    if original.read_bytes() != fill(source, count, count == 15) or data == original.read_bytes():
        raise ValueError("wrong card written")
    if ("flag 10 set" in out) != (count == 15):
        raise ValueError("unexpected rescue outcome")
    rows = timeline(out, fast, frames + 1)  # hooks.c observes the next top before stopping
    if fast == "on" and "fast wait begin" not in out:
        raise ValueError("missing CD speedup")
    check_messages(rows)
    if window:
        return
    images = [Path(f"{log}.{p}.ram").read_bytes() for p in points]
    if any(len(image) != 2097152 for image in images):
        raise ValueError("short memory dump")
    return Side(fast, data, PROGRAM, (fast,), out, saved, began, expect=131072), rows, images


def timeline(out, fast, frames):
    rows = []
    waits = []
    for line in out.splitlines():
        fields = line.split()
        if line.startswith("card-time"):
            if not re.fullmatch(r"card-time \d+ \d+ \d+ \d+\.\d+ -?\d+ \d+\.\d+ \d+\.\d+\.\d+ "
                                r"-?\d+ [01] [01] [01] \d+ [01]", line) or int(fields[1]) != len(rows)+1:
                raise ValueError("bad pass " + line)
            if fields[-1] == "1":
                if fast != "on" or fields[4].split(".")[0] not in ("1", "2") or fields[9:12] != ["0", "1", "0"]:
                    raise ValueError("skip outside silent CD load " + line)
            rows.append(fields[1:3] + fields[4:13])
        elif line.startswith("card-wait"):
            if not re.fullmatch(r"card-wait \d+ [01]", line) or fields[2] != str(int(fast == "on")):
                raise ValueError("wrong pacing " + line)
            waits.append(int(fields[1]))
    if len(rows) != frames or len(waits) != 18 or waits != sorted(set(waits)):
        raise ValueError(f"incomplete run {len(rows)} passes {len(waits)} waits")
    if rows[-1][-1] != "2" or rows[-1][2:4] != ["3.2", "4"]:
        raise ValueError("did not finish both saves and return to play")
    return rows


def check_messages(rows):
    # ScreenWork steps in memcard_save.c. A held result needs the next press.
    for start in (7002, 8802):
        for p in range(start, start + 15):
            if rows[p-1][5:7] != ["1.5.3", str(start + 15 - p)]:
                raise ValueError(f"write warning missing at pass {p}")
        for p in range(start + 15, start + 150):
            if rows[p-1][5] != "1.5.4":
                raise ValueError(f"save result lost at pass {p}")


def compare(guard, label, left, right):
    a, rows, images = left
    b, other, dumps = right
    guard.pair(label, a, b, same_program="toggle fast loading", same_output="identical card required",
               acted=r"(?m)^card-wait \d+ 1$")
    for p, (before, after) in enumerate(zip(rows, other, strict=True), 1):
        if before != after:
            raise ValueError(f"pass {p} differs {before} {after}")
    if images != dumps:
        raise ValueError("game RAM differs")
    if a.data != b.data:
        raise ValueError("persisted card differs")


if __name__ == "__main__":
    CARDS.mkdir(exist_ok=True)
    window = "--window" in sys.argv
    guard = Guard("fast_card", "card bytes")
    with tempfile.TemporaryDirectory(dir="build/pc") as tmp:
        work = Path(tmp)
        source = seed(work.name + ".mcd")
        for n in (1, 15):
            twins = [route(work, source, n, fast, window) for fast in ("off", "on")]
            if not window:
                compare(guard, str(n), *twins)
                logs = [work / f"{work.name}-{n}-{s}.jev" for s in ("off", "on")]
                subprocess.run([sys.executable, "tools/statecmp.py", "checkpoints", *logs, "--allow", "",
                                "--pass", "5200", "--pass", "7800", "--pass", "9600"], check=True)
        if not window:
            print(guard.done(["1", "15"]))
