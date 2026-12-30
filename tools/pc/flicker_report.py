#!/usr/bin/env python3
"""Sums up a flicker capture (`pc_game --flicker-log FILE`; docs/pc-port/video.md, "Flicker capture").

    .venv/bin/python tools/pc/flicker_report.py LOG [--passes FIRST:LAST] [--gap 12] [--min-px 100] [--top 5]
                                                 [--swap-px 20000] [--swap-passes 4]

One block per run of flicker: passes with a patch that changed and came back, at most --gap passes apart. Each names its passes, the moments
(cd:N+K), the pixels by cause, and the --top patches by pixels: what was there, what stood there instead, the box. `moved` patches (something
that passed by) are motion, not flicker, and are left out, with one exception: where at least --swap-px pixels of them came back after exactly
one pass, --swap-passes passes in a row or more, two pictures take turns, and an `alternating` block names the span. The last block sums the counts of all passes read. The log holds counts, texture
coordinates and record addresses, no picture; it stays under build/ all the same.
Exit 0; 2 when LOG is not such a log."""
import argparse
from collections import Counter, defaultdict, namedtuple
import sys

COLUMNS = ("pass moment vblank disp_vblank disp disp_sets area table built timing packets prims dropped_size sat_vertices sat_prims wrap_prims obj_near "
           "face_near cull_sat list_sat list_cull face_screen order_changes level_switches level_bounces camera_moved holes overflow "
           "flicker_px").split()
CAUSES = "order cover size objnear facenear cull list screen level split srcgone gone moved shade wrap".split()
TEXT = {"moment", "disp", "area", "table", "timing"}
HEADER = "#P\tpass\t"
COUNTS = ["dropped_size", "sat_vertices", "wrap_prims", "obj_near", "face_near", "cull_sat", "list_cull", "list_sat", "face_screen", "order_changes",
          "level_switches", "level_bounces", "holes", "overflow"]

Flick = namedtuple("Flick", "back out px cause cause_out cause_back box was instead")
Log = namedtuple("Log", "passes flicks")


def read_log(path):
    passes, flicks = [], []
    with open(path, encoding="utf-8") as f:
        if not f.readline().startswith(HEADER):
            raise ValueError(f"{path}: not a flicker log")
        for line in f:
            t = line.rstrip("\n").split("\t")
            if t[0] == "P" and len(t) == len(COLUMNS) + 1:
                row = {k: v if k in TEXT else int(v) for k, v in zip(COLUMNS[:-1], t[1:])}
                row["flicker_px"] = dict(zip(CAUSES, map(int, t[-1].split(","))))
                passes.append(row)
            elif t[0] == "F" and len(t) == 10:
                a, b = t[7].split("-")
                flicks.append(Flick(int(t[1]), int(t[2]), int(t[3]), t[4], t[5], t[6], tuple(map(int, (a + "," + b).split(","))), t[8], t[9]))
            elif t[0] != "#F":
                raise ValueError(f"{path}: bad line: {line[:80]!r}")
    return Log(passes, flicks)


def summarise(log, first, last):
    """{causes: pixels by cause, patches: (cause, was, instead) -> [pixels, passes, box], counts, timing} of the passes first..last."""
    causes, patches = Counter(), defaultdict(lambda: [0, set(), None])
    for f in log.flicks:
        if first <= f.back <= last and f.cause != "moved":
            causes[f.cause] += f.px
            p = patches[(f.cause, *sorted((f.was, f.instead)))]
            p[0] += f.px
            p[1].add(f.back)
            b = p[2] or f.box
            p[2] = (min(b[0], f.box[0]), min(b[1], f.box[1]), max(b[2], f.box[2]), max(b[3], f.box[3]))
    rows = [r for r in log.passes if first <= r["pass"] <= last]
    return {"causes": dict(causes), "patches": patches, "counts": {k: sum(r[k] for r in rows) for k in COUNTS},
            "timing": Counter(r["timing"] for r in rows if r["timing"] != "-"), "passes": len(rows)}


def runs(log, first, last, gap, min_px):
    px = Counter()
    for f in log.flicks:
        if first <= f.back <= last and f.cause != "moved":
            px[f.back] += f.px
    out = []
    for p in sorted(k for k, v in px.items() if v >= min_px):
        if out and p - out[-1][1] <= gap:
            out[-1][1] = p
        else:
            out.append([p, p])
    return out


def alternating(log, first, last, swap_px, swap_passes):
    """[first pass, last pass, pixels, {(was, instead): pixels}] of each span whose pictures take turns: `moved` patches back after one pass."""
    px, pairs = Counter(), defaultdict(Counter)
    for f in log.flicks:
        if f.cause == "moved" and f.back - f.out == 1 and first <= f.back <= last:
            px[f.back] += f.px
            pairs[f.back][tuple(sorted((f.was, f.instead)))] += f.px
    spans = []
    for p in sorted(k for k, v in px.items() if v >= swap_px):
        if not spans or p != spans[-1][1] + 1:
            spans.append([p, p, 0, Counter()])
        spans[-1][1] = p
        spans[-1][2] += px[p]
        spans[-1][3].update(pairs[p])
    return [s for s in spans if s[1] - s[0] + 1 >= swap_passes]


def show(s, top):
    print("  counts: " + " ".join(f"{k}={v}" for k, v in s["counts"].items() if v) + "; buffers: "
          + (" ".join(f"{k}x{v}" for k, v in sorted(s["timing"].items())) or "in step"))
    print("  pixels: " + " ".join(f"{k}={v}" for k, v in sorted(s["causes"].items(), key=lambda x: -x[1])))
    for (cause, a, b), (px, passes, box) in sorted(s["patches"].items(), key=lambda x: -x[1][0])[:top]:
        print(f"  {cause:8} {px:7} px in {len(passes):4} passes, box {box[0]},{box[1]}-{box[2]},{box[3]}: {a} | {b}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("log")
    ap.add_argument("--passes", default="1:2147483647", metavar="FIRST:LAST")
    ap.add_argument("--gap", type=int, default=12)
    ap.add_argument("--min-px", type=int, default=100)
    ap.add_argument("--top", type=int, default=5)
    ap.add_argument("--swap-px", type=int, default=20000)
    ap.add_argument("--swap-passes", type=int, default=4)
    a = ap.parse_args(argv)
    first, last = map(int, a.passes.split(":"))
    try:
        log = read_log(a.log)
    except ValueError as e:
        print(f"flicker-report: {e}", file=sys.stderr)
        return 2
    moment = {r["pass"]: r["moment"] for r in log.passes}
    for x, y in runs(log, first, last, a.gap, a.min_px):
        s = summarise(log, x, y)
        n = len({f.back for f in log.flicks if x <= f.back <= y and f.cause != "moved"})
        print(f"passes {x}-{y} (cd:{moment.get(x, '?')} to cd:{moment.get(y, '?')}), {n} with flicker")
        show(s, a.top)
    for x, y, px, pairs in alternating(log, first, last, a.swap_px, a.swap_passes):
        print(f"alternating {x}-{y} (cd:{moment.get(x, '?')} to cd:{moment.get(y, '?')}), {px // (y - x + 1)} px a pass")
        for (was, instead), n in pairs.most_common(a.top):
            print(f"  {n:8} px: {was} | {instead}")
    s = summarise(log, first, last)
    print(f"all {s['passes']} passes read")
    show(s, 0)
    return 0


if __name__ == "__main__":
    sys.exit(main())
