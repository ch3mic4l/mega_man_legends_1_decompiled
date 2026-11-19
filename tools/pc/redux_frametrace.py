#!/usr/bin/env python3
"""The Redux side of the buffer-phase comparison: the game's frame loop pass by pass (docs/pc-port.md, "Buffer phase"; M7 m7-bufphase).

    .venv/bin/python tools/pc/redux_frametrace.py --until cd:12+960 [--moments FILE] [--out build/pc/bufphase] [--timeout S]

One boot of the disc in PCSX-Redux (`tools/pc/redux_frame.run_once`: headless, `-interpreter -softgpu`, no pad input of the smoke's own; the
`press:` list of the moments file is pressed by the probe at game events, as `make pc-frame` does) with `redux/frame_probe.lua`'s pass
trace on (MML_FRAME_TRACE): per loop top the pass, the CD request count and tops since, the smoke's vsync count, the display buffer index,
the pass counter, `Game_stage` and the window word, and per entry of `Cd_request_finish`, `VSync`, `DrawSync`, `PutDispEnv` and `DrawOTag`
one line with the vsync count (and the call's mode). The run ends at `--until`, a moment (`pass:P` / `cd:N+K`). Writes `<out>/redux.trace`
(and `<out>/trace-run.log`, the probe's state-word log); everything under build/. The PC's side of the same trace is
`tools/pc/frametrace_gdb.py` (same line formats). One run is made (about 3 minutes to cd:12+30 here): the premise that Redux is
deterministic at these moments is `make pc-frame`'s two-run rule.

The result is judged like `make pc-frame`'s reference: the probe's log must parse and validate for the stopping moment and the presses
(`redux_frame.validate_log`: the `end` line, no probe error, every press down once), and the trace must be whole
(`redux_frame.validate_trace`: its completion marker with the counters of every line, the passes in order through the stopping moment, each
pass's `cd=` the number of `C` lines before it); a trace that is missing, cut off, unwritten or error-bearing is exit 1 (the files are kept).
Both outputs are checked before Redux starts (`under_build`, no link, a plain file with one hard link) and published all or nothing.

Exit status: 0 the trace is written and whole, 1 the run failed or its evidence is not whole, 2 setup error.
"""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import redux_frame as rf  # noqa: E402
import smoke  # noqa: E402


def evidence_problems(log_text, trace_path, moments, presses):
    """[problem, ...]: the probe's log (`rf.parse_log`/`rf.validate_log` for the moment and the presses) and the trace file at `trace_path`
    (`rf.validate_trace` through the stopping moment) as a clean, finished measurement; empty = fine."""
    try:
        log = rf.parse_log(log_text)
    except ValueError as e:
        return [f"the probe log does not parse: {e}"]
    out = rf.validate_log(log, moments, presses, require_all_presses=True)
    try:
        text = Path(trace_path).read_text(errors="replace")
    except OSError as e:
        return [*out, f"the trace cannot be read: {e.strerror or e}"]
    stop = log["moments"][0] if log["moments"] else None
    return [*out, *rf.validate_trace(text, stop=stop, min_pass=stop["pass"] if stop else 0)]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--until", required=True, help="the moment that ends the run (pass:P or cd:N+K)")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE), help="the file whose `press:` list is pressed (default config/pc_frame_moments.yaml)")
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--exe", default=str(ROOT / "build/us/ROCK_NEO.EXE"))
    ap.add_argument("--timeout", type=float, default=3600.0, help="wall-clock seconds for the run")
    ap.add_argument("--out", default=str(ROOT / "build/pc/bufphase"), help="under build/")
    ap.add_argument("--redux", default=str(rf.REDUX))
    args = ap.parse_args(argv)
    if not rf.valid_spec(args.until):
        print(f"redux_frametrace: --until {args.until!r} is not pass:P or cd:N+K", file=sys.stderr)
        return 2
    try:
        with smoke.terminate_guard():
            out = rf.under_build(args.out, "--out")
            trace_path = rf.checked_destination(out / "redux.trace", "the pass trace")
            run_log = rf.checked_destination(out / "trace-run.log", "the trace run log")
            presses = rf.load_presses(args.moments)
            moments = [{"name": "until", "spec": args.until}]
            ok, msg, log_text, _, _ = rf.run_once(1, moments, args.cue, args.elf, args.exe, args.timeout, out, args.redux, presses=presses,
                                                  trace=trace_path)
            rf.publish_bytes(run_log, log_text.encode(), "the trace run log")
            print(msg)
            if not ok:
                return 1
            problems = evidence_problems(log_text, trace_path, moments, presses)
            for problem in problems:
                print(f"redux_frametrace: {problem}")
            if problems:
                print(f"redux_frametrace: FAIL ({len(problems)} problem(s) with the evidence; the files are kept in {out})")
                return 1
            return 0
    except (rf.SetupError, smoke.SetupError) as e:
        print(f"redux_frametrace: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_frametrace: stopped by signal {e.signum}", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
