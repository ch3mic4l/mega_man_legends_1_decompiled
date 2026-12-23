#!/usr/bin/env python3
"""Warn when the running servbot-dispatch service holds older settings than today's effective config.

`servbot dispatch --loop` (user unit `servbot-dispatch`) reads `config/servbot.yaml` and its overlay
`config/local/servbot.local.yaml` once at process start. This module compares today's effective settings
(`tools/cfgoverlay.py`: tracked file + overlay) against what the service started with:

  - Tracked file baseline: `git rev-list -n 1 --first-parent --before=@<start_ts> HEAD`, then
    `git show <start_rev>:<rel_config>` (independent of the working-tree file).
  - Overlay baseline: the untracked overlay has no git history, so its `mtime` is compared with
    the service start timestamp (`ExecMainStartTimestamp`).

What this check cannot know (stated honestly, never reported as "same"):
  - Tracked settings edited and reverted to their start-time values before a check runs.
  - Overlay prior values once the overlay's mtime is newer than the service start time (or if an
    overlay was deleted, or edited and had its mtime rolled back): when `mtime > start_ts`, the
    check reports the change and explicitly says "prior overlay values not known".

Never restarts any service. Every unreadable input, non-zero child exit, unknown systemd state, or
malformed YAML fails closed with `status="unknown"` and a one-line message saying it could not compare.
"""
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import yaml

TOOLS_DIR = Path(__file__).resolve().parents[1]
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))
import cfgoverlay  # noqa: E402

DEFAULT_UNIT = "servbot-dispatch"
DEFAULT_CONFIG = "config/servbot.yaml"
REV_TS_RE = re.compile(r"^([1-9][0-9]*) ([0-9a-f]{40})$")
UNIX_TS_RE = re.compile(r"^@([1-9][0-9]*)$")
PID_RE = re.compile(r"^[1-9][0-9]*$")

# Closed lists of accepted systemd states (Contract Matrix (f)).
LOADED_STATES = ("loaded",)
RUNNING_STATES = ("active",)
RUNNING_SUBSTATES = ("running",)
INACTIVE_STATES = ("inactive", "deactivating", "failed")


@dataclass(frozen=True)
class ServiceInfo:
    unit: str
    active_state: str
    sub_state: str
    main_pid: int
    start_ts: int


@dataclass(frozen=True)
class CheckResult:
    status: str        # "same", "changed", "inactive", "unknown"
    fingerprint: str   # identity of all deciding inputs for once-per-change deduplication
    line: str | None   # one-line orchestrator message, or None when status in ("same", "inactive")
    changed_keys: tuple[str, ...] = ()


def _run_cmd(cmd, timeout=15):
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    return p.returncode, p.stdout, p.stderr


def _parse_yaml_mapping(text, what):
    try:
        data = yaml.safe_load(text)
    except yaml.YAMLError as e:
        raise ValueError(f"{what}: not YAML ({e})")
    data = {} if data is None else data
    if not isinstance(data, dict):
        raise ValueError(f"{what} is not a mapping")
    return data


def _read_service(unit, runner=_run_cmd):
    """Query systemd for `unit` -> ServiceInfo. Raises ValueError on any error or unexpected state."""
    cmd = [
        "systemctl", "--user", "show", unit, "--timestamp=unix",
        "-p", "LoadState", "-p", "ActiveState", "-p", "SubState", "-p", "MainPID", "-p", "ExecMainStartTimestamp",
    ]
    try:
        rc, out, err = runner(cmd)
    except (OSError, subprocess.SubprocessError) as e:
        raise ValueError(f"systemctl failed: {e}")
    if rc != 0:
        detail = " ".join((err or out or "").split())[:160]
        raise ValueError(f"systemctl exit {rc}" + (f": {detail}" if detail else ""))
    props = {}
    for raw in out.splitlines():
        if not raw.strip():
            continue
        if "=" not in raw:
            raise ValueError(f"unexpected systemctl line: {raw!r}")
        k, v = raw.split("=", 1)
        if k in props:
            raise ValueError(f"duplicate systemctl property: {k!r}")
        props[k] = v
    required = ("LoadState", "ActiveState", "SubState", "MainPID", "ExecMainStartTimestamp")
    missing = [k for k in required if k not in props]
    if missing:
        raise ValueError(f"systemctl missing {', '.join(missing)}")
    if props["LoadState"] not in LOADED_STATES:
        raise ValueError(f"service load state {props['LoadState']!r} is not loaded")
    active = props["ActiveState"]
    sub = props["SubState"]
    if active in INACTIVE_STATES:
        return ServiceInfo(unit=unit, active_state=active, sub_state=sub, main_pid=0, start_ts=0)
    if active not in RUNNING_STATES or sub not in RUNNING_SUBSTATES:
        raise ValueError(f"service state {active}/{sub} is not comparable")
    if not PID_RE.fullmatch(props["MainPID"]):
        raise ValueError(f"unreadable MainPID {props['MainPID']!r}")
    m = UNIX_TS_RE.fullmatch(props["ExecMainStartTimestamp"])
    if not m:
        raise ValueError(f"unreadable ExecMainStartTimestamp {props['ExecMainStartTimestamp']!r}")
    return ServiceInfo(
        unit=unit,
        active_state=active,
        sub_state=sub,
        main_pid=int(props["MainPID"]),
        start_ts=int(m.group(1)),
    )


def _git_start_rev(root, start_ts, runner=_run_cmd):
    """Full 40-char SHA on HEAD's first-parent history strictly before `start_ts`."""
    cmd = ["git", "-C", str(root), "rev-list", "-n", "1", "--first-parent", "--timestamp", f"--before=@{start_ts}", "HEAD"]
    try:
        rc, out, err = runner(cmd)
    except (OSError, subprocess.SubprocessError) as e:
        raise ValueError(f"git rev-list failed: {e}")
    if rc != 0:
        detail = " ".join((err or out or "").split())[:160]
        raise ValueError(f"git rev-list exit {rc}" + (f": {detail}" if detail else ""))
    line = out.strip()
    m = REV_TS_RE.fullmatch(line)
    if not m:
        raise ValueError(f"no valid commit at or before @{start_ts} (got {line!r})")
    commit_ts, rev = int(m.group(1)), m.group(2)
    if commit_ts >= start_ts:
        raise ValueError(f"service start @{start_ts} falls in same second as commit {rev[:12]} (@{commit_ts})")
    return rev


def _load_start_tracked(root, start_rev, rel_config, runner=_run_cmd):
    """Read and parse the tracked config file as it stood at `start_rev` in git."""
    cmd = ["git", "-C", str(root), "show", f"{start_rev}:{rel_config}"]
    try:
        rc, out, err = runner(cmd)
    except (OSError, subprocess.SubprocessError) as e:
        raise ValueError(f"git show failed: {e}")
    if rc != 0:
        detail = " ".join((err or out or "").split())[:160]
        raise ValueError(f"git show {start_rev[:12]}:{rel_config} exit {rc}" + (f": {detail}" if detail else ""))
    return _parse_yaml_mapping(out, f"{start_rev[:12]}:{rel_config}")


def _values_equal(a, b):
    """Type-aware deep equality (in Python True == 1 and False == 0, which YAML treats as distinct)."""
    if type(a) is not type(b):
        return False
    if isinstance(a, dict):
        return a.keys() == b.keys() and all(_values_equal(a[k], b[k]) for k in a)
    if isinstance(a, list):
        return len(a) == len(b) and all(_values_equal(x, y) for x, y in zip(a, b))
    return a == b


def _top_level_diff(a, b):
    """Sorted list of top-level keys whose values differ between mappings `a` and `b`."""
    keys = []
    for k in sorted(set(a) | set(b), key=str):
        if k not in a or k not in b or not _values_equal(a[k], b[k]):
            keys.append(str(k))
    return keys


def _hash_mapping(data):
    blob = json.dumps(data, sort_keys=True, separators=(",", ":"), default=str).encode("utf-8")
    return hashlib.sha256(blob).hexdigest()


def _make_fingerprint(fields):
    blob = json.dumps(fields, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(blob).hexdigest()


def _unknown(unit, reason, extra=None):
    clean = " ".join(str(reason).split())[:220]
    line = f"SETTINGS could not compare {unit}: {clean} (not known whether settings match)"
    fields = {"status": "unknown", "unit": unit, "reason": clean}
    if extra:
        fields.update(extra)
    return CheckResult(status="unknown", fingerprint=_make_fingerprint(fields), line=line)


def check(root, unit=DEFAULT_UNIT, config_rel=DEFAULT_CONFIG, runner=_run_cmd, localtime=time.localtime):
    """Compare today's effective settings against what `unit` started with -> CheckResult."""
    root_path = Path(root).resolve()
    config_path = (root_path / config_rel).resolve()
    try:
        rel_posix = config_path.relative_to(root_path).as_posix()
    except ValueError:
        return _unknown(unit, f"config {config_path} is outside repo {root_path}")

    # 1. Inspect the running service.
    try:
        svc = _read_service(unit, runner=runner)
    except ValueError as e:
        return _unknown(unit, str(e), {"config": str(config_path)})

    if svc.active_state in INACTIVE_STATES:
        return CheckResult(status="inactive", fingerprint="", line=None)

    base_id = {
        "unit": svc.unit,
        "main_pid": svc.main_pid,
        "start_ts": svc.start_ts,
        "config": str(config_path),
    }

    # 2. Read today's tracked config and overlay via cfgoverlay.
    try:
        today_tracked = cfgoverlay.read_mapping(config_path)
        today_ov_path = cfgoverlay.overlay_path(today_tracked, config_path)
        today_ov_resolved = today_ov_path.resolve() if today_ov_path is not None else None
        today_overlay = None
        ov_mtime_ns = None
        ov_dir_mtime_ns = None
        if today_ov_path is not None and (today_ov_path.exists() or today_ov_path.is_symlink()):
            today_overlay = cfgoverlay.read_mapping(today_ov_resolved, "overlay")
            if "overlay" in today_overlay:
                raise cfgoverlay.OverlayError(f"overlay {today_ov_resolved} names an overlay of its own (one level only)")
            ov_mtime_ns = os.stat(today_ov_resolved).st_mtime_ns
        elif today_ov_path is not None and today_ov_path.parent.exists():
            ov_dir_mtime_ns = os.stat(today_ov_path.parent).st_mtime_ns
        today_effective = cfgoverlay.effective(config_path)
    except (cfgoverlay.OverlayError, OSError) as e:
        return _unknown(unit, str(e), base_id)

    # 3. Read the independent start-time baseline from git.
    try:
        start_rev = _git_start_rev(root_path, svc.start_ts, runner=runner)
        start_tracked = _load_start_tracked(root_path, start_rev, rel_posix, runner=runner)
        start_ov_path = cfgoverlay.overlay_path(start_tracked, config_path)
        start_ov_resolved = start_ov_path.resolve() if start_ov_path is not None else None
    except (ValueError, cfgoverlay.OverlayError, OSError) as e:
        return _unknown(unit, str(e), base_id)

    start_tracked_no_ov = {k: v for k, v in start_tracked.items() if k != "overlay"}
    today_tracked_no_ov = {k: v for k, v in today_tracked.items() if k != "overlay"}

    overlay_target_changed = start_ov_resolved != today_ov_resolved
    start_ns = svc.start_ts * 1_000_000_000
    overlay_modified = (
        (ov_mtime_ns is not None and ov_mtime_ns >= start_ns)
        or (ov_dir_mtime_ns is not None and ov_dir_mtime_ns >= start_ns)
    )

    if overlay_modified or overlay_target_changed:
        tracked_changed = _top_level_diff(start_tracked_no_ov, today_tracked_no_ov)
        ov_keys = sorted(str(k) for k in (today_overlay or {}).keys())
        keys = sorted(set(tracked_changed) | set(ov_keys))
        if not keys:
            keys = ["overlay"]
        hm = time.strftime("%H:%M", localtime(svc.start_ts))
        line = (
            f'SETTINGS changed since {svc.unit} started {hm}: {", ".join(keys)} '
            f'(overlay modified; prior overlay values not known): restart it after a "pass:" line'
        )
        fp = _make_fingerprint({
            **base_id,
            "status": "changed",
            "start_rev": start_rev,
            "overlay": str(today_ov_resolved or ""),
            "overlay_mtime_ns": ov_mtime_ns,
            "overlay_dir_mtime_ns": ov_dir_mtime_ns,
            "today_hash": _hash_mapping(today_effective),
            "changed_keys": keys,
            "overlay_modified": True,
        })
        return CheckResult(status="changed", fingerprint=fp, line=line, changed_keys=tuple(keys))

    # Overlay unchanged since start (or absent): compare full effective configs.
    start_effective = cfgoverlay.merge(start_tracked_no_ov, today_overlay) if today_overlay is not None else start_tracked_no_ov
    keys = _top_level_diff(start_effective, today_effective)
    if not keys:
        return CheckResult(status="same", fingerprint="", line=None)

    hm = time.strftime("%H:%M", localtime(svc.start_ts))
    line = f'SETTINGS changed since {svc.unit} started {hm}: {", ".join(keys)}: restart it after a "pass:" line'
    fp = _make_fingerprint({
        **base_id,
        "status": "changed",
        "start_rev": start_rev,
        "overlay": str(today_ov_resolved or ""),
        "overlay_mtime_ns": ov_mtime_ns,
        "today_hash": _hash_mapping(today_effective),
        "changed_keys": keys,
        "overlay_modified": False,
    })
    return CheckResult(status="changed", fingerprint=fp, line=line, changed_keys=tuple(keys))
