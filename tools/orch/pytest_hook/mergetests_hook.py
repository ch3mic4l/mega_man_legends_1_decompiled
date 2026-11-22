"""pytest plugin for tools/orch/mergetests.py (m7-orchtool1fix, review P2 #2): pytest's own report hooks write each test's start, end
and failure as one JSON line `[event, nodeid]` to $MERGETESTS_EVENTS, so a node id with spaces (`test_x[MML Coder]`) is read whole,
not parsed from the -v progress text. mergetests.py loads it with `-p mergetests_hook` and this folder on PYTHONPATH. Standard
library only; nothing is written without $MERGETESTS_EVENTS."""
import json
import os


def _event(kind, nodeid):
    path = os.environ.get("MERGETESTS_EVENTS")
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write(json.dumps([kind, nodeid]) + "\n")
            f.flush()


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
