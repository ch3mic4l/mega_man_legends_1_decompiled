#!/usr/bin/env python3
"""Merge preflight: the route lint over the whole range a merge hands in, and the release evidence bound to the tested tip.

  .venv/bin/python tools/mergepreflight.py REPORT [--brief BRIEF] [--tree DIR] [--into REV]

REPORT is the task's report; the tree is the worktree it lies in unless --tree names one, and TIP is that tree's HEAD. The lints
run are **this checkout's** (tools/routelint.py, tools/reportlint.py beside this file), not the tree's: a lane tip whose routelint
predates a rule is still linted with it (segroute96merge review: the tip's routelint had no [F2]; the reviewer's found 14 stale
forge-prose findings). Run it from the newest checkout (the orchestrator's master, or the lane after `git merge master`). One line
per finding, `mergepreflight: [RULE] what`, then a summary; exit 0 clean, 1 findings, 2 usage.

  [M1] lint version      Rules (`[XN]` tags) this checkout's routelint has and the tip's lacks: a note only, since the findings
                         below come from this checkout's lint, but the report's own `routelint` line was run without them.
  [M2] merge range       routelint over `merge-base(INTO, TIP)..TIP` (INTO default `master`): every entry and press file the merge
                         would bring into INTO, not only the task's own `BASE..TIP`; then routelint over the report's review range
                         with `--report` (its [R1] whole-range and [R2] committed-tip rules). Each routelint finding is passed on
                         as `[M2] routelint [RULE] ...`, once (the same finding
                         from both runs, with or without its "imported via" tail, is one). routelint reads the checked-out
                         files, so an uncommitted or untracked change to any file the merge-range lint reads (the manifest, every
                         entry's press files, the range's docs) is an M2 finding: the lint must see the committed tip
                         (m7-retrolint4 review, finding 2). A routelint run that fails (exit 2, or exit 1 with no finding line),
                         or that says a rule was "not checked", is an M2 finding too: no evidence is never a pass (finding 5).
  [M3] release evidence  When the brief's checks (a `Checks:`/`Also:` line and the bullets or lines that continue it) ask for a
                         release check, by phrase or by command (`release check`, `release-check`, `release_check`,
                         `tools/pc/release_check.py`: RELEASE_RE, the one pattern), the report must cite a
                         `release-check/<run>/results.json`; reportlint's [R1] (each cited run records the tested revision, no
                         uncommitted files, the claimed count), [T1] (`Tested:` is HEAD) and [T2] (the review range ends at HEAD)
                         are passed on as `[M3] reportlint [RULE] ...` (pcplay68merge review: release evidence of 160833c93 cited
                         for the tested 24148e406).

Coders of a merge task run it before the report (docs/lane-rules.md, "Before the report"); the full reportlint and routelint runs
still follow. A report, brief or tree that is missing or unreadable exits 2, never 0. Tests: tests/test_mergepreflight.py.
"""
import argparse
import contextlib
import io
import re
import subprocess
import sys
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import reportlint  # noqa: E402
import routelint  # noqa: E402

TAG_RE = re.compile(r"^\s+\[([A-Z]\d+)\]", re.M)
RELEASE_RE = re.compile(r"release[ _-]?check", re.I)          # the phrase and the command (release_check.py) alike
CHECKS_RE = re.compile(r"^\s*(?:[-*]\s*)?\**(Checks|Also)\**\s*:", re.I)


def git(tree, *args):
    r = subprocess.run(["git", *args], cwd=tree, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None


def rule_tags(source):
    doc = re.search(r'"""(.*?)"""', source or "", re.S)
    return set(TAG_RE.findall(doc.group(1))) if doc else set()


def run_routelint(tree, argv):
    """-> ([finding lines], exit code) of this checkout's routelint on `tree`."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
        try:
            rc = routelint.main(argv, root=tree)
        except SystemExit as e:                       # routelint's git() exits on a git error
            print(f"routelint: {e.code}")
            rc = 2
    lines = buf.getvalue().splitlines()
    return [x[len("routelint: "):] for x in lines if x.startswith("routelint: [")], rc, lines


def lint_failed(what, found, rc, raw):
    """An M2 finding when a routelint run gave no verdict: exit 2, exit 1 without a finding, or a rule it did not check."""
    tail = " / ".join(raw[-2:]) or "no output"
    if rc not in (0, 1) or (rc == 1 and not found):
        return [("M2", f"routelint {what} failed (exit {rc}): {tail}")]
    return [("M2", f"routelint {what}: {x[len('routelint: note: '):]}") for x in raw
            if x.startswith("routelint: note:") and "not checked" in x]


def check_lines(brief_text):
    """The brief's check lists: each `Checks:`/`Also:` line and the paragraph that continues it (wrapped lines, bullets), up to a
    blank line or a heading."""
    out, inside = [], False
    for line in brief_text.splitlines():
        if CHECKS_RE.match(line):
            inside = True
        elif inside and (not line.strip() or line.lstrip().startswith("#")):
            inside = False
        if inside:
            out.append(line)
    return out


def brief_wants_release(brief_text):
    return any(RELEASE_RE.search(line) for line in check_lines(brief_text))


def lint_inputs(tree, tip, mb):
    """The files the merge-range routelint reads from disk: the manifest, every entry's press files (at the tip and on disk) and
    the docs the range changed."""
    files = {routelint.MANIFEST}
    for rev in (f"{tip}:{routelint.MANIFEST}", None):
        try:
            text = git(tree, "show", rev) if rev else (Path(tree) / routelint.MANIFEST).read_text()
            entries = (yaml.safe_load(text or "") or {}).get("milestones") or []
        except (OSError, yaml.YAMLError):
            continue
        files |= {f for e in entries if isinstance(e, dict) for f in routelint.route_files(e)}
    names = git(tree, "diff", "--name-only", mb, tip) or ""
    return files | {n for n in names.split() if n.startswith("docs/")}


def dirty_inputs(tree, tip, mb):
    r = subprocess.run(["git", "status", "--porcelain", "--untracked-files=all", "--", *sorted(lint_inputs(tree, tip, mb))],
                       cwd=tree, capture_output=True, text=True)                   # unstripped: the status column leads
    return None if r.returncode else sorted(x[3:] for x in r.stdout.splitlines() if x.strip())


def preflight(report, brief=None, tree=None, into="master"):
    """-> ([(rule, text)], [notes])."""
    found, notes = [], []
    tip = git(tree, "rev-parse", "HEAD")
    text = Path(report).read_text(errors="replace")

    own = rule_tags(Path(routelint.__file__).read_text())
    theirs = rule_tags(git(tree, "show", "HEAD:tools/routelint.py"))
    if own - theirs:
        notes.append(f"[M1] the tip's tools/routelint.py lacks rule(s) {', '.join(sorted(own - theirs))} that "
                     f"{routelint.__file__} has: the findings below come from the newer lint")

    mb = git(tree, "merge-base", into, tip)
    seen = set()
    if mb is None:
        found.append(("M2", f"no merge base of {into} and {tip[:9]} in {tree}: give --into REV"))
    else:
        dirty = dirty_inputs(tree, tip, mb)
        if dirty is None:
            found.append(("M2", f"git status failed in {tree}: the lint inputs' state is unknown"))
        elif dirty:
            found.append(("M2", f"the merge-range lint reads uncommitted changes ({', '.join(dirty[:4])}{', ...' if len(dirty) > 4 else ''}),"
                                f" not the tested commit {tip[:9]}: commit or discard them, then rerun"))
        lines, rc, raw = run_routelint(tree, ["--range", mb, tip])
        found += lint_failed(f"--range {mb[:9]} {tip[:9]}", lines, rc, raw)
        notes.append(f"[M2] merge range {mb[:9]}..{tip[:9]} (merge-base of {into} and HEAD): {raw[-1] if raw else 'no output'}")
        for x in lines:
            if (k := x.split(" (imported via ")[0]) not in seen:
                seen.add(k)
                found.append(("M2", f"routelint {x}"))
    rr = routelint.report_range(text)
    if rr:
        lines, rc, raw = run_routelint(tree, ["--range", rr[0], tip, "--report", str(report)])
        found += lint_failed(f"--range {rr[0]} {tip[:9]} --report (the review range)", lines, rc, raw)
        notes.append(f"[M2] review range {rr[0]}..{rr[1]} with --report: {raw[-1] if raw else 'no output'}")
        for x in lines:
            if (k := x.split(" (imported via ")[0]) not in seen:
                seen.add(k)
                found.append(("M2", f"routelint {x}"))
    else:
        found.append(("M2", f"{report} names no review range (`BASE..TIP` on a line that says \"review range\")"))

    if brief and brief_wants_release(Path(brief).read_text(errors="replace")) and not reportlint.RESULTS_RE.search(text):
        found.append(("M3", "the brief asks for a release check and the report cites no `release-check/<run>/results.json`: "
                            "cite the run of the tested tip"))
    for rule, line, msg in reportlint.lint(report, brief, tree):
        if rule in ("R1", "T1", "T2"):
            found.append(("M3", f"reportlint [{rule}] {report}:{line}: {msg}"))
    return found, notes


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("report")
    ap.add_argument("--brief")
    ap.add_argument("--tree", help="the worktree the report speaks of (default: the one the report lies in)")
    ap.add_argument("--into", default="master", help="the branch the merge goes into (default: master)")
    a = ap.parse_args(argv)
    for p in (a.report, a.brief):
        if p is None:
            continue
        try:
            Path(p).read_text(errors="replace")
        except OSError as e:
            print(f"mergepreflight: cannot read {p}: {e.strerror or e}", file=sys.stderr)
            return 2
    tree = Path(a.tree) if a.tree else reportlint.find_tree(a.report)
    if tree is None or git(tree, "rev-parse", "HEAD") is None:
        print(f"mergepreflight: no git tree for {a.report} (give --tree DIR)", file=sys.stderr)
        return 2
    try:
        found, notes = preflight(a.report, a.brief, tree, a.into)
    except OSError as e:
        print(f"mergepreflight: cannot read {e.filename}: {e.strerror or e}", file=sys.stderr)
        return 2
    for n in notes:
        print(f"mergepreflight: note: {n}")
    for rule, msg in found:
        print(f"mergepreflight: [{rule}] {msg}")
    print(f"mergepreflight: {len(found)} finding{'s' if len(found) != 1 else ''}")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
