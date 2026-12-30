#!/usr/bin/env python3
"""The orchestrator's zero-token wait: exits (which wakes the orchestrator) only when there is something for it to decide.

  .venv/bin/python tools/orch_wake.py [--queue mml] [--max S] [--poll S] [--once] [--dry-run]

Start it with `run_in_background` at the end of a turn, as `.team/orch/scratch-1110/wake2.sh` was (it replaces that script: 2026-11-15
usage review, where 86% of the orchestrator's tokens went to wake turns and about half of those turns did only what is listed under
"Handled here"). It polls Servbot and Herdr every --poll seconds (60) and spends no model tokens while it waits.

Wakes (exit 0, the event on stdout, the same first words as wake2.sh):
  MERGE OPEN     `.git/MERGE_HEAD` exists and no mergetip.sh runs (an automerge conflict left on master): once per MERGE_HEAD sha
                 (kept in wake-state.json `merge_said`), then one reminder after an hour while the same sha stays open, never a third
  AUTOMERGE      an automerge log newer than the last poll says AUTOMERGE (merged, merge FAILED, tip test FAILED)
  GATE           a gate ended (m7-gatelock1, 2026-11-17): `.team/orch/gate.lock` is free and a `gateN.log` not yet reported
                 ends in its verdict: `GATE N GREEN <sha>` or `GATE N FAILED` (with the log's last lines), or `GATE N ENDED without
                 its last line` (the gate died); no separate gate watcher is needed. Gate completions are tracked per gate log in
                 the state (`gates_reported`, from the cursor `gates_since`; m7-gatelock1fix), never by the last poll: every wake, for
                 whatever event, carries every gate completion not yet reported, so none is lost to another event or a restart, and
                 each is said once
  FINISHED       a task left the queue's live set (done, failed, cancelled). A coder task comes with the head of its report and its
                 `Tested:`/`STATUS:` lines; a review comes with its verdict, its findings' titles and why it was not handled here.
                 Each entry also carries its task row (`task:`), the live tasks queued after it (`queued after it:`), the queue's
                 counts (`queue:`) and one suggested next step (`next:`), so the turn needs no `servbot ls`/`show` (m7-slwake1).
  JOB FINISHED   a taskless job (a lane-tip farm test) ended and did not PASS, or passed for a tip no list knows; a NO VERDICT tip test
                 that tools/orch_automerge.py tests again (a retest due and an automerge running, or already relaunched) is logged, no wake
  PRE-REVIEW CONFIG ERROR  a code task's pre-review check could not start (Servbot's `prereview` row in state `config`: OSError at
                 launch or exit 126/127, kept with its exit status and output file; m7-extfam3, review m7-extfam2 P2 #1). The task stays
                 `done`, its review stays held and no retry is spent, so no task leaves the live set and FINISHED cannot say it: the
                 row is read for every live review whose code task has left the live set, and each row update is said once
                 (`config_said` in the state: task -> the row's `updated`), with the task, the exit status, the output file and the
                 held review
  STALLED        a running task's pane sat idle/done/blocked for 15 polls (not counting a pane waiting on its own background shell)
  LIMITED        a running task's pane stopped on its provider's usage limit (m7-waitlimit1): said once per task and pane (`limited` in the
                 state), then silent, never STALLED, until the pane works again or the limit text is gone
  SETTINGS       the running servbot-dispatch holds other settings than today's files, or that cannot be told (tools/orch/staleset.py): once
                 per service instance and line, together with whatever else the poll found
  TIMEOUT        --max seconds (default $MAX, else 10800) passed since this run started: time for the stuck-worker check

Handled here, with no wake (each one a line in `.team/orch/wake-events.log`, printed at the next wake under "Handled without waking"):
  * a coder task that ended done with `STATUS: DONE` while its review is live in the queue (m7-slwake1, sesslog 2026-12-07 item 5:
    two thirds of these wakes only wrote a note): the reviewer takes it, and the review's VERDICT wakes the orchestrator.
  * a lane-tip farm test that PASSED: its `held-tips.txt` line gets `jN PASS` (`jN pending` or `+ jN` before); a job that
    `pending-merges.txt` lists is left to automerge.sh, whose own AUTOMERGE event wakes the orchestrator.
  * with lane tips in Servbot (`servbot tip add`, 2026-11-15; `held-tips.txt` and `pending-merges.txt` are then not needed): a passed
    test and an APPROVE with no finding of a task that an open tip names change nothing here, because the tip's status is read off
    the queue; a tip that becomes `ready` is merged by tools/orch_automerge.py, whose AUTOMERGE event wakes the orchestrator.
  Anything else about a review wakes the orchestrator: APPROVE of a task no tip names (a merge decision), APPROVE with at least one
  finding (m7-prereview1: lint-only and P3-only reviews end APPROVE and their findings are carried, verdict rule 2026-11-24; the wake
  has the line `carry: the findings go into the lane's next brief as "Also first" ...`), and every review with
  VERDICT: CHANGES REQUESTED. Such a wake carries the findings' titles and names the live tasks queued `--after` that review, which
  Servbot holds (servbot a3e5df6: `servbot show` lists the blocker) until the orchestrator queues a fix round as its own task with its
  own review and re-points them (`servbot after TASK --drop REVIEW --add FIX-REVIEW`). Nothing is written into a follow-up's brief or
  into held-tips.txt any more (user 2026-11-17: a fix round is never folded into the next task; until then, P2/P3 findings were folded
  in here as a brief line `0b.`).
  TIP READY      a tip has been `ready` for 5 polls and no automerge runs to take it: once per tip and revision (`ready_said` in the
                 state, kept over the restart each wake causes; m7-slwake1: it used to repeat every 5 polls), said again only after
                 the tip left `ready` or moved to another revision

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
from orch_automerge import NO_VERDICT_RE, load_retests, retest_due
from orch import staleset

ROOT = Path(__file__).resolve().parents[1]
STALL_POLLS = 15
WAIT_STALL_S = 90 * 60     # a pane waiting on its own background task for 90 min wakes once (m7-flowmute20a)
WAIT_FOOTER_TAIL = 15      # only the footer lines count: older transcript text must not hide a real stall
CARRY = 'carry: the findings go into the lane\'s next brief as "Also first" (verdict rule 2026-11-24)'   # an APPROVE with findings (m7-prereview1)
READY_POLLS = 5       # a ready tip nobody merges for this many polls wakes the orchestrator
STATUS_RE = re.compile(r"^STATUS:\s*(\S.*?)\s*$")
FINDING_RE = re.compile(r"^\s*(?:\d+\.|[-*])\s*(?:\*\*)?\s*[\[(]?(P[0-3])\b[\]),:]?\s*(?:[—–:-]\s*)?(.*)$")
REF_RE = re.compile(r"`([\w./-]+:\d+(?:-\d+)?)`")
GATE_LOG_RE = re.compile(r"gate(\d+)\.log")
GATE_END_RE = re.compile(r"GATE\d*\s+(?:(GREEN)\s+(\S+)|(FAILED))\s*$")
VERDICT_RE = re.compile(r"^VERDICT:\s*(APPROVE|CHANGES REQUESTED)\s*$")
WAITING_RE = re.compile(r"still running|shell.*monitor|monitor.*running")      # also read by tools/flowreport.py, as limit_line() is
BG_TASKS_RE = re.compile(r"(?<!\d)[1-9]\d*\s+task\(s\)(?!\w)")
BG_RUNNING_RE = re.compile(r"\brunning\b", re.I)
BG_NOT_RUNNING_RE = re.compile(r"\bnot\s+running\b", re.I)


def footer_background_running(visible):
    """True when the pane's footer (last WAIT_FOOTER_TAIL non-blank lines) shows at least one
    background task (`N task(s)`, N >= 1) and a line indicating a task is `running` (not `not running`)."""
    if not visible:
        return False
    tail = [x.strip() for x in visible.splitlines() if x.strip()][-WAIT_FOOTER_TAIL:]
    has_tasks = any(BG_TASKS_RE.search(line) for line in tail)
    has_running = any(BG_RUNNING_RE.search(line) and not BG_NOT_RUNNING_RE.search(line) for line in tail)
    return has_tasks and has_running


def waiting_background(visible):
    """True when a pane's visible text shows it is waiting on its own background shell or task."""
    return bool(visible) and (bool(WAITING_RE.search(visible)) or footer_background_running(visible))
# A pane stopped on its provider's usage limit: Codex "You've hit your usage limit. ..." (panes of 2026-12-04, with a curly apostrophe);
# Claude Code 2.1.337's own list of limit-message prefixes ("You've hit your", "You've reached your", "You're out of usage credits",
# "You're out of extra usage"), and its status texts "Usage limit reached[ again] · ..." and "Fable limit reached · ..." (same program;
# review m7-waitlimit1 finding 1). No other "X limit reached": "Context limit reached" and "Fast limit reached" are no usage limit.
# Only at the start of a line, after the transcript's own marker, so prose that quotes it does not match; the status texts also need their
# own ending (" ·", "." or the end of the line), so a message that begins with the words does not match (review m7-waitlimit2 finding 1).
LIMIT_RE = re.compile(r"^[\s■⎿●•]*(?:You['’]ve (?:hit|reached) your\b.*\blimit\b|You['’]re out of (?:extra usage|usage credits)"
                      r"|(?:Usage|Fable) limit reached(?: again)?(?:\s*·|\.|$))")
LIMIT_TAIL = 15       # the limit text counts only in the last non-blank lines (above the prompt box): older text is history


def limit_line(visible):
    """-> the usage-limit message at the end of a pane's visible text (its wrapped lines joined, 160 characters), or None."""
    rows = [x.strip() for x in visible.splitlines()]
    tail = [i for i, x in enumerate(rows) if x][-LIMIT_TAIL:]
    for i in reversed(tail):
        if LIMIT_RE.match(rows[i]):
            end = next((j for j in range(i, len(rows)) if not rows[j]), len(rows))
            return " ".join(rows[i:end]).lstrip("■⎿●• \xa0")[:160]
    return None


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


def report_status(path):
    """-> the report's last `STATUS:` line's value ('DONE', 'BLOCKED', ...), or None (no report, no such line)."""
    try:
        rows = Path(path).read_text(errors="replace").splitlines()
    except (OSError, TypeError):
        return None
    return next((m.group(1) for m in map(STATUS_RE.match, reversed(rows)) if m), None)


def task_row(t):
    """The task's row as `servbot ls` would show it, on one line (m7-slwake1 item 4)."""
    keys = ("state", "role", "lane", "model", "pane", "of")
    return " ".join([f"  task: {t.get('id')}"] + [f"{k}={t[k]}" for k in keys if t.get(k)])


def queue_line(live):
    """`queue: N running, N queued, ...` from the live set (m7-slwake1 item 4: the wake replaces a `servbot ls`)."""
    counts = {}
    for r in (live or {}).values():
        counts[r.get("state") or "?"] = counts.get(r.get("state") or "?", 0) + 1
    return "  queue: " + (", ".join(f"{n} {s}" for s, n in sorted(counts.items())) or "empty")


def after_line(tid, live):
    succ = sorted(r["id"] for r in (live or {}).values() if tid in (r.get("deps") or []))
    return f"  queued after it: {', '.join(succ)}" if succ else "  queued after it: nothing"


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


MERGE_REMIND_S = 3600                    # MERGE OPEN: one reminder after an hour while the same MERGE_HEAD stays open (m7-retrolint3fix)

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

    def check_settings(self, root, now, save):
        return staleset.check(root, now, save)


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
        # MERGE OPEN once per MERGE_HEAD sha (m7-retrolint3): the sha said, when, and whether its one reminder (after an hour) went out
        self.merge_said = dict(st.get("merge_said", {}))
        # PRE-REVIEW CONFIG ERROR once per prereview row update (m7-extfam3): code task -> the `updated` of the row said
        self.config_said = dict(st.get("config_said", {}))
        # LIMITED once per task and pane: the "TASK PANE" strings already said, kept over restarts because every wake ends this process
        # (a pane-only string of an older state matches no task and is dropped at the first poll)
        self.limited = set(st.get("limited", []))
        # WAITING_SINCE / WAITING_SAID (m7-flowmute20a): a pane waiting on its own background task is not stalled,
        # but after WAIT_STALL_S (90 min) of continuous waiting it wakes once per wait (kept over restarts).
        raw_ws = st.get("waiting_since")
        self.waiting_since = {str(k): float(v) for k, v in raw_ws.items()
                              if isinstance(v, (int, float)) and not isinstance(v, bool)} if isinstance(raw_ws, dict) else {}
        self.waiting_said = set(st.get("waiting_said", []))
        # TIP READY once per tip and revision (m7-slwake1): tip id -> the rev said; dropped once the tip is no longer ready
        self.ready_said = dict(st.get("ready_said", {}))
        # SETTINGS once per service instance and line (m7-staleset20a): the instance and the keys of the lines said for it
        said = st.get("settings_said")
        self.settings_said = [str(k) for k in said] if isinstance(said, list) and said else [""]
        self.settings_line = []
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
                                                      "gates_reported": self.gates_reported, "merge_said": self.merge_said,
                                                      "config_said": self.config_said, "limited": sorted(self.limited),
                                                      "waiting_since": self.waiting_since, "waiting_said": sorted(self.waiting_said),
                                                      "ready_said": self.ready_said, "settings_said": self.settings_said}))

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
            if j.get("state") == "failed" and NO_VERDICT_RE.search(result):     # m7-tiptest1: tools/orch_automerge.py tests the tip again
                retests = load_retests(self.root)
                # only a tip that moved on from this job to a recorded replacement (the job that just ended may be the last replacement)
                again = next((t for t in self._tips() if t.get("rev") == rev and t.get("job") != job
                              and t.get("job") in (retests.get(t["id"]) or {}).get("jobs", [])), None)
                if again:
                    self._log(f"{job} NO VERDICT ({rev[:9]}): tip {again['id']} of {again['lane']} is being tested again as {again['job']}")
                    return []
                if tip and retest_due(tip, retests) and self.sh.automerge_running():
                    self._log(f"{job} NO VERDICT ({rev[:9]}): tip {tip['id']} of {tip['lane']}: the automerge tests it again")
                    return []
            why = "did not PASS" + (f" (tip {tip['id']} of {tip['lane']})" if tip else "")
        return [f"{job}: {why}", f"  state {j.get('state')} rev {rev}", f"  result {result[:300]}"]

    def review_finished(self, t, live):
        """-> the lines to wake with, or [] for an APPROVE of a task an open tip names (logged only)."""
        rid, of, path = t["id"], t.get("of") or "", t.get("report") or ""
        short = short_name(rid)
        verdict, done, findings = parse_review(self._read(path))
        head = [f"{rid} ({t.get('state')}): VERDICT {verdict or 'missing'}{'' if done else ' (no REVIEW: DONE line)'}", task_row(t),
                f"  review {path}"]
        head += [f"  {p}: {title[:300]}" + (f" ({ref})" if ref else "") for p, title, ref in findings]
        lane = self._task(of).get("lane") if of else None
        tip = next((x for x in self._tips() if of and of in (x.get("tasks") or [])), None)
        if tip:
            head.append(f"  tip: {tip['id']} {tip['lane']} {tip['rev'][:9]} {tip['status']}" + (f" ({tip['why'][:300]})" if tip.get("why") else ""))
        held_line = next((r for r in self._read(self.held).splitlines() if lane and r.startswith(lane + " ")), None)
        if held_line:
            head.append(f"  held: {held_line[:400]}")

        def wake(why, step):
            return head + [after_line(rid, live), queue_line(live), f"  not handled here: {why}", f"  next: {step}"]
        if t.get("state") != "done" or verdict is None or not done:
            return wake("the review did not finish with a verdict",
                        f"read {path or 'the review'}; `servbot retry {rid}` if the reviewer stopped")
        if verdict == "APPROVE":
            if findings:
                head.append(f"  {CARRY}")
            if not tip:
                return wake("APPROVE is a merge decision (no open tip names the task: `servbot tip add --lane L --rev SHA --task ID`)",
                            f"`servbot tip add --lane {lane or 'LANE'} --rev SHA --task {of} --test --title TEXT`"
                            + (" and carry the findings into the lane's next brief" if findings else ""))
            if findings:
                return wake(f"APPROVE with {len(findings)} finding(s): the tip goes on as its status says; the findings are carried",
                            "carry the findings into the lane's next brief (\"Also first\"); nothing else")
            notes = "; ".join(f"{p} {title[:80]}" for p, title, _ in findings)
            self._log(f"{short} review APPROVE: tip {tip['id']} of {tip['lane']} is {tip['status']}" + (f" ({tip['why']})" if tip.get("why") else "")
                      + (f"; the review's notes: {notes}" if notes else ""))
            return []
        succ = sorted(r["id"] for r in live.values() if rid in (r.get("deps") or []))
        if succ:
            head.append(f"  Servbot holds {', '.join(succ)} (queued --after this review): queue a fix round with its own review, then "
                        f"`servbot after {succ[0]} --drop {rid} --add <the fix round's review>`")
        else:
            head.append("  no live task is queued --after this review")
        fix = (f"queue a fix round of {short_name(of or rid)} with its own review"
               + (f", then `servbot after {succ[0]} --drop {rid} --add <the fix round's review>`" if succ else ""))
        if not findings:
            return wake("CHANGES REQUESTED, and no finding line parsed (a list item that starts with P0-P3)", f"read {path}; {fix}")
        return wake("CHANGES REQUESTED: a fix round is its own task with its own review (never folded into a follow-up's brief)", fix)

    # ---- one poll
    def config_errors(self, live):
        """-> the lines for the pre-review config errors not said yet (m7-extfam3, review m7-extfam2 P2 #1). Servbot keeps such an error
        durably in its `prereview` row (`servbot show TASK --json`: `pre_review` with state `config`, `exit`, `out_path`, `updated`); the
        code task stays done and its review held, so the only sign is that row. Each live review whose code task is no longer live has its
        code task's row read; a row is said once per `updated` (a new error after a config fix is said again)."""
        if live is None:
            return []
        lines, seen = [], set()
        for r in sorted(live.values(), key=lambda x: x["id"]):
            code = r.get("of")
            if r.get("role") != "review" or not code or code in live:
                continue
            seen.add(code)
            d = self.sh.servbot_json("show", code)
            pr = (d or {}).get("pre_review")
            if d is None or not pr or pr.get("state") != "config" or self.config_said.get(code) == pr.get("updated"):
                continue
            self.config_said[code] = pr.get("updated")
            lines.append(f"  {code}: its pre-review check could not start (exit {pr.get('exit')}); output {pr.get('out_path') or '(none)'}")
            lines.append(f"    the task stays done, its review {r['id']} stays held and no retry is spent: fix the queue's pre_review "
                         "(the check runs again once the queue's config file changes)")
        self.config_said = {k: v for k, v in self.config_said.items() if k in seen}
        return lines

    def settings_stale(self):
        """-> [the SETTINGS line] when the running servbot-dispatch holds other settings than today's or that cannot be told (tools/orch/staleset.py),
        once per instance and line, else []. Never raises: no settings file may end the poll loop."""
        try:
            res = self.sh.check_settings(self.root, self.now(), not self.dry)
            status, instance, line, key = res.status, res.instance, res.line, res.key
        except Exception as e:  # noqa: BLE001
            status, instance, key = "unknown", None, f"unknown:{type(e).__name__}"
            line = f"SETTINGS could not compare: unexpected {type(e).__name__} in tools/orch/staleset.py"
        if instance and instance != self.settings_said[0]:
            self.settings_said = [instance]
        if status == "same":                       # set back: the next change is a new one
            self.settings_said = [self.settings_said[0]] + [k for k in self.settings_said[1:] if not k.startswith("changed:")]
        if not line or key in self.settings_said:
            return []
        self.settings_said.append(key)
        return [line]

    def poll(self):
        """-> the text to wake with, or None."""
        hm = time.strftime("%H:%M", time.localtime(self.now()))
        self.settings_line = self.settings_stale()   # first: a start is recorded at the first poll after it, whatever else that poll finds
        mh = self.root / ".git/MERGE_HEAD"
        if mh.exists() and not self.sh.merge_running():
            sha = self._read(mh).strip()
            said = self.merge_said
            # a new sha wakes; the same sha once more after an hour, and never again (review m7-retrolint3 P2: `reminded` is saved)
            again = sha == said.get("sha")
            if not again or (not said.get("reminded") and self.now() - said.get("at", 0) >= MERGE_REMIND_S):
                self.merge_said = {"sha": sha, "at": self.now(), "first": said["first"] if again else self.now(), "reminded": again}
                text = (f"MERGE OPEN {hm} (still open after {int((self.now() - said['first']) // 60)} min: reminder)" if again
                        else f"MERGE OPEN {hm} (automerge conflict left on master)")
                return self._wake([text] + self._am_tail(newest=True))
        elif not mh.exists() and self.merge_said:
            self.merge_said = {}                     # resolved or aborted: the next conflict wakes, even on the same tip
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
                    continue
                status = report_status(t["report"]) if t.get("report") else None
                review = next((r for r in sorted(live.values(), key=lambda x: x["id"])
                               if r.get("role") == "review" and r.get("of") == tid), None)
                if t.get("state") == "done" and status == "DONE" and review:
                    # m7-slwake1 item 2: the reviewer takes it and its VERDICT wakes the orchestrator; a note line only
                    self._log(f"{short_name(tid)} DONE ({t.get('lane')}): review {review['id']} is {review.get('state')}; "
                              f"report {t['report']}")
                    continue
                woke += [f"{tid} ({t.get('state')}, {t.get('lane')}){': ' + t['note'] if t.get('note') else ''}", task_row(t)]
                woke += report_head(t["report"]) if t.get("report") else []
                if t.get("lane") and t.get("role") == "code":
                    tips = [x for x in self._tips() if x.get("lane") == t["lane"]]
                    woke += [f"  tip: {x['id']} {x['rev'][:9]} {x['status']} ({', '.join(x.get('tasks') or [])})" for x in tips]
                    if not any(tid in (x.get("tasks") or []) for x in tips):
                        woke.append(f"  no tip names it yet: servbot tip add --lane {t['lane']} --rev SHA --task {tid} --test --title TEXT")
                woke += [after_line(tid, live), queue_line(live)]
                if review:
                    woke.append(f"  review: {review['id']} {review.get('state')}")
                if t.get("state") != "done":
                    step = f"read the report and decide: `servbot retry {tid}`, a new task, or leave it {t.get('state')}"
                elif status != "DONE":
                    step = (f"STATUS {status or 'missing'}: read the report's reason above the STATUS line; "
                            f"a new task or `servbot retry {tid}`")
                elif t.get("role") == "code":
                    step = f"no review is live for it: queue one (`--role review --of {tid} --after {tid}`)"
                else:
                    step = "read the report; queue its follow-up if it needs one"
                woke.append(f"  next: {step}")
            if woke:
                out += [f"FINISHED {hm}"] + woke
        jobs = self._open_jobs()
        if jobs is not None:
            gone = sorted(self.jobs - set(jobs))
            self.jobs = set(jobs)
            woke = [line for j in gone for line in self.job_finished(j)]
            if woke:
                out += [f"JOB FINISHED {hm}"] + woke
        cfg = self.config_errors(live)
        if cfg:
            out += [f"PRE-REVIEW CONFIG ERROR {hm}"] + cfg
        if out or self.settings_line:
            return self._wake(out)
        if live is not None:
            running_keys = {f"{r['id']} {r.get('pane')}" for r in live.values() if r.get("state") == "running" and r.get("pane")}
            self.limited &= running_keys
            self.waiting_since = {k: v for k, v in self.waiting_since.items() if k in running_keys}
            self.waiting_said &= running_keys
        for r in (live or {}).values():                           # every pane is looked at before the one wake
            pane = r.get("pane")
            if r.get("state") != "running" or not pane:
                continue
            key = f"{r['id']} {pane}"
            s = self.sh.agent_status(pane)
            visible = self.sh.agent_visible(pane) if s in ("idle", "done", "blocked") else ""
            limit = limit_line(visible)
            if limit:
                self.idle[pane] = 0
                self.waiting_since.pop(key, None)
                self.waiting_said.discard(key)
                if key not in self.limited:
                    self.limited.add(key)
                    out.append(f"LIMITED {hm}: {r['id']} on {pane}: {limit}")
                continue
            if s == "working" or visible.strip():
                self.limited.discard(key)
            elif key in self.limited:
                continue                                      # Herdr gave no status or no text: still limited as far as we know
            if s in ("idle", "done") and waiting_background(visible):
                s = "waiting"                                 # a pane waiting on its own background shell/task is not stalled
                self.idle[pane] = 0
                since = self.waiting_since.setdefault(key, self.now())
                if self.now() - since >= WAIT_STALL_S and key not in self.waiting_said:
                    self.waiting_said.add(key)
                    mins = int((self.now() - since) // 60)
                    last = [x[:160] for x in visible.splitlines() if x.strip()][-6:]
                    out += [f"STALLED {hm}: {r['id']} on {pane} is waiting on a background task for {mins} min"] + last
                continue
            if s == "working" or visible.strip():
                self.waiting_since.pop(key, None)
                self.waiting_said.discard(key)
            self.idle[pane] = self.idle.get(pane, 0) + 1 if s in ("idle", "done", "blocked") else 0
            if self.idle[pane] >= STALL_POLLS:
                last = [x[:160] for x in visible.splitlines() if x.strip()][-6:]
                out += [f"STALLED {hm}: {r['id']} on {pane} is {s} for {STALL_POLLS} polls"] + last
        if out:
            return self._wake(out)
        ready = {x["id"]: x for x in self._tips() if x.get("status") == "ready"}
        self.ready_polls = {i: self.ready_polls.get(i, 0) + 1 for i in ready}
        # once per tip and revision (m7-slwake1 item 1): a tip that left `ready` or moved to another revision may be said again
        self.ready_said = {i: rev for i, rev in self.ready_said.items() if i in ready and ready[i].get("rev") == rev}
        stuck = [x for i, x in ready.items() if self.ready_polls[i] >= READY_POLLS and i not in self.ready_said]
        if stuck and not self.sh.automerge_running() and not self.sh.merge_running() and not (self.root / ".git/MERGE_HEAD").exists():
            self.ready_polls = {}
            self.ready_said.update({x["id"]: x.get("rev") for x in stuck})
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
        lines = lines + self.gate_ended(hm) + self.settings_line + self._unreported()
        self._save_state()
        return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--max", type=int, default=int(os.environ.get("MAX", 10800)), help="seconds without an event before TIMEOUT")
    ap.add_argument("--poll", type=int, default=60)
    ap.add_argument("--once", action="store_true", help="poll once; exit 3 when there is nothing to report")
    ap.add_argument("--dry-run", action="store_true", help="change no file (state, held-tips, the events log)")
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
