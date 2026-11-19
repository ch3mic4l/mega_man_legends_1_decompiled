#!/usr/bin/env python3
"""Report lint: what reviews kept finding by reading in a coder's report, checked against the tree and the brief instead.

  .venv/bin/python tools/reportlint.py REPORT [--brief BRIEF] [--tree DIR]

REPORT is the task's report (`.team/<task>-report.md`); the tree is the worktree it lies in unless --tree names one. One line per
finding, `reportlint: [RULE] REPORT:LINE: what and the fix`, then a summary; exit 0 clean, 1 findings, 2 usage.

  [S1] status line      The last line is exactly `STATUS: DONE` or `STATUS: BLOCKED`.
  [T1] tested revision  A line `Tested: <sha> (...)` whose sha is the tree's HEAD. A sha that is an ancestor of HEAD gets the commits made
                        after it listed: what was tested is not what is handed in.
  [R1] release evidence Every `.../release-check/<run>/results.json` the report cites must exist, record the tested revision as its
                        `revision`, list no uncommitted files (`dirty`, written by tools/pc/release_check.py since 2026-11-15) and hold
                        the count the report claims beside "release check". The file must have release_check.py's shape: a JSON
                        object, a `revision` sha, a nonempty `results` list of objects; an empty run, JSON `null` or another shape
                        is a named finding, never a pass or a crash (m7-retrolint4fix2 review, finding 1). A report that claims a release check and cites no
                        results.json is a finding too. (Ten reviews in five days: segroute28, 50, 59, 88, 90; pcplay38, 43, 46, 49, 58.)
  [C1] checks named     With --brief: every command in backticks on the brief's `Checks:` and `Also:` lines appears in the report
                        (segroute7, segroute82 and rul111b reviews: a required check with no result line).
  [D1] done or not      `STATUS: DONE` while the summary says something was not done, reached, cleared, won or attempted: inside the
                        time box, more work; after it, the item named as not done with its best result and lever (BLOCKED, which
                        fails the task and dispatches no review, only when the task cannot go on). With --brief and
                        start/end times in the report, it says how much of the brief's time box was used. This one is a prompt to look,
                        not a proof (pcplay13, 14, 44, 50, 51, 52, 62; segroute50, 54, 58, 59 reviews).

  [T2] review range tip  The report's review range (`BASE..TIP` on its first line that says "review range", as tools/routelint.py
                        [R1] reads it) must end at the tree's HEAD, the revision handed in (pcplay68 review: lints and evidence of
                        an earlier revision than the tip under review).
  [V1] evidence         Each `Evidence: PATH [passes A-B]: CLAIM ...` line (tools/evidence.py: life, hits, loadout, counts against a
                        retained probe log) in the report, and in every doc and press file the review range changed, read as
                        committed at HEAD, must agree with the log it names (segroute102 review: "phase 1's only hit" where the log
                        has two; segroute100: attack 5 declared, the fight log holds attack 3). Prose is not read.

  [N1] totals            A total next to a table is what the table's rows sum to (tools/tablesum.py: a bold `all`/`total` row, a total
                        line beside a table, `rows (5, 7, 8) ... N functions, M B` against a `#` table, and a summary count against
                        the function inventory under a heading with those words), in the report and in every doc the review range
                        changed (m7-bytepair1 r1: rollups that no longer summed; m7-retry33a r1: 20 / 11 / 10 against tables of 19 / 12 / 9).

  [P1] retry pool        With a Retry pool section in the brief, reconcile its explicit function IDs and allowed exclusion reasons
                        with the report's Retry dispositions table (tools/retrypool.py).

Tests: tests/test_reportlint.py. The coder runs it last, before the STATUS line stays; reviewers take its output as findings.

The first output line says: "advisory: no finding is not proof; the reviewer and the gate decide".
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import evidence  # noqa: E402
import retrypool  # noqa: E402
import tablesum  # noqa: E402
from routelint import report_range  # noqa: E402

ADVISORY = "advisory: no finding is not proof; the reviewer and the gate decide"     # the first output line (m7-retrolint4fix3 brief)

STATUS_RE = re.compile(r"^STATUS: (DONE|BLOCKED)$")
TESTED_RE = re.compile(r"^Tested:\s*`?([0-9a-f]{7,40})`?\b")
RESULTS_RE = re.compile(r"([\w./~-]*release-check/[\w.-]+)(?:/results\.json)?")
COUNT_RE = re.compile(r"release[- ]check[^\n]{0,60}?\b(\d+)/(\d+)\b", re.I)
UNDONE_RE = re.compile(r"\b(?:not|never|nothing) (?:\w+ ){0,2}?(?:done|reached|cleared|won|attempted|achieved|earned|destroyed|finished|completed|played)\b"
                       r"|\bunfinished\b|\bno attempt\b|\bnot attempted\b|\bnothing new\b", re.I)
TIME_RE = re.compile(r"\b([01]?\d|2[0-3]):([0-5]\d)\b")
RANGE_IN_RE = re.compile(r"[0-9A-Za-z_./^~-]+\.\.[0-9A-Za-z_./^~-]+")
BOX_RE = re.compile(r"\*\*Time box:\*\*\s*(\d+(?:\.\d+)?)\s*h", re.I)


def git(tree, *args):
    try:
        r = subprocess.run(["git", *args], cwd=tree, capture_output=True)
    except OSError:                                    # no such tree
        return None
    return r.stdout.decode("utf-8", errors="replace").strip() if r.returncode == 0 else None


def show_strict(tree, rev_path):
    """(text, None) of `git show REV:PATH`, or (None, reason) when git cannot show it or it is not UTF-8 (the caller lists only
    paths the revision holds, so a failed lookup is a read failure, never a deletion)."""
    try:
        r = subprocess.run(["git", "show", rev_path], cwd=tree, capture_output=True)
    except OSError as e:
        return None, e.strerror or str(e)
    if r.returncode:
        return None, r.stderr.decode("utf-8", errors="replace").strip() or "git show failed"
    try:
        return r.stdout.decode("utf-8"), None
    except UnicodeDecodeError as e:
        return None, f"not UTF-8: {e.reason} at byte {e.start}"


def _sha(v):
    return isinstance(v, str) and re.fullmatch(r"[0-9a-f]{7,40}", v) is not None


def _rows(v):
    return isinstance(v, list) and len(v) > 0


def _id(v):
    return isinstance(v, str) and v.strip() != ""


def _dirty(v):
    return v is None or (isinstance(v, list) and all(isinstance(x, str) and x for x in v))


# The accepted shape of a release check's results.json, written once (tools/pc/release_check.py writes it; m7-retrolint4fix3 review,
# finding 1): (field, required, test, what it must be). A run row must name its milestone and say whether it passed: `[{}]` is no
# result. Optional fields are checked only when present; `dirty` null is a packed run (release_check.py dirty()).
RESULTS_FIELDS = (
    ("revision", True, _sha, "a commit sha"),
    ("results", True, _rows, "a nonempty list (an empty run proves nothing)"),
    ("dirty", False, _dirty, "null or a list of path strings"),
)
ROW_FIELDS = (
    ("id", True, _id, "a nonempty milestone id"),
    ("pass", True, lambda v: isinstance(v, bool), "true or false"),
)


def _fields(obj, table, where):
    for name, required, ok, what in table:
        if name not in obj:
            if required:
                return f"{where}`{name}` is missing: it must be {what}"
        elif not ok(obj[name]):
            return f"{where}`{name}` is {obj[name]!r:.60}, not {what}"
    return None


def results_schema(res):
    """None when a release check's results.json has the shape RESULTS_FIELDS and ROW_FIELDS accept, else what is wrong (never an
    exception: every field is type-checked before a caller formats it)."""
    if not isinstance(res, dict):
        return f"a JSON {type(res).__name__}, not an object"
    bad = _fields(res, RESULTS_FIELDS, "")
    if bad:
        return bad
    for i, row in enumerate(res["results"]):
        if not isinstance(row, dict):
            return f"`results[{i}]` is a JSON {type(row).__name__}, not an object"
        bad = _fields(row, ROW_FIELDS, f"`results[{i}]`: ")
        if bad:
            return bad
    return None


def changed_names(tree, base, tip, at):
    """([paths], None) the range BASE..TIP changed that the revision AT still holds, NUL-delimited (`-z`: a name with a space or
    non-ASCII bytes is one unquoted path; m7-retrolint4fix2 review, finding 3), or ([], reason). A path AT does not hold was
    deleted: it is left out by the revision tree, never by a failed read."""
    out = []
    for args in (["diff", "-z", "--name-only", base, tip], ["ls-tree", "-r", "-z", "--name-only", "--full-tree", at]):
        try:
            r = subprocess.run(["git", *args], cwd=tree, capture_output=True)
        except OSError as e:
            return [], e.strerror or str(e)
        if r.returncode:
            return [], r.stderr.decode("utf-8", errors="replace").strip() or f"git {args[0]} failed"
        try:
            out.append([n for n in r.stdout.decode("utf-8").split("\0") if n])
        except UnicodeDecodeError as e:
            return [], f"a path is not UTF-8 ({e.reason} at byte {e.start})"
    held = set(out[1])
    return [n for n in out[0] if n in held], None


def find_tree(report):
    for d in Path(report).resolve().parents:
        if (d / ".git").exists():
            return d
    return None


def summary_lines(lines):
    """[(line number, text)] of the summary: under a `Summary` heading up to the next heading, else the first 8 non-empty lines."""
    start = next((i for i, x in enumerate(lines) if re.match(r"#+\s*Summary\b", x)), None)
    if start is None:
        return [(i + 1, x) for i, x in enumerate(lines) if x.strip() and not x.startswith("#")][:8]
    out = []
    for i in range(start + 1, len(lines)):
        if lines[i].startswith("#"):
            break
        if lines[i].strip():
            out.append((i + 1, lines[i]))
    return out


def brief_checks(brief_text):
    """The commands in backticks on the brief's `Checks:` and `Also:` lines, each as the words a report line must hold."""
    out = []
    for line in brief_text.splitlines():
        if not re.match(r"(Checks|Also):", line):
            continue
        for cmd in re.findall(r"`([^`]+)`", line):
            words = [w for w in cmd.split() if w not in (".venv/bin/python", "python3", "-m", "-q", "nice") and not w.startswith("--range")]
            words = [w for w in words if not re.fullmatch(r"BASE|HEAD|TIP|\.\.\.|[A-Z_]+", w)]
            if words and re.search(r"[a-z]", words[0]):
                key = words[:2] if words[0] in ("make", "git") else [Path(words[0]).name]      # a script is known by its file name
                out.append((cmd, key))
    return out


def elapsed_hours(lines):
    """Hours between the first two clock times of the `Times` section (or of the first 12 lines); None when there are not two."""
    start = next((i for i, x in enumerate(lines) if re.match(r"#+\s*Times?\b", x)), None)
    span = lines[start:start + 6] if start is not None else lines[:12]
    found = [int(h) * 60 + int(m) for h, m in TIME_RE.findall("\n".join(span))]
    return ((found[1] - found[0]) % (24 * 60)) / 60 if len(found) >= 2 else None


def lint(report_path, brief_path=None, tree=None):
    """-> [(rule, line number, text)]."""
    text = Path(report_path).read_text(errors="replace")
    lines = text.splitlines()
    out = [("N1", n, x) for n, x in tablesum.check(text, summary=True, summary_rows=summary_lines(lines))]
    body = [(i + 1, x) for i, x in enumerate(lines) if x.strip()]
    status = STATUS_RE.match(body[-1][1]) if body else None
    if not status:
        out.append(("S1", body[-1][0] if body else 1, "the last line is not exactly `STATUS: DONE` or `STATUS: BLOCKED`"))
    tested = [(i + 1, m.group(1)) for i, x in enumerate(lines) if (m := TESTED_RE.match(x))]
    head = git(tree, "rev-parse", "HEAD") if tree else None
    full = None
    if not tested:
        out.append(("T1", len(lines) or 1, "no line `Tested: <full sha of HEAD> (...)`"))
    elif tree:
        line, sha = tested[-1]
        full = git(tree, "rev-parse", "--verify", "--quiet", sha + "^{commit}")
        if full is None:
            out.append(("T1", line, f"`Tested: {sha}` names no commit of {tree}"))
        elif head and full != head:
            later = (git(tree, "log", "--oneline", f"{full}..{head}") or "").splitlines()
            what = f"{len(later)} commit(s) follow it ({'; '.join(x[:70] for x in later[:3])}{'; ...' if len(later) > 3 else ''})" if later \
                else "it is not an ancestor of HEAD"
            out.append(("T1", line, f"`Tested: {sha}` is not the tree's HEAD {head[:9]}: {what}. Run the checks on the tip and name it"))
    cited = {}
    for i, x in enumerate(lines, 1):
        for m in RESULTS_RE.finditer(x):
            cited.setdefault(m.group(1).rstrip("/."), i)
    claims = [(i, int(m.group(1)), int(m.group(2))) for i, x in enumerate(lines, 1) for m in COUNT_RE.finditer(x)]
    if claims and not cited:
        out.append(("R1", claims[0][0], f"a release check ({claims[0][1]}/{claims[0][2]}) is claimed and no `.../release-check/<run>/results.json` is cited: "
                    "name the run, so the revision it records can be read"))
    for run, line in cited.items():
        if not tree:
            break
        path = (Path(run).expanduser() if run.startswith(("/", "~")) else Path(tree) / run) / "results.json"
        try:
            res = json.loads(path.read_bytes().decode("utf-8"))
        except (OSError, ValueError):
            out.append(("R1", line, f"{run}/results.json is not there (or not readable UTF-8 JSON): the cited evidence must be kept"))
            continue
        bad = results_schema(res)
        if bad:
            out.append(("R1", line, f"{run}/results.json is malformed ({bad}): it proves no release run; cite a complete run"))
            continue
        rev, n = res["revision"], len(res["results"])
        if full and rev != full:
            between = (git(tree, "diff", "--name-only", rev, full) or "").splitlines() if rev else []
            out.append(("R1", line, f"{run}/results.json records revision {rev[:9] or '?'}, not the tested {full[:9]}"
                        + (f" ({len(between)} file(s) differ: {', '.join(between[:4])}{', ...' if len(between) > 4 else ''})" if between else "")
                        + ": run the release check on the committed tip, or say exactly which revision this run proves"))
        if res.get("dirty"):
            d = res["dirty"]
            out.append(("R1", line, f"{run}/results.json was made with uncommitted changes ({', '.join(d[:4])}{', ...' if len(d) > 4 else ''}): "
                        "it is evidence for no commit; commit, then run again"))
        for cl, a, b in claims:
            if b != n and abs(cl - line) <= 3:
                out.append(("R1", cl, f"the report says {a}/{b}, {run}/results.json holds {n} results"))
    logs = {}
    if tree:
        out += [("V1", n, x) for n, x in evidence.check(text, tree, logs)]
    rng = report_range(text)
    if tree and rng:
        rline = next(i for i, x in enumerate(lines, 1) if re.search(r"review range", x, re.I) and RANGE_IN_RE.search(x.replace("`", " ")))
        rbase = git(tree, "rev-parse", "--verify", "--quiet", rng[0] + "^{commit}")
        rtip = git(tree, "rev-parse", "--verify", "--quiet", rng[1] + "^{commit}")
        if rtip and head and rtip != head:
            out.append(("T2", rline, f"the review range ends at {rng[1]} ({rtip[:9]}), the tree's HEAD is {head[:9]}: name the tip handed in, "
                        "and run the lints over that whole range"))
        if rbase and rtip:
            at = head or rtip
            changed, why = changed_names(tree, rbase, rtip, at)
            if why:
                out.append(("V1", rline, f"cannot list the files {rng[0]}..{rng[1]} changed ({why}): their evidence claims are unchecked"))
            for f in changed:
                if not (f.startswith("docs/") or f.endswith(".press")):
                    continue
                body_at, bad = show_strict(tree, f"{at}:{f}")
                if bad:
                    out.append(("V1", rline, f"{f}: cannot read it at {(head or rtip)[:9]} ({bad}): its evidence claims are unchecked"))
                if body_at:
                    out += [("V1", rline, f"{f}:{n}: {x}") for n, x in evidence.check(body_at, tree, logs)]
                    if f.endswith(".md"):
                        out += [("N1", rline, f"{f}:{n}: {x}") for n, x in tablesum.check(body_at)]
    brief = Path(brief_path).read_text(errors="replace") if brief_path else ""
    out += [("P1", n, message) for n, message in retrypool.check(text, brief)]
    if brief_path:
        low = text.lower()
        for cmd, words in brief_checks(brief):
            if not all(w.lower() in low for w in words):
                out.append(("C1", len(lines) or 1, f"the brief's checks name `{cmd}`; the report has no line for it (run it and give its result, or say why not)"))
        if status and status.group(1) == "DONE":
            box, used = BOX_RE.search(brief), elapsed_hours(lines)
            for line, x in summary_lines(lines):
                m = UNDONE_RE.search(x)
                if m:
                    left = f"; {used:.1f} h of the brief's {box.group(1)} h time box were used" if box and used is not None and used < float(box.group(1)) - 0.3 else ""
                    out.append(("D1", line, f'`STATUS: DONE`, but the summary says "{x.strip()[:110]}"{left}. Inside the time box, keep going; '
                                "after it, name the item as not done with its best result and lever (BLOCKED only if the task cannot go on)"))
                    break
    elif status and status.group(1) == "DONE":
        for line, x in summary_lines(lines):
            if UNDONE_RE.search(x):
                out.append(("D1", line, f'`STATUS: DONE`, but the summary says "{x.strip()[:110]}". Check the item is named as not done, '
                            "with its best result and lever (BLOCKED only if the task cannot go on)"))
                break
    return sorted(out, key=lambda f: (f[1], f[0]))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], epilog=ADVISORY)
    ap.add_argument("report")
    ap.add_argument("--brief")
    ap.add_argument("--tree", help="the worktree the report speaks of (default: the one the report lies in)")
    a = ap.parse_args(argv)
    print(f"reportlint: {ADVISORY}")
    for p in (a.report, a.brief):
        if p and not Path(p).is_file():
            print(f"reportlint: no such file: {p}", file=sys.stderr)
            return 2
    tree = Path(a.tree) if a.tree else find_tree(a.report)
    if tree is None or git(tree, "rev-parse", "HEAD") is None:
        print(f"reportlint: no git tree for {a.report} (give --tree DIR)", file=sys.stderr)
        return 2
    found = lint(a.report, a.brief, tree)
    for rule, line, text in found:
        print(f"reportlint: [{rule}] {a.report}:{line}: {text}")
    print(f"reportlint: {len(found)} finding{'s' if len(found) != 1 else ''}")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
