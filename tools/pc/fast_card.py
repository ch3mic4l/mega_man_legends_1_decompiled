"""Record the card path in a disposable MJS checkout after make pc.

For elapsed times use gpu_run.py -- .venv/bin/python tools/pc/fast_card.py --window.
"""
import functools
import operator
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import gpu_run
from fast_loading import CONTINUE, PROGRAM
from savesum_check import seal

CARDS = Path("build/pc/cards")


def game(args):
    run = subprocess.run([PROGRAM, "--no-card2", *args], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         env=dict(os.environ, MML_CARD_TIMING="1", SDL_AUDIO_DRIVER="dummy"))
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
    args = ["--card1", original, "--trace-state", "--save-anywhere", "--option", "game.fast_loading=" + fast,
            "--frames", str(frames), "--jev-log", folder / (label + ".jev"), "--jev-step", "1",
            *CONTINUE, *press(6100, 60, ["START"] + ["DOWN"]*5 + ["CROSS"]),
            *press(6700, 150, ["CROSS"]*4 + ["DOWN", "DOWN", "CROSS"]),
            "--state-at", "pass:8300", "6", "0", *press(8500, 150, ["CROSS"]*4 + ["DOWN", "DOWN", "CROSS"])]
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


if __name__ == "__main__":
    CARDS.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir="build/pc") as tmp:
        work = Path(tmp)
        source = seed(work.name + ".mcd")
        for n in (1, 15):
            route(work, source, n, "off", "--window" in sys.argv)

