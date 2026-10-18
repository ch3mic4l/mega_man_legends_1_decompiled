"""Tests for tools/session_cycle.py: the orchestrator's end-of-session cycle (/clear, wait, /pickup).

Two layers. `Cycle` is driven in-process against a simulated agent on a virtual clock (waiting through working
states, the settle time, session-change detection, the retry, the overall timeout); the command itself runs as a
subprocess against a fake `herdr` on PATH (every guard, the lock, dry run, the detached copy surviving a kill of
its parent's process group). No real herdr is ever called: PATH starts with the fake, and `HERDR_SOCKET_PATH` is dropped.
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

PANE = "wT:p1"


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

    def __init__(self, clock, status="done", events=(), clear="works", prompt_lands_after=1, screen=""):
        self.clock, self.calls = clock, []
        self.a = {"agent": "claude", "agent_status": status, "cwd": "/co", "name": "mml-orchestrator", "interactive_ready": True,
                  "agent_session": {"kind": "id", "value": "old"}, "state_change_seq": 1, "terminal_title_stripped": "MML Orchestrator"}
        self.events = sorted(events, key=lambda e: e[0])
        self.clear, self.lands_after, self.prompts, self.screen_text = clear, prompt_lands_after, 0, screen
        self.screen_reads, self.screen_ok_reads = 0, None  # screen_ok_reads: reads that succeed before every later one fails
        clock.hooks.append(self.tick)

    def set(self, **f):
        self.a.update(f)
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

    def prompt(self, pane, text):
        self.calls.append(("prompt", pane, text))
        if text == "/clear":
            if self.clear == "works":
                self.at(0.5, agent_session={"kind": "id", "value": "new"}, name=None, agent_status="working")
                self.at(3.0, agent_status="idle")
                self.screen_text = "Welcome\nfresh"
            return
        self.prompts += 1
        if self.prompts >= self.lands_after:
            self.at(0.5, agent_status="working")

    def keys(self, pane, *keys):
        self.calls.append(("keys", pane) + keys)

    def screen(self, pane):
        self.screen_reads += 1
        if self.screen_ok_reads is not None and self.screen_reads > self.screen_ok_reads:
            raise OSError("herdr agent read failed (simulated)")  # what the real Herdr.screen() does
        return self.screen_text

    def sent(self):
        return [c for c in self.calls if c[0] in ("prompt", "keys")]


def opts(**kw):
    d = dict(prompt=sc.DEFAULT_PROMPT, settle=10.0, timeout=15.0, max_handoff_age=60.0, dry_run=False, poll=1.0, clear_timeout=30.0,
             ready_settle=3.0, ready_timeout=120.0, land_timeout=10.0)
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
    return sc.Cycle(sim, log, clock, PANE, checkout, o), sim, clock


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


def test_a_herdr_call_never_outlives_the_overall_deadline(tmp_path, monkeypatch):
    bin_dir = tmp_path / "bin"
    bin_dir.mkdir()
    (bin_dir / "herdr").write_text("#!/bin/sh\nsleep 5\n")
    (bin_dir / "herdr").chmod(0o755)
    monkeypatch.setenv("PATH", f"{bin_dir}:{os.environ['PATH']}")
    h = sc.Herdr()
    h.limit = time.monotonic() + 0.4
    t0 = time.monotonic()
    assert h.run("agent", "get", PANE)[0] == 124 and time.monotonic() - t0 < 3
    h.limit = time.monotonic() - 1
    t0 = time.monotonic()
    assert h.run("agent", "get", PANE)[0] == 124 and time.monotonic() - t0 < 0.5  # not even started


# -- layer 2: the command against a fake herdr on PATH -------------------------------------------------------------

FAKE = textwrap.dedent(
    r'''
    #!/usr/bin/env python3
    import fcntl, json, os, sys, time

    path = os.environ["FAKE_STATE"]
    with open(path + ".lock", "w") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        st = json.load(open(path))
        args = sys.argv[1:]
        if args[:1] == ["--session"]:
            args = args[2:]
        st["calls"].append(args)
        now = time.time()
        t0 = st["t0"]
        for ev in st["events"]:
            if not ev.get("done") and ev["at"] <= now - t0:
                ev["done"] = True
                a = st["agents"].get(ev["pane"])
                if a is not None:
                    a.update(ev["set"])
                    a["state_change_seq"] += 1

        def later(pane, delay, **f):
            st["events"].append({"at": now - t0 + delay, "pane": pane, "set": f})

        def err(code):
            print(json.dumps({"id": "x", "error": {"code": code, "message": code}}), file=sys.stderr)
            json.dump(st, open(path, "w"))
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
                json.dump(st, open(path, "w"))
                sys.exit(3)
            pid = resolve(args[2])
            out = {"id": "x", "result": {"agent": dict(st["agents"][pid], pane_id=pid), "type": "agent_info"}}
        elif args[:2] == ["pane", "get"]:
            p = st.get("panes", {}).get(args[2])
            if p is None:
                err("pane_not_found")
            out = {"id": "x", "result": {"pane": dict(p, pane_id=args[2]), "type": "pane_info"}}
        elif args[:2] == ["agent", "prompt"]:
            pid = resolve(args[2])
            text = args[3]
            if text == "/clear":
                st["clears"] = st.get("clears", 0) + 1
                if not st.get("ignore_clear"):
                    later(pid, 0.3, agent_session={"kind": "id", "value": "new"}, name=None, agent_status="working")
                    later(pid, 0.6, agent_status="idle")
            else:
                st["prompts"] = st.get("prompts", 0) + 1
                if st["prompts"] > st.get("ignore_prompts", 0):
                    later(pid, 0.2, agent_status="working")
            out = {"id": "x", "result": {"type": "ok"}}
        elif args[:2] == ["agent", "send-keys"]:
            pid = resolve(args[2])
            out = {"id": "x", "result": {"type": "ok"}}
        elif args[:2] == ["agent", "read"]:
            resolve(args[2])
            print(st.get("screen", ""))
            json.dump(st, open(path, "w"))
            sys.exit(0)
        else:
            err("unknown_command")
        json.dump(st, open(path, "w"))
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
        self.state = tmp_path / "state.json"
        self.cache = tmp_path / "cache"
        self.st = {"t0": time.time(), "calls": [], "events": [], "agents": {
            PANE: {"agent": "claude", "agent_status": "done", "cwd": str(self.co), "name": "mml-orchestrator", "interactive_ready": True,
                   "agent_session": {"kind": "id", "value": "old"}, "state_change_seq": 1, "terminal_title_stripped": "MML Orchestrator"}}}
        self.save()

    def save(self):
        self.state.write_text(json.dumps(self.st))

    def load(self):
        return json.loads(self.state.read_text())

    def agent(self, **kw):
        self.st["agents"][PANE].update(kw)
        self.save()

    def env(self, **extra):
        e = {k: v for k, v in os.environ.items() if not k.startswith(("HERDR_", "MML_"))}
        e.update(PATH=f"{self.bin}:{e['PATH']}", FAKE_STATE=str(self.state), XDG_CACHE_HOME=str(self.cache))
        e.update(extra)
        return e

    def run(self, *args, env=None, timeout=60):
        argv = [sys.executable, str(REPO / "tools" / "session_cycle.py"), "--checkout", str(self.co)]
        if "--pane" not in args:
            argv += ["--pane", PANE]
        return subprocess.run(argv + list(args), capture_output=True, text=True, env=env or self.env(), timeout=timeout)

    def log(self):
        p = self.cache / "mml-cycle.log"
        return p.read_text() if p.exists() else ""

    def sends(self):
        return [c for c in self.load()["calls"] if c[:2] in (["agent", "prompt"], ["agent", "send-keys"])]


FAST = ["--settle", "0.4", "--poll", "0.05", "--ready-settle", "0.2", "--land-timeout", "2", "--clear-timeout", "5"]


@pytest.fixture
def env(tmp_path):
    return Env(tmp_path)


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
    t = time.time()
    r = env.run("--dry-run")
    assert r.returncode == 0 and time.time() - t < 10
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
    cmd = [sys.executable, str(REPO / "tools" / "session_cycle.py"), "--checkout", str(env.co), "--pane", PANE, *FAST]
    # the "orchestrator session": a shell in a process group of its own that starts the command, then would go on
    parent = subprocess.Popen(["bash", "-c", " ".join(map(str, ["exec"] + [__import__("shlex").quote(c) for c in cmd]))], env=env.env(),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, start_new_session=True)
    out, err = parent.communicate(timeout=30)
    assert parent.returncode == 0, err
    pid = int(out.split("pid ")[1].split(";")[0])
    assert os.getsid(pid) != os.getsid(os.getpid()) and os.getpgid(pid) == pid  # a session of its own
    try:
        os.killpg(parent.pid, signal.SIGKILL)  # the old session's process group is gone (the /clear's cleanup)
    except ProcessLookupError:
        pass
    os.kill(pid, 0)  # still alive
    end = time.time() + 30
    while time.time() < end and "Cycle done" not in env.log():
        time.sleep(0.2)
    assert "Cycle done" in env.log(), env.log()
    assert [s[3] for s in env.sends() if s[1] == "prompt"] == ["/clear", sc.DEFAULT_PROMPT]


def test_the_detached_copy_holds_the_lock_until_it_ends(env):
    env.agent(agent_status="working")
    r = env.run(*FAST, "--timeout", "0.05")
    assert r.returncode == 0 and "detached copy running" in r.stdout
    time.sleep(0.5)
    r2 = env.run(*FAST)
    assert r2.returncode == 2 and "lock" in r2.stderr
    end = time.time() + 20
    while time.time() < end and "FAILED" not in env.log():  # the overall timeout ends the first one
        time.sleep(0.2)
    assert "overall timeout" in env.log()


def test_a_pane_given_by_agent_name_is_resolved_to_its_id_before_anything_is_sent(env):
    r = env.run("--pane", "mml-orchestrator", "--foreground", *FAST)
    assert r.returncode == 0, r.stderr
    sends = env.sends()
    assert sends and all(s[2] == PANE for s in sends)  # the name is gone after the /clear; only the id works


def test_the_detached_copy_gets_the_resolved_pane(env):
    r = env.run("--pane=mml-orchestrator", *FAST)
    assert r.returncode == 0, r.stderr
    end = time.time() + 30
    while time.time() < end and "Cycle done" not in env.log():
        time.sleep(0.2)
    assert "Cycle done" in env.log(), env.log()
    assert all(s[2] == PANE for s in env.sends())
