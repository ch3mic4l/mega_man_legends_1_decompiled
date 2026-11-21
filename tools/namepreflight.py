#!/usr/bin/env python3
"""Naming preflight: did a rename in this range reach a file another lane had claimed? (retro 2026-11-21, proposal 1)

    .venv/bin/python tools/namepreflight.py BASE..TIP [--skipped REPORT] [--master REF] [--lane NAME] [--all] [--table-only] [--repo DIR]

For every symbol rename the lane made in `BASE..TIP` (old -> new) it lists each file the rename changed and, for each file,
every `docs/claims.md` row that covered the file **at the rename commit's parent, whatever its state** (in progress, in
review, done...), plus each other lane's open claim on master (`--master`, default `master`; pass an older master commit to
replay a past review). Each row gets a disposition:

- `own lane`: the row is the lane's own (`--lane`, default the current branch); not counted.
- `released at SHA (done|removed|task merged[, after the rename])`: SHA is a first-parent master commit, the merge that closed
  the claim: the one that brought in the row's closed line (a row already closed at the parent, or closed on master now), or
  that removed the row, or, for a row master still shows open, the first master merge from the row's arrival on whose
  subject names the row's task (`m7-stgsingle1 r1` -> "...: lane1 stgsingle1 + fix"), else the one that brought in the
  newest master commit naming the task (`--table-only` drops these two: only the claims table releases a row).
  `after the rename` when SHA is not an ancestor of the rename commit.
- `UNRELEASED`: none of those. Counted (exit 1), unless a later commit in the range renamed it back in that file
  (`UNRELEASED, reverted in SHA` on the rename, `UNRELEASED, reverts SHA` on the revert: listed, not counted).
- `unclaimed`: no row covers the file; `no open claim`: only rows closed before the rename or the lane's own cover it.

Rows already closed at the rename commit's parent (and released) and own-lane rows are not overlaps: they are counted in one line
and listed only with `--all`. A row's state is open when its first clause (up to `:`, `;` or `(`) starts with in progress,
in review, review, open, claimed... or holds "in review", "in progress" or "awaiting"; any other state is closed.

Renames are read from the `config/symbols.*.txt` diff (an added `name = 0xADDR;` line; the old name is the removed line at
that address, else the default `func_ADDR` / `D_ADDR`) and from the source diff (paired -/+ lines that differ only in
identifiers, kept when one side is a symbols rename or the old name is a default `func_`/`D_`/`jtbl_` name). Only the lane's
own commits count (first-parent, no merges); the renames that merges brought in are listed as inherited, one line per
merge, not checked and not counted. A renamed path (`git mv`) pairs to its base blob: the claims are checked for both paths.

A claim row covers a file when its scope names it: a full `src/...` path, a directory `src/.../`, `UNIT/FILE` or
``UNIT `FILE` `` (UNIT one of st00..st1e, shl_02..shl_0d, support, main, logo), or a bare file name (resolved in the unit
named last before it in the row, else in any unit), unless the mention sits in an exclusion list (`not X`, `except X, Y`, up
to the next `;` or `)`). A row that names only a unit or only an address covers no file.

`--skipped REPORT`: also list every file the report names (the deferrals) with its open claims on master.

Output: a Markdown table to paste into a naming report (file | rename | claim row | lane/task | disposition), then the
inherited and skipped lists. Last line `namepreflight: OK ...` (exit 0) or `namepreflight: UNRELEASED ...` (exit 1);
exit 2 on a usage or git error. Standard library only; claim rows are parsed with tools/claimslint.py, git runs through
tools/branchclash.py's helper. Tests: tests/test_namepreflight.py.
"""
import argparse
import os
import re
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
    for m in FULL_PATH.finditer(scope):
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
    def __init__(self, path, master, task_merges=True):
        self.path, self.master, self.task_merges = path, master, task_merges
        self._claims, self._release = {}, {}
        self._added = self._removed = self._subjects = None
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
            self._merges = []  # (position, sha, subject) of master's first-parent merges
            for i, line in enumerate(git(self.path, "log", self.master, "--first-parent", "--reverse",
                                         "--format=%H %s").splitlines(), 1):
                sha, _, subj = line.partition(" ")
                self._fp_pos[sha] = i
                if subj.startswith("Merge "):
                    self._merges.append((i, sha, subj))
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

    def task_merge(self, scope, line):
        """The first master merge after `line` entered master whose subject names the row's task (`m7-fnname3 r1` ->
        `fnname3`: "Merge swfix at ...: swfix fnname3 + 2 fixes"), else the merge that brought in the newest master commit
        whose subject names the task (`[docs] segroute3 review fix: ...`), or None."""
        m = TASK.search(scope)
        if not m:
            return None
        short = re.sub(r" r\d+$", "", m.group(0))[3:]
        hit = self.history()[0].get(line)
        after = hit[0] if hit else 0
        word = re.compile(rf"(?<![\w-]){re.escape(short)}(?![\w-])")
        for pos, sha, subj in self._merges:
            if pos >= after and word.search(subj.partition(": ")[2]):
                return sha
        # Else the merge that brought in the newest master commit whose subject names the task.
        if self._subjects is None:
            self._subjects = [ln.partition(" ") for ln in git(self.path, "log", self.master, "--no-merges",
                                                              "--format=%H %s").splitlines()]
        for sha, _, subj in self._subjects:
            if word.search(subj):
                merge = self.merge_of(sha)
                if merge and self._fp_pos[merge] >= after:
                    return merge
                break
        return None

    def is_ancestor(self, a, b):
        key = (a, b)
        if key not in self._anc:
            self._anc[key] = branchclash.git(self.path, "merge-base", "--is-ancestor", a, b, check=False).returncode == 0
        return self._anc[key]

    def merge_of(self, commit):
        """The first-parent master commit that brought `commit` in (itself when it is on that chain)."""
        if commit in self._fp_pos:
            return commit
        desc = git(self.path, "rev-list", "--ancestry-path", f"{commit}..{self.master}").split()
        on_fp = [c for c in desc if c in self._fp_pos]
        return min(on_fp, key=self._fp_pos.get) if on_fp else None

    def release(self, lane, scope, at=None):
        """('released', sha, how) or ('open', None, None) for the claim (lane, scope).

        `at` = (rev, raw line, state) of the row where it was found: a row already closed there is released by the master
        merge that brought that closed line in. Otherwise master decides: a closed row there (`done`), or no row at all
        (`removed`, the commit that took it out). A row still open on master is released when a later master merge names
        its task (`task merged`: lanes often leave the row's state behind); else it is open."""
        key = (lane, scope, at[0] if at else None)
        if key in self._release:
            return self._release[key]
        res = None
        if at and is_closed(at[2]):
            merge = self.closing_merge(at[1])
            if merge:
                res = ("released", merge, "done")
        if res is None:
            now = [r for r in self.claims_at(self.master) if r[1] == lane and r[2] == scope]
            res = ("open", None, None)
            if now and not any(not is_closed(r[3]) for r in now):
                merge = self.closing_merge(now[0][4])
                if merge:
                    res = ("released", merge, "done")
            elif not now:
                gone = [nc for line, nc in self.history()[1].items()
                        if (lambda x: x and x[:2] == [lane, scope])(claimslint.split_cells(line))]
                merge = max(gone)[1] if gone else None
                if merge:
                    res = ("released", merge, "removed")
            if res[0] == "open" and self.task_merges:
                merge = self.task_merge(scope, now[0][4] if now else (at[1] if at else ""))
                if merge:
                    res = ("released", merge, "task merged")
        self._release[key] = res
        return res


def symbol_renames(diff_text):
    """old -> new pairs from a diff of config/symbols.*.txt."""
    removed, added, cur = {}, {}, None
    for line in diff_text.splitlines():
        if line.startswith("+++ ") or line.startswith("--- "):
            cur = line[6:] if line.startswith("+++ b/") else cur
            continue
        if line[:1] in "+-":
            m = SYMBOL_LINE.match(line[1:].strip())
            if m:
                (added if line[0] == "+" else removed)[(cur, m.group(2).upper())] = (m.group(1), m.group(3))
    pairs = set()
    for key, (name, rest) in added.items():
        if key in removed:
            old = removed[key][0]
        else:
            old = ("func_" if "type:func" in rest else "D_") + key[1]
        if old != name:
            pairs.add((old, name))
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
    sym_names = {o for o, _ in sym} | {n for _, n in sym}
    undo = {(n, o) for o, n in known}  # a later commit renaming back (a revert) pairs new -> old
    out = {}
    for path, blocks in file_diffs(diff).items():
        if not path.startswith(SOURCE_PREFIXES) or path.startswith("config/symbols."):
            continue
        found = set()
        for rem, add in blocks:
            for old, new in line_pairs(rem, add):
                if old in sym_names or new in sym_names or DEFAULT_NAME.match(old) or (old, new) in undo:
                    found.add((old, new))
            rtext, atext = "\n".join(rem), "\n".join(add)
            for old, new in sym:
                if re.search(rf"\b{re.escape(old)}\b", rtext) and re.search(rf"\b{re.escape(new)}\b", atext):
                    found.add((old, new))
        if found:
            out[path] = found
    return out, moved


def own_commits(repo, base, tip):
    return git(repo, "rev-list", "--first-parent", "--no-merges", "--reverse", f"{base}..{tip}").split()


def merges(repo, base, tip):
    return git(repo, "rev-list", "--first-parent", "--merges", "--reverse", f"{base}..{tip}").split()


def run(a):
    if ".." not in a.range:
        raise Error("the range must be BASE..TIP")
    base, tip = a.range.split("..", 1)
    tip = tip or "HEAD"
    for rev in (base, tip, a.master):
        if git(a.repo, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}", check=False).strip() == "":
            raise Error(f"{rev}: not a commit")
    own = a.lane or git(a.repo, "branch", "--show-current").strip()
    r = Repo(a.repo, a.master, not a.table_only)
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

    table, counted, revcount, hidden, seen_files = [], 0, 0, 0, set()
    master_rows = [x for x in r.claims_at(a.master) if not is_closed(x[3])]
    for (c, path), (bp, renames) in groups.items():
        seen_files.add(path)
        paths = [path] + ([bp] if bp else [])
        fname = f"`{path}`" + (f" (from `{bp}`)" if bp else "")
        ren = ", ".join(f"{o} -> {n}" for o, n in renames)
        rev_sha, undoes = one(reverted, c, path, renames), one(reverts, c, path, renames)
        rows, keys = [], set()
        for n, lane, scope, state, raw, pats in r.claims_at(f"{c}^"):
            if any(covers(pats, p) for p in paths) and (lane, scope) not in keys:
                keys.add((lane, scope))
                rows.append((f"{CLAIMS}:{n} at {short(c)}^ ({cell(state.split(':')[0], 24)})", lane, scope,
                             (f"{c}^", raw, state)))
        for n, lane, scope, state, _raw, pats in master_rows:
            if any(covers(pats, p) for p in paths) and (lane, scope) not in keys and own not in lane_names(lane):
                keys.add((lane, scope))
                rows.append((f"{CLAIMS}:{n} on {a.master} (open)", lane, scope, None))
        shown = 0
        for where, lane, scope, at in rows:
            if own in lane_names(lane):
                disp = "own lane"
            else:
                state, sha, how = r.release(lane, scope, at)
                if state == "released":
                    later = "" if r.is_ancestor(sha, c) else ", after the rename"
                    disp = f"released at {short(sha)} ({how}{later})"
                elif undoes:
                    disp = f"UNRELEASED, reverts {short(undoes)}"
                    revcount += 1
                elif rev_sha:
                    disp = f"UNRELEASED, reverted in {short(rev_sha)}"
                    revcount += 1
                else:
                    disp = "UNRELEASED"
                    counted += 1
            # A row closed before the rename, or the lane's own, is no overlap: counted, listed only with --all.
            if not a.all and (disp == "own lane" or (at and is_closed(at[2]) and disp.startswith("released"))):
                hidden += 1
                continue
            shown += 1
            table.append((fname, f"{ren} ({short(c)})", where, f"{lane} / {task_of(scope)}", disp))
        if not shown:
            table.append((fname, f"{ren} ({short(c)})", "none open" if rows else "none", "",
                          "unclaimed" if not rows else "no open claim"))

    print(f"## namepreflight {short(git(a.repo, 'rev-parse', base).strip())}..{short(git(a.repo, 'rev-parse', tip).strip())}"
          f" (lane {own}, master {a.master})\n")
    if table:
        print("| file | rename | claim row | lane/task | disposition |")
        print("|---|---|---|---|---|")
        for row in table:
            print("| " + " | ".join(cell(x, 200) for x in row) + " |")
    else:
        print("No renames in the range.")
    if hidden:
        print(f"\n{hidden} more row(s) closed before their rename or the lane's own, not listed (`--all` lists them).")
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
    if a.skipped:
        try:
            with open(a.skipped, encoding="utf-8") as f:
                text = f.read()
        except OSError as e:
            raise Error(f"--skipped: {e}") from e
        tree = set(git(a.repo, "ls-tree", "-r", "--name-only", tip).split())
        files = set()
        for line in text.splitlines():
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
    if counted:
        print(f"namepreflight: UNRELEASED {counted} claim row(s) over renamed files ({nfiles} file(s);"
              f" {revcount} more reverted)")
        return 1
    print(f"namepreflight: OK ({len(events)} rename(s) in {nfiles} file(s); {revcount} reverted over an open claim)")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("range")
    ap.add_argument("--skipped")
    ap.add_argument("--master", default="master")
    ap.add_argument("--lane")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--table-only", action="store_true")
    ap.add_argument("--repo", default=".")
    a = ap.parse_args(argv)
    try:
        return run(a)
    except Error as e:
        print(f"namepreflight: error: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
