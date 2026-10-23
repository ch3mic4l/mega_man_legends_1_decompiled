#!/usr/bin/env python3
"""The job watcher of the work queue (zero tokens): looks at every open job of tools/q.py and marks the finished ones, which makes their parked
task `ready` (priority raised) for the dispatcher. Run `--once` from a timer, or let it loop (`--interval`).

Usage: .venv/bin/python tools/q_watch.py [--db PATH] [--once] [--interval SECS] [--stale-hours H]

What it looks at (only the jobs recorded in the queue; it never cancels or changes anything outside the queue DB and the events log):
  farm    `ssh HOST 'cd CWD && farm ls --json'`, one call per host and pass; the records whose id (or group) the job names. All of them
          finished -> done when each is `done`, failed when one is `failed`/`lost`/`cancelled` (the reason goes in the result).
  runner  the job's exit file (written by `q.py job launch --kind runner`, which runs tools/ci_remote.sh): exit 0 plus the `ci_local: ...: PASS`
          line in its output is done; exit 1 is a failed check; exit 2/3 (setup error or busy / no verdict) is failed with that reason.
  local   the same, from the exit file; a dead pid without an exit file is failed.
A lost connection, an unreadable answer or an exit file that is not a number is NOT a result: the job stays open and one `watch-error` line
goes to the events log (once per distinct message). Events: <team dir>/queue-events.log (`tools/await.sh` waits on it).
Exit codes: 0 (a pass done, or stopped by a signal), 2 setup error (database, another watcher running).
"""
import argparse
import fcntl
import json
import os
import re
import signal
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import q  # noqa: E402

HOST_RE = re.compile(r"^[A-Za-z0-9_.-]+(@[A-Za-z0-9_.-]+)?$")
ID_RE = re.compile(r"^[A-Za-z0-9_.-]+$")
CWD_RE = re.compile(r"^/[A-Za-z0-9_./-]*$")
FARM_ACTIVE_STATES = ("queued", "running")
SSH_OPTS = ["-o", "BatchMode=yes", "-o", "ConnectTimeout=15", "-o", "ServerAliveInterval=15", "-o", "ServerAliveCountMax=3"]
PASS_RE = re.compile(r"^ci_local: [0-9a-f]+: PASS\b", re.M)
RUNNER_EXIT = {1: "a check failed", 2: "setup error or the runner was busy", 3: "no verdict (the connection was lost or the run did not finish)"}


class Watcher:
    def __init__(self, queue, ssh="ssh", stale_hours=12.0):
        self.q = queue
        self.ssh = ssh
        self.stale = stale_hours * 3600
        self.warned = set()

    def warn(self, key, text):
        """One `watch-error` line per distinct message, not one per pass."""
        if key not in self.warned:
            self.warned.add(key)
            self.q.event(f"watch-error {text}")

    # --- farm
    def farm_records(self, host, cwd):
        """The parsed `farm ls --json` list for (host, cwd), or None (and a warning) when the call or its answer is unusable."""
        if not HOST_RE.match(host) or not CWD_RE.match(cwd):
            self.warn(("bad", host, cwd), f"unusable farm host/cwd {host!r} {cwd!r}")
            return None
        try:
            p = subprocess.run([self.ssh] + SSH_OPTS + [host, f"cd {cwd} && farm ls --json"], capture_output=True, text=True, timeout=120,
                               stdin=subprocess.DEVNULL)
        except (OSError, subprocess.TimeoutExpired) as e:
            self.warn(("farm", host, str(e)[:60]), f"farm ls on {host} failed: {type(e).__name__}")
            return None
        if p.returncode != 0:
            self.warn(("farm", host, p.returncode), f"farm ls on {host} failed (exit {p.returncode}): {one(p.stderr or p.stdout)[:120]}")
            return None
        try:
            recs = json.loads(p.stdout)
        except ValueError:
            self.warn(("farm", host, "json"), f"farm ls on {host} gave unparsable output")
            return None
        if not isinstance(recs, list) or not all(isinstance(r, dict) for r in recs):
            self.warn(("farm", host, "shape"), f"farm ls on {host} gave an unexpected shape")
            return None
        self.warned = {w for w in self.warned if not (w[0] == "farm" and w[1] == host)}  # reachable again: a later failure is news
        return recs

    def judge_farm(self, job, recs):
        """(state, result) for a farm job from the records, or None while any is active or not listed yet."""
        h = json.loads(job["handle"])
        ids, group = h.get("ids") or [], h.get("group")
        mine = [r for r in recs if r.get("id") in ids or (group and r.get("group") == group)]
        listed = {r.get("id") for r in mine}
        missing = [i for i in ids if i not in listed]
        if missing or not mine:
            self.warn(("missing", job["id"], tuple(missing)), f"job {job['id']}: farm does not list {','.join(missing) or group}")
            return None
        if any(r.get("active") or r.get("state") in FARM_ACTIVE_STATES for r in mine):
            return None
        bad = [r for r in mine if r.get("state") != "done"]
        if not bad:
            return "done", f"farm: {len(mine)} job(s) done"
        r = bad[0]
        return "failed", f"farm {r.get('id')}: {r.get('state')}" + (f" ({r['reason']})" if r.get("reason") else "") + \
            (f", {len(bad)} of {len(mine)} not done" if len(bad) > 1 else "")

    # --- runner / local
    def judge_process(self, job):
        h = json.loads(job["handle"])
        ef = Path(h["exit_file"]) if h.get("exit_file") else None
        if ef and ef.exists():
            try:
                rc = int(ef.read_text().strip())
            except (OSError, ValueError):
                self.warn(("exit", job["id"]), f"job {job['id']}: exit file {ef} is not a number")
                return None
            if job["kind"] == "runner":
                return self.judge_runner(h, rc)
            return ("done", "exit 0") if rc == 0 else ("failed", f"exit {rc}")
        pid = h.get("pid")
        if pid and alive(pid, h.get("pid_start")):
            return None
        if pid and not (ef and ef.exists()):
            return "failed", f"pid {pid} is gone and left no exit status"
        return None  # externally started, no pid: only its exit file can tell

    def judge_runner(self, h, rc):
        out = ""
        if h.get("out_file"):
            try:
                out = Path(h["out_file"]).read_text(errors="replace")
            except OSError:
                pass
        if rc == 0:
            if PASS_RE.search(out):
                return "done", "runner: PASS"
            return "failed", "runner exit 0 but no `ci_local: ...: PASS` line (not accepted as a pass)"
        return "failed", f"runner exit {rc}: {RUNNER_EXIT.get(rc, 'a check failed')}"

    # --- one pass
    def run_once(self):
        """Returns the number of jobs finished in this pass."""
        jobs = self.q.db.execute("SELECT * FROM jobs WHERE state='open' ORDER BY created").fetchall()
        by_host = {}
        for j in jobs:
            if j["kind"] == "farm":
                h = json.loads(j["handle"])
                by_host.setdefault((h.get("host") or "chris@chris", h.get("cwd") or "/farm/home/chris"), []).append(j)
        recs = {key: self.farm_records(*key) for key in by_host}
        n = 0
        for j in jobs:
            if j["kind"] == "farm":
                h = json.loads(j["handle"])
                r = recs[(h.get("host") or "chris@chris", h.get("cwd") or "/farm/home/chris")]
                verdict = self.judge_farm(j, r) if r is not None else None
            else:
                verdict = self.judge_process(j)
            if verdict is None:
                age = time.time() - j["created"]
                if self.stale and age > self.stale:
                    self.warn(("stale", j["id"]), f"job {j['id']} has been open {age / 3600:.1f} h")
                continue
            state, result = verdict
            path = json.loads(j["handle"]).get("logs")
            try:
                with self.q.tx() as db:
                    if self.q.job(j["id"], db)["state"] == "open":
                        q.finish_job(self.q, db, j["id"], state, result, path)
                        n += 1
            except q.Refused:
                pass
        return n


def one(s):
    return re.sub(r"\s+", " ", s).strip()


def alive(pid, start):
    """The process is running: it has a /proc entry that is no zombie (a zombie has finished) and, when the start time was recorded, the same one."""
    try:
        stat = Path(f"/proc/{pid}/stat").read_text()
        fields = stat[stat.rindex(")") + 2:].split()
    except (OSError, ValueError):
        return False
    if fields[0] in ("Z", "X"):
        return False
    return start is None or int(fields[19]) == start


def main(argv=None):
    ap = argparse.ArgumentParser(description="Marks finished jobs of the work queue (zero tokens).")
    ap.add_argument("--db")
    ap.add_argument("--once", action="store_true", help="one pass, then exit")
    ap.add_argument("--interval", type=float, default=60.0)
    ap.add_argument("--stale-hours", type=float, default=12.0, help="one watch-error line for a job open longer than this (0: never)")
    ap.add_argument("--ssh", default=os.environ.get("Q_WATCH_SSH", "ssh"))
    a = ap.parse_args(argv)
    try:
        queue = q.Queue(a.db or q.default_db())
    except Exception as e:  # noqa: BLE001 - any setup failure is exit 2
        print(f"q_watch: cannot open the queue: {e}", file=sys.stderr)
        return 2
    lock = open(q.team_dir(queue.path) / "q_watch.lock", "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        print("q_watch: another watcher is running (q_watch.lock)", file=sys.stderr)
        return 2
    stop = []
    signal.signal(signal.SIGTERM, lambda *_: stop.append(1))
    signal.signal(signal.SIGINT, lambda *_: stop.append(1))
    w = Watcher(queue, a.ssh, a.stale_hours)
    while True:
        n = w.run_once()
        if n:
            print(f"q_watch: {n} job(s) finished", flush=True)
        if a.once or stop:
            return 0
        t = time.monotonic() + a.interval
        while time.monotonic() < t and not stop:
            time.sleep(min(1.0, a.interval))
        if stop:
            return 0


if __name__ == "__main__":
    sys.exit(main())
