#!/usr/bin/env python3
"""The orchestrator's zero-token wait: exits (which wakes the orchestrator) only when there is something for it to decide.

  .venv/bin/python tools/orch_wake.py [--queue mml] [--max S] [--poll S] [--once] [--dry-run]

Start it with `run_in_background` at the end of a turn, as `.team/orch/scratch-1110/wake2.sh` was (it replaces that script: 2026-11-15
usage review, where 86% of the orchestrator's tokens went to wake turns and about half of those turns did only what is listed under
"Handled here"). It polls Servbot and Herdr every --poll seconds (60) and spends no model tokens while it waits.

Wakes (exit 0, the event on stdout, the same first words as wake2.sh):
  MERGE OPEN     `.git/MERGE_HEAD` exists and no mergetip.sh runs (an automerge conflict left on master)
  AUTOMERGE      an automerge log newer than the last poll says AUTOMERGE (merged, merge FAILED, tip test FAILED)
  GATE           a gate ended (m7-gatelock1, 2026-11-17): `.team/orch/gate.lock` is free and a `gateN.log` not yet reported
                 ends in its verdict: `GATE N GREEN <sha>` or `GATE N FAILED` (with the log's last lines), or `GATE N ENDED without
                 its last line` (the gate died); no separate gate watcher is needed. Gate completions are tracked per gate log in
                 the state (`gates_reported`, from the cursor `gates_since`; m7-gatelock1fix), never by the last poll: every wake, for
                 whatever event, carries every gate completion not yet reported, so none is lost to another event or a restart, and
                 each is said once
  FINISHED       a task left the queue's live set (done, failed, cancelled). A coder task comes with the head of its report and its
                 `Tested:`/`STATUS:` lines; a review comes with its verdict, its findings' titles and why it was not handled here.
  JOB FINISHED   a taskless job (a lane-tip farm test) ended and did not PASS, or passed for a tip no list knows
  STALLED        a running task's pane sat idle/done/blocked for 15 polls (not counting a pane waiting on its own background shell)
  TIMEOUT        --max seconds (default $MAX, else 10800) passed since this run started: time for the stuck-worker check

Handled here, with no wake (each one a line in `.team/orch/wake-events.log`, printed at the next wake under "Handled without waking"):
  * a lane-tip farm test that PASSED: its `held-tips.txt` line gets `jN PASS` (`jN pending` or `+ jN` before); a job that
    `pending-merges.txt` lists is left to automerge.sh, whose own AUTOMERGE event wakes the orchestrator.
  * a review with VERDICT: CHANGES REQUESTED whose findings are all P2/P3, when exactly one live coder task on the same lane depends on
    that review and its brief sends the coder to the review (it names the review file, or has a line `0. Review findings`): the
    findings' titles are folded into that brief as line `0b.`, and the lane's `held-tips.txt` line changes from
    `HELD: waiting for X review + jN` to `HELD: X review CHANGES REQUESTED (...) fix in Y; jN pending|PASS`.
  * with lane tips in Servbot (`servbot tip add`, 2026-11-15; `held-tips.txt` and `pending-merges.txt` are then not needed): a passed
    test and an APPROVE of a task that an open tip names change nothing here, because the tip's status is read off the queue; a tip
    that becomes `ready` is merged by tools/orch_automerge.py, whose AUTOMERGE event wakes the orchestrator. A requested-changes
    review needs no held line then: the tip is `held` by itself.
  Anything else about a review wakes the orchestrator: APPROVE of a task no tip names (a merge decision), a P0/P1 finding, no parsed
  finding, no follow-up task, neither a tip nor a held line, a failed lane-tip test.
  TIP READY      a tip has been `ready` for 5 polls and no automerge runs to take it

State: `.team/orch/wake-state.json` keeps the live task and open job sets between runs, so an event that happens while the
orchestrator is busy with another one is still reported by the next run (wake2.sh kept the tasks only; its `wake2.state` is read
once when the new file does not exist yet). One instance at a time (`.team/orch/wake.lock`): a second one exits 4 at once.
--once polls a single time (exit 3 when there is nothing); --dry-run changes no file. Tests: tests/test_orch_wake.py.
"""
import argparse
import fcntl
import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from orch_gatelock import gate_running

ROOT = Path(__file__).resolve().parents[1]
STALL_POLLS = 15
READY_POLLS = 5       # a ready tip nobody merges for this many polls wakes the orchestrator
FINDING_RE = re.compile(r"^\s*(?:\d+\.|[-*])\s*(?:\*\*)?\s*[\[(]?(P[0-3])\b[\]),:]?\s*(?:[—–:-]\s*)?(.*)$")
REF_RE = re.compile(r"`([\w./-]+:\d+(?:-\d+)?)`")
GATE_LOG_RE = re.compile(r"gate(\d+)\.log")
GATE_END_RE = re.compile(r"GATE\d*\s+(?:(GREEN)\s+(\S+)|(FAILED))\s*$")
VERDICT_RE = re.compile(r"^VERDICT:\s*(APPROVE|CHANGES REQUESTED)\s*$")
WAITING_RE = re.compile(r"still running|shell.*monitor|monitor.*running")


def short_name(task_id):
    """mml-m7-pcplay61-r1-review -> pcplay61 (the name the orchestrator's notes and briefs use)."""
    m = re.match(r"(?:mml-)?(?:m\d+-)?(.+?)-r\d+(?:-review\d*)?$", task_id)
    return m.group(1) if m else task_id


def parse_review(text):
    """-> (verdict or None, done, [(priority, title, first file:line or '')]). The verdict is the last VERDICT line."""
    verdict, done, findings = None, False, []
    for line in text.splitlines():
        v = VERDICT_RE.match(line.strip())
        if v:
            verdict, done = v.group(1), False
        elif line.strip() == "REVIEW: DONE":
            done = True
        m = FINDING_RE.match(line)
        if m:
            rest = m.group(2).strip()
            bold = "**" in line[:m.start(2)]
            title = (rest.split("**")[0] if bold else rest).strip().rstrip(":").strip() or rest[:120]
            ref = REF_RE.search(line)
            findings.append((m.group(1), title[:200], ref.group(1) if ref else ""))
    return verdict, done, findings


def mark_job_pass(text, job):
    """held-tips.txt with `job` marked PASS on the line whose third word is `job` -> (text, True when such a line exists)."""
    out, hit = [], False
    for line in text.splitlines():
        f = line.split()
        if len(f) > 2 and f[2] == job:
            hit = True
            if re.search(rf"\b{job} PASS\b", line):
                pass
            elif re.search(rf"\b{job} pending\b", line):
                line = re.sub(rf"\b{job} pending\b", f"{job} PASS", line)
            elif f" + {job}" in line:
                line = line.replace(f" + {job}", f"; {job} PASS", 1)
            else:
                line += f"; {job} PASS"
        out.append(line)
    return "\n".join(out) + ("\n" if out else ""), hit


def hold_review(text, lane, short, findings, successor, job_status):
    """The lane's `HELD: waiting for SHORT review ...` line rewritten for a CHANGES REQUESTED review -> (text, True when a line matched).

    job_status(job) says 'PASS', 'pending' or 'FAIL' for the lane-tip test the line names (asked only when the line does not say)."""
    pat = re.compile(rf"HELD: waiting for {re.escape(short)} review(?: \+ (j\d+)|; (j\d+) PASS)?")
    digest = "; ".join(f"{p} {t[:70].rstrip('.')}" for p, t, _ in findings)
    out, hit = [], False
    for line in text.splitlines():
        m = pat.search(line) if line.startswith(lane + " ") else None
        if m and not hit:
            hit = True
            job = m.group(1) or m.group(2)
            state = "PASS" if m.group(2) else (job_status(job) if job else "")
            tail = f"; {job} {state}" if job else ""
            line = line[:m.start()] + f"HELD: {short} review CHANGES REQUESTED ({digest}) fix in {successor}{tail}" + line[m.end():]
        out.append(line)
    return "\n".join(out) + ("\n" if out else ""), hit


def fold_brief(text, short, review_path, findings):
    """A follow-up brief with the review's findings folded in as line `0b.` -> (text, 'folded' | 'already' | 'named' | None).

    'named': the brief has no `0. Review findings` line but names the review file, so the coder reads it anyway. None: neither."""
    tag = f"**{short} review (CHANGES REQUESTED)"
    if tag in text:
        return text, "already"
    lines = text.split("\n")
    for i, line in enumerate(lines):
        if re.match(r"0\. Review findings", line):
            items = " ".join(f"{p}: {t if t.endswith('.') else t + '.'}" + (f" (`{ref}`)" if ref and ref not in t else "") for p, t, ref in findings)
            lines.insert(i + 1, f"0b. {tag}, titles folded in by tools/orch_wake.py:** {items} The full findings: `{review_path}`. Own commits.")
            return "\n".join(lines), "folded"
    return text, ("named" if Path(review_path).name in text else None)


def report_head(path, lines=14, width=450):
    """What the orchestrator used to fetch with its first call after a task: the report's head, its Tested/STATUS lines, its last line."""
    try:
        rows = Path(path).read_text(errors="replace").splitlines()
    except OSError as e:
        return [f"  report {path}: {e.strerror}"]
    head = [r[:width] for r in rows[:lines] if r.strip()]
    marks = [r[:width] for r in rows[lines:] if re.match(r"(Tested|STATUS)\b", r)]
    last = [rows[-1][:width]] if rows and rows[-1].strip() and rows[-1][:width] not in head + marks else []
    return [f"  report {path}"] + ["  | " + r for r in head + marks + last]


class Shell:
    """The outside world (Servbot, Herdr, pgrep). The tests pass a fake with the same four methods."""

    def servbot_json(self, *args):
        try:
            r = subprocess.run(["servbot", *args, "--json"], capture_output=True, text=True, timeout=60)
            return json.loads(r.stdout) if r.returncode == 0 else None
        except (OSError, subprocess.SubprocessError, ValueError):
            return None

    def _herdr(self, *args):
        try:
            return subprocess.run(["herdr", *args], capture_output=True, text=True, timeout=30).stdout
        except (OSError, subprocess.SubprocessError):
            return ""

    def agent_status(self, pane):
        m = re.search(r'"agent_status":"([a-z]*)"', self._herdr("agent", "get", pane))
        return m.group(1) if m else None

    def agent_visible(self, pane):
        return self._herdr("agent", "read", pane, "--source", "visible")

    def _pgrep(self, pattern):
        try:
            return subprocess.run(["pgrep", "-f", pattern], capture_output=True, timeout=10).returncode == 0
        except (OSError, subprocess.SubprocessError):
            return False

    def merge_running(self):
        return self._pgrep("[m]ergetip.sh")

    def automerge_running(self):
        return self._pgrep("[o]rch_automerge.py|[a]utomerge.sh")


def write_atomic(path, text):
    fd, tmp = tempfile.mkstemp(dir=str(Path(path).parent), prefix=Path(path).name + ".")
    with os.fdopen(fd, "w") as f:
        f.write(text)
    os.replace(tmp, path)


class Watcher:
    def __init__(self, sh, root=ROOT, queue="mml", max_s=10800, dry_run=False, now=time.time, am_glob=None):
        self.sh, self.root, self.queue, self.max_s, self.dry, self.now = sh, Path(root), queue, max_s, dry_run, now
        self.orch = self.root / ".team/orch"
        self.held, self.pending = self.orch / "held-tips.txt", self.orch / "pending-merges.txt"
        self.state_path, self.events_path = self.orch / "wake-state.json", self.orch / "wake-events.log"
        self.am_globs = [am_glob] if am_glob else [str(self.orch / "am-*.log"), str(self.orch / "scratch-1110/am-*.log")]
        self.idle, self.ready_polls = {}, {}
        self.start = self.now()
        st = self._load_state()
        self.tasks, self.jobs = set(st.get("tasks", [])), set(st.get("jobs", []))
        self.am_since = st.get("last_poll", self.start)
        # gate completions: durable per gate log (name -> the mtime reported), from a cursor that only moves past reported logs
        self.gates_since = st.get("gates_since", self.am_since)
        self.gates_reported = dict(st.get("gates_reported", {}))
        self.events_seen = st.get("events_seen", self._event_count())
        # A set saved by the last run still holds what finished since; what is live now joins it, and the first poll reports the rest
        for cur, mine in ((self._live_tasks(), self.tasks), (self._open_jobs(), self.jobs)):
            if cur is not None:
                mine |= set(cur)

    # ---- state and logs
    def _load_state(self):
        try:
            return json.loads(self.state_path.read_text())
        except (OSError, ValueError):
            old = self.orch / "scratch-1110/wake2.state"       # wake2.sh's live task set, read once at the switch-over
            try:
                return {"tasks": old.read_text().split()}
            except OSError:
                return {}

    def _save_state(self):
        if not self.dry:
            write_atomic(self.state_path, json.dumps({"tasks": sorted(self.tasks), "jobs": sorted(self.jobs), "last_poll": self.now(),
                                                      "events_seen": self.events_seen, "gates_since": self.gates_since,
                                                      "gates_reported": self.gates_reported}))

    def _event_count(self):
        try:
            return len(self.events_path.read_text().splitlines())
        except OSError:
            return 0

    def _log(self, text):
        line = f"{time.strftime('%m-%d %H:%M', time.localtime(self.now()))} {text}"
        if self.dry:
            print("dry-run, would log: " + line)
            return
        with open(self.events_path, "a") as f:
            f.write(line + "\n")

    def _unreported(self):
        try:
            rows = self.events_path.read_text().splitlines()
        except OSError:
            rows = []
        new, self.events_seen = rows[self.events_seen:], len(rows)
        return ["Handled without waking since the last wake:"] + ["  " + r for r in new] if new else []

    def _read(self, path):
        try:
            return Path(path).read_text(errors="replace")
        except OSError:
            return ""

    # ---- servbot views
    def _live_tasks(self):
        rows = self.sh.servbot_json("ls", "--queue", self.queue)
        return None if rows is None else {r["id"]: r for r in rows if r.get("state") != "failed"}

    def _open_jobs(self):
        rows = self.sh.servbot_json("job", "ls", "--queue", self.queue)
        return None if rows is None else {r["id"]: r for r in rows if not r.get("task")}

    def _task(self, task_id):
        d = self.sh.servbot_json("show", task_id) or {}
        return d.get("task", d)

    def _job_status(self, job):
        j = self.sh.servbot_json("job", "show", job) or {}
        if j.get("state") in (None, "open"):
            return "pending"
        return "PASS" if j["state"] == "done" and ": PASS" in (j.get("result") or "") else "FAIL"

    def _tips(self):
        """The open lane tips with their status, [] when there are none or this Servbot has no tips."""
        return self.sh.servbot_json("tip", "ls", "--queue", self.queue) or []

    def _am_logs(self):
        return sorted((f for g in self.am_globs for f in glob.glob(g)), key=os.path.getmtime)

    # ---- the two mechanical events
    def job_finished(self, job):
        """-> the lines to wake with, or [] when the job was handled here."""
        j = self.sh.servbot_json("job", "show", job) or {"id": job}
        result = j.get("result") or ""
        rev = ((j.get("handle") or {}).get("args") or {}).get("rev", "")
        tip = next((t for t in self._tips() if t.get("job") == job), None)
        if tip and tip.get("test") == "passed":
            self._log(f"{job} PASS ({rev[:9]}): tip {tip['id']} of {tip['lane']} is {tip['status']}" + (f" ({tip['why']})" if tip.get("why") else ""))
            return []
        if j.get("state") == "done" and ": PASS" in result:
            text, hit = mark_job_pass(self._read(self.held), job)
            if hit:
                if not self.dry:
                    write_atomic(self.held, text)
                self._log(f"{job} PASS ({rev[:9]}): marked on its held-tips.txt line")
                return []
            if any(len(f) > 2 and f[2] == job for f in (r.split() for r in self._read(self.pending).splitlines())):
                self._log(f"{job} PASS ({rev[:9]}): in pending-merges.txt, automerge.sh takes it")
                return []
            why = "PASS, but neither held-tips.txt nor pending-merges.txt names it"
        else:
            why = "did not PASS" + (f" (tip {tip['id']} of {tip['lane']})" if tip else "")
        return [f"{job}: {why}", f"  state {j.get('state')} rev {rev}", f"  result {result[:300]}"]

    def review_finished(self, t, live):
        """-> the lines to wake with, or [] when the review was folded into its follow-up here."""
        rid, of, path = t["id"], t.get("of") or "", t.get("report") or ""
        short = short_name(rid)
        verdict, done, findings = parse_review(self._read(path))
        head = [f"{rid} ({t.get('state')}): VERDICT {verdict or 'missing'}{'' if done else ' (no REVIEW: DONE line)'}", f"  review {path}"]
        head += [f"  {p}: {title[:300]}" + (f" ({ref})" if ref else "") for p, title, ref in findings]
        lane = self._task(of).get("lane") if of else None
        tip = next((x for x in self._tips() if of and of in (x.get("tasks") or [])), None)
        if tip:
            head.append(f"  tip: {tip['id']} {tip['lane']} {tip['rev'][:9]} {tip['status']}" + (f" ({tip['why'][:300]})" if tip.get("why") else ""))
        held_line = next((r for r in self._read(self.held).splitlines() if lane and r.startswith(lane + " ")), None)
        if held_line:
            head.append(f"  held: {held_line[:400]}")

        def wake(why):
            return head + [f"  not handled here: {why}"]
        if t.get("state") != "done" or verdict is None or not done:
            return wake("the review did not finish with a verdict")
        if verdict == "APPROVE":
            if not tip:
                return wake("APPROVE is a merge decision (no open tip names the task: `servbot tip add --lane L --rev SHA --task ID`)")
            notes = "; ".join(f"{p} {title[:80]}" for p, title, _ in findings)
            self._log(f"{short} review APPROVE: tip {tip['id']} of {tip['lane']} is {tip['status']}" + (f" ({tip['why']})" if tip.get("why") else "")
                      + (f"; the review's notes: {notes}" if notes else ""))
            return []
        if not findings:
            return wake("no finding line parsed (a list item that starts with P0-P3)")
        if any(p in ("P0", "P1") for p, _, _ in findings):
            return wake("a P0/P1 finding")
        succ = [r for r in live.values() if r.get("role") == "code" and r.get("lane") == lane and (rid in (r.get("deps") or []))]
        if not lane or len(succ) != 1:
            return wake(f"{len(succ)} live coder tasks on lane {lane} depend on this review (exactly one needed)")
        succ, succ_short = succ[0], short_name(succ[0]["id"])
        brief, how = fold_brief(self._read(succ.get("brief") or ""), short, path, findings)
        if how is None:
            return wake(f"{succ['id']}'s brief neither names the review file nor has a `0. Review findings` line")
        held, hit = hold_review(self._read(self.held), lane, short, findings, succ_short, self._job_status)
        if not hit and not tip:
            return wake(f"no open tip names {of}, and held-tips.txt has no `{lane} ... HELD: waiting for {short} review` line")
        if (hit and re.search(rf"fix in {re.escape(succ_short)}; j\d+ FAIL", held)) or (tip and tip.get("test") == "failed"):
            return wake("the lane-tip farm test of the held tip failed")
        if not self.dry:
            if how == "folded":
                write_atomic(succ["brief"], brief)
            if hit:
                write_atomic(self.held, held)
        titles = "; ".join(f"{p} {title[:80]}" for p, title, _ in findings)
        self._log(f"{short} review CHANGES REQUESTED ({titles}): {'folded into' if how == 'folded' else 'already in'} {succ['id']}'s brief, "
                  f"{lane}'s tip stays held")
        return []

    # ---- one poll
    def poll(self):
        """-> the text to wake with, or None."""
        hm = time.strftime("%H:%M", time.localtime(self.now()))
        if (self.root / ".git/MERGE_HEAD").exists() and not self.sh.merge_running():
            return self._wake([f"MERGE OPEN {hm} (automerge conflict left on master)"] + self._am_tail(newest=True))
        for f in self._am_logs():
            if os.path.getmtime(f) > self.am_since and "AUTOMERGE" in self._read(f):
                return self._wake([f"AUTOMERGE {hm}"] + self._read(f).splitlines()[-2:])
        if self._gates_pending():
            return self._wake([])                              # _wake adds the gate lines
        out = []
        live = self._live_tasks()
        if live is not None:
            gone = sorted(self.tasks - set(live))
            self.tasks = set(live)
            woke = []
            for tid in gone:
                t = self._task(tid) or {"id": tid}
                t.setdefault("id", tid)
                if t.get("role") == "review":
                    woke += self.review_finished(t, live)
                else:
                    woke += [f"{tid} ({t.get('state')}, {t.get('lane')}){': ' + t['note'] if t.get('note') else ''}"]
                    woke += report_head(t["report"]) if t.get("report") else []
                    if t.get("lane") and t.get("role") == "code":
                        tips = [x for x in self._tips() if x.get("lane") == t["lane"]]
                        woke += [f"  tip: {x['id']} {x['rev'][:9]} {x['status']} ({', '.join(x.get('tasks') or [])})" for x in tips]
                        if not any(tid in (x.get("tasks") or []) for x in tips):
                            woke.append(f"  no tip names it yet: servbot tip add --lane {t['lane']} --rev SHA --task {tid} --test --title TEXT")
            if woke:
                out += [f"FINISHED {hm}"] + woke
        jobs = self._open_jobs()
        if jobs is not None:
            gone = sorted(self.jobs - set(jobs))
            self.jobs = set(jobs)
            woke = [line for j in gone for line in self.job_finished(j)]
            if woke:
                out += [f"JOB FINISHED {hm}"] + woke
        if out:
            return self._wake(out)
        for r in (live or {}).values():
            pane = r.get("pane")
            if r.get("state") != "running" or not pane:
                continue
            s = self.sh.agent_status(pane)
            visible = self.sh.agent_visible(pane) if s in ("idle", "done", "blocked") else ""
            if s in ("idle", "done") and WAITING_RE.search(visible):
                s = "waiting"                                 # a pane waiting on its own background shell is not stalled
            self.idle[pane] = self.idle.get(pane, 0) + 1 if s in ("idle", "done", "blocked") else 0
            if self.idle[pane] >= STALL_POLLS:
                last = [x[:160] for x in visible.splitlines() if x.strip()][-6:]
                return self._wake([f"STALLED {hm}: {r['id']} on {pane} is {s} for {STALL_POLLS} polls"] + last)
        ready = {x["id"]: x for x in self._tips() if x.get("status") == "ready"}
        self.ready_polls = {i: self.ready_polls.get(i, 0) + 1 for i in ready}
        stuck = [x for i, x in ready.items() if self.ready_polls[i] >= READY_POLLS]
        if stuck and not self.sh.automerge_running() and not self.sh.merge_running() and not (self.root / ".git/MERGE_HEAD").exists():
            self.ready_polls = {}
            return self._wake([f"TIP READY {hm}: no automerge runs (start `.venv/bin/python tools/orch_automerge.py`)"]
                              + [f"  {x['id']} {x['lane']} {x['rev'][:9]} {x.get('title') or '(no title)'}"[:200] for x in stuck])
        if self.now() - self.start >= self.max_s:              # from the start, whatever was handled here: the stuck-worker check stays periodic
            busy = [f"{r['id']} {r['state']}" for r in (live or {}).values() if r.get("state") in ("running", "parked")]
            return self._wake([f"TIMEOUT {hm}: nothing woke you in {self.max_s} s"] + busy)
        self._save_state()
        return None

    def _gates_pending(self):
        """-> the gate logs whose end is not reported yet (oldest first): none while a gate holds the lock; else each `gateN.log`
        newer than the cursor whose current mtime `gates_reported` does not hold."""
        if gate_running(self.root) is not None:
            return []
        logs = []
        for f in self.orch.glob("gate*.log"):
            if not GATE_LOG_RE.fullmatch(f.name):
                continue
            try:
                mt = os.path.getmtime(f)
            except OSError:
                continue
            if mt > self.gates_since and self.gates_reported.get(f.name) != mt:
                logs.append((mt, f))
        return [f for _, f in sorted(logs, key=lambda x: (x[0], x[1].name))]

    def gate_ended(self, hm):
        """-> the lines of every gate that ended and is not reported yet, or []; marks them reported (saved with the state) and moves
        the cursor past them, so each is said once."""
        out = []
        for f in self._gates_pending():
            n = GATE_LOG_RE.fullmatch(f.name).group(1)
            lines = [x for x in self._read(f).splitlines() if x.strip()]
            m = GATE_END_RE.fullmatch(lines[-1].strip()) if lines else None
            if m and m.group(1):
                out += [f"GATE {n} GREEN {m.group(2)}", f"  {hm}, .team/orch/{f.name}"]
            else:
                tail = [f"  {x[:200]}" for x in lines[-5:-1 if m else None]]
                out += [f"GATE {n} FAILED" if m else f"GATE {n} ENDED without its last line (the gate died?)", f"  {hm}, .team/orch/{f.name}:"] + tail
            self.gates_reported[f.name] = os.path.getmtime(f)
        if out:                                                # nothing older is pending now: the cursor moves to the newest reported
            self.gates_since = max([self.gates_since] + list(self.gates_reported.values()))
            self.gates_reported = {k: v for k, v in self.gates_reported.items() if v > self.gates_since}
        return out

    def _am_tail(self, newest=False):
        logs = self._am_logs()
        return self._read(logs[-1]).splitlines()[-2:] if logs and newest else []

    def _wake(self, lines):
        hm = time.strftime("%H:%M", time.localtime(self.now()))
        lines = lines + self.gate_ended(hm) + self._unreported()
        self._save_state()
        return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--max", type=int, default=int(os.environ.get("MAX", 10800)), help="seconds without an event before TIMEOUT")
    ap.add_argument("--poll", type=int, default=60)
    ap.add_argument("--once", action="store_true", help="poll once; exit 3 when there is nothing to report")
    ap.add_argument("--dry-run", action="store_true", help="change no file (state, held-tips, briefs, the events log)")
    a = ap.parse_args(argv)
    orch = ROOT / ".team/orch"
    orch.mkdir(parents=True, exist_ok=True)
    if not a.dry_run:                                         # a dry run changes nothing, so it may run beside the real one
        lock = open(orch / "wake.lock", "a+")
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            lock.seek(0)
            print(f"orch_wake: another wake is running (pid {lock.read().strip() or '?'}, .team/orch/wake.lock); not starting a second one")
            return 4
        lock.seek(0)
        lock.truncate()
        lock.write(str(os.getpid()))
        lock.flush()
    w = Watcher(Shell(), queue=a.queue, max_s=a.max, dry_run=a.dry_run)
    while True:
        if not a.once:
            time.sleep(a.poll)
        text = w.poll()
        if text:
            print(text)
            return 0
        if a.once:
            return 3


if __name__ == "__main__":
    sys.exit(main())
