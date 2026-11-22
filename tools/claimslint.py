#!/usr/bin/env python3
"""Keep the docs/claims.md table in one piece (lane | scope | state).

Usage:
  claimslint.py            check docs/claims.md in the working tree
  claimslint.py --staged   pre-commit: check the staged docs/claims.md (nothing to do if it is not staged)
  claimslint.py FILE       check FILE
  claimslint.py --ours OURS FILE
                           also refuse a row of FILE that is an exact copy of a row OURS already has, or a new row FILE holds
                           twice (tools/orch/mergetip.sh after its `git merge-file --union` of docs/claims.md; t234 2026-11-21:
                           the union added 89 copies of master's rows after a blank line; m7-orchtool1)
  claimslint.py --stale [--tasks FILE] [--rev REV] [FILE]
                           report only: rows whose state is not `released` while their own task (the `m7-NAME rN` its scope cell,
                           else its first cell, starts with; not a task its state note mentions) is done in Servbot and a commit on
                           REV (default master) names it; prints the row's line, the task and that commit, and counts the rows whose
                           own task cannot be told (unsure, left out)

The table starts at its `| lane | scope | state |` header and ends at the first line that is not a row; text may
follow it, more rows may not. Every row has three non-empty cells. A blank line or any other line among the rows
splits the table, and Markdown then shows the rows after it as plain text (m7-famport3 review, 2026-10-31). Pipes inside backticks or escaped as
`\\|` do not count as cell borders, and a trailing `<!-- ... -->` marker (`rename:keep`) is allowed. Exit 0 clean,
1 problems, 2 usage.

Uses only the standard library, like tools/check_hygiene.py.
"""
import argparse
import functools
import json
import re
import subprocess
import sys

CLAIMS = "docs/claims.md"
HEADER = "| lane | scope | state |"
DELIMITER = "|---|---|---|"
MARKER = re.compile(r"\s*<!--.*?-->\s*$")


def split_cells(line):
    """Cells of one Markdown table row, or None if the line is not a row."""
    s = MARKER.sub("", line).strip()
    if not s.startswith("|") or not s.endswith("|") or len(s) < 2:
        return None
    cells, cur, in_code, i = [], "", False, 1
    while i < len(s) - 1:
        c = s[i]
        if c == "\\" and i + 1 < len(s) - 1:
            cur += s[i:i + 2]
            i += 2
            continue
        if c == "`":
            in_code = not in_code
        if c == "|" and not in_code:
            cells.append(cur)
            cur = ""
        else:
            cur += c
        i += 1
    cells.append(cur)
    return [c.strip() for c in cells]


def check(text):
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()  # the final newline
    try:
        head = lines.index(HEADER)
    except ValueError:
        return [f"no `{HEADER}` header line"]
    if head + 1 >= len(lines) or lines[head + 1] != DELIMITER:
        return [f"line {head + 2}: the header must be followed by `{DELIMITER}`"]
    problems, ended = [], None
    # a row above the header is outside the table too (m7-orchtool1fix, review P2 #4: a union put a copy of master's row there)
    for n, line in enumerate(lines[:head], 1):
        if split_cells(line) is not None or line.lstrip().startswith("|"):
            problems.append(f"line {n}: row outside the table: above the `{HEADER}` header")
    for n, line in enumerate(lines[head + 2:], head + 3):
        cells = split_cells(line)
        if cells is None:
            if line.lstrip().startswith("|"):
                problems.append(f"line {n}: a row that does not end in `|`")
            elif ended is None:
                ended = n
            continue
        if ended is not None:
            what = "a blank line" if not lines[ended - 1].strip() else "a line that is not a row"
            problems.append(f"line {n}: row outside the table: {what} at line {ended} splits it")
            ended = None  # report each split once
            continue
        if len(cells) != 3:
            problems.append(f"line {n}: {len(cells)} cells, want 3 (lane | scope | state)")
        else:
            for name, cell in zip(("lane", "scope", "state"), cells):
                if not cell:
                    problems.append(f"line {n}: empty {name} cell")
    return problems


def table_rows(text):
    """[(line number, line)] for the rows of the claims table (after the header and delimiter, up to its end)."""
    lines = text.split("\n")
    try:
        head = lines.index(HEADER)
    except ValueError:
        return []
    out = []
    for n, line in enumerate(lines[head + 2:], head + 3):
        if split_cells(line) is not None:
            out.append((n, line))
    return out


def all_rows(text):
    """[(line number, line)] for every row-shaped line of TEXT, above the header and after the table too (not the header and
    delimiter lines that start the table)."""
    lines = text.split("\n")
    try:
        head = lines.index(HEADER)
    except ValueError:
        head = None
    return [(n, line) for n, line in enumerate(lines, 1)
            if (head is None or n not in (head + 1, head + 2)) and split_cells(line) is not None]


def union_copies(text, ours):
    """Problems for rows of TEXT (a union merge result) that repeat: a row OURS already has appearing more often than in OURS, or a
    row new to OURS appearing twice. Every row-shaped line of the file counts, wherever it stands (m7-orchtool1fix, review P2 #4)."""
    have = {}
    for _, line in all_rows(ours):
        have[line.strip()] = have.get(line.strip(), 0) + 1
    seen, problems = {}, []
    for n, line in all_rows(text):
        k = line.strip()
        seen[k] = seen.get(k, 0) + 1
        if seen[k] > max(have.get(k, 0), 1):
            what = "an exact copy of a row the ours side already has" if have.get(k) else "a row the union put in twice"
            problems.append(f"line {n}: {what}: {k[:120]}")
    return problems


TASK = re.compile(r"\b(m7-[A-Za-z0-9_-]+?) r(\d+)\b")


def file_states(path):
    """{task id: state} from FILE: `ID STATE` per line (`mml-m7-NAME-rN` or `m7-NAME-rN`), `#` comments."""
    out = {}
    for line in open(path, encoding="utf-8").read().splitlines():
        f = line.split("#", 1)[0].split()
        if len(f) >= 2:
            out[f[0] if f[0].startswith("mml-") else "mml-" + f[0]] = f[1].lower()
    return out


@functools.lru_cache(maxsize=None)
def servbot_state(tid):
    """TID's state from the read-only `servbot show TID --json`, or None (no such task, or servbot missing)."""
    try:
        r = subprocess.run(["servbot", "show", tid, "--json"], capture_output=True, text=True, timeout=60)
        return json.loads(r.stdout)["task"]["state"].lower() if r.returncode == 0 else None
    except (OSError, subprocess.TimeoutExpired, ValueError, KeyError, TypeError, AttributeError):
        return None


def commit_index(rev):
    """{`m7-NAME rN`: `<short sha> <subject>` of the newest commit on REV whose message names it} from one `git log` read."""
    out = {}
    log = subprocess.run(["git", "log", "--format=%h %s%x1f%B%x1e", rev], capture_output=True, text=True, check=True).stdout
    for rec in log.split("\x1e"):
        head, _, body = rec.strip("\n").partition("\x1f")
        for name, att in TASK.findall(body):
            out.setdefault(f"{name} r{att}", head)
    return out


@functools.lru_cache(maxsize=None)
def first_parents(rev):
    """REV's first-parent line, oldest first."""
    return subprocess.run(["git", "rev-list", "--reverse", "--first-parent", rev], capture_output=True, text=True,
                          check=True).stdout.split()


@functools.lru_cache(maxsize=None)
def merge_of(commit, rev):
    """`<sha> <subject>` of the oldest commit on REV's first-parent line that holds COMMIT: the merge that brought it in, or COMMIT
    itself when it was committed on REV directly; None when REV does not hold it (a binary search with `merge-base --is-ancestor`)."""
    line = first_parents(rev)
    held = lambda i: subprocess.run(["git", "merge-base", "--is-ancestor", commit, line[i]]).returncode == 0
    if not line or not held(len(line) - 1):
        return None
    lo, hi = 0, len(line) - 1
    while lo < hi:
        mid = (lo + hi) // 2
        if held(mid):
            hi = mid
        else:
            lo = mid + 1
    return subprocess.run(["git", "log", "-1", "--format=%h %s", line[lo]], capture_output=True, text=True).stdout.strip()


OWN = re.compile(r"[\s`*]*(m7-[A-Za-z0-9_-]+?)[ -]r(\d+)\b")     # the task a cell starts with: `m7-NAME rN` or `m7-NAME-rN`


def own_task(cells):
    """The row's own task `m7-NAME rN`: the one its scope (task) cell starts with, else its first cell; None when neither starts with
    one (m7-orchtool1fix, review P3 #6: a task named only in the state note, a dependency, is not the row's)."""
    for cell in (cells[1], cells[0]):
        m = OWN.match(cell)
        if m:
            return f"{m.group(1)} r{m.group(2)}"
    return None


def stale(text, state, commit):
    """([(line, task, commit)], unsure) for rows not `released` whose own task (own_task) is `done` (STATE(task id)) and named by a
    commit (COMMIT(task)); UNSURE counts the rows not `released` whose own task cannot be told (left out)."""
    out, unsure = [], 0
    for n, line in table_rows(text):
        cells = split_cells(line)
        if not cells or len(cells) != 3 or cells[2].lower().startswith("released"):
            continue
        task = own_task(cells)
        if task is None:
            unsure += 1
            continue
        name, att = task.rsplit(" r", 1)
        c = commit(task)
        if c and state(f"mml-{name}-r{att}") == "done":
            out.append((n, task, c))
    return out, unsure


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--staged", action="store_true")
    ap.add_argument("--ours", metavar="OURS", help="refuse union copies of rows OURS has (mergetip.sh)")
    ap.add_argument("--stale", action="store_true", help="report the rows of done, merged tasks still not released")
    ap.add_argument("--tasks", metavar="FILE", help="with --stale: `ID STATE` lines instead of `servbot show`")
    ap.add_argument("--rev", default="master", help="with --stale: the branch whose log must name the task (default master)")
    ap.add_argument("file", nargs="?", default=CLAIMS)
    args = ap.parse_args()
    if args.stale:
        try:
            with open(args.file, encoding="utf-8") as f:
                text = f.read()
            state = file_states(args.tasks).get if args.tasks else servbot_state
        except OSError as e:
            print(f"claimslint: {e}", file=sys.stderr)
            return 2
        try:
            commits = commit_index(args.rev).get
        except subprocess.CalledProcessError as e:
            print(f"claimslint: --stale: git log {args.rev} failed: {e.stderr.strip()[:200]}", file=sys.stderr)
            return 2
        rows, unsure = stale(text, state, commits)
        for n, task, c in rows:
            m = merge_of(c.split()[0], args.rev)
            print(f"claimslint: stale: {args.file}:{n}: {task} done; named by {c[:90]}; first on {args.rev} in {(m or 'not found')[:90]}")
        print(f"claimslint: --stale: {len(rows)} row(s) of done, merged tasks not marked released (report only, nothing edited)")
        print(f"claimslint: --stale: {unsure} row(s) not released whose own task cannot be told (unsure, left out)")
        return 0
    if args.staged:
        staged = subprocess.run(["git", "diff", "--cached", "--name-only", "--", CLAIMS],
                                capture_output=True, text=True, check=True).stdout.split()
        if not staged:
            return 0
        text = subprocess.run(["git", "show", f":{CLAIMS}"], capture_output=True, text=True, check=True).stdout
        name = f"{CLAIMS} (staged)"
    else:
        try:
            with open(args.file, encoding="utf-8") as f:
                text = f.read()
        except OSError as e:
            print(f"claimslint: {e}", file=sys.stderr)
            return 2
        name = args.file
    problems = check(text)
    if args.ours:
        try:
            with open(args.ours, encoding="utf-8") as f:
                problems += union_copies(text, f.read())
        except OSError as e:
            print(f"claimslint: {e}", file=sys.stderr)
            return 2
    for p in problems:
        print(f"claimslint: {name}: {p}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
