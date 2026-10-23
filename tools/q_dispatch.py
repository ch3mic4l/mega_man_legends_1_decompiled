#!/usr/bin/env python3
"""The dispatcher of the work queue: gives the next task of a pane's tier to an idle pane, always in a fresh session (Claude `/clear`, Codex `/new`),
and finishes the tasks whose report is done. DRY RUN by default: it prints what it would send to which pane and changes nothing (the queue is
simulated inside a transaction that is rolled back, no prep runs, no event is logged). `--live` acts.

Usage: .venv/bin/python tools/q_dispatch.py [--db PATH] [--config config/q_panes.yaml] [--dry-run | --live] [--loop] [--interval SECS] [--pane NAME ...]

A pane is free only when the QUEUE says so (no task of the queue is running on it) and herdr agrees it can take input (idle/done, interactive_ready);
herdr's status alone is not enough (a Claude pane waiting on a background shell shows `done`). Only panes of config/q_panes.yaml are ever touched,
never the orchestrator's (refused by name and title), and each is checked (agent kind, name, cwd) before anything is sent. For a free pane with a
runnable task (tools/q.py `next`): the task's `prep` command runs (its failure fails the task, once, never retried); the task is reserved (`start`);
the pane gets `/clear` (Claude) or `/new` (Codex: the "current checkout" chooser is answered with Enter once, after reading it, and the cwd is checked
afterwards) and the fresh session is waited for; then the prompt; then the pane is read back to verify it landed (a working agent, a moved counter, or the
task id on the screen). Any failure after the reservation fails the task with the reason (the orchestrator decides; nothing is retried in a loop).
Reaping: a running task whose report ends with its STATUS:/VERDICT: line (written after the task started) and whose pane is idle or gone is finished like
`q.py done` (the Codex reviewers never call the queue).
Locks and stops: one live dispatcher (<team dir>/q_dispatch.lock), and a file <team dir>/STOP (`touch .team/STOP`) stops it (live: exits, dry run: says so).
Exit codes: 0 pass done (or STOP), 2 setup error (config, queue, lock, herdr not answering).
"""
import argparse
import fcntl
import os
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import q  # noqa: E402
import session_cycle as sc  # noqa: E402

REPO = Path(__file__).resolve().parent.parent
CONFIG = REPO / "config" / "q_panes.yaml"
KINDS = ("claude", "codex")
CHOOSER = re.compile(r"(?i)use current (git )?(worktree|checkout)|current checkout")
OTHER_OPTION = re.compile(r"(?i)\bnew worktree\b")
MARKERS = "›>❯▶●*"  # what a selection list draws before the highlighted row


class SetupError(Exception):
    pass


class DispatchError(Exception):
    """A failure after the task was reserved: the task is failed with this text."""


def load_config(path):
    try:
        raw = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"cannot read {path}: {e}")
    if not isinstance(raw, dict) or not isinstance(raw.get("panes"), dict) or not raw["panes"]:
        raise SetupError(f"{path}: no `panes` mapping")
    panes = {}
    for name, c in raw["panes"].items():
        if not isinstance(c, dict):
            raise SetupError(f"{path}: pane {name}: not a mapping")
        if re.search(r"(?i)orchestrator", str(name)):
            raise SetupError(f"{path}: pane {name}: the orchestrator is never dispatched to")
        if c.get("tier") not in q.TIERS or c.get("kind") not in KINDS or not isinstance(c.get("worktree"), str):
            raise SetupError(f"{path}: pane {name}: needs tier {q.TIERS}, kind {KINDS} and a worktree")
        secs = c.get("sections") or []
        if not isinstance(secs, list) or not all(isinstance(x, str) and x and "'" not in x for x in secs):
            raise SetupError(f"{path}: pane {name}: sections must be a list of plain strings")
        panes[name] = {"tier": c["tier"], "kind": c["kind"], "lane": c.get("lane"), "worktree": str(Path(c["worktree"]).expanduser().resolve()),
                       "sections": secs, "enabled": c.get("enabled", True) is not False}
    return {"docs": raw.get("docs", "docs/team.md"), "panes": panes}


def build_prompt(cfg, docs, task, jobs, resumed):
    """The one-line prompt for a fresh session on `task` (a q task row)."""
    secs = " and ".join(f"'{s}'" for s in cfg["sections"])
    read = f"Read {docs}" + (f", sections {secs}," if secs else ",")
    tid, report = task["id"], task["report"]
    if cfg["kind"] == "codex":
        text = (f"Read CLAUDE.md and docs/legal.md, then {docs} section 'Reviewer brief', then read {task['brief']} and do the review it describes. "
                f"Write your review at {report}: your only write, ending with a line `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`. "
                f"Do not run tools/q.py (the dispatcher finishes queue task {tid} when your review is complete). "
                "Reply in this pane with the review path and one line.")
    else:
        text = (f"{read} then read {task['brief']} and do the task it describes (queue task {tid}). "
                + (f"Write the report at {report} (last line exactly `STATUS: DONE` or `STATUS: BLOCKED`, written only when every check has its result). "
                   if report else "")
                + f"At the end run `.venv/bin/python tools/q.py done {tid}" + (f" --report {report}" if report else "") + "` "
                "(from your worktree), then reply in this pane with the report path and one line. "
                f"The only queue commands you may run are on your own task {tid}: `tools/q.py job add --kind farm|runner|local ... --task {tid}` or "
                f"`job launch ... --task {tid}` (to record a long run), `park {tid} --job JOBID` (to end now and be resumed when it finishes), "
                f"`done {tid} --report PATH` and `fail {tid} --reason TEXT`. Never add, cancel, start or reprioritise tasks: the orchestrator alone does that.")
    if resumed and jobs:
        done = "; ".join(f"job {j['id']} ({j['kind']}) {j['state']}" + (f": {j['result']}" if j["result"] else "")
                         + (f" (result in {j['result_path']})" if j["result_path"] else "") for j in jobs)
        text += (f" This task is RESUMED: it was parked on jobs that have finished ({done}). Your earlier work is in this worktree; "
                 f"`.venv/bin/python tools/q.py show {tid}` has the details.")
    return re.sub(r"\s+", " ", text).strip()


class Dispatcher:
    def __init__(self, queue, herdr, cfg, root, live=False, only=(), sleep=time.sleep, out=print, step_timeout=90.0, prep_timeout=3600):
        self.q, self.h, self.cfg, self.root, self.live = queue, herdr, cfg, root, live
        self.only, self.sleep, self.out = set(only), sleep, out
        self.step_timeout, self.prep_timeout = step_timeout, prep_timeout
        self.docs = str(Path(root) / cfg["docs"])
        self.noted = set()

    def note(self, key, text):
        if key not in self.noted:
            self.noted.add(key)
            self.out(f"q_dispatch: {text}")

    def event(self, text):
        self.q.event(text)
        self.out(f"q_dispatch: {text}")

    # --- herdr
    def agents(self):
        rc, js, raw = self.h.run("agent", "list")
        res = js.get("result") if rc == 0 and isinstance(js, dict) else None
        if not isinstance(res, dict) or not isinstance(res.get("agents"), list):
            raise OSError(f"herdr agent list failed or gave no list (exit {rc}): {raw[:160]}")
        found = {}
        for rec in res["agents"]:
            try:
                a = sc.parse_agent(rec)
            except sc.Unusable:
                continue
            if a["name"]:
                found.setdefault(a["name"], a)
        return found

    def identity(self, name, cfg, a):
        """Why this agent record is not the pane `name` of the config (None: it is)."""
        if a["agent"] != cfg["kind"]:
            return f"agent kind {a['agent']} is not {cfg['kind']}"
        if os.path.realpath(a["cwd"]) != cfg["worktree"]:
            return f"cwd {a['cwd']} is not {cfg['worktree']}"
        if re.search(r"(?i)orchestrator", a["title"] or "") or re.search(r"(?i)orchestrator", name):
            return "it is the orchestrator"
        return None

    # --- the pass
    def run_pass(self):
        """Returns {"dispatched": [...], "reaped": [...], "failed": [...]}."""
        result = {"dispatched": [], "reaped": [], "failed": []}
        try:
            agents = self.agents()
        except OSError as e:
            raise SetupError(str(e))
        try:
            self.reap(agents, result)
            for name, cfg in self.cfg["panes"].items():
                if self.stopped():
                    break
                if not cfg["enabled"] or (self.only and name not in self.only):
                    continue
                self.consider(name, cfg, agents.get(name), result)
        finally:
            if self.q.dry:
                self.q.finish_dry()
        return result

    def stopped(self):
        return (q.team_dir(self.q.path) / "STOP").exists()

    def consider(self, name, cfg, a, result):
        run = self.q.db.execute("SELECT id FROM tasks WHERE state='running' AND pane=?", (name,)).fetchone()
        if run:
            return  # the queue says it is busy
        if a is None:
            self.note(("absent", name), f"{name}: no agent of that name (not started?); skipped")
            return
        why = self.identity(name, cfg, a)
        if why:
            self.note(("identity", name, why), f"{name}: {why}; skipped (nothing sent)")
            return
        if a["status"] not in sc.READY or a["ready"] is not True:
            return  # working, blocked or not ready for input: not free
        task = q.pick_next(self.q.db, cfg["tier"], cfg["lane"])
        if task is None:
            return
        try:
            self.dispatch(name, cfg, a, task, result)
        except PrepFailed:
            result["failed"].append(task["id"])
        except DispatchError as e:
            with self.q.tx() as db:
                if self.q.task(task["id"], db)["state"] == "running":
                    db.execute("UPDATE tasks SET state='failed', pane=NULL, finished=?, note=? WHERE id=?", (time.time(), f"dispatch: {e}", task["id"]))
            self.event(f"dispatch-failed id={task['id']} pane={name} reason={e}")
            result["failed"].append(task["id"])

    def dispatch(self, name, cfg, a, task, result):
        tid = task["id"]
        resumed = task["state"] == "ready"
        jobs = self.q.db.execute("SELECT * FROM jobs WHERE task=? ORDER BY created", (tid,)).fetchall() if resumed else []
        prompt = build_prompt(cfg, self.docs, task, jobs, resumed)
        fresh = "/clear" if cfg["kind"] == "claude" else "/new"
        if not self.live:
            self.out(f"q_dispatch: DRY RUN: would give {tid} (tier {task['tier']}, priority {task['priority']}{', resumed' if resumed else ''}) to {name} "
                     f"({a['pane_id']}, {cfg['kind']}, lane {cfg['lane'] or '-'})")
            if task["prep"]:
                self.out(f"    prep: {task['prep']}")
            self.out(f"    send {fresh}" + (", answer the worktree chooser with Enter after reading it, check the cwd" if cfg["kind"] == "codex" else "")
                     + f", wait for the fresh session\n    then prompt: {prompt}")
            with self.q.tx() as db:  # reserve inside the simulation, so the next pane is not offered the same task
                q.do_start(self.q, db, tid, name, cfg["lane"], a["pane_id"])
            result["dispatched"].append(tid)
            return
        if task["prep"]:
            self.prep(task)
        with self.q.tx() as db:
            try:
                q.do_start(self.q, db, tid, name, cfg["lane"], a["pane_id"])
            except q.Refused as e:
                self.note(("refused", tid, str(e)), f"{tid}: {e}")
                return
        try:
            before = self.fresh_session(name, cfg, a)  # the fresh session's own record: the baseline the prompt must move
            self.h.prompt(a["pane_id"], prompt)
        except (OSError, sc.Unusable) as e:
            raise DispatchError(str(e))
        if not self.landed(a["pane_id"], before, tid):
            raise DispatchError("the prompt was sent but the pane does not show it (not working, no counter moved, task id not on the screen)")
        self.event(f"dispatch-sent id={tid} pane={name} tier={cfg['tier']}" + (" resumed" if resumed else ""))
        result["dispatched"].append(tid)

    def prep(self, task):
        tid = task["id"]
        try:
            p = subprocess.run(["bash", "-c", task["prep"]], cwd=self.root, capture_output=True, text=True, timeout=self.prep_timeout,
                               stdin=subprocess.DEVNULL)
            rc, tail = p.returncode, (p.stderr or p.stdout).strip().splitlines()[-1:]
        except subprocess.TimeoutExpired:
            rc, tail = 124, ["timeout"]
        if rc != 0:
            with self.q.tx() as db:
                db.execute("UPDATE tasks SET state='failed', finished=?, note=? WHERE id=?", (time.time(), f"prep failed (exit {rc})", tid))
            self.event(f"dispatch-prep-failed id={tid} exit={rc} {' '.join(tail)[:120]}")
            raise PrepFailed()

    # --- fresh session
    def poll(self, pane):
        return sc.parse_agent(self.h.agent(pane), pane=pane)

    def wait_for(self, what, pane, ok):
        """Polls the agent of `pane` until ok(record) holds or the step timeout; the record, else DispatchError."""
        end = time.monotonic() + self.step_timeout
        last = None
        while True:
            try:
                last = self.poll(pane)
            except (OSError, sc.Unusable):
                last = None
            if last is not None and ok(last):
                return last
            if time.monotonic() >= end:
                raise DispatchError(f"{what}: not done within {self.step_timeout:g} s")
            self.sleep(1.0)

    def fresh_session(self, name, cfg, a):
        pane = a["pane_id"]
        new = lambda r: (r["session"] != a["session"] if a["session"] else r["state_seq"] != a["state_seq"])  # noqa: E731
        ready = lambda r: r["status"] in sc.READY and r["ready"] is True  # noqa: E731
        if cfg["kind"] == "claude":
            self.h.prompt(pane, "/clear")
            self.wait_for("the /clear did not take", pane, lambda r: new(r) and ready(r))
            self.sleep(2.0)  # the SessionStart hook may still be starting
            return self.wait_for("the fresh session is not ready", pane, ready)
        self.h.prompt(pane, "/new")
        pressed = False
        end = time.monotonic() + self.step_timeout
        while True:
            try:
                r = self.poll(pane)
            except (OSError, sc.Unusable):
                r = None
            if r is not None and new(r) and ready(r):
                break
            if not pressed:
                screen = self.h.screen(pane)
                if CHOOSER.search(screen):
                    if not self.chooser_on_current(screen):
                        raise DispatchError("the /new chooser highlights another option than the current checkout; nothing pressed, the pane is left at the chooser")
                    self.h.keys(pane, "enter")
                    pressed = True
            if time.monotonic() >= end:
                raise DispatchError("the /new did not give a fresh ready session" + ("" if pressed else " (no chooser seen)"))
            self.sleep(1.0)
        if os.path.realpath(r["cwd"]) != cfg["worktree"]:
            raise DispatchError(f"after /new the cwd is {r['cwd']}, not {cfg['worktree']} (a stray Codex worktree? nothing more was sent)")
        self.sleep(1.0)
        return self.wait_for("the fresh session is not ready", pane, ready)

    @staticmethod
    def chooser_on_current(screen):
        """True unless the screen draws a selection marker on the other option (no markers at all: cannot tell, and Enter is the documented answer)."""
        cur = [l for l in screen.splitlines() if CHOOSER.search(l)]
        oth = [l for l in screen.splitlines() if OTHER_OPTION.search(l) and not CHOOSER.search(l)]
        mark = lambda l: l.lstrip()[:1] in MARKERS  # noqa: E731
        if any(mark(l) for l in cur):
            return True
        return not any(mark(l) for l in oth)

    def landed(self, pane, before, tid):
        end = time.monotonic() + self.step_timeout / 3
        while True:
            try:
                r = self.poll(pane)
                if r["status"] in ("working", "blocked") or r["state_seq"] != before["state_seq"] or r["completion_seq"] != before["completion_seq"]:
                    return True
            except (OSError, sc.Unusable):
                pass
            try:
                if tid in self.h.screen(pane):
                    return True
            except OSError:
                pass
            if time.monotonic() >= end:
                return False
            self.sleep(1.0)

    # --- reaping
    def reap(self, agents, result):
        for t in self.q.db.execute("SELECT * FROM tasks WHERE state='running' AND report IS NOT NULL").fetchall():
            marker = q.read_marker(t["report"])
            if marker is None:
                continue
            try:
                fresh = os.path.getmtime(t["report"]) >= (t["started"] or 0) - 1
            except OSError:
                continue
            a = agents.get(t["pane"])
            if not fresh or (a is not None and a["status"] not in sc.READY):
                continue
            if not self.live:
                self.out(f"q_dispatch: DRY RUN: would finish {t['id']} ({marker}) from {t['report']}")
                result["reaped"].append(t["id"])
                continue
            try:
                with self.q.tx() as db:
                    cur = self.q.task(t["id"], db)
                    if cur["state"] == "running":
                        q.complete(self.q, db, cur, t["report"])
                        result["reaped"].append(t["id"])
            except q.Usage:
                pass


class PrepFailed(DispatchError):
    pass


def main(argv=None):
    ap = argparse.ArgumentParser(description="Gives queue tasks to idle panes in fresh sessions (dry run unless --live).")
    ap.add_argument("--db")
    ap.add_argument("--config", default=str(CONFIG))
    ap.add_argument("--live", action="store_true", help="act (the default prints what it would do)")
    ap.add_argument("--dry-run", action="store_true", help="print what would be done and change nothing (the default; refused together with --live)")
    ap.add_argument("--loop", action="store_true")
    ap.add_argument("--interval", type=float, default=30.0)
    ap.add_argument("--pane", action="append", default=[], help="only these panes of the config")
    ap.add_argument("--herdr-session", help="a herdr test session")
    ap.add_argument("--step-timeout", type=float, default=90.0)
    a = ap.parse_args(argv)
    try:
        sys.stdout.reconfigure(line_buffering=True)  # a loop's passes reach a log file or a pipe as they happen
    except (AttributeError, ValueError):
        pass
    if a.live and a.dry_run:
        ap.error("--live and --dry-run exclude each other")
    try:
        cfg = load_config(a.config)
        for n in a.pane:
            if n not in cfg["panes"]:
                raise SetupError(f"--pane {n}: not in {a.config}")
        queue = q.Queue(a.db or q.default_db())
    except SetupError as e:
        print(f"q_dispatch: {e}", file=sys.stderr)
        return 2
    except Exception as e:  # noqa: BLE001
        print(f"q_dispatch: cannot open the queue: {e}", file=sys.stderr)
        return 2
    queue.dry = not a.live
    lock = None
    if a.live:
        lock = open(q.team_dir(queue.path) / "q_dispatch.lock", "w")
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            print("q_dispatch: another dispatcher is running (q_dispatch.lock)", file=sys.stderr)
            return 2
    d = Dispatcher(queue, sc.Herdr(a.herdr_session), cfg, str(q.main_checkout()), a.live, a.pane, step_timeout=a.step_timeout)
    print(f"q_dispatch: {'LIVE' if a.live else 'DRY RUN (nothing is sent or changed)'}; panes: "
          + ", ".join(n for n, c in cfg["panes"].items() if c["enabled"] and (not a.pane or n in a.pane)))
    while True:
        if d.stopped():
            print("q_dispatch: STOP file present; " + ("exiting" if a.live else "a live run would exit now"))
            return 0
        try:
            r = d.run_pass()
        except SetupError as e:
            print(f"q_dispatch: {e}", file=sys.stderr)
            if not a.loop:
                return 2
            r = None
        if r is not None:
            print(f"q_dispatch: pass: {len(r['dispatched'])} dispatched, {len(r['reaped'])} reaped, {len(r['failed'])} failed")
        if not a.loop:
            return 0
        time.sleep(a.interval)


if __name__ == "__main__":
    sys.exit(main())
