"""Evidence in pipe tables. Readers are supplied by reportlint, never by report text."""
import ast
import re

MATRIX = "Contract matrix"
SITUATIONS = "Situations"
JOB = re.compile(r"(?<![\w-])\d{6}-\d{6}-[0-9a-f]{6}(?![\w-])")
QUOTE = re.compile(r'"([^"]+)"|“([^”]+)”|`([^`]+)`|(?<!\w)\x27([^\x27]+)\x27')
FILE = r"(?<![\w./~-])([\w./~-]+"
TEST = re.compile(FILE + r"\.py)::(\w+(?:::\w+)*)(?![\w:])")
LINE = re.compile(FILE + r"):(\d+)\b")
IMAGE = re.compile(FILE + r"\.(?:png|jpe?g|webp|gif|bmp|ppm))\b", re.I)


def visible(lines):
    fence = None
    for n, line in enumerate(lines, 1):
        marker = re.match(r"^\s*(`{3,}|~{3,})", line)
        if fence:
            if line.strip().rstrip(fence[0]) == "" and len(line.strip()) >= len(fence):
                fence = None
        elif marker:
            fence = marker[1]
        else:
            yield n, line.strip().strip("*")


def required(brief):
    text = "\n".join(x for _, x in visible(brief.splitlines())
                     if not x.startswith("Where the brief above says the situations table"))
    for kind, title in ((MATRIX, MATRIX), (SITUATIONS, "situations table")):
        if re.search(r"^(?:#{1,6}\s+)?\**" + title + r"(?=\s*($|[:(*—-]))", text, re.I | re.M) and not re.search(
                r"\b" + title + r"\s+(?:does not apply|doesn't apply|is (?:not applicable|not required|replaced by)|N/A)\b",
                text.replace("`", "").replace("*", ""), re.I):
            yield kind


def tables(lines, wanted):
    """Recognize a header and delimiter row, with optional outer pipes."""
    section = None
    previous = None
    active = False
    header = []
    for n, line in visible(lines):
        heading = re.match(r"^(?:#{1,6}\s+)?(Contract matrix|Situations?\b(?: table)?)\s*(?:$|[:(—-])", line, re.I)
        if line.startswith("#"):
            heading = re.match(r"^#{1,6}\s+\**(Contract matrix|Situations?)\b", line, re.I)
        if heading or line.startswith("#"):
            section = (MATRIX if heading[1].lower().startswith("contract") else SITUATIONS) if heading else None
            active = False
            previous = None
        elif "|" not in line:
            previous = None
            active = False
        elif section in wanted:
            cells = re.split(r"(?<!\\)\|", line.strip("|"))
            if all(re.fullmatch(r"\s*:?-+:?\s*", x) for x in cells):
                active = previous == n - 1
                index = next((i for i, cell in enumerate(header) if cell.lower() in
                              ("result", "status", "verdict", "run / read")), None) if active else None
            elif active:
                yield section, n, [x.strip() for x in cells], index
            else:
                header = [x.strip(" *`") for x in cells]
            previous = n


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


def log_proof(row, situation, job, log):
    ids = JOB.findall(row)
    quotes = []
    for match in QUOTE.finditer(row):
        value = match[0][1:-1].strip()
        if len(value) >= 12 and not JOB.fullmatch(value):
            quotes.append(value)
    if not ids or not quotes:
        return "missing job and quoted log evidence (12+ characters)", None
    if situation and len(set(quotes)) < 2 and not re.search(
            r"\b(enter\w*|open\w*|start\w*|in)\b.*\b(left|leav\w*|exit\w*|clos\w*|end\w*|out|return\w*)\b",
            quotes[0], re.I):
        return "show entry and exit in two quotes or one combined line", None
    logs = []
    unavailable = []
    for jid in dict.fromkeys(ids):
        record = job(jid)
        if record is None:
            unavailable.append(f"{jid} status unavailable")
            continue
        if (not isinstance(record, dict) or record.get("id") != jid or record.get("state") not in ("done", "failed")
                or type(record.get("exit")) is not int):
            return f"{jid} missing or unfinished job record", None
        output = log(jid)
        if not output or not output.strip():
            unavailable.append(f"{jid} unreadable, empty or pruned log")
        else:
            logs.append((jid, output.splitlines()))
    for jid, lines in logs:
        if not any(q in line for q in quotes for line in lines):
            return f"{jid} quoted line absent from log", None
    if unavailable:
        return None, ", ".join(unavailable)
    if not all(any(q in line for _, lines in logs for line in lines) for q in quotes):
        return f"{', '.join(ids)} quoted line absent from log", None
    return None, None


def check(lines, brief, source, picture, job, log):
    """Return (line, problem) pairs, unchecked pairs, and number of verified rows."""
    wanted = set(required(brief or ""))
    issues, gaps = [], []
    verified = 0
    seen = set()
    for kind, n, cells, index in tables(lines, wanted):
        seen.add(kind)
        row = " | ".join(cells)
        # Prefer a dedicated result cell over words in the description.
        status = " ".join(cells[1:]) if index is None else " ".join(cells[index:index+1])
        # A READ or NOT RUN clause must never hide a positive claim later in the cell.
        status = QUOTE.sub(lambda m: m[0][1:-1] if m[0].startswith("`") else "", status)
        # A negative sentence in the explanation is not another result.
        status = re.sub(r"\b[Nn]o (?:\w+ ){0,4}run(?=[.,;]|$)", "", status)
        claims = re.findall(r"\b(NOT RUN|PASS|RUN|READ)\b", status, re.I)
        if not claims:
            issues.append((n, f"{kind}: missing or unknown result"))
            continue
        result = min(map(str.upper, claims), key=("RUN", "PASS", "READ", "NOT RUN").index)
        if result == "NOT RUN":
            if not re.search(r"\w", re.sub(r"\bNOT RUN\b", "", " ".join(cells[1:]), flags=re.I)):
                issues.append((n, "NOT RUN needs a reason"))
            continue
        error = gap = None
        if result == "READ":
            refs = LINE.findall(row)
            if not refs or any(len(num) > 10 or not (1 <= int(num) <= len((source(path) or "").splitlines()))
                               for path, num in refs):
                error = "READ needs an existing file:line at Tested"
        elif JOB.search(row):
            error, gap = log_proof(row, kind == SITUATIONS, job, log)
        elif kind == SITUATIONS:
            error = "situation needs a job with entry and exit quotes"
        elif tests := TEST.findall(row):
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
    for kind in sorted(wanted - seen):
        if kind == SITUATIONS and "SITUATIONS TABLE (required for a task that changes" in brief and not any(
                re.match(r"^(?:#+\s+)?Situations?\b", line, re.I) for _, line in visible(lines)):
            # The shared conditional boilerplate alone cannot establish a player-visible change.
            gaps.append((1, "conditional situations table absent; reviewer must check applicability"))
        else:
            issues.append((1, f"{kind}: missing table or empty body"))
    return issues, gaps, verified
