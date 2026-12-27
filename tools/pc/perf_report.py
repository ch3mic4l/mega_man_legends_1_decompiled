#!/usr/bin/env python3
"""Summarize pc_game --perf-log CSV, optionally restricted to passes/stage/window.

Times are milliseconds, queue depths are 44,100 Hz stereo frames. Percentiles
use nearest rank. The first log row (no preceding interval) is excluded.
"""
import argparse
import csv
import json
import math
import sys
from pathlib import Path

TIMES = ("interval_ns", "game_cpu_ns", "thread_cpu_ns", "render_present_ns", "wait_ns")
COUNTERS = ("underruns", "stalls", "dropped")
FIELDS = ("vblank", "pass", "stage", "window", *TIMES, "queued_frames", "device", *COUNTERS)
FIELDS = (*FIELDS, "reanchors")
# the Vulkan renderer's steps (src/pc/gpu/vk/vk_clock.h): wall times of this thread, "card" the graphics card's own; all 0 without it
STEP_TIMES = ("draw_wait_ns", "draw_card_ns", "copy_card_ns", "read_card_ns", "blit_card_ns", "show_wait_ns", "show_card_ns", "submit_ns",
              "acquire_ns", "handover_ns")
STEPS = (*STEP_TIMES, "submits", "copies", "reads", "lost", "window_w", "window_h")


def quantiles(values, scale=1):
    values = sorted(values)
    return {name: values[max(0, math.ceil(len(values) * q) - 1)] / scale
            for name, q in (("p50", .5), ("p95", .95), ("p99", .99), ("max", 1))}


def summarize(path, first=0, last=None, stage=None, window=None):
    selected, previous, increments = [], None, dict.fromkeys(COUNTERS, 0)
    with Path(path).open(newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames not in (list(FIELDS), list(FIELDS[:-1]), [*FIELDS, *STEPS]):
            raise ValueError("unexpected perf CSV header")
        fields = (*FIELDS, *STEPS) if "handover_ns" in reader.fieldnames else FIELDS
        has_reanchors = "reanchors" in reader.fieldnames
        counters = (*COUNTERS, "reanchors") if has_reanchors else COUNTERS
        increments = dict.fromkeys(counters, 0)
        for line, raw in enumerate(reader, 2):
            try:
                row = {key: int(raw.get(key, 0)) for key in fields}
            except (ValueError, TypeError) as e:
                raise ValueError(f"line {line}: invalid integer") from e
            if any(row[key] < 0 for key in fields if key != "stage"):
                raise ValueError(f"line {line}: negative measurement")
            if previous is not None and (row["vblank"] <= previous["vblank"] or
                                        any(row[k] < previous[k] for k in counters)):
                raise ValueError(f"line {line}: counter went backwards")
            if (previous is not None and first <= row["pass"] and (last is None or row["pass"] <= last)
                    and (stage is None or row["stage"] == stage) and (window is None or row["window"] == window)):
                selected.append(row)
                for key in counters:
                    increments[key] += row[key] - previous[key]
            previous = row
    if not selected:
        raise ValueError("no measured intervals selected")
    intervals = [r["interval_ns"] for r in selected]
    mean_ns = sum(intervals) / len(intervals)
    return {"file": str(path), "frames": len(selected),
            "passes": [selected[0]["pass"], selected[-1]["pass"]],
            "target_ms": 1000 / 60,
            "ms": {key[:-3]: quantiles([r[key] for r in selected], 1e6) for key in (*TIMES, *(STEP_TIMES if len(fields) > len(FIELDS) else ()))},
            "queue_frames": quantiles([r["queued_frames"] for r in selected]),
            "cadence": {"mean_hz": 1e9 / mean_ns if mean_ns else 0,
                        "mean_ms": mean_ns / 1e6, "min_ms": min(intervals) / 1e6,
                        "below_15ms": sum(t < 15000000 for t in intervals),
                        "reanchors": increments.get("reanchors")},
            "queue_drift_frames": selected[-1]["queued_frames"] - selected[0]["queued_frames"],
            "device_frames": sum(r["device"] != 0 for r in selected),
            "events": increments, "cumulative_end": {k: selected[-1][k] for k in counters}}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("csv", type=Path, nargs="+")
    ap.add_argument("--first", type=int, default=0, help="first pass, inclusive")
    ap.add_argument("--last", type=int, help="last pass, inclusive")
    ap.add_argument("--stage", type=int)
    ap.add_argument("--window", type=lambda s: int(s, 0), help="overlay ID, decimal or 0x...")
    args = ap.parse_args(argv)
    if args.first < 0 or (args.last is not None and args.last < args.first):
        ap.error("need 0 <= first <= last")
    try:
        results = [summarize(p, args.first, args.last, args.stage, args.window) for p in args.csv]
    except (OSError, ValueError) as e:
        print(f"perf-report: {e}", file=sys.stderr)
        return 2
    print(json.dumps(results, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
