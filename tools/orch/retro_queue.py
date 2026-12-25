#!/usr/bin/env python3
"""tools/orch/retro_queue.py: queue the daily flow retro (task retro1).

Runs `tools/flowreport.py` (so the figures are fresh), lists the window's finished reviews that asked for changes, finds the previous retro
report and adds ONE Servbot task from the `retro` template (`--role code`). It reads the live Herdr pane layout on each run and uses the most
common model among those panes enabled for code in the effective Servbot config, breaking ties by the first pane name in lexicographic order.
Use `--model` to bypass automatic selection for a hand run.
It never prompts an agent itself. Idempotent: a task `QUEUE-retro-DATE` in any state is left alone.

    .venv/bin/python tools/orch/retro_queue.py [--queue mml] [--date YYYY-MM-DD] [--window-hours 24] [--model MODEL] [--config PATH] [--dry-run]

--dry-run runs the flow report with its own --dry-run (nothing written or sent), prints the `servbot add` command and adds nothing.
--now EPOCH replaces the clock (the window's end), --repo / --notify-agent are as in flowreport.py.
--config PATH is passed to flowreport.py; without it the flow report gets REPO/config/local/flowreport.local.yaml when that file exists
(the file mml-flowreport.service passes), else the tracked REPO/config/flowreport.yaml (retro 2026-12-15 #3: the tracked thresholds raised a
false orch_context_tokens alert every morning).
The six days before the date: the table `classes_7d` (the seven-day recurrence rule) is built from the retro report FILES of those days, in a real
run and in a dry run alike; a real run also stores each valid CLASSES line in ORCH/flow.db (insert or replace by date; a missing or malformed
line stores nothing, and a row stored earlier for a file that is gone or malformed now stays, unrendered, as history). The `applied` rows of
the retro log (tools/orch/retro_log.py) of the 14 days before the date go to the template as `applied`, each with its metric's value before it
was applied and now. --dry-run stores nothing.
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
from collections import Counter
from datetime import date as _date, timedelta
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import cfgoverlay  # noqa: E402
import flowstore  # noqa: E402
from flowreport import CollectError, agent_states, herdr_agents, label_config  # noqa: E402
import flowreport  # noqa: E402
from flowstore import StoreError  # noqa: E402
import evidenceonly  # noqa: E402

APPLIED_DAYS = 14
STALE_DAYS = 3  # an applied proposal whose figure has not moved this many days after its retro is flagged (sesslog 2026-12-07 item 9)
STALE_FLAG = "REWORK OR DROP"
RETRO_RE = re.compile(r"^retro-(\d{4}-\d{2}-\d{2})\.md$")
CLASS_NAMES = ("docs", "lint", "rule", "code", "process")
# The one machine-readable line above `STATUS: DONE` of a retro report: `CLASSES: docs=N lint=N rule=N code=N process=N` (the five, in this order).
CLASSES_RE = re.compile(r"^CLASSES: " + " ".join(rf"{c}=([0-9]{{1,6}})" for c in CLASS_NAMES) + r"\s*$")


class RetroError(Exception):
    pass


def _run(cmd, cwd=None):
    """(returncode, stdout, stderr); a program that cannot be started is a RetroError. Tests replace this."""
    try:
        r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    except (OSError, ValueError) as e:  # ValueError: an argument subprocess cannot pass (a NUL byte, an encoding error)
        raise RetroError(f"cannot run {cmd[0]}: {e}")
    return r.returncode, r.stdout, r.stderr


def main_checkout():
    rc, out, _ = _run(["git", "worktree", "list", "--porcelain"])
    for line in out.splitlines():
        if rc == 0 and line.startswith("worktree "):
            return line[len("worktree "):]
    raise RetroError("cannot find the main checkout (git worktree list failed)")


DATE_RE = re.compile(r"[0-9]{4}-[0-9]{2}-[0-9]{2}")


def resolve_date(date_arg, now):
    """THE ONE PLACE that decides the retro's date: a `datetime.date` from --date (exactly YYYY-MM-DD, a real calendar day) or, without
    it, from the local year, month and day of the epoch NOW; a RetroError for anything else, and when the six days before it do not
    exist (year 1). Every later step takes this object (or its isoformat) and cannot raise on it."""
    try:
        if date_arg is not None:
            if not DATE_RE.fullmatch(date_arg):
                raise ValueError(date_arg)
            d = _date(int(date_arg[:4]), int(date_arg[5:7]), int(date_arg[8:]))
        else:
            t = time.localtime(now)  # OverflowError / OSError for an epoch the platform cannot convert
            d = _date(t.tm_year, t.tm_mon, t.tm_mday)  # ValueError for a year beyond 9999 or below 1
        d - timedelta(days=6)  # OverflowError: the table of the six earlier days needs them
    except (OverflowError, OSError, ValueError):
        what = f"--date {date_arg!r} is not a date YYYY-MM-DD with six days before it" if date_arg is not None \
            else f"--now {now!r} is not a time with a usable local date"
        raise RetroError(what)
    return d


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
        note, report = t.get("note") or "", t.get("report")
        if (t.get("role") == "review" and t.get("state") == "done" and isinstance(fin, (int, float)) and since <= fin <= now
                and isinstance(note, str) and note.strip().upper().startswith("VERDICT: CHANGES") and isinstance(report, str) and report):
            rows.append((fin, report, str(t.get("of") or "?")))
    return [(r, o) for _, r, o in sorted(rows)]


def previous_retro(team_dir, date):
    """Newest .team/retro-YYYY-MM-DD.md dated before DATE, or None."""
    best = None
    for p in Path(team_dir).glob("retro-*.md"):
        m = RETRO_RE.match(p.name)
        if m and m.group(1) < date and (best is None or m.group(1) > best[0]):
            best = (m.group(1), p)
    return str(best[1]) if best else None


def read_classes(path):
    """The five counts of the LAST valid `CLASSES:` line of the retro report PATH, a tuple, or None (no such line, an unreadable file)."""
    try:
        text = Path(path).read_text(errors="replace")
    except OSError:
        return None
    found = None
    for line in text.splitlines():
        m = CLASSES_RE.match(line.strip())
        if m:
            found = tuple(int(x) for x in m.groups())
    return found


def six_days(d0):
    """The six dates before the date object D0 (resolve_date proved they exist), newest first, as YYYY-MM-DD."""
    return [(d0 - timedelta(days=back)).isoformat() for back in range(1, 7)]


def classes_7d(team_dir, d0):
    """A markdown table, one row per day of the six days before the date object D0 (newest first; D0 itself is never read): the date, the five
    counts of that day's `CLASSES:` line and the file; `no retro` for a day without a file, `no CLASSES line` for a file without a valid
    one. Both modes read the report files as they are now; the real run also stores each valid line as history (stored rows are never rendered).
    Each date appears once. A malformed line is never an error."""
    rows = ["   | day | " + " | ".join(CLASS_NAMES) + " | file |", "   |---|" + "---|" * (len(CLASS_NAMES) + 1)]
    for day in six_days(d0):
        path = Path(team_dir) / f"retro-{day}.md"
        counts = read_classes(path) if path.is_file() else None
        if counts is not None:
            rows.append(f"   | {day} | " + " | ".join(str(c) for c in counts) + f" | `{path}` |")
        elif path.is_file():
            rows.append(f"   | {day} | no CLASSES line |" + " |" * 4 + f" `{path}` |")
        else:
            rows.append(f"   | {day} | no retro |" + " |" * 5)
    return "\n".join(rows)


def one_line(text):
    """TEXT on one line: a newline or carriage return becomes `\\n` or `\\r` (the stored text has its own backslashes doubled, so it is unambiguous)."""
    return text.replace("\r", "\\r").replace("\n", "\\n")


NOTHING_APPLIED = "   (nothing was applied in the last 14 days)"


def applied_block(store, d0):
    """The `applied` template value: one line for each `applied` row of the retro log whose retro date is one of the APPLIED_DAYS days before the
    date object D0 without a later `reverted` row for the same retro date and proposal number: retro date and proposal number, the text, the
    metric key and its value in the last run before the row was written and in the newest run (`n/a` when that run has no such key or does not
    exist), plus a closing `(N taken back, not listed)` line when N > 0. STORE None or still version 1 (a dry run may meet one) holds no row."""
    if store is None or store.version < 2:
        return NOTHING_APPLIED
    first = d0 - timedelta(days=APPLIED_DAYS) if d0 - _date.min >= timedelta(days=APPLIED_DAYS) else _date.min  # the earliest dates have fewer days before them
    rows, taken_back = store.applied_figures(first.isoformat(), d0.isoformat())
    lines = []
    for day, proposal, text, metric, before, now in rows:
        figs = f"metric {metric}: before {flowstore.fmt_value(before) if before is not None else 'n/a'}, " \
               f"now {flowstore.fmt_value(now) if now is not None else 'n/a'}" if metric else "no metric"
        flag = f" | {STALE_FLAG}" if stale(day, d0, metric, before, now) else ""
        lines.append(f"   - {day} #{proposal}: {one_line(text)} | {figs}{flag}")
    if taken_back:
        lines.append(f"   ({taken_back} taken back, not listed)")
    return "\n".join(lines) or NOTHING_APPLIED


def stale(day, d0, metric, before, now):
    """True when the proposal of retro date DAY (YYYY-MM-DD) is STALE_DAYS or more days before the date object D0 and its figure has not
    moved: no metric, a value missing on either side, or the same value before and now. The reader then reworks or drops it, never keeps it."""
    try:
        age = (d0 - _date.fromisoformat(day)).days
    except ValueError:
        return False
    return age >= STALE_DAYS and (not metric or before is None or now is None or before == now)


# ---- the daily figures the CHANGES list does not show (sesslog 2026-12-07 item 9; SESSLOG-Q2) -------------------------------------------
FIX_RE = re.compile(r"fix\d*-r\d+$")            # a fix round's code task: `mml-m7-subrec11fix1-r1`, `mml-m7-segroute114fix-r1`
RETRO_TOOL_RE = re.compile(r"(?:^|-)(?:retrotool|retrolint|retrodocs|commitgate|slretro)\d")  # tasks that build retro proposals
RANGE_FIELD_RE = re.compile(r"^\W*review range\s*[*_]*\s*[:=]\s*(.*)$", re.I)  # the field tools/reportlint.py reads
RANGE_RE = re.compile(r"\b([0-9a-f]{7,40})\.\.([0-9a-f]{7,40})\b")
FIGURE_COLS = ("fix rounds", "no-code fix rounds", "APPROVE reviews", "findings in APPROVE", "evidence-only findings",
               "retro-tool reviews", "retro-tool CHANGES", "unparsed")


def is_document(path):
    """A path a no-code fix round may change: a Markdown file or anything under docs/ (claim rows, naming rows, logs)."""
    return path.endswith(".md") or path.startswith("docs/")


def fix_round_code(report, repo):
    """True (the fix round's range changes a non-document), False (no code: no commit, or documents only) or None (unparsed: no report,
    no `Review range:` field, or git cannot list it). `Review range: none ...` is an empty range."""
    try:
        text = Path(report).read_text(errors="replace")
    except (OSError, ValueError):
        return None
    for line in text.splitlines():
        m = RANGE_FIELD_RE.match(line)
        if not m:
            continue
        r = RANGE_RE.search(m.group(1))
        if r is None:
            return False if m.group(1).strip(" `*_").lower().startswith("none") else None
        try:
            rc, out, _ = _run(["git", "-C", repo, "log", "--no-merges", "--format=", "--name-only", f"{r.group(1)}..{r.group(2)}"])
        except RetroError:
            return None
        if rc != 0:
            return None
        return any(not is_document(p) for p in out.split())
    return None


# A line that starts like a finding that the flow report's FINDING_RE does not take: P0..P3 after a heading or list mark, or both
# (`### 1. **[P2] ...`, m7-slretro1fix2), or a bare line that starts `**P2`/`**[P2]` or `[P2] class=`: a review in a format neither
# parser knows. A wrapped line that only begins with a rule tag (`   [P1] asks for ...`, `P3 \`code\`), so ...`) is not, nor a status
# line whose status word IMMEDIATELY follows the severity tag (`### P2 fixed: ...`, `**[P2] resolved.**`: the flow report's STATUS_RE
# rule); a status word later in the title (`### [P2] class=code Fixed-size buffer ...`) is a finding's title, not a status.
SHAPE_RE = re.compile(r"^\s*(?:(?:#+\s*(?:(?:[-*+]|\d+[.)])\s+)?|(?:[-*+]|\d+[.)])\s+)[*_]*\s*\[?P[0-3]\]?[*_]*"
                      r"(?:[\s:.,—-]|class=|$)|[*_]+\s*\[?P[0-3]\]?|\[P[0-3]\][*_]*\s*class=)")
SHAPE_STATUS_RE = re.compile(r"^\s*(?:#+\s*)?(?:(?:[-*+]|\d+[.)])\s+)?[*_]*\s*\[?\s*P[0-3](?:-\d+)?\b[\s,:*_\]]{0,6}"
                             r"(?:fixed|resolved|closed|addressed)(?![\w-])", re.I)
FOOTER_RE = re.compile(r"^VERDICT:\s*(APPROVE|CHANGES REQUESTED)\s*$")
HEADING_RE = re.compile(r"^\s*#")


def parse_review(text):
    """[(severity, class, evidence-only)] of one review's TEXT, or None (unparsed: docs/lane-rules.md [C33]).

    Findings are the items `tools/flowreport.py` counts (`parse_findings`: numbered or bulleted, bracketed or not, `class=` tagged or
    `untagged`), so the retro and the flow report agree. Evidence-only is `tools/evidenceonly.py`'s rule on the item's cited locations
    (not P1, a known class other than code, every `path:line` an evidence path); an untagged finding is never evidence-only.
    None when the text is empty, does not end in its `VERDICT: ...` line (then `REVIEW: DONE`, if any: truncated or unfinished), holds a finding-shaped line
    neither parser takes (`### [P2] ...`, `### 1. **[P2] ...`, a bare `[P3] ...`), or says CHANGES REQUESTED with no finding: never a clean zero."""
    rows = [ln.strip() for ln in text.splitlines() if ln.strip()]
    if rows and rows[-1] == "REVIEW: DONE":
        rows.pop()
    if not rows or not FOOTER_RE.match(rows[-1]):
        return None
    lines = text.splitlines()
    for ln in lines:
        if SHAPE_RE.match(ln) and not flowreport.FINDING_RE.match(ln) and not SHAPE_STATUS_RE.match(ln):
            return None
    out = []
    i = 0
    while i < len(lines):
        m = flowreport.FINDING_RE.match(lines[i])
        if not m or flowreport.STATUS_RE.match(lines[i]):
            i += 1
            continue
        head = [lines[i]]                     # the flow report's item: to the next item or blank line (its class)
        j = i + 1
        while j < len(lines) and lines[j].strip() and not flowreport.ITEM_RE.match(lines[j]):
            head.append(lines[j])
            j += 1
        body = list(head)                     # evidenceonly's extent: on over blank lines to the next item, heading or footer
        k = j
        while k < len(lines) and not (flowreport.ITEM_RE.match(lines[k]) or HEADING_RE.match(lines[k])
                                      or evidenceonly.END_RE.match(lines[k])):
            body.append(lines[k])
            k += 1
        c = flowreport.CLASS_RE.search(" ".join(head))
        cls = c.group(1).lower() if c and c.group(1).lower() in flowreport.CLASSES else "untagged"
        sev = "P" + m.group(1)
        locs = {lm.group(1) for lm in evidenceonly.LOC_RE.finditer("\n".join(body))}
        ev = (sev != "P1" and cls in evidenceonly.CLASSES and cls != "code" and bool(locs)
              and all(evidenceonly.is_evidence_path(p) for p in locs))
        out.append((sev, cls, ev))
        i = j
    if FOOTER_RE.match(rows[-1]).group(1) == "CHANGES REQUESTED" and not out:
        return None
    return out


def review_findings(report):
    """(findings, evidence-only findings) of the review file REPORT (`parse_review`), or None (unreadable or unparsed)."""
    try:
        text = Path(report).read_text(errors="replace")
    except (OSError, ValueError):
        return None
    found = parse_review(text)
    if found is None:
        return None
    return len(found), sum(1 for f in found if f[2])


def family(task_id):
    """The task family: `mml-m7-retrotool16fix1-r2-review` -> `retrotool16`."""
    s = re.sub(r"^m7-", "", re.sub(r"^mml-", "", task_id))
    s = re.sub(r"-review$", "", s)
    s = re.sub(r"-r\d+$", "", s)
    return re.sub(r"fix\d*$", "", s)


def day_figures(tasks, since, until, repo, retro_tasks):
    """The FIGURE_COLS counts of the tasks finished in [since, until]."""
    c = dict.fromkeys(FIGURE_COLS, 0)
    for t in tasks:
        fin, tid, report, note = t.get("finished"), t.get("id"), t.get("report"), t.get("note")
        if not (t.get("state") == "done" and isinstance(fin, (int, float)) and since <= fin <= until and isinstance(tid, str)):
            continue
        has_report = isinstance(report, str) and bool(report)
        if t.get("role") == "code" and FIX_RE.search(tid):
            c["fix rounds"] += 1
            code = fix_round_code(report, repo) if has_report else None
            if code is None:
                c["unparsed"] += 1
            elif not code:
                c["no-code fix rounds"] += 1
        if t.get("role") != "review":
            continue
        verdict = (note if isinstance(note, str) else "").strip().upper()
        approve, changes = verdict.startswith("VERDICT: APPROVE"), verdict.startswith("VERDICT: CHANGES")
        if RETRO_TOOL_RE.search(tid) or family(tid) in retro_tasks:
            c["retro-tool reviews"] += 1
            c["retro-tool CHANGES"] += changes
        got = review_findings(report) if has_report else None
        if got is None:
            c["unparsed"] += 1
            continue
        if approve:
            c["APPROVE reviews"] += 1
            c["findings in APPROVE"] += got[0]
        c["evidence-only findings"] += got[1]
    return c


def figures_7d(tasks, now, window_hours, d0, repo, retro_tasks=frozenset()):
    """A markdown table: one row per window of WINDOW_HOURS ending at NOW, NOW - window, ... (seven rows, the retro's own first, labelled
    D0, D0 - 1 day, ...), computed from the Servbot tasks and their report files on every run (nothing stored). `unparsed` counts the fix
    rounds and reviews whose report or range could not be read: they are in no other column (docs/lane-rules.md [C33])."""
    rows = ["   | day | " + " | ".join(FIGURE_COLS) + " |", "   |---|" + "---|" * len(FIGURE_COLS)]
    for k in range(7):
        until = now - k * window_hours * 3600
        c = day_figures(tasks, until - window_hours * 3600, until, repo, retro_tasks)
        rows.append(f"   | {(d0 - timedelta(days=k)).isoformat()} | " + " | ".join(str(c[x]) for x in FIGURE_COLS) + " |")
    return "\n".join(rows)


def retro_task_families(store, d0):
    """The families of the tasks the retro log's `applied` rows name (any date up to D0): their reviews count as retro-tool reviews too."""
    if store is None or store.version < 2:
        return frozenset()
    return frozenset(family(t) for (t,) in store.con.execute(
        "SELECT task FROM retro_log WHERE kind = 'applied' AND task != '' AND retro_date <= ?", (d0.isoformat(),)).fetchall())


LOCAL_FLOW_CONFIG = Path("config") / "local" / "flowreport.local.yaml"
TRACKED_FLOW_CONFIG = Path("config") / "flowreport.yaml"


def flow_config(repo, config):
    """The flow report's thresholds file: CONFIG when given (as passed), else REPO/config/local/flowreport.local.yaml when it exists
    (the file mml-flowreport.service passes, so the retro's flow report alerts on the same thresholds as the service; retro
    2026-12-15 #3), else the tracked REPO/config/flowreport.yaml."""
    if config:
        return str(config)
    local = Path(repo) / LOCAL_FLOW_CONFIG
    return str(local if local.is_file() else Path(repo) / TRACKED_FLOW_CONFIG)


def run_flowreport(repo, queue, now_arg, window_hours, dry_run, notify, config=None):
    cmd = [sys.executable, str(TOOLS / "flowreport.py"), "--repo", repo, "--queue", queue, "--window-hours", f"{window_hours:g}",
           "--config", flow_config(repo, config)]
    if now_arg is not None:
        cmd += ["--now", repr(now_arg)]
    if dry_run:
        cmd.append("--dry-run")
    elif notify:
        cmd += ["--notify-agent", notify]
    rc, _, err = _run(cmd, cwd=repo)
    if rc not in (0, 1):
        raise RetroError(f"flowreport failed ({rc}): {' '.join(err.split())[:200]}")


def select_model(repo):
    live = agent_states(herdr_agents())
    if live is None:
        raise RetroError("cannot read the live Herdr pane layout")
    path = Path(repo) / "config" / "servbot.yaml"
    config = cfgoverlay.effective(path)
    panes = config.get("panes", {})
    if not isinstance(panes, dict):
        raise RetroError(f"{path}: panes must be a mapping")
    models = label_config(config)["models"]
    votes = Counter()
    for name, pane in sorted(panes.items()):
        if name not in live or not isinstance(pane, dict) or pane.get("enabled") is False:
            continue
        roles = pane.get("roles")
        if roles is not None and (not isinstance(roles, list) or "code" not in roles):
            continue
        model = pane.get("model", pane.get("tier"))
        # A role-less pane using the legacy `codex` alias is a reviewer.
        if roles is None and model == "codex":
            continue
        if isinstance(model, str) and model in models:
            votes[models[model].get("alias_of", model)] += 1
    if not votes:
        raise RetroError("no enabled live Servbot pane takes code tasks")
    return votes.most_common(1)[0][0]


def build_command(queue, date, report, flow_md, reviews, prev, classes="   (no earlier retro report is known)",
                  applied=NOTHING_APPLIED, figures="   (no figures)", *, model):
    lines = [f"   - `{r}` (review of {o})" for r, o in reviews] or ["   (none: no review asked for changes in the window)"]
    sets = {"date": date, "flow_report": flow_md, "reviews": "\n".join(lines), "classes_7d": classes, "applied": applied,
            "figures_7d": figures}
    if prev:
        sets["prev_retro"] = prev
    cmd = ["servbot", "add", "--queue", queue, "--model", model, "--role", "code", "--template", "retro"]
    for k, v in sets.items():
        cmd += ["--set", f"{k}={v}"]
    return cmd + ["--report", report, f"retro-{date}"]


def classes_and_applied(team, day, dry_run):
    """(the `classes_7d` value, the `applied` value, the retro-tool task families of the retro log). Both modes build the table from the retro report files, so they render the same text
    for the same files. A dry run reads the database read-only and stores nothing. A real run also stores the CLASSES line of each of the six
    reports that has a valid one (insert or replace by date, one transaction, with the schema upgrade a version-1 file needs); a row stored
    for a day whose file is now missing or malformed stays in the table and is not rendered."""
    db = Path(team) / "orch" / flowstore.DB_NAME
    if dry_run:
        store = flowstore.FlowStore.open_ro(db)
        try:
            return classes_7d(team, day), applied_block(store, day), retro_task_families(store, day)
        finally:
            if store:
                store.close()
    store = flowstore.FlowStore.open_existing_rw(db)
    try:
        with store.transaction():
            store.ensure_schema()
            for d in six_days(day):
                path = Path(team) / f"retro-{d}.md"
                counts = read_classes(path) if path.is_file() else None
                if counts is not None:
                    store.store_classes(d, counts)
        return classes_7d(team, day), applied_block(store, day), retro_task_families(store, day)
    finally:
        store.close()


def parse_args(argv):
    ap = argparse.ArgumentParser(prog="retro_queue.py", description="Queue the daily flow retro (one Servbot task, idempotent).")
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--date", help="the retro's date, YYYY-MM-DD (default: today, local time)")
    ap.add_argument("--window-hours", type=positive, default=24.0)
    ap.add_argument("--model", help="override the model selected from enabled live code panes")
    ap.add_argument("--repo", help="main checkout (default: the first entry of `git worktree list`)")
    ap.add_argument("--now", type=finite, help="epoch that replaces the clock (the window's end)")
    ap.add_argument("--notify-agent", default="mml-orchestrator", metavar="NAME",
                    help="herdr agent flowreport.py prompts with a new alert (default mml-orchestrator; '' sends nothing)")
    ap.add_argument("--config", metavar="PATH",
                    help="flowreport.py's thresholds file (default REPO/config/local/flowreport.local.yaml when it exists, as "
                         "mml-flowreport.service passes, else REPO/config/flowreport.yaml)")
    ap.add_argument("--dry-run", action="store_true", help="print the servbot add command, add nothing")
    return ap.parse_args(argv)


def main(argv=None):
    """The boundary: whatever _main does not handle is one `internal error` line and exit 2, never Python's own exit 1 and traceback."""
    try:
        return _main(argv)
    except Exception as e:  # not BaseException: KeyboardInterrupt and SystemExit keep their meaning
        print(f"retro_queue: internal error: {type(e).__name__}: " + " ".join(str(e).split()), file=sys.stderr)
        return 2


def _main(argv):
    try:
        a = parse_args(sys.argv[1:] if argv is None else argv)
    except SystemExit as e:
        return 2 if e.code else 0
    now = a.now if a.now is not None else time.time()
    try:
        day = resolve_date(a.date, now)  # before any command runs; nothing after it parses or recomputes a date string
        date = day.isoformat()
        tid = f"{a.queue}-retro-{date}"
        repo = a.repo or main_checkout()
        model = a.model if a.model is not None else select_model(repo)
        tasks = servbot_json(a.queue, "ls", "--all")
        if any(t.get("id") == tid for t in tasks):
            print(f"retro_queue: {tid} exists already; nothing added")
            return 0
        team = Path(repo) / ".team"
        run_flowreport(repo, a.queue, a.now, a.window_hours, a.dry_run, a.notify_agent, a.config)
        reviews = changes_reviews(tasks, now, a.window_hours)
        prev = previous_retro(team, date)
        classes, applied, retro_tasks = classes_and_applied(team, day, a.dry_run)
        figures = figures_7d(tasks, now, a.window_hours, day, repo, retro_tasks)
        cmd = build_command(a.queue, date, str(team / f"retro-{date}.md"), str(team / "orch" / "flow-report.md"),
                            reviews, prev, classes, applied, figures, model=model)
        if a.dry_run:
            print(f"retro_queue: dry run; {len(reviews)} changes-requested review(s) in the window, previous retro: {prev or 'none'}")
            print(shlex.join(cmd))
            return 0
        rc, out, err = _run(cmd)
        if rc != 0:
            raise RetroError(f"servbot add failed ({rc}): {' '.join(err.split())[:200]}")
    except (RetroError, StoreError, cfgoverlay.OverlayError, CollectError) as e:
        print("retro_queue: error: " + " ".join(str(e).split()), file=sys.stderr)
        return 2
    print(f"retro_queue: added {tid} ({len(reviews)} changes-requested review(s), previous retro: {prev or 'none'})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
