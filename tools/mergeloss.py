#!/usr/bin/env python3
"""Lines a merge dropped (m7-mergeguard20a): what a parent added and the merge's result does not have, unless a reason is written down.

    .venv/bin/python tools/mergeloss.py --range BASE..TIP [--integration SHA] [--table] [--root DIR]
    .venv/bin/python tools/mergeloss.py --commit REV [--table] [--root DIR]

Why: merge 8934d0bccb (2026-12-22) took one side whole in five conflicted files; an approved feature's wiring went away together with its
test rows, so every quick check stayed green.

Read: each merge commit of BASE..TIP (`--commit`: REV alone, when it is a merge). Merges in BASE are not read, nor, with `--integration
SHA` (the newest integration commit the range merged in: rangebase.integration_parent), those SHA already holds; they are counted.
The merge is made again (`git merge-tree`). Each path where the result differs from that, or that conflicted, is compared by line
counts: a line is LOST when a parent has more copies of it than the merge base and the result lacks them. Whitespace is ignored; a line
moved inside the file, or into another file the resolution changed, is not lost; copies the other parent took out are not asked for.
A lost line is still listed when the other parent has it in another form (both changed it). Not a finding, only counted:
  superseded  the other parent's own commits since the merge base had the very line and took it out again (a later version of it)
  combined    both parents changed the line and the resolution wrote a new one (in neither parent) that holds all this parent put in and
              nothing it took out; or that differs from this parent's line in plain numbers alone (a count made again); or the
              resolution wrapped or mixed the lines anew and the file has every word this parent's line put in, as often as both
              parents' changes together ask for
  reworded    both parents changed a comment line (`#`, `//`, `/*` or `*` and a space; not in a .md file) and the resolution wrote a new
              comment line that is at least ALIKE the same, sign for sign and word for word
  signs only  the line holds no letter or digit
Also findings: a file, a file's deletion, a binary file, a submodule or a file mode a parent changed and the result does not have.
docs/claims.md is left out (tools/claimslint.py owns it).

A loss that is meant needs its reason in a commit message, one line per file, at the line's start:
  in the merge's own message             Merge-dropped: PATH: why
  in any later commit (an empty one is fine)   Merge-dropped: MERGE_SHA PATH: why
A reason for a file without a loss, for a commit that is no merge, without words, or in another form is itself a finding.

GAP (never clean): a merge with more than two parents, no common base, an unreadable object, a git child that fails or times out.
Exit: 0 clean, 1 findings, 2 usage, 3 a GAP. `--table` also prints one row per file and parent, explained and superseded ones too.
"""
import argparse
from collections import Counter
from difflib import SequenceMatcher
import re
import subprocess
import sys
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gitrec  # noqa: E402

LEFT_OUT = {"docs/claims.md"}
SHOW = 4                # lines quoted per finding
TIMEOUT = 300           # seconds, per git child
# git's own settings, whatever the user's or the host's configuration says: the remade merge must be the same everywhere
SETTINGS = ("-c", "merge.renames=true", "-c", "merge.directoryRenames=conflict", "-c", "merge.conflictStyle=merge",
            "-c", "merge.renameLimit=0", "-c", "core.quotePath=false")
REASON_START = re.compile(r"merge-dropped\b", re.I)
REASON = re.compile(r"Merge-dropped: (?:([0-9a-f]{7,64}) )?(\S(?:.*?\S)?): (.*\S)\s*")
WORD = re.compile(rb"[0-9A-Za-z\x80-\xff]")
TOKEN = re.compile(rb"[0-9A-Za-z_\x80-\xff]+|[^\s0-9A-Za-z_\x80-\xff]")     # a word, or one sign
WORDS = re.compile(rb"[0-9A-Za-z_\x80-\xff]+")
NUMBER = re.compile(rb"(?<![0-9A-Za-z_.\x80-\xff])[0-9]+(?![0-9A-Za-z_\x80-\xff])")
COMMENT = re.compile(rb"(?:#|//|/\*+|\*)\s")
ALIKE = 0.8             # of a comment's words and signs, in order
NEAR = 5                # result lines on each side of a line the resolution wrote
WINDOW = 3              # a combined line may be wrapped anew: up to this many result lines in a row are read as one


class Gap(Exception):
    """Something that could not be read: never clean."""


class Loss(NamedTuple):
    path: str
    parent: int             # 1 or 2
    what: str               # "" for lines, else the finding in words
    lines: tuple            # the lost lines, as the parent has them
    superseded: int
    combined: int
    signs: int


class Reason(NamedTuple):
    commit: str             # the commit whose message holds it
    merge: str
    path: str
    why: str


def git(root, *args, codes=(0,)):
    """(exit status, stdout bytes) of one git child; a status outside CODES is a Gap."""
    what = "git " + " ".join(args[:4])
    try:
        r = subprocess.run(["git", *SETTINGS, *args], cwd=root, stdin=subprocess.DEVNULL, capture_output=True, timeout=TIMEOUT)
    except (OSError, subprocess.SubprocessError) as e:
        raise Gap(f"{what}: {type(e).__name__}: {e}") from e
    if r.returncode not in codes:
        raise Gap(f"{what} exited {r.returncode}: {r.stderr.decode('utf-8', 'replace').strip()[:200]}")
    return r.returncode, r.stdout


def commit_id(root, rev):
    out = git(root, "rev-parse", "--verify", "--quiet", "--end-of-options", f"{rev}^{{commit}}", codes=(0, 1))[1].decode().strip()
    if not gitrec.SHA_RE.fullmatch(out):
        raise Gap(f"{rev}: not a commit here")
    return out


def commits(root, *what):
    """[(sha, [parents], message)], oldest first."""
    out = git(root, "log", "-z", "--topo-order", "--reverse", "--format=%H%x00%P%x00%B", *what)[1]
    return [(sha, parents.split(), body) for sha, parents, body in gitrec.log_records(out, 3)]


def tree(root, rev, paths):
    """{path: TreeEntry} of PATHS in REV."""
    if not paths:
        return {}
    out = git(root, "--literal-pathspecs", "ls-tree", "-r", "-z", "--full-tree", rev, "--", *sorted(paths))[1]
    return {e.path: e for e in gitrec.tree_entries(out) if e.path in paths}


def remade(root, one, two):
    """(tree of the merge made again, its conflicted paths)."""
    out = git(root, "merge-tree", "--write-tree", "--name-only", "--no-messages", "-z", one, two, codes=(0, 1))[1]
    if not out.endswith(b"\0"):
        raise Gap("git merge-tree: output cut off")
    oid, *names = out.decode("utf-8", "surrogateescape")[:-1].split("\0")
    if not gitrec.SHA_RE.fullmatch(oid):
        raise Gap(f"git merge-tree: no tree id: {oid[:80]!r}")
    return oid, {n for n in names if n}


class File:
    """One path in one revision."""

    def __init__(self, root, entry):
        self.entry, self.oid, self.mode = entry, entry and entry.oid, entry and entry.mode
        self.data = b""
        if entry and entry.kind == "blob":
            self.data = git(root, "cat-file", "blob", entry.oid)[1]
        self.opaque = bool(entry) and (entry.kind != "blob" or b"\0" in self.data)     # a submodule or a binary file
        self.text = {}                                          # key: the line as written
        self.order = []                                         # the keys, top to bottom
        self.count = Counter()
        if not self.opaque:
            for line in self.data.split(b"\n"):
                key = b"".join(line.split())
                if key:
                    self.count[key] += 1
                    self.order.append(key)
                    self.text.setdefault(key, line.strip())


def old_names(root, base, side):
    """{new path: old path} of the files SIDE renamed since BASE."""
    out = git(root, "diff-tree", "-r", "-z", "-M", "--name-status", "--diff-filter=R", base, side)[1]
    return {c.new: c.old for c in gitrec.name_status(out)}


def taken_out(root, bases, other, path):
    """The lines OTHER's own commits since the merge base deleted in PATH."""
    out = git(root, "--literal-pathspecs", "log", "--no-merges", "--no-renames", "--no-ext-diff", "--no-textconv", "--no-color",
              "--format=", "-p", "-U0", other, *(f"^{b}" for b in bases), "--", path)[1]
    gone, body = set(), False
    for line in out.split(b"\n"):
        if line.startswith(b"diff --git "):
            body = False                                        # the header's own `--- a/PATH` is no deleted line
        elif line.startswith(b"@@"):
            body = True
        elif body and line.startswith(b"-"):
            gone.add(b"".join(line[1:].split()))
    return gone


def combined_lines(lost, mine, other, now, was):
    """The keys of LOST the resolution combined with the other parent's change: a line of the result that is in neither parent nor a base
    (so written by hand, never a side taken whole) holds everything MINE put into the line and nothing it took out."""
    known = [mine.count, other.count, *((w or File(None, None)).count for w in was)]
    new = [not any(k in c for c in known) for k in now.order]
    if not any(new):
        return set()
    windows, figures = [], set()
    for i, k in enumerate(now.order):
        if new[i]:
            figures.add(NUMBER.sub(b"0", now.text[k]))
        run = []
        for j in range(i, min(i + WINDOW, len(now.order))):
            if now.order[j] in mine.count:
                break
            run += TOKEN.findall(now.text[now.order[j]])
            if any(new[i:j + 1]):
                windows.append(Counter(run))
    before = [[Counter(TOKEN.findall(w.text[k])) for k in w.count if k not in mine.count] if w else [] for w in was]
    got = set()
    for key in lost:
        line = Counter(TOKEN.findall(mine.text[key]))
        size = line.total()
        plain = NUMBER.sub(b"0", mine.text[key])
        if plain in figures:                                    # (a lost line itself is never a line the resolution wrote)
            got.add(key)
            continue
        for olds in before:                                     # every merge base must agree
            old = max(olds, key=lambda o: (o & line).total(), default=Counter())
            if 2 * (old & line).total() < size:
                old = Counter()                                 # a line of its own, not a changed one
            put, took = line - old, Counter({t: c for t, c in (old - line).items() if WORD.search(t)})
            if not (put or took) or not any(put <= w and 2 * (w & line).total() >= size and all(w[t] <= line[t] for t in took)
                                            and (old or 2 * size >= w.total()) for w in windows):
                break
        else:
            got.add(key)
    return got


def words_of(lines):
    return Counter(w for text, c in lines for w in WORDS.findall(text) for _ in range(c))


def kept_words(lost, mine, other, now, was):
    """The keys of LOST whose words are all accounted for in the whole file: the result has every word the line put in as often as both
    parents' changes together ask for, no word it took out more often than that, and the words put in stand together, NEAR lines or fewer
    from a line the resolution wrote. A side taken whole writes no line, so it never passes."""
    known = [mine.count, other.count, *((w or File(None, None)).count for w in was)]
    row = [set(WORDS.findall(now.text[k])) for k in now.order]
    near = [set().union(*row[max(0, i - NEAR):i + NEAR + 1]) for i, k in enumerate(now.order) if not any(k in c for c in known)]
    have, sides = words_of([(now.data, 1)]), words_of([(mine.data, 1), (other.data, 1)])
    got = set(lost)
    for w in was:                                               # every merge base must agree
        w = w or File(None, None)
        both = (mine.count - w.count) & (other.count - w.count)     # the same line added by both parents is asked for once
        asked = Counter(sides)
        asked.subtract(words_of([(w.data, 1)]) + words_of([(mine.text[k], c) for k, c in both.items()]))
        gone = [Counter(WORDS.findall(w.text[k])) for k in w.count if k not in mine.count]
        for key in list(got):
            line = Counter(WORDS.findall(mine.text[key]))
            old = max(gone, key=lambda o: (o & line).total(), default=Counter())
            if 2 * (old & line).total() < line.total():
                old = Counter()                                 # a line of its own, not a changed one
            put = {t for t in line - old if not t.isdigit()}
            if not put or not any(put <= words for words in near) or any(have[t] < asked[t] for t in put) or any(have[t] > asked[t] for t in old - line):
                got.discard(key)
    return got


def reworded_comments(lost, mine, other, now, was, path):
    """The keys of LOST that are comments the resolution wrote anew: a comment does nothing, so nearly the same words are enough."""
    if path.endswith(".md"):                                    # there `# ` and `* ` start headings and lists
        return set()
    known = [mine.count, other.count, *((w or File(None, None)).count for w in was)]
    new = [TOKEN.findall(now.text[k]) for k in now.order if COMMENT.match(now.text[k]) and not any(k in c for c in known)]
    alike = lambda key: any(SequenceMatcher(None, TOKEN.findall(mine.text[key]), line, autojunk=False).ratio() >= ALIKE for line in new)  # noqa: E731
    return {key for key in lost if COMMENT.match(mine.text[key]) and alike(key)}


def merge_losses(root, sha, parents):
    """[Loss] of one merge commit."""
    if len(parents) != 2:
        raise Gap(f"{len(parents)} parents (an octopus merge): not read; merge the branches one at a time")
    bases = git(root, "merge-base", "--all", *parents, codes=(0, 1))[1].decode().split()
    if not bases:
        raise Gap("its parents have no common commit: what each added cannot be told")
    again, conflicted = remade(root, *parents)
    differ = gitrec.name_status(git(root, "diff-tree", "-r", "-z", "--no-renames", "--name-status", again, sha)[1])
    paths = (conflicted | {p for c in differ for p in (c.old, c.new) if p}) - LEFT_OUT
    if not paths:
        return []
    renamed = [[old_names(root, b, p) for b in bases] for p in parents]
    # each side's file under the other side's or the base's name is needed too when it was renamed
    also = {old for side in renamed for names in side for new, old in names.items() if new in paths}
    moved_to = {}                                               # an old name: where the result has the file now
    for b in bases:
        for new, old in old_names(root, b, sha).items():
            moved_to[old] = new
    every = paths | also | {moved_to[p] for p in paths | also if p in moved_to}
    read = lambda rev: {p: File(root, e) for p, e in tree(root, rev, every).items()}  # noqa: E731
    result, side, base = read(sha), [read(p) for p in parents], [read(b) for b in bases]
    before, none = read(again), File(root, None)
    # what the resolution put into each file beyond the remade merge: where a line moved to another file is looked for
    extra = {p: result[p].count - before.get(p, none).count for p in every if p in result}
    out = []
    for path in sorted(paths):
        for n in (0, 1):
            mine, theirs = side[n].get(path), side[1 - n]
            olds = [names.get(path, path) for names in renamed[n]]
            if mine is None:                                    # the other parent renamed it to this path: mine has the old name
                for names in renamed[1 - n]:
                    if path in names and names[path] not in paths and names[path] in side[n]:
                        mine, olds = side[n][names[path]], [names[path]] * len(base)
                        break
            was = [b.get(old) for b, old in zip(base, olds)]
            now = result.get(path) or next((result[moved_to[o]] for o in [path, *olds] if moved_to.get(o) in result), None)
            if mine is None:
                gone = any(was) and not any(path in names.values() for names in renamed[n])
                if gone and path in result:
                    out.append(Loss(path, n + 1, "deleted the file, the result has it", (), 0, 0, 0))
                continue
            changed = [w is None or (w.oid, w.mode) != (mine.oid, mine.mode) for w in was]
            if not any(changed):
                continue
            if now is None:
                now = none
                if mine.opaque or not mine.count:
                    out.append(Loss(path, n + 1, "added or changed the file, the result does not have it", (), 0, 0, 0))
                    continue
            elif any(w is not None and w.mode != mine.mode for w in was) and now.mode != mine.mode:
                out.append(Loss(path, n + 1, f"set mode {mine.mode}, the result has {now.mode}", (), 0, 0, 0))
            if mine.opaque or now.opaque:
                if now.oid != mine.oid and any(w is None or w.oid != mine.oid for w in was):
                    kind = "the submodule" if mine.entry.kind == "commit" else "a binary file"
                    out.append(Loss(path, n + 1, f"changed {kind}, the result has another version", (), 0, 0, 0))
                continue
            other = next((theirs[o] for o in [path, *olds] if o in theirs), none)
            lost = Counter()
            for key, have in mine.count.items():
                # with several merge bases (a criss-cross merge) the one that asks for most decides
                for w in was:
                    old = (w or none).count[key]
                    want = have - max(0, old - other.count[key])
                    lost[key] = max(lost[key], min(have - old, want - now.count[key]))
            lost = +lost
            for q, more in extra.items():
                if q != path and result[q] is not now:
                    lost -= more
            if not lost:
                continue
            signs = sum(c for k, c in lost.items() if not WORD.search(k))
            lost = Counter({k: c for k, c in lost.items() if WORD.search(k)})
            gone = taken_out(root, bases, parents[1 - n], path) if lost else set()
            superseded = sum(c for k, c in lost.items() if k in gone)
            lost = Counter({k: c for k, c in lost.items() if k not in gone})
            joined = set()
            if lost:
                joined = combined_lines(lost, mine, other, now, was) | kept_words(lost, mine, other, now, was)
                joined |= reworded_comments(lost, mine, other, now, was, path)
            combined = sum(lost[k] for k in joined)
            left = tuple(mine.text[k].decode("utf-8", "replace") for k, c in lost.items() if k not in joined for _ in range(c))
            out.append(Loss(path, n + 1, "", left, superseded, combined, signs))
    return out


def reasons(root, sha, parents, body):
    """([Reason], [finding]) of one commit's message."""
    found, bad = [], []
    for line in body.split("\n"):
        if not REASON_START.match(line):
            continue
        m = REASON.fullmatch(line)
        if not m or len(re.findall(r"\w+", m[3])) < 2:
            bad.append(f"{sha[:10]}: unreadable reason {line[:120]!r}: want `Merge-dropped: [MERGE_SHA ]PATH: why`, why in words")
            continue
        target = sha
        if m[1]:
            code, out = git(root, "rev-parse", "--verify", "--quiet", "--end-of-options", f"{m[1]}^{{commit}}", codes=(0, 1, 128))
            target = out.decode().strip()
            if code or not gitrec.is_ancestor(root, target, sha):
                bad.append(f"{sha[:10]}: reason for {m[2]}: {m[1]} is no commit before it")
                continue
        elif len(parents) < 2:
            bad.append(f"{sha[:10]}: reason for {m[2]}: this commit is no merge: name the merge (`Merge-dropped: MERGE_SHA PATH: why`)")
            continue
        found.append(Reason(sha, target, m[2], m[3]))
    return found, bad


def check(root, rows, table=False, out=print):
    """(findings, gaps) of the commits ROWS, printed as they are found."""
    findings = gaps = 0
    why, losses = [], {}

    def gap(text):
        nonlocal gaps
        gaps += 1
        out(f"mergeloss: GAP: {text}")

    def finding(text):
        nonlocal findings
        findings += 1
        out(f"mergeloss: {text}")

    def read(sha, parents):
        try:
            losses[sha] = merge_losses(root, sha, parents)
        except (Gap, gitrec.GitRecordError) as e:
            losses[sha] = None
            gap(f"{sha[:10]}: {e}")

    for sha, parents, body in rows:
        if len(parents) > 1:
            read(sha, parents)
        try:
            good, bad = reasons(root, sha, parents, body)
        except (Gap, gitrec.GitRecordError) as e:
            gap(f"{sha[:10]}: its reasons: {e}")
            continue
        why += good
        for text in bad:
            finding(text)
    wanted = set(losses)
    for r in why:
        if r.merge in losses:
            continue
        try:                                                    # a reason written later, for a merge the range's base holds
            (_sha, parents, _body), = commits(root, "--no-walk", r.merge)
        except (Gap, gitrec.GitRecordError) as e:
            losses[r.merge] = None
            gap(f"{r.merge[:10]}: {e}")
            continue
        if len(parents) > 1:
            read(r.merge, parents)
        else:
            losses[r.merge] = []
    given = {(r.merge, r.path): r.why for r in why}
    meant = 0
    for sha in losses:
        for x in losses[sha] or []:
            if sha not in wanted:
                continue
            reason = given.get((sha, x.path))
            real = bool(x.what or x.lines)
            text = f"{sha[:10]} {x.path}: parent {x.parent} " + (x.what or f"added {len(x.lines)} line(s) the result does not have")
            if table:
                state = "explained" if real and reason else "LOST" if real else "counted"
                out(f"| {sha[:10]} | {x.path} | {x.parent} | {x.what or len(x.lines)} | {x.superseded} | {x.combined} | {x.signs} | {state} |")
            if not real:
                continue
            if reason:
                meant += 1
                continue
            finding(text)
            for line in x.lines[:SHOW]:
                out(f"    {line[:150]}")
    for r in why:
        if losses[r.merge] is not None and not any(x.path == r.path and (x.what or x.lines) for x in losses[r.merge]):
            finding(f"{r.commit[:10]}: reason for {r.path}: merge {r.merge[:10]} lost nothing there")
    out(f"mergeloss: {len(wanted)} merge(s) read, {findings} finding(s), {meant} explained, {gaps} GAP(s)")
    if findings:
        out("mergeloss: put the lines back, or say why they went: `Merge-dropped: MERGE_SHA PATH: why` in a later commit's message")
    return findings, gaps


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    what = ap.add_mutually_exclusive_group(required=True)
    what.add_argument("--range", metavar="BASE..TIP")
    what.add_argument("--commit", metavar="REV")
    ap.add_argument("--integration", metavar="SHA", help="leave out what this commit already holds (the integration side the range merged in)")
    ap.add_argument("--table", action="store_true", help="one row per file and parent: merge, file, parent, lost, superseded, combined, signs only, state")
    ap.add_argument("--root", default=".")
    a = ap.parse_args(argv)
    if a.range and not re.fullmatch(r"[^.\s](?:(?!\.\.)\S)*\.\.(?!\.)(?:(?!\.\.)\S)*[^.\s]", a.range):
        ap.error("--range wants BASE..TIP")
    if a.commit and a.integration:
        ap.error("--integration belongs to --range")
    try:
        if a.commit:
            rows = commits(a.root, "--no-walk", commit_id(a.root, a.commit))
        else:
            base, tip = (commit_id(a.root, r) for r in a.range.split(".."))
            if not gitrec.is_ancestor(a.root, base, tip):
                raise Gap(f"{base[:10]} is no ancestor of {tip[:10]}")
            rows = commits(a.root, tip, f"^{base}")
            if a.integration:
                side = commit_id(a.root, a.integration)
                if not gitrec.is_ancestor(a.root, side, tip):
                    raise Gap(f"--integration {side[:10]} is not in {tip[:10]}")
                mine = commits(a.root, tip, f"^{base}", f"^{side}")
                merges = lambda some: sum(len(p) > 1 for _s, p, _b in some)  # noqa: E731
                print(f"mergeloss: {merges(rows) - merges(mine)} merge(s) came in with the integration branch at {side[:10]}: not read here")
                rows = mine
        if a.table:
            print("| merge | file | parent | lost | superseded | combined | signs only | state |\n|---|---|---|---|---|---|---|---|")
        findings, gaps = check(a.root, rows, a.table)
    except (Gap, gitrec.GitRecordError) as e:
        print(f"mergeloss: GAP: {e}")
        return 3
    return 3 if gaps else 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
