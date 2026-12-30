#!/usr/bin/env python3
"""FSR 2.3 and 3.1 while the game is played, on the card (docs/design-2.0/upscalers-plan.md, "Live"; m7-fsrlive20a). Run by
tools/pc/upscale_play.sh inside a disposable --gpu job; every run of the game is judged by tools/pc/gpu_run.py too.

    upscale_play.py --link OUT                      the built game linked once more with tests/pc_upscale_play.c
    upscale_play.py [--versions 23 31] PART ...     the parts below, one after the other

THE MEASURE is another program state than the one judged: the same input played with the Upscaler row Off, at the resolution the version
draws at and in the same window. FSR is never held against its own words.
  twin       RAM of every pass, the RAM hash chain and the sound of a run with a version equal the Off run's. No exception.
  plain      a picture that did not come out of the library is the Off run's of that vertical blank, to the last bit. One exception, counted:
             the picture drawn (shifted by less than a drawn pixel) just before the library's pictures end; it must lie as near as `near` asks.
  near       a picture out of the library lies by the Off run's of that vertical blank: the mean colour of 32 x 24 parts of the window differs
             by at most NEAR on average and by at most NEAR_PART in one part; it is not flat where the Off run's is not (blank); and where the
             Off run's picture is another than it was 1, 2 or 4 pictures ago, it lies nearer to the present one than to those (stale).
  still      where a part of the window and the parts around it stand still in the Off run for STILL vertical blanks or more (the whole
             picture hardly ever does: somebody breathes), the library's settles: after ROUNDS rounds of the sample point the part does not
             move by more than STILL_PART from one picture to the next. A cut begins a new history and so a new stretch. A run named in
             tools/pc/upscale_remainder.txt (route, version, Resolution) may move at the places written there, as often and by as much as was
             measured: another place, one more stretch at a place or a larger step is refused.
  unseen     a cut while the whole picture stands still in the Off run may not be seen: until that picture changes, no part of the library's
             moves by more than STILL_PART from what it was before the cut. Every such cut is printed.
  text       pixels that stand still in the Off run while the picture around them moves, have detail, and have only such pixels next to
             them, are the layer of text and gauges: in the library's pictures they are the Off run's, by at most TEXT of 255.
  typed      where the world stands and nobody can tell it from the text: whole pixels of the original size that become bright in one step in
             the Off run, after and before HELD pictures without a change, are letters being typed: they are the Off run's at once, by at
             most TEXT. TEXT_RULE says which groups are asked which of the two; the others print that they were not asked.
  paused     a run that only loses the focus and gets it back shows, on every vertical blank of the game, the pictures of the run that kept it.
  changed    a run whose rows, window or focus changed on the way shows, from the first cut after the last change on, the pictures of the
             run that had the last choice from the start, to the last bit: nothing of the old choice, size or picture is left. This is also
             the proof for a cut: what stood before it was another picture in the two runs.
A part that finds too few pictures to ask about FAILS. Every rule has a planted fault: in the program (PLAY_FAULT, a second program whose text
is shifted) or in the record; the reason it must be refused with is written beside it.

Parts: `scales` (the way from power-on into the first ruin, Resolution 1x to 4x), `changes` (rows, window, focus, failures, random plans),
`hashes` (the original renderer against the upscaler off and each version: 300 and 3000 passes, random buttons), `faults`, the names of GROUPS of tools/pc/velocity_play.py (its situations), `sheet` (the pictures for the user: GAME PICTURES, they stay in
the job's private folder). Last line `upscale-play: PASS|FAIL ...`; exit status 0, 1 a check failed, 2 set-up."""
import argparse
import os
import random
import re
import sys
from pathlib import Path

import numpy as np

import velocity_play as v
from velocity_play import game_run, reject, require, sp

PC = v.PC
REMAINDER = Path(__file__).with_name("upscale_remainder.txt")
PROGRAM, SHIFTED, OUT = PC / "play_game", PC / "play_shifted", PC / "play"
WRAPS = [*v.WRAPS, "pc_frame_rate_plan", "pc_upscale_begun", "upscale_open", "upscale_run", "pc_video_wait_focus", "pc_frame_rate_shown", "pc_frontend_start"]
VERSIONS = {"23": "fsr2.3", "31": "fsr3.1"}
TENTHS = {"native": 10, "quality": 15, "balanced": 17, "performance": 20, "ultra": 30}
RESOLUTION = {1: "original", 2: "2x", 3: "3x", 4: "4x"}
WINDOW = {1: (640, 480), 2: (960, 720), 3: (1280, 960), 4: (1280, 960)}
# The limits, set before the first run on a card.
NEAR, NEAR_PART, MOVED, STILL, STILL_PART, TEXT, SETTLE = 3.0, 40, 4.0, 12, 2, 1, 14
ROUNDS, RING, HELD, BRIGHT = 2, 2, 12, 140
TYPED_BOX = 34, 66, 242, 118       # the scene's text box in the original's picture, inside its frame (x0, y0, x1, y1), read off an Off picture
TYPED_AT_ONCE = 4 * 16 * 16        # PS1 pixels a picture of typing brings, at most: four of the game's letters, 16 x 16 each
ROW = np.dtype([("vblank", "<u4"), ("made", "<u4"), ("w", "<u4"), ("h", "<u4"), ("wanted", "<i4"), ("serial", "<u4"), ("begun", "<u4"), ("reset", "<u4"),
                ("hash", "<u8"), ("at", "<i8"), ("grid", "u1", (24, 32, 3))])
FIRST_3D = (205, 220)       # passes of the group "played" in which the opening's first 3D picture comes up
STOPPED = re.compile(r"^pc_game: FSR (2\.3|3\.1) stopped: (.+); the picture goes on without it$", re.M)
FAILURES, LAST = [], {}


def drawn(quality, scale):
    """The drawn scale by the table of docs/design-2.0/upscalers-plan.md, worked out here a second time."""
    return max(2, -(-scale * 10 // TENTHS[quality]))


def mean(a, b):
    return np.abs(a.astype(np.int16) - b).mean(axis=(1, 2, 3))


# ---- the rules, on two records of the same vertical blanks: `off` and `on`

def paired(off, on):
    require(len(off) and len(on), "no pictures")
    require(np.array_equal(off["vblank"], on["vblank"]), "other vertical blanks have a picture")
    require(np.all(np.diff(off["vblank"].astype(np.int64)) > 0), "the pictures are out of order")
    require(np.array_equal(off["w"], on["w"]) and np.array_equal(off["h"], on["h"]), "the windows are not of one size")
    require(not off["serial"].any(), "the Off run has a picture out of the library")


def plain(off, on, pixels=lambda i: ""):
    """(pictures shown as drawn, those of them that were the last one drawn shifted). `pixels` says more about a refused one."""
    mine = on["serial"] == 0
    wrong = np.flatnonzero(mine & (off["hash"] != on["hash"]))
    last = 0
    for i in wrong:
        # the same picture may stay for some vertical blanks: go back to what stood before it
        k = i
        while k > 0 and on["serial"][k] == 0 and on["hash"][k] == on["hash"][i]:
            k -= 1
        near = float(mean(off["grid"][i:i + 1], on["grid"][i:i + 1])[0])
        if on["serial"][k] == 0 or near > NEAR:
            seen = [f"{on['vblank'][j]}:{on['made'][j]}:{on['serial'][j] or ('=' if off['hash'][j] == on['hash'][j] else 'x')}{'r' if on['reset'][j] else ''}" for j in range(max(0, i - 12), min(len(on), i + 6))]
            raise ValueError(f"plain: the picture of vblank {on['vblank'][i]} (pass {on['made'][i]}) is not the Off run's (off by {near:.2f}); "
                             f"{len(wrong)} such{pixels(i)}; around it (vblank:pass:library's number, = the Off run's, x not): {' '.join(seen)}")
        last += on["serial"][k] != 0
    return int(mine.sum()), last


def near(off, on, least=30):
    """(library pictures, mean and worst distance, how many were asked whether they are stale)."""
    ours = np.flatnonzero(on["serial"] != 0)
    require(len(ours) >= least, f"near: only {len(ours)} pictures out of the library")
    far = mean(off["grid"], on["grid"])
    part = np.abs(off["grid"].astype(np.int16) - on["grid"]).mean(axis=3).max(axis=(1, 2))
    spread = [g.reshape(len(g), -1, 3).std(axis=1).max(axis=1) for g in (off["grid"], on["grid"])]
    fresh = np.concatenate([[True], off["hash"][1:] != off["hash"][:-1]])
    first = np.maximum.accumulate(np.where(fresh, np.arange(len(off)), 0))      # where the picture of this vblank came first
    order = np.flatnonzero(fresh)
    place = np.searchsorted(order, first)
    asked = 0
    for i in ours:
        where = f"at vblank {on['vblank'][i]} (pass {on['made'][i]})"
        require(not (spread[0][i] >= 3 and spread[1][i] < 1), f"blank {where}")
        for back in (1, 2, 4):
            if place[i] < back:
                continue
            old = off["grid"][order[place[i] - back]]
            if np.abs(off["grid"][i].astype(np.int16) - old).mean() < MOVED:
                continue
            asked += 1
            was = float(np.abs(on["grid"][i].astype(np.int16) - old).mean())
            require(far[i] < was, f"stale {where}: {far[i]:.2f} from its own picture, {was:.2f} from the one {back} before")
    for i in ours:                                              # after all of that: an old picture is often too far off as well
        where = f"at vblank {on['vblank'][i]} (pass {on['made'][i]})"
        require(far[i] <= NEAR and part[i] <= NEAR_PART, f"near: {where} {far[i]:.2f} off on average, {part[i]:.0f} in one part")
    require(asked >= least, f"near: only {asked} pictures with something moving")
    return len(ours), float(far[ours].mean()), float(far[ours].max()), float(part[ours].max()), asked


def cycle(rows, drawn_scale):
    """The vertical blanks of one round of the sample point: 8 x (shown width / drawn width)^2 pictures of two vertical blanks each
    (docs/design-2.0/upscalers-plan.md, "Jitter"). A standing picture has all its samples after one round, not before; the library mixes
    each new sample into its history, so the first round is still seen to move while the second is taken. Measured at 2x (MJS
    261228-043509-a1b1a6, parts with RING standing parts around them): by up to 8 of 255 in the first 60 vertical blanks, 2 at most after them."""
    shown = min(int(rows["w"].max()), int(rows["h"].max()) * 4 // 3)
    return 2 * int(8 * max(1.0, shown / (320 * drawn_scale)) ** 2)


def unseen(off, on):
    """[(vblank, pass, the Off picture's mean brightness, vblanks it stood before, and after, the most a part of the library's moved)]: the cuts
    in a picture that stands."""
    ours, same = on["serial"] != 0, np.concatenate([[False], off["hash"][1:] == off["hash"][:-1]])
    out = []
    for i in np.flatnonzero(ours[1:] & ours[:-1] & (on["reset"][1:] != 0) & (on["serial"][1:] != on["serial"][:-1]) & same[1:]) + 1:
        first, end = int(i), int(i) + 1
        while same[first - 1] and ours[first - 2]:
            first -= 1
        while end < len(on) and same[end] and ours[end]:
            end += 1
        moved = int(np.abs(on["grid"][i:end].astype(np.int16) - on["grid"][i - 1]).max())
        out.append((int(on["vblank"][i]), int(on["made"][i]), round(float(off["grid"][i].mean()), 1), int(i) - first + 1, end - int(i), moved))
    seen = [c for c in out if c[5] > STILL_PART]
    require(not seen, f"unseen: {len(seen)} of {len(out)} cuts in a picture that stands are seen, (vblank, pass, brightness, stood before, after, moved): {seen[:12]}")
    return out


def stretches(off, on, settle):
    """[(x, y, first, end, settled, at, moved)]: every stretch of a part that is asked, as indices of the record: it stands from `first` to before
    `end`, its library picture has to be calm from `settled` on, and moved most at `at`. A stretch ends where the library's pictures do, and at a cut."""
    ours = on["serial"] != 0
    cut = ours & (on["reset"] != 0)
    cut[1:] &= on["serial"][1:] != on["serial"][:-1]           # the first vertical blank of the picture with the cut
    same = np.zeros((len(off), 24, 32), bool)                   # [i]: the part and those around it are what they were at i - 1
    parts = (off["grid"][1:] == off["grid"][:-1]).all(axis=3) & (ours[1:] & ours[:-1] & ~cut[1:])[:, None, None]
    near_by = np.pad(parts, ((0, 0), (RING, RING), (RING, RING)), constant_values=True)
    around = range(2 * RING + 1)
    same[1:] = np.all([near_by[:, dy:24 + dy, dx:32 + dx] for dy in around for dx in around], axis=0)
    step = np.zeros((len(on), 24, 32), np.int16)
    step[1:] = np.abs(np.diff(on["grid"].astype(np.int16), axis=0)).max(axis=3)
    out = []
    for y in range(24):
        for x in range(32):
            edges = np.flatnonzero(np.diff(np.concatenate([[0], same[:, y, x].astype(np.int8), [0]])))
            for a, b in zip(edges[::2], edges[1::2]):
                if b - a >= settle + STILL:
                    at = int(a) + settle + int(step[a + settle:b, y, x].argmax())
                    out.append((x, y, int(a), int(b), int(a) + settle, at, int(step[at, y, x])))
    return out


def moving(asked):
    """{(x, y): (how many stretches of the part move by more than STILL_PART, the most)}."""
    out = {}
    for x, y, *_, moved in asked:
        if moved > STILL_PART:
            n, most = out.get((x, y), (0, 0))
            out[x, y] = n + 1, max(most, moved)
    return out


def remainder_line(place, places):
    """A line of tools/pc/upscale_remainder.txt; a run prints its own in the same words."""
    route, version, scale = place
    return (f"{route} {version} {scale}x: {sum(n for n, _ in places.values())} parts by {max(m for _, m in places.values())}: "
            + " ".join(f"{x},{y}:{n}:{most}" for (x, y), (n, most) in sorted(places.items())))


def remainders(path=REMAINDER):
    """{(route, version, scale): {(x, y): (stretches, the most)}} of the named remainder. Any line that is not exactly what remainder_line writes is an error."""
    out = {}
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if not line or line.startswith("#"):
            continue
        m = re.fullmatch(r"([a-z0-9]+) (fsr2\.3|fsr3\.1) ([1-4])x: \d+ parts by \d+: ((?:\d+,\d+:\d+:\d+ ?)+)", line)
        require(m, f"{path.name}:{number}: not a line of the remainder")
        place = m[1], m[2], int(m[3])
        words = [tuple(map(int, re.split("[,:]", w))) for w in m[4].split()]
        places = {(x, y): (n, most) for x, y, n, most in words}
        require(m[1] in v.GROUPS or m[1] == "changes", f"{path.name}:{number}: no route {m[1]}")
        require(all(x < 32 and y < 24 and n and most > STILL_PART for x, y, n, most in words), f"{path.name}:{number}: a part outside the window, or one that does not move")
        require(line == remainder_line(place, places), f"{path.name}:{number}: the parts are not as many, or not by as much, as the line says, or not in order")
        require(place not in out, f"{path.name}:{number}: named twice")
        out[place] = places
    return out


def still(off, on, settle, named=None):
    """(stretches of a part, their vertical blanks, the most one moved after its first `settle`), refused over STILL_PART, or, with the `named`
    places of this very run, over what is written there."""
    asked = stretches(off, on, settle)
    wrong = [s for s in asked if s[6] > STILL_PART]
    over = []
    for (x, y), (n, most) in moving(asked).items() if named else ():
        may, by = named.get((x, y), (0, STILL_PART))
        if n > may or most > by:
            over.append(f"the part {x},{y} moves in {n} stretches by {most} at most, {may} by {by} are named")
    if wrong and (over or not named):
        cuts = sorted({int(v) for v in on["vblank"][(on["serial"] != 0) & (on["reset"] != 0)]})
        wrong.sort(key=lambda one: -one[6])                 # the worst first: only the first twelve are printed
        x, y, a, b, half, at, moved = wrong[0]
        where = list(dict.fromkeys((int(off["vblank"][s[2]]), int(on["vblank"][s[5]]), s[6]) for s in wrong))
        more = f"more than the named remainder: {len(over)} parts: {'; '.join(over[:12])}; " if named else ""
        raise ValueError(f"still: {more}the part {x},{y} of vblanks {off['vblank'][a]} to {off['vblank'][b - 1]} moves by {moved} after {half - a} of them, "
                         f"at vblank {on['vblank'][at]}; {len(wrong)} such parts, (from vblank, at vblank, by): {where[:12]}; the library's cuts at {cuts[:40]}")
    return len(asked), sum(s[3] - s[2] for s in asked), max((s[6] for s in asked), default=0)


def grown(mask, by):
    out = mask.copy()
    for _ in range(by):
        out[1:] |= mask[:-1]
        out[:-1] |= mask[1:]
        out[:, 1:] |= mask[:, :-1]
        out[:, :-1] |= mask[:, 1:]
        mask = out.copy()
    return out


def text(off, on, least=300):
    """(pixels of the layer, pictures, the most one of them is off): `off` and `on` are lists of whole pictures, those of `on` out of the library."""
    require(len(off) == len(on) >= 12, f"text: only {len(on)} whole pictures")
    stack = np.stack(off).astype(np.int16)
    moving = (np.abs(stack - stack[0]).max(axis=(0, 3)) > 0)
    require(moving.mean() >= 0.3, f"text: only {moving.mean():.0%} of the picture moves")
    one = stack[0].max(axis=2)
    detail = np.zeros_like(moving)
    detail[2:-2, 2:-2] = np.max([np.abs(one[2:-2, 2:-2] - one[2 + dy:one.shape[0] - 2 + dy, 2 + dx:one.shape[1] - 2 + dx]) for dy in (-2, 0, 2) for dx in (-2, 0, 2)], axis=0) >= 24
    layer = ~grown(moving, 3) & detail
    require(int(layer.sum()) >= least, f"text: only {int(layer.sum())} pixels of the text layer")
    most = 0
    for k, (a, b) in enumerate(zip(off, on)):
        d = np.abs(a.astype(np.int16) - b).max(axis=2)[layer]
        most = max(most, int(d.max()))
        require(d.max() <= TEXT, f"text: {int((d > TEXT).sum())} of {int(layer.sum())} pixels of the layer are off in picture {k}, by up to {int(d.max())}")
    return int(layer.sum()), len(on), most


def typed(off, on, least=300):
    """(pixels of letters that were typed, pictures, the most one of them is off in the HELD pictures from its first on)."""
    require(len(off) == len(on) >= 4 * HELD, f"typed: only {len(on)} whole pictures")
    a, b = np.stack(off), np.stack(on)
    n, h, w, _ = a.shape
    r = h // 240
    require(h == 240 * r and w == 320 * r, f"typed: a picture of {w}x{h} is no whole multiple of the original")
    new = (a[1:] != a[:-1]).any(axis=3)                         # [k]: picture k + 1 is another there
    pixels = most = others = 0
    x0, y0, x1, y1 = (r * q for q in TYPED_BOX)
    box = np.zeros((h, w), bool)
    box[y0:y1, x0:x1] = True
    for k in range(HELD, n - HELD):
        now = a[k]
        cells = now.reshape(240, r, 320, r, 3)
        whole = (cells == cells[:, :1, :, :1]).all(axis=(1, 3, 4)).repeat(r, 0).repeat(r, 1)
        mine = new[k - 1] & ~new[k - HELD:k - 1].any(axis=0) & ~new[k:k + HELD - 1].any(axis=0) & whole & (now.min(axis=2) >= BRIGHT)
        # a letter replaces whole pixels of the original; one drawn pixel of the r x r that becomes like its neighbours is an edge in the world
        mine = mine.reshape(240, r, 320, r).all(axis=(1, 3)).repeat(r, 0).repeat(r, 1)
        mine &= box                                     # a hand that moves in the world outside is no letter
        if not mine.any():
            continue
        if int(mine.sum()) > TYPED_AT_ONCE * r * r:       # more than letters came: the sky took a step, or another picture
            others += 1
            continue
        pixels += int(mine.sum())
        d = int(np.abs(a[k:k + HELD][:, mine].astype(np.int16) - b[k:k + HELD][:, mine]).max())
        most = max(most, d)
        require(d <= TEXT, f"typed: letters of {int(mine.sum())} pixels that come in picture {k} are off by up to {d}")
    require(pixels >= least, f"typed: only {pixels} pixels of letters came, {others} pictures with more than letters left out")
    return pixels, n, most


# How a group is asked for its text: `text` in a turn of the camera, `typed` where letters come over a world that stands. In the other groups
# the camera cannot turn at their end (a scene, a screen, the game over) and nothing is typed there.
TEXT_RULE = {**{g: text for g in ("played", "played2", "special", "weapons", "boss", "mines", "shop")}, "scene": typed}


def paired_same(ref, run):
    """How many pictures of a run that only waited are the other run's: all."""
    require(np.array_equal(ref["vblank"], run["vblank"]), "paused: other vertical blanks have a picture")
    wrong = np.flatnonzero((ref["hash"] != run["hash"]) | (ref["serial"] != run["serial"]))
    require(not len(wrong), f"paused: {len(wrong)} of {len(ref)} pictures are not those of the run that kept the focus, the first at vblank {run['vblank'][wrong[0]] if len(wrong) else 0}")
    return len(ref)


def changed(ref, run, last):
    """The first cut after pass `last` + SETTLE, and how many pictures from there on are the other run's to the last bit."""
    cuts = np.flatnonzero((run["reset"] != 0) & (run["serial"] != 0) & (run["begun"] >= last + SETTLE) & (ref["reset"] != 0) & (ref["begun"] == run["begun"]))
    require(len(cuts), f"changed: no cut after pass {last + SETTLE}")
    a = cuts[0]
    ours = int((run["serial"][a:] != 0).sum())
    require(ours >= 100, f"changed: only {ours} pictures out of the library after the cut")
    wrong = np.flatnonzero(ref["hash"][a:] != run["hash"][a:]) + a
    require(not len(wrong), f"changed: {len(wrong)} of {len(ref) - a} pictures from the cut of pass {run['begun'][a]} on are not the other run's, "
                            f"the first at vblank {run['vblank'][wrong[0]] if len(wrong) else 0}")
    return int(run["begun"][a]), len(ref) - a, ours


# ---- the runs

class Play:
    """One run of the game in a window, with its record."""

    def __init__(self, label, name, route, *, upscaler, resolution, quality="quality", plan=(), keep=(), fault="", program=PROGRAM, size=(640, 480), more=()):
        moments, presses, opts, end, weapons = route
        folder = OUT / label / name
        folder.mkdir(parents=True, exist_ok=True)
        self.cycle = None if upscaler in ("off", "fsr1") else (quality, resolution)
        self.name, self.resolution, self.off = f"{label} {name}", resolution, upscaler == "off"
        self.kept = bool(keep)
        # what the named remainder calls this run; one with a change on the way, a fault, another quality or window has no name and so no remainder
        plain_run = self.cycle and not plan and not fault and program == PROGRAM and quality == "quality" and size == (640, 480)
        self.place = (label, upscaler, resolution) if plain_run else None
        self.log, self.pictures = folder / "pictures.log", folder / "pictures.rgb"
        for old in (self.log, self.pictures):
            old.unlink(missing_ok=True)
        plan = [(1, f"size:{size[0]}x{size[1]}"), *plan]
        env = {"PLAY_PLAN": " ".join(f"{p} {w}" for p, w in sorted(plan, key=lambda x: x[0])), "PLAY_LOG": str(self.log), "PLAY_PICTURES": str(self.pictures),
               "PLAY_KEEP": ",".join(f"{a}-{b}" for a, b in keep), "PLAY_FAULT": fault, "P6_WEAPONS": weapons or ""}
        for key, value in env.items():
            os.environ.pop(key, None)
            if value:
                os.environ[key] = value
        options = {"renderer": "high", "resolution": RESOLUTION[resolution], "upscaler": upscaler, "steady_models": "on", "smooth_edges": "off", "frame_rate": "30"}
        more = [*more, *(["--option", "game.pause_background=on"] if any(w == "focus" for _, w in plan) else [])]
        if upscaler.startswith("fsr") and upscaler != "fsr1":
            options["upscaler_quality"] = quality
        args = [x for k, value in options.items() for x in ("--option", f"graphics.{k}={value}")]
        run = self.run = sp.Run(v.A, program, OUT, label, name, [*args, *more], moments, presses, opts, end, window=True)
        print(run.line(), flush=True)
        self.stops = STOPPED.findall(run.text)
        require(run.ok, f"{self.name}: the run did not end at its frame bound: {run.msg}: {run.text[-900:]}")
        require("Vulkan stopped" not in run.text and "cannot start" not in run.text, f"{self.name}: not on the Vulkan renderer")
        data = self.log.read_bytes()
        require(len(data) and len(data) % ROW.itemsize == 0, f"{self.name}: the record is not whole")
        self.rows = np.frombuffer(data, ROW)
        self.done = re.findall(r"^play: pass=\d+ (.+)$", run.text, re.M)
        require([w for w in self.done if not w.startswith("the focus")] == env["PLAY_PLAN"].split()[1::2], f"{self.name}: the plan was not done: {self.done}")
        require(sum(w.startswith("the focus") for w in self.done) == self.done.count("focus"), f"{self.name}: the focus was not gone and back: {self.done}")

    def whole(self, first, last, library=None):
        """[(vblank, picture)] of the kept passes; `library`: the vblanks wanted."""
        out = []
        if not self.kept:       # nothing was asked to be kept, so there is no file; one that was asked for and is missing is an error
            return out
        with self.pictures.open("rb") as f:
            for r in self.rows[(self.rows["made"] >= first) & (self.rows["made"] <= last) & (self.rows["at"] >= 0)]:
                if library is not None and int(r["vblank"]) not in library:
                    continue
                f.seek(int(r["at"]))
                out.append((int(r["vblank"]), np.frombuffer(f.read(int(r["w"]) * int(r["h"]) * 3), np.uint8).reshape(int(r["h"]), int(r["w"]), 3)))
        return out


def settling(on):
    return ROUNDS * cycle(on.rows, drawn(*on.cycle))


def stands_still(off, on):
    asked = stretches(off.rows, on.rows, settling(on))
    named, places = remainders().get(on.place), moving(asked)
    if places:
        print(f"moving  {on.name}: " + (remainder_line(on.place, places) if on.place else f"{len(places)} parts, a run without a name"))
    got = still(off.rows, on.rows, settling(on), named)
    if named:
        print(f"still   {on.name}: within its named remainder, {remainder_line(on.place, named).split(': ')[1]}")
        planted_remainder(off, on, asked, named)
    return got


def planted_remainder(off, on, asked, named):
    """Both sides of a named remainder on this run's own record: a part that is not named moves by 3; a named one by one more than is written."""
    def spoil(stretch, by):
        rows, (x, y, *_, at, _) = on.rows.copy(), stretch
        was = int(rows["grid"][at - 1, y, x, 0])
        rows["grid"][at, y, x, 0] = was + by if was < 128 else was - by
        return rows
    calm = next(s for s in asked if (s[0], s[1]) not in named)
    reject(lambda: still(off.rows, spoil(calm, STILL_PART + 1), settling(on), named), f"named remainder: 1 parts: the part {calm[0]},{calm[1]} moves in 1 stretches")
    worst = max((s for s in asked if (s[0], s[1]) in named), key=lambda s: s[6])
    by = named[worst[0], worst[1]][1]
    reject(lambda: still(off.rows, spoil(worst, by + 1), settling(on), named), f"named remainder: 1 parts: the part {worst[0]},{worst[1]} moves in")
    print(f"planted: {on.name}: one more part ({calm[0]},{calm[1]}) and a larger step ({worst[0]},{worst[1]}: {by + 1} for {by}) refused")


def twin(off, on):
    """The definition: the same input gives the same RAM on every pass, the same RAM chain and the same sound, whatever the upscaler does."""
    errors, lines = sp.judge_definition(getattr(off, "run", off), on.run)
    print(*lines, sep="\n")
    require(not errors, errors)


def pixels_of(off, on, i):
    """What the refused picture differs in, when both runs kept it."""
    at = int(on.rows["vblank"][i])
    a, b = (dict(r.whole(int(on.rows["made"][i]), int(on.rows["made"][i]))).get(at) for r in (off, on))
    if a is None or b is None:
        return ""
    d = np.abs(a.astype(np.int16) - b).max(axis=2)
    y, x = np.nonzero(d)
    return f", {len(y)} pixels, by up to {int(d.max())}, in x {x.min()}-{x.max()} y {y.min()}-{y.max()}, the first {[(int(p), int(q), a[q, p].tolist(), b[q, p].tolist()) for p, q in list(zip(x, y))[:4]]}"


def judge(off, on, keep=(), least=30, rule=text):
    """Every rule that needs only the Off run. Each is asked, whatever the others said."""
    paired(off.rows, on.rows)
    twin(off, on)
    require(not on.stops, f"{on.name}: the library stopped: {on.stops}")
    wrong, said = [], []

    def ask(rule, words):
        try:
            got = rule()
            said.append(words(got))
            return got
        except ValueError as error:
            wrong.append(str(error))
            return None
    ask(lambda: plain(off.rows, on.rows, lambda i: pixels_of(off, on, i)), lambda r: f"{r[0]} shown as drawn, equal to Off's but {r[1]} (the last one drawn shifted)")
    ask(lambda: near(off.rows, on.rows, least), lambda r: f"{r[0]} out of the library with {int(((on.rows['reset'] != 0) & (on.rows['serial'] != 0)).sum())} on a cut, off by {r[1]:.2f} on average, "
        f"{r[2]:.2f} at most, {r[3]:.0f} in one part; {r[4]} questions for an old picture")
    ask(lambda: unseen(off.rows, on.rows), lambda r: f"{len(r)} cuts in a picture that stands, none seen {r}")
    stands = ask(lambda: stands_still(off, on), lambda r: f"{r[0]} standing stretches of a part ({r[1]} vblanks, moved by {r[2]} at most)")
    print(f"play    {on.name}: {len(on.rows)} pictures; " + "; ".join(said))
    for a, b in keep:
        mine = {int(x) for x in on.rows["vblank"][(on.rows["made"] >= a) & (on.rows["made"] <= b) & (on.rows["serial"] != 0)]}
        got = ask(lambda a=a, b=b, mine=mine: rule([p for _, p in off.whole(a, b, mine)], [p for _, p in on.whole(a, b, mine)]), lambda r: "")
        if got:
            print(f"{rule.__name__:<7} {on.name}: passes {a} to {b}: {got[0]} pixels of the text layer in {got[1]} pictures, off by {got[2]} at most")
    require(not wrong, " | ".join(wrong))
    return stands


def guard(what, action):
    try:
        return action()
    except (ValueError, AssertionError) as error:
        FAILURES.append(f"{what}: {error}")
        print(f"FAIL    {what}: {error}", flush=True)
        return None


# ---- the parts

def route_of(label, end=None):
    """(moments, presses, card options, last pass, weapon plan) and the situations of a group of velocity_play.py."""
    moments, presses, opts = v.setup(label, PC / "generator")
    windows = v.windows_of(label, moments)
    presses = presses + [e for w in windows.values() for e in w["press"]]
    if label not in LAST:       # where the group's own moments are over, by a run that draws nothing
        LAST[label] = sp.probe(v.A, PC / "pc_game", OUT, label, moments, presses, opts)[0]
    last = max([LAST[label], *(w["last"] for w in windows.values())]) + 60
    weapons = None
    if v.GROUPS[label][3].get("weapons"):
        weapons, pressed, at = v.weapon_plan(sorted(v.HANDLERS))
        presses, last = presses + pressed, v.W_START + len(at) * v.W_STRETCH
        windows = {f"weapon-{slot}": {"first": p + v.W_CHANGE + 80, "last": p + v.W_STRETCH - 1} for slot, p in at.items()}
    # the camera's turn (R1), then a seeded walk
    presses = presses + [{"spec": f"pass:{last + 1}", "button": "R1", "hold": 42}] + sp.random_presses(random.Random(421), last + 44, 100)
    return (moments, presses, opts, end or last + 150, weapons), windows, last


def situations(label, on, windows, last):
    for name, w in {**windows, "turn-and-random": {"first": last, "last": last + 144}}.items():
        r = on.rows[(on.rows["made"] >= w["first"]) & (on.rows["made"] <= w["last"])]
        print(f"situation {label}/{name} {on.name}: {len(r)} pictures, {np.mean(r['serial'] != 0) if len(r) else 0:.0%} out of the library")


def part_group(label, versions, resolution=2, quality="quality", size=(640, 480)):
    route, windows, last = route_of(label)
    more = v.GROUPS[label][3].get("args", ())
    rule = TEXT_RULE.get(label)
    keep = [] if rule is None else [(last - 60, last + 40)] if rule is typed else [(last + 5, last + 40)]
    if rule is None:
        print(f"text    {label}: not asked here (TEXT_RULE)")
    look = [FIRST_3D, *keep] if label == "played" else keep
    off = Play(label, f"off-{resolution}", route, upscaler="off", resolution=drawn(quality, resolution), keep=look, size=size, more=more)
    got = {}
    for ver in versions:
        on = guard(f"{label} {ver}", lambda ver=ver: Play(label, f"{ver}-{resolution}", route, upscaler=VERSIONS[ver], resolution=resolution, quality=quality, keep=look,
                                                          size=size, more=more))
        if on is None:
            continue
        situations(label, on, windows, last)
        guard(on.name, lambda on=on: judge(off, on, keep, rule=rule))
        got[ver] = on
    if len(got) == 2:
        a, b = got.values()
        guard(f"{label}: two versions", lambda: require(((a.rows["serial"] != 0) & (a.rows["hash"] != b.rows["hash"])).sum() > 100, "2.3 and 3.1 show the same pictures"))
    return off, got, route, last


def part_scales(versions, scales=(1, 2, 3, 4)):
    stands = 0
    for scale in scales:
        off, got, route, last = part_group("played", versions, scale, size=WINDOW[scale])
        for on in got.values():
            stands += (guard(f"still {on.name}", lambda on=on: stands_still(off, on)) or [0])[0]
        if scale == 2 and got:
            planted(off, next(iter(got.values())), last)
    guard("still", lambda: require(stands > 0, "no standing picture in any run: the rule `still` was asked nothing"))


def planted(off, on, last):
    """The rules on spoiled records of a real run: each must refuse with its own reason."""
    def spoil(field, at, value):
        rows = on.rows.copy()
        rows[field][at] = value
        return rows
    ours = np.flatnonzero(on.rows["serial"] != 0)
    drawn_ = np.flatnonzero(on.rows["serial"] == 0)
    gone = np.abs(off.rows["grid"].astype(np.int16) - np.roll(off.rows["grid"], 8, axis=0)).mean(axis=(1, 2, 3))
    moving = next(int(i) for i in ours[ours > 40] if gone[i] > 2 * MOVED)
    middle = next(int(i) for i in drawn_[1:] if on.rows["serial"][i - 1] == 0 and on.rows["hash"][i] == on.rows["hash"][i - 1])
    reject(lambda: plain(off.rows, spoil("hash", middle, 1)), "plain: the picture of vblank")
    reject(lambda: near(off.rows, spoil("grid", moving, 90)), "blank at vblank")
    reject(lambda: near(off.rows, spoil("grid", moving, off.rows["grid"][moving - 8])), "stale at vblank")
    reject(lambda: near(off.rows, spoil("grid", moving, np.clip(off.rows["grid"][moving].astype(np.int16) + 5, 0, 255).astype(np.uint8))), "near: at vblank")
    reject(lambda: near(off.rows, spoil("serial", ours, 0)), "near: only 0 pictures")
    reject(lambda: paired(off.rows, on.rows[1:]), "other vertical blanks")
    flat = off.rows.copy()
    flat["grid"][moving:moving + 40] = flat["grid"][moving]
    shaking = on.rows.copy()
    shaking["reset"][moving:moving + 41] = 0
    shaking["serial"][moving:moving + 40] = np.arange(1, 41)
    shaking["grid"][moving:moving + 40:2] = 9
    reject(lambda: still(flat, shaking, 20), "still: the part 0,0 of vblanks")
    second = next(int(i) for i in ours if i > 40 and off.rows["hash"][i] == off.rows["hash"][i - 1] and on.rows["serial"][i - 1] != 0)
    needless = on.rows.copy()
    needless["serial"][second], needless["reset"][second] = needless["serial"][-1] + 1, 1
    needless["grid"][second] = np.where(needless["grid"][second - 1] < 128, needless["grid"][second - 1] + 3, needless["grid"][second - 1] - 3)
    reject(lambda: unseen(off.rows, needless), "unseen: 1 of ")
    a, b = last + 5, last + 40
    mine = {int(x) for x in on.rows["vblank"][(on.rows["made"] >= a) & (on.rows["made"] <= b) & (on.rows["serial"] != 0)]}
    whole = [p for _, p in off.whole(a, b, mine)]
    reject(lambda: text(whole, [np.roll(p, 1, axis=1) for p in whole]), "pixels of the layer are off in picture 0")
    reject(lambda: text([whole[0]] * 20, [whole[0]] * 20), "of the picture moves")
    print("planted: 10 faults of the records refused (a plain picture, a blank one, an old one, a brighter one, none out of the library, a missing vblank, "
          "a standing picture that shakes, a cut that is seen in one, text moved by a pixel, nothing moving)")


CHANGES = {
    # what the run begins with, then (pass, word); all end as `final` of part_changes: 2x, quality, 640x480
    "from-off": ({"upscaler": "off"}, [(1500, "graphics.upscaler={v}")]),
    "from-fsr1": ({"upscaler": "fsr1"}, [(1500, "graphics.upscaler={v}")]),
    "from-the-other": ({"upscaler": "{o}"}, [(1501, "graphics.upscaler={v}")]),
    "there-and-back": ({"upscaler": "{v}"}, [(1480, "graphics.upscaler={o}"), (1481, "graphics.upscaler={v}"), (1500, "graphics.upscaler=off"), (1501, "graphics.upscaler={v}"),
                                              (1520, "graphics.upscaler=fsr1"), (1523, "graphics.upscaler={v}")]),
    "quality": ({"upscaler": "{v}", "quality": "ultra"}, [(1480, "graphics.upscaler_quality=native"), (1500, "graphics.upscaler_quality=performance"), (1510, "graphics.upscaler_quality=quality")]),
    "resolution": ({"upscaler": "{v}", "resolution": 4}, [(1480, "graphics.resolution=3x"), (1500, "graphics.resolution=original"), (1510, "graphics.resolution=2x")]),
    "window": ({"upscaler": "{v}"}, [(1450, "size:900x500"), (1452, "size:1000x700"), (1470, "size:320x240"), (1500, "size:640x480")]),
    "focus": ({"upscaler": "{v}"}, [(1470, "focus"), (1510, "focus")]),
}


def random_plan(rng, version, other):
    values = {"graphics.upscaler": ["off", "fsr1", version, other], "graphics.upscaler_quality": list(TENTHS), "graphics.resolution": list(RESOLUTION.values()),
              "size": ["640x480", "800x600", "500x700", "1100x480"]}
    passes = sorted(rng.sample(range(1300, 1560), 14))
    words = []
    for p in passes:
        key = rng.choice([*values, "focus"])
        words.append((p, "focus") if key == "focus" else (p, f"size:{rng.choice(values[key])}") if key == "size" else (p, f"{key}={rng.choice(values[key])}"))
    # a quality can be chosen only with a version on: it comes after the version; last the choice of the run it is held against
    return words + [(1570, f"graphics.upscaler={version}"), (1571, "graphics.upscaler_quality=quality"), (1572, "graphics.resolution=2x"), (1573, "size:640x480")]


def part_changes(versions, randoms=2, seed=20):
    route, windows, last = route_of("played")
    off = Play("changes", "off", route, upscaler="off", resolution=2)
    for ver in versions:
        name, other = VERSIONS[ver], VERSIONS["31" if ver == "23" else "23"]
        ref = Play("changes", f"{ver}-ref", route, upscaler=name, resolution=2)
        guard(ref.name, lambda ref=ref: judge(off, ref))
        plans = {k: (dict(s), [(p, w.format(v=name, o=other)) for p, w in words]) for k, (s, words) in CHANGES.items()}
        for n in range(randoms):
            plans[f"random-{seed}-{n}"] = ({"upscaler": random.Random(n).choice(["off", name])}, random_plan(random.Random(f"{seed}-{ver}-{n}"), name, other))
        for case, (start, words) in plans.items():
            def one(case=case, start=start, words=words):
                begin = start["upscaler"].format(v=name, o=other)
                run = Play("changes", f"{ver}-{case}", route, upscaler=begin, resolution=start.get("resolution", 2), quality=start.get("quality", "quality"), plan=words)
                print(f"plan    {run.name}: begins with {start}; " + "; ".join(f"{p} {w}" for p, w in words))
                twin(off, run)
                require(not run.stops, f"the library stopped: {run.stops}")
                if case == "focus":
                    require(run.done.count("the focus was gone and is back") == 2, f"the game did not wait: {run.done}")
                    paired_same(ref.rows, run.rows)
                    bad = run.rows.copy()
                    bad["hash"][700] ^= 1
                    reject(lambda: paired_same(ref.rows, bad), "paused: 1 of")
                at, pictures, ours = changed(ref.rows, run.rows, words[-1][0])
                print(f"changed {run.name}: from the cut of pass {at} on {pictures} pictures ({ours} out of the library) equal to the run that had it from the start")
                if case == "from-off":
                    bad = run.rows.copy()
                    bad["hash"][-1] ^= 1
                    reject(lambda: changed(ref.rows, bad, words[-1][0]), "changed: 1 of")
                    back = Play("changes", f"{ver}-and-off", route, upscaler=name, resolution=2, plan=[(1500, "graphics.upscaler=off")])
                    twin(off, back)
                    after = back.rows["made"] >= 1500 + SETTLE
                    wrong = int((off.rows["hash"][after] != back.rows["hash"][after]).sum())
                    require(after.sum() > 500 and not wrong, f"{wrong} of {after.sum()} pictures after the change to Off are not the Off run's")
                    print(f"off     {back.name}: {after.sum()} pictures from {SETTLE} passes after the change on equal to the Off run's")
            guard(f"changes {ver} {case}", one)
        for what, reason in (("open", "a test asked for this failure"), ("run", "a test asked for this failure"), ("submit", "")):
            def failing(what=what, reason=reason):
                plan = [(1500, f"fail:{what}"), *([(1500, "graphics.resolution=2x")] if what == "open" else [])]     # another size opens another context
                run = Play("changes", f"{ver}-fail-{what}", route, upscaler=name, resolution=4 if what == "open" else 2, plan=plan + [(1700, "graphics.resolution=3x"), (1702, "graphics.resolution=2x")])
                twin(off, run)
                require(len(run.stops) == 1 and reason in run.stops[0][1], f"the log says {run.stops}, not one line with {reason!r}")
                gone = (run.rows["made"] >= 1500 + SETTLE) & (run.rows["made"] < 1700)
                require(gone.sum() > 200 and not run.rows["serial"][gone].any(), "the library went on after its failure")
                wrong = int((off.rows["hash"][gone] != run.rows["hash"][gone]).sum())
                require(not wrong, f"{wrong} of {gone.sum()} pictures after the failure are not the Off run's")
                at, pictures, _ = changed(ref.rows, run.rows, 1702)
                print(f"failure {run.name}: {run.stops}; {gone.sum()} pictures without it equal to the Off run's; after another choice {pictures} from pass {at} on equal to the run without a failure")
            guard(f"changes {ver} fail:{what}", failing)


def part_hashes(versions, randoms=2, seed=20):
    """The original renderer, the High resolution renderer with the upscaler off, and each version, on one input: 300 and 3000 passes from
    power-on, then seeded random buttons from power-on and from a town and a fight, where the library must have made pictures."""
    route, _, _ = route_of("played")
    cases = {f"{n}-passes": ((*route[:3], n, None), 0) for n in (300, 3000)}
    for k in range(randoms):
        cases[f"random-{seed}-{k}"] = (([], sp.random_presses(random.Random(f"{seed}-{k}"), 1, 2900), route[2], 3000, None), 0)
        for label in ("scene", "special"):
            moments, presses, opts, _, _ = route_of(label)[0]
            begin = LAST[label] + 1
            before = [e for e in presses if int(e["spec"].split(":")[1]) < begin] if all(e["spec"].startswith("pass:") for e in presses) else v.setup(label, PC / "generator")[1]
            cases[f"random-{seed}-{k}-{label}"] = ((moments, before + sp.random_presses(random.Random(f"{seed}-{k}-{label}"), begin, 900), opts, begin + 950, None), 200)
    for case, (way, least) in cases.items():
        def one(case=case, way=way, least=least):
            moments, presses, opts, end, _ = way
            first = sp.Run(v.A, PC / "pc_game", OUT, "hashes", f"{case}-original", ["--option", "graphics.renderer=original"], moments, presses, opts, end, window=True)
            print(first.line(), flush=True)
            require(first.ok and "gpu_select: renderer=vulkan" not in first.text, f"{first.name}: not a whole run of the original renderer: {first.msg}")
            for upscaler in ("off", *(VERSIONS[x] for x in versions)):
                run = Play("hashes", f"{case}-{upscaler}", way, upscaler=upscaler, resolution=2)
                twin(first, run)
                ours = int((run.rows["serial"] != 0).sum())
                require(upscaler == "off" or ours >= least, f"{run.name}: only {ours} pictures out of the library")
                print(f"hashes  {run.name}: RAM of {len(run.run.passes)} passes, chain and sound equal to the original renderer's; {ours} pictures out of the library")
            if case == "300-passes":        # the planted fault: one pass's hash is another
                spoiled = list(run.run.passes)
                spoiled[150] = (spoiled[150][0], "0" * len(spoiled[150][1]))
                run.run.passes = spoiled
                reject(lambda: twin(first, run), "the game's RAM differs from off's")
        guard(f"hashes {case}", one)


def part_faults(versions):
    """Each fault is in the program; the judge must refuse the run with the reason beside it."""
    route, _, last = route_of("played")
    keep = [(last + 5, last + 40)]
    name, other = VERSIONS[versions[0]], VERSIONS["31" if versions[0] == "23" else "23"]
    off = Play("faults", "off", route, upscaler="off", resolution=2, keep=keep)

    def pair(fault, begin, words):
        ref = Play("faults", f"{fault}-ref", route, upscaler=name, resolution=2, fault="" if fault == "oldversion" else fault)
        run = Play("faults", f"{fault}-run", route, upscaler=begin, resolution=2, plan=words, fault=fault)
        require(not run.stops, f"the library stopped: {run.stops}")
        changed(ref.rows, run.rows, words[-1][0])

    guard("fault keep", lambda: reject(lambda: pair("keep", "off", [(1500, f"graphics.upscaler={name}")]), "changed: "))
    guard("fault oldversion", lambda: reject(lambda: pair("oldversion", other, [(1500, f"graphics.upscaler={name}")]), "changed: "))
    guard("fault stale", lambda: reject(lambda: judge(off, Play("faults", "stale", route, upscaler=name, resolution=2, fault="stale")), "stale at vblank"))
    guard("fault shifted text", lambda: reject(lambda: text_only(off, Play("faults", "shifted", route, upscaler=name, resolution=2, keep=keep, program=SHIFTED), keep), "pixels of the layer are off"))

    def oldsize():
        run = Play("faults", "oldsize", route, upscaler=name, resolution=2, plan=[(1500, "size:900x700")], fault="oldsize")
        same = Play("faults", "oldsize-off", route, upscaler="off", resolution=2, plan=[(1500, "size:900x700")])
        judge(same, run)
    try:
        oldsize()
    except ValueError as error:
        print("planted: a context of the old size refused:", str(error)[:300])
    else:
        FAILURES.append("fault oldsize: accepted")


def text_only(off, on, keep):
    a, b = keep[0]
    mine = {int(x) for x in on.rows["vblank"][(on.rows["made"] >= a) & (on.rows["made"] <= b) & (on.rows["serial"] != 0)]}
    text([p for _, p in off.whole(a, b, mine)], [p for _, p in on.whole(a, b, mine)])


# 5 x 7 letters for the sheet's labels, a row a number (no font file, no picture library needed)
LETTERS = {"0": "EHJLPHE", "1": "4C4444E", "2": "EH1248V", "3": "V2421HE", "4": "26AIV22", "5": "VGU11HE", "6": "68GUHHE", "7": "V124888", "8": "EHHEHHE", "9": "EHHF12C",
           ".": "00000CC", "A": "EHHVHHH", "D": "SIHHHIS", "F": "VGGUGGG", "H": "HHHVHHH", "I": "E44444E", "N": "HHPLJHH", "O": "EHHHHHE", "R": "UHHUKIH", "S": "FGGE11U",
           "T": "V444444", "U": "HHHHHHE", "W": "HHHLLLA", "X": "HHA4AHH", " ": "0000000"}


def label(words, width, zoom=3):
    """A black strip of `width` with the words in white; a word that does not fit or a letter without a picture is an error, never left out."""
    require(set(words) <= set(LETTERS), f"no letters for {sorted(set(words) - set(LETTERS))}")
    bits = np.array([[int(row, 32) >> (4 - x) & 1 for c in words for row in [LETTERS[c][y]] for x in range(-1, 5)] for y in range(7)], np.uint8)
    strip = np.zeros((7 * zoom + 14, width, 3), np.uint8)
    big = bits.repeat(zoom, 0).repeat(zoom, 1)
    require(big.shape[1] + 10 <= width, f"the label does not fit: {words}")
    strip[7:7 + big.shape[0], 10:10 + big.shape[1]] = big[..., None] * 255
    return strip


def stitched(rows):
    """One picture of rows of (words, picture), every picture under its words, 6 pixels between."""
    cells = [[np.vstack((label(words, p.shape[1]), p)) for words, p in row] for row in rows]
    require(len({c.shape for row in cells for c in row}) == 1 and len({len(row) for row in cells}) == 1, "the pictures of the sheet are not of one size")
    return np.vstack([np.hstack([np.pad(c, ((0, 6), (0, 6), (0, 0)), constant_values=90) for c in row]) for row in cells])


def part_sheet(_versions):
    """The pictures for the user: one frame of the first ruin and one of the town, Off / FSR 1 / 2.3 / 3.1, 1x / 2x / 4x, in one window
    size, each under its name and both sizes, stitched to one picture."""
    size, folder, rows = (1280, 960), Path(os.environ.get("GAME_WORK", OUT)) / "sheet", []
    folder.mkdir(parents=True, exist_ok=True)
    for place, group, at in (("ruin", "played", 2130), ("town", "scene", None)):
        route, _, last = route_of(group)
        at = at or last
        route = (*route[:3], at + 30, route[4])
        for upscaler in ("off", "fsr1", "fsr2.3", "fsr3.1"):
            rows.append([])
            for scale in (1, 2, 4):
                one = Play("sheet", f"{place}-{upscaler}-{scale}", route, upscaler=upscaler, resolution=scale, keep=[(at, at)], size=size)
                vblank, picture = one.whole(at, at)[-1]
                ours = int(one.rows["serial"][one.rows["vblank"] == vblank][0])
                require((ours != 0) == upscaler.startswith(("fsr2", "fsr3")), f"{one.name}: the picture {'did not come' if ours == 0 else 'came'} out of the library")
                d = drawn("quality", scale) if ours else scale
                path = folder / f"{place}_{upscaler}_{scale}x_{320 * d}x{240 * d}_{size[0]}x{size[1]}.png"
                sp.write_png(path, picture.shape[1], picture.shape[0], picture.tobytes())
                print(f"sheet   {path.name}: vblank {vblank}, pass {at}")
                rows[-1].append((f"{place} {upscaler} {scale}X  DRAWN {320 * d}X{240 * d}  SHOWN {size[0]}X{size[1]}".upper(), picture))
    whole = stitched(rows)
    sp.write_png(folder / "sheet.png", whole.shape[1], whole.shape[0], whole.tobytes())


def main():
    if sys.argv[1:2] == ["--link"]:
        from test_pc_overlay import build_game
        folder = PC / "play-link"
        folder.mkdir(exist_ok=True)
        source = "".join(Path("tests", f).read_text() + "\n" for f in ("velocity_weapons_probe.c", "pc_upscale_play.c"))
        Path(sys.argv[2]).write_bytes(build_game(folder, source, WRAPS).read_bytes())
        Path(sys.argv[2]).chmod(0o755)
        print("upscale-play: linked", sys.argv[2])
        return 0
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("parts", nargs="+", choices=["scales", "changes", "hashes", "faults", "sheet", *v.GROUPS])
    ap.add_argument("--versions", nargs="+", default=list(VERSIONS), choices=list(VERSIONS))
    ap.add_argument("--random", type=int, default=2)
    ap.add_argument("--seed", type=int, default=20)
    ap.add_argument("--scales", nargs="+", type=int, default=[1, 2, 3, 4], choices=[1, 2, 3, 4])
    ap.add_argument("--out", default="play", help="the folder under build/pc (lanes side by side need one each)")
    a = ap.parse_args()
    require(re.fullmatch(r"play[a-z0-9-]*", a.out), f"--out {a.out}: not a play folder")
    global OUT
    OUT = PC / a.out
    OUT.mkdir(parents=True, exist_ok=True)
    with __import__("jitter_play").prepared_only():
        for part in a.parts:
            own = {"scales": lambda: part_scales(a.versions, a.scales), "changes": lambda: part_changes(a.versions, a.random, a.seed), "faults": lambda: part_faults(a.versions),
                   "hashes": lambda: part_hashes(a.versions, a.random, a.seed),
                   "sheet": lambda: part_sheet(a.versions)}
            guard(part, own.get(part, lambda part=part: part_group(part, a.versions)))
    for f in FAILURES:
        print("FAIL   ", f)
    print(f"upscale-play: {'FAIL' if FAILURES else 'PASS'} {' '.join(a.parts)}: {len(FAILURES)} problems")
    return 1 if FAILURES else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (game_run.SetupError, OSError) as e:
        print(f"upscale-play: error: {e}", file=sys.stderr)
        sys.exit(2)
