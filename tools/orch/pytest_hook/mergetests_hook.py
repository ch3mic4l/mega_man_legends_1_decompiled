"""pytest plugin for tools/orch/mergetests.py (m7-orchtool1fix, review P2 #2): pytest's own report hooks write each test's start, end
and failure as one JSON line `[event, nodeid]` to $MERGETESTS_EVENTS, so a node id with spaces (`test_x[MML Coder]`) is read whole,
not parsed from the -v progress text. mergetests.py loads it with `-p mergetests_hook` and this folder on PYTHONPATH. Standard
library only; nothing is written without $MERGETESTS_EVENTS.

m7-parpytest1 (pytest-xdist, `-n N`): the controller alone writes. xdist calls these hooks on the controller for every worker's
test (its own start, finish and report hooks forward them), and the workers load this plugin too; a worker (one with
`config.workerinput`) writes nothing, so no event is written twice or out of order. Several tests run at once then: each start
stays open until its finish. At the end the controller writes `["peak", [bytes, max]]`, the memory high-water mark of the
cgroup it runs in, when $MERGETESTS_MEMCAP is set (mergetests.py runs the call in a systemd scope with that MemoryMax) and the
cgroup's memory.max is that value."""
import json
import os
from pathlib import Path

_worker = False


def _event(kind, nodeid):
    path = os.environ.get("MERGETESTS_EVENTS")
    if path and not _worker:
        with open(path, "a", encoding="utf-8") as f:
            f.write(json.dumps([kind, nodeid]) + "\n")
            f.flush()


def pytest_configure(config):
    global _worker
    _worker = hasattr(config, "workerinput")


def pytest_runtest_logstart(nodeid, location):
    _event("start", nodeid)


def pytest_runtest_logfinish(nodeid, location):
    _event("finish", nodeid)


def pytest_runtest_logreport(report):
    if report.failed:
        _event("failed", report.nodeid)


def pytest_collectreport(report):
    if report.failed:
        _event("failed", report.nodeid or "pytest collection")


def cgroup_peak(cap, proc_cgroup="/proc/self/cgroup", root="/sys/fs/cgroup"):
    """[peak bytes, max bytes] of this process's cgroup (v2) when its memory.max is CAP (a string of bytes), else None."""
    try:
        rel = next(l.split(":", 2)[2] for l in Path(proc_cgroup).read_text().splitlines() if l.startswith("0::"))
        d = Path(root + rel.strip())
        mx = (d / "memory.max").read_text().strip()
        if mx != str(cap).strip():
            return None
        return [int((d / "memory.peak").read_text().strip()), int(mx)]
    except (OSError, StopIteration, ValueError, IndexError):
        return None


def pytest_unconfigure(config):
    cap = os.environ.get("MERGETESTS_MEMCAP")
    if cap and not _worker:
        peak = cgroup_peak(cap)
        if peak:
            _event("peak", peak)
