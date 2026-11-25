#!/usr/bin/env python3
"""Refuse a `git merge-file --union` result for docs/naming.md or docs/naming-log.md that copies a section (m7-uniondup1).

usage: docunion.py BASE OURS THEIRS UNION [BASE2 ...]   (the merge stages and the merged file; exit 0 ok, 1 refused, 2 usage/read error)

`tools/orch/mergetip.sh` resolves a conflict in these files with `git merge-file --union`, which keeps both sides of every conflict
hunk. When both sides hold the same lines in a hunk (a section the lane already merged from master, next to new text that differs),
the union keeps both copies: t353 (2026-11-24 12:30, merged as 42fe69e015) put `### m7-stgapply38 r1` into docs/naming.md a second
time, 8aaec1e227 a third, and each lane's Step 0 merge then carried the copies on.

The count is by section (m7-uniondup1fix r1). Each text is split into units: a heading line (`#` to `######`) with its body, up to
the next heading of the same or a higher level (so a unit holds its sub-sections), and the text before the first heading as one
more unit. A unit's key is its whole text, normalized: trailing spaces cut, blank lines dropped. A unit the merged file holds more
often than max(OURS, THEIRS, 1) is refused. The 1 is there because every merge makes new units (the parents of the place each side
wrote, now holding both sides' text): such a unit is in neither side, and one copy of it is what a merge produces. A section kept
in **two versions** is counted by its cluster instead (m7-uniondup1fix2 r1): a unit's path is its heading line after those of the
units holding it (`## m7-a r1 > ### Fix round 1`, so a generic sub-heading keeps its task), and under one path the units that are
versions of one section (one a strict prefix of the other, which takes in a stray heading; or at least half of the shorter one's
body lines, table headers and separators left out, also in the longer one; joined through each other) form a cluster. A cluster the
merged file holds more members of (repeats counted) than OURS or THEIRS does (a side's unit at that path counts when it equals a
member or is a version of one) is refused. A unit that is a version of no other unit is in no cluster, so a similar pair both sides
inherit unchanged never makes unrelated new sections fail (the m7-uniondup1fix r1 review's probe: the heading-count rule refused
it). t353 (42fe69e015) left `### m7-stgapply38 r1` once in full and once as its heading alone; t360 (e0af70ba6b) kept
`### m7-stgapply43 r1` from both sides, the lane's 12 lines and master's 18, in two places, each one a side's unit, so only the
cluster count shows the copy; 14c79c4711 kept `### m7-stgapply28 r1` twice, 18 lines each, differing in rows. A section's body
put under **another heading** is refused too (kind "moved"): a merged unit that no side holds at its path, of which no side's
unit at its path is a version, while it holds at least half of the own body lines (two or more, before its first sub-heading) of a
side's unit at an unrelated path (neither path holding the other) under another heading line; only the outermost such unit is named (a heading of a side's under
another parent is not a move: appends of the two sides re-parent each other's sections). 344f697a76 (a clean naming-log.md merge) left
`## m7-mainname14 r1` as its heading alone and put a stray `## m7-fnname10 r1` over mainname14's body; the heading-count rule
caught it only by chance, through fnname10's two versions already on OURS. Two different
sections under one boilerplate heading (two tasks' `### Fix round 1`) have different paths and stay apart, however alike (the
cost: a version copied under another parent heading, or two versions under one path that share under half their body lines, are
not caught). Lines are never counted on
their own, so a table header or a `### Fix round 1` heading that both sides add in different sections is never refused; a copied
row outside a copied section is not caught either (the cost: a lone row copy, or rows copied into another section, are left for
the cleanup). A unit already
repeated on a side keeps that count (a copy a lane's own merge made is the cleanup's business, not this merge's). BASE (and any
further merge base) is read but not used: a section's count in the merged file is held to the larger side alone.

mergetip.sh runs it twice: on the union of a conflicted file (stage 1 is BASE), and on the staged result of every merge that changed
either file, conflicted or clean (a clean three-way merge copied the naming-log.md sections: m7-uniondup1 measured 23 such merges),
with every merge base."""
import re
import sys
from collections import Counter

HEADING = re.compile(r"(#{1,6})(?:\s|$)")
PREAMBLE = "(text before the first heading)"


def marked(text):
    """[(path, unit)] for every unit: the text before the first heading (path PREAMBLE), then one unit per heading, nested ones
    included. A unit's path is its own heading line after those of the units that hold it (` > ` between), so a generic sub-heading
    (`### Fix round 1`) keeps the task it sits under."""
    lines = [line.rstrip() for line in text.split("\n")]
    marks = [(i, len(m.group(1))) for i, line in enumerate(lines) if (m := HEADING.match(line))]
    out = []
    first = marks[0][0] if marks else len(lines)
    pre = [line for line in lines[:first] if line]
    if pre:
        out.append((PREAMBLE, "\n".join(pre)))
    stack = []
    for k, (i, level) in enumerate(marks):
        end = next((j for j, lv in marks[k + 1:] if lv <= level), len(lines))
        while stack and stack[-1][0] >= level:
            stack.pop()
        stack.append((level, lines[i]))
        out.append((" > ".join(h for _, h in stack), "\n".join(line for line in lines[i:end] if line)))
    return out


def units(text):
    """The normalized text of every unit (see marked)."""
    return [x for _, x in marked(text)]


def label(unit):
    head = unit.split("\n", 1)[0]
    return head if HEADING.match(head) else PREAMBLE


SEPARATOR = re.compile(r"\|?(\s*:?-+:?\s*\|)+\s*(:?-+:?\s*)?")


def body(lines):
    """A unit's body lines without its heading, table separators and table header rows (a row right above a separator)."""
    out = []
    for k, line in enumerate(lines[1:], 1):
        if SEPARATOR.fullmatch(line) or (k + 1 < len(lines) and SEPARATOR.fullmatch(lines[k + 1])):
            continue
        out.append(line)
    return set(out)


def versions(a, b):
    """True when units A and B (line lists, the same heading) are two versions of one section."""
    short, long_ = sorted((a, b), key=len)
    if len(short) < len(long_) and long_[:len(short)] == short:
        return True
    sa, sb = body(a), body(b)
    return bool(sa and sb) and 2 * len(sa & sb) >= min(len(sa), len(sb))


def clusters(us):
    """The union's version clusters: under each heading path, the units joined by versions() (directly or through each other), each
    cluster as (path, its distinct units as line lists, its member count with repeats). A unit that is a version of no other unit is
    in no cluster."""
    by_path = {}
    for path, x in us:
        if path != PREAMBLE:
            by_path.setdefault(path, Counter())[x] += 1
    out = []
    for path, cnt in by_path.items():
        texts = list(cnt)
        split = [t.split("\n") for t in texts]
        root = list(range(len(texts)))

        def find(k):
            while root[k] != k:
                root[k] = root[root[k]]
                k = root[k]
            return k
        for a in range(len(texts)):
            for b in range(a + 1, len(texts)):
                if versions(split[a], split[b]):
                    root[find(a)] = find(b)
        groups = {}
        for k in range(len(texts)):
            groups.setdefault(find(k), []).append(k)
        for ks in groups.values():
            if len(ks) > 1:
                out.append((path, [split[k] for k in ks], sum(cnt[texts[k]] for k in ks)))
    return out


def members(side, path, group):
    """How many units of SIDE ([(path, unit)]) at PATH belong to the cluster GROUP: equal to one of its units, or a version of
    one."""
    n = 0
    for p, x in side:
        if p == path:
            lines = x.split("\n")
            n += any(lines == g or versions(lines, g) for g in group)
    return n


def related(p, q):
    """True when heading paths P and Q are one path or one holds the other (a unit holds its sub-sections' lines)."""
    return p == q or p.startswith(q + " > ") or q.startswith(p + " > ")


def moved(mo, mt, mu):
    """[(heading line, the side's heading line)] for every unit of the merged file whose body went under a heading no side gave it:
    the unit is not on a side at its path, no side's unit at its path is a version of it, and at least half of the body lines (two
    or more) of a side's unit at an unrelated path with another heading line are in it (its own body: the lines before its first
    sub-heading). The same heading under another parent is
    left alone: each side appends after its own last section, so a merge puts THEIRS' new `### X` under OURS' new `## Y`
    (f75b2088b2, a7654d6f05, dfdf445f2b, fd40baa3ef, ad60419892: nothing copied). Only the outermost such unit is named (its
    sub-sections moved with it). 344f697a76 (a clean naming-log.md merge) left `## m7-mainname14 r1`
    as its heading alone and put a stray `## m7-fnname10 r1` above mainname14's body."""
    sides = mo + mt
    have = set(sides)
    out = []
    done = []
    for path, x in mu:
        if path == PREAMBLE or (path, x) in have or any(path.startswith(d + " > ") for d in done):
            continue
        lines = x.split("\n")
        if any(p == path and versions(lines, y.split("\n")) for p, y in sides):
            continue
        bx = body(lines)
        head = path.rsplit(" > ", 1)[-1]
        for p, y in sides:
            if p == PREAMBLE or related(p, path) or p.rsplit(" > ", 1)[-1] == head:
                continue
            ys = y.split("\n")
            by = body(next((ys[:k] for k in range(1, len(ys)) if HEADING.match(ys[k])), ys))
            if len(by) >= 2 and 2 * len(by & bx) >= len(by):
                out.append((path.rsplit(" > ", 1)[-1], p.rsplit(" > ", 1)[-1]))
                done.append(path)
                break
    return out


def excess(base, ours, theirs, union, *more_bases):
    """[(kind, unit's first line, count, allowed)] for every unit the union holds more often than max(OURS, THEIRS, 1) (kind
    "section", the unit counted), and every cluster of versions of one section (same heading path) whose members the union holds
    more often than OURS or THEIRS does (kind "versions", the members counted; m7-uniondup1fix2 r1); then ("moved", heading
    line, the side's heading line) for every body put under another heading (see moved)."""
    mo, mt, mu = marked(ours), marked(theirs), marked(union)
    o, t, u = (Counter(x for _, x in m) for m in (mo, mt, mu))
    out = []
    for unit, n in u.items():
        if n > max(o[unit], t[unit], 1):
            out.append(("section", label(unit), n, max(o[unit], t[unit], 1)))
    for path, group, n in clusters(mu):
        allowed = max(members(mo, path, group), members(mt, path, group))
        if n > allowed:
            out.append(("versions", path.rsplit(" > ", 1)[-1], n, allowed))
    for head, src in moved(mo, mt, mu):
        out.append(("moved", head, src))
    return out


def main(argv):
    if len(argv) < 5:
        print(__doc__.split("\n")[2], file=sys.stderr)
        return 2
    try:
        texts = [open(p, encoding="utf-8").read() for p in argv[1:]]
    except (OSError, UnicodeDecodeError) as e:
        print(f"docunion: cannot read: {e}", file=sys.stderr)
        return 2
    bad = excess(*texts)
    for kind, head, *rest in bad:
        if kind == "moved":
            print(f"docunion: a section's body under another heading: {head[:120]} holds the body of {rest[0][:120]}")
            continue
        what = "section" if kind == "section" else "versions of one section (members of its cluster)"
        print(f"docunion: {what} {rest[0]} times in the union, at most {rest[1]} allowed: {head[:160]}")
    if bad:
        print(f"docunion: REFUSED: {len(bad)} section(s) copied by the union")
        return 1
    print("docunion: ok (no section copied by the union)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
