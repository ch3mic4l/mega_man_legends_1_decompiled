#!/usr/bin/env python3
"""jobpool.py: the one job budget of this machine for the swarm tools (m7-permremote addendum 1; review r1a 3 = r1b 4; r2b P1 4 and P2 5; local orchestration, not committed).

  jobpool.py run N [--wait SECONDS] -- CMD ARGS...   take N tokens, run CMD holding them, give them back when CMD and EVERY process it started (children,
                                                     grandchildren, daemons, other sessions) are gone. N is clamped to 1..SIZE. Waits until N tokens are
                                                     free; --wait gives up after SECONDS (exit 75).
  jobpool.py status                                  who holds what

The pool is SIZE (default 12: the user's cap for compile/permuter jobs on this machine) lock files  $JOB_POOL/tok-NN  (default dir
~/.mml-jobpool); a token is held by holding an exclusive flock on its file, so it is returned by the kernel when the holder dies, whatever the way
(SIGKILL included).

Taking tokens (r2b P2 5): ALL-OR-NOTHING under a short-held gate lock ($JOB_POOL/gate): a request that does not fit right now holds nothing and
does not hold the gate while it waits, so a stuck holder with a large waiter behind it can no longer strand free capacity. Fairness: waiters queue by
ticket ($JOB_POOL/queue/<time>-<pid>, a locked file: it vanishes with its owner); a request does not pass an older LIVE ticket, but only for
JOB_POOL_HEAD_SECS (default 300) seconds of that ticket's age. An AGED ticket (older than that) is bypassed by younger requests that fit only
JOB_POOL_BYPASS (default 8) times (counted in the ticket file, under the gate); after that the pool DRAINS for it: younger requests wait until it is
served (r3b P2 2: an unbounded bypass starved a large request behind a stream of small ones). A ticket older than HEAD + JOB_POOL_STUCK_SECS
(default 3600: its holders never end) is given up: younger requests ignore it again, so one stuck big request cannot freeze the rest for good.

Running (r2b P1 4): after the tokens are taken the wrapper forks a SUPERVISOR, which makes itself the child subreaper of the machine's process tree
below it (prctl PR_SET_CHILD_SUBREAPER), starts CMD (the tokens are inherited by CMD, and stay open in the supervisor), and reaps every process of the
tree until none is left -- also those that closed the token descriptors (Python's subprocess does) and those that were orphaned or started their own
session. The tokens stay taken until the supervisor ends, so a killed wrapper (even SIGKILL) does not give the budget back while any job of CMD lives.
The wrapper is a subreaper too (r3b P1 1): if the SUPERVISOR is killed (SIGKILL, the OOM killer), its descendants are reparented to the wrapper, which
keeps the tokens and reaps them until none is left; the wrapper's exit status is then the supervisor's (137).
Signals: while waiting, INT/TERM/HUP end the wait (exit 130/143, nothing was started); while CMD runs they go from the wrapper to the supervisor,
which sends them to EVERY process of the tree (JOB_POOL_KILL_SECS, default 30, after the first one the survivors get SIGKILL). Exit status: CMD's
(128+n for a signal n).
env: JOB_POOL (directory), JOB_POOL_SIZE (12), JOB_POOL_HEAD_SECS (300), JOB_POOL_BYPASS (8), JOB_POOL_STUCK_SECS (3600), JOB_POOL_KILL_SECS (30).
"""
import ctypes, fcntl, os, random, signal, subprocess, sys, time

SIZE = int(os.environ.get("JOB_POOL_SIZE", "12"))
POOL = os.environ.get("JOB_POOL", os.path.expanduser("~/.mml-jobpool"))
HEAD_SECS = float(os.environ.get("JOB_POOL_HEAD_SECS", "300"))
KILL_SECS = float(os.environ.get("JOB_POOL_KILL_SECS", "30"))
BYPASS = int(os.environ.get("JOB_POOL_BYPASS", "8"))
STUCK_SECS = float(os.environ.get("JOB_POOL_STUCK_SECS", "3600"))


def tok(i):
    return os.path.join(POOL, "tok-%02d" % i)


def _lock_nb(fd):
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return True
    except BlockingIOError:
        return False


def _bypassed(queue, name):
    try:
        fd = os.open(os.path.join(queue, name), os.O_RDWR)
    except OSError:
        return 0
    try:
        return int(os.pread(fd, 20, 0).decode() or 0)
    except ValueError:
        return 0
    finally:
        os.close(fd)


def _count_bypass(queue, names):
    for name in names:
        n = _bypassed(queue, name) + 1
        try:
            fd = os.open(os.path.join(queue, name), os.O_RDWR)
        except OSError:
            continue
        try:
            os.ftruncate(fd, 0); os.pwrite(fd, b"%d" % n, 0)
        finally:
            os.close(fd)


def _blocked_by_older(queue, mine):
    """-> (blocked, aged): blocked if a LIVE older ticket must be waited for (younger than HEAD_SECS, or aged with its bypass quota used up and
    not yet given up after STUCK_SECS more); AGED are the aged tickets with quota left that this request may bypass (the caller counts it once it
    got its tokens). Dead tickets are removed on the way."""
    now = time.time_ns()
    aged = []
    for name in sorted(os.listdir(queue)):
        if name >= mine:
            break
        try:
            fd = os.open(os.path.join(queue, name), os.O_RDWR)
        except OSError:
            continue
        try:
            if _lock_nb(fd):                                  # nobody holds it: its owner is gone
                try: os.unlink(os.path.join(queue, name))
                except OSError: pass
                continue
        finally:
            os.close(fd)
        try:
            age = (now - int(name.split("-")[0])) / 1e9
        except ValueError:
            age = 0
        if age < HEAD_SECS:
            return True, []
        if age >= HEAD_SECS + STUCK_SECS:                     # stuck: given up
            continue
        if _bypassed(queue, name) >= BYPASS:                  # the pool drains for it
            return True, []
        aged.append(name)
    return False, aged


def _try_take(n):
    held = []
    for i in range(SIZE):
        fd = os.open(tok(i), os.O_RDWR | os.O_CREAT, 0o644)
        if _lock_nb(fd):
            os.set_inheritable(fd, True); held.append(fd)
            if len(held) == n:
                return held
        else:
            os.close(fd)
    for fd in held: os.close(fd)
    return None


def acquire(n, wait=None):
    """-> list of fds holding n tokens (inheritable), or None after `wait` seconds"""
    os.makedirs(POOL, exist_ok=True)
    queue = os.path.join(POOL, "queue"); os.makedirs(queue, exist_ok=True)
    n = max(1, min(n, SIZE))
    end = None if wait is None else time.monotonic() + wait
    mine = "%020d-%d" % (time.time_ns(), os.getpid())
    ticket = os.open(os.path.join(queue, mine), os.O_RDWR | os.O_CREAT, 0o644)
    fcntl.flock(ticket, fcntl.LOCK_EX)
    gate = os.open(os.path.join(POOL, "gate"), os.O_RDWR | os.O_CREAT, 0o644)
    try:
        while True:
            held = None
            fcntl.flock(gate, fcntl.LOCK_EX)                  # short: one non-blocking sweep of the tokens
            try:
                blocked, aged = _blocked_by_older(queue, mine)
                if not blocked:
                    held = _try_take(n)
                    if held and aged:
                        _count_bypass(queue, aged)
            finally:
                fcntl.flock(gate, fcntl.LOCK_UN)
            if held:
                note = ("%d %s\n" % (os.getpid(), " ".join(sys.argv[3:])[:200])).encode()
                for fd in held:
                    os.ftruncate(fd, 0); os.pwrite(fd, note, 0)
                return held
            if end is not None and time.monotonic() > end:
                return None
            time.sleep(0.25 + random.random() * 0.1)
    finally:
        os.close(gate)
        try: os.unlink(os.path.join(queue, mine))
        except OSError: pass
        os.close(ticket)


def status():
    os.makedirs(POOL, exist_ok=True)
    busy = 0
    for i in range(SIZE):
        fd = os.open(tok(i), os.O_RDWR | os.O_CREAT, 0o644)
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB); fcntl.flock(fd, fcntl.LOCK_UN)
        except BlockingIOError:
            busy += 1; print("tok-%02d held: %s" % (i, os.pread(fd, 300, 0).decode(errors="replace").strip()))
        os.close(fd)
    print("%d of %d tokens held" % (busy, SIZE))
    return 0


# ---- the supervisor -------------------------------------------------------------------------------------------------------------------

def descendants(root):
    """every process below ROOT (children, grandchildren, other sessions) by parent pid"""
    kids = {}
    for d in os.listdir("/proc"):
        if not d.isdigit():
            continue
        try:
            with open("/proc/%s/stat" % d) as fh:
                ppid = int(fh.read().rsplit(")", 1)[1].split()[1])
        except (OSError, IndexError, ValueError):
            continue
        kids.setdefault(ppid, []).append(int(d))
    out, stack = [], [root]
    while stack:
        for c in kids.get(stack.pop(), []):
            out.append(c); stack.append(c)
    return out


def _exit_code(status):
    return os.waitstatus_to_exitcode(status) if os.WIFEXITED(status) else 128 + os.WTERMSIG(status)


def supervise(cmd, fds):
    """runs in the forked supervisor; never returns"""
    try:
        ctypes.CDLL(None, use_errno=True).prctl(36, 1, 0, 0, 0)          # PR_SET_CHILD_SUBREAPER: orphans of the tree come to us
    except Exception:
        pass
    state = {"t": None, "last": (None, 0.0)}
    me = os.getpid()

    def forward(sig, frame=None):
        now = time.monotonic()
        if state["last"][0] == sig and now - state["last"][1] < 1.0:      # the same signal twice at once (a group kill reaches wrapper and supervisor)
            return
        state["last"] = (sig, now)
        if state["t"] is None: state["t"] = now
        for pid in descendants(me):
            try: os.kill(pid, sig)
            except ProcessLookupError: pass
    for s in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
        signal.signal(s, forward)
    try:
        p = subprocess.Popen(cmd, pass_fds=fds)
    except OSError as e:
        print("jobpool: %s" % e, file=sys.stderr); os._exit(127)
    rc = None
    while True:
        try:
            pid, st = os.waitpid(-1, os.WNOHANG)
        except ChildProcessError:
            break                                                           # no process of the tree is left
        if pid == p.pid:
            rc = _exit_code(st)
        if pid == 0:
            if state["t"] is not None and time.monotonic() - state["t"] > KILL_SECS:
                for q in descendants(me):
                    try: os.kill(q, signal.SIGKILL)
                    except ProcessLookupError: pass
            time.sleep(0.05)
    os._exit(rc if rc is not None else 1)


def _subreaper():
    try:
        ctypes.CDLL(None, use_errno=True).prctl(36, 1, 0, 0, 0)          # PR_SET_CHILD_SUBREAPER
    except Exception:
        pass


def run(n, cmd, wait):
    stop = []
    sup = []
    state = {"t": None, "last": (None, 0.0)}

    def on_signal(sig, frame):
        stop.append(sig)
        if sup:
            now = time.monotonic()
            if state["last"][0] == sig and now - state["last"][1] < 1.0:
                return
            state["last"] = (sig, now)
            if state["t"] is None: state["t"] = now
            if sup[0] is not None:
                try: os.kill(sup[0], sig)
                except ProcessLookupError: pass
            else:                                                           # the supervisor is gone: the adopted workload is ours
                for q in descendants(os.getpid()):
                    try: os.kill(q, sig)
                    except ProcessLookupError: pass
        else:
            raise SystemExit(128 + sig)
    for s in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
        signal.signal(s, on_signal)
    fds = acquire(n, wait)
    if fds is None:
        print("jobpool: no %d free token(s) after %ss" % (n, wait), file=sys.stderr); return 75
    _subreaper()                                                            # r3b P1 1: if the supervisor dies, its tree comes to us
    pid = os.fork()
    if pid == 0:
        supervise(cmd, fds)
    sup.append(pid)
    for s in stop:                                                          # a signal that came between acquire and the fork
        os.kill(pid, s)
    rc = 1
    while True:                                                             # the tokens (open in fds) stay taken until no process of the tree is left
        try:
            q, st = os.waitpid(-1, os.WNOHANG)
        except ChildProcessError:
            return rc
        if q == pid:
            rc = _exit_code(st); sup[0] = None
        if q == 0:
            if sup[0] is None and state["t"] is not None and time.monotonic() - state["t"] > KILL_SECS:
                for r in descendants(os.getpid()):
                    try: os.kill(r, signal.SIGKILL)
                    except ProcessLookupError: pass
            time.sleep(0.05)


def main(argv):
    if argv and argv[0] == "status":
        return status()
    if len(argv) >= 4 and argv[0] == "run" and "--" in argv:
        k = argv.index("--"); opts = argv[1:k]; cmd = argv[k + 1:]
        wait = None
        if "--wait" in opts:
            j = opts.index("--wait"); wait = float(opts[j + 1]); del opts[j:j + 2]
        if len(opts) == 1 and opts[0].isdigit() and cmd:
            return run(int(opts[0]), cmd, wait)
    print(__doc__); return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
