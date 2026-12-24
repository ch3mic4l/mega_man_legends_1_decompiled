"""tests/ready_clock.py, and the control of m7-flaketest1fix1: a child whose first word comes later than the whole timeout still passes,
and a child that never says a word is an error in those words, with its group stopped."""
import contextlib
import os
import re
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "orch"))
import frametrace_pc  # noqa: E402
import game_run  # noqa: E402
import group_run  # noqa: E402
import mergetests  # noqa: E402
import ready_clock  # noqa: E402
import san_test  # noqa: E402
import smoke  # noqa: E402

LATE = 2.0          # the child's first word comes after this ...
TIMEOUT = 0.3       # ... and the timeout under test is far shorter
CHILD = "#!/bin/sh\n{first}\nsleep 600 &\necho \"$$ $!\" > \"{pids}.new\"\nmv \"{pids}.new\" \"{pids}\"\nwait\n"


def group_run_(prog, tmp_path):
    return group_run.run_captured([prog], TIMEOUT, grace=0.5).timed_out


def smoke_(prog, tmp_path):
    return smoke.run_group([str(prog)], tmp_path, os.environ, timeout=TIMEOUT, grace=0.5).timed_out


def game_run_(prog, tmp_path):
    ok, msg = game_run.run(prog, TIMEOUT, tmp_path / "log", [], grace=0.5)
    return not ok and "hang" in msg


def san_test_(prog, tmp_path):
    return san_test.run([str(prog)], san_test.environment(), TIMEOUT, grace=0.5)[0] is None


def frametrace_(prog, tmp_path):
    with open(tmp_path / "trace", "wb") as f:
        return frametrace_pc.supervise([str(prog)], dict(os.environ), f.fileno(), tmp_path / "log", TIMEOUT, grace=0.5)[1]


RUNNERS = pytest.mark.parametrize("module, run", [(group_run, group_run_), (smoke, smoke_), (game_run, game_run_),
                                                  (san_test, san_test_), (frametrace_pc, frametrace_)],
                                  ids=["group_run", "smoke", "game_run", "san_test", "frametrace_pc"])


def program(tmp_path, first):
    pids = tmp_path / "pids"
    prog = tmp_path / "prog.sh"
    prog.write_text(CHILD.format(first=first, pids=pids))
    prog.chmod(0o755)
    return prog, pids


def alive(pid):
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] not in "ZX"
    except (FileNotFoundError, ProcessLookupError):
        return False


def all_dead(pids, limit=60.0):
    end = time.monotonic() + limit
    while any(map(alive, pids)) and time.monotonic() < end:
        time.sleep(0.05)
    return not any(map(alive, pids))


@RUNNERS
def test_a_child_slower_to_start_than_the_timeout_is_still_timed_from_its_first_word(tmp_path, monkeypatch, module, run):
    prog, pids = program(tmp_path, f"sleep {LATE}")
    clock = ready_clock.install(monkeypatch, module, ready_clock.published(pids, 2))
    t0 = time.monotonic()
    assert run(prog, tmp_path)
    assert time.monotonic() - t0 >= LATE and clock.started
    assert all_dead([int(x) for x in pids.read_text().split()])


@pytest.mark.parametrize("late", [0, LATE], ids=["prompt", "late"])     # late: the first mark comes after the timeout and the guard
@RUNNERS
def test_a_child_that_never_says_ready_is_named_and_its_group_is_stopped(tmp_path, monkeypatch, module, run, late):
    mark = tmp_path / "mark"
    prog, pids = program(tmp_path, f"sleep {late}; echo $$ > {mark}.new; mv {mark}.new {mark}; exec sleep 600")
    # the short guard counts from the mark, so that this test itself does not race the child's start; the runner's time stands still all along
    clock = ready_clock.ReadyClock(ready_clock.published(pids, 2), guard=0.5, mark=ready_clock.published(mark))
    monkeypatch.setattr(module, "time", clock)
    t0 = time.monotonic()
    with pytest.raises(AssertionError, match=re.escape(f"{ready_clock.NEVER} (not ready after 0.5 s)")):
        run(prog, tmp_path)
    assert time.monotonic() - t0 >= late + 0.5
    assert not pids.exists() and all_dead([int(mark.read_text())])


def test_the_clock_stands_still_then_runs_at_the_real_rate(monkeypatch):
    now, up = [100.0], [False]
    monkeypatch.setattr(ready_clock.time, "monotonic", lambda: now[0])
    clock = ready_clock.ReadyClock(lambda: up[0], guard=60)
    now[0] = 159.0
    assert clock.monotonic() == 100.0 and not clock.started
    up[0] = True
    assert clock.monotonic() == 100.0 and clock.started
    up[0] = False                                       # latched: the clean-up after the child's end needs a running clock
    now[0] = 161.5
    assert clock.monotonic() == 102.5


def test_the_guard_speaks_once_and_the_clock_then_runs(monkeypatch):
    now = [100.0]
    monkeypatch.setattr(ready_clock.time, "monotonic", lambda: now[0])
    clock = ready_clock.ReadyClock(lambda: False, guard=60)
    now[0] = 160.0
    with pytest.raises(AssertionError, match=ready_clock.NEVER):
        clock.monotonic()
    now[0] = 163.0
    assert clock.monotonic() == 103.0


def test_the_guard_counts_from_the_mark_and_the_wait_for_the_mark_has_the_normal_guard(monkeypatch):
    now, marked = [100.0], [False]
    monkeypatch.setattr(ready_clock.time, "monotonic", lambda: now[0])
    clock = ready_clock.ReadyClock(lambda: False, guard=5, mark=lambda: marked[0])
    for now[0] in (104.0, 106.0, 100.0 + ready_clock.GUARD - 1):
        assert clock.monotonic() == 100.0                   # one fixed value, however late the mark
    marked[0] = True
    assert clock.monotonic() == 100.0                       # the guard begins at this reading
    now[0] += 4.9
    assert clock.monotonic() == 100.0 and not clock.started
    now[0] += 0.1
    with pytest.raises(AssertionError, match=r"not ready after 5 s"):
        clock.monotonic()
    now[0] = 100.0
    clock = ready_clock.ReadyClock(lambda: False, guard=5, mark=lambda: False)
    now[0] += ready_clock.GUARD - 0.1
    assert clock.monotonic() == 100.0
    now[0] += 0.1
    with pytest.raises(AssertionError, match=rf"{ready_clock.NEVER} \(no first mark after {ready_clock.GUARD:g} s\)"):
        clock.monotonic()


def test_wait_ready_has_the_same_words():
    ready_clock.wait_ready(lambda: True)
    with pytest.raises(AssertionError, match=ready_clock.NEVER):
        ready_clock.wait_ready(lambda: False, guard=0.05)


def test_the_hang_clock_runs_only_while_something_hangs(monkeypatch):
    now, hangs = [100.0], [False]
    monkeypatch.setattr(ready_clock.time, "monotonic", lambda: now[0])
    clock = ready_clock.HangClock(lambda: hangs[0], guard=60, step=0.5)

    def at(t, hanging):
        now[0], hangs[0] = t, hanging
        return clock.monotonic()
    assert at(130.0, False) == 100.0 and not clock.started
    assert at(140.0, True) == 100.0                     # the stretch before this reading was a start
    assert at(140.2, True) == pytest.approx(100.2) and clock.started
    assert at(150.0, True) == pytest.approx(100.7)      # one slow reading: at most a step
    assert at(150.1, False) == pytest.approx(100.8) and at(180.0, False) == pytest.approx(100.8)
    with pytest.raises(AssertionError, match=ready_clock.NEVER):
        at(210.5, False)
    at(210.6, False)
    assert at(210.8, False) > 100.8                     # after its error it runs, for the tool's clean-up


SAY = "sleep {late}; {say}; echo up; {then}"


def sh(tmp_path, late, say, then):
    return ["sh", "-c", SAY.format(late=late, say=say, then=then)], tmp_path / "mark"


def test_run_counts_the_timeout_from_the_mark(tmp_path):
    args, mark = sh(tmp_path, LATE, f"touch {tmp_path / 'mark'}", "exec sleep 600")
    with pytest.raises(subprocess.TimeoutExpired):
        ready_clock.run(args, mark=mark, timeout=TIMEOUT, capture_output=True)
    assert mark.exists()
    args, mark = sh(tmp_path, 0, "true", "exit 3")      # ends without the mark (a stale one is removed): a normal end
    r = ready_clock.run(args, mark=mark, timeout=TIMEOUT, capture_output=True, text=True)
    assert (r.returncode, r.stdout) == (3, "up\n") and not mark.exists()
    args, mark = sh(tmp_path, 0, "true", "exec sleep 600")
    with pytest.raises(AssertionError, match=ready_clock.NEVER):
        ready_clock.run(args, mark=mark, timeout=TIMEOUT, guard=0.5, capture_output=True)


def test_a_waited_popen_counts_the_cap_from_the_ready_file(tmp_path, monkeypatch):
    """mergetests times its call by Popen.wait: the same control, and the same words, for popen_ready."""
    args, mark = sh(tmp_path, LATE, f"touch {tmp_path / 'mark'}", "exec sleep 600")
    monkeypatch.setattr(mergetests, "GRACE", 5.0)
    ready_clock.popen_ready(monkeypatch, mergetests, lambda env: mark.exists())
    rc, _, _, capped, _ = mergetests.run_call(args, TIMEOUT)
    assert capped and mark.exists()
    monkeypatch.undo()
    pid = tmp_path / "pid"
    ready_clock.popen_ready(monkeypatch, mergetests, lambda env: False, guard=2.0)
    with pytest.raises(AssertionError, match=ready_clock.NEVER):
        mergetests.run_call(["sh", "-c", f"echo $$ > {pid}; exec sleep 600"], TIMEOUT)
    assert not pid.exists() or all_dead([int(pid.read_text())])


def test_started_nodes_reads_the_hooks_events(tmp_path):
    env = {"MERGETESTS_EVENTS": str(tmp_path / "events")}
    (tmp_path / "events").write_text('["start", "a::x[1 2]"]\n["finish", "a::x[1 2]"]\n["sta')
    assert ready_clock.started_nodes("a::x[1 2]")(env) and not ready_clock.started_nodes("a::x[1 2]", "a::y")(env)


# --- m7-flaketest1fix3: phases that the test ends -----------------------------------------------------------------------------------

def test_a_held_clock_stands_still_until_the_test_has_done_its_part():
    go = []
    clock = ready_clock.ReadyClock(lambda: True)
    clock.monotonic()
    clock.hold(lambda: bool(go), "the signal never came")
    at = clock.monotonic()
    time.sleep(0.2)
    assert clock.monotonic() == at and not clock.started
    go.append(1)
    clock.monotonic()
    time.sleep(0.05)
    assert at + 0.05 <= clock.monotonic()


def test_a_hold_that_is_never_ended_is_an_error_in_its_own_words():
    clock = ready_clock.ReadyClock(lambda: True, guard=0.1)
    clock.hold(lambda: False, "the signal never came")
    time.sleep(0.2)
    with pytest.raises(AssertionError, match=r"the signal never came \(not ready after 0.1 s\)"):
        clock.monotonic()
    clock.monotonic()                               # said once; then it runs, so that a clean-up ends


def test_a_step_clock_counts_the_sleeps_only():
    clock = ready_clock.StepClock()
    time.sleep(0.1)
    assert clock.monotonic() == 0
    clock.sleep(0.05)
    assert clock.monotonic() == 0.05


def test_a_held_process_ends_when_it_is_released():
    with ready_clock.held(ready_clock.HOLD + ["an argument"]) as p:
        time.sleep(0.2)
        assert p.poll() is None
        ready_clock.release(p)
        assert p.returncode == 0
    with ready_clock.held(ready_clock.HOLD) as p:
        pass
    assert p.returncode == 0


def test_a_waiter_is_told_from_a_failed_try_and_from_another_lock(tmp_path):
    ours, other = str(tmp_path / "ours"), str(tmp_path / "other")
    with ready_clock.held(["flock", ours, "cat"]) as a, ready_clock.held(["flock", other, "cat"]) as b:
        for lock in (ours, other):
            ready_clock.wait_ready(lambda: subprocess.run(["flock", "-n", lock, "true"]).returncode != 0)
        assert not ready_clock.lock_waited_for(a.pid)                       # held, and tried without waiting: nobody waits
        waiter = subprocess.Popen(["flock", ours, "true"])
        try:
            ready_clock.wait_ready(lambda: ready_clock.lock_waited_for(a.pid))
            assert waiter.poll() is None and not ready_clock.lock_waited_for(b.pid)
            ready_clock.release(a)
            assert waiter.wait(ready_clock.GUARD) == 0
        finally:
            waiter.kill()
            waiter.wait()


# --- m7-flaketest1fix4: a held step of another thread ----------------------------------------------------------------------------------

def holding(step):
    t = threading.Thread(target=step.hold, daemon=True)
    t.start()
    return t


def test_a_held_step_lasts_until_the_test_releases_it():
    with ready_clock.held_step("a step") as step:
        t = holding(step)
        step.wait_reached()
        time.sleep(0.2)
        assert t.is_alive() and not step.left
        step.release()
        ready_clock.join(t, "the held thread")
        assert step.left and signal.getitimer(signal.ITIMER_REAL)[0] == 0


def test_a_held_step_is_released_when_its_test_fails_and_the_failure_is_kept():
    with pytest.raises(ZeroDivisionError):
        with ready_clock.held_step("a step") as step:
            t = holding(step)
            step.wait_reached()
            1 / 0
    ready_clock.join(t, "the held thread")


def test_the_guard_of_a_held_step_raises_in_the_test_and_ends_nothing_else():
    before = signal.getsignal(signal.SIGALRM)
    with pytest.raises(AssertionError) as e:
        with ready_clock.held_step("a step", guard=0.3) as step:
            t = holding(step)
            step.wait_reached()
            try:
                time.sleep(5)
            finally:
                then = (t.is_alive(), step.left)        # judged outside: the guard's error takes the place of any other one in the block
    assert str(e.value) == "the test did not end the held step within 0.3 s: a step"
    assert then == (True, False)
    ready_clock.join(t, "the held thread")
    assert signal.getsignal(signal.SIGALRM) == before and signal.getitimer(signal.ITIMER_REAL)[0] == 0


def test_a_held_step_that_no_thread_reaches_says_so():
    with pytest.raises(AssertionError, match=r"within 0.1 s: a step \(no thread ever came to it\)$"):
        with ready_clock.held_step("a step", guard=0.1) as step:
            step.wait_reached()


@pytest.mark.parametrize("then", ["nothing", "another error"])
def test_the_guards_error_wins_when_the_code_under_test_swallowed_it(then):
    with pytest.raises(AssertionError, match="within 0.1 s: a step"):
        with ready_clock.held_step("a step", guard=0.1) as step:
            holding(step)
            step.wait_reached()
            with contextlib.suppress(AssertionError):
                time.sleep(5)
            assert step.error is not None
            if then == "another error":
                raise RuntimeError("a misleading line")


def test_a_second_held_step_is_refused_while_one_runs():
    with ready_clock.held_step("the first"):
        with pytest.raises(AssertionError, match="another alarm is running"):
            with ready_clock.held_step("the second"):
                pass
        assert signal.getitimer(signal.ITIMER_REAL)[0] > 0                  # the first keeps its guard


def test_a_join_that_runs_out_of_time_names_the_thread():
    go = threading.Event()
    t = threading.Thread(target=go.wait, daemon=True)
    t.start()
    try:
        with pytest.raises(AssertionError, match="^the worker did not end within 0.1 s$"):
            ready_clock.join(t, "the worker", 0.1)
    finally:
        go.set()
    ready_clock.join(t, "the worker")
