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

`--evidence` (m7-claimevid1): the stale-claim rule (docs/lane-rules.md, "Stale claims", orchestrator 2026-11-22) decided
and cited by the tool, in place of the disposition table. One row per (renamed file, claim row) pair the rename reached
(rows as above, judged at the file's earliest rename commit): the file and rename commit, the row as `docs/claims.md:N at
MASTER` (or at the rename's parent when master no longer has that line), lane / task, the verdict and its citations:
the task's latest attempt in Servbot (`servbot ls --all --json` through `servbot_tasks()`, which the tests fake; ids
`[queue-][m7-]NAME[-rN]`), its last review's verdict, the open fix rounds (`NAME` + `fix*`, any state but done or
cancelled), and the earliest master commit whose subject names NAME as a whole word (`families5` is not `families50`;
the first-parent one, a merge title, when there is one). Verdicts: `own-lane` (the row's lane is `--lane`; clause (i)
when its task is done with no open fix round, else this lane's own running work; not counted), `pre-log` (clause ii: the
task unknown to Servbot or created before 2026-10-23, a master subject names it, and the row says done, merged or
released), `released` (base rule: done, a master subject, no open fix round, and that master commit is an ancestor of
the rename commit), `late-release` (only with `--late`, clause iii: the base rule holds now, the master commit is an
ancestor of TIP, and the range's first merge that brings it in re-merges with no conflict in the file) and `LIVE` (any
other row: counted, exit 1). A preflight sha is never cited. Last line `namepreflight: OK evidence (...)` or
`namepreflight: LIVE N claim row(s) ...`; a Servbot error exits 2. Tests: tests/test_namepreflight_evidence.py.

Output: a Markdown table to paste into a naming report (file | rename | claim row | lane/task | disposition), then the
inherited and skipped lists. Last line `namepreflight: OK ...` (exit 0) or `namepreflight: UNRELEASED ...` (exit 1);
exit 2 on a usage or git error. Standard library only; claim rows are parsed with tools/claimslint.py, git runs through
tools/branchclash.py's helper. Tests: tests/test_namepreflight.py.
"""
import argparse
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
ROW_SAYS_DONE = re.compile(r"\b(?:done|merged|released)\b", re.I)
CLOSED_TASK = ("done", "cancelled")  # a fix round in any other state is open


def servbot_tasks():
    """Every Servbot task, reviews included (`servbot ls --all --json`: the fields of `servbot show`, for all tasks at
    once, so fix rounds can be found). The tests replace this function with a fake."""
    env = dict(os.environ)
    env["PYTHONPATH"] = SERVBOT_DIR + (os.pathsep + env["PYTHONPATH"] if env.get("PYTHONPATH") else "")
    try:
        p = subprocess.run([sys.executable, "-m", "servbot", "ls", "--all", "--json"], capture_output=True, text=True,
                           env=env, timeout=300, stdin=subprocess.DEVNULL)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Error(f"servbot: {e}") from e
    if p.returncode:
        raise Error(f"servbot ls: exit {p.returncode}: {(p.stderr or p.stdout).strip()[:200]}")
    try:
        tasks = json.loads(p.stdout)
    except ValueError as e:
        raise Error(f"servbot ls: not JSON: {e}") from e
    if not isinstance(tasks, list):
        raise Error("servbot ls: not a task list")
    return tasks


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


def when(ts):
    return datetime.datetime.fromtimestamp(ts).strftime("%Y-%m-%d %H:%M") if ts else "?"


class Evidence:
    """The stale-claim rule (docs/lane-rules.md, "Stale claims", orchestrator 2026-11-22) for one claim row."""

    def __init__(self, repo, master, tasks, late, base, tip):
        self.repo, self.master, self.late, self.base, self.tip = repo, master, late, base, tip
        self.tasks = [t for t in tasks if isinstance(t, dict) and isinstance(t.get("id"), str)]
        self.reviews = {}
        for t in self.tasks:
            if t.get("of"):
                self.reviews.setdefault(t["of"], []).append(t)
        self._subjects = None
        self._anc = {}

    def subjects(self):
        """[(sha, committer time, subject, first-parent)] of every commit on master, oldest first."""
        if self._subjects is None:
            fp = set(git(self.repo, "rev-list", "--first-parent", self.master).split())
            self._subjects = []
            for line in git(self.repo, "log", self.master, "--reverse", "--format=%H%x09%ct%x09%s").splitlines():
                sha, ct, subj = (line.split("\t", 2) + ["", ""])[:3]
                self._subjects.append((sha, int(ct or 0), subj, sha in fp))
        return self._subjects

    def master_commit(self, bare):
        """The earliest master commit whose subject names `bare` as a whole word (merge titles count): the earliest
        first-parent one (the merge onto master) when there is one, else the earliest reachable one."""
        word = re.compile(rf"(?<![\w]){re.escape(bare)}(?![\w])")
        hits = [s for s in self.subjects() if word.search(s[2])]
        fp = [s for s in hits if s[3]]
        return (fp or hits or [None])[0]

    def ancestor(self, a, b):
        if (a, b) not in self._anc:
            self._anc[(a, b)] = branchclash.git(self.repo, "merge-base", "--is-ancestor", a, b,
                                                check=False).returncode == 0
        return self._anc[(a, b)]

    def task_rx(self, bare, fix=False):
        mid = re.escape(bare) + (r"fix[A-Za-z0-9_]*" if fix else "")
        return re.compile(rf"^(?:[A-Za-z0-9]+-)?(?:m7-)?{mid}(?:-r(\d+))?$")

    def attempts(self, bare):
        rx = self.task_rx(bare)
        out = []
        for t in self.tasks:
            m = rx.match(t["id"])
            if m and not t.get("of"):
                out.append((int(m.group(1) or 0), t.get("created") or 0, t))
        return [t for *_k, t in sorted(out, key=lambda x: x[:2])]

    def open_fixes(self, bare):
        rx = self.task_rx(bare, fix=True)
        return [t for t in self.tasks if not t.get("of") and rx.match(t["id"]) and t.get("state") not in CLOSED_TASK]

    def step0(self, sha, path):
        """The first merge of the range (first parent) that brings master commit `sha` in, and whether that merge was
        clean in `path` (re-merged with `git merge-tree`): (merge sha or None, clean)."""
        for m in merges(self.repo, self.base, self.tip):
            parents = git(self.repo, "rev-list", "--parents", "-n1", m).split()[1:]
            if len(parents) < 2 or not self.ancestor(sha, m) or self.ancestor(sha, parents[0]):
                continue
            p = branchclash.git(self.repo, "merge-tree", "--write-tree", "--name-only", "--no-messages", *parents[:2],
                                check=False)
            conflicted = set(p.stdout.splitlines()[1:]) if p.returncode == 1 else set()
            if p.returncode not in (0, 1):
                raise Error(f"git merge-tree {m[:10]}: exit {p.returncode}")
            return m, path not in conflicted
        return None, False

    def verdict(self, own, lane, scope, state, rename_commit, paths):
        """(verdict, [citations]) for one claim row a rename at `rename_commit` reached."""
        bare, att = bare_task(scope)
        cites = []
        if bare is None:
            return ("own-lane" if own else "LIVE"), ["no `m7-` task name in the row"]
        tries = self.attempts(bare)
        t = tries[-1] if tries else None
        if t:
            cites.append(f"servbot `{t['id']}`: {t.get('state')} (created {when(t.get('created'))}, finished"
                         f" {when(t.get('finished'))})")
            revs = sorted(self.reviews.get(t["id"], []), key=lambda r: r.get("created") or 0)
            cites.append(f"review `{revs[-1]['id']}`: {revs[-1].get('note') or revs[-1].get('state')}" if revs
                         else "review: none")
        else:
            cites.append(f"servbot: no task `{bare}` (with or without `m7-`, any `-rN`)")
        fixes = self.open_fixes(bare)
        cites.append("open fix rounds: " + (", ".join(f"`{f['id']}` ({f.get('state')})" for f in fixes) if fixes
                                           else "none"))
        mc = self.master_commit(bare)
        if mc:
            kind = "" if mc[3] else ", not first-parent"
            cites.append(f"{self.master} {mc[0][:10]} {when(mc[1])[:10]}{kind}: \"{cell(mc[2], 90)}\"")
        else:
            cites.append(f"{self.master}: no commit subject names `{bare}`")
        if own:
            done = t is not None and t.get("state") == "done" and not fixes
            cites.append("clause (i): done, no open fix round" if done
                         else "this lane's own claim (task not done: its own running work)")
            return "own-lane", cites
        if t is None or (t.get("created") or 0) < QUEUE_LOG_START:
            ok = mc is not None and ROW_SAYS_DONE.search(state)
            cites.append("clause (ii): before the queue log; the row " + ("says done/merged/released" if ROW_SAYS_DONE.search(state)
                                                                        else "does not say done, merged or released"))
            return ("pre-log" if ok else "LIVE"), cites
        if t.get("state") != "done" or mc is None or fixes:
            return "LIVE", cites
        if self.ancestor(mc[0], rename_commit):
            return "released", cites
        if not self.late:
            cites.append(f"on {self.master} only after the rename ({rename_commit[:10]}): clause (iii) needs `--late`")
            return "LIVE", cites
        if not self.ancestor(mc[0], self.tip):
            cites.append(f"clause (iii): {mc[0][:10]} is not an ancestor of the tip")
            return "LIVE", cites
        m, clean = self.step0(mc[0], paths[0])
        if m is None:
            cites.append(f"clause (iii): no merge in the range brings {mc[0][:10]} in")
            return "LIVE", cites
        cites.append(f"clause (iii): Step 0 merge {m[:10]} brings it in, " + ("clean in the file" if clean
                                                                               else "CONFLICT in the file"))
        return ("late-release" if clean else "LIVE"), cites


def run(a):
    if ".." not in a.range:
        raise Error("the range must be BASE..TIP")
    if getattr(a, "late", False) and not getattr(a, "evidence", False):
        raise Error("--late needs --evidence")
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
                             (f"{c}^", raw, state)))
        for n, lane, scope, state, raw, pats in master_rows:
            if any(covers(pats, p) for p in paths) and (CLAIMS, raw.strip()) not in keys and own not in lane_names(lane):
                keys.add((CLAIMS, raw.strip()))
                rows.append((f"{CLAIMS}:{n} on {a.master} (open)", lane, scope, None))
        for where, lane, scope, at in rows:
            reach.append((path, paths, c, lane, scope, at, rev_sha or undoes))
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
          f" (lane {own}, master {a.master})\n")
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
    ev = Evidence(a.repo, a.master, servbot_tasks(), a.late, base, tip)
    at_master = {raw.strip(): n for n, _la, _sc, _st, raw, _p in r.claims_at(a.master)}
    seen, out, counts, live = set(), [], {}, 0
    for path, paths, c, lane, scope, at, reverted in reach:
        raw = at[1] if at else next((x[4] for x in r.claims_at(a.master) if x[1] == lane and x[2] == scope), "")
        key = (path, raw.strip())
        if key in seen:
            continue
        seen.add(key)
        state = at[2] if at else next((x[3] for x in r.claims_at(a.master) if x[4] == raw), "")
        n = at_master.get(raw.strip())
        if n:
            where = f"{CLAIMS}:{n} at {a.master}"
        else:
            pn = next((x[0] for x in r.claims_at(f"{c}^") if x[4] == raw), "?")
            where = f"{CLAIMS}:{pn} at {c[:10]}^ (not on {a.master})"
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
                    help="the stale-claim rule's verdict and citations per claim row (Servbot + master subjects)")
    ap.add_argument("--late", action="store_true", help="with --evidence: allow clause (iii), late release")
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
