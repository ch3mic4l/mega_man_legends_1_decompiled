"""Evidence in pipe tables. Readers are supplied by reportlint, never by report text."""
import ast
import json
import math
from pathlib import Path
import re

MATRIX = "Contract matrix"
SITUATIONS = "Situations"
SNAPSHOT_FORMAT = 1
SNAPSHOT_STATUSES = ("record", "unknown", "unavailable")
SNAPSHOT_LOG_STATES = ("ok", "empty", "unreadable", "cut", "not_read", "not_final")
MJS_STATES = ("queued", "starting", "running", "done", "failed", "cancelled", "lost")
FINAL_STATES = ("done", "failed")


class SnapshotError(ValueError):
    """Raised when a staged job-facts snapshot is missing, unreadable or malformed."""
JOB = re.compile(r"(?<![\w-])\d{6}-\d{6}-[0-9a-f]{6}(?![\w-])")
SEP = r"[-_\u2010-\u2014\u2212]"
JOB_LIKE = re.compile(
    rf"(?<![\w\u2010-\u2014\u2212-])(?:"
    rf"\d{{4,8}}{SEP}\d{{4,8}}{SEP}[\w\u2010-\u2014\u2212-]*"
    rf"|\d{{6}}{SEP}\d{{6}}(?:[0-9a-fA-F]{{6}}|[a-zA-Z_]\w*)"
    rf")(?![\w\u2010-\u2014\u2212-])"
)
JOB_PAIR = re.compile(rf"(?<![\w\u2010-\u2014\u2212-])\d{{6}}{SEP}\d{{6}}(?![\w\u2010-\u2014\u2212-])")
JOB_BEFORE = re.compile(r"(?:\bmjs\b|\bjobs?(?:_?id)?\b)(?:[\s:=#(`*]*(?:jobs?|ids?))?[\s:=#(`*]*$", re.I)
JOB_AFTER = re.compile(rf"^[\s`*(]*\b(?:mjs|jobs?(?:_?id)?)\b(?![\s:=#(`*]*\d{{4,8}}{SEP})", re.I)
JOB_COL = re.compile(r"\b(?:mjs|jobs?)\b", re.I)
QUOTE = re.compile(r'"([^"]+)"|“([^”]+)”')
CODE = re.compile(r"`[^`]*`")
UNKNOWN_JOB = object()
NO_CLIENT = "no MJS client here"
FILE = r"(?<![\w./~-])([\w./~-]+"
TEST = re.compile(FILE + r"\.py)::(\w+(?:::\w+)*)(?![\w:])")
LINE = re.compile(FILE + r"):(\d+)\b")
IMAGE = re.compile(FILE + r"\.(?:png|jpe?g|webp|gif|bmp|ppm))\b", re.I)


def visible(lines, unclosed=None):
    fence = None
    opened = None
    for n, line in enumerate(lines, 1):
        marker = re.match(r"^\s*(`{3,}|~{3,})", line)
        if fence:
            if line.strip().rstrip(fence[0]) == "" and len(line.strip()) >= len(fence):
                fence = None
                opened = None
        elif marker and not (marker[1][0] == "`" and "`" in line[marker.end():]):
            fence = marker[1]
            opened = n
        else:
            yield n, line.strip().strip("*")
    if fence and unclosed is not None:
        unclosed.append(opened)


def required(brief):
    text = "\n".join(x for _, x in visible(brief.splitlines())
                     if not x.startswith("Where the brief above says the situations table"))
    for kind, title in ((MATRIX, MATRIX), (SITUATIONS, "situations table")):
        if (any(x.startswith("#") and (h := heading(x)) and h[1] == kind for x in text.splitlines()) or
                re.search(r"^(?:#{1,6}\s+)?\**" + title + r"(?=\s*($|[:(*—-]))", text, re.I | re.M)) and not re.search(
                r"\b" + title + r"\s+(?:does not apply|doesn't apply|is (?:not applicable|not required|replaced by)|N/A)\b",
                text.replace("`", "").replace("*", ""), re.I):
            yield kind


def heading(line, wanted=None):
    mark = re.match(r"^(#{1,6})\s+", line)
    title = line[mark.end():] if mark else line
    if not mark and ("|" in title or not re.match(
            r"^(Contract matrix|Situations?(?: table)?)\s*(?:$|[:(—-])", title, re.I)):
        return None
    kind = None
    if re.search(r"\bcontract\s+matrix\b", title, re.I):
        kind = MATRIX
    elif re.search(r"\bsituations?\b", title, re.I):
        kind = SITUATIONS
    if wanted is not None and kind not in wanted:
        if not mark:
            return None
        kind = None
    return len(mark[1]) if mark else 2, kind


def pipe_rows(lines, wanted=None, unclosed=None):
    """Count by structure alone. A delimiter can introduce only a block's first line as header."""
    stack = []
    header = None
    previous = None
    rows = dict(visible(lines, unclosed=unclosed))
    delimiter = re.compile(r"(?=.*\|)\|?\s*:?-+:?\s*(?:\|\s*:?-+:?\s*)*\|?")
    for n, line in rows.items():
        title = heading(line, wanted)
        if "|" not in line:
            if title:
                level, kind = title
                while stack and stack[-1][0] >= level:
                    stack.pop()
                if kind:
                    stack.append(title)
            continue
        start = previous != n - 1
        previous = n
        if start:
            header = None
        section = stack[-1][1] if stack else None
        if delimiter.fullmatch(line):
            continue
        if start and delimiter.fullmatch(rows.get(n + 1, "")):
            header = line
            continue
        yield section, n, line, header


def split_cells(line):
    return [x.strip() for x in re.split(r"(?<!\\)\|", line.removeprefix("|").removesuffix("|"))]


def tables(lines, wanted, unclosed=None):
    """All wanted rows, plus the existing advisory candidates outside recognised sections."""
    if wanted:
        for section, n, line, header in pipe_rows(lines, wanted, unclosed=unclosed):
            if section in wanted or (section is None and (
                    re.search(r"\b(?:RUN|PASS|READ)\b", line, re.I) or
                    (header and split_cells(line)[0].strip(" *`").lower() in
                     ("(a)", "(b)", "(c)", "(d)", "(e)", "(f)")))):
                yield section, n, line, header


def test_exists(source, node):
    try:
        body = ast.parse(source).body
    except (SyntaxError, ValueError):
        return False
    *classes, name = node.split("::")
    for cls in classes:
        body = next((x.body for x in body if isinstance(x, ast.ClassDef) and x.name == cls), [])
    return name.startswith("test") and any(isinstance(x, (ast.FunctionDef, ast.AsyncFunctionDef))
                                           and x.name == name for x in body)


def job_status(row, records, header=None):
    """Validate every citation before considering the row's result or other evidence."""
    for match in JOB_LIKE.finditer(row):
        if not JOB.fullmatch(match[0]):
            return f"{match[0]} malformed job ID", None
    headers = [x.strip(" *`") for x in split_cells(header)] if header else []
    for i, cell in enumerate(split_cells(row)):
        in_job_col = i < len(headers) and bool(JOB_COL.search(headers[i]))
        for match in JOB_PAIR.finditer(cell):
            if in_job_col or JOB_BEFORE.search(cell[:match.start()]) or JOB_AFTER.search(cell[match.end():]):
                return f"{match[0]} malformed job ID", None
    if records is None:
        return None, NO_CLIENT
    evidence = QUOTE.sub("", CODE.sub(" ", row))
    evidence = re.sub(
        r"\b(?:0|zero|none|nothing|no|not|without|never)\s+(?:\w+\s+){0,2}(?:failed|exit\s+\d+)\b",
        "", evidence, flags=re.I)
    unavailable = []
    for jid, record in records.items():
        if record is UNKNOWN_JOB:
            return f"{jid} no such job", None
        if record is None:
            unavailable.append(f"{jid} status unavailable")
            continue
        if (not isinstance(record, dict) or record.get("id") != jid or record.get("state") not in ("done", "failed")
                or type(record.get("exit")) is not int):
            return f"{jid} missing or unfinished job record", None
        if record["state"] != "done" or record["exit"] != 0:
            disclosed = re.search(r"\bfailed\b", evidence, re.I) or (
                record["exit"] != 0 and re.search(rf"\bexit\s+{record['exit']}\b", evidence, re.I))
            if not disclosed:
                return f"{jid} {record['state']} exit {record['exit']} cannot substantiate this result", None
    return None, ", ".join(unavailable) or None


def row_quotes(row):
    """(first_job_match, quotes) extracted from ROW for log proof."""
    plain = CODE.sub(lambda m: " " + " ".join(JOB.findall(m[0])) + " ", row)
    first = JOB.search(plain)
    if not first:
        return None, []
    return first, [m[0][1:-1].strip() for m in QUOTE.finditer(plain, first.end())]


def cited_jobs(lines, brief):
    """{jid: [unique quote strings]} for every job ID rowproof inspects in LINES under BRIEF, in first-seen order."""
    wanted = set(required(brief or ""))
    jobs = {}
    for _, _, row, _ in tables(lines, wanted):
        ids = list(dict.fromkeys(JOB.findall(row)))
        if not ids:
            continue
        _, quotes = row_quotes(row)
        for jid in ids:
            bucket = jobs.setdefault(jid, [])
            for q in quotes:
                if q not in bucket:
                    bucket.append(q)
    return jobs


def validate_snapshot(data):
    """Validate a staged job-facts snapshot dict; raise SnapshotError on any malformed or unlisted state."""
    if not isinstance(data, dict):
        raise SnapshotError("snapshot must be a JSON object")
    fmt = data.get("format")
    if type(fmt) is not int or fmt != SNAPSHOT_FORMAT:
        raise SnapshotError(f"unsupported snapshot format: {fmt!r}")
    captured = data.get("captured_at")
    if type(captured) not in (int, float) or not math.isfinite(captured) or captured <= 0:
        raise SnapshotError(f"invalid captured_at: {captured!r}")
    jobs = data.get("jobs")
    if not isinstance(jobs, dict):
        raise SnapshotError("snapshot jobs must be a JSON object")
    for jid, entry in jobs.items():
        if not isinstance(jid, str) or not JOB.fullmatch(jid):
            raise SnapshotError(f"invalid job ID key: {jid!r}")
        if not isinstance(entry, dict):
            raise SnapshotError(f"{jid}: job entry must be a JSON object")
        st = entry.get("status")
        if st not in SNAPSHOT_STATUSES:
            raise SnapshotError(f"{jid}: unknown snapshot status {st!r}")
        rec = entry.get("record")
        if st == "record":
            if not isinstance(rec, dict) or rec.get("id") != jid:
                raise SnapshotError(f"{jid}: malformed job record")
            if rec.get("state") not in MJS_STATES:
                raise SnapshotError(f"{jid}: unknown MJS state {rec.get('state')!r}")
            ex = rec.get("exit")
            if ex is not None and type(ex) is not int:
                raise SnapshotError(f"{jid}: invalid exit value {ex!r}")
        elif rec is not None:
            raise SnapshotError(f"{jid}: non-null record for status {st!r}")
        log_state = entry.get("log_state")
        if log_state not in SNAPSHOT_LOG_STATES:
            raise SnapshotError(f"{jid}: unknown log_state {log_state!r}")
        log_lines = entry.get("log_lines")
        if not isinstance(log_lines, list) or not all(isinstance(x, str) for x in log_lines):
            raise SnapshotError(f"{jid}: log_lines must be a list of strings")
    return data


def load_snapshot(path):
    """Read and validate a staged job-facts JSON file. Raises SnapshotError on any I/O, JSON or schema failure."""
    p = Path(path)
    try:
        raw = p.read_bytes()
    except OSError as error:
        raise SnapshotError(f"{p}: {error.strerror or error}") from error
    if b"\0" in raw:
        raise SnapshotError(f"{p}: holds a NUL byte")
    try:
        data = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, ValueError) as error:
        raise SnapshotError(f"{p}: invalid UTF-8 JSON ({error})") from error
    return validate_snapshot(data)


def snapshot_readers(snapshot):
    """Return (job_reader, log_reader) callables over a validated SNAPSHOT, using the same interface as live MJS."""
    data = validate_snapshot(snapshot)
    jobs = data["jobs"]

    def read_job(jid):
        entry = jobs.get(jid)
        if entry is None:
            return None
        st = entry["status"]
        if st == "unknown":
            return UNKNOWN_JOB
        if st == "unavailable":
            return None
        return dict(entry["record"])

    def read_log(jid):
        entry = jobs.get(jid)
        if entry is None or entry["log_state"] != "ok":
            return None
        lines = entry["log_lines"]
        # A readable non-empty log with 0 matching lines returns a 1-char sentinel: truthy (so rowproof does not
        # call it unreadable/empty) and shorter than the 12-char quote minimum (so no valid quote can match it).
        return "\n".join(lines) if lines else "."

    return read_job, read_log


def log_proof(row, situation, records, log, status_gap):
    first, quotes = row_quotes(row)
    if not first:
        return "cannot locate job ID for log evidence", None
    logs = []
    unavailable = [status_gap] if status_gap else []
    for jid, record in records.items():
        if record is None:
            continue
        output = log(jid)
        if not output or not output.strip():
            unavailable.append(f"{jid} unreadable, empty or pruned log")
        else:
            logs.append((jid, output.splitlines()))
    if not quotes or any(len(q) < 12 or JOB.fullmatch(q) for q in quotes):
        return "quote log evidence after the job ID (12+ characters)", None
    distinct = {q for q in quotes if not any(q != other and q in other for other in quotes)}
    if situation and len(distinct) < 2 and not re.search(
            r"\b(enter\w*|open\w*|start\w*|in)\b.*\b(left|leav\w*|exit\w*|clos\w*|end\w*|out|return\w*)\b",
            next(iter(distinct)), re.I):
        return "show entry and exit in two quotes or one combined line", None
    missing = [q for q in quotes if not any(q in line for _, lines in logs for line in lines)]
    for jid, lines in logs:
        if not any(q in line for q in quotes for line in lines):
            return f"{jid} quoted line absent from log: {missing or quotes}", None
    if unavailable:
        if missing:
            unavailable.append(f"unmatched quotes: {missing}")
        return None, ", ".join(unavailable)
    if missing:
        return f"{', '.join(records)} quoted line absent from log: {missing}", None
    return None, None


def test_refs(row):
    for match in TEST.finditer(row):
        path, node = match.groups()
        yield path, node
        prefix = node.rpartition("::")[0]
        tail = row[match.end():]
        while extra := re.match(r"`?\s*,\s*`?(test\w*)\b(?![./:])", tail):
            yield path, f"{prefix}::{extra[1]}" if prefix else extra[1]
            tail = tail[extra.end():]


def check(lines, brief, source, picture, job, log, *, absent=None, inventory=None):
    """Return (line, problem) pairs, unchecked pairs, and number of verified rows."""
    wanted = set(required(brief or ""))
    unclosed = []
    rows = tuple(tables(lines, wanted, unclosed=unclosed))
    if inventory is not None:
        inventory.extend(n for _, n, _, _ in rows)
    issues, gaps, verified = sort_rows(rows, source, picture, job, log)
    # Structural diagnostics must not inflate the number of classified rows.
    missing, conditional = (issues, gaps) if absent is None else absent
    classified = len(issues) + len(gaps) + verified
    if classified != len(rows):
        missing.append((1, f"counted {len(rows)} evidence rows but classified {classified}"))
    for line_no in unclosed:
        conditional.append((line_no, "unclosed code fence at end of report"))
    seen = {kind for kind, _, _, header in rows if header}
    for kind in sorted(wanted - seen):
        if kind == SITUATIONS and "SITUATIONS TABLE (required for a task that changes" in brief and not any(
                title and title[1] == kind for _, line in visible(lines) if (title := heading(line))):
            # The shared conditional boilerplate alone cannot establish a player-visible change.
            conditional.append((1, "conditional situations table absent; reviewer must check applicability"))
        else:
            missing.append((1, f"{kind}: missing table or empty body"))
    return issues, gaps, verified


def sort_rows(rows, source, picture, job, log):
    issues, gaps = [], []
    verified = 0
    for kind, n, row, header in rows:
        ids = dict.fromkeys(JOB.findall(row))
        records = None if ids and job is None else {jid: job(jid) for jid in ids}
        error, status_gap = job_status(row, records, header)
        if error:
            issues.append((n, error))
            continue
        if kind is None or not header:
            gaps.append((n, status_gap or "unrecognised evidence row or section"))
            continue
        cells = split_cells(row)
        index = next((i for i, x in enumerate(split_cells(header)) if x.strip(" *`").lower() in
                      ("result", "status", "verdict", "run / read")), None)
        # Prefer a dedicated result cell over words in the description.
        status = " ".join(cells[1:]) if index is None else " ".join(cells[index:index+1])
        # A READ or NOT RUN clause must never hide a positive claim later in the cell.
        status = QUOTE.sub("", status)
        # A negative sentence in the explanation is not another result.
        status = re.sub(r"\b[Nn]o (?:\w+ ){0,4}run(?=[.,;]|$)", "", status)
        claims = re.findall(r"\b(NOT RUN|PASS|RUN|READ)\b", status, re.I)
        if not claims:
            gaps.append((n, f"{kind}: missing or unknown result"))
            continue
        result = min(map(str.upper, claims), key=("RUN", "PASS", "READ", "NOT RUN").index)
        if result == "NOT RUN":
            if not re.search(r"\w", re.sub(r"\bNOT RUN\b", "", " ".join(cells[1:]), flags=re.I)):
                issues.append((n, "NOT RUN needs a reason"))
            else:
                gaps.append((n, "NOT RUN: " + " ".join(cells[1:])))
            continue
        gap = status_gap
        if "PASS" in map(str.upper, claims) and records and any(
                r and (r["state"] != "done" or r["exit"] != 0) for r in records.values()):
            error = "failed job cannot substantiate PASS"
        elif result == "READ":
            refs = LINE.findall(row)
            if not refs or any(len(num) > 10 or not (1 <= int(num) <= len((source(path) or "").splitlines()))
                               for path, num in refs):
                error = "READ needs an existing file:line at Tested"
        elif ids:
            if job is not None:
                error, gap = log_proof(row, kind == SITUATIONS, records, log, status_gap)
        elif kind == SITUATIONS:
            error = "situation needs a job with entry and exit quotes"
        elif tests := list(test_refs(row)):
            if not all(test_exists(source(path) or "", node) for path, node in tests):
                error = "missing test at Tested"
        elif images := IMAGE.findall(row):
            if not all(picture(path) for path in images):
                error = "missing picture file"
        else:
            error = "cite job and quote, file.py::test_name or picture"
        if error:
            issues.append((n, f"{kind}: {error}"))
        elif gap:
            gaps.append((n, gap))
        else:
            verified += 1
    return issues, gaps, verified
