"""Wake watchdog for a stalled orchestrator (m7-retrotool24, retro 2026-12-05 proposal 1).

tools/flowreport.py calls `check()` once per flow run, after its alerts are computed. A *stall* is a run where at least one of the
watched alerts holds (coder_starved_minutes, review_changes_unhandled, tip_ready_minutes) AND the orchestrator's last wake poll
(`wake-state.json` `last_poll`) is older than `poll_stale_minutes`. A stall is identified by that last_poll value:

  1st run of a stall   -> one `herdr agent prompt AGENT TEXT` to the orchestrator; recorded in ORCH/watchdog-state.json
  a later run, no poll -> one `herdr notification show` for the user (once per stall), no second prompt
  a new wake poll      -> the state file is removed; a later stall starts again at the prompt

Herdr missing or failing is a warning on stderr and nothing is recorded (the next run tries again); never an exception. `dry_run`
reads the state, prints what it would send and writes and sends nothing. The clock (`now`) and the command runner are injected.
Config: the `watchdog:` section of config/flowreport.yaml (`load()` below; every key optional).
"""

import json
import os
import sys
import tempfile
from pathlib import Path

WATCHED = ("coder_starved_minutes", "review_changes_unhandled", "tip_ready_minutes")
CONTEXT_KEY = "orch_context_tokens"
STATE_NAME = "watchdog-state.json"
DEFAULTS = {"enabled": True, "agent": "mml-orchestrator", "poll_stale_minutes": 30, "notify_user": True}


class ConfigError(Exception):
    """An invalid `watchdog:` section."""


def load(section):
    """The `watchdog:` mapping of config/flowreport.yaml (None = absent) -> a full settings dict. Raises ConfigError."""
    cfg = dict(DEFAULTS)
    if section is None:
        return cfg
    if not isinstance(section, dict):
        raise ConfigError("watchdog is not a mapping")
    for k, v in section.items():
        if k not in DEFAULTS:
            raise ConfigError(f"watchdog: unknown key {k}")
        if k in ("enabled", "notify_user") and not isinstance(v, bool):
            raise ConfigError(f"watchdog.{k} is not true/false ({v!r})")
        if k == "agent" and (not isinstance(v, str) or not v.strip()):
            raise ConfigError(f"watchdog.agent is not a non-empty string ({v!r})")
        if k == "poll_stale_minutes" and (isinstance(v, bool) or not isinstance(v, (int, float)) or v != v or v < 0
                                           or v == float("inf")):
            raise ConfigError(f"watchdog.poll_stale_minutes is not a finite number >= 0 ({v!r})")
        cfg[k] = v
    return cfg


def _age(seconds):
    m = seconds / 60
    return f"{m:.0f}m" if m < 120 else f"{m / 60:.1f}h"


def _read_state(path):
    try:
        st = json.loads(Path(path).read_text())
    except FileNotFoundError:
        return None
    except (OSError, ValueError) as e:
        print(f"orchwatch: warning: unreadable {path} ({e}); treated as no stall recorded", file=sys.stderr)
        return None
    return st if isinstance(st, dict) else None


def _write_state(path, st):
    path = Path(path)
    fd, tmp = tempfile.mkstemp(dir=str(path.parent), prefix="." + path.name + ".")
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as fh:
            json.dump(st, fh, indent=1, sort_keys=True)
        os.replace(tmp, path)
    except BaseException:
        try:
            os.unlink(tmp)
        except OSError:
            pass
        raise


def _send(runner, cmd, what):
    """True when the herdr command ran and exited 0; otherwise one warning line, never an exception."""
    try:
        rc, _out, err = runner(cmd)
    except Exception as e:  # herdr missing (OSError), a timeout, or the runner's own error type
        print(f"orchwatch: warning: {what} failed: {type(e).__name__}: {' '.join(str(e).split())[:200]}", file=sys.stderr)
        return False
    if rc != 0:
        print(f"orchwatch: warning: {what} failed ({rc}): {' '.join((err or '').split())[:200]}", file=sys.stderr)
        return False
    return True


def held(alerts):
    """{watched key: [subjects]} of the alerts that hold now (alerts = compute()'s [(key, subject, text)], new or not)."""
    out = {}
    for k, s, _ in alerts:
        if k in WATCHED:
            out.setdefault(k, []).append(s)
    return out


def prompt_text(hold, poll_age, limit_min, context):
    parts = [f"{k} ({', '.join(sorted(map(str, subs)))})" for k, subs in sorted(hold.items())]
    text = (f"Flow watchdog: your last wake poll was {_age(poll_age)} ago (limit {limit_min}m) while these alerts hold: "
            + "; ".join(parts) + ".")
    if context:
        text += " orch_context_tokens holds too: cycle first (tools/session_cycle.py)."
    text += " Then poll your wakes and handle the alerts (.team/orch/flow-report.md)."
    return text


def check(alerts, last_poll, now, orch_dir, cfg, runner, dry_run=False):
    """One watchdog step. Returns the action taken: 'off', 'no-poll' (no wake-state), 'cleared' (a new poll ended the recorded stall),
    'quiet' (no stall), 'prompted', 'notified', 'waiting' (prompted and notified already), 'failed' (herdr unavailable); a dry run
    returns 'would-prompt', 'would-notify' or 'would-clear' instead of the three that write."""
    if not cfg.get("enabled", True):
        return "off"
    state_path = Path(orch_dir) / STATE_NAME
    st = _read_state(state_path)
    action = None
    if st is not None and last_poll is not None and st.get("stall_poll") != last_poll:
        # a wake poll happened since the prompt: this stall is over
        if dry_run:
            print("orchwatch: dry run: would clear the recorded stall (a new wake poll)")
        else:
            try:
                state_path.unlink()
            except FileNotFoundError:
                pass
        st = None
        action = "would-clear" if dry_run else "cleared"
    if last_poll is None:
        return action or "no-poll"
    hold = held(alerts)
    poll_age = now - last_poll
    limit = cfg["poll_stale_minutes"]
    if not hold or poll_age / 60 <= limit:
        return action or "quiet"
    context = any(k == CONTEXT_KEY for k, _, _ in alerts)
    if st is None:
        text = prompt_text(hold, poll_age, limit, context)
        cmd = ["herdr", "agent", "prompt", cfg["agent"], text]
        if dry_run:
            print(f"orchwatch: dry run: would prompt {cfg['agent']}: {text}")
            return "would-prompt"
        if not _send(runner, cmd, f"herdr agent prompt {cfg['agent']}"):
            return "failed"
        _write_state(state_path, {"stall_poll": last_poll, "prompted_at": now, "alerts": sorted(hold), "notified_at": None})
        print(f"orchwatch: prompted {cfg['agent']}: last wake poll {_age(poll_age)} ago; {', '.join(sorted(hold))}")
        return "prompted"
    if st.get("notified_at") is not None or not cfg.get("notify_user", True):
        return "waiting"
    body = (f"{cfg['agent']} has not polled its wakes for {_age(poll_age)} and did not react to the watchdog prompt "
            f"{_age(now - float(st.get('prompted_at') or now))} ago. Alerts: {', '.join(sorted(hold))}.")
    cmd = ["herdr", "notification", "show", "MML orchestrator stalled", "--body", body, "--sound", "request"]
    if dry_run:
        print(f"orchwatch: dry run: would notify the user: {body}")
        return "would-notify"
    if not _send(runner, cmd, "herdr notification show"):
        return "failed"
    st["notified_at"] = now
    _write_state(state_path, st)
    print(f"orchwatch: notified the user: {body}")
    return "notified"
