"""pytest plugin for tools/orch/mergetests.py (m7-orchtool1fix, review P2 #2): pytest's own report hooks write each test's start, end
and failure as one JSON line `[event, nodeid]` to $MERGETESTS_EVENTS, so a node id with spaces (`test_x[MML Coder]`) is read whole,
not parsed from the -v progress text. mergetests.py loads it with `-p mergetests_hook` and this folder on PYTHONPATH. No extra
dependencies; nothing is written without $MERGETESTS_EVENTS.

m7-parpytest1 (pytest-xdist, `-n N`): the controller alone writes. xdist calls these hooks on the controller for every worker's
test (its own start, finish and report hooks forward them), and the workers load this plugin too; a worker (one with
`config.workerinput`) writes nothing, so no event is written twice or out of order. Several tests run at once then: each start
stays open until its finish. At the end the controller writes `["peak", [bytes, max]]`, the memory high-water mark of the
cgroup it runs in, when $MERGETESTS_MEMCAP is set (mergetests.py runs the call in a systemd scope with that MemoryMax) and the
cgroup's memory.max is that value.

m7-sigintflake1fix1 (r1 review P2 #2): a failed report also writes `["traceback", [nodeid, when, text]]`, its long report text
(a bounded head and tail), so tools/orch/mergetests.py prints each failure's own traceback by its whole node id, never by a section
title two files can share."""
import json
import os
import re
import pytest
from pathlib import Path

_worker = False
TB_CHARS = 20000


def _write(item):
    path = os.environ.get("MERGETESTS_EVENTS")
    if path and not _worker:
        with open(path, "a", encoding="utf-8") as f:
            f.write(json.dumps(item) + "\n")
            f.flush()


def _event(kind, nodeid):
    _write([kind, nodeid])


def _traceback(nodeid, when, report):
    try:
        text = report.longreprtext
    except Exception:                   # a report pytest cannot render: no traceback event; mergetests says it found none
        return

    name = getattr(report, "merge_exception", "")
    message = getattr(report, "merge_message", "")
    # pytest's xfail plugin can change the outcome after makereport.
    if (when == "call" and not name and isinstance(report.longrepr, str)
            and report.longrepr.startswith("[XPASS(strict)] ")):
        name = "pytest.XPASS(strict)"
        message = report.longrepr.splitlines()[0]
    if len(text) > TB_CHARS:
        half = TB_CHARS // 2
        text = text[:half] + "\n... traceback middle cut ...\n" + text[-half:]
    _write(["proof", [nodeid, when, name, message]])
    _write(["traceback", [nodeid, when, text]])


@pytest.hookimpl(wrapper=True)
def pytest_runtest_makereport(item, call):
    # xdist serializes report attributes. Rewritten asserts need not name
    # AssertionError in the rendered message, so use the real exception.
    report = yield
    if report.failed:
        _exception(report, call, item.config, getattr(item, "funcargs", {}).get("tmp_path"))
    return report


@pytest.hookimpl(wrapper=True)
def pytest_make_collect_report(collector):
    # Capture before pytest discards call and xdist flattens longrepr.
    report = yield
    if report.failed:
        _exception(report, getattr(report, "call", None), collector.config)
    return report


def failure_line(message, checkout, basetemp, scratch, tmp_path=None):
    """Keep the first meaningful line intact except for run-specific fields.

    Use the actual paths, including xdist's worker basetemp. Encode literals
    separately so a message containing a marker cannot impersonate a path.
    """
    line = next((s for s in message.splitlines() if s.strip()), "")
    if not line:
        return ""
    fields = {}
    # Pytest numbers fixture directories by prefix. Running test_10 before
    # test_1 can change test_1's suffix. Keep every component below it.
    if not isinstance(tmp_path, Path) or not basetemp or tmp_path.parent != Path(basetemp):
        tmp_path = None
    for key, path in (("fixture", tmp_path), ("pytest", basetemp), ("scratch", scratch), ("checkout", checkout)):
        if path:
            fields[key] = r"(?<![\w./-])" + re.escape(str(path)) + r"""(?=$|[/\s'":,)\]}]|[.]$)"""
    fields.update(
        address=r"(?<= at )0x[0-9a-fA-F]+(?=>)",
        elapsed=r"(?<!timeout )(?<!after )(?<![\w./-])\d+\.\d+ *(?:ms|seconds?|s)\b",
        clock=r"(?<![\w:/.-])(?:[01]\d|2[0-3]):[0-5]\d:[0-5]\d(?:\.\d+)?(?![\d:])",
        pid=r"(?<![/.-])(?i:\bpid[ =:]+\d+\b)",
        port=r"(?<![\w/.-])127\.0\.0\.1:(?:[3-5]\d{4}|6[0-4]\d{3}|65[0-4]\d{2}|655[0-2]\d|6553[0-5])\b",
    )
    if scratch:
        # gcc uses TMPDIR/ccXXXXXX.o for the intermediate linker input.
        fields = {"object": r"(?<=/usr/bin/ld: )" + re.escape(str(scratch)) + r"/cc[A-Za-z0-9]{6}\.o(?=:)", **fields}
    pattern = "|".join(f"(?P<{key}>{expr})" for key, expr in fields.items())
    parts = []
    start = 0
    for match in re.finditer(pattern, line):
        parts.extend((line[start:match.start()], match.lastgroup))
        start = match.end()
    return json.dumps([*parts, line[start:]])


def _exception(report, call, config, tmp_path=None):
    if call is None or call.excinfo is None:
        return
    cls = call.excinfo.type
    name = f"{cls.__module__}.{cls.__qualname__}"
    try:
        message = str(call.excinfo.value)
    except Exception:
        return
    report.merge_exception = name
    report.merge_message = failure_line(message, config.invocation_params.dir, config.option.basetemp, _scratch, tmp_path)


def pytest_configure(config):
    global _worker, _scratch
    _worker = hasattr(config, "workerinput")
    root = Path(os.environ.get("TMPDIR", ""))
    _scratch = root if root.is_absolute() and re.fullmatch(r"mml-pytest-[A-Za-z0-9_]{8}", root.name) else None


def pytest_runtest_logstart(nodeid, location):
    _event("start", nodeid)


def pytest_runtest_logfinish(nodeid, location):
    _event("finish", nodeid)


def pytest_runtest_logreport(report):
    if report.failed:
        _event("failed", report.nodeid)
        _traceback(report.nodeid, report.when, report)


def pytest_collectreport(report):
    if report.failed:
        _event("failed", report.nodeid or "pytest collection")
        _traceback(report.nodeid or "pytest collection", "collect", report)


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
