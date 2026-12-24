"""Report whole pytest node IDs and bounded tracebacks to mergetests.py.

Only the controller writes MERGETESTS_EVENTS. Workers attach proof fields
before xdist serializes reports. Starts can overlap across workers.
"""
import json
import os
import re
import pytest
from pathlib import Path

_worker = False
_home = os.environ.get("HOME")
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
        _exception(report, getattr(report, "call", None), collector.config, collect=True)
    return report


def failure_line(message, checkout, basetemp, scratch, tmp_path=None):
    """Encode literal spans separately from run-specific fields."""
    line = next((s for s in message.splitlines() if s.strip()), "")
    if not line:
        return ""
    paths = dict(checkout=checkout, scratch=scratch, pytest=basetemp, home=_home)
    if isinstance(tmp_path, Path) and basetemp and tmp_path.parent == Path(basetemp):
        paths["fixture"] = tmp_path
    end = r"(?![\w-]|\.[^\W\d_])"
    fields = {key: re.escape(str(path)) + end for key, path in
              sorted(paths.items(), key=lambda item: len(str(item[1])), reverse=True) if path}
    if scratch:
        root = re.escape(str(scratch))
        fields = {"object": r"(?<=/usr/bin/ld: )" + root + r"/cc[A-Za-z0-9]{6}\.o(?=:)",
                  "temporary": root + r"/tmp[a-z0-9_]{8}(?=/)", **fields}
    boundary = r"(?:(?<![\w./-])|(?<=\\[nrt]))"
    fields.update(
        address=r"(?<= at )0x[0-9a-fA-F]+(?=>)",
        elapsed=boundary + r"(?<!timeout )(?<!after )\d+\.\d+ *(?:ms|seconds?|s)\b",
        clock=boundary + r"(?<!:)(?:[01]\d|2[0-3]):[0-5]\d:[0-5]\d(?:\.\d+)?(?![\d:])",
        pid=boundary + r"(?i:pid[ =:]+\d+)" + end,
        process=boundary + str(os.getpid()) + end,
        port=boundary + r"127\.0\.0\.1:(?:[3-5]\d{4}|6[0-4]\d{3}|65[0-4]\d{2}|655[0-2]\d|6553[0-5])\b",
    )
    pattern = "|".join(f"(?P<{key}>{expr})" for key, expr in fields.items())
    parts = []
    start = 0
    for match in re.finditer(pattern, line):
        parts.extend((line[start:match.start()], match.lastgroup))
        start = match.end()
    return json.dumps([*parts, line[start:]])


def _exception(report, call, config, tmp_path=None, *, collect=False):
    if call is None or call.excinfo is None:
        return
    cls = call.excinfo.type
    name = f"{cls.__module__}.{cls.__qualname__}"
    try:
        message = str(call.excinfo.value)
    except Exception:
        return
    if collect:
        message = next((s for s in reversed(message.splitlines()) if s.strip()), "")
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
