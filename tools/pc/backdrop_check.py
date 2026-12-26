"""Judge the sky's places in a run of the game: `pc_game --renderer vulkan --between-draw --between-backdrop`, its output in LOG.

    .venv/bin/python tools/pc/backdrop_check.py LOG [--want-moved N] [--want-layers N]

One line per layer and in-between picture. For each: the place is the middle of the two game places, on the shorter way round
sideways (within a pixel: the game's own places are whole pixels of a finer scroll); the place it came from is the one the pass
before went to; the sprites are the game's own number for that place, and with the added ones they cover the screen. A line that
cannot be read, a layer left behind without a reason that its line shows, and a log whose lines and closing totals disagree, are errors.
Exit 0, or 1 with the first wrong line.
"""
import argparse
import re
import sys
from pathlib import Path

LINE = re.compile(r"backdrop: pass (\d+) layer (\d+) from (-?\d+) (-?\d+) to (-?\d+) (-?\d+) at (-?\d+) (-?\d+) size (\d+) (\d+) "
                  r"(placed|first|changed|jump|far|odd) sprites (\d+) added (\d+)")
TOTAL = re.compile(r"backdrop: placed=(\d+) left=(\d+) \(first=(\d+) changed=(\d+) jump=(\d+) far=(\d+) odd=(\d+)\) tiles-added=(\d+)")
STATES = ("placed", "first", "changed", "jump", "far", "odd")
SCREEN = (320, 240)


def cells(place, screen):
    """The game's own count: its remainder keeps the sign, so a place left of the layer leaves a strip bare."""
    rest = place % 32 if place >= 0 else -(-place % 32)
    return (screen + rest + 31) // 32


def seen(place, shift, screen):
    """The tiles of a row or column that show, and how many of them the game's own shifted ones are."""
    left = -(place % 32) + shift
    own = sum(-32 < left + 32 * k < screen for k in range(cells(place, screen)))
    all_ = sum(-32 < left + 32 * k < screen for k in range(-80, 100))
    return own, all_


def judge(text, since=0):
    """`since`: the moves counted as "moved" start at that pass; every line is judged."""
    counts, added, moved, widest, layers = dict.fromkeys(STATES, 0), 0, 0, 0, set()
    before, total = {}, None
    for line in text.splitlines():
        if not line.startswith("backdrop: ") or line.startswith("backdrop: PASS "):
            continue
        if m := TOTAL.fullmatch(line):
            if total is not None and [int(v) for v in m.groups()] != total:
                raise ValueError("two closing lines that differ")
            total = [int(v) for v in m.groups()]
            continue
        m = LINE.fullmatch(line)
        if not m:
            raise ValueError(f"cannot read: {line}")
        n, layer, *place, width, height = map(int, m.groups()[:10])
        state, sprites, more = m[11], int(m[12]), int(m[13])
        old, new, mid, size = place[:2], place[2:4], place[4:], (width, height)
        counts[state] += 1
        added += more
        layers.add(layer)
        if (n, layer) in before:
            raise ValueError(f"twice: {line}")
        before[n, layer] = new
        shown = before.get((n - 1, layer))
        if state == "placed" and shown is not None and shown != old:
            raise ValueError(f"comes from {old}, but pass {n - 1} drew it at {shown}: {line}")
        if state != "placed" and (mid != new or more):
            raise ValueError(f"not at the game's place: {line}")
        outside = any(not 0 <= new[a] < size[a] for a in (0, 1))
        if (state == "odd") != outside:
            raise ValueError(f"{'inside' if state == 'odd' else 'outside'} the layer: {line}")
        near = shown is not None and all(min((new[a] - shown[a]) % size[a], (shown[a] - new[a]) % size[a]) <= 1 for a in (0, 1))
        if state == "jump" and near:
            raise ValueError(f"left behind, though it moved a pixel at most from {shown}: {line}")
        if sprites != cells(new[0], 320) * cells(new[1], 240):
            raise ValueError(f"not the game's number of sprites: {line}")
        if state != "placed":
            continue
        shifts = []
        for axis in (0, 1):
            half = (new[axis] - mid[axis]) % size[axis]
            back = (mid[axis] - old[axis]) % size[axis]
            if min((half - back) % size[axis], (back - half) % size[axis]) > 1:
                raise ValueError(f"not in the middle: {line}")
            if axis == 0:
                way = (new[0] - old[0] + size[0] // 2) % size[0] - size[0] // 2
                if min((old[0] + way // 2 - mid[0]) % size[0], (mid[0] - old[0] - way // 2) % size[0]) > 1:
                    raise ValueError(f"the wrong way round: {line}")
            shifts.append(half if half * 2 <= size[axis] else half - size[axis])
        moved += old != new and n >= since
        widest = max(widest, abs(way)) if n >= since else widest
        # up and down the way can be longer than the layer is high: the count of added tiles then fits another shift
        ways = [(shifts[0], shifts[1] + k * size[1]) for k in range(-4, 5)]
        want = set()
        for shift in ways:
            own, whole = zip(*(seen(new[a], shift[a], SCREEN[a]) for a in (0, 1)))
            want.add(whole[0] * whole[1] - own[0] * own[1])
        if more not in want:
            raise ValueError(f"{more} tiles added where {sorted(want)} leave no bare strip: {line}")
    if total is None:
        raise ValueError("no closing line: the run did not end, or did not draw in between")
    if total != [counts["placed"], sum(counts.values()) - counts["placed"], *(counts[s] for s in STATES[1:]), added]:
        raise ValueError(f"the lines count {counts}, {added} added; the closing line says {total}")
    return {**counts, "left": total[1], "added": added, "moved": moved, "widest": widest, "layers": sorted(layers)}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("log", type=Path)
    parser.add_argument("--want-moved", type=int, default=1, help="at least so many layers' pictures with a move (default 1)")
    parser.add_argument("--want-layers", type=int, default=1, help="at least so many different layers (default 1)")
    args = parser.parse_args()
    try:
        told = judge(args.log.read_text(errors="replace"))
        if told["moved"] < args.want_moved or len(told["layers"]) < args.want_layers:
            raise ValueError(f"too little seen: {told}")
    except ValueError as e:
        print(f"backdrop_check: FAIL {args.log}: {e}")
        return 1
    print(f"backdrop_check: PASS {args.log}: {told}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
