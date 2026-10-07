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

Exit status: 0 the trace is written, 1 the run failed, 2 setup error.
"""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import redux_frame as rf  # noqa: E402
import smoke  # noqa: E402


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
            presses = rf.load_presses(args.moments)
            moments = [{"name": "until", "spec": args.until}]
            ok, msg, _, _, _ = rf.run_once(1, moments, args.cue, args.elf, args.exe, args.timeout, out, args.redux, presses=presses,
                                           trace=out / "redux.trace")
            (out / "run1.log").replace(out / "trace-run.log")
            print(msg)
            return 0 if ok else 1
    except (rf.SetupError, smoke.SetupError) as e:
        print(f"redux_frametrace: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_frametrace: stopped by signal {e.signum}", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
