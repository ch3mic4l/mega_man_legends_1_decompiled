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
JOB_ID = r"j\d+|[a-z0-9]{8}"
FARM = re.compile(rf"farm (?:job )?`?(?P<id>{JOB_ID})`?(?:\s*(?:=>|:)\s*(?P<outcome>.+))?", re.I)
MEASUREMENT = re.compile(rf"\b(?:MATCH|{NUMBER}\s+(?:differing lines?|lines?|B|bytes|points?)|"
                         rf"{NUMBER}\s*/\s*{NUMBER}(?:\s*/\s*{NUMBER}){{0,2}})\b", re.I)
LINKED_REQUIRED = re.compile(
    r"\b(?:linked[- ]+\s*(?:`?tools/diff\.py`?\s+)?(?:comparisons?|lines?|figures?|measurements?|verdicts?|diffs?|match)\b"
    r"|(?:comparisons?|figures?|measurements?|verdicts?)\s+(?:must|will)\s+(?:use|be)\s+linked\b)", re.I)
UNLINKED = re.compile(r"\b(?:unlinked|by[- ]name|name[- ]only|non[- ]linked)\b", re.I)
LINKED = re.compile(r"\blinked\b", re.I)
LINKED_RESULT = re.compile(r"\blinked\b\s*(?:`?tools/diff\.py`?\s*)?:?\s*`?", re.I)
DIFF_VERDICT = re.compile(r"diff: (\w+) \(([a-z0-9_]+)/[^()]+\)(?: at -G\d+)?(?: \([^()]+\))*:\s*(.+)", re.I)
DURATION = rf"({NUMBER})[\s-]*(seconds?|secs?|s|minutes?|mins?|m|hours?|hrs?|h)\b"
DURATION_VALUE = re.compile(DURATION, re.I)
UPPER_BOUND = re.compile(
    rf"(?:≤|<=|at most\s+|(?:maximum|max|up to|no more than)\s*:?\s*)\s*{DURATION}"
    rf"|{DURATION}\s+(?:(?:farm|job|queue|client)\s+)?(?:limit|cap|deadline)\b", re.I)
HARD_ROW = re.compile(r"\[[^\]]+\]\((?:\.\./)?(docs/(?:hard/)?hard-[\w.-]+\.md)#L([1-9]\d{0,7})\)")
HARD_PATH = re.compile(r"docs/(?:hard/)?hard-[\w.-]+\.md\b")
SYMBOL = re.compile(r"^(\w+)\s*=\s*(0x[0-9a-fA-F]+);\s*//.*\btype:func\b", re.M)
DEFAULT_NAME = re.compile(r"func_([0-9a-fA-F]{8})")
HEADING = re.compile(r"^#{1,6}\s+(.*)$")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})(.*)$")
JOB_COLUMNS = {"id", "job", "job id", "farm job", "farm job id"}


def visible_lines(lines):
    """Number Markdown lines while masking fenced blocks."""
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
        yield number, line


def section(lines, title):
    """Return the heading line and numbered lines below it, masking fenced blocks."""
    visible = [(number, line.strip()) for number, line in visible_lines(lines)]
    headings = [(number, match[1].strip()) for number, line in visible if (match := HEADING.fullmatch(line))]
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


def hard_row(match, names, read_at):
    if not read_at:
        return [], []
    lines = [line.strip() for _, line in visible_lines((read_at(match[1]) or "").splitlines())]
    index = int(match[2]) - 1
    if index >= len(lines) or not any(re.search(rf"\b{re.escape(name.split(':')[1])}\b", lines[index]) for name in names):
        return [], []
    header = index
    while header > 0 and cells(lines[header - 1]):
        header -= 1
    columns = cells(lines[index])
    labels = cells(lines[header]) if header < index else []
    return columns, labels


def figure(text):
    return bool(MEASUREMENT.fullmatch(text) or re.fullmatch(
        rf"(?:{NUMBER}|no) differing lines?(?:, size {NUMBER} vs {NUMBER} bytes)? \(score {NUMBER}\)", text, re.I))


def compare_evidence(text, names, read_at):
    """Return whether a citation is measured and whether it records a linked mode."""
    if citation := HARD_ROW.fullmatch(text):
        columns, labels = hard_row(citation, names, read_at)
        for index, cell in enumerate(columns):
            if any(compare_evidence(part.strip(), names, None)[1] for part in cell.split("<br>")):
                return True, True
            if UNLINKED.search(cell):
                continue
            if index < len(labels) and LINKED.search(labels[index]) and not UNLINKED.search(labels[index]):
                if figure(cell.strip(" *`")) or (re.search(r"\bscore\b", labels[index], re.I)
                                                and re.fullmatch(NUMBER, cell.strip(" *`"))):
                    return True, True
            if any(MEASUREMENT.match(cell, mode.end()) for mode in LINKED_RESULT.finditer(cell)):
                return True, True
        return any(MEASUREMENT.search(cell) for cell in columns), False
    text = text.strip("`")
    if verdict := DIFF_VERDICT.fullmatch(text):
        measured = f"{verdict[2]}:{verdict[1]}" in names and figure(verdict[3])
        return measured, measured and not UNLINKED.search(text)
    form, arrow, result = text.partition("=>")
    result = result.strip() if arrow and form.strip() else text
    measured = figure(LINKED.sub("", result).strip())
    linked = bool(LINKED.search(text) and not UNLINKED.search(text))
    return measured and (bool(arrow) or linked), measured and linked


def seconds(match):
    amount, unit = match.groups()
    return int(amount.replace(",", "")) * {"s": 1, "m": 60, "h": 3600}[unit[0].lower()]


def job_bound(brief):
    bounds = []
    for _, line in visible_lines(brief.splitlines()):
        for clause in re.split(r";|\bthen\b|\.\s", line, flags=re.I):
            if re.search(r"\b(?:farm|permuter|jobs?|queue)\b", clause, re.I):
                clause = re.sub(r"\bhand (?:pass|trial)[^()]*\([^()]*\)", "", clause, flags=re.I)
                for match in UPPER_BOUND.finditer(clause.replace("`", "").replace("*", "")):
                    bounds.append(seconds(DURATION_VALUE.search(match[0])))
    return min(bounds, default=None)


def linked_tiers(brief):
    tiers = set()
    for _, line in visible_lines(brief.splitlines()):
        for clause in re.split(r";|\.\s", line):
            if match := LINKED_REQUIRED.search(clause):
                if re.search(r"\bFAKEMATCH\b", clause[:match.start()], re.I):
                    tiers.add("fakematch")
                elif re.search(r"\bpromot(?:e|ed|ion|ions|ing)\b", clause[:match.start()], re.I):
                    tiers.update(("matching", "fakematch"))
                else:
                    return RESULTS | {"pending"}
    return tiers


def job_records(text):
    """Read Markdown job tables by column name, independent of the section title."""
    records = {}
    header = []
    for line, text in visible_lines(text.splitlines()):
        columns = cells(text.strip())
        if not columns:
            header = []
            continue
        labels = [cell.lower().strip("`") for cell in columns]
        if JOB_COLUMNS.intersection(labels):
            header = labels
            continue
        if len(columns) != len(header):
            continue
        row = {label: value.strip("`") for label, value in zip(header, columns)}
        state = row.get("state") or row.get("status")
        result = next((value for label, value in row.items()
                       if value and re.fullmatch(r"state\s*/\s*outcome|outcome|result(?: at .+)?", label)), None)
        outcome = ", ".join(filter(None, (state, result)))
        if not outcome:
            continue
        deadlines = [f"{value} s" if value.isdecimal() and label.endswith("(s)") else value
                     for label, value in row.items()
                     if re.fullmatch(r"(?:(?:client|job|queue|farm)\s+)?deadline(?:\s+\(s\))?", label)]
        for label, value in row.items():
            if label in JOB_COLUMNS:
                for job in value.split(","):
                    job = job.strip().strip("`")
                    if re.fullmatch(JOB_ID, job, re.I):
                        records.setdefault(job.lower(), []).append((line, outcome, deadlines))
    return records


def outcome_key(text):
    return " ".join(text.lower().replace("`", "").split())


def check_job(cite, records, bound):
    job, claimed = cite["id"].lower(), cite["outcome"]
    if job not in records:
        return f"farm job {job}: no job record (give a job ID and outcome in a job table)"
    if not claimed:
        return f"farm job {job}: cite its outcome as 'farm job {job} => OUTCOME'"
    for source, line, outcome, deadlines in records[job]:
        location = f"{source}:{line}"
        if outcome_key(claimed) != outcome_key(outcome):
            return f"farm job {job}: cited outcome {claimed!r} differs from {outcome!r} at {location}"
        if bound is not None:
            durations = [DURATION_VALUE.fullmatch(deadline) for deadline in deadlines]
            if not durations or not all(durations):
                return f"farm job {job}: missing or invalid deadline at {location} (brief limit {bound} s)"
            if (longest := max(map(seconds, durations))) > bound:
                return f"farm job {job}: deadline {longest} s at {location} exceeds brief limit {bound} s"
    return None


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


def compare_totals(summary, counts, byte_totals, unknown, heading, source=""):
    totals = {}
    findings = []
    for line, text in summary:
        if match := TOTAL.fullmatch(text.strip()):
            tier, count, size = match.groups()
            tier = tier.lower()
            if tier in totals:
                findings.append(("P4", heading if source else line, f"{source}duplicate {tier.upper()} subtotal"))
            totals[tier] = (line, int(count.replace(",", "")), int(size.replace(",", "")))
    for tier in sorted(RESULTS | {"pending"}):
        size = byte_totals[tier]
        total = totals.get(tier)
        if total is None and not source:
            findings.append(("P4", heading, f"missing {tier.upper()} subtotal: use '{tier.upper()}: N functions, N B' in the summary"))
        elif total and (total[1] != counts[tier] or (tier not in unknown and total[2] != size)):
            line = heading if source else total[0]
            findings.append(("P4", line, f"{source}{tier.upper()} subtotal says {total[1]} functions, {total[2]} B; "
                             f"rows sum to {counts[tier]} functions, {size} B"))
    return findings


def check_totals(summary, hard_logs, rows, tree, heading, read_at, read_base, summary_lines):
    counts = Counter(rows.values())
    findings = []
    try:
        sizes = build_sizes(tree, rows, read_at, read_base) if tree and rows else {}
    except (ImportError, OSError, ValueError, SystemExit) as error:
        return findings + [("P5", heading, f"cannot read expected function sizes ({error}); run make expected in the lane")]
    missing = rows.keys() - sizes.keys()
    if missing:
        findings.append(("P5", heading, f"expected build has no function size for {', '.join(sorted(missing))}"))
    byte_totals = Counter()
    for name, tier in rows.items():
        byte_totals[tier] += sizes.get(name, 0)
    unknown = {rows[name] for name in missing}
    findings.extend(compare_totals(summary, counts, byte_totals, unknown, heading))
    for path, body in hard_logs.items():
        lines = [line for _, line in visible_lines(body.splitlines())]
        findings.extend(compare_totals(summary_lines(lines), counts, byte_totals, unknown, heading, f"{path}: "))
    return findings


def check_report(report, brief, summary_lines, tree, read_at, read_base, changed=()):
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
    hard_logs = {}
    records = {}
    linked_required = set()
    bound = None
    if has_evidence:
        linked_required = linked_tiers(brief)
        bound = job_bound(brief)
        task_logs = {path for path in changed if HARD_PATH.fullmatch(path)}
        cited_logs = {path for _, line in visible_lines(report_lines) for path in HARD_PATH.findall(line)}
        logs = {path: read_at(path) or "" for path in sorted(task_logs | cited_logs)} if read_at else {}
        hard_logs = {path: logs[path] for path in logs if path in task_logs or re.search(
            rf"^#.*\b{re.escape(Path(path).stem.removeprefix('hard-'))}\b", report, re.M)}
        for source, body in {"report": report, **logs}.items():
            for job, rows in job_records(body).items():
                records.setdefault(job, []).extend((source, line, outcome, deadline) for line, outcome, deadline in rows)
        renamed = aliases(pool, read_at, read_base) if read_at else {}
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
            if has_evidence and result != "excluded":
                names = {name, renamed.get(name, name)}
                measured = linked = False
                for item in citation.split("<br>"):
                    item = item.strip()
                    job_citations = [item]
                    if hard := HARD_ROW.fullmatch(item):
                        columns, _ = hard_row(hard, names, logs.get)
                        job_citations = [part.strip() for cell in columns
                                         for part in cell.split("<br>")]
                    for job_citation in job_citations:
                        if job := FARM.fullmatch(job_citation):
                            measured = True
                            if message := check_job(job, records, bound):
                                findings.append(("P7", number, f"{name}: {message}"))
                    has_figure, is_linked = compare_evidence(item, names, logs.get)
                    measured |= has_figure
                    linked |= is_linked
                if not measured:
                    findings.append(("P2", number, f"{name}: cite a measured form and result, a hard-log row, or a farm job in Evidence"))
                if result in linked_required and not linked:
                    findings.append(("P6", number, f"{name}: brief requires a linked comparison; cite a linked figure or linked diff.py verdict"))
    except ValueError as error:
        findings.append(("P1", report_line, str(error)))

    if not blocked:
        findings.extend(("P1", report_line, f"{name}: missing disposition") for name in sorted(pool - seen.keys()))
    if has_evidence and not findings:
        findings.extend(check_totals(summary_lines(report_lines), hard_logs, seen, tree, report_line, read_at, read_base, summary_lines))
    return findings
