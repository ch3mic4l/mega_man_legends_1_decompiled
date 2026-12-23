"""A child's start-up never counts as time (m7-flaketest1fix1): the clock for the tests of a tool's timeout.

The tools under test start a real child and stop it when `time.monotonic()` has moved by the timeout. On a loaded machine the child may need
longer than that to START, and a test that then reads what the child wrote fails though the tool is right. `install(monkeypatch, tool, ready)`
gives the tool module a `time` whose `monotonic()` stands still until `ready()` is true (the child says so itself: `published`), and only then
runs, at the real rate: the timeout under test begins there and can be short. Everything else (`sleep`, `time`, ...) is the real module.

A child that is not ready within GUARD real seconds is an AssertionError with the words "the child never started". It is raised once; after it
the clock runs, so that the tool's own clean-up (its grace loops read the same clock) still ends and stops the group."""
import contextlib
import json
import os
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

GUARD = 120.0
NEVER = "the child never started"


def published(path, words=1):
    """A predicate: `path` holds at least `words` words. The child writes the file whole, by rename."""
    path = Path(path)

    def ready():
        try:
            return len(path.read_text().split()) >= words
        except FileNotFoundError:
            return False
    return ready


def wait_ready(ready, guard=GUARD, poll=0.02):
    """Wait for `ready()` in the test itself; the same guard and words as the clock."""
    end = time.monotonic() + guard
    while not ready():
        if time.monotonic() >= end:
            raise AssertionError(f"{NEVER} (not ready after {guard:g} s)")
        time.sleep(poll)


HOLD = [sys.executable, "-c", "import sys; sys.stdin.read()"]        # for `held`: more arguments may follow, it reads none of them


@contextlib.contextmanager
def held(args, **kw):
    """A helper process that lives until the TEST lets it go, never until a time has run out: ARGS must end at the end of its standard input
    (`HOLD`, `cat`, a shell's `read`). Leaving the block, or `release(p)` in it, closes that pipe; so does the death of the test process."""
    p = subprocess.Popen(args, stdin=subprocess.PIPE, **kw)
    try:
        yield p
    finally:
        try:
            release(p)
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()


def release(p, guard=GUARD):
    """Let a `held` process go and wait for its end. Its input is not read again, so a second call does nothing."""
    p.stdin.close()
    p.wait(guard)


class HeldStep:
    """A step of ANOTHER THREAD that lasts until the test ends it, however late the test is; see `held_step`."""

    def __init__(self, name, guard):
        self.name, self.guard = name, guard
        self.reached = threading.Event()
        self.left = False                   # the held thread has gone on
        self.error = None                   # the guard ran out: what the test fails with
        self._go = threading.Event()

    def hold(self):
        """Called by the thread that is held. No limit of its own: only `release` ends it."""
        self.reached.set()
        self._go.wait()
        self.left = True

    def wait_reached(self):
        """The test waits until a thread is in the step (the guard ends this wait too)."""
        self.reached.wait()

    def release(self):
        self._go.set()
        signal.setitimer(signal.ITIMER_REAL, 0)

    def _expired(self, signum, frame):
        if self._go.is_set():
            return
        self.error = AssertionError(f"the test did not end the held step within {self.guard:g} s: {self.name}"
                                    + ("" if self.reached.is_set() else " (no thread ever came to it)"))
        raise self.error


@contextlib.contextmanager
def held_step(name, guard=GUARD):
    """A HeldStep for the block: the test ends it with `release()`, or by leaving the block on any path. The guard is an alarm that raises in
    the TEST, wherever it is then, and names the step; the held thread stays where it is until the block is left. The error of the guard is
    the test's failure even if something in between swallowed it or another error came after it. For the main thread, one at a time."""
    assert signal.getitimer(signal.ITIMER_REAL)[0] == 0, "another alarm is running"
    step = HeldStep(name, guard)
    old = signal.signal(signal.SIGALRM, step._expired)
    try:
        signal.setitimer(signal.ITIMER_REAL, guard)
        yield step
    finally:
        try:
            step.release()
        finally:
            step._go.set()                  # the alarm may have come just before `release`
            signal.setitimer(signal.ITIMER_REAL, 0)
            signal.signal(signal.SIGALRM, old)
        if step.error is not None and sys.exc_info()[1] is not step.error:
            raise step.error


def join(thread, what, guard=GUARD):
    """`thread.join` returns without a word when its time is up; this one is an error that names WHAT."""
    thread.join(guard)
    if thread.is_alive():
        raise AssertionError(f"{what} did not end within {guard:g} s")


def lock_waited_for(pid):
    """True while a process is blocked on a flock that PID holds, as the kernel lists it (/proc/locks: the waiters of lock `N:` are its
    `N: ->` lines). PID is the process that took the lock."""
    rows = [line.split() for line in Path("/proc/locks").read_text().splitlines()]
    ours = {r[0] for r in rows if r[1] == "FLOCK" and r[4] == str(pid)}
    return any(r[0] in ours and r[1] == "->" for r in rows)


def run(args, *, mark, timeout, guard=GUARD, **kw):
    """`subprocess.run` for a child that says `mark` (a file) when it is up: `timeout` begins there. A child that ends without the mark is a
    normal end; one that neither ends nor writes it within the guard is the guard's error."""
    Path(mark).unlink(missing_ok=True)
    if kw.pop("capture_output", False):
        kw.update(stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    end = time.monotonic() + guard
    with subprocess.Popen(args, **kw) as p:
        try:
            while True:
                up = Path(mark).exists()
                try:
                    out, err = p.communicate(timeout=timeout if up else 0.05)
                    return subprocess.CompletedProcess(args, p.returncode, out, err)
                except subprocess.TimeoutExpired:
                    if up:
                        raise
                if time.monotonic() >= end:
                    raise AssertionError(f"{NEVER} (not ready after {guard:g} s)")
        except BaseException:
            p.kill()
            raise


def started_nodes(*nodes):
    """A predicate for `popen_ready`: the mergetests hook has written the start of every test in NODES to the child's $MERGETESTS_EVENTS."""
    lines = [json.dumps(["start", n]) for n in nodes]

    def ready(env):
        text = Path(env["MERGETESTS_EVENTS"]).read_text().splitlines()
        return all(line in text for line in lines)
    return ready


def popen_ready(monkeypatch, module, ready, guard=GUARD):
    """For a tool whose timeout is `Popen(...).wait(timeout)`: MODULE's `subprocess.Popen` returns only when `ready(env)` is true (ENV: the
    child's environment) or the child has ended, so the wait begins there. Only MODULE's view changes: `subprocess.run` and every other
    caller keep the real Popen. The guard's error stops the child's group.

    A module with a BACKSTOP (mergetests: the wrapper it starts has a timeout of its own, the cap plus BACKSTOP, counted from the START of the
    child) gets it longer by the guard, for the start-up, and by the guard again, for a slow teardown. Call this before the command is built."""
    assert module.subprocess is subprocess, f"{module.__name__} does not read the subprocess module by that name"

    class Subprocess:
        @staticmethod
        def Popen(*args, **kw):
            assert kw.get("start_new_session"), "the guard stops the child by its group"
            p = subprocess.Popen(*args, **kw)
            try:
                wait_ready(lambda: p.poll() is not None or ready(kw.get("env") or os.environ), guard)
            except BaseException:
                with contextlib.suppress(ProcessLookupError):
                    os.killpg(p.pid, signal.SIGKILL)
                p.wait()
                raise
            return p

        def __getattr__(self, name):
            return getattr(subprocess, name)
    monkeypatch.setattr(module, "subprocess", Subprocess())
    if hasattr(module, "BACKSTOP"):
        monkeypatch.setattr(module, "BACKSTOP", module.BACKSTOP + 2 * guard)


class ReadyClock:
    """Stands in for the `time` module in a tool module. Until the child is ready every reading is ONE value, fixed when the clock is made: a
    tool subtracts the start it read earlier, so a value that moved at all would count the child's start-up. The guard reads real time.

    `mark` (for a test of the guard itself, with a short one): the guard counts from the moment `mark()` is true; until then the wait is
    bounded by the normal GUARD."""

    def __init__(self, ready, guard=GUARD, mark=None):
        self._ready = ready
        self._guard = guard
        self._mark = mark                   # None: nothing to wait for, or it has been seen
        self._base = time.monotonic()       # the value it stands still at
        self._since = self._base            # real time: where the guard counts from
        self._offset = None                 # set once: real time minus this clock's
        self._never = NEVER

    def __getattr__(self, name):
        return getattr(time, name)

    @property
    def started(self):
        return self._offset is not None

    def hold(self, until, never):
        """Stand still again, at the present value, until `until()` is true: a phase of the tool that a time would end lasts until the test
        has done its part. NEVER: the guard's words if that does not come within the guard."""
        self._base = self.monotonic()
        self._ready, self._mark, self._never = until, None, never
        self._since, self._offset = time.monotonic(), None

    def monotonic(self):
        now = time.monotonic()
        if self._offset is None:
            if self._mark is not None and self._mark():
                self._mark, self._since = None, now
            guard, what = (self._guard, "not ready") if self._mark is None else (GUARD, "no first mark")
            ready = self._ready()
            if not ready and now - self._since < guard:
                return self._base
            self._offset = now - self._base
            if not ready:
                raise AssertionError(f"{self._never} ({what} after {guard:g} s)")
        return now - self._offset


class StepClock:
    """Only `sleep` moves it, by what the tool asked for: a deadline the tool keeps by polling is measured in its own polls, however late the
    machine runs them. The sleep is real too, so that other processes get on."""

    def __init__(self):
        self._now = 0.0

    def __getattr__(self, name):
        return getattr(time, name)

    def monotonic(self):
        return self._now

    def sleep(self, seconds):
        time.sleep(seconds)
        self._now += seconds


class HangClock(ReadyClock):
    """Runs only while `running()` is true, and by at most `step` a reading: time passes for the child that hangs, never for one that is
    starting or ending, and a slow poll does not overshoot a cap. Standing still for the whole guard is the guard's error."""

    def __init__(self, running, guard=GUARD, step=0.1):
        super().__init__(running, guard)
        self._step = step
        self._value = self._last = self._since = self._base
        self._was = False
        self._spoke = False

    @property
    def started(self):
        return self._value > self._base

    def monotonic(self):
        now = time.monotonic()
        if self._was:                       # it was running at the last reading: that stretch counts
            self._value += min(now - self._last, self._step)
        self._last = now
        self._was = self._spoke or self._ready()
        if self._was:
            self._since = now
        elif now - self._since >= self._guard:
            self._spoke = True
            raise AssertionError(f"{NEVER} (nothing to time for {self._guard:g} s)")
        return self._value


def install(monkeypatch, module, ready, guard=GUARD):
    """Give `module` (a tool that does `import time`) a ReadyClock; returns it."""
    assert module.time is time, f"{module.__name__} does not read the time module by that name"
    clock = ReadyClock(ready, guard)
    monkeypatch.setattr(module, "time", clock)
    return clock
