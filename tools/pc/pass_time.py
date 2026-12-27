#!/usr/bin/env python3
"""How long the Vulkan renderer works for one picture of the running game, the test screen's share left out (m7-speed4x20a;
docs/design-2.0/renderer-plan.md, "Where the time of a picture goes").

    .venv/bin/python tools/mjs/run.py REV --gpu ... -- bash -c 'make && make pc-vk-sdk && make pc-vk-passtime'
    tools/pc/gpu_run.py -- .venv/bin/python tools/pc/pass_time.py [--scale N ...] [--passes N] [--fullscreen] [--fsr] [--selftest]
    tools/pc/gpu_run.py --desktop -- .venv/bin/python tools/pc/pass_time.py --desktop [the same options]

One run of the game per scale (default 4) in a window from power-on: title, opening film, New Game and the first fights
(config/pc_play_area2.press), 47 s for the 1,400 passes. The finished picture is not handed to the window (MML_VK_HANDOVER=0), because
that is the only step whose time belongs to the window system. Judged per picture, from `pc_game --perf-log`:

  work  processor time of the game's thread + the card's own time for the renderer and the presenter, without the copy of each shown
        picture that only these runs make (test_copy). No other program's load is in it.
  idle  what is left of the time between two pictures beside work, that copy and the wait for the next 1/60 s: sleeping, or waiting for
        nobody knows what. A busy machine lengthens it now and then, so only its median counts.

A picture that costs more than LIMITS fails the run; so does a clock that has lost a step, a missing row, or a run that is not whole.
Above scale 4 the figures are printed and only the median of idle is judged: that scale is as fast as the card allows.

--desktop: what a player's desktop would give: the picture IS handed over, to a compositor that draws on the same card. Judged as above, and
the pace as well (at 4x and below): the mean time between two pictures must be that of 60 a second.

--selftest: a run each with a slowdown planted in processor time, in the card's time and as sleep (MML_VK_SLOW); each must be refused for
its own reason. Exit status: 0 pass, 1 too slow or no whole run, 2 set-up."""
import argparse
import csv
import os
import re
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/pc"))
import game_run  # noqa: E402
import gpu_run  # noqa: E402
import perf_report  # noqa: E402

FRAME_MS = 1000 / 60
LIMITS = {"work p95": 12.0, "work max": FRAME_MS, "idle p50": 3.0}      # ms; at 4x and below, on the slower card of the two (RTX 2080)
PACE = "pace"
PACE_LIMIT = FRAME_MS * 1.01                                            # --desktop: mean ms between two pictures
JUDGED_SCALE = 4
PLANTS = {"cpu:12": "work p95", "card:400": "work p95", "wait:8": "idle p50"}  # and the limit that must catch it (on an RTX 5080 card:200 gives a p95 of 11.2 ms, just under it)
NO_HANDOVER_NS = 200_000    # leaving the hand-over out takes 2 to 5 us, some 20 after a pause, now and then 2 ms in the driver; a window system takes 900 or more
HANDOVER_NS = 20_000        # --desktop: less than this in any picture is no hand-over
DESKTOP_PLANTS = {"wait:20": PACE}
FULLSCREEN_WITHIN = 60  # a desktop answers the wish for full screen after the window is there: so many pictures may still have the window's own size
COLUMNS = (*perf_report.FIELDS, *perf_report.STEPS)


class Problem(Exception):
    pass


def read_rows(path):
    """The rows of a --perf-log with the renderer's steps; the first has no time before it and is left out."""
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        if tuple(reader.fieldnames or ()) != COLUMNS:
            raise Problem(f"{path}: not the columns of --perf-log with the renderer's steps")
        rows = []
        for n, raw in enumerate(reader, 2):
            try:
                if None in raw:
                    raise ValueError("too many fields")
                rows.append({k: int(v) for k, v in raw.items()})
            except (TypeError, ValueError) as e:
                raise Problem(f"{path} line {n}: {e}") from None
    if not rows:
        raise Problem(f"{path}: no rows")
    if [r["vblank"] for r in rows] != list(range(rows[0]["vblank"], rows[0]["vblank"] + len(rows))):
        raise Problem(f"{path}: a row is missing or out of order")
    return rows[1:]


def test_copy(r):
    """ns of the card for the copy of the shown picture that --dump-shown alone asks for (present.c's only copy to memory, a part of
    show_card_ns); a press script needs that switch, no player has it. read_card_ns also holds the renderer's own copies back, which are
    a part of draw_card_ns: what is left without all of that is at most the test's copy, so nothing of ours is ever taken out with it."""
    return max(0, r["read_card_ns"] - r["draw_card_ns"])


def work(r):
    return (r["thread_cpu_ns"] + r["draw_card_ns"] + r["show_card_ns"] - test_copy(r)) / 1e6


def idle(r):
    return (r["interval_ns"] - r["wait_ns"] - r["acquire_ns"] - r["handover_ns"] - test_copy(r)) / 1e6 - work(r)


def quantile(values, p):
    values = sorted(values)
    return values[max(0, -(-len(values) * p // 100) - 1)]


def figures(rows):
    return {f"{name} {what}": quantile(map(of, rows), p) for name, of in (("work", work), ("idle", idle))
            for what, p in (("p50", 50), ("p95", 95), ("max", 100))}


def pace(rows):
    return sum(r["interval_ns"] for r in rows) / len(rows) / 1e6


def judge(rows, scale, passes, window, desktop=False, before=None):
    """The problems of one run. `passes`, `window` and `before` (the window's size until a desktop has made it full screen; only the first
    pictures may have it, and they are judged like all others) come from the caller's own request, never from the log."""
    problems = []
    if rows and rows[-1]["pass"] < passes - 1:
        problems.append(f"the log ends at pass {rows[-1]['pass']} of {passes}")
    if len(rows) < passes:
        problems.append(f"{len(rows)} pictures for {passes} passes")
    drawn = [r for r in rows if r["draw_card_ns"] > 0]      # the game draws every second picture; the films are not drawn by the renderer
    if len(drawn) * 5 < len(rows) or not any(r["copies"] for r in rows):
        problems.append(f"only {len(drawn)} of {len(rows)} pictures were drawn by the Vulkan renderer")
    if any(r["lost"] for r in rows) or any(r["show_card_ns"] == 0 for r in rows if r["submits"]):
        problems.append("the card's clock lost steps")
    if any(test_copy(r) > r["show_card_ns"] for r in rows):
        problems.append("the card's times do not add up: more copied back than all its work")
    sizes = [(r["window_w"], r["window_h"]) for r in rows]
    early = next((n for n, size in enumerate(sizes) if size != before), len(sizes)) if before else 0
    if early > FULLSCREEN_WITHIN or any(size != window for size in sizes[early:]):
        problems.append(f"not every picture was {window[0]}x{window[1]}: {sorted(set(sizes))[:4]}" + (f", {early} pictures before full screen" if before else ""))
    if not desktop and rows and quantile([r["handover_ns"] for r in rows], 90) > NO_HANDOVER_NS:
        problems.append("a picture was handed to a window: its time is in the figures")
    if desktop and any(r["handover_ns"] < HANDOVER_NS for r in rows if r["submits"]):
        problems.append("a picture was not handed to the desktop")
    if not rows:
        return problems
    got = figures(rows)
    for name, limit in LIMITS.items():
        if (scale <= JUDGED_SCALE or name.startswith("idle")) and got[name] > limit:
            problems.append(f"{name} is {got[name]:.1f} ms, more than {limit:.1f}")
    if desktop and scale <= JUDGED_SCALE and pace(rows) > PACE_LIMIT:
        problems.append(f"{PACE} is {pace(rows):.2f} ms between two pictures, more than {PACE_LIMIT:.2f}")
    return problems


def describe(rows):
    got = figures(rows)
    lines = ["  " + ", ".join(f"{k} {v:.2f}" for k, v in got.items()) + " ms"]
    steps = ("game_cpu_ns", "thread_cpu_ns", "draw_wait_ns", "draw_card_ns", "copy_card_ns", "read_card_ns", "blit_card_ns", "show_wait_ns", "show_card_ns", "submit_ns", "handover_ns")
    lines.append(f"  mean: interval {pace(rows):.2f}, " + ", ".join(f"{k[:-3]} {sum(r[k] for r in rows) / len(rows) / 1e6:.2f}" for k in steps) + f", test_copy {sum(map(test_copy, rows)) / len(rows) / 1e6:.2f} ms; hand-over p90 {quantile([r['handover_ns'] for r in rows], 90) / 1000:.0f} us")
    lines.append("  slowest: " + ", ".join(f"pass {r['pass']} (vblank {r['vblank']}) {work(r):.1f} ms = {r['thread_cpu_ns'] / 1e6:.1f} + card {r['draw_card_ns'] / 1e6:.1f} (read {r['read_card_ns'] / 1e6:.1f}) + {r['show_card_ns'] / 1e6:.1f} - {test_copy(r) / 1e6:.1f}, interval {r['interval_ns'] / 1e6:.1f}" for r in sorted(rows, key=work)[:-6:-1]))
    return "\n".join(lines)


def window_of(scale, fullscreen):
    return (3840, 2160) if fullscreen else (320 * scale, 240 * scale)


def run(a, scale, passes, plant=None):
    """(problems, rows) of one run of the game."""
    out = ROOT / "build/pc/perf"
    out.mkdir(parents=True, exist_ok=True)
    name = f"pass-time-{scale}x{'-desktop' if a.desktop else ''}{'-full' if a.fullscreen else ''}{'-fsr' if a.fsr else ''}{'-' + plant.replace(':', '') if plant else ''}"
    table = out / f"{name}.csv"
    table.unlink(missing_ok=True)
    args = ["--window", *(["--fullscreen"] if a.fullscreen else []), "--dump-shown", "--renderer", "vulkan", "--scale", str(scale), "--no-audio",
            *(["--option", "graphics.upscaler=fsr1"] if a.fsr else []), "--frames", str(passes), "--perf-log", str(table), "--no-card1",
            "--press-file", str(ROOT / a.press_file), *game_run.disc_args(a.cue, [])]
    os.environ.pop("MML_VK_HANDOVER", None)
    if not a.desktop:
        os.environ["MML_VK_HANDOVER"] = "0"
    os.environ.pop("MML_VK_SLOW", None)
    if plant:
        os.environ["MML_VK_SLOW"] = plant
    began = time.monotonic()
    ok, message = game_run.run(ROOT / "build/pc/pc_game", 60 + passes / 10 + (180 if plant else 0), out / f"{name}.log", args)
    text = (out / f"{name}.log").read_text(errors="replace")
    print(f"{name}: {message} ({time.monotonic() - began:.0f} s)", flush=True)
    if not ok or f"frames {passes} reached" not in message:
        return [f"no whole run: {message}"], []
    problems = []
    if not re.search(r"renderer=vulkan .*fallbacks=0\b", text):
        problems.append("the run did not end on the Vulkan renderer")
    if ("MML_VK_HANDOVER=0:" in text) == a.desktop:
        problems.append("the hand-over was left out on a desktop" if a.desktop else "the program did not leave the hand-over out")
    if ("MML_VK_SLOW=" in text) != bool(plant):
        problems.append("a slowdown is planted that nobody asked for" if not plant else "the planted slowdown did not start")
    rows = read_rows(table)
    print(describe(rows), flush=True)
    return problems + judge(rows, scale, passes, window_of(scale, a.fullscreen), a.desktop,
                            window_of(scale, False) if a.desktop and a.fullscreen else None), rows


def selftest(a):
    wrong = []
    for plant, must in (DESKTOP_PLANTS if a.desktop else PLANTS).items():
        problems, _ = run(a, JUDGED_SCALE, a.plant_passes, plant)
        right = bool(problems) and all(any(p.startswith(n) for n in (*LIMITS, PACE)) for p in problems) and any(p.startswith(must) for p in problems)
        print(f"  planted {plant}: {'refused, as it must be' if right else 'WRONG'}: {'; '.join(problems) or 'no problem found'}", flush=True)
        if not right:
            wrong.append(f"the planted {plant} was not found by {must}")
    return wrong


def main(argv=None):
    ap = argparse.ArgumentParser(description="The work of the Vulkan renderer for one picture of the running game, without the test screen's share.")
    ap.add_argument("--scale", type=int, nargs="+", default=[JUDGED_SCALE])
    ap.add_argument("--passes", type=int, default=1400)
    ap.add_argument("--plant-passes", type=int, default=600, help="passes of each run of --selftest")
    ap.add_argument("--press-file", default="config/pc_play_area2.press")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--fullscreen", action="store_true")
    ap.add_argument("--fsr", action="store_true")
    ap.add_argument("--desktop", action="store_true")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args(argv)
    if gpu_run.CARD not in os.environ:
        print("pass-time: error: only under tools/pc/gpu_run.py (docs/mjs.md, \"GPU jobs\"): no other run names its card", file=sys.stderr)
        return 2
    if a.desktop != (gpu_run.DESKTOP in os.environ):
        print("pass-time: error: --desktop goes with gpu_run.py --desktop, and neither without the other", file=sys.stderr)
        return 2
    wrong = []
    try:
        for scale in a.scale:
            problems, _ = run(a, scale, a.passes)
            wrong += [f"{scale}x: {p}" for p in problems]
        if a.selftest:
            wrong += selftest(a)
    except (Problem, OSError) as e:
        wrong.append(str(e))
    print(f"pass-time: {'FAIL ' + '; '.join(wrong) if wrong else 'PASS'} ({os.environ[gpu_run.CARD]})")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
