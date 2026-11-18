"""Check a report's function dispositions against the retry pool declared in its brief."""

import re


FUNCTION = re.compile(r"[a-z][a-z0-9_]*:[A-Za-z_][A-Za-z0-9_]*")
REASON = re.compile(r"[a-z][a-z0-9-]*")
RESULTS = {"matching", "fakematch", "functional", "excluded"}
HEADING = re.compile(r"^#{1,6}\s+(.*)$")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})(.*)$")


def section(lines, title):
    """Return the heading line and numbered lines below it, masking fenced blocks."""
    visible = []
    headings = []
    fence = ""
    for number, line in enumerate(lines, 1):
        marker = FENCE.fullmatch(line)
        if fence:
            if marker and marker[1].startswith(fence) and not marker[2].strip():
                fence = ""
            line = ""
        elif marker and (marker[1][0] == "~" or "`" not in marker[2]):
            fence = marker[1]
            line = ""
        elif match := HEADING.fullmatch(line):
            headings.append((number, match[1].strip()))
        visible.append((number, line.strip()))
    matches = [index for index, (_, name) in enumerate(headings) if name == title]
    if not matches:
        return None, []
    if len(matches) > 1:
        raise ValueError(f"duplicate {title} section at line {headings[matches[1]][0]}")
    index = matches[0]
    number = headings[index][0]
    end = headings[index + 1][0] - 1 if index + 1 < len(headings) else len(lines)
    return number, visible[number:end]


def dispositions(rows):
    """Parse the table, expanding comma-separated function IDs within each row."""
    header = ("function", "disposition", "exclusion")
    start = next((i for i, (_, line) in enumerate(rows) if line.startswith("|")), len(rows))
    rows = rows[start:]
    if (len(rows) < 2 or tuple(c.lower() for c in cells(rows[0][1])) != header
            or len(cells(rows[1][1])) != len(header)
            or any(not re.fullmatch(r":?-{3,}:?", cell) for cell in cells(rows[1][1]))):
        raise ValueError("expected a Markdown table with Function, Disposition and Exclusion columns")
    for number, row in rows[2:]:
        if not row.startswith("|"):
            break
        columns = cells(row)
        if len(columns) != len(header):
            raise ValueError(f"line {number}: expected Function, Disposition and Exclusion cells")
        names, result, reason = columns
        names = [name.strip().strip("`") for name in names.split(",")]
        if any(not FUNCTION.fullmatch(name) for name in names):
            raise ValueError(f"line {number}: use unit:function IDs, comma-separated for a family")
        if result.lower() not in RESULTS:
            raise ValueError(f"line {number}: unknown disposition {result!r}")
        for name in names:
            yield number, name, result.lower(), reason.strip("`")


def cells(row):
    if not row.startswith("|") or not row.endswith("|"):
        return []
    return [cell.strip() for cell in row[1:-1].split("|")]


def check(report, brief):
    """Return (report line, message) findings for an explicitly declared pool."""
    report_lines = report.rstrip("\n").splitlines()
    blocked = bool(report_lines and report_lines[-1] == "STATUS: BLOCKED")
    if report_lines and report_lines[-1] in {"STATUS: DONE", "STATUS: BLOCKED"}:
        report_lines.pop()
    try:
        pool_line, pool_rows = section(brief.splitlines(), "Retry pool")
        report_line, report_rows = section(report_lines, "Retry dispositions")
    except ValueError as error:
        return [(1, str(error))]
    if pool_line is None:
        if report_line is not None:
            return [(report_line, "Retry dispositions require --brief with a Retry pool section")]
        return []

    pool = set()
    allowed = None
    for number, row in pool_rows:
        if row.startswith("Allowed exclusions:"):
            value = row.partition(":")[2].strip()
            reasons = set() if value == "none" else {part.strip() for part in value.split(",")}
            if allowed is not None or any(not REASON.fullmatch(reason) for reason in reasons):
                return [(1, f"brief line {number}: give one Allowed exclusions list of reason codes or 'none'")]
            allowed = reasons
            continue
        if not re.match(r"^-(?:\s|$)", row):
            continue
        match = re.fullmatch(r"-\s+(`?)([^\s`]+)\1", row)
        name = match[2] if match else ""
        if not FUNCTION.fullmatch(name) or name in pool:
            return [(1, f"brief line {number}: expected a unique '- unit:function' pool entry")]
        pool.add(name)
    if not pool or allowed is None:
        return [(1, f"brief line {pool_line}: Retry pool needs function IDs and Allowed exclusions")]

    findings = []
    seen = set()
    if report_line is None and blocked:
        return []
    if report_line is None:
        return [(1, "missing Retry dispositions table for the pool declared in the brief")]
    try:
        for number, name, result, reason in dispositions(report_rows):
            if name in seen:
                findings.append((number, f"{name}: duplicate disposition"))
            seen.add(name)
            if name not in pool:
                action = "promotion" if result in {"matching", "fakematch"} else "disposition"
                findings.append((number, f"{name}: {action} outside the declared pool"))
            if result == "excluded" and reason not in allowed:
                findings.append((number, f"{name}: exclusion {reason!r} is not allowed by the brief"))
            elif result != "excluded" and reason:
                findings.append((number, f"{name}: only excluded rows may give an exclusion reason"))
    except ValueError as error:
        findings.append((report_line, str(error)))

    if not blocked:
        findings.extend((report_line, f"{name}: missing disposition") for name in sorted(pool - seen))
    return findings
