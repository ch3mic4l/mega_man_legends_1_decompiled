"""Check a report's function dispositions against the retry pool declared in its brief."""

import re
from collections import Counter
from pathlib import Path


FUNCTION = re.compile(r"[a-z][a-z0-9_]*:[A-Za-z_][A-Za-z0-9_]*")
REASON = re.compile(r"[a-z][a-z0-9-]*")
RESULTS = {"matching", "fakematch", "functional", "excluded"}
KNOWN_REASONS = {"not-functional", "branch-changed", "section-conflict", "other-task", "ruling-pending", "different-device"}
LEGACY_EXCLUSIONS = re.compile(
    r"a row whose function is no longer FUNCTIONAL on BASE .*?, a row whose source file an open branch changes .*?, and "
    r"(any form .*? lists as pending the user|a row whose family another queued task owns) .*?: list each excluded row and why\."
)
EVIDENCE_REQUIRED = "Retry evidence: required"
NUMBER = r"(?:\d+|\d{1,3}(?:,\d{3})+)"
TOTAL = re.compile(rf"^\s*(?:-\s+)?(MATCHING|FAKEMATCH|FUNCTIONAL|PENDING|EXCLUDED):\s+({NUMBER}) functions?,\s+({NUMBER}) (?:B|bytes)$", re.I)
FARM = re.compile(r"farm (?:job )?`?(j\d+|(?=[a-z0-9]{8}\b)(?=[a-z0-9]*\d)[a-z0-9]{8})`?", re.I)
MEASUREMENT = re.compile(rf"\b(?:MATCH|{NUMBER}\s+(?:differing lines?|lines?|B|bytes|points?)|"
                         rf"{NUMBER}\s*/\s*{NUMBER}\s*/\s*{NUMBER}\s*/\s*{NUMBER})\b", re.I)
HARD_ROW = re.compile(r"\[[^\]]+\]\((?:\.\./)?(docs/hard-[\w.-]+\.md)#L([1-9]\d{0,7})\)")
SYMBOL = re.compile(r"^(\w+)\s*=\s*(0x[0-9a-fA-F]+);\s*//.*\btype:func\b", re.M)
DEFAULT_NAME = re.compile(r"func_([0-9a-fA-F]{8})")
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


def dispositions(rows, with_evidence=False):
    """Parse the table, expanding comma-separated function IDs within each row."""
    header = ("function", "disposition", "exclusion")
    if with_evidence:
        header += ("evidence",)
    start = next((i for i, (_, line) in enumerate(rows) if line.startswith("|")), len(rows))
    rows = rows[start:]
    if (len(rows) < 2 or tuple(c.lower() for c in cells(rows[0][1])) != header
            or len(cells(rows[1][1])) != len(header)
            or any(not re.fullmatch(r":?-{3,}:?", cell) for cell in cells(rows[1][1]))):
        raise ValueError(f"expected a Markdown table with {' / '.join(header)} columns")
    for number, row in rows[2:]:
        if not row.startswith("|"):
            break
        columns = cells(row)
        if len(columns) != len(header):
            raise ValueError(f"line {number}: expected {len(header)} cells")
        names, result, reason, *evidence = columns
        names = [name.strip().strip("`") for name in names.split(",")]
        if any(not FUNCTION.fullmatch(name) for name in names):
            raise ValueError(f"line {number}: use unit:function IDs, comma-separated for a family")
        if result.lower() not in RESULTS and not (with_evidence and result.lower() == "pending"):
            raise ValueError(f"line {number}: unknown disposition {result!r}")
        for name in names:
            yield number, name, result.lower(), reason.strip("`"), evidence[0] if evidence else ""


def cells(row):
    if not row.startswith("|") or not row.endswith("|"):
        return []
    return [cell.strip() for cell in row[1:-1].split("|")]


def parse_pool(brief, strict=False):
    pool_line, pool_rows = section(brief.splitlines(), "Retry pool")
    strict = strict or any(row == EVIDENCE_REQUIRED for _, row in pool_rows)
    pool = set()
    allowed = None
    has_evidence = False
    for number, row in pool_rows:
        if row == EVIDENCE_REQUIRED:
            if has_evidence and strict:
                raise ValueError(f"brief line {number}: duplicate {EVIDENCE_REQUIRED!r}")
            has_evidence = True
        elif row.startswith("Allowed exclusions:"):
            value = row.partition(":")[2].strip()
            parts = [] if value == "none" else [part.strip() for part in value.split(",")]
            reasons = set(parts)
            if not strict and (legacy := LEGACY_EXCLUSIONS.fullmatch(value)):
                reasons = {"not-functional", "not-functional-on-base", "branch-changed",
                           "ruling-pending" if legacy[1].startswith("any form") else "other-task"}
            if allowed is not None or any(not REASON.fullmatch(reason) for reason in reasons):
                raise ValueError(f"brief line {number}: give one Allowed exclusions list of reason codes or 'none'")
            if strict and (unknown := reasons - KNOWN_REASONS):
                raise ValueError(f"brief line {number}: unknown exclusion code(s) {', '.join(sorted(unknown))}")
            if strict and len(parts) != len(reasons):
                raise ValueError(f"brief line {number}: duplicate exclusion code")
            allowed = reasons
        elif re.match(r"^-(?:\s|$)", row):
            match = re.fullmatch(r"-\s+(`?)([^\s`]+)\1", row)
            name = match[2] if match else ""
            if not FUNCTION.fullmatch(name) or name in pool:
                raise ValueError(f"brief line {number}: expected a unique '- unit:function' pool entry")
            pool.add(name)
        elif strict and row:
            raise ValueError(f"brief line {number}: unexpected Retry pool content; use '- unit:function' or move prose out")
    if pool_line is not None and (not pool or allowed is None):
        raise ValueError(f"brief line {pool_line}: Retry pool needs function IDs and Allowed exclusions")
    return pool_line, pool, allowed, has_evidence


def check_brief(brief):
    try:
        line, _, _, has_evidence = parse_pool(brief, strict=True)
    except ValueError as error:
        position = re.search(r"\bline (\d+)", str(error))
        return [("B1", int(position[1]) if position else 1, str(error))]
    if line is not None and not has_evidence:
        return [("B2", line, f"add '{EVIDENCE_REQUIRED}' to the new Retry pool")]
    return []


def measured(text, name, read_at):
    if FARM.fullmatch(text):
        return True
    form, separator, result = text.partition("=>")
    if separator and form.strip() and MEASUREMENT.fullmatch(result.strip()):
        return True
    match = HARD_ROW.fullmatch(text)
    if match and read_at:
        body = read_at(match[1])
        lines = body.splitlines() if body else []
        index = int(match[2]) - 1
        if index < len(lines):
            row = lines[index]
            fn = name.split(":")[1]
            return row.startswith("|") and bool(re.search(rf"\b{re.escape(fn)}\b", row) and MEASUREMENT.search(row))
    return False


def aliases(names, read_at, read_base):
    """A report can keep the brief's original ID when the tested source renamed its symbol."""
    by_unit = {}
    for name in names:
        unit, function = name.split(":")
        by_unit.setdefault(unit, []).append(function)
    out = {}
    for unit, functions in by_unit.items():
        key = unit if unit in {"main", "logo"} else f"ovl.{unit}"
        path = f"config/symbols.us.{key}.txt"
        old = {name: int(addr, 16) for name, addr in SYMBOL.findall(read_base(path) or "")} if read_base else {}
        new = {int(addr, 16): name for name, addr in SYMBOL.findall(read_at(path) or "")} if read_at else {}
        for fn in functions:
            match = DEFAULT_NAME.fullmatch(fn)
            address = int(match[1], 16) if match else old.get(fn)
            if address in new and new[address] != fn:
                out[f"{unit}:{fn}"] = f"{unit}:{new[address]}"
    return out


def build_sizes(tree, names, read_at, read_base):
    """Use the same expected function-symbol sizes as make progress, restricted to the pool's units."""
    from elftools.common.exceptions import ELFError
    from progress import load_units, object_functions

    renamed = aliases(names, read_at, read_base)
    symbols = names.keys() | set(renamed.values())
    wanted = {name.split(":")[0] for name in names}
    sizes = {}
    try:
        units = load_units(tree)
    except (KeyError, TypeError) as error:
        raise ValueError(f"invalid objdiff.json ({error})") from error
    for unit in units:
        prefix = unit["name"].split("/")[0]
        if prefix not in wanted:
            continue
        target = Path(tree) / unit["target"]
        try:
            functions = object_functions(target)
        except (ELFError, AttributeError) as error:
            raise ValueError(f"invalid expected object {target} ({error})") from error
        for function, size in functions.items():
            name = f"{prefix}:{function}"
            if name in symbols:
                if name in sizes:
                    raise ValueError(f"more than one expected symbol for {name}")
                sizes[name] = size
    return {name: sizes[name] if name in sizes else sizes[renamed[name]] for name in names
            if name in sizes or renamed.get(name) in sizes}


def check_totals(summary, rows, tree, heading, read_at, read_base):
    totals = {}
    findings = []
    for line, text in summary:
        if match := TOTAL.fullmatch(text.strip()):
            tier, count, size = match.groups()
            tier = tier.lower()
            if tier in totals:
                findings.append(("P4", line, f"duplicate {tier.upper()} subtotal"))
            totals[tier] = (line, int(count.replace(",", "")), int(size.replace(",", "")))
    counts = Counter(rows.values())
    try:
        sizes = build_sizes(tree, rows, read_at, read_base) if tree and rows else {}
    except (ImportError, OSError, ValueError, SystemExit) as error:
        return findings + [("P5", heading, f"cannot read expected function sizes ({error}); run make expected in the lane")]
    missing = rows.keys() - sizes.keys()
    if missing:
        findings.append(("P5", heading, f"expected build has no function size for {', '.join(sorted(missing))}"))
    for tier in sorted(RESULTS | {"pending"}):
        size = sum(sizes.get(name, 0) for name, result in rows.items() if result == tier)
        total = totals.get(tier)
        if total is None:
            findings.append(("P4", heading, f"missing {tier.upper()} subtotal: use '{tier.upper()}: N functions, N B' in the summary"))
        elif total[1] != counts[tier] or (not any(rows[name] == tier for name in missing) and total[2] != size):
            findings.append(("P4", total[0], f"{tier.upper()} subtotal says {total[1]} functions, {total[2]} B; rows sum to "
                             f"{counts[tier]} functions, {size} B"))
    return findings


def check_report(report, brief, summary, tree, read_at, read_base):
    """Return (rule, report line, message) findings for an explicitly declared pool."""
    report_lines = report.rstrip("\n").splitlines()
    blocked = bool(report_lines and report_lines[-1] == "STATUS: BLOCKED")
    if report_lines and report_lines[-1] in {"STATUS: DONE", "STATUS: BLOCKED"}:
        report_lines.pop()
    try:
        pool_line, pool, allowed, has_evidence = parse_pool(brief)
        report_line, report_rows = section(report_lines, "Retry dispositions")
    except ValueError as error:
        return [("P1", 1, str(error))]
    if pool_line is None:
        if report_line is not None:
            return [("P1", report_line, "Retry dispositions require --brief with a Retry pool section")]
        return []
    if not has_evidence and read_at and EVIDENCE_REQUIRED in (read_at("tools/retrypool.py") or ""):
        return [("P1", 1, f"this revision requires '{EVIDENCE_REQUIRED}' in the brief's Retry pool")]

    findings = []
    seen = {}
    if report_line is None and blocked:
        return []
    if report_line is None:
        return [("P1", 1, "missing Retry dispositions table for the pool declared in the brief")]
    try:
        for number, name, result, reason, citation in dispositions(report_rows, has_evidence):
            if name in seen:
                findings.append(("P1", number, f"{name}: duplicate disposition"))
            seen[name] = result
            if name not in pool:
                action = "promotion" if result in {"matching", "fakematch"} else "disposition"
                findings.append(("P1", number, f"{name}: {action} outside the declared pool"))
            if result == "excluded" and reason not in allowed:
                findings.append(("P1", number, f"{name}: exclusion {reason!r} is not allowed by the brief"))
            elif result != "excluded" and reason:
                findings.append(("P1", number, f"{name}: only excluded rows may give an exclusion reason"))
            if has_evidence and result == "pending":
                citation, _, pending = citation.partition("<br>Pending:")
                if not re.search(r"[a-z]{2,}", pending, re.I):
                    findings.append(("P3", number, f"{name}: add '<br>Pending: outstanding work' after the evidence"))
            if has_evidence and result != "excluded" and not measured(citation.strip(), name, read_at):
                findings.append(("P2", number, f"{name}: cite a measured form and result, a hard-log row, or a farm job in Evidence"))
    except ValueError as error:
        findings.append(("P1", report_line, str(error)))

    if not blocked:
        findings.extend(("P1", report_line, f"{name}: missing disposition") for name in sorted(pool - seen.keys()))
    if has_evidence and not findings:
        findings.extend(check_totals(summary, seen, tree, report_line, read_at, read_base))
    return findings
