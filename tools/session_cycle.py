#!/usr/bin/env python3
"""Ends the orchestrator's session and starts the next one: waits for its turn to finish, `/clear`s its pane,
waits for the fresh session, sends `/pickup`. Replaces the hand-launched mml-automater pane.

Usage (from the orchestrator, after it wrote HANDOFF.md, as its last tool call before ending the turn):

    .venv/bin/python tools/session_cycle.py --pane "$HERDR_PANE_ID"

The default run checks every guard, starts a detached copy of itself (`--foreground`, in a session of its
own, stdin/stdout/stderr redirected, so it outlives the `/clear` of the session that started it and the kill
of that session's process group) and returns at once; the copy logs to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-cycle.log`.
Exit codes: 0 done (or started, or dry run), 1 the cycle failed after it began, 2 refused or setup error.
Every option and safety rule: docs/commands.md, "tools/session_cycle.py".
"""
import argparse
import fcntl
import json
import os
import re
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

DEFAULT_PROMPT = "/pickup then start the next steps from HANDOFF.md"
READY = ("idle", "done")  # herdr states in which the agent takes input
WORKER_NAME = re.compile(r"coder|reviewer|automater")  # any agent name containing one is a worker's
WORKER_TITLE = re.compile(r"^MML (Coder|Reviewer|Automater)\b")  # the titles team.sh and the user give the workers


class Refused(Exception):
    """A guard failed or the setup is wrong: nothing was sent (exit 2)."""


class Failed(Exception):
    """The cycle failed after it began (exit 1)."""


def cache_dir():
    return Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache")


def log_path():
    return cache_dir() / "mml-cycle.log"


class Log:
    def __init__(self, path, echo=False):
        self.path, self.echo = path, echo

    def __call__(self, msg):
        line = f"[{datetime.now().astimezone().isoformat(timespec='seconds')}] [{os.getpid()}] {msg}"
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            with open(self.path, "a") as f:
                f.write(line + "\n")
        except OSError as e:
            print(f"(cannot write {self.path}: {e})", file=sys.stderr)
        if self.echo:
            print(line, file=sys.stderr, flush=True)


class Clock:
    def now(self):
        return time.monotonic()

    def sleep(self, s):
        time.sleep(s)


class Herdr:
    """The few herdr CLI calls the cycle makes. `session` (a herdr test session) is put in front of every one."""

    def __init__(self, session=None, timeout=30):
        self.prefix = ["herdr"] + (["--session", session] if session else [])
        self.timeout = timeout

    def run(self, *args):
        """(exit code, parsed JSON or None, raw stdout+stderr). A hung call counts as exit 124."""
        try:
            p = subprocess.run(self.prefix + list(args), capture_output=True, text=True, timeout=self.timeout, stdin=subprocess.DEVNULL)
        except subprocess.TimeoutExpired:
            return 124, None, "timeout"
        except OSError as e:
            return 127, None, str(e)
        raw = (p.stdout + p.stderr).strip()
        for text in (p.stdout, p.stderr):
            try:
                return p.returncode, json.loads(text), raw
            except ValueError:
                pass
        return p.returncode, None, raw

    def agent(self, pane):
        """The agent's record (a dict) on `pane`, None when there is none, an Exception text for a failed lookup."""
        rc, js, raw = self.run("agent", "get", pane)
        if rc == 0 and isinstance(js, dict) and isinstance(js.get("result", {}).get("agent"), dict):
            return js["result"]["agent"]
        code = js.get("error", {}).get("code") if isinstance(js, dict) and isinstance(js.get("error"), dict) else None
        if code == "agent_not_found":
            return None
        raise OSError(f"herdr agent get {pane} failed (exit {rc}): {raw[:200]}")

    def prompt(self, pane, text):
        rc, _, raw = self.run("agent", "prompt", pane, text)
        if rc != 0:
            raise OSError(f"herdr agent prompt {pane} failed (exit {rc}): {raw[:200]}")

    def keys(self, pane, *keys):
        rc, _, raw = self.run("agent", "send-keys", pane, *keys)
        if rc != 0:
            raise OSError(f"herdr agent send-keys {pane} failed (exit {rc}): {raw[:200]}")

    def screen(self, pane):
        rc, _, raw = self.run("agent", "read", pane, "--source", "visible", "--lines", "60")
        return raw if rc == 0 else ""


def session_of(agent):
    s = agent.get("agent_session")
    v = s.get("value") if isinstance(s, dict) else None
    return v if isinstance(v, str) and v else None


def check_agent(agent, pane, checkout):
    """Refuses (Refused) unless `agent` is a claude whose cwd is `checkout` and is not a worker."""
    if agent is None:
        raise Refused(f"pane {pane} hosts no agent")
    if agent.get("agent") != "claude":
        raise Refused(f"pane {pane} hosts a {agent.get('agent')!r} agent, not claude")
    cwd = agent.get("cwd")
    if not isinstance(cwd, str) or os.path.realpath(cwd) != os.path.realpath(checkout):
        raise Refused(f"pane {pane}'s agent runs in {cwd!r}, not in this checkout ({checkout})")
    refuse_worker(agent, pane)


def refuse_worker(agent, pane):
    name = agent.get("name") if isinstance(agent.get("name"), str) else ""
    title = agent.get("terminal_title_stripped") if isinstance(agent.get("terminal_title_stripped"), str) else ""
    if WORKER_NAME.search(name):
        raise Refused(f"pane {pane} is the worker {name!r}; only the orchestrator is cycled")
    if WORKER_TITLE.match(title):
        raise Refused(f"pane {pane} is titled {title!r}, a worker's title; only the orchestrator is cycled")


def handoff_age(checkout, limit):
    """Minutes since HANDOFF.md was written; Refused when it is missing or older than `limit`."""
    p = checkout / "HANDOFF.md"
    try:
        age = (time.time() - p.stat().st_mtime) / 60
    except OSError:
        raise Refused(f"{p} is missing: write the handoff first")
    if age > limit:
        raise Refused(f"{p} is {age:.0f} min old (limit {limit:g}): the handoff must be fresh")
    return age


class Cycle:
    def __init__(self, herdr, log, clock, pane, checkout, opts):
        self.h, self.log, self.clock, self.pane, self.checkout, self.o = herdr, log, clock, pane, checkout, opts
        self.deadline = clock.now() + opts.timeout * 60

    # -- helpers -----------------------------------------------------------------------------------------------
    def check_time(self, what):
        if self.clock.now() > self.deadline:
            raise Failed(f"overall timeout ({self.o.timeout:g} min) while {what}")

    def poll(self):
        """The pane's agent now, identity re-checked (Failed if it stopped being the orchestrator), or None while
        the pane has no agent or herdr does not answer (both are transient around a /clear)."""
        try:
            a = self.h.agent(self.pane)
        except OSError as e:
            self.log(f"WARN: {e}")
            return None
        if a is not None:
            try:
                check_agent(a, self.pane, self.checkout)
            except Refused as e:
                raise Failed(f"the pane changed under the cycle: {e}")
        return a

    def wait_ready(self, what, settle, need_session_change_from=None, give_up=None):
        """Waits until the agent is ready for input and stays so for `settle` seconds (any other state, a lost
        agent or a state change restarts it); returns the agent record. With `need_session_change_from`, the
        session id must also differ from it."""
        since, last_seq, last_state = None, None, None
        limit = self.clock.now() + give_up if give_up else None
        while True:
            self.check_time(what)
            if limit is not None and self.clock.now() > limit:
                raise Failed(f"{what}: gave up after {give_up:g} s (last state {last_state})")
            a = self.poll()
            state = a.get("agent_status") if a else None
            if state != last_state:
                self.log(f"{what}: state {last_state} -> {state}")
                last_state = state
            ok = a is not None and state in READY and a.get("interactive_ready", True) is not False
            if ok and need_session_change_from is not None and session_of(a) in (None, need_session_change_from):
                ok = False
            seq = a.get("state_change_seq") if a else None
            if ok:
                if since is None or seq != last_seq:
                    since = self.clock.now()
                if self.clock.now() - since >= settle:
                    return a
            else:
                since = None
            last_seq = seq
            self.clock.sleep(self.o.poll)

    # -- the steps -----------------------------------------------------------------------------------------------
    def run(self):
        o, log = self.o, self.log
        a = self.poll()
        check_agent(a, self.pane, self.checkout)
        age = handoff_age(self.checkout, o.max_handoff_age)
        log(f"cycle starting: pane {self.pane}, state {a.get('agent_status')}, session {session_of(a)}, HANDOFF.md {age:.0f} min old, "
            f"settle {o.settle:g} s, timeout {o.timeout:g} min")
        if o.dry_run:
            log(f"dry run: would wait until the agent is idle/done for {o.settle:g} s, send '/clear' to pane {self.pane}, "
                f"wait for a new session id and idle, send {o.prompt!r} (retry once if it does not start a turn); sending nothing")
            return

        # (a) never interrupt a turn
        a = self.wait_ready("waiting for the turn to end", o.settle)
        handoff_age(self.checkout, o.max_handoff_age)
        old = session_of(a)
        before = self.h.screen(self.pane) if old is None else ""
        if old is None:
            log("WARN: the agent reports no session id; the /clear will be judged by the screen instead")

        # (b) /clear, by pane id (the name is lost on /clear)
        log(f"sending '/clear' to pane {self.pane} (session {old})")
        try:
            self.h.prompt(self.pane, "/clear")
        except OSError as e:
            raise Failed(str(e))
        self.wait_cleared(old, before)

        # (c) the new session, ready and idle (the SessionStart hook starts team.sh --background; not waited for)
        a = self.wait_ready("waiting for the new session", o.ready_settle, need_session_change_from=old if old else None,
                            give_up=o.ready_timeout)
        log(f"new session {session_of(a)} is ready")

        # (d) the pickup prompt; it landed when the agent starts working
        for attempt in (1, 2):
            if attempt == 2:
                log("retrying: clearing the input line (ctrl+u) and sending the prompt again")
                try:
                    self.h.keys(self.pane, "ctrl+u")
                except OSError as e:
                    log(f"WARN: {e}")
            log(f"sending the pickup prompt (attempt {attempt}): {o.prompt!r}")
            try:
                self.h.prompt(self.pane, o.prompt)
            except OSError as e:
                log(f"WARN: {e}")
            if self.landed():
                log("the pickup prompt landed: the agent is working. Cycle done.")
                return
            log(f"WARN: the agent did not start working within {o.land_timeout:g} s of attempt {attempt}")
        raise Failed("the pickup prompt did not land after one retry; the new session is waiting at its prompt")

    def wait_cleared(self, old, before):
        end = self.clock.now() + self.o.clear_timeout
        while True:
            self.check_time("waiting for the /clear")
            a = self.poll()
            if a is not None:
                new = session_of(a)
                if old is not None and new is not None and new != old:
                    self.log(f"the /clear took: session {old} -> {new}")
                    return
                if old is None and self.screen_is_fresh(before):
                    self.log("the /clear took: the screen shows a fresh session")
                    return
            if self.clock.now() > end:
                raise Failed(f"the /clear did not take within {self.o.clear_timeout:g} s (session still {old}); nothing else was sent")
            self.clock.sleep(self.o.poll)

    def screen_is_fresh(self, before):
        """True when most of the long lines the screen showed before the /clear are gone."""
        lines = {ln.strip() for ln in before.splitlines() if len(ln.strip()) >= 20}
        if not lines:
            return False
        now = self.h.screen(self.pane)
        left = sum(1 for ln in lines if ln in now)
        return left * 5 <= len(lines)

    def landed(self):
        end = self.clock.now() + self.o.land_timeout
        while self.clock.now() <= end:
            a = self.poll()
            if a is not None and a.get("agent_status") in ("working", "blocked"):
                return True
            self.clock.sleep(self.o.poll)
        return False


def lock_cycle():
    """The exclusive lock of a running cycle (the fd is returned and kept open for the process's life), or None."""
    cache_dir().mkdir(parents=True, exist_ok=True)
    fd = os.open(cache_dir() / "mml-cycle.lock", os.O_RDWR | os.O_CREAT, 0o644)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        os.close(fd)
        return None
    return fd


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], epilog="Exit: 0 done/started, 1 failed, 2 refused/setup error.")
    ap.add_argument("--pane", required=True, help="the orchestrator's herdr pane id ($HERDR_PANE_ID)")
    ap.add_argument("--prompt", default=DEFAULT_PROMPT, help="the prompt sent to the new session (default: %(default)r)")
    ap.add_argument("--settle", type=float, default=10.0, help="seconds the agent must stay idle/done before /clear (default 10)")
    ap.add_argument("--timeout", type=float, default=15.0, help="overall timeout, minutes (default 15)")
    ap.add_argument("--max-handoff-age", type=float, default=60.0, help="HANDOFF.md must be younger than this, minutes (default 60)")
    ap.add_argument("--dry-run", action="store_true", help="check the guards and log what would be sent; send nothing, do not wait")
    ap.add_argument("--foreground", action="store_true", help="run in this process instead of detaching (debugging, tests)")
    ap.add_argument("--poll", type=float, default=1.0, help="seconds between state polls (default 1)")
    ap.add_argument("--clear-timeout", type=float, default=30.0, help="seconds for the /clear to take (default 30)")
    ap.add_argument("--ready-settle", type=float, default=3.0, help="seconds the new session must stay idle before the prompt (default 3)")
    ap.add_argument("--ready-timeout", type=float, default=120.0, help="seconds for the new session to become ready (default 120)")
    ap.add_argument("--land-timeout", type=float, default=10.0, help="seconds after a prompt for the agent to start working (default 10)")
    ap.add_argument("--session", help="a herdr test session (`herdr --session NAME`) instead of the running one")
    ap.add_argument("--checkout", help="the checkout the agent's cwd must be (default: this repository); a test seam")
    return ap.parse_args(argv)


def preflight(args, herdr, checkout):
    """Every guard that can be checked before anything is sent; Refused on the first that fails. Returns the pane id
    the agent sits in (`--pane` may name the agent, but the name is lost on /clear, so everything later uses the id)."""
    if os.environ.get("MML_ROLE"):
        raise Refused(f"MML_ROLE={os.environ['MML_ROLE']} is set: this is a worker's environment")
    try:
        agent = herdr.agent(args.pane)
    except OSError as e:
        raise Refused(str(e))
    check_agent(agent, args.pane, checkout)
    pane = agent.get("pane_id") if isinstance(agent.get("pane_id"), str) and agent.get("pane_id") else args.pane
    own = os.environ.get("HERDR_PANE_ID")
    if own and own != pane:
        try:
            mine = herdr.agent(own)
        except OSError as e:
            raise Refused(f"cannot identify the calling pane {own}: {e}")
        if mine is not None:
            refuse_worker(mine, own)
    handoff_age(checkout, args.max_handoff_age)
    return pane


def main(argv=None):
    args = parse(sys.argv[1:] if argv is None else argv)
    checkout = Path(args.checkout or REPO).resolve()
    herdr = Herdr(args.session)
    log = Log(log_path(), echo=args.foreground and sys.stderr.isatty())  # a detached copy's stderr is the log itself
    try:
        pane = preflight(args, herdr, checkout)
        if args.dry_run:
            Cycle(herdr, log, Clock(), pane, checkout, args).run()
            return 0
        if not args.foreground:
            fd = lock_cycle()
            if fd is None:
                raise Refused("another cycle is running (lock held); see " + str(log_path()))
            os.close(fd)  # only a probe: the detached copy takes the lock for real
            out = open(log_path(), "a")
            child = subprocess.Popen([sys.executable, os.path.abspath(__file__), "--foreground", *argv_for_child(argv, pane)],
                                     stdin=subprocess.DEVNULL, stdout=out, stderr=out, close_fds=True, start_new_session=True,
                                     env={**os.environ, "PYTHONUNBUFFERED": "1"})
            log(f"started the detached cycle, pid {child.pid}")
            print(f"session_cycle: detached copy running as pid {child.pid}; log {log_path()}")
            return 0
        fd = lock_cycle()
        if fd is None:
            raise Refused("another cycle is running (lock held)")
        Cycle(herdr, log, Clock(), pane, checkout, args).run()
        return 0
    except Refused as e:
        log(f"REFUSED: {e}")
        print(f"session_cycle: refused: {e}", file=sys.stderr)
        return 2
    except Failed as e:
        log(f"FAILED: {e}")
        print(f"session_cycle: FAILED: {e}", file=sys.stderr)
        return 1
    except Exception as e:  # a bug must not leave the orchestrator guessing
        log(f"FAILED: unexpected {type(e).__name__}: {e}")
        print(f"session_cycle: FAILED: {type(e).__name__}: {e}", file=sys.stderr)
        return 1


def argv_for_child(argv, pane):
    """The detached copy's arguments: ours, with --pane replaced by the resolved pane id."""
    out, skip = [], False
    for a in sys.argv[1:] if argv is None else argv:
        if skip:
            skip = False
        elif a == "--pane":
            skip = True
        elif not a.startswith("--pane="):
            out.append(a)
    return out + ["--pane", pane]


if __name__ == "__main__":
    sys.exit(main())
