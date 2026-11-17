#!/usr/bin/env python3
"""tools/orch/retro_queue.py: queue the daily flow retro (task retro1).

Runs `tools/flowreport.py` (so the figures are fresh), lists the window's finished reviews that asked for changes, finds the previous retro
report and adds ONE Servbot task from the `retro` template to a Codex reviewer pane. It never prompts an agent itself and writes no file but
what `flowreport.py` writes. Idempotent: a task `QUEUE-retro-DATE` in any state is left alone.

    .venv/bin/python tools/orch/retro_queue.py [--queue mml] [--date YYYY-MM-DD] [--window-hours 24] [--dry-run]

--dry-run runs the flow report with its own --dry-run (nothing written or sent), prints the `servbot add` command and adds nothing.
--now EPOCH replaces the clock (the window's end), --repo / --notify-agent are as in flowreport.py.
Exit 0 added, already there or dry run; 2 an error (one line on stderr). The flow report's exit 1 (new alert) is not an error.
"""
import argparse
import json
import math
import re
import shlex
import subprocess
import sys
import time
from datetime import date as _date
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
RETRO_RE = re.compile(r"^retro-(\d{4}-\d{2}-\d{2})\.md$")


class RetroError(Exception):
    pass


def _run(cmd, cwd=None):
    """(returncode, stdout, stderr); a program that cannot be started is a RetroError. Tests replace this."""
    try:
        r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    except OSError as e:
        raise RetroError(f"cannot run {cmd[0]}: {e}")
    return r.returncode, r.stdout, r.stderr


def main_checkout():
    rc, out, _ = _run(["git", "worktree", "list", "--porcelain"])
    for line in out.splitlines():
        if rc == 0 and line.startswith("worktree "):
            return line[len("worktree "):]
    raise RetroError("cannot find the main checkout (git worktree list failed)")


def parse_date(s):
    try:
        if not re.fullmatch(r"\d{4}-\d{2}-\d{2}", s):
            raise ValueError(s)
        return _date.fromisoformat(s).isoformat()
    except ValueError:
        raise argparse.ArgumentTypeError(f"not a date YYYY-MM-DD: {s!r}")


def finite(s):
    try:
        v = float(s)
    except ValueError:
        raise argparse.ArgumentTypeError(f"not a number: {s!r}")
    if not math.isfinite(v):
        raise argparse.ArgumentTypeError(f"not a finite number: {s!r}")
    return v


def positive(s):
    v = finite(s)
    if v <= 0:
        raise argparse.ArgumentTypeError(f"must be greater than 0: {s!r}")
    return v


def servbot_json(queue, *args):
    rc, out, err = _run(["servbot", *args, "--json", "--queue", queue])
    if rc != 0:
        raise RetroError(f"servbot {' '.join(args)} failed ({rc}): {err.strip()[:200]}")
    try:
        res = json.loads(out)
    except ValueError as e:
        raise RetroError(f"servbot {' '.join(args)}: not JSON ({e})")
    if not isinstance(res, list) or not all(isinstance(x, dict) for x in res):
        raise RetroError(f"servbot {' '.join(args)}: not a JSON list of objects")
    return res


def changes_reviews(tasks, now, window_hours):
    """Report paths of the reviews that finished in [now - window, now] with VERDICT: CHANGES REQUESTED, oldest first: [(report, of)]."""
    since = now - window_hours * 3600
    rows = []
    for t in tasks:
        fin = t.get("finished")
        if (t.get("role") == "review" and t.get("state") == "done" and isinstance(fin, (int, float)) and since <= fin <= now
                and (t.get("note") or "").strip().upper().startswith("VERDICT: CHANGES") and t.get("report")):
            rows.append((fin, t["report"], t.get("of") or "?"))
    return [(r, o) for _, r, o in sorted(rows)]


def previous_retro(team_dir, date):
    """Newest .team/retro-YYYY-MM-DD.md dated before DATE, or None."""
    best = None
    for p in Path(team_dir).glob("retro-*.md"):
        m = RETRO_RE.match(p.name)
        if m and m.group(1) < date and (best is None or m.group(1) > best[0]):
            best = (m.group(1), p)
    return str(best[1]) if best else None


def run_flowreport(repo, queue, now_arg, window_hours, dry_run, notify):
    cmd = [sys.executable, str(TOOLS / "flowreport.py"), "--repo", repo, "--queue", queue, "--window-hours", f"{window_hours:g}"]
    if now_arg is not None:
        cmd += ["--now", repr(now_arg)]
    if dry_run:
        cmd.append("--dry-run")
    elif notify:
        cmd += ["--notify-agent", notify]
    rc, _, err = _run(cmd, cwd=repo)
    if rc not in (0, 1):
        raise RetroError(f"flowreport failed ({rc}): {' '.join(err.split())[:200]}")


def build_command(queue, date, report, flow_md, flow_json, reviews, prev):
    lines = [f"   - `{r}` (review of {o})" for r, o in reviews] or ["   (none: no review asked for changes in the window)"]
    sets = {"date": date, "flow_report": flow_md, "flow_json": flow_json, "reviews": "\n".join(lines)}
    if prev:
        sets["prev_retro"] = prev
    cmd = ["servbot", "add", "--queue", queue, "--model", "codex", "--role", "code", "--template", "retro"]
    for k, v in sets.items():
        cmd += ["--set", f"{k}={v}"]
    return cmd + ["--report", report, f"retro-{date}"]


def parse_args(argv):
    ap = argparse.ArgumentParser(prog="retro_queue.py", description="Queue the daily flow retro (one Servbot task, idempotent).")
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--date", type=parse_date, help="the retro's date, YYYY-MM-DD (default: today, local time)")
    ap.add_argument("--window-hours", type=positive, default=24.0)
    ap.add_argument("--repo", help="main checkout (default: the first entry of `git worktree list`)")
    ap.add_argument("--now", type=finite, help="epoch that replaces the clock (the window's end)")
    ap.add_argument("--notify-agent", default="mml-orchestrator", metavar="NAME",
                    help="herdr agent flowreport.py prompts with a new alert (default mml-orchestrator; '' sends nothing)")
    ap.add_argument("--dry-run", action="store_true", help="print the servbot add command, add nothing")
    return ap.parse_args(argv)


def main(argv=None):
    try:
        a = parse_args(sys.argv[1:] if argv is None else argv)
    except SystemExit as e:
        return 2 if e.code else 0
    now = a.now if a.now is not None else time.time()
    date = a.date or time.strftime("%Y-%m-%d", time.localtime(now))
    tid = f"{a.queue}-retro-{date}"
    try:
        repo = a.repo or main_checkout()
        tasks = servbot_json(a.queue, "ls", "--all")
        if any(t.get("id") == tid for t in tasks):
            print(f"retro_queue: {tid} exists already; nothing added")
            return 0
        team = Path(repo) / ".team"
        run_flowreport(repo, a.queue, a.now, a.window_hours, a.dry_run, a.notify_agent)
        reviews = changes_reviews(tasks, now, a.window_hours)
        prev = previous_retro(team, date)
        cmd = build_command(a.queue, date, str(team / f"retro-{date}.md"), str(team / "orch" / "flow-report.md"),
                            str(team / "orch" / "flow-report.json"), reviews, prev)
        if a.dry_run:
            print(f"retro_queue: dry run; {len(reviews)} changes-requested review(s) in the window, previous retro: {prev or 'none'}")
            print(shlex.join(cmd))
            return 0
        rc, out, err = _run(cmd)
        if rc != 0:
            raise RetroError(f"servbot add failed ({rc}): {' '.join(err.split())[:200]}")
    except RetroError as e:
        print("retro_queue: error: " + " ".join(str(e).split()), file=sys.stderr)
        return 2
    print(f"retro_queue: added {tid} ({len(reviews)} changes-requested review(s), previous retro: {prev or 'none'})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
