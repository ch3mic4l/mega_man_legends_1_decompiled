"""Run a program in a process group of its own and always clean the whole group up (docs/pc-port/sanitizers.md "Sanitizers"/the `game_run.py` rules).

    run_captured(argv, timeout, cwd=None, grace=2.0) -> Captured(returncode, stdout, stderr, timed_out)

The program leads a new session. Its stdout and stderr go to anonymous temporary files (never pipes: a descendant that keeps a pipe open
cannot make the wrapper wait). The wrapper polls the program: on a timeout, on a normal exit and whenever SIGINT/SIGTERM/SIGHUP reaches the
wrapper (`smoke.terminate_guard`), the whole group gets SIGTERM and what is left `grace` seconds later SIGKILL (`smoke.kill_group`, which
looks at the group's live members, so a descendant that outlives its leader is stopped too), whatever the leader did, and the leader is
reaped. An interruption then raises `smoke.Terminated` (a BaseException: the callers' `main` turns it into exit 128+n).

Used by the T6 runners (`card_image_check.py`, `libcard_check.py`'s refused replay). Tests: `tests/test_group_run.py`.
"""
import signal
import subprocess
import sys
import tempfile
import time
from collections import namedtuple
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import smoke  # noqa: E402

Captured = namedtuple("Captured", "returncode stdout stderr timed_out")

Terminated = smoke.Terminated


def run_captured(argv, timeout, cwd=None, grace=2.0, poll=0.02):
    """Run `argv` as above; `returncode` is None when it was stopped at the timeout. The output is returned as text (errors replaced)."""
    timed_out = False
    with tempfile.TemporaryFile() as out, tempfile.TemporaryFile() as err, smoke.terminate_guard() as guard:
        guard.check()
        proc = subprocess.Popen([str(a) for a in argv], stdout=out, stderr=err, stdin=subprocess.DEVNULL, cwd=cwd, start_new_session=True)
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
        out.seek(0)
        err.seek(0)
        so, se = out.read().decode(errors="replace"), err.read().decode(errors="replace")
    return Captured(None if timed_out else code, so, se, timed_out)
