#!/usr/bin/env python3
"""Naming preflight: did a rename in this range reach a file another lane had claimed? (retro 2026-11-21, proposal 1)

    .venv/bin/python tools/namepreflight.py BASE..TIP [--skipped REPORT] [--master REF] [--lane NAME] [--all] [--table-only] [--repo DIR]

For every symbol rename the lane made in `BASE..TIP` (old -> new) it lists each file the rename changed (the
`config/symbols.*.txt` file that records it included) and, for each file, **every** `docs/claims.md` row that covered the file
at the rename commit's parent, whatever its state or lane (two rows with one lane and scope are two rows), plus each other
lane's open claim on master (`--master`, default `master`; pass an older master commit to replay a past review). Rows come from
the live table: a row the sweep had moved to `docs/claims-archive.md` before that parent is over and not listed (m7-claimsarch1). Each row
gets a disposition:

- `released at SHA (done[, after the rename])`: the row was already closed at the rename commit's parent; SHA is the
  first-parent master commit that brought that closed line in (`released (closed at the parent)` when master never had
  it). Only the claims table releases a row, and only at or before the rename: a merge or commit subject naming the task
  does not, nor does master closing the row later.
- `own lane`: the lane's own (`--lane`, default the current branch) row, open at the parent; not counted.
- `UNRELEASED`: open at the parent (or open on master): counted, exit 1, whatever follows. Annotations: `reverted in SHA`
  (a later commit in the range renamed it back in that file) / `reverts SHA` (this commit is that rename back), and
  `(closed on master later at SHA)`, `(closed on master later, archived (docs/claims-archive.md:N))` (master moved the row,
  closed, to the archive; m7-claimsarch1) or `(removed on master later at SHA)`.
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

`--evidence` (m7-claimevid1, fixed in m7-claimevid1fix): the stale-claim rule (docs/lane-rules-naming.md, "Stale claims" [N1],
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
(and running's two waits, parked and ready, whose claims Servbot holds: m7-retrotool8; any other state is not, m7-harden4),
when a fix round of it (`NAME[-]fix*`) is, or when the latest finished review with a
verdict of the task or of a fix round said CHANGES (a queued, running or verdict-less review leaves it in effect) and the
work is not in master: no master subject names the task (announcements and reverts left out) and no tip of the task or a fix
round is merged in `servbot tip ls --all` with its revision an ancestor of master; else `historical`, and a task absent from `servbot ls --all` is historical too. Only a failing Servbot call is
unknown: every row `LIVE` (exit 1, not 2). This lane's own rows are `own-lane`. `--late` needs `--rule base`.

`--manifest` (m7-retrotool1, retro 2026-11-24 #1; advisory, ruling 23 stays the authority): the rename manifest of the
range's own commits (address, old -> new, commits, defining file at BASE and TIP, callers at TIP, fixture old -> new, registry
lines), then claim timing per file it touches (`--timing all`: every edited file): [T1] an edit before this lane's open row
covers the file, [T2] an edit after the row lapsed, [T3] a moved file's destination not covered, [T4] a section-level row
without the renamed address (a release row naming it later is said so); then BASE eligibility, devicelint and FAKEMATCH marker problems measured on the BASE text (and
`--formlint`: formlint on BASE's whole file in BASE's compilation context, its tree, headers and compiler settings, the
object's symbols renamed to this checkout's names) apart from the TIP result: [B1] a BASE finding makes the function
ineligible even if a later commit cleaned it; [B2] a lint that did not measure at BASE or at the tip (devicelint or
fakematch raised, a formlint error or skip; m7-retrotool3 widened it from BASE formlint) prints `UNRESOLVED (status N: ...)`
in its cell and as the verdict, never yes, cannot be acknowledged, and the run exits 3; then competing claims, each other
lane's row on a manifest file judged, on the callers of every rename in that file together (FUNCTIONAL bodies and the PC
functest fixtures that name the function included), from its task's own range (its report's review range, else its tip from its Step 0 merge; `--task-range ID=A..B` replays;
`--competing ID` judges a task whose row names no path, such as "their callers' identifiers"):
[C1] a LIVE row whose range changes a manifest caller. Then (m7-retrotool6, retro 2026-11-26 #2) leftover old names:
[L1] a whole-word old name still at the tip in `include/ src/ tools/ config/ tests/` (docs never read), per file with its
lines, attributed to the renamed unit (a unit that still owns the name, such as st06's own `func_80122C34`, is not a
leftover; a shared-file line naming no unit while another unit owns the name is an ambiguous note); [L2] an overlay's
unit-prefixed old name left anywhere there: the objcopy `unit__OLD`, the functest registry/fixture `unit_OLD` (the row
`{"st05_OLD", functest_st05_OLD}`, m7-retrotool6fix) or a fixture file `src/pc/functest/unit_OLD.c`; and the claim rows of the tasks the range's own commits wrote: [D1] two
open rows of one task and attempt, [D2] a row still open after a row of its task was closed in the range or after a
commit whose subject releases it. With `--report`, [W1] (a warning, never in the exit status) a check line `- LINT: <pass>`
with no retained output (no existing output path on the line, no `.team/<task>-<lint>*` with `--task`).
`- namepreflight ack [TAG] `subject`: why` lines in `--report` dispose of one finding each. Tests:
tests/test_namepreflight_manifest.py; full text in docs/commands.md.

Output: a Markdown table to paste into a naming report (file | rename | claim row | lane/task | disposition), then the
inherited and skipped lists. Last line `namepreflight: OK ...` (exit 0) or `namepreflight: UNRELEASED ...` (exit 1);
exit 2 on a usage or git error. Standard library only; claim rows are parsed with tools/claimslint.py, git runs through
tools/branchclash.py's helper. Tests: tests/test_namepreflight.py.
"""
from branches import integration_branch
import argparse
import bisect
import math
import datetime
import hashlib
import json
from pathlib import Path
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import branchclash  # noqa: E402
import claimslint  # noqa: E402
import gitrec  # noqa: E402

CLAIMS = claimslint.CLAIMS
# docs/claims.md holds the live rows; the rows that are over move to the archive (m7-claimsarch1). Every rule here reads the live
# table at each revision; the archive is read in two places only, both about master now: release()'s note that a row open at the
# rename was closed on master later, and --evidence's place of a row master no longer has in docs/claims.md
ARCHIVE = claimslint.ARCHIVE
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
OPEN_START, OPEN_ANYWHERE = claimslint.OPEN_START, claimslint.OPEN_ANYWHERE  # one rule, kept in claimslint (its sweep uses it)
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
    # A suffixed exact file is ambiguous: retain conservative coverage, without recovering an exact
    # claim through the later scans. Non-file spans (directories, globs, unit/file shorthand) still
    # reach those scans; only their attached suffix is hidden. Preserve positions for exclusions.
    pats, spans, ambiguous = set(), [], []
    def exact_inline(m):
        path, suffix = m.group("path"), m.group("suffix")
        exact = FULL_PATH.fullmatch(path) or SYMBOLS_PATH.fullmatch(path)
        if exact and suffix not in ("", "."):
            if not excluded(scope, m.start()):
                if path.startswith("src/"):
                    pats.add(("dir", path.rsplit("/", 1)[0] + "/"))
                else:
                    pats.add(("any", path.rsplit("/", 1)[-1]))
            # Keep the path text: its unit word still supplies context to later bare files.
            ambiguous.append((m.start(), m.end() - len(suffix)))
        return m.group(0)[:len(m.group(0)) - len(suffix)] + " " * len(suffix) if suffix else m.group(0)
    scope = re.sub(r"(?P<ticks>`+)(?P<path>(?:src/|config/symbols)[^`\n]*)(?P=ticks)"
                   r"(?P<suffix>[^`\s,;:)\]}]*)", exact_inline, scope)
    for m in (*FULL_PATH.finditer(scope), *SYMBOLS_PATH.finditer(scope)):
        spans.append(m.span())
        if not any(a <= m.start() < b for a, b in ambiguous) and not excluded(scope, m.start()):
            pats.add(("path", m.group(0)))
    for m in DIR_PATH.finditer(scope):
        spans.append(m.span())
        if not excluded(scope, m.start()):
            pats.add(("dir", m.group(0)))
    for m in UNIT_FILE.finditer(scope):
        spans.append(m.span(2))
        if not any(a <= m.start() < b for a, b in ambiguous) and not excluded(scope, m.start()):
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


is_closed = claimslint.is_closed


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

    def archive_at(self, rev):
        """The archived rows at REV, as claims_at gives them (none before the archive existed)."""
        key = ("archive", rev)
        if key not in self._claims:
            text = git(self.path, "show", f"{rev}:{ARCHIVE}", check=False)
            self._claims[key] = [(n, la, sc, st, raw, row_patterns(sc)) for n, la, sc, st, raw in claim_rows(text)]
        return self._claims[key]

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
            self._anc[key] = gitrec.known_ancestor(self.path, a, b, "namepreflight")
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
                arch = [r for r in self.archive_at(self.master) if r[1] == lane and r[2] == scope]
                gone = [nc for line, nc in self.history()[1].items()
                        if (lambda x: x and x[:2] == [lane, scope])(claimslint.split_cells(line))]
                if arch and all(is_closed(r[3]) for r in arch):   # moved to the archive closed: master closed it later
                    note = f"closed on {self.master} later, archived ({ARCHIVE}:{arch[-1][0]})"
                else:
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
    for change in gitrec.name_status(git(repo, "diff", "-M", "--name-status", "-z", parent, commit)):
        if change.status == "R":
            moved[change.new] = change.old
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
# Ruling 23 as clarified 2026-11-22 21:35 (m7-harden4 row 1, harden3 review P2 #1): live = queued or running now; a missing or an
# unknown state is not (the only unknown is an unreadable Servbot). Running includes its two waits (m7-retrotool8, retro 2026-11-27
# #3, docs/lane-rules-naming.md [N2]): `parked` (running, parked on a job) and `ready` (its job done, the same task resumes on the
# same lane), the states whose claims Servbot itself holds (servbot core.HOLDING: running, parked, ready).
LIVE_STATES = ("queued", "running", "parked", "ready")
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
    merged tip is a landing even when no master subject names its task). The tests replace this function with a fake.
    The open tips alone cannot answer that. The full listing took 58 s for 1,400 tips on 2026-12-29 (limit 300 s); a timeout is an
    Error, which leaves the row LIVE and is cited, never an empty list (m7-tiplookup20a)."""
    return servbot_json("tip", "ls", "--all")


# m7-evidsnap1: `tools/mjs/run.py --servbot-snapshot` captures both lists at submit time, publishes them content-addressed and
# write-once (tools/mjs/verdicts.py) and names them to the job in these variables; `--servbot-state` / `--servbot-tips` default to them.
SNAP_TASKS, SNAP_TIPS, SNAP_CAPTURED = "MML_SERVBOT_TASKS", "MML_SERVBOT_TIPS", "MML_SERVBOT_CAPTURED"
ADDRESSED = re.compile(r"[0-9a-f]{64}\.json")


def read_snapshot(path, what):
    """(items, tips) from a Servbot JSON snapshot at PATH, else ValueError or OSError: items is the list of task (or tip)
    objects; tips is the tip list of a combined `{"tasks", "tips"}` tasks snapshot (m7-retrotool21), else None. A
    content-addressed file (`<sha256>.json`, as tools/mjs/run.py publishes it) must hash to its name."""
    raw = Path(path).read_bytes()
    name = Path(path).name
    if ADDRESSED.fullmatch(name) and hashlib.sha256(raw).hexdigest() != name[:-5]:
        raise ValueError("content does not match its content address")
    items, tips = json.loads(raw), None
    if what == "task" and isinstance(items, dict):
        if not isinstance(items.get("tasks"), list) or not isinstance(items.get("tips"), list) \
                or any(not isinstance(t, dict) for t in items["tips"]):
            raise ValueError("expected an object with a `tasks` list and a `tips` list of objects")
        items, tips = items["tasks"], items["tips"]
    if not isinstance(items, list) or any(
            not isinstance(t, dict) or not isinstance(t.get("id"), str)
            or not isinstance(t.get("state"), str) for t in items):
        raise ValueError(f"expected a list of {what} objects with id and state strings")
    return items, tips


def snapshot_source(a):
    """The heading words naming where Servbot data comes from: live, or the snapshot files and their capture time."""
    tasks, tips = getattr(a, "servbot_state", None), getattr(a, "servbot_tips", None)
    if not tasks:
        return "Servbot: live (`servbot ls --all --json`, `servbot tip ls --all --json`)"
    captured = getattr(a, "servbot_captured", None)
    if not captured:
        try:
            captured = datetime.datetime.fromtimestamp(os.stat(tasks).st_mtime, datetime.timezone.utc).strftime(
                "%Y-%m-%dT%H:%M:%SZ") + " (file time)"
        except OSError:
            captured = "unknown (file missing)"
    if tips:
        held = f"tips `{tips}`"
    else:
        try:
            held = "tips in the same file" if read_snapshot(tasks, "task")[1] is not None else "no tips: merged tips unproved"
        except (OSError, ValueError):
            held = "no tips: merged tips unproved"
    return (f"Servbot: SNAPSHOT, not live (tasks `{tasks}`, " + held
            + f"; captured {captured})")


def claim_state(a, rule="23"):
    """Read Servbot snapshots without consulting live Servbot, or read live state. The tasks snapshot is either the list
    `servbot ls --json` prints (tasks only: no merged tip is proved unless `--servbot-tips` names the tips snapshot; m7-evidsnap1)
    or an object `{"tasks": [...], "tips": [...]}` holding `servbot ls --all --json` and `servbot tip ls --all --json` as taken
    together (tools/mjs/namepreflight_job.py stages it; m7-retrotool21): the same results as a live read of that moment. An
    unreadable or invalid file is unknown and fails closed: a bad tasks or tips file is a Servbot error (every row LIVE)."""
    snapshot = getattr(a, "servbot_state", None)
    tips_file = getattr(a, "servbot_tips", None)
    if snapshot:
        tips, tips_err = [], "tasks-only snapshot has no merged tips"
        try:
            tasks, tips = read_snapshot(snapshot, "task")
        except (OSError, ValueError) as e:
            return [], f"Servbot snapshot {snapshot}: {e}", [], "tasks-only snapshot has no merged tips"
        if tips is not None:
            if tips_file:
                return [], f"Servbot snapshot {snapshot}: holds tips already; --servbot-tips {tips_file} is ambiguous", [], \
                    "tasks-only snapshot has no merged tips"
            return tasks, None, tips, None
        if not tips_file:
            return tasks, None, [], tips_err
        try:
            tips, _ = read_snapshot(tips_file, "tip")
        except (OSError, ValueError) as e:
            return [], f"Servbot tips snapshot {tips_file}: {e}", [], f"tips snapshot {tips_file}: {e}"
        return tasks, None, tips, None
    try:
        tasks, err = servbot_tasks(), None
    except Error as e:
        if rule != "23":
            raise
        tasks, err = [], str(e)
    tips, tips_err = [], None
    if rule == "23" and err is None:
        try:
            tips = servbot_tips()
        except Error as e:
            tips_err = str(e)
    return tasks, err, tips, tips_err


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
LANE_WORD = re.compile(r"(?:lane\d*|swfix|decomp|farmhits|master|" + re.escape(integration_branch()) + r")")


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
    """The stale-claim rule (docs/lane-rules-naming.md, "Stale claims" [N1], orchestrator 2026-11-22) for one claim row."""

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
            out = git(self.repo, "log", "-z", "--branches", self.master, "--format=%H%x00%P%x00%ct%x00%s")
            for sha, par, ct, subj in gitrec.log_records(out, 4):
                info[sha] = (par.split(), int(ct), subj)
            fp = git(self.repo, "rev-list", "--first-parent", "--reverse", self.master).split()
            on = set(git(self.repo, "rev-list", self.master).split())
            rev = {}
            out = git(self.repo, "log", "-z", self.master, "--grep=This reverts commit", "--reverse", "--format=%H%x00%B")
            for sha, body in gitrec.log_records(out, 2):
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
            self._anc[(a, b)] = gitrec.known_ancestor(self.repo, a, b, "namepreflight")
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
        if not self.ancestor(land, parents[1]) or gitrec.is_ancestor(self.repo, land, parents[0]):     # raises: "no" accepts here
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
        when its task, by exact id and attempt (none = r1), is queued or running now (LIVE_STATES: parked and ready are
        running's waits, m7-retrotool8; m7-harden4: a missing or another state is not), when a fix round of it (`NAME[-]fix*`) is, or when the latest finished review with a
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
        cites.append("not queued, running, parked or ready, no open fix round, no CHANGES review left unmerged: historical (ruling 23)")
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
    if getattr(a, "manifest", False):
        return run_manifest(a, git(a.repo, "rev-parse", base).strip(), git(a.repo, "rev-parse", tip).strip(), own, r)
    short = lambda c: c[:10]  # noqa: E731

    events = []  # (commit, path, base path, old, new)
    commits = own_commits(a.repo, base, tip)
    for c in commits:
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
             + "; " + snapshot_source(a)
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
    problems = family_findings(a.repo, tip, manifest_renames(a.repo, base, tip, commits))
    for tag, msg in problems:
        print(f"namepreflight: [{tag}] {msg}{to_clear(tag)}")
    if getattr(a, "evidence", False):
        counts = ", ".join(f"{n} {v}" for v, n in sorted(live[1].items())) or "no claim rows"
        if live[0]:
            print("To clear a LIVE row: revert the renames in its files and list them under the report's deferrals (rerun with "
                  "--skipped REPORT) until that task is merged; ruling 23 decides what is live.")
            print(f"namepreflight: LIVE {live[0]} claim row(s) over renamed files ({nfiles} file(s); {counts})")
            return 1
        if problems:
            return 1
        print(f"namepreflight: OK evidence ({len(events)} rename(s) in {nfiles} file(s); {counts})")
        return 0
    if counted:
        print("To clear an UNRELEASED row: its owner releases it in docs/claims.md, or revert the renames in its files and list them "
              "under the report's deferrals (rerun with --skipped REPORT); ruling 23 (only a live claim blocks): --evidence.")
        print(f"namepreflight: UNRELEASED {counted} claim row(s) over renamed files ({nfiles} file(s);"
              f" {revcount} of them reverted)")
        return 1
    if problems:
        return 1
    print(f"namepreflight: OK ({len(events)} rename(s) in {nfiles} file(s))")
    return 0


def print_evidence(a, r, base, tip, own, reach, table):
    """The `--evidence` table: one row per (file, claim row) a rename reached, at the file's earliest rename commit.
    Returns (LIVE count, {verdict: count})."""
    rule = getattr(a, "rule", "23")
    tasks, err, tips, tips_err = claim_state(a, rule)
    ev = Evidence(a.repo, a.master, tasks, a.late, base, tip, current=a.task, lane=own,
                  step0_base=getattr(a, "base", None), rule=rule, servbot_error=err, tips=tips, tips_error=tips_err)
    at_master, archived = {}, {}
    for n, _la, _sc, _st, raw, _p in r.claims_at(a.master):
        at_master.setdefault(raw.strip(), n)
    for n, _la, _sc, _st, raw, _p in r.archive_at(a.master):
        archived.setdefault(raw.strip(), n)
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
        elif raw.strip() in archived:   # master moved the row, word for word, to the archive (m7-claimsarch1)
            where = f"{ARCHIVE}:{archived[raw.strip()]} at {a.master}"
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


# --- m7-retrotool1: the rename manifest, claim timing, BASE eligibility and competing claims (retro 2026-11-24 #1) -------------

SYMFILE_UNIT = re.compile(r"^config/symbols\.[A-Za-z0-9]+\.(?:ovl\.)?([A-Za-z0-9_]+)\.txt$")
UNIT_ADDR = re.compile(rf"\b({UNIT})\b[`\s:]*((?:0x)?8[0-9A-Fa-f]{{7}})(?![0-9A-Fa-f])")
ROW_ADDR = re.compile(r"(?<![0-9A-Za-z_])(?:0x|func_)?(8[0-9A-Fa-f]{7})(?![0-9A-Fa-f])")
REGISTRY = ("src/pc/functest/main.c", "src/pc/functest/functest.h", "src/pc/functest/wraps.c")
ACK = re.compile(r"^\s*[-*]\s+namepreflight ack \[([A-Z]\d)\]\s+(?:`([^`]{8,})`|\"([^\"]{8,})\")\s*:\s*(.+)$")
MANIFEST_TAGS = {
    "F1": "overlay data stem differs from its family",
    "T1": "edit before claim", "T2": "claim lapsed before a later edit", "T3": "renamed path not claimed",
    "T4": "address missing from a section-level claim", "B1": "BASE lint finding (ineligible)",
    "B2": "a lint did not measure at BASE or tip (eligibility UNRESOLVED, exit 3)",
    "C1": "competing live claim whose own range changes a caller",
    "L1": "old name left at the tip (m7-retrotool6)", "L2": "prefixed overlay old name left in a fixture (m7-retrotool6)",
    "D1": "two open claim rows of one task (m7-retrotool6)", "D2": "claim row open after its release (m7-retrotool6)"}
# What to change to clear each manifest finding (m7-reportfill1, user 2026-11-26 item 9.5), printed after it as ` -- to clear: ...`. The
# message alone is what an ack's quoted subject is matched against. ACK_FORM is the report line that accounts for a finding instead.
ACK_FORM = "- namepreflight ack [TAG] `<8+ chars of the message>`: <why, 3+ words>"
MANIFEST_FIX = {
    "F1": "reuse the sibling stem or cite Family exception: <reason> in this symbol's naming row",
    "T1": "a claim row must precede the first edit; for a commit already made, write the ack line in the report: " + ACK_FORM,
    "T2": "commit a claim row that covers the file again before the next edit; for the edit already made, write the ack line",
    "T3": "add the renamed destination path to your open claim row in docs/claims.md (a new commit), or write the ack line",
    "T4": "add the function's address to your claim row's address list in docs/claims.md (a new commit), or write the ack line",
    "B1": "revert the rename (the function is ineligible at BASE: docs/lane-rules-naming.md), or write the ack line naming the ruling "
          "that allows it",
    "B2": "make the lint measure (fix the parse error or setup it names) and rerun; a B2 cannot be acknowledged",
    "C1": "revert the rename's edits in that file and defer it (list it under the report's deferrals) until the LIVE task is merged, or "
          "write the ack line with the ruling 23 reason it is not live",
    "L1": "replace the old name with the new one at the lines named (a comment or doc too), or write the ack line",
    "L2": "rename the fixture file (`git mv`) and its registry/fixture names to the new name, or write the ack line",
    "D1": "close all but one of the task's open rows in docs/claims.md (one row per task)",
    "D2": "set that row's state to released in docs/claims.md (a new commit)",
    "W1": "retain the lint's output (`tools/checksummary.py run --check NAME -- COMMAND`) and name its path on the line, or drop the "
          "passing claim",
}


def to_clear(tag):
    """The ` -- to clear: ...` hint printed after a manifest finding (empty for an unknown tag)."""
    return f" -- to clear: {MANIFEST_FIX[tag]}" if tag in MANIFEST_FIX else ""


def name_word(name):
    """NAME as a word that may follow `_` (`st13_func_8010BB8C`, `st13__func_...` hold `func_8010BB8C`), never a letter or digit."""
    return re.compile(rf"(?<![A-Za-z0-9]){re.escape(name)}(?![A-Za-z0-9_])")


def symfile_names(repo, rev, path, cache):
    """{ADDR: (name, rest)} of a symbols file at REV ({} when absent)."""
    key = (rev, path)
    if key not in cache:
        out = {}
        for line in git(repo, "show", f"{rev}:{path}", check=False).splitlines():
            m = SYMBOL_LINE.match(line.strip())
            if m:
                out[m.group(2).upper()] = (m.group(1), m.group(3))
        cache[key] = out
    return cache[key]


def default_name(addr, rest):
    return ("func_" if "type:func" in (rest or "") else "D_") + addr


def manifest_renames(repo, base, tip, commits):
    """The net renames of the range's own commits: [{unit, addr, old, new, kind, symfile, commits}], the old name read at
    BASE and the new one at TIP (a default `func_`/`D_` name where the file has no line), only for addresses an own commit's
    symbols diff touched (a rename a merge brought in is not the range's). A rename undone in the range drops out."""
    touched, cache = {}, {}
    for c in commits:
        for line in git(repo, "diff", "-U0", f"{c}^", c, "--", "config/").splitlines():
            if line.startswith("+++ b/"):
                cur = line[6:]
            elif line[:1] in "+-" and not line.startswith(("+++", "---")):
                m = SYMBOL_LINE.match(line[1:].strip())
                if m and SYMFILE_UNIT.match(cur or ""):
                    touched.setdefault((cur, m.group(2).upper()), []).append(c)
    out = []
    for (path, addr), cs in sorted(touched.items()):
        b = symfile_names(repo, base, path, cache).get(addr)
        t = symfile_names(repo, tip, path, cache).get(addr)
        rest = (t or b or (None, ""))[1]
        old = b[0] if b else default_name(addr, rest)
        new = t[0] if t else default_name(addr, rest)
        if old == new:
            continue
        kind = "func" if "type:func" in rest or old.startswith("func_") or new.startswith("func_") else "data"
        out.append({"unit": SYMFILE_UNIT.match(path).group(1), "addr": addr, "old": old, "new": new, "kind": kind,
                    "symfile": path, "commits": list(dict.fromkeys(cs))})
    return out


def asm_families(root, targets):
    """Use families' extent hashes and relocation order without loading disc payloads.
    Only decode sizes that contain a requested symbol in the target overlay."""
    import dupes
    import families

    sizes, funcs, names, sources, bodies, measured = set(), [], {}, {}, {}, set()
    paths = (root / "expected/split").glob("st??/asm/*.s")
    for path in sorted(paths, key=lambda p: (p.parents[1].name not in targets, p)):
        unit = path.parents[1].name
        text = path.read_text()
        headers = list(families.HEADER.finditer(text))
        for i, header in enumerate(headers):
            name, size = header[1], int(header[2], 16)
            body = text[header.start():headers[i+1].start() if i+1 < len(headers) else None]
            if unit in targets and targets[unit].intersection(families.symbol_sequence(body)):
                sizes.add(size)
            if size and size % 4 == 0 and (unit in targets or size in sizes):
                bodies[unit, name] = (size, body)
    for (unit, name), (size, body) in bodies.items():
        if size not in sizes:
            continue
        words = re.findall(r"/\*\s*\w+\s+([\da-fA-F]{8})\s+([\da-fA-F]{8})\s*\*/", body)
        if len(words) * 4 != size:
            continue
        start = int(words[0][0], 16)
        if unit in targets:
            measured.update((unit, s) for s in families.symbol_sequence(body) if s in targets[unit])
        code = bytes.fromhex("".join(word for _, word in words))
        digest = dupes.hash_words(dupes.mask_function(dupes.decode_function(code, start)))
        funcs.append(dupes.Func(unit, "stage", start, start + size, digest, ""))
        names[unit, start] = name
        sources[unit, name] = dict(state="ASM", file=None, asmdir=None)
    return families.build_families(funcs, sources, root, names=names,
                                   asm_of=lambda _, u, n, d: bodies[u, n][1]), measured


def source_families(repo, tip, targets, cache):
    """The evidence clone has no expected/. Require the same function name and
    identical matching C tokens apart from the overlay data slots."""
    import families

    callers = set()
    for unit, symbols in targets.items():
        for symbol in symbols:
            for path in grep_files(repo, tip, symbol, [unit_dir(unit)]):
                for name, (_, _, body, _, _) in c_functions(file_at(repo, tip, path, cache)).items():
                    if symbol in TOKEN.findall(body):
                        callers.add(name)
    groups = {}
    for name in sorted(callers):
        for path in grep_files(repo, tip, name, ["src/ovl/st??/*.c"]):
            unit = path.split("/")[2]
            fn = c_functions(file_at(repo, tip, path, cache)).get(name)
            if not fn:
                continue
            data = {s for s, rest in symfile_names(repo, tip, f"config/symbols.us.ovl.{unit}.txt", cache).values()
                    if "type:func" not in rest}
            tokens = TOKEN.findall(fn[2])
            seq = [s for s in tokens if s in data or DEFAULT_NAME.fullmatch(s) and s.startswith("D_")]
            key = name, tuple(None if t in seq else t for t in tokens), families.shape(seq)
            groups.setdefault(key, []).append(dict(unit=unit, name=name, syms=seq))
    return [{"members": members} for members in groups.values() if len(members) > 1]


def family_exception(row_text, entry):
    for line in row_text.splitlines():
        cells = [s.strip().replace("`", "") for s in line.split("|")]
        if (len(cells) >= 6 and cells[1].lower() == f"{entry['unit']} 0x{entry['addr']}".lower()
                and cells[2].split()[:1] == [entry["new"]] and cells[3] == "data"
                and re.search(r"\bfamily exception:\s*\w", cells[4], re.I)):
            return True
    return False


def family_findings(repo, tip, entries):
    import families

    cache, targets, renamed = {}, {}, {}
    for e in entries:
        unit, name = e["unit"], e["new"]
        if e["kind"] != "data" or not re.fullmatch("st[0-9a-f]{2}", unit) or DEFAULT_NAME.fullmatch(name):
            continue
        if family_exception(file_at(repo, tip, f"docs/naming/{unit}.md", cache), e):
            continue
        targets.setdefault(unit, set()).add(name)
        renamed[unit, name] = e
    if not targets:
        return []
    root = Path(repo)
    found = []
    covered = set()
    if git(repo, "rev-parse", tip).strip() == git(repo, "rev-parse", "HEAD").strip():
        if (root / "expected/split").is_dir():
            found, covered = asm_families(root, targets)
    missing = {u: names - {s for unit, s in covered if unit == u} for u, names in targets.items()}
    found.extend(source_families(repo, tip, missing, cache))
    issues = set()
    for family in found:
        for m in family["members"]:
            unit, seq = m["unit"], m["syms"]
            for name in targets.get(unit, set()).intersection(seq):
                slot = seq.index(name)
                siblings = set()
                for other in family["members"]:
                    if other["unit"] == unit or families.shape(other["syms"]) != families.shape(seq):
                        continue
                    symbol = other["syms"][slot]
                    if symbol.startswith(other["unit"].capitalize() + "_"):
                        siblings.add(symbol)
                stems = {s[4:] for s in siblings}
                if len(stems) == 1 and name[4:] not in stems:
                    issues.add(("F1", f"{unit} 0x{renamed[unit, name]['addr']} {name} in {m['name']} "
                                      f"matches the slot of {', '.join(sorted(siblings))}"))
    return sorted(issues)


def grep_files(repo, rev, word, paths, whole=True):
    flag = "-w" if whole else "-F"
    out = git(repo, "grep", "-l", flag, "-e", word, rev, "--", *paths, check=False)
    return [l.split(":", 1)[1] for l in out.splitlines() if ":" in l]


def file_at(repo, rev, path, cache):
    key = (rev, path)
    if key not in cache:
        cache[key] = git(repo, "show", f"{rev}:{path}", check=False)
    return cache[key]


_C_FUNCS = {}


def c_functions(text):
    """{name: (first line, last line, literal-free body, body start, body end)} of the C definitions devicelint sees (the
    matching build's), cached per text."""
    if text in _C_FUNCS:
        return _C_FUNCS[text]
    _C_FUNCS[text] = _c_functions(text)
    return _C_FUNCS[text]


def _c_functions(text):
    import devicelint
    src = devicelint.Src(text)
    return {n: (src.line(f[1]), src.line(f[3]), src.lit[f[2]:f[3] + 1], f[2], f[3] + 1) for n, f in src.funcs.items()}


_ALL_FUNCS = {}


def all_functions(text):
    """[(name, first line, last line, literal-free body, body start, body end)] of every C definition in TEXT, the bodies of
    every conditional group included (a FUNCTIONAL body under `#ifdef NON_MATCHING`, a `VERSION_PC` one), directive lines
    blanked and comments ignored; a name defined in two groups is listed twice (m7-retrotool1 review P2 #2: callers and
    changed functions are read in every build, the eligibility lints in the matching one, `c_functions`)."""
    if text not in _ALL_FUNCS:
        import devicelint
        import formlint
        _code, lit, _c = devicelint.scan(text)
        lit, _spans = formlint.blank_directives(lit)
        nl = [i for i, ch in enumerate(text) if ch == "\n"]
        line = lambda pos: bisect.bisect_left(nl, pos) + 1  # noqa: E731
        _ALL_FUNCS[text] = [(f[0], line(f[1]), line(f[3]), lit[f[2]:f[3] + 1], f[2], f[3] + 1) for f in devicelint.functions(lit)]
    return _ALL_FUNCS[text]


def definition_file(repo, rev, unit, name, cache):
    """The path under the unit's directory that defines NAME at REV (a C body or an INCLUDE_ASM line), else None."""
    for path in grep_files(repo, rev, name, [unit_dir(unit) + "/"]):
        if not path.endswith(".c"):
            continue
        text = file_at(repo, rev, path, cache)
        if name in c_functions(text) or re.search(rf"\bINCLUDE_ASM\s*\([^)]*\b{re.escape(name)}\s*\)", text) \
                or re.search(rf"^[ \t]*(?:[A-Za-z_]\w*[ \t*]+)+{re.escape(name)}\s*\([^;{{}}]*\)\s*\{{", text, re.M):
            return path
    return None


WHOLE_FILE = "(file)"  # a caller that is a whole file (a fixture naming the function outside any body): any change counts


def fixture_prefix(unit):
    return "" if unit in ("main", "logo") else f"{unit}_"


def registry_rx(unit, name):
    if unit in ("main", "logo"):
        return re.compile(rf"(?<![\w]){re.escape(name)}(?![\w])")
    return re.compile(rf"(?<![A-Za-z0-9]){re.escape(unit)}__?{re.escape(name)}(?![\w])")


def manifest_entry_details(repo, base, tip, e, cache):
    """Fill one rename's definition file, callers (path:function at TIP), fixtures (old at BASE, new at TIP) and registry
    lines (old forms at BASE, new forms at TIP)."""
    e["def_base"] = definition_file(repo, base, e["unit"], e["old"], cache) if e["kind"] == "func" else None
    e["def_tip"] = definition_file(repo, tip, e["unit"], e["new"], cache) if e["kind"] == "func" else None
    callers, decls = [], []
    scope = [unit_dir(e["unit"]) + "/"] if e["unit"] not in ("main", "logo") else ["src/", ":(exclude)src/pc/"]
    for path in grep_files(repo, tip, e["new"], scope + ["include/"]):
        text = file_at(repo, tip, path, cache)
        if path.endswith(".c"):
            rx = name_word(e["new"])
            hits = {fn for fn, _a, _b, body, *_s in all_functions(text) if fn != e["new"] and rx.search(body)}
            callers += [f"{path}:{fn}" for fn in sorted(hits)]
        elif path.startswith("include/"):
            decls.append(path)
    # m7-retrotool3 (item 2) + m7-lane4harden1 (item 1): the PC-only functest fixtures that call or name the function
    # (an overlay's by its objcopy prefix `unit__NAME`, main's and logo's by NAME) are callers too; a fixture naming it
    # only outside a function body (a `#define DG_SYM st05__NAME` line) is a caller as a whole file, `path:(file)`.
    # For overlays, `-w` misses `unit__NAME` because `_` is a word char, so grep fixed-string and filter with `registry_rx`.
    rx = registry_rx(e["unit"], e["new"])
    for path in grep_files(repo, tip, e["new"], ["src/pc/functest/"], whole=e["unit"] in ("main", "logo")):
        if not path.endswith((".c", ".h")) or path in REGISTRY:
            continue
        text = file_at(repo, tip, path, cache)
        hits = {fn for fn, _a, _b, body, *_s in all_functions(text) if fn != e["new"] and rx.search(body)}
        if hits:
            callers += [f"{path}:{fn}" for fn in sorted(hits)]
        elif rx.search(text):
            callers.append(f"{path}:{WHOLE_FILE}")
    e["callers"], e["decls"] = callers, decls
    pre = fixture_prefix(e["unit"])
    e["fixture_old"] = f"src/pc/functest/{pre}{e['old']}.c"
    e["fixture_new"] = f"src/pc/functest/{pre}{e['new']}.c"
    e["fixture_old_at_base"] = bool(git(repo, "ls-tree", "--name-only", base, e["fixture_old"], check=False).strip())
    e["fixture_new_at_tip"] = bool(git(repo, "ls-tree", "--name-only", tip, e["fixture_new"], check=False).strip())
    reg = []
    for rev, name, side in ((base, e["old"], "BASE"), (tip, e["new"], "TIP")):
        rx = registry_rx(e["unit"], name)
        for path in REGISTRY:
            for n, line in enumerate(file_at(repo, rev, path, cache).splitlines(), 1):
                if rx.search(line):
                    reg.append(f"{side} {path}:{n}")
    e["registry"] = reg


def manifest_files(repo, commits, entries, everything=False):
    """{path: [own commits editing it, oldest first]} and {commit: {dest: source}} (moves): the files the manifest touches
    (a file whose diff in an own commit names an old or new name of the manifest, a fixture path, a symbols file the
    manifest uses) or, with EVERYTHING, every file an own commit edits (docs/claims.md left out: it is the claim itself)."""
    words = set()
    for e in entries:
        words |= {e["old"], e["new"]}
    rxs = [name_word(w) for w in sorted(words)]
    fixed = {e["symfile"] for e in entries} | {e["fixture_old"] for e in entries} | {e["fixture_new"] for e in entries}
    edits, moves = {}, {}
    for c in commits:
        status = gitrec.name_status(git(repo, "diff", "-M", "--name-status", "-z", f"{c}^", c))
        changed = []
        for change in status:
            if change.status == "R":
                moves.setdefault(c, {})[change.new] = change.old
                changed += [change.old, change.new]
            else:
                changed.append(change.new or change.old)
        gone = {change.old for change in status if change.status == "D"}
        born = {change.new for change in status if change.status == "A"}
        for e in entries:  # a fixture move git does not pair (a small file whose text the rename changes): old -> new
            if e["fixture_old"] in gone and e["fixture_new"] in born:
                moves.setdefault(c, {})[e["fixture_new"]] = e["fixture_old"]
        per = file_diffs(git(repo, "diff", "-U0", "-M", f"{c}^", c)) if not everything else {}
        for path in changed:
            if path == CLAIMS:
                continue
            hit = everything or path in fixed
            if not hit:
                text = "\n".join("\n".join(r + a) for r, a in per.get(path, []))
                src = moves.get(c, {}).get(path)
                if src:
                    text += "\n" + "\n".join("\n".join(r + a) for r, a in per.get(src, []))
                hit = any(rx.search(text) or rx.search(path) for rx in rxs)
            if hit:
                edits.setdefault(path, []).append(c)
    return edits, moves


def section_addrs(scope, path):
    """The function addresses a row lists for PATH (`st00 `src/.../text_X.c` 801053B8 8010C294; ...`: the addresses after the
    file up to the next `;` or file mention), or None when the row names the file without addresses (a file-level claim)."""
    found, plain = set(), False
    base = path.rsplit("/", 1)[-1]
    for m in re.finditer(rf"(?<![\w/]){re.escape(path)}\b|(?<![\w/]){re.escape(base)}\b", scope):
        rest = scope[m.end():]
        stop = re.search(rf";|\b{FILE}\b|\bsrc/", rest)
        seg = rest[:stop.start()] if stop else rest
        addrs = {a.upper() for a in ROW_ADDR.findall(seg)}
        if addrs:
            found |= addrs
        else:
            plain = True
    return None if plain or not found else found


PATH_TOKEN = re.compile(r"(?<![\w/.~-])((?:src|include|tools|tests|config|docs|redux)/[A-Za-z0-9_./<>*-]*[A-Za-z0-9_>*/])")


def path_rx(token):
    """A claim's path token as a regex: `<unit>`-style placeholders match one name part, `*` any part of a name; a token
    ending in `/` is a directory."""
    out = ""
    for part in re.split(r"(<[^>]*>|\*)", token):
        out += r"[A-Za-z0-9_]+" if part.startswith("<") else r"[^/]*" if part == "*" else re.escape(part)
    return re.compile(out + (".*" if token.endswith("/") else "") + r"\Z")


def any_path_patterns(scope):
    """m7-retrotool1: every repository path a row names (any top directory, not only `src/` and the symbols files; placeholders
    and globs allowed), outside exclusion lists, for claim timing."""
    return [path_rx(m.group(1)) for m in PATH_TOKEN.finditer(scope) if not excluded(scope, m.start())]


class Timing:
    """Item 2: each manifest file's edits against this lane's own open claim rows at each editing commit's parent."""

    def __init__(self, r, own, base, commits, entries):
        self.r, self.own, self.base, self.commits = r, own, base, commits
        self._ua, self._memo, self._paths = {}, {}, {}
        self.by_def = {}  # (path) -> [(unit, addr)] of the manifest functions a row may claim by unit and address
        for e in entries:
            for p in (e.get("def_base"), e.get("def_tip")):
                if p:
                    self.by_def.setdefault(p, set()).add((e["unit"], e["addr"]))

    def own_rows(self, rev, path, addr=None):
        key = (rev, path, addr)
        if key not in self._memo:
            self._memo[key] = self._own_rows(rev, path, addr)
        return self._memo[key]

    def _own_rows(self, rev, path, addr=None):
        """[(row line, raw, "ok" or "section")] of this lane's open rows at REV covering PATH: by path, or for a manifest
        definition file by `UNIT ADDR`. With ADDR (a function renamed in PATH) a row that lists addresses for PATH (section
        level) covers it only when it lists ADDR; a row naming the file without addresses covers the whole file."""
        out = []
        defs = self.by_def.get(path, set())
        for n, lane, scope, state, raw, pats in self.r.claims_at(rev):
            if self.own not in lane_names(lane) or is_closed(state):
                continue
            if scope not in self._paths:
                self._paths[scope] = any_path_patterns(scope)
            by_path = covers(pats, path) or any(rx.match(path) for rx in self._paths[scope])
            if scope not in self._ua:
                self._ua[scope] = {(u, x[-8:].upper()) for u, x in UNIT_ADDR.findall(scope)}
            ua = self._ua[scope]
            if not (by_path or ua & defs):
                continue
            if addr is None:
                out.append((n, raw, "ok"))
                continue
            unit = next((u for u, x in defs if x == addr), None)
            if (unit, addr) in ua or (by_path and section_addrs(scope, path) is None) or \
                    (by_path and addr in (section_addrs(scope, path) or ())):
                out.append((n, raw, "ok"))
            else:
                out.append((n, raw, "section"))
        return out

    def closed_naming(self, path, c):
        """The first own commit after C whose claims hold a closed own row naming PATH (a release row), or None."""
        before = {row[4] for row in self.r.claims_at(f"{c}^")}  # rows already there at the edit (an old closed row) do not count
        for x in self.commits[self.commits.index(c) + 1:]:
            for n, lane, scope, state, raw, pats in self.r.claims_at(x):
                if raw not in before and self.own in lane_names(lane) and is_closed(state) and (
                        covers(pats, path) or any(rx.match(path) for rx in any_path_patterns(scope))):
                    return x
        return None

    def closed_listing(self, path, addr, c):
        """The first own commit after C whose claims hold a new closed own row naming ADDR (with PATH or its unit), or None."""
        before = {row[4] for row in self.r.claims_at(f"{c}^")}
        for x in self.commits[self.commits.index(c) + 1:]:
            for n, lane, scope, state, raw, pats in self.r.claims_at(x):
                if (raw not in before and self.own in lane_names(lane) and is_closed(state) and addr in raw.upper()
                        and (path in raw or (path_unit(path) or path) in raw)):
                    return x
        return None

    CATEGORY = (("src/pc/functest/", r"functests?|fixtures?|wraps"), ("include/", r"declarations?|decls|headers?"),
                ("src/", r"callers?'?"), ("docs/", r"naming(?:-log)?|docs"), ("config/", r"config|press|functest"))

    def category_hint(self, path, c):
        """The word by which an own open row at C^ claims PATH's kind without naming PATH ("callers' identifiers",
        "functests"): a path claim is what the timing rule asks for, so the finding stands, with this for a human."""
        rx = next((re.compile(rf"\b(?:{w})\b", re.I) for pre, w in self.CATEGORY if path.startswith(pre)), None)
        if rx is None:
            return None
        for n, lane, scope, state, raw, pats in self.r.claims_at(f"{c}^"):
            if self.own in lane_names(lane) and not is_closed(state):
                m = rx.search(re.sub(r"`[^`]*`", " ", scope))  # prose only, not a path
                if m:
                    return f"`{m.group(0)}`, {CLAIMS}:{n}"
        return None

    def check(self, edits, moves, entries):
        """[(tag, message)] findings and [line] notes (each file's first edit and the claim commit before it)."""
        findings, notes = [], []
        revs = [self.base] + self.commits
        addr_of = {}
        for e in entries:
            for c in e["commits"]:
                for p in (e.get("def_base"), e.get("def_tip")):
                    if p and e["addr"] not in addr_of.get((c, p), []):
                        addr_of.setdefault((c, p), []).append(e["addr"])
        for path in sorted(edits):
            cs = edits[path]
            first_claim, was_covered, reported = None, False, False
            for k, c in enumerate(cs):
                rows = [x for x in self.own_rows(f"{c}^", path) if x[2] == "ok"]
                is_dest = path in moves.get(c, {})
                if not rows and not is_dest and reported and not was_covered:
                    continue  # still before any claim: the T1 above stands for it
                if not rows:
                    reported = True
                    after = next((x for x in self.commits[self.commits.index(c) + 1:]
                                  if any(y[2] == "ok" for y in self.own_rows(x, path))), None)
                    closed = None if after else self.closed_naming(path, c)
                    claim = (f"claim commit {after[:10]} (after the edit)" if after else
                             f"named only by a closed own row at {closed[:10]} (after the edit: a release cannot claim)"
                             if closed else "no claim commit covers it in the range")
                    hint = self.category_hint(path, c)
                    if hint:
                        claim += f"; the own open row at its parent names only the category ({hint})"
                    if is_dest:
                        tag, what = "T3", f"renamed path (from `{moves[c][path]}`) edited in {c[:10]} with no own open claim row covering the destination at its parent"
                    elif k == 0:
                        more = sum(1 for x in cs[k + 1:] if not any(y[2] == "ok" for y in self.own_rows(f"{x}^", path)))
                        tag, what = "T1", (f"first edited in {c[:10]} before any own open claim row covers it"
                                           + (f" ({more} later uncovered edit(s))" if more else ""))
                    else:
                        tag, what = "T2", f"edited in {c[:10]} after the own claim stopped covering it (first edit {cs[0][:10]})"
                    findings.append((tag, f"`{path}`: {what}; {claim}"))
                    continue
                was_covered = True
                for addr in addr_of.get((c, path), []):
                    sec = self.own_rows(f"{c}^", path, addr)
                    if sec and not any(x[2] == "ok" for x in sec):
                        after = next((x for x in self.commits[self.commits.index(c) + 1:]
                                      if any(y[2] == "ok" for y in self.own_rows(x, path, addr))), None)
                        findings.append(("T4", f"`{path}`: function {addr} renamed in {c[:10]} while the own claim row "
                                               f"({CLAIMS}:{sec[0][0]} at {c[:10]}^) lists addresses for the file without it; "
                                               + (f"claim commit {after[:10]} (after the edit)" if after else
                                                  f"listed only by a closed own row at {rel[:10]} (a release cannot claim)"
                                                  if (rel := self.closed_listing(path, addr, c)) else
                                                  "no claim commit lists it in the range")))
                if first_claim is None:
                    # the claim commit: the earliest revision from which a covering row stands without a gap up to the edit
                    i = revs.index(c) - 1
                    while i > 0 and any(y[2] == "ok" for y in self.own_rows(revs[i - 1], path)):
                        i -= 1
                    first_claim = (revs[i], rows[0][0])
            if first_claim:
                rev, n = first_claim
                notes.append(f"- `{path}`: first edit {cs[0][:10]}, last edit {cs[-1][:10]} ({len(cs)} edit(s)); claim "
                             + ("at BASE" if rev == self.base else f"commit {rev[:10]}") + f" ({CLAIMS}:{n})")
        return findings, notes


def include_tree(repo, rev, work):
    """REV's include/ extracted under WORK (cached per revision), for the lints' macro and type reads."""
    out = os.path.join(work, rev[:12])
    if not os.path.isdir(out):
        os.makedirs(out)
        arch = subprocess.run(["git", "-C", repo, "archive", rev, "include"], capture_output=True, check=False)
        subprocess.run(["tar", "-x", "-C", out], input=arch.stdout, capture_output=True, check=False)
    return os.path.join(out, "include")


class Unmeasured:
    """A lint that did not measure a function (m7-retrotool3, item 4): TOOL at SIDE, its STATUS in the tool's own exit-code
    convention (devicelint, fakematch and formlint all exit 0 clean, 1 findings, 2 error; a formlint skip is its status 0
    with a note, still no measurement) and WHY. Printed `UNRESOLVED (status N: why)`; never clean, never a finding."""

    def __init__(self, tool, side, status, why):
        self.tool, self.side, self.status, self.why = tool, side, status, why

    def __str__(self):
        return f"UNRESOLVED (status {self.status}: {cell(self.why, 160)})"

    def label(self):
        return f"{self.side} {self.tool} status {self.status}: {cell(self.why, 120)}"


def raised(ex):
    return f"raised {type(ex).__name__}: {ex}".strip()


def lint_text(path, text, name, include_dir, accepted, side="BASE"):
    """(devicelint findings, fakematch marker problems) of function NAME in TEXT (the file PATH's text at some revision);
    either is an Unmeasured instead when its tool raises (m7-retrotool3, item 4: a lint that did not run is no result)."""
    try:
        import devicelint
        dev = []
        for h in devicelint.lint_source(None, text, include_dir, only={name}, path=path):
            line, func, rid, msg = h
            try:
                hit = accepted.device(path, func, f"{rid} {devicelint.RULE[rid][1]}", msg, text) if accepted else None
            except Exception:  # noqa: BLE001  an unreadable accepted list accepts nothing
                hit = None
            if hit is None:
                dev.append(f"{path}:{line}: [{rid}] {msg}")
    except Exception as ex:  # noqa: BLE001  a lint that raised measured nothing: unresolved, never clean
        dev = Unmeasured("devicelint", side, 2, raised(ex))
    try:
        import fakematch
        lines = {ln for ln, nm, _c, _n in fakematch.markers(text) if nm == name}
        fake = [f"{path}:{ln}: {msg}" for ln, msg in fakematch.marker_problems(text, path) if ln in lines]
    except Exception as ex:  # noqa: BLE001
        fake = Unmeasured("fakematch", side, 2, raised(ex))
    return dev, fake


def formlint_result(side, res):
    """A formlint summary as a measurement: the string for `clean` and `N finding(s)`, else an Unmeasured (an `error:`,
    status 2; a `skipped:`, formlint's status 0 with no measurement; no result at all, status 2)."""
    if res == "clean" or "finding(s)" in res:
        return res
    if res.startswith("skipped:"):
        return Unmeasured("formlint", side, 0, res)
    return Unmeasured("formlint", side, 2, res if res.startswith("error:") else f"error: no result ({res})")


def body_status(base_body, tip_body, renames, base_raw=None, tip_raw=None):
    """'same' (the BASE body with the manifest's renames is the tip body), 'comments' (the same code, but its comments
    changed: formlint reads NEEDED notes, so a comment can be the cleanup), 'identifiers' (only identifiers differ: a naming
    pass) or 'edited' (anything else: a cleanup after BASE, which cannot make BASE eligible)."""
    if base_body is None or tip_body is None:
        return "n/a"
    b = base_body
    for old, new in renames:
        b = name_word(old).sub(new, b)
    if TOKEN.findall(b) == TOKEN.findall(tip_body):
        if base_raw is not None and tip_raw is not None:
            r = base_raw
            for old, new in renames:
                r = name_word(old).sub(new, r)
            if r.split() != tip_raw.split():
                return "comments"
        return "same"
    tb, tt = TOKEN.findall(b), TOKEN.findall(tip_body)
    if len(tb) == len(tt) and all(x == y or (IDENT.match(x) and IDENT.match(y)) for x, y in zip(tb, tt)):
        return "identifiers"
    return "edited"


# what the compile pipeline runs besides compilers.yaml, units and the sources: a BASE measurement in this checkout's
# pipeline is that of BASE only when these are BASE's (m7-retrotool1 review P2 #3): the maspsx pin and wrapper as files,
# and configure.py's pipeline and settings definitions (compared as syntax trees, so an edit elsewhere in configure.py,
# a link rule, leaves the pipeline proven the same)
PIPELINE_PATHS = ("tools/maspsx", "tools/extern_absolute.py")
PIPELINE_NAMES = ("PYTHON", "MASPSX", "EXTERN_ABSOLUTE", "TOOLS", "CPP", "AS_EXTRA_FLAGS", "INCLUDE_ASM_HACK_DEFINE",
                  "unit_compiler", "file_key", "cpp_flags", "cc_stages")


def pipeline_defs(text):
    """{name: ast dump} of configure.py TEXT's top-level definitions of PIPELINE_NAMES (None when it does not parse)."""
    import ast
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return None
    out = {}
    for node in tree.body:
        if isinstance(node, (ast.FunctionDef, ast.ClassDef)):
            names = [node.name]
        elif isinstance(node, (ast.Assign, ast.AnnAssign)):
            targets = node.targets if isinstance(node, ast.Assign) else [node.target]
            names = [t.id for t in targets if isinstance(t, ast.Name)]
        else:
            continue
        for n in names:
            if n in PIPELINE_NAMES:
                out[n] = ast.dump(node, include_attributes=False)
    return out


def pipeline_changes(repo, rev):
    """The pipeline parts (PIPELINE_PATHS, PIPELINE_NAMES of configure.py) where the checkout at REPO differs from REV."""
    moved = git(repo, "diff", "--name-only", rev, "--", *PIPELINE_PATHS, check=False).split()
    try:
        with open(os.path.join(repo, "configure.py"), encoding="utf-8") as fh:
            here = pipeline_defs(fh.read())
    except OSError:
        here = None
    there = pipeline_defs(git(repo, "show", f"{rev}:configure.py", check=False))
    if here is None or there is None:
        return moved + ["configure.py (unreadable)"]
    return moved + [f"configure.py {n}" for n in PIPELINE_NAMES if here.get(n) != there.get(n)]


def base_tree(repo, rev, work):
    """REV's `src/`, `include/` and `config/` extracted under WORK (cached per revision): a revision's whole compilation
    context, read by `base_context` and the formlint job."""
    out = os.path.join(work, "ctx-" + rev[:12])
    if not os.path.isdir(out):
        os.makedirs(out)
        arch = subprocess.run(["git", "-C", repo, "archive", rev, "src", "include", "config"], capture_output=True, check=False)
        if arch.returncode:
            raise Error(f"git archive {rev[:10]} src include config: {arch.stderr.decode(errors='replace').strip()}")
        x = subprocess.run(["tar", "-x", "-C", out], input=arch.stdout, capture_output=True, check=False)
        if x.returncode:
            raise Error(f"extracting {rev[:10]}'s tree: {x.stderr.decode(errors='replace').strip()}")
    return out


def base_context(repo, rev, unit_name, source, work):
    """The compiler settings of SOURCE (objdiff unit UNIT_NAME) at revision REV, for a formlint job: REV's compilers.yaml
    and units (merged by `configure.unit_compiler`), its `-I` paths pointed at REV's tree and REV's source
    directory `-iquote`d first. Raises Error when the context cannot be built or this checkout's pipeline
    (PIPELINE_PATHS) differs from REV's (the measurement would not be REV's)."""
    import copy
    import configure
    moved = pipeline_changes(repo, rev)
    if moved:
        raise Error(f"the compile pipeline differs from {rev[:10]}'s ({', '.join(moved)})")
    tree = base_tree(repo, rev, work)
    import yaml

    def cfg(path):
        with open(os.path.join(tree, path), encoding="utf-8") as fh:
            return yaml.safe_load(fh)
    saved = configure.validate_file_overrides
    try:
        # the link unit's compiler from REV's units (an EXE unit's own, an overlay's from the `overlays:` block for an id
        # of REV's overlay inventory); the settings merged by configure.unit_compiler (the same definition at REV,
        # pipeline_changes) from REV's compilers.yaml. Its `files:` validation reads this checkout's splat output, not
        # REV's, so it is left out: REV's own build validated them.
        units_cfg, link = cfg("config/units.us.yaml"), unit_name.split("/")[0]
        if link in units_cfg["units"]:
            cname = units_cfg["units"][link]["compiler"]
        elif units_cfg.get("overlays") and link in {u["id"] for u in cfg("config/overlays.us.yaml")["units"]}:
            cname = units_cfg["overlays"]["compiler"]
        else:
            raise Error(f"no link unit '{link}' at {rev[:10]}")
        configure.validate_file_overrides = lambda *_a, **_k: None
        comp = copy.deepcopy(configure.unit_compiler(cfg("config/compilers.yaml"), cname, source, "us"))
    except (OSError, KeyError, TypeError, ValueError, AttributeError, SystemExit, yaml.YAMLError) as ex:
        raise Error(f"{rev[:10]}'s compiler settings: {ex}") from None
    finally:
        configure.validate_file_overrides = saved
    flags = [f"-I{os.path.join(tree, f[2:])}" if f.startswith("-I") and not os.path.isabs(f[2:]) else f
             for f in comp["cpp"]["flags"]]
    comp["cpp"] = {**comp["cpp"], "flags": ["-iquote", os.path.join(tree, os.path.dirname(source)), *flags]}
    return comp


def formlint_runs(repo, root, jobs_in, nproc, work=None):
    """{key: summary} for formlint jobs (key, path, func, text[, ctx]): each text compiled as the unit's file PATH in ROOT's
    build (tools/formlint.py, prepare_job with the text). CTX (a BASE job, m7-retrotool1 review P2 #3): {rev, source,
    redefine, obj_func}: compiled in REV's context (`base_context`: its tree, headers and settings; SOURCE the file at REV),
    the object's symbols renamed by REDEFINE to this checkout's names, the function compared as OBJ_FUNC. A summary is
    `clean`, `N finding(s): ...`, `skipped: ...` or `error: ...`. One run per distinct (path, text, context)."""
    import formlint
    import diff as diffmod
    out, groups = {}, {}
    try:
        units = {u["source"]: u for u in diffmod.load_units(root)}
    except Exception as ex:  # noqa: BLE001  no objdiff.json: every job is an error, never a crash
        return {j[0]: f"error: {cell(str(ex), 140)}" for j in jobs_in}
    for job in jobs_in:
        key, path, func, text = job[:4]
        ctx = job[4] if len(job) > 4 else None
        ck = json.dumps(ctx, sort_keys=True) if ctx else ""
        groups.setdefault((path, text, ck), []).append((key, func, ctx))
    for (path, text, _ck), items in groups.items():
        unit = units.get(path)
        if unit is None:
            for key, _f, _c in items:
                out[key] = "error: no objdiff unit for " + path
            continue
        jl = []
        for key, func, ctx in items:
            if not ctx:
                jl.append((key, formlint.prepare_job(root, unit, func, text)))
                continue
            try:
                comp = base_context(repo, ctx["rev"], unit["name"], ctx["source"], work)
            except Error as ex:
                out[key] = f"error: BASE compilation context: {cell(str(ex), 140)}"
                continue
            comp["_redefine"] = dict(ctx.get("redefine") or {})
            jl.append((key, formlint.prepare_job(root, unit, func, text, comp=comp, obj_func=ctx.get("obj_func"))))
        if not jl:
            continue
        try:
            formlint.run_jobs(root, [j for _k, j in jl], nproc)
        except Exception as ex:  # noqa: BLE001  a build or setup error is a result, never a crash
            for key, _j in jl:
                out[key] = f"error: {cell(str(ex), 100)}"
            continue
        for key, job in jl:
            lines, bad = formlint.render(job, False)
            if job.error:  # formlint's note already starts `error: `
                out[key] = f"error: {cell(re.sub(r'^error: ', '', job.note or '; '.join(lines)), 140)}"
            elif job.note:
                out[key] = "skipped: " + cell(job.note, 100)
            elif bad:
                hits = [" ".join(l.split()[:4]) for l in lines[1:] if l.lstrip().startswith("PLAIN MATCHES  ")
                        or (l.lstrip().startswith("NEEDED  ") and l.rstrip().endswith("comment: NO"))]
                out[key] = f"{bad} finding(s): " + cell("; ".join(hits), 160)
            else:
                out[key] = "clean"
    return out


def current_names(root, symfile):
    """{ADDR: (name, rest)} of SYMFILE in the checkout at ROOT (the names its expected objects and ELF use)."""
    out = {}
    try:
        with open(os.path.join(root, symfile), encoding="utf-8") as fh:
            for line in fh:
                m = SYMBOL_LINE.match(line.strip())
                if m:
                    out[m.group(2).upper()] = (m.group(1), m.group(3))
    except OSError:
        pass
    return out


def name_map(repo, rev, root, symfiles, cache):
    """{name at REV: name in the checkout at ROOT} for every address whose name differs between REV's SYMFILES and the
    checkout's (a default `func_`/`D_` name where a file has no line): the symbol-name adaptation of a BASE job."""
    out = {}
    for sf in symfiles:
        old, cur = symfile_names(repo, rev, sf, cache), current_names(root, sf)
        for addr in set(old) | set(cur):
            o = old[addr][0] if addr in old else default_name(addr, cur[addr][1])
            c = cur[addr][0] if addr in cur else default_name(addr, old[addr][1])
            if o != c:
                out[o] = c
    return out


def report_range(text):
    """A report's `Review range` A..B (the field, else the first declaration in prose), or None."""
    for line in text.splitlines():
        m = re.search(r"review range\b[^`\n]*?`?([0-9A-Za-z_./^~-]+\.\.[0-9A-Za-z_./^~-]+)`?", line, re.I)
        if m:
            return m.group(1).strip("*_.")
    return None


def task_range(repo, rec, tips, overrides):
    """(BASE, TIP, source) of a claiming task's own range: `--task-range ID=A..B`, else its report's review range, else its
    merged or open lane tip (`servbot tip ls`) or its lane branch head from its Step 0 merge (the first master merge on the
    lane's first-parent line at or after its Servbot start)."""
    tid = rec.get("id", "")
    if tid in overrides:
        b, t = overrides[tid].split("..", 1)
        return b, t, "--task-range"
    rep = rec.get("report")
    if rep and os.path.isfile(rep):
        with open(rep, encoding="utf-8", errors="replace") as fh:
            rng = report_range(fh.read())
        if rng:
            b, t = rng.split("..", 1)
            ok = all(git(repo, "rev-parse", "--verify", "--quiet", f"{x}^{{commit}}", check=False).strip() for x in (b, t))
            if ok:
                return b, t, f"report {rep}"
    tip = None
    for t in tips:
        if tid in str(t.get("tasks", "")) or tid in str(t.get("fixes", "")):
            tip = t.get("rev")
    lane = rec.get("lane")
    if not tip and lane:
        tip = git(repo, "rev-parse", "--verify", "--quiet", f"{lane}^{{commit}}", check=False).strip() or None
    if not tip:
        return None, None, "no report range, tip or lane branch"
    try:
        start = float(rec.get("started") or 0)
    except (TypeError, ValueError):
        start = 0
    master = set(git(repo, "rev-list", "--first-parent", integration_branch()).split())
    for line in git(repo, "log", "--first-parent", "--reverse", "--format=%H %ct %P", tip).splitlines():
        sha, ct, *par = line.split()
        if int(ct) >= start and len(par) == 2 and par[1] in master:
            return sha, tip, "Step 0 merge after the Servbot start .. " + ("lane tip" if tip != lane else "lane head")
    return None, None, "no Step 0 master merge after the Servbot start"


def path_unit(path):
    m = re.match(r"^src/(?:ovl/)?([A-Za-z0-9_]+)/", path)
    return m.group(1) if m else None


def func_key(repo, rev, path, fn, cache):
    """(unit, address) of function FN of PATH at REV (a default name, else the unit's symbols file), or (unit, FN)."""
    unit = path_unit(path)
    d = DEFAULT_NAME.match(fn)
    if d:
        return unit, fn.split("_", 1)[1].upper()
    sym = f"config/symbols.us.{'ovl.' if unit not in ('main', 'logo') else ''}{unit}.txt"
    by_name = {v[0]: k for k, v in symfile_names(repo, rev, sym, cache).items()}
    return unit, by_name.get(fn, fn)


def changed_functions(repo, b, t, path, cache):
    """{(unit, addr or name)} of the functions the own first-parent commits of B..T change in PATH (a hunk inside a C body of
    any build, a FUNCTIONAL one included, by the definition at that commit; a name resolves to its address through the unit's symbols file at that commit)."""
    out = set()
    for c in own_commits(repo, b, t):
        diff = git(repo, "diff", "-U0", f"{c}^", c, "--", path)
        if not diff:
            continue
        out.add((path_unit(path), WHOLE_FILE))  # any change: a whole-file caller (a fixture's `#define`) is changed
        text = git(repo, "show", f"{c}:{path}", check=False)
        funcs = all_functions(text)  # FUNCTIONAL bodies too (m7-retrotool1 review P2 #2)
        for h in re.finditer(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@", diff, re.M):
            lo = int(h.group(1))
            hi = lo + max(int(h.group(2) if h.group(2) is not None else 1), 1) - 1
            for fn, a, z, *_r in funcs:
                if a <= hi and lo <= z:
                    out.add(func_key(repo, c, path, fn, cache))
    return out


# --- m7-retrotool6 (retro 2026-11-26 #2): leftover old names, duplicate claim rows, unmeasured lint lines -------------------

LEFTOVER_PATHS = ("include/", "src/", "tools/", "config/", "tests/")
UNIT_TOKEN = r"(?:st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)"


def owner_unit(path):
    """The unit a path belongs to (`src/ovl/st05/...`, `src/main/...`, `include/ovl/st05obj.h`, a unit's symbols file, a
    `src/pc/functest/st05_*` fixture), else None: a shared file (common headers, the functest registry, tools, tests)."""
    m = SYMFILE_UNIT.match(path)
    if m:
        return m.group(1)
    u = path_unit(path)
    if u and u != "pc":
        return u
    m = re.match(rf"^include/ovl/({UNIT_TOKEN})(?![0-9a-f])", path) or \
        re.match(rf"^src/pc/functest/({UNIT_TOKEN})_", path)
    return m.group(1) if m else None


def unit_word(unit):
    return re.compile(rf"(?<![A-Za-z0-9]){re.escape(unit)}(?![0-9a-f])")


def leftover_names(repo, tip, entries, cache):
    """Items 1 + 2: every whole-word old name of the manifest left at TIP in `include/ src/ tools/ config/ tests/` (docs are
    never read: claims and naming logs keep history), and every unit-prefixed overlay spelling (L2): the objcopy prefix
    `unit__OLD` (also inside `__real_unit__OLD`) and the functest registry/fixture form `unit_OLD` (the registry row
    `{"st05_OLD", functest_st05_OLD}`, its `functest.h` declaration, a `Ps1FnEntry` or symbol-name string), plus a fixture
    file still named `src/pc/functest/unit_OLD.c` (m7-retrotool6fix r1, review P2). A longer identifier (`unit_OLD_x`)
    is no hit. Returns ([(tag, message)], [note]). One `git grep` for all names.

    A hit belongs to rename E (unit U) when its file is U's (owner_unit), or another unit's that does not own the name
    itself, or a shared file while no other unit owns it. A unit V owns OLD when its symbols file at TIP still names OLD or
    its directory defines it: overlays reuse addresses and family names, so st06's own `func_80122C34` is no st05 leftover.
    A shared-file hit of a name another unit owns counts when its line names U (`st05`, as in `include/ovl/st05obj.h`),
    is skipped when it names an owner, and is otherwise listed as a note (ambiguous), never counted."""
    olds = {}
    for e in entries:
        olds.setdefault(e["old"], []).append(e)
    if not olds:
        return [], []
    pats = []
    for o in sorted(olds):
        pats += ["-e", o]
    out = git(repo, "grep", "-n", "-F", *pats, tip, "--", *LEFTOVER_PATHS, check=False)
    whole = re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(map(re.escape, sorted(olds, key=len, reverse=True))) + r")(?![A-Za-z0-9_])")
    pref = re.compile(r"(?<![A-Za-z0-9])(" + UNIT_TOKEN + r")(__?)(" +
                      "|".join(map(re.escape, sorted(olds, key=len, reverse=True))) + r")(?![A-Za-z0-9_])")
    hits = []  # (path, line no, text)
    for line in out.splitlines():
        parts = line.split(":", 3)
        if len(parts) == 4 and parts[2].isdigit():
            hits.append((parts[1], int(parts[2]), parts[3]))
    owners_c = {}

    def owners(old, unit):
        key = (old, unit)
        if key not in owners_c:
            cand = {owner_unit(p) for p, _n, t in hits if whole.search(t) and old in whole.findall(t)} - {None, unit}
            got = set()
            for v in sorted(cand):
                sf = f"config/symbols.us.{'' if v in ('main', 'logo') else 'ovl.'}{v}.txt"
                named = any(n == old for n, _r in symfile_names(repo, tip, sf, cache).values())
                if named or definition_file(repo, tip, v, old, cache):
                    got.add(v)
            owners_c[key] = got
        return owners_c[key]

    found, notes, groups, forms = {}, [], {}, {}
    for path, n, text in hits:
        for m in pref.finditer(text):
            for e in olds[m.group(3)]:
                if e["unit"] == m.group(1):
                    found.setdefault(("L2", id(e), path), (e, []))[1].append(n)
                    forms.setdefault(("L2", id(e), path), set()).add(m.group(2))
        for old in dict.fromkeys(whole.findall(text)):
            groups.setdefault((path, old), []).append((n, text))
    any_unit = re.compile(rf"(?<![A-Za-z0-9])({UNIT_TOKEN})(?![0-9a-f])")
    for (path, old), lines in groups.items():
        for e in olds[old]:
            u, pu, own_v = e["unit"], owner_unit(path), owners(old, e["unit"])
            ovl = u not in ("main", "logo")
            def hit(ns, e=e, path=path):
                if ns:
                    found.setdefault(("L1", id(e), path), (e, []))[1].extend(ns)
            if pu == u:
                hit([n for n, _t in lines])
                continue
            if pu is not None:
                # another unit's own file: an overlay never names another overlay's (or main's code an overlay's)
                # function, so the name is that unit's own; main's and logo's names are called from every unit
                if not ovl and pu not in own_v:
                    hit([n for n, _t in lines])
                continue
            named = {n: set(any_unit.findall(t)) for n, t in lines} if ovl else {n: set() for n, _t in lines}
            mine = [n for n, us in named.items() if u in us]
            others = sorted({v for us in named.values() for v in us} - {u})
            hit(mine)
            rest = [n for n, us in named.items() if not us]
            if ovl and others and not mine:
                # a shared file whose lines place the name only in other units (test data such as
                # `"src/ovl/st05/title_intro_raid_scenes.c": ... func_80105D08`): its unplaced lines are theirs too
                notes.append(f"- attributed: `{path}:{','.join(map(str, rest)) or '-'}` name `{old}`, which the file "
                             f"places in {', '.join(others)} only (not {u}): not counted for {u} {e['addr']} -> `{e['new']}`")
            elif not own_v:
                hit(rest)
            elif rest:
                notes.append(f"- ambiguous: `{path}:{','.join(map(str, rest))}` name `{old}`, which "
                             f"{', '.join(sorted(own_v))} also own(s), and the line names no unit ({u} {e['addr']} -> "
                             f"`{e['new']}`): not counted")
    findings = []
    for key, (e, lines) in found.items():
        tag, _i, path = key
        ln = ",".join(str(x) for x in sorted(set(lines)))
        if tag == "L1":
            what = f"old name `{e['old']}` left"
        else:
            what = " and ".join(
                [f"prefixed overlay name `{e['unit']}__{e['old']}` (the PC objcopy prefix)"] * ("__" in forms[key]) +
                [f"functest registry/fixture name `{e['unit']}_{e['old']}`"] * ("_" in forms[key])) + " left"
        findings.append((tag, f"{e['unit']} {e['addr']} {e['old']} -> {e['new']}: {what} at `{path}:{ln}`"))
    # a fixture file still under its old name (`src/pc/functest/st05_OLD.c`): git grep reads contents, not paths
    fixtures = set(git(repo, "ls-tree", "-r", "--name-only", tip, "--", "src/pc/functest/", check=False).split())
    for e in entries:
        f = f"src/pc/functest/{e['unit']}_{e['old']}.c"
        if e["unit"] not in ("main", "logo") and f in fixtures:
            findings.append(("L2", f"{e['unit']} {e['addr']} {e['old']} -> {e['new']}: functest fixture file `{f}` "
                                   f"left under the old name"))
    return findings, notes


def claim_key(scope):
    bare, att = bare_task(scope)
    return (bare, att or 1) if bare else None


def claim_row_checks(repo, base, tip, commits, current=None):
    """Item 3: the claim rows of every task whose row an own commit added or changed (or `--task`'s): two open rows of one
    task (and attempt) at TIP are D1; a row still open at TIP while a row of the same task was closed by an own commit, or
    after an own commit whose subject releases the task (`Release ... m7-NAME`), is D2. Rows no own commit touched are
    history and are never judged (the table keeps old duplicates)."""
    rows = claim_rows(git(repo, "show", f"{tip}:{CLAIMS}", check=False))
    added = {}  # raw line -> own commit that wrote it (the last one)
    releases = {}  # task key -> own commit whose subject releases it
    for c in commits:
        for line in git(repo, "diff", "-U0", f"{c}^", c, "--", CLAIMS).splitlines():
            if line.startswith("+") and not line.startswith("+++"):
                added[line[1:]] = c
        subj = git(repo, "log", "-1", "--format=%s", c).strip()
        if re.search(r"(?i)\breleas", subj):
            for m in TASK.finditer(subj):
                k = claim_key(m.group(0))
                if k:
                    releases[k] = c
    keys = {claim_key(scope) for _n, _l, scope, _s, raw in rows if raw in added} - {None}
    if current:
        keys.add((bare_id(current), int(re.search(r"-r(\d+)$", current).group(1)) if re.search(r"-r(\d+)$", current) else 1))
    findings = []
    for k in sorted(keys):
        mine = [(n, state, raw) for n, _l, scope, state, raw in rows if claim_key(scope) == k]
        opened = [x for x in mine if not is_closed(x[1])]
        closed_here = [x for x in mine if is_closed(x[1]) and x[2] in added]
        name = f"m7-{k[0]} r{k[1]}"
        if len(opened) > 1:
            findings.append(("D1", f"{name}: {len(opened)} open rows of one task at the tip ("
                                   + ", ".join(f"{CLAIMS}:{n}" for n, _s, _r in opened) + "): one row per task"))
        if opened and (closed_here or k in releases):
            rel = (f"{CLAIMS}:{closed_here[0][0]} closed in {added[closed_here[0][2]][:10]}" if closed_here else
                   f"release commit {releases[k][:10]}")
            findings.append(("D2", f"{name}: " + ", ".join(f"{CLAIMS}:{n} ({cell(s, 40)})" for n, s, _r in opened)
                                   + f" still open after its release ({rel})"))
    return findings


LINTS = ("formlint", "devicelint", "extentlint", "claimslint", "fakematch", "xdeclcheck", "tablecheck")
LINT_LINE = re.compile(r"^\s*[-*]\s+`?(" + "|".join(LINTS) + r")\b[^:\n`]{0,40}`?[^:\n]{0,40}:\s*(.+)$")
PASS_WORD = re.compile(r"(?i)(?:\b0 (?:new )?finding|\bno (?:new )?finding|\bclean\b|\bOK\b|\bPASS(?:ED|ES)?\b|\bgreen\b)")
FAIL_WORD = re.compile(r"(?i)\b(?:[1-9]\d* (?:new )?finding|fail|error|MISSING|not run|unresolved)")
OUTPUT_PATH = re.compile(r"(?<![\w./-])((?:[\w.~-]+/)*[\w.-]+\.(?:txt|log|out))\b")


def unmeasured_lint_lines(report, task, repo):
    """Item 4 (warning W1, never counted in the exit status): a report check line in the canonical form (a bullet, a lint's
    name, a colon, a pass word: `- formlint: 0 findings`) with no retained output: no `.txt`/`.log`/`.out` path on the line
    that exists (next to the report's tree, the repo or as given) and, with `--task`, no `.team/<task>-<lint>*` file
    (`tools/checksummary.py run` names them so). Prose (`formlint was clean at BASE`) is not read: only the check-line
    form can be told apart reliably. reportlint is left out: its own line is written before its run (lane rules)."""
    tdir = os.path.dirname(os.path.abspath(report))
    tree = os.path.dirname(tdir)
    import checksummary
    retained = set()
    if task:
        for path in checksummary.retained_files(tree, task):
            text = path.read_text(errors="replace")
            fields, _ = checksummary.read_header(text)
            if text.startswith(checksummary.HEADER):
                name = checksummary.check_name(fields.get("check"))
                if name:
                    retained.add(re.split(r"[- ]", name, maxsplit=1)[0])
            else:
                for prefix in checksummary.record_prefixes(task):
                    if path.name.startswith(prefix):
                        retained.add(re.split(r"[-.]", path.name[len(prefix):], maxsplit=1)[0])
    warns = []
    with open(report, encoding="utf-8", errors="replace") as fh:
        lines = fh.read().splitlines()
    for i, line in enumerate(lines, 1):
        m = LINT_LINE.match(line)
        if not m or not PASS_WORD.search(m.group(2)) or FAIL_WORD.search(m.group(2)):
            continue
        lint = m.group(1)
        named = [p for p in OUTPUT_PATH.findall(line)
                 if any(os.path.isfile(os.path.join(d, os.path.expanduser(p))) for d in (tree, os.path.abspath(repo), tdir, "/"))]
        if named:
            continue
        if lint in retained:
            continue
        warns.append(("W1", f"{report}:{i}: `{cell(line.strip(), 90)}` cites {lint} as passing with no retained output "
                            f"(no existing output path on the line{', no retained record for ' + task if task else ''})"))
    return warns


def run_manifest(a, base, tip, own, r):
    import lint_accepted
    commits = own_commits(a.repo, base, tip)
    cache = {}
    entries = manifest_renames(a.repo, base, tip, commits)
    for e in entries:
        manifest_entry_details(a.repo, base, tip, e, cache)
    findings = family_findings(a.repo, tip, entries)
    print(f"## Rename manifest ({base[:10]}..{tip[:10]}, lane {own}, {len(commits)} own commit(s))\n")
    print("| unit | address | old -> new | commits | definition (BASE / TIP) | callers at TIP | fixture (BASE -> TIP) | registry |")
    print("|---|---|---|---|---|---|---|---|")
    for e in entries:
        fx = (f"`{e['fixture_old']}`" if e["fixture_old_at_base"] else "none") + " -> " + \
             (f"`{e['fixture_new']}`" if e["fixture_new_at_tip"] else "none")
        defs = f"{e['def_base'] or '-'} / {e['def_tip'] or '-'}"
        print(f"| {e['unit']} | {e['addr']} | {e['old']} -> {e['new']} | {', '.join(c[:10] for c in e['commits'])} | {defs} | "
              f"{cell(', '.join(e['callers']) or 'none', 400)}{' (decl: ' + ', '.join(e['decls']) + ')' if e['decls'] else ''} | "
              f"{fx} | {cell('; '.join(e['registry']) or 'none', 300)} |")
    if not entries:
        print("| - | - | no rename in the range's own commits | - | - | - | - | - |")

    # item 2: claim timing
    edits, moves = manifest_files(a.repo, commits, entries, everything=(a.timing == "all"))
    tm = Timing(r, own, base, commits, entries)
    tf, notes = tm.check(edits, moves, entries)
    findings += tf
    print(f"\n## Claim timing ({'every file the range edits' if a.timing == 'all' else 'the files the manifest touches'}: "
          f"{len(edits)} file(s))\n")
    for n in notes:
        print(n)
    for tag, msg in tf:
        print(f"- [{tag}] {msg}{to_clear(tag)}")
    if not edits:
        print("- no file")

    # item 3: BASE eligibility
    only = {x.strip() for x in (a.only or "").split(",") if x.strip()}
    funcs = [e for e in entries if e["kind"] == "func" and (not only or e["new"] in only or e["old"] in only)]
    print(f"\n## BASE eligibility ({len(funcs)} renamed function(s){' (--only)' if only else ''}; measured at BASE "
          f"{base[:10]}, the tip apart)\n")
    print("| function | BASE devicelint | BASE fakematch | BASE formlint | tip devicelint | tip fakematch | tip formlint | body BASE -> tip | eligible |")
    print("|---|---|---|---|---|---|---|---|---|")
    work = os.path.join(os.path.expanduser("~/.cache/mml-tmp"), f"namepreflight-{os.getpid()}")
    acc = lint_accepted.Accepted(root=a.repo)
    renames = [(e["old"], e["new"]) for e in entries]
    fl_jobs, rows = [], []
    try:
        for e in funcs:
            res = {}
            for side, rev, name, path in (("BASE", base, e["old"], e["def_base"]), ("tip", tip, e["new"], e["def_tip"])):
                if not path:
                    res[side] = (None, None, None, None, None)
                    continue
                text = file_at(a.repo, rev, path, cache)
                try:
                    body = c_functions(text).get(name)
                except Exception as ex:  # noqa: BLE001  devicelint's parser raised: neither lint measured (item 4)
                    why = "parsing the file " + raised(ex)
                    res[side] = (Unmeasured("devicelint", side, 2, why), Unmeasured("fakematch", side, 2, why), text, None, None)
                    continue
                if body is None:
                    res[side] = ("not MATCHING C", "-", text, None, None)
                    continue
                dev, fake = lint_text(path, text, name, include_tree(a.repo, rev, work), acc, side)
                res[side] = (dev, fake, text, body[2], text[body[3]:body[4]])
            bstat = body_status(res["BASE"][3], res["tip"][3], renames, res["BASE"][4], res["tip"][4])
            e["body"] = bstat
            if a.formlint and res["tip"][3] is not None:
                fl_jobs.append(((e["addr"], e["unit"], "tip"), e["def_tip"], e["new"], res["tip"][2]))
            if a.formlint and res["BASE"][3] is not None:
                # m7-retrotool1 review P2 #3: BASE's whole file in BASE's compilation context (its headers, macros,
                # declarations and compiler settings), whatever the body status; only the object's symbol names are
                # adapted to this checkout's (the expected objects and the linked ELF use those)
                main_sf = "config/symbols.us.main.txt"
                ren = name_map(a.repo, base, a.repo, sorted({e["symfile"], main_sf}), cache)
                cur = current_names(a.repo, e["symfile"]).get(e["addr"])
                obj = cur[0] if cur else default_name(e["addr"], "type:func")
                fl_jobs.append(((e["addr"], e["unit"], "BASE"), e["def_tip"] or e["def_base"], e["old"], res["BASE"][2],
                                {"rev": base, "source": e["def_base"], "redefine": ren, "obj_func": obj}))
            rows.append((e, res, bstat))
        if fl_jobs:
            # formlint compiles in this checkout's build: each manifest name becomes the name this checkout's symbols file
            # gives its address (the expected objects and the linked ELF use those), in the text and as the function linted
            here = {}
            for x in entries:
                try:
                    with open(os.path.join(a.repo, x["symfile"]), encoding="utf-8") as fh:
                        cur = {m.group(2).upper(): m.group(1) for m in map(SYMBOL_LINE.match, map(str.strip, fh)) if m}
                except OSError:
                    cur = {}
                name = cur.get(x["addr"]) or default_name(x["addr"], "type:func" if x["kind"] == "func" else "")
                if name != x["new"]:
                    here.setdefault(x["unit"], {})[x["new"]] = name
            mapped = []
            for job in fl_jobs:
                key, path, func, text = job[:4]
                if len(job) > 4:  # a BASE job: its text stays BASE's, its object's symbols are renamed (`formlint_runs`)
                    mapped.append(job)
                    continue
                unit_map = here.get(key[1], {})  # names are per unit: ten copies of a family share the new name
                for new, name in unit_map.items():
                    text = name_word(new).sub(name, text)
                mapped.append((key, path, unit_map.get(func, func), text))
            fl_jobs = mapped
        fl = formlint_runs(a.repo, os.path.abspath(a.repo), fl_jobs, a.jobs, work) if fl_jobs else {}
    finally:
        if os.path.isdir(work):
            import shutil
            shutil.rmtree(work, ignore_errors=True)

    def show(x):
        if x is None:
            return "-"
        if isinstance(x, (str, Unmeasured)):
            return str(x)
        return "clean" if not x else f"{len(x)}: " + cell("; ".join(x), 220)

    unresolved_n = 0
    for e, res, bstat in rows:
        key = (e["addr"], e["unit"])
        if not a.formlint:
            bf = tf_ = "not run (--formlint)"
        else:
            # measured at BASE, never copied from the tip (review P2 #3); a side with no MATCHING body has no job
            bf = formlint_result("BASE", fl.get(key + ("BASE",), "-")) if res["BASE"][3] is not None else "-"
            tf_ = formlint_result("tip", fl.get(key + ("tip",), "-")) if res["tip"][3] is not None else "-"
        bdev, bfake = res["BASE"][0], res["BASE"][1]
        base_bad = [x for x in (bdev if isinstance(bdev, list) else []) + (bfake if isinstance(bfake, list) else [])]
        if isinstance(bf, str) and "finding(s)" in bf:
            base_bad.append(f"formlint {bf}")
        # review P2 #4, widened by m7-retrotool3 item 4 + m7-lane4harden1 item 2: any lint (devicelint, fakematch, formlint)
        # that did not measure at BASE or at the tip leaves eligibility UNRESOLVED with each tool's status and records B2
        # independently of any BASE finding, so a B1 ack can never turn an unmeasured run into OK / exit 0
        unmeasured = [x for x in (bdev, bfake, bf, res["tip"][0], res["tip"][1], tf_) if isinstance(x, Unmeasured)]
        if unmeasured:
            unresolved_n += 1
            findings.append(("B2", f"{e['unit']} {e['addr']} {e['old']} -> {e['new']}: "
                                   + "; ".join(f"{u.side} {u.tool} did not measure (status {u.status}: {cell(u.why, 160)})"
                                               for u in unmeasured) + ": eligibility UNRESOLVED, never yes"))
        if base_bad and unmeasured:
            verdict = "no (BASE finding); UNRESOLVED (" + "; ".join(u.label() for u in unmeasured) + ")"
        elif base_bad:
            verdict = "no (BASE finding)"
        elif unmeasured:
            verdict = "UNRESOLVED (" + "; ".join(u.label() for u in unmeasured) + ")"
        else:
            verdict = "yes"
        if base_bad:
            body_cs = [c for c in commits if e["def_tip"] and (e["unit"], e["addr"]) in
                       changed_functions(a.repo, f"{c}^", c, e["def_tip"], cache) and c not in e["commits"]]
            later = (" (body changed after BASE in " + ", ".join(c[:10] for c in body_cs) + ")") if body_cs else ""
            findings.append(("B1", f"{e['unit']} {e['addr']} {e['old']} -> {e['new']}: {len(base_bad)} BASE finding(s), "
                                   f"ineligible at BASE even if a later commit cleaned it{later}: {cell('; '.join(base_bad), 240)}"))
        print(f"| {e['unit']} {e['addr']} {e['new']} | {show(bdev)} | {show(bfake)} | {show(bf)} | {show(res['tip'][0])} | "
              f"{show(res['tip'][1])} | {show(tf_)} | {bstat} | {verdict} |")

    # item 4: competing claims, each judged from the claiming task's own range
    print("\n## Competing claims (other lanes' rows on a manifest file at the rename's parent; caller coverage from each "
          f"claiming task's own BASE..tip range and attempt; authority: ruling 23; {snapshot_source(a)})\n")
    overrides = dict(x.split("=", 1) for x in (a.task_range or []))
    tasks, err, tips, terr = claim_state(a)
    ev = Evidence(a.repo, a.master, tasks, None, base, tip, current=a.task, lane=own, rule="23", servbot_error=err,
                  tips=tips, tips_error=terr)
    by_id = {t.get("id"): t for t in tasks if isinstance(t, dict)}
    def manifest_wanted(e):
        """{path: {(unit, addr or name)}} of rename E's functions (its callers at TIP and its definition)."""
        want = {}
        for cf in e["callers"]:
            p, fn = cf.split(":", 1)
            want.setdefault(p, set()).add((path_unit(p), WHOLE_FILE) if fn == WHOLE_FILE else func_key(a.repo, tip, p, fn, cache))
        if e.get("def_tip"):
            want.setdefault(e["def_tip"], set()).add((e["unit"], e["addr"]))
        return want

    # m7-retrotool3 (item 2): a fixture's own functions carry the renamed name (`functest_func_80031734` becomes
    # `functest_Pool_take_object`) and the fixture itself often moves with it; its functions are compared by their TIP
    # names (every manifest old name replaced by its new one), and a moved fixture's BASE path is read in the other task's
    # range and matched against its claim rows too
    pc_names = sorted(((x["old"], x["new"]) for x in entries), key=lambda p: -len(p[0]))
    aliases = {x["fixture_new"]: x["fixture_old"] for x in entries
               if x["fixture_old"] != x["fixture_new"] and x["fixture_old_at_base"]}

    def canon(keys):
        out = set()
        for u, x in keys:
            if u == "pc" and x != WHOLE_FILE:
                for old, new in pc_names:
                    x = re.sub(rf"(?<![A-Za-z0-9]){re.escape(old)}(?![A-Za-z0-9])", new, x)
            out.add((u, x))
        return out

    def changed(b, t, path):
        got = changed_functions(a.repo, b, t, path, cache)
        if path in aliases:
            got |= changed_functions(a.repo, b, t, aliases[path], cache)
        return canon(got)

    def claimed(pats, path):
        return covers(pats, path) or (path in aliases and covers(pats, aliases[path]))

    # m7-retrotool1 review P2 #1: a claimed file's callers are the union over every rename before a row is judged (one
    # row per (file, claim row) or (file, --competing task, row), in first-seen order), so a competing task that changes
    # only the second rename's caller still counts
    groups = {}
    for e in entries:
        for path, want in sorted(manifest_wanted(e).items()):
            for c in e["commits"][:1]:
                for n, lane, scope, state, raw, pats in r.claims_at(f"{c}^"):
                    if own in lane_names(lane) or not claimed(pats, path):
                        continue
                    g = groups.setdefault((path, raw), {"n": n, "c": c, "lane": lane, "scope": scope, "state": state,
                                                        "want": set()})
                    g["want"] |= want
    seen, crow = set(groups), 0
    print("| file | claim row | lane / task | ruling 23 | task range (source) | manifest callers it changes | result |")
    print("|---|---|---|---|---|---|---|")
    for (path, raw), g in groups.items():
        n, c, lane, scope, state, want = g["n"], g["c"], g["lane"], g["scope"], g["state"], g["want"]
        bare, att = bare_task(scope)
        verdict, _cites = ev.verdict23(False, lane, scope, state)
        rid = f"mml-m7-{bare}-r{att or 1}" if bare else None
        rec = by_id.get(rid) if rid else None
        if rec is None and rid in overrides:
            rec = {"id": rid}
        if rec is None:
            print(f"| `{path}` | {CLAIMS}:{n} at {c[:10]}^ | {lane} / {bare or '?'} | {verdict} | no Servbot record "
                  f"`{rid}` | - | not judged |")
            continue
        b, t, src = task_range(a.repo, rec, tips, overrides)
        if not b:
            print(f"| `{path}` | {CLAIMS}:{n} at {c[:10]}^ | {lane} / {rid} | {verdict} | none ({src}) | - | not judged |")
            continue
        hit = sorted(f"{u} {x}" for u, x in changed(b, t, path) & canon(want))
        crow += 1
        res = "competing" if hit else "changes no manifest caller"
        if hit and verdict == "LIVE":
            findings.append(("C1", f"`{path}`: {CLAIMS}:{n} ({lane}, {rid}) is LIVE and its range "
                                   f"{b[:10]}..{t[:10]} ({cell(src, 60)}) changes {', '.join(hit)}"))
            res = "competing, LIVE (counted)"
        elif hit:
            res = f"competing, {verdict} (not counted)"
        print(f"| `{path}` | {CLAIMS}:{n} at {c[:10]}^ | {lane} / {rid} | {verdict} | {b[:10]}..{t[:10]} "
              f"({cell(src, 60)}) | {', '.join(hit) or 'none'} | {res} |")
    # --competing ID: a task whose row covers files it does not name ("their callers' identifiers"), judged on every
    # manifest file from its own range whether or not a row names the file (or is still there at the rename's parent);
    # the callers again the union over every rename per (task, file, row at the rename's parent)
    for rid in [x for v in (a.competing or []) for x in v.split(",") if x]:
        rec = by_id.get(rid) or ({"id": rid} if rid in overrides else None)
        bare = re.sub(r"^mml-m7-|-r\d+$", "", rid)
        cgroups = {}
        for e in entries:
            c = e["commits"][0]
            row = next(((n, lane, scope, state) for n, lane, scope, state, raw, pats in r.claims_at(f"{c}^")
                        if bare_task(scope)[0] == bare and own not in lane_names(lane)), None)
            for path, w in sorted(manifest_wanted(e).items()):
                if (rid, path) in seen:
                    continue
                g = cgroups.setdefault((path, row[1:] if row else None), {"row": row, "c": c, "want": set()})
                g["want"] |= w
        for (path, _rk), g in cgroups.items():
            row, c, w = g["row"], g["c"], g["want"]
            seen.add((rid, path))
            verdict = ev.verdict23(False, row[1], row[2], row[3])[0] if row else "no row at the rename's parent"
            where = f"{CLAIMS}:{row[0]} at {c[:10]}^" if row else "--competing"
            if rec is None:
                print(f"| `{path}` | {where} | {rid} | {verdict} | no Servbot record `{rid}` | - | not judged |")
                continue
            b, t, src = task_range(a.repo, rec, tips, overrides)
            if not b:
                print(f"| `{path}` | {where} | {rid} | {verdict} | none ({src}) | - | not judged |")
                continue
            hit = sorted(f"{u} {x}" for u, x in changed(b, t, path) & canon(w))
            crow += 1
            res = "changes no manifest caller"
            if hit and verdict == "LIVE":
                findings.append(("C1", f"`{path}`: {rid} (--competing) is LIVE and its range {b[:10]}..{t[:10]} "
                                       f"({cell(src, 60)}) changes {', '.join(hit)}"))
                res = "competing, LIVE (counted)"
            elif hit:
                res = f"competing, {verdict} (not counted)"
            print(f"| `{path}` | {where} | {rid} | {verdict} | {b[:10]}..{t[:10]} ({cell(src, 60)}) | "
                  f"{', '.join(hit) or 'none'} | {res} |")
    if not crow and not seen:
        print("| - | no other lane's row covers a manifest file | - | - | - | - | - |")

    # m7-retrotool6 items 1-3: leftover old names (prefixed overlay spellings too) and the range's claim rows
    lf, lnotes = leftover_names(a.repo, tip, entries, cache)
    print(f"\n## Leftover old names ({len(entries)} rename(s); whole words in {' '.join(LEFTOVER_PATHS)} at the tip, "
          f"`unit__OLD`, `unit_OLD` and `src/pc/functest/unit_OLD.c`)\n")
    for n in lnotes:
        print(n)
    for tag, msg in lf:
        print(f"- [{tag}] {msg}{to_clear(tag)}")
    if not lf and not lnotes:
        print("- none")
    cr = claim_row_checks(a.repo, base, tip, commits, a.task)
    print("\n## Claim rows (the tasks whose rows the range's own commits wrote)\n")
    for tag, msg in cr:
        print(f"- [{tag}] {msg}{to_clear(tag)}")
    if not cr:
        print("- one open row per task, none open after its release")
    findings += lf + cr
    warns = unmeasured_lint_lines(a.report, a.task, a.repo) if a.report else []

    # acknowledgements: `- namepreflight ack [TAG] `subject`: why` lines in the report (one finding each)
    acks, bad_acks = [], []
    if a.report:
        with open(a.report, encoding="utf-8", errors="replace") as fh:
            for i, line in enumerate(fh.read().splitlines(), 1):
                if "namepreflight ack" not in line:
                    continue
                m = ACK.match(line)
                if not m or len(m.group(4).split()) < 3:
                    bad_acks.append(f"{a.report}:{i}: malformed ack line: write it as {ACK_FORM}")
                    continue
                if m.group(1) == "B2":  # m7-retrotool3 item 4: an ack cannot stand in for a measurement
                    bad_acks.append(f"{a.report}:{i}: ack [B2] refused: an unmeasured eligibility is rerun, not acknowledged: "
                                    "delete the line and rerun with the lint measuring")
                    continue
                acks.append([i, m.group(1), m.group(2) or m.group(3), False])
    open_f = []
    for tag, msg in findings:
        hit = next((x for x in acks if not x[3] and x[1] == tag and x[2] in msg), None)
        if hit:
            hit[3] = True
            print(f"namepreflight: ACKNOWLEDGED ({a.report}:{hit[0]}) [{tag}] {msg}")
        else:
            open_f.append((tag, msg))
            print(f"namepreflight: [{tag}] {msg}{to_clear(tag)}")
    for x in acks:
        if not x[3]:
            bad_acks.append(f"{a.report}:{x[0]}: ack [{x[1]}] `{x[2]}` matches no finding: quote words of a printed finding of "
                            "that tag (the message before ` -- to clear:`), or delete the line")
    for b in bad_acks:
        print(f"namepreflight: {b}")
    for tag, msg in warns:  # m7-retrotool6 item 4: advisory, never in the exit status
        print(f"namepreflight: warning [{tag}] {msg}{to_clear(tag)}")
    wtail = f"; {len(warns)} warning(s) (W1 unmeasured lint line)" if warns else ""
    counts = ", ".join(f"{t} {sum(1 for x, _ in open_f if x == t)}" for t in MANIFEST_TAGS if any(x == t for x, _ in open_f))
    tail = (f"namepreflight: manifest {len(entries)} rename(s), {len(edits)} file(s) timed, {len(funcs)} function(s) at BASE, "
            f"{crow} competing row(s) judged: ")
    if unresolved_n:  # m7-retrotool3 item 4: exit 3, never 0 or 1, while a requested lint did not measure
        print(tail + f"UNRESOLVED {unresolved_n} function(s) (a lint did not measure), {len(open_f)} finding(s) not "
                     f"acknowledged ({counts or 'none'}), {len(bad_acks)} ack problem(s) (advisory){wtail}")
        return 3
    if open_f or bad_acks:
        print(tail + f"{len(open_f)} finding(s) not acknowledged ({counts or 'none'}), {len(bad_acks)} ack problem(s) (advisory){wtail}")
        return 1
    print(tail + f"OK ({len(findings)} acknowledged){wtail}")
    return 0


def main(argv=None, skipped_text=None):
    """SKIPPED_TEXT (tools/reportlint.py [M1]): the report's text in place of `--skipped REPORT`, so no file is written."""
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("range")
    ap.add_argument("--skipped")
    ap.add_argument("--master", default=integration_branch())
    ap.add_argument("--lane")
    ap.add_argument("--all", action="store_true", help="no effect: every row is listed")
    ap.add_argument("--table-only", action="store_true", help="no effect: only the claims table releases a row")
    ap.add_argument("--evidence", action="store_true",
                    help="the stale-claim rule's verdict and citations per claim row (Servbot is read with "
                         "`servbot ls --all --json`; master subjects and landings from git)")
    ap.add_argument("--servbot-state", metavar="FILE",
                    help="read a Servbot snapshot instead of live Servbot (evidence and manifest): the list from "
                         "servbot ls --json (tasks only; without --servbot-tips merged tips remain unproved) or "
                         "{\"tasks\": [...], \"tips\": [...]} (servbot ls --all --json and servbot tip ls --all --json; "
                         "tools/mjs/namepreflight_job.py) (default $MML_SERVBOT_TASKS, which tools/mjs/run.py "
                         "--servbot-snapshot sets in an MJS job)")
    ap.add_argument("--servbot-tips", metavar="FILE",
                    help="with a tasks-only --servbot-state: the tips JSON snapshot of servbot tip ls --all --json, used in "
                         "place of live Servbot so a merged tip proves as live (default $MML_SERVBOT_TIPS)")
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
    ap.add_argument("--manifest", action="store_true",
                    help="m7-retrotool1: the rename manifest (address, old/new name, callers, fixtures, registry lines), claim "
                         "timing per file, BASE eligibility (devicelint and fakematch at BASE and at the tip; formlint with "
                         "--formlint) and competing claims judged from each claiming task's own range (advisory)")
    ap.add_argument("--timing", choices=("manifest", "all"), default="manifest",
                    help="with --manifest: time the files the manifest touches (default) or every file the range edits")
    ap.add_argument("--formlint", action="store_true",
                    help="with --manifest: also run tools/formlint.py on each renamed function at the tip and on its BASE body "
                         "set into the tip file (compiles; needs this checkout's build)")
    ap.add_argument("--only", metavar="NAME[,NAME]",
                    help="with --manifest: measure BASE eligibility (and --formlint) for these renamed functions only "
                         "(old or new names)")
    ap.add_argument("-j", "--jobs", type=int, default=8, help="with --formlint: parallel compiles (default 8)")
    ap.add_argument("--report", help="with --manifest: a report whose `- namepreflight ack [TAG] `subject`: why` lines "
                                     "acknowledge findings (one each)")
    ap.add_argument("--competing", action="append", metavar="ID[,ID]",
                    help="with --manifest: judge these tasks' own ranges on every manifest file even when their claim row "
                         "names no path of it (\"callers' identifiers\") or is gone at the rename's parent")
    ap.add_argument("--task-range", action="append", metavar="ID=BASE..TIP",
                    help="with --manifest: a claiming task's own range in place of its report's (replay; repeatable)")
    ap.add_argument("--repo", default=".")
    a = ap.parse_args(argv)
    a.skipped_text = skipped_text
    # m7-evidsnap1: in an MJS job submitted with `tools/mjs/run.py --servbot-snapshot` the snapshots come from the environment
    a.servbot_captured = None
    if not a.servbot_state and not a.servbot_tips and os.environ.get(SNAP_TASKS):
        a.servbot_state, a.servbot_tips = os.environ[SNAP_TASKS], os.environ.get(SNAP_TIPS) or None
        a.servbot_captured = os.environ.get(SNAP_CAPTURED) or None
    if a.servbot_tips and not a.servbot_state:
        print("namepreflight: error: --servbot-tips needs --servbot-state (a tips snapshot alone is not a Servbot state)")
        return 2
    try:
        return run(a)
    except (Error, gitrec.GitRecordError) as e:
        print(f"namepreflight: error: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
