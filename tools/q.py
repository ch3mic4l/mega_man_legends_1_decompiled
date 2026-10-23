#!/usr/bin/env python3
"""The work queue of the agent team (SQLite, one machine, no service): tasks tagged with the model tier they need, jobs on the farm / the
runner / this machine that park a task until they finish, and the claims that keep two tasks off the same function or file. This CLI is the
only API (tools/q_watch.py and tools/q_dispatch.py import it for their own writes), so the store can change later.

Usage: .venv/bin/python tools/q.py [--db PATH] VERB ...
  add ID --tier T (--brief PATH | --template NAME --set k=v ...) [--kind K] [--priority N] [--lane L] [--worktree DIR]
         [--claim C ...] [--after TASK ...] [--prep CMD] [--report PATH]
  next --tier T [--lane L] [--take PANE] [--json]     the task to run next (--take: reserve it for PANE in the same transaction)
  start ID --pane P [--lane L]    park ID --job J ...    done ID [--report P]    fail ID [--reason TEXT]    cancel ID
  release ID --orchestrator       retry ID --orchestrator       priority ID N
  job add|launch|done|fail|cancel|ls|show ...     ls [--state S] [--tier T] [--all] [--json]     show ID [--json]     claims [--check C ...]
Roles (user 2026-10-23): the orchestrator (no MML_ROLE in the environment) submits and changes every task (add, next --take, start, cancel,
release, retry, priority, job done/fail/cancel); a worker pane (MML_ROLE set) only records its own jobs (job add/launch --task ID), parks its own
running task (park) and closes it (done, fail); it is refused anything else, with the reason. Reads (ls, show, claims, next, job ls/show) are open.
Exit codes: 0 done, 1 refused (wrong state, claims overlap, a dependency open, nothing runnable), 2 usage or setup error (bad data, no such
task, a report that is not finished). Every option, the schema and the safety rules: docs/commands.md, "tools/q.py"; the flow: docs/team.md,
"The work queue". Game-free: ids, paths, names and times only.
"""
import argparse
import json
import os
import re
import sqlite3
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
TEMPLATES = Path(__file__).resolve().parent / "q_templates"

TIERS = ("haiku", "sonnet", "opus", "codex")
TASK_STATES = ("queued", "running", "parked", "ready", "done", "failed", "cancelled")
JOB_KINDS = ("farm", "runner", "local")
JOB_STATES = ("open", "done", "failed", "cancelled")
HOLDING = ("running", "parked", "ready")  # states whose claims others must not overlap
READY_BOOST = 1000  # added to a parked task's priority when its jobs finish (and `ready` sorts before `queued` anyway)
ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,80}$")
MARKER_RE = re.compile(r"^(STATUS: (DONE|BLOCKED)|VERDICT: (APPROVE|CHANGES REQUESTED))$")

SCHEMA = """
CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS tasks (
  seq INTEGER PRIMARY KEY AUTOINCREMENT,
  id TEXT NOT NULL UNIQUE,
  kind TEXT NOT NULL DEFAULT 'task',
  tier TEXT NOT NULL CHECK (tier IN ('haiku','sonnet','opus','codex')),
  priority INTEGER NOT NULL DEFAULT 0,
  state TEXT NOT NULL DEFAULT 'queued' CHECK (state IN ('queued','running','parked','ready','done','failed','cancelled')),
  brief TEXT NOT NULL,
  lane TEXT,            -- the lane that must run it (a fix round: the lane owning the branch); NULL = any lane of the tier
  worktree TEXT,        -- information for the brief: where the work lives
  claims TEXT NOT NULL DEFAULT '[]',   -- JSON list: 'unit:func', 'unit:*' or a file path (a directory ends with '/')
  deps TEXT NOT NULL DEFAULT '[]',     -- JSON list of task ids that must be done first
  prep TEXT,            -- a command the dispatcher runs before it sends the prompt
  pane TEXT,            -- the pane running it (state running only)
  pane_id TEXT,         -- its herdr pane id when the dispatcher knew it: a worker's own-task check compares it with $HERDR_PANE_ID
  run_lane TEXT,        -- the lane of the pane that started it; a task that parks is bound to it (the work is in that worktree)
  report TEXT,          -- the report path the task names; `done --report` overwrites it
  note TEXT,
  attempts INTEGER NOT NULL DEFAULT 0,
  created REAL NOT NULL, started REAL, finished REAL, ready_at REAL
);
CREATE TABLE IF NOT EXISTS jobs (
  id TEXT PRIMARY KEY,
  kind TEXT NOT NULL CHECK (kind IN ('farm','runner','local')),
  handle TEXT NOT NULL,   -- JSON: farm {host, cwd, ids, group}; runner {rev, steps, host, pid, exit_file, out_file, logs}; local {pid, exit_file, out_file}
  state TEXT NOT NULL DEFAULT 'open' CHECK (state IN ('open','done','failed','cancelled')),
  task TEXT,              -- the task this job parks (it becomes `ready` when all its jobs are finished)
  result_path TEXT, result TEXT,
  created REAL NOT NULL, finished REAL
);
CREATE INDEX IF NOT EXISTS tasks_state ON tasks (state, tier);
CREATE INDEX IF NOT EXISTS jobs_task ON jobs (task);
"""


class Refused(Exception):
    """The state does not allow it (exit 1)."""


class Usage(Exception):
    """Bad data or setup (exit 2)."""


# ---------------------------------------------------------------------------------------------- store

def team_dir(db_path):
    return Path(db_path).resolve().parent


def main_checkout():
    """The main checkout (the one holding .git): a worktree's own .team/ is not the shared one."""
    try:
        out = subprocess.run(["git", "-C", str(REPO), "rev-parse", "--path-format=absolute", "--git-common-dir"], capture_output=True,
                             text=True, timeout=20)
        common = Path(out.stdout.strip())
        if out.returncode == 0 and common.name == ".git":
            return common.parent
    except (OSError, subprocess.TimeoutExpired):
        pass
    return REPO


def default_db():
    """MML_QUEUE_DB, else .team/queue.db of the MAIN checkout."""
    env = os.environ.get("MML_QUEUE_DB")
    return Path(env) if env else main_checkout() / ".team" / "queue.db"


class Queue:
    def __init__(self, path):
        self.path = Path(path)
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.db = sqlite3.connect(str(self.path), timeout=60, isolation_level=None)
        self.db.row_factory = sqlite3.Row
        self.db.execute("PRAGMA journal_mode=WAL")
        self.db.execute("PRAGMA busy_timeout=60000")
        self.db.executescript(SCHEMA)
        if "pane_id" not in [r["name"] for r in self.db.execute("PRAGMA table_info(tasks)")]:  # a database made before the roles (addendum 2)
            self.db.execute("ALTER TABLE tasks ADD COLUMN pane_id TEXT")
        self.db.execute("INSERT OR IGNORE INTO meta VALUES ('schema', '1')")
        self.dry = False  # simulate: every change runs inside one transaction that finish_dry() rolls back, and no event is logged
        self._dry_open = False

    def close(self):
        self.db.close()

    class _Tx:
        def __init__(self, q):
            self.q = q

        def __enter__(self):
            if self.q.dry:
                if not self.q._dry_open:
                    self.q.db.execute("BEGIN IMMEDIATE")
                    self.q._dry_open = True
            else:
                self.q.db.execute("BEGIN IMMEDIATE")
            return self.q.db

        def __exit__(self, et, ev, tb):
            if not self.q.dry:
                self.q.db.execute("ROLLBACK" if et else "COMMIT")
            return False

    def tx(self):
        """Every change runs in one of these (BEGIN IMMEDIATE: the write lock is taken up front, so a check and its write are atomic)."""
        return Queue._Tx(self)

    def finish_dry(self):
        if self._dry_open:
            self.db.execute("ROLLBACK")
            self._dry_open = False

    def event(self, text):
        """One line in <team dir>/queue-events.log (the orchestrator waits on it with tools/await.sh)."""
        if self.dry:
            return
        line = f"{now_iso()} {one_line(text)}\n".encode()
        fd = os.open(team_dir(self.path) / "queue-events.log", os.O_WRONLY | os.O_APPEND | os.O_CREAT, 0o644)
        try:
            os.write(fd, line)
        finally:
            os.close(fd)

    # --- reads
    def task(self, tid, db=None):
        row = (db or self.db).execute("SELECT * FROM tasks WHERE id=?", (tid,)).fetchone()
        if row is None:
            raise Usage(f"no such task: {tid}")
        return row

    def job(self, jid, db=None):
        row = (db or self.db).execute("SELECT * FROM jobs WHERE id=?", (jid,)).fetchone()
        if row is None:
            raise Usage(f"no such job: {jid}")
        return row


def now_iso(t=None):
    return datetime.fromtimestamp(t if t is not None else time.time()).astimezone().isoformat(timespec="seconds")


def one_line(s):
    return re.sub(r"\s+", " ", str(s)).strip()


def is_worker():
    """A worker pane: MML_ROLE set at all, even empty (the rule of tools/team.sh and session_cycle.py; team.sh sets it for every coder and reviewer)."""
    return "MML_ROLE" in os.environ


def need_orchestrator_role(what):
    """The verbs that create or change tasks are the orchestrator's: a worker pane is refused (user 2026-10-23)."""
    if is_worker():
        raise Refused(f"{what} is the orchestrator's: workers never create or change tasks (MML_ROLE={os.environ['MML_ROLE']!r} says this is a worker pane). "
                      "A worker records its own jobs, parks its own task on them and closes it with `done`/`fail`")


def need_own_task(t, what):
    """A worker acts only on its own running task: the one the dispatcher started on this pane ($HERDR_PANE_ID against the pane id recorded at `start`;
    lightly enforced: with either unknown the verb is allowed). The orchestrator may act on any task."""
    if not is_worker():
        return
    mine = os.environ.get("HERDR_PANE_ID")
    if t["state"] != "running":
        raise Refused(f"{what}: {t['id']} is {t['state']}, not running (a worker acts only on its own running task)")
    if mine and t["pane_id"] and mine != t["pane_id"]:
        raise Refused(f"{what}: {t['id']} runs on pane {t['pane_id']}, not on this pane {mine} (a worker acts only on its own task)")


def jl(row, key):
    return json.loads(row[key]) if row[key] else []


# ---------------------------------------------------------------------------------------------- rules

def check_claim(c):
    if not c or re.search(r"\s", c) or c.startswith("/") or ".." in c.split("/"):
        raise Usage(f"unusable claim {c!r} (a `unit:func`, `unit:*` or a repo-relative path; a directory ends with `/`)")
    return c[2:] if c.startswith("./") else c


def claim_overlap(a, b):
    """Equal claims overlap; `unit:*` overlaps every `unit:...`; a directory (`dir/`) overlaps every path under it."""
    if a == b:
        return True
    for x, y in ((a, b), (b, a)):
        if ":" in x:
            unit, _, name = x.partition(":")
            if name == "*" and ":" in y and y.partition(":")[0] == unit:
                return True
        elif x.endswith("/") and ":" not in y and y.startswith(x):
            return True
    return False


def holders(db, exclude=None):
    """[(task id, claim)] held by running, parked and ready tasks."""
    out = []
    for r in db.execute("SELECT id, claims FROM tasks WHERE state IN ('running','parked','ready')"):
        if r["id"] != exclude:
            out += [(r["id"], c) for c in json.loads(r["claims"])]
    return out


def blockers(db, t, held=None):
    """Why task row `t` cannot start now (empty list: it can). A ready task owns its claims already."""
    why = []
    for d in jl(t, "deps"):
        row = db.execute("SELECT state FROM tasks WHERE id=?", (d,)).fetchone()
        if row is None:
            why.append(f"dependency {d} does not exist")
        elif row["state"] in ("failed", "cancelled"):
            why.append(f"dependency {d} is {row['state']}")
        elif row["state"] != "done":
            why.append(f"dependency {d} is {row['state']}")
    if t["state"] != "ready":
        held = holders(db, exclude=t["id"]) if held is None else held
        for c in jl(t, "claims"):
            for hid, hc in held:
                if hid != t["id"] and claim_overlap(c, hc):
                    why.append(f"claim {c} overlaps {hc} held by {hid}")
    return why


def pick_next(db, tier, lane):
    """The runnable task to run next for `tier` and `lane`: ready follow-ups first, then priority, then age. A task bound to a lane goes only
    to a request naming that lane; a request without a lane gets only unbound tasks."""
    held = holders(db)
    rows = db.execute("SELECT * FROM tasks WHERE tier=? AND state IN ('ready','queued') ORDER BY (state='ready') DESC, priority DESC, seq ASC",
                      (tier,)).fetchall()
    for t in rows:
        if t["lane"] is not None and t["lane"] != lane:
            continue
        if not blockers(db, t, held):
            return t
    return None


def do_start(q, db, tid, pane, lane, pane_id=None):
    t = q.task(tid, db)
    if t["state"] not in ("queued", "ready"):
        raise Refused(f"{tid} is {t['state']}, not queued or ready")
    if t["lane"] is not None and t["lane"] != lane:
        raise Refused(f"{tid} is bound to lane {t['lane']}" + (f", not {lane}" if lane else " (give --lane)"))
    why = blockers(db, t)
    if why:
        raise Refused(f"{tid} cannot start: " + "; ".join(why))
    busy = db.execute("SELECT id FROM tasks WHERE state='running' AND pane=?", (pane,)).fetchone()
    if busy:
        raise Refused(f"pane {pane} is running {busy['id']}")
    db.execute("UPDATE tasks SET state='running', pane=?, pane_id=?, run_lane=?, started=?, attempts=attempts+1, finished=NULL WHERE id=?",
               (pane, pane_id, lane, time.time(), tid))
    q.event(f"task-start id={tid} pane={pane}" + (f" lane={lane}" if lane else "") + (" resumed" if t["state"] == "ready" else ""))


def read_marker(path):
    """The report's last non-empty line if it is a STATUS/VERDICT marker, else None."""
    p = Path(path)
    try:
        lines = [x.rstrip("\r") for x in p.read_text(errors="replace").splitlines() if x.strip()]
    except OSError:
        return None
    return lines[-1] if lines and MARKER_RE.match(lines[-1]) else None


def finish_job(q, db, jid, state, result=None, result_path=None):
    """Mark a job finished and wake its parked task (all its jobs finished -> `ready`, priority raised). A finished job stays finished."""
    j = q.job(jid, db)
    if j["state"] != "open":
        raise Refused(f"job {jid} is {j['state']}")
    db.execute("UPDATE jobs SET state=?, result=?, result_path=?, finished=? WHERE id=?", (state, result, result_path, time.time(), jid))
    q.event(f"job-{state} id={jid} kind={j['kind']}" + (f" task={j['task']}" if j["task"] else "") + (f" result={result}" if result else ""))
    if j["task"]:
        wake(q, db, j["task"], jid)


def wake(q, db, tid, why_job=None):
    t = db.execute("SELECT * FROM tasks WHERE id=?", (tid,)).fetchone()
    if t is None or t["state"] != "parked":
        return
    if db.execute("SELECT 1 FROM jobs WHERE task=? AND state='open'", (tid,)).fetchone():
        return
    db.execute("UPDATE tasks SET state='ready', priority=priority+?, ready_at=? WHERE id=?", (READY_BOOST, time.time(), tid))
    q.event(f"task-ready id={tid} tier={t['tier']}" + (f" job={why_job}" if why_job else ""))


# ---------------------------------------------------------------------------------------------- templates

def render_template(name, values, seen=()):
    """tools/q_templates/NAME.md with `{{key}}` / `{{key|default}}` filled and `{{include FILE}}` expanded; a key without a value or default
    is a usage error (a brief with a hole in it is worse than none)."""
    if not re.fullmatch(r"[A-Za-z0-9_-]+", name):
        raise Usage(f"unusable template name {name!r}")
    path = TEMPLATES / f"{name}.md"
    if not path.is_file():
        have = sorted(p.stem for p in TEMPLATES.glob("*.md") if not p.stem.startswith("_")) if TEMPLATES.is_dir() else []
        raise Usage(f"no template {name!r} (have: {', '.join(have) or 'none'})")
    if name in seen:
        raise Usage(f"template {name} includes itself")
    text = path.read_text()
    text = re.sub(r"\{\{include ([A-Za-z0-9_-]+)\}\}", lambda m: render_template(m.group(1), values, seen + (name,)).rstrip("\n"), text)
    missing = []

    def sub(m):
        key, _, default = m.group(1).partition("|")
        if key in values:
            return values[key]
        if "|" in m.group(1):
            return default
        missing.append(key)
        return m.group(0)

    text = re.sub(r"\{\{([A-Za-z0-9_]+(?:\|[^{}\n]*)?)\}\}", sub, text)
    if missing:
        raise Usage(f"template {name}: no value for {', '.join(sorted(set(missing)))} (--set key=value)")
    return text


def template_keys(name):
    """Every key the template (and what it includes) names, with or without a default."""
    text = (TEMPLATES / f"{name}.md").read_text()
    keys = set(re.findall(r"\{\{([A-Za-z0-9_]+)[|}]", text))
    for inc in re.findall(r"\{\{include ([A-Za-z0-9_-]+)\}\}", text):
        keys |= set(template_keys(inc))
    return sorted(keys)


# ---------------------------------------------------------------------------------------------- verbs

def cmd_add(q, a):
    need_orchestrator_role("add")
    if not ID_RE.match(a.id):
        raise Usage(f"unusable task id {a.id!r}")
    claims = [check_claim(c) for c in a.claim]
    for d in a.after:
        q.task(d)  # must exist
    sets = {}
    for kv in a.set:
        k, sep, v = kv.partition("=")
        if not sep or not re.fullmatch(r"[A-Za-z0-9_]+", k):
            raise Usage(f"--set wants key=value: {kv!r}")
        sets[k] = v
    teamd = team_dir(q.path)
    report = a.report
    if a.template:
        if a.brief:
            raise Usage("--brief and --template are exclusive")
        sets.setdefault("id", a.id)
        sets.setdefault("tier", a.tier)
        sets.setdefault("report", report or str(teamd / (f"{a.id}-review.md" if a.template == "review" else f"{a.id}-report.md")))
        sets.setdefault("team_dir", str(teamd))
        report = sets["report"]
        brief = teamd / "briefs" / f"{a.id}.md"
        text = render_template(a.template, sets)
        brief.parent.mkdir(parents=True, exist_ok=True)
        brief.write_text(text)
    elif a.brief:
        brief = Path(a.brief).resolve()
        if not brief.is_file():
            raise Usage(f"no brief file {a.brief}")
    else:
        raise Usage("give --brief PATH or --template NAME")
    if a.tier == "codex" and not report:
        raise Usage("a codex task needs --report PATH (the review file: the reviewer's only write, and what the dispatcher reaps the task by)")
    with q.tx() as db:
        if db.execute("SELECT 1 FROM tasks WHERE id=?", (a.id,)).fetchone():
            raise Refused(f"task {a.id} exists (a new attempt gets a new id)")
        db.execute("INSERT INTO tasks (id, kind, tier, priority, brief, lane, worktree, claims, deps, prep, report, created) "
                   "VALUES (?,?,?,?,?,?,?,?,?,?,?,?)",
                   (a.id, a.kind, a.tier, a.priority, str(brief), a.lane, a.worktree, json.dumps(claims), json.dumps(a.after), a.prep, report,
                    time.time()))
        q.event(f"task-add id={a.id} tier={a.tier} kind={a.kind} priority={a.priority}")
    print(a.id)


def cmd_next(q, a):
    if a.take:
        need_orchestrator_role("next --take")
        with q.tx() as db:
            t = pick_next(db, a.tier, a.lane)
            if t is None:
                raise Refused("nothing runnable")
            do_start(q, db, t["id"], a.take, a.lane)
            t = q.task(t["id"], db)
    else:
        t = pick_next(q.db, a.tier, a.lane)
        if t is None:
            raise Refused("nothing runnable")
    print(json.dumps(task_dict(t)) if a.json else t["id"])


def cmd_start(q, a):
    need_orchestrator_role("start")
    with q.tx() as db:
        do_start(q, db, a.id, a.pane, a.lane, a.pane_id)
    print(f"{a.id}: running on {a.pane}")


def cmd_park(q, a):
    if not a.job:
        raise Usage("park needs --job J (one or more)")
    with q.tx() as db:
        t = q.task(a.id, db)
        need_own_task(t, "park")
        if t["state"] != "running":
            raise Refused(f"{a.id} is {t['state']}, not running")
        for jid in a.job:
            j = q.job(jid, db)
            if j["task"] not in (None, a.id):
                raise Refused(f"job {jid} already parks {j['task']}")
        for jid in a.job:
            db.execute("UPDATE jobs SET task=? WHERE id=?", (a.id, jid))
        lane = t["lane"] or t["run_lane"]
        db.execute("UPDATE tasks SET state='parked', pane=NULL, pane_id=NULL, lane=? WHERE id=?", (lane, a.id))
        q.event(f"task-park id={a.id} jobs={','.join(a.job)}" + (f" lane={lane}" if lane else ""))
        wake(q, db, a.id)  # every job may have finished already
        state = q.task(a.id, db)["state"]
    print(f"{a.id}: {state}")


def complete(q, db, t, report):
    """Finish running task row `t` from its finished report (the marker on its last line): STATUS: DONE and any VERDICT -> done, STATUS: BLOCKED ->
    failed. Returns (state, marker); Usage when the report is missing, empty or unmarked."""
    marker = read_marker(report)
    if marker is None:
        raise Usage(f"report {report} is missing, empty or does not end with a STATUS:/VERDICT: line (write it last, with every check's result)")
    state = "failed" if marker == "STATUS: BLOCKED" else "done"
    db.execute("UPDATE tasks SET state=?, pane=NULL, pane_id=NULL, finished=?, report=?, note=? WHERE id=?",
               (state, time.time(), str(Path(report).resolve()), marker, t["id"]))
    q.event(f"task-{state} id={t['id']} marker={marker} report={Path(report).resolve()}")
    return state, marker


def cmd_done(q, a):
    with q.tx() as db:
        t = q.task(a.id, db)
        need_own_task(t, "done")
        if t["state"] != "running":
            raise Refused(f"{a.id} is {t['state']}, not running")
        report = a.report or t["report"]
        if not report:
            raise Usage("done needs --report PATH (this task names none)")
        state, marker = complete(q, db, t, report)
    print(f"{a.id}: {state} ({marker})")


def cmd_fail(q, a):
    with q.tx() as db:
        t = q.task(a.id, db)
        if is_worker():
            need_own_task(t, "fail")
        if t["state"] in ("done", "failed", "cancelled"):
            raise Refused(f"{a.id} is already {t['state']}")
        db.execute("UPDATE tasks SET state='failed', pane=NULL, pane_id=NULL, finished=?, note=? WHERE id=?", (time.time(), a.reason, a.id))
        q.event(f"task-failed id={a.id}" + (f" reason={a.reason}" if a.reason else ""))
    print(f"{a.id}: failed")


def cmd_cancel(q, a):
    need_orchestrator_role("cancel")
    with q.tx() as db:
        t = q.task(a.id, db)
        if t["state"] in ("done", "failed", "cancelled"):
            raise Refused(f"{a.id} is already {t['state']}")
        db.execute("UPDATE tasks SET state='cancelled', pane=NULL, pane_id=NULL, finished=? WHERE id=?", (time.time(), a.id))
        # its open jobs are dropped from the books only: nothing on the farm or the runner is cancelled
        db.execute("UPDATE jobs SET state='cancelled', finished=? WHERE task=? AND state='open'", (time.time(), a.id))
        q.event(f"task-cancelled id={a.id}")
    print(f"{a.id}: cancelled")


def cmd_priority(q, a):
    need_orchestrator_role("priority")
    with q.tx() as db:
        t = q.task(a.id, db)
        if t["state"] in ("done", "failed", "cancelled"):
            raise Refused(f"{a.id} is already {t['state']}")
        db.execute("UPDATE tasks SET priority=? WHERE id=?", (a.priority, a.id))
        q.event(f"task-priority id={a.id} priority={a.priority}")
    print(f"{a.id}: priority {a.priority}")


def need_orchestrator(a):
    need_orchestrator_role("release/retry")
    if not a.orchestrator:
        raise Refused("only the orchestrator may do this (pass --orchestrator): the holder may still be working")


def cmd_release(q, a):
    need_orchestrator(a)
    with q.tx() as db:
        t = q.task(a.id, db)
        if t["state"] != "running":
            raise Refused(f"{a.id} is {t['state']}, not running")
        db.execute("UPDATE tasks SET state='queued', pane=NULL, pane_id=NULL, note=? WHERE id=?", (f"released from {t['pane']}", a.id))
        q.event(f"task-released id={a.id} pane={t['pane']}")
    print(f"{a.id}: queued")


def cmd_retry(q, a):
    need_orchestrator(a)
    with q.tx() as db:
        t = q.task(a.id, db)
        if t["state"] not in ("failed", "cancelled"):
            raise Refused(f"{a.id} is {t['state']}, not failed or cancelled")
        db.execute("UPDATE tasks SET state='queued', pane=NULL, pane_id=NULL, finished=NULL, note=NULL WHERE id=?", (a.id,))
        q.event(f"task-retry id={a.id}")
    print(f"{a.id}: queued")


def task_dict(t):
    d = dict(t)
    d["claims"] = json.loads(d["claims"])
    d["deps"] = json.loads(d["deps"])
    return d


def job_dict(j):
    d = dict(j)
    d["handle"] = json.loads(d["handle"])
    return d


def fmt_time(t):
    return datetime.fromtimestamp(t).astimezone().strftime("%m-%d %H:%M") if t else "-"


def cmd_ls(q, a):
    where, args = [], []
    if a.state:
        where.append("state IN (%s)" % ",".join("?" * len(a.state)))
        args += a.state
    elif not a.all:
        where.append("state NOT IN ('done','cancelled')")
    if a.tier:
        where.append("tier=?")
        args.append(a.tier)
    rows = q.db.execute("SELECT * FROM tasks" + (" WHERE " + " AND ".join(where) if where else "") +
                        " ORDER BY (state='ready') DESC, priority DESC, seq ASC", args).fetchall()
    if a.json:
        print(json.dumps([task_dict(r) for r in rows]))
        return
    print(f"{'id':<34} {'state':<9} {'tier':<6} {'pri':>5} {'lane':<8} {'pane':<14} {'created':<11} kind")
    for r in rows:
        print(f"{r['id']:<34} {r['state']:<9} {r['tier']:<6} {r['priority']:>5} {r['lane'] or '-':<8} {r['pane'] or '-':<14} "
              f"{fmt_time(r['created']):<11} {r['kind']}")


def cmd_show(q, a):
    t = q.task(a.id)
    jobs = q.db.execute("SELECT * FROM jobs WHERE task=? ORDER BY created", (a.id,)).fetchall()
    why = blockers(q.db, t) if t["state"] in ("queued", "ready") else []
    if a.json:
        print(json.dumps({"task": task_dict(t), "jobs": [job_dict(j) for j in jobs], "blockers": why}))
        return
    d = task_dict(t)
    for k in ("id", "kind", "tier", "priority", "state", "brief", "lane", "worktree", "claims", "deps", "prep", "pane", "run_lane", "report",
              "note", "attempts"):
        print(f"{k:<9} {d[k] if d[k] not in (None, [], '') else '-'}")
    for k in ("created", "started", "finished", "ready_at"):
        print(f"{k:<9} {now_iso(d[k]) if d[k] else '-'}")
    for j in jobs:
        print(f"job       {j['id']} {j['kind']} {j['state']}" + (f" result={j['result']}" if j["result"] else ""))
    for w in why:
        print(f"blocked   {w}")


def cmd_claims(q, a):
    held = holders(q.db)
    if a.check:
        bad = [(c, hid, hc) for c in map(check_claim, a.check) for hid, hc in held if claim_overlap(c, hc)]
        for c, hid, hc in bad:
            print(f"{c} overlaps {hc} held by {hid}")
        if bad:
            raise Refused("overlap")
        return
    for hid, hc in sorted(held, key=lambda x: (x[1], x[0])):
        print(f"{hc}\t{hid}")


# --- jobs

def proc_start(pid):
    """Field 22 of /proc/PID/stat (the start time in ticks): with the pid it identifies one process, so a reused pid is not mistaken for it."""
    try:
        s = Path(f"/proc/{pid}/stat").read_text()
        return int(s[s.rindex(")") + 2:].split()[19])
    except (OSError, ValueError, IndexError):
        return None


def new_job_id(db):
    n = 1
    for r in db.execute("SELECT id FROM jobs WHERE id GLOB 'j[0-9]*'"):
        m = re.fullmatch(r"j(\d+)", r["id"])
        if m:
            n = max(n, int(m.group(1)) + 1)
    return f"j{n}"


def add_job(q, kind, handle, task=None, jid=None):
    with q.tx() as db:
        if task:
            t = q.task(task, db)
            if t["state"] not in ("running", "parked"):
                raise Refused(f"{task} is {t['state']}: a job parks a running task")
        jid = jid or new_job_id(db)
        if not ID_RE.match(jid):
            raise Usage(f"unusable job id {jid!r}")
        if db.execute("SELECT 1 FROM jobs WHERE id=?", (jid,)).fetchone():
            raise Refused(f"job {jid} exists")
        db.execute("INSERT INTO jobs (id, kind, handle, task, created) VALUES (?,?,?,?,?)", (jid, kind, json.dumps(handle), task, time.time()))
        q.event(f"job-add id={jid} kind={kind}" + (f" task={task}" if task else ""))
    return jid


def need_dir(p, what):
    p = Path(p).resolve()
    if not p.is_dir():
        raise Usage(f"{what}: no directory {p}")
    return str(p)


def worker_job_check(q, a, what):
    """A worker's job belongs to its own running task (named with --task)."""
    if is_worker():
        if not a.task:
            raise Refused(f"{what}: a worker records a job only for its own task (--task ID)")
        need_own_task(q.task(a.task), what)


def cmd_job_add(q, a):
    worker_job_check(q, a, "job add")
    if a.kind == "farm":
        if not a.farm_id and not a.group:
            raise Usage("a farm job needs --farm-id JOB (repeatable) or --group G")
        for x in a.farm_id + ([a.group] if a.group else []):
            if not re.fullmatch(r"[A-Za-z0-9_.-]+", x):
                raise Usage(f"unusable farm id {x!r}")
        handle = {"host": a.host or "chris@chris", "cwd": a.cwd, "ids": a.farm_id, "group": a.group}
    elif a.kind == "runner":
        if not a.rev or not a.exit_file:
            raise Usage("a runner job needs --rev SHA and --exit-file F (use `job launch` to start the run and record both)")
        handle = {"rev": a.rev, "steps": a.steps, "host": a.host, "pid": a.pid, "pid_start": proc_start(a.pid) if a.pid else None,
                  "exit_file": str(Path(a.exit_file).resolve()), "out_file": a.out_file and str(Path(a.out_file).resolve())}
    else:
        if not a.exit_file:
            raise Usage("a local job needs --exit-file F (and --pid N while it runs)")
        handle = {"pid": a.pid, "pid_start": proc_start(a.pid) if a.pid else None, "exit_file": str(Path(a.exit_file).resolve()),
                  "out_file": a.out_file and str(Path(a.out_file).resolve())}
    print(add_job(q, a.kind, handle, a.task, a.id))


def cmd_job_launch(q, a):
    """Starts the command detached in a wrapper that writes <team dir>/jobs/<id>/exit (atomically) when it ends, and records the job."""
    worker_job_check(q, a, "job launch")
    if a.kind == "runner":
        if not a.rev:
            raise Usage("job launch --kind runner needs --rev SHA")
        if a.cmd:
            raise Usage("a runner job runs tools/ci_remote.sh; give --rev/--steps/--wait, not a command")
        cmd = [str(REPO / "tools/ci_remote.sh"), "--rev", a.rev, "--steps", a.steps, "--wait", str(a.wait)] + (["--host", a.host] if a.host else [])
    else:
        cmd = list(a.cmd)
        if cmd[:1] == ["--"]:
            cmd = cmd[1:]
        if not cmd:
            raise Usage("job launch --kind local needs a command after --")
    with q.tx() as db:
        jid = a.id or new_job_id(db)
        if not ID_RE.match(jid):
            raise Usage(f"unusable job id {jid!r}")
        if db.execute("SELECT 1 FROM jobs WHERE id=?", (jid,)).fetchone():
            raise Refused(f"job {jid} exists")
        if a.task and q.task(a.task, db)["state"] not in ("running", "parked"):
            raise Refused(f"{a.task} is not running: a job parks a running task")
        jdir = team_dir(q.path) / "jobs" / jid
        jdir.mkdir(parents=True, exist_ok=True)
        exit_file, out_file = jdir / "exit", jdir / "out.log"
        exit_file.unlink(missing_ok=True)
        script = 'cd "$1" && shift; "$@" >"$OUT" 2>&1 </dev/null; rc=$?; echo "$rc" >"$EXIT.tmp" && mv -f "$EXIT.tmp" "$EXIT"; exit "$rc"'
        env = dict(os.environ, OUT=str(out_file), EXIT=str(exit_file))
        p = subprocess.Popen(["bash", "-c", script, "q-job", str(a.cwd and Path(a.cwd).resolve() or Path.cwd())] + cmd, env=env,
                             start_new_session=True, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        handle = {"pid": p.pid, "pid_start": proc_start(p.pid), "exit_file": str(exit_file), "out_file": str(out_file), "cmd": cmd[:1] + ["..."]
                  if len(cmd) > 1 else cmd}
        if a.kind == "runner":
            handle.update(rev=a.rev, steps=a.steps, host=a.host, logs=str(REPO / "build/ci_remote" / subprocess.run(
                ["git", "-C", str(REPO), "rev-parse", "--short=8", a.rev], capture_output=True, text=True).stdout.strip()))
        db.execute("INSERT INTO jobs (id, kind, handle, task, created) VALUES (?,?,?,?,?)", (jid, a.kind, json.dumps(handle), a.task, time.time()))
        q.event(f"job-add id={jid} kind={a.kind} pid={p.pid}" + (f" task={a.task}" if a.task else ""))
    print(jid)


def cmd_job_finish(q, a):
    need_orchestrator_role(f"job {a.verb}")
    with q.tx() as db:
        finish_job(q, db, a.id, "done" if a.verb == "done" else "failed", a.result, a.path)
    print(f"job {a.id}: {'done' if a.verb == 'done' else 'failed'}")


def cmd_job_cancel(q, a):
    need_orchestrator_role("job cancel")
    with q.tx() as db:
        j = q.job(a.id, db)
        if j["state"] != "open":
            raise Refused(f"job {a.id} is {j['state']}")
        db.execute("UPDATE jobs SET state='cancelled', finished=? WHERE id=?", (time.time(), a.id))
        q.event(f"job-cancelled id={a.id}")
        if j["task"]:
            wake(q, db, j["task"], a.id)
    print(f"job {a.id}: cancelled (nothing on the farm or the runner is stopped)")


def cmd_job_ls(q, a):
    rows = q.db.execute("SELECT * FROM jobs" + ("" if a.all else " WHERE state='open'") + " ORDER BY created").fetchall()
    if a.json:
        print(json.dumps([job_dict(r) for r in rows]))
        return
    print(f"{'id':<8} {'kind':<7} {'state':<9} {'task':<34} created")
    for r in rows:
        print(f"{r['id']:<8} {r['kind']:<7} {r['state']:<9} {r['task'] or '-':<34} {fmt_time(r['created'])}")


def cmd_job_show(q, a):
    d = job_dict(q.job(a.id))
    print(json.dumps(d, indent=2) if a.json else "\n".join(f"{k:<9} {v}" for k, v in d.items()))


# ---------------------------------------------------------------------------------------------- CLI

def build_parser():
    p = argparse.ArgumentParser(prog="q.py", description="The work queue of the agent team.")
    p.add_argument("--db", help="queue database (default: $MML_QUEUE_DB, else .team/queue.db of the main checkout)")
    sub = p.add_subparsers(dest="verb", required=True)

    s = sub.add_parser("add", help="add a task")
    s.add_argument("id")
    s.add_argument("--tier", required=True, choices=TIERS)
    s.add_argument("--brief")
    s.add_argument("--template")
    s.add_argument("--set", action="append", default=[], metavar="K=V")
    s.add_argument("--kind", default="task")
    s.add_argument("--priority", type=int, default=0)
    s.add_argument("--lane")
    s.add_argument("--worktree")
    s.add_argument("--claim", action="append", default=[])
    s.add_argument("--after", action="append", default=[], metavar="TASK")
    s.add_argument("--prep")
    s.add_argument("--report")
    s.set_defaults(fn=cmd_add)

    s = sub.add_parser("next", help="the task to run next for a tier")
    s.add_argument("--tier", required=True, choices=TIERS)
    s.add_argument("--lane")
    s.add_argument("--take", metavar="PANE", help="reserve the task for PANE in the same transaction (running)")
    s.add_argument("--json", action="store_true")
    s.set_defaults(fn=cmd_next)

    s = sub.add_parser("start", help="mark a queued or ready task running on a pane")
    s.add_argument("id")
    s.add_argument("--pane", required=True)
    s.add_argument("--lane")
    s.add_argument("--pane-id", help="the pane's herdr id (a worker's own-task check compares it with $HERDR_PANE_ID)")
    s.set_defaults(fn=cmd_start)

    s = sub.add_parser("park", help="a running task waits for jobs")
    s.add_argument("id")
    s.add_argument("--job", action="append", default=[])
    s.set_defaults(fn=cmd_park)

    s = sub.add_parser("done", help="a running task is finished; its report must end with STATUS:/VERDICT:")
    s.add_argument("id")
    s.add_argument("--report")
    s.set_defaults(fn=cmd_done)

    s = sub.add_parser("fail", help="mark a task failed")
    s.add_argument("id")
    s.add_argument("--reason", default="")
    s.set_defaults(fn=cmd_fail)

    s = sub.add_parser("cancel", help="cancel a task (its jobs are dropped from the books, never stopped)")
    s.add_argument("id")
    s.set_defaults(fn=cmd_cancel)

    s = sub.add_parser("priority", help="set a task's priority (orchestrator only)")
    s.add_argument("id")
    s.add_argument("priority", type=int)
    s.set_defaults(fn=cmd_priority)

    for name, fn, h in (("release", cmd_release, "a running task whose pane is gone goes back to queued"),
                        ("retry", cmd_retry, "a failed or cancelled task goes back to queued")):
        s = sub.add_parser(name, help=h + " (orchestrator only)")
        s.add_argument("id")
        s.add_argument("--orchestrator", action="store_true")
        s.set_defaults(fn=fn)

    s = sub.add_parser("ls", help="list tasks")
    s.add_argument("--state", action="append", choices=TASK_STATES)
    s.add_argument("--tier", choices=TIERS)
    s.add_argument("--all", action="store_true", help="include done and cancelled")
    s.add_argument("--json", action="store_true")
    s.set_defaults(fn=cmd_ls)

    s = sub.add_parser("show", help="one task, its jobs and why it cannot start")
    s.add_argument("id")
    s.add_argument("--json", action="store_true")
    s.set_defaults(fn=cmd_show)

    s = sub.add_parser("claims", help="the claims held by running, parked and ready tasks")
    s.add_argument("--check", nargs="+", metavar="CLAIM", help="exit 1 if any of these overlaps a held claim")
    s.set_defaults(fn=cmd_claims)

    j = sub.add_parser("job", help="farm / runner / local jobs").add_subparsers(dest="jverb", required=True)
    s = j.add_parser("add", help="record a job that was started elsewhere")
    s.add_argument("--kind", required=True, choices=JOB_KINDS)
    s.add_argument("--id")
    s.add_argument("--task", help="the running task it parks (or park it later with `park --job`)")
    s.add_argument("--farm-id", action="append", default=[])
    s.add_argument("--group")
    s.add_argument("--host")
    s.add_argument("--cwd")
    s.add_argument("--rev")
    s.add_argument("--steps", default="base")
    s.add_argument("--pid", type=int)
    s.add_argument("--exit-file")
    s.add_argument("--out-file")
    s.set_defaults(fn=cmd_job_add)
    s = j.add_parser("launch", help="start a runner check or a local command detached, and record it")
    s.add_argument("--kind", required=True, choices=("runner", "local"))
    s.add_argument("--id")
    s.add_argument("--task")
    s.add_argument("--rev")
    s.add_argument("--steps", default="base")
    s.add_argument("--host")
    s.add_argument("--wait", type=int, default=3600, help="runner: queue behind another run for up to this many seconds")
    s.add_argument("--cwd")
    s.add_argument("cmd", nargs="*", help="local: the command, after --")
    s.set_defaults(fn=cmd_job_launch)
    for verb in ("done", "fail"):
        s = j.add_parser(verb, help=f"mark a job {verb}")
        s.add_argument("id")
        s.add_argument("--result")
        s.add_argument("--path", help="where its result is")
        s.set_defaults(fn=cmd_job_finish, verb=verb)
    s = j.add_parser("cancel", help="drop a job from the books")
    s.add_argument("id")
    s.set_defaults(fn=cmd_job_cancel)
    s = j.add_parser("ls", help="list jobs (open ones unless --all)")
    s.add_argument("--all", action="store_true")
    s.add_argument("--json", action="store_true")
    s.set_defaults(fn=cmd_job_ls)
    s = j.add_parser("show", help="one job")
    s.add_argument("id")
    s.add_argument("--json", action="store_true")
    s.set_defaults(fn=cmd_job_show)
    return p


def main(argv=None):
    a = build_parser().parse_args(argv)
    q = None
    try:
        q = Queue(a.db or default_db())
        a.fn(q, a)
        return 0
    except Refused as e:
        print(f"q: {e}", file=sys.stderr)
        return 1
    except Usage as e:
        print(f"q: {e}", file=sys.stderr)
        return 2
    except sqlite3.Error as e:
        print(f"q: database error: {e}", file=sys.stderr)
        return 2
    finally:
        if q:
            q.close()


if __name__ == "__main__":
    sys.exit(main())
