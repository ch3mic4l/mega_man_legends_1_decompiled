#!/usr/bin/env python3
"""Merge a conflicted functest registry (src/pc/functest/functest.h, src/pc/functest/main.c) during a merge (m7-harden8 r1).

    registrymerge.py --ours REV --theirs REV BASE OURS THEIRS OUT

The two registries are append lists: `void functest_NAME(void);` lines in functest.h and `{"NAME", functest_NAME},` rows of
main.c's `tests[]`, each with an optional trailing comment. Lanes add tests at the same place (the end of the list), so the
sides conflict on adjacent added lines (t299-t303, 2026-11-23: four hand merges), sometimes beside a rename.

1. Renames (config/symbols.us.*.txt, merge base against each side, the map tools/orch/renamemerge.py builds): an entry whose
   NAME is a renamed function (`<unit>_<old>` for an overlay, `<old>` for main) takes the new name on the side that did not
   rename it (BASE takes both sides' renames). Only a whole NAME is renamed (`st1b_func_80106A54`, never
   `st1b_func_80106A54_b`), in the quoted string and the identifier alike.
2. Union: OURS's lines, less the entries THEIRS removed from BASE, plus THEIRS's new entries, each after its nearest preceding
   THEIRS line found once in the result (else before the next one). When only THEIRS changed the other (non-entry) lines,
   THEIRS's lines are the skeleton and OURS's changes are applied to them.
3. Only the plain case merges (m7-harden8fix3 r1, harden8fix2 review P2 #1, after three placement bugs): every change of
   either side, and of the result, against BASE adds or removes entry lines with no comment in them, and no line next to a
   change is a comment line (a line inside, opening or closing a `/* ... */` block, or a non-entry line with `/*` or `//`;
   an entry's own trailing `/* ... */` is part of the entry). `d16grab_restore` must end last in its list (it runs after every
   d16grab.h user, its comment in main.c); the tool never moves an entry to make it so.

Refused (exit 1, the reason on stdout, nothing written; mergetip.sh leaves the conflict open for the orchestrator, a hand
resolve): several merge bases; the two sides rename one function to different names, or two functions to one name; a side
repeats an entry; both sides changed the non-entry lines differently; an entry removed on one side and edited on the other
(entries are matched by NAME and kind: main.c's forward declarations and table rows are two kinds); an entry line changed on
both sides differently, or any NAME on two different lines of the result; a THEIRS entry with no line of its side in the
result to place it by; a change that is not plain (3: a comment in a changed line, a comment line next to a change, a block
comment never closed); an entry after d16grab_restore in its list. An entry either side removed stays removed. Exit 2: usage or a git failure.
"""
import argparse
import os
import re
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import renamemerge  # noqa: E402

# one registry entry: functest.h's declaration or main.c's table row (group 1 = the NAME), a trailing comment allowed
H_ENTRY = re.compile(r"^void functest_(\w+)\(void\);(?:\s*/\*.*\*/)?\s*$")
C_ENTRY = re.compile(r'^\s*\{"(\w+)", functest_(\w+)\},(?:\s*/\*.*\*/)?\s*$')
LAST = "d16grab_restore"


class Refused(Exception):
    pass


def name(line):
    """The entry's NAME, or None for a line that is no entry."""
    m = H_ENTRY.match(line)
    if m:
        return m.group(1)
    m = C_ENTRY.match(line)
    if m and m.group(1) == m.group(2):
        return m.group(1)
    return None


def key(line):
    """(kind, NAME) of an entry line, or None: main.c holds forward declarations (`h`) as well as its table rows (`c`), so one
    NAME has two entries there, one of each kind (m7-harden8fix2 r1)."""
    n = name(line)
    return None if n is None else ("h" if H_ENTRY.match(line) else "c", n)


def flat_map(tabs):
    """{entry NAME old: entry NAME new} from renamemerge.tables(): `<unit>_<old>` for an overlay, `<old>` for main."""
    out = {}
    for unit, (_bn, _sn, mp) in tabs.items():
        for old, (new, _a) in mp.items():
            out[old if unit == "main" else f"{unit}_{old}"] = new if unit == "main" else f"{unit}_{new}"
    return out


def check_maps(m1, m2):
    for old in m1.keys() & m2.keys():
        if m1[old] != m2[old]:
            raise Refused(f"{old} renamed to {m1[old]} on one side and {m2[old]} on the other")
    news = {}
    for m in (m1, m2):
        for old, new in m.items():
            if news.setdefault(new, old) != old:
                raise Refused(f"{news[new]} and {old} both renamed to {new}")


def rename(lines, mp):
    out = []
    for line in lines:
        n = name(line)
        if n is not None and n in mp:
            new = mp[n]
            line = re.sub(rf'(?:(?<=")|(?<=\bfunctest_)){re.escape(n)}(?![\w])', new, line)
        out.append(line)
    return out


def skeleton(lines):
    return [x for x in lines if name(x) is None]


def union(primary, other, base):
    """PRIMARY less OTHER's removed entries, plus OTHER's added entries placed by OTHER's neighbours. Entries are matched by
    NAME (m7-harden8fix r1, harden8 review P2 #2): a deletion on one side against an edit of the same entry on the other is
    refused; an entry only OTHER edited takes OTHER's line; an entry both sides edited must have the same line on both
    (m7-harden8fix2 r1, harden8fix review P2 #1), else it is refused."""
    bmap = {key(x): x for x in base if key(x) is not None}
    pmap = {key(x): x for x in primary if key(x) is not None}
    omap = {key(x): x for x in other if key(x) is not None}
    result = []
    for line in primary:
        n = key(line)
        if n is None or n not in bmap:
            result.append(line)
        elif n not in omap:  # OTHER removed it
            if line != bmap[n]:
                raise Refused(f"{n[1]} removed on one side and edited on the other: {bmap[n]!r} -> {line!r}")
        elif line == bmap[n] and omap[n] != line:  # only OTHER edited it
            result.append(omap[n])
        elif line != bmap[n] and omap[n] not in (bmap[n], line):  # both edited it, differently (harden8fix review P2 #1)
            raise Refused(f"{n[1]} edited differently on both sides: {bmap[n]!r} -> {line!r} and {omap[n]!r}")
        else:
            result.append(line)
    for i, line in enumerate(other):
        n = key(line)
        if n is None or line in result:
            continue
        if n in bmap:
            if n not in pmap and line != bmap[n]:  # PRIMARY removed it, OTHER edited it
                raise Refused(f"{n[1]} removed on one side and edited on the other: {bmap[n]!r} -> {line!r}")
            continue  # unchanged on OTHER, removed on PRIMARY, or edited on both sides (refused above unless identical)

        def anchor(x):
            return x.strip() and result.count(x) == 1
        k = next((result.index(other[j]) + 1 for j in range(i - 1, -1, -1) if anchor(other[j])), None)
        if k is None:
            k = next((result.index(x) for x in other[i + 1:] if anchor(x)), None)
        if k is None:
            raise Refused(f"no place for {line!r}: no line of its side is in the result")
        result.insert(k, line)
    return result


COMMENT = ("/*", "*/", "//")


def comment_flags(lines):
    """[True for each comment line]: a line inside, opening or closing a `/* ... */` block, or a line that is no entry and holds
    `/*` or `//`. An entry's own trailing comment closed on its line (`{"X", functest_X}, /* note */`) is part of the entry, so
    d16grab_restore's row is no comment line. A block comment never closed is refused (m7-harden8fix3 r1)."""
    flags, block = [], False
    for x in lines:
        start, touched, i = block, block, 0
        while i < len(x):
            if block:
                k = x.find("*/", i)
                if k < 0:
                    break
                block, touched, i = False, True, k + 2
            else:
                a, c = x.find("/*", i), x.find("//", i)
                if c >= 0 and (a < 0 or c < a):
                    touched = True
                    break
                if a < 0:
                    break
                block, touched, i = True, True, a + 2
        flags.append(start or block or (touched and name(x) is None))
    if block:
        raise Refused("a block comment is never closed")
    return flags


def plain(base, side, what):
    """Refuse unless every change from BASE to SIDE is plain: no added or removed line holds comment syntax, and no line next
    to a change (above or below it, in BASE or in SIDE) is a comment line (m7-harden8fix3 r1, harden8fix2 review P2 #1: the
    tool stops placing entries around comments; such a merge goes to a hand resolve)."""
    from difflib import SequenceMatcher
    fb, fs = comment_flags(base), comment_flags(side)
    for op, i1, i2, j1, j2 in SequenceMatcher(None, base, side, autojunk=False).get_opcodes():
        if op == "equal":
            continue
        for x in base[i1:i2] + side[j1:j2]:
            if any(t in x for t in COMMENT):
                raise Refused(f"{what}: a changed line holds a comment: {x!r}")
        for flags, lines, k in ((fb, base, i1 - 1), (fb, base, i2), (fs, side, j1 - 1), (fs, side, j2)):
            if 0 <= k < len(lines) and flags[k]:
                raise Refused(f"{what}: a change sits next to a comment line: {lines[k]!r}")
        for k in range(j1, j2):
            if fs[k]:
                raise Refused(f"{what}: a changed line sits inside a comment: {side[k]!r}")


def check_last(result):
    """d16grab_restore must end last among the entries of its kind (a declaration and a table row are two lists): it runs
    after every d16grab.h user (its comment in main.c). An entry after it is refused, never moved (m7-harden8fix3 r1)."""
    flags = comment_flags(result)
    for i, line in enumerate(result):
        if name(line) != LAST or flags[i]:
            continue
        for j in range(i + 1, len(result)):
            if not flags[j] and key(result[j]) is not None and key(result[j])[0] == key(line)[0]:
                raise Refused(f"{LAST} would not end last: {result[j]!r} after it")
    return result


def merge(base, ours, theirs, m_ours=None, m_theirs=None):
    """(result lines) or Refused. M_OURS / M_THEIRS: each side's entry rename map (base -> side)."""
    m_ours, m_theirs = m_ours or {}, m_theirs or {}
    check_maps(m_ours, m_theirs)
    base = rename(rename(base, m_ours), m_theirs)
    ours, theirs = rename(ours, m_theirs), rename(theirs, m_ours)
    for side, lines in (("OURS", ours), ("THEIRS", theirs)):
        dup = [x for x, n in Counter(x for x in lines if name(x) is not None).items() if n > 1]
        if dup:
            raise Refused(f"entry repeated in {side}: {dup[0]!r}")
    plain(base, ours, "OURS")
    plain(base, theirs, "THEIRS")
    sb, so, st = skeleton(base), skeleton(ours), skeleton(theirs)
    if so != sb and st not in (sb, so):
        raise Refused("the non-entry lines changed differently on both sides")
    result = union(theirs, ours, base) if so == sb and st != sb else union(ours, theirs, base)
    seen = {}
    for x in result:
        n = key(x)
        if n is not None and seen.setdefault(n, x) != x:
            raise Refused(f"{n[1]} on two different lines after the merge: {seen[n]!r} and {x!r}")
    plain(base, result, "the result")
    return check_last(result)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--ours", required=True)
    ap.add_argument("--theirs", required=True)
    ap.add_argument("files", nargs=4, metavar="FILE")
    a = ap.parse_args(sys.argv[1:] if argv is None else argv)
    try:
        mbs = renamemerge.git("merge-base", "--all", a.ours, a.theirs).split()
        if len(mbs) != 1:
            raise Refused(f"{len(mbs)} merge bases")
        maps = [flat_map(renamemerge.tables(mbs[0], rev)) for rev in (a.ours, a.theirs)]
        base, ours, theirs = (open(f, encoding="utf-8").read().splitlines() for f in a.files[:3])
        result = merge(base, ours, theirs, *maps)
    except (Refused, UnicodeDecodeError) as e:
        print(f"registrymerge: refused: {e}")
        return 1
    with open(a.files[3], "w", encoding="utf-8") as fh:
        fh.write("\n".join(result) + "\n")
    print("registrymerge: merged (both sides' entries, renames applied, d16grab_restore last)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
