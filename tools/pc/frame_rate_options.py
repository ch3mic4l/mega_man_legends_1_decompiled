#!/usr/bin/env python3
"""Does a change of the Graphics rows leave anything behind? (docs/design-2.0/interpolation.md, "Changed while playing"; task m7-pace60x20afix2.)

    .venv/bin/python tools/pc/frame_rate_options.py [--cases NAME ...] [--random N] [--seed N] [--out build/pc/framerate-options] [--jobs 3]

Needs `make pc-vk-game`, the disc image and a Vulkan driver. The game is linked once more with tests/pc_option_changes.c, which sets the rows at given
passes as the Options pages do. He walks through the town. A run in which rows change and end at some choice is held against a run that had
this choice from the start: the game's RAM on every pass, the RAM hash chain and the sound over the whole run; and from SETTLE passes after
the last change to the end every picture of the window, its place between the passes, its reason, and the number of pictures in between
and of their moved corners. A choice with 60 FPS must show at least LEAST pictures in between, and corners that move.

CASES are the ones a player would meet; --random N adds N plans of random rows, passes and values (ROWS), from --seed.

Last line `pc-frame-rate-options: PASS|FAIL ...`. Exit status: 0 pass, 1 a check failed, 2 setup error."""
import argparse
import os
import random
import re
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tools"), str(ROOT / "tests")]

import between_check  # noqa: E402
import frame_card  # noqa: E402
import frame_rate_play as frp  # noqa: E402
import game_run  # noqa: E402
import redux_frame as rf  # noqa: E402
import scale_play as sp  # noqa: E402

CARD, MOMENTS = "town", "config/pc_frame_moments.yaml"
FIRST, CHANGED, END = 5520, 5980, 6850      # rows change in FIRST to CHANGED; he walks in the town from about 5500 to END
SETTLE = 6                                  # passes after the last change in which the pictures may differ
LEAST = 200
ROWS = {"frame_rate": ("30", "60"), "upscaler": ("off", "fsr1"), "steady_models": ("off", "on"), "smooth_edges": ("off", "on"), "resolution": ("original", "2x", "3x")}
START = {"frame_rate": "30", "upscaler": "off", "steady_models": "off", "smooth_edges": "off", "resolution": "original"}
WRAPS = ["pc_frame_rate_pass", "pc_steady_models_pass"]
# name: (what the run starts with, the changes in their order)
CASES = {
    "rate-with-fsr1": ({"upscaler": "fsr1", "frame_rate": "30"}, ["frame_rate=60", "frame_rate=30", "frame_rate=60"]),
    "rate-on-the-page": ({"upscaler": "fsr1", "frame_rate": "30"}, ["late:frame_rate=60", "late:frame_rate=30", "late:frame_rate=60"]),
    "fsr1-off-at-60": ({"frame_rate": "60"}, ["upscaler=fsr1", "upscaler=off"]),
    "fsr1-on-at-60": ({"frame_rate": "60"}, ["upscaler=fsr1", "upscaler=off", "late:upscaler=fsr1"]),
    "fsr1-back-at-30": ({"upscaler": "fsr1", "frame_rate": "30"}, ["frame_rate=60", "frame_rate=30"]),
    "steady-off-at-60": ({"frame_rate": "60", "upscaler": "fsr1", "resolution": "2x"}, ["steady_models=on", "steady_models=off"]),
}


def ends_with(start, changes):
    """The rows after the changes, all of ROWS."""
    now = {**START, **start}
    for word in changes:
        key, _, value = word.removeprefix("late:").partition("=")
        if value not in ROWS.get(key, ()):
            raise ValueError(f"no row and value: {word}")
        now[key] = value
    return now


def at_random(rng, count):
    """(start, changes): rows that change to another value each time."""
    start = {key: rng.choice(values) for key, values in ROWS.items()}
    now, changes = dict(start), []
    for _ in range(count):
        key = rng.choice(list(ROWS))
        now[key] = rng.choice([v for v in ROWS[key] if v != now[key]])
        changes.append(("late:" if rng.random() < .5 else "") + f"{key}={now[key]}")
    if now["frame_rate"] != "60" and rng.random() < .7:         # most of them end at 60
        changes.append("frame_rate=60")
    return start, changes


def plan(rng, changes):
    """(the program's plan, the pass from which everything must be equal). Two changes may fall on one pass."""
    passes = sorted(rng.choices(range(FIRST, CHANGED), k=len(changes)))
    since = (passes[-1] if passes else CHANGED) + SETTLE
    return " ".join(f"{p} late:graphics.{w[5:]}" if w.startswith("late:") else f"{p} graphics.{w}" for p, w in zip(passes, changes)), since


def marks(text):
    """[(pass, pictures in between, moved corners)] at each `report` of the plan."""
    out, lines = [], text.splitlines()
    for i, line in enumerate(lines):
        if m := re.fullmatch(r"option: pass=(\d+) report", line):
            total = next((t for x in lines[i + 1:] if (t := between_check.TOTAL.fullmatch(x))), None)
            if total is None:
                raise ValueError(f"no counts after the report of pass {m[1]}")
            out.append((int(m[1]), int(total[1]), int(total[2])))
    return out


def judge(name, still, changed, since, sixty):
    """(problems, report line) of two runs, each (rows, marks): `still` had the last choice from the start. `sixty`: that choice is 60 FPS."""
    problems = []
    rows = [[r for r in x[0] if r.clock >= start] for x in (still, changed)
            for start in [next((r.clock for r in still[0] if r.known and r.b >= since), None)] if start is not None]
    if len(rows) != 2 or not rows[0]:
        return [f"{name}: no picture after pass {since}"], f"options {name}: nothing to compare"
    if [r.clock for r in rows[0]] != [r.clock for r in rows[1]]:
        problems.append(f"{name}: other vblanks have a picture")
    what = lambda r: (r.kind, r.a, r.b, r.t, r.reason, r.instead, r.took, r.window)       # noqa: E731
    wrong = [(a, b) for a, b in zip(*rows) if what(a) != what(b)]
    if wrong:
        a, b = wrong[0]
        problems.append(f"{name}: {len(wrong)} of {len(rows[0])} pictures differ from the run that had this choice from the start, the first at vblank {b.clock}: "
                        f"{b.kind} {b.a}..{b.b} t={b.t} {b.window[:8]}, not {a.kind} {a.a}..{a.b} t={a.t} {a.window[:8]}")
    counts = []
    for run in (still, changed):
        if len(run[1]) != 2:
            problems.append(f"{name}: {len(run[1])} reports of the counts, not 2")
            counts.append((0, 0))
        else:
            counts.append(tuple(y - x for x, y in zip(run[1][0][1:], run[1][1][1:])))
    if counts[0] != counts[1]:
        problems.append(f"{name}: {counts[1][0]} pictures in between with {counts[1][1]} moved corners, with this choice from the start {counts[0][0]} with {counts[0][1]}")
    blends = sum(r.kind == "blend" for r in rows[1])
    if sixty and (blends < LEAST or not counts[1][1]):
        problems.append(f"{name}: only {blends} pictures in between with {counts[1][1]} moved corners at 60")
    if not sixty and (blends or counts[1] != (0, 0)):
        problems.append(f"{name}: {blends} pictures in between at 30")
    return problems, (f"options {name}: from pass {since} on {len(rows[1])} pictures, {blends} in between; {counts[1][0]} drawn with {counts[1][1]} moved corners, "
                      f"from the start {counts[0][0]} with {counts[0][1]}; " + (f"{len(problems)} WRONG" if problems else "equal"))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--cases", nargs="*", default=sorted(CASES), choices=sorted(CASES), metavar="NAME")
    ap.add_argument("--random", type=int, default=0)
    ap.add_argument("--changes", type=int, default=12, help="of a random plan")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--out", default="build/pc/framerate-options")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--timeout", type=float, default=3600.0)
    ap.add_argument("--jobs", type=int, default=3)
    a = ap.parse_args(argv)
    todo = {name: CASES[name] for name in a.cases}
    for n in range(a.random):
        todo[f"random-{a.seed}-{n}"] = at_random(random.Random(f"{a.seed}-{n}"), a.changes)
    try:
        out = rf.under_build(ROOT / a.out, "--out")
        out.mkdir(parents=True, exist_ok=True)
        cards = rf.load_cards(MOMENTS, rf.load_moments(MOMENTS))
        card, _, _ = frame_card.ensure(CARD, cards[CARD], ROOT / "build/pc/pc_game", a.cue)
        from test_pc_overlay import build_game
        folder = out / "program"
        folder.mkdir(exist_ok=True)
        program = build_game(folder, (ROOT / "tests/pc_option_changes.c").read_text(), WRAPS)
    except (rf.SetupError, game_run.SetupError, frame_card.SetupError, frame_card.CardError, AssertionError) as e:
        print(f"pc-frame-rate-options: error: {e}", file=sys.stderr)
        return 2
    os.environ.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
    for name in ("DISPLAY", "WAYLAND_DISPLAY"):
        os.environ.pop(name, None)
    runs, plans = [], {}
    for name, (start, changes) in todo.items():
        words, since = plan(random.Random(f"{a.seed}-{name}"), changes)
        final = ends_with(start, changes)
        told = f"{since} report {END - 10} report"
        plans[name] = (since, final)
        print(f"plan    {name}: starts {start}; {words}; equal from {since} to {END}", flush=True)
        runs += [(name, "still", final, told), (name, "changed", {**START, **start}, f"{words} {told}")]

    def play(job):
        name, mode, options, words = job
        folder = out / name / mode
        folder.mkdir(parents=True, exist_ok=True)
        log = rf.checked_destination(folder / "pace.log", "the pace log")
        log.unlink(missing_ok=True)
        args = ["--option", "graphics.renderer=high", *(x for key, value in options.items() for x in ("--option", f"graphics.{key}={value}")), "--pace-log", str(log)]
        # the plan goes in by the environment, which the runs that play at the same time share: a program of its own for each
        own = folder / "game.sh"
        own.write_text(f"#!/bin/sh\nOPTIONS='{words}' exec '{program}' \"$@\"\n")
        own.chmod(0o755)
        run = sp.Run(a, own, out, name, mode, args, [], cards[CARD]["press"], ["--card1", str(card), "--card1-scratch"], END, window=True)
        return run, log

    problems = []
    with ThreadPoolExecutor(a.jobs) as pool:
        played = dict(zip([job[:2] for job in runs], pool.map(play, runs)))
    for name, (since, final) in plans.items():
        got, bad = {}, []
        for mode in ("still", "changed"):
            run, log = played[name, mode]
            print(run.line())
            if not run.ok or "Vulkan stopped" in run.text or "cannot start" in run.text:
                bad.append(f"{run.name}: the run did not end at its frame bound, or not with what it began ({run.msg}; log {run.log})")
                continue
            rows, _, wrong, _ = frp.read(log.read_text(), run.name)
            bad += wrong
            try:
                got[mode] = (rows, marks(run.text))
            except ValueError as e:
                bad.append(f"{run.name}: {e}")
        if len(got) == 2:
            wrong, lines = sp.judge_definition(played[name, "still"][0], played[name, "changed"][0])
            print("\n".join(lines))
            more, line = judge(name, got["still"], got["changed"], since, final["frame_rate"] == "60")
            print(line)
            bad += wrong + more
        problems += bad
    for p in problems:
        print(f"FAIL    {p}")
    print(f"pc-frame-rate-options: {'FAIL' if problems else 'PASS'} {len(plans)} plans: {len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
