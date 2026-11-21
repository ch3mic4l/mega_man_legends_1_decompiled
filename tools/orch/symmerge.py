#!/usr/bin/env python3
"""Resolve a conflicted symbols file (config/symbols.us.*.txt) during a merge (m7-symunion1).

    symmerge.py BASE OURS THEIRS OUT

Each `name = 0xADDR; // ...` line is an entry, compared as the whole line; comment and blank lines are not entries
(m7-symunion1fix3: no line pairing). Per side, REMOVED = the BASE entries the side lacks and ADDED = the side's entries
BASE lacks (a rename is one of each). The result is OURS minus THEIRS's removed entries plus THEIRS's added entries not
already in OURS, each inserted after the nearest preceding THEIRS line that is in the result (without one, just before
the next THEIRS line in the result, or at the end), placed by address among the result's entries up to the next THEIRS
line that is in the result (two lanes naming neighbouring functions). The comment and blank lines come from the side
that changed them (from THEIRS, with OURS's entry changes applied the same way, when only THEIRS did). Exit 0 and write
OUT; exit 1 (nothing written), for the orchestrator to resolve by hand, when a side repeats an entry line; when both
sides changed the comment/blank lines differently; when both sides removed one BASE entry and the sides' added entries
differ, unless both sides added the same line at that entry's address (the same rename; anything else may be two
different replacements); or when the result names one symbol on two lines or gives one address two names, whichever side
brought the lines (both from one side too).
"""
import re
import sys
from collections import Counter, defaultdict

ENTRY = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")


def entry(line):
    m = ENTRY.match(line)
    return (m[1], int(m[2], 16)) if m else None


def clashes(lines):
    """The (kind, key, lines) of each name with two entry lines and each address with two names."""
    by_name, by_addr = defaultdict(list), defaultdict(list)
    for line in lines:
        e = entry(line)
        if e:
            by_name[e[0]].append(line)
            by_addr[e[1]].append(line)
    out = [("name", k, v) for k, v in by_name.items() if len(v) > 1]
    out += [("address", f"0x{k:08X}", v) for k, v in by_addr.items() if len({entry(x)[0] for x in v}) > 1]
    return out


def entries(lines):
    return {line for line in lines if entry(line)}


def structure(lines):
    return [line for line in lines if not entry(line)]


def apply(primary, other, base):
    """PRIMARY's lines minus OTHER's removed entries, plus OTHER's added entries placed by OTHER's neighbours."""
    bset = entries(base)
    removed = bset - entries(other)
    result = [line for line in primary if line not in removed]
    present = set(result)

    def anchor(line):  # a line that marks one place in the result: an entry, or a non-blank line found there once
        return line in present and bool(entry(line) or (line.strip() and result.count(line) == 1))

    for i, line in enumerate(other):
        if not entry(line) or line in bset or line in present:
            continue
        lo = None  # insert after the anchor
        for j in range(i - 1, -1, -1):
            if anchor(other[j]):
                lo = len(result) - result[::-1].index(other[j])
                break
        hi = len(result)  # up to the next OTHER line that is in the result
        for later in other[i + 1:]:
            if anchor(later):
                k = result.index(later)
                if k >= (lo or 0):
                    hi = k
                break
        k = hi if lo is None else lo  # without an anchor before it: just before the next one (the end without one)
        lo = lo or 0
        addr = entry(line)[1]
        gap = [x for x in range(lo, hi) if entry(result[x])]
        higher = [x for x in gap if entry(result[x])[1] > addr]
        if higher:
            k = higher[0]
        elif gap:
            k = gap[-1] + 1
        result.insert(k, line)
        present.add(line)
    return result


def merge(base, ours, theirs):
    """Return (result lines, None) or (None, reason)."""
    for name, lines in (("BASE", base), ("OURS", ours), ("THEIRS", theirs)):
        dup = [line for line, n in Counter(lines).items() if n > 1 and entry(line)]
        if dup:
            return None, f"entry repeated in {name}: {dup[0]!r}"
    bset = entries(base)
    add_ours, add_theirs = entries(ours) - bset, entries(theirs) - bset
    # A BASE entry both sides removed while a side added entries may be two different replacements (moved anywhere,
    # beside comments or not; m7-symunion1fix2 #1, fix2 review #1). Only the same line added on both sides at the
    # entry's address (the same rename), or the same additions on both sides (nothing to choose), is merged.
    same_rename = {entry(x)[1] for x in add_ours & add_theirs}
    for line in sorted(bset - entries(ours) - entries(theirs), key=lambda x: entry(x)[1]):
        if add_ours != add_theirs and entry(line)[1] not in same_rename:
            return None, (f"entry {line!r} removed on both sides while entries were added "
                          f"(OURS {sorted(add_ours)!r}, THEIRS {sorted(add_theirs)!r}): possibly two different "
                          f"replacements")
    s_base, s_ours, s_theirs = structure(base), structure(ours), structure(theirs)
    if s_ours != s_base and s_theirs not in (s_base, s_ours):
        return None, "comment or blank lines changed differently on both sides"
    if s_ours == s_base and s_theirs != s_base:
        result = apply(theirs, ours, base)  # only THEIRS changed the comments: its lines are the skeleton
    else:
        result = apply(ours, theirs, base)
    for kind, key, lines in clashes(result):  # every clash refused, also one a single side brought (m7-symunion1fix)
        return None, f"{kind} {key} on two lines after the merge: {lines!r}"
    return result, None


def main(base_p, ours_p, theirs_p, out_p):
    base, ours, theirs = (open(p).read().splitlines() for p in (base_p, ours_p, theirs_p))
    result, why = merge(base, ours, theirs)
    if result is None:
        print(f"symmerge: {why}")
        return 1
    with open(out_p, "w") as f:
        f.write("\n".join(result) + "\n")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 5:
        print(__doc__.split("\n\n")[1].strip())
        sys.exit(2)
    sys.exit(main(*sys.argv[1:5]))
