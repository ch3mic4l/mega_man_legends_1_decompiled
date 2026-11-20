#!/usr/bin/env python3
"""Merge the lane tips Servbot calls ready (zero tokens): the tip-based successor of `tools/orch/automerge.sh` and its
`pending-merges.txt`.

  .venv/bin/python tools/orch_automerge.py [--queue mml] [--poll 120] [--merge 'bash tools/orch/mergetip.sh'] [--once] [--dry-run]

Start it with `run_in_background`, as automerge.sh was. Every --poll seconds it asks `servbot tip ls --status ready` (a tip is ready when
its test job passed and the latest review of each of its tasks approves; nobody keeps a list). For the oldest ready tip it runs the merge
command with three more words, LANE REV TITLE (mergetip.sh's arguments: it merges, runs `make check`, `make pc-check` and `make pc`
on the merged tree and commits). Then it says what happened and exits, so the orchestrator wakes (tools/orch_wake.py sees the log):

  AUTOMERGE merged LANE REV (tip ID) as SHA         the merge command exited 0; the tip is closed with `servbot tip merged ID --as SHA`
  AUTOMERGE merge FAILED LANE REV (tip ID): ...     it exited non-zero (a conflict left open, a failed check); the tip stays open
                                                    (exit 3 is not a failure: a gate took the lock after the probe; m7-gatelock1fix)
  AUTOMERGE tip ID (LANE REV) is ready but has no title   a merge message needs one: `servbot tip edit ID --title TEXT`

The line goes to stdout and, with the merge command's last lines, to `.team/orch/am-MMDD-HHMM.log`. It does nothing while
`.git/MERGE_HEAD` exists (a merge is open) or while a gate runs (`tools/orch/gate.sh` holds `.team/orch/gate.lock`; m7-gatelock1,
2026-11-17): it keeps polling and says once on stdout `orch_automerge: waiting for gate N (...)`, not in an am log, so nobody wakes.
A gate that takes its lock between the probe and the merge makes mergetip.sh refuse with exit 3 (nothing touched): that is the same
"not now" (the waiting line, the tip stays ready, the next poll retries it), never `merge FAILED`. One instance at a time (`.team/orch/automerge.lock`; a second exits 4). --once looks once
(exit 3 when no tip is ready); --dry-run says what it would merge and merges nothing. Tests: tests/test_orch_automerge.py.
"""
import argparse
import fcntl
import json
import os
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

from orch_gatelock import gate_running

ROOT = Path(__file__).resolve().parents[1]
GATE_REFUSED = 3                                            # mergetip.sh's exit when a gate holds .team/orch/gate.lock (nothing touched)


class Shell:
    """Servbot, git and the merge command (the tests pass a fake)."""

    def __init__(self, root=ROOT):
        self.root = Path(root)

    def ready_tips(self, queue):
        try:
            r = subprocess.run(["servbot", "tip", "ls", "--queue", queue, "--status", "ready", "--json"], capture_output=True, text=True, timeout=60)
            return json.loads(r.stdout) if r.returncode == 0 else None
        except (OSError, subprocess.SubprocessError, ValueError):
            return None

    def mark_merged(self, tip, sha):
        r = subprocess.run(["servbot", "tip", "merged", tip, "--as", sha], capture_output=True, text=True, timeout=60)
        return r.returncode == 0, (r.stderr or r.stdout).strip()

    def merge(self, argv):
        r = subprocess.run(argv, cwd=self.root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        return r.returncode, r.stdout

    def head(self):
        return subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=self.root, capture_output=True, text=True).stdout.strip()

    def merge_open(self):
        return (self.root / ".git/MERGE_HEAD").exists()

    def gate_running(self):
        return gate_running(self.root)


def step(sh, queue, merge_cmd, dry_run=False, say=None):
    """One look -> (the event line, the lines for the log), or None when there is nothing to do. A running gate is "not now", like an
    open merge; `say(N)` hears of it."""
    if sh.merge_open():
        return None
    gate = sh.gate_running()
    if gate is not None:
        if say:
            say(gate)
        return None
    tips = sh.ready_tips(queue)
    if not tips:
        return None
    t = sorted(tips, key=lambda x: x.get("created") or 0)[0]
    lane, rev, title = t["lane"], t["rev"], (t.get("title") or "").strip()
    if not title:
        return f"AUTOMERGE tip {t['id']} ({lane} {rev[:9]}) is ready but has no title: servbot tip edit {t['id']} --title TEXT", []
    argv = shlex.split(merge_cmd) + [lane, rev, title]
    if dry_run:
        return f"AUTOMERGE dry run: would merge {lane} {rev} (tip {t['id']}) with: {shlex.join(argv)[:300]}", []
    rc, output = sh.merge(argv)
    if rc == GATE_REFUSED:                                   # a gate won the race after the probe: not now; the next poll retries the tip
        m = re.search(r"mergetip\.sh: gate (\S+) is running", output)
        if say:
            say(m.group(1) if m else (sh.gate_running() or "?"))
        return None
    tail = [x for x in output.splitlines() if x.strip()][-6:]
    if rc != 0:
        return f"AUTOMERGE merge FAILED {lane} {rev} (tip {t['id']}): {tail[-1][:200] if tail else f'exit {rc}'}", tail
    sha = sh.head()
    ok, err = sh.mark_merged(t["id"], sha)
    return f"AUTOMERGE merged {lane} {rev} (tip {t['id']}) as {sha}" + ("" if ok else f"; but `servbot tip merged {t['id']}` failed: {err[:160]}"), tail


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--poll", type=int, default=120)
    ap.add_argument("--merge", default="bash tools/orch/mergetip.sh", help="the merge command; LANE REV TITLE are added")
    ap.add_argument("--once", action="store_true")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args(argv)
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

    while True:
        got = step(sh, a.queue, a.merge, a.dry_run, say)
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
