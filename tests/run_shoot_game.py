"""Replay one open-ground checkpoint with pc_game. Run inside an MJS game job.

Build pc_game, copy it to build/with-hooks, restore the integration version
of actor_actions.c and rebuild pc_game as the unhooked control. Run this
script with shard 0 or 1. No card, recorded RAM or disc input leaves the job.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from itertools import groupby
import random
import struct
import subprocess
import sys
import tempfile

START = 740
PREFIX = "".join(line for line in Path("config/pc_play_area2.press").read_text().splitlines(True)
                 if line.startswith("pass:") and int(line.split(":")[1].split()[0]) < START)
DIRECTIONS = "UP LEFT RIGHT DOWN UP+LEFT UP+RIGHT DOWN+LEFT DOWN+RIGHT".split()


def sample(seed):
    rng = random.Random(seed)
    inputs = []
    for t in range(60):
        if t == 0 or rng.randrange(5) == 0:
            buttons = rng.choice(DIRECTIONS + [""]).split("+")
            buttons += [rng.choice(["L1", "R1", ""]), rng.choice(["", "CIRCLE"])]
            if rng.randrange(2):
                buttons.append("SQUARE")
        keys = list(filter(None, buttons))
        if seed % 4 == 0:
            keys.append("CROSS")  # jump at the checkpoint and hold through landing
        inputs.append(keys)
    return inputs


def replay(inputs, mode, *, start=START, prefix=PREFIX, current=False):
    with tempfile.TemporaryDirectory(dir="build") as folder:
        path = Path(folder)
        press = path / "input.press"
        lines = []
        tick = start
        masks = ("+".join(b for b in buttons if mode != "twin" or b != "SQUARE")
                 for buttons in inputs)
        for mask, group in groupby(masks):
            duration = len(list(group))
            if mask:
                lines.append(f"pass:{tick} {mask},{duration}\n")
            tick += duration
        press.write_text(prefix + "".join(lines))
        end = start + len(inputs) + 1
        cmd = ["build/pc/pc_game" if mode == "base" or current else "build/with-hooks",
               "--chd", "disks/us/MEGAMAN_LEGENDS.chd", "--no-card1", "--no-audio",
               "--frames", str(end+1), "--press-file", str(press), "--jev-log", str(path/"trace"),
               "--jev-step", "1", "--jev-from", str(start), "--jev-ramdump", f"{start}-{end}"]
        if mode in ("on", "twin"):
            cmd.append("--run-shoot")
        subprocess.run(cmd, stdout=subprocess.DEVNULL, check=True)
        result = []
        transitions = []
        scenes = []
        for tick in range(start, end+1):
            ram = path / f"trace.{tick}.ram"
            data = ram.read_bytes()
            a = data[0xb51b0:0xb57a4]
            if start != START:
                scenes.append(data[0xc4c48])
                area = data[0xc1b61]
                if tick == start or data[0xc1b10:0xc1b12] != state:
                    state = data[0xc1b10:0xc1b12]
                    transitions.append((tick, tuple(state)))
                    print("door", mode, tick, tuple(state), "area", data[0xc1b61], flush=True)
            ram.unlink()
            assert a[0x171] == 1
            move = (a[9], a[10], a[11], a[0x112], *struct.unpack_from("<3h", a, 68),
                    *struct.unpack_from("<3h", a, 20), *struct.unpack_from("<3i", a, 28),
                    struct.unpack_from("<h", a, 86)[0], struct.unpack_from("<h", a, 0x116)[0])
            result.append((move, bool(a[0x174] & 32), a))
        return (result, transitions, scenes, area) if start != START else result


def compare(case):
    name, inputs = case
    on, twin, off, base = [replay(inputs, mode) for mode in ("on", "twin", "off", "base")]
    for t, (x, y, u, v) in enumerate(zip(on, twin, off, base)):
        assert u == v, (name, "off", START+t, u[0], v[0])
        assert x[0] == y[0], (name, "movement", START+t, x[0], y[0], inputs[:t])
    if name == "held jump":
        assert any(row[0][0] in (7, 8) for row in on)
        assert on[-5][0][0] == 1
    assert not any(row[1] for row in twin)
    return on[0][0], sum(row[1] for row in on), len(on)


def rate():
    # Bit 5 drives Player_start_hit_effect for the row 1 projectile.
    for mode, buttons in (("base", []), ("on", []), ("on", ["UP"]),
                          ("on", ["DOWN", "LEFT", "CIRCLE"])):
        rows = replay([buttons + ["SQUARE"]] * 90, mode)
        shots = [i for i, row in enumerate(rows[1:91]) if row[1]]
        counts = [sum(t <= i < t+30 for i in shots) for t in (0, 30, 60)]
        print(mode, buttons, "shot passes", shots, "per second", counts, flush=True)
        if mode == "base":
            limits = counts
        assert shots and all(n <= limit for n, limit in zip(counts, limits))


def stance():
    for move in (60, 20):
        inputs = [["SQUARE"] + (["LEFT"] if t >= move else []) for t in range(60)]
        on, off, twin = [replay(inputs, mode, current=True) for mode in ("on", "off", "twin")]
        assert any(row[1] for row in on[:move])
        for t, (x, y, z) in enumerate(zip(on, off, twin, strict=True)):
            if t <= move:
                # Full player, including both animations, attack state and muzzle.
                assert x == y, ("standing", t, x[0], y[0])
            else:
                assert x[0] == z[0], ("running", t, x[0], z[0])
        if move < 60:
            assert on[move][2][0x174] & 0x80
            assert on[-1][0] != on[move][0]
        print("stance passed", move, "standing inputs", flush=True)
    prefix = Path("config/pc_play_area2.press").read_text().split("pass:3961 ", 1)[0]
    inputs = [["L1", "SQUARE"]]*4 + [["SQUARE"]]*2 + [["CIRCLE", "SQUARE"]]*4 + [[]]*165
    for mode in ("twin", "on", "off"):
        rows, changes, scenes, area = replay(inputs, mode, start=3961, prefix=prefix, current=True)
        print("door", mode, "pre-interact attack", hex(rows[6][2][0x174]),
              "first scene", next((3961+i for i, s in enumerate(scenes) if s), None),
              "final area", area, flush=True)
        if mode != "twin":
            assert rows[6][2][0x174] & 0x80
        if mode == "off":
            assert changes == [(3961, (3, 2))], changes
            assert area == 1 and not any(scenes)
            continue
        # The press must start the scene on the same pass. Scene_door_phase0
        # then waits for Actor_end_check before starting the camera.
        assert scenes[:9] == [0]*8 + [1], (mode, scenes[:9])
        assert area == 2 and changes[-1][1] == (3, 2), changes
        states = [state for _, state in changes]
        if mode == "twin":
            assert (2, 0) in states
            reference = states
        else:
            assert states == reference, (changes, reference)


if __name__ == "__main__":
    if sys.argv[1] == "stance":
        stance()
        sys.exit(0)
    shard = int(sys.argv[1])
    assert shard in (0, 1)
    cases = [(seed, sample(seed)) for seed in range(shard, 40, 2)]
    for d in ("DOWN+LEFT", "DOWN+RIGHT", "UP+LEFT", "UP+RIGHT"):
        for held in (False, True):
            keys = (["L1"] if shard else [])
            walk = ["CIRCLE"] if d.startswith("DOWN") else []
            cases.append(((d, held), [keys + (d.split("+")+walk if t >= 12 else []) +
                                      (["SQUARE"] if t == 8 or held and t > 8 else [])
                                      for t in range(60)]))
    landing = ["DOWN+LEFT", "UP"][shard]
    cases.append(("held jump", [["CROSS"] + (["SQUARE"] if t >= 6 else []) +
                                   (landing.split("+") + ["CIRCLE"] if t >= 20 else [])
                                   for t in range(72)]))
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(compare, cases))
    assert len({r[0] for r in results}) == 1
    assert sum(r[1] for r in results[:20]) > 0
    print("shard", shard, "20 seeds + 8 diagonals + landing", sum(r[2] for r in results),
          "passes, zero differences, shots", sum(r[1] for r in results), flush=True)
    if not shard:
        rate()
