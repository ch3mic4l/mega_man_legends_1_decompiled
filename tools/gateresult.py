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


# m7-gatesteps20a: a passed step of a tip gate counts although another step of the same gate is red, when every red step is one
# of these three (the standing rulings accept only them: a claim-row lint, a clash with another open lane, a merge-loss reason)
# and the report quotes the orchestrator's ruling for each in RULING_FORM. A fixed list: any other red step (make check,
# pc-check, hygiene, pytest, mergetests-range, ...) is never accepted, whatever is quoted.
ACCEPTED_RED = ("claimslint", "branchclash", "mergeloss")
RULING_FORM = 'Gate ruling: MJS JOB step STEP: orchestrator YYYY-MM-DD HH:MM, "the words of the ruling"'
RULING_LINE = re.compile(r"^\s*(?:[-*]\s+)?Gate ruling:(.*)$")
RULING_BODY = re.compile(r' MJS (\d{6}-\d{6}-[0-9a-f]{6}) step ([^:"]+): (?:orchestrator|user) 20\d\d-\d\d-\d\d \d\d:[\dx]{2}, '
                         r'"([^"]*)"\s*')
RULING_WORDS = 20            # a quotation shorter than this many characters quotes nothing


def ruling_lines(lines):
    """({(job, step): line number}, [(line number, why)]) from the report LINES (already without fences): every `Gate ruling:`
    line in RULING_FORM, and every `Gate ruling:` line that does not fit it (it counts for nothing and is named)."""
    good, bad = {}, []
    for i, x in enumerate(lines, 1):
        m = RULING_LINE.match(x)
        if not m:
            continue
        b = RULING_BODY.fullmatch(m[1])
        if not b:
            bad.append((i, "it does not fit the form"))
        elif b[2] not in ACCEPTED_RED:
            bad.append((i, f"step `{b[2]}` is never accepted (only {', '.join(ACCEPTED_RED)})"))
        elif len(b[3].strip()) < RULING_WORDS:
            bad.append((i, f"its quotation is shorter than {RULING_WORDS} characters"))
        else:
            good.setdefault((b[1], b[2]), i)
    return good, bad
