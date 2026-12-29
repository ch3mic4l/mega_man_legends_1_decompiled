#!/usr/bin/env python3
"""Which things still move at 30 while the game shows 60 pictures a second, stage by stage (docs/design-2.0/interpolation.md, "N11").

  stage_steps.py play --out DIR [--entries ID...] [--mode answers|pictures] [--parts] [--cards DIR] [--capture FILE] [--jobs N]
        plays recorded routes of config/release_milestones.yaml (and the cards they start from) with 60 FPS on and pc_game --steps-log. Each
        replay is judged by the release check's own rules. DIR/ID.json is one route's table with its names; no --entries: COVER, the
        smallest set of routes that reaches every stage a route reaches. `pictures` draws the in-between pictures too (a build with
        the Vulkan renderer, a card or a CPU driver); `answers` needs neither. --parts: also DIR/ID.npz, how far every part of every
        model moved in every pass (pc_game --steps-parts). --cards DIR: exactly the routes named; a route that starts from another one's
        card takes DIR/THAT.mcd, a card an earlier run of that route left, so routes can run side by side. A table is written when its
        route ends: a run that is cut off keeps what it has. --capture FILE: the moments of `limit_pictures.py events`: their pictures at 2x,
        each with the one half way to it, as DIR/ID.capture (the original pace, --between-draw). DIR/play.batch: the routes asked for, which of
        them are done, and whether the run came to its end.
  stage_steps.py table DIR... [--objects N] [--routes ID...]
        adds the tables up: a line per stage, why whole passes were not blended, then what steps, by how much of the picture it
        covers, what is never seen twice, and the steps of the kinds of model that have no limit yet.
  stage_steps.py same DIR DIR [--routes ID...]
        whether two runs of the same routes (answers and pictures) have the same numbers.
  stage_steps.py choose DIR... [--table FILE] [--json FILE] [--jobs N] [--routes ID...]
        from the records `play --parts` kept: for each kind of model the largest movement that goes on, the smallest jump above it, the jumps
        that lie inside the movement, and the rows of the table in between.c with what they refuse. A kind that jumps by less than it moves
        gets a limit from rest besides and is named. --table src/pc/features/interp/between.c: that file's table must be these rows; every row that differs is
        named, with the smallest recorded jump a too wide limit lets in.

EVERY DIR is looked at on its own first (`table`, `same`, `choose`): one that is missing, cannot be read, holds nothing, or whose play.batch says that
the run stopped or a route failed is named, and nothing is printed or written but that. --routes ID...: the routes all DIRs together must hold (`same`:
each of the two), no more and no fewer. Only with it a DIR without a play.batch counts, and the finished routes of a run that was cut off.

Exit status: 0; 1 a route failed, a DIR is refused (above), a table is not whole or not of one revision, two runs differ; 2 usage or set-up.
"""
import argparse
import json
import math
import re
import shutil
import subprocess
import sys
import threading
import zipfile
import zlib
from bisect import bisect_right
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tools")]

STAGES = 31
# the routes of docs/pc-playthrough.md's stage table that together reach every stage with an entry there
COVER = ("seg_lake_earned_mb_maingate_omega_through", "museum-open-earned", "card-clozer-chained-area0", "card-lake-earned-life-takeoff-survey",
         "boss-kattelox", "death-continue-title", "area2-barrier")
RESULTS = ("smooth", "camera", "still", "fresh", "jump", "no-limit", "part", "refused", "no-key", "no-record")
STEPS = RESULTS[4:]
STEP_SHARES = ("root50", "root95", "root99", "rootmost", "part50", "part95", "part99", "partmost")
SITES = ("outside the drawers", "player", "air part", "jointed part", "placed part", "part without flags", "billboard", "stage model", "effect sprite",
         "effect line", "effect square", "shadow")
WHY = ("keyed", "no step owner", "no record", "unknown owner", "full", "no identity", "ambiguous", "kind withheld", "-")
COMMANDS = ("", "polygon", "line", "rectangle", "backdrop")
# what stands between a queue's writer and the game code that asked for the element
QUEUES = re.compile(r"(?:.*_)?(?:pc_\w+|on_queued|caller|pend|Effect_take_\w+|Shadow_queue_\w+)(?:\.\w+)*")
NUMBER = {"stage", "command", "site", "why", "caller", "primitives", "outside", "corners", "area", "passes", "first", "last"}


class LogError(ValueError):
    pass


def fields(line):
    out = {}
    for word in line.split()[1:]:
        key, eq, value = word.partition("=")
        if not eq or key in out:
            raise LogError(f"not a field: {word!r}")
        out[key] = int(value) if key in NUMBER else float(value) if key == "own" else value
    return out


def read(text):
    """The table of one --steps-log, or LogError when it is not whole."""
    lines = text.splitlines()
    if len(lines) < 3 or not re.fullmatch(r"steps 1 mode=(answers|pictures)", lines[0]):
        raise LogError("not a --steps-log")
    if lines[-1] != "end" or not text.endswith("\n"):
        raise LogError("the table has no end: the program stopped early or lost a part of it")
    m = re.fullmatch(r"heard=(\d+) commands=(\d+) lost=(\d+) banks=(\d+)", lines[-2])
    if not m or m[1] != m[2] or m[3] != "0" or m[1] == "0":
        raise LogError(f"commands were lost or none came: {lines[-2]}")
    doc = {"mode": lines[0].split("=")[1], "commands": int(m[1]), "banks": int(m[4]), "stages": {}, "rows": [], "kinds": [], "handlers": [], "callers": {0: []}}
    for line in lines[1:-2]:
        kind = line.split(" ", 1)[0]
        if kind == "stage":
            head, _, cut = line.partition(" cut")
            words = head.split()
            s = {k: int(v, 16 if k == "areas" else 10) for k, v in (w.split("=") for w in words[2:])}
            s["cut"] = {k: int(v) for k, v in (w.split("=") for w in cut.split())}
            if s["pairs"] + sum(s["cut"].values()) != s["passes"] or s["usable"] > s["moved"]:
                raise LogError(f"a stage's counts do not add up: {line}")
            doc["stages"][int(words[1])] = s
        elif kind == "row":
            row = fields(line)
            if row["result"] not in RESULTS:
                raise LogError(f"unknown result: {line}")
            doc["rows"].append(row)
        elif kind == "kind":
            doc["kinds"].append({k: v if k in ("group", "kind", "limit") else int(v) for k, v in fields(line).items()})
        elif kind == "handler":
            doc["handlers"].append(fields(line))
        elif kind == "caller":
            number, *at = line.split()[1:]
            doc["callers"][int(number)] = [int(x, 16) for x in at]
        else:
            raise LogError(f"unknown line: {line}")
    if any(r["stage"] not in doc["stages"] or r["caller"] not in doc["callers"] for r in doc["rows"]):
        raise LogError("a row of no stage or no caller")
    return doc


class Names:
    """Handlers by the game's symbol files, callers by the program's own symbols."""

    def __init__(self, program=None, root=ROOT):
        self.root, self.files, self.at, self.name, self.base = root, {}, [], [], 0
        if program:
            rows = set()
            for line in subprocess.run(["nm", "--defined-only", str(program)], check=True, capture_output=True, text=True).stdout.splitlines():
                at, kind, name = line.split()
                if kind in "tT":
                    rows.add((int(at, 16), name))
                if name == "__executable_start":
                    self.base = int(at, 16)
            self.at, self.name = map(list, zip(*sorted(rows)))

    def symbols(self, name):
        if name not in self.files:
            path = self.root / f"config/symbols.us.{name}.txt"
            text = path.read_text() if path.is_file() else ""
            self.files[name] = {int(at, 16): sym for sym, at in re.findall(r"^(\w+) = 0x([0-9A-Fa-f]{8});", text, re.M)}
        return self.files[name]

    def handler(self, stage, at):
        at = int(at, 16)
        return "" if not at else self.symbols("main").get(at) or self.symbols(f"ovl.st{stage:02x}").get(at) or f"func_{at:08X}"

    def caller(self, frames):
        """The first function of the calls that is the game's own code and not the queue's writer."""
        for frame in frames:
            i = bisect_right(self.at, frame - 1 + self.base) - 1
            if i >= 0 and not QUEUES.fullmatch(self.name[i]):
                return self.name[i]
        return ""


def named(doc, names):
    """DOC with names in place of addresses; rows that then say the same thing are added up."""
    rows = {}
    for r in doc["rows"]:
        row = {"stage": r["stage"], "result": r["result"], "command": COMMANDS[r["command"]], "site": SITES[r["site"]], "id": f"{r['group']}/{r['kind']}",
               "handler": names.handler(r["stage"], r["handler"]), "caller": names.caller(doc["callers"][r["caller"]]), "why": WHY[r["why"]]}
        key = tuple(row.values())
        old = rows.setdefault(key, {**row, "primitives": 0, "outside": 0, "corners": 0, "area": 0, "own": -1.0, "passes": 0, "first": r["first"], "last": 0})
        for k in ("primitives", "outside", "corners", "area"):
            old[k] += r[k]
        old["own"], old["passes"] = max(old["own"], r["own"]), max(old["passes"], r["passes"])
        old["first"], old["last"] = min(old["first"], r["first"]), max(old["last"], r["last"])
    handlers = [{"stage": int(h["stage"]), "id": f"{h['group']}/{h['kind']}", "handler": names.handler(int(h["stage"]), h["handler"]), "passes": h["passes"]}
                for h in doc["handlers"]]
    return {"mode": doc["mode"], "commands": doc["commands"], "banks": doc["banks"], "stages": {str(k): v for k, v in doc["stages"].items()},
            "rows": list(rows.values()), "kinds": doc["kinds"], "handlers": handlers}


# what `play` leaves beside its tables: {"routes": {ID: null not played yet, "done", or why it failed}, "ended": null while it runs, then its exit status}
BATCH = "play.batch"
CARD_SIZE = 131072


def write_batch(out, routes, ended=None):
    new = out / (BATCH + ".new")
    new.write_text(json.dumps({"routes": routes, "ended": ended}, indent=0) + "\n")
    new.replace(out / BATCH)


def batch(folder, suffix, named_routes):
    """({route: its file}, a line about them) of one folder that `play` filled, or LogError. NAMED_ROUTES: the caller compares the routes with
    a list of its own, so a folder without one, or one of a run that was cut off, gives what is finished in it."""
    try:
        paths = {p.stem: p for p in sorted(Path(folder).iterdir()) if p.suffix == suffix}       # glob() is silent where iterdir() raises
        listed = (Path(folder) / BATCH).exists()
    except OSError as why:
        raise LogError(f"{folder}: {why.strerror}") from None
    if not paths:
        raise LogError(f"{folder}: no {'table' if suffix == '.json' else 'record of play --parts'} there")
    if not listed:
        if not named_routes:
            raise LogError(f"{folder}: no {BATCH} there, so nobody knows which routes it should hold: name those of all folders with --routes")
        return paths, f"{folder}: {len(paths)} routes, no {BATCH}: {' '.join(paths)}"
    try:
        doc = json.loads((Path(folder) / BATCH).read_text())
        routes, ended = doc["routes"], doc["ended"]
        if not routes or not all(x is None or isinstance(x, str) for x in routes.values()) or ended is not None and type(ended) is not int:
            raise ValueError("not what play writes")
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as why:
        raise LogError(f"{folder}/{BATCH}: {why!r}") from None
    done = [r for r, x in routes.items() if x == "done"]
    left = "; ".join(f"{r}: {x or 'not finished'}" for r, x in routes.items() if x != "done")
    if wrong := sorted(paths.keys() - routes.keys()):
        raise LogError(f"{folder}: {', '.join(wrong)} there, not on the list in {BATCH}")
    if wrong := [r for r in done if r not in paths]:
        raise LogError(f"{folder}: no {suffix} file of {', '.join(wrong)}, done by {BATCH}")
    if (left or ended != 0) and not named_routes:
        raise LogError(f"{folder}: the run {'stopped before its end' if ended is None else f'ended with {ended}'}, {len(done)} of {len(routes)} routes done; {left}")
    if not done:
        raise LogError(f"{folder}: none of its {len(routes)} routes is done; {left}")
    return {r: paths[r] for r in done}, f"{folder}: {len(done)} of {len(routes)} routes: {' '.join(sorted(done))}" + (f" (left out: {left})" if left else "")


def batches(folders, suffix, named_routes=None):
    """({route: its file} of all FOLDERS, {folder: its routes}, a line about each). Each is looked at on its own: one that never came is not a
    smaller sum. All that are wrong are named."""
    out, held, lines, bad = {}, {}, [], []
    for folder in folders:
        try:
            paths, line = batch(folder, suffix, named_routes)
        except LogError as why:
            bad.append(str(why))
            continue
        bad += [f"{path}: {route} is there twice, first as {out[route]}" for route, path in paths.items() if route in out]
        out.update(paths)
        held[str(folder)] = sorted(paths)
        lines.append(line)
    if named_routes and not bad:
        bad += [f"no folder holds {r}" for r in sorted(set(named_routes) - out.keys())] + [f"{out[r]}: not one of --routes" for r in sorted(out.keys() - set(named_routes))]
    if bad:
        raise LogError("; ".join(bad))
    return out, held, lines


# steps.h, PcStepsPart
PART = [("pass", "<u4"), ("generation", "<u4"), ("handler", "<u4"), ("part", "<u4"), ("stage", "u1"), ("area", "u1"), ("verdict", "u1"), ("group", "u1"),
        ("kind", "u1"), ("site", "u1"), ("zero", "u1", 2), ("root", "<i4", 3), ("offset", "<f4", 3), ("reach", "<f4"), ("turn", "<f4"), ("box", "<i2", 4)]


def read_parts(path):
    """The records of one --steps-parts file, or LogError when it is not whole."""
    import numpy as np
    data = Path(path).read_bytes()
    size = np.dtype(PART).itemsize
    if data[:8] != b"MMLPART3" or (len(data) - 8) % size or len(data) < 8 + size:
        raise LogError(f"{Path(path).name}: not a whole --steps-parts file")
    rows = np.frombuffer(data, PART, offset=8)
    if rows[-1]["pass"] != 0xFFFFFFFF or rows[-1]["handler"] != len(rows) - 1:
        raise LogError(f"{Path(path).name}: the records have no end, or not all of them came")
    if len(rows) == 1:
        raise LogError(f"{Path(path).name}: no part of any model in it")
    return rows[:-1]


# THE RULE FOR A LIMIT (docs/design-2.0/interpolation.md, "The limits"). A step GOES ON when it is the third or later in a row that are each like
# the one before (CADENCE: the game moves some models only every second or third pass; LIKE: the two differ by at most half of the larger one).
# The limit is the largest step that goes on. Everything larger came alone: a jump, refused. FLOOR: the smallest step there is (the turn: rounding).
# REST: alone from standing to standing. Such a step of the object itself can be a jump SMALLER than the movement (jumps_inside); one of up to
# SMALL units, or a quarter of the limit, is told apart by nobody. OFTEN: that part of the steps that go on makes a speed the kind's own. A kind
# with such a jump gets a fourth figure, the limit FROM REST, just under its smallest jump: a longer step is accepted only when it goes on from the
# one of the pass before (like it, as above), and a jump from standing does not.
SMALL, OFTEN = 4, 0.01
CADENCE, IN_A_ROW, LIKE, REST = 3, 3, 0.5, 8
FLOOR = (1, 1, 2)
MEASURES = {"root": 1.0, "offset": 1.0, "turn": 0.02}        # and the difference that is rounding
TURN_MOST = 141         # hundredths, a quarter round: from there on the corners' straight way does not tell which way it turns
ROUTE_LIMIT_TIME = 600
IN_SIGHT = 4            # so many pixels of a part, across and down, must lie on the 320 x 240 screen for a picture to show it
LOOKS, APART = 3, 30    # so many moments are kept to look at, so many passes from each other


def runs(v, key, at, noise):
    """Of the steps V (n x 3), in the order of KEY and pass AT: sizes, whether each belongs to a movement that goes on, whether it came
    alone from standing to standing, and whether it is like the step of the very pass before (goes_on in between.c)."""
    import numpy as np
    size = np.abs(v).max(1)
    go, alone = np.zeros(len(size), bool), np.zeros(len(size), bool)
    led = np.r_[False, (key[1:] == key[:-1]) & (at[1:] == at[:-1] + 1) &
                (np.abs(v[1:] - v[:-1]).max(1) <= np.maximum(size[1:], size[:-1]) * LIKE)]
    m = np.nonzero(size > 0)[0]
    if not len(m):
        return size, go, alone, led
    s, w, k, t = size[m], v[m], key[m], at[m]
    near = (k[1:] == k[:-1]) & (t[1:] - t[:-1] <= CADENCE)
    larger = np.maximum(s[1:], s[:-1])
    like = near & (np.abs(w[1:] - w[:-1]).max(1) <= np.maximum(noise, larger * LIKE))
    run = np.cumsum(np.r_[True, ~like])
    go[m] = np.bincount(run)[run] >= IN_A_ROW
    before, after = np.r_[False, near & (s[:-1] * REST > s[1:])], np.r_[near & (s[1:] * REST > s[:-1]), False]
    drawn = np.zeros((2, len(size)), bool)         # was it there the pass before, and after?
    there = (key[1:] == key[:-1]) & (at[1:] == at[:-1] + 1)
    drawn[0, 1:], drawn[1, :-1] = there, there
    alone[m] = ~go[m] & ~before & ~after & drawn[0, m] & drawn[1, m]
    return size, go, alone, led


def kept_parts(path):
    """The records `play --parts` kept of one route, or LogError."""
    import numpy as np
    try:
        with np.load(path) as kept:
            r = kept["parts"]
    except (OSError, ValueError, KeyError, EOFError, zipfile.BadZipFile, zlib.error) as why:
        raise LogError(f"{path}: {why}") from None
    if r.dtype != np.dtype(PART) or not len(r):
        raise LogError(f"{path}: " + ("no part of any model in it" if r.dtype == np.dtype(PART) else "not the records of play --parts"))
    return r


def route_steps(path):
    """One route's parts, in order: kind, pass, blended, and for each measure what `runs` says."""
    import numpy as np
    r = kept_parts(path)
    r = r[np.lexsort((r["pass"], r["part"], r["generation"]))]
    key = r["generation"].astype(np.uint64) << np.uint64(32) | r["part"]
    at = r["pass"].astype(np.int64)
    out = {}
    for name, noise in MEASURES.items():
        v = r[name].astype(np.float64)
        out[name] = runs(v if v.ndim == 2 else np.maximum(v, 0)[:, None], key, at, noise)
    return r["group"].astype(int) << 8 | r["kind"], r, out


def route_measured(path):
    """{kind: {measure: (largest that goes on and where, the lone sizes with their passes), "stages": ...}}"""
    import numpy as np
    kind, r, steps = route_steps(path)
    out = {}
    order = np.argsort(kind, kind="stable")
    ids, first = np.unique(kind[order], return_index=True)
    for k, m in zip(ids.tolist(), np.split(order, first[1:])):
        got = out[k] = {"stages": sorted(set(r["stage"][m].tolist())), "parts": len(m)}
        for name, (size, go, *_) in steps.items():
            s, at = size[m], r["pass"][m]
            on = np.where(go[m], s, 0)
            i = int(on.argmax())
            lone = np.nonzero((s > 0) & ~go[m])[0]
            sizes, where = np.unique(s[lone], return_index=True)
            got[name] = ((float(on[i]), int(at[i])), list(zip(sizes.tolist(), at[lone][where].tolist())))
    return Path(path).stem, out


def in_sight(box):
    """Of the parts with these boxes (left, top, right, bottom): which can be seen in a picture of 320 x 240."""
    import numpy as np
    b = box.astype(int)
    wide, high = np.minimum(b[:, 2], 320) - np.maximum(b[:, 0], 0), np.minimum(b[:, 3], 240) - np.maximum(b[:, 1], 0)
    return (wide >= IN_SIGHT) & (high >= IN_SIGHT)


def looks(sizes, passes):
    """The first LOOKS moments of these, in their order, APART passes from each other: [(size, pass)]."""
    out = []
    for s, at in zip(sizes.tolist(), passes.tolist()):
        if all(abs(at - x) >= APART for _, x in out):
            out.append((float(s), int(at)))
            if len(out) == LOOKS:
                break
    return out


def route_refused(job):
    """Under the limits, by kind: PARTS of blended passes, how many are REFUSED, models with one part refused and another not (SPLIT), per
    measure the largest accepted and the smallest refused steps in sight with their passes (SEEN, `looks`), how many models went how far (MOVED, and in SPEEDS the
    lengths of the steps that go on), and the object's own steps that came ALONE from standing to standing and were accepted."""
    import numpy as np
    path, limits = job
    kind, r, steps = route_steps(path)
    out = {}
    size, go, alone, led = steps["root"]
    sight = in_sight(r["box"])
    length = np.sqrt((r["root"].astype(np.float64) ** 2).sum(1))
    for k in np.unique(kind).tolist():
        m = np.nonzero((kind == k) & (r["verdict"] == 0))[0]
        row = limits.get(k)
        got = out[k] = {"parts": len(m), "refused": len(m), "split": 0, "seen": {}, "moved": {}, "speeds": {}, "alone": []}
        if not len(m) or row is None:
            continue
        over = {n: steps[n][0][m] * (100 if n == "turn" else 1) > row[i] for i, n in enumerate(MEASURES)}
        rest = row[3] if len(row) > 3 else row[0]
        over["root"] |= (size[m] > rest) & ~led[m]
        bad = over["root"] | over["offset"] | over["turn"]
        model = r["generation"][m].astype(np.uint64) << np.uint64(32) | r["pass"][m]
        ids, first, back = np.unique(model, return_index=True, return_inverse=True)
        n, b = np.bincount(back), np.bincount(back, bad)
        got["refused"], got["split"] = int(bad.sum()), int(((b > 0) & (b < n)).sum())
        for name in MEASURES:
            s = steps[name][0][m]
            ok, no = np.nonzero(~bad & sight[m] & (s > 0))[0], np.nonzero(over[name] & sight[m])[0]
            ok, no = ok[np.argsort(-s[ok], kind="stable")], no[np.argsort(s[no], kind="stable")]
            got["seen"][name] = looks(s[ok], r["pass"][m][ok]), looks(s[no], r["pass"][m][no])
        one = m[first]
        got["moved"] = {int(s): int(c) for s, c in zip(*np.unique(size[one][size[one] > 0], return_counts=True))}
        got["speeds"] = {int(s): int(c) for s, c in zip(*np.unique(np.rint(length[one][go[one]]), return_counts=True))}
        lone = m[alone[m] & ~bad & (size[m] > max(SMALL, rest / 4))]
        lives = Counter()
        for i in lone[np.unique(r["generation"][lone].astype(np.uint64) << np.uint64(32) | r["pass"][lone], return_index=True)[1]].tolist():
            lives[int(r["generation"][i]), int(size[i])] += 1
            got["alone"].append([int(size[i]), float(length[i]), int(r["generation"][i]), int(r["pass"][i])])
        got["alone"] = [[*x, lives[x[2], x[0]]] for x in got["alone"]]
    return Path(path).stem, out


def jumps_inside(routes):
    """What ROUTES (route_refused of one kind) accepted of the object's own steps although it was a jump: [(size, route, pass)], smallest first.
    A lone step is none if the kind often goes on at that speed (one pace of it), or if the same life takes the same step again and again."""
    speeds = Counter()
    for one in routes.values():
        speeds.update(one["speeds"])
    steady = sum(speeds.values())
    return sorted((size, route, at) for route, one in routes.items() for size, length, life, at, times in one["alone"]
                  if times < IN_A_ROW and sum(c for s, c in speeds.items() if abs(s - length) <= 1) < max(IN_A_ROW, steady * OFTEN))


def settle_limits(rows, routes):
    """Rows for which a jump lies inside the movement: {kind: (jumps, moving models, how many of them go faster than the smallest jump)}. ROWS
    is changed: the limit from rest just under the jump."""
    out = {}
    for k in list(rows):
        mine = {route: one[k] for route, one in routes.items() if k in one}
        jumps = jumps_inside(mine)
        if not jumps:
            continue
        moved = Counter()
        for one in mine.values():
            moved.update(one["moved"])
        under = jumps[0][0] - 1
        out[k] = (jumps, sum(moved.values()), sum(c for s, c in moved.items() if s > under) - len(jumps))
        rows[k][3:] = [under]
    return out


def choose_limits(measured):
    """{kind: [root, offset, turn in hundredths]}, whole numbers at or above the largest step that goes on, and what was found of each kind."""
    kinds = {}
    for route, got in measured.items():
        for k, one in got.items():
            t = kinds.setdefault(k, {"stages": set(), "parts": 0, **{n: {"most": (0.0, 0, route), "lone": []} for n in MEASURES}})
            t["stages"] |= set(one["stages"])
            t["parts"] += one["parts"]
            for n in MEASURES:
                (most, at), lone = one[n]
                t[n]["most"] = max(t[n]["most"], (most, at, route))
                t[n]["lone"] += [(s, p, route) for s, p in lone]
    rows = {}
    for k, t in kinds.items():
        row = [math.ceil(t["root"]["most"][0]), math.ceil(t["offset"]["most"][0]), min(TURN_MOST, math.ceil(t["turn"]["most"][0] * 100))]
        rows[k] = row = list(map(max, row, FLOOR))
        for n, limit in zip(MEASURES, row):
            high = limit / (100 if n == "turn" else 1)
            t[n]["next"] = min((x for x in t[n]["lone"] if x[0] > high), default=None)
    return rows, kinds


def game_table(text):
    """The table of limits in between.c: {kind: [root, offset, turn]} and, where there is one, the limit from rest."""
    body = text.partition("static const unsigned limits[][5] = {")[2].split("};", 1)[0]
    found = re.findall(r"\{(0x[0-9a-f]{4}|0),(\d+),(\d+),(\d+)(?:,(\d+))?\}", body)
    rows = {int(k, 0): [int(x) for x in row if x] for k, *row in found}
    if not rows or not len(rows) == len(found) == body.count("{"):
        raise LogError("the table of limits is not read, or a kind is in it twice")
    return rows


def judge_table(mine, rows, kinds):
    """What is wrong with the table MINE, by ROWS and the lone steps in KINDS."""
    wrong = []
    for k in sorted(mine.keys() | rows.keys()):
        name = f"{k >> 8:02x}/{k & 255:02x}"
        if k not in rows or k not in mine:
            wrong.append(f"{name}: " + ("no row by the rule" if k in kinds else "no route has this kind") if k not in rows else f"{name}: its row {rows[k]} is missing")
            continue
        if mine[k][3:] != rows[k][3:]:
            wrong.append(f"{name}: limit from rest {mine[k][3:] or 'none'}, by the rule {rows[k][3:] or 'none'}")
        for i, n in enumerate(MEASURES):
            if mine[k][i] == rows[k][i]:
                continue
            high = mine[k][i] / (100 if n == "turn" else 1)
            jump = min((x for x in kinds[k][n]["lone"] if x[0] * (100 if n == "turn" else 1) > rows[k][i] and x[0] <= high), default=None)
            wrong.append(f"{name}: {n} limit {mine[k][i]}, by the rule {rows[k][i]}" + (f": lets in a jump of {jump[0]:.4g} at {jump[2]}:{jump[1]}" if jump else ""))
    return wrong


def choose(a):
    from concurrent.futures import ProcessPoolExecutor
    found, held, lines = batches(a.folders, ".npz", a.routes)
    paths = [found[route] for route in sorted(found)]
    mine = game_table(a.table.read_text()) if a.table else None
    with ProcessPoolExecutor(a.jobs) as pool:
        rows, kinds = choose_limits(dict(pool.map(route_measured, paths, timeout=ROUTE_LIMIT_TIME)))
        under = lambda: dict(pool.map(route_refused, [(p, rows) for p in paths], timeout=ROUTE_LIMIT_TIME))
        refused = under()
        inside = {}
        while found := settle_limits(rows, refused):    # under a lower limit from rest smaller jumps are looked at: until none is let in
            for k, (jumps, moving, faster) in found.items():
                inside[k] = (sorted(jumps + inside[k][0]) if k in inside else jumps, moving, faster - (len(inside[k][0]) if k in inside else 0))
            refused = under()
    name = lambda k: f"{k >> 8:02x}/{k & 255:02x}"
    at = lambda x: f"{x[0]:.4g} {x[2]}:{x[1]}" if x else "none"
    print(f"{len(paths)} routes, {len(kinds)} kinds, {len(rows)} with a row", *lines, sep="\n")
    print("| Kind | Stages | Parts | Limits root, part, turn, from rest | Largest that goes on | Smallest jump above | Accepted alone, root | Refused | Models with one part refused |")
    print("|---|---|---:|---|---|---|---:|---:|---:|")
    for k in sorted(kinds, key=lambda k: -kinds[k]["parts"]):
        t, sums = kinds[k], [route[k] for route in refused.values() if k in route]
        parts, bad, split = (sum(x[i] for x in sums) for i in ("parts", "refused", "split"))
        print(f"| {name(k)} | {', '.join(map(str, sorted(t['stages'])))} | {t['parts']} | {', '.join(map(str, rows[k]))} | "
              f"{'; '.join(at(t[n]['most']) for n in MEASURES)} | {'; '.join(at(t[n]['next']) for n in MEASURES)} | "
              f"{sum(len(x['alone']) for x in sums)} | {100 * bad / max(1, parts):.3f} % | {split} |")
    for k, (jumps, moving, faster) in sorted(inside.items()):
        print(f"\n{name(k)}: a jump inside the movement, {len(jumps)} of them, smallest {jumps[0][0]} at {jumps[0][1]}:{jumps[0][2]}; {faster} of {moving} moving models "
              f"go faster than that: limit from rest {rows[k][3]}")
    print("\n" + "\n".join(f"        {{0x{k:04x},{','.join(map(str, rows[k]))}}}," for k in sorted(rows)))
    if a.json:
        key = lambda d: {f"{k:04x}": v for k, v in d.items()}
        a.json.write_text(json.dumps({"folders": held, "rows": key(rows), "kinds": key({k: {**t, "stages": sorted(t["stages"])} for k, t in kinds.items()}),
                                      "inside": key(inside), "refused": {route: key(x) for route, x in refused.items()}}) + "\n")
    if a.table:
        wrong = judge_table(mine, rows, kinds)
        print("\n" + "\n".join(f"stage-steps: FAIL {a.table.name}: {w}" for w in wrong) if wrong else f"\n{a.table.name}: its {len(rows)} rows are these")
        return 1 if wrong else 0
    return 0


def closure(entries, ids):
    """The entries of IDS and those whose cards they start from, in the manifest's order."""
    by_id = {e["id"]: e for e in entries}
    want = set()
    for name in ids:
        if name not in by_id:
            raise ValueError(f"no route of that name: {name}")
        while name != "new_game" and name not in want:
            want.add(name)
            name = by_id[name].get("start", "new_game")
    return [e for e in entries if e["id"] in want]


def play(a):
    import gpu_run
    import release_check as rc
    out = a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    doc, _ = rc.load(charged=True)
    given = {}
    if a.cards:
        known, want = {e["id"] for e in doc["milestones"]}, set(a.entries or [e["id"] for e in closure(doc["milestones"], COVER)])
        if want - known:
            raise ValueError(f"no route of that name: {', '.join(sorted(want - known))}")
        doc["milestones"] = [e for e in doc["milestones"] if e["id"] in want]
        given = {s: a.cards.resolve() / f"{s}.mcd" for s in (e.get("start", "new_game") for e in doc["milestones"]) if s != "new_game" and s not in want}
        gone = sorted(s for s, path in given.items() if not path.is_file() or path.stat().st_size != CARD_SIZE)
        if gone:
            raise ValueError(f"no card of {', '.join(gone)} in {a.cards}, or not a whole one ({CARD_SIZE} bytes)")
    else:
        doc["milestones"] = closure(doc["milestones"], a.entries or COVER)
    a.program = a.program.absolute()
    a.cd_timing, a.stage_setup_charge, a.exe = "cpu", True, rc.story_card.MAIN_EXE
    extra = ["--option", f"graphics.frame_rate={30 if a.capture else 60}", "--option", "graphics.renderer=" + ("high" if a.mode == "pictures" else "original")]
    ranges = {}
    if a.capture:
        import limit_pictures
        if a.mode != "pictures" or a.parts:
            raise ValueError("--capture needs --mode pictures, and takes no records: --parts is a run of its own")
        ranges = limit_pictures.ranges(json.loads(a.capture.read_text()))
        if ranges.keys() != {e["id"] for e in doc["milestones"]}:
            raise ValueError("--capture: the routes with moments are not the routes to play")
        extra += ["--option", "graphics.resolution=2x", "--between-draw"]
    command = rc.command

    def wanted(e, work):
        if ranges:
            return ["--between-capture", ",".join(f"{x}:{y}" for x, y in ranges[e["id"]]), str(work / f"{e['id']}.capture")]
        return ["--steps-log", str(work / f"{e['id']}.steps"), *(["--steps-parts", str(work / f"{e['id']}.parts")] if a.parts else [])]

    names, bad, taken = Names(a.program), [], set()
    routes, lock = dict.fromkeys(e["id"] for e in doc["milestones"]), threading.Lock()
    write_batch(out, routes)

    def ended(e, how):
        with lock:      # routes run side by side
            routes[e["id"]] = how
            write_batch(out, routes)

    def take(e, work, failed=None):
        """The table of E's finished route, checked and kept in OUT. FAILED: why the route does not count all the same."""
        taken.add(e["id"])
        try:
            if ranges:
                shutil.move(work / f"{e['id']}.capture", out / f"{e['id']}.capture")
                return ended(e, failed or "done")
            got = named(read((work / f"{e['id']}.steps").read_text()), names)
            if got["mode"] != a.mode:
                raise LogError(f"played as {got['mode']}, not {a.mode}")
            if a.parts:
                import numpy as np
                raw = work / f"{e['id']}.parts"
                np.savez_compressed(out / f"{e['id']}.npz", parts=read_parts(raw))
                raw.unlink()        # some hundred megabytes
        except (OSError, LogError) as why:
            bad.append(f"{e['id']}: {why}")
            return ended(e, failed or str(why))
        (out / f"{e['id']}.json").write_text(json.dumps({"entry": e["id"], "revision": rc.revision(), "dirty": rc.dirty(), **got}, indent=0) + "\n")
        ended(e, failed or "done")

    run_one, details = rc.run_one, {}

    def run_and_take(e, args, work, cards, guard):
        result = run_one(e, args, work, cards, guard)
        text = work / f"{e['id']}.log"
        off = gpu_run.check_run(text.read_text(errors="replace"), extra, e["id"]) if text.is_file() else None      # in a card job: drawn on the card?
        if off and result["pass"]:
            result = {**result, "pass": False, "detail": off}
        if result["pass"]:
            take(e, work)
        else:
            details[e["id"]] = result["detail"]
        return result

    made = []
    rc.command = lambda e, args, work, cards, **kw: [*command(e, args, work, cards, **kw), *extra, *wanted(e, work)]
    rc.run_one = run_and_take
    try:
        status = rc.run_local(doc, a, made, given)
    finally:        # whoever uses the release check next in this process gets its own again
        rc.command, rc.run_one = command, run_one
    for e in doc["milestones"]:
        if e["id"] not in taken:
            take(e, made[0], f"failed: {details.get(e['id'], 'the release check')}" if status else None)
    for line in bad:
        print("stage-steps: FAIL", line)
    print(f"stage-steps: {len(doc['milestones']) - len(bad)} of {len(doc['milestones'])} tables, mode {a.mode}")
    status = 1 if status or bad else 0
    write_batch(out, routes, status)
    return status


def tables(folders, routes=None):
    """The tables of all FOLDERS by route, and a line about each folder."""
    out, bad = {}, []
    paths, _, lines = batches(folders, ".json", routes)
    for route, path in paths.items():
        try:
            out[route] = json.loads(path.read_text())
            if out[route]["entry"] != route:
                raise ValueError(f"the table of {out[route]['entry']}")
        except (OSError, ValueError, KeyError, TypeError) as why:
            bad.append(f"{path}: {why}")
    if bad:
        raise LogError("; ".join(bad))
    if len({doc["revision"] for doc in out.values()}) > 1:
        raise LogError("tables of different revisions: " + ", ".join(f"{doc['entry']} {doc['revision']}" for doc in out.values()))
    return out, lines


def add_up(docs):
    """Per stage: the counts; per thing that steps: where, how often and how large."""
    stages, things, seen_as = {}, {}, defaultdict(Counter)
    for doc in docs.values():
        for number, s in doc["stages"].items():
            t = stages.setdefault(int(number), {"entries": 0, "areas": 0, "cut": Counter(), "results": Counter(), "alive": set(), **dict.fromkeys(
                ("passes", "pairs", "moved", "usable", "reused"), 0)})
            t["entries"] += 1
            t["areas"] |= s["areas"]
            t["cut"].update(s["cut"])
            for k in ("passes", "pairs", "moved", "usable", "reused"):
                t[k] += s[k]
        for h in doc["handlers"]:
            stages[h["stage"]]["alive"].add((h["id"], h["handler"]))
        for r in doc["rows"]:
            seen = r["primitives"] - r["outside"]
            stages[r["stage"]]["results"][r["result"]] += seen
            key = (r["stage"], r["site"], r["id"], r["handler"], r["caller"], r["why"], r["command"])
            if seen:
                seen_as[key][r["result"]] += seen
            if r["result"] not in STEPS or not seen:
                continue
            t = things.setdefault(key, {"results": Counter(), "area": 0, "passes": defaultdict(int), "own": -1.0, "entry": doc["entry"], "first": r["first"], "most": 0})
            t["results"][r["result"]] += seen
            t["area"] += r["area"]
            t["passes"][doc["entry"]] = max(t["passes"][doc["entry"]], r["passes"])
            t["own"] = max(t["own"], r["own"])
            if r["area"] > t["most"]:
                t["most"], t["entry"], t["first"] = r["area"], doc["entry"], r["first"]
    return stages, things, {k: v["fresh"] for k, v in seen_as.items() if set(v) == {"fresh"}}


def limits(docs):
    """The kinds of model that have no limit: over all routes, the parts and the largest of each share of their steps."""
    out = {}
    for doc in docs.values():
        for k in doc["kinds"]:
            if k["limit"] == "none":
                t = out.setdefault(f"{k['group']}/{k['kind']}", {"stages": set(), "parts": 0, **dict.fromkeys(STEP_SHARES, 0)})
                t["stages"].add(k["stage"])
                t["parts"] += k["parts"]
                for s in STEP_SHARES:
                    t[s] = max(t[s], k[s])
    return out


def table(a):
    docs, lines = tables(a.folders, a.routes)
    stages, things, only_new = add_up(docs)
    print(f"{len(docs)} routes, revision {next(iter(docs.values()))['revision']}", *lines, sep="\n")
    print("".join(f"NOT OF A COMMIT: {d['entry']} ran with uncommitted {', '.join(d['dirty'])}\n" for d in docs.values() if d["dirty"]))
    print("| Stage | Areas | Passes | Blended | Moved corners | With a place before | Handlers alive | Slots reused | Steps (primitives) |")
    print("|---:|---|---:|---:|---:|---:|---:|---:|---|")
    for n in range(STAGES):
        s = stages.get(n)
        if not s:
            print(f"| {n} | - | 0 | not covered | | | | | |")
            continue
        areas = ", ".join(str(i) for i in range(64) if s["areas"] >> i & 1)
        steps = ", ".join(f"{r} {s['results'][r]}" for r in STEPS if s["results"][r]) or "none"
        share = f"{100 * s['usable'] / s['moved']:.2f} %" if s["moved"] else "none moved"
        print(f"| {n} | {areas} | {s['passes']} | {100 * s['pairs'] / s['passes']:.1f} % | {s['moved']} | {share} | {len(s['alive'])} | {s['reused']} | {steps} |")
    print("\nnot covered:", ", ".join(str(n) for n in range(STAGES) if n not in stages) or "none")
    print("\n| Stage | Passes not blended (the whole picture steps) |\n|---:|---|")
    for n in sorted(stages):
        print(f"| {n} | {', '.join(f'{k} {v}' for k, v in stages[n]['cut'].most_common()) or 'none'} |")
    print("\n| Stage | Object | Kind | Handler | Queued by | Why | Results | Passes (at least) | Share of what steps | Own step | Seen at |")
    print("|---:|---|---|---|---|---|---|---:|---:|---:|---|")
    ranked = sorted(things.items(), key=lambda kv: -kv[1]["area"])
    whole = sum(t["area"] for t in things.values())     # of all of them, shown or not
    for (stage, site, kind, handler, caller, why, command), t in ranked[:a.objects]:
        passes = sum(t["passes"].values())      # each route's longest result: two results may share passes or not, the log does not say
        own = f"{t['own']:.0f}" if t["own"] >= 0 else "?"
        print(f"| {stage} | {site} ({command}) | {kind} | {handler or '-'} | {caller or '-'} | {why} | {', '.join(f'{k} {v}' for k, v in t['results'].items())} | "
              f"{passes} | {100 * t['area'] / whole:.1f} % | {own} | {t['entry']} {t['first']} |")
    print(f"\n{len(ranked)} things step, {min(len(ranked), a.objects)} shown")
    print("\n| Stage | Never seen in two passes | Kind | Handler | Queued by | Why | Primitives |\n|---:|---|---|---|---|---|---:|")
    for (stage, site, kind, handler, caller, why, command), n in sorted(only_new.items(), key=lambda kv: -kv[1]):
        print(f"| {stage} | {site} ({command}) | {kind} | {handler or '-'} | {caller or '-'} | {why} | {n} |")
    print("\n| Kind without a limit | Stages | Parts | Own step 50 / 95 / 99 % / most | Part's step 50 / 95 / 99 % / most |\n|---|---|---:|---|---|")
    for kind, t in sorted(limits(docs).items(), key=lambda kv: -kv[1]["parts"]):
        print(f"| {kind} | {', '.join(map(str, sorted(t['stages'])))} | {t['parts']} | {' / '.join(str(t[s]) for s in STEP_SHARES[:4])} | "
              f"{' / '.join(str(t[s]) for s in STEP_SHARES[4:])} |")
    return 0


def same(a):
    (left, one_line), (right, other) = (tables([f], a.routes) for f in a.folders)
    print(*one_line, *other, sep="\n")
    bad = [f"only one side has {n}" for n in sorted(set(left) ^ set(right))]
    for name in sorted(set(left) & set(right)):
        one, two = left[name], right[name]
        if one["stages"] != two["stages"]:
            bad += [f"{name}: stage {n}: {one['stages'].get(n)} | {two['stages'].get(n)}" for n in sorted(set(one["stages"]) | set(two["stages"]))
                    if one["stages"].get(n) != two["stages"].get(n)]
        rows = [Counter(json.dumps(r, sort_keys=True) for r in d["rows"] + d["kinds"] + d["handlers"]) for d in (one, two)]
        bad += [f"{name}: {len(list((rows[i] - rows[1 - i]).elements()))} rows only in {a.folders[i]}, first {next(iter(rows[i] - rows[1 - i]))}"
                for i in (0, 1) if rows[i] - rows[1 - i]]
        print(f"{name}: {sum(s['pairs'] for s in one['stages'].values())} blended passes, {len(one['rows'])} rows, modes {one['mode']} and {two['mode']}")
    print("\n".join(bad) if bad else "stage-steps: the same numbers")
    return 1 if bad else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    p = sub.add_parser("play")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--entries", nargs="+")
    p.add_argument("--mode", choices=("answers", "pictures"), default="answers")
    p.add_argument("--parts", action="store_true")
    p.add_argument("--cards", type=Path)
    p.add_argument("--capture", type=Path)
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--timeout", type=float, default=7200)
    p.add_argument("--program", type=Path, default=ROOT / "build/pc/pc_game")
    p.add_argument("--cue")
    p.add_argument("--chd")
    p.set_defaults(run=play)
    p = sub.add_parser("table")
    p.add_argument("folders", nargs="+", type=Path)
    p.add_argument("--objects", type=int, default=60)
    p.set_defaults(run=table)
    p = sub.add_parser("choose")
    p.add_argument("folders", nargs="+", type=Path)
    p.add_argument("--table", type=Path)
    p.add_argument("--json", type=Path)
    p.add_argument("--jobs", type=int, default=4)
    p.set_defaults(run=choose)
    p = sub.add_parser("same")
    p.add_argument("folders", nargs=2, type=Path)
    p.set_defaults(run=same)
    for name in ("table", "choose", "same"):
        sub.choices[name].add_argument("--routes", nargs="+")
    a = ap.parse_args(argv)
    try:
        return a.run(a)
    except LogError as why:
        print(f"stage-steps: FAIL {why}")
        return 1
    except (OSError, ValueError, subprocess.SubprocessError) as why:
        print(f"stage-steps: {why}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
