#!/usr/bin/env python3
"""Resolve a conflicted symbols file (config/symbols.us.*.txt) during a merge (m7-symunion1).

    symmerge.py BASE OURS THEIRS OUT

Each `name = 0xADDR; // ...` line is an entry, compared as the whole line; comment and blank lines are not entries
(m7-symunion1fix3: no line pairing). Per side, REMOVED = the BASE entries the side lacks and ADDED = the side's entries
BASE lacks (a rename is one of each). The result is OURS minus THEIRS's removed entries plus THEIRS's added entries not
already in OURS, each inserted after the nearest preceding THEIRS line that is in the result, placed by address among the
result's entries up to the next THEIRS line that is in the result (two lanes naming neighbouring functions); without a
preceding one it is appended at the end (m7-orchharden1). The comment and blank lines come from the side that changed
them, text or place: a comment's place is where it stands among the entries all three files share (from THEIRS, with
OURS's entry changes applied the same way, when only THEIRS changed them). When both sides changed or moved them
differently (m7-automerge2), OURS's lines are the skeleton and every comment line of THEIRS that OURS lacks is added once,
after the nearest preceding THEIRS line in the result (else before the nearest following one, else at the end); THEIRS's
blank lines and its moves of common entries are not taken. An exact entry line repeated in BASE is one entry
(m7-automerge2): its copies are collapsed to the first in BASE and in each side that repeats it too. Exit 0 and write OUT;
exit 1 (nothing written), for the orchestrator to resolve by hand, when a side repeats an entry line BASE does not repeat;
when both sides removed one BASE entry and either side added any entry (it may be two different replacements;
m7-orchharden1: no exemption, also not the same rename on both sides); or when the result names one symbol on two lines or
gives one address two names, whichever side brought the lines (both from one side too).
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


def layout(lines, common):
    """The comment and blank lines with the COMMON entries (those in BASE, OURS and THEIRS alike) between them, in order: where each
    comment or blank run stands relative to the entries every file shares, so a moved comment is a change (m7-orchharden1)."""
    return [line for line in lines if not entry(line) or line in common]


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
        if lo is None:  # no preceding anchor: appended at the end, never ordered by address (m7-orchharden1)
            result.append(line)
            present.add(line)
            continue
        k = lo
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


def collapse(lines, repeated):
    """LINES with each line of REPEATED kept at its first copy only."""
    seen, out = set(), []
    for line in lines:
        if line in repeated:
            if line in seen:
                continue
            seen.add(line)
        out.append(line)
    return out


def add_comments(result, theirs):
    """RESULT plus each comment line of THEIRS it lacks, once: after the nearest preceding THEIRS line found in RESULT, else
    before the nearest following one, else at the end (m7-automerge2: both sides changed the comments)."""
    result = list(result)
    for i, line in enumerate(theirs):
        if entry(line) or not line.strip() or line in result:
            continue
        k = None
        for j in range(i - 1, -1, -1):
            if theirs[j].strip() and theirs[j] in result:
                k = len(result) - result[::-1].index(theirs[j])
                break
        if k is None:
            for later in theirs[i + 1:]:
                if later.strip() and later in result:
                    k = result.index(later)
                    break
        result.insert(len(result) if k is None else k, line)
    return result


def merge(base, ours, theirs):
    """Return (result lines, None) or (None, reason)."""
    # an exact entry line BASE repeats is one entry (m7-automerge2): collapsed in BASE and in a side that inherited the copies
    base_dup = {line for line, n in Counter(base).items() if n > 1 and entry(line)}
    base, ours, theirs = (collapse(x, base_dup) for x in (base, ours, theirs))
    for name, lines in (("OURS", ours), ("THEIRS", theirs)):
        dup = [line for line, n in Counter(lines).items() if n > 1 and entry(line)]
        if dup:
            return None, f"entry repeated in {name}: {dup[0]!r}"
    bset = entries(base)
    add_ours, add_theirs = entries(ours) - bset, entries(theirs) - bset
    # A BASE entry both sides removed while either side added any entry may be two different replacements (moved anywhere,
    # beside comments or not; m7-symunion1fix2 #1, fix2 review #1): always refused, also the same rename on both sides or
    # the same additions (m7-orchharden1, the symunion1fix3 brief's step 3: those exemptions let unmatched additions or a
    # result unlike either side through).
    both_removed = sorted(bset - entries(ours) - entries(theirs), key=lambda x: entry(x)[1])
    if both_removed and (add_ours or add_theirs):
        return None, (f"entry {both_removed[0]!r} removed on both sides while entries were added "
                      f"(OURS {sorted(add_ours)!r}, THEIRS {sorted(add_theirs)!r}): possibly two different "
                      f"replacements")
    common = bset & entries(ours) & entries(theirs)
    s_base, s_ours, s_theirs = layout(base, common), layout(ours, common), layout(theirs, common)
    if s_ours != s_base and s_theirs not in (s_base, s_ours):
        # both sides changed or moved the comment/blank lines differently (m7-automerge2): OURS's skeleton, THEIRS's comments added
        result = add_comments(apply(ours, theirs, base), theirs)
    elif s_ours == s_base and s_theirs != s_base:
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
