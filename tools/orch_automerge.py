#!/usr/bin/env python3
"""Merge the lane tips Servbot calls ready (zero tokens): the tip-based successor of `tools/orch/automerge.sh` and its
`pending-merges.txt`.

  .venv/bin/python tools/orch_automerge.py [--queue mml] [--poll 120] [--merge 'bash tools/orch/mergetip.sh'] [--once] [--dry-run]
  .venv/bin/python tools/orch_automerge.py --rerun TIP

Start it with `run_in_background`, as automerge.sh was. Every --poll seconds it asks `servbot tip ls --status ready` (a tip is ready when
its test job passed and the latest review of each of its tasks approves; nobody keeps a list). For the oldest ready tip it runs the merge
command with three more words, LANE REV TITLE (mergetip.sh's arguments: it waits synchronously for the checked scratch merge, then fast-forwards integration). Then it says what happened and exits, so the orchestrator wakes (tools/orch_wake.py sees the log):

  AUTOMERGE merged LANE REV (tip ID) as SHA         the merge command exited 0; the tip is closed with `servbot tip merged ID --as SHA`
  AUTOMERGE merge FAILED LANE REV (tip ID): ...     it exited non-zero (a conflict left open, a failed check); the tip stays open
                                                    (exit 3 is not a failure: a gate took the lock after the probe; m7-gatelock1fix)
  AUTOMERGE tip ID (LANE REV) is ready but has no title   once until state/title changes; a merge message needs one: `servbot tip edit ID --title TEXT`

Untitled notification state is saved in `.team/orch/untitled.json` across service restarts. The live tip is read again before
that event, so a title or state edited since the ready-list snapshot suppresses the stale notification.

A merge FAILED whose output has mergetip.sh's `CHECK FAILED` line holds that tip at that revision (`.team/orch/checkfailed.json`,
m7-orchtool2): later polls pass it over (said once on stdout, no am log, so only the first failure wakes the orchestrator) until the
tip's revision changes; other ready tips merge meanwhile. A conflict or other failure is not held. The hold keeps the CHECK FAILED line as
its reason (`why`), which tools/flowreport.py shows; mergetip.sh's demotion tripwire (tools/demotecheck.py, m7-demtrip1) ends in such a
line before any integration fast-forward (`CHECK FAILED (demotions no brief names: unit:name, ...)`), so a tip with an unnamed demotion is held this way.
mergetip.sh's `MERGE REFUSED (git: ...)` line (m7-mergefail1: git refused the merge itself, e.g. a dirty tracked file on master the tip
changes; nothing touched, no check run) holds the tip the same way, with the line as its reason, until its revision changes or master's
tree does (HEAD and `git status --porcelain`, `tree` in the hold): one wake for the refusal, a retry once the tree is cleaned.

Rerun (m7-splatrc1): clearing a CHECK FAILED hold by hand reruns nothing when the merge sha is unchanged: the same key hands back MJS's
cached failed job, so the tip is held again. `orch_automerge.py --rerun TIP` (the orchestrator, with or without the service running)
records rerun N for the held tip's revision in `.team/orch/reruns.json` (only --rerun writes it); the service's next poll drops the hold
and merges the tip with `env MML_ORCH_MJS_RERUN=N` before the merge command, so `tools/orch/mjs_job.py` submits under the new key
`...-rerunN` (a later poll at that revision uses the same N and reattaches to that job). A new hold remembers N; a second `--rerun`
gives N+1. Exit 2 when TIP is not held after a CHECK FAILED. Never a second copy of a live job (m7-splatrc1fix1): the hold keeps the MJS
job and key its CHECK FAILED line names (`MJS ID key KEY`), and `--rerun` raises N only when `mjs status ID --json` confirms that job
ended (done, failed, cancelled or lost, not active); a queued or running job, or one MJS cannot confirm (no job in the line, no
answer, a pruned job, another key), keeps N: the hold is still dropped, and the next poll's merge reattaches to that job under its key
(an active job now defers automatically). Run `--rerun` again once it ended for a fresh key.

An unavailable brief, scheduler or disc, an active job or no unique submission reply (mergetip exit 4), pauses attempts for at least
60 seconds. The pause survives restarts. A healthy preflight followed by two hours of deferrals also wakes once via am-mjs.log.
Neither the held list nor the failed-batch list changes on a deferral.

The line goes to stdout and, with the merge command's last lines, to `.team/orch/am-MMDD-HHMM.log`. It does nothing while
`.git/MERGE_HEAD` exists (a merge is open) or while a gate runs (`tools/orch/gate.sh` holds `.team/orch/gate.lock`; m7-gatelock1,
2026-11-17): it keeps polling and says once on stdout `orch_automerge: waiting for gate N (...)`, not in an am log, so nobody wakes.
A gate that takes its lock between the probe and the merge makes mergetip.sh refuse with exit 3 (nothing touched): that is the same
"not now" (the waiting line, the tip stays ready, the next poll retries it), never `merge FAILED`; so is its exit 3 for another running
mergetip.sh or a merge opened after the probe (m7-mergeguard1: said once on stdout, `orch_automerge: mergetip.sh refused: ...`). One instance at a time (`.team/orch/automerge.lock`; a second exits 4). --once looks once
(exit 3 when no tip is ready); --dry-run says what it would merge and merges nothing. Tests: tests/test_orch_automerge.py.

No verdict (m7-tiptest1, 2026-11-20): a tip whose test ended `failed` with a result that says `NO VERDICT` (tools/servbot_ci_local_check.sh:
the farm left it queued past its deadline, or could not be reached) was not tested, so it is not lost: on each poll, before the merge, its
test is launched again with the same job type and arguments (`servbot job launch --kind command --type farmtest --arg ...`) and the tip
points at the new job (`servbot tip edit ID --job jN`). That is said on stdout only (`orch_automerge: retest ...`, no am log, nobody wakes),
and counted in `.team/orch/retests.json`; after RETESTS of them the next NO VERDICT is an event, said once:

  AUTOMERGE tip ID (LANE REV) test jN: NO VERDICT RETESTS+1 times, not tested again: ...

A launched retest is saved as pending (with the failed job it replaces and the tip's revision) before its `tip edit`; a failed or timed-out
edit leaves it pending, and the next poll attaches it (or counts it when the tip already names it) instead of launching another. Once
the tip names another job or revision, the pending retest is dropped uncounted (m7-tiptest1fix2). Each edit first reads the live tip
(`servbot tip show`) and edits only while it still names that source job and revision; an old bare pending id (no source) is counted
only when the tip already names it and its job tested the tip's revision, else dropped (m7-orchharden1).

tools/orch_wake.py does not wake for a NO VERDICT tip test while a retest is still due here (`retest_due`) and an automerge runs.

Batch (m7-batchmerge1, user ruling RETRO1215-Q1 (a), 2026-12-15): with `automerge.batch` on (config/orch.yaml, default true;
`batch_cap` 4) and two or more ready tips, the oldest run of tips that may be stacked (titled, no --rerun, not of a red batch at
their revision; `pick_batch`) is merged with ONE call of the merge command, LANE REV TITLE per tip: mergetip.sh stacks them on one
scratch tree and runs one merge check. A tip whose revision another of the run holds is left out and closed with it. Green:

  AUTOMERGE batch merged N tips at SHA: tip ID (LANE REV) as MERGE; ...[; tip ID (LANE REV) left out: WHY]

Red: no event and no hold; the tips go to `.team/orch/batchfailed.json` at their revisions and this poll goes on with the one-tip
path for the oldest (they merge one at a time, oldest first, until their revision changes). --dry-run prints the batch it would build.

Push (m7-sluser1; CLAUDE.md golden rule 2: the orchestrator pushes the integration branch after each merged gate, done by its service):
with `automerge: {push: true}` in `config/orch.yaml` (default false; the orchestrator flips it in the untracked overlay
`config/local/orch.local.yaml`, read again before each push), a merge that ends `merged` or `already in` is followed by
`git push --porcelain REMOTE refs/heads/BRANCH:refs/heads/BRANCH` (REMOTE `automerge.remote`, default origin): never forced, the hooks
run (pre-push hygiene: the checks of the orchestrator's own push), and only when the branch still names the merged commit. The event
line ends `; pushed REMOTE/BRANCH`, `; push FAILED (exit N): LAST LINE` or `; push skipped: WHY`; with the flag off nothing is added.
"""
from branches import integration_branch
import argparse
import fcntl
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

import gitrec
from orch_gatelock import gate_running

ROOT = Path(__file__).resolve().parents[1]
MJS_DEFERRED = 4
GATE_REFUSED = 3                                            # mergetip.sh's exit when a gate holds .team/orch/gate.lock (nothing touched)
RETESTS = 3                                                 # NO VERDICT tip tests launched again per tip before the orchestrator is woken
RETESTS_FILE = ".team/orch/retests.json"                    # {tip id: {"jobs": [attached retests' job ids], "said": bool,
#                                                              "pending": {"job": a launched retest not yet attached (not yet counted),
#                                                                          "src": the failed job it replaces, "rev": that tip revision}}
#                                                              (saved before the first `tip edit`; a bare job id is the old form, no source)
NO_VERDICT_RE = re.compile(r"(?:^|: )NO VERDICT\b")
HELD_FILE = ".team/orch/checkfailed.json"                  # {tip id: {"rev": the revision whose merge said CHECK FAILED, "said": bool,
#                                                              "lane", "why": that CHECK FAILED line, "since": epoch (m7-demtrip1; read by
#                                                              tools/flowreport.py; older entries lack the three);
#                                                              a MERGE REFUSED hold also has "tree": master's tree_state() then;
#                                                              a CHECK FAILED hold the line's MJS "job" and "key" when it names them,
#                                                              and "rerun"/"asks" from reruns.json at its merge (m7-splatrc1fix1)}}
CHECK_FAILED_RE = re.compile(r"^CHECK FAILED\b", re.M)     # mergetip.sh's line for a failed check on the merged tree (m7-orchtool2)
REFUSED_RE = re.compile(r"^MERGE REFUSED\b", re.M)         # its line for a merge git refused, nothing touched (m7-mergefail1): held like
#                                                              CHECK FAILED, the hold also ending when master's tree changes ("tree")
RERUNS_FILE = ".team/orch/reruns.json"                     # {tip id: {"rev": the held revision, "count": N, "asks": A, "at": epoch}}:
#                                                              reruns `--rerun` asked for (m7-splatrc1); only --rerun writes it, under
#                                                              reruns.lock. N names the key (...-rerunN), A counts the requests (each
#                                                              drops one hold); N grows only once MJS confirms the held job ended
#                                                              (m7-splatrc1fix1); an entry without "asks" has A = N
HELD_JOB_RE = re.compile(r"; MJS (\d{6}-\d{6}-[0-9a-f]{6})(?: key (\S+))?; see ")   # mergetip.sh's job in a CHECK FAILED line (+ its key)
MJS_ENDED = ("done", "failed", "cancelled", "lost")          # MJS's ended states (`mjs wait`: done, or failed/cancelled/lost)
BUSY_RE = re.compile(r"^mergetip\.sh: (another mergetip\.sh is running|a merge is open)", re.M)   # its other exit 3 (m7-mergeguard1)
BATCH_CAP = 4                                               # tips per batch when config/orch.yaml names no automerge.batch_cap
BATCH_FAILED_FILE = ".team/orch/batchfailed.json"          # {tip id: the revision a red batch held it at} (m7-batchmerge1): such a
#                                                              tip is merged one at a time until its revision changes
BATCH_BUILD_RE = re.compile(r"^BATCH build on ", re.M)
BATCH_RE = re.compile(r"^BATCH (merged|contained|dropped) (\S+) ([0-9a-f]{40})(?:(?: as| in) ([0-9a-f]{40}))?(?:: (.*))?$", re.M)


def batch_records(output):
    """{revision: (merged|contained|dropped, merge or holder SHA, why)} of mergetip.sh's batch output. Only the final build counts: a
    rebuild (the integration branch moved) starts with a new `BATCH build on BASE` line that voids every record before it
    (m7-batchmerge1fix1); within one build the last record of a revision wins."""
    builds = list(BATCH_BUILD_RE.finditer(output))
    final = output[builds[-1].start():] if builds else output
    return {m.group(3): (m.group(1), m.group(4), m.group(5)) for m in BATCH_RE.finditer(final)}


def no_verdict(tip):
    """The tip's test ended without a verdict (it failed, and its result says NO VERDICT)."""
    return tip.get("test") == "failed" and bool(NO_VERDICT_RE.search(tip.get("test_result") or ""))


def load_retests(root=ROOT):
    try:
        d = json.loads((Path(root) / RETESTS_FILE).read_text())
        return d if isinstance(d, dict) else {}
    except (OSError, ValueError):
        return {}


def save_retests(d, root=ROOT):
    p = Path(root) / RETESTS_FILE
    p.parent.mkdir(parents=True, exist_ok=True)
    tmp = p.with_name(p.name + f".{os.getpid()}")
    tmp.write_text(json.dumps(d, indent=1, sort_keys=True) + "\n")
    tmp.replace(p)


def load_held(root=ROOT):
    try:
        d = json.loads((Path(root) / HELD_FILE).read_text())
        return d if isinstance(d, dict) else {}
    except (OSError, ValueError):
        return {}


def save_held(d, root=ROOT):
    p = Path(root) / HELD_FILE
    p.parent.mkdir(parents=True, exist_ok=True)
    tmp = p.with_name(p.name + f".{os.getpid()}")
    tmp.write_text(json.dumps(d, indent=1, sort_keys=True) + "\n")
    tmp.replace(p)


def load_batch_failed(root=ROOT):
    try:
        d = json.loads((Path(root) / BATCH_FAILED_FILE).read_text())
        return d if isinstance(d, dict) else {}
    except (OSError, ValueError):
        return {}


def save_batch_failed(d, root=ROOT):
    p = Path(root) / BATCH_FAILED_FILE
    p.parent.mkdir(parents=True, exist_ok=True)
    tmp = p.with_suffix(".tmp")
    tmp.write_text(json.dumps(d, indent=1, sort_keys=True) + "\n")
    tmp.replace(p)


def load_reruns(root=ROOT):
    try:
        d = json.loads((Path(root) / RERUNS_FILE).read_text())
        return d if isinstance(d, dict) else {}
    except (OSError, ValueError):
        return {}


def rerun_count(reruns, tip):
    """The rerun N `--rerun` asked for at the tip's current revision, else 0."""
    r = reruns.get(tip.get("id"))
    return r["count"] if isinstance(r, dict) and r.get("rev") == tip.get("rev") and isinstance(r.get("count"), int) else 0


def rerun_asks(reruns, tip):
    """How many `--rerun` requests the tip's current revision had (each drops one hold), else 0. An entry from before m7-splatrc1fix1
    has no "asks": its count is it."""
    r = reruns.get(tip.get("id"))
    if not isinstance(r, dict) or r.get("rev") != tip.get("rev"):
        return 0
    a = r.get("asks", r.get("count"))
    return a if isinstance(a, int) else 0


def held_asks(h):
    """The `--rerun` requests a hold has already seen (its "asks"; an older hold's "rerun" count)."""
    a = h.get("asks", h.get("rerun"))
    return a if isinstance(a, int) else 0


def mjs_job_state(job, key=None):
    """("ended" | "active" | "unknown" | "reusable", what MJS said) for the MJS job a CHECK FAILED hold names (m7-splatrc1fix1). "ended" only when
    `mjs status JOB --json` answers for that very job (and its key, when the hold knows it), not active, in an ended state; anything
    else (no job, a failed or unreadable answer, a pruned job, another key) is "unknown", which `--rerun` treats as still active."""
    if not job:
        return "unknown", "the hold names no MJS job"
    try:
        p = subprocess.run(["mjs", "status", job, "--json"], stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=60)
        record = json.loads(p.stdout) if p.returncode == 0 else None
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        return "unknown", f"mjs status {job}: {e}"[:200]
    if not isinstance(record, dict) or record.get("id") != job or (key and record.get("key") != key):
        return "unknown", f"mjs status {job} gave no record of that job" + (f" under key {key}" if key else "")
    state = record.get("state")
    if (key or "").startswith("mml-mergetests-"):
        if type(record.get("active")) is not bool:
            return "unknown", f"MJS {job} unconfirmed activity"
        if state == "done" and record.get("exit") == 0 and not record["active"]:
            return "reusable", f"MJS {job} done, revalidate the journal"
    if not record.get("active") and state in MJS_ENDED:
        return "ended", f"MJS {job} {state}"
    return ("active" if record.get("active") or state in ("queued", "starting", "running") else "unknown"), f"MJS {job} {state}"


def request_rerun(tip, root=ROOT, say=print, job_state=mjs_job_state):
    """`--rerun TIP`: record the next rerun of a tip held after a CHECK FAILED merge (0), or say why not (2). The hold itself is left to the
    service (it alone writes checkfailed.json), which drops it on its next poll. A fresh key (rerun N+1) only when MJS confirms the
    hold's job ended (m7-splatrc1fix1): a queued, running or unknown job keeps the key it ran under, so that poll reattaches to it and
    never starts a second copy (fail closed)."""
    h = load_held(root).get(tip)
    if not isinstance(h, dict) or "tree" in h or not h.get("rev"):
        say(f"orch_automerge: tip {tip} is not held after a CHECK FAILED merge"
            + (" (a MERGE REFUSED hold ends when master's tree changes)" if isinstance(h, dict) and "tree" in h else "") + "; nothing to rerun")
        return 2
    p = Path(root) / RERUNS_FILE
    p.parent.mkdir(parents=True, exist_ok=True)
    with open(p.with_name("reruns.lock"), "a+") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        reruns = load_reruns(root)
        prev = reruns.get(tip) if isinstance(reruns.get(tip), dict) and reruns[tip].get("rev") == h["rev"] else {}
        state, what = job_state(h["job"], h.get("key")) if h.get("job") else ("unknown", "the hold names no MJS job")
        part = (h.get("key") or "").startswith("mml-mergetests-")
        replacements = prev.get("parts", [])
        if part and state == "ended" and h["key"] not in replacements:
            replacements = [*replacements, h["key"]]
        n = max(int(prev.get("count") or 0), int(h.get("rerun") or 0)) + (state == "ended" and not part)
        asks = max(rerun_asks({tip: prev}, {"id": tip, "rev": h["rev"]}), held_asks(h)) + 1
        reruns[tip] = {"rev": h["rev"], "count": n, "asks": asks, "at": time.time()}
        if replacements:
            reruns[tip]["parts"] = replacements
        tmp = p.with_name(p.name + f".{os.getpid()}")
        tmp.write_text(json.dumps(reruns, indent=1, sort_keys=True) + "\n")
        tmp.replace(p)
    head = f"orch_automerge: tip {tip} ({h.get('lane') or '?'} {h['rev'][:9]})"
    if part:
        action = "replace only this ended part" if state == "ended" else "reattach under the same key"
        say(f"{head} part {h['job']} ({what}): {action}")
    elif state == "ended":
        say(f"{head} rerun {n} requested ({what}): the next poll merges it again with MML_ORCH_MJS_RERUN={n} (MJS key ...-rerun{n})")
    else:
        say(f"{head} rerun requested, but its job is {state} ({what}): no new key; the next poll merges it again under the same key "
            + (f"(MML_ORCH_MJS_RERUN={n}, ...-rerun{n})" if n else "(no MML_ORCH_MJS_RERUN)")
            + " and reattaches to that job; --rerun again once it ended for a fresh key")
    return 0


def load_untitled(root=ROOT):
    try:
        d = json.loads((Path(root) / ".team/orch/untitled.json").read_text())
        return d if isinstance(d, dict) else {}
    except (OSError, ValueError):
        return {}


def save_untitled(d, root=ROOT):
    p = Path(root) / ".team/orch/untitled.json"
    p.parent.mkdir(parents=True, exist_ok=True)
    tmp = p.with_name(p.name + f".{os.getpid()}")
    tmp.write_text(json.dumps(d, sort_keys=True) + "\n")
    tmp.replace(p)


def retest_due(tip, retests):
    """tools/orch_wake.py: a NO VERDICT test this automerge will launch again (fewer than RETESTS so far)."""
    return no_verdict(tip) and len((retests.get(tip.get("id")) or {}).get("jobs") or []) < RETESTS


class Shell:
    """Servbot, git and the merge command (the tests pass a fake)."""

    def __init__(self, root=ROOT):
        self.root = Path(root)

    def load_untitled(self):
        return load_untitled(self.root)

    def save_untitled(self, d):
        save_untitled(d, self.root)

    def ready_tips(self, queue):
        try:
            r = subprocess.run(["servbot", "tip", "ls", "--queue", queue, "--status", "ready", "--json"], capture_output=True, text=True, timeout=60)
            return json.loads(r.stdout) if r.returncode == 0 else None
        except (OSError, subprocess.SubprocessError, ValueError):
            return None

    def failed_tips(self, queue):
        try:
            r = subprocess.run(["servbot", "tip", "ls", "--queue", queue, "--status", "failed", "--json"], capture_output=True, text=True, timeout=60)
            return json.loads(r.stdout) if r.returncode == 0 else None
        except (OSError, subprocess.SubprocessError, ValueError):
            return None

    def job(self, job):
        try:
            r = subprocess.run(["servbot", "job", "show", job, "--json"], capture_output=True, text=True, timeout=60)
            return json.loads(r.stdout) if r.returncode == 0 else None
        except (OSError, subprocess.SubprocessError, ValueError):
            return None

    def relaunch(self, queue, jtype, args):
        """`servbot job launch` of the same command job again -> (new job id or None, message)."""
        argv = ["servbot", "job", "launch", "--queue", queue, "--kind", "command", "--type", jtype]
        for k, v in sorted(args.items()):
            argv += ["--arg", f"{k}={v}"]
        r = subprocess.run(argv, capture_output=True, text=True, timeout=120)
        out = r.stdout.strip().split()
        return (out[0] if r.returncode == 0 and out and re.fullmatch(r"j\d+", out[0]) else None), (r.stderr or r.stdout).strip()

    def tip(self, tip):
        """`servbot tip show TIP --json` (the live tip, read just before an edit or merge) -> dict, or None."""
        try:
            r = subprocess.run(["servbot", "tip", "show", tip, "--json"], capture_output=True, text=True, timeout=60)
            data = json.loads(r.stdout) if r.returncode == 0 else None
            return data if isinstance(data, dict) else None
        except (OSError, subprocess.SubprocessError, ValueError):
            return None

    def set_job(self, tip, job):
        r = subprocess.run(["servbot", "tip", "edit", tip, "--job", job], capture_output=True, text=True, timeout=60)
        return r.returncode == 0, (r.stderr or r.stdout).strip()


    def load_retests(self):
        return load_retests(self.root)

    def save_retests(self, d):
        save_retests(d, self.root)

    def load_held(self):
        return load_held(self.root)

    def load_reruns(self):
        return load_reruns(self.root)

    def save_held(self, d):
        save_held(d, self.root)

    def mark_merged(self, tip, sha):
        r = subprocess.run(["servbot", "tip", "merged", tip, "--as", sha], capture_output=True, text=True, timeout=60)
        return r.returncode == 0, (r.stderr or r.stdout).strip()

    def merge(self, argv):
        # The service can restart after any event. Keep the pause and the
        # wake edge across polls under automerge.lock, independent of tip IDs.
        orch = self.root / ".team/orch"
        paused = orch / "mjs-paused"
        if paused.exists() and time.time() - paused.stat().st_mtime < 60:
            return MJS_DEFERRED, "MJS retry paused"
        r = subprocess.run(argv, cwd=self.root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        wake = orch / "am-mjs.log"
        if r.returncode == MJS_DEFERRED:
            reason = (r.stdout.strip().splitlines()[-1:] or ["submission unavailable"])[0]
            if not paused.exists():
                wake.write_text("AUTOMERGE paused: " + reason + "\n")
            # Empty is a probe outage (also the previous file format). A
            # passing preflight must not clear an ongoing post-probe wait.
            if "mergetip.sh: preflight passed" in r.stdout.splitlines():
                start = paused.read_text() if paused.exists() else ""
                if not start:
                    paused.write_text(str(time.time()))
                elif start != "warned" and time.time() - float(start) > 7200:
                    wake.write_text("AUTOMERGE waiting over 2h after successful preflight: " + reason + "\n")
                    paused.write_text("warned")
            paused.touch()
        elif paused.exists() and r.returncode != GATE_REFUSED:
            paused.unlink()
            wake.write_text("AUTOMERGE resumed: MJS available\n")
        return r.returncode, r.stdout

    def head(self):
        return subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=self.root, capture_output=True, text=True).stdout.strip()

    def push_config(self):
        """(push?, remote) from config/orch.yaml and its overlay; ValueError when unreadable. A missing file is push off."""
        return push_config(self.root)

    def branch_sha(self, branch):
        r = subprocess.run(["git", "rev-parse", "--verify", "-q", f"refs/heads/{branch}"], cwd=self.root, capture_output=True, text=True,
                           timeout=60)
        return r.stdout.strip() if r.returncode == 0 else None

    def push(self, remote, branch):
        """A plain push (never forced; the hooks run) -> (exit code, output)."""
        try:
            r = subprocess.run(["git", "push", "--porcelain", remote, f"refs/heads/{branch}:refs/heads/{branch}"], cwd=self.root,
                               stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=1800)
        except subprocess.TimeoutExpired:
            return 124, "git push timed out after 1800 s"
        except OSError as e:
            return 127, str(e)
        return r.returncode, r.stdout

    def batch_config(self):
        """(batch on?, cap) from config/orch.yaml and its overlay; ValueError when unreadable."""
        return batch_config(self.root)

    def load_batch_failed(self):
        return load_batch_failed(self.root)

    def save_batch_failed(self, d):
        save_batch_failed(d, self.root)

    def is_ancestor(self, a, b):
        """True when commit a is in b's history (git merge-base --is-ancestor); False also when git cannot tell."""
        return gitrec.known_ancestor(self.root, a, b, "orch_automerge")

    def merge_open(self):
        return (self.root / ".git/MERGE_HEAD").exists() or (self.root / ".team/orch/merge-conflict").exists()

    def gate_running(self):
        return gate_running(self.root)

    def tree_state(self):
        """master's HEAD and `git status --porcelain` (untracked files too): what a git refusal of the merge depends on, or None."""
        try:
            h = subprocess.run(["git", "rev-parse", "HEAD"], cwd=self.root, capture_output=True, text=True, timeout=60)
            st = subprocess.run(["git", "status", "--porcelain=v1", "-z", "--untracked-files=all"], cwd=self.root, capture_output=True,
                                text=True, timeout=120)
        except (OSError, subprocess.SubprocessError):
            return None
        if h.returncode or st.returncode:
            return None
        return hashlib.sha256((h.stdout + "\0" + st.stdout).encode()).hexdigest()


ORCH_CONFIG = "config/orch.yaml"


def push_config(root=ROOT):
    """(push?, remote) of `automerge` in config/orch.yaml with its overlay; a missing file is (False, "origin"); ValueError when the
    file or overlay cannot be read, the file or its `automerge` section is not a mapping (an overlay's `automerge: true`, a string or a
    list replaces the tracked mapping; m7-sluser1fix1), or `push` is not a boolean. An absent or empty section is the defaults."""
    p = Path(root) / ORCH_CONFIG
    if not p.exists():
        return False, "origin"
    import cfgoverlay                                        # PyYAML: only when there is a config to read
    try:
        cfg = cfgoverlay.load(p).get("automerge")           # load() refuses a file or overlay that is not a mapping
    except cfgoverlay.OverlayError as e:
        raise ValueError(str(e))
    cfg = {} if cfg is None else cfg
    if not isinstance(cfg, dict):
        raise ValueError(f"{p}: automerge must be a mapping (with its overlay), not {type(cfg).__name__} {str(cfg)[:40]!r}")
    push, remote = cfg.get("push", False), cfg.get("remote", "origin")
    if not isinstance(push, bool) or not isinstance(remote, str) or not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]*", remote):
        raise ValueError(f"{p}: automerge.push must be true/false and automerge.remote a remote name")
    return push, remote


def batch_config(root=ROOT):
    """(batch?, cap) of `automerge` in config/orch.yaml with its overlay (m7-batchmerge1, RETRO1215-Q1 (a)): `batch` (default true)
    stacks two or more ready tips into one merge check; `batch_cap` (default BATCH_CAP, at least 2) bounds a batch. A missing file
    is batch off (today's one-tip path, like `push`); in the file an absent key is the default; ValueError when the file or overlay cannot be read or a value has the wrong type. The overlay turns it off with
    `automerge: {batch: false}`."""
    p = Path(root) / ORCH_CONFIG
    if not p.exists():
        return False, BATCH_CAP
    import cfgoverlay
    try:
        cfg = cfgoverlay.load(p).get("automerge")
    except cfgoverlay.OverlayError as e:
        raise ValueError(str(e))
    cfg = {} if cfg is None else cfg
    if not isinstance(cfg, dict):
        raise ValueError(f"{p}: automerge must be a mapping (with its overlay), not {type(cfg).__name__} {str(cfg)[:40]!r}")
    on, cap = cfg.get("batch", True), cfg.get("batch_cap", BATCH_CAP)
    if not isinstance(on, bool) or isinstance(cap, bool) or not isinstance(cap, int) or cap < 2:
        raise ValueError(f"{p}: automerge.batch must be true/false and automerge.batch_cap a whole number of at least 2")
    return on, cap


def pick_batch(sh, tips, cap, untitled_ok=False):
    """The batch for this poll (m7-batchmerge1) from the ready TIPS (held ones already left out) -> (batch, contained), both lists of
    tips oldest first; contained holds (tip, the batch tip whose revision holds it). The batch is the oldest run of tips that may be
    stacked: titled, no `--rerun` asked (a rerun keeps its own MJS key), not in a red batch at this revision; it stops at the first
    tip that may not, so no tip merges before an older one. A tip whose revision another tip of the batch holds (a lane's older tip
    kept open with `servbot tip add --keep`, or two tips at one revision) is left out and closed with the tip that holds it; when
    every tip that holds it misses the batch (past the cap) it keeps its own place instead, so it never waits behind newer tips. At
    most CAP tips. Fewer than two -> ([], []): today's one-tip path."""
    failed, reruns = sh.load_batch_failed(), sh.load_reruns()
    run = []
    for t in sorted(tips, key=lambda x: x.get("created") or 0):
        if not (t.get("title") or "").strip() or rerun_count(reruns, t) or rerun_asks(reruns, t) or failed.get(t.get("id")) == t.get("rev"):
            break
        run.append(t)
    def holds(u, t):                                         # u's revision holds t's (one revision: the older tip holds)
        return u is not t and (u["rev"] == t["rev"] and run.index(u) < run.index(t)
                               or u["rev"] != t["rev"] and sh.is_ancestor(t["rev"], u["rev"]))
    held = [t for t in run if any(holds(u, t) for u in run)]
    own = []                                                 # held tips whose holders all miss the batch: they keep their own place
    while True:                                              # (oldest first); `own` only grows, so this ends
        keep = [t for t in run if t not in held or t in own][:cap]
        more = [t for t in held if t not in own and not any(holds(u, t) for u in keep)]
        if not more:
            break
        own += more
    contained = [(t, h) for t in held if t not in own for h in [next(u for u in keep if holds(u, t))]]
    if len(keep) < 2:
        return [], []
    return keep, contained


def batch_step(sh, batch, contained, merge_cmd, dry_run=False, say=None, busy=None):
    """Merge BATCH (two or more tips, oldest first) with one call of the merge command (mergetip.sh's batch form: LANE REV TITLE per
    tip) -> ("merged" | "notnow" | "failed", event or None, log lines). Green: each merged tip is closed at its own merge commit, each
    tip of CONTAINED at its holder's, a dropped one (its scratch merge conflicted) stays open; one event names them all. Red: every
    tip of the batch is recorded in BATCH_FAILED_FILE at its revision, so the polls that follow merge them one at a time, oldest
    first; no hold, no event of its own (the caller goes on with today's one-tip path)."""
    argv = shlex.split(merge_cmd)
    for t in batch:
        argv += [t["lane"], t["rev"], (t.get("title") or "").strip()]
    names = ", ".join(f"tip {t['id']} ({t['lane']} {t['rev'][:9]})" for t in batch)
    if dry_run:
        extra = "".join(f"; tip {t['id']} ({t['lane']} {t['rev'][:9]}) is held by tip {h['id']}: closed with it" for t, h in contained)
        return "merged", f"AUTOMERGE dry run: would batch-merge {len(batch)} tips, oldest first: {names}{extra}; with: {shlex.join(argv)[:600]}", []
    rc, output = sh.merge(argv)
    if rc == MJS_DEFERRED:
        return "notnow", None, []
    if rc == GATE_REFUSED:
        m = re.search(r"mergetip\.sh: gate (\S+) is running", output)
        b = BUSY_RE.search(output)
        if b and not m:
            if busy:
                busy(b.group(1))
        elif say:
            say(m.group(1) if m else (sh.gate_running() or "?"))
        return "notnow", None, []
    tail = [x for x in output.splitlines() if x.strip()][-8:]
    if rc != 0:
        failed = sh.load_batch_failed()
        failed.update({t["id"]: t["rev"] for t in batch})
        sh.save_batch_failed(failed)
        last = tail[-1][:200] if tail else f"exit {rc}"
        return "failed", None, [f"orch_automerge: batch of {len(batch)} ({names}) failed, nothing merged: {last};"
                                " its tips merge one at a time, oldest first"] + tail
    by_rev = batch_records(output)
    done, dropped, missing = [], [], []
    for t in batch:
        what, sha, why = by_rev.get(t["rev"].lower(), (None, None, None))
        if what in ("merged", "contained") and sha:
            short = sha[:10]
            ok, err = sh.mark_merged(t["id"], short)
            done.append((t, short, ok, err))
        elif what == "dropped":
            dropped.append(f"tip {t['id']} ({t['lane']} {t['rev'][:9]}) left out: {(why or '')[:160]}")
        else:
            missing.append(f"tip {t['id']} ({t['lane']} {t['rev'][:9]}): no BATCH line, left open")
    shas = {t["id"]: short for t, short, _, _ in done}
    for t, h in contained:
        if h["id"] in shas:
            ok, err = sh.mark_merged(t["id"], shas[h["id"]])
            done.append((t, shas[h["id"]], ok, err))
    parts = [f"tip {t['id']} ({t['lane']} {t['rev'][:9]}) as {short}" + ("" if ok else f" (but `servbot tip merged {t['id']}` failed: {err[:80]})")
             for t, short, ok, err in done]
    head = sh.head()
    event = (f"AUTOMERGE batch merged {len(done)} tips at {head}: " + "; ".join(parts)
             + "".join(f"; {x}" for x in dropped + missing) + push_after_merge(sh, head))
    return "merged", event, tail


def push_after_merge(sh, sha):
    """The push suffix of a merged event ('' with the flag off)."""
    try:
        push, remote = sh.push_config()
    except ValueError as e:
        return f"; push skipped: {str(e)[:200]}"
    if not push:
        return ""
    branch = integration_branch()
    at = sh.branch_sha(branch)
    if not at or not sha or not at.lower().startswith(sha.lower()):
        return f"; push skipped: {branch} is at {(at or '?')[:10]}, not the merged {sha}"
    rc, out = sh.push(remote, branch)
    if rc == 0:
        return f"; pushed {remote}/{branch}"
    last = [x for x in out.splitlines() if x.strip()]
    return f"; push FAILED (exit {rc}): {last[-1][:200] if last else 'no output'}"


def attach(sh, tip, p):
    """The pending retest p ({"job", "src", "rev"}) -> `servbot tip edit TIP --job JOB`, only while the live tip, read again just before
    the edit, still names p's source job at p's revision -> ("ok" | "fail" | "superseded", message). The poll's snapshot is never trusted
    for the edit: a tip moved meanwhile (another job or revision) is "superseded" and never overwritten (m7-orchharden1). Servbot has no
    conditional edit, so the window left is the one between this read and the edit. A timeout or other subprocess error is a "fail",
    never an escape from the polling loop: the edit may still have landed, which the next poll sees as the tip naming JOB."""
    live = sh.tip(tip)
    if not live:
        return "fail", f"`servbot tip show {tip}` gave nothing"
    if live.get("job") == p["job"] and live.get("rev") == p["rev"]:
        return "ok", "already attached"
    if p["src"] is None or live.get("job") != p["src"] or live.get("rev") != p["rev"]:
        return "superseded", f"the tip now names {live.get('job')} at {(live.get('rev') or '?')[:9]}"
    try:
        ok, msg = sh.set_job(tip, p["job"])
    except (OSError, subprocess.SubprocessError) as e:
        return "fail", f"{type(e).__name__}: {e}"
    return ("ok" if ok else "fail"), msg


def pending_of(rec):
    """The record's pending retest as {"job", "src", "rev"} (an old bare job id has no source: src and rev None), or None."""
    p = rec.get("pending")
    if not p:
        return None
    if isinstance(p, str):
        return {"job": p, "src": None, "rev": None}
    return p if isinstance(p, dict) and p.get("job") else None


def retest(sh, queue, dry_run=False, say=print):
    """NO VERDICT tip tests -> launched again (said with `say`, no event), or the event of the first tip past RETESTS (said once). -> event or
    None. A Servbot error is a quiet None (the next poll tries again)."""
    tips = sh.failed_tips(queue)
    if not tips:
        return None
    state = sh.load_retests()
    event = None
    for t in sorted(tips, key=lambda x: x.get("created") or 0):
        if not no_verdict(t):
            continue
        rec = state.setdefault(t["id"], {"jobs": [], "said": False})
        head = f"tip {t['id']} ({t['lane']} {t['rev'][:9]}) test {t['job']}"
        why = " ".join((t.get("test_result") or "").split())[:240]
        p = pending_of(rec)
        pend = p and p["job"]
        if p and p["src"] is None:                           # an old bare job id: its source is unknown, so it is never attached
            pj = (sh.job(pend) or {}).get("handle") or {}
            if t.get("job") == pend and (pj.get("args") or {}).get("rev") == t["rev"]:
                p = dict(p, rev=t["rev"])                    # the tip names it and it tested this revision: counted below
            else:
                rec.pop("pending")
                say(f"orch_automerge: {head}: the old pending retest {pend} names no source job, and the tip does not already name it"
                    " at its revision: dropped (not counted), this result is judged afresh")
                p = None
        if not p:
            rec.pop("pending", None)
        elif t.get("job") == pend and t.get("rev") == p["rev"]:   # attached meanwhile (and ended): count it, then judge this result
            rec["jobs"].append(pend)
            rec.pop("pending")
        elif t.get("job") != p["src"] or t.get("rev") != p["rev"]:
            rec.pop("pending")                               # the tip moved on to another job or revision: superseded, never attached
            say(f"orch_automerge: {head}: the pending retest {pend} replaced {p['src']} at {(p['rev'] or '?')[:9]}, but the tip now names"
                f" {t.get('job')} at {t['rev'][:9]}: dropped (not counted), this result is judged afresh")
        else:                                                # a launched retest not yet attached: attach it before launching another
            if dry_run:
                say(f"orch_automerge: dry run: would attach the pending retest {pend} to {head}")
                continue
            res, msg = attach(sh, t["id"], p)
            if res == "fail":
                say(f"orch_automerge: {head}: `servbot tip edit {t['id']} --job {pend}` failed again: {msg[:160]};"
                    " the next poll tries again (no new launch)")
                continue
            rec.pop("pending")
            if res == "superseded":
                say(f"orch_automerge: {head}: the pending retest {pend} was not attached: {msg}; dropped (not counted), the next poll"
                    " judges the tip's own job")
                continue
            rec["jobs"].append(pend)
            say(f"orch_automerge: retest {head}: attached the pending retest {pend} ({len(rec['jobs'])}/{RETESTS})")
            continue
        if len(rec["jobs"]) >= RETESTS:
            if not rec["said"] and event is None:
                rec["said"] = True
                event = f"AUTOMERGE {head}: NO VERDICT {RETESTS + 1} times, not tested again: {why}"
            continue
        j = sh.job(t["job"]) or {}
        h = j.get("handle") or {}
        jtype, args = h.get("type"), dict(h.get("args") or {})
        if not jtype or args.get("rev") != t["rev"]:
            say(f"orch_automerge: {head}: NO VERDICT, but its job names no type or another revision ({jtype}, {args.get('rev', '?')[:9]}): not retested")
            continue
        if dry_run:
            say(f"orch_automerge: dry run: would retest {head} ({why})")
            continue
        new, msg = sh.relaunch(queue, jtype, args)
        if not new:
            say(f"orch_automerge: {head}: NO VERDICT; the retest launch failed ({msg[:160]}); the next poll tries again")
            continue
        rec["pending"] = {"job": new, "src": t["job"], "rev": t["rev"]}
        sh.save_retests(state)                               # saved before the edit: a lost reply never leads to a second launch
        res, msg = attach(sh, t["id"], rec["pending"])       # checked against the live tip, not this poll's snapshot
        if res == "fail":                                    # counted only once attached; the next poll attaches it, launching nothing
            say(f"orch_automerge: retest {head}: NO VERDICT ({why}); launched {new}, but `servbot tip edit {t['id']} --job {new}`"
                f" failed: {msg[:160]}; kept as pending, the next poll attaches it")
            continue
        rec.pop("pending")
        if res == "superseded":                              # the tip moved during the launch: never overwritten, the retest is not counted
            say(f"orch_automerge: retest {head}: NO VERDICT ({why}); launched {new}, but {msg}: not attached, dropped (not counted)")
            continue
        rec["jobs"].append(new)
        say(f"orch_automerge: retest {head}: NO VERDICT ({why}); launched {new} ({len(rec['jobs'])}/{RETESTS})")
    if not dry_run:
        sh.save_retests(state)
    return event


def held_back(sh, tips, note=None, dry_run=False):
    """The ready TIPS minus those held after a CHECK FAILED merge at their current revision (m7-orchtool2: tip t243 was merged four
    times in six hours at one revision, each time the same failing test). A hold ends when the tip's revision changes; `note(text)`
    hears of each held tip once (stdout only: the orchestrator had the first failure's wake). A dry run filters the same way and
    persists nothing (m7-harden2, m7-orchtool2 review P2 #3): it holds no lock, so a save could overwrite a hold the running service
    recorded after the dry run read the map."""
    held = sh.load_held()
    reruns = sh.load_reruns() if held else {}
    changed = False
    out = []
    tree = None
    for t in tips:
        h = held.get(t.get("id"))
        if h is not None and "tree" in h and tree is None:
            tree = sh.tree_state()                           # read once per poll, only when a MERGE REFUSED hold is there
        if h is None:
            out.append(t)
        elif "tree" not in h and h.get("rev") == t.get("rev") and rerun_asks(reruns, t) > held_asks(h):
            held.pop(t["id"])                                # `--rerun` asked for another check of this revision (m7-splatrc1): under
            changed = True                                   # a fresh key, or the same one when its job had not ended (m7-splatrc1fix1)
            out.append(t)
            if note:
                n = rerun_count(reruns, t)
                note(f"orch_automerge: tip {t['id']} ({t.get('lane')} {(t.get('rev') or '?')[:9]}): rerun "
                     + (f"{n} requested; hold dropped" if n > int(h.get("rerun") or 0) else "requested; hold dropped (same key: reattach)"))
        elif h.get("rev") != t.get("rev") or ("tree" in h and (h["tree"] is None or tree is None or h["tree"] != tree)):
            held.pop(t["id"])                                # a new revision, or master's tree changed after a refusal: merged again
            changed = True
            out.append(t)
        elif not h.get("said"):
            h["said"] = changed = True
            if note:
                note(f"orch_automerge: tip {t['id']} ({t.get('lane')} {(t.get('rev') or '?')[:9]}) is held: "
                     + ("git refused its merge on master's tree; not merged again until its revision or master's tree changes"
                        if "tree" in h else "its merge said CHECK FAILED at this revision; not merged again until its revision changes")
                     + (f": {h['why']}" if h.get("why") else ""))
    if changed and not dry_run:
        sh.save_held(held)
    return out


TIP_OPEN_STATES = ("open",)
TIP_CLOSED_STATES = ("merged", "dropped", "superseded")
TIP_READY_STATUSES = ("ready",)


def live_tip_check(sh, t):
    """Re-read tip T from Servbot directly before starting a merge -> ("ok", None) | ("skip", why) | ("unreadable", why).
    Not open (dropped/merged/superseded), not ready, or moved to another revision -> "skip".
    Servbot silent, error, malformed record, wrong id, unknown state or missing rev -> "unreadable" (not merged in this poll; retried
    next poll)."""
    live = sh.tip(t["id"])
    if not isinstance(live, dict) or live.get("id") != t["id"]:
        return "unreadable", f"could not read live tip {t['id']}"
    state = live.get("state", "open")
    if state in TIP_CLOSED_STATES:
        return "skip", f"state is {state}"
    if state not in TIP_OPEN_STATES:
        return "unreadable", f"unknown state {state!r}"
    status = live.get("status", "ready")
    if status not in TIP_READY_STATUSES:
        return "skip", f"status is {status}"
    rev = live.get("rev")
    if not isinstance(rev, str) or not rev:
        return "unreadable", f"missing revision for tip {t['id']}"
    if rev != t["rev"]:
        return "skip", f"revision moved from {t['rev'][:9]} to {rev[:9]}"
    return "ok", None


def step(sh, queue, merge_cmd, dry_run=False, say=None, note=None, busy=None):
    """One look -> (the event line, the lines for the log), or None when there is nothing to do. A running gate is "not now", like an
    open merge; `say(N)` hears of it. mergetip.sh's other exit 3 (another mergetip.sh runs, or a merge is open: m7-mergeguard1) is
    "not now" too; `busy(WHY)` hears of it. A tip held after a CHECK FAILED merge at its revision is passed over (`held_back`)."""
    if sh.merge_open():
        return None
    gate = sh.gate_running()
    if gate is not None:
        if say:
            say(gate)
        return None
    tips = sh.ready_tips(queue)
    if tips is None:  # unreadable ready list: retain the previous notification state
        return None
    untitled = sh.load_untitled()
    current = {t["id"]: [t.get("lane"), t.get("rev"), t.get("state", "open"), t.get("status", "ready"), t.get("title") or ""] for t in tips}
    kept = {k: v for k, v in untitled.items() if current.get(k) == v}
    if kept != untitled and not dry_run:
        sh.save_untitled(kept)
    untitled = kept
    if not tips:
        return None
    tips = held_back(sh, tips, note, dry_run)
    if not tips:
        return None
    tips = sorted(tips, key=lambda x: x.get("created") or 0)
    pre = []
    if (tips[0].get("title") or "").strip():
        try:
            on, cap = sh.batch_config()
        except ValueError as e:
            on, cap = False, 0
            if note:
                note(f"orch_automerge: batch mode off this poll: {str(e)[:200]}")
        if on:
            failed = sh.load_batch_failed()
            live = {x["id"]: x["rev"] for x in tips}
            kept = {k: v for k, v in failed.items() if live.get(k) == v}
            if kept != failed and not dry_run:
                sh.save_batch_failed(kept)                   # a merged or moved tip may be batched again
            while tips:
                batch, contained = pick_batch(sh, tips, cap)
                if not batch:
                    break
                skip_ids = set()
                for bt in batch:
                    verdict, why = live_tip_check(sh, bt)
                    if verdict == "unreadable":
                        if note:
                            note(f"orch_automerge: tip {bt['id']} ({bt['lane']} {bt['rev'][:9]}) unreadable ({why}); not merging in this poll")
                        return None
                    if verdict == "skip":
                        if note:
                            note(f"orch_automerge: skipping tip {bt['id']} ({bt['lane']} {bt['rev'][:9]}): {why}")
                        skip_ids.add(bt["id"])
                if skip_ids:
                    tips = [x for x in tips if x["id"] not in skip_ids]
                    continue
                live_contained = []
                for ct, holder in contained:
                    verdict, why = live_tip_check(sh, ct)
                    if verdict == "ok":
                        live_contained.append((ct, holder))
                    elif note:
                        tag = "skipping" if verdict == "skip" else "unreadable"
                        note(f"orch_automerge: {tag} contained tip {ct['id']} ({ct['lane']} {ct['rev'][:9]}): {why}")
                res, event, lines = batch_step(sh, batch, live_contained, merge_cmd, dry_run, say, busy)
                if res == "notnow":
                    return None
                if res == "merged":
                    return event, lines
                if note:
                    note(lines[0])
                pre = lines                                  # red: today's one-tip path for the oldest, in this poll
                break
    reruns = sh.load_reruns()
    for t in tips:
        lane, rev, title = t["lane"], t["rev"], (t.get("title") or "").strip()
        if not title:
            signature = current[t["id"]]
            if untitled.get(t["id"]) == signature:
                return None
            # The ready-list snapshot may be stale. A title/state/revision edit suppresses this event.
            live = sh.tip(t["id"])
            if (live is None or live.get("state", "open") != "open" or live.get("status", "ready") != "ready"
                    or [live.get("lane"), live.get("rev"), live.get("state", "open"), live.get("status", "ready"), live.get("title") or ""] != signature):
                return None
            untitled[t["id"]] = signature
            if not dry_run:
                sh.save_untitled(untitled)
            return f"AUTOMERGE tip {t['id']} ({lane} {rev[:9]}) is ready but has no title: servbot tip edit {t['id']} --title TEXT", []
        verdict, why = live_tip_check(sh, t)
        if verdict == "unreadable":
            if note:
                note(f"orch_automerge: tip {t['id']} ({lane} {rev[:9]}) unreadable ({why}); not merging in this poll")
            return None
        if verdict == "skip":
            if note:
                note(f"orch_automerge: skipping tip {t['id']} ({lane} {rev[:9]}): {why}")
            continue
        rerun, asks = rerun_count(reruns, t), rerun_asks(reruns, t)
        env = [f"MML_ORCH_MJS_RERUN={rerun}"] if rerun else []
        if asks and reruns[t["id"]].get("parts"):
            env.append("MML_ORCH_PART_RERUN=" + ",".join(reruns[t["id"]]["parts"]))
        argv = (["env", *env] if env else []) + shlex.split(merge_cmd) + [lane, rev, title]
        if dry_run:
            return f"AUTOMERGE dry run: would merge {lane} {rev} (tip {t['id']}) with: {shlex.join(argv)[:300]}", []
        rc, output = sh.merge(argv)
        if rc == MJS_DEFERRED:
            return None
        if rc == GATE_REFUSED:                               # a gate won the race after the probe: not now; the next poll retries the tip
            m = re.search(r"mergetip\.sh: gate (\S+) is running", output)
            b = BUSY_RE.search(output)
            if b and not m:                                  # another mergetip.sh runs, or a merge opened after the probe (m7-mergeguard1)
                if busy:
                    busy(b.group(1))
            elif say:
                say(m.group(1) if m else (sh.gate_running() or "?"))
            return None
        tail = [x for x in output.splitlines() if x.strip()][-6:]
        if rc != 0:
            why = CHECK_FAILED_RE.search(output) or REFUSED_RE.search(output)
            if why and not dry_run:                          # the same revision would fail the same check: hold it until it moves
                held = sh.load_held()                        # (a refusal: until it moves or master's tree changes; m7-mergefail1)
                line = output[why.start():].split("\n", 1)[0].strip()
                held[t["id"]] = {"rev": rev, "said": False, "lane": lane, "why": line[:400], "since": time.time()}
                if rerun:
                    held[t["id"]]["rerun"] = rerun           # the rerun that failed: only a later --rerun drops this hold
                if asks:
                    held[t["id"]]["asks"] = asks             # the requests seen so far (m7-splatrc1fix1)
                job = ([None] + list(HELD_JOB_RE.finditer(line)))[-1]
                if job:                                      # the MJS job (and key) behind it: --rerun asks MJS whether it ended
                    held[t["id"]]["job"] = job.group(1)
                    if job.group(2):
                        held[t["id"]]["key"] = job.group(2)
                if why.re is REFUSED_RE:
                    held[t["id"]]["tree"] = sh.tree_state()
                sh.save_held(held)
            return f"AUTOMERGE merge FAILED {lane} {rev} (tip {t['id']}): {tail[-1][:200] if tail else f'exit {rc}'}", pre + tail
        sha = sh.head()
        ok, err = sh.mark_merged(t["id"], sha)
        contained = re.search(r"^tip ([0-9a-f]{40}) already in " + re.escape(integration_branch()) + r" at [0-9a-f]+: no checks$", output, re.M)
        if contained and contained.group(1).startswith(rev.lower()):
            outcome = "marked merged, no checks" if ok else f"no checks; but `servbot tip merged {t['id']}` failed: {err[:160]}"
            return f"AUTOMERGE tip {t['id']} already in {integration_branch()} at {sha}: {outcome}" + push_after_merge(sh, sha), pre + tail
        return (f"AUTOMERGE merged {lane} {rev} (tip {t['id']}) as {sha}" + ("" if ok else f"; but `servbot tip merged {t['id']}` failed: {err[:160]}")
                + push_after_merge(sh, sha)), pre + tail
    return None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--poll", type=int, default=120)
    ap.add_argument("--merge", default="bash tools/orch/mergetip.sh", help="the merge command; LANE REV TITLE are added")
    ap.add_argument("--once", action="store_true")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--rerun", metavar="TIP", help="drop TIP's CHECK FAILED hold at the next poll and check its merge under a new MJS key "
                    "(m7-splatrc1); runs beside the service, merges nothing itself")
    a = ap.parse_args(argv)
    if a.rerun:
        return request_rerun(a.rerun)
    orch = ROOT / ".team/orch"
    orch.mkdir(parents=True, exist_ok=True)
    if not a.dry_run:
        lock = open(orch / "automerge.lock", "a+")
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            print("orch_automerge: another automerge is running (.team/orch/automerge.lock); not starting a second one")
            return 4
    sh = Shell()
    told = set()

    def say(gate):
        if gate not in told:                                 # once per gate, on stdout only (an am log would wake the orchestrator)
            told.add(gate)
            print(f"orch_automerge: waiting for gate {gate} (.team/orch/gate.lock is held); no merge until it ends", flush=True)

    def busy(why):
        if why not in told:                                  # once per reason, on stdout only, like the gate line
            told.add(why)
            print(f"orch_automerge: mergetip.sh refused: {why}; no merge until it is free (the tip stays ready)", flush=True)

    while True:
        ev = retest(sh, a.queue, a.dry_run, say=lambda m: print(m, flush=True))
        got = (ev, []) if ev else step(sh, a.queue, a.merge, a.dry_run, say, note=lambda m: print(m, flush=True), busy=busy)
        if got:
            event, tail = got
            print(event)
            if not a.dry_run:
                (orch / f"am-{time.strftime('%m%d-%H%M')}.log").write_text("\n".join(tail + [event]) + "\n")
            return 0
        if a.once:
            return 3
        time.sleep(a.poll)


if __name__ == "__main__":
    sys.exit(main())
