#!/usr/bin/env python3
"""Play R4's jingle, door-XA or stage-BGM state in plain Redux.

Run from the repository: .venv/bin/python tools/pc/r4_play.py
By default the window closes after 1,200 vsyncs (20 game seconds). Start the recorder first.
--headless --unlimited measures headroom; unlimited is unsuitable for recording audio.
All generated files, including Redux's settings and scratch cards, stay under build/.
"""
import argparse
import math
import os
from pathlib import Path
import re
import sys
import tempfile

import redux_libsnd as libsnd

smoke = libsnd.smoke
ROOT = libsnd.ROOT


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--state", default="build/pc/r4-state/pre-jingle.state")
    ap.add_argument("--part", choices=("jingle", "door-xa", "bgm"), default="jingle",
                    help="sound to verify after loading the corresponding prepared state")
    ap.add_argument("--bios", "-bios", default="bin/pcsx-redux/Scph7001.bin", help="BIOS passed to Redux's -bios flag")
    ap.add_argument("--headless", action="store_true")
    ap.add_argument("--unlimited", action="store_true")
    ap.add_argument("--interpreter", action="store_true", help="fallback if dynarec fails")
    ap.add_argument("--frames", type=int, default=1200)
    ap.add_argument("--timeout", type=float, default=120)
    ap.add_argument("--log", default="build/pc/r4-state/playback.log")
    args = ap.parse_args(argv)
    try:
        if not 1200 <= args.frames <= 16000 or not math.isfinite(args.timeout) or args.timeout <= 0:
            raise libsnd.SetupError("--frames must be 1200..16000 and --timeout finite and positive")
        if args.unlimited and not args.headless:
            raise libsnd.SetupError("--unlimited requires --headless (benchmark only)")
        state = libsnd.under_build(ROOT / args.state, "--state")
        log = libsnd.checked_destination(ROOT / args.log, "--log")
        bios = (ROOT / args.bios).resolve()
        cue = ROOT / "build/us/MML.cue"
        script = ROOT / "redux/r4_play.lua"
        for path in (state, bios, cue, script, libsnd.REDUX):
            if not path.is_file():
                raise libsnd.SetupError(f"missing input: {path}")
        if log in (state, cue, bios, libsnd.REDUX, script):
            raise libsnd.SetupError("--log must differ from the playback inputs")
        parent = libsnd.under_build(ROOT / "build/pc/r4-state", "scratch directory")
        parent.mkdir(parents=True, exist_ok=True)
        log.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="play-", dir=parent) as work:
            work = Path(work)
            # Empty local config isolates the user's OpenBIOS preference and saved debugger settings.
            (work / "pcsx.json").write_text("{}\n")
            cmd = ["nice", "-n", "10", "stdbuf", "-oL", "-eL", str(libsnd.REDUX),
                   "-lua_stdout", "-no-debugger", "-no-gdb", "-no-webserver",
                   "-interpreter" if args.interpreter else "-dynarec", "-softgpu", "-bios", str(bios),
                   "-memcard1", str(work / "mc1.mcd"), "-memcard2", str(work / "mc2.mcd"),
                   "-iso", str(cue), "-run", "-dofile", str(script)]
            if args.headless:
                cmd.append("-no-ui")
            env = dict(os.environ, MML_R4_STATE=str(state), MML_R4_FRAMES=str(args.frames),
                       MML_R4_UNLIMITED="1" if args.unlimited else "0", MML_R4_PART=args.part,
                       MML_R4_VERIFY_XA="1" if args.headless and args.part == "door-xa" else "0")
            with smoke.terminate_guard():
                result = smoke.run_group(cmd, cwd=work, env=env, timeout=args.timeout, grace=5, log=work / "redux.log")
            text = (work / "redux.log").read_text(errors="replace")
            libsnd.write_output(log, text, "--log")
        passed = re.findall(rf"^r4-play: PASS frames={args.frames} game_seconds={args.frames / 60:.3f}\s*$", text, re.M)
        marker = {"jingle": "jingle-key", "door-xa": "xa-sector", "bgm": "bgm-key"}[args.part]
        # XA snapshots are headless-only: real-time recording must not restart the SPU thread.
        evidence = (args.part == "door-xa" and not args.headless) or f"r4-play: {marker} " in text
        ok = (result.returncode == 0 and not result.timed_out and not result.exception
              and len(passed) == 1 and evidence and "r4-play: FAIL" not in text)
        print(f"r4-play: {'PASS' if ok else 'FAIL'} wall={result.seconds:.3f}s game={args.frames / 60:.3f}s "
              f"mode={'interpreter' if args.interpreter else 'dynarec'} speed={'unlimited' if args.unlimited else 'real-time'} "
              f"({smoke.bios_text(result.bios)}) log={log}")
        return 0 if ok else 1
    except (libsnd.SetupError, smoke.SetupError, OSError) as e:
        print(f"r4-play: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        return 128 + e.signum


if __name__ == "__main__":
    raise SystemExit(main())
