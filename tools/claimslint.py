#!/usr/bin/env python3
"""Keep the docs/claims.md table in one piece (lane | scope | state).

Usage:
  claimslint.py --add SCOPE --task ID [--lane LANE] [FILE]
                           add/extend a live task row, default lane is the current branch; no staging or archive
  claimslint.py --release ID [--lane LANE] [FILE]
                           release exactly that task's row in this lane; keep it for the orchestrator's sweep
  claimslint.py            check docs/claims.md in the working tree
  claimslint.py --staged   pre-commit: check the staged docs/claims.md (nothing to do if it is not staged)
  claimslint.py --staged-coverage
                           pre-commit: on a lane branch, refuse staged paths no live row of this lane covers (see staged_uncovered)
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
import os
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
    import gitrec       # here: fixture repos copy this script without the rest of tools/
    held = lambda i: gitrec.is_ancestor(None, commit, line[i])      # git's error raises: never "REV does not hold it"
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
    # The sweep looks for merged, so closed, tips by task, which only the slow `--all` listing answers (58 s for 1,400 tips on
    # 2026-12-29; the limit is 300 s). A timeout raises: --archive then exits 2 and writes nothing (m7-tiplookup20a).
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


# --- claim coverage over a range (--range BASE..TIP --task ID; m7-retrotool16, retro 2026-12-02 #1) --------------------------
LIVE_START = ("live",)
TICKED = re.compile(r"`([^`\s]+)`")
BARE = re.compile(r"(?<![`\w./*{}-])((?:[\w.*{},-]+/)+[\w.*{},-]*|[\w-]+\.(?:py|md|c|h|sh|yaml|yml|txt|json|mk|lua|toml|cfg|ld))(?![\w`])")
SPAN = re.compile(r"`([^`\s]+)`\s+to\s+`([^`\s]+)`")


def task_key(tid):
    """`m7-NAME rN` for `mml-m7-NAME-rN`, `m7-NAME-rN` or `m7-NAME rN`; None when TID names no attempt."""
    m = re.fullmatch(r"(?:mml-)?(m7-[A-Za-z0-9_-]+?)[ -]r(\d+)", tid.strip())
    return f"{m.group(1)} r{m.group(2)}" if m else None


def is_live(state):
    """A row that still holds its files: `live`, or any open state claimslint knows (in progress, in review, parked, ...)."""
    s = state.strip().lower()
    return s.startswith(LIVE_START) or not is_closed(state)


def braces(pat):
    """PAT with its first `{a,b}` group expanded (recursively): `pad.{h,c}` -> [`pad.h`, `pad.c`]."""
    m = re.search(r"\{([^{}]*)\}", pat)
    if not m:
        return [pat]
    return [x for alt in m.group(1).split(",") for x in braces(pat[:m.start()] + alt + pat[m.end():])]


def glob_re(pat):
    """A regex for one claim pattern: `**` any depth, `*` and `?` within one path segment."""
    out, i = "", 0
    while i < len(pat):
        if pat.startswith("**/", i):     # `dir/**/x` covers `dir/x` too
            out += "(?:.*/)?"
            i += 3
        elif pat.startswith("**", i):
            out += ".*"
            i += 2
        elif pat[i] == "*":
            out += "[^/]*"
            i += 1
        elif pat[i] == "?":
            out += "[^/]"
            i += 1
        else:
            out += re.escape(pat[i])
            i += 1
    return re.compile(out + r"\Z")


def claim_patterns(scope):
    """(patterns, spans) a scope cell claims. Patterns: each backticked token and each bare path-looking word, braces expanded;
    a path covers itself, a `dir/` (or bare `dir`) covers what is under it, a glob what it matches. Notes in parentheses are read
    too (lenient: a path a note names counts). Spans: `a` to `b` rows (`src/ovl/st00/**` to `src/ovl/st07/**`) as
    (pattern with the differing segment a `*`, segment index, that segment's common prefix and suffix, low and high middles of
    equal length): `config/symbols.us.ovl.st08.txt` to `...st11.txt` covers st08..st11 only."""
    toks = TICKED.findall(scope) + BARE.findall(TICKED.sub(" ", scope))
    pats = [x for t in toks for x in braces(t.rstrip(",;:"))]
    spans = []
    for a, b in SPAN.findall(scope):
        sa, sb = a.split("/"), b.split("/")
        diff = [k for k in range(len(sa)) if len(sa) == len(sb) and sa[k] != sb[k]]
        if len(diff) == 1:
            k = diff[0]
            x, y = sa[k], sb[k]
            pre = os.path.commonprefix([x, y])
            suf = os.path.commonprefix([x[len(pre):][::-1], y[len(pre):][::-1]])[::-1]
            lo, hi = x[len(pre):len(x) - len(suf)], y[len(pre):len(y) - len(suf)]
            if lo and hi and len(lo) == len(hi):
                spans.append(("/".join(sa[:k] + ["*"] + sa[k + 1:]), k, pre, suf, min(lo, hi), max(lo, hi)))
    return pats, spans


def covers(pats, spans, path):
    for p in pats:
        if not p or p in ("*", "**"):
            if p:
                return True
            continue
        if path == p or (p.endswith("/") and path.startswith(p)) or path.startswith(p.rstrip("/") + "/"):
            return True
        if any(c in p for c in "*?") and glob_re(p).match(path):
            return True
    for pat, k, pre, suf, lo, hi in spans:
        seg = path.split("/")
        if len(seg) <= k or not glob_re(pat).match(path):
            continue
        x = seg[k]
        mid = x[len(pre):len(x) - len(suf)] if len(x) >= len(pre) + len(suf) else None
        if x.startswith(pre) and x.endswith(suf) and mid is not None and len(mid) == len(lo) and lo <= mid <= hi:
            return True
    return False


def own_rows(text, key):
    """[(cells, live)] for every row of the claims TEXT whose own task (own_task) is KEY."""
    out = []
    for _, line in table_rows(text):
        cells = split_cells(line)
        if cells and len(cells) == 3 and own_task(cells) == key:
            out.append((cells, is_live(cells[2])))
    return out


def git(*args, cwd=None):
    return subprocess.run(["git", *args], capture_output=True, text=True, check=True, cwd=cwd).stdout


def live_patterns(rows):
    """(patterns, spans) that the live rows of ROWS ([(cells, live)]) claim together."""
    pats, spans = [], []
    for cells, live in rows:
        if live:
            p, sp = claim_patterns(cells[1])
            pats += p
            spans += sp
    return pats, spans


def lane_rows(text, lane):
    """[(cells, live)] for every row of the claims TEXT whose first cell names LANE, a branch: `lane6`, `swfix (mml-coder5)`,
    `mml-coder4 (lane4)`."""
    out = []
    for _, line in table_rows(text):
        cells = split_cells(line)
        if cells and len(cells) == 3 and lane in re.findall(r"[\w.-]+", cells[0]):
            out.append((cells, is_live(cells[2])))
    return out


def staged_uncovered(cwd=None):
    """(lane, staged paths no live row of the lane covers) for the commit being made (m7-retrotool20, retro 2026-12-03 #3). The rows
    are read at HEAD, the new commit's parent, as --range reads them: a claim staged together with its edit is refused here because
    --range would report it later, and the release may share a commit with a last covered edit. docs/claims.md itself is always
    allowed. (None, []) where nothing is checked: a detached HEAD, the integration branch, a merge in progress, and a branch no row
    of docs/claims.md or its archive names."""
    def ask(*args):
        r = subprocess.run(["git", *args], capture_output=True, text=True, cwd=cwd)
        return r.stdout if r.returncode == 0 else ""

    lane = ask("symbolic-ref", "-q", "--short", "HEAD").strip()
    if not lane or lane == integration_branch() or ask("rev-parse", "-q", "--verify", "MERGE_HEAD"):
        return None, []
    rows = lane_rows(ask("show", f"HEAD:{CLAIMS}"), lane)
    if not rows and not lane_rows(ask("show", f"HEAD:{ARCHIVE}"), lane):
        return None, []
    pats, spans = live_patterns(rows)
    staged = git("diff", "--cached", "--no-renames", "--name-only", "-z", cwd=cwd).split("\0")
    return lane, [x for x in staged if x and x != CLAIMS and not covers(pats, spans, x)]


EXEMPT = re.compile(r"(?i)\bno\s+claim\s+rows?\b")


def brief_exemption(text):
    """The brief's explicit claim-row exemption (`**Replace Step 0: NO master merge, no claim rows**`, `No claim row (2.0-only
    files).`; m7-postsweep1, rel10name1 review P3), as the words it said, or None. Only an instruction counts: the phrase must open a
    sentence, a parenthesis, a paragraph or follow `master merge,` / `master merge and`; quoted (`no claim rows`, "no claim rows"),
    and followed by `before` or `->` (a description of a missing row, a test case), it is not one."""
    text = text or ""
    for m in EXEMPT.finditer(text):
        before, after = text[:m.start()], text[m.end():]
        if (before and before[-1] in "`\"'\u201c\u2018") or re.match(r"\s*(?:before\b|->)", after):
            continue
        pre = before.rstrip(" \t*")
        if (not pre.strip() or pre.rstrip()[-1] in ".:!(" or re.search(r"\n[ \t]*\n[ \t*]*$", before)
                or re.search(r"(?i)master\s+merge\s*(?:,|\band)$", pre.rstrip())):
            return " ".join((re.split(r"[.:!]\s|\*\*|\n", before)[-1] + m.group(0)).split())
    return None


def range_findings(base, tip, tid, cwd=None, skip=None, exempt=False):
    """(findings, counts) of the claim-coverage check: for each first-parent non-merge commit in BASE..TIP (merges, i.e. merges of
    master, are skipped), every path it changes (both sides of a rename) must be covered by a LIVE row of TID's own task in
    docs/claims.md as it stood at that commit's parent. docs/claims.md itself is always allowed (the claim, its extensions and the
    release). A row released at the parent is a finding of its own kind: an edit after the release commit. CWD: the repository
    (default the current directory). SKIP(sha, message) -> True leaves a commit out (counted in counts["skipped"]): reportlint's
    [X1] and the command line pass one (attributed_findings) for commits whose subject names another task (C20a). EXEMPT (the brief says
    "no claim rows", `brief_exemption`): a path edit of a commit whose parent holds no row of the task at all is waived (counted in
    counts["waived"]); a task that claimed anyway is judged by its rows as usual."""
    key = task_key(tid)
    if key is None:
        raise ValueError(f"--task {tid}: want mml-m7-NAME-rN, m7-NAME-rN or 'm7-NAME rN'")
    commits = git("rev-list", "--reverse", "--first-parent", f"{base}..{tip}", cwd=cwd).split()
    findings, counts = [], {"commits": 0, "merges": 0, "paths": 0, "skipped": 0, "waived": 0}
    for c in commits:
        parents = git("rev-list", "--parents", "-n", "1", c, cwd=cwd).split()[1:]
        if len(parents) != 1:
            counts["merges"] += 1
            continue
        if skip is not None and skip(c, git("log", "-1", "--format=%B", c, cwd=cwd)):
            counts["skipped"] += 1
            continue
        counts["commits"] += 1
        paths = [x for x in git("diff-tree", "--no-commit-id", "-r", "--no-renames", "--name-only", parents[0], c,
                                cwd=cwd).splitlines() if x]
        shown = subprocess.run(["git", "show", f"{parents[0]}:{CLAIMS}"], capture_output=True, text=True, cwd=cwd)
        rows = own_rows(shown.stdout if shown.returncode == 0 else "", key)
        live = [r for r, ok in rows if ok]
        pats, spans = live_patterns(rows)
        subj = git("log", "-1", "--format=%h %s", c, cwd=cwd).strip()
        for path in paths:
            counts["paths"] += 1
            if path == CLAIMS or covers(pats, spans, path):
                continue
            if not rows and exempt:
                counts["waived"] += 1
                continue
            if not rows:
                why = f"no row of {key} in {CLAIMS} at the parent (claim before the first edit)"
            elif not live:
                why = f"{key}'s row was already released at the parent (an edit after the release commit)"
            else:
                why = f"not in {key}'s LIVE row at the parent (extend the claim in a commit before the edit)"
            findings.append(f"{subj[:70]}: {path}: {why}")
    return findings, counts


# Commit attribution (m7-gateclaims1; moved from reportlint's [X1], m7-reportcarry1 / m7-exrekey1fix1): the task a commit names.
TASK_ATTEMPT_RE = re.compile(r"\b(m7-[A-Za-z0-9-]+?)(?:\s+|-)(r\d+)\b")
SUBJECT_TASK_RE = re.compile(r"\s*(?:\[[^\]]*\]\s*)*(m7-[A-Za-z0-9-]+?)(?:[ -](r\d+))?:")      # `[main] m7-x r2: ...`
# `[docs] subrechdr1fix2: ...`: the project's usual bare-name subject (no `m7-`); a task only when docs/claims.md names it (m7-exrekey1fix1)
BARE_SUBJECT_TASK_RE = re.compile(r"\s*(?:\[[^\]]*\]\s*)+([A-Za-z][A-Za-z0-9-]*?)(?:[ -](r\d+))?:")
# `[main] game_x: ... (m7-x)`: the project's trailing task tag without an attempt (m7-mergebase1), also as the last `; ` item of the
# closing parenthesis, `[st1d] F: ... (no codegen change; m7-x)` (m7-orchtools1: b54d825ab9, bfc2e5b799 were charged to the gated task);
# the text before the `;` may hold one level of parentheses. `(see m7-x)`, `(m7-x; later)` and `(a, m7-x)` are no tag.
TRAILING_TASK_RE = re.compile(r"\((?:(?:[^()]|\([^()]*\))*;\s*)?(m7-[a-z0-9-]*[a-z0-9])\)\s*$")


def _show(cwd, rev_path):
    """`git show REV:PATH` text, or "" (no such file or revision, no tree)."""
    try:
        r = subprocess.run(["git", "show", rev_path], cwd=cwd, capture_output=True)
    except OSError:
        return ""
    return r.stdout.decode("utf-8", errors="replace") if r.returncode == 0 else ""


def _row_tasks(cwd, sha):
    """The own tasks of the rows of docs/claims.md at SHA's parent."""
    rows = table_rows(_show(cwd, f"{sha}^:{CLAIMS}"))
    return [own_task(c) for _, x in rows if (c := split_cells(x)) and len(c) == 3]


def named_task(cwd, sha, subject, own):
    """The task (`m7-NAME rN`) a commit SUBJECT names, or None when it names none: the one it starts with after its `[tag]`
    (`[main] m7-x: ...`, `m7-x r2: ...`), else an attempt named anywhere in it (OWN when that is one of them), else a bare name after
    the `[tag]` (`[docs] x: ...` is m7-x) when it is OWN's name or docs/claims.md at the commit's parent has a row of m7-x
    (m7-exrekey1fix1), else the task of a trailing `(m7-NAME)` or `(...; m7-NAME)` tag (`[main] game_x: ... (m7-x)`, no other task named) when that is OWN's
    name or docs/claims.md at the parent has a row of it (m7-mergebase1: subrec239's code commits on lane6 were charged to the gated
    task). A name without an attempt is OWN's attempt when it is OWN's name, else the latest attempt with a row in
    docs/claims.md at the commit's parent (r1 when none)."""
    m = SUBJECT_TASK_RE.match(subject)
    tasks = None
    if not m:
        named = [f"{x.group(1)} {x.group(2)}" for x in TASK_ATTEMPT_RE.finditer(subject)]
        if named:
            return own if own in named else named[0]

        def known(name):
            nonlocal tasks
            if name == own.split(" ")[0]:
                return True
            if tasks is None:
                tasks = _row_tasks(cwd, sha)
            return any(t and t.split(" r")[0] == name for t in tasks)

        b = BARE_SUBJECT_TASK_RE.match(subject)
        if b and known("m7-" + b.group(1)):
            name, attempt = "m7-" + b.group(1), b.group(2)
        else:
            tag = TRAILING_TASK_RE.search(subject)
            if not tag or len(mentioned(subject)) != 1 or not known(tag.group(1)):
                return None
            name, attempt = tag.group(1), None
    else:
        name, attempt = m.groups()
    if attempt:
        return f"{name} {attempt}"
    if name == own.split(" ")[0]:
        return own
    if tasks is None:
        tasks = _row_tasks(cwd, sha)
    return f"{name} r{max((int(t.split(' r')[1]) for t in tasks if t and t.split(' r')[0] == name), default=1)}"


def commit_task(cwd, sha, subject, own):
    """The task a commit SUBJECT names (named_task), else OWN: reportlint's [X1] attribution."""
    return named_task(cwd, sha, subject, own) or own


# m7-retrotool29 (retro 2026-12-09 #3): on a lane where tasks interleave, another task's commit is attributed to it, not charged to
# the gated task's row, and only when that is unambiguous (fail closed).
# Task ids are lower case: `m7-NAME` and the like are placeholders in a subject, no task (m7-mergebase1: a claim-row subject
# describing the attribution fix itself named `m7-NAME` and failed closed as a second task)
MENTION_RE = re.compile(r"(?<![A-Za-z0-9_-])(m7-[a-z0-9-]*[a-z0-9])(?![A-Za-z0-9_])")
# `m7-x` is the placeholder this file's own comments and messages use for "a task" (`(...; m7-x)`): a mention of it is no second
# task (m7-orchtools1: the subject of b81b4d61e9, which describes the trailing-tag form, failed closed at the task's own tip gate).
# Only a mention: a subject that starts with it (`[tools] m7-x r1: ...`) still names it as its task.
PLACEHOLDER_TASKS = frozenset({"m7-x"})


def mentioned(subject):
    """The task names (`m7-NAME`, attempt suffix `-rN` dropped) a SUBJECT mentions anywhere, the placeholder `m7-x` left out."""
    return {re.sub(r"-r\d+$", "", m) for m in MENTION_RE.findall(subject)} - PLACEHOLDER_TASKS


def _diff_paths(cwd, sha):
    return [x for x in git("diff-tree", "--no-commit-id", "-r", "--no-renames", "--name-only", f"{sha}^", sha,
                           cwd=cwd).splitlines() if x]


def claim_row_task(cwd, sha, own):
    """The one other task whose claim rows a commit adds, edits or releases (every changed row is
    that task's), else None: a claim-row commit of another task names it even when its subject does not."""
    diff = git("diff", "--no-color", "-U0", f"{sha}^", sha, "--", CLAIMS, cwd=cwd)
    tasks = set()
    for line in diff.splitlines():
        if line[:1] in "+-" and not line.startswith(("+++", "---")) and line[1:].lstrip().startswith("|"):
            cells = split_cells(line[1:])
            tasks.add(own_task(cells) if cells and len(cells) == 3 else None)
    return tasks.pop() if len(tasks) == 1 and None not in tasks and own not in tasks else None


def covering_task(cwd, sha, own, paths, tip_lanes):
    """Use the pre-edit snapshot, before a later release or archive can hide a task.

    Even a release bundled with the edit still has a live parent row. A claim
    already closed there cannot authorize an edit, nor can a later extension.
    Only the gated lane's identity can come from a later snapshot.
    """
    paths = [p for p in paths if p != CLAIMS]
    if not paths:
        return None
    parent = _show(cwd, f"{sha}^:{CLAIMS}")
    rows = own_rows(parent, own)
    # A released row still identifies the lane for a subsequent task's edit.
    lanes = {c[0] for c, _ in rows} or tip_lanes()
    pats, spans = live_patterns(rows)
    if len(lanes) != 1 or any(covers(pats, spans, p) for p in paths):
        return None
    candidates = {}
    for _, line in table_rows(parent):
        cells = split_cells(line)
        if cells and len(cells) == 3 and cells[0] in lanes and is_live(cells[2]):
            task = own_task(cells)
            if task and task != own:
                candidates.setdefault(task, []).append((cells, True))
    matches = []
    for task, claims in candidates.items():
        pats, spans = live_patterns(claims)
        if all(covers(pats, spans, p) for p in paths):
            matches.append(task)
    return matches[0] if len(matches) == 1 else None


def attributed_findings(base, tip, tid, cwd=None, exempt=False):
    """(findings, counts, others) of range_findings over BASE..TIP with each commit judged against the claim rows of the task it
    belongs to: the task its subject names (named_task), or for a commit changing only docs/claims.md the one other task whose
    rows it changes (claim_row_task), else a unique covering_task, else TID.
    OTHERS: [(sha, task, how)] (the shape reportlint unpacks).

    Another task's commit (m7-retrotool29): when it touches only that task's LIVE-claimed paths it is that task's, no finding.
    Fail closed, one finding with the reason: its subject names a second task (`m7-` names other than the one it is attributed
    to, the gated task's included), or it touches a path the gated task's own LIVE row claims at its parent. A subject attributed
    to the gated task itself that names a second task fails closed the same way (m7-retrotool29fix1); one naming only the gated
    task is judged against the gated task's rows as before; so is one whose other names have no claim row anywhere (has_row:
    a subject that quotes an example name, m7-orchtools1: a task that never claimed a file owns no commit, and the gated task's
    own row is the strict reading; a commit attributed to ANOTHER task keeps failing closed on any second name). Otherwise it is
    judged by range_findings over SHA^..SHA against ITS rows (no EXEMPT), as before. reportlint's [X1] and the CLI both run it."""
    own = task_key(tid)
    if own is None:
        raise ValueError(f"--task {tid}: want mml-m7-NAME-rN, m7-NAME-rN or 'm7-NAME rN'")
    others, ambiguous, order = [], [], []
    lanes = rowed = None

    def tip_lanes():
        nonlocal lanes
        if lanes is None:
            lanes = {c[0] for c, _ in own_rows(_show(cwd, f"{tip}:{CLAIMS}"), own)}
            if not lanes:
                lanes = {c[0] for c, _ in own_rows(_show(cwd, f"{tip}:{ARCHIVE}"), own)}
        return lanes

    def has_row(name, sha):
        """Whether a claim row of task NAME (any attempt) exists: docs/claims.md at SHA's parent or at the tip, or the archive
        at the tip. No readable claims table at the tip: yes (fail closed)."""
        nonlocal rowed
        if rowed is None:
            live = table_rows(_show(cwd, f"{tip}:{CLAIMS}"))
            if not live:
                return True
            rowed = {t.split(" ")[0] for _, x in live + table_rows(_show(cwd, f"{tip}:{ARCHIVE}"))
                     if (c := split_cells(x)) and len(c) == 3 and (t := own_task(c))}
        return name in rowed or any(t and t.split(" ")[0] == name for t in _row_tasks(cwd, sha))

    def skip(sha, message):
        order.append(sha)
        subject = message.split("\n", 1)[0]
        task, how = named_task(cwd, sha, subject, own), "subject"
        if task is None:
            paths = _diff_paths(cwd, sha)
            changed = claim_row_task(cwd, sha, own) if CLAIMS in paths else None
            task, how = changed if paths == [CLAIMS] else None, "claim row"
            if task is None and not mentioned(subject):
                task, how = covering_task(cwd, sha, own, paths, tip_lanes), "coverage"
                if CLAIMS in paths and task != changed:
                    return False
        if task is None:
            return False
        # m7-retrotool29fix1: two distinct task names fail closed before the own-task return (a subject that selects OWN and
        # names another task too is not plainly the gated task's); a subject naming only OWN keeps ordinary own coverage
        extra = sorted(mentioned(subject) - {task.split(" ")[0]})
        if task == own:
            extra = [x for x in extra if has_row(x, sha)]
        if task == own and not extra:
            return False
        if extra:
            ambiguous.append((sha, f"its subject names {task} and also {', '.join(extra)}"))
            return True
        others.append((sha, task, how))
        return True

    found, counts = range_findings(base, tip, own, cwd=cwd, skip=skip, exempt=exempt)
    for sha, task, _how in others:
        shown = subprocess.run(["git", "show", f"{sha}^:{CLAIMS}"], capture_output=True, text=True, cwd=cwd)
        pats, spans = live_patterns(own_rows(shown.stdout if shown.returncode == 0 else "", own))
        mine = [p for p in _diff_paths(cwd, sha) if p != CLAIMS and covers(pats, spans, p)]
        if mine:
            ambiguous.append((sha, f"its subject names {task}, but it touches {', '.join(mine[:3])}"
                                   f"{' ...' if len(mine) > 3 else ''}, which {own}'s own LIVE row claims"))
            continue
        found += range_findings(f"{sha}^", sha, task, cwd=cwd)[0]
    for sha, why in sorted(ambiguous, key=lambda a: order.index(a[0])):
        subj = git("log", "-1", "--format=%h %s", sha, cwd=cwd).strip()
        found.append(f"{subj[:70]}: ambiguous attribution: {why} (fail closed: not attributed; settle it by hand, e.g. "
                     "a `reportlint ack [X1]` line naming the task that owns it)")
    keep = {sha for sha, _why in ambiguous}
    return found, counts, [o for o in others if o[0] not in keep]


def describe_others(others, limit=20):
    """`SHA: other task (<task>)` per attributed commit (the CLI and reportlint's [X1-info])."""
    suffix = {"claim row": "; claim-row commit", "coverage": "; unique parent claim"}
    out = [f"{sha[:10]}: other task ({task})" + suffix.get(how, "")
           for sha, task, how in others[:limit]]
    return ", ".join(out) + (f", ... {len(others) - limit} more" if len(others) > limit else "")


def scope_items(cell, key):
    """The `; `-separated scope items of a row's scope cell, after its `KEY ...: ` lead-in.

    --add compares a new scope with these items exactly, so `opening_flight_scene.c` still extends a row naming
    `src/ovl/st02/opening_flight_scene.c`, and `foo.c` a row naming `foo.c (Func_a only)` (slcmd1 review P3 3).
    """
    body = cell
    if body.startswith(key):
        rest = body[len(key):]
        colon = rest.find(": ")
        if colon >= 0:
            body = rest[colon + 2:]
    return [item.strip() for item in body.split("; ")]


def edit_claim(text, task, lane, scope=None, release=False):
    """Add/extend one lane's live row, or release its exact task; preserve other rows.

    This does not archive or stage: released rows stay until the normal sweep.
    Validation happens before the caller writes anything.
    """
    key = task_key(task)
    if not key:
        raise ValueError("task must name an attempt, e.g. mml-m7-demo-r1")
    if not lane or lane == "HEAD":
        raise ValueError("use --lane on a detached HEAD")
    if check(text):
        raise ValueError("claims table is malformed; repair it before editing")
    if not release and (not scope or not scope.strip()):
        raise ValueError("--add needs a nonempty scope")
    for value in (lane, scope or ""):
        if "\n" in value or "\r" in value or len(split_cells(f"| {value} | x | y |") or []) != 3:
            raise ValueError("lane/scope must fit one Markdown cell (escape pipes)")
    lines = text.splitlines(keepends=True)
    found = []
    for n, row in table_rows(text):
        cells = split_cells(row)
        if cells[0] == lane and own_task(cells) == key:
            found.append((n - 1, cells))
    if len(found) > 1:
        raise ValueError("multiple rows for this lane/task; repair before editing")
    if found:
        i, cells = found[0]
        if release:
            if not is_live(cells[2]):
                return text  # already closed: keep its state text (and any annotation) as it is
            cells[2] = "released"
        elif not is_live(cells[2]):
            raise ValueError("task row is already closed; use a new attempt")
        elif scope.strip() not in scope_items(cells[1], key):
            cells[1] += "; " + scope.strip()
        else:
            return text
        # Keep a row's optional marker and its newline.
        marker = MARKER.search(lines[i].rstrip("\n"))
        suffix = marker.group(0).rstrip() if marker else ""
        lines[i] = "| " + " | ".join(cells) + " |" + suffix + "\n"
    elif release:
        raise ValueError("no row for this lane/task; nothing released")
    else:
        i = text.splitlines().index(HEADER) + 2
        while i < len(lines) and split_cells(lines[i]) is not None:
            i += 1
        if i and not lines[i - 1].endswith("\n"):
            lines[i - 1] += "\n"
        lines.insert(i, f"| {lane} | {key}: {scope.strip()} | live |\n")
    result = "".join(lines)
    if check(result):
        raise ValueError("edit would leave a malformed table")
    return result


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    edits = ap.add_mutually_exclusive_group()
    edits.add_argument("--add", metavar="SCOPE", help="add/extend this task's live row; needs --task; edits FILE, no staging or archive")
    edits.add_argument("--release", metavar="ID", help="release exactly this lane/task's row; no archive or staging")
    ap.add_argument("--lane", help="with --add/--release: lane (default current git branch)")
    ap.add_argument("--staged", action="store_true")
    ap.add_argument("--staged-coverage", action="store_true", help="pre-commit: the staged paths must be in a live row of this "
                    "branch's lane (no check on the integration branch, a detached HEAD, a merge or a branch that is no lane)")
    ap.add_argument("--ours", metavar="OURS", help="refuse union copies of rows OURS has (mergetip.sh)")
    ap.add_argument("--stale", action="store_true", help="report the rows of done, merged tasks still not released")
    ap.add_argument("--tasks", metavar="FILE", help="with --stale: `ID STATE` lines instead of `servbot show`")
    ap.add_argument("--rev", default=integration_branch(), help="with --stale: the branch whose log must name the task (default: the configured integration branch)")
    ap.add_argument("--archive", action="store_true", help="the sweep: move released rows to docs/claims-archive.md")
    ap.add_argument("--servbot", action="store_true", help="with --archive: also rows whose task is finished in Servbot")
    ap.add_argument("--archive-file", metavar="PATH", help="the archive FILE is compared with (default: docs/claims-archive.md "
                    "when FILE is docs/claims.md or --staged, else none)")
    ap.add_argument("--range", metavar="BASE..TIP", help="claim coverage: every path each own commit of the range changes must "
                    "be in the LIVE row, as it stood at that commit's parent, of the task the commit belongs to: the one its subject names, "
                    "including an original named by a fix, else the task whose claim alone changes, else the unique other same-lane "
                    "task covering all non-claim paths at the parent (even if later released or archived). Own overlap, multiple "
                    "or no matches keep --task. A release never authorizes a later edit.")
    ap.add_argument("--task", metavar="ID", help="with --add/--range: the task (mml-m7-NAME-rN, m7-NAME-rN or 'm7-NAME rN')")
    ap.add_argument("--brief", metavar="BRIEF", help="with --range: the task's brief; its explicit \"no claim rows\" waives the "
                    "edits of commits whose parent holds no row of the task (m7-postsweep1)")
    ap.add_argument("file", nargs="?", default=CLAIMS)
    args = ap.parse_args()
    if args.add is not None or args.release is not None:
        if (args.staged or args.staged_coverage or args.ours or args.stale or args.tasks or args.archive
                or args.servbot or args.range or args.brief or (args.release and args.task)):
            ap.error("--add/--release cannot be combined with check/archive/range modes")
        if args.add is not None and not args.task:
            ap.error("--add needs --task ID")
        lane = args.lane
        if lane is None:
            lane = subprocess.run(["git", "branch", "--show-current"], check=True,
                                  capture_output=True, text=True).stdout.strip()
        try:
            with open(args.file, encoding="utf-8") as f:
                old = f.read()
            new = edit_claim(old, args.release or args.task, lane, args.add, args.release is not None)
            apath = args.archive_file or (ARCHIVE if args.file == CLAIMS else None)
            archive = read_or_empty(apath) if apath else None
            if archive is not None and (check(archive) or archived_copies(new, archive)):
                raise ValueError("archive conflict: run the separate --archive sweep first")
            if new != old:
                with open(args.file, "w", encoding="utf-8") as f:
                    f.write(new)
        except (OSError, ValueError) as e:
            print(f"claimslint: edit: {e}", file=sys.stderr)
            return 2
        print(f"claimslint: {'released' if args.release else 'live'}: {args.release or args.task} ({lane}); "
              f"{args.file}; {'updated' if new != old else 'unchanged'}; not staged")
        return 0
    if args.lane:
        ap.error("--lane requires --add or --release")
    if args.staged_coverage:
        lane, paths = staged_uncovered()
        for path in paths:
            print(f"claimslint: {path}: no live row of {lane} in {CLAIMS} at HEAD covers this staged path", file=sys.stderr)
        if paths:
            print(f"claimslint: add each path above to the task's LIVE row in {CLAIMS} and commit that row first, in its own commit; "
                  "then commit the edit", file=sys.stderr)
        return 1 if paths else 0
    if args.range or args.task:
        if not (args.range and args.task) or ".." not in args.range:
            print("claimslint: --range BASE..TIP and --task ID go together", file=sys.stderr)
            return 2
        base, tip = args.range.split("..", 1)
        exempt = None
        if args.brief:
            try:
                with open(args.brief, encoding="utf-8", errors="replace") as f:
                    exempt = brief_exemption(f.read())
            except OSError as e:
                print(f"claimslint: --brief: {e}", file=sys.stderr)
                return 2
        try:
            findings, n, others = attributed_findings(base, tip or "HEAD", args.task, exempt=bool(exempt))
        # an OSError (git itself not runnable) is an error like a git failure: exit 2, never a traceback (m7-retrotool29fix2)
        except (ValueError, subprocess.CalledProcessError, OSError) as e:
            print(f"claimslint: --range: {getattr(e, 'stderr', None) or e}".strip(), file=sys.stderr)
            return 2
        for f in findings:
            print(f"claimslint: range: {f}")
        if others:
            print(f"claimslint: --range: {len(others)} commit(s) of other tasks judged against their own claim rows "
                  + ("(by subject or coverage): " if any(h == "coverage" for _, _, h in others) else "(by subject): ")
                  + describe_others(others))
        if exempt:
            print(f"claimslint: --range: the brief exempts claim rows (\"{exempt[:100]}\"): {n['waived']} path edit(s) of "
                  "commits with no row of the task waived")
        print(f"claimslint: --range {args.range}: {n['commits']} own commit(s), {n['merges']} merge(s) skipped, "
              f"{n['paths']} path edit(s), {len(findings)} finding(s)")
        return 1 if findings else 0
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
