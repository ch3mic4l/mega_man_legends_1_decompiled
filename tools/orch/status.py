#!/usr/bin/env python3
"""One status digest for the orchestrator (m7-slorch1; sesslog 2026-12-07 item 4).

Replaces the hand sweep a fresh orchestrator session ran (`servbot ls | head -80`, a loop of `herdr agent get`,
`servbot tip ls`, `mjs` status, pane reads: about 22k tokens) with one call of about 2 KB:

  gate      last pushed gate from .team/orch/merge.log, merges since it not yet pushed, the next gate number
  tips      open tips with their status and why
  tasks     running / parked / ready / queued rows per coder type (model) and role; failed in the last 24 h
  panes     every mml-coder*/mml-reviewer* pane: its running task, or idle; the Herdr state where it disagrees
  wakes     unread events of the wake and automerge queues (read only: never drains them; wakeread.py does)
  mjs       active MJS jobs of open tasks (matched by the task's name in the job's name or key), and the count of others

Read-only: it runs `servbot ls --json`, `servbot tip ls --json`, `herdr agent list` and `mjs ls --active --json` and reads
files. A source that fails or does not parse prints `unavailable: ...` / `unparsed: ...`, never a figure. Tests feed each
source from a file (`--tasks-json`, `--tips-json`, `--herdr-json`, `--mjs-json`, `--orch DIR`, `--now EPOCH`).
"""
import argparse
from collections import Counter, defaultdict
from datetime import datetime
import json
from pathlib import Path
import re
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
OPEN = ("running", "parked", "ready", "queued")
PANE = re.compile(r"^mml-(coder|reviewer)\d*$")
GATE = re.compile(r"\bPUSHED\s+(\S+)\s+([0-9a-f]{7,40})\s+gate\s+(\d+)\b")
MERGED = re.compile(r"\bmerged\s+(\S+)\s+([0-9a-f]{7,40})\s+as\s+([0-9a-f]{7,40})")
STEM = re.compile(r"^mml-(?:m7-)?(.+?)-r\d+(?:-review)?$")


def main_checkout():
    """The main checkout (parent of git's common dir): `.team/orch` lives there, also when run from a lane worktree."""
    try:
        out = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], cwd=ROOT,
                             capture_output=True, text=True, check=True).stdout.strip()
        return Path(out).parent
    except (OSError, subprocess.CalledProcessError):
        return ROOT


def source(path, cmd, timeout=60):
    """(data, None) from a JSON file or a command's JSON output, else (None, why)."""
    try:
        if path:
            text = Path(path).read_text(encoding="utf-8")
        else:
            run = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
            if run.returncode:
                return None, f"unavailable: `{' '.join(cmd)}` exit {run.returncode}: {(run.stderr or run.stdout).strip()[:120]}"
            text = run.stdout
    except (OSError, subprocess.TimeoutExpired) as e:
        return None, f"unavailable: {path or ' '.join(cmd)}: {e}"
    try:
        return json.loads(text), None
    except json.JSONDecodeError:
        return None, f"unparsed: {path or ' '.join(cmd)} is not JSON"


def age(now, t):
    if not isinstance(t, (int, float)):
        return "?"
    m = max(0, int(now - t)) // 60
    return f"{m}m" if m < 120 else f"{m // 60}h{m % 60:02d}"


def short(tid):
    return tid[len("mml-"):] if tid.startswith("mml-") else tid


def gate_lines(orch):
    path = orch / "merge.log"
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except OSError as e:
        return [f"gate: unavailable: {path}: {e.strerror}"]
    last, since = None, []
    for line in lines:
        m = GATE.search(line)
        if m:
            last, since = (int(m.group(3)), m.group(2)[:10], line[:16]), []
            continue
        m = MERGED.search(line)
        if m:
            since.append(f"{m.group(1)} as {m.group(3)[:10]}")
    if not last:
        return [f"gate: unparsed: no 'PUSHED ... gate N' line in {path}"]
    out = [f"gate: last pushed {last[0]} ({last[1]}, {last[2]}); next gate {last[0] + 1}"]
    if since:
        out.append(f"  merged since, not pushed: {', '.join(since)}")
    return out


def tip_lines(tips, err, now):
    if err:
        return [f"tips: {err}"]
    if not isinstance(tips, list):
        return ["tips: unparsed: not a list"]
    out = [f"tips open: {len(tips)}"]
    for t in tips:
        tasks = ",".join(short(x) for x in t.get("tasks") or [])
        out.append(f"  {t.get('id')} {t.get('lane')} {t.get('status', '?')} {age(now, t.get('created'))}: "
                   f"{t.get('why') or '-'} [{tasks}] {t.get('rev', '')[:10]}")
    return out


def task_lines(tasks, err, now):
    if err:
        return [f"tasks: {err}"], {}
    if not isinstance(tasks, list):
        return ["tasks: unparsed: not a list"], {}
    counts = defaultdict(Counter)
    running = {}
    failed = []
    for t in tasks:
        state = t.get("state")
        key = (t.get("model") or "?", t.get("role") or "?")
        if state in OPEN:
            counts[key][state] += 1
        if state == "running" and t.get("pane"):
            running[t["pane"]] = t
        if state == "failed" and isinstance(t.get("finished"), (int, float)) and now - t["finished"] < 86400:
            failed.append(short(t.get("id", "?")))
    out = ["tasks (running/parked/ready/queued) per coder type and role:"]
    for (model, role), c in sorted(counts.items()):
        out.append(f"  {model:<18} {role:<6} {c['running']}/{c['parked']}/{c['ready']}/{c['queued']}")
    if not counts:
        out.append("  none open")
    parked = [t for t in tasks if t.get("state") == "parked"]
    for t in parked:
        out.append(f"  parked: {short(t['id'])} {age(now, t.get('started'))}")
    if failed:
        out.append(f"  failed in the last 24 h: {', '.join(failed)}")
    return out, running


def pane_lines(agents, err, running, now):
    if err:
        return [f"panes: {err}"]
    try:
        rows = agents["result"]["agents"] if isinstance(agents, dict) else agents
        panes = sorted((a for a in rows if PANE.match(a.get("name") or "")), key=lambda a: a["name"])
    except (KeyError, TypeError):
        return ["panes: unparsed: no result.agents list"]
    idle, busy = [], []
    for a in panes:
        name, status = a["name"], a.get("agent_status", "?")
        t = running.get(name)
        if t:
            note = "" if status == "working" else f", herdr {status}"
            busy.append(f"{name} {short(t['id'])} ({t.get('model')}, {age(now, t.get('started'))}{note})")
        else:
            note = "" if status != "working" else ", herdr working"
            idle.append(f"{name} ({a.get('agent', '?')}{note})")
    return ([f"panes busy {len(busy)}:"] + [f"  {b}" for b in busy]
            + [f"panes idle {len(idle)}: " + (", ".join(idle) or "-")])


def wake_kind(event):
    """FINISHED / AUTOMERGE / TIP READY / ... from a queued `[date, text]` event (wakeread.py's format), else `other`."""
    text = event[1] if isinstance(event, list) and len(event) == 2 else ""
    first = str(text).splitlines()[0] if str(text).strip() else ""
    m = re.search(r"wake:\s*([A-Z][A-Z ]*[A-Z])\b", first) or re.search(r"\b([A-Z]{4,}(?: [A-Z]{4,})?)\b", first)
    return m.group(1) if m else "other"


def wake_lines(orch):
    parts = []
    for name in ("wake", "automerge"):
        path = orch / f"{name}-unread.json"
        try:
            state = json.loads(path.read_text(encoding="utf-8"))
            events = state.get("events") or []
        except FileNotFoundError:
            parts.append(f"{name} 0 (no queue file)")
            continue
        except (OSError, json.JSONDecodeError, AttributeError):
            parts.append(f"{name} unparsed")
            continue
        kinds = Counter(wake_kind(e) for e in events)
        detail = ", ".join(f"{k} {n}" for k, n in sorted(kinds.items()))
        parts.append(f"{name} {len(events)}" + (f" ({detail})" if detail else "")
                     + (f", dropped {state['dropped']}" if state.get("dropped") else ""))
    return ["wakes unread: " + "; ".join(parts) + "  (read with tools/orch/wakeread.py [--name automerge])"]


def mjs_lines(jobs, err, tasks, now):
    if err:
        return [f"mjs: {err}"]
    if not isinstance(jobs, list):
        return ["mjs: unparsed: not a list"]
    stems = {}
    for t in tasks if isinstance(tasks, list) else []:
        m = STEM.match(t.get("id") or "")
        if t.get("state") in OPEN and m:
            stems.setdefault(m.group(1), short(t["id"]))
    pats = {s: re.compile(rf"(?:^|[-_/]){re.escape(s)}(?:[-_/.]|$)") for s in stems}
    mine, other = [], 0
    for j in jobs:
        if not j.get("active", j.get("state") in ("queued", "running", "starting")):
            continue
        text = f"{j.get('name') or ''} {j.get('key') or ''}"
        hit = [stems[s] for s, p in pats.items() if any(p.search(w) for w in text.split())]
        if hit:
            mine.append(f"  {j.get('id')} {j.get('state')} {age(now, j.get('started') or j.get('submitted'))} "
                        f"{j.get('name')} -> {','.join(sorted(set(hit)))}")
        else:
            other += 1
    return [f"mjs active jobs of open tasks: {len(mine)} (other active jobs: {other})"] + mine


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--orch", type=Path, help="the .team/orch folder (default: the main checkout's)")
    ap.add_argument("--tasks-json", help="`servbot ls --json` output instead of running it")
    ap.add_argument("--tips-json", help="`servbot tip ls --json` output instead of running it")
    ap.add_argument("--herdr-json", help="`herdr agent list` output instead of running it")
    ap.add_argument("--mjs-json", help="`mjs ls --active --json` output instead of running it")
    ap.add_argument("--now", type=float, help="the time ages are computed against (epoch seconds; default now)")
    args = ap.parse_args()
    now = args.now if args.now is not None else time.time()
    orch = args.orch or main_checkout() / ".team/orch"
    tasks, terr = source(args.tasks_json, ["servbot", "ls", "--json"])
    tips, perr = source(args.tips_json, ["servbot", "tip", "ls", "--json"])
    agents, herr = source(args.herdr_json, ["herdr", "agent", "list"])
    jobs, jerr = source(args.mjs_json, ["mjs", "ls", "--active", "--json"])
    out = [f"status {datetime.fromtimestamp(now).strftime('%Y-%m-%d %H:%M')} (tools/orch/status.py)"]
    out += gate_lines(orch)
    out += tip_lines(tips, perr, now)
    tlines, running = task_lines(tasks, terr, now)
    out += tlines
    out += pane_lines(agents, herr, running, now)
    out += wake_lines(orch)
    out += mjs_lines(jobs, jerr, tasks, now)
    print("\n".join(out))


if __name__ == "__main__":
    main()
