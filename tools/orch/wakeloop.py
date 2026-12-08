#!/usr/bin/env python3
"""Run an orchestrator watcher again and again as a systemd user service, and wake the orchestrator pane only when it is idle.

  .venv/bin/python tools/orch/wakeloop.py --name wake [--pane mml-orchestrator] [--runs N] -- CMD ARG...

The units in tools/orch/systemd/ run it: mml-orch-wake (tools/orch_wake.py, --pane mml-orchestrator) and mml-orch-automerge
(tools/orch_automerge.py, no --pane: it writes its own `.team/orch/am-MMDD-HHMM.log`, and orch_wake's AUTOMERGE event wakes the pane
through the first unit, so the orchestrator is prompted once, and only when idle). Task m7-loopfix1, speedup 2026-11-17 item 8:
the wake no longer depends on the orchestrator re-arming it at the end of each turn. Each round runs CMD in the repo root and waits for it to exit:
  exit 0       an event. Its stdout goes to the unread queue and `.team/orch/NAME-latest.md` (replaced each time).
               With --pane, the prompt shows the first line and the command to drain the unread queue.
  exit 3       nothing to report (a --once run); the next round starts after --pause seconds.
  exit 4       another instance holds the command's lock (the orchestrator started its own `orch_wake.py`): retried after --busy-wait.
  other        logged with the command's last lines; retried after --busy-wait.
The prompt is sent only while the pane's agent is `idle` or `done` (never into a running turn), and it must start a turn (status
`working`/`blocked`, or its state counter moves) within --took seconds, else it is sent once more; the pane is waited for at most
--wake-timeout seconds, then the wake is logged as undelivered (the text file is still there) and the loop goes on. This is the
pattern of the mjs skill's mjswake.py --wake (/home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/; it replaced the deleted farm
skill's farmwake.py), with its limit: **a pane whose agent waits on its own background shell
reports `working`, so it looks busy** and is not prompted until that shell ends. The orchestrator therefore leaves no background
shell running while the service watches for it (it no longer needs its own `orch_wake.py` run: the service holds the lock).
**The user's half-typed line is never overwritten** (m7-sluser1; session-log review 2026-12-07 item 8: 5 wakes were typed into the line the
user was writing): before each prompt the pane's visible screen is read with its styling (`herdr agent read PANE --source visible
--lines 60 --format ansi`); while Claude Code's input box at the bottom (a rule line, the `❯` line, a rule line: the parsing of
tools/session_cycle.py) holds anything but nothing or its dim built-in placeholder, the wake is held like a busy pane (one log line
`input line not empty: wake held`, polled every --poll seconds, within --wake-timeout). A box of more than one line is typed text too.
A screen that cannot be read, or shows no input box, holds nothing (the idle state alone decides, as before).

The loop's own lines (one per round, timestamped) go to stdout, which systemd keeps in the journal (`journalctl --user -u UNIT`).
Test hooks: $WAKELOOP_HERDR (default `herdr`). --runs N stops after N rounds (tests). Tests: tests/test_orch_wakeloop.py.
"""
import argparse
import json
import shlex
import subprocess
import sys
import os
import time
from pathlib import Path

from wakeread import append_event, unread_count

ROOT = Path(__file__).resolve().parents[2]
HERDR = os.environ.get("WAKELOOP_HERDR", "herdr")
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # tools/: the input-box parsing of session_cycle.py
from session_cycle import SGR, _typed_after_prompt, is_rule  # noqa: E402


def log(msg):
    print(f"{time.strftime('%Y-%m-%d %H:%M:%S')} wakeloop: {msg}", flush=True)


def agent_info(pane):
    try:
        p = subprocess.run([HERDR, "agent", "get", pane], capture_output=True, text=True, timeout=30)
        rec = json.loads(p.stdout)["result"]["agent"] if p.returncode == 0 else None
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, TypeError):
        return None
    return rec if isinstance(rec, dict) else None


def input_pending(ansi):
    """True when the screen's last input box (rule, `❯` line(s), rule) holds typed text; False when it holds nothing or only the dim
    built-in placeholder, and when no box is seen (nothing to protect)."""
    raw = [ln.rstrip("\r") for ln in (ansi or "").split("\n")]
    plain = [SGR.sub("", ln).replace("\xa0", " ").rstrip() for ln in raw]
    rules = [i for i, ln in enumerate(plain) if is_rule(ln)]
    if len(rules) < 2:
        return False
    body = [i for i in range(rules[-2] + 1, rules[-1]) if plain[i].strip()]  # the last two rule lines: the box, if any
    if not body or not plain[body[0]].startswith("❯"):
        return False
    return len(body) > 1 or _typed_after_prompt(raw[body[0]]) is not None


def screen_input(pane):
    """True when the pane's input line holds typed text; False when it does not, or the screen cannot be read."""
    try:
        p = subprocess.run([HERDR, "agent", "read", pane, "--source", "visible", "--lines", "60", "--format", "ansi"],
                           capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.SubprocessError):
        return False
    return p.returncode == 0 and input_pending(p.stdout)


def wake(pane, name, first, orch, timeout, poll, took, sleep=time.sleep, now=time.time):
    """Prompt `pane` once its agent is idle/done -> True when the prompt started a turn."""
    deadline = now() + timeout
    reader = "tools/orch/wakeread.py"
    if name != "wake":
        reader += f" --name {shlex.quote(name)}"
    held = False
    for attempt in (1, 2):
        while True:
            rec = agent_info(pane)
            status = rec.get("agent_status") if rec else None
            if status in ("idle", "done"):
                if not screen_input(pane):
                    break
                if not held:
                    held = True
                    log(f"{pane}: input line not empty: wake held")
                status = f"{status}, input line not empty"
            if now() > deadline:
                log(f"{pane} not idle within {timeout:.0f} s (last status {status}): wake undelivered")
                return False
            sleep(poll)
        seq = rec.get("state_change_seq")
        unread = unread_count(orch, name)
        if not unread:
            log(f"{name} queue already drained")
            return False
        message = f"wakeloop {name}: {first} ({unread} unread: {reader})"
        try:
            p = subprocess.run([HERDR, "agent", "prompt", pane, message], capture_output=True, text=True, timeout=30)
            ok = p.returncode == 0
        except (OSError, subprocess.SubprocessError):
            ok = False
        if ok:
            end = now() + took
            while now() < end:
                sleep(min(poll, 2))
                cur = agent_info(pane)
                if cur and (cur.get("agent_status") in ("working", "blocked") or
                            (isinstance(seq, int) and cur.get("state_change_seq") not in (None, seq))):
                    log(f"woke {pane} (prompt {attempt})")
                    return True
            log(f"prompt {attempt} to {pane} started no turn within {took:.0f} s")
        else:
            log(f"prompt {attempt} to {pane} refused")
    return False


def main(argv=None, root=ROOT, sleep=time.sleep):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--name", required=True, help="NAME of .team/orch/NAME-latest.md and of the prompt")
    ap.add_argument("--pane", help="the herdr pane or agent name to prompt on an event (none: write the file only)")
    ap.add_argument("--pause", type=float, default=5, help="seconds between rounds after exit 0 or 3")
    ap.add_argument("--busy-wait", type=float, default=300, help="seconds before a retry after exit 4 or an error")
    ap.add_argument("--wake-timeout", type=float, default=4 * 3600, help="seconds to wait for the pane to be idle")
    ap.add_argument("--poll", type=float, default=10)
    ap.add_argument("--took", type=float, default=20)
    ap.add_argument("--runs", type=int, default=0, help="stop after N rounds (0: never)")
    ap.add_argument("cmd", nargs=argparse.REMAINDER)
    a = ap.parse_args(argv)
    cmd = a.cmd[1:] if a.cmd[:1] == ["--"] else a.cmd
    if not cmd:
        ap.error("no command after --")
    orch = Path(root) / ".team/orch"
    orch.mkdir(parents=True, exist_ok=True)
    rounds = 0
    while not a.runs or rounds < a.runs:
        rounds += 1
        try:
            p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
            rc, out, err = p.returncode, p.stdout, p.stderr
        except OSError as e:
            rc, out, err = 127, "", str(e)
        if rc == 0 and out.strip():
            text = out if out.endswith("\n") else out + "\n"
            append_event(orch, a.name, text)
            latest = orch / f"{a.name}-latest.md"
            latest.write_text(text)
            first = next(x for x in out.splitlines() if x.strip())[:200]
            log(f"event: {first}")
            if a.pane:
                wake(a.pane, a.name, first, orch, a.wake_timeout, a.poll, a.took, sleep)
            sleep(a.pause)
        elif rc in (0, 3):
            sleep(a.pause)
        else:
            tail = " | ".join((out + err).strip().splitlines()[-3:])
            log(f"{' '.join(cmd)} exit {rc}" + (" (another instance holds the lock)" if rc == 4 else f": {tail[:300]}" if tail else "")
                + f"; retry in {a.busy_wait:.0f} s")
            sleep(a.busy_wait)
    return 0


if __name__ == "__main__":
    sys.exit(main())
