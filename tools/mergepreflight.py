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
                         from both runs, with or without its "imported via" tail, is one). Both runs lint a scratch
                         worktree holding only TIP's bytes (`git worktree add --no-checkout`, `git read-tree`, then each regular
                         blob written from `git cat-file --batch`; removed after), never the tree's working copy: the manifest,
                         the press files and the range's docs are the commit's exact bytes, so no checkout edit, untracked file,
                         assume-unchanged flag or checkout filter can mask a committed finding (m7-retrolint4fix review,
                         finding 2). A symlink or submodule entry is not materialized: a lint that reads one finds it missing
                         (a finding; fail closed), never a target outside the snapshot (m7-retrolint4fix2 review, finding 4). The evidence logs those files cite are build output and still resolve in the tree.
                         A routelint run that fails (exit 2, exit 1 with no finding line, an exception), or that says a rule
                         was "not checked", is an M2 finding too: no evidence is never a pass. routelint reports a press file or
                         changed doc it cannot read or decode as a finding, never a silent skip (review finding 1).
  [M3] release evidence  When the brief names a release check anywhere (a heading, a list, a code span, prose: RELEASE_PATTERNS,
                         the one pattern table, phrase and command alike), the report must cite a
                         `release-check/<run>/results.json` (review finding 3: a `## Checks` heading or a bold `**Checks:**`
                         label escaped the old checks-paragraph matcher; fail closed: a brief that wants no release check does
                         not name one); reportlint's [R1] (each cited run records the tested revision, no
                         uncommitted files, the claimed count), [T1] (`Tested:` is HEAD), [T2] (the review range ends at HEAD)
                         and [V1] (an `Evidence:` line in the report, or in a doc or press file the range changed, against its
                         log: a missing, undecodable or malformed log, or a claim it contradicts; m7-retrolint4fix2 review,
                         finding 2: routelint never reads the report's own evidence lines; a doc claim [M2] already passed on is
                         not repeated) are passed on as
                         `[M3] reportlint [RULE] ...` (pcplay68merge review: release evidence of 160833c93 cited for the tested
                         24148e406).

Coders of a merge task run it before the report (docs/lane-rules.md, "Before the report"); the full reportlint and routelint runs
still follow. A report, brief or tree that is missing, unreadable, empty or not UTF-8 exits 2, never 0, as does a tip that cannot
be checked out. Tests: tests/test_mergepreflight.py.

The first output line says: "advisory: no finding is not proof; the reviewer and the gate decide".
"""
from branches import integration_branch
import argparse
import contextlib
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gitrec  # noqa: E402
import reportlint  # noqa: E402
import routelint  # noqa: E402

ADVISORY = "advisory: no finding is not proof; the reviewer and the gate decide"     # the first output line (m7-retrolint4fix3 brief)

TAG_RE = re.compile(r"^\s+\[([A-Z]\d+)\]", re.M)
RELEASE_PATTERNS = (                                          # [M3]: any of these anywhere in the brief asks for a release check
    ("the phrase", re.compile(r"release[ -]?check", re.I)),      # "release check", "release-check", "releasecheck"
    ("the name", re.compile(r"release_check", re.I)),            # `release_check`, a results folder
    ("the command", re.compile(r"tools/pc/release_check\.py")),
)


class InputError(Exception):
    """An input that gives no verdict: exit 2."""


def read_doc(path, what):
    """A document's text, strictly decoded; missing, unreadable, empty or not UTF-8 is an InputError."""
    try:
        text = Path(path).read_bytes().decode("utf-8")
    except OSError as e:
        raise InputError(f"cannot read the {what} {path}: {e.strerror or e}")
    except UnicodeDecodeError as e:
        raise InputError(f"the {what} {path} is not UTF-8 ({e.reason} at byte {e.start})")
    if not text.strip():
        raise InputError(f"the {what} {path} is empty")
    return text


def git(tree, *args):
    """git's output, stripped, or None when git fails or the tree is not there; output that is not UTF-8 is an InputError."""
    try:
        r = subprocess.run(["git", *args], cwd=tree, capture_output=True)
    except OSError:
        return None
    if r.returncode:
        return None
    try:
        return r.stdout.decode("utf-8").strip()
    except UnicodeDecodeError as e:
        raise InputError(f"git {' '.join(args)} in {tree}: output not UTF-8 ({e.reason} at byte {e.start})")


def rule_tags(source):
    doc = re.search(r'"""(.*?)"""', source or "", re.S)
    return set(TAG_RE.findall(doc.group(1))) if doc else set()


REGULAR = ("100644", "100755")


def materialize(tree, rev, d):
    """Write each regular blob of `rev` into the empty folder `d` as its exact bytes (`git cat-file --batch`: no checkout, so no
    smudge, eol or other filter runs), with its committed mode (`100755` sets the executable bit, so `git status` sees no
    mode change). A symlink (120000) or a submodule (160000) is not written, so a lint that reads one finds it
    missing (a finding), never a target outside the snapshot. -> {path: mode} of the entries left out."""
    r = subprocess.run(["git", "ls-tree", "-r", "-z", "--full-tree", rev], cwd=tree, capture_output=True)
    if r.returncode:
        raise InputError(f"cannot list {rev[:9]} in {tree}: {r.stderr.decode(errors='replace').strip()}")
    blobs, skipped = [], {}
    try:
        entries = gitrec.tree_entries(r.stdout)
    except gitrec.GitRecordError as e:
        raise InputError(f"cannot list {rev[:9]} in {tree}: {e}") from e
    for mode, kind, sha, name in entries:
        path = os.fsencode(name)
        if mode in REGULAR and kind == "blob":
            blobs.append((sha, path, mode))
        else:
            skipped[path.decode("utf-8", errors="replace")] = mode
    r = subprocess.run(["git", "cat-file", "--batch"], cwd=tree, capture_output=True,
                       input=b"".join(sha.encode() + b"\n" for sha, _, _ in blobs))
    if r.returncode:
        raise InputError(f"cannot read {rev[:9]}'s blobs in {tree}: {r.stderr.decode(errors='replace').strip()}")
    out, at, root = r.stdout, 0, d.resolve()
    for sha, path, mode in blobs:
        nl = out.index(b"\n", at)
        got_sha, kind, size = out[at:nl].decode().split()
        if got_sha != sha or kind != "blob":
            raise InputError(f"git cat-file gave {got_sha} {kind} for {sha} ({path!r})")
        body, at = out[nl + 1:nl + 1 + int(size)], nl + 2 + int(size)
        dest = d / path.decode("utf-8", errors="surrogateescape")
        dest.parent.mkdir(parents=True, exist_ok=True)
        if not dest.parent.resolve().is_relative_to(root):
            raise InputError(f"{rev[:9]}: {path!r} would be written outside the snapshot")
        dest.write_bytes(body)
        if mode == "100755":                   # the committed mode: the index read-tree loaded says 100755 (fix3 review, finding 2)
            dest.chmod(dest.stat().st_mode | 0o111)
    return skipped


@contextlib.contextmanager
def snapshot(tree, rev):
    """A scratch worktree of `rev` holding only that commit's bytes: `git worktree add --no-checkout` (git metadata for routelint's
    git calls), `git read-tree` (its own index: no flag or edit of `tree` carries over), then materialize(): the regular blobs'
    exact bytes, no checkout filter, no symlink (m7-retrolint4fix2 review, finding 4)."""
    d = Path(tempfile.mkdtemp(prefix="mergepreflight-"))
    r = subprocess.run(["git", "-c", "core.hooksPath=/dev/null", "worktree", "add", "-q", "--detach", "--no-checkout", str(d), rev],
                       cwd=tree, capture_output=True, text=True)
    try:
        if r.returncode:
            raise InputError(f"cannot check out {rev[:9]} from {tree}: {r.stderr.strip() or 'git worktree add failed'}")
        r = subprocess.run(["git", "read-tree", rev], cwd=d, capture_output=True, text=True)
        if r.returncode:
            raise InputError(f"cannot read {rev[:9]}'s tree into the snapshot: {r.stderr.strip()}")
        materialize(tree, rev, d)
        subprocess.run(["git", "update-index", "-q", "--refresh"], cwd=d, capture_output=True)
        yield d
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", str(d)], cwd=tree, capture_output=True)
        shutil.rmtree(d, ignore_errors=True)
        subprocess.run(["git", "worktree", "prune"], cwd=tree, capture_output=True)


def run_routelint(snap, argv, logs_root=None):
    """-> ([finding lines], exit code, output) of this checkout's routelint on the snapshot `snap`."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
        try:
            rc = routelint.main(argv, root=snap, logs_root=logs_root)
        except SystemExit as e:                       # routelint's git() exits on a git error
            print(f"routelint: {e.code}")
            rc = 2
        except Exception as e:                        # a crash is no verdict
            print(f"routelint: {type(e).__name__}: {e}")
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


def unchecked_notes(raw, notes):
    """routelint's `unchecked` lines (an absolute host log its MJS job cannot read: routelint.split_host_evidence) as [M2]
    notes, once each: no finding and no pass (m7-toolcarry8)."""
    out = []
    for x in raw:
        if x.startswith("routelint: unchecked ") and (n := f"[M2] routelint {x[len('routelint: '):]}") not in notes + out:
            out.append(n)
    return out


def brief_wants_release(brief_text):
    """-> the name of the first RELEASE_PATTERNS entry the brief matches, else None."""
    return next((name for name, pat in RELEASE_PATTERNS if pat.search(brief_text)), None)


def preflight(report, brief=None, tree=None, into=None):
    """-> ([(rule, text)], [notes])."""
    into = integration_branch() if into is None else into
    notes = []
    tip = git(tree, "rev-parse", "HEAD")
    text = read_doc(report, "report")
    brief_text = read_doc(brief, "brief") if brief else None

    own = rule_tags(Path(routelint.__file__).read_text())
    theirs = rule_tags(git(tree, "show", "HEAD:tools/routelint.py"))
    if own - theirs:
        notes.append(f"[M1] the tip's tools/routelint.py lacks rule(s) {', '.join(sorted(own - theirs))} that "
                     f"{routelint.__file__} has: the findings below come from the newer lint")

    mb = git(tree, "merge-base", into, tip)
    found = []
    rr = routelint.report_range(text)
    with snapshot(tree, tip) as snap:
        found += lint_ranges(snap, tree, report, tip, mb, rr, into, notes)
    if brief_text is not None and (why := brief_wants_release(brief_text)) and not reportlint.RESULTS_RE.search(text):
        found.append(("M3", f"the brief asks for a release check ({why}) and the report cites no `release-check/<run>/results.json`: "
                            "cite the run of the tested tip"))
    routed = {t[len("routelint [V1] "):].split(" (imported via ")[0] for r, t in found if t.startswith("routelint [V1] ")}
    for rule, line, msg in reportlint.lint(report, brief, tree):
        if rule == "V1" and msg.removesuffix(reportlint.V1_FIX) in routed:     # routelint prints evidence.py's text bare
            continue                                  # the same doc or press claim [M2] passed on from the snapshot: once
        if rule in ("R1", "T1", "T2", "V1"):
            found.append(("M3", f"reportlint [{rule}] {report}:{line}: {msg}"))
    return found, notes


def lint_ranges(snap, tree, report, tip, mb, rr, into, notes):
    """[M2]: routelint over the merge range and over the report's review range, both on the snapshot of TIP."""
    found, seen = [], set()
    if mb is None:
        found.append(("M2", f"no merge base of {into} and {tip[:9]} in {tree}: give --into REV"))
    else:
        lines, rc, raw = run_routelint(snap, ["--range", mb, tip], tree)
        found += lint_failed(f"--range {mb[:9]} {tip[:9]}", lines, rc, raw)
        notes.append(f"[M2] merge range {mb[:9]}..{tip[:9]} (merge-base of {into} and HEAD): {raw[-1] if raw else 'no output'}")
        notes += unchecked_notes(raw, notes)
        for x in lines:
            if (k := x.split(" (imported via ")[0]) not in seen:
                seen.add(k)
                found.append(("M2", f"routelint {x}"))
    if rr:
        lines, rc, raw = run_routelint(snap, ["--range", rr[0], tip, "--report", str(Path(report).resolve())], tree)
        found += lint_failed(f"--range {rr[0]} {tip[:9]} --report (the review range)", lines, rc, raw)
        notes.append(f"[M2] review range {rr[0]}..{rr[1]} with --report: {raw[-1] if raw else 'no output'}")
        notes += unchecked_notes(raw, notes)
        for x in lines:
            if (k := x.split(" (imported via ")[0]) not in seen:
                seen.add(k)
                found.append(("M2", f"routelint {x}"))
    else:
        found.append(("M2", f"{report} names no review range (`BASE..TIP` on a line that says \"review range\")"))
    return found


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], epilog=ADVISORY)
    ap.add_argument("report")
    ap.add_argument("--brief")
    ap.add_argument("--tree", help="the worktree the report speaks of (default: the one the report lies in)")
    ap.add_argument("--into", default=integration_branch(), help="the branch the merge goes into (default: configured integration branch)")
    a = ap.parse_args(argv)
    print(f"mergepreflight: {ADVISORY}")
    try:
        read_doc(a.report, "report")
        if a.brief is not None:
            read_doc(a.brief, "brief")
    except InputError as e:
        print(f"mergepreflight: {e}", file=sys.stderr)
        return 2
    tree = Path(a.tree) if a.tree else reportlint.find_tree(a.report)
    if tree is None or git(tree, "rev-parse", "HEAD") is None:
        print(f"mergepreflight: no git tree for {a.report} (give --tree DIR)", file=sys.stderr)
        return 2
    try:
        found, notes = preflight(a.report, a.brief, tree, a.into)
    except InputError as e:
        print(f"mergepreflight: {e}", file=sys.stderr)
        return 2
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
