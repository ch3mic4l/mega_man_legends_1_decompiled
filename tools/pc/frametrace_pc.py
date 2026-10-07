#!/usr/bin/env python3
"""The PC side of the buffer-phase trace, run under supervision (docs/pc-port.md, "Buffer phase"; M7 m7-bufphase).

    .venv/bin/python tools/pc/frametrace_pc.py --frames N [--moments FILE] [--out build/pc/bufphase] [--name pc.trace]
                                              [--timeout S] [--program build/pc/pc_game] [--cue disks/us/MML.cue] [--gdb gdb]

Runs `gdb -batch -nx -x tools/pc/frametrace_gdb.py --args build/pc/pc_game ... --frames N` (the `press:` list of the moments file, the
disc image and the EXE's SHA-1 as `tools/pc/game_run.py` passes them, card 1 a scratch card of `build/pc/cards/pc_frametrace.mcd`:
nothing of the user's is touched) in a process group of its own with the core dump off and a wall-clock timeout (`--timeout`, default 600
s; the program runs at about 1,000 passes a second under gdb). On a timeout, on a normal exit, and when SIGINT/SIGTERM/SIGHUP reaches this
script, the whole group (gdb and its program) gets SIGTERM and what is left `--grace` seconds later SIGKILL (`smoke.kill_group`); an
interruption then ends with exit 128 + the signal. The trace written so far is kept (published as `<out>/<name>`, and gdb's own output
as `<out>/<name>.log`) whatever happens, so a stalled run leaves its partial trace and a failure status.

Output safety (the rules of `redux_frame`'s): `--out` and both files are checked before anything starts (under build/ by their own
spelling: no `..`, no symbolic link among the components, the final file not a link and, if it exists, a plain file with one hard link; an
outside or linked path is exit 2 and nothing is created). gdb never opens a path of its own: this script creates the trace as a fresh
exclusive file in a private scratch directory under `build/pc/frame-work` and hands gdb the open descriptor (`TRACE_FD`) and the file's path (`TRACE_PATH`; the
gdb script refuses to run unless the descriptor is that file, under build/ with no link), then publishes it to the checked destination all or nothing (fsync, rename).

The run passes only when gdb exits 0 after the program's own `pc_game: frames N reached`, and the trace is whole
(`redux_frame.validate_trace`: its completion marker with the counters of every line, the passes 1, 2, ... in order up to at least N,
each pass's `cd=` the number of `C` lines before it). Last line `frametrace-pc: PASS (...)` / `frametrace-pc: FAIL (...)`.

Exit status: 0 the trace is whole, 1 the run failed (timeout, a bad exit, an incomplete trace; the partial files are kept), 2 setup error,
128 + n a terminating signal.
"""
import argparse
import os
import re
import resource
import signal
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import game_run  # noqa: E402
import redux_frame as rf  # noqa: E402
import smoke  # noqa: E402

SetupError = rf.SetupError
SCRIPT = ROOT / "tools" / "pc" / "frametrace_gdb.py"
DEFAULT_OUT = ROOT / "build" / "pc" / "bufphase"
NAME_RE = re.compile(r"[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")
CARD_NAME = "pc_frametrace"


def command(gdb, program, frames, cue, presses):
    """gdb's command line: the script, then the program with the arguments `game_run` gives a run (the disc, the EXE's SHA-1, a scratch
    card 1), the presses and the frame bound."""
    return [gdb, "-batch", "-nx", "-x", str(SCRIPT), "--args", str(program), *game_run.disc_args(cue, []),
            *game_run.card_args([], CARD_NAME), *rf.press_args(presses), "--frames", str(frames)]


def supervise(cmd, env, fd, log_path, timeout, grace=2.0, poll=0.05):
    """Runs `cmd` as the leader of a process group with `fd` inherited, its output in `log_path`; returns (exit code or None, timed out).
    The group is stopped on a timeout, on an exit and on a terminating signal (`smoke.Terminated` is raised after the cleanup)."""
    def child():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    timed_out = False
    code = None
    with open(log_path, "wb") as out, smoke.terminate_guard() as guard:
        guard.check()
        proc = subprocess.Popen(cmd, stdout=out, stderr=subprocess.STDOUT, env=env, preexec_fn=child, pass_fds=(fd,),
                                start_new_session=True)
        t0 = time.monotonic()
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
            smoke.kill_group(proc.pid, grace, sig=signal.SIGTERM)     # also after an exit: a descendant must not outlive the run
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                pass
        guard.check()
    return code, timed_out


def judge(code, timed_out, log_text, trace_text, frames, timeout):
    """[problem, ...]: why the run is not a whole trace of `frames` passes (empty = pass)."""
    out = []
    if timed_out:
        out.append(f"no exit within {timeout:g} s: stopped (hang or too slow)")
    elif code != 0:
        out.append(f"gdb exited with status {code}")
    elif f"pc_game: frames {frames} reached" not in log_text:
        out.append(f"the program did not end by its frame bound (no `pc_game: frames {frames} reached` line in the log)")
    out += rf.validate_trace(trace_text, min_pass=frames)
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--frames", type=int, required=True, help="end the run after this many passes of the game's frame loop")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE), help="the file whose `press:` list is pressed (default config/pc_frame_moments.yaml)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="under build/")
    ap.add_argument("--name", default="pc.trace", help="the trace's file name in --out (the gdb output is <name>.log)")
    ap.add_argument("--timeout", type=float, default=600.0, help="wall-clock seconds for the run (default 600)")
    ap.add_argument("--grace", type=float, default=2.0, help="seconds between SIGTERM and SIGKILL of the group")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--gdb", default="gdb")
    a = ap.parse_args(argv)
    if a.frames < 1:
        print("frametrace-pc: error: --frames must be at least 1", file=sys.stderr)
        return 2
    work = None
    try:
        if not NAME_RE.match(a.name):
            raise SetupError(f"--name {a.name!r} is not a plain file name")
        out = rf.under_build(a.out, "--out")
        trace_path = rf.checked_destination(out / a.name, "the trace")
        log_path = rf.checked_destination(out / f"{a.name}.log", "the gdb log")
        program = ROOT / a.program
        if not program.is_file():
            raise SetupError(f"{a.program} not found: run `make pc-game`")
        if shutil.which(a.gdb) is None:
            raise SetupError(f"no debugger {a.gdb!r} on the PATH")
        presses = rf.load_presses(a.moments)
        cmd = command(a.gdb, program, a.frames, a.cue, presses)
        parent = rf.under_build(rf.SCRATCH_PARENT, "the scratch directory")
        try:
            out.mkdir(parents=True, exist_ok=True)
            parent.mkdir(parents=True, exist_ok=True)
            work = Path(tempfile.mkdtemp(prefix="mml-frametrace-", dir=parent))
        except OSError as e:
            raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    except SetupError as e:
        print(f"frametrace-pc: setup error: {e}", file=sys.stderr)
        return 2
    except game_run.SetupError as e:
        print(f"frametrace-pc: {e}" if str(e).startswith("skipped") else f"frametrace-pc: setup error: {e}", file=sys.stderr)
        return 2
    scratch_trace, scratch_log = work / "trace", work / "gdb.log"
    fd = os.open(scratch_trace, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
    code = timed_out = interrupted = publish_error = None
    try:
        env = dict(os.environ, MML_PC_MISSING="abort", TRACE_FD=str(fd), TRACE_PATH=str(scratch_trace))
        env.pop("TRACE_OUT", None)
        try:
            code, timed_out = supervise(cmd, env, fd, scratch_log, a.timeout, a.grace)
        except smoke.Terminated as e:
            interrupted = e
    finally:
        os.close(fd)
        try:                                  # the partial files are kept whatever happened
            rf.publish_bytes(trace_path, scratch_trace.read_bytes(), "the trace")
            rf.publish_bytes(log_path, scratch_log.read_bytes() if scratch_log.is_file() else b"", "the gdb log")
        except (SetupError, OSError) as e:
            publish_error = e
        shutil.rmtree(work, ignore_errors=True)
    if publish_error is not None:
        print(f"frametrace-pc: setup error: {publish_error}", file=sys.stderr)
    if interrupted is not None:
        print(f"frametrace-pc: stopped by signal {interrupted.signum}: the process group was stopped, the partial trace is {trace_path}")
        return 128 + interrupted.signum
    if publish_error is not None:
        return 2
    log_text = log_path.read_text(errors="replace")
    problems = judge(code, timed_out, log_text, trace_path.read_text(errors="replace"), a.frames, a.timeout)
    for p in problems:
        print(f"frametrace-pc: {p}")
    if problems:
        print(f"frametrace-pc: FAIL ({len(problems)} problem(s); the partial trace {trace_path} and the log {log_path} are kept)")
        return 1
    print(f"frametrace-pc: PASS ({a.frames} passes, trace {trace_path})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
