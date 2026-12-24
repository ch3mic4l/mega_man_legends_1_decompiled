#!/usr/bin/env python3
"""Lines a merge dropped (m7-mergeguard20a): what a parent added and the merge's result does not have, unless a reason is written down.

    .venv/bin/python tools/mergeloss.py --range BASE..TIP [--integration SHA] [--table] [--root DIR]
    .venv/bin/python tools/mergeloss.py --commit REV [--table] [--root DIR]

With `MML_GATE_RESULT=mergeloss`, surplus reasons alone give WARN on fd 3 and exit 0, while lost lines and gaps still fail.
Why: merge 8934d0bccb (2026-12-22) took one side whole in five conflicted files; an approved feature's wiring went away together with its
test rows, so every quick check stayed green.

Read: each merge commit of BASE..TIP (`--commit`: REV alone, when it is a merge). Merges in BASE are not read, nor, with `--integration
SHA` (the newest integration commit the range merged in: rangebase.integration_parent), those SHA already holds; they are counted.
The merge is made again (`git merge-tree`); each path where the result differs from that, or that conflicted, is compared by line counts.
A line a parent added (it has more copies than the merge base) is KEPT only when (m7-mergeguard20afix1)
  (a) the result's same file, or the file it was renamed to, has the same line as often (spaces at the ends and runs of spaces aside), or
  (b) both parents changed the same line of the base, that line is a plain list of file names or of imported names, both only added to it,
      and the result's line has every element of both, unchanged and in each one's order, and is otherwise the same (`plain_list`).
      All four lines stand outside a comment or text block, each in its own version of the file; one that cannot be told counts as inside
      (so does every line of a C file in which a line ends in `/` or `*` and a backslash: a comment mark may be split there).
Every other one is LOST: a finding, whatever the result has instead (another number, sign, order or wrapping, a comment, another file).
A line both parents added is asked for as often as git's own merge has it; within one conflict, as often as one parent has it there.
Also findings: a file, a file's deletion or new name, a binary file, a submodule or a file mode a parent changed and the result does not have.

Notes (printed, no finding: rule (a) holds, and a reader decides):
  another place   the line is in the file, but in another function (C, Python) or under another heading (.md) than the parent put it
  its own lines   lines the resolution wrote that neither parent has: an `if (0)`, `#if 0` or `/*` around a kept line shows here
  taken out       lines a parent took out and the result has again
  one conflict    lines both parents added within one conflict that the result has less often than both together
  both have it    lines (or a whole file) of the base that both parents still have and the result does not
Left out: docs/claims.md (tools/claimslint.py owns it) and blank lines.
Not seen, for the line is there: lines in another order within a function; a line with another indentation (Python: another block); a line
under an `if` or `#if` a parent already has; another place in a file that is no C, Python or .md; two Python classes' methods of one name.

A loss that is meant needs its reason in a commit message, at the line's start:
  in the merge's own message                   Merge-dropped: PATH: why
  in any later commit (an empty one is fine)   Merge-dropped: MERGE_SHA PATH: why
  for a group of the file's lines only         Merge-dropped: [MERGE_SHA ]PATH /REGEX/: why    (searched for in the line, spaces as in (a))
Each reason is printed with the number of lines it closed. One that closes nothing, is for a commit that is no merge, is without words, or
is in another form is itself a finding.

GAP (never clean): a merge with more than two parents, no common base, an unreadable object, a git child that fails or times out.
Exit: 0 clean, 1 findings, 2 usage, 3 a GAP. `--table` also prints one row per file and parent, explained ones too, and every
lost line instead of the first few.
"""
import argparse
from collections import Counter
import io
import os
import re
import subprocess
import sys
import tokenize
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gitrec  # noqa: E402

LEFT_OUT = {"docs/claims.md"}
SHOW = 4                # lines quoted per finding or note
TIMEOUT = 300           # seconds, per git child
# git's own settings, whatever the user's or the host's configuration says: the remade merge must be the same everywhere
SETTINGS = ("-c", "merge.renames=true", "-c", "merge.directoryRenames=conflict", "-c", "merge.conflictStyle=diff3",
            "-c", "merge.renameLimit=0", "-c", "core.quotePath=false")
REASON_START = re.compile(r"merge-dropped\b", re.I)
REASON = re.compile(r"Merge-dropped: (?:([0-9a-f]{7,64}) )?(\S(?:.*?\S)?)(?: /(.+?)/)?: (.*\S)\s*")
# rule (b): what an element of a plain list is. A name counts by its ending, so `p.x` or `a / b` is none.
NAME = rb"[\w.][\w./+-]*\.(?:c|h|cpp|hpp|inc|s|o|a|ld|py|sh|ps1|lua|mk|md|txt|yaml|yml|json|tsv|csv|vert|frag|comp|glsl)"
QUOTED = rb"(?:\"" + NAME + rb"\"|'" + NAME + rb"')"
CELL = rb"(?:`" + NAME + rb"`|" + NAME + rb")"
LISTS = ((re.compile(rb"([\[{]? ?)(" + QUOTED + rb"(?: ?, ?" + QUOTED + rb")*)( ?,? ?[\]}]? ?[,;]?)"), re.compile(rb" ?, ?")),
         (re.compile(rb"()(" + NAME + rb"(?: " + NAME + rb")*)((?: \\)?)"), re.compile(rb" ")),
         (re.compile(rb"(\| ?)(" + CELL + rb"(?: ?\| ?" + CELL + rb")*)( ?\|)"), re.compile(rb" ?\| ?")))
IMPORTS = (re.compile(rb"((?:from [\w.]+ )?import )([\w.]+(?: ?, ?[\w.]+)*)()"), re.compile(rb" ?, ?"))
C_FILES = (".c", ".h", ".cpp", ".hpp", ".inc", ".vert", ".frag", ".comp", ".glsl")
MARKED = (*C_FILES, ".md", ".s", ".ld", ".mk", ".txt", ".tsv", ".csv", ".json")     # with Makefile: in_comment knows their comment marks
SPLIT = re.compile(rb"[/*]\\[^\S\n]*\n")      # C joins the two lines first: `/`, backslash, line end, `*` opens a comment


class Gap(Exception):
    """Something that could not be read: never clean."""


class Loss(NamedTuple):
    path: str
    parent: str             # "parent 1", "parent 2" or "both parents"
    what: str               # "" for lines, else the finding in words
    lines: tuple = ()       # the lost lines, as the parent has them
    superseded: int = 0     # how many of them the other parent's own commits had and took out again: a hint for the reason, no more
    listed: int = 0         # lines rule (b) kept
    notes: tuple = ()       # ((text, lines), ...)


class Reason(NamedTuple):
    commit: str             # the commit whose message holds it
    merge: str
    path: str
    pattern: object         # a compiled pattern, or None: the whole file
    why: str

    def __str__(self):
        return self.path + (f" /{self.pattern.pattern}/" if self.pattern else "")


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
        self.count = Counter()                                  # {line, spaces as in rule (a): copies}
        self.rows = []                                          # [(that line, the line as written)], blank ones left out
        if not self.opaque:
            self.rows = [(b" ".join(line.split()), line) for line in self.data.split(b"\n") if line.strip()]
            self.count.update(key for key, _line in self.rows)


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
            gone.add(b" ".join(line[1:].split()))
    return gone


class Conflicts:
    """The conflicts git wrote into FILE, the merge made again: `parts` = [(ours, base, theirs)], each a list of lines; `least`: how often
    git's own merge has a line, within a conflict as often as the parent that has it more often there; None: the marks cannot be told."""

    def __init__(self, file, one, two):
        self.parts, self.least = [], Counter()
        marks = (b"<<<<<<< " + one.encode(), b"||||||| ", b"=======", b">>>>>>> " + two.encode())
        part = None                                             # None: outside; else the lists begun so far
        for key, _line in file.rows if file else ():
            if key.startswith(marks[0]):
                if part is not None:
                    break
                part = [[]]
            elif part is None:
                self.least[key] += 1
            elif key.startswith(marks[1]):
                if len(part) != 1:
                    break
                part.append([])
            elif key == marks[2] and len(part) > 1:
                if len(part) != 2:
                    break
                part.append([])
            elif key.startswith(marks[3]):
                if len(part) != 3:
                    break
                self.parts.append(tuple(part))
                self.least += Counter(part[0]) | Counter(part[2])
                part = None
            else:
                part[-1].append(key)
        else:
            if part is None:
                return
        self.parts, self.least = [], None


def plain_list(key, path):
    """(form, elements) when the line is a plain list (rule (b)), else None. FORM is all that is no element."""
    for i, (line, comma) in enumerate((*LISTS, IMPORTS) if path.endswith(".py") else LISTS):
        m = line.fullmatch(key)
        if m:
            names = comma.split(m[2])
            return ((i, m[1].strip(), m[3].replace(b" ", b"")), names) if len(set(names)) == len(names) else None
    return None


def in_order(some, all_):
    rest = iter(all_)
    return all(x in rest for x in some)


def in_comment(file, key):
    """True when a line KEY of FILE stands in a comment or a text block, or when that cannot be told: no such line, a kind of file whose
    marks are not known here, Python that cannot be read, a C file with a comment mark a backslash may split over two lines (anywhere in it)."""
    path = file.entry.path if file.entry else ""
    lines = file.data.split(b"\n")
    at = [i for i, line in enumerate(lines) if b" ".join(line.split()) == key]
    if not at:
        return True
    if path.endswith(".py"):
        text = set()                                            # the lines that begin within a string
        try:
            for t in tokenize.tokenize(io.BytesIO(file.data).readline):
                if t.type == tokenize.STRING or tokenize.tok_name[t.type].endswith("STRING_MIDDLE"):
                    text.update(range(t.start[0], t.end[0]))
        except (tokenize.TokenError, SyntaxError, ValueError):
            return True
        return any(i in text for i in at)
    if not path.endswith(MARKED) and path.rsplit("/", 1)[-1] != "Makefile":
        return True
    if path.endswith(C_FILES) and SPLIT.search(file.data):
        return True
    for i in at:
        before = b"\n".join(lines[:i])
        if any(a in re.sub(re.escape(a) + b".*?" + re.escape(b), b"", before, flags=re.S) for a, b in ((b"/*", b"*/"), (b"<!--", b"-->"))):
            return True
        if path.endswith(C_FILES) and re.search(rb'R"[^ ()\\]*\(', before):     # a raw string: its end is not looked for
            return True
        while i and lines[i - 1].rstrip().endswith(b"\\"):       # a line comment runs on after a backslash
            i -= 1
            if (b"//" if path.endswith(C_FILES) else b"#") in lines[i]:
                return True
    return False


def kept_list(key, n, path, parts, mine, other, now, was):
    """True when rule (b) keeps KEY, a line parent N (0 or 1) added."""
    one = plain_list(key, path)
    if not one or mine.count[key] != 1:
        return False
    for part in parts:
        if key not in part[2 * n]:
            continue
        for old, theirs in ((o, t) for o in part[1] for t in part[2 - 2 * n]):
            base, two = plain_list(old, path), plain_list(theirs, path)
            if not base or not two or not base[0] == one[0] == two[0] or old in (key, theirs) or key == theirs:
                continue
            if not (in_order(base[1], one[1]) and in_order(base[1], two[1])):
                continue                                        # a side took an element out or moved one
            bases = [w for w in was if w and w.count[old]]
            if not bases or any(in_comment(w, old) for w in bases) or in_comment(mine, key) or in_comment(other, theirs):
                continue
            for new, copies in now.count.items():
                got = plain_list(new, path)
                # the result's line: there once, and no line that the base, or a parent in another place, has
                if (got and copies == 1 and got[0] == one[0] and set(got[1]) == {*one[1], *two[1]} and in_order(one[1], got[1])
                        and in_order(two[1], got[1]) and not any(w and w.count[new] for w in was)
                        and mine.count[new] == 0 and other.count[new] == now.count[theirs] == (new == theirs)
                        and not in_comment(now, new)):
                    return True
    return False


def places(file, path):
    """Counter of (function or heading, line): where each line stands. Empty for a file of another kind."""
    got, place = Counter(), b""
    for key, line in file.rows:
        if path.endswith(".md"):
            if re.match(rb"#+ ", line):
                place = key
        elif path.endswith(".py"):
            m = re.match(rb"\s*(?:async )?(?:def|class) (\w+)", line)
            place = m[1] if m else b"" if re.match(rb"[A-Za-z_@]", line) else place
        elif path.endswith(C_FILES):
            m = re.match(rb"[A-Za-z_][^;(]*?(\w+) ?\([^;]*$", line)
            place = m[1] if m else place
        else:
            return got
        got[place, key] += 1
        if path.endswith(C_FILES) and line.startswith(b"}"):
            place = b""
    return got


def shown(some):
    return tuple(k.decode("utf-8", "replace") for k, c in some.items() for _ in range(c))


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
    out = []
    for path in sorted(paths):
        git_has = Conflicts(before.get(path), *parents)
        if git_has.least is None:
            out.append(Loss(path, "both parents", "conflict here, and git's conflict marks cannot be told from the file's own lines"))
        added, missing, own_shown, both_shown = [], [], False, False
        for n in (0, 1):
            who = f"parent {n + 1}"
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
                    out.append(Loss(path, who, "deleted the file, the result has it"))
                new_name = next((new for names in renamed[n] for new, old in names.items() if old == path), None)
                if new_name and path in result:
                    out.append(Loss(path, who, f"renamed the file to {new_name}, the result has the old name"))
                continue
            other = next((theirs[o] for o in [path, *olds] if o in theirs), none)
            if not both_shown and other.entry and all(was):
                both_shown = True
                if now is None:
                    out.append(Loss(path, "both parents", "", notes=(("both parents have the file, the result does not", ()),)))
                else:
                    gone = mine.count & other.count
                    for w in was:
                        gone &= w.count
                    gone -= now.count
                    if gone and not now.opaque:
                        out.append(Loss(path, "both parents", "", notes=(
                            (f"the resolution took out {gone.total()} line(s) both parents have", shown(gone)),)))
            changed = [w is None or (w.oid, w.mode) != (mine.oid, mine.mode) for w in was]
            if not any(changed):
                continue
            if now is None:
                now = none
                if mine.opaque or not any(mine.count - (w or none).count for w in was):
                    out.append(Loss(path, who, "added or changed the file, the result does not have it"))
                    continue
            elif any((w.mode if w else "100644") != mine.mode for w in was) and now.mode != mine.mode:
                out.append(Loss(path, who, f"set mode {mine.mode}, the result has {now.mode}"))
            if mine.opaque or now.opaque:
                if now.oid != mine.oid and any(w is None or w.oid != mine.oid for w in was):
                    kind = "the submodule" if mine.entry.kind == "commit" else "a binary file"
                    out.append(Loss(path, who, f"changed {kind}, the result has another version"))
                continue
            lost, new, back = Counter(), None, None
            for w in was:                                       # with several merge bases the one that asks for most decides
                w = w or none
                for key, have in mine.count.items():
                    want = have - max(0, w.count[key] - other.count[key])       # not the copies the other parent took out
                    lost[key] = max(lost[key], min(have - w.count[key], want - now.count[key]))
                put = mine.count - w.count
                new = put if new is None else new & put
                again = Counter({k: min(c - mine.count[k], now.count[k] - mine.count[k] - max(0, other.count[k] - c)) for k, c in w.count.items()})
                back = +again if back is None else back & again
            lost = +lost
            added.append(new)
            missing.append(Counter(lost))
            listed = [k for k in lost if kept_list(k, n, path, git_has.parts, mine, other, now, was)]
            for k in listed:
                del lost[k]
            notes = []
            there = places(mine, path) - places(now, path)
            for w in was:
                there &= places(mine, path) - places(w or none, path)
            # only as many as the result has where the parent has none: a copy the other parent took out stands nowhere
            elsewhere = Counter(k for (_place, k), c in (places(now, path) - places(mine, path)).items() for _ in range(c))
            moved = Counter(k for (_place, k), c in there.items() for _ in range(c) if k not in lost and k not in listed) & elsewhere
            if moved:
                notes.append((f"{who} put {moved.total()} line(s) in another place (function or heading) than the result has them", moved))
            if back:
                notes.append((f"{who} took out {back.total()} line(s) the result has again", back))
            if not own_shown:
                own_shown = True
                most = [mine.count | other.count | (mine.count + other.count - (w or none).count) for w in was]
                own = now.count.copy()
                for m in most:
                    own &= now.count - m
                if own:
                    notes.append((f"the resolution wrote {own.total()} line(s) of its own", own))
            if lost or listed or notes:
                gone = taken_out(root, bases, parents[1 - n], path) if lost else set()
                out.append(Loss(path, who, "", shown(lost), sum(c for k, c in lost.items() if k in gone), len(listed),
                                tuple((text, shown(some)) for text, some in notes)))
        if len(added) == 2 and git_has.least is not None and now is not None:
            both = Counter({k: git_has.least[k] - now.count[k] - max(m[k] for m in missing) for k in added[0] & added[1]})
            loose = Counter({k: min(added[0][k], added[1][k]) for k in added[0] & added[1]
                             if now.count[k] < sum(p[i].count(k) for p in git_has.parts for i in (0, 2)) and both[k] <= 0 and
                             not any(m[k] for m in missing)})
            notes = ((f"{loose.total()} line(s) both parents added within one conflict are in the result less often than both together",
                      shown(loose)),) if loose else ()
            if +both or notes:
                out.append(Loss(path, "both parents", "", shown(+both), notes=notes))
    return out


def reasons(root, sha, parents, body):
    """([Reason], [finding]) of one commit's message."""
    found, bad = [], []
    for line in body.split("\n"):
        if not REASON_START.match(line):
            continue
        m = REASON.fullmatch(line)
        try:
            pattern = re.compile(m[3]) if m and m[3] else None
        except re.error:
            m = None
        if not m or len(re.findall(r"\w+", m[4])) < 2:
            bad.append(f"{sha[:10]}: unreadable reason {line[:120]!r}: want `Merge-dropped: [MERGE_SHA ]PATH[ /REGEX/]: why`, why in words")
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
        found.append(Reason(sha, target, m[2], pattern, m[4]))
    return found, bad


def check(root, rows, table=False, out=print):
    """(findings, gaps, surplus reasons) of the commits ROWS, printed as they are found."""
    findings = gaps = surplus = 0
    why, losses = [], {}

    def gap(text):
        nonlocal gaps
        gaps += 1
        out(f"mergeloss: GAP: {text}")

    def finding(text):
        nonlocal findings
        findings += 1
        out(f"mergeloss: {text}")

    def quote(lines):
        some = lines if table else lines[:SHOW]
        for line in some:
            out(f"    {line[:150]}")
        if len(some) < len(lines):
            out(f"    ... and {len(lines) - len(some)} more (--table prints them)")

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
    closed = [0] * len(why)
    # a reason with a pattern goes first, so that one for the whole file is charged only with what is left
    order = sorted(range(len(why)), key=lambda i: why[i].pattern is None)
    meant = 0
    for sha, found in losses.items():
        for x in found or []:
            mine = [i for i in order if (why[i].merge, why[i].path) == (sha, x.path)]
            left = []
            for line in x.lines or ([None] if x.what else []):
                by = next((i for i in mine if why[i].pattern is None or line is not None and why[i].pattern.search(line)), None)
                if by is None:
                    left.append(line)
                else:
                    closed[by] += 1
            if sha not in wanted:
                continue
            real = bool(x.what or x.lines)
            if table:
                state = "LOST" if left else "explained" if real else "kept"
                out(f"| {sha[:10]} | {x.path} | {x.parent} | {x.what or len(x.lines)} | {len(x.lines or [0] * real) - len(left)} | "
                    f"{x.superseded} | {x.listed} | {state} |")
            for text, lines in x.notes:
                out(f"mergeloss: note: {sha[:10]} {x.path}: {text}")
                quote(lines)
            if left:
                hint = f" ({x.superseded} of its lost lines the other parent's own commits had and took out again)" if x.superseded else ""
                finding(f"{sha[:10]} {x.path}: {x.parent} " + (x.what or f"added {len(left)} line(s) the result does not have{hint}"))
                quote([] if x.what else left)
            elif real:
                meant += 1
    for r, n in zip(why, closed):
        if n:
            out(f"mergeloss: reason: {r.merge[:10]} {r} closed {n} line(s) or file change(s): {r.why[:120]}")
        elif losses[r.merge] is not None:
            surplus += 1
            finding(f"{r.commit[:10]}: reason for {r}: it closes nothing: merge {r.merge[:10]} lost nothing there that no other reason covers")
    out(f"mergeloss: {len(wanted)} merge(s) read, {findings} finding(s), {meant} explained, {gaps} GAP(s)")
    if findings:
        out("mergeloss: put the lines back, or say why they went: `Merge-dropped: MERGE_SHA PATH[ /REGEX/]: why` in a later commit's message")
    return findings, gaps, surplus


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    what = ap.add_mutually_exclusive_group(required=True)
    what.add_argument("--range", metavar="BASE..TIP")
    what.add_argument("--commit", metavar="REV")
    ap.add_argument("--integration", metavar="SHA", help="leave out what this commit already holds (the integration side the range merged in)")
    ap.add_argument("--table", action="store_true", help="one row per file and parent, and every lost line")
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
            print("| merge | file | parent | lost | explained | superseded | kept lists | state |\n|---|---|---|---|---|---|---|---|")
        findings, gaps, surplus = check(a.root, rows, a.table)
    except (Gap, gitrec.GitRecordError) as e:
        print(f"mergeloss: GAP: {e}")
        return 3
    if os.environ.get("MML_GATE_RESULT") == "mergeloss" and not gaps and findings == surplus:
        os.write(3, b"WARN" if surplus else b"PASS")
        return 0
    return 3 if gaps else 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
