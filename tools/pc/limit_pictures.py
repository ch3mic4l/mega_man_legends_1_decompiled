#!/usr/bin/env python3
"""The pictures of a limit for models at 60 FPS (docs/design-2.0/interpolation.md, "The limits"; task m7-limits60x20a).

  limit_pictures.py events CHOSEN.json OUT.json
        from `stage_steps.py choose --json`: for each kind with a row the moment of its largest accepted movement in sight and the one of the
        smallest refused jump in sight, each for the measure (root, part, turn) that has the most to show, and up to two more of each to look at
        where the first is dark. A kind nothing of which was refused has the first only; one that never moved in sight is named.
  limit_pictures.py sheets EVENTS.json DIR PARTS OUT [--per-sheet N]
        DIR: what `stage_steps.py play --mode pictures --capture EVENTS.json` left; PARTS: the records of the same routes (`play --parts`), which say
        where on the screen a model was. OUT/sheet-N.png: a row per moment, cut out round the
        model: the pass before, the picture half way, the pass itself. OUT/index.txt names the rows. Of the moments for the same limit the first
        whose half way picture shows something (a fade does not) is taken, and the dark ones are named; none, a model that was not drawn there
        and a moment without a picture in between fail the run. Game pictures: never in git.

Exit status: 0; 1 a moment has no pictures; 2 usage or set-up."""
import argparse
import json
import sys
from pathlib import Path

import between_check
import scale_play
from stage_steps import LOOKS

READ_LATER = 2      # a capture has a drawn pass under the pass at whose top it was read (frame_rate_play.captured)
SCALE = 2
DARK = 40           # a picture cut out in which no colour is brighter than this shows nothing: a fade
CELL = 200          # pixels of one of the three pictures, at the game's 320 x 240 times SCALE before it is made smaller
MEASURES = ("root", "offset", "turn")


def events(chosen):
    """([{route, pass, kind, what, step, limit}], the kinds that never moved in sight) of the rows in CHOSEN. The moments of one kind and
    WHAT follow each other, the best first."""
    out, unseen = [], []
    for k, row in sorted(chosen["rows"].items()):
        seen = [(route, one[k]["seen"]) for route, one in chosen["refused"].items() if one.get(k, {}).get("seen")]
        unit = dict(zip(MEASURES, (row[0], row[1], row[2] / 100)))
        most, least = {n: [] for n in MEASURES}, {n: [] for n in MEASURES}
        for route, s in seen:
            for n in MEASURES:
                (accepted, refused) = s[n]
                most[n] += [(step, at, route) for step, at in accepted]
                least[n] += [(step, at, route) for step, at in refused]
        shows = lambda n: unit[n] * (60 if n == "turn" else 1)      # a turn by 1.0 moves the end of a limb by its length
        if not any(most.values()):
            unseen.append(k)
        for what, found in (("accepted", most), ("refused", least)):
            found = {n: sorted(x, key=lambda x: x[0], reverse=what == "accepted") for n, x in found.items() if x}
            if not found:
                continue
            n = "root" if what == "refused" and "root" in found else max(found, key=shows)
            out += [{"route": route, "pass": at, "kind": k, "what": what, "measure": n, "step": step, "limit": unit[n]}
                    for step, at, route in found[n][:LOOKS]]
    return out, unseen


def ranges(moments):
    """{route: [(first, last)...]} for --between-capture: the pass before each moment and its own, joined where they touch."""
    out = {}
    for m in sorted(moments, key=lambda m: m["pass"]):
        first, last = m["pass"] - 1 + READ_LATER, m["pass"] + READ_LATER
        mine = out.setdefault(m["route"], [])
        if mine and first <= mine[-1][1] + 1:
            mine[-1] = (mine[-1][0], max(last, mine[-1][1]))
        else:
            mine.append((first, last))
    return out


def model_box(parts, moment):
    """The model of MOMENT on the screen, by the recorder: left, top, right, bottom of all its parts, or None."""
    import numpy as np
    group, kind = int(moment["kind"][:2], 16), int(moment["kind"][2:], 16)
    here = parts[(parts["pass"] == moment["pass"]) & (parts["group"] == group) & (parts["kind"] == kind)]
    if not len(here):
        return None
    v = here[moment["measure"]].astype(float)
    size = np.abs(v).max(1) if v.ndim == 2 else v
    mine = here[here["generation"] == here["generation"][np.abs(size - moment["step"]).argmin()]]
    if np.abs(size - moment["step"]).min() > 0.02:
        return None
    b = mine["box"].astype(int)
    return b[:, 0].min(), b[:, 1].min(), b[:, 2].max(), b[:, 3].max()


def cut(picture, box):
    """CELL x CELL of the RGB of PICTURE round BOX: a model larger than that is made smaller, by whole pixels left out."""
    import numpy as np
    a = np.frombuffer(picture, np.uint8).reshape(240 * SCALE, 320 * SCALE, 4)[:, :, :3]
    l, t, r, b = (max(-40, min(x, 360)) * SCALE for x in box)
    step = max(1, -(-(max(r - l, b - t) + 24) // CELL))
    size = CELL * step
    x, y = (max(0, min((lo + hi - size) // 2, most - size)) for lo, hi, most in ((l, r, 320 * SCALE), (t, b, 240 * SCALE)))
    got = a[y:y + size:step, x:x + size:step]
    out = np.zeros((CELL, CELL, 3), np.uint8)
    out[:got.shape[0], :got.shape[1]] = got
    return out


def sheets(moments, folder, records, out, per_sheet):
    import numpy as np
    out.mkdir(parents=True, exist_ok=True)
    rows, bad, dark = {}, [], []
    order = {id(m): i for i, m in enumerate(moments)}
    for route, spans in sorted(ranges(moments).items()):
        parts = np.load(records / f"{route}.npz")["parts"]
        mine = [m for m in moments if m["route"] == route]
        want = {m["pass"] + d for m in mine for d in (-1, 0)}
        got = {}
        with open(folder / f"{route}.capture", "rb") as stream:
            for i, (first, last) in enumerate(spans):
                for n, live, mid in between_check.pictures(stream, first, last, SCALE, more=i + 1 < len(spans)):
                    if n - READ_LATER in want:
                        got[n - READ_LATER] = live, mid
        for m in mine:
            name = f"{m['kind']} {m['what']} {m['measure']} {m['step']:.4g} of {m['limit']:.4g}, {route} {m['pass']}"
            before, (live, mid), box = got[m["pass"] - 1], got[m["pass"]], model_box(parts, m)
            if box is None or not mid:
                bad.append(f"{name}: " + ("the model is not there" if box is None else "no picture in between"))
                continue
            three = [cut(p, box) for p in (before[0], mid, live)]
            if three[1].max() <= DARK:
                dark.append(name)
                continue
            limit = m["kind"], m["what"]
            if limit not in rows or order[id(m)] < rows[limit][0]:
                rows[limit] = order[id(m)], name + f", box {tuple(map(int, box))}", three
    asked = {(m["kind"], m["what"]) for m in moments}
    bad += [f"{kind} {what}: every picture of it is dark" for kind, what in sorted(asked - rows.keys())]
    rows = [(*k, *v[1:]) for k, v in sorted(rows.items())]
    index = []
    columns = 2
    for i in range(0, len(rows), per_sheet):
        batch = rows[i:i + per_sheet]
        high = -(-len(batch) // columns)
        sheet = np.full((high * (CELL + 4), columns * (3 * CELL + 16), 3), 255, np.uint8)
        for j, (_, _, name, three) in enumerate(batch):
            y, x = j // columns * (CELL + 4), j % columns * (3 * CELL + 16)
            for c, one in enumerate(three):
                sheet[y:y + CELL, x + c * (CELL + 2):x + c * (CELL + 2) + CELL] = one
            index.append(f"sheet-{i // per_sheet:02d} row {j // columns + 1} {'right' if j % columns else 'left'}: {name}")
        scale_play.write_png(out / f"sheet-{i // per_sheet:02d}.png", sheet.shape[1], sheet.shape[0], sheet.tobytes())
    (out / "index.txt").write_text("\n".join(index) + "\n")
    for line in dark:
        print("limit-pictures: dark, another moment is looked at:", line)
    for line in bad:
        print("limit-pictures: FAIL", line)
    print(f"limit-pictures: {len(rows)} of {len(asked)} limits, {len(moments)} moments, on {-(-len(rows) // per_sheet)} sheets")
    return 1 if bad or not rows else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    p = sub.add_parser("events")
    p.add_argument("chosen", type=Path)
    p.add_argument("out", type=Path)
    p = sub.add_parser("sheets")
    p.add_argument("events", type=Path)
    p.add_argument("folder", type=Path)
    p.add_argument("records", type=Path)
    p.add_argument("out", type=Path)
    p.add_argument("--per-sheet", type=int, default=12)
    a = ap.parse_args(argv)
    try:
        if a.what == "sheets":
            return sheets(json.loads(a.events.read_text()), a.folder, a.records, a.out, a.per_sheet)
        got, unseen = events(json.loads(a.chosen.read_text()))
        a.out.write_text(json.dumps(got, indent=0) + "\n")
        if unseen:
            print(f"limit-pictures: {len(unseen)} kinds never moved in sight on these routes: {' '.join(unseen)}")
        print(f"limit-pictures: {len(got)} moments for {len({(m['kind'], m['what']) for m in got})} limits on {len({m['route'] for m in got})} routes")
        return 0 if got else 1
    except (OSError, ValueError, KeyError) as why:
        print(f"limit-pictures: {why}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
