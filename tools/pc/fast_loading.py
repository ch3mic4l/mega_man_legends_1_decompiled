"""Compare developer saves and measure windowed loads in an isolated MJS build.

After make pc, run .venv/bin/python tools/pc/fast_loading.py --later --window.
--short runs just New Game and the first door once per setting.
"""
from pathlib import Path
import hashlib
import os
import re
import time
from concurrent.futures import ThreadPoolExecutor
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from statecmp import card_image


def replay(folder, label, options):
    # Sample 31 passes after spawn in each run, before the next UP.
    end = "741" if label == "fast" else "740"
    log = folder / (label + ".jev")
    card = Path("build/pc/cards") / (folder.name + "-" + label + ".mcd")
    result = subprocess.run([
        "build/pc/pc_game", "--no-audio", "--trace-state", "--frames", "750",
        "--press-file", "config/pc_play_stage4.press", "--jev-log", log,
        "--jev-step", "1", "--jev-end-pass", end, "--save-at", "pass:" + end, "0",
        "--save-card", card.name, *options,
    ], check=True, text=True, stdout=subprocess.PIPE)
    print(label, flush=True)
    for line in result.stdout.splitlines():
        if any(tag in line for tag in ("main state", "stage visit", "fast wait", "seq 0/0", "first XA", "saved ")):
            print(line)
    print(label, "Jev SHA256", hashlib.sha256(log.read_bytes()).hexdigest(), flush=True)
    if "seq 0/0 playing 1" not in result.stdout:
        raise RuntimeError(f"{label}: no music after the door")
    if "stage=0 win=19 area=1 " not in result.stdout or "result 0" not in result.stdout:
        raise RuntimeError(f"{label}: missing first door or save")
    if label == "fast" and "fast wait begin" not in result.stdout:
        raise RuntimeError("no accelerated wait observed")
    return log, card_image(card)


def first_door():
    folder = Path(tempfile.mkdtemp(prefix="fastload-", dir="build/pc")).resolve().relative_to(Path.cwd())
    normal, a = replay(folder, "normal", [])
    fast, b = replay(folder, "fast", ["--fast-loading"])
    subprocess.run([sys.executable, "tools/statecmp.py", "state", normal, fast,
                    "--allow", "pass,rand_calls"], check=True)
    compare(a, b)
    return Path("build/pc/cards") / (folder.name + "-normal.mcd")


def compare(a, b):
    # Save_image_build copies 1, 8 and 4 blocks of 32 bytes. The gap
    # after 0x32c includes the seed and sums written by Save_image_seal.
    for name, start, end in (("money", 0x184, 0x190), ("stage", 0x194, 0x198),
                             ("position", 0x1C0, 0x1CA), ("equipment", 0x1D4, 0x1D7),
                             ("parts", 0x1D8, 0x1DD), ("slots", 0x1DE, 0x1E0),
                             ("player", 0x208, 0x32C), ("inventory", 0x1C80, 0x1D00),
                             ("flags", 0x380, 0x480)):
        if a[start:end] != b[start:end]:
            raise RuntimeError(f"different saved {name}")
        print(f"equal saved {name}", flush=True)


CONTINUE = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN",
            "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
            "--press", "cd:9+1300", "CROSS", "--press", "cd:9+1500", "CROSS"]


def walk(folder, fast):
    press = Path("config/pc_play_stage4.press")
    if fast:
        aligned = folder / "aligned.press"
        aligned.write_text(re.sub(r"^pass:(\d+)", lambda m: f"pass:{int(m[1]) + (int(m[1]) >= 742)}",
                                  press.read_text(), flags=re.M))
        press = aligned
    return ["--press-file", press]


def run(folder, label, fast, args, end, window, source=None):
    log = folder / (label + ".jev")
    card = Path("build/pc/cards") / (folder.name + "-" + label + ".mcd")
    cmd = ["build/pc/pc_game", "--trace-state", "--option", "game.fast_loading=" + ("on" if fast else "off"),
           "--frames", str(end + 10), "--jev-log", log, "--jev-step", "1", "--jev-end-pass", str(end), *args]
    if window:
        cmd += ["--window", "--jev-record"]
        # Parallel walks must never plan or lock the same default user card.
        cmd += ["--card1", source or card, "--card1-scratch"]
    else:
        cmd += ["--no-audio", "--save-at", f"pass:{end}", "0", "--save-card", card.name]
        if source:
            cmd += ["--save-card-from", source]
    states = {}
    saved = False
    audio = []
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software")
    with subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env) as proc:
        for line in proc.stdout:
            now = time.monotonic()
            match = re.match(r"pc_game: main state (\d+) step (\d+) at pass=(\d+)", line)
            if match:
                state, step, p = map(int, match.groups())
                states[p] = (state, step, now)
                if state in (1, 2, 3) and step <= 1:
                    print(label, line.strip(), flush=True)
            if line.startswith("pc_game: audio:"):
                audio.append(line.strip())
            if line.startswith("pc_game: saved "):
                saved = "result 0" in line
                print(label, line.strip(), flush=True)
            if "seq 0/0 playing 1" in line or "error" in line or "usage:" in line:
                print(label, line.strip(), flush=True)
    for line in audio:
        print(label, line, flush=True)
    if proc.returncode or (window and not any("output:" in x for x in audio)) or (not window and not saved):
        raise RuntimeError(f"{label}: exit {proc.returncode}, missing device summary or save")
    return states, log, card


def timed(folder, fast, trial, card, short):
    label = ("on" if fast else "off") + str(trial)
    states, _, _ = run(folder, label, fast, walk(folder, fast), 770 if short else 32860, True)
    for name, start, stop in [("New Game", 398, 533), ("area1", 649, 709 + fast),
                              ("area2", 4048 + fast, 4079 + fast), ("area3", 9935 + fast, 9972 + fast),
                              ("stage4", 32663 + fast, 32811 + fast)][:2 if short else 5]:
        elapsed(label, name, states, start, stop)
    if not short:
        states, _, _ = run(folder, label + "-continue", fast, CONTINUE, 5150, True, card)
        elapsed(label, "Continue", states, 4938, 5079 + fast)


def elapsed(label, name, states, start, stop):
    if states[start][0] not in (1, 2) or states[stop][:2] != (3, 0):
        raise RuntimeError(f"{label} {name}: unexpected transition")
    print(f"WINDOW {label} {name} {start}-{stop} {states[stop][2] - states[start][2]:.3f} s", flush=True)


def later(folder):
    # Make independent saves 31 passes after stage 4, then Continue from the
    # same later card in both settings and save again at the same spawn offset.
    source = None
    for route in ("stage4", "later"):
        results = []
        for fast in (False, True):
            label = route + ("-on" if fast else "-off")
            args = CONTINUE if source else walk(folder, fast)
            spawn = 32811 + fast
            if source:
                trace = subprocess.check_output(["build/pc/pc_game", "--no-audio", "--trace-state",
                    "--option", "game.fast_loading=" + ("on" if fast else "off"), "--frames", "6800",
                    "--card1", source, "--card1-scratch", *args], text=True)
                spawn = int(re.search(r"main state 3 step 0 at pass=(\d+).* stage=4 ", trace)[1])
            states, log, card = run(folder, label, fast, args, spawn + 31, False, source)
            if states[spawn][:2] != (3, 0):
                raise RuntimeError(label + ": missing spawn")
            results.append((log, card))
        (a, ca), (b, cb) = results
        print(route, flush=True)
        compare(card_image(ca), card_image(cb))
        subprocess.run([sys.executable, "tools/statecmp.py", "state", a, b, "--allow", "pass,rand_calls"], check=True)
        source = ca


if __name__ == "__main__":
    card = first_door()
    folder = Path(tempfile.mkdtemp(prefix="loads-", dir="build/pc")).resolve().relative_to(Path.cwd())
    if "--later" in sys.argv:
        later(folder)
    for trial in range(1, 4 if "--window" in sys.argv else 2 if "--short" in sys.argv else 1):
        with ThreadPoolExecutor(2) as pool:
            jobs = [pool.submit(timed, folder, fast, trial, card, "--short" in sys.argv) for fast in (False, True)]
            for job in jobs:
                job.result()
