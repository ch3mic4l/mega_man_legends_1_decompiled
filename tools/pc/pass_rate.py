#!/usr/bin/env python3
"""How many vblanks the original spends on a pass, from a PCSX-Redux probe log (redux/jev_probe.lua, tools/pc/jev_play.py).

    tools/pc/pass_rate.py [--window 180] [--top 8] PROBE_LOG...

The log's `press` lines carry `pass=P ... frame=F` (F: the emulator's vsync count) and its `S` lines the game state (`stage`,
`hp`). Each window of --window passes (180: a drop's 150 passes of lying and 30 of blinking) is timed between the nearest press
lines, which must lie within 8 passes of its two ends; the others are counted as untimed. Printed: the vblanks a pass of all
timed windows, how many windows ran at more than 2.02, 2.1, 2.25 and 2.5 vblanks a pass, the slowest windows with their stage
and the life lost in them, and what that makes of a drop's 180 passes in seconds (60 vblanks a second; 6 s at 2 a pass).
A log without press lines or state lines is refused (exit 1). The logs are local, game-derived data: never commit them.
"""
import argparse
import bisect
import re
import sys

PRESS = re.compile(r"press \d+ .* pass=(\d+) cd=\d+ since=\d+ frame=(\d+)$")
STATE = re.compile(r"S pass=(\d+) .*\bstage=(\d+) .*\bhp=(-?\d+) ")
NEAR = 8


def read(path):
    marks, states = {}, {}
    with open(path, errors="replace") as lines:
        for text in lines:
            m = PRESS.match(text)
            if m:
                marks.setdefault(int(m.group(1)), int(m.group(2)))     # a pass's first line: the earliest vsync seen in it
                continue
            m = STATE.match(text)
            if m:
                states[int(m.group(1))] = (int(m.group(2)), int(m.group(3)))
    return sorted(marks.items()), states


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("logs", nargs="+")
    parser.add_argument("--window", type=int, default=180)
    parser.add_argument("--top", type=int, default=8)
    args = parser.parse_args(argv)
    status = 0
    for path in args.logs:
        marks, states = read(path)
        if len(marks) < 2 or not states:
            print(f"pass_rate: FAIL: {path}: {len(marks)} press lines with a frame, {len(states)} state lines: nothing to time")
            status = 1
            continue
        passes = [p for p, _ in marks]
        if any(b[1] < a[1] for a, b in zip(marks, marks[1:])):
            print(f"pass_rate: FAIL: {path}: the frame count goes back")
            status = 1
            continue
        state_passes = sorted(states)
        windows, untimed = [], 0
        for start in range(passes[0], passes[-1] - args.window + 1, args.window):
            i, j = bisect.bisect_left(passes, start), bisect.bisect_left(passes, start + args.window)
            if j >= len(passes) or passes[i] - start > NEAR or passes[j] - (start + args.window) > NEAR:
                untimed += 1
                continue
            (p0, f0), (p1, f1) = marks[i], marks[j]
            inside = [states[p] for p in state_passes[bisect.bisect_left(state_passes, p0):bisect.bisect_right(state_passes, p1)]]
            stage = inside[len(inside) // 2][0] if inside else -1
            lost = sum(max(0, a[1] - b[1]) for a, b in zip(inside, inside[1:]) if a[0] == b[0])
            windows.append(((f1 - f0) / (p1 - p0), p0, p1, f1 - f0, stage, lost))
        if not windows:
            print(f"pass_rate: FAIL: {path}: no window of {args.window} passes has press lines at both ends")
            status = 1
            continue
        rates = sorted(w[0] for w in windows)
        whole = (marks[-1][1] - marks[0][1]) / (marks[-1][0] - marks[0][0])
        print(f"{path}: passes {marks[0][0]} to {marks[-1][0]}: {whole:.4f} vblanks a pass over all; {len(windows)} windows of {args.window} "
              f"passes timed, {untimed} untimed")
        print(f"{path}: vblanks a pass: least {rates[0]:.3f}, median {rates[len(rates) // 2]:.3f}, 90th of 100 {rates[len(rates) * 9 // 10]:.3f}, "
              f"most {rates[-1]:.3f}; windows over 2.02: {sum(r > 2.02 for r in rates)}, over 2.1: {sum(r > 2.1 for r in rates)}, "
              f"over 2.25: {sum(r > 2.25 for r in rates)}, over 2.5: {sum(r > 2.5 for r in rates)}")
        hurt = sorted(w[0] for w in windows if w[5] > 0)
        if hurt:
            print(f"{path}: the {len(hurt)} windows in which life was lost: least {hurt[0]:.3f}, median {hurt[len(hurt) // 2]:.3f}, most {hurt[-1]:.3f}")
        for rate, p0, p1, frames, stage, lost in sorted(windows, reverse=True)[:args.top]:
            print(f"{path}: passes {p0}-{p1} stage {stage} life lost {lost}: {frames} vblanks, {rate:.3f} a pass; "
                  f"a drop's {args.window} passes take {rate * args.window / 60:.2f} s there ({args.window * 2 / 60:.2f} s at 2 a pass)")
    return status


if __name__ == "__main__":
    sys.exit(main())
