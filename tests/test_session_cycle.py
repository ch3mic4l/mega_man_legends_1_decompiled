"""Tests for tools/session_cycle.py: the orchestrator's end-of-session cycle (/clear, wait, /pickup).

Two layers. `Cycle` is driven in-process against a simulated agent on a virtual clock (waiting through working
states, the settle time, session-change detection, the retry, the overall timeout); the command itself runs as a
subprocess against a fake `herdr` on PATH (every guard, the lock, dry run, the detached copy surviving a kill of
its parent's process group), and it, its detached copy and the fake share one virtual clock kept in a file (`DRIVER`), so
no outcome depends on how fast the machine is (m7-flaketest1). No real herdr is ever called: PATH starts with the fake, and `HERDR_SOCKET_PATH` is dropped.
"""

import argparse
import fcntl
import json
import os
import signal
import subprocess
import sys
import textwrap
import time
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "tools"))
import session_cycle as sc  # noqa: E402


@pytest.fixture(autouse=True)
def _outside_herdr(monkeypatch):
    """The suite runs the same inside a live herdr pane (HERDR_*, and a worker's MML_*) as outside one: no test sees them
    unless it sets them itself (`Env.env(HERDR_PANE_ID=...)` does, for the subprocess)."""
    for key in [k for k in os.environ if k.startswith(("HERDR_", "MML_"))]:
        monkeypatch.delenv(key)


PANE = "wT:p1"
TERM = "term_T1"  # the terminal the orchestrator's pane is pinned to (m7-cycle r6)


# -- layer 1: Cycle against a simulated agent on a virtual clock -----------------------------------------------

class SimClock:
    def __init__(self):
        self.t = 0.0
        self.hooks = []

    def now(self):
        return self.t

    def sleep(self, s):
        self.t += s
        for h in list(self.hooks):
            h(self.t)


class SimHerdr:
    """One claude agent in PANE. `events` is [(time, fields)] applied as the virtual clock passes them; /clear and
    prompts react like Claude Code does unless told to ignore them."""

    def __init__(self, clock, status="done", events=(), clear="works", prompt_lands_after=1, screen="",
                 keep_name=False, rename_fails=0, rename_ignored=0):
        self.clock, self.calls = clock, []
        self.a = {"pane_id": PANE, "terminal_id": TERM, "agent": "claude", "agent_status": status, "cwd": "/co", "name": "mml-orchestrator", "interactive_ready": True,
                  "agent_session": {"kind": "id", "value": "old"}, "state_change_seq": 1, "completion_seq": 0,
                  "terminal_title_stripped": "MML Orchestrator"}
        self.events = sorted(events, key=lambda e: e[0])
        self.clear, self.lands_after, self.prompts, self.screen_text = clear, prompt_lands_after, 0, screen
        self.keep_name, self.rename_fails, self.rename_ignored = keep_name, rename_fails, rename_ignored
        self.pane_terminal = None  # what `pane get` reports as the terminal (None: TERM)
        self.screen_reads, self.screen_ok_reads = 0, None  # screen_ok_reads: reads that succeed before every later one fails
        self.prompt_text, self.prompt_reads, self.prompt_fails = "", 0, False  # the styled screen Cycle.poll judges a null interactive_ready by
        clock.hooks.append(self.tick)

    def set(self, **f):
        self.a.update(f)
        if isinstance(self.a.get("state_change_seq"), int):
            self.a["state_change_seq"] += 1

    def tick(self, t):
        while self.events and self.events[0][0] <= t:
            self.set(**self.events.pop(0)[1])

    def at(self, delay, **f):
        self.events.append((self.clock.t + delay, f))
        self.events.sort(key=lambda e: e[0])

    def agent(self, pane):
        self.calls.append(("get", pane))
        if pane != PANE:
            return None  # a name is not accepted after the /clear: only the pane id
        return None if self.a is None else json.loads(json.dumps(self.a))

    def pane(self, pane):
        """`pane get`: used for the terminal only when the agent record carries none."""
        self.calls.append(("pane", pane))
        if pane != PANE:
            raise OSError("herdr pane get failed (simulated: no such pane)")
        return {"pane_id": PANE, "terminal_id": self.pane_terminal if self.pane_terminal is not None else TERM, "terminal_title_stripped": "pane"}

    def prompt(self, pane, text):
        self.calls.append(("prompt", pane, text))
        if text == "/clear":
            if self.clear == "works":
                extra = {} if self.keep_name else {"name": None}
                self.at(0.5, agent_session={"kind": "id", "value": "new"}, agent_status="working", **extra)
                self.at(3.0, agent_status="idle")
                self.screen_text = "Welcome\nfresh"
            return
        self.prompts += 1
        if self.prompts >= self.lands_after:
            self.at(0.5, agent_status="working")

    def keys(self, pane, *keys):
        self.calls.append(("keys", pane) + keys)

    def rename(self, pane, name):
        self.calls.append(("rename", pane, name))
        if pane != PANE:
            raise OSError("herdr agent rename failed (simulated: no such pane)")
        if self.rename_fails:
            if isinstance(self.rename_fails, int) and not isinstance(self.rename_fails, bool):
                self.rename_fails -= 1
            raise OSError("herdr agent rename failed (simulated)")
        if self.rename_ignored:
            if isinstance(self.rename_ignored, int) and not isinstance(self.rename_ignored, bool):
                self.rename_ignored -= 1
            return
        if self.a is not None:
            self.set(name=name)

    def screen(self, pane):
        self.screen_reads += 1
        if self.screen_ok_reads is not None and self.screen_reads > self.screen_ok_reads:
            raise OSError("herdr agent read failed (simulated)")  # what the real Herdr.screen() does
        return self.screen_text

    def prompt_screen(self, pane):
        self.calls.append(("prompt_screen", pane))
        self.prompt_reads += 1
        if self.prompt_fails:
            raise OSError("herdr agent read failed (simulated)")
        return self.prompt_text() if callable(self.prompt_text) else self.prompt_text

    def sent(self):
        return [c for c in self.calls if c[0] in ("prompt", "keys")]


def opts(**kw):
    d = dict(prompt=sc.DEFAULT_PROMPT, settle=10.0, timeout=15.0, max_handoff_age=60.0, dry_run=False, poll=1.0, clear_timeout=30.0,
             ready_settle=3.0, ready_timeout=120.0, land_timeout=10.0,
             answer_quiet=5.0, ignore_answer=False)
    d.update(kw)
    return argparse.Namespace(**d)


@pytest.fixture
def checkout(tmp_path):
    co = tmp_path / "co"
    co.mkdir()
    (co / "HANDOFF.md").write_text("handoff\n")
    return co


def make(checkout, tmp_path, **kw):
    clock = SimClock()
    o = kw.pop("o", opts())
    sim = SimHerdr(clock, **kw)
    sim.a["cwd"] = str(checkout)
    log = sc.Log(tmp_path / "cycle.log")
    return sc.Cycle(sim, log, clock, PANE, TERM, checkout, o), sim, clock


def sent_texts(sim):
    return [c[2] for c in sim.sent() if c[0] == "prompt"]


def log_text(tmp_path):
    return (tmp_path / "cycle.log").read_text()


def test_full_cycle_sends_clear_by_pane_id_then_the_pickup_prompt(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    cyc.run()
    assert [c[:3] for c in sim.sent()] == [("prompt", PANE, "/clear"), ("prompt", PANE, sc.DEFAULT_PROMPT)]
    assert not any(c[1] == "mml-orchestrator" for c in sim.calls)  # never by the name that /clear loses
    assert "Cycle done" in log_text(tmp_path)


def test_waits_through_a_working_state_and_settles_before_clear(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(20, {"agent_status": "done"})])
    sent_at = []
    orig = sim.prompt
    sim.prompt = lambda p, t: (sent_at.append((t, clock.t)), orig(p, t))
    cyc.run()
    assert sent_at[0][0] == "/clear"
    assert 20 + 10 <= sent_at[0][1] < 20 + 10 + 2  # the end of the turn plus the settle time, not a moment earlier


def test_any_working_state_restarts_the_settle_time(checkout, tmp_path):
    ev = [(0, {"agent_status": "done"}), (8, {"agent_status": "working"}), (9, {"agent_status": "done"})]
    cyc, sim, clock = make(checkout, tmp_path, events=ev)
    sent_at = []
    orig = sim.prompt
    sim.prompt = lambda p, t: (sent_at.append((t, clock.t)), orig(p, t))
    cyc.run()
    assert sent_at[0][1] >= 9 + 10  # counted from the blip's end, not from t=0


def test_a_working_state_restarts_the_settle_time_without_a_change_counter(checkout, tmp_path):
    ev = [(8, {"agent_status": "working"}), (9, {"agent_status": "done"})]
    cyc, sim, clock = make(checkout, tmp_path, events=ev)
    sim.set = lambda **f: sim.a.update(f)  # an older herdr: no state_change_seq to go by
    sent_at = []
    orig = sim.prompt
    sim.prompt = lambda p, t: (sent_at.append((t, clock.t)), orig(p, t))
    cyc.run()
    assert sent_at[0][1] >= 9 + 10


def test_a_state_change_between_two_polls_also_restarts_the_settle_time(checkout, tmp_path):
    # working and back to done inside one poll interval: both polls show 'done' but the change counter moved
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a["state_change_seq"] = 1
    sent_at = []
    orig = sim.prompt
    sim.prompt = lambda p, t: (sent_at.append((t, clock.t)), orig(p, t))
    clock.hooks.append(lambda t: sim.set() if abs(t - 7) < 0.01 else None)
    cyc.run()
    assert sent_at[0][1] >= 7 + 10


def test_blocked_is_not_idle(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="blocked", events=[(40, {"agent_status": "idle"})])
    cyc.run()
    assert sim.sent()[0][2] == "/clear" and clock.t >= 50


def test_the_new_session_must_be_ready_before_the_pickup_prompt(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    times = []
    orig = sim.prompt
    sim.prompt = lambda p, t: (times.append((t, clock.t)), orig(p, t))
    cyc.run()
    clear_t, pick_t = times[0][1], times[1][1]
    assert pick_t >= clear_t + 3.0 + 3.0  # the fresh session works for a while, then idles, then the ready settle


def test_a_clear_that_does_not_change_the_session_fails_and_sends_nothing_else(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, clear="ignored")
    with pytest.raises(sc.Failed, match="/clear did not take"):
        cyc.run()
    assert [c[2] for c in sim.sent()] == ["/clear"]


def test_without_a_session_id_the_screen_judges_the_clear(checkout, tmp_path):
    long = "\n".join(f"a long line of the old conversation number {i}" for i in range(6))
    cyc, sim, clock = make(checkout, tmp_path, screen=long)
    sim.a["agent_session"] = None
    cyc.run()
    assert "the screen shows a fresh session" in log_text(tmp_path)
    cyc, sim, clock = make(checkout, tmp_path, screen=long, clear="ignored")
    sim.a["agent_session"] = None
    sim.screen_text = long
    with pytest.raises(sc.Failed, match="did not take"):
        cyc.run()


def test_a_prompt_that_does_not_land_is_retried_once_after_clearing_the_input_line(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=2)
    cyc.run()
    assert [c[:3] for c in sim.sent()][1:] == [("prompt", PANE, sc.DEFAULT_PROMPT), ("keys", PANE, "ctrl+u"), ("prompt", PANE, sc.DEFAULT_PROMPT)]


def test_a_prompt_that_never_lands_fails_after_one_retry(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    with pytest.raises(sc.Failed, match="did not land after one retry"):
        cyc.run()
    assert [c[2] for c in sim.sent() if c[0] == "prompt"] == ["/clear", sc.DEFAULT_PROMPT, sc.DEFAULT_PROMPT]


def test_the_prompt_can_be_overridden(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(prompt="/pickup quickly"))
    cyc.run()
    assert sim.sent()[-1][2] == "/pickup quickly"


def test_the_overall_timeout_fails_while_the_agent_keeps_working(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", o=opts(timeout=1))
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


def test_a_pane_that_stops_being_the_orchestrator_aborts_before_anything_is_sent(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(5, {"cwd": "/elsewhere"})])
    with pytest.raises(sc.Failed, match="pane changed"):
        cyc.run()
    assert sim.sent() == []


def test_a_stale_handoff_at_send_time_refuses(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(max_handoff_age=1), status="working", events=[(30, {"agent_status": "done"})])
    os.utime(checkout / "HANDOFF.md", (time.time() - 50, time.time() - 50))  # 50 s old: fresh enough at the start only
    clock.hooks.append(lambda t: os.utime(checkout / "HANDOFF.md", (time.time() - 61, time.time() - 61)) if t >= 25 else None)
    with pytest.raises(sc.Refused, match="fresh"):
        cyc.run()
    assert sim.sent() == []


def test_an_answer_saved_while_the_cycle_waits_refuses_before_the_clear(checkout, tmp_path):
    """m7-sluser1: the user answers while the detached cycle waits for the turn to end: no /clear."""
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    stamp = checkout / sc.ANSWER_STAMP
    stamp.parent.mkdir(parents=True)
    clock.hooks.append(lambda t: stamp.write_text(json.dumps({"time": time.time()})) if t >= 20 else None)
    with pytest.raises(sc.Refused, match="user answer"):
        cyc.run()
    assert sim.sent() == []


BAD_TITLES = ["<missing>", None, False, 0, 7, ["MML Coder"]]


@pytest.mark.parametrize("bad", BAD_TITLES, ids=repr)
def test_a_title_that_turns_unusable_before_a_send_aborts_with_nothing_sent(checkout, tmp_path, bad):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    clock.hooks.append(lambda t: (sim.a.pop("terminal_title_stripped", None) if bad == "<missing>" else sim.a.update(terminal_title_stripped=bad)) if t >= 5 else None)
    with pytest.raises(sc.Failed, match="pane changed"):
        cyc.run()
    assert sim.sent() == []


def test_a_valid_empty_title_is_still_a_title(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a["terminal_title_stripped"] = ""
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


def test_dry_run_sends_and_waits_for_nothing(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", o=opts(dry_run=True))
    cyc.run()
    assert sim.sent() == [] and clock.t == 0
    assert "dry run: would" in log_text(tmp_path)


# -- m7-cycle r2: the gate before every send, the lifecycle of a prompt, a failed read, the deadline ----------------

LONG = "\n".join(f"a long line of the old conversation number {i}" for i in range(6))


def test_activity_during_the_screen_read_before_the_clear_restarts_the_settle(checkout, tmp_path):
    # no session id: the screen is read before /clear (up to 30 s); the agent starts working meanwhile
    cyc, sim, clock = make(checkout, tmp_path, screen=LONG)
    sim.a["agent_session"] = None
    state_at_send, reads = [], []
    orig_screen, orig_prompt = sim.screen, sim.prompt

    def screen(pane):
        reads.append(clock.t)
        if len(reads) == 1:
            sim.set(agent_status="working")
            sim.at(2, agent_status="done")  # the notification turn ends 2 s later
        return orig_screen(pane)

    sim.screen = screen
    sim.prompt = lambda p, t: (state_at_send.append((t, sim.a["agent_status"], clock.t)), orig_prompt(p, t))
    cyc.run()
    t, status, when = state_at_send[0]
    assert t == "/clear" and status == "done"  # never while the agent was working
    assert when >= reads[0] + 2 + cyc.o.settle  # a new settle counted from the end of that activity
    assert len(reads) >= 2


def test_the_retry_is_not_sent_to_a_pane_that_became_a_worker_during_the_landing_wait(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        if t == sc.DEFAULT_PROMPT and sim.prompts == 1:
            sim.at(10.5, name="mml-coder2")  # after the last poll of the landing wait, before the retry
        return r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="pane changed"):
        cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert not [c for c in sim.sent() if c[0] == "keys"]  # not even the ctrl+u


def test_a_turn_that_finished_before_the_first_poll_counts_as_landed(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        if t == sc.DEFAULT_PROMPT:
            sim.calls.append(("prompt", p, t))
            sim.prompts += 1
            sim.set(agent_status="working")
            sim.set(agent_status="idle")  # a whole turn inside the submit call
            return None
        return orig(p, t)

    sim.prompt = prompt
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]  # sent once
    assert not [c for c in sim.sent() if c[0] == "keys"]


def test_a_completed_turn_counted_by_the_agent_is_delivery_without_a_state_change_seen(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        if t == sc.DEFAULT_PROMPT:
            sim.calls.append(("prompt", p, t))
            sim.a["completion_seq"] = 3  # herdr counted a finished turn; the state counter we polled before did not move
            return None
        return orig(p, t)

    sim.prompt = prompt
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


def test_the_prompt_commands_own_answer_can_show_the_turn(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        if t == sc.DEFAULT_PROMPT:
            sim.calls.append(("prompt", p, t))
            return dict(sim.a, agent_status="working")  # the snapshot herdr answered with
        return orig(p, t)

    sim.prompt = prompt
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


def test_a_prompt_with_no_sign_of_a_turn_is_still_retried_once(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=2)
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT, sc.DEFAULT_PROMPT]


def test_a_failed_screen_read_is_not_proof_that_the_clear_took(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, screen=LONG, clear="ignored")
    sim.a["agent_session"] = None
    sim.screen_ok_reads = 1  # the read before the /clear works, every later one fails
    with pytest.raises(sc.Failed, match="did not take"):
        cyc.run()
    assert sent_texts(sim) == ["/clear"]  # no pickup prompt into the old session


def test_a_blank_screen_is_not_proof_either(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, screen=LONG, clear="ignored")
    sim.a["agent_session"] = None
    reads = []
    sim.screen = lambda pane: (reads.append(1), LONG if len(reads) == 1 else "")[1]
    with pytest.raises(sc.Failed, match="did not take"):
        cyc.run()
    assert sent_texts(sim) == ["/clear"]


def test_without_a_session_id_and_an_unreadable_screen_nothing_is_sent(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, screen=LONG)
    sim.a["agent_session"] = None
    sim.screen_ok_reads = 0
    with pytest.raises(sc.Failed, match="could not be verified"):
        cyc.run()
    assert sim.sent() == []


def test_the_deadline_expires_during_the_landing_wait_and_no_retry_follows(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99, o=opts(timeout=0.3))  # 18 s
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert not [c for c in sim.sent() if c[0] == "keys"]
    assert clock.t <= 18 + 1e-6  # sleeps are cut at the deadline, polling stops there


def test_a_herdr_call_never_outlives_the_overall_deadline(monkeypatch):
    clock, given = SimClock(), []

    def run(argv, timeout, **kw):
        given.append(timeout)
        raise subprocess.TimeoutExpired(argv, timeout)

    monkeypatch.setattr(sc.subprocess, "run", run)
    clock.child_timeout = sc.Clock().child_timeout  # the real clock's answer: the time left, unchanged
    h = sc.Herdr(clock=clock)
    assert h.run("agent", "get", PANE)[0] == 124 and given == [30]  # no deadline yet: the call's own limit
    clock.t, h.limit = 100.0, 100.5
    assert h.run("agent", "get", PANE)[0] == 124 and given == [30, 0.5]  # cut to the time left
    h.limit = 1000.0
    assert h.run("agent", "get", PANE)[0] == 124 and given == [30, 0.5, 30]
    for limit in (100.0, 99.0):
        h.limit = limit
        assert h.run("agent", "get", PANE)[0] == 124 and len(given) == 3  # not even started


def test_a_hung_herdr_call_is_killed_at_its_limit(tmp_path, monkeypatch):
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir()
    (bin_dir / "herdr").write_text("#!/bin/sh\nexec sleep 600\n")  # a call that is not cut ends on its own, with exit 0
    (bin_dir / "herdr").chmod(0o755)
    monkeypatch.setenv("PATH", f"{bin_dir}:{os.environ['PATH']}")
    assert sc.Herdr(timeout=0.2).run("agent", "get", PANE) == (124, None, "timeout")


def test_the_command_runs_on_the_machines_monotonic_clock(monkeypatch):
    slept = []
    monkeypatch.setattr(sc.time, "monotonic", lambda: 41.5)
    monkeypatch.setattr(sc.time, "sleep", slept.append)
    clock = sc.Clock()
    clock.sleep(2.5)
    assert clock.now() == 41.5 and slept == [2.5] and clock.child_timeout(7.0) == 7.0
    assert isinstance(sc.Herdr().clock, sc.Clock)


# -- layer 2: the command against a fake herdr on PATH -------------------------------------------------------------

HANG = 600  # real seconds: ends a test that would hang, never decides an outcome

# The command as the tests run it: tools/session_cycle.py's own main(), its clock replaced by one in the file $FAKE_CLOCK that
# only a sleep moves on (the fake herdr dates its events by the same file), and the detached copy started through this file
# too. While $FAKE_CLOCK.hold exists a sleep waits before it moves the clock: a test holds a detached copy inside its cycle.
DRIVER = textwrap.dedent(
    r'''
    import os, sys, time

    sys.path.insert(0, os.environ["CYCLE_TOOLS"])
    import session_cycle as sc

    PATH, HANG = os.environ["FAKE_CLOCK"], float(os.environ["CYCLE_HANG"])


    class FileClock:
        def now(self):
            with open(PATH) as f:
                return float(f.read())

        def sleep(self, s):
            end = time.monotonic() + HANG
            while os.path.exists(PATH + ".hold"):
                if time.monotonic() > end:
                    sys.exit("the test never let the clock go")
                time.sleep(0.01)
            t = self.now() + s
            with open(PATH + ".new", "w") as f:
                f.write(repr(t))
            os.replace(PATH + ".new", PATH)

        def child_timeout(self, s):
            return HANG


    sc.Clock = FileClock
    sc.__file__ = os.path.abspath(__file__)
    sys.exit(sc.main())
    '''
).lstrip()

FAKE = textwrap.dedent(
    r'''
    #!/usr/bin/env python3
    import fcntl, json, os, sys

    path = os.environ["FAKE_STATE"]


    def save(st):  # renamed into place: a reader, or a kill in the middle, never finds half a file
        with open(path + ".new", "w") as f:
            json.dump(st, f)
        os.replace(path + ".new", path)


    with open(path + ".lock", "w") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        st = json.load(open(path))
        args = sys.argv[1:]
        if args[:1] == ["--session"]:
            args = args[2:]
        st["calls"].append(args)
        now = float(open(os.environ["FAKE_CLOCK"]).read())
        for ev in st["events"]:
            if not ev.get("done") and ev["at"] <= now:
                ev["done"] = True
                a = st["agents"].get(ev["pane"])
                if a is not None:
                    a.update(ev["set"])
                    if isinstance(a.get("state_change_seq"), int):
                        a["state_change_seq"] += 1

        def later(pane, delay, **f):
            st["events"].append({"at": now + delay, "pane": pane, "set": f})

        def err(code):
            print(json.dumps({"id": "x", "error": {"code": code, "message": code}}), file=sys.stderr)
            save(st)
            sys.exit(1)

        def resolve(target):
            for pid, a in st["agents"].items():
                if target == pid or (a.get("name") and target == a["name"]):
                    return pid
            err("agent_not_found")

        out = None
        if args[:2] == ["agent", "get"]:
            if st.get("get_fails"):
                print("boom", file=sys.stderr)
                save(st)
                sys.exit(3)
            pid = resolve(args[2])
            rec = dict(st["agents"][pid], pane_id=pid)
            for k, v in st.get("get_override", {}).items():  # a scenario's field overrides for every answer; "DELETE" removes the field
                if v == "DELETE":
                    rec.pop(k, None)
                else:
                    rec[k] = v
            out = {"id": "x", "result": {"agent": rec, "type": "agent_info"}}
        elif args[:2] == ["pane", "get"]:
            p = st.get("panes", {}).get(args[2])
            if p is None and args[2] in st["agents"] and args[2] not in st.get("pane_missing", []):  # a pane that hosts an agent answers `pane get` with the terminal under it
                a_ = st["agents"][args[2]]
                p = {"terminal_id": st.get("pane_terminal", {}).get(args[2], a_.get("terminal_id", "term_" + args[2])),
                     "terminal_title_stripped": a_.get("terminal_title_stripped", "")}
            if p is None:
                err("pane_not_found")
            out = {"id": "x", "result": {"pane": p if st.get("panes_literal") else dict(p, pane_id=args[2]), "type": "pane_info"}}
        elif args[:2] == ["agent", "prompt"]:
            pid = resolve(args[2])
            text = args[3]
            if text == "/clear":
                st["clears"] = st.get("clears", 0) + 1
                if not st.get("ignore_clear"):
                    upd = {"agent_session": {"kind": "id", "value": "new"}, "agent_status": "working"}
                    if not st.get("keep_name_on_clear"):
                        upd["name"] = None
                    later(pid, 0.3, **upd)
                    later(pid, 0.6, agent_status="idle")
            else:
                st["prompts"] = st.get("prompts", 0) + 1
                if st["prompts"] > st.get("ignore_prompts", 0):
                    later(pid, 0.2, agent_status="working")
            out = {"id": "x", "result": {"type": "ok"}}
        elif args[:2] == ["agent", "list"]:
            agents = []
            for pid, a in st["agents"].items():
                rec = dict(a, pane_id=pid)
                if rec.get("name") is None:
                    rec.pop("name", None)
                agents.append(rec)
            out = {"id": "x", "result": {"agents": agents, "type": "agent_list"}}
        elif args[:2] == ["agent", "rename"]:
            pid = resolve(args[2])
            new_name = args[3]
            fail = st.get("rename_fails", 0)
            if fail:
                if isinstance(fail, int) and not isinstance(fail, bool):
                    st["rename_fails"] = fail - 1
                err("rename_failed")
            ign = st.get("rename_ignored", 0)
            if ign:
                if isinstance(ign, int) and not isinstance(ign, bool):
                    st["rename_ignored"] = ign - 1
            else:
                st["agents"][pid]["name"] = new_name
                if isinstance(st["agents"][pid].get("state_change_seq"), int):
                    st["agents"][pid]["state_change_seq"] += 1
            out = {"id": "x", "result": {"type": "ok"}}
        elif args[:2] == ["agent", "send-keys"]:
            pid = resolve(args[2])
            out = {"id": "x", "result": {"type": "ok"}}
        elif args[:2] == ["agent", "read"]:
            resolve(args[2])
            print(st.get("screen", ""))
            save(st)
            sys.exit(0)
        else:
            err("unknown_command")
        save(st)
        print(json.dumps(out))
    '''
).lstrip()


class Env:
    def __init__(self, tmp_path):
        self.tmp = tmp_path
        self.co = tmp_path / "co"
        self.co.mkdir()
        (self.co / "HANDOFF.md").write_text("handoff\n")
        self.bin = tmp_path / "bin"
        self.bin.mkdir()
        (self.bin / "herdr").write_text("#!" + sys.executable + "\n" + FAKE.split("\n", 1)[1])
        (self.bin / "herdr").chmod(0o755)
        self.driver = tmp_path / "cycle_driver.py"
        self.driver.write_text(DRIVER)
        self.state = tmp_path / "state.json"
        self.clock = tmp_path / "clock"
        self.clock.write_text("0.0")
        self.hold = tmp_path / "clock.hold"
        self.cache = tmp_path / "cache"
        self.st = {"calls": [], "events": [], "agents": {
            PANE: {"agent": "claude", "terminal_id": TERM, "agent_status": "done", "cwd": str(self.co), "name": "mml-orchestrator", "interactive_ready": True,
                   "agent_session": {"kind": "id", "value": "old"}, "state_change_seq": 1, "completion_seq": 0,
                   "terminal_title_stripped": "MML Orchestrator"}}}
        self.save()

    def save(self):
        new = self.state.with_name("state.json.env")
        new.write_text(json.dumps(self.st))
        os.replace(new, self.state)

    def load(self):
        return json.loads(self.state.read_text())

    def now(self):
        return float(self.clock.read_text())

    def agent(self, **kw):
        self.st["agents"][PANE].update(kw)
        self.save()

    def env(self, **extra):
        e = {k: v for k, v in os.environ.items() if not k.startswith(("HERDR_", "MML_"))}
        e.update(PATH=f"{self.bin}:{e['PATH']}", FAKE_STATE=str(self.state), FAKE_CLOCK=str(self.clock),
                 CYCLE_TOOLS=str(REPO / "tools"), CYCLE_HANG=str(HANG), XDG_CACHE_HOME=str(self.cache))
        e.update(extra)
        return e

    def argv(self, *args):
        return [sys.executable, str(self.driver), "--checkout", str(self.co)] + ([] if "--pane" in args else ["--pane", PANE]) + list(args)

    def run(self, *args, env=None, cwd=None):
        return subprocess.run(self.argv(*args), capture_output=True, text=True, env=env or self.env(), cwd=cwd, timeout=HANG)

    def wait_log(self, text):
        """The log once it holds `text` (a detached copy writes it), or as it is after HANG."""
        end = time.monotonic() + HANG
        while text not in self.log() and time.monotonic() < end:
            time.sleep(0.02)
        return self.log()

    def log(self):
        p = self.cache / "mml-cycle.log"
        return p.read_text() if p.exists() else ""

    def sends(self):
        return [c for c in self.load()["calls"] if c[:2] in (["agent", "prompt"], ["agent", "send-keys"])]


FAST = ["--settle", "0.4", "--poll", "0.1", "--ready-settle", "0.2", "--land-timeout", "2", "--clear-timeout", "5"]


@pytest.fixture
def env(tmp_path):
    e = Env(tmp_path)
    yield e
    e.hold.unlink(missing_ok=True)  # a failed test leaves no copy waiting


def test_the_fakes_state_file_is_replaced_whole(env):
    """A reader that opened the file before a call finds the old state in it, complete: the fake never truncates it (the
    release's red runs read it empty, m7-flaketest1)."""
    for argv in (["agent", "get", PANE], ["agent", "get", "nobody"], ["agent", "read", PANE], ["agent", "list"]):
        calls = env.load()["calls"]
        with open(env.state) as before:
            subprocess.run(["herdr", *argv], capture_output=True, env=env.env(), timeout=HANG)
            assert json.load(before)["calls"] == calls
        assert env.load()["calls"] == calls + [argv]
    env.st["get_fails"] = True
    with open(env.state) as before:
        env.save()
        assert "get_fails" not in json.load(before)
    with open(env.state) as before:
        subprocess.run(["herdr", "agent", "get", PANE], capture_output=True, env=env.env(), timeout=HANG)
        assert json.load(before)["calls"] == [] and len(env.load()["calls"]) == 1


def test_foreground_cycle_against_the_fake_herdr(env):
    env.st["events"] = [{"at": 0, "pane": PANE, "set": {"agent_status": "working"}}, {"at": 0.8, "pane": PANE, "set": {"agent_status": "done"}}]
    env.save()
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    sends = env.sends()
    assert [s[3] for s in sends if s[1] == "prompt"] == ["/clear", sc.DEFAULT_PROMPT]
    assert all(s[2] == PANE for s in sends)  # by pane id
    assert "Cycle done" in env.log()


def test_foreground_retry_against_the_fake_herdr(env):
    env.st["ignore_prompts"] = 1
    env.save()
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    kinds = [(s[1], s[3] if s[1] == "prompt" else s[3]) for s in env.sends()]
    assert kinds == [("prompt", "/clear"), ("prompt", sc.DEFAULT_PROMPT), ("send-keys", "ctrl+u"), ("prompt", sc.DEFAULT_PROMPT)]


def test_a_clear_that_does_not_take_is_exit_1(env):
    env.st["ignore_clear"] = True
    env.save()
    r = env.run("--foreground", "--clear-timeout", "1", *FAST[:-2])
    assert r.returncode == 1 and "did not take" in r.stderr
    assert len(env.sends()) == 1


def test_the_overall_timeout_is_exit_1_and_sends_nothing(env):
    env.agent(agent_status="working")
    r = env.run("--foreground", "--timeout", "0.02", *FAST)
    assert r.returncode == 1 and "overall timeout" in r.stderr
    assert env.sends() == []


def test_dry_run_sends_nothing_and_does_not_wait(env):
    env.agent(agent_status="working")
    r = env.run("--dry-run")
    assert r.returncode == 0 and env.now() == 0, r.stderr
    assert env.sends() == [] and "dry run: would" in env.log()
    assert not any(c[:2] == ["agent", "prompt"] for c in env.load()["calls"])


@pytest.mark.parametrize("change,msg", [
    ({"agent": "codex"}, "not claude"),
    ({"cwd": "/somewhere/else"}, "not in this checkout"),
    ({"name": "mml-coder3"}, "worker"),
    ({"name": "mml-reviewer"}, "worker"),
    ({"name": "mml-reviewer2"}, "worker"),
    ({"name": "mml-automater"}, "worker"),
    ({"name": None, "terminal_title_stripped": "MML Automater"}, "worker's title"),
    ({"name": None, "terminal_title_stripped": "MML Coder 2"}, "worker's title"),
    ({"name": None, "terminal_title_stripped": "MML Reviewer 3"}, "worker's title"),
])
def test_guards_refuse_with_exit_2_and_send_nothing(env, change, msg):
    env.agent(**change)
    r = env.run(*FAST)
    assert r.returncode == 2 and msg in r.stderr, r.stderr
    assert env.sends() == [] and "REFUSED" in env.log()


def set_title(env, pane, bad):
    rec = env.st["agents"][pane]
    if bad == "<missing>":
        rec.pop("terminal_title_stripped", None)
    else:
        rec["terminal_title_stripped"] = bad
    env.save()


@pytest.mark.parametrize("bad", BAD_TITLES, ids=repr)
@pytest.mark.parametrize("name", ["mml-orchestrator", None])
def test_an_unusable_title_on_the_target_is_refused(env, bad, name):
    env.agent(name=name)
    set_title(env, PANE, bad)
    r = env.run(*FAST)
    assert r.returncode == 2 and "no usable title" in r.stderr, r.stderr
    assert env.sends() == []


def test_a_valid_empty_title_on_the_target_is_accepted(env):
    set_title(env, PANE, "")
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr


@pytest.mark.parametrize("bad", BAD_TITLES, ids=repr)
def test_an_unusable_title_on_a_calling_pane_with_an_agent_is_refused(env, bad):
    env.st["agents"]["wT:p2"] = {"agent": "claude", "agent_status": "idle", "cwd": str(env.co), "name": None, "state_change_seq": 1,
                                 "terminal_title_stripped": "MML Coder 2"}
    set_title(env, "wT:p2", bad)
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and "no usable title" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("pane_rec,msg", [
    ({"terminal_title_stripped": "MML Coder 2"}, "worker's title"),
    ({"terminal_title_stripped": "MML Automater | MML1"}, "worker's title"),
    ({}, "no usable title"),
    ({"terminal_title_stripped": None}, "no usable title"),
    ({"terminal_title_stripped": False}, "no usable title"),
    ({"terminal_title_stripped": 7}, "no usable title"),
    (None, "cannot identify the calling pane"),
])
def test_a_calling_pane_without_an_agent_is_judged_by_its_pane_title(env, pane_rec, msg):
    env.st["panes"] = {} if pane_rec is None else {"wT:p2": pane_rec}
    env.save()
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and msg in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("title", ["", "zsh", "MML Orchestrator"])
def test_a_calling_pane_without_an_agent_and_a_usable_title_is_fine(env, title):
    env.st["panes"] = {"wT:p2": {"terminal_title_stripped": title}}
    env.save()
    r = env.run("--foreground", *FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 0, r.stderr


def test_a_pane_without_an_agent_is_refused(env):
    r = env.run("--pane", "wT:p9")
    assert r.returncode == 2 and "hosts no agent" in r.stderr and env.sends() == []


def test_a_herdr_that_fails_is_a_setup_error(env):
    env.st["get_fails"] = True
    env.save()
    r = env.run(*FAST)
    assert r.returncode == 2 and env.sends() == []


def test_pane_is_required(env):
    r = subprocess.run([sys.executable, str(REPO / "tools" / "session_cycle.py")], capture_output=True, text=True, env=env.env())
    assert r.returncode == 2 and "--pane" in r.stderr


def test_a_worker_role_environment_is_refused(env):
    r = env.run(*FAST, env=env.env(MML_ROLE="coder"))
    assert r.returncode == 2 and "MML_ROLE" in r.stderr and env.sends() == []


def test_a_call_from_a_worker_pane_cannot_cycle_the_orchestrator(env):
    env.st["agents"]["wT:p2"] = {"agent": "claude", "agent_status": "idle", "cwd": str(env.co), "name": "mml-coder2", "state_change_seq": 1,
                                 "terminal_title_stripped": "MML Coder 2"}
    env.save()
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and "worker" in r.stderr and env.sends() == []


def test_a_call_from_the_orchestrator_pane_itself_is_fine(env):
    r = env.run("--foreground", *FAST, env=env.env(HERDR_PANE_ID=PANE))
    assert r.returncode == 0, r.stderr


def test_missing_handoff_is_refused(env):
    (env.co / "HANDOFF.md").unlink()
    r = env.run(*FAST)
    assert r.returncode == 2 and "missing" in r.stderr and env.sends() == []


def test_stale_handoff_is_refused(env):
    old = time.time() - 61 * 60
    os.utime(env.co / "HANDOFF.md", (old, old))
    r = env.run(*FAST)
    assert r.returncode == 2 and "fresh" in r.stderr and env.sends() == []
    r = env.run("--foreground", "--max-handoff-age", "120", *FAST)  # the limit is an option
    assert r.returncode == 0, r.stderr


def test_a_cycle_within_five_minutes_of_a_saved_user_answer_is_refused(env):
    """m7-sluser1: tools/orch/answer.py's stamp holds the cycle for --answer-quiet minutes (default 5); --ignore-answer overrides."""
    stamp = env.co / ".team/orch/last-answer.json"
    stamp.parent.mkdir(parents=True)
    stamp.write_text(json.dumps({"time": time.time() - 60, "qid": "FOO-Q1"}))
    r = env.run(*FAST)
    assert r.returncode == 2 and "user answer was saved" in r.stderr and env.sends() == []
    r = env.run("--foreground", "--ignore-answer", *FAST)
    assert r.returncode == 0, r.stderr


def test_an_answer_older_than_the_quiet_time_or_no_stamp_does_not_hold_the_cycle(env):
    stamp = env.co / ".team/orch/last-answer.json"
    stamp.parent.mkdir(parents=True)
    stamp.write_text(json.dumps({"time": time.time() - 60, "qid": "FOO-Q1"}))
    r = env.run("--foreground", "--answer-quiet", "0.5", *FAST)  # 1 min old, quiet time 30 s
    assert r.returncode == 0, r.stderr


def test_answer_quiet_reads_the_stamp(tmp_path):
    (tmp_path / ".team/orch").mkdir(parents=True)
    sc.answer_quiet(tmp_path, 5, now=1000.0)                      # no stamp: nothing known, no refusal
    (tmp_path / sc.ANSWER_STAMP).write_text("not json")
    sc.answer_quiet(tmp_path, 5, now=1000.0)                      # unreadable: no refusal
    (tmp_path / sc.ANSWER_STAMP).write_text(json.dumps({"time": 1000.0 - 299}))
    with pytest.raises(sc.Refused, match="--ignore-answer"):
        sc.answer_quiet(tmp_path, 5, now=1000.0)
    sc.answer_quiet(tmp_path, 5, now=1000.0 + 2)                  # 5 min 1 s: free


def test_a_second_cycle_is_refused_while_one_holds_the_lock(env):
    env.cache.mkdir(parents=True)
    with open(env.cache / "mml-cycle.lock", "w") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        r = env.run(*FAST)
        r2 = env.run("--foreground", *FAST)
    assert r.returncode == 2 and r2.returncode == 2 and "lock" in r.stderr + r2.stderr
    assert env.sends() == []


def test_the_detached_copy_survives_a_kill_of_its_parents_process_group(env):
    env.st["events"] = [{"at": 0, "pane": PANE, "set": {"agent_status": "working"}}, {"at": 2.0, "pane": PANE, "set": {"agent_status": "done"}}]
    env.save()
    env.hold.touch()  # the copy cannot finish before the kill
    cmd = env.argv(*FAST)
    # the "orchestrator session": a shell in a process group of its own that starts the command, then would go on
    parent = subprocess.Popen(["bash", "-c", " ".join(map(str, ["exec"] + [__import__("shlex").quote(c) for c in cmd]))], env=env.env(),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, start_new_session=True)
    out, err = parent.communicate(timeout=HANG)
    assert parent.returncode == 0, err
    pid = int(out.split("pid ")[1].split(";")[0])
    assert os.getsid(pid) != os.getsid(os.getpid()) and os.getpgid(pid) == pid  # a session of its own
    try:
        os.killpg(parent.pid, signal.SIGKILL)  # the old session's process group is gone (the /clear's cleanup)
    except ProcessLookupError:
        pass
    os.kill(pid, 0)  # still alive
    env.hold.unlink()
    assert "Cycle done" in env.wait_log("Cycle done")
    assert [s[3] for s in env.sends() if s[1] == "prompt"] == ["/clear", sc.DEFAULT_PROMPT]


def test_the_detached_copy_holds_the_lock_until_it_ends(env):
    env.agent(agent_status="working")
    env.hold.touch()  # the copy stays inside its cycle
    r = env.run(*FAST, "--timeout", "0.05")
    assert r.returncode == 0 and "detached copy running" in r.stdout
    assert "timeout 0.05 min" in env.wait_log("timeout 0.05 min")  # the copy's first line, written with the lock taken
    r2 = env.run(*FAST)
    assert r2.returncode == 2 and "lock" in r2.stderr, r2.stderr
    env.hold.unlink()
    assert "FAILED: overall timeout" in env.wait_log("FAILED")  # the overall timeout ends the first one


def test_a_pane_given_by_agent_name_is_resolved_to_its_id_before_anything_is_sent(env):
    r = env.run("--pane", "mml-orchestrator", "--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    sends = env.sends()
    assert sends and all(s[2] == PANE for s in sends)  # the name is gone after the /clear; only the id works


def test_the_detached_copy_gets_the_resolved_pane(env):
    r = env.run("--pane=mml-orchestrator", *FAST)
    assert r.returncode == 0, r.stderr
    assert "Cycle done" in env.wait_log("Cycle done")
    assert all(s[2] == PANE for s in env.sends())


# -- m7-cycle r5: one strict parser per record kind; unknown always means refuse / abort / wait / do not send ------------

BAD_NAMES = [False, 7, ["mml-coder"], {"a": 1}]
BAD_PANE_IDS = ["<missing>", None, "", 7, False, "w T:p1"]
BAD_CWDS = ["<missing>", None, "", ".", "relative/dir", 7, False]
BAD_READY = ["<missing>", None, 0, 1, "false", "true", "yes"]


def raw_agent(**kw):
    """A well-formed raw agent record; `<missing>` as a value removes the field."""
    rec = {"pane_id": PANE, "agent": "claude", "agent_status": "done", "cwd": "/co", "name": "mml-orchestrator", "interactive_ready": True,
           "agent_session": {"kind": "id", "value": "s"}, "state_change_seq": 1, "completion_seq": 0, "terminal_title_stripped": "MML Orchestrator"}
    rec.update(kw)
    return {k: v for k, v in rec.items() if v != "<missing>"}


def test_the_agent_parser_accepts_the_documented_shapes():
    a = sc.parse_agent(raw_agent(), PANE)
    assert a["pane_id"] == PANE and a["name"] == "mml-orchestrator" and a["ready"] is True and a["state_seq"] == 1
    assert sc.parse_agent(raw_agent(name=None))["name"] is None  # an unnamed agent
    assert sc.parse_agent(raw_agent(name="<missing>"))["name"] is None  # herdr omits it
    assert sc.parse_agent(raw_agent(terminal_title_stripped=""))["title"] == ""
    assert sc.parse_agent(raw_agent(agent_session=None))["session"] is None
    assert sc.parse_agent(raw_agent(agent_session="<missing>"))["session"] is None


@pytest.mark.parametrize("field,bad", [("pane_id", b) for b in BAD_PANE_IDS] + [("name", b) for b in BAD_NAMES]
                         + [("terminal_title_stripped", b) for b in BAD_TITLES] + [("cwd", b) for b in BAD_CWDS]
                         + [("agent", b) for b in ("<missing>", None, "", 7, False)]
                         + [("agent_session", b) for b in (7, "id", ["x"])] + [("agent_session", {"value": 7})], ids=repr)
def test_the_agent_parser_rejects_a_malformed_identity_field(field, bad):
    if isinstance(bad, dict) and field == "agent_session":
        pass
    with pytest.raises(sc.Unusable):
        sc.parse_agent(raw_agent(**{field: bad}))


@pytest.mark.parametrize("rec", [None, "claude", [], 7])
def test_the_agent_parser_rejects_a_record_that_is_not_an_object(rec):
    with pytest.raises(sc.Unusable):
        sc.parse_agent(rec)


def test_the_agent_parser_rejects_another_panes_record():
    with pytest.raises(sc.Unusable, match="pinned"):
        sc.parse_agent(raw_agent(pane_id="wT:p2"), PANE)


@pytest.mark.parametrize("field", ["state_change_seq", "completion_seq"])
@pytest.mark.parametrize("bad", ["<missing>", None, "1", 1.5, True, [1]], ids=repr)
def test_an_unusable_activity_counter_is_unknown_and_never_counts_as_evidence(field, bad):
    a = sc.parse_agent(raw_agent(**{field: bad}))
    assert a["state_seq" if field == "state_change_seq" else "completion_seq"] is None
    # herdr omits completion_seq (or sends null) until the agent has completed a turn: absent is a known state, a mistyped one is not
    assert sc.has_counters(a) == (field == "completion_seq" and bad in ("<missing>", None))


@pytest.mark.parametrize("bad", BAD_READY, ids=repr)
def test_only_a_boolean_true_is_interactive_ready(bad):
    a = sc.parse_agent(raw_agent(interactive_ready=bad))
    assert a["ready"] is (None if bad in ("<missing>", None) else False) and not sc.is_ready(a)  # null/absent: "not reported" (m7-cycle r11)
    assert sc.is_ready(sc.parse_agent(raw_agent(interactive_ready=True)))
    assert not sc.is_ready(sc.parse_agent(raw_agent(interactive_ready=False)))


@pytest.mark.parametrize("bad", BAD_NAMES, ids=repr)
def test_a_name_that_turns_malformed_before_a_send_aborts_with_nothing_sent(checkout, tmp_path, bad):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    clock.hooks.append(lambda t: sim.a.update(name=bad) if t >= 5 else None)
    with pytest.raises(sc.Failed, match="pane changed"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("bad", BAD_PANE_IDS, ids=repr)
def test_a_record_without_the_pinned_pane_id_aborts_with_nothing_sent(checkout, tmp_path, bad):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    clock.hooks.append(lambda t: (sim.a.pop("pane_id", None) if bad == "<missing>" else sim.a.update(pane_id=bad)) if t >= 5 else None)
    with pytest.raises(sc.Failed, match="pane changed"):
        cyc.run()
    assert sim.sent() == []


def test_a_record_for_another_pane_aborts_even_when_it_is_well_formed(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    clock.hooks.append(lambda t: sim.a.update(pane_id="wT:p7") if t >= 5 else None)  # the name was reused by another pane's agent
    with pytest.raises(sc.Failed, match="pinned"):
        cyc.run()
    assert sim.sent() == []


def test_a_record_for_another_pane_after_the_clear_aborts_the_pickup(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        if t == "/clear":
            sim.at(1, pane_id="wT:p7")
        return r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="pinned"):
        cyc.run()
    assert sent_texts(sim) == ["/clear"]


@pytest.mark.parametrize("bad", BAD_CWDS, ids=repr)
def test_a_cwd_that_turns_malformed_before_a_send_aborts_with_nothing_sent(checkout, tmp_path, bad, monkeypatch):
    monkeypatch.chdir(checkout)  # "" and "." then resolve to the checkout itself, as when the cycle is launched from it
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    clock.hooks.append(lambda t: (sim.a.pop("cwd", None) if bad == "<missing>" else sim.a.update(cwd=bad)) if t >= 5 else None)
    with pytest.raises(sc.Failed, match="pane changed"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("bad", BAD_READY, ids=repr)
def test_without_a_positive_interactive_ready_nothing_is_sent(checkout, tmp_path, bad):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=1))
    sim.a.pop("interactive_ready") if bad == "<missing>" else sim.a.update(interactive_ready=bad)
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("bad", BAD_READY, ids=repr)
def test_a_session_that_never_proves_it_is_ready_after_the_clear_gets_no_pickup(checkout, tmp_path, bad):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(ready_timeout=30))
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        if t == "/clear":
            sim.at(0.6, **{"interactive_ready": bad})
            if bad == "<missing>":
                clock.hooks.append(lambda now: sim.a.pop("interactive_ready", None) if now >= clock.t + 0.6 else None)
        return r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="gave up"):
        cyc.run()
    assert sent_texts(sim) == ["/clear"]


@pytest.mark.parametrize("bad", BAD_READY[:], ids=repr)
def test_the_last_gate_before_a_send_needs_a_positive_ready_too(checkout, tmp_path, bad):
    cyc, sim, clock = make(checkout, tmp_path)
    ref = sc.parse_agent(sim.agent(PANE))
    assert cyc.gate("test", ref) is not None  # the control: ready and unchanged
    sim.a.pop("interactive_ready") if bad == "<missing>" else sim.a.update(interactive_ready=bad)
    assert cyc.gate("test", ref) is None


def test_the_gate_refuses_to_call_unknown_activity_unchanged(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    ref = sc.parse_agent(sim.agent(PANE))
    sim.a.pop("state_change_seq")
    sim.a.pop("completion_seq")
    ref_unknown = sc.parse_agent(sim.agent(PANE))
    assert cyc.gate("test", ref) is None  # known before, unknown now
    assert cyc.gate("test", ref_unknown) is None  # unknown on both sides: two Nones are not "equal"


def test_a_completed_turn_between_two_gates_is_not_unchanged(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    ref = sc.parse_agent(sim.agent(PANE))
    sim.a["completion_seq"] = 1  # a whole turn ran and the state counter was not moved by it
    assert cyc.gate("test", ref) is None


@pytest.mark.parametrize("which", [("state_change_seq",), ("state_change_seq", "completion_seq")], ids="-".join)
def test_a_record_without_the_activity_counters_never_settles_and_nothing_is_sent(checkout, tmp_path, which):
    # the real absent-field version of the older-herdr case: no counter at all is not "no activity"
    ev = [(8, {"agent_status": "working"}), (9, {"agent_status": "done"})]
    cyc, sim, clock = make(checkout, tmp_path, events=ev, o=opts(timeout=1))
    for f in which:
        sim.a.pop(f)
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


def test_a_fast_turn_between_polls_without_counters_is_never_answered_with_a_second_pickup(checkout, tmp_path):
    # the pickup starts a turn that begins and ends between two polls while herdr reports no counters: nothing shows the
    # turn, and the retry gate cannot prove that none started -- so there is no retry (the old code sent it twice)
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        if t == sc.DEFAULT_PROMPT:
            sim.calls.append(("prompt", p, t))
            sim.a.pop("state_change_seq", None)
            sim.a.pop("completion_seq", None)
            return None  # the whole turn (working, then done) happened inside the prompt call: nothing of it is left to see
        return orig(p, t)

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="could not establish that no turn started"):
        cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert not [c for c in sim.sent() if c[0] == "keys"]


def test_an_answer_of_the_prompt_command_that_does_not_parse_is_not_evidence(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        return {"agent_status": "working"} if t == sc.DEFAULT_PROMPT else r  # no pane id, no identity: not a record

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="did not land after one retry"):
        cyc.run()


def test_the_prompt_commands_answer_for_another_pane_is_not_evidence(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        return dict(sim.a, agent_status="working", pane_id="wT:p7") if t == sc.DEFAULT_PROMPT else r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="did not land after one retry"):
        cyc.run()


# -- the command: preflight and the pinned pane id against the fake herdr ----------------------------------------------

def set_override(env, **kw):
    env.st["get_override"] = kw
    env.save()


@pytest.mark.parametrize("bad", BAD_NAMES, ids=repr)
def test_a_malformed_name_on_the_target_is_refused(env, bad):
    env.agent(name=bad)
    r = env.run(*FAST)
    assert r.returncode == 2 and "name is not a string" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("bad", BAD_NAMES, ids=repr)
def test_a_malformed_name_on_the_calling_pane_is_refused(env, bad):
    env.st["agents"]["wT:p2"] = {"agent": "claude", "agent_status": "idle", "cwd": str(env.co), "name": bad, "state_change_seq": 1,
                                 "completion_seq": 0, "terminal_title_stripped": "zsh"}
    env.save()
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and "cannot identify the calling pane" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("bad", BAD_PANE_IDS, ids=repr)
@pytest.mark.parametrize("target", [PANE, "mml-orchestrator"], ids=["by-id", "by-name"])
def test_an_agent_record_without_a_usable_pane_id_is_refused_whatever_the_target(env, bad, target):
    set_override(env, pane_id="DELETE" if bad == "<missing>" else bad)
    r = env.run("--pane", target, *FAST)
    assert r.returncode == 2 and "pane_id" in r.stderr and env.sends() == [], r.stderr


def test_a_name_that_resolves_to_another_agent_is_refused(env):
    set_override(env, pane_id="wT:p7")  # `agent get mml-orchestrator` answers for another pane
    r = env.run("--pane", "mml-orchestrator", *FAST)
    assert r.returncode == 2 and env.sends() == [], r.stderr


def test_two_agents_sharing_one_name_still_resolve_to_one_pane_id(env):
    # control for the pinned id: the fake resolves a name to the first pane carrying it, and everything after is by id
    env.st["agents"]["mml-orchestrator"] = dict(env.st["agents"][PANE])
    env.st["agents"]["mml-orchestrator"]["name"] = "mml-orchestrator"
    env.save()
    r = env.run("--pane", "mml-orchestrator", "--foreground", *FAST)
    assert r.returncode == 0, r.stderr  # control: two panes carrying one name still resolve to the first
    assert all(s[2] == PANE for s in env.sends())


@pytest.mark.parametrize("bad", BAD_CWDS, ids=repr)
def test_a_cwd_that_is_empty_relative_or_missing_is_refused_even_when_run_from_the_checkout(env, bad):
    set_override(env, cwd="DELETE" if bad == "<missing>" else bad)
    r = env.run(*FAST, cwd=env.co)  # process cwd == the checkout
    assert r.returncode == 2 and "cwd" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("bad", BAD_READY[1:], ids=repr)
def test_a_session_without_a_positive_interactive_ready_is_never_sent_to(env, bad):
    set_override(env, interactive_ready=bad)
    r = env.run("--foreground", "--timeout", "0.03", *FAST)
    assert r.returncode == 1 and "overall timeout" in r.stderr and env.sends() == [], r.stderr


def test_a_session_without_interactive_ready_at_all_is_never_sent_to(env):
    set_override(env, interactive_ready="DELETE")
    r = env.run("--foreground", "--timeout", "0.03", *FAST)
    assert r.returncode == 1 and "overall timeout" in r.stderr and env.sends() == [], r.stderr


def test_a_herdr_without_the_activity_counters_is_never_sent_to(env):
    set_override(env, state_change_seq="DELETE")
    r = env.run("--foreground", "--timeout", "0.03", *FAST)
    assert r.returncode == 1 and "overall timeout" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("bad", ["1", 1.5, True, [1]], ids=repr)
def test_a_mistyped_completion_counter_never_settles_and_nothing_is_sent(checkout, tmp_path, bad):
    ev = [(8, {"agent_status": "working"}), (9, {"agent_status": "done"})]
    cyc, sim, clock = make(checkout, tmp_path, events=ev, o=opts(timeout=1))
    sim.a["completion_seq"] = bad
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


def test_a_fresh_agent_without_a_completion_counter_runs_the_cycle(checkout, tmp_path):
    # herdr 0.9.5 sends completion_seq only once the agent has completed a turn (seen on the isolated end-to-end session):
    # state_change_seq alone settles, and an absent completion counter is compared as it is (absent == absent)
    ev = [(8, {"agent_status": "working"}), (9, {"agent_status": "done"})]
    cyc, sim, clock = make(checkout, tmp_path, events=ev)
    sim.a.pop("completion_seq")
    cyc.run()
    assert [c[:3] for c in sim.sent()] == [("prompt", PANE, "/clear"), ("prompt", PANE, sc.DEFAULT_PROMPT)]


@pytest.mark.parametrize("role", ["", "coder", "reviewer", " "], ids=repr)
def test_a_role_variable_that_is_set_at_all_refuses(env, role):
    r = env.run(*FAST, env=env.env(MML_ROLE=role))
    assert r.returncode == 2 and "MML_ROLE" in r.stderr and env.sends() == [], r.stderr


def test_an_empty_calling_pane_variable_cannot_identify_the_caller(env):
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID=""))
    assert r.returncode == 2 and "calling pane" in r.stderr and env.sends() == [], r.stderr


def test_a_calling_pane_record_for_another_pane_is_refused(env):
    env.st["agents"]["wT:p2"] = {"agent": "claude", "agent_status": "idle", "cwd": str(env.co), "name": None, "state_change_seq": 1,
                                 "completion_seq": 0, "terminal_title_stripped": "zsh"}
    env.save()
    set_override(env, pane_id="wT:p9")  # every `agent get` answers for wT:p9: the calling pane's answer is not its own
    r = env.run("--pane", PANE, *FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and env.sends() == [], r.stderr


@pytest.mark.parametrize("pane_rec", [{"pane_id": "wT:p7", "terminal_title_stripped": "zsh"}, {"terminal_title_stripped": "zsh"}])
def test_a_calling_pane_record_that_is_not_for_that_pane_is_refused(env, pane_rec):
    env.st["panes"] = {"wT:p2": pane_rec}
    env.st["panes_literal"] = True  # the answer is exactly this record, the pane id is not filled in
    env.save()
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and "cannot identify the calling pane" in r.stderr and env.sends() == [], r.stderr


# -- m7-cycle r6: the pinned terminal, the worker-title prefixes, and one guarded write path ---------------------------

TERMINAL_REPLACED = {"terminal_id": "term_replacement", "agent_session": {"kind": "id", "value": "other"}, "state_change_seq": 0}


def test_a_terminal_replaced_before_the_clear_aborts_with_nothing_sent(checkout, tmp_path):
    # review r5 finding 2: a reused pane id with a new terminal, new session id and a reset counter used to receive both prompts
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    sim.at(5, **TERMINAL_REPLACED)
    sim.set = lambda **f: sim.a.update(f)  # the replacement's counter really restarts
    with pytest.raises(sc.Failed, match="pane changed.*terminal"):
        cyc.run()
    assert sim.sent() == []


def test_a_terminal_replaced_after_the_clear_aborts_before_the_pickup_prompt(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        if t == "/clear":
            sim.at(2.0, **TERMINAL_REPLACED)  # after the new session started, before it is ready
        return r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="pane changed.*terminal"):
        cyc.run()
    assert sent_texts(sim) == ["/clear"]


def test_a_terminal_replaced_between_the_gate_and_the_write_is_caught_by_the_write(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    gate = cyc.gate

    def gated(what, ref):
        r = gate(what, ref)
        sim.a["terminal_id"] = "term_replacement"  # the gate passed, then the pane is replaced
        return r

    cyc.gate = gated
    with pytest.raises(sc.Failed, match="pane changed.*terminal"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("when", ["before the clear", "before the pickup"])
def test_without_a_terminal_in_the_agent_answer_a_validated_pane_lookup_pins_it(checkout, tmp_path, when):
    # the agent answer carries no terminal_id: every record gets its terminal from `pane get`, and a replacement is seen there
    cyc, sim, clock = make(checkout, tmp_path, status="working" if when == "before the clear" else "done",
                           events=[(30, {"agent_status": "done"})] if when == "before the clear" else [])
    sim.a.pop("terminal_id")
    if when == "before the clear":
        clock.hooks.append(lambda t: setattr(sim, "pane_terminal", "term_replacement") if t >= 5 else None)
    else:
        orig = sim.prompt
        sim.prompt = lambda p, t: (orig(p, t), setattr(sim, "pane_terminal", "term_replacement") if t == "/clear" else None)[0]
    with pytest.raises(sc.Failed, match="pane changed.*terminal"):
        cyc.run()
    assert sent_texts(sim) == ([] if when == "before the clear" else ["/clear"])


def test_without_a_terminal_in_the_agent_answer_the_cycle_still_runs_on_the_pane_lookup(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a.pop("terminal_id")
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert ("pane", PANE) in sim.calls


@pytest.mark.parametrize("bad", [None, "", 7, False, ["term_T1"], "term T1"], ids=repr)
def test_a_malformed_terminal_id_in_the_agent_record_is_refused(env, bad):
    set_override(env, terminal_id=bad)
    r = env.run(*FAST)
    assert r.returncode == 2 and "terminal_id" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("pane_rec", [{"terminal_id": None}, {"terminal_id": ""}, {"terminal_id": 7}, {}, None],
                         ids=["null", "empty", "number", "missing", "pane_not_found"])
def test_no_terminal_in_the_agent_answer_and_no_usable_one_in_the_pane_lookup_is_refused(env, pane_rec):
    set_override(env, terminal_id="DELETE")
    if pane_rec is not None:
        env.st["panes"] = {PANE: dict(pane_rec, terminal_title_stripped="MML Orchestrator")}
    else:
        env.st["pane_missing"] = [PANE]
    env.save()
    r = env.run(*FAST)
    assert r.returncode == 2 and env.sends() == [], r.stderr


def test_the_terminal_replaced_while_the_cycle_runs_is_exit_1_and_stops_sending(env):
    env.st["events"] = [{"at": 0.0, "pane": PANE, "set": {"agent_status": "working"}},
                        {"at": 0.6, "pane": PANE, "set": {"agent_status": "done", "terminal_id": "term_replacement"}}]
    env.save()
    r = env.run("--foreground", *FAST)
    assert r.returncode == 1 and "terminal" in r.stderr and env.sends() == [], r.stderr


def test_the_detached_copy_refuses_when_the_pane_has_another_terminal_than_its_parent_pinned(env):
    r = env.run("--foreground", "--terminal", "term_other", *FAST)
    assert r.returncode == 2 and "term_other" in r.stderr and env.sends() == [], r.stderr


def test_the_terminal_is_handed_to_the_detached_copy():
    argv = sc.argv_for_child(["--pane", "mml-orchestrator", "--terminal", "stale", "--settle", "1"], PANE, TERM)
    assert argv == ["--settle", "1", "--pane", PANE, "--terminal", TERM]


def test_an_answer_for_another_terminal_is_no_evidence_that_the_prompt_landed(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        return dict(sim.a, agent_status="working", terminal_id="term_replacement") if t == sc.DEFAULT_PROMPT else r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="did not land after one retry"):
        cyc.run()


def test_an_answer_without_a_terminal_is_no_evidence_either(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        return {k: v for k, v in dict(sim.a, agent_status="working").items() if k != "terminal_id"} if t == sc.DEFAULT_PROMPT else r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="did not land after one retry"):
        cyc.run()


def test_the_orchestrators_name_changing_to_another_name_stops_the_writes(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    sim.at(5, name="somebody-else")
    with pytest.raises(sc.Failed, match="named 'somebody-else'"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("title", ["MML Coder2", "MML Coder2 | MML1", "MML Reviewer3", "MML Reviewer3 | x", "MML Automater2", "MML Coder 2", "MML Coder"])
def test_a_title_changed_during_the_wait_to_a_worker_prefix_aborts_with_nothing_sent(checkout, tmp_path, title):
    # review r5 finding 7: the word boundary let "MML Coder2" through; team.sh refuses every title that starts with these words
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(30, {"agent_status": "done"})])
    sim.at(5, terminal_title_stripped=title)
    with pytest.raises(sc.Failed, match="pane changed.*worker's title"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("title", ["MML Coder2", "MML Coder2 | MML1", "MML Reviewer3", "MML Automater2", "MML Coder10"])
@pytest.mark.parametrize("name", ["mml-orchestrator", None])
def test_a_target_titled_with_an_unspaced_worker_prefix_is_refused(env, title, name):
    env.agent(name=name, terminal_title_stripped=title)
    r = env.run(*FAST)
    assert r.returncode == 2 and "worker's title" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("title", ["MML Coder2", "MML Reviewer3", "MML Automater2"])
def test_a_calling_pane_with_an_agent_and_an_unspaced_worker_prefix_is_refused(env, title):
    env.st["agents"]["wT:p2"] = {"agent": "claude", "agent_status": "idle", "cwd": str(env.co), "name": None, "state_change_seq": 1,
                                 "completion_seq": 0, "terminal_title_stripped": title}
    env.save()
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and "worker's title" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("title", ["MML Coder2", "MML Reviewer3", "MML Automater2"])
def test_a_calling_pane_without_an_agent_and_an_unspaced_worker_prefix_is_refused(env, title):
    env.st["panes"] = {"wT:p2": {"terminal_title_stripped": title}}
    env.save()
    r = env.run(*FAST, env=env.env(HERDR_PANE_ID="wT:p2"))
    assert r.returncode == 2 and "worker's title" in r.stderr and env.sends() == [], r.stderr


@pytest.mark.parametrize("title", ["MML Orchestrator", "Coder", "MML", "mml coder2", "My MML Coder2"])
def test_other_titles_are_not_workers(checkout, tmp_path, title):
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a["terminal_title_stripped"] = title
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


def test_no_herdr_write_call_exists_outside_the_guarded_function():
    """Every Herdr.prompt / Herdr.keys call (the only two herdr calls that change anything) is inside Cycle.send, which
    reads the pane immediately before; no other code names a write verb in a herdr command line."""
    import ast
    tree = ast.parse((REPO / "tools" / "session_cycle.py").read_text())
    parents = {}
    for node in ast.walk(tree):
        for child in ast.iter_child_nodes(node):
            parents[child] = node

    def enclosing(node):
        names = []
        while node in parents:
            node = parents[node]
            if isinstance(node, (ast.FunctionDef, ast.ClassDef)):
                names.append(node.name)
        return list(reversed(names))

    calls = [n for n in ast.walk(tree) if isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and n.func.attr in ("prompt", "keys")]
    assert calls, "the guarded writes disappeared from the file?"
    for n in calls:
        assert enclosing(n) == ["Cycle", "send"], f"line {n.lineno}: a write outside Cycle.send: {enclosing(n)}"
    rename_calls = [n for n in ast.walk(tree) if isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and n.func.attr == "rename"]
    assert rename_calls, "the guarded rename disappeared from the file?"
    for n in rename_calls:
        assert enclosing(n) == ["Cycle", "restore_name"], f"line {n.lineno}: a rename outside Cycle.restore_name: {enclosing(n)}"
    # the verbs of the herdr command line live only in the transport methods of Herdr
    verbs = {"prompt", "send-keys", "send-text", "rename", "close", "resize", "move", "split", "start"}
    for n in ast.walk(tree):
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Attribute) and n.func.attr == "run" and n.args:
            first = n.args[0]
            if isinstance(first, ast.Constant) and first.value in ("agent", "pane"):
                second = n.args[1] if len(n.args) > 1 else None
                if isinstance(second, ast.Constant) and second.value in verbs:
                    assert enclosing(n) in (["Herdr", "prompt"], ["Herdr", "keys"], ["Herdr", "rename"]), f"line {n.lineno}: herdr {first.value} {second.value} outside the transport"
    src = (REPO / "tools" / "session_cycle.py").read_text()
    assert src.count("subprocess.run(") == 1 and src.count("subprocess.Popen(") == 1  # the herdr transport, and the detached copy of ourselves


# -- m7-cycle r7: the send's own last read gets the whole gate of its phase (review r6 finding 1) ------------------------

def after_gate(cyc, match, action, times=1):
    """Wraps cyc.gate: the first `times` successful gates whose purpose contains `match` are followed by `action()`, the
    activity that falls between the caller's gate and the send's own last read."""
    gate, left = cyc.gate, [times]

    def gated(what, ref):
        r = gate(what, ref)
        if r is not None and match in what and left[0] > 0:
            left[0] -= 1
            action()
        return r

    cyc.gate = gated


def stamp_sends(sim, clock):
    orig_p, orig_k = sim.prompt, sim.keys
    sim.sent_at = []

    def prompt(p, t):
        sim.sent_at.append((clock.t, t))
        return orig_p(p, t)

    def keys(p, *k):
        sim.sent_at.append((clock.t, k))
        return orig_k(p, *k)

    sim.prompt, sim.keys = prompt, keys


ACTIVITY = {
    "busy": lambda sim: (sim.set(agent_status="working", interactive_ready=False), sim.at(4, agent_status="done", interactive_ready=True)),
    "fast turn": lambda sim: sim.a.update(completion_seq=sim.a["completion_seq"] + 1, state_change_seq=sim.a["state_change_seq"] + 2),
}


@pytest.mark.parametrize("kind", ACTIVITY)
def test_activity_between_the_gate_and_the_last_read_restarts_the_settle_before_the_clear(checkout, tmp_path, kind):
    cyc, sim, clock = make(checkout, tmp_path)
    stamp_sends(sim, clock)
    hit = []
    after_gate(cyc, "/clear", lambda: (hit.append(clock.t), ACTIVITY[kind](sim)))
    cyc.run()
    clears = [t for t, x in sim.sent_at if x == "/clear"]
    assert len(clears) == 1 and hit
    assert clears[0] >= hit[0] + cyc.o.settle, "the /clear was sent without a new settle after the activity"
    assert "nothing sent, waiting for a new settle" in log_text(tmp_path)


@pytest.mark.parametrize("kind", ACTIVITY)
def test_activity_between_the_gate_and_the_last_read_restarts_the_settle_before_the_first_pickup(checkout, tmp_path, kind):
    cyc, sim, clock = make(checkout, tmp_path)
    stamp_sends(sim, clock)
    hit = []
    after_gate(cyc, "new session", lambda: (hit.append(clock.t), ACTIVITY[kind](sim)))
    cyc.run()
    pickups = [t for t, x in sim.sent_at if x == sc.DEFAULT_PROMPT]
    assert len(pickups) == 1 and hit
    assert pickups[0] >= hit[0] + cyc.o.ready_settle, "the pickup prompt was sent without a new settle after the activity"
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


@pytest.mark.parametrize("kind", ["working", "completed turn"])
def test_a_turn_found_at_the_last_read_before_the_retry_is_delivery_and_nothing_more_is_sent(checkout, tmp_path, kind):
    # the first pickup prompt shows no sign; at the retry, the gate passes and then the turn appears (running, or already finished)
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    change = (lambda: sim.set(agent_status="working")) if kind == "working" else (lambda: sim.set(agent_status="idle", completion_seq=sim.a["completion_seq"] + 1))
    after_gate(cyc, "before the retry", change)
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert [c for c in sim.sent() if c[0] == "keys"] == []
    assert "Cycle done" in log_text(tmp_path)


def test_a_turn_found_at_the_last_read_of_the_retry_prompt_is_not_answered_with_a_second_pickup(checkout, tmp_path):
    # the reviewer's reproduction: idle with an incremented completion_seq after the retry gate
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    after_gate(cyc, "before the retry prompt", lambda: sim.set(agent_status="idle", completion_seq=sim.a["completion_seq"] + 1))
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert [c[2:] for c in sim.sent() if c[0] == "keys"] == [("ctrl+u",)]
    assert "Cycle done" in log_text(tmp_path)


@pytest.mark.parametrize("gate_text,sent_keys", [("before the retry", 0), ("before the retry prompt", 1)])
def test_an_agent_that_is_not_ready_at_the_last_read_before_a_retry_write_aborts_without_the_write(checkout, tmp_path, gate_text, sent_keys):
    # not ready and no turn to show for it: unclear, so abort; the write that the read guards is not made
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    after_gate(cyc, gate_text, lambda: sim.a.update(interactive_ready=False))
    with pytest.raises(sc.Failed, match="may or may not have landed"):
        cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert len([c for c in sim.sent() if c[0] == "keys"]) == sent_keys


def test_a_session_change_at_the_last_read_is_activity_too(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    after_gate(cyc, "/clear", lambda: sim.a.update(agent_session={"kind": "id", "value": "other"}))
    cyc.run()
    assert sent_texts(sim)[0] == "/clear" and "nothing sent, waiting for a new settle" in log_text(tmp_path)


def test_send_cannot_be_called_without_a_reference_record(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    with pytest.raises(TypeError):
        cyc.send("sending", "prompt", "/clear")
    assert sim.sent() == []


# -- m7-cycle r11: interactive_ready null/absent is "not reported"; readiness then needs positive evidence on the screen -----------
# Real screens of Claude Code 2.1.302 (read with `herdr agent read --source visible --format ansi` from a Claude started by a shell command
# in an isolated herdr session, which gets no `interactive_ready`), the bottom of each, styling kept; {R} is a rule line of 119 box characters
# and {SP} a run of padding spaces. They hold no game data.
R = "─" * 119
SP = " " * 80


def real(text):
    return text.replace("{R}", R).replace("{SP}", SP)


SCREEN_PLACEHOLDER = real('\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n❯\xa0\x1b[0m\x1b[2mTry "how does <filepath> work?"\x1b[0m\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m\x1b[38;2;153;153;153m (shift+tab to cycle)\x1b[0m{SP}\x1b[0m\x1b[38;2;153;153;153mCtrl+Y to paste deleted text\x1b[0m\n{SP}\x1b[0m\x1b[38;2;78;186;101m/rc\x1b[0m')

SCREEN_AFTER_A_TURN = real('  She takes her time. She always does. The voice waits for her, the way it always has, and the kettle sits quietly on\n  the stove, keeping its own slow heat.\n\n\x1b[0m\x1b[38;2;153;153;153m✻\x1b[0m \x1b[0m\x1b[38;2;153;153;153mBrewed for 11s · done 8:25 AM\x1b[0m\n\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n❯\xa0\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m\x1b[38;2;153;153;153m (shift+tab to cycle)\x1b[0m{SP}\x1b[0m\x1b[38;2;78;186;101m/rc\x1b[0m')

SCREEN_TYPED_TEXT = real('\n\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n❯\xa0hello typed\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m\x1b[38;2;153;153;153m (shift+tab to cycle)\x1b[0m{SP}\x1b[0m\x1b[38;2;78;186;101m/rc\x1b[0m')

SCREEN_WORKING = real('\x1b[0m\x1b[38;2;153;153;153m\x1b[48;2;55;55;55m❯ \x1b[0m\x1b[38;2;255;255;255m\x1b[48;2;55;55;55mwrite a 400 word story about a cat, slowly\x1b[0m\x1b[48;2;55;55;55m{SP}\x1b[0m\n\n\x1b[0m\x1b[38;2;215;119;87m✻\x1b[0m \x1b[0m\x1b[38;2;215;119;87mKerfuffling… \x1b[0m\x1b[38;2;153;153;153m(2s · \x1b[0m\x1b[38;2;157;157;157mthinking with medium effort\x1b[0m\x1b[38;2;153;153;153m)\x1b[0m\n\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n\x1b[0m\x1b[38;2;153;153;153m❯\xa0\x1b[0m\n\x1b[0m\x1b[38;2;136;136;136m{R}\x1b[0m\n  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m\x1b[38;2;153;153;153m (shift+tab to cycle) · esc to interrupt{SP}Ctrl+Y to paste deleted text\x1b[0m\n{SP}\x1b[0m\x1b[38;2;78;186;101m/rc\x1b[0m')

SCREEN_QUESTION = real('\x1b[0m\x1b[38;2;153;153;153m{R}\x1b[0m\n\x1b[0m\x1b[38;2;0;0;0m\x1b[48;2;177;185;249m ☐ Color \x1b[0m\n\n\x1b[0m\x1b[1m\x1b[38;2;255;255;255mRed or blue?\x1b[0m\n\n\x1b[0m\x1b[38;2;177;185;249m❯\x1b[0m \x1b[0m\x1b[38;2;153;153;153m1.\x1b[0m \x1b[0m\x1b[38;2;177;185;249mRed\x1b[0m\n     \x1b[0m\x1b[38;2;153;153;153mChoose red\x1b[0m\n  \x1b[0m\x1b[38;2;153;153;153m2. \x1b[0mBlue\n     \x1b[0m\x1b[38;2;153;153;153mChoose blue\x1b[0m\n  \x1b[0m\x1b[38;2;153;153;153m3. Type something.\x1b[0m\n\x1b[0m\x1b[38;2;153;153;153m{R}\x1b[0m\n  4. Chat about this\n\n\x1b[0m\x1b[38;2;153;153;153mEnter to select · ↑/↓ to navigate · Esc to cancel\x1b[0m')

SCREEN_MENU = real('\x1b[0m\x1b[38;2;153;153;153m\x1b[48;2;55;55;55m❯ \x1b[0m\x1b[38;2;255;255;255m\x1b[48;2;55;55;55m/model\x1b[0m\x1b[48;2;55;55;55m{SP}\x1b[0m\n\n\x1b[0m\x1b[38;2;177;185;249m{R}\x1b[0m\n  \x1b[0m\x1b[1m\x1b[38;2;177;185;249mSelect model\x1b[0m\n  \x1b[0m\x1b[38;2;153;153;153mSwitch between Claude models. Your pick becomes the default for new sessions. For other/previous model names, \x1b[0m\n  \x1b[0m\x1b[38;2;153;153;153mspecify with --model.\x1b[0m\n\n    \x1b[0m\x1b[38;2;153;153;153m1.  \x1b[0mDefault (recommended)  \x1b[0m\x1b[38;2;153;153;153mHaiku 5.5\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m2.  \x1b[0mOpus 5.5               \x1b[0m\x1b[38;2;153;153;153mFor complex work and everyday tasks\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m3.  \x1b[0mFable 5.1              \x1b[0m\x1b[38;2;153;153;153mFor your toughest challenges\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m4.  \x1b[0mSonnet 5.5             \x1b[0m\x1b[38;2;153;153;153mMost efficient for simpler tasks\x1b[0m\n  \x1b[0m\x1b[38;2;177;185;249m❯\x1b[0m \x1b[0m\x1b[38;2;153;153;153m5.  \x1b[0m\x1b[38;2;78;186;101mHaiku 5.5\x1b[0m \x1b[0m\x1b[38;2;78;186;101m✔\x1b[0m            \x1b[0m\x1b[38;2;153;153;153mFastest for quick answers\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m6.  \x1b[0mHaiku 4.5              \x1b[0m\x1b[38;2;153;153;153mFastest for quick answers\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m7.  \x1b[0mSonnet 5               \x1b[0m\x1b[38;2;153;153;153mEfficient for routine tasks\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m8.  \x1b[0mOpus 5                 \x1b[0m\x1b[38;2;153;153;153mBest for everyday, complex tasks\x1b[0m\n    \x1b[0m\x1b[38;2;153;153;153m9.  \x1b[0mFable 5                \x1b[0m\x1b[38;2;153;153;153mMost capable for your hardest and longest-running tasks\x1b[0m\n  \x1b[0m\x1b[38;2;153;153;153m↓ 10. \x1b[0mOpus 4.8               \x1b[0m\x1b[38;2;153;153;153mBest for everyday, complex tasks\x1b[0m\n     \x1b[0m\x1b[38;2;153;153;153m… +3 models\x1b[0m\n\n  \x1b[0m\x1b[38;2;215;119;87m◐\x1b[0m\x1b[38;2;153;153;153m Medium effort (default)\x1b[0m\x1b[38;2;80;80;80m ←/→ to adjust\x1b[0m\n\n  \x1b[0m\x1b[38;2;153;153;153mEnter to set as default · s to use this session only · Esc to cancel\x1b[0m')

SCREENS_NOT_READY = {
    "no screen at all": "",
    "typed text": SCREEN_TYPED_TEXT,
    "a turn running": SCREEN_WORKING,
    "a question": SCREEN_QUESTION,
    "a menu": SCREEN_MENU,
}


def replay_live_records(sim, clock):
    """The samples of the first live cycle (.team/m7-cycle-live1-records.jsonl): `interactive_ready` null in every state, `completion_seq`
    null while a turn runs and an integer (= state_change_seq) once it ended."""
    sim.a.update(agent_status="working", interactive_ready=None, completion_seq=None, state_change_seq=640)
    sim.events = []
    sim.at(8, agent_status="done", interactive_ready=None, completion_seq=641, state_change_seq=641)
    sim.set = lambda **f: sim.a.update(f)  # the counters are the recorded ones, not bumped by the simulation


def test_screen_prompt_accepts_the_real_empty_input_boxes():
    for screen in (SCREEN_PLACEHOLDER, SCREEN_AFTER_A_TURN):
        assert sc.screen_prompt(screen) == (True, "")


@pytest.mark.parametrize("name", SCREENS_NOT_READY)
def test_screen_prompt_rejects_the_real_screens_that_are_not_an_empty_input_box(name):
    ok, why = sc.screen_prompt(SCREENS_NOT_READY[name])
    assert not ok and why


def test_screen_prompt_reasons_name_what_it_saw():
    assert "typed text" in sc.screen_prompt(SCREEN_TYPED_TEXT)[1]
    assert "esc to interrupt" in sc.screen_prompt(SCREEN_WORKING)[1]
    assert "Enter to select" in sc.screen_prompt(SCREEN_QUESTION)[1]
    menu = sc.screen_prompt(SCREEN_MENU)[1]  # the whole footer is scanned for markers first (m7-cycle r14 review)
    assert "below the input box" in menu or "a question is open" in menu


def box(input_line, footer="  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m", above="\x1b[0m✻ Brewed for 11s · done 8:25 AM\x1b[0m\n"):
    return f"{above}\n{R}\n{input_line}\n{R}\n{footer}"


def test_weekly_meter_with_rc_and_shell_notice_is_accepted():
    # The four-line footer excerpt from the brief, with its input box's top rule.
    screen = box("❯", above="", footer=(
        "  Weekly 23%                                                /rc\n"
        "  ⏵⏵ auto mode on · 2 shells · ↓ to manage"
    ))
    assert sc.screen_prompt(screen) == (True, "")


@pytest.mark.parametrize("meter", ["Weekly 0%", "Weekly 100%"])
def test_weekly_meter_boundaries_are_accepted(meter):
    assert sc.screen_prompt(box("❯", footer=meter)) == (True, "")


@pytest.mark.parametrize("meter", [
    "Weekly 101%", "Weekly abc%", "Weekly 23%   something else",
])
def test_weekly_meter_invalid_or_unknown_items_are_refused(meter):
    assert sc.screen_prompt(box("❯", footer=meter))[0] is False


@pytest.mark.parametrize("screen,ok", [
    (box("❯\xa0"), True),
    (box("❯"), True),
    (box('❯\xa0\x1b[2mTry "how does <filepath> work?"\x1b[0m'), True),  # dim: the built-in placeholder (and only it, see the r12 addendum)
    (box("❯\xa0\x1b[2mTry something\x1b[0m"), False),  # dim, but not a placeholder
    (box("❯\xa0\x1b[22mx"), False),
    (box("❯\xa0\x1b[2mTry something\x1b[22mx"), False),  # typed text after the placeholder's dim ended
    (box("❯\xa0\x1b[38;2;2;2;2mx\x1b[0m"), False),  # a colour whose arguments contain a 2 is not dim
    (box("❯\xa0\x1b[38;5;2mx\x1b[0m"), False),
    (box("❯\xa0\x1b[2m[Pasted text #1 +20 lines]\x1b[0m"), False),  # dim or not, pasted content is content
    (box("❯\xa0hello"), False),
    (box("❯\xa0\x1b[7mh\x1b[0mello"), False),
    (box(" ❯\xa0"), False),  # the prompt character must start the line
    (box("> "), False),
    (box("❯\xa0\n❯\xa0"), False),  # two lines in the box: multi-line input
    (box("❯\xa0", footer="  ⏵⏵ auto mode on · esc to interrupt"), False),
    (box("❯\xa0", footer="Do you want to proceed? (y/n)"), False),
    (box("❯\xa0", above="\x1b[0m✻ Cooking… (2s · thinking)\x1b[0m\n"), False),
    (box("❯\xa0", above="  ⎿  Running…\n"), False),
    (box("❯\xa0", footer="a\nb\nc\nd\ne\nf\ng"), False),  # too much below the box
    (box("❯\xa0", footer="\x1b[2Jcleared"), False),  # an escape that is not styling
    (f"{R}\n❯\xa0\n{R}", True),
    (f"❯\xa0\n{R}", False),  # no top rule
    (f"{R}\n❯\xa0", False),  # no bottom rule
    ("", False),
    ("   \n  \n", False),
    (None, False),
    (b"\x1b[0m", False),
], ids=range(27))
def test_screen_prompt_is_fail_closed(screen, ok):
    assert sc.screen_prompt(screen)[0] is ok


def test_the_last_input_box_decides_not_an_earlier_one():
    # the scrollback above holds an old, empty-looking box; the live one has text in it
    assert sc.screen_prompt(box("❯\xa0") + "\n" + box("❯\xa0typing"))[0] is False
    assert sc.screen_prompt(box("❯\xa0typing") + "\n" + box("❯\xa0"))[0] is True


@pytest.mark.parametrize("ready", [None, "<missing>"], ids=["null", "absent"])
def test_a_ready_state_with_interactive_ready_not_reported_runs_the_cycle_when_the_screen_shows_the_empty_prompt(checkout, tmp_path, ready):
    cyc, sim, clock = make(checkout, tmp_path, status="working")
    sim.a.pop("interactive_ready") if ready == "<missing>" else sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    sim.at(8, agent_status="done")
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert "Cycle done" in log_text(tmp_path)
    assert sim.a.get("interactive_ready") is None  # the cycle read the screen; the record herdr gave was not rewritten


def test_the_live_records_replayed_run_the_cycle_with_a_prompt_on_the_screen(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    replay_live_records(sim, clock)
    sim.prompt_text = SCREEN_AFTER_A_TURN
    stamp_sends(sim, clock)
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert sim.sent_at[0][0] >= 8 + cyc.o.settle  # not before the turn ended and settled


@pytest.mark.parametrize("name", SCREENS_NOT_READY)
def test_the_live_records_replayed_send_nothing_without_the_prompt_on_the_screen(checkout, tmp_path, name):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=2))
    replay_live_records(sim, clock)
    sim.prompt_text = SCREENS_NOT_READY[name]
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []
    assert sim.prompt_reads > 0


def test_an_unreadable_screen_is_not_ready(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=2))
    sim.a.update(interactive_ready=None)
    sim.prompt_fails = True
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []
    assert "the screen cannot be read" in log_text(tmp_path)


@pytest.mark.parametrize("ready", [False, 0, 1, "true", "yes"], ids=repr)
def test_a_reported_interactive_ready_that_is_not_true_is_not_overruled_by_the_screen(checkout, tmp_path, ready):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=2))
    sim.a.update(interactive_ready=ready)
    sim.prompt_text = SCREEN_PLACEHOLDER
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == [] and sim.prompt_reads == 0


def test_a_true_interactive_ready_and_a_working_agent_read_no_screen(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", events=[(5, {"agent_status": "done"})])
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    sim.at(0, interactive_ready=True)
    reads_while_working = []
    clock.hooks.append(lambda t: reads_while_working.append(sim.prompt_reads) if t < 5 else None)
    cyc.run()
    assert set(reads_while_working) == {0}  # no read while the agent is working
    assert sim.prompt_reads == 0  # and none once herdr reports interactive_ready itself


def test_typed_text_at_the_last_read_before_the_clear_sends_nothing_and_restarts_the_settle(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    stamp_sends(sim, clock)
    hit = []

    def type_something():
        hit.append(clock.t)
        sim.prompt_text = SCREEN_TYPED_TEXT
        clock.hooks.append(lambda t: setattr(sim, "prompt_text", SCREEN_PLACEHOLDER) if t >= hit[0] + 6 else None)

    after_gate(cyc, "/clear", type_something)
    cyc.run()
    clears = [t for t, x in sim.sent_at if x == "/clear"]
    assert len(clears) == 1 and hit
    assert clears[0] >= hit[0] + 6 + cyc.o.settle, "the /clear went out while text was typed, or without a new settle after it"
    assert "nothing sent, waiting for a new settle" in log_text(tmp_path)


def test_typed_text_at_the_last_read_before_the_first_pickup_sends_nothing_and_restarts_the_settle(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    stamp_sends(sim, clock)
    hit = []

    def type_something():
        hit.append(clock.t)
        sim.prompt_text = SCREEN_TYPED_TEXT
        clock.hooks.append(lambda t: setattr(sim, "prompt_text", SCREEN_PLACEHOLDER) if t >= hit[0] + 4 else None)

    after_gate(cyc, "new session", type_something)
    cyc.run()
    pickups = [t for t, x in sim.sent_at if x == sc.DEFAULT_PROMPT]
    assert len(pickups) == 1 and hit
    assert pickups[0] >= hit[0] + 4 + cyc.o.ready_settle


@pytest.mark.parametrize("gate_text,sent_keys", [("before the retry", 0), ("before the retry prompt", 1)])
def test_typed_text_at_the_last_read_before_a_retry_write_aborts_without_the_write(checkout, tmp_path, gate_text, sent_keys):
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    after_gate(cyc, gate_text, lambda: setattr(sim, "prompt_text", SCREEN_TYPED_TEXT))
    with pytest.raises(sc.Failed, match="may or may not have landed"):
        cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert len([c for c in sim.sent() if c[0] == "keys"]) == sent_keys


def test_a_question_that_opens_after_the_clear_holds_the_pickup_back(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a.update(interactive_ready=None)
    state = {"cleared_at": None}
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        if t == "/clear":
            state["cleared_at"] = clock.t
        return r

    sim.prompt = prompt
    sim.prompt_text = lambda: SCREEN_QUESTION if state["cleared_at"] is not None and clock.t < state["cleared_at"] + 40 else SCREEN_PLACEHOLDER
    stamp_sends(sim, clock)
    cyc.run()
    pickups = [t for t, x in sim.sent_at if x == sc.DEFAULT_PROMPT]
    assert len(pickups) == 1 and pickups[0] >= state["cleared_at"] + 40


# -- the reason a wait is still waiting, in the log (at most every 30 s) -------------------------------------------------------------

def test_a_stuck_wait_says_why_in_the_log(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=2))
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_TYPED_TEXT
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    lines = [ln for ln in log_text(tmp_path).splitlines() if "not ready:" in ln]
    assert "waiting for the turn to end: not ready: interactive_ready is not reported and there is no empty input prompt on the screen (the input line holds typed text" in lines[0]
    assert 3 <= len(lines) <= 5, lines  # 120 s of virtual time, one line per 30 s (the spacing is checked on the virtual clock below)


def test_the_why_line_is_throttled_on_the_clock_the_cycle_uses(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=2))
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_QUESTION
    seen = []
    orig = cyc.log
    cyc.log = lambda m: (seen.append((clock.t, m)) if "not ready:" in m else None, orig(m))[1]
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    times = [t for t, _ in seen]
    assert len(times) >= 3 and all(b - a >= 30 for a, b in zip(times, times[1:])), times
    assert "Enter to select" in seen[0][1]


def test_a_state_change_that_restarts_the_settle_is_named(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, o=opts(timeout=2))
    clock.hooks.append(lambda t: sim.set() if int(t) % 5 == 0 and t == int(t) else None)  # the counter moves every 5 s: never settles
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert "state_change_seq moved" in log_text(tmp_path)


def test_a_working_agent_is_named_in_the_why_line(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", o=opts(timeout=1))
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert "the agent is working, not idle/done" in log_text(tmp_path)


def test_a_missing_agent_record_is_named_in_the_why_line(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working", o=opts(timeout=1))
    clock.hooks.append(lambda t: setattr(sim, "a", None) if t >= 3 else None)
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert "the pane has no readable agent record" in log_text(tmp_path)


@pytest.mark.parametrize("screen,ok", [(SCREEN_AFTER_A_TURN, True), (SCREEN_TYPED_TEXT, False)], ids=["empty prompt", "typed text"])
def test_the_command_against_the_fake_herdr_with_interactive_ready_not_reported(env, screen, ok):
    env.st["agents"][PANE]["interactive_ready"] = None
    env.st["agents"][PANE]["completion_seq"] = None
    env.st["screen"] = screen
    env.save()
    r = env.run("--foreground", "--timeout", "0.05", *FAST)
    if ok:
        assert r.returncode == 0, r.stderr
        assert [s[3] for s in env.sends() if s[1] == "prompt"] == ["/clear", sc.DEFAULT_PROMPT]
    else:
        assert r.returncode == 1 and "overall timeout" in r.stderr and env.sends() == [], r.stderr
        assert "there is no empty input prompt on the screen" in env.log()
    assert any(c[:2] == ["agent", "read"] and "--format" in c and "ansi" in c for c in env.load()["calls"])


def test_the_screen_is_only_read_by_pane_id():
    # a source test: the readiness read is by the pinned pane id (self.pane), never by a name that /clear loses
    text = Path(sc.__file__).read_text()
    assert "self.h.prompt_screen(self.pane)" in text and "prompt_screen(self.name" not in text


# -- m7-cycle r12: the orchestrator's own live screen (a /rename'd session: the title is drawn into the top rule; CRLF; background shells) ----
# The bottom 9 lines of `herdr agent read wC:p1 --source visible --lines 60 --format ansi`, verbatim (the orchestrator's pane, idle, 2026-10-18 08:41:
# its last reply line, `Churned ... 2 shells`, `still running`, the titled top rule, the empty input line, the rule, the footer). No game data.
SCREEN_LIVE_ORCH = '  then we retry the live cycle with you watching.\r\n\r\n\x1b[0m\x1b[38;2;153;153;153m✻ Churned for 1m 17s · done 8:41 AM · 2 shells \x1b[0m\r\n  \x1b[0m\x1b[38;2;153;153;153mstill running\x1b[0m\r\n\r\n\x1b[0m\x1b[38;2;136;136;136m──────────────────────────────── MML Orchestrator ─\x1b[0m\r\n❯\xa0\r\n\x1b[0m\x1b[38;2;136;136;136m───────────────────────────────────────────────────\x1b[0m\r\n  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m\x1b[38;2;153;153;153m · \x1b[0m\x1b[38;2;0;204;204m2 shells\x1b[0m\x1b[38;2;153;153;153m · ↓ to manage\x1b[0m'
LIVE_TITLED_RULE = "──────────────────────────────── MML Orchestrator ─"


def test_the_live_orchestrator_screen_is_accepted():
    assert "\r\n" in SCREEN_LIVE_ORCH and LIVE_TITLED_RULE in SCREEN_LIVE_ORCH
    assert sc.screen_prompt(SCREEN_LIVE_ORCH) == (True, "")
    assert sc.screen_prompt(SCREEN_LIVE_ORCH.replace("\r\n", "\n")) == (True, "")  # the same read without the CRs
    assert sc.screen_prompt(SCREEN_LIVE_ORCH + "\r\n") == (True, "")  # and with a trailing newline


def live(**sub):
    s = SCREEN_LIVE_ORCH
    for old, new in sub.items():
        old = {"top": LIVE_TITLED_RULE, "input": "❯\xa0\r\n", "above": "still running", "footer": " · ↓ to manage"}[old]
        assert old in s
        s = s.replace(old, new)
    return s


def untitled_bottom_and_titled_bottom():
    bottom = "\x1b[38;2;136;136;136m" + "─" * 51 + "\x1b[0m"
    assert bottom in SCREEN_LIVE_ORCH
    return SCREEN_LIVE_ORCH.replace(bottom, "\x1b[38;2;136;136;136m" + "─" * 40 + " MML Orchestrator " + "─" * 3 + "\x1b[0m")


LIVE_VARIANTS = [
    # (name, screen, accepted)
    ("typed text in the box", live(input="❯\xa0hello typed\r\n"), False),
    ("typed text, the first char only", live(input="❯\xa0x\r\n"), False),
    ("a question UI instead of the box", live(top="  Enter to select · ↑/↓ to navigate · Esc to cancel", input="  1. Red\r\n"), False),
    ("a titled rule but no ❯ line", live(input="  no prompt here\r\n"), False),
    ("a titled rule and nothing above the box but a spinner", live(above="✻ Cooking… (2s · thinking)"), False),
    ("a tool line with a background shell above the box", live(above="  ⎿  Running…"), False),
    ("esc to interrupt in the footer", live(footer=" · esc to interrupt"), False),
    ("a titled bottom rule too", untitled_bottom_and_titled_bottom(), True),
    ("a different title", live(top=LIVE_TITLED_RULE.replace("MML Orchestrator", "x")), True),
    ("a long title", live(top="─" * 30 + " " + "word " * 15 + "word ─"), True),
    ("a footer without the shells part", live(footer=""), True),
    ("no shells at all above", live(above="done"), True),
]


@pytest.mark.parametrize("name,screen,ok", LIVE_VARIANTS, ids=[v[0] for v in LIVE_VARIANTS])
def test_the_live_orchestrator_screen_variants(name, screen, ok):
    assert sc.screen_prompt(screen)[0] is ok, sc.screen_prompt(screen)


def test_a_typed_text_reason_names_it_and_a_missing_prompt_names_the_box():
    assert "typed text" in sc.screen_prompt(live(input="❯\xa0hello typed\r\n"))[1]
    assert "does not close an input box" in sc.screen_prompt(live(input="  no prompt here\r\n"))[1]


@pytest.mark.parametrize("title", [
    "A ❯ B",  # a title with the prompt character: not a rule (the line is not accepted), so no box is found
    "A ─ B",  # a title with a rule character: the line splits into two rule runs and a word, which is not a titled rule
    "A ━ B",
    "A\x07B",  # a control character
    " padded",  # more than one padding space
    "padded  ",
    "",  # no title: "─── ─"
    "x" * 81,  # longer than a name is (80 is the limit)
])
def test_a_title_with_a_prompt_or_rule_character_or_junk_is_refused_not_trusted(title):
    top = "─" * 30 + " " + title + " ─"
    ok, why = sc.screen_prompt(live(top=top))
    assert not ok and why
    assert not sc.is_rule(top)


def test_is_rule():
    for ok in ("─" * 20, "━" * 119, "─" * 40 + " MML Orchestrator ─", "─ x " + "─" * 30, "─" * 10 + " a b c " + "─" * 10, "  " + "─" * 25 + "  "):
        assert sc.is_rule(ok), ok
    for bad in ("", "─" * 19, "─" * 5 + " x " + "─" * 5, "x " + "─" * 30, "─" * 30 + " x", "─" * 30 + "  x ─", "─" * 30 + " ❯ ─", "- " * 30):
        assert not sc.is_rule(bad), bad


# -- m7-cycle r13: the context notice on its own line below the footer (live attempt 2, 2026-10-18 09:02: `5% until auto-compact`, right-aligned, grey) --
CONTEXT_NOTICE_LINE = " " * 28 + "\x1b[0m\x1b[38;2;153;153;153m5% until auto-compact\x1b[0m"


def with_notice(line, screen=SCREEN_LIVE_ORCH):
    return screen + "\r\n" + line


@pytest.mark.parametrize("notice", [
    "5% until auto-compact",  # seen on a real screen
    "0% until auto-compact", "100% until auto-compact",
    "37% context used",  # the renderer's other spelling of the same notice (2.1.302 token-warning component)
    "5% until auto-compact · /model opus[1m]",
    "Context low (4% remaining)",
    "Context low (4% remaining) · Run /compact to compact & continue",
    "Context low (4% remaining) · /model sonnet",
])
def test_the_context_notice_below_the_footer_is_accepted(notice):
    plain = with_notice(" " * 30 + notice)
    assert sc.screen_prompt(plain) == (True, "")
    assert sc.screen_prompt(plain.replace("\r\n", "\n")) == (True, "")
    assert sc.screen_prompt(plain + "\r\n") == (True, "")


def test_the_real_context_notice_line_below_the_orchestrators_idle_screen_is_accepted():
    assert sc.screen_prompt(with_notice(CONTEXT_NOTICE_LINE)) == (True, "")
    assert sc.screen_prompt(with_notice(CONTEXT_NOTICE_LINE) + "\r\n") == (True, "")


def test_the_context_notice_on_the_footer_line_itself_is_accepted():
    assert sc.screen_prompt(SCREEN_LIVE_ORCH + " \x1b[38;2;153;153;153m· 5% until auto-compact\x1b[0m") == (True, "")


@pytest.mark.parametrize("name,line", [
    ("junk after the percentage", CONTEXT_NOTICE_LINE + " now"),
    ("junk after the percentage, plain", " " * 28 + "5% until auto-compact, ok?"),
    ("junk before the percentage", " " * 28 + "hello 5% until auto-compact"),
    ("a percentage over 100", " " * 28 + "101% until auto-compact"),
    ("a negative percentage", " " * 28 + "-5% until auto-compact"),
    ("a leading zero", " " * 28 + "05% until auto-compact"),
    ("a different notice", " " * 28 + "5% until auto-compacts"),
    ("a typed ❯ line", "❯\xa0typed after the notice"),
    ("an empty ❯ line", "❯\xa0"),
    ("esc to interrupt in the notice line", " " * 28 + "5% until auto-compact · esc to interrupt"),
    ("the model hint with a space in the alias", " " * 28 + "5% until auto-compact · /model a b"),
    ("a context low notice with junk", " " * 28 + "Context low (4% remaining) · rm -rf"),
])
def test_a_context_notice_with_anything_else_is_refused(name, line):
    ok, why = sc.screen_prompt(with_notice(line))
    assert not ok and why, name


def test_the_notice_with_esc_to_interrupt_in_the_footer_is_refused():
    screen = live(footer=" · esc to interrupt") + "\r\n" + CONTEXT_NOTICE_LINE
    ok, why = sc.screen_prompt(screen)
    assert not ok and "running or a question" in why


def test_the_working_footer_with_the_notice_is_refused():
    # the truncated working footer of live attempt 2 (`... (shift+tab to cycle) · esc to …`) with the notice under it
    working = ("  \x1b[0m\x1b[38;2;255;193;7m⏵⏵ auto mode on\x1b[0m\x1b[38;2;153;153;153m (shift+tab to cycle) · esc to …\x1b[0m\r\n"
               + CONTEXT_NOTICE_LINE)
    screen = SCREEN_LIVE_ORCH.rsplit("\r\n", 1)[0] + "\r\n" + working
    assert not sc.screen_prompt(screen)[0]


def test_a_context_notice_never_runs_the_cycle_on_a_typed_line(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="done")
    sim.a.update(interactive_ready=None)
    sim.prompt_text = with_notice(CONTEXT_NOTICE_LINE) + "\r\n❯\xa0typed"
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


def test_the_idle_screen_with_the_context_notice_runs_the_cycle(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working")
    sim.a.update(interactive_ready=None)
    sim.prompt_text = with_notice(CONTEXT_NOTICE_LINE)
    sim.at(8, agent_status="done")
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


def test_a_cr_inside_a_line_is_refused():
    ok, why = sc.screen_prompt(SCREEN_LIVE_ORCH.replace("still running", "still\rrunning"))
    assert not ok and "carriage return" in why


def test_every_earlier_screen_is_classified_as_before():
    assert [sc.screen_prompt(s)[0] for s in (SCREEN_PLACEHOLDER, SCREEN_AFTER_A_TURN, SCREEN_TYPED_TEXT, SCREEN_WORKING, SCREEN_QUESTION, SCREEN_MENU)] \
        == [True, True, False, False, False, False]
    assert sc.screen_prompt(SCREEN_PLACEHOLDER.replace("\n", "\r\n"))[0] is True  # CRLF reads of the old fixtures too
    assert sc.screen_prompt(SCREEN_WORKING.replace("\n", "\r\n"))[0] is False


def test_the_live_orchestrator_screen_runs_the_cycle(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working")
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_LIVE_ORCH
    sim.at(8, agent_status="done")
    cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]


def test_the_live_orchestrator_screen_with_typed_text_sends_nothing(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path, status="working")
    sim.a.update(interactive_ready=None)
    sim.prompt_text = live(input="❯\xa0hello typed\r\n")
    sim.at(8, agent_status="done")
    with pytest.raises(sc.Failed):
        cyc.run()
    assert sim.sent() == []


# -- m7-cycle r12, addendum 1 (the r11 review): only positively recognised forms pass -------------------------------------------------
NEW_TYPED_BOX = box("❯\xa0") + f"\n{R}\n❯\xa0unfinished input\n{R}\n  ⏵⏵ auto mode on"  # an older empty box, then a new box with typed text
BELOW_BAD = {
    "an older empty box and then a typed ❯ line": box("❯\xa0") + "\n❯\xa0unfinished input",
    "an older empty box and a new box with typed text": NEW_TYPED_BOX,
    "an empty box and a second empty prompt line below it": box("❯\xa0") + "\n❯\xa0",
    "history search": box("❯\xa0", footer="  search prompts: unmatched search"),
    "history search, no match": box("❯\xa0", footer="  no matching prompt: unmatched"),
    "a menu line": box("❯\xa0", footer="  1. Yes\n  2. No"),
    "unknown text": box("❯\xa0", footer="  something we have never seen"),
    "a mode this parser has no real screen for": box("❯\xa0", footer="  ⏵⏵ plan mode on (shift+tab to cycle)"),
    "a known item plus unknown text": box("❯\xa0", footer="  ⏵⏵ auto mode on · rm -rf"),
    "a known item inside other text": box("❯\xa0", footer="  hello /rc"),
    "a footer line that is a box rule": box("❯\xa0", footer=R),
}
DIM_BAD = {
    "dim pending input": box("❯\xa0\x1b[2munfinished input\x1b[22m"),
    "dim interim dictation, not bracketed": box("❯\xa0\x1b[2mturn the heating on\x1b[0m"),
    "dim interim dictation up to the end of the line": box("❯\xa0\x1b[2mwhat is the status"),
    "dim text after the placeholder": box('❯\xa0\x1b[2mTry "fix lint errors" and more\x1b[0m'),
    "dim text before the placeholder": box('❯\xa0\x1b[2mplease Try "fix lint errors"\x1b[0m'),
    "a placeholder-like text that is not on the list": box('❯\xa0\x1b[2mTry "format the disk"\x1b[0m'),
    "an example file with a space": box('❯\xa0\x1b[2mTry "refactor a b"\x1b[0m'),
    "a placeholder drawn not dim": box('❯\xa0Try "fix lint errors"'),
    "a placeholder in two styles": box('❯\xa0\x1b[2mTry "fix\x1b[22m lint errors"'),
    "a dim prompt suggestion": box("❯\xa0\x1b[2mrun the tests\x1b[0m"),
    "a bracket": box("❯\xa0\x1b[2m[Pasted text #1 +20 lines]\x1b[0m"),
}
PLACEHOLDERS_OK = [
    'Try "how does <filepath> work?"', 'Try "fix lint errors"', 'Try "fix typecheck errors"', 'Try "how do I log an error?"',
    'Try "create a util logging.py that..."', 'Try "refactor <filepath>"', 'Try "edit <filepath> to..."', 'Try "write a test for <filepath>"',
    'Try "how does tools/session_cycle.py work?"', 'Try "refactor src/main.c"', 'Try "write a test for docs/x-y_z.md"',
]


@pytest.mark.parametrize("name", list(BELOW_BAD) + list(DIM_BAD))
def test_addendum_screens_are_refused_by_the_parser(name):
    ok, why = sc.screen_prompt({**BELOW_BAD, **DIM_BAD}[name])
    assert not ok and why


@pytest.mark.parametrize("text", PLACEHOLDERS_OK)
def test_every_builtin_placeholder_is_accepted_dim(text):
    assert sc.screen_prompt(box(f"❯\xa0\x1b[0m\x1b[2m{text}\x1b[0m")) == (True, "")
    assert sc.screen_prompt(box(f"❯\xa0\x1b[2m{text}")) == (True, "")


@pytest.mark.parametrize("footer", [
    "  ⏵⏵ auto mode on",
    "  ⏵⏵ auto mode on (shift+tab to cycle)" + " " * 80 + "Ctrl+Y to paste deleted text\n" + " " * 80 + "/rc",
    "  ⏵⏵ auto mode on · 2 shells · ↓ to manage",
    "  ⏵⏵ auto mode on · 1 shell · ↓ to manage",
    "  ⏵⏵ auto mode on (shift+tab to cycle)\n           ✔ Update installed · Restart to update",
    "  ⏵⏵ auto mode on · 1 shell · ↓ to manage\n           ✔ Update installed · Restart to update\n\n  ● main\n"
    "  ◯ general-purpose  Wr… 45m 57s · ↓ 87.9k tokens",
    "  ⏵⏵ auto mode on\n  ◯ main\n" + "".join(f"  ● Explore  task {i}… {i}m 2s · ↓ 1,204 tokens\n" for i in range(9)),
    "  /rc",
    "",
])
def test_the_known_passive_footers_are_accepted(footer):
    assert sc.screen_prompt(box("❯\xa0", footer=footer)) == (True, "")


@pytest.mark.parametrize("footer", [
    "  ● main\n  ◯ general-purpose  Wr… 45m 57s · ↓ 87.9k tokens\n  esc to interrupt",
    "  ● main\n  ◯ general-purpose  Wr… 45m 57s · ↓ 87.9k tokens\n  ❯ 1. Yes",
    "  ◯ general-purpose  Wr… 45m 57s · ↓ 87.9k tokens",
    "  ● main\n  Do you want to proceed?",
])
def test_the_subagent_panel_hides_nothing_else(footer):
    ok, why = sc.screen_prompt(box("❯\xa0", footer=footer))
    assert not ok and why


PANEL_INLINE_BAD = {  # m7-cycle r14 review: a marker on a panel row itself, which PANEL_AGENT's `.*` would take
    "a panel row running": "  ● main\n  ◯ general-purpose  esc to interrupt 45m 57s · ↓ 87.9k tokens",
    "a panel row selecting": "  ● main\n  ◯ general-purpose  Enter to select 45m 57s · ↓ 87.9k tokens",
    "a panel row asking": "  ● main\n  ◯ general-purpose  Do you want to proceed? (y/n) 45m 57s · ↓ 87.9k tokens",
}


@pytest.mark.parametrize("name", list(PANEL_INLINE_BAD))
def test_a_marker_on_a_panel_row_refuses(name):
    ok, why = sc.screen_prompt(box("❯\xa0", footer=PANEL_INLINE_BAD[name]))
    assert not ok and "a turn is running or a question is open" in why


@pytest.mark.parametrize("name", list(PANEL_INLINE_BAD))
def test_a_marker_on_a_panel_row_never_runs_the_cycle(checkout, tmp_path, name):
    cyc, sim, clock = make(checkout, tmp_path, status="done")
    sim.a.update(interactive_ready=None)
    sim.prompt_text = box("❯\xa0", footer=PANEL_INLINE_BAD[name])
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("name", list(BELOW_BAD) + list(DIM_BAD))
def test_addendum_screens_never_run_the_cycle(checkout, tmp_path, name):
    cyc, sim, clock = make(checkout, tmp_path, status="done")
    sim.a.update(interactive_ready=None)
    sim.prompt_text = {**BELOW_BAD, **DIM_BAD}[name]
    with pytest.raises(sc.Failed, match="overall timeout"):
        cyc.run()
    assert sim.sent() == []


@pytest.mark.parametrize("name", ["an older empty box and then a typed ❯ line", "history search", "dim pending input", "dim interim dictation, not bracketed"])
def test_addendum_screens_at_the_last_read_before_the_clear_send_nothing_and_restart_the_settle(checkout, tmp_path, name):
    bad = {**BELOW_BAD, **DIM_BAD}[name]
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    stamp_sends(sim, clock)
    hit = []

    def appear():
        hit.append(clock.t)
        sim.prompt_text = bad
        clock.hooks.append(lambda t: setattr(sim, "prompt_text", SCREEN_PLACEHOLDER) if t >= hit[0] + 6 else None)

    after_gate(cyc, "/clear", appear)
    cyc.run()
    clears = [t for t, x in sim.sent_at if x == "/clear"]
    assert len(clears) == 1 and hit
    assert clears[0] >= hit[0] + 6 + cyc.o.settle


@pytest.mark.parametrize("name", ["an older empty box and a new box with typed text", "history search, no match", "dim pending input"])
@pytest.mark.parametrize("gate_text,sent_keys", [("before the retry", 0), ("before the retry prompt", 1)])
def test_addendum_screens_at_the_last_read_before_a_retry_write_abort_without_the_write(checkout, tmp_path, name, gate_text, sent_keys):
    bad = {**BELOW_BAD, **DIM_BAD}[name]
    cyc, sim, clock = make(checkout, tmp_path, prompt_lands_after=99)
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    after_gate(cyc, gate_text, lambda: setattr(sim, "prompt_text", bad))
    with pytest.raises(sc.Failed, match="may or may not have landed"):
        cyc.run()
    assert sent_texts(sim) == ["/clear", sc.DEFAULT_PROMPT]
    assert len([c for c in sim.sent() if c[0] == "keys"]) == sent_keys


@pytest.mark.parametrize("name", ["history search", "dim pending input"])
def test_addendum_screens_at_the_last_read_before_the_first_pickup_send_nothing_and_restart_the_settle(checkout, tmp_path, name):
    bad = {**BELOW_BAD, **DIM_BAD}[name]
    cyc, sim, clock = make(checkout, tmp_path)
    sim.a.update(interactive_ready=None)
    sim.prompt_text = SCREEN_PLACEHOLDER
    stamp_sends(sim, clock)
    hit = []

    def appear():
        hit.append(clock.t)
        sim.prompt_text = bad
        clock.hooks.append(lambda t: setattr(sim, "prompt_text", SCREEN_PLACEHOLDER) if t >= hit[0] + 4 else None)

    after_gate(cyc, "new session", appear)
    cyc.run()
    pickups = [t for t, x in sim.sent_at if x == sc.DEFAULT_PROMPT]
    assert len(pickups) == 1 and hit
    assert pickups[0] >= hit[0] + 4 + cyc.o.ready_settle


# -- m7-flowalert1: `auto-compact next`, the 0%-left form of the context notice (2.1.332; the cycle refused /clear for it 2026-11-27 09:14) --
@pytest.mark.parametrize("notice", ["auto-compact next", "auto-compact next · /model opus[1m]"])
def test_auto_compact_next_below_the_footer_is_accepted(notice):
    assert sc.screen_prompt(with_notice(" " * 30 + notice)) == (True, "")
    assert sc.screen_prompt(with_notice(" " * 28 + f"\x1b[0m\x1b[38;2;153;153;153m{notice}\x1b[0m") + "\r\n") == (True, "")


def test_auto_compact_next_on_the_footer_line_as_the_real_screen_drew_it_is_accepted():
    # ~/.cache/mml-cycle.log 2026-11-27 09:14:25: '⏵⏵ auto mode on (shift+tab to cycle)        auto-compact nex' (the log cuts at 60 characters)
    assert sc.screen_prompt(SCREEN_LIVE_ORCH + "        \x1b[38;2;153;153;153mauto-compact next\x1b[0m") == (True, "")
    assert sc.screen_prompt(SCREEN_LIVE_ORCH + " \x1b[38;2;153;153;153m· auto-compact next\x1b[0m") == (True, "")


@pytest.mark.parametrize("line", ["auto-compact nexts", "auto-compact next now", "5% auto-compact next", "auto-compact next · esc to interrupt",
                                  "auto-compact", "auto-compact next · /model a b"])
def test_auto_compact_next_with_anything_else_is_refused(line):
    ok, why = sc.screen_prompt(with_notice(" " * 28 + line))
    assert not ok and why, line


# -- m7-cyclename1: re-apply and verify the orchestrator pane's Herdr agent name after /clear --

def _agent_list_name(env, pane=PANE):
    p = subprocess.run(["herdr", "agent", "list"], capture_output=True, text=True, env=env.env(), timeout=HANG)
    assert p.returncode == 0, p.stderr
    agents = json.loads(p.stdout)["result"]["agents"]
    by_pane = {a["pane_id"]: a for a in agents}
    return by_pane[pane].get("name")


def test_name_kept_after_clear_does_not_rename(env):
    env.st["keep_name_on_clear"] = True
    env.save()
    assert _agent_list_name(env) == "mml-orchestrator"
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    assert _agent_list_name(env) == "mml-orchestrator"
    renames = [c for c in env.load()["calls"] if c[:2] == ["agent", "rename"]]
    assert renames == []


def test_name_dropped_after_clear_is_renamed_and_verified(env):
    assert _agent_list_name(env) == "mml-orchestrator"
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    assert _agent_list_name(env) == "mml-orchestrator"
    calls = env.load()["calls"]
    renames = [i for i, c in enumerate(calls) if c[:2] == ["agent", "rename"]]
    assert len(renames) == 1
    assert calls[renames[0]] == ["agent", "rename", PANE, "mml-orchestrator"]
    assert calls[renames[0] + 1] == ["agent", "get", PANE]
    assert "restored pane" in env.log() and "verified" in env.log()


def test_name_dropped_restores_original_orchestrator_name(env):
    env.agent(name="custom-orch")
    assert _agent_list_name(env) == "custom-orch"
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    assert _agent_list_name(env) == "custom-orch"
    renames = [c for c in env.load()["calls"] if c[:2] == ["agent", "rename"]]
    assert renames == [["agent", "rename", PANE, "custom-orch"]]


def test_rename_transient_failure_retries_and_succeeds(env):
    env.st["rename_fails"] = 2
    env.save()
    r = env.run("--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    assert _agent_list_name(env) == "mml-orchestrator"
    renames = [c for c in env.load()["calls"] if c[:2] == ["agent", "rename"]]
    assert len(renames) == 3
    assert "attempt 3/" in env.log()


def test_rename_command_failure_fails_loudly(env):
    env.st["rename_fails"] = True
    env.save()
    r = env.run("--foreground", *FAST)
    assert r.returncode == 1
    assert "FAILED" in r.stderr and "could not restore" in r.stderr
    assert "FAILED" in env.log() and "could not restore" in env.log()
    renames = [c for c in env.load()["calls"] if c[:2] == ["agent", "rename"]]
    assert len(renames) == sc.RENAME_ATTEMPTS
    assert [s[3] for s in env.sends() if s[1] == "prompt"] == ["/clear"]


def test_rename_unverified_by_agent_get_fails_loudly(env):
    env.st["rename_ignored"] = True
    env.save()
    r = env.run("--foreground", *FAST)
    assert r.returncode == 1
    assert "FAILED" in r.stderr and "could not restore" in r.stderr
    renames = [c for c in env.load()["calls"] if c[:2] == ["agent", "rename"]]
    assert len(renames) == sc.RENAME_ATTEMPTS
    assert [s[3] for s in env.sends() if s[1] == "prompt"] == ["/clear"]


def test_restore_name_refuses_to_overwrite_unrelated_name(checkout, tmp_path):
    cyc, sim, clock = make(checkout, tmp_path)
    orig = sim.prompt

    def prompt(p, t):
        r = orig(p, t)
        if t == "/clear":
            sim.at(1.0, name="somebody-else")
        return r

    sim.prompt = prompt
    with pytest.raises(sc.Failed, match="named 'somebody-else'.*not renaming"):
        cyc.run()
    assert not any(c[0] == "rename" for c in sim.calls)
    assert sent_texts(sim) == ["/clear"]
