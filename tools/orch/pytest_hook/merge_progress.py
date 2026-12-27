"""Controller-only completion journal. Collection is independent of test reports."""
import json
import os
from pathlib import Path
import pytest

manifest = None
reports = {}
worker = False


def pytest_configure(config):
    global worker
    worker = hasattr(config, "workerinput")


def emit(*row):
    line = json.dumps(row) + "\n"
    with open(os.environ["MT_JOURNAL"], "a") as out:
        out.write(line)
    # The worker's local disk can disappear. Mirror completed rows into the
    # scheduler's log as well, outside pytest's captured stdout.
    if os.environ.get("MT_STREAM"):
        with open(os.environ["MT_STREAM"], "a") as out:
            out.write("mt-row " + line)


@pytest.hookimpl(hookwrapper=True, tryfirst=True)
def pytest_collection_modifyitems(items):
    yield
    # After -k and loadgroup have assigned the final IDs. Never use -k to
    # specify individual parametrizations (it only matches substrings).
    prior = set(json.loads(Path(os.environ["MT_PRIOR"]).read_text())) if os.environ.get("MT_PRIOR") else set()
    if prior:
        if not prior.issubset({i.nodeid for i in items}):
            raise ValueError("checkpoint does not match collection")
        items[:] = [i for i in items if i.nodeid not in prior]


def collected(ids):
    global manifest
    if manifest is None:
        manifest = ids
        emit("selected", ids)
    elif ids != manifest:
        raise ValueError("different worker collections")


@pytest.hookimpl(optionalhook=True)
def pytest_xdist_node_collection_finished(node, ids):
    collected(ids)


def pytest_collection_finish(session):
    if not worker and not getattr(session.config.option, "numprocesses", 0):
        collected([i.nodeid for i in session.items])


def pytest_runtest_logreport(report):
    if not worker:
        reports.setdefault(report.nodeid, []).append(report)


def pytest_runtest_logfinish(nodeid, location):
    if worker:
        return
    phases = reports.pop(nodeid)
    if [r.when for r in phases] not in (["setup", "call", "teardown"], ["setup", "teardown"]):
        raise ValueError("missing phase: " + nodeid)
    skipped = [r for r in phases if r.skipped]
    if any(r.failed for r in phases):
        outcome, reason = "failed", ""
        # Store the same failure triples that BASE comparison validates.
        # Reading at logfinish includes teardown failures too.
        evidence = []
        for line in Path(os.environ["MERGETESTS_EVENTS"]).read_text().splitlines():
            kind, value = json.loads(line)
            if ((kind == "failed" and value == nodeid) or
                    (kind in ("proof", "traceback") and value[0] == nodeid)):
                evidence.append(line)
        reason = "\n".join(evidence)
    elif skipped:
        why = skipped[0].longrepr
        outcome, reason = "skipped", str(getattr(skipped[0], "wasxfail", None) or (why[-1] if isinstance(why, tuple) else why))
    elif len(phases) == 3 and all(r.passed for r in phases):
        outcome, reason = "passed", ""
    else:
        raise ValueError("unknown outcome: " + nodeid)
    emit("done", nodeid, outcome, reason, sum(r.duration for r in phases))
