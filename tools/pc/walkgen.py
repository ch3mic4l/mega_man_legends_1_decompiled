#!/usr/bin/env python3
"""A seeded random walk as a press script (docs/commands.md, `tools/pc/swalk.sh`; the format is `tools/pc/pressscript.py`'s).

    walkgen.py SEED [--start PASS] [--end PASS]      writes the script to stdout

The walk is a series of legs. A leg holds one direction (a d-pad chord) for 30 to 600 passes; inside the leg it taps 0 to 4 buttons, and a leg in
twelve is a menu burst instead: three to six taps of the menu and cancel buttons, 15 to 40 passes apart. Proportions (the profile `mix` of the card
walks, `docs/pc-card-paths.md` T9p, with menu buttons added):

    direction: UP 6/13, UP+LEFT, UP+RIGHT, LEFT, RIGHT, DOWN, DOWN+LEFT, DOWN+RIGHT 1/13 each
    tap:       SQUARE (fire) 25, CROSS (jump) 25, CIRCLE 10, TRIANGLE 10, R1 8, L1 8, R2 4, L2 4, START 3, SELECT 3 (per cent)
    burst tap: START, CROSS, CIRCLE, TRIANGLE, SELECT, UP, DOWN, LEFT, RIGHT

The same seed gives the same script (`random.Random(seed)`, no other source), so a stop is replayed by the seed.
"""
import argparse
import random
import sys

DIRS = ["UP"] * 6 + ["UP+LEFT", "UP+RIGHT", "LEFT", "RIGHT", "DOWN", "DOWN+LEFT", "DOWN+RIGHT"]
TAPS = ["SQUARE"] * 25 + ["CROSS"] * 25 + ["CIRCLE"] * 10 + ["TRIANGLE"] * 10 + ["R1"] * 8 + ["L1"] * 8 + ["R2"] * 4 + ["L2"] * 4 \
    + ["START"] * 3 + ["SELECT"] * 3
BURST = ["START", "CROSS", "CIRCLE", "TRIANGLE", "SELECT", "UP", "DOWN", "LEFT", "RIGHT"]
HOLDS = [30, 60, 120, 200, 300, 450, 600]
BURST_ONE_IN = 12


def walk(seed, start=5600, end=30000):
    """[(pass, chord, hold)] sorted by pass: every press starts in [start, end)."""
    r = random.Random(seed)
    out = []
    p = start
    while p < end:
        if r.randrange(BURST_ONE_IN) == 0:
            t = p
            for _ in range(r.randint(3, 6)):
                out.append((t, r.choice(BURST), r.choice([4, 6, 10])))
                t += r.randint(15, 40)
            p = t + r.randint(5, 60)
            continue
        d = r.choice(DIRS)
        hold = r.choice(HOLDS)
        out.append((p, d, hold))
        t = p + 5
        for _ in range(r.randint(0, 4)):
            t += r.randint(6, max(7, hold // 3))
            if t > p + hold:
                break
            out.append((t, r.choice(TAPS), r.choice([4, 6, 10, 20])))
        p += hold + r.randint(5, 60)
    return sorted((x for x in out if x[0] < end), key=lambda x: x[0])


def script(seed, start=5600, end=30000):
    head = "# walkgen.py seed %d, passes %d..%d\n" % (seed, start, end)
    return head + "".join("pass:%d %s,%d\n" % x for x in walk(seed, start, end))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("seed", type=int)
    ap.add_argument("--start", type=int, default=5600, help="first pass of the walk (default 5600: after Continue has loaded the stage)")
    ap.add_argument("--end", type=int, default=30000, help="no press starts at or after this pass (default 30000)")
    a = ap.parse_args(argv)
    if a.start < 1 or a.end <= a.start:
        print("walkgen: need 1 <= --start < --end", file=sys.stderr)
        return 2
    sys.stdout.write(script(a.seed, a.start, a.end))
    return 0


if __name__ == "__main__":
    sys.exit(main())
