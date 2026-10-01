#!/usr/bin/env python3
"""Supervisor of one permuter run (started by tools/permute.py, not meant to be run by hand).

    permute_guard.py WRAPPER_PID SECONDS GRACE -- command...

Runs `command` in the process group this script leads (permute.py starts it in a session of its own) and stays
responsible for that whole group until the last member is gone, not only until `command` exits: the permuter's worker
processes can outlive its parent. It SIGINTs the group (the workers need the SIGINT too), waits GRACE seconds, then
SIGKILLs whatever is left, when
  - SECONDS (0 = no limit) have passed,
  - WRAPPER_PID is no longer this process's parent (the wrapper died, e.g. SIGKILL or the OOM killer: nothing else
    would ever stop the run). The parent is compared, not signalled through the kernel's parent-death hook, so there is
    no window between fork and the check: a wrapper that is already gone at start-up means the command is never started
    (exit 3),
  - it receives SIGINT, SIGTERM or SIGHUP (the wrapper's way of ending a run), or
  - `command` exited and group members are still alive.
Exit status: 0 for a run that ended (also after a stop it asked for), the command's own status otherwise (128+n for
signal n), 3 if the wrapper was already gone. A SIGKILL needed to end the group takes this process with it (status
-9), which the wrapper reports as a forced kill. Linux only (/proc).
"""
import os
import signal
import subprocess
import sys
import time

WRAPPER_GONE = 3


def group_members(pgid, me=None):
    """Pids of the live (not zombie) processes in process group `pgid`, except `me`."""
    me = os.getpid() if me is None else me
    out = []
    for name in os.listdir("/proc"):
        if not name.isdigit() or int(name) == me:
            continue
        try:
            with open(f"/proc/{name}/stat") as f:
                fields = f.read().rsplit(")", 1)[1].split()      # state, ppid, pgrp
        except (OSError, IndexError):
            continue
        if fields[0] not in "ZX" and fields[2] == str(pgid):
            out.append(int(name))
    return out


def supervise(wrapper_pid, seconds, grace, cmd, poll=0.1):
    pgid = os.getpgrp()
    if pgid != os.getpid():
        raise SystemExit("permute_guard: not a process group leader: refusing to signal a group it does not own")
    stop = []
    for s in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
        signal.signal(s, lambda *a: stop.append(1))
    if os.getppid() != wrapper_pid:
        return WRAPPER_GONE
    child = subprocess.Popen(cmd)
    deadline = time.monotonic() + seconds if seconds else None
    stopping = None                                             # when the group was sent SIGINT
    while True:
        rc = child.poll()
        alive = group_members(pgid)
        if rc is not None and not alive:
            break
        now = time.monotonic()
        if stopping is None:
            if stop or os.getppid() != wrapper_pid or (deadline and now >= deadline) or (rc is not None and alive):
                stopping = now
                os.killpg(pgid, signal.SIGINT)
        elif now - stopping >= grace:
            os.killpg(pgid, signal.SIGKILL)                     # this process included: the end
        time.sleep(poll)
    if stopping is not None or rc in (0, -signal.SIGINT):
        return 0
    return rc if rc > 0 else 128 - rc


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if len(argv) < 5 or argv[3] != "--":
        raise SystemExit(__doc__)
    return supervise(int(argv[0]), float(argv[1]), float(argv[2]), argv[4:])


if __name__ == "__main__":
    sys.exit(main())
