"""Shared gate log grammar. Passed includes successful checks with warnings."""
import re

STEP = re.compile(r"^gate: (.+?): (PASS|WARN|FAIL)(?: \(exit (\d+)\))?$", re.M)
TOTAL = re.compile(r"^gate: (\d+)/(\d+) passed(?:, ([1-9]\d*) WARN)?$", re.M)
ADVISORY = {"branchclash", "mergeloss"}


def warning_count(log):
    """Return the verified warning count or None for incomplete/foreign warnings."""
    if not re.search(r"^gate: (?:.+: WARN|\d+/\d+ passed.*WARN)", log, re.M):
        return 0  # historical logs and partial sections without warnings
    steps = list(STEP.finditer(log))
    totals = list(TOTAL.finditer(log))
    if len(totals) != 1 or not steps or steps[-1].end() > totals[0].start():
        return None
    good, n, count = totals[0].groups()
    warnings = [s for s in steps if s[2] == "WARN"]
    if (not count or len(warnings) != int(count)
            or any(s[1] not in ADVISORY or s[3] is not None for s in warnings)
            or len(steps) != int(n) or sum(s[2] != "FAIL" for s in steps) != int(good)
            or len({s[1] for s in steps}) != len(steps)):
        return None
    return len(warnings)
