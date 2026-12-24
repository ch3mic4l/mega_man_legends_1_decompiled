#!/usr/bin/env python3
"""Say when the running servbot-dispatch service holds other settings than today's (m7-staleset20a, rewritten in m7-staleset20afix1).

The service reads config/servbot.yaml and its overlay once, when it starts. The wake loop (tools/orch_wake.py) calls check() at each poll:
the first poll after a start RECORDS today's effective settings as that start's, and every later poll compares today's with the record.
Nothing about the start is worked out afterwards. The record (.team/orch/settings-started.json) belongs to one InvocationID, and it is
taken only when it is certain to be what the service read: at most WINDOW_S after the start, and no config, overlay, link or directory on
their paths has an mtime or ctime since the start (a ctime cannot be set back). Otherwise the answer is `unknown` for that instance, never `same`.

Not looked at: the time stamps of the checkout's own directory and the ones above it (any file made in them moves those; a config or
overlay that is gone still counts), a system clock set back, and a queue re-registered with another config file (`servbot queue add`).
"""
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import re
import signal
import stat
import subprocess
import sys
import time

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import cfgoverlay  # noqa: E402

UNIT = "servbot-dispatch"
CONFIG, RECORD = "config/servbot.yaml", ".team/orch/settings-started.json"
WINDOW_S = 120          # one poll of the wake loop: its 60 s sleep and the poll's own Servbot and Herdr calls
SLACK_S = 1             # a start is given in whole seconds, and a ctime is a clock tick behind
MAX_BYTES, READ_S = 1 << 20, 20
RESTART = 'restart it after a "pass:" line'
# Top-level keys a restart changes nothing for (servbot e4f780b). Read from the file at each use: pre_review (core.py:1839, dispatch.py:710),
# worker_env (core.py:1494-1535). Used only by other programs, which read the file themselves: templates, brief_dir, report_dir
# (`servbot add`, core.py:2166-2191), jobs (`servbot job`, core.py:2067), farm and job_verdict (servbot-watch, watch.py:63 each pass),
# web (servbot-web, web.py:616). Every other key, a new one too, is held from the start (dispatch.py:147, 1592) and is compared.
NOT_HELD = {"pre_review", "worker_env", "templates", "brief_dir", "report_dir", "jobs", "farm", "job_verdict", "web"}
STOPPED = {"inactive", "failed", "activating", "deactivating"}     # not running, or on its way in or out: nothing to compare


class Unknown(Exception):
    """Why the comparison has no answer."""


@dataclass(frozen=True)
class Result:
    status: str                 # same, changed, unknown, stopped
    instance: str | None        # the InvocationID, None when systemd gave none
    line: str | None = None     # changed and unknown: the one line to say
    key: str | None = None      # identity of the line: said once per instance and key


def result(status, instance, line, *identity):
    line = re.sub(r"[^ -~]+", "?", " ".join(line.split()))[:400]       # a key or a parser's message can hold any character
    return Result(status, instance, line, f"{status}:{digest([instance, *identity])}")


def digest(value):
    return hashlib.sha256(json.dumps(value).encode()).hexdigest()


def systemctl(argv):
    return subprocess.run(argv, capture_output=True, text=True, timeout=15)


def service(run):
    """-> (InvocationID, start time in whole seconds) of the running service, None when it is stopped."""
    names = ("LoadState", "ActiveState", "SubState", "InvocationID", "ExecMainStartTimestamp")
    try:
        p = run(["systemctl", "--user", "show", UNIT, "--timestamp=unix", "-p", ",".join(names)])
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        raise Unknown(f"systemctl: {type(e).__name__}")
    if p.returncode:
        raise Unknown(f"systemctl: exit {p.returncode}")
    rows = [x.split("=", 1) for x in p.stdout.splitlines() if x]
    got = dict(x for x in rows if len(x) == 2)
    if len(rows) != len(names) or set(got) != set(names) or got["LoadState"] != "loaded":
        raise Unknown("systemctl gave no loaded unit with the asked properties")
    if got["ActiveState"] in STOPPED:
        return None
    start = re.fullmatch(r"@([1-9]\d*)", got["ExecMainStartTimestamp"])
    if (got["ActiveState"], got["SubState"]) != ("active", "running") or not re.fullmatch(r"[0-9a-f]{32}", got["InvocationID"]) or not start:
        raise Unknown(f"systemctl: state {got['ActiveState']}/{got['SubState']} or its instance is not one this check knows")
    return got["InvocationID"], int(start[1])


def read_text(path):
    st = os.stat(path)
    if not stat.S_ISREG(st.st_mode) or st.st_size > MAX_BYTES:
        raise Unknown(f"{path} is not a file of at most {MAX_BYTES} bytes")
    return Path(path).read_text()


def refuse_aliases(path):
    """An alias can make a small file endless (a loop, or doubling at each level), so none is followed."""
    try:
        found = any(isinstance(t, yaml.AliasToken) for t in yaml.scan(read_text(path)))
    except (yaml.YAMLError, ValueError) as e:
        raise Unknown(f"{path}: {e}")
    if found:
        raise Unknown(f"{path} uses a YAML alias (*name)")


def plain(value):
    """Refuse what JSON would not give back as it was: a key that is no string, a date, bytes, a set, a tuple (NaN: json.dumps)."""
    if isinstance(value, dict):
        if not all(isinstance(k, str) for k in value):
            raise Unknown("a settings key is not a string")
        value = list(value.values())
    elif not isinstance(value, list):
        if type(value) not in (str, int, float, bool, type(None)):
            raise Unknown(f"a settings value is a {type(value).__name__}")
        return
    for v in value:
        plain(v)


def settings(config):
    """-> (the effective settings as the service would read them now, the overlay's path or None); whatever a file holds, Unknown at worst."""
    def late(*_):
        raise Unknown(f"reading the settings took over {READ_S} s")
    old = signal.signal(signal.SIGALRM, late)
    signal.setitimer(signal.ITIMER_REAL, READ_S)
    try:
        refuse_aliases(config)
        overlay = cfgoverlay.overlay_path(cfgoverlay.read_mapping(config), config)
        if overlay is not None and overlay.exists():
            refuse_aliases(overlay)
        now = cfgoverlay.effective(config)
        plain(now)
        json.dumps(now, allow_nan=False)
        return now, overlay
    except Unknown:
        raise
    except Exception as e:  # noqa: BLE001 - a parser can raise anything on a strange file
        raise Unknown(f"{type(e).__name__}: {e}")
    finally:
        signal.setitimer(signal.ITIMER_REAL, 0)
        signal.signal(signal.SIGALRM, old)


def changed_since(path, since, above):
    """-> the first link, directory or file on `path` (links followed) changed at `since` or later, None when there is none. A directory in
    `above` counts only when the next name on the path is missing from it."""
    todo, at, links = list(reversed(path.parts[1:])), Path("/"), 0
    while todo:
        name = todo.pop()
        if name == "..":
            at = at.parent
            continue
        here = at / name
        try:
            st = os.lstat(here)
        except (FileNotFoundError, NotADirectoryError):
            st, here, todo = os.lstat(at), at, []
        else:
            if stat.S_ISLNK(st.st_mode):
                links += 1
                if links > 40:
                    raise Unknown(f"{path}: too many links")
                target = Path(os.readlink(here))
                todo += reversed(target.parts[1:] if target.is_absolute() else target.parts)
                at = Path("/") if target.is_absolute() else at
            else:
                at = here
                if here in above:
                    continue
        if max(st.st_mtime, st.st_ctime) >= since:
            return here
    return None


def recorded(path, want):
    """-> the settings of the record at `path` when it is whole and of this instance (`want`), else Unknown."""
    try:
        rec = json.loads(read_text(path))
        whole = rec.pop("fingerprint") == digest(rec)
    except FileNotFoundError:
        raise Unknown("no record of its start")
    except Exception:  # noqa: BLE001 - whatever is wrong with it, it is no record
        whole = False
    if not whole:
        raise Unknown("the record of its start is damaged")
    if {k: rec.get(k) for k in want} != want:
        raise Unknown("the record is of another start")
    return rec["settings"]


def check(root, now, save=True, run=systemctl):
    """Compare today's settings with the running instance's record, taking the record when this is the first poll after its start."""
    root = Path(os.path.abspath(root))
    config, path = root / CONFIG, root / RECORD
    instance = None
    try:
        found = service(run)
        if found is None:
            return Result("stopped", None)
        instance, start = found
        today, overlay = settings(config)            # before the time stamps are looked at: a later edit is not in what was read
        want = {"unit": UNIT, "instance": instance, "start": start, "config": str(config)}
        try:
            held = recorded(path, want)
        except Unknown as why:
            if not 0 <= now - start <= WINDOW_S:
                raise Unknown(f"{why}, and this is not the first {WINDOW_S} s after it: {RESTART}")
            above = {root, *root.parents, root.resolve(), *root.resolve().parents}
            for p in filter(None, (config, overlay)):
                late = changed_since(p, start - SLACK_S, above)
                if late:
                    raise Unknown(f"{late} changed at its start or since: {RESTART}")
            if save:
                rec = {**want, "settings": today}
                new = path.with_suffix(".new")
                new.write_text(json.dumps({**rec, "fingerprint": digest(rec)}))
                os.replace(new, path)
            return Result("same", instance)
        differ = {k: today.get(k) for k in sorted({*held, *today} - NOT_HELD)
                  if (k in held, json.dumps(held.get(k))) != (k in today, json.dumps(today.get(k)))}
        if not differ:
            return Result("same", instance)
        hm = time.strftime("%H:%M", time.localtime(start))
        return result("changed", instance, f"SETTINGS changed since {UNIT} started {hm}: {', '.join(differ)}: {RESTART}",
                      {k: (k in today, v) for k, v in differ.items()})
    except (Unknown, OSError) as e:
        return result("unknown", instance, f"SETTINGS could not compare {UNIT}: {e}", str(e))
