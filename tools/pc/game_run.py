#!/usr/bin/env python3
"""Runs `build/pc/pc_game` and says where it stopped (`make pc-game`; docs/pc-port.md, "Closure", "How to read a stop line").

    .venv/bin/python tools/pc/game_run.py [--program build/pc/pc_game] [--timeout 20] [--log build/pc/pc_game.log] [-- ARG ...]

While most of main is asm, the game program ends in the first stub the closure generated: `pc_missing_func: <name> (...)` for a game function
that is not C yet, `pc_missing_lib: <name> (...)` for a Psy-Q library call without an HLE, then an abort (SIGABRT). That is the expected
way for a run to end today and the progress meter of the decomp lane. The program runs in a process group of its own with the core dump
off (the distribution's crash handler takes a second per abort), under a wall-clock timeout; its output (both streams) goes to the log
(under build/), and `tools/pc/closure.py --report --log FILE` reads it.

Result, one line:
  `pc-game: stopped at <stop line>`          SIGABRT after exactly one pc_missing_* line and nothing but that stub's own
                                             `thread:`/`from:` lines: exit 0
  `pc-game: exited with status 0`            the program returned: exit 0
  `pc-game: FAIL (...)`                      anything else: an abort with another message (`ps1: ...`, a runtime contract, also one after
                                             a stop line), a second stop line (a returning stub), another signal, another exit status,
                                             no stop line, or a hang past the timeout: exit 1
`MML_PC_MISSING` is forced to `abort` for the child. A timeout, and SIGINT/SIGTERM/SIGHUP to this script, stop the program's whole
process group (SIGTERM, SIGKILL 2 s later, also when the leader exited) and end with 128+n.
Exit 2: setup error (no program, an unusable log path). The log must be under build/ and not a symlink.
"""
import argparse
import os
import re
import resource
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import smoke  # noqa: E402  (its group cleanup and signal guard)

STOP_RE = re.compile(r"^pc_missing_(?:func|lib): ")
FATAL_RE = re.compile(r"^(ps1: .*)$", re.M)
# what an aborting stub prints after its stop line (src/pc/runtime/missing.c, `where`): the thread and the frames, indented
CONTINUATION = ("  thread:", "  from:")


def classify(returncode, output):
    """(ok, one-line message) for a finished run: `returncode` as subprocess reports it (negative: a signal), `output` its text.
    A stop is an abort whose output holds exactly one `pc_missing_*` line followed by nothing but that stub's own `thread:`/`from:` lines:
    a second stop line is the survey mode's (a stub that returned; this check forces the aborting mode), and any other text after it
    (`ps1: ...`, an assertion) means the abort was not the stub's."""
    lines = output.splitlines()
    stops = [i for i, l in enumerate(lines) if STOP_RE.match(l)]
    if returncode == -signal.SIGABRT and stops:
        if len(stops) > 1:
            return False, f"pc-game: FAIL (SIGABRT after {len(stops)} stop lines: a stub returned (survey mode?); last: {lines[stops[-1]]})"
        after = [l for l in lines[stops[0] + 1:] if l.strip() and not l.startswith(CONTINUATION)]
        if after:
            return False, f"pc-game: FAIL (SIGABRT, but not the stub's: after {lines[stops[0]].split(' (')[0]} came: {after[-1]})"
        return True, f"pc-game: stopped at {lines[stops[0]]}"
    if returncode == 0:
        return True, "pc-game: exited with status 0"
    if returncode < 0:
        name = signal.Signals(-returncode).name if -returncode in signal.Signals._value2member_map_ else str(-returncode)
        fatal = FATAL_RE.findall(output)
        why = f"killed by {name}" + (f"; last message: {fatal[-1]}" if fatal else "; no stop line")
        return False, f"pc-game: FAIL ({why})"
    return False, f"pc-game: FAIL (exit status {returncode})"


def run(program, timeout, log, extra, grace=2.0, poll=0.05):
    """Runs the program; returns (ok, message). `MML_PC_MISSING` is forced to the aborting mode (this is a check: the survey mode is for
    `MML_PC_MISSING=log` by hand). The program leads a process group; on a timeout, on a normal exit and when SIGINT/SIGTERM/SIGHUP
    reaches this script, the whole group gets SIGTERM and what is left `grace` seconds later SIGKILL (`smoke.kill_group`), whatever the
    leader did, and the leader is reaped; an interruption then raises `smoke.Terminated`."""
    def child():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    env = {**os.environ, "MML_PC_MISSING": "abort"}
    timed_out = False
    with open(log, "wb") as out, smoke.terminate_guard() as guard:
        guard.check()
        proc = subprocess.Popen([str(program), *extra], stdout=out, stderr=subprocess.STDOUT, env=env, preexec_fn=child,
                                start_new_session=True)
        t0 = time.monotonic()
        code = None
        try:
            while True:
                guard.check()
                code = proc.poll()
                if code is not None:
                    break
                if time.monotonic() - t0 >= timeout:
                    timed_out = True
                    break
                time.sleep(poll)
        finally:
            smoke.kill_group(proc.pid, grace, sig=signal.SIGTERM)       # also after an exit: a descendant must not outlive the run
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                pass
        guard.check()
    if timed_out:
        return False, f"pc-game: FAIL (no exit within {timeout:g} s: hang)"
    return classify(code, Path(log).read_text(errors="replace"))


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run pc_game and print where it stopped.")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--timeout", type=float, default=20.0, help="wall-clock seconds (default 20)")
    ap.add_argument("--log", default="build/pc/pc_game.log", help="its output (must be under build/)")
    ap.add_argument("args", nargs="*", help="arguments for the program (after --)")
    a = ap.parse_args(argv)
    program, log = (ROOT / a.program), (ROOT / a.log).resolve()
    if not program.is_file():
        print(f"pc-game: error: {a.program} not found: run `make pc-game` (or `make pc`)", file=sys.stderr)
        return 2
    build = (ROOT / "build").resolve()
    if build not in log.parents or (ROOT / a.log).is_symlink():
        print(f"pc-game: error: the log must be a file under build/ and not a symlink: {a.log}", file=sys.stderr)
        return 2
    log.parent.mkdir(parents=True, exist_ok=True)
    try:
        ok, msg = run(program, a.timeout, log, a.args)
    except smoke.Terminated as e:
        print(f"pc-game: interrupted by {signal.Signals(e.signum).name}: the program's process group was stopped", file=sys.stderr)
        return 128 + e.signum
    print(msg)
    print(f"pc-game: output in {log.relative_to(ROOT)}; `closure.py --report --log {log.relative_to(ROOT)}` for the rung view")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
