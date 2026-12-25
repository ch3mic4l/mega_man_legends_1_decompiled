"""The velocity picture (plan row P6; docs/design-2.0/motion-vectors.md) in the running game. Run by tools/pc/velocity_play.sh
in a disposable game-data job: it builds the game of BASE and of the tip with tests/vk_velocity_capture.h at the pass boundary.

For each group of moments, one replay from power-on or from a card, then a camera turn and random presses (fixed seed):
  the game of BASE writes every pass's display area, RAM and colour; the tip with the switch off, then with MML_VK_VELOCITY=1,
  must equal it byte for byte on every pass (the first differing pass is printed);
  with the switch on every pixel of every pass is checked for what the picture promises and counted by class, per stage;
  at the moments and twice in the walk the colour and the velocity picture go side by side into a PNG in the job's private folder;
  at six passes of the walk the vectors are tried on the colour of the pass before (`back` lines): the place a vector names must
  hold the pixel's colour better than the same place, half the vector, twice the vector and the vector reversed.
`time`: milliseconds a pass over 144 passes, BASE, off and on, at 2x and 4x. In a --gpu job (tools/pc/gpu_run.py) on the card."""
from collections import defaultdict
import os
from pathlib import Path
import random
import re
import struct
import sys
import time
from types import SimpleNamespace

import frame_card
import game_run
import redux_frame as rf
import scale_play as sp

PC = Path("build/pc").resolve()
BASE, TIP = PC / "base_game", PC / "tip_game"
OUT = PC / "p6"
A = SimpleNamespace(cue=game_run.DEFAULT_CUE, timeout=3600, game_arg=[])    # game_arg: vk_shadow.probe's (its --game-arg)
CLASSES = ("none", "known", "no-record", "cut", "new-object", "object-jump", "unresolved")
PAINT = ((0, 0, 0), None, (0, 0, 90), (160, 0, 0), (160, 160, 0), (160, 0, 160), (200, 100, 0))
SHARE = re.compile(r"^P6 share (\d+) stage (-?\d+) pixels (\d+) :((?: \d+){7}) longest ([0-9.]+)$", re.M)
# (label, the moments file, the card or None, the power-on press file)
GROUPS = {
    "death": ("config/pc_scale_play_moments.yaml", None, "config/pc_play_death.press"),
    "shop": ("config/pc_scale_play_moments.yaml", "junk-shop", None),
    "boss": ("config/pc_steady_moments.yaml", "ruin-boss", None),
    # a scripted scene and the play after it (the police scene of the town, then talking to an actor), and the flight scene
    "scene": ("config/pc_frame_moments.yaml", "town-scene2", None),
    "flight": ("config/pc_frame_moments.yaml", "island-top", None),
}
# Does the picture move in the group's walk (the camera turn and the random presses after its last moment)? True: at least one of
# the six passes must have enough moving pixels for the `back` check, else the job fails. False: the walk is on the title screen,
# where no polygon with a record moves: a pass that can be judged there fails too (the walk is not the one this table describes).
# None: a scripted scene decides, not the presses: the count is printed and nothing is required of it.
MOVES = {"death": False, "shop": True, "boss": True, "scene": None, "flight": None}
PLANTED = {-1.0: False, 2.0: False, 0.5: False}     # the `back` check's planted faults: refused yet?
LATE = []       # failures of the `back` lines: told at the end, after every other line of the job is out
shares = defaultdict(lambda: [0, [0]*7, (0.0, "")])    # stage -> passes, pixels by class, the longest vector in PS1 pixels and where
# Wall seconds for one card of the chain, replayed without drawing (release_check's own limit for one replay). frame_card's 300 s
# was too short for the 87,281 passes of card-attack on a busy farm host (MJS 261225-104850-97255f: `replay timed out`).
CARD_TIMEOUT = 1800


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def pass_list(text, n, frames):
    seen = re.findall(r"^P6 (\d+) (\d+)$", text, re.M)
    require(seen == [(str(i), str(n)) for i in range(1, frames+2)], f"pass gap {len(seen)} vs {frames+1}")


def share_rows(text, n, frames):
    """{pass: (stage, pixels, counts, longest)} of a run with the picture on: one line for every pass (a blank display has none)."""
    rows = {int(p): (int(s), int(px), [int(c) for c in counts.split()], float(longest)/n)
            for p, s, px, counts, longest in SHARE.findall(text)}
    blank = {int(p) for p in re.findall(r"^P6 share (\d+) stage -?\d+ blank$", text, re.M)}
    require(sorted(set(rows) | blank) == list(range(1, frames+2)), f"share gap: {len(rows)} + {len(blank)} blank of {frames+1} passes")
    for p, (_, px, counts, _) in rows.items():
        require(sum(counts) == px, f"pass {p}: the classes do not add up to the picture")
    return rows


def reject(action, expected):
    try:
        action()
    except ValueError as e:
        require(expected in str(e), str(e))
        print("planted:", e)
    else:
        raise ValueError("accepted fault: " + expected)


def sheet(label, n, k, row):
    """One dump: the colour beside the velocity picture, recounted here against the run's own line for that pass."""
    raw = (PC / f"v{k}.bin").read_bytes()
    require(len(raw) >= 24, "short capture")
    p, scale, w, h, depth24, stage = struct.unpack_from("<6I", raw)
    cw = w*3//2 if depth24 else w
    require(p == k and scale == n and len(raw) == 24 + 2*cw*h + 16*w*h, "short capture")
    colour = struct.unpack_from(f"<{cw*h}H", raw, 24)
    v = struct.unpack_from(f"<{4*w*h}f", raw, 24 + 2*cw*h)
    counts, rows = [0]*7, bytearray()
    for y in range(h):
        left, right = bytearray(), bytearray()
        for x in range(w):
            dx, dy, _, c = v[4*(y*w+x):4*(y*w+x)+4]
            require(c in range(7), "invalid class")
            c = int(c)
            counts[c] += 1
            if c == 1:      # grey: still; red and green: the way back, 16 PS1 pixels a pass fill the range
                right.extend((max(0, min(255, round(128 + dx*127/(16*n)))), max(0, min(255, round(128 + dy*127/(16*n)))), 128))
            else:
                require(dx == 0 and dy == 0, "a vector without the class for it")
                right.extend(PAINT[c])
            word = 0 if depth24 else colour[y*w+x]
            left.extend(((word >> shift) & 31)*255//31 for shift in (0, 5, 10))
        rows += left + right
    require(row is not None and counts == row[2], f"pass {k}: the dump's classes {counts} are not the run's line {row and row[2]}")
    dest = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"] / f"{label}-{n}x-pass{k}.png"
    sp.write_png(dest, 2*w, h, rows)
    known = counts[1]
    drawn = sum(counts[1:])
    print(f"picture {label} {n}x pass {k} stage {stage & 0xff}: {dest} ({w}x{h}; with a vector {known/(w*h):.1%} of the picture, "
          f"{known/max(drawn, 1):.1%} of what polygons drew)")


def dump_of(k, n):
    raw = (PC / f"v{k}.bin").read_bytes()
    require(len(raw) >= 24, f"pass {k}: short capture")
    p, scale, w, h, depth24, _ = struct.unpack_from("<6I", raw)
    require(not depth24, f"pass {k}: a 24-bit display has no colour words to try the vectors on")
    require(p == k and scale == n and len(raw) == 24 + 18*w*h, f"pass {k}: short capture")
    return w, h, struct.unpack_from(f"<{w*h}H", raw, 24), struct.unpack_from(f"<{4*w*h}f", raw, 24 + 2*w*h)


TRIED = (1, 0, 0.5, 2, -1)      # the vector as given, none, half, twice, reversed
MOVING = 200                    # PS1 pixels moving two PS1 pixels or more: fewer and a pass says nothing


def back(n, k, given=1.0):
    """The vectors of pass K tried on the colour of pass K-1: (pixels judged, {multiple: summed colour difference}, pixels left
    out because one of the tried places is outside the picture). `given`: a planted fault, the picture's vectors times it."""
    w, h, now, v = dump_of(k, n)
    w0, h0, before, _ = dump_of(k-1, n)
    require((w0, h0) == (w, h), f"pass {k}: the display's size changed")
    judged, outside, gaps = 0, 0, dict.fromkeys(TRIED, 0)
    for i in range(w*h):
        if v[4*i+3] != 1.0:
            continue
        dx, dy = given*v[4*i], given*v[4*i+1]
        if abs(dx) < 2*n and abs(dy) < 2*n:
            continue
        places = [(i % w + round(m*dx), i // w + round(m*dy)) for m in TRIED]
        if not all(0 <= x < w and 0 <= y < h for x, y in places):
            outside += 1
            continue
        judged += 1
        a = now[i]
        for m, (x, y) in zip(TRIED, places):
            b = before[y*w+x]
            gaps[m] += abs((a & 31) - (b & 31)) + abs((a >> 5 & 31) - (b >> 5 & 31)) + abs((a >> 10 & 31) - (b >> 10 & 31))
    return judged, gaps, outside


def back_verdict(n, judged, gaps):
    """None: too few moving pixels to say anything; "": the vector as given fits best; else what fits better."""
    if judged < MOVING*n*n:
        return None
    better = [m for m in TRIED[1:] if gaps[m] <= gaps[1]]
    return "" if not better else "the colour of the pass before fits the vector times " + ", ".join(f"{m:g}" for m in better) + " at least as well"


def walk_verdict(moves, said, least):
    """Empty, or why the walk's count of judged passes is not what MOVES says of the group."""
    if moves is True and not said:
        return f"no pass of the walk had {least} moving pixels: the vectors were not tried on the game's colour"
    if moves is False and said:
        return f"{said} passes of a walk that MOVES calls still had {least} moving pixels"
    return ""


def sheet_faults(label, n, k, row):
    path = PC / f"v{k}.bin"
    original = path.read_bytes()
    _, _, w, h, depth24, _ = struct.unpack_from("<6I", original)
    first = 24 + 2*(w*3//2 if depth24 else w)*h
    known = next(i for i in range(w*h) if struct.unpack_from("<f", original, first + 16*i + 12)[0] == 1.0)
    other = next(i for i in range(w*h) if struct.unpack_from("<f", original, first + 16*i + 12)[0] != 1.0)
    moved = 3.0 if struct.unpack_from("<f", original, first + 16*other + 12)[0] == 2.0 else 2.0     # another class without a vector
    for offset, data, why in (
            (0, None, "short capture"),
            (first + 16*known + 12, struct.pack("<f", 9), "invalid class"),
            (first + 16*other, struct.pack("<f", 1), "a vector without the class for it"),
            (first + 16*other + 12, struct.pack("<f", moved), "are not the run's line")):
        try:
            path.write_bytes(original[:100] if data is None else original[:offset] + data + original[offset+len(data):])
            reject(lambda: sheet("fault", n, k, row), why)
        finally:
            path.write_bytes(original)
    reject(lambda: share_rows("P6 share 1 stage 0 pixels 4 : 1 1 1 0 0 0 0 longest 0.000\n", 1, 0), "do not add up")
    reject(lambda: share_rows("P6 share 2 stage 0 pixels 2 : 1 1 0 0 0 0 0 longest 0.000\n", 1, 1), "share gap")
    reject(lambda: pass_list("P6 1 1", 1, 1), "pass gap")


def setup(label):
    source, card, press = GROUPS[label]
    source = Path(source)
    listed = rf.load_moments(source)
    moments = [m for m in listed if m.get("card") == card]
    require(moments, f"{label}: no moments")
    if card is None:
        return moments, sp.power_on_presses(source, press), game_run.card_args([], "pc_velocity")
    spec = rf.load_cards(source, listed)[card]
    os.environ.pop("P6_MODE", None)
    began = time.monotonic()
    path, _, made = frame_card.ensure(card, spec, TIP, A.cue, timeout=CARD_TIMEOUT)
    print(f"card    {label}: {card} {'made' if made else 'taken from the cache'} in {time.monotonic() - began:.0f} s (limit {CARD_TIMEOUT} s a card)")
    return moments, spec["press"], ["--card1", str(path), "--card1-scratch"]


def run(program, label, mode, n, steady, ms, presses, opts, frames, *, velocity, capture, start, dump=(), fault=None):
    for name in ("MML_VK_VELOCITY", "P6_FAULT", "P6_DUMP"):
        os.environ.pop(name, None)
    os.environ.update(P6_MODE=capture, P6_START=str(start))
    if velocity:
        os.environ["MML_VK_VELOCITY"] = "1"
    if fault:
        os.environ["P6_FAULT"] = fault
    if dump:
        os.environ["P6_DUMP"] = "," + ",".join(map(str, dump)) + ","
    args = sp.scale_args(n) + ["--option", "graphics.steady_models=" + ("on" if steady else "off")]
    return sp.Run(A, program, OUT, label, mode, args, ms, presses, opts, frames)


def play(label, configs, faults):
    ms, presses, opts = setup(label)
    os.environ.pop("P6_MODE", None)
    end, _, _ = sp.probe(A, TIP, OUT, label, ms, presses, opts)
    frames = end + 144
    presses = presses + [{"spec": f"pass:{end+1}", "button": "R1", "hold": 42}]
    presses += sp.random_presses(random.Random(421), end+44, 100)
    named = {int(m["spec"].removeprefix("pass:")): m["name"] for m in ms if m["spec"].startswith("pass:")}
    dump = sorted({*named, end+12, end+36, end+100})
    pairs = [end+k for k in (12, 21, 36, 61, 81, 100)]      # the camera turn (R1 to +42), then the random presses
    dumped = sorted({*dump, *pairs, *(k-1 for k in pairs)})
    for n, steady in configs:
        tag = f"{n}x{'-steady' if steady else ''}"
        ref = run(BASE, label, f"base-{tag}", n, steady, ms, presses, opts, frames, velocity=False, capture="w", start=end)
        print(ref.line())
        require(ref.ok, ref.text[-1400:])
        pass_list(ref.text, n, frames)
        if faults and (n, steady) == configs[0]:
            for fault in ("area", "RAM", "colour", "class", "vector", "spare"):
                bad = run(TIP, label, f"fault-{fault}", n, steady, ms, presses, opts, frames, velocity=True, capture="r", start=end, fault=fault)
                reason = "FAIL pass 2 " + (fault if fault in ("area", "RAM", "colour") else "velocity pixel 0")
                require(not bad.ok and reason in bad.text, bad.text[-500:])
                print("planted:", reason, "(the capture given a wrong", fault + ")")
        for velocity in (False, True):
            name = f"{'on' if velocity else 'off'}-{tag}"
            for k in dumped:
                (PC / f"v{k}.bin").unlink(missing_ok=True)
            one = run(TIP, label, name, n, steady, ms, presses, opts, frames, velocity=velocity, capture="r", start=end, dump=dumped)
            print(one.line())
            if not one.ok:
                print(*re.findall(r"^FAIL .*", one.text, re.M), sep="\n")
            require(one.ok, one.text[-1400:])
            require(not sp.judge_vulkan(one, [n]), sp.judge_vulkan(one, [n]))
            pass_list(one.text, n, frames)
            errors, lines = sp.judge_definition(ref, one)
            print(*lines, sep="\n")
            require(not errors, errors)
            print(f"twin    {label} {name}: {frames+1} passes, the display area, the RAM and the colour of every pass equal to BASE's")
            motion = re.findall(r"^motion: .*", one.text, re.M)
            if not velocity:
                require(not SHARE.search(one.text) and not motion, "the switch is off and the picture was read")
                continue
            require(motion, "no polygon counts at the end of the run")
            print(*(f"counts  {label} {name}: {line}" for line in motion), sep="\n")
            rows = share_rows(one.text, n, frames)
            for p, (stage, px, counts, longest) in rows.items():
                s = shares[stage]
                s[0] += 1
                s[1] = [a + b for a, b in zip(s[1], counts)]
                s[2] = max(s[2], (longest, f"{label} {tag} pass {p}"))
            for p in dump:
                what = named.get(p, f"walk +{p-end}")
                if p not in rows:
                    print(f"moment  {label} {tag} {what} pass {p}: the display is blank")
                    continue
                stage, px, counts, longest = rows[p]
                print(f"moment  {label} {tag} {what} pass {p} stage {stage}: " +
                      " ".join(f"{c} {v/px:.1%}" for c, v in zip(CLASSES, counts)) + f", longest {longest:.2f} PS1 pixels")
                if faults and (n, steady) == configs[0] and p == end+12:
                    sheet_faults(label, n, p, rows[p])
                sheet(label, n, p, rows[p])
            said = 0
            for k in pairs:
                if k not in rows or k-1 not in rows:
                    print(f"back    {label} {tag} pass {k}: the display is blank in it or in the pass before, nothing tried")
                    continue
                judged, gaps, outside = back(n, k)
                verdict = back_verdict(n, judged, gaps)
                print(f"back    {label} {tag} pass {k}: {judged} pixels moving 2 PS1 pixels or more ({outside} more name a place outside); "
                      "colour difference to the pass before, a pixel (three 5-bit channels summed): " +
                      " ".join(f"x{m:g} {gaps[m]/max(judged, 1):.3f}" for m in TRIED) +
                      (": too few to judge" if verdict is None else ": the vector fits best" if not verdict else ": FAIL " + verdict))
                if verdict:
                    LATE.append(f"{label} {tag} pass {k}: {verdict}")
                if verdict is None:
                    continue
                said += 1
                # planted on real passes: the picture's vectors reversed, doubled, halved must each be refused, on the first
                # pass that has enough pixels moving for it (halved: twice as far)
                for wrong in [m for m, seen in PLANTED.items() if not seen]:
                    j, g, _ = back(n, k, wrong)
                    refused = back_verdict(n, j, g)
                    if refused is None:
                        continue
                    require(refused, f"{label} {tag} pass {k}: the vectors times {wrong:g} were accepted ({j} pixels, {g})")
                    PLANTED[wrong] = True
                    print(f"planted: {label} {tag} pass {k}: the vectors times {wrong:g} ({j} pixels): {refused}")
            verdict = walk_verdict(MOVES[label], said, MOVING*n*n)
            print(f"walk    {label} {tag}: {said} of {len(pairs)} passes had enough moving pixels to try the vectors on the game's colour" +
                  (": FAIL" if verdict else ""))
            if verdict:
                LATE.append(f"{label} {tag}: {verdict}")
        (PC / "twin.bin.gz").unlink()


def time_rows(label, scales):
    ms, presses, opts = setup(label)
    os.environ.pop("P6_MODE", None)
    end, _, _ = sp.probe(A, TIP, OUT, label, ms, presses, opts)
    frames = end + 144
    presses = presses + [{"spec": f"pass:{end+1}", "button": "R1", "hold": 42}]
    for n in scales:
        got = {}
        for name, program, velocity in (("BASE", BASE, False), ("off", TIP, False), ("on", TIP, True)) * 2:
            timed = run(program, label, f"time-{name}-{n}", n, False, ms, presses, opts, frames, velocity=velocity, capture="t", start=end)
            require(timed.ok and not sp.judge_vulkan(timed, [n]), timed.text[-1000:])
            line, = re.findall(r"^P6 time ([0-9.]+) ms/pass allocated (\d+) bytes velocity (\d) draws (\d+)$", timed.text, re.M)
            got.setdefault(name, []).append((float(line[0]), int(line[1]), int(line[2]), int(line[3])))
        for name, rows in got.items():
            require(all(r[2] == (name == "on") and (r[3] > 0) == (name == "on") for r in rows), f"{name}: the picture's state is not the switch's")
            print(f"time    {label} {n}x {name}: {min(r[0] for r in rows):.3f} ms a pass (the faster of {', '.join(f'{r[0]:.3f}' for r in rows)}), "
                  f"{rows[0][1]} bytes of device memory, {rows[0][3]} velocity draws")
        require(got["off"][0][1] == got["BASE"][0][1], f"{n}x: with the switch off the renderer allocates {got['off'][0][1]} bytes, BASE {got['BASE'][0][1]}")
        print(f"time    {label} {n}x: off allocates what BASE allocates, to the byte; on adds {got['on'][0][1] - got['off'][0][1]} bytes and "
              f"{min(r[0] for r in got['on']) - min(r[0] for r in got['off']):.3f} ms a pass")


def main():
    args = sys.argv[1:]
    require(args and set(args) <= {*GROUPS, "matrix", "time", "card"}, "expected: death shop boss scene flight [matrix] [time] [card]")
    OUT.mkdir(exist_ok=True)
    require(set(MOVES) == set(GROUPS), "MOVES does not name every group")
    for moves, said in ((True, 0), (False, 1)):     # planted: the two walks walk_verdict must refuse
        refused = walk_verdict(moves, said, 0)
        require(refused and not walk_verdict(moves, 1 - said, 0), f"walk_verdict accepts {moves} with {said} judged passes")
        print(f"planted: a walk that MOVES calls {'moving' if moves else 'still'} with {said} judged passes: {refused}")
    first = True
    for label in GROUPS:
        if label not in args:
            continue
        configs = [(2, False)]
        if "card" in args:
            configs = [(2, False), (4, False)]
        elif "matrix" in args and label == "boss":
            configs = [(2, False), (1, False), (2, True), (4, False), (4, True)]
        play(label, configs, first and "card" not in args)
        first = False
    for stage, (passes, counts, (longest, where)) in sorted(shares.items()):
        total, drawn = sum(counts), sum(counts[1:])
        print(f"share   stage {stage}: {passes} passes; pixels with a vector {counts[1]/total:.1%} of the picture, {counts[1]/max(drawn, 1):.1%} of what "
              f"polygons drew; " + " ".join(f"{c} {v/total:.1%}" for c, v in zip(CLASSES, counts)) + f"; longest vector {longest:.1f} PS1 pixels ({where or 'none'})")
    if "time" in args:
        time_rows("boss", (2, 4))
    if shares:
        LATE.extend(f"the planted vectors times {m:g} were never judged: no pass had enough moving pixels" for m, seen in PLANTED.items() if not seen)
    if LATE:
        print(*("FAIL back: " + line for line in LATE), sep="\n")
        raise SystemExit("velocity-play: FAIL " + " ".join(args))
    print("velocity-play: PASS " + " ".join(args))


if __name__ == "__main__":
    main()
