#!/usr/bin/env python3
"""m7-tippick1: build a tip by cherry-picking ONE task's commits onto the integration branch, with the claims and append-only rules.

  tippick.py TASK --lane BRANCH [--range A..B] [--base REV] [--omit SHA...] [--commits SHA... | --all-commits]
             [--chain] [--by-claims] [--allow-diff PATH...] --branch NAME [--worktree DIR] [--keep-worktree] [--repo DIR]

Orchestrator only. Steps (each printed):
  a. Commits: the range's first-parent no-merge commits (`git rev-list --first-parent --no-merges A..B`; default
     A = merge-base(BASE, LANE), B = LANE) whose subject names TASK, less --omit. A mention is the complete identity, read
     with task_key's grammar (m7-tippick1bfix1, m7-tippick1bfix2): `m7-NAME` (also after a prefix such as `mml-` or `hard-`)
     or a bare `NAME`, the whole hyphenated name (`m7-NAME-bar`, `m7-NAMEfix1`, `m7-NAME-r2-bar r1` are other tasks); TASK's
     attempt, when given (`m7-NAME r2`, `mml-m7-NAME-r2`), must be the mention's (a mention without an attempt counts). --chain takes the fix rounds too (`m7-NAMEfix1`, `m7-NAMEfix1fix2`, any
     attempt unless TASK names one), for the tip of a fix chain; --by-claims also takes a commit whose subject names no task
     when every file it changes is in a LIVE claim row of the task at its parent (`[main] x: ...` commits of a coder who
     left the name out);
     --all-commits takes every commit of the range less --omit (a range whose subjects name the task in another way);
     --commits takes exactly the commits given. The list (pick / omit / not naming TASK) is printed before any pick.
     The picks run in a new worktree (default ~/.cache/mml-tmp/tippick-NAME) on a new branch NAME at BASE.
  b. `git cherry-pick -x` each. An empty pick is skipped (said). A conflict ONLY in docs/claims.md takes the base side's file.
     A conflict whose every hunk is a pure insertion on both sides (the naming and hard logs: both appended a section at the
     same spot) keeps the base side's lines, then the task's (said). Any other conflict aborts the pick, removes the worktree
     and branch NAME and exits 1: no partial branch is left.
  c. docs/claims.md = BASE's file with the task's rows (the rows whose own task, `m7-NAME rN` at the start of the scope
     cell, is TASK) replaced, per lane, by the lane tip's final rows of that task (a row the base lacks is added after the
     table's last row), plus other rows changed by the selected commits alone. Report missing old rows without restoring
     them. One `[docs] claims:` commit when that differs from the picked file.
  d. Every other file the selected commits touch must be identical (mode and blob) to the lane tip (B). Each one that is
     not is listed `DIFF PATH`, and the run exits 1 (worktree and branch removed), unless --allow-diff names it and its
     change from BASE is additions only (shown).
  e. Prints a `servbot tip add` line as a SUGGESTION; never runs it.

Exit 0 the branch is built (the worktree is removed unless --keep-worktree; the branch stays), 1 a conflict, a failed pick
or a file mismatch (nothing left behind), 2 usage (bad revision, nothing to pick, NAME or the worktree already exists).
"""
import argparse
import difflib
import os
import re
import shutil
import subprocess
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))   # tools/
from branches import integration_branch  # noqa: E402
import claimslint as cl  # noqa: E402
import gitrec  # noqa: E402

CLAIMS = "docs/claims.md"
MARK_O = re.compile(r"^<{7}(?: |\r?\n|$)")
MARK_B = re.compile(r"^\|{7}(?: |\r?\n|$)")
MARK_S = re.compile(r"^={7}(?:\r?\n|$)")
MARK_T = re.compile(r"^>{7}(?: |\r?\n|$)")


class Stop(Exception):
    def __init__(self, code, msg):
        super().__init__(msg)
        self.code = code


def say(msg):
    print(f"tippick: {msg}", flush=True)


def run(*args, cwd, check=True, env=None, inp=None):
    r = subprocess.run(["git", *args], cwd=cwd, text=True, capture_output=True, env=env, input=inp)
    if check and r.returncode:
        raise Stop(1, f"git {' '.join(args)} failed: {(r.stderr or r.stdout).strip()}")
    return r


def out(*args, cwd):
    return run(*args, cwd=cwd).stdout.strip()


def rev(cwd, name, what="revision"):
    r = run("rev-parse", "-q", "--verify", f"{name}^{{commit}}", cwd=cwd, check=False)
    if r.returncode:
        raise Stop(2, f"{what} {name!r} does not resolve to a commit")
    return r.stdout.strip()


def task_key(arg):
    """(NAME, attempt or None) from `m7-NAME`, `NAME`, `m7-NAME rN`, `m7-NAME-rN` or `mml-m7-NAME-rN`."""
    s = re.sub(r"^mml-", "", arg.strip())
    m = re.fullmatch(r"(?:m7-)?([A-Za-z0-9_]+(?:-[A-Za-z0-9_]+)*?)(?:[ -]r(\d+))?", s)
    if not m:
        raise Stop(2, f"TASK {arg!r} is not a task name (m7-NAME [rN])")
    return m.group(1), m.group(2)


# m7-tippick1bfix1 (review of m7-tippick1b, P2) and m7-tippick1bfix2 (its review, P2): a task mention is the COMPLETE identity,
# read with task_key's own grammar, never a second one. A mention starts at `m7-` after no word character (so also inside
# `mml-m7-x-r2`, `hard-m7-x`) or at a word that follows no word character or hyphen; it runs over the whole hyphenated name
# (`foo-r2-bar` is one name) plus a spaced attempt (` rN`, then no word character). A report-path role suffix right before `.md`
# (`.team/m7-x-r1-report.md`, `-task.md`, `-review.md`) is not part of the name. task_key() then gives (NAME, attempt):
# `m7-foo-r2-bar r1` is task foo-r2-bar r1, not foo r2; `m7-foo-bar`, `m7-foofix1` are other tasks than foo.
MENTION = re.compile(r"(?=((?:(?<![A-Za-z0-9_])m7-|(?<![A-Za-z0-9_-]))[A-Za-z0-9_]+(?:-[A-Za-z0-9_]+)*)"
                     r"((?: r\d+(?![A-Za-z0-9_]))?))")
ROLE = re.compile(r"-(?:report|task|review)$")


def mentions(subject, prefixed=False):
    """Every task mention of SUBJECT as task_key reads it, overlapping starts included: [(NAME, attempt or None)]. PREFIXED: only
    those written with `m7-` (tools/orch/tipguard.py asks which tasks a subject names, and there every bare word is no task)."""
    res = []
    for m in MENTION.finditer(subject):
        text = m.group(1)
        if prefixed and not text.startswith("m7-"):
            continue
        if subject.startswith(".md", m.start() + len(text)) and not m.group(2):
            text = ROLE.sub("", text)
        try:
            res.append(task_key(text + m.group(2)))
        except Stop:
            pass
    return res


def task_tokens(subject, name, chain=False):
    """[(NAME as written, attempt or None)] for each mention of SUBJECT naming the task (or, with CHAIN, one of its fix rounds)."""
    stem = re.compile(re.escape(name) + (r"(?:fix\d+)*" if chain else ""))
    return [(n, a) for n, a in mentions(subject) if stem.fullmatch(n)]


def names_task(subject, name, attempt=None, chain=False):
    """SUBJECT names the task: a token of it whose attempt is ATTEMPT, or that names no attempt (`(m7-x)`); with ATTEMPT None any
    attempt. A token of another attempt (`m7-x r1` when r2 is asked) does not count."""
    return any(a is None or attempt is None or a == attempt for _, a in task_tokens(subject, name, chain))


def row_is_task(cells, name, attempt, chain=False):
    t = cl.own_task(cells)
    if not t:
        return False
    tname, tatt = t.rsplit(" r", 1)
    stem = re.escape(name) + (r"(?:fix\d+)*" if chain else "")
    return re.fullmatch(rf"m7-{stem}", tname) is not None and (attempt is None or tatt == attempt)


def inserts(base, new):
    """{ancestor index: lines inserted before it} when NEW is BASE plus insertions only, else None."""
    d = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, base, new, autojunk=False).get_opcodes():
        if tag == "insert":
            d.setdefault(i1, []).extend(new[j1:j2])
        elif tag != "equal":
            return None
    return d


def merge_inserts(base, ours, theirs):
    """Both sides only insert into BASE: at each spot the base side's lines, then the task's. None otherwise."""
    io, it = inserts(base, ours), inserts(base, theirs)
    if io is None or it is None:
        return None
    res = []
    for k in range(len(base) + 1):
        res += io.get(k, []) + it.get(k, [])
        if k < len(base):
            res.append(base[k])
    return [x if x.endswith("\n") or i == len(res) - 1 else x + "\n" for i, x in enumerate(res)]


def append_merge(text):
    """Resolve a diff3-marked TEXT whose every conflict block is a pure insertion on both sides; None if any block is not."""
    lines = text.splitlines(keepends=True)
    res, i, blocks = [], 0, 0
    while i < len(lines):
        if not MARK_O.match(lines[i]):
            res.append(lines[i])
            i += 1
            continue
        parts, i = [[], [], []], i + 1
        for k, mark in enumerate((MARK_B, MARK_S, MARK_T)):
            while i < len(lines) and not mark.match(lines[i]):
                if MARK_O.match(lines[i]):
                    return None
                parts[k].append(lines[i])
                i += 1
            if i >= len(lines):
                return None
            i += 1
        ours, base, theirs = parts
        merged = merge_inserts(base, ours, theirs)
        if merged is None:
            return None
        if merged and not merged[-1].endswith("\n") and i < len(lines):
            merged[-1] += "\n"
        res += merged
        blocks += 1
    return "".join(res) if blocks else None


def carry_claims(repo, chosen, base_text, name, attempt, chain):
    """Replay other tasks' row deltas in pick order. Pair by lane and task attempt
    so scope edits stay in place. Keep scope as the key for unidentified rows.
    When several copies change together, only pair rows with the same scope."""
    def others(text):
        rows = {}
        for _, line in cl.table_rows(text):
            cells = cl.split_cells(line)
            if len(cells) == 3 and not row_is_task(cells, name, attempt, chain):
                task = cl.own_task(cells)
                rows.setdefault((cells[0], task or cells[1]), []).append(line)
        return rows

    lines = base_text.split("\n")
    for commit in chosen:
        if not out("diff", "--name-only", commit + "^", commit, "--", CLAIMS, cwd=repo):
            continue
        before = others(out("show", f"{commit}^:{CLAIMS}", cwd=repo))
        after = others(out("show", f"{commit}:{CLAIMS}", cwd=repo))
        positions = {}
        rows = cl.table_rows("\n".join(lines))
        for n, line in rows:
            positions.setdefault(tuple(cl.split_cells(line)), []).append(n - 1)
        inserts = []
        for key in dict.fromkeys([*before, *after]):
            old, new = Counter(before.get(key, [])), Counter(after.get(key, []))
            added = list((new - old).elements())
            removed = list((old - new).elements())
            ambiguous = len(removed) > 1 or len(added) > 1
            for row in removed:
                scope = cl.split_cells(row)[1]
                replacement = next((line for line in added
                                    if not ambiguous or cl.split_cells(line)[1] == scope), None)
                if replacement:
                    added.remove(replacement)
                matches = positions.get(tuple(cl.split_cells(row)))
                if not matches:
                    if not replacement:
                        say(f"claims: {commit[:10]} already removed: {row}")
                    elif positions.get(tuple(cl.split_cells(replacement))):
                        say(f"claims: {commit[:10]} already present: {replacement}")
                    else:
                        say(f"claims: {commit[:10]} missing on base, skipped: {row}")
                    continue
                i = matches.pop()
                if replacement:
                    lines[i] = replacement
                    say(f"claims: {commit[:10]} changed: {replacement}")
                else:
                    lines[i] = None
                    say(f"claims: {commit[:10]} removed: {row}")
            for row in added:
                if row in lines or row in inserts:
                    say(f"claims: {commit[:10]} already present: {row}")
                    continue
                inserts.append(row)
                say(f"claims: {commit[:10]} added: {row}")
        if inserts:
            if cl.HEADER not in lines:
                raise Stop(1, f"{CLAIMS} at BASE has no claims table")
            last = rows[-1][0] if rows else lines.index(cl.HEADER) + 2
            lines[last:last] = inserts
        lines = [line for line in lines if line is not None]
    return "\n".join(lines)


def claims_for_tip(base_text, tip_text, name, attempt, chain=False):
    """BASE's docs/claims.md with the task's rows replaced, per (lane, task), by the lane tip's rows; (text, notes)."""
    groups, order = {}, []
    for _, line in cl.table_rows(tip_text):
        cells = cl.split_cells(line)
        if cells and len(cells) == 3 and row_is_task(cells, name, attempt, chain):
            key = (cells[0], cl.own_task(cells))
            if key not in groups:
                groups[key] = []
                order.append(key)
            groups[key].append(line)
    rows = {n for n, _ in cl.table_rows(base_text)}
    lines = base_text.split("\n")
    res, done, notes, last = [], set(), [], None
    for n, line in enumerate(lines, 1):
        if n in rows:
            cells = cl.split_cells(line)
            if cells and len(cells) == 3 and row_is_task(cells, name, attempt, chain):
                key = (cells[0], cl.own_task(cells))
                if key in groups:
                    if key not in done:
                        res += groups[key]
                        done.add(key)
                        last = len(res) - 1
                    continue
                notes.append(f"base row of the task kept (its lane tip has no row of {key[1]} in lane {key[0]}): {line[:120]}")
            res.append(line)
            last = len(res) - 1
        else:
            res.append(line)
    missing = [line for key in order if key not in done for line in groups[key]]
    if missing:
        if last is None:
            try:
                last = res.index(cl.HEADER) + 1
            except ValueError:
                raise Stop(1, f"{CLAIMS} at BASE has no claims table")
        res[last + 1:last + 1] = missing
        notes.append(f"{len(missing)} row(s) of the task added (BASE lacks them)")
    return "\n".join(res), notes


def ident_env(cwd):
    """Picks need a committer: a job clone may have no identity configured; fall back to a neutral one there only."""
    if run("config", "user.email", cwd=cwd, check=False).stdout.strip():
        return None
    return dict(os.environ, GIT_COMMITTER_NAME="tippick", GIT_COMMITTER_EMAIL="tippick@localhost",
                GIT_AUTHOR_NAME="tippick", GIT_AUTHOR_EMAIL="tippick@localhost")


def entry(cwd, revision, path):
    """`mode type oid` of PATH at REVISION, None when its tree does not hold it; GitRecordError when git cannot tell."""
    entries = gitrec.tree_entries(gitrec.git(cwd, "ls-tree", "-z", revision, "--", path))
    return " ".join(entries[0][:3]) if entries else None


def show(cwd, revision, path):
    r = run("show", f"{revision}:{path}", cwd=cwd, check=False)
    return r.stdout if r.returncode == 0 else None


def select(repo, args, name, attempt=None):
    base = rev(repo, args.base, "--base")
    lane = rev(repo, args.lane, "--lane")
    if args.range:
        if ".." not in args.range or "..." in args.range:
            raise Stop(2, f"--range {args.range!r} is not A..B")
        a, b = args.range.split("..", 1)
        a, tip = rev(repo, a, "range start"), rev(repo, b or args.lane, "range end")
    else:
        a, tip = out("merge-base", base, lane, cwd=repo), lane
    rng = out("rev-list", "--first-parent", "--no-merges", "--reverse", f"{a}..{tip}", cwd=repo).split()
    omit = {rev(repo, o, "--omit") for o in args.omit}
    pool = [rev(repo, c, "--commits") for c in args.commits] if args.commits else rng
    for o in omit - set(pool):
        raise Stop(2, f"--omit {o[:10]} is not among the commits")
    chosen, lines = [], []
    ident = f"m7-{name}{'(fixN)*' if args.chain else ''}{' r' + attempt if attempt else ''}"
    for c in pool:
        subject = out("log", "-1", "--format=%s", c, cwd=repo)
        if c in omit:
            why = "omit"
        elif args.commits or args.all_commits or names_task(subject, name, attempt, args.chain):
            why = "pick"
            chosen.append(c)
        elif args.by_claims and claimed_by_task(repo, c, subject, name, attempt, args.chain):
            why = "pick (names no task; every file is in the task's live claim row at its parent: --by-claims)"
            chosen.append(c)
        else:
            why = f"skip (subject does not name {ident})"
        lines.append(f"  {why}: {c[:10]} {subject[:110]}")
    return base, tip, a, chosen, lines


def claimed_by_task(repo, c, subject, name, attempt, chain):
    """--by-claims: commit C names no task (`m7-x` anywhere in SUBJECT) and every file it changes but docs/claims.md is covered by
    a LIVE row of the task (claimslint's patterns) in docs/claims.md at C's parent: an edit whose subject forgot the task name."""
    if cl.mentioned(subject):
        return False
    paths = [x for x in out("diff-tree", "--no-commit-id", "-r", "--no-renames", "--name-only", "--root", c, cwd=repo).split("\n")
             if x and x != CLAIMS]
    parent = show(repo, f"{c}^", CLAIMS) if run("rev-parse", "-q", "--verify", f"{c}^", cwd=repo, check=False).returncode == 0 \
        else None
    if not paths or parent is None:
        return False
    rows = []
    for _, line in cl.table_rows(parent):
        cells = cl.split_cells(line)
        if cells and len(cells) == 3 and row_is_task(cells, name, attempt, chain):
            rows.append((cells, cl.is_live(cells[2])))
    pats, spans = cl.live_patterns(rows)
    return bool(pats or spans) and all(cl.covers(pats, spans, x) for x in paths)


def pick_all(wt, chosen, env):
    stats = {"picked": 0, "empty": 0, "resolved": 0}
    for c in chosen:
        short = c[:10]
        r = run("cherry-pick", "-x", c, cwd=wt, check=False, env=env)
        if r.returncode == 0:
            stats["picked"] += 1
            say(f"picked {short}")
            continue
        in_pick = run("rev-parse", "-q", "--verify", "CHERRY_PICK_HEAD", cwd=wt, check=False).returncode == 0
        unmerged = out("diff", "--name-only", "--diff-filter=U", cwd=wt).split("\n")
        unmerged = [p for p in unmerged if p]
        if not unmerged:
            if run("diff", "--cached", "--quiet", cwd=wt, check=False).returncode == 0 and (in_pick or "empty" in r.stderr):
                if in_pick:
                    run("cherry-pick", "--skip", cwd=wt, env=env)
                stats["empty"] += 1
                say(f"skipped {short}: the pick is empty on this base")
                continue
            raise Stop(1, f"cherry-pick {short} failed: {(r.stderr or r.stdout).strip()[:400]}")
        for p in unmerged:
            if p == CLAIMS:
                run("checkout", "--ours", "--", p, cwd=wt)
                say(f"{short}: conflict in {CLAIMS}: took the base side's file (step c sets the task's rows)")
            else:
                if run("checkout", "--conflict=diff3", "--", p, cwd=wt, check=False).returncode:
                    raise Stop(1, f"cherry-pick {short}: conflict in {p} that is not a text conflict; stopped")
                try:
                    text = (Path(wt) / p).read_text(encoding="utf-8")
                except (OSError, UnicodeDecodeError):
                    text = None
                merged = append_merge(text) if text is not None else None
                if merged is None:
                    raise Stop(1, f"cherry-pick {short}: conflict in {p} is not an append on both sides; stopped")
                (Path(wt) / p).write_text(merged, encoding="utf-8")
                say(f"{short}: conflict in {p}: both sides only appended: kept the base side's lines, then the task's")
            run("add", "--", p, cwd=wt)
        stats["resolved"] += 1
        if run("diff", "--cached", "--quiet", cwd=wt, check=False).returncode == 0:
            run("cherry-pick", "--skip", cwd=wt, env=env)
            stats["empty"] += 1
            say(f"skipped {short}: empty after the resolution")
            continue
        run("cherry-pick", "--continue", cwd=wt, env=dict(env or os.environ, GIT_EDITOR="true"))
        stats["picked"] += 1
        say(f"picked {short} (resolved)")
    return stats


def cleanup(repo, wt, branch):
    if wt.exists():
        run("cherry-pick", "--abort", cwd=wt, check=False)
        run("worktree", "remove", "--force", str(wt), cwd=repo, check=False)
        shutil.rmtree(wt, ignore_errors=True)
    run("worktree", "prune", cwd=repo, check=False)
    run("branch", "-D", branch, cwd=repo, check=False)
    left = run("rev-parse", "-q", "--verify", f"refs/heads/{branch}", cwd=repo, check=False).returncode == 0
    say(f"removed the worktree and branch {branch}" + (" (THE BRANCH IS STILL THERE: delete it by hand)" if left else ""))


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("task")
    p.add_argument("--lane", required=True, help="the lane branch (or its tip commit); the lane tip is B of --range when given")
    p.add_argument("--range", help="A..B, the review range (default merge-base(BASE, LANE)..LANE)")
    p.add_argument("--base", help="default: the integration branch (tools/branches.py)")
    p.add_argument("--omit", nargs="+", default=[], metavar="SHA")
    sel = p.add_mutually_exclusive_group()
    sel.add_argument("--commits", nargs="+", default=[], metavar="SHA", help="pick exactly these, in this order")
    sel.add_argument("--all-commits", action="store_true", help="every first-parent no-merge commit of the range")
    p.add_argument("--chain", action="store_true",
                   help="also the task's fix rounds (m7-NAMEfix1, m7-NAMEfix1fix1, ...): the tip of a fix chain")
    p.add_argument("--by-claims", action="store_true",
                   help="also a commit naming no task whose every file is in the task's live claim row at its parent")
    p.add_argument("--allow-diff", nargs="+", default=[], metavar="PATH")
    p.add_argument("--branch", required=True)
    p.add_argument("--worktree", help="default ~/.cache/mml-tmp/tippick-NAME")
    p.add_argument("--keep-worktree", action="store_true")
    p.add_argument("--repo", default=".")
    args = p.parse_args(argv)
    repo = Path(args.repo).resolve()
    wt = Path(args.worktree).resolve() if args.worktree else \
        Path.home() / ".cache/mml-tmp" / f"tippick-{args.branch.replace('/', '-')}"
    created = False
    try:
        name, attempt = task_key(args.task)
        if args.base is None:
            try:
                args.base = integration_branch()
            except (OSError, ValueError) as e:
                raise Stop(2, f"no integration branch to use as --base: {e}")
        if run("check-ref-format", "--branch", args.branch, cwd=repo, check=False).returncode:
            raise Stop(2, f"--branch {args.branch!r} is not a branch name")
        base, tip, a, chosen, lines = select(repo, args, name, attempt)
        say(f"task m7-{name}{' r' + attempt if attempt else ''}{' (chain: with its fix rounds)' if args.chain else ''}; base {base[:10]}; lane tip {tip[:10]}; range {a[:10]}..{tip[:10]}")
        print("\n".join(lines), flush=True)
        if not chosen:
            raise Stop(2, "nothing to pick")
        if run("rev-parse", "-q", "--verify", f"refs/heads/{args.branch}", cwd=repo, check=False).returncode == 0:
            raise Stop(2, f"branch {args.branch} already exists; not touched")
        if wt.exists():
            raise Stop(2, f"worktree {wt} already exists; not touched")
        wt.parent.mkdir(parents=True, exist_ok=True)
        run("worktree", "add", "-q", "-b", args.branch, str(wt), base, cwd=repo)
        created = True
        env = ident_env(wt)
        stats = pick_all(wt, chosen, env)

        base_claims, tip_claims = show(repo, base, CLAIMS), show(repo, tip, CLAIMS)
        if base_claims is not None and tip_claims is not None:
            carried = carry_claims(repo, chosen, base_claims, name, attempt, args.chain)
            new, notes = claims_for_tip(carried, tip_claims, name, attempt, args.chain)
            for n in notes:
                say(f"claims: {n}")
            cur = (wt / CLAIMS).read_text(encoding="utf-8")
            if new != cur:
                (wt / CLAIMS).write_text(new, encoding="utf-8")
                run("add", "--", CLAIMS, cwd=wt)
                run("commit", "-q", "-m", f"[docs] claims: the tip's {CLAIMS} is the base's ({base[:10]}) with the m7-{name}{' chain' if args.chain else ''} "
                    f"rows at the lane tip's ({tip[:10]}) final state and picked changes to other rows (tools/orch/tippick.py)", cwd=wt, env=env)
                say(f"claims: committed {CLAIMS} with picked changes and the task's rows from the lane tip")
            else:
                say(f"claims: {CLAIMS} already includes picked changes and the task's rows from the lane tip")

        touched = set()
        for c in chosen:
            r = run("diff-tree", "-z", "--no-commit-id", "--name-only", "-r", "--no-renames", "--root", c, cwd=repo)
            touched |= {x for x in r.stdout.split("\0") if x}
        touched.discard(CLAIMS)
        head = out("rev-parse", "HEAD", cwd=wt)
        bad = []
        for path in sorted(touched):
            if entry(repo, head, path) == entry(repo, tip, path):
                continue
            if path in args.allow_diff:
                old, new = show(repo, base, path), show(repo, head, path)
                ins = inserts((old or "").splitlines(True), (new or "").splitlines(True)) if new is not None else None
                if ins is not None:
                    say(f"allowed diff {path}: differs from the lane tip; vs base it is additions only "
                        f"(+{sum(len(v) for v in ins.values())} lines, nothing removed)")
                    continue
                say(f"allowed diff {path} is NOT additions only vs base")
            bad.append(path)
            print(f"DIFF {path}", flush=True)
        if bad:
            print(out("diff", "--stat", tip, head, "--", *bad, cwd=repo), flush=True)
            raise Stop(1, f"{len(bad)} file(s) the task touches differ from the lane tip {tip[:10]}")
        say(f"identical to the lane tip: {len(touched)} file(s) the task touches (docs/claims.md apart)")
        if not args.keep_worktree:
            run("worktree", "remove", "--force", str(wt), cwd=repo, check=False)
        say(f"OK branch {args.branch} at {head} ({stats['picked']} picked, {stats['empty']} empty skipped, "
            f"{stats['resolved']} resolved)")
        tid = f"mml-m7-{name}-r{attempt}" if attempt else f"mml-m7-{name}-rN"
        print(f"suggestion (NOT run; check the tip first): servbot tip add --lane {args.lane} --rev {head} --task {tid} "
              f"--title '...' --test", flush=True)
        return 0
    except Stop as e:
        say(f"STOP: {e}")
        if created:
            cleanup(repo, wt, args.branch)
        return e.code
    except BaseException:
        if created:
            cleanup(repo, wt, args.branch)
        raise


if __name__ == "__main__":
    sys.exit(main())
