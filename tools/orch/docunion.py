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
wrote, now holding both sides' text): such a unit is in neither side, and one copy of it is what a merge produces. A **cut copy** is
held to its heading instead: a unit whose lines are a strict prefix of another unit of the merged file with the same heading line
(a stray heading, or a section the union kept twice in two versions, one cut short) is refused when the merged file holds that
heading line more often than max(OURS, THEIRS) does. t353 (42fe69e015) left `### m7-stgapply38 r1` once in full and once as its
heading alone; t360 (e0af70ba6b) kept `### m7-stgapply43 r1` from both sides, the lane's 12 lines and master's 18, in two places,
each one a side's unit, so only the heading count shows the copy. Two different sections under one boilerplate heading (two tasks'
`### Fix round 1`) are not prefixes of each other and stay apart (the cost: such a heading with an empty body, a prefix of every
other one, is refused when both sides add one). Lines are never counted on their own, so a table header or a `### Fix round 1`
heading that both sides add in different sections is never refused; a copied row outside a copied section is not caught either
(the cost: a lone row copy is left for the cleanup). A unit already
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


def units(text):
    """The normalized text of every unit: the text before the first heading, then one unit per heading (nested ones included)."""
    lines = [line.rstrip() for line in text.split("\n")]
    marks = [(i, len(m.group(1))) for i, line in enumerate(lines) if (m := HEADING.match(line))]
    out = []
    first = marks[0][0] if marks else len(lines)
    pre = [line for line in lines[:first] if line]
    if pre:
        out.append("\n".join(pre))
    for k, (i, level) in enumerate(marks):
        end = next((j for j, lv in marks[k + 1:] if lv <= level), len(lines))
        out.append("\n".join(line for line in lines[i:end] if line))
    return out


def label(unit):
    head = unit.split("\n", 1)[0]
    return head if HEADING.match(head) else PREAMBLE


def cut(unit, headed):
    """True when UNIT is a cut copy: its lines a strict prefix of another unit in HEADED (the merged file's units by heading line)."""
    lines = unit.split("\n")
    return any(len(v) > len(lines) and v[:len(lines)] == lines for v in headed.get(lines[0], ()))


def heads(us):
    return Counter(label(x) for x in us if label(x) != PREAMBLE)


def excess(base, ours, theirs, union, *more_bases):
    """[(kind, unit's first line, count, allowed)] for every unit the union holds more often than max(OURS, THEIRS, 1)
    (kind "section", the unit counted), and every cut copy whose heading line it holds more often than max(OURS, THEIRS) (kind
    "cut copy", the heading line counted)."""
    uo, ut, uu = units(ours), units(theirs), units(union)
    o, t, u = Counter(uo), Counter(ut), Counter(uu)
    ho, ht, hu = heads(uo), heads(ut), heads(uu)
    headed = {}
    for unit in u:
        if label(unit) != PREAMBLE:
            headed.setdefault(label(unit), []).append(unit.split("\n"))
    out = []
    for unit, n in u.items():
        head = label(unit)
        if n > max(o[unit], t[unit], 1):
            out.append(("section", head, n, max(o[unit], t[unit], 1)))
        elif head != PREAMBLE and cut(unit, headed) and hu[head] > max(ho[head], ht[head]):
            out.append(("cut copy", head, hu[head], max(ho[head], ht[head])))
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
    for kind, head, n, allowed in bad:
        what = "section" if kind == "section" else "cut copy of a section, its heading"
        print(f"docunion: {what} {n} times in the union, at most {allowed} allowed: {head[:160]}")
    if bad:
        print(f"docunion: REFUSED: {len(bad)} section(s) copied by the union")
        return 1
    print("docunion: ok (no section copied by the union)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
