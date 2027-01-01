"""Running while locked on (src/pc/features/lock_run.h), in the real game. Run in a disposable MJS --game-data checkout after building pc_game.

    lock_run.py --survey CASE...   plays the cases and prints every stretch of one action, target and buttons; judges nothing
"""
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/pc")]
import lock_aim  # noqa: E402
import lock_shots  # noqa: E402

LOCK = "+2"
WAYS = {"forward": "+Up", "back": "+Down", "left": "+Left", "right": "+Right"}


def staged(lock):
    """Open ground, a target that stays where it is: each way with the button, stop, fire on the run, stop."""
    s = lock_aim.START
    for name, way in WAYS.items():
        s += f"={name} *foe:600,0,0 {lock or '.1'} .20 {way}{lock} .30 {way}{lock}+A .30 {lock or '-'} .20 - .10 *foe:none .10 "
    return s


def first(way):
    """The first enemy of a New Game, shot at while he goes this way."""
    return lock_shots.NEW + "?lock " + f"*life:0 {way}{LOCK} .20 {way}{LOCK}+A .60 {LOCK} .20 - .10 " * 3


CASES = {"staged": (staged(LOCK), lock_aim.DEATH + lock_aim.KEEN, "2.0"), "staged_free": (staged(""), lock_aim.DEATH + lock_aim.KEEN, "2.0"),
         **{f"first_{name}": (first(way), lock_shots.PLAYER) for name, way in {"stand": "", **WAYS}.items()}}


def survey(name, log):
    last, n = None, 0
    before = None
    for kind, v in log:
        if kind != "P" or v["main"] != 3 or v["kind"] != 1:
            continue
        step = math.dist((v["x"], v["z"]), before) if before else 0
        before = v["x"], v["z"]
        key = v["act"], v["target"], v["held"]
        if key != last or n % 10 == 0:
            bearing = round(math.atan2(v["x"] - v["tx"], v["z"] - v["tz"]) * 4096 / math.tau) % 4096 if v["target"] else -1
            print(f"{name} {v['n']} act {v['act']:#x} held {v['held']:#06x} fire {v['fire']:#x} at {v['x']},{v['y']},{v['z']} step {step:.1f} yaw {v['yaw']} "
                  f"bearing {bearing} off {v['off']:#x} +108 {v['g108']} cam {v['campitch']}/{v['camaim']} target {v['target']:08x}")
        last, n = key, n + 1


if __name__ == "__main__":
    if not os.environ.get("GAME_WORK"):
        raise SystemExit("run it in a disposable MJS --game-data checkout")
    names = [n for n in sys.argv[1:] if n != "--survey"]
    here = ROOT / "build/pc/lock-run"
    game = lock_shots.program(here)
    lock_aim.SIZES.update(lock_shots.SIZES)
    bad = 0
    with ThreadPoolExecutor(int(os.environ.get("MJS_CPUS", 4))) as pool:
        runs = {n: pool.submit(lock_aim.play if len(CASES[n]) == 3 else lock_shots.play, game, here, n, CASES[n]) for n in names or CASES}
        for n, run in runs.items():
            try:
                log = run.result()
                survey(n, log)
                if n.startswith("first"):
                    lock_shots.table(n, log)
            except (ValueError, subprocess.TimeoutExpired) as exc:
                print(f"{n} FAIL {exc}")
                bad = 1
    raise SystemExit(bad)
