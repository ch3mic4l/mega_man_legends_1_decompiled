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
                           REV (default: the configured integration branch) names it; prints the row's line, the task and that
                           commit, and counts the rows whose own task cannot be told (unsure, left out)
  claimslint.py --archive [--servbot | --tasks FILE] [FILE]
                           the sweep (m7-claimsarch1): move every `released` row of FILE (default docs/claims.md) to the end of
                           docs/claims-archive.md, and drop each row the archive already holds word for word (a union merge brought
                           it back); with --servbot (`servbot ls --all --json`, `servbot tip ls --all --json`) or --tasks (`ID STATE`
                           lines) also every row whose task is finished (see finished_row; ruling 23's CHANGES test over every
                           attempt and fix round, by namepreflight's landing evidence), and then a `released` row only when its
                           task is over too (a release written while the task still runs or parks stays; m7-retrotool8);
                           prints the counts by reason. Edits the two
                           files, commits nothing (tools/orch/mergetip.sh runs it, without --servbot, on a staged merge)

docs/claims.md keeps the live rows only (open claims, and released ones until the next sweep); docs/claims-archive.md holds the
rows the sweeps moved, append-only, under the same header. Checking docs/claims.md (the default FILE, or --staged) checks the
archive's table too, and refuses a claims.md row the archive holds word for word (a merge resurrected it: run --archive);
--archive-file PATH compares another FILE (tools/orch/mergetip.sh's merged copy) with that archive.

The table starts at its `| lane | scope | state |` header and ends at the first line that is not a row; text may
follow it, more rows may not. Every row has three non-empty cells. A blank line or any other line among the rows
splits the table, and Markdown then shows the rows after it as plain text (m7-famport3 review, 2026-10-31). Pipes inside backticks or escaped as
`\\|` do not count as cell borders, and a trailing `<!-- ... -->` marker (`rename:keep`) is allowed. Exit 0 clean,
1 problems, 2 usage.

Uses only the standard library, like tools/check_hygiene.py.
"""
from branches import integration_branch
import argparse
import functools
import json
import re
import subprocess
import sys

CLAIMS = "docs/claims.md"
ARCHIVE = "docs/claims-archive.md"
HEADER = "| lane | scope | state |"
DELIMITER = "|---|---|---|"
MARKER = re.compile(r"\s*<!--.*?-->\s*$")


def split_cells(line):
    """Cells of one Markdown table row, or None if the line is not a row."""
    s = MARKER.sub("", line).strip()
    if not s.startswith("|") or not s.endswith("|") or len(s) < 2:
        return None
    if "`" not in s and "\\" not in s:   # no code span, no escape: every pipe is a border (the fast path; most rows)
        return [c.strip() for c in s[1:-1].split("|")]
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


def archived_copies(text, archive):
    """Problems for rows of the claims table TEXT that the archive table ARCHIVE holds word for word: only a union merge puts a
    moved row back (live rows are never archived), so each is a resurrected row the sweep (--archive) drops (m7-claimsarch1)."""
    have = {x.strip() for x in archive.split("\n") if x.lstrip().startswith("|")} - {HEADER, DELIMITER}
    return [f"line {n}: a row docs/claims-archive.md already holds (a merge brought it back; `tools/claimslint.py --archive` "
            f"drops it): {line.strip()[:120]}" for n, line in table_rows(text) if line.strip() in have]


ANY_TASK = re.compile(r"\bm7-([A-Za-z0-9_-]+?)(?:[ -]r(\d+))?(?![A-Za-z0-9_-])")
# A row's state is open when its first clause (up to `:`, `;` or `(`) starts with one of these or holds one of the second
# (namepreflight's rule, the same tuple; m7-claimsarch1 moved it here). `live`, `running`, `active` (lanes write `LIVE: ...`,
# `LIVE (reopened ...)`) and `review pending` / `parked on` (a done row still waiting) are open too (m7-toolcarry5).
OPEN_START = ("in progress", "in review", "review", "open", "claimed", "queued", "parked", "blocked", "committed", "waiting",
              "live", "running", "active")
OPEN_ANYWHERE = ("in review", "in progress", "awaiting", "review pending", "parked on")
FINISHED = ("done", "failed", "cancelled")


def is_closed(state):
    s = re.split(r"[:;(]", state.lower(), maxsplit=1)[0]
    return not (s.startswith(OPEN_START) or any(w in s for w in OPEN_ANYWHERE))


def finished_row(cells, states, changes=(), pending=lambda tid: False):
    """The reason the row's claim is over by Servbot (STATES: {task id: state}), else None (the row stays live). The row's task is
    the first `m7-NAME[ rN]` of its scope cell, else of its lane cell. Live when any attempt `mml-m7-NAME-rK` or fix round
    (`mml-m7-NAME[-]fix...`) is not done, failed or cancelled; when the row names attempt rN, that attempt must be finished too;
    and (ruling 23, docs/lane-rules-naming.md [N2]) when the latest review of any of them, original attempts and fix rounds alike
    (m7-claimsarch1fix: claimsarch1 review P2), said CHANGES (its id in CHANGES) while PENDING(id) finds that reviewed task's own
    work not proved in master (each review judged by its own task, never by the family's landing).
    A task with no Servbot record at all is historical (from before the queue log, 2026-10-23; docs/lane-rules-naming.md [N1]).
    A row naming no task is over when its state is closed (is_closed)."""
    m = ANY_TASK.search(cells[1]) or ANY_TASK.search(cells[0])
    if not m:
        return None if not is_closed(cells[2]) else "no task named, state closed"
    name, att = m.group(1), m.group(2)
    own = re.compile(rf"mml-m7-{re.escape(name)}(?:-r\d+|-?fix[A-Za-z0-9_-]*)(?:-review)?")
    mine = {i: s for i, s in states.items() if own.fullmatch(i) and not i.endswith("-review")}
    if any(s not in FINISHED for s in mine.values()):
        return None
    if not mine:
        return "task has no Servbot record (historical)"
    if att and states.get(f"mml-m7-{name}-r{att}", "done") not in FINISHED:
        return None
    if any(i in changes and pending(i) for i in sorted(mine)):
        return None
    return "task finished in Servbot"


def archive_rows(text, archive, states=None, changes=(), pending=lambda tid: False, kept=None):
    """(new claims text, new archive text, {reason: count}): the sweep. Moves every `released` row of the claims table TEXT (and,
    with STATES, every finished_row) to the end of the archive table ARCHIVE, in table order, and drops each row ARCHIVE holds
    word for word. Everything else in TEXT stays as it is.
    With STATES a release is moved only when it is genuine (m7-retrotool8, retro 2026-11-27 #3): a `released` row whose task
    Servbot still holds (an attempt or fix round queued, running, parked or ready, or a CHANGES review whose work is not in master:
    finished_row None) stays live, its line appended to KEPT; the release text came before the task was over. Without STATES
    (tools/orch/mergetip.sh's staged sweep) a `released` row moves as before."""
    have = {line.strip() for _, line in table_rows(archive)}
    lines = text.split("\n")
    moved, drop, why = [], set(), {}
    for n, line in table_rows(text):
        cells = split_cells(line)
        k = line.strip()
        if k in have:
            reason = "already archived (dropped)"
        elif len(cells) == 3 and cells[2].lower().startswith("released"):
            if states is not None and finished_row(cells, states, changes, pending) is None:
                if kept is not None:
                    kept.append(line.rstrip())
                continue
            reason = "released"
        elif states is not None and len(cells) == 3 and finished_row(cells, states, changes, pending):
            reason = finished_row(cells, states, changes, pending)
        else:
            continue
        drop.add(n)
        why[reason] = why.get(reason, 0) + 1
        if reason != "already archived (dropped)":
            moved.append(line.rstrip())
            have.add(k)
    if not drop:
        return text, archive, why
    out = "\n".join(x for n, x in enumerate(lines, 1) if n not in drop)
    arch = archive if archive.endswith("\n") or not archive else archive + "\n"
    return out, arch + "".join(x + "\n" for x in moved), why


def servbot_json(*args):
    """`servbot ARGS --json`'s list, read only, through the `servbot` command (its own Python: namepreflight.servbot_json runs
    sys.executable, and the system python3 this tool may run under lacks servbot's yaml)."""
    r = subprocess.run(["servbot", *args, "--json"], capture_output=True, text=True, timeout=300, check=True,
                       stdin=subprocess.DEVNULL)
    out = json.loads(r.stdout)
    if not isinstance(out, list):
        raise ValueError(f"servbot {' '.join(args)}: not a list")
    return out


def servbot_states():
    """({task id: state}, {task id whose latest review said CHANGES}, PENDING) of every Servbot task (`servbot ls --all --json` and
    `servbot tip ls --all --json`, read only). Ruling 23's per-task review classification is namepreflight's (Evidence; shared,
    m7-claimsarch1fix, claimsarch1 review P2): a task's review is its latest finished one with a verdict line (a queued or
    verdict-less review leaves the earlier verdict in effect), and PENDING(id) is True until that reviewed task's own work is
    proved in master (Evidence.review_landing: its reviewed revision on master, a master subject or later merge title naming
    its own attempt, or a merged tip holding it)."""
    import namepreflight  # noqa: E402 (only the sweep needs it; the hook's plain check stays import-free)
    tasks, tips = servbot_json("ls", "--all"), servbot_json("tip", "ls", "--all")
    ev = namepreflight.Evidence(".", integration_branch(), tasks, None, integration_branch(), integration_branch(), rule="23", tips=tips)
    byid = {t["id"]: t for t in ev.tasks}
    changes = set()
    for tid, t in byid.items():
        if t.get("of") or tid.endswith("-review"):
            continue
        rev = ev.last_verdict(tid)
        if rev is not None and namepreflight.CHANGES.search(rev.get("note") or ""):
            changes.add(tid)

    def pending(tid):
        rev, t = ev.last_verdict(tid), byid.get(tid)
        if rev is None or t is None:
            return False
        return ev.review_landing(t, rev, namepreflight.bare_id(tid))[0] is None

    return {tid: str(t.get("state") or "").lower() for tid, t in byid.items()}, changes, pending


def read_or_empty(path):
    try:
        with open(path, encoding="utf-8") as f:
            return f.read()
    except FileNotFoundError:
        return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--staged", action="store_true")
    ap.add_argument("--ours", metavar="OURS", help="refuse union copies of rows OURS has (mergetip.sh)")
    ap.add_argument("--stale", action="store_true", help="report the rows of done, merged tasks still not released")
    ap.add_argument("--tasks", metavar="FILE", help="with --stale: `ID STATE` lines instead of `servbot show`")
    ap.add_argument("--rev", default=integration_branch(), help="with --stale: the branch whose log must name the task (default: the configured integration branch)")
    ap.add_argument("--archive", action="store_true", help="the sweep: move released rows to docs/claims-archive.md")
    ap.add_argument("--servbot", action="store_true", help="with --archive: also rows whose task is finished in Servbot")
    ap.add_argument("--archive-file", metavar="PATH", help="the archive FILE is compared with (default: docs/claims-archive.md "
                    "when FILE is docs/claims.md or --staged, else none)")
    ap.add_argument("file", nargs="?", default=CLAIMS)
    args = ap.parse_args()
    if args.archive:
        apath = args.archive_file or ARCHIVE
        try:
            with open(args.file, encoding="utf-8") as f:
                text = f.read()
            archive = read_or_empty(apath)
            states, changes, pending = None, (), (lambda name: False)
            if args.tasks:
                states = file_states(args.tasks)
            elif args.servbot:
                states, changes, pending = servbot_states()
        except (OSError, subprocess.SubprocessError, ValueError, KeyError) as e:
            print(f"claimslint: --archive: {e}", file=sys.stderr)
            return 2
        if archive is None:
            print(f"claimslint: --archive: {apath} does not exist (its header comes from the m7-claimsarch1 move)", file=sys.stderr)
            return 2
        kept = []
        new, arch, why = archive_rows(text, archive, states, changes, pending, kept)
        bad = check(new) + [f"{apath}: {p}" for p in check(arch)]
        if bad:
            for p in bad:
                print(f"claimslint: --archive: would leave {p}", file=sys.stderr)
            return 1
        if new != text:
            with open(apath, "w", encoding="utf-8") as f:
                f.write(arch)
            with open(args.file, "w", encoding="utf-8") as f:
                f.write(new)
        for reason, k in sorted(why.items()):
            print(f"claimslint: --archive: {k} row(s): {reason}")
        if kept:
            print(f"claimslint: --archive: {len(kept)} released row(s) kept: the task is still live in Servbot (not over yet)")
        print(f"claimslint: --archive: {sum(why.values())} row(s) out of {args.file}, "
              f"{len(table_rows(new))} left; {len(table_rows(arch))} in {apath}")
        return 0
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
        staged = subprocess.run(["git", "diff", "--cached", "--name-only", "--", CLAIMS, ARCHIVE],
                                capture_output=True, text=True, check=True).stdout.split()
        if not staged:
            return 0
        text = subprocess.run(["git", "show", f":{CLAIMS}"], capture_output=True, text=True, check=True).stdout
        name = f"{CLAIMS} (staged)"
        shown = subprocess.run(["git", "show", f":{ARCHIVE}"], capture_output=True, text=True)
        archive = shown.stdout if shown.returncode == 0 else None
        aname = f"{ARCHIVE} (staged)"
    else:
        try:
            with open(args.file, encoding="utf-8") as f:
                text = f.read()
        except OSError as e:
            print(f"claimslint: {e}", file=sys.stderr)
            return 2
        name = args.file
        apath = args.archive_file or (ARCHIVE if args.file == CLAIMS else None)
        aname = apath
        archive = read_or_empty(apath) if apath else None
        if args.archive_file and archive is None:
            print(f"claimslint: {apath}: no such file", file=sys.stderr)
            return 2
    problems = check(text)
    if archive is not None:
        problems += archived_copies(text, archive)
        for p in check(archive):
            print(f"claimslint: {aname}: {p}", file=sys.stderr)
            problems.append(None)
    if args.ours:
        try:
            with open(args.ours, encoding="utf-8") as f:
                problems += union_copies(text, f.read())
        except OSError as e:
            print(f"claimslint: {e}", file=sys.stderr)
            return 2
    for p in problems:
        if p is not None:  # None: an archive problem, printed above
            print(f"claimslint: {name}: {p}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
