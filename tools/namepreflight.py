#!/usr/bin/env python3
"""Naming preflight: did a rename in this range reach a file another lane had claimed? (retro 2026-11-21, proposal 1)

    .venv/bin/python tools/namepreflight.py BASE..TIP [--skipped REPORT] [--master REF] [--lane NAME] [--all] [--table-only] [--repo DIR]

For every symbol rename the lane made in `BASE..TIP` (old -> new) it lists each file the rename changed (the
`config/symbols.*.txt` file that records it included) and, for each file, **every** `docs/claims.md` row that covered the file
at the rename commit's parent, whatever its state or lane (two rows with one lane and scope are two rows), plus each other
lane's open claim on master (`--master`, default `master`; pass an older master commit to replay a past review). Each row
gets a disposition:

- `released at SHA (done[, after the rename])`: the row was already closed at the rename commit's parent; SHA is the
  first-parent master commit that brought that closed line in (`released (closed at the parent)` when master never had
  it). Only the claims table releases a row, and only at or before the rename: a merge or commit subject naming the task
  does not, nor does master closing the row later.
- `own lane`: the lane's own (`--lane`, default the current branch) row, open at the parent; not counted.
- `UNRELEASED`: open at the parent (or open on master): counted, exit 1, whatever follows. Annotations: `reverted in SHA`
  (a later commit in the range renamed it back in that file) / `reverts SHA` (this commit is that rename back), and
  `(closed on master later at SHA)` or `(removed on master later at SHA)`.
- `unclaimed`: no row covers the file.

`--all` and `--table-only` are accepted and do nothing (since m7-namepreflight1fix every row is listed and only the table
releases one). A row's state is open when its first clause (up to `:`, `;` or `(`) starts with in progress, in review,
review, open, claimed... or holds "in review", "in progress" or "awaiting"; any other state is closed.

Renames are read from the `config/symbols.*.txt` diff (an added `name = 0xADDR;` line; the old name is the removed line at
that address, else the default `func_ADDR` / `D_ADDR`) and from the source diff (paired -/+ lines that differ only in
identifiers, kept when one side is a symbols rename or the old name is a default `func_`/`D_`/`jtbl_` name). Only the lane's
own commits count (first-parent, no merges); the renames that merges brought in are listed as inherited, one line per
merge, not checked and not counted. A renamed path (`git mv`) pairs to its base blob: the claims are checked for both paths.

A claim row covers a file when its scope names it: a full `src/...` path, an exact `config/symbols.*.txt` path, a
directory `src/.../`, `UNIT/FILE` or ``UNIT `FILE` `` (UNIT one of st00..st1e, shl_02..shl_0d, support, main, logo), or a
bare file name (resolved in the unit named last before it in the row, else in any unit), unless the mention sits in an
exclusion list (`not X`, `except X, Y`, up to the next `;` or `)`). A row that names only a unit or only an address covers
no file.

`--skipped REPORT`: also list every file the report's deferrals name, with its open claims on master. Deferrals are the
lines under a heading naming deferrals or skipped files (`## Deferrals`, `### Skipped files`) up to the next heading, and
elsewhere only rows starting `Deferred:`, `Deferral:` or `Skipped:` (as a bullet, a table row's first cell or in bold too)
or a table row whose whole first cell is that label (`| Skipped | ... |`); a label without a colon or cell end is prose.

`--evidence` (m7-claimevid1, fixed in m7-claimevid1fix): the stale-claim rule (docs/lane-rules.md, "Stale claims",
orchestrator 2026-11-22) decided and cited by the tool, in place of the disposition table; its verdict is the one that governs
naming deferrals. One row per (renamed file, claim row) pair the rename reached, each row carried with its own revision, line,
text and state (never looked up again by lane and scope), judged at the file's earliest rename commit: the file and rename
commit, the row as `docs/claims.md:N at MASTER` (or at the rename's parent when master no longer has that line), lane / task,
the verdict and its citations. Servbot is read with `servbot ls --all --json` (servbot_tasks(), which the tests fake; the
orchestrator accepted it in place of `servbot show`): the task's latest attempt (ids `[mml-][m7-]NAME[-rN]`), its last review's
verdict, the open fix rounds (`NAME[-]fix*`, every state but done, cancelled included; `--task` itself excepted only for this
lane's own row and only when Servbot records it in `--lane`; m7-claimevid1fix2; since fix3 never: an open fix round blocks
its parent's row even when it is `--task`, only its own claim row is exempt). `--task` is matched against Servbot ids
exactly (fix3: no spelling fallback; an unknown id, or one two records hold, matches nothing). The task name
is a whole token in subjects: `-` belongs to names, so `m7-foo` is not `m7-foo-bar`, `foo-2` is not `foo`, `foo` is not
`foo50` or `foofix`; around it only `mml-`, `m7-` and `-rN`. The landing: the task's commits are the non-merge commits on master
or a branch whose subject names it, leaving out claim announcements (`[docs] Claim ...`, `[docs] claims: ...`), reverts and the
lane's own first-parent commits in the range (commits a merge brought in stay the task's; a task commit straight on master's
first-parent line is its own landing); all must be on master, and the landing is the earliest first-parent
master commit holding them all; with none, the earliest first-parent master merge whose title names it. A landing or task commit
master reverts is none. Verdicts: `own-lane` (the row's lane is `--lane`: this task's own row, the row's task and attempt
(none = r1) exactly `--task` and Servbot's lane for it `--lane`; or clause (i), the row's own attempt (one record, never a
later or the latest attempt) and every other attempt but `--task` done with no open fix round), `pre-log` (clause ii: no
Servbot record or one with a valid creation time before 2026-10-23 (a missing, empty, zero or malformed time is unknown and
never pre-log, fix3), no date in the
row on or after 2026-10-23, positive proof of age (that record, a row date, or the first master subject naming the task, before
2026-10-23), a landing, no open fix round, and the row's state starts with done, merged or released and holds no negation,
waiting or open word anywhere in the cell),
`released` (base rule: done, a landing, no open fix round, and the landing is an ancestor of the rename commit),
`late-release` (clause iii, only with `--late STEP0 --base BASE --task ID`, `--late` without `--base` exits 2: the base rule
holds now, the landing is an ancestor of TIP, and STEP0 is this fix round's own master merge: exactly BASE (fix3), `--task` a
Servbot task of `--lane` with a valid start time, STEP0 the first master merge on the lane's whole first-parent line (never
cut at the range) committed at or after the task's Servbot start (a later master merge never qualifies),
its second parent a first-parent master commit holding the landing, its first parent holding the rename and not
the landing, its re-merge clean in every path the claim covers) and `LIVE` (any other row, an own-lane row whose clause (i) does
not hold included: counted, exit 1; missing or ambiguous input always gives LIVE). A preflight sha is never cited. Last line `namepreflight: OK evidence (...)` or
`namepreflight: LIVE N claim row(s) ...`; a Servbot error exits 2. Tests: tests/test_namepreflight_evidence.py.
All of the above is `--rule base`. Since m7-harden3 the default is `--rule 23`, ruling 23 as clarified 2026-11-22 21:35
(.team/orch/stale-claim-rule.md): another lane's row is `LIVE` when its task by exact id and attempt is queued or running now
(those two states only, m7-harden4), when a fix round of it (`NAME[-]fix*`) is, or when the latest finished review with a
verdict of the task or of a fix round said CHANGES (a queued, running or verdict-less review leaves it in effect) and the
work is not in master: no master subject names the task (announcements and reverts left out) and no tip of the task or a fix
round is merged in `servbot tip ls --all` with its revision an ancestor of master; else `historical`, and a task absent from `servbot ls --all` is historical too. Only a failing Servbot call is
unknown: every row `LIVE` (exit 1, not 2). This lane's own rows are `own-lane`. `--late` needs `--rule base`.

Output: a Markdown table to paste into a naming report (file | rename | claim row | lane/task | disposition), then the
inherited and skipped lists. Last line `namepreflight: OK ...` (exit 0) or `namepreflight: UNRELEASED ...` (exit 1);
exit 2 on a usage or git error. Standard library only; claim rows are parsed with tools/claimslint.py, git runs through
tools/branchclash.py's helper. Tests: tests/test_namepreflight.py.
"""
import argparse
import math
import datetime
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import branchclash  # noqa: E402
import claimslint  # noqa: E402

CLAIMS = claimslint.CLAIMS
SYMBOL_LINE = re.compile(r"^([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]{8})\s*;(.*)$")
DEFAULT_NAME = re.compile(r"^(func|D|jtbl)_[0-9A-F]{8}$")
TOKEN = re.compile(r"[A-Za-z_]\w*|\S")
IDENT = re.compile(r"^[A-Za-z_]\w*$")
UNIT = r"(?:st[0-9a-f]{2}|shl_[0-9a-f]{2}|support|main|logo)"
FILE = r"[A-Za-z0-9_]+\.[ch]"
FULL_PATH = re.compile(r"\bsrc/[A-Za-z0-9_/]+\.[ch]\b")
# An exact symbols file (fix2 item 2): the whole path token, so `config/symbols.us.main.txt.bak` or `x/config/...` is not
# `config/symbols.us.main.txt` (fix3 item 2); a sentence-ending `.` after it is still allowed. m7-checkhard5 #3: dot-separated
# non-empty name parts only (`config/symbols.us..main.txt` is none), and no other suffix (`.txt..bak`, `.txt~`, `.txt.~1~`).
SYMBOLS_PATH = re.compile(r"(?<![\w/.~-])config/symbols(?:\.[A-Za-z0-9_]+)+\.txt(?![\w/~+-]|\.[^\s`'\")\]])")
UNIT_FILE = re.compile(rf"\b({UNIT})(?:/|\s+`)({FILE})\b")
UNIT_WORD = re.compile(rf"\b({UNIT})\b")
BARE_FILE = re.compile(rf"(?<![/\w])({FILE})\b")
# A row is open while its state's first clause (up to the first `:`, `;` or `(`) says the work is running or waiting for review or merge; any other state (done, released,
# dropped, code done, retries complete...) is closed, and its closing is proved by finding that state's line on master.
OPEN_START = ("in progress", "in review", "review", "open", "claimed", "queued", "parked", "blocked", "committed", "waiting")
OPEN_ANYWHERE = ("in review", "in progress", "awaiting")
EXCLUDE = re.compile(r"\b(?:not|except|excluding|without)\b")
DIR_PATH = re.compile(r"\bsrc/(?:[A-Za-z0-9_]+/)+(?![A-Za-z0-9_.])")
TASK = re.compile(r"\bm7-[A-Za-z0-9_-]+(?: r\d+)?")
SOURCE_PREFIXES = ("src/", "include/", "tools/", "tests/", "config/", "docs/", "redux/")


class Error(Exception):
    pass


def git(repo, *args, check=True):
    try:
        return branchclash.git(repo, *args, check=check).stdout
    except RuntimeError as e:
        raise Error(str(e)) from e


def unit_dir(unit):
    return f"src/{unit}" if unit in ("main", "logo") else f"src/ovl/{unit}"


def excluded(scope, pos):
    """A mention inside an exclusion list (`not X`, `except X, Y`) up to the next `;` or `)`."""
    last = None
    for m in EXCLUDE.finditer(scope, 0, pos):
        last = m
    return last is not None and not any(c in scope[last.end():pos] for c in ";)")


def row_patterns(scope):
    """What files a claim scope names: ('path', p) exact, ('unit', dir, base), ('any', base)."""
    pats, spans = set(), []
    for m in (*FULL_PATH.finditer(scope), *SYMBOLS_PATH.finditer(scope)):
        spans.append(m.span())
        if not excluded(scope, m.start()):
            pats.add(("path", m.group(0)))
    for m in DIR_PATH.finditer(scope):
        spans.append(m.span())
        if not excluded(scope, m.start()):
            pats.add(("dir", m.group(0)))
    for m in UNIT_FILE.finditer(scope):
        spans.append(m.span(2))
        if not excluded(scope, m.start()):
            pats.add(("unit", unit_dir(m.group(1)), m.group(2)))
    for m in BARE_FILE.finditer(scope):
        if any(a <= m.start() < b for a, b in spans) or excluded(scope, m.start()):
            continue
        units = UNIT_WORD.findall(scope[:m.start()])
        base = m.group(1)
        unit = units[-1] if units else None
        if unit and not (unit == "main" and not base.startswith("game_")):
            pats.add(("unit", unit_dir(unit), base))
        else:
            pats.add(("any", base))
    return pats


def covers(pats, path):
    for p in pats:
        if p[0] == "path" and p[1] == path:
            return True
        if p[0] == "unit" and path == f"{p[1]}/{p[2]}":
            return True
        if p[0] == "dir" and path.startswith(p[1]):
            return True
        if p[0] == "any" and (path == p[1] or path.endswith("/" + p[1])):
            return True
    return False


def claim_rows(text):
    """(line number, lane, scope, state, raw line) for each row of the claims table."""
    lines = text.split("\n")
    try:
        head = lines.index(claimslint.HEADER)
    except ValueError:
        return []
    rows = []
    for n, line in enumerate(lines[head + 2:], head + 3):
        cells = claimslint.split_cells(line)
        if cells is None:
            continue
        if len(cells) == 3:
            rows.append((n, cells[0], cells[1], cells[2], line))
    return rows


def is_closed(state):
    s = re.split(r"[:;(]", state.lower(), maxsplit=1)[0]
    return not (s.startswith(OPEN_START) or any(w in s for w in OPEN_ANYWHERE))


def lane_names(lane):
    return set(re.findall(r"[A-Za-z0-9_-]+", lane))


def task_of(scope):
    m = TASK.search(scope)
    return m.group(0) if m else cell(scope, 40)


def cell(text, limit=70):
    text = text.replace("|", "\\|")
    return text if len(text) <= limit else text[:limit - 1] + "…"


class Repo:
    def __init__(self, path, master):
        self.path, self.master = path, master
        self._claims, self._release = {}, {}
        self._added = self._removed = None
        self._anc = {}
        self._fp_pos = {}  # first-parent master commit -> position (1 = oldest)

    def claims_at(self, rev):
        if rev not in self._claims:
            text = git(self.path, "show", f"{rev}:{CLAIMS}", check=False)
            self._claims[rev] = [(n, la, sc, st, raw, row_patterns(sc)) for n, la, sc, st, raw in claim_rows(text)]
        return self._claims[rev]

    def history(self):
        """From master's first-parent history of the claims file (one `git log -p`, merges diffed against their first
        parent): {line: the first-parent commit that first added it} and {line: the last one that removed it}. A line a
        lane added reaches master in the merge that brought the lane in, so that merge is the one found."""
        if self._added is None:
            for i, sha in enumerate(git(self.path, "log", self.master, "--first-parent", "--reverse",
                                        "--format=%H").split(), 1):
                self._fp_pos[sha] = i
            self._added, self._removed, commit, n = {}, {}, None, 0
            out = git(self.path, "log", self.master, "--first-parent", "--diff-merges=first-parent", "--reverse", "-p",
                      "-U0", "--format=C %H", "--", CLAIMS)
            for line in out.splitlines():
                if line.startswith("C "):
                    commit = line[2:].strip()
                    n = self._fp_pos.get(commit, n)
                elif line.startswith("+|"):
                    self._added.setdefault(line[1:], (n, commit))
                elif line.startswith("-|"):
                    self._removed[line[1:]] = (n, commit)
        return self._added, self._removed

    def closing_merge(self, line):
        """The first-parent master commit (the merge) that brought `line` into master's claims, or None."""
        hit = self.history()[0].get(line)
        return hit[1] if hit else None

    def is_ancestor(self, a, b):
        key = (a, b)
        if key not in self._anc:
            self._anc[key] = branchclash.git(self.path, "merge-base", "--is-ancestor", a, b, check=False).returncode == 0
        return self._anc[key]

    def release(self, lane, scope, at=None):
        """('released', sha or None, how) or ('open', None, note) for the claim (lane, scope).

        Only the claims table releases a row, and only at or before the rename: `at` = (rev, raw line, state) of the row at
        the rename commit's parent. A row closed there is released (sha = the first-parent master merge that brought that
        closed line in, None when master never had it). A row open there, or a row only master shows (`at` None), is open;
        `note` says when master closed or removed it later (an annotation only: a later closing does not release it). A merge
        or commit subject naming the row's task never releases it (review of m7-namepreflight1, item 1)."""
        key = (lane, scope, at[:2] if at else None)  # by row identity: the parent and the raw line (fix2 item 1)
        if key in self._release:
            return self._release[key]
        if at and is_closed(at[2]):
            res = ("released", self.closing_merge(at[1]), "done")
        else:
            note = None
            now = [r for r in self.claims_at(self.master) if r[1] == lane and r[2] == scope]
            if now and not any(not is_closed(r[3]) for r in now):
                merge = self.closing_merge(now[0][4])
                note = f"closed on {self.master} later at {merge[:10]}" if merge else None
            elif not now:
                gone = [nc for line, nc in self.history()[1].items()
                        if (lambda x: x and x[:2] == [lane, scope])(claimslint.split_cells(line))]
                note = f"removed on {self.master} later at {max(gone)[1][:10]}" if gone else None
            res = ("open", None, note)
        self._release[key] = res
        return res


def symbol_renames(diff_text):
    """{symbols file path: set of (old, new)} from a diff of config/symbols.*.txt."""
    removed, added, cur = {}, {}, None
    for line in diff_text.splitlines():
        if line.startswith("+++ ") or line.startswith("--- "):
            cur = line[6:] if line.startswith("+++ b/") else cur
            continue
        if line[:1] in "+-":
            m = SYMBOL_LINE.match(line[1:].strip())
            if m:
                (added if line[0] == "+" else removed)[(cur, m.group(2).upper())] = (m.group(1), m.group(3))
    pairs = {}
    for key, (name, rest) in added.items():
        if key in removed:
            old = removed[key][0]
        else:
            old = ("func_" if "type:func" in rest else "D_") + key[1]
        if old != name and key[0]:
            pairs.setdefault(key[0], set()).add((old, name))
    return pairs


def file_diffs(diff_text):
    """{path: [(removed lines, added lines), ...]} per hunk block, from a -U0 diff."""
    out, path, rem, add = {}, None, [], []

    def flush():
        if path is not None and (rem or add):
            out.setdefault(path, []).append((list(rem), list(add)))
        rem.clear()
        add.clear()

    for line in diff_text.splitlines():
        if line.startswith("diff --git "):
            flush()
            path = None
        elif line.startswith("+++ "):
            path = line[6:] if line.startswith("+++ b/") else path
        elif line.startswith("--- "):
            if line.startswith("--- a/"):
                path = line[6:]
        elif line.startswith("@@"):
            flush()
        elif line.startswith("-"):
            if add:
                flush()
            rem.append(line[1:])
        elif line.startswith("+"):
            add.append(line[1:])
    flush()
    return out


def line_pairs(rem, add):
    pairs = set()
    if len(rem) != len(add):
        return pairs
    for a, b in zip(rem, add):
        ta, tb = TOKEN.findall(a), TOKEN.findall(b)
        if len(ta) != len(tb):
            continue
        diff = [(x, y) for x, y in zip(ta, tb) if x != y]
        if diff and all(IDENT.match(x) and IDENT.match(y) for x, y in diff):
            pairs |= set(diff)
    return pairs


def commit_renames(repo, commit, known=()):
    """{path: set of (old, new)} for one commit, plus {new path: base path} for renamed paths."""
    parent = f"{commit}^"
    sym = symbol_renames(git(repo, "diff", "-U0", parent, commit, "--", "config/"))
    diff = git(repo, "diff", "-U0", "-M", parent, commit)
    moved = {}
    for line in git(repo, "diff", "-M", "--name-status", parent, commit).splitlines():
        parts = line.split("\t")
        if parts[0].startswith("R") and len(parts) == 3:
            moved[parts[2]] = parts[1]
    sym_pairs = {p for pairs in sym.values() for p in pairs}
    sym_names = {o for o, _ in sym_pairs} | {n for _, n in sym_pairs}
    undo = {(n, o) for o, n in known}  # a later commit renaming back (a revert) pairs new -> old
    out = {path: set(pairs) for path, pairs in sym.items()}  # the symbols file itself is a renamed file (item 3)
    for path, blocks in file_diffs(diff).items():
        if not path.startswith(SOURCE_PREFIXES) or path.startswith("config/symbols."):
            continue
        found = set()
        for rem, add in blocks:
            for old, new in line_pairs(rem, add):
                if old in sym_names or new in sym_names or DEFAULT_NAME.match(old) or (old, new) in undo:
                    found.add((old, new))
            rtext, atext = "\n".join(rem), "\n".join(add)
            for old, new in sym_pairs:
                if re.search(rf"\b{re.escape(old)}\b", rtext) and re.search(rf"\b{re.escape(new)}\b", atext):
                    found.add((old, new))
        if found:
            out[path] = found
    return out, moved


DEFER_HEADING = re.compile(r"^\s*#+\s.*\b(?:deferr\w*|skipped)\b", re.I)
# An explicit deferral row needs a colon after its label or the label as a whole table cell (fix2 item 3): `Skipped:`,
# `- **Deferred:**`, `| Skipped |`; "Skipped running tests for ..." is not one.
_DEFER_LABEL = r"(?:\*\*|`)?(?:deferred|deferral|deferrals|skipped)(?:\*\*|`)?\s*"
DEFER_ROW = re.compile(rf"^\s*(?:(?:[-*]\s+|\|\s*)?{_DEFER_LABEL}:|\|\s*{_DEFER_LABEL}\|)", re.I)


def deferral_lines(text):
    """The report's deferrals (item 4): every line under a heading naming deferrals or skipped files (`## Deferrals`,
    `### Skipped files`) up to the next heading, and outside such a section only a row that starts with `Deferred:`,
    `Deferral:` or `Skipped:` (also as a `- ` bullet, a table row's first cell or in bold). Other report lines are not read."""
    out, inside = [], False
    for line in text.splitlines():
        if re.match(r"^\s*#+\s", line):
            inside = bool(DEFER_HEADING.match(line))
            continue
        if inside or DEFER_ROW.match(line):
            out.append(line)
    return out


def own_commits(repo, base, tip):
    return git(repo, "rev-list", "--first-parent", "--no-merges", "--reverse", f"{base}..{tip}").split()


def merges(repo, base, tip):
    return git(repo, "rev-list", "--first-parent", "--merges", "--reverse", f"{base}..{tip}").split()


SERVBOT_DIR = os.path.expanduser("~/servbot")
QUEUE_LOG_START = datetime.datetime(2026, 10, 23).timestamp()  # Servbot's queue log starts 2026-10-23 (clause ii)
# Clause (ii) needs a positive row status (fix round r1, review P2 #7): the state starts with done, merged or released and holds
# no negation or waiting word anywhere ("not merged", "unreleased", "done? no", "merged, awaiting review" all fail).
ROW_SAYS_DONE = re.compile(r"^[\s*_`]*(?:done|merged|released)\b", re.I)
ROW_NEGATED = re.compile(r"\b(?:not|never|no|un\w*|without|awaiting|pending|partly|partial\w*|reverted|reopened|undone|"
                         r"except|but)\b|\?|n't\b", re.I)
QUEUE_LOG_DAY = "2026-10-23"
ROW_DATE = re.compile(r"\b(20\d\d-[01]\d-[0-3]\d)\b")  # a date in a claim row (scope or state): its own age (fix2 P2 #5)
# Anywhere in the whole state cell, not only its first clause (fix2 P2 #5: `done (in review)`): an open or unfinished word.
ROW_OPEN_ANY = re.compile(r"\b(?:in review|review|in progress|open|claimed|queued|parked|blocked|running|held|failed|wip|"
                          r"draft|todo|tbd)\b", re.I)
# Ruling 23 as clarified 2026-11-22 21:35 (m7-harden4 row 1, harden3 review P2 #1): live = queued or running now; parked, ready,
# a missing or an unknown state is not (the only unknown is an unreadable Servbot).
LIVE_STATES = ("queued", "running")
CHANGES = re.compile(r"^VERDICT: CHANGES REQUESTED\s*$", re.M)  # a review's note that asks for changes (servbot core.CHANGES_RE)
VERDICT = re.compile(r"^VERDICT:[ \t]*\S", re.M)  # a finished review's verdict line (APPROVE or CHANGES REQUESTED)
DONE_TASK = "done"  # a fix round in any other state (queued, ready, running, parked, held, failed, cancelled...) is open (P2 #5)
# A claim announcement or claim bookkeeping commit (`[docs] Claim ...`, `[docs] claims: ...`) never shows that work landed (P2 #1).
ANNOUNCE = re.compile(r"^\s*\[docs\]\s+claims?\b", re.I)
REVERTS = re.compile(r"This reverts commit ([0-9a-f]{7,40})")


def servbot_json(*args):
    """`servbot ARGS --json`'s list, or Error."""
    env = dict(os.environ)
    env["PYTHONPATH"] = SERVBOT_DIR + (os.pathsep + env["PYTHONPATH"] if env.get("PYTHONPATH") else "")
    what = "servbot " + " ".join(a for a in args if not a.startswith("-"))
    try:
        p = subprocess.run([sys.executable, "-m", "servbot", *args, "--json"], capture_output=True, text=True,
                           env=env, timeout=300, stdin=subprocess.DEVNULL)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Error(f"servbot: {e}") from e
    if p.returncode:
        raise Error(f"{what}: exit {p.returncode}: {(p.stderr or p.stdout).strip()[:200]}")
    try:
        out = json.loads(p.stdout)
    except ValueError as e:
        raise Error(f"{what}: not JSON: {e}") from e
    if not isinstance(out, list):
        raise Error(f"{what}: not a list")
    return out


def servbot_tasks():
    """Every Servbot task, reviews included, read with `servbot ls --all --json` (the fields of `servbot show`, for all
    tasks at once, so fix rounds and reviews can be found; the orchestrator accepted this in place of `show`, m7-claimevid1fix
    item 9). The tests replace this function with a fake."""
    return servbot_json("ls", "--all")


def servbot_tips():
    """Every lane tip, closed ones too, read with `servbot tip ls --all --json` (m7-harden4 row 1, harden3 review P2 #3: a
    merged tip is a landing even when no master subject names its task). The tests replace this function with a fake."""
    return servbot_json("tip", "ls", "--all")


def bare_task(scope):
    """(bare task name, attempt number or None) of the first `m7-NAME[ rN]` in a claim scope, else (None, None)."""
    m = TASK.search(scope)
    if not m:
        return None, None
    name, _, att = m.group(0).partition(" r")
    name = name[3:]
    mm = re.match(r"^(.*?)-r(\d+)$", name)
    if mm:
        name, att = mm.group(1), mm.group(2)
    return name, int(att) if att else None


def bare_id(tid):
    """The bare task name of a Servbot id or a task name: `mml-m7-foo-r2`, `m7-foo r2`, `foo` -> `foo`."""
    s = re.sub(r"^mml-", "", (tid or "").strip())
    s = re.sub(r"^m7-", "", s)
    return re.sub(r"(?:-r\d+| r\d+)$", "", s)


def name_rx(bare):
    """NAME as a whole task token in a commit subject (P2 #3): `-` is part of a task name, so `m7-foo` is not `m7-foo-bar`
    and `foo-2` is not `foo`; allowed around it are only the `mml-` and `m7-` prefixes and an attempt `-rN` (` rN` follows
    after a space anyway)."""
    return re.compile(rf"(?<![\w-])(?:mml-)?(?:m7-)?{re.escape(bare)}(?:-r\d+)?(?![\w-])")


def subject_attempt(subject, bare):
    """The attempts a subject names explicitly for task BARE (`m7-foo-r2`, `m7-foo r2`, `foo r2`): a set of numbers, empty
    when every mention of BARE is bare (m7-harden5 r1, harden4fix review P2 #1: a subject naming another attempt is evidence
    for that attempt only)."""
    rx = re.compile(rf"(?<![\w-])(?:mml-)?(?:m7-)?{re.escape(bare)}(?:-r(\d+)|(?![\w-])(?: r(\d+)\b)?)(?![\w-])")
    return {int(a or b) for a, b in rx.findall(subject) if a or b}


# The review's own reviewed range: a header line `Reviewed ... A..B` or `Range: A..B` (m7-harden5 r1, harden4fix review P2 #2:
# any other range in a note, a comparison or a base, is no reviewed revision). m7-harden6 r1 (harden5 review P2 #2): the first
# range of the line counts only when the words between the keyword and it are a location or a qualifier (REVIEWED_WORDS, a
# lane name, a backticked path), so `Reviewed the known-good comparison A..C` supplies nothing; `Range:` (also `Range A..B`
# and `Range: **A..B**`) is the established second header form (.team/m7-bigcodegen3b-r1-review.md).
REVIEWED = re.compile(r"^[ \t>*_-]*(?:Reviewed\b|Range\b:?)([^\n]*?)[`*]*\b([0-9a-f]{7,40})\.\.([0-9a-f]{7,40})\b",
                      re.M | re.I)
REVIEWED_WORDS = {"exactly", "at", "immutable", "range", "the", "in", "of", "tip", "lane", "branch", "worktree", "read-only"}
# m7-harden7 r1 (harden6 review P2 #1): the header's first sentence after its range must not cast it as another range: a
# comparison, a known-good, baseline or control range (`only as the known-good comparison`, `for comparison`).
# A deny list: the qualifiers found after real ranges (.team/*review*.md: `in /path`, `against the fix brief and the prior
# P2`, `on the clean lane3 checkout`, `(2 commits, 11 files)`, ...) are too many to list.
REVIEWED_OTHER = re.compile(r"\b(?:comparisons?|compar(?:e|ed|ing)|known[- ]good|baselines?|control|versus|vs\.?)", re.I)
LANE_WORD = re.compile(r"(?:lane\d*|swfix|decomp|farmhits|master)")


def tick_ok(span):
    """True for a backticked place or revision (`/home/x/MML1-lane4`, `~/MML1-lane3`, a sha, a lane name, a `git ...`
    command); a backticked phrase such as `known-good comparison` is read word by word (m7-harden7 r1, harden6 review P2 #1)."""
    span = span.strip()
    if span.startswith("git "):
        return True
    return bool(span) and not re.search(r"\s", span) and bool(
        re.match(r"[/~.]", span) or "/" in span or re.fullmatch(r"[0-9a-f]{7,40}", span) or LANE_WORD.fullmatch(span.lower()))


def header_words(text):
    """The words of TEXT with allowed backtick spans dropped and other spans opened."""
    text = re.sub(r"`([^`]*)`", lambda m: " " if tick_ok(m.group(1)) else f" {m.group(1)} ", text)
    return text


def words_ok(text, allowed):
    for w in re.findall(r"[^\s,;:*`()]+", text):
        w = w.lower().removesuffix("'s").removesuffix("’s")
        if w in allowed or LANE_WORD.fullmatch(w) or re.fullmatch(r"\d+", w):
            continue
        return False
    return True


def reviewed_prefix_ok(prefix):
    """True when the words before a header's range only place or qualify it (REVIEWED_WORDS, `laneN`, `laneN's`, a lane
    name, a backticked path or sha), never describe another range (`comparison`, `known-good`, `base`, ...). A backticked
    phrase counts word by word (m7-harden7 r1)."""
    return words_ok(header_words(prefix), REVIEWED_WORDS)


# m7-harden7fix r1 (harden7 review P2 #1): a later clause that only casts the range (`; comparison only.`, `. Used only for
# comparison.`) is attached to it: these filler words and REVIEWED_OTHER are all such a clause holds.
CAST_FILLER = {"only", "solely", "just", "as", "for", "a", "an", "the", "this", "it", "is", "was", "range", "tip", "used", "kept",
               "read", "serves", "here", "known", "good", "known-good", "purposes", "purpose", "use", "reference"}


# m7-harden8 r1 (harden7fix review P2 #1): a casting clause may name what the range is compared with (`used only for comparison
# with master`): the words of such a target, after `with`/`against`/`to`/`versus`/`vs`
CAST_TARGET = {"the", "its", "a", "an", "this", "that", "tip", "head", "base", "branch", "main", "origin", "upstream", "step", "0",
               "merge", "previous", "earlier", "prior", "older", "round", "attempt", "run", "fix", "review", "reviewed", "range",
               "revision", "commit", "lane's", "master's", "and", "or"}
CAST_TARGET_LEAD = {"with", "against", "to", "versus", "vs", "vs."}


def git_ref_word(w):
    """A target word as the branch it names: a possessive dropped, a qualified Git ref read as its branch
    (`origin/master`, `refs/heads/master`, `refs/remotes/origin/lane3`; m7-harden8fix r1, harden8 review P2 #4)."""
    w = w.removesuffix("'s").removesuffix("’s")
    m = re.fullmatch(r"(?:refs/heads/|refs/remotes/[\w.-]+/|(?:origin|upstream)/)(.+)", w)
    return m.group(1) if m else w


def casting_clause(clause):
    """True when CLAUSE holds a REVIEWED_OTHER word and nothing but CAST_FILLER words besides (`comparison only`), optionally
    followed by its comparison target (`with master`, `against lane3's tip`, `to the previous round`: m7-harden8 r1)."""
    words = [w.lower() for w in re.findall(r"[^\s,:*`()]+", clause)]
    lead = next((k for k, w in enumerate(words) if w in CAST_TARGET_LEAD), None)
    if lead is not None and lead > 0 and all(w in CAST_TARGET or LANE_WORD.fullmatch(git_ref_word(w))
                                             or re.fullmatch(r"r?\d+|[0-9a-f]{7,40}", w) for w in words[lead + 1:]):
        words = words[:lead]
    return bool(words) and any(REVIEWED_OTHER.fullmatch(w) for w in words) and all(
        w in CAST_FILLER or REVIEWED_OTHER.fullmatch(w) for w in words)


def reviewed_suffix_ok(suffix):
    """True unless the first sentence after a header's range casts it as another range (REVIEWED_OTHER), or a later clause of
    the line does nothing else (`; comparison only.`: m7-harden7fix r1, harden7 review P2 #1). Later sentences that say more
    are free (`... in /path. BASE is the Step 0 merge, compared with master`; `; baseline T9p findings are excluded`);
    `only as the known-good comparison` or a backticked `known-good comparison` label gives no revision (m7-harden7 r1,
    harden6 review P2 #1)."""
    clauses = re.split(r"[.;!?](?:\s|$)", header_words(suffix.lstrip("`*")))
    return not REVIEWED_OTHER.search(clauses[0]) and not any(casting_clause(c) for c in clauses[1:])


def reviewed_tip(review):
    """(sha or None, why): the reviewed revision of a review record, read from the `Reviewed A..B` / `Range: A..B` headers of
    its note and its report file together. Two different reviewed tips (one a prefix of the other is the same tip) are
    ambiguous: None with a why starting `ambiguous` (unresolved, never a landing, and no subject may stand in for it:
    m7-harden6 r1, harden5 review P2 #2)."""
    sources = [("note", review.get("note") or "")]
    rpt = review.get("report")
    if isinstance(rpt, str) and rpt:
        try:
            with open(rpt, encoding="utf-8", errors="replace") as fh:
                sources.append(("report", fh.read(1 << 20)))
        except OSError:
            pass
    tips, where = [], []
    for w, text in sources:
        for m in REVIEWED.finditer(text):
            eol = text.find("\n", m.end())
            if not reviewed_prefix_ok(m.group(1)) or not reviewed_suffix_ok(text[m.end():eol if eol >= 0 else len(text)]):
                continue
            t = m.group(3).lower()
            same = [x for x in tips if x.startswith(t) or t.startswith(x)]
            if same:
                if len(t) > len(same[0]):
                    tips[tips.index(same[0])] = t
                continue
            tips.append(t)
            where.append(w)
    if len(tips) == 1:
        return tips[0], where[0]
    if len(tips) > 1:
        return None, f"ambiguous: {len(tips)} reviewed ranges in its " + " and ".join(sorted(set(where)))
    return None, "no `Reviewed A..B` or `Range: A..B` header"


MAX_TS = 253402214400  # 9999-12-31 UTC: past it a time cannot be formatted (harden2, claimevid1fix3 review P2 #4: 1e20)


def valid_ts(ts):
    """A usable Servbot or git time: a positive finite number no later than MAX_TS (never a bool, a string, None or 0).
    Anything else is unknown, and an unknown time proves nothing (fix3 P2 #4; harden2: a huge time aborted the citation)."""
    # m7-harden3 (harden2 review P2 #2): the bounds first, on the value as given: math.isfinite(10**400) converts the integer
    # to a float and raises OverflowError; NaN fails the comparison, infinity the upper bound
    return isinstance(ts, (int, float)) and not isinstance(ts, bool) and 0 < ts <= MAX_TS and math.isfinite(ts)


def ts_key(ts):
    """A sort key for a time that may be malformed: the time when valid_ts, else 0 (harden2, claimevid1fix3 review P2 #4: a
    number and a string `created` raised TypeError in a sort before the ambiguity guard)."""
    return float(ts) if valid_ts(ts) else 0.0


def when(ts):
    if not valid_ts(ts):
        return "?"
    try:
        return datetime.datetime.fromtimestamp(ts).strftime("%Y-%m-%d %H:%M")
    except (OverflowError, OSError, ValueError):
        return "?"


class Evidence:
    """The stale-claim rule (docs/lane-rules.md, "Stale claims", orchestrator 2026-11-22) for one claim row."""

    def __init__(self, repo, master, tasks, late, base, tip, current=None, lane=None, step0_base=None, rule="base",
                 servbot_error=None, tips=(), tips_error=None):
        self.repo, self.master, self.late, self.base, self.tip = repo, master, late, base, tip
        self.tips = [t for t in tips if isinstance(t, dict)]  # `servbot tip ls --all` (ruling 23's merged tip, m7-harden4)
        self.tips_error = tips_error  # the tips could not be read: a merged tip proves nothing then
        self.rule = rule  # "23" (default since m7-harden3): ruling 23's live test; "base": the base rule and clauses (i)-(iii)
        self.servbot_error = servbot_error  # ruling 23: Servbot could not be read (the only unknown, = LIVE)
        self.step0_base = step0_base  # `--base`: the fix round's BASE, its Step 0 master merge (clause iii, fix3 P2 #1)
        self.lane = lane  # `--lane` (default the current branch): the lane a current-task exemption must belong to
        self.tasks = [t for t in tasks if isinstance(t, dict) and isinstance(t.get("id"), str)]
        self.reviews = {}
        for t in self.tasks:
            if t.get("of"):
                self.reviews.setdefault(t["of"], []).append(t)
        self.current = current  # this task's Servbot id or name (`--task`), or None
        self._log = None
        self._anc = {}
        self._fpc = {}
        self._reverters = set()

    def log(self):
        """Commit facts, read once: {sha: (parents, committer time, subject)} for master and every branch; master's
        first-parent list (oldest first) and its set; the set of commits on master; the commits master reverts (`This
        reverts commit X`, a revert that is itself reverted cancels); the lane's own commits in the range (its first-parent,
        non-merge commits in BASE..TIP: never the commits a merge brought in, which stay another task's work, fix2 P2 #2)."""
        if self._log is None:
            info = {}
            for line in git(self.repo, "log", "--branches", self.master, "--format=%H%x09%P%x09%ct%x09%s").splitlines():
                sha, par, ct, subj = (line.split("\t", 3) + ["", "", ""])[:4]
                info[sha] = (par.split(), int(ct or 0), subj)
            fp = git(self.repo, "rev-list", "--first-parent", "--reverse", self.master).split()
            on = set(git(self.repo, "rev-list", self.master).split())
            rev = {}
            out = git(self.repo, "log", self.master, "--grep=This reverts commit", "--reverse", "--format=%H%x00%B%x01")
            for chunk in out.split("\x01"):
                if "\x00" not in chunk:
                    continue
                sha, body = chunk.strip().split("\x00", 1)
                for x in REVERTS.findall(body):
                    full = git(self.repo, "rev-parse", "--verify", "--quiet", x + "^{commit}", check=False).strip()
                    if full:
                        rev[sha] = full
            reverted = {x for r, x in rev.items() if r not in rev.values()}
            self._reverters = set(rev)  # a revert commit is no task work, whatever its subject names
            own = set(own_commits(self.repo, self.base, self.tip))
            self._log = (info, fp, set(fp), on, reverted, own)
        return self._log

    def first_fp(self, sha):
        """The earliest first-parent master commit that contains `sha` (sha on master), by bisection."""
        if sha not in self._fpc:
            fp = self.log()[1]
            lo, hi = 0, len(fp) - 1
            while lo < hi:
                mid = (lo + hi) // 2
                if self.ancestor(sha, fp[mid]):
                    hi = mid
                else:
                    lo = mid + 1
            self._fpc[sha] = fp[lo]
        return self._fpc[sha]

    def landing(self, bare):
        """((landing, subject commit), None) or (None, why): when the task's work reached master (review P2 #1).

        The task's work is every non-merge commit on master or a branch whose subject names NAME as a whole token
        (name_rx), leaving out claim announcements and bookkeeping (`[docs] Claim ...`, `[docs] claims: ...`) and the lane's
        own first-parent commits in the range; a commit a merge brought into the range stays the task's work (fix2 P2 #2), and
        a task commit made straight on master's first-parent line is its own landing.
        With such commits, all of them must be on master; the landing is the earliest first-parent master commit holding them
        all, and the subject cited is the last one. With none, the landing is the earliest first-parent master merge whose
        title names NAME (not an announcement). A landing commit or task commit that master reverts is no landing."""
        info, fp, fpset, on, reverted, own = self.log()
        rx = name_rx(bare)
        named = [s for s, (_p, _ct, subj) in info.items() if rx.search(subj) and not ANNOUNCE.match(subj)
                 and s not in self._reverters]
        work = [s for s in named if len(info[s][0]) < 2 and s not in own]
        if work:
            off = [s for s in work if s not in on]
            if off:
                s = max(off, key=lambda x: info[x][1])
                return None, f"the task's commit {s[:10]} (\"{cell(info[s][2], 60)}\") is not on {self.master}"
            lands = {s: self.first_fp(s) for s in work}
            pos = {s: i for i, s in enumerate(fp)}
            last = max(work, key=lambda s: (pos[lands[s]], info[s][1]))
            land, subj = lands[last], last
        else:
            merges_ = sorted((s for s in named if s in fpset and len(info[s][0]) >= 2),
                             key=fp.index)
            if not merges_:
                return None, f"{self.master}: no landed task commit or merge title names `{bare}` (announcements do not count)"
            land = subj = merges_[0]
        bad = [s for s in [land] + work if s in reverted]
        if bad:
            return None, f"{bad[0][:10]} is reverted on {self.master}"
        return (land, subj), None

    def ancestor(self, a, b):
        if (a, b) not in self._anc:
            self._anc[(a, b)] = branchclash.git(self.repo, "merge-base", "--is-ancestor", a, b,
                                                check=False).returncode == 0
        return self._anc[(a, b)]

    def task_rx(self, bare, fix=False):
        mid = re.escape(bare) + (r"-?fix[A-Za-z0-9_-]*?" if fix else "")
        return re.compile(rf"^(?:mml-)?(?:m7-)?{mid}(?:-r(\d+))?$")

    def current_task(self):
        """`--task`'s Servbot record: the one task whose id is exactly `--task` (fix3 P2 #2: no spelling fallback, no
        attempt stripped). An id unknown to Servbot, or one held by two records, is None."""
        if not self.current:
            return None
        hits = [t for t in self.tasks if not t.get("of") and t["id"] == self.current]
        return hits[0] if len(hits) == 1 else None

    def attempts(self, bare, numbered=False):
        """The task's attempts, oldest first (an id without `-rN` is attempt 1); with NUMBERED, (attempt, task) pairs."""
        rx = self.task_rx(bare)
        out = []
        for t in self.tasks:
            m = rx.match(t["id"])
            if m and not t.get("of"):
                out.append((int(m.group(1) or 1), ts_key(t.get("created")), t))
        out.sort(key=lambda x: x[:2])
        return [(n, t) for n, _c, t in out] if numbered else [t for *_k, t in out]

    def current_same_lane(self):
        """`--task`'s Servbot record when it is a verified task of this lane (its `lane` is `--lane`), else None (fix2 P2 #3)."""
        cur = self.current_task()
        return cur if cur is not None and self.lane and cur.get("lane") == self.lane else None

    def is_current(self, bare, att):
        """Is the claim row's task and attempt (`m7-NAME rN`; no attempt means r1) exactly `--task`, a verified task of this
        lane? A later or earlier attempt, a fix round or a task of another lane is not (fix2 P2 #3, #4)."""
        cur = self.current_same_lane()
        if cur is None or bare_id(cur["id"]) != bare:
            return False
        m = self.task_rx(bare).match(cur["id"])
        return m is not None and int(m.group(1) or 1) == (att or 1)

    def open_fixes(self, bare):
        """Every fix round of NAME (`NAME[-]fix*`, any spelling of the id) not `done` (P2 #5). An open fix round blocks
        release of its parent's row whatever `--task` says, also when that fix round is `--task` itself (fix3 P2 #3): only
        the fix round's own claim row is exempt, through is_current()."""
        rx = self.task_rx(bare, fix=True)
        return [t for t in self.tasks if not t.get("of") and rx.match(t["id"]) and t.get("state") != DONE_TASK]

    def first_subject(self, bare):
        """The earliest commit on master (by committer time) whose subject names NAME, announcements included: dated
        provenance for clause (ii) (fix2 P2 #5). (sha, time) or None."""
        info, _fp, _fps, on, *_r = self.log()
        rx = name_rx(bare)
        hits = [(info[s][1], s) for s in on if s in info and rx.search(info[s][2])]
        return (min(hits)[1], min(hits)[0]) if hits else None

    def pre_log_age(self, bare, t, scope, state):
        """Clause (ii)'s positive proof that the task predates the queue log (2026-10-23) (fix2 P2 #5): (True, why) or
        (False, why). A row dated on or after that day is never pre-log; else the proof is Servbot's creation time, the
        row's own date, or the first master subject naming the task, before that day. A missing queue record proves
        nothing."""
        dates = sorted(set(ROW_DATE.findall(f"{scope} {state}")))
        late = [d for d in dates if d >= QUEUE_LOG_DAY]
        if late:
            return False, f"the row is dated {late[0]}, on or after the queue log start {QUEUE_LOG_DAY}"
        if t is not None and valid_ts(t.get("created")) and t["created"] < QUEUE_LOG_START:
            return True, f"servbot created `{t['id']}` {when(t.get('created'))}, before {QUEUE_LOG_DAY}"
        if dates:
            return True, f"the row is dated {dates[0]}, before {QUEUE_LOG_DAY}"
        first = self.first_subject(bare)
        if first and valid_ts(first[1]) and first[1] < QUEUE_LOG_START:
            return True, (f"the first {self.master} subject naming it, {first[0][:10]} {when(first[1])[:10]}, is before"
                          f" {QUEUE_LOG_DAY}")
        return False, (f"no proof the task predates {QUEUE_LOG_DAY} (no Servbot record, no row date"
                       + (f", first {self.master} subject {first[0][:10]} on {when(first[1])[:10]})" if first else
                          f", no {self.master} subject names it)"))

    def lane_line(self):
        """The lane's whole first-parent line from TIP, oldest first: [(sha, committer time, parents)]. Never cut at the
        rename range's BASE, so a merge at or before it still counts (fix3 P2 #1)."""
        out = []
        for line in git(self.repo, "log", "--first-parent", "--reverse", "--format=%H %ct %P", self.tip).splitlines():
            sha, ct, *par = line.split()
            out.append((sha, int(ct), par))
        return out

    def step0_of(self, start):
        """The fix round's own Step 0 merge (fix2 P2 #1, fix3 P2 #1): its first master merge (second parent a first-parent
        master commit) on the lane's whole first-parent line committed at or after its Servbot start, else None."""
        _info, _fp, fpset, *_r = self.log()
        for c, ct, par in self.lane_line():
            if ct >= start and len(par) == 2 and par[1] in fpset:
                return c
        return None

    def step0(self, land, rename_commit, paths):
        """Clause (iii)'s Step 0 merge (P2 #4): `--late STEP0`, checked to be this fix round's own master merge: a merge
        on the lane's first-parent line in BASE..TIP, committed after `--task`'s Servbot start, whose second parent is a
        first-parent master commit holding the landing, whose first parent holds the rename and not the landing, and whose
        re-merge (`git merge-tree`) is clean in every path the claim covers (the file and a moved file's old path).
        (merge sha or None, why)."""
        info, _fp, fpset, *_r = self.log()
        s = git(self.repo, "rev-parse", "--verify", "--quiet", f"{self.late}^{{commit}}", check=False).strip()
        if not s:
            return None, f"`--late {self.late}` is not a commit"
        b = git(self.repo, "rev-parse", "--verify", "--quiet", f"{self.step0_base}^{{commit}}", check=False).strip() \
            if self.step0_base else ""
        if not b:
            return None, f"`--base {self.step0_base}` is not a commit: clause (iii) needs the fix round's BASE"
        if s != b:
            return None, (f"`--late` {s[:10]} is not `--base` {b[:10]}: the Step 0 merge is exactly the fix round's BASE,"
                          " never a later merge")
        if s not in {c for c, _ct, _p in self.lane_line()}:
            return None, f"{s[:10]} is not on the lane's first-parent line"
        parents = git(self.repo, "rev-list", "--parents", "-n1", s).split()[1:]
        if len(parents) != 2 or parents[1] not in fpset:
            return None, f"{s[:10]} is not a master merge (its second parent is no first-parent {self.master} commit)"
        cur = self.current_task()
        if cur is None:
            return None, "clause (iii) needs `--task` (this fix round's Servbot id) to bind the Step 0 merge to it"
        if self.current_same_lane() is None:
            return None, f"`{cur['id']}` is not a task of lane `{self.lane}` in Servbot: its Step 0 merge is not this lane's"
        ct = int(git(self.repo, "log", "-1", "--format=%ct", s).strip() or 0)
        start = cur.get("started") if valid_ts(cur.get("started")) else None
        if start is None:   # harden2 (claimevid1fix3 review P2 #2): a creation time is no start; a merge made after the
            # queue created the round but before it started would pass as its Step 0
            return None, (f"`{cur['id']}` has no valid start time in Servbot (a creation time is no start): its Step 0 merge"
                          " is unknown")
        if not valid_ts(cur.get("created")):   # m7-harden3 (harden2 review P2 #2): the same record validation as the exemption
            return None, (f"`{cur['id']}` has no valid creation time in Servbot ({cell(repr(cur.get('created')), 30)}): it"
                          " cannot bind the Step 0 merge")
        if ct < start:
            return None, f"{s[:10]} was committed before `{cur['id']}` started ({when(start)}): not its Step 0 merge"
        first = self.step0_of(start)
        if first != s:
            return None, (f"{s[:10]} is not `{cur['id']}`'s Step 0 merge: its first master merge since it started is "
                          + (first[:10] if first else "none"))
        if not self.ancestor(rename_commit, parents[0]):
            return None, f"{s[:10]} does not come after the rename"
        if not self.ancestor(land, parents[1]) or self.ancestor(land, parents[0]):
            return None, f"{s[:10]} does not bring the landing {land[:10]} in"
        p = branchclash.git(self.repo, "merge-tree", "--write-tree", "--name-only", "--no-messages", *parents,
                            check=False)
        if p.returncode not in (0, 1):
            raise Error(f"git merge-tree {s[:10]}: exit {p.returncode}")
        conflicted = set(p.stdout.splitlines()[1:]) if p.returncode == 1 else set()
        bad = [x for x in paths if x in conflicted]
        if bad:
            return None, f"Step 0 merge {s[:10]} brings it in, CONFLICT in `{bad[0]}`"
        return s, f"Step 0 merge {s[:10]} brings it in, clean in " + ", ".join(f"`{x}`" for x in paths)

    def on_master(self, bare, attempt=False, numbered=False, merge_after=None):
        """The earliest first-parent-order master commit whose subject names NAME as a whole token, claim announcements and
        reverts left out (ruling 23's "the task's work is in master": its bare name in a master commit subject, merge titles
        count). NUMBERED: only a subject that names an attempt of BARE explicitly (m7-harden6 r1). MERGE_AFTER: only a merge commit
        titled `Merge ...` committed at or after that time (m7-harden8fix r1). (sha, subject) or None."""
        info, fp, _fps, on, *_r = self.log()
        rx = name_rx(bare)
        order = {x: i for i, x in enumerate(fp)}
        hits = [x for x in on if x in info and rx.search(info[x][2]) and not ANNOUNCE.match(info[x][2])
                and x not in self._reverters and self.names_attempt(info[x][2], bare, attempt)
                and (not numbered or subject_attempt(info[x][2], bare))
                and (merge_after is None or (len(info[x][0]) > 1 and info[x][2].startswith("Merge ")
                                             and info[x][1] >= merge_after))]
        if not hits:
            return None
        first = min(hits, key=lambda x: (order.get(x, len(order)), info[x][1]))
        return first, info[first][2]

    def merged_tip(self, ids):
        """The first tip `servbot tip ls --all` records as merged whose tasks or carried fixes hold one of IDS and whose revision
        is an ancestor of master (ruling 23 clarification: "or its tip merged"; m7-harden4 row 1, harden3 review P2 #3)."""
        ids = set(ids)
        for t in self.tips:
            held = [x for x in list(t.get("tasks") or []) + list(t.get("fixes") or []) if isinstance(x, str)]
            rev = t.get("rev")
            if (t.get("state") == "merged" and ids & set(held) and isinstance(rev, str) and re.fullmatch(r"[0-9a-f]{7,40}", rev)
                    and self.ancestor(rev, self.master)):
                return t
        return None

    @staticmethod
    def names_attempt(subject, bare, attempt):
        """ATTEMPT False: any subject; None: only a subject that names no attempt of BARE; N: one that names none or only N
        (m7-harden5 r1: a subject naming another attempt is evidence for that attempt only)."""
        if attempt is False:
            return True
        named = subject_attempt(subject, bare)
        return not named or (attempt is not None and named == {attempt})

    def review_landing(self, task, review, bare):
        """(citation, None) when TASK's work landed in master after its CHANGES REVIEW, else (None, refusal or None): the
        refusal names a reviewed revision off master or conflicting reviewed ranges (m7-harden7 r1). m7-harden4fix (harden4 review
        P2 #1: an earlier merged tip or subject of the family must not clear a later fix round's review). Each piece of
        evidence is judged against the reviewed task itself (m7-harden5 r1, harden4fix review P2 #1 and #2; m7-harden6 r1,
        harden5 review P2 #1 and #2):
        - when the review names its reviewed revision (a `Reviewed A..B` or `Range: A..B` header in its note or report
          file), ancestry decides: B on master is a landing, B off master is none, whatever a subject or a tip record says;
          conflicting headers are unresolved and also decide: no landing;
        - otherwise a merged tip on master that holds the task's exact id in its `tasks` or `fixes`, or a master subject that
          names the task's own attempt explicitly (`m7-foo-r2`, `m7-foo r2`), or a master merge title naming the task's own
          bare name with no other attempt (`Merge lane1: m7-foo`) committed after the review finished (m7-harden8fix r1,
          ruling 23 21:35). A parent's name (a family subject after a fix review), another attempt or a title older than the
          review is no landing."""
        tid = task["id"]
        own = bare_id(tid)
        m = re.search(r"-r(\d+)$", tid)
        att = int(m.group(1)) if m else 1
        sha, why = reviewed_tip(review)
        if sha is not None:
            if self.ancestor(sha, self.master):
                return f"`{tid}`: its reviewed revision {sha[:10]} is on {self.master}", None
            return None, f"its reviewed revision {sha[:10]} (from its {why}) is not on {self.master}"
        if why.startswith("ambiguous"):
            # m7-harden7 r1 (harden6 review P3 #3): the conflict is shown, never hidden behind the generic refusal
            return None, f"its reviewed range is {why}: unresolved, no landing and no subject fallback"
        hit = self.on_master(own, attempt=att, numbered=True)
        if hit:
            return f"`{tid}`: {self.master} {hit[0][:10]} \"{cell(hit[1], 70)}\"", None
        # m7-harden8fix r1 (harden8 review P2 #5; ruling 23 21:35: a bare task name in a master merge title counts): a merge
        # title naming the reviewed task's own bare name (no attempt, or its own), committed after the review finished. An
        # earlier parent's name, another attempt's number or a title older than the review is still no landing.
        fin = review.get("finished")
        if valid_ts(fin):
            hit = self.on_master(own, attempt=att, merge_after=fin)
            if hit:
                return (f"`{tid}`: {self.master} merge {hit[0][:10]} \"{cell(hit[1], 70)}\" (after its review)"), None
        tip = self.merged_tip([tid])
        if tip is not None:
            return f"`{tid}`: servbot tip `{tip.get('id')}` merged, {str(tip['rev'])[:10]} on {self.master}", None
        return None, None

    def last_verdict(self, tid):
        """TID's latest finished review with a verdict line (state done, `VERDICT: ...` in its note), or None: a queued,
        running or verdict-less review leaves the earlier verdict in effect (m7-harden4 row 1, harden3 review P2 #2)."""
        revs = [r for r in self.reviews.get(tid, []) if r.get("state") == DONE_TASK and VERDICT.search(r.get("note") or "")]
        return max(revs, key=lambda r: (ts_key(r.get("finished")), ts_key(r.get("created")))) if revs else None

    def verdict23(self, own, lane, scope, state):
        """(verdict, [citations]) under ruling 23 as clarified 2026-11-22 21:35 (m7-harden3): a row of another lane is LIVE
        when its task, by exact id and attempt (none = r1), is queued or running now (m7-harden4: parked, ready, a missing
        or another state is not), when a fix round of it (`NAME[-]fix*`) is, or when the latest finished review with a
        verdict of the task or of a fix round said CHANGES and that reviewed task's own work is not in master
        (review_landing, m7-harden4fix: judged per review, never by the family's earlier landing); else `historical`. A task absent from
        `servbot ls --all` is historical (before the queue); only an unreadable Servbot is unknown, and LIVE. This lane's own row
        is `own-lane` (ruling 23 counts other lanes' claims only). Advisory (ruling 22)."""
        bare, att = bare_task(scope)
        if self.servbot_error:
            return "LIVE", [f"Servbot cannot be read ({cell(self.servbot_error, 120)}): unknown = LIVE (ruling 23)"]
        if bare is None:
            return "LIVE", ["no `m7-` task name in the row: its task cannot be looked up"]
        if own:
            return "own-lane", [f"the row is lane `{lane}`'s own (`--lane {self.lane}`): ruling 23 counts other lanes' claims"
                                " only"]
        tries = self.attempts(bare, numbered=True)
        mine = [x for n, x in tries if n == (att or 1)]
        fixes = [t for t in self.tasks if not t.get("of") and self.task_rx(bare, fix=True).match(t["id"])]
        if not tries and not fixes:
            return "historical", [f"servbot: no task `{bare}` (with or without `m7-`, any `-rN`) and no fix round in "
                                  "`servbot ls --all`: a task from before the queue (ruling 23 clarification 1)"]
        cites = []
        live = []
        for t in mine:
            cites.append(f"servbot `{t['id']}`: {t.get('state')}")
            if t.get("state") in LIVE_STATES:
                live.append(f"`{t['id']}` is {t['state']}")
        if not mine:
            cites.append(f"servbot: no record of the row's attempt r{att or 1}"
                         f" (attempts: {', '.join(f'`{x['id']}`' for _n, x in tries) or 'none'})")
        for f in fixes:
            if f.get("state") in LIVE_STATES:
                live.append(f"fix round `{f['id']}` is {f['state']}")
        cites.append("fix rounds: " + (", ".join(f"`{f['id']}` ({f.get('state')})" for f in fixes) or "none"))
        changes = []
        for t in mine + fixes:
            rev = self.last_verdict(t["id"])
            if rev is not None and CHANGES.search(rev.get("note") or ""):
                changes.append((t, rev))
        land = self.on_master(bare)
        if land:
            cites.append(f"{self.master} {land[0][:10]}: \"{cell(land[1], 90)}\" (names the row's task)")
        else:
            cites.append(f"{self.master}: no subject names `{bare}` (announcements and reverts do not count)")
        # m7-harden4fix (harden4 review P2 #1): each CHANGES review needs its own task's landing, never the family's
        open_ = []
        for t, rev in changes:
            ev, refusal = self.review_landing(t, rev, bare)
            if ev:
                cites.append(f"last review CHANGES `{rev['id']}`, landed: {ev} (the work is in master)")
            else:
                cites.append(f"last review CHANGES `{rev['id']}`: `{t['id']}`'s work is not proved in {self.master}"
                             + (f" ({refusal})" if refusal else ""))
                open_.append(f"`{rev['id']}`")
        if open_ and self.tips_error:
            cites.append(f"servbot tips cannot be read ({cell(self.tips_error, 100)}): no merged tip is proved")
        if open_:
            live.append("a CHANGES review and the work not in master (" + ", ".join(open_) + ")")
        if live:
            cites.append("live: " + "; ".join(live))
            return "LIVE", cites
        cites.append("not queued or running, no open fix round, no CHANGES review left unmerged: historical (ruling 23)")
        return "historical", cites

    def verdict(self, own, lane, scope, state, rename_commit, paths):
        """(verdict, [citations]) for one claim row a rename at `rename_commit` reached."""
        if self.rule == "23":
            return self.verdict23(own, lane, scope, state)
        bare, att = bare_task(scope)
        cites = []
        if bare is None:
            return "LIVE", ["no `m7-` task name in the row"]
        tries = self.attempts(bare, numbered=True)
        if own and self.is_current(bare, att):
            same = [x for n, x in tries if n == (att or 1)]
            if len(same) == 1 and not valid_ts(same[0].get("created")):
                # m7-harden3 (harden2 review P2 #2): the record is validated before the exemption is taken
                return "LIVE", [f"not met: `--task {self.current}` (`{same[0]['id']}`) has no valid creation time in Servbot"
                                f" ({cell(repr(same[0].get('created')), 30)}): the exemption is unproven"]
            if len(same) == 1:
                return "own-lane", [f"this task's own claim (`--task {self.current}`, lane `{self.lane}`)"]
            # harden2 (claimevid1fix3 review P2 #1): another record of the same attempt makes the exemption ambiguous
            return "LIVE", [f"`--task {self.current}` is the row's attempt r{att or 1}, but Servbot holds {len(same)} records"
                            f" of it ({', '.join(f'`{x['id']}`' for x in same)}): ambiguous"]
        t = tries[-1][1] if tries else None
        mine = rest = []
        if own:
            # clause (i) judges the row's own attempt (none = r1), whatever `--task` is, and every other attempt but the
            # exact `--task` must be done too (fix3 P2 #2); two records of the row's attempt are ambiguous: LIVE
            cur = self.current_same_lane()
            mine = [x for n, x in tries if n == (att or 1)]
            rest = [x for n, x in tries if n != (att or 1) and x is not cur and x.get("state") != DONE_TASK]
            t = mine[-1] if mine else None
        if t:
            cites.append(f"servbot `{t['id']}`: {t.get('state')} (created {when(t.get('created'))}, finished"
                         f" {when(t.get('finished'))})")
            revs = sorted(self.reviews.get(t["id"], []), key=lambda r: ts_key(r.get("created")))
            cites.append(f"review `{revs[-1]['id']}`: {revs[-1].get('note') or revs[-1].get('state')}" if revs
                         else "review: none")
        else:
            cites.append(f"servbot: no task `{bare}` (with or without `m7-`, any `-rN`)")
        fixes = self.open_fixes(bare)
        cites.append("open fix rounds: " + (", ".join(f"`{f['id']}` ({f.get('state')})" for f in fixes) if fixes
                                           else "none"))
        lnd, why = self.landing(bare)
        info = self.log()[0]
        if lnd:
            land, subj = lnd
            cites.append(f"{self.master} {land[:10]} {when(info[land][1])[:10]}: \"{cell(info[land][2], 90)}\""
                         + ("" if subj == land else f" (lands {subj[:10]}: \"{cell(info[subj][2], 60)}\")"))
        else:
            cites.append(why)
        done = t is not None and t.get("state") == DONE_TASK and not fixes
        if t is not None and not valid_ts(t.get("created")):
            # harden2 (claimevid1fix3 review P2 #4): the record used as evidence has a missing or malformed creation time
            cites.append(f"not met: `{t['id']}` has no valid creation time in Servbot ({cell(repr(t.get('created')), 30)})")
            return "LIVE", cites
        if own:
            if len(mine) > 1:
                cites.append(f"clause (i) not met: {len(mine)} Servbot records for the row's attempt r{att or 1}"
                             " (ambiguous)")
                return "LIVE", cites
            if rest:
                cites.append(f"clause (i) not met: another attempt `{rest[-1]['id']}` is {rest[-1].get('state')}")
                return "LIVE", cites
            if t is not None and t.get("lane") not in lane_names(lane):
                # harden2 (claimevid1fix3 review P2 #3): a record of another lane (or of none) is no proof this lane's row is done
                cites.append(f"clause (i) not met: Servbot records `{t['id']}` for lane `{t.get('lane')}`, not the row's"
                             f" lane `{lane}`")
                return "LIVE", cites
            if done:
                cites.append("clause (i): done, no open fix round")
                return "own-lane", cites
            cites.append("clause (i) not met: the row's attempt of this lane's task is not done (or has no Servbot"
                         " record) or has an open fix round")
            return "LIVE", cites
        if t is not None:
            top = [x for n, x in tries if n == tries[-1][0]]
            if len(top) > 1:   # harden2 (claimevid1fix3 review P2 #1): the attempt used as evidence must be one record
                cites.append(f"not met: {len(top)} Servbot records for attempt r{tries[-1][0]}"
                             f" ({', '.join(f'`{x['id']}`' for x in top)}): ambiguous")
                return "LIVE", cites
        created = t.get("created") if t is not None else None
        if t is None or (valid_ts(created) and created < QUEUE_LOG_START):
            says = (bool(ROW_SAYS_DONE.search(state)) and not ROW_NEGATED.search(state) and is_closed(state)
                    and not ROW_OPEN_ANY.search(state))
            old, why = self.pre_log_age(bare, t, scope, state)
            cites.append("clause (ii): " + why + "; the row " + ("says done/merged/released" if says
                                                               else "does not say done, merged or released"))
            if fixes:
                cites.append("clause (ii) not met: an open fix round")
            return ("pre-log" if old and says and lnd and not fixes else "LIVE"), cites
        if not done or lnd is None:
            return "LIVE", cites
        if self.ancestor(lnd[0], rename_commit):
            return "released", cites
        if not self.late:
            cites.append(f"on {self.master} only after the rename ({rename_commit[:10]}): clause (iii) needs `--late STEP0`")
            return "LIVE", cites
        if not self.ancestor(lnd[0], self.tip):
            cites.append(f"clause (iii): {lnd[0][:10]} is not an ancestor of the tip")
            return "LIVE", cites
        m, why = self.step0(lnd[0], rename_commit, paths)
        cites.append("clause (iii): " + why)
        return ("late-release" if m else "LIVE"), cites


def run(a):
    if ".." not in a.range:
        raise Error("the range must be BASE..TIP")
    if getattr(a, "late", False) and not getattr(a, "evidence", False):
        raise Error("--late needs --evidence")
    if getattr(a, "late", False) and getattr(a, "rule", "base") != "base":
        raise Error("--late needs --rule base (clause iii is a base-rule clause; ruling 23 needs no release evidence)")
    if getattr(a, "late", False) and not getattr(a, "base", None):
        raise Error("--late needs --base BASE (the fix round's BASE, its Step 0 master merge)")
    base, tip = a.range.split("..", 1)
    tip = tip or "HEAD"
    for rev in (base, tip, a.master):
        if git(a.repo, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}", check=False).strip() == "":
            raise Error(f"{rev}: not a commit")
    own = a.lane or git(a.repo, "branch", "--show-current").strip()
    r = Repo(a.repo, a.master)
    short = lambda c: c[:10]  # noqa: E731

    events = []  # (commit, path, base path, old, new)
    for c in own_commits(a.repo, base, tip):
        per_file, moved = commit_renames(a.repo, c, {(e[3], e[4]) for e in events})
        for path in sorted(per_file):
            for old, new in sorted(per_file[path]):
                events.append((c, path, moved.get(path), old, new))
    reverted, reverts = {}, {}  # (commit, path, old, new) -> the commit that renamed it back / the one it undoes
    for i, (c, path, _bp, old, new) in enumerate(events):
        for c2, path2, _bp2, old2, new2 in events[i + 1:]:
            if path2 == path and old2 == new and new2 == old and (c2, path2, old2, new2) not in reverts:
                reverted[(c, path, old, new)] = c2
                reverts[(c2, path2, old2, new2)] = c
                break

    groups = {}  # (commit, path) -> base path, [renames]
    for c, path, bp, old, new in events:
        groups.setdefault((c, path), [bp, []])[1].append((old, new))

    def one(mapping, c, path, renames):
        """The single commit `mapping` gives for every rename of the group, else None."""
        got = {mapping.get((c, path, o, n)) for o, n in renames}
        return next(iter(got)) if len(got) == 1 and None not in got else None

    table, counted, revcount, seen_files, reach = [], 0, 0, set(), []
    master_rows = [x for x in r.claims_at(a.master) if not is_closed(x[3])]
    for (c, path), (bp, renames) in groups.items():
        seen_files.add(path)
        paths = [path] + ([bp] if bp else [])
        fname = f"`{path}`" + (f" (from `{bp}`)" if bp else "")
        ren = ", ".join(f"{o} -> {n}" for o, n in renames)
        rev_sha, undoes = one(reverted, c, path, renames), one(reverts, c, path, renames)
        rows, keys = [], set()
        # Every row covering the file at the rename's parent, whatever its state or lane (item 2), each row on its own
        # line even when two share a lane and scope (fix2 item 1), then other lanes' rows master shows open that the
        # parent did not have. Both scans are keyed by row identity (file + row text), never by (lane, scope), so a closed
        # parent row never hides a different open master row of the same lane and scope (fix3 item 1).
        for n, lane, scope, state, raw, pats in r.claims_at(f"{c}^"):
            if any(covers(pats, p) for p in paths):
                keys.add((CLAIMS, raw.strip()))
                rows.append((f"{CLAIMS}:{n} at {short(c)}^ ({cell(state.split(':')[0], 24)})", lane, scope,
                             (f"{c}^", raw, state), (f"{c}^", n, raw, state)))
        for n, lane, scope, state, raw, pats in master_rows:
            if any(covers(pats, p) for p in paths) and (CLAIMS, raw.strip()) not in keys and own not in lane_names(lane):
                keys.add((CLAIMS, raw.strip()))
                rows.append((f"{CLAIMS}:{n} on {a.master} (open)", lane, scope, None, (a.master, n, raw, state)))
        for where, lane, scope, at, ident in rows:
            reach.append((path, paths, c, lane, scope, ident, rev_sha or undoes))
            state, sha, how = r.release(lane, scope, at)
            if state == "released":
                if sha:
                    later = "" if r.is_ancestor(sha, c) else ", after the rename"
                    disp = f"released at {short(sha)} ({how}{later})"
                else:
                    disp = "released (closed at the parent)"
            elif own in lane_names(lane):
                disp = "own lane"  # the lane's own open claim: its licence to rename there, not counted
            else:
                disp = "UNRELEASED"
                if undoes:
                    disp += f", reverts {short(undoes)}"
                elif rev_sha:
                    disp += f", reverted in {short(rev_sha)}"
                if how:
                    disp += f" ({how})"
                counted += 1
                revcount += bool(undoes or rev_sha)
            if own in lane_names(lane) and disp != "own lane":
                disp += ", own lane"
            table.append((fname, f"{ren} ({short(c)})", where, f"{lane} / {task_of(scope)}", disp))
        if not rows:
            table.append((fname, f"{ren} ({short(c)})", "none", "", "unclaimed"))

    print(f"## namepreflight {short(git(a.repo, 'rev-parse', base).strip())}..{short(git(a.repo, 'rev-parse', tip).strip())}"
          f" (lane {own}, master {a.master})"
          + (" -- advisory evidence (ruling 22): no verdict releases a claim; the reviewer and the gate decide"
             + ("; live test: ruling 23 (live = queued or running now, or reviewed CHANGES and not yet merged)"
                if getattr(a, "rule", "23") == "23" else "; live test: the base rule and clauses (i)-(iii)")
             if getattr(a, "evidence", False) else "") + "\n")
    if getattr(a, "evidence", False):
        live = print_evidence(a, r, base, tip, own, reach, table)
    if getattr(a, "evidence", False):
        pass  # the evidence table replaces the disposition table
    elif table:
        print("| file | rename | claim row | lane/task | disposition |")
        print("|---|---|---|---|---|")
        for row in table:
            print("| " + " | ".join(cell(x, 200) for x in row) + " |")
    else:
        print("No renames in the range.")
    inh = []
    for m in merges(a.repo, base, tip):
        per_file, _moved = commit_renames(a.repo, m)
        pairs = {p for s in per_file.values() for p in s}
        if pairs:
            inh.append((m, len(pairs), len(per_file)))
    if inh:
        print("\nInherited (renames brought in by merges; not checked, not counted):\n")
        for m, np, nf in inh:
            subj = git(a.repo, "log", "-1", "--format=%s", m).strip()
            print(f"- {short(m)} {cell(subj, 80)}: {np} rename(s) in {nf} file(s), inherited")
    if a.skipped or getattr(a, "skipped_text", None) is not None:
        text = getattr(a, "skipped_text", None)
        if text is None:
            try:
                with open(a.skipped, encoding="utf-8") as f:
                    text = f.read()
            except OSError as e:
                raise Error(f"--skipped: {e}") from e
        tree = set(git(a.repo, "ls-tree", "-r", "--name-only", tip).split())
        files = set()
        for line in deferral_lines(text):
            for p in row_patterns(line):
                files |= {t for t in tree if covers({p}, t)}
        print("\nSkipped files (from the report's deferrals):\n")
        if not files:
            print("- none named")
        for f in sorted(files):
            owners = sorted({f"{x[1]} / {task_of(x[2])} ({CLAIMS}:{x[0]})" for x in master_rows if covers(x[5], f)})
            print(f"- `{f}`: " + ("; ".join(owners) if owners else f"no open claim on {a.master}"))
    print()
    nfiles = len(seen_files)
    if getattr(a, "evidence", False):
        counts = ", ".join(f"{n} {v}" for v, n in sorted(live[1].items())) or "no claim rows"
        if live[0]:
            print(f"namepreflight: LIVE {live[0]} claim row(s) over renamed files ({nfiles} file(s); {counts})")
            return 1
        print(f"namepreflight: OK evidence ({len(events)} rename(s) in {nfiles} file(s); {counts})")
        return 0
    if counted:
        print(f"namepreflight: UNRELEASED {counted} claim row(s) over renamed files ({nfiles} file(s);"
              f" {revcount} of them reverted)")
        return 1
    print(f"namepreflight: OK ({len(events)} rename(s) in {nfiles} file(s))")
    return 0


def print_evidence(a, r, base, tip, own, reach, table):
    """The `--evidence` table: one row per (file, claim row) a rename reached, at the file's earliest rename commit.
    Returns (LIVE count, {verdict: count})."""
    rule, err = getattr(a, "rule", "23"), None
    if rule == "23":
        try:
            tasks = servbot_tasks()
        except Error as e:        # ruling 23: an unreadable Servbot is the only unknown, and every row is LIVE
            tasks, err = [], str(e)
        tips, tips_err = [], None
        if err is None:
            try:
                tips = servbot_tips()
            except Error as e:    # no merged tip is proved: a CHANGES review without a master subject stays LIVE
                tips_err = str(e)
    else:
        tasks, tips, tips_err = servbot_tasks(), [], None
    ev = Evidence(a.repo, a.master, tasks, a.late, base, tip, current=a.task, lane=own,
                  step0_base=getattr(a, "base", None), rule=rule, servbot_error=err, tips=tips, tips_error=tips_err)
    at_master = {}
    for n, _la, _sc, _st, raw, _p in r.claims_at(a.master):
        at_master.setdefault(raw.strip(), n)
    seen, out, counts, live = set(), [], {}, 0
    for path, paths, c, lane, scope, ident, reverted in reach:
        # Each row keeps its own identity (revision, line, text, state) from collection to print (P2 #2): a row is never
        # looked up again by lane and scope, so an open row is never shown as another, closed row of the same scope. Only
        # the same row text over the same file is listed once (at the file's earliest rename): its state is in the text.
        rev, n0, raw, state = ident
        key = (path, raw.strip())
        if key in seen:
            continue
        seen.add(key)
        n = n0 if rev == a.master else at_master.get(raw.strip())
        if n:
            where = f"{CLAIMS}:{n} at {a.master}"
        else:
            where = f"{CLAIMS}:{n0} at {c[:10]}^ (not on {a.master})"
        is_own = own in lane_names(lane)
        verdict, cites = ev.verdict(is_own, lane, scope, state, c, paths)
        if reverted:
            cites.append(f"rename reverted in the range ({reverted[:10]})")
        counts[verdict] = counts.get(verdict, 0) + 1
        live += verdict == "LIVE"
        bare, att = bare_task(scope)
        task = f"m7-{bare}" + (f" r{att}" if att else "") if bare else task_of(scope)
        out.append((f"`{path}` ({c[:10]})", where, f"{lane} / {task}", f"**{verdict}**", "; ".join(cites)))
    if out:
        print("| file (rename) | claim row | lane / task | verdict | citations |")
        print("|---|---|---|---|---|")
        for row in out:
            print("| " + " | ".join(cell(x, 600) for x in row) + " |")
    unclaimed = sorted({row[0] for row in table if row[4] == "unclaimed"})
    if unclaimed:
        print("\nUnclaimed renamed files (no claim row reaches them): " + ", ".join(unclaimed))
    if not out and not unclaimed:
        print("No renames in the range.")
    return live, counts


def main(argv=None, skipped_text=None):
    """SKIPPED_TEXT (tools/reportlint.py [M1]): the report's text in place of `--skipped REPORT`, so no file is written."""
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("range")
    ap.add_argument("--skipped")
    ap.add_argument("--master", default="master")
    ap.add_argument("--lane")
    ap.add_argument("--all", action="store_true", help="no effect: every row is listed")
    ap.add_argument("--table-only", action="store_true", help="no effect: only the claims table releases a row")
    ap.add_argument("--evidence", action="store_true",
                    help="the stale-claim rule's verdict and citations per claim row (Servbot is read with "
                         "`servbot ls --all --json`; master subjects and landings from git)")
    ap.add_argument("--late", metavar="STEP0",
                    help="with --evidence and --task: allow clause (iii), late release, through this fix round's own Step 0 "
                         "master merge STEP0")
    ap.add_argument("--base", metavar="BASE",
                    help="with --late (required there): the fix round's BASE as its report names it, its Step 0 master "
                         "merge; --late must be exactly this commit")
    ap.add_argument("--task", default=os.environ.get("SERVBOT_TASK") or None,
                    help="with --evidence: this task's exact Servbot id (default $SERVBOT_TASK): its own claim row (this "
                         "attempt, this lane, one Servbot record) is exempt; an open fix round still blocks its parent's "
                         "row, also when it is --task; clause (iii) binds STEP0 to its Servbot start")
    ap.add_argument("--rule", choices=("23", "base"), default="23",
                    help="with --evidence: the live test, `23` (default; ruling 23 as clarified 2026-11-22 21:35: live = "
                         "queued or running now, or reviewed CHANGES and not yet merged; a task absent from Servbot is "
                         "historical; only an unreadable Servbot is unknown = LIVE) or `base` (the base rule and clauses "
                         "(i)-(iii), --late)")
    ap.add_argument("--repo", default=".")
    a = ap.parse_args(argv)
    a.skipped_text = skipped_text
    try:
        return run(a)
    except Error as e:
        print(f"namepreflight: error: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
