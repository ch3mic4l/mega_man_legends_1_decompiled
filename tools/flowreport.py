#!/usr/bin/env python3
"""tools/flowreport.py: the zero-token flow report with threshold alerts (2026-11-17, task flowreport1).

Measures how work flows through the team (lanes, reviews, latency, idle lanes, free coders, unprocessed events, held tips, push and gate,
progress) from Servbot, git and the orchestrator's logs, with no model. Collection (subprocess calls, file reads) is `collect()`; everything else (`compute()`, `render_md()`)
takes plain data and `now`, so the tests need no Servbot, no git and no clock. Read-only apart from two files in the orch directory:
flow-report.md and the SQLite database flow.db (tools/flowstore.py: the runs, their metrics, the alert episodes and events; it replaced
flow-report.json, flow-alerts.log and flow-state.json). No network. Exit: 0 no new alert, 1 a new alert, 2 usage, collection or storage
error. `--history KEY`, `--alerts` and `--json` read the database back. Docs: tools/orch/README.md "Flow report"; thresholds and
`history_full_days`: config/flowreport.yaml."""
import argparse
import concurrent.futures
import csv
import errno
import fcntl
import io
import json
import math
import os
import re
import signal
import sqlite3
import statistics
import subprocess
import sys
import tempfile
import time
from collections import Counter
from datetime import datetime
from enum import Enum
from pathlib import Path

import yaml

import cfgoverlay
from branches import integration_branch
import flowstore
import gitrec
from flowstore import StoreError
from orch_wake import WAITING_RE, limit_line, waiting_background

sys.path.insert(0, str(Path(__file__).resolve().parent / "orch"))
import orchwatch  # noqa: E402  (tools/orch/orchwatch.py: the wake watchdog, m7-retrotool24)

class AlertKey(Enum):
    """Keys emitted by compute() and accepted in realert_minutes."""

    APPROVED_UNMERGED_HOURS = "approved_unmerged_hours"
    CHANGES_RATE_LAST10 = "changes_rate_last10"
    CODER_IDLE_MINUTES = "coder_idle_minutes"
    CODER_STARVED_MINUTES = "coder_starved_minutes"
    CODER_TYPE_QUEUE_BELOW = "coder_type_queue_below"
    GATES_FAILED_IN_A_ROW = "gates_failed_in_a_row"
    LANE_CHANGES_IN_A_ROW = "lane_changes_in_a_row"
    LANE_PARKED_MINUTES = "lane_parked_minutes"
    LANE_UNMERGED_HOURS = "lane_unmerged_hours"
    MJS_OUTAGE = "mjs_outage"
    ORCH_CONTEXT_TOKENS = "orch_context_tokens"
    ORIGIN_BEHIND_HOURS = "origin_behind_hours"
    PROGRESS_DONE_DROP = "progress_done_drop"
    REVIEW_CHANGES_UNHANDLED = "review_changes_unhandled"
    REVIEW_READY = "review_ready"
    TASK_PANE_IDLE_MINUTES = "task_pane_idle_minutes"
    TIP_HELD = "tip_held"
    TIP_READY_MINUTES = "tip_ready_minutes"
    UNPROCESSED_EVENT_MINUTES = "unprocessed_event_minutes"


ALERT_KEYS = frozenset(key.value for key in AlertKey)

DEFAULTS = {
    "lane_unmerged_hours": 12,
    "approved_unmerged_hours": 6,        # m7-flowunmerged20a: an approved review whose reviewed tip is not in integration
    "lane_changes_in_a_row": 3,
    "coder_idle_minutes": 20,
    "coder_starved_minutes": 10,         # m7-flowalert1: a free coder pane with no ready task of its model (the empty queue)
    "starved_disposition_hours": 6,      # newest matching retro alert to append; does not change alert/repeat timing
    "coder_type_queue_below": 1,         # m7-flowalert1: every enabled coder of a model is on a task and fewer tasks than this are queued for it
    "orch_context_tokens": 120000,       # m7-flowalert1: the orchestrator session's last request (input + cache read + cache write)
    "lane_parked_minutes": 120,
    "task_pane_idle_minutes": 30,
    "review_changes_unhandled": 20,
    "review_ready_minutes": 30,
    "review_changes_max_age_hours": 24,
    "changes_rate_last10": 0.6,
    "unprocessed_event_minutes": 30,
    "tip_ready_minutes": 30,
    "origin_behind_hours": 8,
    "gates_failed_in_a_row": 2,
    "progress_done_drop": 0,             # m7-demtrip1: MATCHING + FAKEMATCH functions lost between the last two progress rows
}
DEFAULT_ACCEPTED_REALERT_HOURS = 6
DEFAULT_REALERT_HOURS = 6
# Alerts that come back sooner than realert_hours while they hold (m7-flowalert1, user 2026-11-27: one wake handled wrongly must not
# silence them for six hours): key -> default minutes. REALERT_SLACK allows for timer drift.
DEFAULT_REALERT_MINUTES = {
    AlertKey.CODER_STARVED_MINUTES.value: 30,
    AlertKey.CODER_TYPE_QUEUE_BELOW.value: 30,
    AlertKey.ORCH_CONTEXT_TOKENS.value: 30,
}
REALERT_SLACK = 120
ORCH_AGENT = "mml-orchestrator"
CLAUDE_PROJECTS = Path.home() / ".claude" / "projects"
DEFAULT_HISTORY_FULL_DAYS = 30
DB_NAME = flowstore.DB_NAME
OLD_FILES = ("flow-report.json", "flow-alerts.log", "flow-state.json")
TREND = (("changes rate, last 10 reviews", "reviews.last10.rate", "pct"),
         ("median merge latency", "latency.median", "age"),
         ("unmerged commits, all lanes", "summary.unmerged_total", "int"),
         ("lanes idle now", "summary.lanes_idle_now", "int"),
         ("hours since the last push", "push_gate.hours_since_push", "hours"),
         ("gates failed in a row", "push_gate.gates_failed_in_a_row", "int"))
# m7-retrotool35fix1: a trend value whose run left samples out is marked `(incomplete)`: metric key -> its count of dropped samples
TREND_INCOMPLETE = {"latency.median": "latency.unknown_n"}
TREND_DAYS = 7
TREND_LOOKBACK_DAYS = 60
CLASSES = ("docs", "lint", "rule", "code", "process")
DAY = 86400.0


class CollectError(Exception):
    """A required input could not be read (exit 2)."""


# ---------------------------------------------------------------------------------------------------------------------------------
# Small helpers
# ---------------------------------------------------------------------------------------------------------------------------------

def fmt_time(ts):
    """Local `MM-DD HH:MM` (display only)."""
    return "--" if ts is None else time.strftime("%m-%d %H:%M", time.localtime(ts))


def fmt_age(seconds):
    if seconds is None:
        return "--"
    s = int(max(0, seconds))
    if s < 3600:
        return f"{s // 60}m"
    if s < 2 * 86400:
        return f"{s // 3600}h{(s % 3600) // 60:02d}m"
    return f"{s // 86400}d{(s % 86400) // 3600}h"


def when(ts, now):
    return "--" if ts is None else f"{fmt_time(ts)} ({fmt_age(now - ts)} ago)"


def parse_verdict(note):
    """'approve' / 'changes' / None from a review task's note."""
    n = (note or "").strip().upper()
    if n.startswith("VERDICT: APPROVE"):
        return "approve"
    if n.startswith("VERDICT: CHANGES"):
        return "changes"
    return None


# A finding is a numbered or bulleted item that carries P0..P3 first: `1. **[P2] ...`, `1. [P2] ...`, `1. **P2 — ...`, `1. **P2: ...`,
# and the legacy bullet forms `- [P2] ...`, `- **P2 — ...`, `- P2: ...` (m7-retrolint3: retry28b r1 and loopfix1 r1 wrote them and were
# not counted). A bullet that does not start with the priority (`- E1's retained ...`) is no finding, but ends the item before it.
FINDING_RE = re.compile(r"^\s*(?:\d+\.|[-*])\s+\**\s*\[?\s*P([0-3])\b")
ITEM_RE = re.compile(r"^\s*(?:\d+\.|[-*])\s")
# A re-review's status line for an earlier finding (`- **P2 fixed:** ...`, `1. **P3 fixed — ...`, `- **P2, closed.**`, `- **P1-1:** closed.`)
# is no new finding (m7-retrolint3 sweep: 15 such lines in .team/*-review.md, 2 of them numbered and counted before).
STATUS_RE = re.compile(r"^\s*(?:\d+\.|[-*])\s+\**\s*\[?\s*P[0-3](?:-\d+)?\b[\s,:*\]]{0,6}(?:fixed|resolved|closed|addressed)(?![\w-])", re.I)
CLASS_RE = re.compile(r"\bclass=([A-Za-z]+)")


def parse_findings(text):
    """[(severity 'P0'..'P3', class)] for one review file's text. The class is the item's `class=WORD` tag (docs, lint, rule, code,
    process), else `untagged`; the item runs from its numbered (or bulleted) line to the next numbered or bulleted line or blank line."""
    out = []
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        m = FINDING_RE.match(lines[i])
        if not m or STATUS_RE.match(lines[i]):
            i += 1
            continue
        item = [lines[i]]
        j = i + 1
        while j < len(lines) and lines[j].strip() and not ITEM_RE.match(lines[j]):
            item.append(lines[j])
            j += 1
        c = CLASS_RE.search(" ".join(item))
        cls = c.group(1).lower() if c and c.group(1).lower() in CLASSES else "untagged"
        out.append(("P" + m.group(1), cls))
        i = j
    return out


# ---------------------------------------------------------------------------------------------------------------------------------
# Collection (the only part that touches subprocess, git, the files and the clock-free filesystem)
# ---------------------------------------------------------------------------------------------------------------------------------

MJS_TIMEOUT_S = 2.0
# Independent budgets. Open-only `servbot tip ls` takes <1s; closed tips come from read-only servbot.db.
SERVBOT_TIMEOUT_S = {"tasks": 20, "tips": 20, "jobs": 20}
SERVBOT_STATES = {
    "tasks": ("queued", "running", "parked", "ready", "done", "failed", "cancelled"),
    "tips": ("open", "merged", "superseded", "dropped"),
    "jobs": ("open", "done", "failed", "cancelled"),
}
GIT_TIMEOUT_S = 30.0
HERDR_TIMEOUT_S = 5
DEFAULT_CMD_TIMEOUT_S = 30.0
_ORIG_SUBPROCESS_RUN = subprocess.run


def _run(cmd, cwd=None, timeout=None, input=None):
    """Run a command, return (returncode, stdout, stderr). A program that cannot be started or exceeds its deadline is a CollectError.
    Every external command gets a finite timeout (DEFAULT_CMD_TIMEOUT_S when omitted). Real executions run in their own process group
    so a timeout kills the child and any descendants and reaps the child before returning. Tests replace this or subprocess.run."""
    eff_timeout = DEFAULT_CMD_TIMEOUT_S if timeout is None else timeout
    if subprocess.run is not _ORIG_SUBPROCESS_RUN:
        kw = {"cwd": cwd, "capture_output": True, "text": True, "encoding": "utf-8", "errors": "replace", "timeout": eff_timeout}
        if input is not None:
            kw["input"] = input
        try:
            r = subprocess.run(cmd, **kw)  # bytes that are no UTF-8: U+FFFD
        except subprocess.TimeoutExpired as e:
            raise CollectError(f"{' '.join(map(str, cmd))} timed out after {eff_timeout:g}s") from e
        except (OSError, ValueError) as e:
            raise CollectError(f"cannot run {cmd[0]}: {e}") from e
        return r.returncode, r.stdout, r.stderr

    proc = None
    try:
        proc = subprocess.Popen(
            cmd,
            cwd=cwd,
            stdin=subprocess.PIPE if input is not None else subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            errors="replace",
            start_new_session=True,
        )
        out, err = proc.communicate(input=input, timeout=eff_timeout)
        return proc.returncode, out, err
    except subprocess.TimeoutExpired as e:
        if proc is not None:
            try:
                os.killpg(proc.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            except OSError:
                try:
                    proc.kill()
                except OSError:
                    pass
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                pass
            for s in (proc.stdin, proc.stdout, proc.stderr):
                if s is not None:
                    try:
                        s.close()
                    except OSError:
                        pass
        raise CollectError(f"{' '.join(map(str, cmd))} timed out after {eff_timeout:g}s") from e
    except (OSError, ValueError) as e:
        raise CollectError(f"cannot run {cmd[0]}: {e}") from e


def _json_cmd(cmd, what, cwd=None, timeout=None):
    eff = DEFAULT_CMD_TIMEOUT_S if timeout is None else timeout
    rc, out, err = _run(cmd, cwd, timeout=eff)
    if rc != 0:
        raise CollectError(f"{what} failed ({rc}): {err.strip()[:200]}")
    try:
        res = json.loads(out)
    except (ValueError, RecursionError) as e:
        raise CollectError(f"{what}: not JSON ({e})")
    if not isinstance(res, list) or not all(isinstance(x, dict) for x in res):
        raise CollectError(f"{what}: not a JSON list of objects")
    return res


def _git(repo, *args, timeout=None):
    rc, out, err = _run(["git", "-C", str(repo), *args], timeout=GIT_TIMEOUT_S if timeout is None else timeout)
    return rc, out


def _git_stdin(repo, stdin_text, *args, timeout=None):
    rc, out, err = _run(["git", "-C", str(repo), *args], timeout=GIT_TIMEOUT_S if timeout is None else timeout, input=stdin_text)
    return rc, out


def main_checkout():
    """The first entry of `git worktree list` (never hard-coded)."""
    rc, out, err = _run(["git", "worktree", "list", "--porcelain"], timeout=GIT_TIMEOUT_S)
    if rc != 0:
        raise CollectError(f"git worktree list failed: {err.strip()[:200]}")
    for line in out.splitlines():
        if line.startswith("worktree "):
            return line[len("worktree "):].strip()
    raise CollectError("git worktree list printed no worktree")


def _finite(v):
    """A number that is not a bool and is finite as a float. A huge integer (JSON and YAML accept a 400-digit one) is not: it has
    no float value, and math.isfinite raises OverflowError for it."""
    if not isinstance(v, (int, float)) or isinstance(v, bool):
        return False
    try:
        return math.isfinite(v)
    except OverflowError:
        return False


def _number(v):
    """A finite, non-negative number that is not a bool (a YAML `true` is not a threshold)."""
    return _finite(v) and v >= 0


def load_config(path):
    """Return thresholds, realert_hours, branches, history_full_days and per-key repeat minutes.

    The per-key map also carries accepted_realert_hours when explicitly configured (a planner option, not an alert key).
    A missing file uses defaults. An unreadable or invalid config raises CollectError.
    """
    th = dict(DEFAULTS)
    realert = DEFAULT_REALERT_HOURS
    per_key = DEFAULT_REALERT_MINUTES.copy()
    history_days = DEFAULT_HISTORY_FULL_DAYS
    branches = {}
    p = Path(path)
    if p.exists():
        try:
            doc = yaml.safe_load(p.read_text())
        except (OSError, ValueError, yaml.YAMLError) as e:
            raise CollectError(f"config {p}: {e}")
        if doc is None:
            doc = {}
        if not isinstance(doc, dict):
            raise CollectError(f"config {p}: not a mapping")
        for k in doc:
            if k not in ("thresholds", "realert_hours", "accepted_realert_hours", "realert_minutes", "branches", "history_full_days",
                         "watchdog"):
                raise CollectError(f"config {p}: unknown key {k}")
        t = doc.get("thresholds")
        if t is not None:
            if not isinstance(t, dict):
                raise CollectError(f"config {p}: thresholds is not a mapping")
            for k, v in t.items():
                if k not in DEFAULTS:
                    raise CollectError(f"config {p}: unknown threshold {k}")
                if not _number(v):
                    raise CollectError(f"config {p}: threshold {k} is not a finite number >= 0 ({v!r})")
                th[k] = v
        if "realert_hours" in doc:
            realert = doc["realert_hours"]
            if not _number(realert):
                raise CollectError(f"config {p}: realert_hours is not a finite number >= 0 ({realert!r})")
        if "accepted_realert_hours" in doc:
            hours = doc["accepted_realert_hours"]
            if not _number(hours):
                raise CollectError(f"config {p}: accepted_realert_hours is not a finite number >= 0 ({hours!r})")
            per_key["accepted_realert_hours"] = hours
        if "realert_minutes" in doc:
            intervals = doc["realert_minutes"]
            if not isinstance(intervals, dict):
                raise CollectError(f"config {p}: realert_minutes is not a mapping")
            for key, minutes in intervals.items():
                if not isinstance(key, str) or not key:
                    raise CollectError(f"config {p}: realert_minutes keys must be non-empty strings ({key!r})")
                if key not in ALERT_KEYS:
                    known = ", ".join(sorted(ALERT_KEYS))
                    raise CollectError(f"config {p}: unknown realert_minutes key {key!r}; known keys: {known}")
                if type(minutes) is not int or minutes <= 0:
                    raise CollectError(f"config {p}: realert_minutes.{key} must be a positive integer ({minutes!r})")
                per_key[key] = minutes
        if "history_full_days" in doc:
            history_days = doc["history_full_days"]
            if not _number(history_days):
                raise CollectError(f"config {p}: history_full_days is not a finite number >= 0 ({history_days!r})")
        b = doc.get("branches")
        if b is not None:
            if not isinstance(b, dict) or not all(isinstance(k, str) and isinstance(v, str) and v for k, v in b.items()):
                raise CollectError(f"config {p}: branches is not a lane -> branch map of strings")
            branches = b
        try:
            orchwatch.load(doc.get("watchdog"))  # validated here too, so a bad section fails the run like any other config error
        except orchwatch.ConfigError as e:
            raise CollectError(f"config {p}: {e}")
    return th, realert, branches, history_days, per_key


def load_watchdog(path):
    """The `watchdog:` settings of the config file (m7-retrotool24; defaults when the file or the section is missing)."""
    p = Path(path)
    doc = None
    if p.exists():
        try:
            doc = yaml.safe_load(p.read_text())
        except (OSError, ValueError, yaml.YAMLError) as e:
            raise CollectError(f"config {p}: {e}")
    try:
        return orchwatch.load(doc.get("watchdog") if isinstance(doc, dict) else None)
    except orchwatch.ConfigError as e:
        raise CollectError(f"config {p}: {e}")


def run_watchdog(args, orch, cfg_path, data, alerts, now):
    """m7-retrotool24: the wake watchdog (tools/orch/orchwatch.py) on a sending run (--notify-agent) or a dry run. Never fails the run."""
    if not (args.notify_agent or args.dry_run):
        return None
    try:
        return orchwatch.check(alerts, data.get("last_poll"), now, orch, load_watchdog(cfg_path),
                               lambda cmd: _run(cmd, timeout=HERDR_TIMEOUT_S), dry_run=args.dry_run)
    except Exception as e:
        print(f"flowreport: warning: watchdog skipped: {type(e).__name__}: " + " ".join(str(e).split())[:200], file=sys.stderr)
        return None


def _servbot_panes(repo):
    """{lane: branch-or-None} from config/servbot.yaml `panes:` and its overlay (enabled coder panes only: those with a `lane:` and not
    `enabled: false`)."""
    p = Path(repo) / "config" / "servbot.yaml"
    try:
        doc = cfgoverlay.load(p)   # with its untracked overlay of per-day choices (enabled, model), m7-cfgsplit1
    except cfgoverlay.OverlayError as e:
        raise CollectError(f"{p}: {e}")
    if not isinstance(doc, dict) or not isinstance(doc.get("panes") or {}, dict):
        raise CollectError(f"{p}: no `panes:` mapping")
    lanes = {}
    for pane in (doc.get("panes") or {}).values():
        if isinstance(pane, dict) and pane.get("lane") and pane.get("enabled") is not False:
            lanes[pane["lane"]] = pane.get("branch")
    return lanes


# Servbot's defaults (core.DEFAULT_MODELS / DEFAULT_EFFORTS).
SERVBOT_DEFAULT_MODELS = {k: {"agent": a, "provider": p} for k, a, p in
                         (("haiku", "claude", "anthropic"), ("sonnet", "claude", "anthropic"),
                          ("opus", "claude", "anthropic"), ("codex", "codex", "openai"))}
SERVBOT_DEFAULT_EFFORTS = ("low", "medium", "high", "xhigh", "max")


def label_values_mirror(raw):
    """core.parse_labels' pane/alias labels: normalized text, no reserved/derived keys."""
    if raw is None:
        return {}
    if not isinstance(raw, dict):
        raise ValueError("labels must be a mapping")
    out = {}
    for k, v in raw.items():
        if not isinstance(k, str) or not re.fullmatch(r"[a-z][a-z0-9_]{0,30}", k) or k in ("model", "effort", "role", "agent", "provider"):
            raise ValueError("unusable label name")
        if isinstance(v, bool) or not isinstance(v, (str, int, float)) or not str(v).strip():
            raise ValueError("label value must be a word or number")
        out[k] = str(v).strip()
    return out


def effort_mirror(efforts, value, ordered=True):
    """core.parse_effort's normalization and exact/ordered check."""
    if value is None or value == "":
        return None
    value = str(value).strip().replace(" ", "")
    base = value[2:] if ordered and value.startswith(">=") else value
    if base not in efforts:
        raise ValueError("effort must name a queue effort")
    return value


def label_config(doc):
    """Normalize the raw models before pane_labels, as core.load_config does."""
    core = servbot_core()
    efforts = doc.get("efforts") or SERVBOT_DEFAULT_EFFORTS
    raw = doc.get("models")
    if core is not None:
        try:
            models = core.parse_models("flowreport", raw, efforts)
        except core.Usage as e:
            raise CollectError(str(e)) from e
    else:
        # Mirror parse_models' validation too: malformed config is a collection error.
        models = {}
        raw = SERVBOT_DEFAULT_MODELS if raw is None else raw
        try:
            if not isinstance(raw, dict) or not raw:
                raise ValueError("models must be a nonempty mapping")
            for name, spec in raw.items():
                if not isinstance(name, str) or not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*", name):
                    raise ValueError(f"unusable model name {name!r}")
                if not isinstance(spec, dict):
                    raise ValueError(f"model {name}: needs agent or model mapping")
                if "model" in spec:
                    continue
                if set(spec) - {"agent", "provider"} or spec.get("agent") not in ("claude", "codex", "agy"):
                    raise ValueError(f"model {name}: needs agent claude, codex or agy; an alias needs model")
                agent = spec["agent"]
                provider = spec.get("provider", {"claude": "anthropic", "codex": "openai", "agy": "google"}[agent])
                if not isinstance(provider, str) or not provider.strip():
                    raise ValueError(f"model {name}: provider must be a name")
                models[name] = {"agent": agent, "provider": provider.strip()}
            for name, spec in raw.items():
                if "model" in spec:
                    if set(spec) - {"model", "effort", "labels"}:
                        raise ValueError(f"alias {name}: may have only model, effort and labels")
                    target = spec["model"]
                    if not isinstance(target, str) or target not in models or "model" in raw[target]:
                        raise ValueError(f"alias {name}: model {target!r} is not a real model of models")
                    models[name] = dict(models[target], alias_of=target,
                                        effort=effort_mirror(efforts, spec.get("effort")), labels=label_values_mirror(spec.get("labels")))
        except (KeyError, ValueError, TypeError) as e:
            raise CollectError(f"models: {e}") from e
    return {"models": models, "efforts": efforts}


def pane_labels_mirror(cfg, pane):
    """core.pane_labels for a normalized config, when Servbot cannot be imported."""
    name = pane.get("model", pane.get("tier"))
    m = cfg["models"][name]
    model = m.get("alias_of", name)
    effort = m.get("effort")
    if pane.get("effort") is not None:
        effort = effort_mirror(cfg["efforts"], pane["effort"], ordered=False)
    elif effort and effort.startswith(">="):
        raise ValueError("a pane needs one exact effort from the queue")
    return dict(model=model, effort=effort, labels=dict(m.get("labels") or {}) | label_values_mirror(pane.get("labels")),
                **cfg["models"][model])


def task_matches(c, task):
    """Servbot pick_next's task_labels / labels_mismatch, including legacy task aliases."""
    cfg = c.get("label_config") or {"models": {}, "efforts": SERVBOT_DEFAULT_EFFORTS}
    pane = c.get("dispatch_labels") or {"model": c["model"]}
    core = servbot_core()
    if core is not None:
        row = dict(task, labels=json.dumps(task["labels"])) if isinstance(task.get("labels"), dict) else task
        return core.labels_mismatch(cfg, core.task_labels(cfg, row), pane) is None
    raw = task.get("labels") or {}
    if isinstance(raw, str):
        try:
            raw = json.loads(raw)
        except ValueError:
            raw = {}
    raw = raw if isinstance(raw, dict) else {}
    model = task.get("model")
    m = cfg["models"].get(model) or {}
    effort = task.get("effort")
    if m.get("alias_of"):
        model, effort, raw = m["alias_of"], effort or m.get("effort"), dict(m.get("labels") or {}) | raw
    if model is not None and model != pane["model"]:
        return False
    have = pane.get("effort")
    if effort is not None:
        if have is None:
            return False
        if effort.startswith(">="):
            es = cfg["efforts"]
            if have not in es or effort[2:] not in es or es.index(have) < es.index(effort[2:]):
                return False
        elif effort != have:
            return False
    return all((pane.get(k) if k in ("agent", "provider") else (pane.get("labels") or {}).get(k)) == v for k, v in raw.items())


def _servbot_coders(repo, role="code"):
    """The enabled coder panes of config/servbot.yaml `panes:` as [{"pane", "model", "lane", "kind", "worktrees", "never"}] (a coder pane
    names `Coder rules` in its `sections:` or has a `lane:`; `enabled: false` panes are left out). One shared queue (user 2026-11-26): a coder
    takes any ready task of its model that is unbound or bound to its own lane, so the idle alert follows these panes, not the lanes.
    `kind`, `worktrees` and `never` are what Servbot's `load_panes` gives its dispatcher's identity check: the model's agent (None when the
    model cannot be resolved, which Servbot refuses), the resolved worktree paths relative to `root:` (None for `worktree: task`) and the
    `never_dispatch` pattern (`dispatchable()`, m7-flowalert1fix). `dispatch_labels` and `label_config` retain the normalized labels and
    model aliases for task matching (core.pick_next with cfg), including effort, free labels, agent and provider.
    With role='review', return enabled panes whose sections include `Reviewer rules` instead."""
    p = Path(repo) / "config" / "servbot.yaml"
    try:
        doc = cfgoverlay.load(p)   # with its untracked overlay of per-day choices (enabled, model), m7-cfgsplit1
    except cfgoverlay.OverlayError as e:
        raise CollectError(f"{p}: {e}")
    if not isinstance(doc, dict) or not isinstance(doc.get("panes") or {}, dict):
        raise CollectError(f"{p}: no `panes:` mapping")
    cfg = label_config(doc)
    core = servbot_core()
    label_errors = (KeyError, ValueError, TypeError) + ((core.Usage,) if core is not None else ())
    root = (p.parent / os.path.expanduser(str(doc.get("root") or "."))).resolve()
    never = doc.get("never_dispatch") or r"orchestrator"
    coders = []
    for name, pane in (doc.get("panes") or {}).items():
        if not isinstance(pane, dict) or pane.get("enabled") is False or not isinstance(pane.get("model"), str):
            continue
        sections = pane.get("sections") or []
        matches_role = "Reviewer rules" in sections if role == "review" else "Coder rules" in sections or pane.get("lane")
        if matches_role:
            try:
                labels = core.pane_labels(cfg, pane) if core is not None else pane_labels_mirror(cfg, pane)
            except label_errors:
                labels = {"model": pane["model"], "agent": None}
            kind = labels["agent"]
            if pane.get("kind") is not None and pane.get("kind") != kind:
                kind = None  # Servbot refuses a pane whose kind disagrees with its model's agent
            wt = pane.get("worktree")
            wt = [wt] if isinstance(wt, str) else wt
            wts = None if wt == ["task"] else [str((root / os.path.expanduser(x)).resolve()) for x in wt] \
                if isinstance(wt, list) and wt and all(isinstance(x, str) and x and x != "task" for x in wt) else []
            coders.append({"pane": str(name), "model": labels["model"], "lane": pane.get("lane"), "kind": kind, "worktrees": wts,
                           "never": never, "dispatch_labels": labels, "label_config": cfg})
    return coders


def _worktree_branches(repo):
    """{worktree path: branch} from `git worktree list --porcelain`."""
    rc, out = _git(repo, "worktree", "list", "--porcelain")
    res, cur = {}, None
    for line in out.splitlines():
        if line.startswith("worktree "):
            cur = line[9:].strip()
        elif line.startswith("branch ") and cur:
            res[cur] = line[7:].strip().replace("refs/heads/", "", 1)
    return res


def resolve_branches(lanes, branches_cfg, tasks, wt_branches):
    """lane -> branch: the pane's `branch:`, else config `branches:`, else the lane's newest task's worktree looked up in git."""
    res = {}
    for lane, br in lanes.items():
        if not br:
            br = branches_cfg.get(lane)
        if not br:
            mine = [t for t in tasks if t.get("lane") == lane and t.get("worktree")]
            if mine:
                wt = max(mine, key=lambda t: t["seq"])["worktree"]
                br = wt_branches.get(wt) or os.path.basename(wt.rstrip("/")).replace("MML1-", "", 1)
        res[lane] = br
    return res


def park_times(path, queue, tasks):
    """Return the latest park time for each currently parked coder task, if recorded."""
    started = {t["id"]: t.get("started") for t in tasks if t.get("role") == "code" and t.get("state") == "parked"}
    times = {}
    if not started:
        return times
    try:
        with path.open(errors="replace") as events:
            for line in events:
                fields = line.split(maxsplit=4)
                if len(fields) < 5 or fields[1:3] != ["task-park", f"queue={queue}"]:
                    continue
                task_id = fields[3].removeprefix("id=")
                if task_id not in started:
                    continue
                try:
                    ts = datetime.fromisoformat(fields[0]).timestamp()
                except ValueError:
                    continue
                # Event timestamps are rounded down to seconds. Ignore an earlier attempt's park.
                if started[task_id] is None or ts >= math.floor(started[task_id]):
                    times[task_id] = ts
    except OSError:
        pass  # Without the log, compute() can still use the open jobs' creation times.
    return times


# Servbot's events that end a task's stay on its pane: it parks (the pane is freed and the row's `pane` cleared), finishes or goes back
_PANE_OUT = ("task-park", "task-done", "task-failed", "task-cancelled", "task-released", "task-retry", "task-back")


def pane_work(path, queue):
    """{pane: {"task": id, "since": time, "until": time or None}}: the latest stay of a task on each pane, from Servbot's events log: a
    `task-start ... pane=P` (a first start or a `resumed` one alike) until that task's next park, finish, failure, cancel, release or
    return to the queue (`until` None: still there). A parked task's row keeps no pane and no finish time, so the rows alone lose the
    work a pane did on resumed tasks (m7-orchtools1: mml-coder2 "free for 2h32m" while it worked two resumed tasks). A later
    `task-start` on the pane replaces the entry. Missing log: {}."""
    out, at = {}, {}
    try:
        with path.open(errors="replace") as events:
            for line in events:
                fields = line.split()
                if len(fields) < 4 or fields[2] != f"queue={queue}" or not fields[3].startswith("id="):
                    continue
                kind = fields[1]
                if kind != "task-start" and kind not in _PANE_OUT:
                    continue
                try:
                    ts = datetime.fromisoformat(fields[0]).timestamp()
                except ValueError:
                    continue
                task_id = fields[3].removeprefix("id=")
                if kind == "task-start":
                    pane = next((f.removeprefix("pane=") for f in fields[4:] if f.startswith("pane=")), None)
                    if pane:
                        out[pane] = {"task": task_id, "since": ts, "until": None}
                        at[task_id] = pane
                else:
                    pane = at.pop(task_id, None)
                    if pane and out[pane]["task"] == task_id and out[pane]["until"] is None:
                        out[pane]["until"] = ts
    except OSError:
        pass  # without the log the rows decide alone, as before
    return out


def servbot_core():
    """Servbot's own `core` module (its rules: `blockers`, `claim_overlap`, `pre_review_hold`), from the import path, else from $SERVBOT_SRC or
    ~/servbot (the checkout the `servbot` command runs). None when neither has it."""
    try:
        from servbot import core
        return core
    except ImportError:
        pass
    src = str(Path(os.environ.get("SERVBOT_SRC") or Path.home() / "servbot"))
    if not (Path(src) / "servbot" / "core.py").is_file():
        return None
    if src not in sys.path:
        sys.path.insert(0, src)
    try:
        from servbot import core
        return core
    except ImportError:
        return None


# Servbot's events that move a task into or out of a state whose claims block others (core.HOLDING: running, parked, ready), and `servbot after`.
_HOLD_IN = ("task-start", "task-park", "task-ready")
_HOLD_OUT = ("task-done", "task-failed", "task-cancelled", "task-released")
_HOLD_NONE = ("task-add", "task-retry", "task-back")      # into queued (or added): no claim held, and leaving it unblocks nothing


def _task_events(path, queue):
    """{task id: [(time, event)]} in log order from Servbot's events log, for the events above. Missing log: {}."""
    kinds = {*_HOLD_IN, *_HOLD_OUT, *_HOLD_NONE, "task-after"}
    out = {}
    try:
        with path.open(errors="replace") as events:
            for line in events:
                fields = line.split(maxsplit=4)
                if len(fields) < 4 or fields[1] not in kinds or fields[2] != f"queue={queue}":
                    continue
                try:
                    ts = datetime.fromisoformat(fields[0]).timestamp()
                except ValueError:
                    continue
                out.setdefault(fields[3].removeprefix("id="), []).append((ts, fields[1]))
    except OSError:
        pass
    return out


def _latest_attempt(row, events):
    """(start, tail) of task row `row`'s latest attempt (m7-teamdocs1fix3, review m7-teamdocs1fix2 r1 P2): `start` is the later of its last
    `task-start` in the log and the row's `started` (whole seconds), `tail` the events after that start (after the logged start, at or after
    `started`). An earlier attempt's exit or return never stands in for this one's. (None, ()) when it never started."""
    logged = max((i for i, (_, ev) in enumerate(events) if ev == "task-start"), default=None)
    start = events[logged][0] if logged is not None else None
    if row["started"] is not None and (start is None or math.floor(row["started"]) > start):
        start = math.floor(row["started"])
    if start is None:
        return None, ()
    first = logged + 1 if logged is not None else 0
    return start, [(ts, ev) for ts, ev in events[first:] if ts >= start]


def _attempt_exits(tail):
    """[(time, event)] of the tail's events after the attempt's exit from its holding state: the exit itself (`task-done`, `-failed`,
    `-cancelled`, `-released` while running, parked or ready), then the queued moves after it. A queued event before the first exit is an
    earlier attempt's, logged in the start's second ahead of a start the log does not show."""
    holding, out = True, []
    for ts, ev in tail:
        if ev in _HOLD_IN:
            holding = True
        elif ev in _HOLD_OUT:
            if holding:
                out.append((ts, ev))
            holding = False
        elif ev in _HOLD_NONE and out:
            out.append((ts, ev))
    return out


def released_claims_at(o, events, now):
    """When task row `o` (not holding now) last stopped holding its claims, or 0 if it never held them: the `task-done`, `task-failed`,
    `task-cancelled` or `task-released` event of its latest attempt (_latest_attempt: only events after its latest start) that came while it
    held them (running, parked or ready). A task cancelled or failed while only queued never held them (review m7-teamdocs1fix r1 P2 #2), and
    a release to queued leaves `finished` unset (P2 #1). Where the log cannot show that attempt's exit the clock starts late (fewer alerts):
    a finished task counts from `finished` when it is not older than that start, any other from `now`; an earlier attempt's exit never counts
    (review m7-teamdocs1fix2 r1 P2)."""
    start, tail = _latest_attempt(o, events)
    if start is None:
        return 0
    out = [ts for ts, ev in _attempt_exits(tail) if ev in _HOLD_OUT]
    if out:
        return max(out)
    return o["finished"] if o["finished"] is not None and o["finished"] >= start else now


def requeued_at(t, events, now):
    """When queued task row `t` last came back to the queue from a state it could not be dispatched from (`task-released` from running,
    `task-retry` from failed or cancelled, `task-back` from done by its pre-review check), or 0. Its wait before that was no coder's idle
    time. Only its latest attempt counts (_latest_attempt): a task that started but whose return after that start is not in the log counts
    from `now` (late, fewer alerts), never from an earlier attempt's return (review m7-teamdocs1fix2 r1 P2)."""
    if t["state"] != "queued":
        return 0
    start, tail = _latest_attempt(t, events)
    if start is None:
        return 0
    back = [ts for ts, ev in _attempt_exits(tail) if ev in ("task-released", "task-retry", "task-back")]
    return max(back) if back else now


def _open_tip_tasks(db, queue):
    """Task IDs covered by an open tip in `queue` (tasks, fixes, contained). Empty when the tips table does not exist."""
    if not db.execute("SELECT 1 FROM sqlite_master WHERE type='table' AND name='tips'").fetchone():
        return set()
    cols = {r["name"] for r in db.execute("PRAGMA table_info(tips)")}
    has_contained = "contained" in cols
    out = set()
    for tip in db.execute("SELECT * FROM tips WHERE queue=? AND state='open'", (queue,)):
        for col in ("tasks", "fixes", *(["contained"] if has_contained else [])):
            out.update(json.loads(tip[col] or "[]"))
    return out


_BLOCKER_DEP_RE = re.compile(r"^dependency (\S+) is (queued|ready|running|parked)$")
_BLOCKER_MERGE_RE = re.compile(r"^merge dependency (\S+) is (queued|ready|running|parked|done); ")
_BLOCKER_CODE_RE = re.compile(r"^code dependency (\S+) is done but its commits ")
_BLOCKER_CLAIM_RE = re.compile(r"^claim .+ overlaps .+ held by (\S+)$")
_BLOCKER_PREREVIEW_PENDING_RE = re.compile(r"^the pre-review check of (\S+) has not run yet$")
_BLOCKER_PREREVIEW_RETRY_RE = re.compile(r"^(\S+) is back with its lane for its pre-review check's findings ")


def _live_followup(task, by_id, core, db, held, open_tip_tasks, visiting, why=None):
    """A queue or claim wait is benign unless a dependency chain has stopped. Uses Servbot's `core.blockers()` directly so
    follow-ups waiting on a done task whose tip was dropped or never landed do not count as alive."""
    if task is None or task["id"] in visiting:
        return False
    if task["state"] in ("running", "parked"):
        return True
    if task["state"] not in ("queued", "ready"):
        return False
    why = core.blockers(db, task, held) if why is None else why
    if not why:
        return True
    seen = visiting | {task["id"]}
    for reason in why:
        m = _BLOCKER_DEP_RE.match(reason)
        if m:
            if not _live_followup(by_id.get(m.group(1)), by_id, core, db, held, open_tip_tasks, seen):
                return False
            continue
        m = _BLOCKER_MERGE_RE.match(reason)
        if m:
            dep_id, state = m.group(1), m.group(2)
            if state == "done":
                if dep_id not in open_tip_tasks:
                    return False
            elif not _live_followup(by_id.get(dep_id), by_id, core, db, held, open_tip_tasks, seen):
                return False
            continue
        m = _BLOCKER_CODE_RE.match(reason)
        if m:
            if m.group(1) not in open_tip_tasks:
                return False
            continue
        m = _BLOCKER_CLAIM_RE.match(reason)
        if m:
            if not _live_followup(by_id.get(m.group(1)), by_id, core, db, held, open_tip_tasks, seen):
                return False
            continue
        if _BLOCKER_PREREVIEW_PENDING_RE.match(reason) or _BLOCKER_PREREVIEW_RETRY_RE.match(reason):
            continue
        return False
    return True


def servbot_runnable(db_path, queue, events_path=None, core=None, now=None, roles=("code",), waiting=None):
    """{task id: runnable since} for the queued and ready tasks of `roles` in `queue` that Servbot would dispatch now: `core.blockers()` (Servbot's own
    rule, so the two cannot drift: dependencies done, no dependency review that asked for changes, no pre-review hold, no claim overlapping a
    running, parked or ready task's) finds nothing. The database is opened read-only. `since` is the latest real transition out of a blocking
    state (m7-teamdocs1fix2): the task's ready time (`ready_at`, else its creation), its own return to the queue (requeued_at), its
    dependencies' finish, their pre-review check's pass,
    its last `servbot after` (a CHANGES dependency replaced) and the moment any task whose claims overlap its own stopped holding them
    (released_claims_at: finished, failed, cancelled or released while running, parked or ready); a blocked wait is never charged to a coder.
    None when Servbot's module or database cannot be read (the free-coder and ready-review checks are then skipped)."""
    core = core or servbot_core()
    if core is None or not Path(db_path).is_file():
        return None
    now = time.time() if now is None else now
    events = _task_events(Path(events_path) if events_path else Path(db_path).resolve().with_name("events.log"), queue)
    try:
        db = sqlite3.connect(f"file:{Path(db_path).resolve()}?mode=ro", uri=True, timeout=30)
    except sqlite3.Error:
        return None
    try:
        db.row_factory = sqlite3.Row
        rows = db.execute("SELECT * FROM tasks WHERE queue=?", (queue,)).fetchall()
        passed = {r["task"]: r["updated"] for r in db.execute("SELECT task, updated FROM prereview WHERE state='passed'")}
        held = core.holders(db, queue)
        open_tip_tasks = _open_tip_tasks(db, queue) if waiting is not None else set()
        by_id = {r["id"]: r for r in rows}
        out = {}
        for t in rows:
            if waiting is not None and t["role"] == "code" and t["state"] in ("running", "parked", "done"):
                waiting.add(t["id"])
            if t["role"] not in roles or t["state"] not in ("queued", "ready"):
                continue
            why = core.blockers(db, t, held)
            if why:
                if waiting is not None and t["role"] == "code" and _live_followup(t, by_id, core, db, held, open_tip_tasks, set(), why=why):
                    waiting.add(t["id"])
                continue
            own = events.get(t["id"], ())
            marks = [t["ready_at"] or t["created"], max((ts for ts, ev in own if ev == "task-after"), default=0), requeued_at(t, own, now)]
            for dep in json.loads(t["deps"] or "[]"):
                marks += [(by_id[dep]["finished"] or 0) if dep in by_id else 0, passed.get(dep, 0)]
            claims = json.loads(t["claims"] or "[]")
            for o in rows:
                if o["id"] != t["id"] and o["state"] not in core.HOLDING and \
                        any(core.claim_overlap(c, oc) for c in claims for oc in json.loads(o["claims"] or "[]")):
                    marks.append(released_claims_at(o, events.get(o["id"], ()), now))
            out[t["id"]] = max(marks)
        return out
    except sqlite3.Error:
        return None
    finally:
        db.close()


def herdr_agents():
    """Every agent `herdr agent list` shows (a list of dicts), read once. None means Herdr is unavailable."""
    try:
        rc, out, _ = _run(["herdr", "agent", "list"], timeout=5)
        if rc:
            return None
        agents = json.loads(out)["result"]["agents"]
    except (CollectError, ValueError, KeyError, TypeError):
        return None
    if not isinstance(agents, list) or not all(isinstance(a, dict) for a in agents):
        return None
    return agents


def idle_agents(agents):
    """The idle or done agents of `herdr_agents()` with the ids the pane check needs; None stays None."""
    if agents is None:
        return None
    return [a for a in agents if a.get("agent_status") in ("idle", "done")
            and isinstance(a.get("pane_id"), str) and isinstance(a.get("terminal_id"), str)
            and type(a.get("state_change_seq")) is int]


def idle_panes():
    """Read Herdr once. None means the check is unavailable, an empty list means no idle agents."""
    return idle_agents(herdr_agents())


def read_visible(panes, tasks):
    """The idle agents `panes` (None stays None), those of a running task with their pane's `visible` text, read as orch_wake's
    `agent_visible()` does, at most 5 s each. A pane that cannot be read gets no text, so it counts as plainly idle."""
    if panes is None:
        return None
    running = [t for t in tasks if t.get("state") == "running"]
    ids, names = {t.get("pane_id") for t in running}, {t.get("pane") for t in running if not t.get("pane_id")}
    out = []
    for a in panes:
        if a["pane_id"] in ids or (isinstance(a.get("name"), str) and a["name"] in names):
            try:
                rc, text, _ = _run(["herdr", "agent", "read", a.get("name") or a["pane_id"], "--source", "visible"], timeout=5)
            except CollectError:
                rc, text = 1, ""
            a = dict(a, visible="" if rc else text)
        out.append(a)
    return out


def servbot_herdr():
    """Servbot's own `herdr` module (its one agent-record parser, `parse_agent`, and `Unusable`), found as `servbot_core()` finds `core`
    (read-only import). None when Servbot's source cannot be imported: `agent_states()` then uses `parse_agent_mirror()`."""
    if servbot_core() is None:
        return None
    try:
        from servbot import herdr
    except ImportError:
        return None
    return herdr if callable(getattr(herdr, "parse_agent", None)) and isinstance(getattr(herdr, "Unusable", None), type) else None


class Unusable(ValueError):
    """`parse_agent_mirror()` refuses an agent record (Servbot's `herdr.Unusable`)."""


def _herdr_id(v):
    """A pane or terminal id as Servbot's `herdr._id` takes it: a nonempty string without whitespace or control characters."""
    return isinstance(v, str) and re.fullmatch(r"\S+", v) is not None


def parse_agent_mirror(rec):
    """An exact mirror of the identity rules of Servbot's `herdr.parse_agent(rec)` (no pinned pane or terminal), used only when Servbot's module
    cannot be imported: `pane_id` an id (`\\S+`), `terminal_id` absent or an id, `agent` a nonempty string, `name` a string or null/absent,
    `terminal_title_stripped` a string, `cwd` a nonempty absolute path, `agent_session` absent/null or an object whose `value` is a string or
    null; else raises Unusable. Returns the fields `agent_states()` reads, under Servbot's keys."""
    if not isinstance(rec, dict):
        raise Unusable("not an object")
    if not _herdr_id(rec.get("pane_id")):
        raise Unusable("pane_id")
    term = rec.get("terminal_id") if "terminal_id" in rec else None
    if "terminal_id" in rec and not _herdr_id(term):
        raise Unusable("terminal_id")
    kind = rec.get("agent")
    if not isinstance(kind, str) or not kind:
        raise Unusable("agent")
    name = rec.get("name")
    if name is not None and not isinstance(name, str):
        raise Unusable("name")
    title = rec.get("terminal_title_stripped")
    if not isinstance(title, str):
        raise Unusable("terminal_title_stripped")
    cwd = rec.get("cwd")
    if not isinstance(cwd, str) or not cwd or not os.path.isabs(cwd):
        raise Unusable("cwd")
    sess = rec.get("agent_session")
    if sess is not None and not isinstance(sess, dict):
        raise Unusable("agent_session")
    sv = sess.get("value") if isinstance(sess, dict) else None
    if sv is not None and not isinstance(sv, str):
        raise Unusable("agent_session value")
    status = rec.get("agent_status")
    ready = rec.get("interactive_ready")
    if ready is not None and not isinstance(ready, bool):
        ready = False
    return {"terminal": term, "agent": kind, "name": name, "title": title, "cwd": cwd,
            "status": status if isinstance(status, str) else None, "ready": ready}


def agent_states(agents, herdr=False):
    """{agent name: record} for the usable named agents of `herdr agent list`, as Servbot's dispatcher reads them (`Dispatcher.agents()`):
    each record goes through Servbot's own `herdr.parse_agent` (`servbot_herdr()`; pass `herdr=None` for the mirror, or a module), a record it
    refuses (`Unusable`) is dropped, and the first kept record of a nonempty name wins, so a refused record never shadows a later usable
    one. A record is {"agent", "terminal" (None when absent), "title", "cwd", "status" (a string, else None), "ready" (`interactive_ready`:
    a bool; absent or null None; another type False)}. None when Herdr is unavailable: the starvation check is then skipped, as Servbot's
    pass stops (m7-flowalert1fix)."""
    if agents is None:
        return None
    if herdr is False:
        herdr = servbot_herdr()
    parse, refused = (herdr.parse_agent, herdr.Unusable) if herdr is not None else (parse_agent_mirror, Unusable)
    found = {}
    for rec in agents:
        try:
            a = parse(rec)
        except refused:
            continue
        if a["name"] and a["name"] not in found:
            found[a["name"]] = {k: a[k] for k in ("agent", "terminal", "title", "cwd", "status", "ready")}
    return found


def dispatchable(c, a):
    """Whether Servbot's dispatcher (`Dispatcher.consider()`) would send to coder pane `c` (`_servbot_coders()`) given its Herdr record `a`
    (`agent_states()`): an agent of that name, the identity check (`Dispatcher.identity()`: the agent kind is the pane's, its cwd is one of
    the pane's worktrees, neither title nor name matches `never_dispatch`), a terminal id, status idle or done and `interactive_ready`
    True (False or not reported: not free). The running-task test comes first, in the caller."""
    if a is None or c.get("kind") is None or a.get("agent") != c["kind"]:
        return False
    if c.get("worktrees") is not None and os.path.realpath(a["cwd"]) not in c["worktrees"]:
        return False
    never = c.get("never") or r"orchestrator"
    if re.search(never, a.get("title") or "", re.I) or re.search(never, c["pane"], re.I):
        return False
    if a.get("terminal") is None:
        return False
    return a.get("status") in ("idle", "done") and a.get("ready") is True


def _project_slug(cwd):
    """Claude Code's projects folder name for a working directory: every character but a letter or digit becomes `-`."""
    return re.sub(r"[^A-Za-z0-9]", "-", cwd)


def last_usage(path, chunk=262144, limit=8 << 20):
    """The newest main-thread `usage` record of a Claude Code session log (`*.jsonl`), read backwards from the end in chunks (at most `limit`
    bytes): {"tokens": input + cache read + cache write, "at": its timestamp (epoch) or None}. Subagent (`isSidechain`) records and records
    whose sum is 0 (a synthetic message) are skipped. None when the file is unreadable or holds no such record (a fresh session)."""
    try:
        with open(path, "rb") as f:
            f.seek(0, os.SEEK_END)
            end = size = f.tell()
            tail = b""
            while end > 0 and size - end < limit:
                start = max(0, end - chunk)
                f.seek(start)
                buf = f.read(end - start) + tail
                lines = buf.split(b"\n")
                tail = lines[0] if start > 0 else b""  # a line cut by the chunk start is finished by the next chunk
                for line in reversed(lines[1:] if start > 0 else lines):
                    if b'"usage"' not in line:
                        continue
                    try:
                        rec = json.loads(line)
                    except ValueError:
                        continue
                    msg = rec.get("message") if isinstance(rec, dict) else None
                    u = msg.get("usage") if isinstance(msg, dict) else None
                    if not isinstance(u, dict) or rec.get("isSidechain") or rec.get("type") != "assistant":
                        continue
                    n = sum(v for v in (u.get("input_tokens"), u.get("cache_read_input_tokens"), u.get("cache_creation_input_tokens"))
                            if type(v) is int)
                    if n <= 0:
                        continue
                    at = None
                    try:
                        at = datetime.fromisoformat(str(rec.get("timestamp")).replace("Z", "+00:00")).timestamp()
                    except ValueError:
                        pass
                    return {"tokens": n, "at": at}
                end = start
    except OSError:
        return None
    return None


def orch_context(agents, name=ORCH_AGENT, projects=None):
    """The orchestrator's context size at zero tokens: Herdr names the pane (`name`) and the Claude Code session it runs now
    (`agent_session.value`, updated on /clear and on a cycle), so the log is `<projects>/<slug of the pane's cwd>/<session>.jsonl` (else that
    session id in any project folder). A coder's or reviewer's log is never picked: it carries another session id, even in the same folder.
    {"pane", "session", "path", "tokens", "at"}; tokens None when the log has no usage record yet; None when Herdr or the pane is unavailable."""
    if agents is None:
        return None
    a = next((x for x in agents if x.get("name") == name), None)
    sess = (a or {}).get("agent_session")
    sid = sess.get("value") if isinstance(sess, dict) else None
    if not isinstance(sid, str) or not re.fullmatch(r"[\w.-]+", sid):
        return None
    projects = Path(projects) if projects is not None else CLAUDE_PROJECTS
    path = projects / _project_slug(str(a.get("cwd") or "")) / f"{sid}.jsonl"
    if not path.is_file():
        path = next(iter(sorted(projects.glob(f"*/{sid}.jsonl"))), path)
    u = last_usage(path) if path.is_file() else None
    return {"pane": name, "session": sid, "path": str(path), "tokens": u and u["tokens"], "at": u and u["at"]}


def bare_task(tid):
    """The bare task name of a Servbot id: `mml-m7-foo-r2` -> (`foo`, 2); no attempt -> (`foo`, None)."""
    s = re.sub(r"^(?:mml-)?(?:m7-)?", "", (tid or "").strip())
    m = re.fullmatch(r"(.+?)-r(\d+)", s)
    return (m.group(1), int(m.group(2))) if m else (s, None)


# The carry note's task (1), an attempt written apart (2: `foo r1's review`) and the rest of its parenthesis (3), where a linked
# review report (`m7-foo-r2-review.md`) names the one review carried (m7-harden4 row 3, harden3 review P2 #5).
CARRIED_ITEM = re.compile(r"Also first \(carried P3s? from (?:the )?`?([\w.-]+?)(?: r(\d+))?`?(?:'s)? review([^)\n]*)", re.I)
REVIEW_LINK = re.compile(r"(?<![\w.-])((?:mml-)?[\w.-]+-review\d*)\.md\b")


def carried_by_note(revs, created, name, att, rest):
    """The one CHANGES review a brief's carry note carries (m7-harden4 row 3, harden3 review P2 #5), as a set: NAME's review whose
    report REST links (by its id, `mml-` aside; of attempt ATT when the note names one; two candidates = none), else the latest of NAME's reviews (of attempt ATT, or of the one NAME's own
    `-rN` gives) finished before the brief was CREATED. Only that review: another attempt's CHANGES review stays an alert."""
    bare, own = bare_task(name)
    ok = [r for r in revs if r["finished"] < created]
    att = int(att) if att else own
    links = REVIEW_LINK.findall(rest or "")
    if links:                   # the linked review, when it is NAME's (a link to another task's review carries nothing)
        ids = {re.sub(r"^mml-", "", x) for x in links}
        hits = [r for r in ok if re.sub(r"^mml-", "", r["id"]) in ids and bare_task(r["of"])[0] == bare]
        # m7-harden4fix (harden4 review P2 #2): an explicit attempt picks the link that agrees with it (a link to another attempt
        # is a comparison, never a second carry); at most one review per note, so two candidates left are ambiguous: none
        if att is not None:
            hits = [r for r in hits if (bare_task(r["of"])[1] or 1) == att]
        return {hits[0]["id"]} if len(hits) == 1 else set()
    mine = [r for r in ok if bare_task(r["of"])[0] == bare and (att is None or (bare_task(r["of"])[1] or 1) == att)]
    if not mine:
        return set()
    return {max(mine, key=lambda r: (r["finished"], r.get("seq") or 0))["id"]}


CARRIED_BULLET_RE = re.compile(
    r"^\s*-\s+(?:(\d{4})-)?(\d{2}-\d{2}\s+\d{2}:\d{2})\s+(?:mml-)?(?:m7-)?([\w.-]+?)(?:-r(\d+)| r(\d+))?(?:\s+review)?\s+CHANGES\b(.*)$",
    re.I,
)
CARRIED_RULING_RE = re.compile(
    r"\b(?:carried|carry(?:\s+and\s+merge)?|overruled|accepted(?:\s+as\b|\s*\()|ruled\b[^.\n]*?\b(?:carry|carried|merge))\b",
    re.I,
)
CARRIED_NEGATION_RE = re.compile(r"\b(?:not\s+carried|not\s+accepted|needs?\s+fix\s+round|fix\s+round\s+required)\b", re.I)


def _bullet_ts_for_review(year_s, mmdd_hhmm, finished):
    """Resolve a bullet timestamp (`YYYY-MM-DD HH:MM` or `MM-DD HH:MM`) against a review's finish time.
    When the year is omitted, pick the review's local year (or year + 1 for a Dec -> Jan wrap) so the bullet falls
    no earlier than `finished - 60` and within 30 days after `finished`; return None otherwise."""
    if year_s:
        try:
            return time.mktime(time.strptime(f"{year_s}-{mmdd_hhmm}", "%Y-%m-%d %H:%M"))
        except (ValueError, OverflowError):
            return None
    fin_year = time.localtime(finished).tm_year
    for y in (fin_year, fin_year + 1):
        try:
            ts = time.mktime(time.strptime(f"{y}-{mmdd_hhmm}", "%Y-%m-%d %H:%M"))
        except (ValueError, OverflowError):
            continue
        if finished - 60 <= ts <= finished + 30 * DAY:
            return ts
    return None


def carried_reviews(tasks, table_text, briefs):
    """The ids of CHANGES reviews whose findings were all carried (m7-harden3, carried row 2, orchestrator 2026-11-22): either
    TABLE_TEXT (`.team/orch/carried-findings.md`) has a row whose status starts with the word `carried` (`carried -> harden6`) that names the reviewed task's bare name as a
    whole token (with the attempt, when the row names one: `fnname8 r1`), written (its local `YYYY-MM-DD HH:MM`) no earlier
    than the review finished, and the review is the latest CHANGES review of that task finished by then; or TABLE_TEXT has a
    bullet ruling (`- [YYYY-]MM-DD HH:MM TASK[-rN| rN] [review] CHANGES ... <carry/accepted/overruled ruling>`, m7-flowunmerged20a);
    or a code task created after the review finished has a brief (BRIEFS: {path: text}) with an `Also first (carried P3s from X's review` item that
    names this review (carried_by_note: its linked report, else X's attempt's or X's latest CHANGES review before the brief). Anything else, a missing table included, is not carried."""
    revs = [t for t in tasks if t.get("role") == "review" and t.get("state") == "done" and t.get("of")
            and isinstance(t.get("finished"), (int, float)) and parse_verdict(t.get("note")) == "changes"]
    out = set()
    rows = []
    bullets = []
    for line in (table_text or "").splitlines():
        if line.lstrip().startswith("|"):
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            # m7-harden6 r1 row 3: the status may name where the findings went (`carried -> harden6`, `carried (harden6)`)
            if len(cells) < 3 or not re.match(r"carried(?![\w-])", cells[-1], re.I):
                continue
            try:
                ts = time.mktime(time.strptime(cells[0], "%Y-%m-%d %H:%M"))
            except (ValueError, OverflowError):
                continue
            rows.append((ts, cells[1]))
            continue
        bm = CARRIED_BULLET_RE.match(line)
        if bm:
            year_s, mmdd_hhmm, name, att1, att2, rest = bm.groups()
            if CARRIED_RULING_RE.search(rest) and not CARRIED_NEGATION_RE.search(rest):
                bare, own = bare_task(name)
                named = int(att1 or att2) if (att1 or att2) else own
                bullets.append((year_s, mmdd_hhmm, bare, named))
    for ts, subject in rows:
        if not re.search(r"\breviews?\b", subject, re.I):
            continue
        by_bare = {}
        for r in revs:
            bare, att = bare_task(r["of"])
            m = re.search(rf"(?<![\w-])(?:mml-)?(?:m7-)?{re.escape(bare)}(?:-r(\d+)| r(\d+))?(?![\w-])", subject)
            if not m or r["finished"] > ts + 60:       # the row's time has minutes only
                continue
            named = m.group(1) or m.group(2)
            if named is not None and int(named) != (att or 1):
                continue
            if bare not in by_bare or (r["finished"], r.get("seq") or 0) > (by_bare[bare]["finished"], by_bare[bare].get("seq") or 0):
                by_bare[bare] = r
        out |= {r["id"] for r in by_bare.values()}
    for year_s, mmdd_hhmm, b_bare, b_att in bullets:
        best = None
        for r in revs:
            bare, att = bare_task(r["of"])
            if bare != b_bare:
                continue
            if b_att is not None and b_att != (att or 1):
                continue
            ts = _bullet_ts_for_review(year_s, mmdd_hhmm, r["finished"])
            if ts is None or r["finished"] > ts + 60:
                continue
            if best is None or (r["finished"], r.get("seq") or 0) > (best["finished"], best.get("seq") or 0):
                best = r
        if best is not None:
            out.add(best["id"])
    for t in tasks:
        text = briefs.get(t.get("brief")) if t.get("role") == "code" and t.get("brief") else None
        if not text:
            continue
        for name, att, rest in CARRIED_ITEM.findall(text):
            out |= carried_by_note(revs, t.get("created") or 0, name, att, rest)
    return out


def read_carried(orch, tasks):
    """carried_reviews() over `ORCH/carried-findings.md` and the briefs of the code tasks created after some CHANGES review."""
    try:
        table = (Path(orch) / "carried-findings.md").read_text(errors="replace")
    except OSError:
        table = None
    ends = [t["finished"] for t in tasks if t.get("role") == "review" and isinstance(t.get("finished"), (int, float))
            and parse_verdict(t.get("note")) == "changes"]
    briefs = {}
    if ends:
        first = min(ends)
        for t in tasks:
            b = t.get("brief")
            if t.get("role") == "code" and b and (t.get("created") or 0) > first and b not in briefs:
                try:
                    briefs[b] = _read_text(Path(b)) if Path(b).is_file() else None
                except OSError:
                    briefs[b] = None
    return carried_reviews(tasks, table, briefs)


FOLLOWUP_STATES = frozenset(("queued", "ready", "running", "parked", "done"))


def _review_start(r):
    """When a review task started, or None (unknown start) when `started` is absent, invalid, or after `finished`."""
    finished = r["finished"]
    started = r.get("started")
    if _finite(started) and started <= finished:
        return started
    return None


def _task_stem(tid):
    """Strip a trailing `-rN` attempt suffix from a task id."""
    if not isinstance(tid, str) or not tid:
        return ""
    m = re.fullmatch(r"(.+)-r[0-9]+", tid)
    return m.group(1) if m else tid


_FIX_STEM_RE = re.compile(r"^(.+)fix([1-9][0-9]*)$")


def _is_fix_id(candidate_id, target_id):
    """True when candidate_id is target_id's stem plus `fixN` (N >= 1), or a higher fix round `<base>fixM` (M > N)
    for a target `<base>fixN`, with optional `-rK` attempt."""
    target_stem = _task_stem(target_id)
    cand_stem = _task_stem(candidate_id)
    if not target_stem or not cand_stem:
        return False
    if re.fullmatch(re.escape(target_stem) + r"fix[1-9][0-9]*", cand_stem):
        return True
    tm = _FIX_STEM_RE.fullmatch(target_stem)
    cm = _FIX_STEM_RE.fullmatch(cand_stem) if tm else None
    return bool(tm and cm and cm.group(1) == tm.group(1) and int(cm.group(2)) > int(tm.group(2)))


def unhandled_reviews(tasks, tips, now, limit, max_age_hours, carried=frozenset(), *, runnable=None):
    """Recent latest verdicts per target, minus unblocked linked follow-ups and carried reviews (CARRIED, m7-harden3)."""
    latest = {}
    for t in tasks:
        if t.get("role") != "review" or t.get("state") != "done" or not t.get("of") or not _finite(t.get("finished")):
            continue
        if (t.get("note") or "").strip() not in ("VERDICT: CHANGES REQUESTED", "VERDICT: APPROVE"):
            continue
        target = t["of"]
        if target not in latest or (t["finished"], t["seq"]) > (latest[target]["finished"], latest[target]["seq"]):
            latest[target] = t
    overdue = {target: r for target, r in latest.items()
               if r["note"].strip() == "VERDICT: CHANGES REQUESTED"
               and (now - r["finished"]) / 60 > limit
               and (now - r["finished"]) / 3600 <= max_age_hours
               and r["id"] not in carried}
    for tip in tips:
        if tip.get("state") not in ("open", "merged"):
            continue
        for target in tip.get("tasks") or []:
            if target in overdue and _finite(tip.get("created")) and tip["created"] > overdue[target]["finished"]:
                del overdue[target]
        # a tip whose `--fixes` names the reviewed task is its follow-up whenever it was recorded (m7-orchtool2): t230 named
        # stgpair2fix-r1 before that review's verdict came, and the alert repeated after the tip merged
        for target in tip.get("fixes") or []:
            overdue.pop(target, None)
    if not overdue:
        return []

    # collect includes live queue waits for this check only, empty on read failure.
    # Direct callers without a database can still reject direct CHANGES links.
    changes = {t["id"] for t in tasks if t.get("role") == "review" and t.get("state") == "done"
               and re.search(r"^VERDICT: CHANGES REQUESTED$", t.get("note") or "", re.M)}
    candidates = [t for t in tasks if t.get("role") == "code"
                  and (t.get("state") not in ("queued", "ready") or
                       (t["id"] in runnable if runnable is not None else
                        not changes.intersection(t.get("deps") or [])))]
    attempts = {}
    for t in candidates:
        if isinstance(t.get("id"), str) and (match := re.fullmatch(r"(.+)-r([0-9]+)", t["id"])):
            stem, number = match.groups()
            attempts[stem] = max(attempts.get(stem, 0), int(number))
    for target in list(overdue):
        if match := re.fullmatch(r"(.+)-r([0-9]+)", target):
            stem, number = match.groups()
            if attempts.get(stem, 0) > int(number):
                del overdue[target]
    if not overdue:
        return []

    review_starts = {target: _review_start(r) for target, r in overdue.items()}
    known_starts = [s for s in review_starts.values() if s is not None]
    oldest_start = min(known_starts) if known_starts else None
    for t in candidates:
        if t.get("state") not in FOLLOWUP_STATES:
            continue
        deps = set(t.get("deps") or [])
        raw_created = t.get("created")
        created = raw_created if _finite(raw_created) else None
        # Explicit links on eligible tasks clear a review even with an unknown start.
        # Time-based matching (`<stem>fixN` or brief reference) requires a known review start (`started <= finished`); an unknown
        # start never falls back to `finished` (m7-flowfollow1fix1).
        for target, r in list(overdue.items()):
            r_start = review_starts[target]
            if (r["id"] in deps
                    or (created is not None and created > r["finished"] and target in deps)
                    or (r_start is not None and created is not None and created > r_start and _is_fix_id(t.get("id"), target))):
                del overdue[target]
        if not overdue:
            break
        if oldest_start is None or created is None or created <= oldest_start or not t.get("brief"):
            continue
        brief = Path(t["brief"])
        # The brief's filename or a literal reference within it may identify the review.
        references = {brief.name}
        try:
            text = _read_text(brief) if brief.is_file() else None
        except OSError:
            text = None
        if text:
            references.update(token.rsplit("/", 1)[-1].rstrip(".") for token in re.findall(r"[\w./-]+", text))
            # A shared stem abbreviated in a pair of explicit filenames, on one line.
            for stem, run in re.findall(
                    r"^Follow-up of (m7-[\w-]+) \(read \.team/\1-(r[0-9]+)-report\.md and -\2-review\.md\)",
                    text, re.M):
                target = f"mml-{stem}-{run}"
                if target in overdue and overdue[target].get("report") and (
                        Path(overdue[target]["report"]).name == f"{stem}-{run}-review.md"
                        and review_starts[target] is not None and created > review_starts[target]):
                    del overdue[target]
        for target, r in list(overdue.items()):
            r_start = review_starts[target]
            if r_start is not None and created > r_start and r.get("report") and Path(r["report"]).name in references:
                del overdue[target]
    return list(overdue.values())


def held_tips(orch):
    """[{id, rev, lane, why, since}] of orch_automerge.py's CHECK FAILED holds (`checkfailed.json`; m7-demtrip1: a tip the demotion tripwire
    held has its list in `why`). A missing or broken file is no holds."""
    try:
        d = json.loads((Path(orch) / "checkfailed.json").read_text())
    except (OSError, ValueError):
        return []
    if not isinstance(d, dict):
        return []
    return [{"id": k, "rev": v.get("rev"), "lane": v.get("lane"), "why": v.get("why"), "since": v.get("since")}
            for k, v in sorted(d.items()) if isinstance(v, dict)]


TIP_MERGING_MINUTES = 180
_MERGETIP_HEADER_BYTES_RE = re.compile(rb"(?:^|\n)=== \d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2} ")
_MERGETIP_HEADER_RE = re.compile(r"^=== (\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}) (?:(batch) of (\d+): (.+?)|(\S+) ([0-9a-f]{40}))\s*$")
_MERGETIP_TERMINAL_RE = re.compile(
    r"^(?:CHECK FAILED\b|MERGE REFUSED\b|BATCH FAILED\b|BATCH merged \S+ [0-9a-f]{40} as [0-9a-f]{40}|tip [0-9a-f]{40} already in |MERGE CONFLICT in )",
    re.M,
)
_MERGETIP_BUILD_RE = re.compile(r"^BATCH build on ", re.M)
_MERGETIP_DROPPED_RE = re.compile(r"^BATCH dropped \S+ ([0-9a-f]{40}):", re.M)


def active_merge(orch):
    """{"since": epoch, "revs": [sha, ...]} while tools/orch/mergetip.sh holds `.team/orch/mergetip.lock` and its last `=== ` header in
    `mergetip.log` names an unfinished merge; None when idle, dead, unreadable, unparseable, or already finished."""
    orch = Path(orch)
    try:
        with open(orch / "mergetip.lock", "rb") as f:
            try:
                fcntl.flock(f, fcntl.LOCK_SH | fcntl.LOCK_NB)
            except OSError as e:
                if e.errno not in (errno.EAGAIN, errno.EACCES, errno.EWOULDBLOCK):
                    return None
            else:
                fcntl.flock(f, fcntl.LOCK_UN)
                return None
    except OSError:
        return None
    try:
        with open(orch / "mergetip.log", "rb") as f:
            f.seek(0, os.SEEK_END)
            pos = f.tell()
            buf = b""
            limit = 32 * 1024 * 1024
            read_total = 0
            idx = -1
            while pos > 0 and read_total < limit:
                step = min(256 * 1024, pos, limit - read_total)
                pos -= step
                f.seek(pos)
                buf = f.read(step) + buf
                read_total += step
                matches = list(_MERGETIP_HEADER_BYTES_RE.finditer(buf))
                if matches:
                    idx = matches[-1].start()
                    if buf[idx:idx + 1] == b"\n":
                        idx += 1
                    break
            if idx == -1:
                return None
            text = buf[idx:].decode("utf-8", errors="replace")
    except OSError:
        return None
    header, _, rest = text.partition("\n")
    m = _MERGETIP_HEADER_RE.match(header)
    if not m or _MERGETIP_TERMINAL_RE.search(rest):
        return None
    try:
        since = time.mktime(time.strptime(m.group(1), "%Y-%m-%d %H:%M:%S"))
    except ValueError:
        return None
    if m.group(2) == "batch":
        count = int(m.group(3))
        items = [x.strip() for x in m.group(4).split(";") if x.strip()]
        if count < 1 or len(items) != count:
            return None
        revs = set()
        for item in items:
            im = re.fullmatch(r"(\S+)\s+([0-9a-f]{40})", item)
            if not im:
                return None
            revs.add(im.group(2).lower())
        builds = list(_MERGETIP_BUILD_RE.finditer(rest))
        tail = rest[builds[-1].start():] if builds else rest
        for dm in _MERGETIP_DROPPED_RE.finditer(tail):
            revs.discard(dm.group(1).lower())
    else:
        revs = {m.group(6).lower()}
    return {"since": since, "revs": sorted(revs)} if revs else None


def progress_rows(repo, n=2, branch=None):
    """[{date, commit, done}] of the last `n` rows of the integration branch's docs/progress.csv (`git show`, so a dirty tree is not read); done = total
    MATCHING + FAKEMATCH + PS1EXACT functions (a row from before the FAKEMATCH or PS1EXACT columns reads them as 0, as tools/progress.py does)."""
    rc, out = _git(repo, "show", f"{branch or integration_branch()}:docs/progress.csv")
    if rc != 0 or not out.strip():
        return []
    rows = []
    for r in csv.DictReader(io.StringIO(out), restval="0"):
        try:
            rows.append({"date": r["date"], "commit": r["commit"],
                         "done": int(r.get("total_funcs_matching") or 0) + int(r.get("total_funcs_fakematch") or 0)
                         + int(r.get("total_funcs_ps1exact") or 0)})
        except (KeyError, ValueError):
            continue
    return rows[-n:]


def merge_time_of(tip, commit_ts=None):
    """When a merged tip LANDED (m7-retrotool35; retro 2026-12-19, Rework 12-12 #1): Servbot's `closed` time, which it records when the
    merge is on the integration branch. The merge commit's committer time is when the merge candidate was MADE (automerge builds it, then
    gates it, often while the coder's last `servbot done` is still to come): reading it made `latency.median` -1304 s on 2026-12-19
    (t1227: commit 1304 s before its task finished, closed 4564 s after). The commit time (COMMIT_TS) is a fallback for a tip with no
    numeric `closed`; None when neither is known (the tip is left out of the latency, never counted as 0)."""
    closed = tip.get("closed")
    if isinstance(closed, (int, float)) and not isinstance(closed, bool):
        return float(closed)
    return commit_ts


CT_DIGITS = 12                   # at most 12 digits (to year ~33658); real `%ct` times have 10 (~1.8e9)
CT_RE = re.compile(r"[0-9]+")   # ASCII digits only: `\d` and int() would also take other scripts' digits, `_` and a sign


def parse_ct(text):
    """Git's `%ct` (committer date, UNIX timestamp: git-log(1) PRETTY FORMATS) as one decimal integer (m7-retrotool35fix2; contract row
    (e)). The one accepted form: the stripped text is 1 to CT_DIGITS ASCII digits. Returns (seconds, None), or (None, reason) for
    every other form: a fraction ("1.5"), an exponent ("1e9"), nan/inf, a sign ("-5", "+5"), `_` separators, non-ASCII digits, inner
    spaces, empty text, or more than CT_DIGITS digits. float() took the first five as times. The length bound runs before int(), so
    Python's int-string conversion limit (4300 digits) is never met (m7-retrotool35fix3); a ValueError/OverflowError from int()
    anyway gives the same out-of-range reason, never an exception."""
    if not text:
        return None, "no time"
    if not CT_RE.fullmatch(text):
        return None, f"unparsed {text[:40]!r} (not a decimal integer)"
    too_long = f"out-of-range {text[:40]!r} (not an integer of at most {CT_DIGITS} digits)"
    if len(text) > CT_DIGITS:
        return None, too_long
    try:
        return int(text), None
    except (ValueError, OverflowError):
        return None, too_long


def merge_commit_time(repo, tip):
    """The fallback merge time of a merged tip with no numeric `closed`: the committer time of its `merged_as` commit. Returns
    (seconds, None), or (None, reason) when it cannot be read (m7-retrotool35fix1: the reason is shown as a GAP, never dropped):
    no `merged_as`, `git log` exiting non-zero, or output `parse_ct()` refuses (empty, not one decimal integer, out of range)."""
    closed = tip.get("closed")
    head = "no `closed` time" if closed is None else f"`closed` {closed!r} is not a number"
    sha = tip.get("merged_as")
    if not sha:
        return None, f"{head} and no `merged_as` commit"
    rc, out = _git(repo, "log", "-1", "--format=%ct", sha)
    if rc != 0:
        return None, f"{head}; `git log -1 --format=%ct {sha}` exited {rc}"
    text = out.strip()
    if not text:
        return None, f"{head}; `git log -1 --format=%ct {sha}` printed no time"
    secs, why = parse_ct(text)
    if why:
        return None, f"{head}; `git log -1 --format=%ct {sha}` printed {why}"
    return float(secs), None


REVIEW_RANGE_HEADER_RE = re.compile(
    r"^[ \t>*_-]*(?:Reviewed\b|Review\s+range\b:?|Range\b:?|Tree\b:?|Worktree\b:?|MML1?\b:?)([^\n]*?)[`*]*\b([0-9a-fA-F]{7,40})\.\.([0-9a-fA-F]{7,40})\b",
    re.M | re.I,
)
REVIEW_RANGE_WORDS_RE = re.compile(
    r"^[ \t>*_-]*Range\b:?[ \t]*BASE[ \t]+([0-9a-fA-F]{7,40})[^\n]*?\.\.[ \t]*tip[ \t]+([0-9a-fA-F]{7,40})\b",
    re.M | re.I,
)
REVIEW_AT_BASE_RE = re.compile(
    r"^[ \t>*_-]*Reviewed\b[^\n]*?\bat\s+[`*]*([0-9a-fA-F]{7,40})[`*]*[^\n]*?\bBASE\s+[`*]*([0-9a-fA-F]{7,40})\b",
    re.M | re.I,
)
REVIEW_EMPTY_RE = re.compile(
    r"^[ \t>*_-]*(?:Review\s+range|Range)\s*[:=]\s*(?:none\b|empty\b|[^\n]*\(empty:\s*report only\))",
    re.M | re.I,
)
REVIEW_OTHER_RE = re.compile(r"\b(?:comparisons?|compar(?:e|ed|ing)|known[- ]good|baselines?|control|versus|vs\.?)\b", re.I)
MJS_HOST_STATES = frozenset(("online", "offline", "draining", "paused", "disabled", "down"))
SLOTS_RE = re.compile(r"^([0-9]+)/([0-9]+)$")
MERGE_LOG_RE = re.compile(
    r"^([0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}) merged (\S+) ([0-9a-fA-F]{7,40}) as ([0-9a-fA-F]{7,40})(?:\s|\(|$)"
)
MERGE_LOG_CANDIDATE_RE = re.compile(r"^([0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}) merged\b")
TASK_SUBJECT_RE = re.compile(r"(?<![\w-])m7-([\w-]+?)(?:(?:-r| r)(\d+))?(?![\w-])")
CAT_FILE_COMMIT_RE = re.compile(r"^([0-9a-f]{40}) commit$")
CHERRY_PICKED_RE = re.compile(r"^\(cherry picked from commit ([0-9a-f]{40})\)\s*$", re.I | re.M)
REBUILD_PAIR_RE = re.compile(r"^([0-9a-f]{7,40})\s+(?:SQUASHED-into-)?([0-9a-f]{7,40})(?:\s+(.*))?$", re.I)
REBUILD_SQUASH_RE = re.compile(r"\bsquash of ([0-9a-f]{7,40})\.\.([0-9a-f]{7,40})\s*=\s*([0-9a-f]{7,40})\b", re.I)
REBUILD_HAND_SQUASH_RE = re.compile(r"\bhand squash of ([0-9a-f]{7,40})\.\.([0-9a-f]{7,40})\b", re.I)
REBUILD_SUMMARY_RE = re.compile(
    r"^(?:old tip [0-9a-f]{7,40} -> new tip [0-9a-f]{7,40}|squash [0-9a-f]{7,40} \(|wrote refs/|tree identical:)",
    re.I,
)
UNMERGED_ACK_RE = re.compile(r"^([A-Za-z0-9][A-Za-z0-9._-]*)\s+([0-9a-fA-F]{7,40})\s+(\S.*)$")
LIVE_TASK_STATES = frozenset(("queued", "ready", "running", "parked"))
LIVE_BRIEF_BRANCH_RE = re.compile(
    r"\*\*Step 0:\*\*[^\n]*?\bon (?:the new local |its EXISTING |the )?branch\s+([A-Za-z0-9][A-Za-z0-9._/-]*)",
    re.I,
)
VERSIONED_BRANCH_RE = re.compile(r"^(.+)-(\d+)\.(\d+)$")


def _legacy_integration_branches(branch, local_refs):
    """Return earlier versioned sibling branches (e.g. `<prefix>-1.0` when `branch` is `<prefix>-2.0`) in `local_refs`."""
    m = VERSIONED_BRANCH_RE.match(branch or "")
    if not m:
        return []
    prefix, cur = m.group(1), (int(m.group(2)), int(m.group(3)))
    out = []
    for ref in sorted(local_refs):
        if ref == branch:
            continue
        rm = VERSIONED_BRANCH_RE.match(ref)
        if rm and rm.group(1) == prefix and (int(rm.group(2)), int(rm.group(3))) < cur:
            out.append(ref)
    return out
PATCH_ID_LINE_RE = re.compile(r"^([0-9a-f]{40})\s+([0-9a-f]{40})$")
ZERO_PATCH_ID = "0" * 40


def parse_review_range(text):
    """Extract the reviewed `(base, tip)` hex commit range(s) from a review report's header lines.
    Returns `("ranges", [(base, tip), ...])`, `("empty", None)` for an explicit empty/report-only range,
    or `("unreadable", reason)` when no valid reviewed range header is found."""
    if not isinstance(text, str) or not text.strip():
        return "unreadable", "empty review file"
    pairs = []

    def add_pair(b, t):
        b, t = b.lower(), t.lower()
        for i, (eb, et) in enumerate(pairs):
            if (et.startswith(t) or t.startswith(et)) and (eb.startswith(b) or b.startswith(eb)):
                pairs[i] = (b if len(b) > len(eb) else eb, t if len(t) > len(et) else et)
                return
        pairs.append((b, t))

    if ".." in text:
        for m in REVIEW_RANGE_HEADER_RE.finditer(text):
            prefix, b, t = m.group(1), m.group(2), m.group(3)
            eol = text.find("\n", m.end())
            rest = text[m.end():eol if eol >= 0 else len(text)]
            first_clause = re.split(r"[.;!?](?:\s|$)", rest.lstrip("`*"), maxsplit=1)[0]
            if REVIEW_OTHER_RE.search(prefix) or REVIEW_OTHER_RE.search(first_clause):
                continue
            add_pair(b, t)
        if not pairs:
            for m in REVIEW_RANGE_WORDS_RE.finditer(text):
                add_pair(m.group(1), m.group(2))
    if not pairs:
        for m in REVIEW_AT_BASE_RE.finditer(text):
            add_pair(m.group(2), m.group(1))
    if pairs:
        return "ranges", pairs
    # A positive declaration in the reviewed-at header only. Real ranges win above.
    if not re.search(r"^(?:Review range|Range):", text, re.M | re.I) and re.search(
            r"^Reviewed [^\n]*?, at `[0-9a-f]{40}`\. BASE and TIP are identical(?:;|\.|$)", text, re.M):
        return "empty", None
    if REVIEW_EMPTY_RE.search(text):
        return "empty", None
    return "unreadable", "no reviewed range header (`Reviewed ... A..B` or `Range: A..B`)"


def _resolve_git_commits(repo, shas):
    """Batch-resolve candidate hex SHAs to full 40-char commit SHAs (or None if missing/ambiguous/non-commit)."""
    uniq = sorted({s.lower() for s in shas if isinstance(s, str) and s})
    if not uniq:
        return {}
    rc, out = _git_stdin(repo, "\n".join(uniq) + "\n", "cat-file", "--batch-check=%(objectname) %(objecttype)")
    if rc != 0:
        raise CollectError(f"git cat-file --batch-check failed (exit {rc})")
    lines = out.splitlines()
    if len(lines) != len(uniq):
        raise CollectError(f"git cat-file --batch-check returned {len(lines)} line(s) for {len(uniq)} input(s)")
    resolved = {}
    for sha, line in zip(uniq, lines):
        m = CAT_FILE_COMMIT_RE.fullmatch(line.strip())
        resolved[sha] = m.group(1) if m else None
    return resolved


def parse_rebuild_maps(orch_dir):
    """Read `.team/orch/rebuild-map-*.txt` files. Returns `(pairs, squashes, gaps)` where:
    - `pairs`: list of `(old_sha, new_sha)` lowercase hex strings
    - `squashes`: list of `(start_sha, end_sha, new_sha)` lowercase hex strings
    - `gaps`: list of unreadable-dict records for any unreadable file or unrecognized non-comment line."""
    pairs, squashes, gaps = [], [], []
    if not orch_dir:
        return pairs, squashes, gaps
    od = Path(orch_dir)
    if not od.is_dir():
        return pairs, squashes, gaps
    for path in sorted(od.glob("rebuild-map-*.txt")):
        try:
            text = path.read_text(encoding="utf-8", errors="replace")
        except OSError as e:
            gaps.append({"review": path.name, "task": path.name, "report": str(path),
                         "reason": f"cannot read {path}: {e}"})
            continue
        for lineno, raw in enumerate(text.splitlines(), 1):
            line = raw.strip()
            if not line:
                continue
            if line.startswith("#"):
                for sm in REBUILD_SQUASH_RE.finditer(line):
                    squashes.append((sm.group(1).lower(), sm.group(2).lower(), sm.group(3).lower()))
                continue
            pm = REBUILD_PAIR_RE.match(line)
            if pm:
                old_s, new_s, rest = pm.group(1).lower(), pm.group(2).lower(), pm.group(3) or ""
                pairs.append((old_s, new_s))
                for hm in REBUILD_HAND_SQUASH_RE.finditer(rest):
                    squashes.append((hm.group(1).lower(), hm.group(2).lower(), new_s))
                continue
            if REBUILD_SUMMARY_RE.match(line):
                continue
            gaps.append({"review": path.name, "task": path.name, "report": str(path),
                         "reason": f"{path.name}:{lineno}: unparsed rebuild-map line"})
    return pairs, squashes, gaps


def parse_unmerged_ack(orch_dir):
    """Read `.team/orch/unmerged-ack.txt` (`TASK SHA reason` per line). Missing file returns `([], [])`.
    Unreadable file or malformed non-comment line fails closed as a GAP entry."""
    entries, gaps = [], []
    if not orch_dir:
        return entries, gaps
    p = Path(orch_dir) / "unmerged-ack.txt"
    if not p.exists():
        return entries, gaps
    try:
        text = p.read_text(encoding="utf-8", errors="replace")
    except OSError as e:
        gaps.append({"review": p.name, "task": p.name, "report": str(p),
                     "reason": f"cannot read {p}: {e}"})
        return entries, gaps
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        m = UNMERGED_ACK_RE.match(line)
        if not m:
            gaps.append({"review": p.name, "task": p.name, "report": str(p),
                         "reason": f"{p.name}:{lineno}: expected `TASK SHA reason`"})
            continue
        entries.append({"task": m.group(1), "sha": m.group(2).lower(), "reason": m.group(3).strip()})
    return entries, gaps


def _live_task_branches(tasks, lanes, wt_branches, exclude_branches):
    """Map `{branch: set(task_ids)}` for live coder tasks (`state in LIVE_TASK_STATES`).
    Prefers a scratch branch declared in the task's brief (`**Step 0:** ... on ... branch NAME`),
    falling back to `wt_branches[worktree]` then `lanes[lane]`. Never returns an excluded branch."""
    out = {}
    lanes_map = lanes or {}
    wt_map = wt_branches or {}
    for t in tasks:
        if t.get("role") != "code" or t.get("state") not in LIVE_TASK_STATES:
            continue
        tid = t.get("id")
        if not isinstance(tid, str) or not tid:
            continue
        br = None
        brief = t.get("brief")
        if isinstance(brief, str) and brief:
            try:
                with open(brief, encoding="utf-8", errors="replace") as fh:
                    head = fh.read(4096)
                bm = LIVE_BRIEF_BRANCH_RE.search(head)
                if bm:
                    br = bm.group(1).strip()
            except OSError:
                pass
        if not br and isinstance(t.get("worktree"), str) and t["worktree"]:
            br = wt_map.get(t["worktree"])
        if not br and isinstance(t.get("lane"), str) and t["lane"]:
            br = lanes_map.get(t["lane"])
        if br and br not in exclude_branches:
            out.setdefault(br, set()).add(tid)
    return out


def _git_branch_refs(repo, branch):
    """Read local heads and the frozen release tracking ref without fetching."""
    version = VERSIONED_BRANCH_RE.fullmatch(branch)
    patterns = ["refs/heads/"]
    frozen = None
    if version and version.groups()[1:] == ("2", "0"):
        frozen = f"refs/remotes/origin/{version[1]}-1.0"
        patterns.append(frozen)
    rc, out = _git(repo, "for-each-ref", "--format=%(refname) %(objectname)",
                   *patterns)
    if rc != 0:
        raise CollectError(f"git for-each-ref refs/heads/ failed (exit {rc})")
    refs = {}
    release = None
    for line in out.splitlines():
        parts = line.split()
        if len(parts) != 2 or not re.fullmatch(r"[0-9a-f]{40}", parts[1]):
            raise CollectError("malformed git for-each-ref record")
        name, sha = parts
        if name.startswith("refs/heads/"):
            refs[name.removeprefix("refs/heads/")] = sha
        elif name == frozen:
            release = sha
        else:
            raise CollectError("unexpected git for-each-ref namespace")
    return refs, release


def _commit_subjects_and_files(repo, shas):
    """Batch-fetch `(subject, files_list)` for each commit SHA in `shas`."""
    uniq = sorted({s.lower() for s in shas if isinstance(s, str) and s})
    if not uniq:
        return {}
    rc, out = _git_stdin(repo, "\n".join(uniq) + "\n",
                         "log", "--no-walk=unsorted", "--format=%x1e%H%x00%s", "--name-only", "--stdin")
    if rc != 0:
        raise CollectError(f"git log --no-walk --name-only failed (exit {rc})")
    info = {}
    for rec in out.split("\x1e"):
        if not rec:
            continue
        lines = rec.splitlines()
        if not lines or "\x00" not in lines[0]:
            continue
        sha, subj = lines[0].split("\x00", 1)
        files = [f for f in lines[1:] if f]
        info[sha.strip().lower()] = (subj, files)
    return info


def _is_claim_only_commit(subject, files):
    """Rule 1: a commit whose only changed file is `docs/claims.md` is not unmerged work."""
    return files == ["docs/claims.md"]


def _base_cherry_picks(repo, base_refs):
    """Return set of full 40-char SHAs named in `(cherry picked from commit SHA)` lines in `base_refs`."""
    rc, out = _git(repo, "log", "--grep=(cherry picked from commit ", "--fixed-strings", "--format=%b", *base_refs)
    if rc != 0:
        raise CollectError(f"git log --grep cherry-picked failed (exit {rc})")
    return {m.lower() for m in CHERRY_PICKED_RE.findall(out)}


def _base_subject_matches(repo, base_refs, wanted_subjects):
    """Return `{sha: subject}` for non-merge commits in `base_refs` whose subject is in `wanted_subjects`."""
    if not wanted_subjects:
        return {}
    rc, out = _git(repo, "log", "--no-merges", "--format=%H%x00%s", *base_refs)
    if rc != 0:
        raise CollectError(f"git log --no-merges subjects failed (exit {rc})")
    matched = {}
    for line in out.splitlines():
        if "\x00" not in line:
            continue
        sha, subj = line.split("\x00", 1)
        if subj in wanted_subjects:
            matched[sha.strip().lower()] = subj
    return matched


def _commit_patch_ids(repo, shas):
    """Compute stable git patch-ids for `shas` via `git log -m --first-parent -p` and `git patch-id --stable`,
    excluding `docs/claims.md` so a picked commit that dropped a bundled claim hunk still matches
    its original by subject and non-claims patch-id (a claims-only diff yields no patch-id).
    Passing `-m --first-parent` produces the first-parent diff for merge commits as well (matching
    `git cherry-pick -m 1`)."""
    uniq = sorted({s.lower() for s in shas if isinstance(s, str) and s})
    if not uniq:
        return {}
    rc, patch_out = _git_stdin(repo, "\n".join(uniq) + "\n",
                               "log", "--no-walk=unsorted", "-m", "--first-parent", "-p", "--format=commit %H",
                               "--stdin", "--", ".", ":(exclude)docs/claims.md")
    if rc != 0:
        raise CollectError(f"git log --no-walk -p failed (exit {rc})")
    rc2, pid_out, pid_err = _run(["git", "patch-id", "--stable"], cwd=str(repo), timeout=GIT_TIMEOUT_S, input=patch_out)
    if rc2 != 0:
        raise CollectError(f"git patch-id --stable failed (exit {rc2}): {pid_err.strip()[:200]}")
    out = {}
    for line in pid_out.splitlines():
        m = PATCH_ID_LINE_RE.match(line.strip())
        if m and m.group(1) != ZERO_PATCH_ID:
            out[m.group(2).lower()] = m.group(1).lower()
    return out


def _inspect_merge_commits(repo, merge_shas, parents):
    """Classify each merge commit in `merge_shas` by whether its resolution holds changes of its own.
    Returns `{sha: (status, detail)}` where `status` is one of:
    - `"plain"`: 2-parent merge whose `git show --remerge-diff` is empty (clean auto-merge);
    - `"changes"`: 2-parent merge whose `git show --remerge-diff` is non-empty (conflict resolution,
      extra edits, or a file in neither parent). Detail is the changed path set or None if unknown;
    - `"gap"`: octopus merge (>2 parents), git refused `--remerge-diff` (non-zero exit or stderr warning),
      or unreadable merge; never treated as merged.
    Each unique commit SHA is inspected at most once per call."""
    out = {}
    for sha in sorted({s.lower() for s in merge_shas if isinstance(s, str) and s}):
        ps = parents.get(sha, ())
        if len(ps) > 2:
            out[sha] = ("gap", f"octopus merge {sha[:9]} ({len(ps)} parents): --remerge-diff unsupported")
            continue
        rc, diff_out, err = _run(
            ["git", "show", "--remerge-diff", "--format=", "--no-color", "--no-ext-diff", sha],
            cwd=str(repo), timeout=GIT_TIMEOUT_S,
        )
        if rc != 0:
            err_line = (err or "").strip().splitlines()[0][:120] if (err or "").strip() else f"exit {rc}"
            out[sha] = ("gap", f"merge {sha[:9]}: git show --remerge-diff failed (exit {rc}): {err_line}")
            continue
        if (err or "").strip():
            err_line = err.strip().splitlines()[0][:120]
            out[sha] = ("gap", f"merge {sha[:9]}: git show --remerge-diff warned: {err_line}")
            continue
        if diff_out.strip():
            files = _parse_remerge_diff_files(diff_out)
            out[sha] = ("changes", {f["path"] for f in files} if files else None)
        else:
            out[sha] = ("plain", "")
    return out


def _merge_remerge_patch_ids(repo, merge_shas):
    """Compute stable git patch-ids of `--remerge-diff` (excluding `docs/claims.md`) for 2-parent merge commits,
    so a merge resolution landed via `git cherry-pick -m 1` after both parents were already in base matches by
    subject and remerge patch-id."""
    uniq = sorted({s.lower() for s in merge_shas if isinstance(s, str) and s})
    if not uniq:
        return {}
    chunks = []
    for sha in uniq:
        rc, diff_out, err = _run(
            ["git", "show", "--remerge-diff", "--format=commit %H", "--no-color", "--no-ext-diff",
             sha, "--", ".", ":(exclude)docs/claims.md"],
            cwd=str(repo), timeout=GIT_TIMEOUT_S,
        )
        if rc != 0:
            raise CollectError(f"git show --remerge-diff {sha[:9]} failed (exit {rc}): {(err or '').strip()[:200]}")
        chunks.append(diff_out)
    rc2, pid_out, pid_err = _run(
        ["git", "patch-id", "--stable"], cwd=str(repo), timeout=GIT_TIMEOUT_S, input="".join(chunks),
    )
    if rc2 != 0:
        raise CollectError(f"git patch-id --stable failed (exit {rc2}): {pid_err.strip()[:200]}")
    out = {}
    for line in pid_out.splitlines():
        m = PATCH_ID_LINE_RE.match(line.strip())
        if m and m.group(1) != ZERO_PATCH_ID:
            out[m.group(2).lower()] = m.group(1).lower()
    return out


_CONFLICT_START_PREFIX = "<<<<<<<"
_CONFLICT_BASE_PREFIX = "|||||||"
_CONFLICT_MID = "======="
_CONFLICT_END_PREFIX = ">>>>>>>"


def _is_conflict_marker(line):
    return (
        line == _CONFLICT_START_PREFIX or line.startswith(_CONFLICT_START_PREFIX + " ")
        or line == _CONFLICT_BASE_PREFIX or line.startswith(_CONFLICT_BASE_PREFIX + " ")
        or line == _CONFLICT_MID
        or line == _CONFLICT_END_PREFIX or line.startswith(_CONFLICT_END_PREFIX + " ")
    )


_HUNK_HDR_RE = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,\d+)? @@")


def _parse_remerge_diff_files(diff_text):
    """Parse `git -c core.quotepath=false show --remerge-diff --no-renames --format= --no-color --no-ext-diff -U3`
    output into a list of file records `{path, kind, binary, hunks}`. Returns `None` on empty or unparseable input
    (fail closed: a doubt keeps the merge reported)."""
    files = []
    cur = None
    in_hunk = False
    old_null = False
    new_null = False
    old_mode = None
    new_mode = None

    def _finish_cur():
        nonlocal cur
        if cur is None:
            return True
        if old_null and not new_null:
            cur["kind"] = "added"
        elif new_null and not old_null:
            cur["kind"] = "deleted"
        elif not cur["hunks"] and not cur["binary"] and old_mode and new_mode and old_mode != new_mode:
            cur["kind"] = "mode"
        elif not cur["binary"] and not cur["hunks"] and cur["kind"] not in ("added", "deleted", "mode"):
            return False
        files.append(cur)
        cur = None
        return True

    for line in diff_text.splitlines():
        if line.startswith("diff --git "):
            if not _finish_cur():
                return None
            rest = line[len("diff --git "):]
            if len(rest) < 5 or (len(rest) - 1) % 2 != 0:
                return None
            mid = (len(rest) - 1) // 2
            if rest[mid] != " ":
                return None
            a_part, b_part = rest[:mid], rest[mid + 1:]
            if not (a_part.startswith("a/") and b_part.startswith("b/") and a_part[2:] == b_part[2:]):
                return None
            cur = {"path": a_part[2:], "kind": "modified", "binary": False, "hunks": []}
            in_hunk = False
            old_null = False
            new_null = False
            old_mode = None
            new_mode = None
            continue
        if cur is None:
            if not line.strip():
                continue
            return None
        if line.startswith("@@ "):
            hm = _HUNK_HDR_RE.match(line)
            if not hm:
                return None
            cur["hunks"].append({"new_start": int(hm.group(1)), "lines": []})
            in_hunk = True
            continue
        if in_hunk:
            if line and line[0] in (" ", "+", "-"):
                cur["hunks"][-1]["lines"].append(line)
                continue
            if line.startswith("\\ "):
                continue
            return None
        # Header lines before first hunk
        if line.startswith("remerge CONFLICT") or line.startswith("index "):
            continue
        if line.startswith("old mode "):
            old_mode = line[len("old mode "):].strip()
            continue
        if line.startswith("new mode "):
            new_mode = line[len("new mode "):].strip()
            continue
        if line.startswith("new file mode "):
            cur["kind"] = "added"
            new_mode = line[len("new file mode "):].strip()
            continue
        if line.startswith("deleted file mode "):
            cur["kind"] = "deleted"
            old_mode = line[len("deleted file mode "):].strip()
            continue
        if line.startswith("Binary files ") or line == "GIT binary patch":
            cur["binary"] = True
            continue
        if line == "--- /dev/null":
            old_null = True
            continue
        if line == "+++ /dev/null":
            new_null = True
            continue
        if line.startswith("--- a/"):
            p_hdr = line[6:]
            if p_hdr != cur["path"] and p_hdr.rstrip("\t") != cur["path"]:
                return None
            continue
        if line.startswith("+++ b/"):
            p_hdr = line[6:]
            if p_hdr != cur["path"] and p_hdr.rstrip("\t") != cur["path"]:
                return None
            continue
        if line.startswith(("rename ", "copy ", "similarity ", "dissimilarity ")):
            return None
        return None

    if not _finish_cur() or not files:
        return None
    return files


def _extract_hunk_checks(hunk_lines):
    """From one unified diff hunk (`' '`/`'+'`/`'-'` lines), return
    `(resolved_lines, has_context, removed_alternatives)` or `None` on malformed conflict markers."""
    resolved_lines = [ln[1:] for ln in hunk_lines if ln[0] in (" ", "+")]
    has_context = any(ln[0] == " " for ln in hunk_lines)
    orig_lines = [ln[1:] for ln in hunk_lines if ln[0] in (" ", "-")]

    if not any(_is_conflict_marker(ln) for ln in orig_lines):
        alts = [orig_lines] if (orig_lines and orig_lines != resolved_lines) else []
        return resolved_lines, has_context, alts

    # Parse conflict blocks from orig_lines: alternating common segments and conflict side-lists.
    commons = [[]]
    conflicts = []
    state = "normal"
    cur_sides = None
    for ln in orig_lines:
        is_start = ln == _CONFLICT_START_PREFIX or ln.startswith(_CONFLICT_START_PREFIX + " ")
        is_base = ln == _CONFLICT_BASE_PREFIX or ln.startswith(_CONFLICT_BASE_PREFIX + " ")
        is_mid = ln == _CONFLICT_MID
        is_end = ln == _CONFLICT_END_PREFIX or ln.startswith(_CONFLICT_END_PREFIX + " ")
        if state == "normal":
            if is_start:
                cur_sides = [[]]
                state = "side1"
            elif is_base or is_mid or is_end:
                return None
            else:
                commons[-1].append(ln)
        elif state == "side1":
            if is_base:
                cur_sides.append([])
                state = "base"
            elif is_mid:
                cur_sides.append([])
                state = "side2"
            elif is_start or is_end:
                return None
            else:
                cur_sides[-1].append(ln)
        elif state == "base":
            if is_mid:
                cur_sides.append([])
                state = "side2"
            elif is_start or is_base or is_end:
                return None
            else:
                cur_sides[-1].append(ln)
        elif state == "side2":
            if is_end:
                conflicts.append(cur_sides)
                commons.append([])
                cur_sides = None
                state = "normal"
            elif is_start or is_base or is_mid:
                return None
            else:
                cur_sides[-1].append(ln)
    if state != "normal" or not conflicts:
        return None

    alts = []
    if len(conflicts) <= 3:
        combos = [list(commons[0])]
        for idx, sides in enumerate(conflicts):
            next_combos = []
            tail = commons[idx + 1]
            for prefix in combos:
                for side in sides:
                    next_combos.append(prefix + side + tail)
            combos = next_combos
        for cand in combos:
            if cand and cand != resolved_lines and cand not in alts:
                alts.append(cand)
    else:
        for idx, sides in enumerate(conflicts):
            before, after = commons[idx], commons[idx + 1]
            for side in sides:
                cand = before + side + after
                if cand and cand != resolved_lines and cand not in alts:
                    alts.append(cand)
    if orig_lines and orig_lines != resolved_lines and orig_lines not in alts:
        alts.append(orig_lines)
    return resolved_lines, has_context, alts


def _count_subseq(haystack, needle):
    """Count exact contiguous occurrences of `needle` in `haystack`."""
    n = len(needle)
    if n == 0 or n > len(haystack):
        return 0
    first = needle[0]
    count = 0
    for i in range(len(haystack) - n + 1):
        if haystack[i] == first and haystack[i:i + n] == needle:
            count += 1
    return count


def _git_ls_tree_entry(repo, rev, path):
    """Return `(mode, obj_type, sha)` for `path` at `rev`, or `None` if absent. Non-zero exit or malformed output raises CollectError."""
    rc, out, err = _run(
        ["git", "-c", "core.quotepath=false", "ls-tree", "-z", rev, "--", path],
        cwd=str(repo), timeout=GIT_TIMEOUT_S,
    )
    if rc != 0:
        raise CollectError(f"git ls-tree {rev} -- {path} failed (exit {rc}): {(err or '').strip()[:200]}")
    if not out:
        return None
    try:
        entries = gitrec.tree_entries(out, z=True)
    except gitrec.GitRecordError as e:
        raise CollectError(f"git ls-tree {rev} -- {path}: {e}") from e
    if len(entries) != 1 or entries[0].path != path:
        raise CollectError(f"git ls-tree {rev} -- {path}: unexpected entry count/path ({entries!r:.120})")
    e = entries[0]
    return e.mode, e.kind, e.oid.lower()


def _blob_seen_since_merge_base(repo, merge_sha, base_ref, path, target_mode, target_sha):
    """Return True iff `path` had exact `(target_mode, target_sha)` at some commit in `merge_base(merge_sha, base_ref)..base_ref`."""
    rc, out, err = _run(
        ["git", "merge-base", merge_sha, base_ref],
        cwd=str(repo), timeout=GIT_TIMEOUT_S,
    )
    if rc == 1:
        return False
    if rc != 0:
        raise CollectError(f"git merge-base {merge_sha[:9]} {base_ref} failed (exit {rc}): {(err or '').strip()[:200]}")
    mb = out.strip().lower()
    if not gitrec.SHA_RE.fullmatch(mb):
        return False
    rc2, log_out, log_err = _run(
        ["git", "-c", "core.quotepath=false", "log", "--raw", "--no-abbrev", "--no-renames",
         "--format=", "-z", f"{mb}..{base_ref}", "--", path],
        cwd=str(repo), timeout=GIT_TIMEOUT_S,
    )
    if rc2 != 0:
        raise CollectError(f"git log --raw {mb[:9]}..{base_ref} -- {path} failed (exit {rc2}): {(log_err or '').strip()[:200]}")
    tokens = log_out.split("\x00")
    i = 0
    while i + 1 < len(tokens):
        meta = tokens[i].lstrip("\n")
        if not meta or not meta.startswith(":"):
            i += 1
            continue
        parts = meta[1:].split()
        entry_path = tokens[i + 1]
        i += 2
        if len(parts) == 5 and entry_path == path and parts[1] == target_mode and parts[3].lower() == target_sha:
            return True
    return False


def _file_resolution_in_base_ref(repo, merge_sha, base_ref, fentry):
    """Verify that one file's remerge-diff resolution from `merge_sha` is present in `base_ref`.
    Fails closed (returns False) on any doubt."""
    path = fentry["path"]
    kind = fentry["kind"]
    merge_entry = _git_ls_tree_entry(repo, merge_sha, path)
    base_entry = _git_ls_tree_entry(repo, base_ref, path)
    if kind == "deleted":
        return merge_entry is None and base_entry is None
    if merge_entry is None:
        return False
    m_mode, m_type, m_sha = merge_entry
    if base_entry is not None and base_entry == merge_entry:
        return True
    if _blob_seen_since_merge_base(repo, merge_sha, base_ref, path, m_mode, m_sha):
        return True
    if kind == "mode":
        return base_entry is not None and base_entry[0] == m_mode and base_entry[1] == m_type
    if kind == "added":
        return False
    if fentry["binary"] or m_type != "blob" or m_mode not in ("100644", "100755"):
        return False
    if base_entry is None or base_entry[0] != m_mode or base_entry[1] != "blob":
        return False
    if not fentry["hunks"]:
        return False

    rc_m, merge_text, err_m = _run(["git", "cat-file", "-p", m_sha], cwd=str(repo), timeout=GIT_TIMEOUT_S)
    if rc_m != 0:
        raise CollectError(f"git cat-file -p {m_sha[:9]} failed (exit {rc_m}): {(err_m or '').strip()[:200]}")
    rc_b, base_text, err_b = _run(["git", "cat-file", "-p", base_entry[2]], cwd=str(repo), timeout=GIT_TIMEOUT_S)
    if rc_b != 0:
        raise CollectError(f"git cat-file -p {base_entry[2][:9]} failed (exit {rc_b}): {(err_b or '').strip()[:200]}")

    merge_lines = merge_text.splitlines()
    base_lines = base_text.splitlines()
    for hunk in fentry["hunks"]:
        hunk_lines = hunk["lines"]
        h_start = hunk["new_start"] - 1
        chk = _extract_hunk_checks(hunk_lines)
        if chk is None:
            return False
        resolved_lines, has_context, removed_alts = chk
        if not has_context or not resolved_lines:
            return False
        h_end = h_start + len(resolved_lines)
        if h_start < 0 or h_end > len(merge_lines) or merge_lines[h_start:h_end] != resolved_lines:
            return False
        # A shift must preserve the surrounding site. Require a unique
        # hunk and check the relative order of surrounding lines.
        if base_lines[h_start:h_end] != resolved_lines:
            if (_count_subseq(merge_lines, resolved_lines) != 1
                    or _count_subseq(base_lines, resolved_lines) != 1):
                return False
            pos = next(i for i, line in enumerate(base_lines)
                       if line == resolved_lines[0] and base_lines[i:i + len(resolved_lines)] == resolved_lines)
            # Unique unchanged lines outside the hunk must stay on their
            # original side. A second copy at EOF is not a resolution.
            old_counts, new_counts = Counter(merge_lines), Counter(base_lines)
            if any(old_counts[line] == 1 and new_counts[line] > 1 for line in resolved_lines):
                return False
            before = set(base_lines[:pos])
            for i, line in enumerate(merge_lines):
                if h_start <= i < h_end or old_counts[line] != 1 or new_counts[line] != 1:
                    continue
                if (i < h_start) != (line in before):
                    return False
        need = _count_subseq(merge_lines, resolved_lines)
        if need < 1 or _count_subseq(base_lines, resolved_lines) < need:
            return False
        for rem_alt in removed_alts:
            allowed = _count_subseq(merge_lines, rem_alt)
            if _count_subseq(base_lines, rem_alt) > allowed:
                return False
    return True


def _merge_resolution_in_base(repo, merge_sha, base_refs):
    """Fallback when patch-ids do not match a 2-parent merge's resolution (e.g. `git cherry-pick -m 1 -X theirs`
    without `-x` after both parents landed separately): inspect `git show --remerge-diff` content for every file
    (excluding `docs/claims.md`) and return True only when every file is provably landed in some `base_ref`."""
    rc, diff_out, err = _run(
        ["git", "-c", "core.quotepath=false", "show", "--remerge-diff", "--no-renames",
         "--format=", "--no-color", "--no-ext-diff", "-U3", merge_sha, "--", ".", ":(exclude)docs/claims.md"],
        cwd=str(repo), timeout=GIT_TIMEOUT_S,
    )
    if rc != 0:
        raise CollectError(f"git show --remerge-diff {merge_sha[:9]} failed (exit {rc}): {(err or '').strip()[:200]}")
    if (err or "").strip():
        return False
    files = _parse_remerge_diff_files(diff_out)
    if not files:
        return False
    for ref in base_refs:
        if all(_file_resolution_in_base_ref(repo, merge_sha, ref, fe) for fe in files):
            return True
    return False


def _shared_task_paths(repo, base, tip, tag):
    """Include already landed work in the declared range, even a rename's old path."""
    rc, paths = _git(repo, "log", "--diff-merges=first-parent", "--fixed-strings", "--grep=" + tag,
                     "--format=", "--name-only", "--no-renames", "-z", f"{base}..{tip}")
    if rc or (paths and not paths.endswith("\0")) or "\ufffd" in paths:
        raise CollectError(f"git log task paths failed for {tag} (exit {rc})")
    return set(paths.split("\0")) - {"", "docs/claims.md"}


def _shared_review_scope(task, base, tip):
    """A coder may explicitly restrict a shared range to an exact task subject."""
    if not task or not base or not task.get("report"):
        return None
    match = re.fullmatch(r"mml-(m7-[\w-]+)-(r[0-9]+)", task["id"])
    if not match:
        return None
    tag = " ".join(match.groups())
    declaration = (f"Review range: `{base}..{tip}`\n"
                   f"Other tasks' commits and merges of `{integration_branch()}` lie in that range. "
                   f"This task's own commits are those with `{tag}` in the subject: ")
    text = _read_text(task["report"]) or ""
    if text.count("Review range:") == 1 and "\n" + declaration in "\n" + text:
        return tag
    return None


def collect_approved_unmerged(repo, branch, tasks, tips, open_tip_revs=(), branch_merges=None,
                              orch_dir=None, lanes=None, wt_branches=None):
    """Collect approved reviews whose task commits are not in `branch` (or `mml1-1.0`), accounting for:
    1. direct ancestry in `branch`/`mml1-1.0`, `(cherry picked from commit SHA)`, same subject + patch-id, and `[docs]` claim-only commits;
    2. `.team/orch/rebuild-map-*.txt` rewrite/squash pairs (only when the target commit is in `branch`/`mml1-1.0`) and `.team/orch/unmerged-ack.txt`;
    3. tips contained in a live coder task's branch (`via BRANCH`, no alert until that task ends).
    Counts only each task's own commits (`base..tip`). Returns `(approved_data, review_tips_by_id)`."""
    approved = [t for t in tasks if t.get("role") == "review" and t.get("state") == "done"
                and parse_verdict(t.get("note")) == "approve" and _finite(t.get("finished"))]
    if not approved:
        return {"outer": [], "via": [], "acknowledged": [], "unreadable": [], "commits": 0, "unmerged_commits_total": None}, {}

    approved_ids = {r["id"] for r in approved}
    branch_merges_full = {s.lower() for s in (branch_merges or ()) if isinstance(s, str) and len(s) == 40}
    branch_merge_pfx = {}
    for s in (branch_merges or ()):
        if isinstance(s, str) and len(s) >= 7:
            sl = s.lower()
            branch_merge_pfx.setdefault(sl[:7], []).append(sl)

    def _in_branch_merges(sha):
        if not sha or len(sha) < 7 or not branch_merge_pfx:
            return False
        return any(full.startswith(sha) for full in branch_merge_pfx.get(sha[:7], ()))

    merged_tip_reviews = set()
    unverified_tips = []
    tip_shas = set()
    for tip in tips:
        if tip.get("state") != "merged":
            continue
        tip_revs = [entry["review"] for entry in (tip.get("reviews") or []) + (tip.get("contained_reviews") or [])
                    if isinstance(entry, dict) and entry.get("review") in approved_ids]
        if not tip_revs:
            continue
        mas = (tip.get("merged_as") or "").lower()
        rev = (tip.get("rev") or "").lower()
        if _in_branch_merges(mas) or _in_branch_merges(rev):
            merged_tip_reviews.update(tip_revs)
            continue
        unverified_tips.append((tip, tip_revs))
        if rev:
            tip_shas.add(rev)
        if mas:
            tip_shas.add(mas)
    if tip_shas:
        resolved_tips = _resolve_git_commits(repo, tip_shas)
        resolved_tip_vals = sorted({sha for sha in resolved_tips.values() if sha and sha not in branch_merges_full})
        unmerged_tip_set = set()
        if resolved_tip_vals:
            rc, out = _git_stdin(repo, f"^{branch}\n" + "\n".join(resolved_tip_vals) + "\n", "rev-list", "--stdin")
            if rc != 0:
                raise CollectError(f"git rev-list {branch} failed (exit {rc})")
            unmerged_tip_set = set(out.split())
        for tip, tip_revs in unverified_tips:
            rev_full = resolved_tips.get((tip.get("rev") or "").lower())
            mas_full = resolved_tips.get((tip.get("merged_as") or "").lower())
            if (rev_full and rev_full not in unmerged_tip_set) or (mas_full and mas_full not in unmerged_tip_set):
                merged_tip_reviews.update(tip_revs)

    parsed = {}
    candidate_shas = set()
    for r in approved:
        if r["id"] in merged_tip_reviews:
            continue
        rpt = r.get("report")
        if not isinstance(rpt, str) or not rpt:
            parsed[r["id"]] = ("unreadable", "no review report path")
            continue
        try:
            with open(rpt, encoding="utf-8", errors="replace") as fh:
                text = fh.read(8192)
                kind, payload = parse_review_range(text)
        except OSError as e:
            parsed[r["id"]] = ("unreadable", f"cannot read {rpt}: {e}")
            continue
        parsed[r["id"]] = (kind, payload)
        if kind == "ranges":
            for b, t in payload:
                candidate_shas.add(b)
                candidate_shas.add(t)

    for rev in open_tip_revs:
        if isinstance(rev, str) and rev:
            candidate_shas.add(rev)

    rebuild_pairs, rebuild_squashes, rebuild_gaps = parse_rebuild_maps(orch_dir)
    ack_entries, ack_gaps = parse_unmerged_ack(orch_dir)
    unreadable = list(rebuild_gaps) + list(ack_gaps)

    if not parsed and not open_tip_revs:
        return {"outer": [], "via": [], "acknowledged": [], "unreadable": unreadable,
                "commits": 0, "unmerged_commits_total": 0}, {}

    local_refs, release = _git_branch_refs(repo, branch)
    # The release ref is proof of ancestry only. Its patch IDs and
    # resolution blobs are not evidence of a landing on the current line.
    base_refs = [branch, *_legacy_integration_branches(branch, local_refs)]
    ancestry = base_refs + ([release] if release else [])
    exclude_branches = set(base_refs)
    live_branch_tasks = _live_task_branches(tasks, lanes, wt_branches, exclude_branches)
    live_branch_heads = {br: local_refs[br] for br in live_branch_tasks if br in local_refs}

    for old_s, new_s in rebuild_pairs:
        candidate_shas.add(old_s)
        candidate_shas.add(new_s)
    for a_s, b_s, new_s in rebuild_squashes:
        candidate_shas.add(a_s)
        candidate_shas.add(b_s)
        candidate_shas.add(new_s)
    for head_sha in live_branch_heads.values():
        candidate_shas.add(head_sha)

    resolved = _resolve_git_commits(repo, candidate_shas)
    all_resolved = sorted({sha for sha in resolved.values() if sha and sha not in branch_merges_full})
    parents = {}
    if all_resolved:
        rev_input = "".join(f"^{ref}\n" for ref in ancestry) + "\n".join(all_resolved) + "\n"
        rc, out = _git_stdin(repo, rev_input, "rev-list", "--parents", "--stdin")
        if rc != 0:
            raise CollectError(f"git rev-list --parents ^{branch} failed (exit {rc})")
        for line in out.splitlines():
            parts = line.split()
            if parts:
                parents[parts[0]] = parts[1:]

    commits_of = {}

    def reachable(root):
        if root in commits_of:
            return commits_of[root]
        if root not in parents:
            commits_of[root] = set()
            return commits_of[root]
        seen = {root}
        stack = [root]
        while stack:
            cur = stack.pop()
            for p in parents.get(cur, ()):
                if p in parents and p not in seen:
                    seen.add(p)
                    stack.append(p)
        commits_of[root] = seen
        return seen

    review_tips_by_id = {}
    raw_reviews = []
    all_own_merges = set()
    for r in approved:
        rid = r["id"]
        if rid in merged_tip_reviews:
            continue
        kind, payload = parsed[rid]
        if kind == "unreadable":
            unreadable.append({"review": rid, "task": r.get("of") or rid, "report": r.get("report"), "reason": payload})
            continue
        if kind == "empty":
            continue
        matched = [(resolved.get(b), resolved.get(t), t) for b, t in payload if resolved.get(t) is not None]
        if not matched:
            unreadable.append({"review": rid, "task": r.get("of") or rid, "report": r.get("report"),
                               "reason": f"reviewed commit {payload[0][1]} not found in git"})
            continue
        distinct_tips = []
        base_by_tip = {}
        for fb, ft, _raw_t in matched:
            if ft not in base_by_tip:
                distinct_tips.append(ft)
                base_by_tip[ft] = fb
            elif base_by_tip[ft] is None and fb is not None:
                base_by_tip[ft] = fb
        if len(distinct_tips) > 1:
            unreadable.append({"review": rid, "task": r.get("of") or rid, "report": r.get("report"),
                               "reason": f"ambiguous: {len(distinct_tips)} distinct reviewed commits"})
            continue
        full_tip = distinct_tips[0]
        full_base = base_by_tip[full_tip]
        review_tips_by_id[rid] = full_tip
        if full_base and full_base == full_tip:
            continue  # task committed nothing
        if full_tip not in parents:
            continue  # already merged into integration or mml1-1.0
        tip_reach = reachable(full_tip)
        if full_base and full_base in parents:
            if full_tip in reachable(full_base):
                continue  # 0 commits in base..tip: task committed nothing
            own_commits = tip_reach - reachable(full_base)
        else:
            own_commits = set(tip_reach)
        if not own_commits:
            continue
        all_own_merges.update(c for c in own_commits if len(parents.get(c, ())) > 1)
        raw_reviews.append(({**r, "review_base": full_base}, full_tip, own_commits))

    merge_status = _inspect_merge_commits(repo, all_own_merges, parents) if all_own_merges else {}
    prelim_reviews = []
    gap_merges = set()
    for r, full_tip, own_commits in raw_reviews:
        own_kept = set()
        for c in sorted(own_commits):
            if len(parents.get(c, ())) <= 1:
                own_kept.add(c)
            else:
                st, detail = merge_status.get(c, ("gap", f"merge {c[:9]}: unclassified"))
                if st == "plain" or (st == "changes" and detail == {"docs/claims.md"}):
                    continue
                if st == "gap":
                    unreadable.append({"review": r["id"], "task": r.get("of") or r["id"],
                                       "report": r.get("report"), "reason": detail})
                    gap_merges.add(c)
                    own_kept.add(c)
                else:
                    own_kept.add(c)
        if not own_kept:
            continue
        prelim_reviews.append({**r, "full_rev": full_tip, "own_commits": own_kept})

    # Determine which candidate commits (non-merges and merges with own resolution changes) are accounted for.
    all_candidates = set().union(*(r["own_commits"] for r in prelim_reviews)) if prelim_reviews else set()
    merged_commits = set()

    if all_candidates:
        # 2a) rebuild-map pairs and squash ranges (only when target is in base_refs, i.e., not in parents)
        rm_edges = {}
        for old_s, new_s in rebuild_pairs:
            ro, rn = resolved.get(old_s), resolved.get(new_s)
            if ro and rn:
                rm_edges.setdefault(ro, set()).add(rn)

        def _reaches_merged_target(sha):
            seen = {sha}
            stack = [sha]
            while stack:
                cur = stack.pop()
                for nxt in rm_edges.get(cur, ()):
                    if nxt not in parents:
                        return True
                    if nxt not in seen:
                        seen.add(nxt)
                        stack.append(nxt)
            return False

        for c in all_candidates:
            if c in rm_edges and _reaches_merged_target(c):
                merged_commits.add(c)

        for a_s, b_s, new_s in rebuild_squashes:
            ra, rb, rn = resolved.get(a_s), resolved.get(b_s), resolved.get(new_s)
            if not (ra and rb and rn):
                continue
            if rn in parents and not _reaches_merged_target(rn):
                continue
            if ra in parents and rb in parents and ra in reachable(rb):
                b_reach = reachable(rb)
                for c in all_candidates - merged_commits:
                    if c in b_reach and ra in reachable(c):
                        merged_commits.add(c)

        # 1d) claim commits ([docs], only docs/claims.md) and commit subjects for remaining candidates
        rem = sorted(all_candidates - merged_commits)
        subj_files = _commit_subjects_and_files(repo, rem) if rem else {}
        for c in rem:
            sf = subj_files.get(c)
            if sf and _is_claim_only_commit(sf[0], sf[1]):
                merged_commits.add(c)

        # 1b) (cherry picked from commit SHA) in base_refs
        rem2 = sorted(all_candidates - merged_commits)
        if rem2:
            picked = _base_cherry_picks(repo, base_refs)
            for c in rem2:
                if c in picked:
                    merged_commits.add(c)

        # 1c) same subject and same patch-id in base_refs (excluding gap merges)
        rem3 = sorted(all_candidates - merged_commits - gap_merges)
        if rem3:
            wanted_subjects = {subj_files[c][0] for c in rem3 if c in subj_files}
            base_matched = _base_subject_matches(repo, base_refs, wanted_subjects)
            if base_matched:
                base_subjects = set(base_matched.values())
                pids = _commit_patch_ids(repo, rem3 + list(base_matched))
                base_pairs = {(subj, pids[msha]) for msha, subj in base_matched.items() if msha in pids}
                rem3_merges = [
                    c for c in rem3
                    if len(parents.get(c, ())) == 2
                    and merge_status.get(c, ("", ""))[0] == "changes"
                    and c in subj_files
                    and subj_files[c][0] in base_subjects
                    and not (c in pids and (subj_files[c][0], pids[c]) in base_pairs)
                ]
                remerge_pids = _merge_remerge_patch_ids(repo, rem3_merges) if rem3_merges else {}
                for c in rem3:
                    if c not in subj_files:
                        continue
                    subj = subj_files[c][0]
                    if (c in pids and (subj, pids[c]) in base_pairs) or (
                        c in remerge_pids and (subj, remerge_pids[c]) in base_pairs
                    ):
                        merged_commits.add(c)
                for c in rem3_merges:
                    if c not in merged_commits and _merge_resolution_in_base(repo, c, base_refs):
                        merged_commits.add(c)

    if gap_merges:
        merged_commits -= gap_merges

    def _find_ack(task_id, full_rev):
        for entry in ack_entries:
            if entry["task"] == task_id and full_rev.startswith(entry["sha"]):
                return entry
        return None

    acknowledged = []
    unmerged_reviews = []
    coders = {t["id"]: t for t in tasks if t.get("role") == "code" and t.get("state") == "done"}
    for r in prelim_reviews:
        missing = r["own_commits"] - merged_commits
        if missing:
            tag = _shared_review_scope(coders.get(r.get("of")), r["review_base"], r["full_rev"])
            if tag:
                owned = _shared_task_paths(repo, r["review_base"], r["full_rev"], tag)
                # Scope is per review, never a global proof of landing. Keep every
                # file-bearing ordinary commit, unknown merge and the reviewed tip.
                for c in missing.copy() - gap_merges - {r["full_rev"]}:
                    if c not in subj_files:
                        continue
                    subject, files = subj_files[c]
                    if tag in subject or files:
                        continue
                    ps = parents[c]
                    if len(ps) == 2 and ps[1] not in parents and re.fullmatch(
                            rf"Merge branch '{re.escape(integration_branch())}' into [\w./-]+", subject):
                        merge_paths = merge_status[c][1]
                        if merge_paths and (merge_paths == {"docs/claims.md"} or
                                            (owned and owned.isdisjoint(merge_paths - {"docs/claims.md"}))):
                            missing.remove(c)
                    elif len(ps) == 1 and re.match(r"\[docs\] m7-[\w-]+ r[0-9]+:", subject):
                        missing.remove(c)
        if not missing:
            continue
        task_id = r.get("of") or r["id"]
        ack = _find_ack(task_id, r["full_rev"])
        if ack is not None:
            acknowledged.append({"review": r["id"], "task": task_id,
                                 "rev": r["full_rev"][:9], "full_rev": r["full_rev"],
                                 "finished": r["finished"], "since": r["finished"],
                                 "commits": len(missing), "contained": [], "reason": ack["reason"]})
            continue
        unmerged_reviews.append({**r, "missing_commits": missing})

    unique_approved = sorted({r["full_rev"] for r in unmerged_reviews})
    for tip_sha in unique_approved:
        reachable(tip_sha)
    for x in open_tip_revs:
        rx = resolved.get(x.lower()) if isinstance(x, str) else None
        if rx:
            reachable(rx)
    for head_sha in live_branch_heads.values():
        reachable(head_sha)

    def _find_live_branch(task_id, full_rev):
        holders = []
        for br, head_sha in live_branch_heads.items():
            if not (live_branch_tasks.get(br, set()) - {task_id}):
                continue
            if full_rev == head_sha or full_rev in commits_of.get(head_sha, set()):
                holders.append((len(commits_of.get(head_sha, set())), br))
        if not holders:
            return None
        holders.sort()
        return holders[0][1]

    outer_shas = [T for T in unique_approved if not any(T != U and T in commits_of[U] for U in unique_approved)]
    outer, via = [], []
    outer_missing_union = set()
    for O in outer_shas:
        on_o = [r for r in unmerged_reviews if r["full_rev"] == O]
        inside_o = [r for r in unmerged_reviews if r["full_rev"] != O and r["full_rev"] in commits_of[O]]
        outer_rev = max(on_o, key=lambda r: (r["finished"], r.get("seq") or 0))
        since = min(r["finished"] for r in on_o + inside_o)
        contained = sorted({r["of"] for r in inside_o if r.get("of")}
                           | {r["of"] for r in on_o if r["id"] != outer_rev["id"] and r.get("of")})
        missing_set = set().union(*(r["missing_commits"] for r in on_o + inside_o))
        task_id = outer_rev.get("of") or outer_rev["id"]
        item = {"review": outer_rev["id"], "task": task_id,
                "rev": O[:9], "full_rev": O, "finished": outer_rev["finished"], "since": since,
                "commits": len(missing_set), "contained": contained}
        via_br = _find_live_branch(task_id, O)
        if via_br is not None:
            via.append({**item, "via": via_br})
            continue
        outer.append(item)
        outer_missing_union |= missing_set

    outer.sort(key=lambda x: (x["since"], x["task"], x["review"]))
    via.sort(key=lambda x: (x["since"], x["task"], x["review"]))
    acknowledged.sort(key=lambda x: (x["task"], x["rev"]))

    all_union = set(outer_missing_union)
    for x in open_tip_revs:
        rx = resolved.get(x.lower()) if isinstance(x, str) else None
        if rx:
            all_union |= commits_of.get(rx, set())
    return {"outer": outer, "via": via, "acknowledged": acknowledged, "unreadable": unreadable,
            "commits": len(outer_missing_union), "unmerged_commits_total": len(all_union)}, review_tips_by_id


def parse_merge_log(text, win0=None):
    """Parse `tools/orch/mergetip.sh` lines from `.team/orch/merge.log`.
    Returns `(entries, unparsed)` where each entry is `{ts, lane, rev, merged_as}` and `unparsed` lists any
    `YYYY-MM-DD HH:MM:SS merged ...` line whose fields or timestamp did not parse (skipping pre-window legacy lines
    with a valid timestamp `< win0` when `win0` is given)."""
    entries, unparsed = [], []
    for lineno, raw in enumerate((text or "").splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        m = MERGE_LOG_RE.match(line)
        if m:
            ts_str, lane, rev, merged_as = m.groups()
            try:
                ts = time.mktime(time.strptime(ts_str, "%Y-%m-%d %H:%M:%S"))
            except (ValueError, OverflowError):
                unparsed.append({"line": lineno, "reason": f"invalid timestamp {ts_str!r}"})
                continue
            entries.append({"ts": float(ts), "lane": lane, "rev": rev.lower(), "merged_as": merged_as.lower()})
        else:
            cm = MERGE_LOG_CANDIDATE_RE.match(line)
            if cm:
                if win0 is not None:
                    try:
                        cts = time.mktime(time.strptime(cm.group(1), "%Y-%m-%d %H:%M:%S"))
                    except (ValueError, OverflowError):
                        cts = None
                    if cts is not None and cts < win0:
                        continue
                unparsed.append({"line": lineno, "reason": f"malformed merge.log line: {line[:80]}"})
    return entries, unparsed


def _sha_matches(a, b):
    if not a or not b:
        return False
    a, b = a.lower(), b.lower()
    return a.startswith(b) or b.startswith(a)


def collect_hand_merges(repo, orch, tasks, tips, review_tips_by_id, win0):
    """Read `.team/orch/merge.log` for hand merges in the window not already covered by a merged Servbot tip,
    and match each to its finished code task(s) via reviewed tip SHAs and commit subjects."""
    path = Path(orch) / "merge.log"
    if not path.exists():
        return [], [], None
    try:
        text = path.read_text(errors="replace")
    except OSError as e:
        return [], [], f"cannot read {path}: {e}"
    entries, unparsed = parse_merge_log(text, win0=win0)
    merged_tips = [t for t in tips if t.get("state") == "merged"]
    code_by_bare = {}
    for t in tasks:
        if t.get("role") == "code" and t.get("state") == "done" and _finite(t.get("finished")):
            bare, att = bare_task(t.get("id"))
            code_by_bare.setdefault(bare, []).append((att or 1, t["finished"], t["id"]))
    reviews_by_tip = {}
    for t in tasks:
        if t.get("role") == "review" and t.get("state") == "done" and t.get("of"):
            sha = review_tips_by_id.get(t["id"])
            if sha:
                reviews_by_tip.setdefault(sha, set()).add(t["of"])

    hand = []
    for e in entries:
        if e["ts"] < win0:
            continue
        if any(_sha_matches(e["rev"], t.get("rev")) or _sha_matches(e["merged_as"], t.get("merged_as")) for t in merged_tips):
            continue
        rc, out = _git(repo, "log", "-z", "--format=%H%x00%s", f"{e['merged_as']}^1..{e['merged_as']}^2")
        if rc != 0:
            rc, out = _git(repo, "log", "-1", "-z", "--format=%H%x00%s", e["rev"])
        if rc != 0:
            hand.append({"id": f"hand:{e['merged_as'][:10]}", "lane": e["lane"], "ts": e["ts"], "rev": e["rev"],
                         "merged_as": e["merged_as"], "tasks": [],
                         "unknown_reason": f"git log of hand merge {e['merged_as']} ({e['rev']}) exited {rc}"})
            continue
        try:
            recs = gitrec.log_records(out, 2)
        except gitrec.GitRecordError as err:
            hand.append({"id": f"hand:{e['merged_as'][:10]}", "lane": e["lane"], "ts": e["ts"], "rev": e["rev"],
                         "merged_as": e["merged_as"], "tasks": [], "unknown_reason": f"git log parse error: {err}"})
            continue
        matched = set()
        for c_sha, subj in recs:
            for r_sha, r_tasks in reviews_by_tip.items():
                if _sha_matches(c_sha, r_sha):
                    matched |= r_tasks
            for bare_raw, att_s in TASK_SUBJECT_RE.findall(subj):
                bare, own = bare_task(bare_raw)
                cands = code_by_bare.get(bare) or []
                if not cands:
                    continue
                want_att = int(att_s) if att_s else own
                exact = [c for c in cands if want_att is None or c[0] == want_att]
                pool = exact or cands
                before = [c for c in pool if c[1] <= e["ts"] + 3600]
                chosen = max(before or pool, key=lambda c: c[1])
                matched.add(chosen[2])
        for r_sha, r_tasks in reviews_by_tip.items():
            if _sha_matches(e["rev"], r_sha):
                matched |= r_tasks
        hand.append({"id": f"hand:{e['merged_as'][:10]}", "lane": e["lane"], "ts": e["ts"], "rev": e["rev"],
                     "merged_as": e["merged_as"], "tasks": sorted(matched), "unknown_reason": None})
    return hand, unparsed, None


def parse_mjs_hosts(text):
    """Parse `mjs hosts` output into `{free, used, total}` for online Linux (non-native) hosts.
    Fails closed (returns None) on missing header, zero host rows, unknown host state, or malformed slots."""
    if not isinstance(text, str) or not text.strip():
        return None
    lines = text.splitlines()
    # mjs prints this after the optional cache listing even when every
    # configured host is disabled and the table itself looks complete.
    if "(mjsd is not running)" in lines:
        return None
    start = None
    for i, line in enumerate(lines):
        cols = line.split()
        if len(cols) >= 4 and cols[:4] == ["HOST", "STATE", "RUNTIME", "SLOTS"]:
            start = i + 1
            break
    if start is None:
        return None
    seen = set()
    all_disabled = True
    used_sum = total_sum = 0
    for index, line in enumerate(lines[start:], start):
        if not line.strip():
            tail = [row for row in lines[index + 1:] if row.strip()]
            if tail and not tail[0].startswith("kept in the cache of "):
                return None
            break
        cols = line.split()
        if len(cols) < 4:
            return None
        _host, state, runtime, slots = cols[0], cols[1].lower(), cols[2].lower(), cols[3]
        if _host in seen or state not in MJS_HOST_STATES:
            return None
        sm = SLOTS_RE.fullmatch(slots)
        if not sm:
            return None
        used, total = int(sm.group(1)), int(sm.group(2))
        if used > total:
            return None
        seen.add(_host)
        all_disabled &= state == "disabled"
        if state == "online" and runtime != "native":
            used_sum += used
            total_sum += total
    if not seen:
        return None
    if all_disabled:
        return {"free": 0, "used": 0, "total": 0, "all_disabled": True}
    return {"free": total_sum - used_sum, "used": used_sum, "total": total_sum}


def parse_mjs_waits(text):
    """Parse `mjs ls --since 6h --json` into `{wait_median, jobs, queued}`. Fails closed (returns None) on invalid JSON,
    non-list, non-dict entries, or invalid/negative wait times."""
    if not isinstance(text, str) or not text.strip():
        return None
    try:
        items = json.loads(text)
    except ValueError:
        return None
    if not isinstance(items, list):
        return None
    waits, queued = [], 0
    for item in items:
        if not isinstance(item, dict):
            return None
        if item.get("state") == "queued":
            queued += 1
        st = item.get("started")
        if st is not None:
            sub = item.get("submitted")
            if not (_finite(sub) and _finite(st)) or st < sub:
                return None
            waits.append(st - sub)
    return {"wait_median": statistics.median(waits) if waits else None, "jobs": len(waits), "queued": queued}


def collect_mjs_load(timeout=None):
    """Read MJS free slots and 6h median queue wait within one shared deadline (default MJS_TIMEOUT_S = 2s).
    Runs both queries side by side so delayed answers share the single deadline. Never raises CollectError:
    any failure or timeout returns unread fields with their reason."""
    limit = MJS_TIMEOUT_S if timeout is None else timeout
    if not _finite(limit) or limit <= 0:
        reason = "timed out"
        return {"slots": None, "wait_median": None, "jobs": None, "queued": None,
                "slots_error": reason, "waits_error": reason}
    deadline = time.monotonic() + limit

    def _query(cmd, parser):
        rem = deadline - time.monotonic()
        if rem <= 0:
            return None, "timed out"
        try:
            rc, out, _err = _run(cmd, timeout=rem)
        except subprocess.TimeoutExpired:
            return None, "timed out"
        except (CollectError, OSError) as e:
            msg = " ".join(str(e).split())
            if "timed out" in msg.lower():
                return None, "timed out"
            return None, msg[:80] if msg else type(e).__name__
        if rc != 0:
            return None, f"exit {rc}"
        parsed = parser(out)
        if parsed is None:
            return None, "unparseable output"
        return parsed, None

    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
        f_slots = pool.submit(_query, ["mjs", "hosts"], parse_mjs_hosts)
        f_waits = pool.submit(_query, ["mjs", "ls", "--since", "6h", "--json"], parse_mjs_waits)
        slots, slots_err = f_slots.result()
        waits, waits_err = f_waits.result()

    res = {
        "slots": slots,
        "wait_median": waits["wait_median"] if waits is not None else None,
        "jobs": waits["jobs"] if waits is not None else None,
        "queued": waits["queued"] if waits is not None else None,
    }
    if slots_err is not None:
        res["slots_error"] = slots_err
    if waits_err is not None:
        res["waits_error"] = waits_err
    return res


def fmt_mjs_load(mjs):
    """Format MJS queue wait and free slots for `coder_starved_minutes` and section 4."""
    if not isinstance(mjs, dict):
        return "MJS: unread"
    slots = mjs.get("slots")
    slots_err = mjs.get("slots_error")
    waits_err = mjs.get("waits_error")
    if slots is None and mjs.get("jobs") is None:
        if slots_err and waits_err:
            if slots_err == waits_err:
                return f"MJS: unread ({slots_err})"
            return f"MJS: wait median unread ({waits_err}), slots unread ({slots_err})"
        if slots_err or waits_err:
            return f"MJS: unread ({slots_err or waits_err})"
        return "MJS: unread"
    if mjs.get("jobs") is None:
        wait_part = f"wait median unread ({waits_err})" if waits_err else "wait median unread"
    else:
        q = mjs.get("queued") or 0
        q_part = f", {q} queued" if q else ""
        if mjs.get("wait_median") is None:
            wait_part = f"wait median -- (0 jobs{q_part})"
        else:
            wait_part = f"wait median {fmt_age(mjs['wait_median'])} ({mjs['jobs']} jobs{q_part})"
    if slots is None:
        slots_part = f"slots unread ({slots_err})" if slots_err else "slots unread"
    else:
        slots_part = f"{slots['free']}/{slots['total']} slots free"
    return f"MJS: {wait_part}, {slots_part}"


MJS_JOB_ID = r"[0-9]{6}-[0-9]{6}-[0-9a-f]{6}"
MJS_JOB_ID_RE = re.compile(rf"(?<![\w-])g?{MJS_JOB_ID}(?![\w-])")
MJS_ACTIVE_STATES = frozenset(("queued", "starting", "running"))
MJS_TERMINAL_STATES = frozenset(("done", "failed", "cancelled", "lost"))
MJS_KNOWN_STATES = MJS_ACTIVE_STATES | MJS_TERMINAL_STATES


def _proc_pid_start(pid, proc_root="/proc"):
    """Read field 22 (starttime in clock ticks) from `/proc/<pid>/stat`, or None if unreadable/malformed."""
    try:
        text = (Path(proc_root) / str(pid) / "stat").read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    end = text.rfind(")")
    if end < 0:
        return None
    fields = text[end + 1:].split()
    if len(fields) <= 19:
        return None
    try:
        return int(fields[19])
    except ValueError:
        return None


def job_mjs_ids(job, proc_root="/proc"):
    """Extract deduplicated MJS job or map IDs referenced by an open Servbot job's waiter process (verifying `pid_start` when
    `pid` is present) or its `handle.cmd` list when no `pid` is recorded. Fails closed (returns `[]`) on unreadable
    `/proc` or PID reuse."""
    handle = job.get("handle") if isinstance(job, dict) else None
    if not isinstance(handle, dict):
        return []
    tokens = []
    pid = handle.get("pid")
    if isinstance(pid, int) and not isinstance(pid, bool) and pid > 0:
        expected_start = handle.get("pid_start")
        if expected_start is not None:
            actual_start = _proc_pid_start(pid, proc_root=proc_root)
            if actual_start is None or actual_start != expected_start:
                return []
        try:
            raw = (Path(proc_root) / str(pid) / "cmdline").read_bytes()
        except OSError:
            return []
        tokens = [part.decode("utf-8", errors="replace") for part in raw.split(b"\0") if part]
    elif isinstance(handle.get("cmd"), list):
        tokens = [x for x in handle["cmd"] if isinstance(x, str)]
    seen, out = set(), []
    for tok in tokens:
        for mid in MJS_JOB_ID_RE.findall(tok):
            if mid not in seen:
                seen.add(mid)
                out.append(mid)
    return out


def parse_mjs_active_jobs(text):
    """Parse `mjs ls --json` into `{id: {id, group, state, submitted, started, timeout}}`. Fails closed (returns None) on
    invalid JSON, non-list, non-dict entries, missing/duplicate id, or state outside `MJS_KNOWN_STATES`."""
    if not isinstance(text, str) or not text.strip():
        return None
    try:
        items = json.loads(text)
    except ValueError:
        return None
    if not isinstance(items, list):
        return None
    out = {}
    for item in items:
        if not isinstance(item, dict):
            return None
        jid = item.get("id")
        st = item.get("state")
        group = item.get("group")
        if (not isinstance(jid, str) or not re.fullmatch(MJS_JOB_ID, jid) or jid in out
                or not isinstance(st, str) or st not in MJS_KNOWN_STATES):
            return None
        if group is not None and (not isinstance(group, str) or not re.fullmatch("g" + MJS_JOB_ID, group)):
            return None
        out[jid] = {
            "id": jid,
            "group": group,
            "state": st,
            "submitted": item.get("submitted"),
            "started": item.get("started"),
            "timeout": item.get("timeout"),
        }
    return out


def collect_parked_mjs(jobs, tasks, timeout=None, proc_root="/proc"):
    """Query `mjs ls --json` for active MJS jobs waited on by parked coder tasks. Returns None when no parked coder
    task has an open job; otherwise `{"jobs": {id: rec} | None, "job_mjs_ids": {servbot_job_id: [mjs_id, ...]},
    ["error": reason]}`. Never raises CollectError."""
    parked_ids = {t["id"] for t in tasks if t.get("role") == "code" and t.get("state") == "parked" and t.get("id")}
    if not parked_ids:
        return None
    open_parked = [j for j in jobs if j.get("state") == "open" and j.get("task") in parked_ids and j.get("id")]
    if not open_parked:
        return None
    job_ids_map = {j["id"]: job_mjs_ids(j, proc_root=proc_root) for j in open_parked}
    limit = MJS_TIMEOUT_S if timeout is None else timeout
    if not _finite(limit) or limit <= 0:
        return {"jobs": None, "job_mjs_ids": job_ids_map, "error": "timed out"}
    deadline = time.monotonic() + limit
    try:
        rc, out, _err = _run(["mjs", "ls", "--json"], timeout=limit)
        # The default listing omits failed siblings. Fetch each awaited map
        # including finished members, sharing the original query budget.
        parsed = parse_mjs_active_jobs(out) if rc == 0 else None
        if parsed is not None:
            groups = {mid for ids in job_ids_map.values() for mid in ids if mid.startswith("g")}
            for group in sorted(groups):
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise CollectError("timed out")
                rc, out, _err = _run(["mjs", "ls", "--group", group, "--json"], timeout=remaining)
                if rc != 0:
                    break
                members = parse_mjs_active_jobs(out)
                active = {jid for jid, rec in parsed.items() if rec["group"] == group}
                if (members is None or not active.issubset(members)
                        or any(rec["group"] != group or (jid in parsed and jid not in active)
                               for jid, rec in members.items())):
                    parsed = None
                    break
                parsed.update(members)
    except subprocess.TimeoutExpired:
        return {"jobs": None, "job_mjs_ids": job_ids_map, "error": "timed out"}
    except (CollectError, OSError) as e:
        msg = " ".join(str(e).split())
        reason = "timed out" if "timed out" in msg.lower() else (msg[:80] if msg else type(e).__name__)
        return {"jobs": None, "job_mjs_ids": job_ids_map, "error": reason}
    if rc != 0:
        return {"jobs": None, "job_mjs_ids": job_ids_map, "error": f"exit {rc}"}
    if parsed is None:
        return {"jobs": None, "job_mjs_ids": job_ids_map, "error": "unparseable output"}
    return {"jobs": parsed, "job_mjs_ids": job_ids_map}


def parked_task_mjs_healthy(waiting_jobs, parked_mjs, now, queued_limit_s):
    """True only when MJS was queried cleanly, every open Servbot job of the parked task names >=1 known active MJS job,
    at least one is `running` inside its own time limit (`now - started <= timeout`), and none is past its limit,
    unknown to MJS, terminal, or queued/starting longer than `queued_limit_s`.
    Each map needs its own runner. Successful siblings may already have finished."""
    if not waiting_jobs or not isinstance(parked_mjs, dict) or parked_mjs.get("error"):
        return False
    mjs_jobs = parked_mjs.get("jobs")
    job_map = parked_mjs.get("job_mjs_ids")
    if not isinstance(mjs_jobs, dict) or not isinstance(job_map, dict):
        return False
    has_running = False
    for j in waiting_jobs:
        mids = job_map.get(j.get("id"))
        if not isinstance(mids, list) or not mids:
            return False
        records = []
        for mid in mids:
            if mid.startswith("g"):
                children = [rec for rec in mjs_jobs.values() if rec.get("group") == mid]
                if not any(rec.get("state") == "running" for rec in children):
                    return False
                records.extend(rec for rec in children if rec.get("state") != "done")
            else:
                records.append(mjs_jobs.get(mid))
        for mj in records:
            if not isinstance(mj, dict):
                return False
            st = mj.get("state")
            if st == "running":
                started, lim = mj.get("started"), mj.get("timeout")
                if not (_finite(started) and started <= now and _finite(lim) and lim > 0):
                    return False
                if now - started > lim:
                    return False
                has_running = True
            elif st in ("queued", "starting"):
                sub = mj.get("submitted")
                if not (_finite(sub) and sub <= now):
                    return False
                if now - sub > queued_limit_s:
                    return False
            else:
                return False
    return has_running


def servbot_closed_tips(db_path, queue, tasks, timeout=None):
    """Read non-open tips for `queue` directly from read-only `servbot.db`, resolving `reviews`/`contained_reviews`
    from `tasks` in memory. Avoids `servbot tip ls --all`'s per-tip SQL scans. Raises CollectError on any read,
    schema, JSON or state error."""
    eff_timeout = SERVBOT_TIMEOUT_S["tips"] if timeout is None else timeout
    try:
        db = sqlite3.connect(f"file:{Path(db_path).resolve()}?mode=ro", uri=True, timeout=eff_timeout)
    except sqlite3.Error as e:
        raise CollectError(f"servbot.db tips: {e}") from e
    try:
        db.row_factory = sqlite3.Row
        if not db.execute("SELECT 1 FROM sqlite_master WHERE type='table' AND name='tips'").fetchone():
            return []
        cols = {r["name"] for r in db.execute("PRAGMA table_info(tips)")}
        has_contained = "contained" in cols
        latest_rev = {}
        for t in tasks:
            if t.get("role") == "review" and t.get("state") != "cancelled" and t.get("of"):
                seq = t.get("seq") or 0
                prev = latest_rev.get(t["of"])
                if prev is None or seq > prev[0]:
                    latest_rev[t["of"]] = (seq, t.get("id"))
        rows = db.execute("SELECT * FROM tips WHERE queue=? AND state != 'open' ORDER BY created", (queue,)).fetchall()
        out, seen = [], set()
        for i, r in enumerate(rows):
            tid = r["id"]
            st = r["state"]
            if not isinstance(tid, str) or not tid or tid in seen or st not in SERVBOT_STATES["tips"] or st == "open":
                raise CollectError(f"servbot.db tips: invalid id, duplicate or unknown state at row {i + 1}")
            seen.add(tid)
            try:
                t_tasks = json.loads(r["tasks"] or "[]")
                t_fixes = json.loads(r["fixes"] or "[]")
                t_contained = json.loads(r["contained"] or "[]") if has_contained else []
            except (ValueError, TypeError) as e:
                raise CollectError(f"servbot.db tips: malformed JSON in tip {tid}: {e}") from e
            if not (isinstance(t_tasks, list) and isinstance(t_fixes, list) and isinstance(t_contained, list)):
                raise CollectError(f"servbot.db tips: non-list task field in tip {tid}")
            out.append({
                "id": tid,
                "queue": r["queue"],
                "lane": r["lane"],
                "rev": r["rev"],
                "title": r["title"],
                "tasks": t_tasks,
                "fixes": t_fixes,
                "contained": t_contained,
                "job": r["job"],
                "state": st,
                "status": st,
                "note": r["note"],
                "merged_as": r["merged_as"],
                "superseded_by": r["superseded_by"],
                "created": r["created"],
                "closed": r["closed"],
                "reviews": [{"task": x, "review": latest_rev[x][1] if x in latest_rev else None} for x in t_tasks],
                "contained_reviews": [{"task": x, "review": latest_rev[x][1] if x in latest_rev else None} for x in t_contained],
            })
        return out
    except sqlite3.Error as e:
        raise CollectError(f"servbot.db tips: {e}") from e
    finally:
        db.close()


def collect(a, now, th_cfg):
    """Read every input once. Returns the plain-data dict `compute()` takes. Raises CollectError on a required input."""
    repo, orch = a["repo"], Path(a["orch_dir"])
    if not Path(repo).is_dir():
        raise CollectError(f"repo {repo} is not a directory")
    if not orch.is_dir():
        raise CollectError(f"orch dir {orch} is not a directory")
    unread = {}

    def query(name, *verb, all_flag=True):
        label = " ".join(("servbot", *verb))
        cmd = ["servbot", *verb, *(["--all"] if all_flag else []), "--json", "--queue", a["queue"]]
        try:
            rows = _json_cmd(cmd, label, timeout=SERVBOT_TIMEOUT_S[name])
            seen = set()
            for i, row in enumerate(rows):
                ident = row.get("id")
                if not isinstance(ident, str) or not ident or ident in seen or row.get("state") not in SERVBOT_STATES[name]:
                    raise CollectError(f"{label}: invalid id, duplicate or unknown state at row {i + 1}")
                seen.add(ident)
            return rows
        except CollectError as e:
            unread[name] = " ".join(str(e).split())
            return []

    db_path = Path(os.environ.get("SERVBOT_DB") or Path.home() / ".local/share/servbot/servbot.db")
    tasks = query("tasks", "ls")
    if db_path.is_file():
        open_tips = query("tips", "tip", "ls", all_flag=False)
        if "tips" not in unread:
            try:
                closed_tips = servbot_closed_tips(db_path, a["queue"], tasks, timeout=SERVBOT_TIMEOUT_S["tips"])
                closed_ids = {t["id"] for t in closed_tips}
                tips = [t for t in open_tips if t["id"] not in closed_ids] + closed_tips
            except CollectError as e:
                unread["tips"] = " ".join(str(e).split())
                tips = []
        else:
            tips = []
    else:
        tips = query("tips", "tip", "ls", all_flag=True)
    jobs = query("jobs", "job", "ls")
    parked_at = park_times(db_path.resolve().with_name("events.log"), a["queue"], tasks)
    pane_stays = pane_work(db_path.resolve().with_name("events.log"), a["queue"])
    wt_branches = _worktree_branches(repo)
    lanes = resolve_branches(_servbot_panes(repo), th_cfg["branches"], tasks, wt_branches)
    coders = _servbot_coders(repo)
    reviewers = _servbot_coders(repo, role="review")
    waiting = set()
    runnable = servbot_runnable(db_path, a["queue"], now=now, roles=("code", "review"), waiting=waiting)

    branch = integration_branch()                     # config/branches.yaml (m7-cutprep1: no literal master)
    merges = []
    rc, out = _git(repo, "log", "--first-parent", "--merges", "-z", "--format=%H%x00%P%x00%ct%x00%s", branch)
    if rc != 0:
        raise CollectError(f"git log of {branch} failed")
    try:
        records = gitrec.log_records(out, 4)
    except gitrec.GitRecordError as e:
        raise CollectError(f"git log of {branch}: {e}") from e
    branch_merges = set()
    for sha, parents_s, ct, subject in records:
        branch_merges.add(sha.lower())
        for p in parents_s.split():
            branch_merges.add(p.lower())
        m = re.match(r"Merge (\S+) at ", subject)
        if m:
            merges.append({"sha": sha, "ts": float(ct), "name": m.group(1)})

    tip_commits, tip_merge_ts, tip_merge_unknown = {}, {}, {}
    for t in tips:
        if t.get("state") == "open" and t.get("rev"):
            rc, out = _git(repo, "log", "--format=%ct", f"{branch}..{t['rev']}")
            tip_commits[t["id"]] = [float(x) for x in out.split()] if rc == 0 else None
        if t.get("state") == "merged":
            ts, why = merge_commit_time(repo, t) if merge_time_of(t) is None else (None, None)
            tip_merge_ts[t["id"]] = merge_time_of(t, ts)
            if tip_merge_ts[t["id"]] is None:          # m7-retrotool35fix1: a failed lookup is a GAP, never a silent drop
                tip_merge_unknown[t["id"]] = why

    ahead, last_push = None, None
    rc, out = _git(repo, "rev-list", "--count", f"origin/{branch}..{branch}")
    if rc == 0 and out.strip().isdigit():
        ahead = int(out.strip())
    rc, out = _git(repo, "reflog", "show", "--date=unix", f"origin/{branch}")
    if rc == 0:
        for line in out.splitlines():
            m = re.search(r"@\{(\d+)\}", line)
            if m and "update by push" in line:
                last_push = float(m.group(1))
                break

    last_poll = None
    try:
        last_poll = float(json.loads((orch / "wake-state.json").read_text()).get("last_poll"))
    except (OSError, ValueError, TypeError):
        pass

    gates = []
    nums = []
    for p in orch.glob("gate*.log"):
        m = re.fullmatch(r"gate(\d+)\.log", p.name)
        if m:
            nums.append((int(m.group(1)), p))
    for n, p in sorted(nums, reverse=True):  # newest first, back to the first GREEN: the failed-in-a-row count has no other limit
        try:
            lines = [x for x in p.read_text(errors="replace").splitlines() if x.strip()]
            last = lines[-1] if lines else ""
            gates.append({"n": n, "last": last, "mtime": p.stat().st_mtime})
        except OSError:
            gates.append({"n": n, "last": "", "mtime": None})
        if _gate_result(gates[-1]["last"]) == "GREEN":
            break

    reviews_text = {}
    since = now - a["window_hours"] * 3600
    for t in tasks:
        if t.get("role") == "review" and t.get("state") == "done" and (t.get("finished") or 0) >= since and t.get("report"):
            try:
                reviews_text[t["id"]] = Path(t["report"]).read_text(errors="replace")
            except OSError:
                reviews_text[t["id"]] = None
    agents = herdr_agents()
    panes = read_visible(idle_agents(agents), tasks)
    carried = read_carried(orch, tasks)
    changes = unhandled_reviews(tasks, tips, now,
                                th_cfg.get("review_changes_unhandled", DEFAULTS["review_changes_unhandled"]),
                                th_cfg.get("review_changes_max_age_hours", DEFAULTS["review_changes_max_age_hours"]), carried,
                                runnable=set(runnable) | waiting if runnable is not None else set())
    open_tip_revs = [t["rev"] for t in tips if t.get("state") == "open" and t.get("rev")]
    approved_unmerged, review_tips_by_id = collect_approved_unmerged(
        repo, branch, tasks, tips, open_tip_revs, branch_merges=branch_merges,
        orch_dir=orch, lanes=lanes, wt_branches=wt_branches)
    hand_merges, merge_log_unparsed, merge_log_error = collect_hand_merges(repo, orch, tasks, tips, review_tips_by_id, since)
    mjs_load = collect_mjs_load()
    parked_mjs = collect_parked_mjs(jobs, tasks)
    return {"unread": unread, "tasks": tasks, "tips": tips, "jobs": jobs, "lanes": lanes, "merges": merges, "tip_commits": tip_commits,
            "tip_merge_ts": tip_merge_ts, "tip_merge_unknown": tip_merge_unknown, "ahead": ahead, "last_push": last_push, "last_poll": last_poll, "gates": gates,
            "reviews_text": reviews_text, "parked_at": parked_at, "pane_work": pane_stays, "idle_panes": panes, "unhandled_reviews": changes,
            "carried_reviews": carried, "coders": coders, "reviewers": reviewers, "runnable": runnable, "held_tips": held_tips(orch),
            "active_merge": active_merge(orch),
            "progress": progress_rows(repo, branch=branch), "branch": branch, "agent_states": agent_states(agents),
            "orch_context": orch_context(agents, a.get("orch_agent") or ORCH_AGENT),
            "approved_unmerged": approved_unmerged, "hand_merges": hand_merges,
            "merge_log_unparsed": merge_log_unparsed, "merge_log_error": merge_log_error, "mjs_load": mjs_load,
            "parked_mjs": parked_mjs}


# ---------------------------------------------------------------------------------------------------------------------------------
# Computation (plain data in, figures and alerts out)
# ---------------------------------------------------------------------------------------------------------------------------------

def _gate_result(last):
    if "GATE60 GREEN" in last:
        return "GREEN"
    if "GATE60 FAILED" in last:
        return "FAILED"
    return "running"


def recent_dispositions(db_path, now, hours):
    """Read alert rows through the retro log's API, without creating/upgrading a database."""
    store = flowstore.FlowStore.open_ro(db_path)
    if store is None:
        return []
    try:
        if store.version < 2:
            return []
        return [(r[0], r[7]) for r in store.retro_rows(since=now - hours * 3600, kind="alert") if r[0] <= now]
    finally:
        store.close()


def starvation_disposition(coder, rows, now, hours):
    """Newest disposition naming the pane, resolved model, alias, or short model word."""
    models = (coder.get("label_config") or {}).get("models", {})
    model = coder["model"]
    model = models.get(model, {}).get("alias_of", model)
    names = {model, coder["model"]}
    if coder.get("pane"):
        names.add(coder["pane"])
    names.update(name for name, spec in models.items() if spec.get("alias_of", name) == model)
    words = re.findall(r"[a-zA-Z]+", model)
    if words:
        names.add(words[-1])  # gpt-6.2-astra -> Astra; claude-opus-5-5 -> Opus
    pattern = re.compile(r"(?<![\w.-])(?:" + "|".join(re.escape(n) for n in sorted(names)) + r")(?![\w-]|\.\w)", re.I)
    since = now - hours * 3600
    matches = [(at, text) for at, text in rows if since <= at <= now and pattern.search(text)]
    if matches:
        at, text = max(enumerate(matches), key=lambda item: (item[1][0], item[0]))[1]
        text = ' '.join(text.split())
        if len(text) > 160:
            text = text[:160] + "…"
        return f"disposition {time.strftime('%H:%M', time.localtime(at))}: {text}"
    return f"no disposition logged since {time.strftime('%H:%M', time.localtime(since))}"


def compute(d, now, th, window_hours=24, previous_panes=None):
    """Figures and alert lines from the plain data `d`. Returns (figures dict, [(key, subject, text)])."""
    win0 = now - window_hours * 3600
    tasks = d["tasks"]
    by_id = {t["id"]: t for t in tasks}
    unread = d.get("unread", {})
    alerts = [("servbot_unread", name, why) for name, why in unread.items()]

    load = d.get("mjs_load") or {}
    outage = (not load.get("slots_error") and not load.get("waits_error")
              and (load.get("slots") or {}).get("all_disabled"))
    grouped = []

    def alert(key: AlertKey, subject, text, *, group=True):
        if "tips" in unread and key in (AlertKey.APPROVED_UNMERGED_HOURS, AlertKey.REVIEW_CHANGES_UNHANDLED):
            return
        if "jobs" in unread and key == AlertKey.TASK_PANE_IDLE_MINUTES:
            return
        if outage and group and key in (AlertKey.LANE_PARKED_MINUTES, AlertKey.CODER_IDLE_MINUTES,
                                        AlertKey.CODER_STARVED_MINUTES, AlertKey.TIP_READY_MINUTES,
                                        AlertKey.REVIEW_CHANGES_UNHANDLED):
            grouped.append((key.value, subject, text))
            return
        alerts.append((key.value, subject, text))

    # ---- reviews: verdicts, newest last -------------------------------------------------------------------------------------
    revs = []
    for t in tasks:
        if t.get("role") == "review" and t.get("state") == "done" and t.get("finished") is not None:
            v = parse_verdict(t.get("note"))
            if v:
                of = by_id.get(t.get("of"))
                revs.append({"id": t["id"], "t": t["finished"], "v": v, "lane": of.get("lane") if of else None, "report": t.get("report")})
    revs.sort(key=lambda r: r["t"])
    carried = set(d.get("carried_reviews") or ())
    # m7-harden3 (carried row 2): the CHANGES alerts skip a review whose findings were all carried
    alert_revs = [r for r in revs if r["id"] not in carried]

    # ---- 1. lanes -----------------------------------------------------------------------------------------------------------
    lanes = {}
    for lane, branch in d["lanes"].items():
        names = {lane, branch} - {None}
        ms = [m["ts"] for m in d["merges"] if m["name"] in names]
        last_merge = max(ms) if ms else None
        lr = [r for r in alert_revs if r["lane"] == lane]
        streak = 0
        for r in reversed(lr):
            if r["v"] != "changes":
                break
            streak += 1
        open_tips = sorted((t for t in d["tips"] if t.get("lane") == lane and t.get("state") == "open"), key=lambda t: t.get("created") or 0)
        tip = open_tips[-1] if open_tips else None
        L = {"branch": branch, "last_merge": last_merge, "changes_in_a_row": streak, "tip": None}
        if tip:
            cs = d["tip_commits"].get(tip["id"])
            L["tip"] = {"id": tip["id"], "status": tip.get("status"), "rev": (tip.get("rev") or "")[:9],
                        "unmerged": None if cs is None else len(cs), "oldest_unmerged": min(cs) if cs else None}
            if cs and (now - min(cs)) / 3600 > th["lane_unmerged_hours"]:
                alert(AlertKey.LANE_UNMERGED_HOURS, lane, f"tip {tip['id']} {L['tip']['rev']} has {len(cs)} unmerged commit(s), the oldest "
                      f"{fmt_age(now - min(cs))} old (limit {th['lane_unmerged_hours']}h)")
        if streak >= th["lane_changes_in_a_row"]:
            alert(AlertKey.LANE_CHANGES_IN_A_ROW, lane, f"{streak} reviews in a row asked for changes (limit {th['lane_changes_in_a_row']})")
        lanes[lane] = L

    # ---- 1b. approved reviews whose reviewed tip is not in the integration branch (m7-flowunmerged20a, m7-flowpicked20a) -----
    raw_au = d.get("approved_unmerged") or {}
    au_outer = []
    for item in raw_au.get("outer") or []:
        since_ts = item.get("since") if _finite(item.get("since")) else item.get("finished")
        age = max(0.0, now - since_ts) if _finite(since_ts) else None
        au_outer.append({**item, "age": age})
    au_outer.sort(key=lambda x: (x["since"] if _finite(x.get("since")) else math.inf, x.get("task") or "", x.get("review") or ""))
    au_via = []
    for item in raw_au.get("via") or []:
        since_ts = item.get("since") if _finite(item.get("since")) else item.get("finished")
        age = max(0.0, now - since_ts) if _finite(since_ts) else None
        au_via.append({**item, "age": age})
    au_via.sort(key=lambda x: (x["since"] if _finite(x.get("since")) else math.inf, x.get("task") or "", x.get("review") or ""))
    au_ack = list(raw_au.get("acknowledged") or [])
    au_unreadable = list(raw_au.get("unreadable") or [])
    au_oldest = au_outer[0] if au_outer else None
    au_commits = raw_au.get("commits")
    if au_commits is None:
        au_commits = sum(x.get("commits") or 0 for x in au_outer)
    approved_unmerged = {
        "count": len(au_outer),
        "commits": au_commits,
        "oldest_age": au_oldest["age"] if au_oldest else None,
        "oldest_task": au_oldest["task"] if au_oldest else None,
        "oldest_review": au_oldest["review"] if au_oldest else None,
        "tips": au_outer,
        "via": au_via,
        "via_n": len(au_via),
        "acknowledged": au_ack,
        "acknowledged_n": len(au_ack),
        "unreadable": au_unreadable,
        "unreadable_n": len(au_unreadable),
    }
    if au_oldest and au_oldest["age"] is not None and au_oldest["age"] / 3600 > th["approved_unmerged_hours"]:
        alert(AlertKey.APPROVED_UNMERGED_HOURS, au_oldest["task"],
              f"{len(au_outer)} approved tip(s) unmerged ({au_commits} commit(s)), oldest {au_oldest['task']} "
              f"({au_oldest.get('rev') or '?'}) approved {fmt_age(au_oldest['age'])} ago (limit {th['approved_unmerged_hours']}h)")

    # ---- 2. reviews ---------------------------------------------------------------------------------------------------------
    def counts(rs):
        a = sum(1 for r in rs if r["v"] == "approve")
        c = len(rs) - a
        return {"approve": a, "changes": c, "rate": (c / len(rs)) if rs else None}

    last10 = alert_revs[-10:]
    in_win = [r for r in revs if r["t"] >= win0]
    days = []
    for k in range(3):
        days.append(counts([r for r in revs if now - (k + 1) * DAY < r["t"] <= now - k * DAY]))
    sev = {"P0": 0, "P1": 0, "P2": 0, "P3": 0}
    cls = {c: 0 for c in (*CLASSES, "untagged")}
    missing = 0
    for r in in_win:
        text = d["reviews_text"].get(r["id"])
        if text is None:
            missing += 1
            continue
        for s, c in parse_findings(text):
            sev[s] += 1
            cls[c] += 1
    reviews = {"last10": counts(last10), "last10_n": len(last10), "window": counts(in_win), "window_n": len(in_win), "days": days,
               "findings_by_severity": sev, "findings_by_class": cls, "files_missing": missing,
               "carried_skipped": len(revs) - len(alert_revs)}
    r10 = reviews["last10"]["rate"]
    if len(last10) >= 10 and r10 is not None and r10 > th["changes_rate_last10"]:
        alert(AlertKey.CHANGES_RATE_LAST10, "all", f"{reviews['last10']['changes']} of the last 10 reviews asked for changes "
              f"(rate {r10:.2f}, limit {th['changes_rate_last10']})")

    # ---- 3. latency ---------------------------------------------------------------------------------------------------------
    lat, before = [], []
    for t in d["tips"]:
        mts = d["tip_merge_ts"].get(t["id"])
        if t.get("state") != "merged" or mts is None or mts < win0:
            continue
        fins = [by_id[x]["finished"] for x in (t.get("tasks") or []) + (t.get("fixes") or [])
                if x in by_id and by_id[x].get("role") == "code" and by_id[x].get("finished") is not None]
        if fins:
            row = {"tip": t["id"], "lane": t.get("lane"), "seconds": mts - max(fins)}
            (lat if row["seconds"] >= 0 else before).append(row)
    # m7-retrotool35fix1: a merged tip whose merge time could not be read is a GAP: named with its reason, never in the median, and
    # the median is marked incomplete (its window cannot be told, so every such merged tip is listed). A tip id missing from both
    # maps (data from an older collect) counts as unknown too.
    unknown = []
    for t in d["tips"]:
        if t.get("state") == "merged" and d["tip_merge_ts"].get(t["id"]) is None:
            why = d.get("tip_merge_unknown", {}).get(t["id"]) or "no merge time recorded"
            unknown.append({"tip": t["id"], "lane": t.get("lane"), "reason": why})
    for h in d.get("hand_merges") or []:
        if h.get("unknown_reason"):
            unknown.append({"tip": h["id"], "lane": h.get("lane"), "reason": h["unknown_reason"]})
            continue
        mts = h.get("ts")
        if not _finite(mts) or mts < win0:
            continue
        fins = [by_id[x]["finished"] for x in (h.get("tasks") or [])
                if x in by_id and by_id[x].get("role") == "code" and by_id[x].get("finished") is not None]
        if fins:
            row = {"tip": h["id"], "lane": h.get("lane"), "seconds": mts - max(fins), "hand": True}
            (lat if row["seconds"] >= 0 else before).append(row)
        else:
            unknown.append({"tip": h["id"], "lane": h.get("lane"), "reason": "no finished code task matched hand merge"})
    if d.get("merge_log_error"):
        unknown.append({"tip": "merge.log", "lane": None, "reason": d["merge_log_error"]})
    for bad in d.get("merge_log_unparsed") or []:
        unknown.append({"tip": f"merge.log:{bad['line']}", "lane": None, "reason": bad["reason"]})
    secs = [x["seconds"] for x in lat]
    # m7-retrotool35: a merge time before the tip's last code finish is a wrong record, never a latency: it is listed apart
    # (`latency.merged_before_finish`) and left out of the median and the worst, which read only real (>= 0) latencies
    latency = {"tips": lat, "median": statistics.median(secs) if secs else None, "worst": max(secs) if secs else None,
               "merged_before_finish": before, "unknown": unknown, "unknown_n": len(unknown), "complete": not unknown}

    # ---- 4. idle lanes ------------------------------------------------------------------------------------------------------
    idle = {}
    open_jobs = {}
    for job in d["jobs"]:
        if job.get("state") == "open" and job.get("task") in by_id:
            open_jobs.setdefault(job["task"], []).append(job)
    task_panes, limited_panes = None, []
    if d.get("idle_panes") is not None:
        task_panes = {}
        by_pane = {a["pane_id"]: a for a in d["idle_panes"]}
        by_name = {a["name"]: a for a in d["idle_panes"] if isinstance(a.get("name"), str)}
        for t in tasks:
            if t.get("state") != "running":
                continue
            pane_id = t.get("pane_id")
            a = by_pane.get(pane_id) if pane_id else by_name.get(t.get("pane"))
            if a is None:
                continue
            ident = t["id"]
            visible = a.get("visible") or ""
            limit = limit_line(visible)
            if limit:                                             # stopped on its provider's usage limit: listed, no alert (m7-waitlimit1)
                limited_panes.append({"id": ident, "pane": t.get("pane") or a["pane_id"], "line": limit})
                continue
            if waiting_background(visible):                        # waits on its own background shell/task: not idle, its clock starts again
                continue
            session = a.get("agent_session")
            identity = [a["pane_id"], a["terminal_id"], a["state_change_seq"], t.get("started"),
                        session.get("value") if isinstance(session, dict) else None]
            prior = (previous_panes or {}).get(ident, {})
            since = prior["since"] if prior.get("identity") == identity else now
            task_panes[ident] = {"identity": identity, "since": since}
            minutes = (now - since) / 60
            if minutes > th["task_pane_idle_minutes"] and ident not in open_jobs:
                pane = t.get("pane") or a["pane_id"]
                alert(AlertKey.TASK_PANE_IDLE_MINUTES, ident, f"pane {pane} ({a['agent_status']}) idle for {minutes:.1f}m "
                      f"(limit {th['task_pane_idle_minutes']}m)")
    for r in d.get("unhandled_reviews", []):
        filename = Path(r["report"]).name if r.get("report") else "the review file name"
        alert(AlertKey.REVIEW_CHANGES_UNHANDLED, r["id"], f"review of {r['of']} asked for changes {(now - r['finished']) / 60:.1f}m ago "
              f"and has no follow-up (limit {th['review_changes_unhandled']}m). "
              f"Put {filename} in the fix brief. Do not use --after {r['id']} because Servbot blocks the fix.")
    parked_at = d.get("parked_at", {})
    for lane in d["lanes"]:
        lane_tasks = [t for t in tasks if t.get("lane") == lane and t.get("role") == "code"]
        ran = sorted((t for t in lane_tasks if t.get("started") is not None and t.get("state") != "cancelled"),
                     key=lambda t: t["started"])
        parked = [t for t in lane_tasks if t.get("state") == "parked"]
        if not parked and not any(t["started"] >= win0 for t in ran):
            idle[lane] = {"active": False}
            continue
        gaps = []
        for a_, b_ in zip(ran, ran[1:]):
            if a_.get("finished") is not None and b_["started"] > a_["finished"] and b_["started"] >= win0:
                gaps.append(b_["started"] - max(a_["finished"], win0))  # clipped to the window
        running = any(t.get("state") == "running" for t in ran)
        fins = [t["finished"] for t in ran if t.get("finished") is not None]
        current = None if running or parked or not fins else now - max(fins)
        queued = sum(1 for t in lane_tasks if t.get("state") in ("queued", "ready"))
        idle[lane] = {"active": True, "gaps": gaps, "total_gap": sum(gaps), "worst_gap": max(gaps) if gaps else None, "running": running,
                      "parked": bool(parked), "current_gap": current, "queued": queued}
        for t in parked:
            waiting = open_jobs.get(t["id"], [])
            if not waiting:
                continue
            since = parked_at.get(t["id"])
            estimate = since is None
            if estimate:
                since = min(j["created"] for j in waiting)
            age = now - since
            if age / 60 > th["lane_parked_minutes"]:
                if parked_task_mjs_healthy(waiting, d.get("parked_mjs"), now, th["lane_parked_minutes"] * 60):
                    continue
                job_ids = ", ".join(j["id"] for j in waiting)
                approx = "about " if estimate else ""
                alert(AlertKey.LANE_PARKED_MINUTES, t["id"], f"{lane}: parked on jobs {job_ids} for {approx}{fmt_age(age)} "
                      f"(limit {th['lane_parked_minutes']}m)")

    # ---- 4b. free coders (one shared queue, user 2026-11-26): a coder pane with no running task while a ready task of its model waits
    # Servbot's own blockers decide what is ready (`runnable`, from collect()); unreadable: the check is skipped, never guessed
    blockers_unread = d.get("coders") is not None and "runnable" in d and d["runnable"] is None
    free_coders = None if "tasks" in unread or d.get("coders") is None or blockers_unread else \
        free_coder_panes(d["coders"], tasks, by_id, now, d.get("runnable"), d.get("pane_work"))
    for c in free_coders or []:
        if c["idle"] / 60 > th["coder_idle_minutes"]:
            alert(AlertKey.CODER_IDLE_MINUTES, c["pane"], f"free for {fmt_age(c['idle'])} while {c['ready']} ready {c['model']} task(s) wait, "
                  f"first {c['first']} (limit {th['coder_idle_minutes']}m)")

    # Ready review tasks share the coder readiness clock and blockers; pane count is capacity, not current availability.
    if th["review_ready_minutes"] > 0 and not ("runnable" in d and d["runnable"] is None):
        for since, _, tid in ready_for(None, tasks, by_id, now, d.get("runnable"), role="review"):
            minutes = (now - since) / 60
            if minutes > th["review_ready_minutes"]:
                t = by_id[tid]
                panes = sum(task_matches(c, t) and (t.get("lane") is None or t["lane"] == c.get("lane"))
                            for c in d.get("reviewers") or [])
                alert(AlertKey.REVIEW_READY, tid, f"ready {minutes:.0f} min, {panes} review pane(s) of its model enabled")

    # ---- 4c. starved coders (m7-flowalert1): a free coder pane and no ready task of its model, the empty queue 4b leaves out --------
    # Herdr unreadable (agent_states None): Servbot cannot tell which pane takes input, so neither can this check: skipped, not guessed
    starved_herdr_unread = d.get("coders") is not None and not blockers_unread and d.get("agent_states") is None
    starved = None if "tasks" in unread or d.get("coders") is None or blockers_unread or starved_herdr_unread else \
        starved_coder_panes(d["coders"], tasks, by_id, now, d.get("runnable"), d.get("parked_at"), d.get("agent_states"), None if "jobs" in unread else d["jobs"])
    mjs_load = d.get("mjs_load")
    mjs_text = fmt_mjs_load(mjs_load)
    for c in starved or []:
        if c["idle"] is None or c["idle"] / 60 > th["coder_starved_minutes"]:
            how = "with no Servbot task on record" if c["idle"] is None else f"for {fmt_age(c['idle'])}"
            coder = next(p for p in d["coders"] if p["pane"] == c["pane"])
            disposition = starvation_disposition(coder, d.get("dispositions", []), now,
                                                  th.get("starved_disposition_hours", DEFAULTS["starved_disposition_hours"]))
            bound = fmt_bound_waiting(c.get("bound_waiting") or [], now)
            alert(AlertKey.CODER_STARVED_MINUTES, c["pane"], f"{c['model']} coder free {how} and no ready {c['model']} task is queued for it "
                  f"(limit {th['coder_starved_minutes']}m): queue from .team/orch/backlog.md"
                  f"{c.get('reason', '')}{bound}; {mjs_text}; {disposition}", group=not c.get("reason"))
    # ---- 4d. early warning (m7-flowalert1): every enabled coder of a model on a task, too little queued behind them -----------------
    last_tasks = None if "tasks" in unread or d.get("coders") is None or blockers_unread else type_last_tasks(d["coders"], tasks, by_id, d.get("runnable"))
    for model, x in (last_tasks or {}).items():
        if x["queued"] < th["coder_type_queue_below"]:
            on = ", ".join(f"{p} {t}" for p, t in x["panes"])
            parked = [(c["pane"], t["id"]) for c in d["coders"]
                      for t in parked_tasks(c, tasks) if t["id"] in open_jobs]
            parked_text = "unread" if "jobs" in unread else ", ".join(f"{p} {t}" for p, t in parked) or "none"
            alert(AlertKey.CODER_TYPE_QUEUE_BELOW, model, f"all {len(x['panes'])} enabled {model} coder(s) are on a task ({on}) and {x['queued']} "
                  f"{model} task(s) are queued behind them (limit below {th['coder_type_queue_below']}): queue from .team/orch/backlog.md "
                  f"before one goes idle; parked on live jobs: {parked_text}")
    # ---- 4e. the orchestrator's context size (m7-flowalert1, flow note 2026-11-27 item 4.3) ---------------------------------------
    ctx = d.get("orch_context")
    if ctx and ctx.get("tokens") is not None and ctx["tokens"] > th["orch_context_tokens"]:
        at = f" at {fmt_time(ctx['at'])}" if ctx.get("at") else ""
        alert(AlertKey.ORCH_CONTEXT_TOKENS, ctx["pane"], f"context {ctx['tokens']:,} tokens (last request{at}: input + cache read + cache write; "
              f"limit {th['orch_context_tokens']:,}): cycle at the next quiet point: write HANDOFF.md, then "
              'tools/session_cycle.py --pane "$HERDR_PANE_ID"')

    # ---- 5. unprocessed events ----------------------------------------------------------------------------------------------
    ev = {"last_poll": d["last_poll"], "oldest": None, "count": 0}
    if d["last_poll"] is not None:
        pend = [(t["finished"], t["id"]) for t in tasks if t.get("finished") is not None and t.get("state") != "cancelled"
                and t["finished"] > d["last_poll"]]
        pend += [(j["finished"], j["id"]) for j in d["jobs"] if j.get("finished") is not None and j["finished"] > d["last_poll"]]
        ev["count"] = len(pend)
        if pend:
            ts, ident = min(pend)
            ev["oldest"] = {"id": ident, "finished": ts, "age": now - ts}
            if (now - ts) / 60 > th["unprocessed_event_minutes"]:
                alert(AlertKey.UNPROCESSED_EVENT_MINUTES, ident, f"finished {fmt_age(now - ts)} ago, after the last wake poll "
                      f"{fmt_time(d['last_poll'])} (limit {th['unprocessed_event_minutes']}m; {len(pend)} unprocessed)")

    # ---- tips ready and unmerged --------------------------------------------------------------------------------------------
    job_fin = {j["id"]: j.get("finished") for j in d["jobs"]}
    merging = d.get("active_merge")
    merging_revs = set(merging.get("revs") or ()) if isinstance(merging, dict) else set()
    merging_since = merging.get("since") if isinstance(merging, dict) else None
    if not (isinstance(merging_since, (int, float)) and not isinstance(merging_since, bool) and merging_since <= now):
        merging_revs, merging_since = set(), None
    tips_ready = []
    for t in d["tips"]:
        if t.get("state") == "open" and t.get("status") == "ready":
            marks = [job_fin.get(t.get("job"))]
            marks += [by_id[r["review"]].get("finished") for r in (t.get("reviews") or []) if r.get("review") in by_id]
            marks = [m for m in marks if m is not None]
            missing = ("jobs" in unread and t.get("job")) or ("tasks" in unread and t.get("reviews"))
            since = max(marks) if marks and not missing else None
            rev = (t.get("rev") or "").lower()
            is_merging = bool(rev and rev in merging_revs)
            entry = {"id": t["id"], "lane": t.get("lane"), "since": since}
            if is_merging:
                entry["merging_since"] = merging_since
            tips_ready.append(entry)
            if is_merging:
                if (now - merging_since) / 60 > TIP_MERGING_MINUTES:
                    alert(AlertKey.TIP_READY_MINUTES, t["id"], f"tip {t['id']} ({t.get('lane')}) has been merging for "
                          f"{fmt_age(now - merging_since)} (limit {TIP_MERGING_MINUTES}m)", group=False)
            elif since is not None and (now - since) / 60 > th["tip_ready_minutes"]:
                alert(AlertKey.TIP_READY_MINUTES, t["id"], f"tip {t['id']} ({t.get('lane')}) has been ready and unmerged for "
                      f"{fmt_age(now - since)} (limit {th['tip_ready_minutes']}m)")

    if grouped:
        alert(AlertKey.MJS_OUTAGE, "mjs", "MJS outage, all hosts disabled. Affected alerts: " + ", ".join(
            f"{key} {subject}" for key, subject, _ in grouped))

    # ---- held tips (m7-demtrip1): orch_automerge.py holds a CHECK FAILED tip at its revision (the demotion tripwire's list in `why`) ------
    open_revs = {t["id"]: t.get("rev") for t in d["tips"] if t.get("state") == "open"}
    held = [h for h in (d.get("held_tips") or []) if h.get("rev") and open_revs.get(h["id"]) == h["rev"]]
    for h in held:
        alert(AlertKey.TIP_HELD, h["id"], f"tip {h['id']} ({h.get('lane') or '?'} {h['rev'][:10]}) is held by automerge: "
              f"{(h.get('why') or 'CHECK FAILED (no reason recorded)')[:300]}")

    # ---- progress (m7-demtrip1): MATCHING + FAKEMATCH must not fall between two progress rows ----------------------------------
    prog = None
    rows = d.get("progress") or []
    if len(rows) >= 2:
        a0, a1 = rows[-2], rows[-1]
        prog = {"from": a0["done"], "to": a1["done"], "change": a1["done"] - a0["done"], "rows": f"{a0['date']} {a0['commit']} -> {a1['date']} {a1['commit']}"}
        if a0["done"] - a1["done"] > th["progress_done_drop"]:
            alert(AlertKey.PROGRESS_DONE_DROP, a1["commit"], f"MATCHING + FAKEMATCH fell from {a0['done']} to {a1['done']} ({prog['change']}) between "
                  f"docs/progress.csv rows {prog['rows']} (limit {th['progress_done_drop']}); tools/demotecheck.py on each lane tip merged "
                  "between them names the functions")

    # ---- 6. push and gate ---------------------------------------------------------------------------------------------------
    results = [_gate_result(g["last"]) for g in d["gates"]]
    streak = 0
    for r in results:
        if r == "running":
            continue
        if r != "FAILED":
            break
        streak += 1
    newest = d["gates"][0] if d["gates"] else None
    branch = d.get("branch") or integration_branch()  # a fixture without the key reads the configured branch
    push = {"branch": branch, "ahead": d["ahead"], "last_push": d["last_push"],
            "hours_since_push": None if d["last_push"] is None else (now - d["last_push"]) / 3600,
            "gate": None if not newest else {"n": newest["n"], "result": results[0], "mtime": newest["mtime"],
                                              "age": None if newest["mtime"] is None else now - newest["mtime"]},
            "gates_failed_in_a_row": streak}
    if d["ahead"] and d["last_push"] is not None and (now - d["last_push"]) / 3600 > th["origin_behind_hours"]:
        alert(AlertKey.ORIGIN_BEHIND_HOURS, branch, f"{branch} is {d['ahead']} commit(s) ahead of origin/{branch}, last push "
              f"{fmt_age(now - d['last_push'])} ago (limit {th['origin_behind_hours']}h)")
    if streak >= th["gates_failed_in_a_row"]:
        alert(AlertKey.GATES_FAILED_IN_A_ROW, "gate", f"{streak} gates in a row failed (newest gate{newest['n']}; limit {th['gates_failed_in_a_row']})")

    tip_unmerged_sum = sum(x["tip"]["unmerged"] or 0 for x in lanes.values() if x["tip"])
    unmerged_total = raw_au.get("unmerged_commits_total")
    if unmerged_total is None:
        unmerged_total = tip_unmerged_sum + (au_commits if au_outer else 0)
    summary = {"unmerged_total": unmerged_total,
               "lanes_active": sum(1 for x in idle.values() if x["active"]),
               "lanes_idle_now": sum(1 for x in idle.values() if x["active"] and x["current_gap"] is not None)}
    figures = {"now": now, "window_hours": window_hours, "lanes": lanes, "approved_unmerged": approved_unmerged,
               "reviews": reviews, "latency": latency, "idle": idle,
               "events": ev, "tips_ready": tips_ready, "push_gate": push, "summary": summary, "task_panes": task_panes,
               "limited_panes": limited_panes,
               "free_coders": free_coders, "free_coders_unread": blockers_unread,
               "starved_coders": starved, "starved_herdr_unread": starved_herdr_unread, "mjs_load": mjs_load,
               "type_last_tasks": last_tasks, "orch_context": ctx, "held_tips": held, "progress": prog}
    if unread:
        figures["unread"] = unread
    if grouped:
        figures["outage_alerts"] = grouped
    return figures, alerts


def free_coder_panes(coders, tasks, by_id, now, runnable=None, pane_work=None):
    """[{"pane", "model", "idle", "ready", "first"}] for each coder pane that runs no task while a task it could take is ready: a code task of
    the pane's model, queued or ready, unbound or bound to the pane's lane, whose dependencies are all done and, given `runnable` (Servbot's
    own blockers, `servbot_runnable()`), that Servbot would dispatch now. `idle` counts from the later of the pane's last finished task and
    the moment the first such task became runnable (`runnable`'s time; without it the task's `ready_at`, else its creation or its last
    dependency's finish). `pane_work` (`pane_work()`, Servbot's events log) adds the stays the rows do not show: a pane whose latest
    started task (a resumed one included) is still running is busy, and one whose latest task parked or ended counts from that moment,
    like a finish (m7-orchtools1)."""
    res = []
    for c in coders:
        if any(t.get("state") == "running" and t.get("pane") == c["pane"] for t in tasks):
            continue
        stay = (pane_work or {}).get(c["pane"])
        if stay and stay["until"] is None and (by_id.get(stay["task"]) or {}).get("state") == "running":
            continue  # the log's open stay, confirmed by the row: a stale log entry (a task long gone) never hides a free pane
        since = ready_for(c, tasks, by_id, now, runnable)
        if not since:
            continue
        since.sort()
        fins = [t["finished"] for t in tasks if t.get("pane") == c["pane"] and t.get("finished") is not None]
        if stay and stay["until"] is not None:
            fins.append(min(stay["until"], now))
        start = max([since[0][0]] + fins)
        res.append({"pane": c["pane"], "model": c["model"], "idle": max(0.0, now - start), "ready": len(since), "first": since[0][2]})
    return res


def ready_for(c, tasks, by_id, now, runnable=None, role="code"):
    """[(runnable since, seq, task id)] of ready tasks of `role`, optionally matched to pane `c` (None means all panes): queued or ready,
    dependencies all done and (given `runnable`, Servbot's own blockers) one Servbot would dispatch."""
    since = []
    for t in tasks:
        if t.get("role") != role or t.get("state") not in ("queued", "ready"):
            continue
        if c is not None and (not task_matches(c, t) or (t.get("lane") is not None and t.get("lane") != c["lane"])):
            continue
        deps = [by_id.get(x) for x in (t.get("deps") or [])]
        if any(dep is None or dep.get("state") != "done" for dep in deps):
            continue
        if runnable is not None and t["id"] not in runnable:
            continue  # Servbot would not dispatch it: a claim overlap, a dependency review that asked for changes, a pre-review hold
        ready = max([t.get("ready_at") or t.get("created") or now] + [dep.get("finished") or 0 for dep in deps])
        if runnable is not None:
            ready = max(ready, runnable[t["id"]])
        since.append((ready, t.get("seq") or 0, t["id"]))
    return since


def parked_tasks(coder, tasks):
    """Park clears pane, so use the retained lane (or pane for older records)."""
    return [t for t in tasks if t.get("role") == "code" and t.get("state") == "parked"
            and (t.get("pane") == coder["pane"] or (coder.get("lane") and t.get("lane") == coder["lane"]))]


def busy_coder_lanes(coders, tasks):
    """Set of lane names currently running a code task (by task `lane`, `run_lane`, or running coder `pane`)."""
    pane_to_lane = {p["pane"]: p["lane"] for p in coders if p.get("pane") and p.get("lane")}
    busy = set()
    for x in tasks:
        if x.get("role") != "code" or x.get("state") != "running":
            continue
        for lane in (x.get("lane"), x.get("run_lane"), pane_to_lane.get(x.get("pane"))):
            if isinstance(lane, str) and lane:
                busy.add(lane)
    return busy


def bound_waiting_for(c, tasks, by_id, now, busy_lanes, runnable=None):
    """[{"id", "lane", "state", "since"}] of runnable code tasks matching coder `c` that are bound to another
    lane currently in `busy_lanes`, sorted by (since, seq, id)."""
    found = []
    for t in tasks:
        if t.get("role") != "code" or t.get("state") not in ("queued", "ready"):
            continue
        target_lane = t.get("lane")
        if not isinstance(target_lane, str) or not target_lane or target_lane == c.get("lane") or target_lane not in busy_lanes:
            continue
        if not task_matches(c, t):
            continue
        deps = [by_id.get(x) for x in (t.get("deps") or [])]
        if any(dep is None or dep.get("state") != "done" for dep in deps):
            continue
        if runnable is not None and t["id"] not in runnable:
            continue
        marks = [dep["finished"] for dep in deps if _finite(dep.get("finished"))]
        if _finite(t.get("ready_at")):
            marks.append(t["ready_at"])
        elif _finite(t.get("created")):
            marks.append(t["created"])
        if runnable is not None and _finite(runnable.get(t["id"])):
            marks.append(runnable[t["id"]])
        ready = max(marks) if marks else now
        found.append((ready, t.get("seq") or 0, t["id"], target_lane, t["state"]))
    found.sort()
    return [{"id": tid, "lane": lane, "state": state, "since": since} for since, _, tid, lane, state in found]


def fmt_bound_waiting(bound_waiting, now):
    """Format ready/queued tasks bound to busy lanes for `coder_starved_minutes` and section 4."""
    if not bound_waiting:
        return ""
    parts = [f"{b['id']} ({b['state']}, lane {b['lane']}, ready since {when(b['since'], now)})" for b in bound_waiting]
    return "; ready task(s) bound to busy lane: " + ", ".join(parts)


def starved_coder_panes(coders, tasks, by_id, now, runnable=None, parked_at=None, agents=None, jobs=()):
    """[{"pane", "model", "idle", "since", "bound_waiting"}] for each coder pane Servbot would dispatch to now (no task running on it and `dispatchable()` with
    Herdr's `agents`, `agent_states()`) while no ready task of its model is there for it (`ready_for` is empty): the empty queue that
    `coder_idle_minutes` leaves out (m7-flowalert1). A parked task frees its pane (Servbot clears the task's pane when it parks), so a pane
    whose task is parked on an open job is reserved for its resume and does not count. Closed jobs use their latest finish as the
    lost-wake clock; without a job record, `idle` counts from the last finish or park (`parked_at`, else task start); `since` None and idle None when Servbot has no task on record for the pane. None when Herdr is
    unavailable (`agents` None): dispatchability cannot be told, so the check is skipped (m7-flowalert1fix)."""
    if agents is None:
        return None
    busy_lanes = busy_coder_lanes(coders, tasks)
    res = []
    for c in coders:
        if any(t.get("state") == "running" and t.get("pane") == c["pane"] for t in tasks):
            continue
        if not dispatchable(c, agents.get(c["pane"])):
            continue  # absent, another identity, no terminal, working or not ready for input: the dispatcher would not send to it either
        if ready_for(c, tasks, by_id, now, runnable):
            continue  # coder_idle_minutes' case
        parked = parked_tasks(c, tasks)
        if parked and jobs is None:
            continue
        waiting = [j for j in (jobs or ()) if j.get("task") in {t["id"] for t in parked}]
        if any(j.get("state") == "open" for j in waiting):
            continue
        closed = [j for j in waiting if j.get("finished") is not None]
        marks = [t["finished"] for t in tasks if t.get("pane") == c["pane"] and t.get("finished") is not None]
        marks += [(parked_at or {}).get(t["id"]) or t.get("started") or 0 for t in tasks
                  if t.get("role") == "code" and t.get("state") == "parked" and c.get("lane") and t.get("lane") == c["lane"]]
        marks += [j["finished"] for j in closed]
        marks = [m for m in marks if m]
        since = max(marks) if marks else None
        row = {"pane": c["pane"], "model": c["model"], "since": since, "idle": None if since is None else max(0.0, now - since)}
        task_marks = [(t.get("finished"), t["id"]) for t in tasks
                      if t.get("pane") == c["pane"] and t.get("finished") is not None]
        task_marks += [((parked_at or {}).get(t["id"]) or t.get("started") or 0, t["id"]) for t in parked]
        row["task"] = max(task_marks)[1] if task_marks else None
        row["bound_waiting"] = bound_waiting_for(c, tasks, by_id, now, busy_lanes, runnable)
        if c.get("label_config"):
            row["label_config"] = c["label_config"]
        if closed:
            row["reason"] = "; lost wake: parked task(s) " + ", ".join(sorted({j["task"] for j in closed})) + " have closed jobs and have not resumed"
        res.append(row)
    return res


def type_last_tasks(coders, tasks, by_id, runnable=None):
    """{model: {"panes": [(pane, running task)], "queued": n}} for each model whose enabled coders all run a task (the early warning,
    m7-flowalert1). `queued` counts the code tasks of the model, queued or ready, that one of its coders could take (unbound or bound to its
    lane) and that are ready (Servbot would dispatch them: `runnable`, else all dependencies done) or wait only on reviews still to come (each
    dependency not done is a review task queued, ready, running or parked)."""
    out = {}
    for model in sorted({c["model"] for c in coders}):
        cs = [c for c in coders if c["model"] == model]
        run = []
        for c in cs:
            t = next((t for t in tasks if t.get("state") == "running" and t.get("pane") == c["pane"]), None)
            if t is None:
                break
            run.append((c["pane"], t["id"]))
        else:
            n = 0
            for t in tasks:
                if t.get("role") != "code" or t.get("state") not in ("queued", "ready"):
                    continue
                if not any(task_matches(c, t) and (t.get("lane") is None or t.get("lane") == c.get("lane")) for c in cs):
                    continue
                deps = [by_id.get(x) for x in (t.get("deps") or [])]
                open_deps = [dep for dep in deps if dep is None or dep.get("state") != "done"]
                if not open_deps:
                    n += 1 if runnable is None or t["id"] in runnable else 0
                elif all(dep is not None and dep.get("role") == "review" and dep.get("state") in ("queued", "ready", "running", "parked")
                         for dep in open_deps):
                    n += 1
            out[model] = {"panes": run, "queued": n}
    return out


def alert_lines(alerts):
    return [f"ALERT {k} {s}: {t}" for k, s, t in alerts]


# ---------------------------------------------------------------------------------------------------------------------------------
# Rendering
# ---------------------------------------------------------------------------------------------------------------------------------

ALERT_QUERY_DEPS = {
    "tasks": frozenset((
        AlertKey.APPROVED_UNMERGED_HOURS.value,
        AlertKey.CHANGES_RATE_LAST10.value,
        AlertKey.CODER_IDLE_MINUTES.value,
        AlertKey.CODER_STARVED_MINUTES.value,
        AlertKey.CODER_TYPE_QUEUE_BELOW.value,
        AlertKey.LANE_CHANGES_IN_A_ROW.value,
        AlertKey.LANE_PARKED_MINUTES.value,
        AlertKey.REVIEW_CHANGES_UNHANDLED.value,
        AlertKey.REVIEW_READY.value,
        AlertKey.TASK_PANE_IDLE_MINUTES.value,
        AlertKey.UNPROCESSED_EVENT_MINUTES.value,
    )),
    "tips": frozenset((
        AlertKey.APPROVED_UNMERGED_HOURS.value,
        AlertKey.LANE_UNMERGED_HOURS.value,
        AlertKey.REVIEW_CHANGES_UNHANDLED.value,
        AlertKey.TIP_HELD.value,
        AlertKey.TIP_READY_MINUTES.value,
    )),
    "jobs": frozenset((
        AlertKey.CODER_STARVED_MINUTES.value,
        AlertKey.LANE_PARKED_MINUTES.value,
        AlertKey.TASK_PANE_IDLE_MINUTES.value,
        AlertKey.TIP_READY_MINUTES.value,
        AlertKey.UNPROCESSED_EVENT_MINUTES.value,
    )),
}


def _held_unrechecked(in_force, alerts, unread):
    """Held episodes from `in_force` that an incomplete run could not re-check because a required query was unread."""
    if not unread or not in_force:
        return []
    computed = {(k, s) for k, s, _ in alerts}
    held = []
    for k, s in sorted(in_force):
        if (k, s) in computed:
            continue
        missing = [q for q in ("tasks", "tips", "jobs") if q in unread and k in ALERT_QUERY_DEPS[q]]
        if missing:
            held.append((k, s, f"not re-checked ({', '.join(missing)} unread)"))
    return held


def render_md(f, alerts, now, trend=None, held=None):
    L = []
    pct = lambda r: "--" if r is None else f"{r * 100:.0f}%"
    display_alerts = list(alerts) + list(held or ())
    if display_alerts:
        L.append(f"# Flow report {fmt_time(now)}: {len(display_alerts)} alert(s) in force: "
                 + "; ".join(f"{k} {s}" for k, s, _ in display_alerts))
    else:
        L.append(f"# Flow report {fmt_time(now)}: no alerts")
    if f.get("starved_herdr_unread"):
        L[-1] += " (coder_starved_minutes skipped: Herdr unavailable)"
    L.append("")
    unread = f.get("unread", {})
    if f.get("free_coders_unread"):
        L.append("- GAP Servbot blockers unread. Queued and ready fixes cannot clear reviews.")

    def gap(section, *inputs):
        missing = [f"{k} unread ({unread[k]})" for k in inputs if k in unread]
        if missing:
            L.append(f"- GAP {section}: " + ", ".join(missing))
        return bool(missing)

    L.append("## 1. Lanes")
    lane_gap = gap("approved unmerged", "tasks", "tips")
    L.append("| lane | last merge | open tip (status, rev) | unmerged / oldest | changes in a row |")
    L.append("|---|---|---|---|---|")
    for lane, x in f["lanes"].items():
        t = x["tip"]
        tip = "--" if not t else f"{t['id']} {t['status']} {t['rev']}"
        um = "--" if not t or t["unmerged"] is None else f"{t['unmerged']} / {fmt_age(now - t['oldest_unmerged']) if t['oldest_unmerged'] else '--'}"
        if "tips" in unread:
            tip = um = "unread"
        streak = "unread" if "tasks" in unread else x["changes_in_a_row"]
        L.append(f"| {lane} | {when(x['last_merge'], now)} | {tip} | {um} | {streak} |")
    if not lane_gap:
        au = f.get("approved_unmerged") or {}
        if au.get("count") or au.get("via") or au.get("acknowledged") or au.get("unreadable"):
            oldest_str = f", oldest {au['oldest_task']} ({fmt_age(au['oldest_age'])} ago)" if au.get("oldest_task") else ""
            L.append(f"- approved, unmerged: {au.get('count', 0)} tip(s), {au.get('commits', 0)} commit(s){oldest_str}")
            for x in au.get("tips") or []:
                extra = f" (contains {', '.join(x['contained'])})" if x.get("contained") else ""
                L.append(f"  - {x['task']} ({x.get('rev') or '?'}): {x.get('commits', 0)} commit(s), approved {fmt_age(x.get('age'))} ago{extra}")
            for x in au.get("via") or []:
                extra = f" (contains {', '.join(x['contained'])})" if x.get("contained") else ""
                L.append(f"  - {x['task']} ({x.get('rev') or '?'}): {x.get('commits', 0)} commit(s), approved {fmt_age(x.get('age'))} ago, via {x['via']}{extra}")
            if au.get("acknowledged"):
                L.append(f"  - acknowledged: {len(au['acknowledged'])} tip(s)")
                for a in au["acknowledged"]:
                    L.append(f"    - {a['task']} ({a.get('rev') or '?'}): {a['reason']}")
            for u in au.get("unreadable") or []:
                L.append(f"  - GAP: approved review {u['review']} ({u['task']}) commit unreadable: {u['reason']}")
        else:
            L.append("- approved, unmerged: 0")
    r = f["reviews"]
    L.append("")
    L.append("## 2. Reviews")
    if not gap("reviews", "tasks"):
        L.append(f"- last {r['last10_n']}: {r['last10']['approve']} approve / {r['last10']['changes']} changes, changes rate {pct(r['last10']['rate'])}")
        L.append(f"- last {f['window_hours']}h: {r['window']['approve']} approve / {r['window']['changes']} changes, rate {pct(r['window']['rate'])}")
        L.append("- per day (0-24h, 24-48h, 48-72h): " + ", ".join(f"{d['approve']}/{d['changes']} ({pct(d['rate'])})" for d in r["days"]))
        L.append("- findings by severity: " + " ".join(f"{k}={v}" for k, v in r["findings_by_severity"].items())
                 + f" (review files missing: {r['files_missing']})")
        L.append("- findings by class: " + " ".join(f"{k}={v}" for k, v in r["findings_by_class"].items()))
    la = f["latency"]
    L.append("")
    L.append("## 3. Latency (last coder task finish to merge)")
    if not gap("latency", "tasks", "tips"):
        inc = "" if la.get("complete", True) else f" (INCOMPLETE: {len(la['unknown'])} merged tip(s) without a merge time left out)"
        L.append(f"- {len(la['tips'])} tip(s) merged in the window: median {fmt_age(la['median'])}, worst {fmt_age(la['worst'])}{inc}")
        for x in la["tips"]:
            L.append(f"  - {x['tip']} {x['lane']}: {fmt_age(x['seconds'])}")
        if la.get("merged_before_finish"):
            L.append(f"- {len(la['merged_before_finish'])} tip(s) recorded as merged BEFORE their last coder task finished, left out of the "
                     "median (a wrong merge time, never a latency): "
                     + ", ".join(f"{x['tip']} {x['lane']} {-x['seconds']:.0f} s early" for x in la["merged_before_finish"]))
        for x in la.get("unknown", []):
            L.append(f"- GAP: merge time of tip {x['tip']} ({x['lane']}) unknown, left out of the median: {x['reason']}")
    L.append("")
    L.append("## 4. Idle lanes")
    gap("idle lanes and free coders", "tasks")
    gap("parked jobs, idle task alerts and parked coder starvation", "jobs")
    gap("unhandled changes", "tips")
    if f.get("task_panes") is None:
        L.append("- Herdr unavailable: running-task pane idle check skipped.")
    if f.get("limited_panes"):
        L.append("- Usage-limited panes (a running task each, no idle alert):")
        L.extend(f"  - {x['id']} on {x['pane']}: {x['line']}" for x in f["limited_panes"])
    for lane, x in (() if "tasks" in unread else f["idle"].items()):
        if not x["active"]:
            L.append(f"- {lane}: inactive (no coder task started in the window)")
            continue
        if x["parked"]:
            cur = "a task is parked on its jobs"
            if x["running"]:
                cur = f"a task is running and {cur}"
        elif x["running"]:
            cur = "a task is running"
        else:
            cur = f"nothing running for {fmt_age(x['current_gap'])} ({x['queued']} queued)"
        L.append(f"- {lane}: {cur}; window gaps (include paused time): {len(x['gaps'])}, total {fmt_age(x['total_gap'])}, "
                 f"worst {fmt_age(x['worst_gap'])}")
    if f.get("free_coders_unread"):
        L.append("- free coders: Servbot's blockers unreadable (its module or database), check skipped")
    if f.get("free_coders") is not None:
        if not f["free_coders"]:
            L.append("- free coders: none with a ready task of their model")
        for c in f["free_coders"]:
            L.append(f"- free coder {c['pane']} ({c['model']}): {c['ready']} ready task(s), first {c['first']}, free for {fmt_age(c['idle'])}")
    if f.get("starved_herdr_unread"):
        L.append("- starved coders: Herdr unavailable (Servbot's dispatchability cannot be told), check skipped")
    for c in f.get("starved_coders") or []:
        bound = fmt_bound_waiting(c.get("bound_waiting") or [], now)
        L.append(f"- starved coder {c['pane']} ({c['model']}): no ready task of its model, free "
                 + ("(no Servbot task on record)" if c["idle"] is None else f"for {fmt_age(c['idle'])}")
                 + bound)
    if f.get("starved_coders") or f.get("mjs_load") is not None:
        load = f.get("mjs_load") or {}
        prefix = "GAP " if load.get("slots_error") or load.get("waits_error") else ""
        L.append(f"- {prefix}{fmt_mjs_load(f.get('mjs_load'))}")
    for model, x in (f.get("type_last_tasks") or {}).items():
        L.append(f"- {model}: every enabled coder on a task, {x['queued']} queued behind them")
    ctx = f.get("orch_context")
    if ctx is not None:
        L.append(f"- orchestrator context ({ctx['pane']}): " + ("no usage record yet" if ctx.get("tokens") is None else
                 f"{ctx['tokens']:,} tokens at {fmt_time(ctx['at']) if ctx.get('at') else '--'}"))
    e = f["events"]
    L.append("")
    L.append("## 5. Unprocessed events")
    gap("ready times", "tasks", "tips", "jobs")
    gap("held tips", "tips")
    incomplete = gap("finished events", "tasks", "jobs")
    if e["last_poll"] is None:
        L.append("- wake-state.json has no last_poll")
    else:
        o = e["oldest"]
        empty = "no known finishes" if incomplete else "nothing finished since"
        prefix = "known subset, " if incomplete else ""
        L.append(f"- last wake poll {when(e['last_poll'], now)}; {prefix}" + (empty if not o else
                 f"{e['count']} finished since, oldest {o['id']} at {fmt_time(o['finished'])} ({fmt_age(o['age'])} ago)"))
    for t in f["tips_ready"]:
        ms = f", merging since {time.strftime('%H:%M', time.localtime(t['merging_since']))}" if t.get("merging_since") is not None else ""
        L.append(f"- tip {t['id']} ({t['lane']}) ready since {when(t['since'], now)}{ms}")
    for h in f.get("held_tips") or []:
        L.append(f"- tip {h['id']} ({h.get('lane') or '?'} {h['rev'][:10]}) HELD by automerge since {when(h.get('since'), now)}: "
                 f"{(h.get('why') or 'CHECK FAILED (no reason recorded)')[:300]}")
    p = f["push_gate"]
    L.append("")
    L.append("## 6. Push and gate")
    br = p.get("branch") or integration_branch()
    L.append(f"- {br} ahead of origin/{br}: {p['ahead'] if p['ahead'] is not None else '--'}; last push {when(p['last_push'], now)}")
    g = p["gate"]
    L.append("- newest gate: " + ("none" if not g else f"gate{g['n']} {g['result']} at {fmt_time(g['mtime'])} ({fmt_age(g['age'])} ago)")
             + f"; gates failed in a row: {p['gates_failed_in_a_row']}")
    pr = f.get("progress")
    L.append("- progress, MATCHING + FAKEMATCH functions: " + ("fewer than two rows" if not pr else
             f"{pr['from']} -> {pr['to']} ({pr['change']:+d}; rows {pr['rows']})"))
    if trend:
        L.append("")
        L.extend(trend)
    if display_alerts:
        L.append("")
        L.append("## Alerts in force")
        L.extend(alert_lines(display_alerts))
    return "\n".join(L) + "\n"


# ---------------------------------------------------------------------------------------------------------------------------------
# Metrics, alert planning, the trend, the old files
# ---------------------------------------------------------------------------------------------------------------------------------

def flatten_metrics(figures):
    """{dotted key: float} for every finite number in the figures (not bools, not `now`). A list of lanes or tips is keyed by the name
    (`latency.tips.TIPID.seconds`, `tips_ready.TIPID.since`), never by position; the lists with no names (`reviews.days`) by position (0 =
    the newest 24 h). A dot inside a name becomes `_`."""
    out = {}

    def seg(x):
        return str(x).replace(".", "_")

    def walk(prefix, v):
        if isinstance(v, bool) or v is None:
            return
        if isinstance(v, dict):
            for k, x in v.items():
                walk(f"{prefix}.{seg(k)}" if prefix else seg(k), x)
        elif isinstance(v, list):
            for i, x in enumerate(v):
                name = None
                if isinstance(x, dict):
                    name = x.get("tip") if isinstance(x.get("tip"), str) else x.get("id") if isinstance(x.get("id"), str) else None
                walk(f"{prefix}.{seg(i if name is None else name)}", x)
        elif _finite(v):
            out[prefix] = float(v)

    for k, v in figures.items():
        if k not in ("now", "task_panes"):
            walk(seg(k), v)
    return out


def alert_cause(key, subject, text, figures):
    """Stable episode cause: elapsed time and the disposition suffix are observations, not causes."""
    text = re.split(r"; (?:disposition \d\d:\d\d:|no disposition logged since )", text)[0]
    text = re.sub(r"\b\d+d\d+h\b|\b\d+(?:\.\d+)?h\d+(?:\.\d+)?m\b|\b\d+(?:\.\d+)?[dhms]\b", "<age>", text)
    text = re.sub(r"\b\d+(?:\.\d+)? (?:min|minutes|hours|seconds|days)\b", "<age>", text)
    if key == "coder_starved_minutes":
        coder = next((c for c in figures.get("starved_coders") or [] if c["pane"] == subject), {})
        if "task" not in coder:
            # Pre-alertquiet1 figures did not record task/reason. Unknown is not a new cause.
            return (coder.get("model"), coder.get("since"))
        if "bound_waiting" not in coder:
            # Pre-flowbound20a figures did not record bound_waiting. Keep old dispositions muting.
            return (coder.get("model"), coder.get("since"), coder.get("task"), coder.get("reason"))
        bound_key = tuple(sorted((b.get("id"), b.get("lane")) for b in (coder.get("bound_waiting") or [])))
        return (coder.get("model"), coder.get("since"), coder.get("task"), coder.get("reason"), bound_key)
    if key == "orch_context_tokens":
        # Growing usage within one session is the same cause; a different pane/session is not.
        text = re.sub(r"context [\d,]+ tokens", "context <usage> tokens", text)
        text = re.sub(r"last request at .*?: input", "last request: input", text)
        return (text, (figures.get("orch_context") or {}).get("session"))
    if key == "coder_type_queue_below":
        # m7-slwake1 (sesslog 2026-12-07 item 5): the subject is the model and how many of its coders are enabled; which tasks they
        # are on and which are parked change every hour and are observations (the Astra alert repeated 9 times in 6 h while ACCEPTED)
        m = re.search(r"\ball (\d+) enabled\b", text)
        return ("enabled", int(m.group(1))) if m else text
    if key == "approved_unmerged_hours":
        # m7-neonsmall20g: the episode is the oldest unmerged tip and its reviewed revision; other tips coming or going
        # (changing the total tip/commit counts) and elapsed age ticks (3d3h -> 3d4h) are observations, not a new cause.
        m = re.search(r"\boldest\s+(\S+)\s+\(([^)]+)\)", text)
        return ("approved_unmerged", m.group(1), m.group(2)) if m else text
    if key == "lane_parked_minutes":
        # m7-flowfix20a: the episode is the parked task on its lane; individual job IDs finishing while the task stays
        # continuously parked are observations, not a new cause.
        m = re.match(r"^([^:]+):\s+parked on jobs\b", text)
        return ("lane_parked", m.group(1)) if m else text
    if key == "task_pane_idle_minutes":
        m = re.match(r"^pane\s+(\S+)\s+\([^)]*\)\s+idle\b", text)
        return ("task_pane_idle", m.group(1)) if m else text
    if key == "unprocessed_event_minutes":
        return ("unprocessed_event", subject)
    return text


def same_alert_cause(key, original, current):
    if key == "coder_starved_minutes" and isinstance(original, tuple) and isinstance(current, tuple):
        n = min(len(original), len(current))
        return original[:n] == current[:n]
    return original == current


def disposition_accepts(text, key, subject, coder=None):
    """Match an explicit key and subject in the same accepted clause; never borrow another clause's ACCEPTED."""
    return accepted_clause(text, key, subject, coder) is not None


def _own_disposition(clause, named, pane_pattern, subject_names):
    """The part of an accepting clause that belongs to the subject (m7-slwake1fix1): from its pane to the next other pane, plus
    a leading label before the first pane (`ACCEPTED until changed: coder3 starved, coder2 waits`) when that part states no time
    of its own. Its time (acceptance_hours) is never borrowed from another pane's disposition. A pane named inside a closed
    parenthetical aside (`coder3 starved (coder2 holds X) ACCEPTED for 1h`) is part of the disposition, not the start of the
    next one, as in accepted_clause's `unaside` matcher (m7-slwake1fix2)."""
    asides = [(m.start(), m.end()) for m in re.finditer(r"\([^()]*\)", clause)]
    outside = [m for m in re.finditer(pane_pattern, clause, re.I) if not any(s <= m.start() < e for s, e in asides)]
    # The subject's own disposition starts where it is named outside an aside (`coder3 starved (coder2 holds X) ACCEPTED for 1h,
    # coder2 starved ACCEPTED for 3h`: coder2's starts at its second mention).
    named = next((m for m in outside if m.group(0).lower() in subject_names), named)
    end = next((m.start() for m in outside if m.start() >= named.end() and m.group(0).lower() not in subject_names), None)
    own = clause[named.start():] if end is None else clause[named.start():end]
    label_end = min(named.start(), outside[0].start()) if outside else named.start()
    label = clause[:label_end]
    if acceptance_hours(own) is None and acceptance_hours(label) is not None:
        return label + " " + own
    return own


def accepted_clause(text, key, subject, coder=None):
    """The disposition text that accepts (key, subject), or None: one clause of the row, narrowed to the subject's own part when
    the clause names other panes, so a stated time binds to the subject it was written for (m7-slwake1 review #1)."""
    pane_pattern = r"(?<![\w-])(?:mml-coder\d*|coder\d+)(?![\w-])"
    # A dot before a digit is a decimal point (`ACCEPTED for 1.5h`), not a clause end.
    for clause in re.split(r"[;\n+]|\.(?!\d)", text):
        if not re.search(r"\bACCEPTED\b", clause, re.I) or re.search(r"\b(?:not|never)\s+accepted\b|\bunaccepted\b", clause, re.I):
            continue
        subject_names = [subject]
        if subject == "mml-coder":
            subject_names.append("coder1")
        elif re.fullmatch(r"mml-coder\d+", subject):
            subject_names.append(subject.removeprefix("mml-"))
        subject_pattern = r"(?<![\w-])(?:" + "|".join(map(re.escape, subject_names)) + r")(?![\w-])"
        named = re.search(subject_pattern, clause, re.I)
        panes = re.findall(pane_pattern, clause, re.I)
        keyed = re.search(r"(?<![\w])" + re.escape(key) + r"(?![\w])", clause, re.I)
        if key == "coder_starved_minutes":
            keyed = keyed or re.search(r"\bstarved\b", clause, re.I)
        if named and keyed:
            other_panes = any(p.lower() not in subject_names for p in panes)
            direct = subject_pattern + r"\s+(?:" + re.escape(key) + r"|starved)(?![\w-])"
            key_direct = r"(?<![\w])" + re.escape(key) + r"(?![\w])\s+" + subject_pattern
            # A later pane starts a new disposition even without a clause separator.
            accepted_direct = r"(?:" + direct + r"|" + key_direct + r")(?:(?!" + pane_pattern + r").)*?\bACCEPTED\b"
            # ACCEPTED as the clause's leading label (`ACCEPTED: coder3 starved, coder2 waits`, `ACCEPTED for 12h: key subject`),
            # and a pane named only in a closed aside (`coder3 starved (coder2 holds X) ACCEPTED`) also accept the subject
            # (flowcarry1 review #1, m7-toolcarry2, m7-flowfix20a).
            accepted_label = (r"^\s*ACCEPTED\b(?:[\s:\-]*|(?:(?!" + pane_pattern + r").)*?[:\-]\s*)(?:"
                              + direct + r"|" + key_direct + r")")
            unaside = re.sub(r"\([^()]*\)", " ", clause)
            if (not other_panes or re.search(accepted_direct, clause, re.I) or re.search(accepted_direct, unaside, re.I)
                    or re.search(accepted_label, clause, re.I)):
                return _own_disposition(clause, named, pane_pattern, [n.lower() for n in subject_names])
        if key == "coder_starved_minutes" and coder:
            # Keep the existing model/alias matching, but an explicitly named pane narrows the disposition.
            other_keys = [k for k in ALERT_KEYS if k != key and k in clause]
            if not panes and not other_keys and starvation_disposition(coder, [(1, clause)], 2, 6).startswith("disposition "):
                return clause
    return None


UNTIL_CHANGED_RE = re.compile(r"\buntil (?:it |the (?:cause|subject) )?chang(?:ed|es)\b", re.I)
# `for <token> h|hour|hours`, the token anything with a digit of any script (or nan/inf), so parse_hours sees, and refuses, the
# forms a plain `\d+` pattern took silently (non-ASCII digits, 5000 digits -> float inf) or skipped (1e9, nan); prose without a
# digit ("for each hour") is no time.
FOR_HOURS_RE = re.compile(r"\bfor ([+-]?(?:nan|inf(?:inity)?)|[^\s\d]*\d\S*?) ?h(?:ours?)?\b", re.I)
HOURS_RE = re.compile(r"[0-9]{1,6}(?:\.[0-9]{1,6})?")   # ASCII only, bounded before float(): at most 999999.999999 h


def parse_hours(text):
    """A disposition's stated hours (m7-parsercorpus1; corpus tests/data/foreign_syntax.yaml). The one accepted form: 1 to 6 ASCII
    digits, optionally `.` and 1 to 6 more. Returns (hours, None), or (None, reason) for every other form: empty text, a leading
    or trailing `.`, an exponent, nan/inf, a sign, `_`, non-ASCII digits, inner or surrounding spaces, more digits."""
    if not text:
        return None, "no time"
    if not HOURS_RE.fullmatch(text):
        return None, f"unparsed {text[:40]!r} (not a decimal of at most 6.6 digits)"
    return float(text), None


def acceptance_hours(text):
    """The time a disposition states for itself (m7-slwake1): `ACCEPTED until changed` -> inf (muted until the cause changes or the
    alert clears), `ACCEPTED for 12h` -> 12.0; None -> the configured accepted_realert_hours, also for a stated time parse_hours
    refuses (fail closed: a refused time never mutes longer than the configured default; m7-parsercorpus1)."""
    if UNTIL_CHANGED_RE.search(text):
        return math.inf
    m = FOR_HOURS_RE.search(text)
    if not m:
        return None
    hours, _why = parse_hours(m.group(1))
    return hours


def accepted_alerts(store, alerts, figures, now, hours):
    """Bind acceptances to the alert event and figures visible when they were written.

    A clear/reappearance invalidates acceptance, as does a changed task/pane/reason.
    Read in the staging transaction too, so dry-run and committed planning use the same policy.
    """
    if store is None or store.version < 2 or store.is_new or hours <= 0:
        return {}
    events = store.alert_events()
    result = {}
    for at, _, _, _, _, _, _, text in store.retro_rows(kind="alert"):
        if at > now:
            continue
        for key, subject, current_text in alerts:
            coder = next((c for c in figures.get("starved_coders") or [] if c["pane"] == subject), None)
            clause = accepted_clause(text, key, subject, coder)
            if clause is None:
                continue
            history = [e for e in events if e[1:3] == (key, subject) and e[0] <= now]
            anchor = next((e for e in reversed(history) if e[0] <= at), None)
            if key == AlertKey.CODER_TYPE_QUEUE_BELOW.value:
                # m7-flowmute20a: coder_type_queue_below naturally clears and reappears whenever a coder parks on
                # a live job or transitions between tasks; an accepted disposition for a coder type holds for its
                # duration across those clear/reappear cycles (whatever other coders do) until its time expires
                # or the enabled coder count for that model changes.
                row = store.con.execute("SELECT figures FROM runs WHERE time <= ? ORDER BY time DESC, id DESC LIMIT 1", (at,)).fetchone()
                previous = json.loads(row[0]) if row else {}
                current = alert_cause(key, subject, current_text, figures)
                original = alert_cause(key, subject, anchor[4], previous) if anchor is not None else current
                changed = False
                latest_cause = original
                for event in history:
                    if event[0] <= at or event[3] == "cleared":
                        continue
                    row = store.con.execute("SELECT figures FROM runs WHERE time <= ? ORDER BY time DESC, id DESC LIMIT 1", (event[0],)).fetchone()
                    observed = json.loads(row[0]) if row else {}
                    latest_cause = alert_cause(key, subject, event[4], observed)
                    changed |= not same_alert_cause(key, original, latest_cause)
                if changed:
                    if same_alert_cause(key, latest_cause, current):
                        continue
                    same = False
                else:
                    same = same_alert_cause(key, original, current)
                result[(key, subject)] = (at, same, acceptance_hours(clause))
                continue
            if anchor is None or anchor[3] == "cleared" or any(e[3] == "cleared" and e[0] > at for e in history):
                continue
            row = store.con.execute("SELECT figures FROM runs WHERE time <= ? ORDER BY time DESC, id DESC LIMIT 1", (at,)).fetchone()
            previous = json.loads(row[0]) if row else {}
            original = alert_cause(key, subject, anchor[4], previous)
            current = alert_cause(key, subject, current_text, figures)
            changed = False
            latest_cause = original
            for event in history:
                if event[0] <= at:
                    continue
                row = store.con.execute("SELECT figures FROM runs WHERE time <= ? ORDER BY time DESC, id DESC LIMIT 1", (event[0],)).fetchone()
                observed = json.loads(row[0]) if row else {}
                latest_cause = alert_cause(key, subject, event[4], observed)
                changed |= not same_alert_cause(key, original, latest_cause)
            if changed:
                if same_alert_cause(key, latest_cause, current):
                    continue  # acceptance ended when the cause first changed; this cause already notified
                same = False
            else:
                same = same_alert_cause(key, original, current)
            result[(key, subject)] = (at, same, acceptance_hours(clause))  # the subject's own clause, never the whole row
    return result


def new_alerts(alerts, in_force, now, realert_hours, per_key=None, accepted=None,
               accepted_hours=DEFAULT_ACCEPTED_REALERT_HOURS, *, refresh=()):
    """(new alerts, {(key, subject): 'new' | 'repeat' | 'hold'}). `in_force` = {(key, subject): last reported epoch}. New = not in force at
    the last run ('new'), or last reported more than realert_hours ago (per-key intervals take precedence and allow clock slack
    when longer than REALERT_SLACK), or at a time after `now` ('repeat'); the rest 'hold'."""
    per_key = DEFAULT_REALERT_MINUTES if per_key is None else per_key
    new, kinds = [], {}
    for k, s, t in alerts:
        if (k, s) in kinds:
            continue
        last = in_force.get((k, s))
        repeat_seconds = per_key.get(k, 0) * 60
        if repeat_seconds > REALERT_SLACK:
            repeat_seconds -= REALERT_SLACK
        acceptance = (accepted or {}).get((k, s))
        hours = accepted_hours if acceptance is None or len(acceptance) < 3 or acceptance[2] is None else acceptance[2]
        if k == AlertKey.CODER_TYPE_QUEUE_BELOW.value and acceptance is not None:
            if last is not None and (k, s) in refresh:
                kinds[(k, s)] = "repeat"
            elif not acceptance[1]:
                kinds[(k, s)] = "repeat" if last is not None else "new"
            elif 0 <= now - acceptance[0] < hours * 3600:
                kinds[(k, s)] = "hold"
            elif last is None:
                kinds[(k, s)] = "new"
            elif last > now or (now - last >= repeat_seconds if k in per_key else now - last > realert_hours * 3600):
                kinds[(k, s)] = "repeat"
            else:
                kinds[(k, s)] = "hold"
        elif last is not None and ((k, s) in refresh or (acceptance is not None and not acceptance[1])):
            kinds[(k, s)] = "repeat"
        elif last is not None and acceptance is not None and 0 <= now - max(last, acceptance[0]) < hours * 3600:
            kinds[(k, s)] = "hold"
        elif last is not None and acceptance is not None:
            kinds[(k, s)] = "repeat"
        elif last is None:
            kinds[(k, s)] = "new"
        elif last > now or (now - last >= repeat_seconds if k in per_key else now - last > realert_hours * 3600):
            kinds[(k, s)] = "repeat"
        else:
            kinds[(k, s)] = "hold"
        if kinds[(k, s)] != "hold":
            new.append((k, s, t))
    return new, kinds


def _fmt_trend(v, kind):
    if v is None:
        return "--"
    if kind == "pct":
        return f"{v * 100:.0f}%"
    if kind == "age":
        return fmt_age(v)
    if kind == "hours":
        return f"{v:.1f}h"
    return str(int(round(v)))


def build_trend(runs, current, now):
    """The "7. Trend" lines: the value of each headline metric at the end of each of the last 7 local days that has a run. `runs` =
    [(time, {key: value})] from the database, oldest first; the run being made (`current`, at `now`) is today's last."""
    keys = [k for _, k, _ in TREND] + list(TREND_INCOMPLETE.values())
    days = {}
    for t, vals in sorted([*runs, (now, {k: current[k] for k in keys if k in current})], key=lambda r: r[0]):
        days[flowstore.local_day(t)] = vals  # the last run of a day wins
    shown = sorted(days)[-TREND_DAYS:]
    L = [f"## 7. Trend (value at the end of each of the last {len(shown)} local day(s) with a run; `--` = none; older: `--history KEY`)",
         "| metric (key) | " + " | ".join(d[5:] for d in shown) + " |", "|---|" + "---|" * len(shown)]
    for label, key, kind in TREND:
        cells = []
        for d in shown:
            cell = _fmt_trend(days[d].get(key), kind)
            if days[d].get(TREND_INCOMPLETE.get(key), 0):
                cell += " (incomplete)"
            cells.append(cell)
        L.append(f"| {label} (`{key}`) | " + " | ".join(cells) + " |")
    return L


def _read_text(path):
    try:
        return Path(path).read_text(errors="replace")
    except OSError:
        return None


def read_old_files(orch):
    """What flow-state.json and flow-alerts.log held, for the one-time import: {"alerts": {"KEY SUBJECT": epoch}, "events": [...],
    "skipped": log lines that did not parse, "skipped_alerts": state entries dropped}. A missing, unreadable, malformed or NUL-holding file
    is empty; an entry whose key is not storable text (not a string, a NUL, a lone surrogate) or whose timestamp is not a finite number is
    dropped and counted (it is reported again). Never an error."""
    alerts, skipped_alerts = {}, 0
    text = _read_text(Path(orch) / "flow-state.json")
    if text is not None:
        try:
            st = json.loads(text)
        except ValueError:
            st = None
        if isinstance(st, dict) and isinstance(st.get("alerts"), dict):
            for k, v in st["alerts"].items():
                if flowstore.storable(k) and _finite(v):
                    alerts[k] = v
                else:  # not stored, not changed: a rewritten key would not match the alert in force
                    skipped_alerts += 1
    events, skipped = [], 0
    text = _read_text(Path(orch) / "flow-alerts.log")
    if text is not None:
        events, skipped = flowstore.parse_old_log(text)
    return {"alerts": alerts, "events": events, "skipped": skipped, "skipped_alerts": skipped_alerts}


def retire_old_files(orch):
    """Rename each old file that exists to NAME.imported (NAME.imported.N when that is taken): never a delete. A failure is a warning."""
    for name in OLD_FILES:
        src = Path(orch) / name
        if not (src.exists() or src.is_symlink()):
            continue
        dst, n = Path(orch) / (name + ".imported"), 0
        while dst.exists() or dst.is_symlink():
            n += 1
            dst = Path(orch) / f"{name}.imported.{n}"
        try:
            os.rename(src, dst)
        except OSError as e:
            print(f"flowreport: warning: cannot rename {src} to {dst.name}: {e}", file=sys.stderr)


def atomic_write(path, text):
    path = Path(path)
    fd, tmp = tempfile.mkstemp(dir=str(path.parent), prefix="." + path.name + ".")
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as fh:
            fh.write(text)
        os.replace(tmp, path)
    except BaseException:
        try:
            os.unlink(tmp)
        except OSError:
            pass
        raise


def notify(agent, lines, md_path):
    """One `herdr agent prompt AGENT TEXT` with at most 6 alert lines and the report path. A failure is a warning only."""
    text = "Flow report: new alert(s):\n" + "\n".join(lines[:6])
    if len(lines) > 6:
        text += f"\n(+{len(lines) - 6} more)"
    text += f"\nFull report: {md_path}"
    try:
        rc, out, err = _run(["herdr", "agent", "prompt", agent, text], timeout=HERDR_TIMEOUT_S)
        if rc != 0:
            print(f"flowreport: warning: herdr agent prompt {agent} failed ({rc}): {err.strip()[:200]}", file=sys.stderr)
    except (OSError, CollectError) as e:
        print(f"flowreport: warning: herdr agent prompt {agent} failed: {e}", file=sys.stderr)


# ---------------------------------------------------------------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------------------------------------------------------------

def _days(s):
    try:
        v = float(s)
    except ValueError:
        raise argparse.ArgumentTypeError(f"not a number: {s!r}")
    if not (math.isfinite(v) and v > 0):
        raise argparse.ArgumentTypeError(f"must be a finite number > 0: {s!r}")
    return v


def parse_args(argv):
    ap = argparse.ArgumentParser(prog="flowreport.py", description="Zero-token flow report with threshold alerts. Writes ORCH/flow-report.md "
                                 "and the database ORCH/flow.db; --history, --alerts and --json read the database back.")
    ap.add_argument("--queue", default="mml")
    ap.add_argument("--repo", help="main checkout (default: the first entry of `git worktree list`)")
    ap.add_argument("--orch-dir", help="default REPO/.team/orch (holds flow-report.md and flow.db)")
    ap.add_argument("--config", help="default REPO/config/flowreport.yaml")
    ap.add_argument("--now", type=float, help="epoch that replaces the clock")
    ap.add_argument("--window-hours", type=float, default=24)
    ap.add_argument("--out", help="default ORCH/flow-report.md")
    ap.add_argument("--notify-agent", metavar="NAME", help="herdr agent to prompt with the new alerts")
    ap.add_argument("--dry-run", action="store_true", help="write and send nothing (the database is only read)")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--history", metavar="KEY", help="read: `time value` lines of one metric, oldest first (an unknown key lists the nearest)")
    g.add_argument("--alerts", action="store_true", help="read: the alert events, one line each")
    g.add_argument("--json", action="store_true", help="read: the newest run's figures and the alerts in force, as JSON on stdout")
    ap.add_argument("--days", type=_days, help="with --history or --alerts: only the last N days (default: all)")
    args = ap.parse_args(argv)
    args.read_mode = bool(args.history is not None or args.alerts or args.json)
    if args.days is not None and not (args.history is not None or args.alerts):
        ap.error("--days goes with --history or --alerts")
    if args.read_mode and args.dry_run:
        ap.error("--dry-run is for the report run, not for --history, --alerts or --json")
    return args


def main(argv=None):
    """The boundary: whatever _main does not handle is one `internal error` line and exit 2. An uncaught exception would be Python's exit 1,
    which mml-flowreport.service counts as success (SuccessExitStatus=1: "a new alert"), so a crash would look like a healthy run."""
    try:
        return _main(argv)
    except Exception as e:  # not BaseException: KeyboardInterrupt and SystemExit keep their meaning
        print(f"flowreport: internal error: {type(e).__name__}: " + " ".join(str(e).split()), file=sys.stderr)
        return 2


_fmt_value = flowstore.fmt_value


def read_back(args, db_path, now):
    """--history, --alerts, --json: read-only; one-line exit 2 when there is no database or no such run."""
    store = flowstore.FlowStore.open_ro(db_path)
    if store is None:
        raise StoreError(f"database {db_path} does not exist or is empty: no run recorded yet")
    try:
        since = None if args.days is None else now - args.days * flowstore.DAY
        if args.history is not None:
            rows = store.history(args.history, since)
            if not rows and not store.history(args.history):
                raise StoreError(flowstore.unknown_key_message(args.history, store.known_keys()))
            for t, v in rows:
                print(f"{time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(t))} {_fmt_value(v)}")
        elif args.alerts:
            for t, k, sub, kind, text in store.alert_events(since):
                print(f"{time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(t))} {'CLEARED' if kind == 'cleared' else 'ALERT'} {k} {sub}: {text}")
        else:
            run = store.latest_run()
            if run is None:
                raise StoreError(f"database {db_path} holds no run")
            t, wh, figures, reported = run
            print(json.dumps({"time": t, "window_hours": wh, "figures": json.loads(figures), "alerts": store.episodes_in_force(),
                              "new_alerts": [f"{k} {s}" for k, s in reported]}, indent=1, sort_keys=True))
    finally:
        store.close()


def previous_idle_panes(db_path, now):
    """Read the last recorded pane observations without creating a database."""
    store = flowstore.FlowStore.open_ro(db_path)
    if store is None:
        return None
    try:
        latest = store.latest_run()
        if latest and latest[0] <= now:
            return json.loads(latest[2]).get("task_panes")
    finally:
        store.close()
    return None


def _main(argv):
    try:
        args = parse_args(sys.argv[1:] if argv is None else argv)
    except SystemExit as e:
        return 2 if e.code else 0
    now = args.now if args.now is not None else time.time()
    try:
        repo = args.repo
        sending = args.notify_agent and not args.dry_run and not args.read_mode
        out_md = args.out or "flow-report.md"
        orch = args.orch_dir
        if not orch:
            repo = repo or main_checkout()
            orch = str(Path(repo) / ".team" / "orch")
        db_path = Path(orch) / DB_NAME
        if args.read_mode:
            read_back(args, db_path, now)
            return 0
        repo = repo or main_checkout()
        out_md = args.out or str(Path(orch) / "flow-report.md")
        # Check before config and collection, even if this run fails too. The timer ticks every 15 minutes.
        if sending:
            try:
                age = now - Path(out_md).stat().st_mtime
                stale = f"last report is {fmt_age(age)} old" if age > 20 * 60 else None
            except FileNotFoundError:
                stale = "last report missing" if db_path.exists() else None
            except OSError as e:
                stale = f"last report unread: {e}"
            if stale:
                notify(args.notify_agent, [f"ALERT flow_stale report: {stale}"], out_md)
        cfg = args.config or str(Path(repo) / "config" / "flowreport.yaml")
        th, realert, branches, history_days, per_key = load_config(cfg)
        # Everything collected is made storable once, here: one odd character in a lane name, a task id or a review line must not stop the run
        data = flowstore.safe_data(collect({"repo": repo, "orch_dir": orch, "queue": args.queue, "window_hours": args.window_hours,
                                            "orch_agent": args.notify_agent}, now,
                                           {"branches": branches, **th}))
        previous_panes = previous_idle_panes(db_path, now) if data.get("idle_panes") else None
        data["dispositions"] = recent_dispositions(db_path, now, th["starved_disposition_hours"])
        figures, alerts = compute(data, now, th, args.window_hours, previous_panes)
        rc = write_run(args, orch, db_path, out_md, figures, alerts, now, realert, history_days, per_key)
        run_watchdog(args, orch, cfg, data, alerts + figures.get("outage_alerts", []), now)
        return rc
    except Exception as e:
        if sending:
            notify(args.notify_agent, [f"ALERT flow_failed report: {type(e).__name__}: {str(e)[:200]}"], out_md)
        if not isinstance(e, (CollectError, StoreError)):
            raise
        print("flowreport: error: " + " ".join(str(e).split()), file=sys.stderr)  # one line, whatever the exception text
        return 2


def write_run(args, orch, db_path, out_md, figures, alerts, now, realert, history_days, per_key):
    """Render the report, then the order of effects: stage the run in one transaction, write flow-report.md atomically, commit; only
    then rename the old files, print the new alert lines and notify. A failure before the commit rolls the transaction back (exit 2), so
    the database holds nothing of this run and the next run reports the same alerts again."""
    incomplete = bool(figures.get("unread"))
    metrics = flatten_metrics(figures)
    if incomplete:
        # Never put an inferred zero into the trend or history.
        missing = figures["unread"]
        if "tasks" in missing:
            metrics.pop("reviews.last10.rate", None)
            metrics.pop("summary.lanes_idle_now", None)
        if "tasks" in missing or "tips" in missing:
            metrics.pop("latency.median", None)
            metrics.pop("summary.unmerged_total", None)
    store = flowstore.FlowStore.open_ro(db_path) if args.dry_run or incomplete else flowstore.FlowStore.open_rw(db_path)
    try:
        since = now - TREND_LOOKBACK_DAYS * flowstore.DAY
        runs = store.runs_with([k for _, k, _ in TREND] + list(TREND_INCOMPLETE.values()), since) if store else []
        in_force = None
        if args.dry_run or incomplete:
            if store is not None:
                in_force = store.in_force()
            else:  # no database yet: a real run would import the old state file, so it decides what is new here too
                in_force = {tuple(k.split(" ", 1)): v for k, v in read_old_files(orch)["alerts"].items() if " " in k}
        held = _held_unrechecked(in_force, alerts, figures.get("unread") or {}) if incomplete else []
        md = render_md(figures, alerts, now, build_trend(runs, metrics, now), held=held)
        accepted_hours = per_key.get("accepted_realert_hours", DEFAULT_ACCEPTED_REALERT_HOURS)
        def plan(in_force):
            accepted = accepted_alerts(store, alerts, figures, now, accepted_hours)
            # The group has one episode. Announce additions immediately, ignoring
            # reordering, departures and changes in the rendered age of a stall.
            outage = (AlertKey.MJS_OUTAGE.value, "mjs")
            joined = False
            if figures.get("outage_alerts") and outage in in_force:
                last = store.latest_run() if store else None
                previous = json.loads(last[2]).get("outage_alerts", []) if last else []
                before = {(k, s) for k, s, _ in previous}
                joined = any((k, s) not in before for k, s, _ in figures["outage_alerts"])
            return new_alerts(alerts, in_force, now, realert, per_key, accepted, accepted_hours,
                              refresh={outage} if joined else ())

        def write_md():
            try:
                atomic_write(out_md, md)
            except OSError as e:
                raise CollectError(f"cannot write {out_md}: {e}")

        if args.dry_run or incomplete:
            new, _ = plan(in_force)
            if args.dry_run:
                print(md, end="")
                print(f"flowreport: dry run, nothing written or sent; {len(new)} new alert(s)")
                return 1 if new else 0
            # Publish and notify, but never clear or advance any episode on incomplete evidence.
            write_md()
            imported = False
        else:
            old = read_old_files(orch) if store.is_new else None
            with store.transaction():
                new, imported = store.stage_run(now, args.window_hours, json.dumps(figures, sort_keys=True, default=str), metrics, alerts,
                                                plan, history_days, old)
                write_md()
        if imported:
            retire_old_files(orch)
            parts = ([f"{old['skipped']} line(s) of flow-alerts.log did not parse"] if old["skipped"] else []) + \
                    ([f"{old['skipped_alerts']} entry(ies) of flow-state.json could not be stored"] if old["skipped_alerts"] else [])
            if parts:
                print(f"flowreport: note: {' and '.join(parts)}; skipped", file=sys.stderr)
    finally:
        if store:
            store.close()
    new_lines = alert_lines(new)
    for line in new_lines:
        print(line)
    if new and args.notify_agent:
        notify(args.notify_agent, new_lines, out_md)
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main())
