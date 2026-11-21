#!/usr/bin/env python3
"""Resolve a conflicted symbols file (config/symbols.us.*.txt) during a merge (m7-symunion1).

    symmerge.py BASE OURS THEIRS OUT

Each `name = 0xADDR; // ...` line is an entry; comment and blank lines are structure. The result is OURS with the lines
THEIRS removed from BASE taken out (a rename removes the old line), and the lines THEIRS added inserted after the nearest
preceding THEIRS line that is in the result (the start of the file if none), placed by address among the result's entries
up to the next THEIRS line that is in the result (two lanes naming neighbouring functions). A line both sides added is
kept once. Exit 0 and write OUT; exit 1 (nothing written), for the orchestrator to resolve by hand, when a side repeats an
entry line; when both sides changed one BASE entry line differently (each side's edits are taken against BASE line by
line, a replacement paired first with the hunk's line at the entry's address: two different replacements, or one side's
replacement and the other's removal; m7-symunion1fix); when both sides removed one BASE entry line and either side added an
entry line paired with no BASE line (maybe two different replacements; m7-symunion1fix2); or when the result
names one symbol on two lines or gives one address two names, whichever side brought the lines (both from one side too).
"""
import re
import sys
from collections import Counter, defaultdict
from difflib import SequenceMatcher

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


def changes(base, side):
    """Return (map, added) for SIDE against BASE. The map takes each BASE line index SIDE replaced or removed to what
    SIDE has there (a tuple, empty for a removal). In a replace hunk a BASE entry is first paired with the hunk's entry
    line at its address (a rename; m7-symunion1fix2 #2); the rest pair line by line when equal in number, else every
    unpaired BASE line gets the rest of the hunk. ADDED lists the entry lines SIDE added that no BASE line was paired
    with (insertions, and a replace hunk's lines left over once every BASE line is paired by address)."""
    out, added = {}, []
    for op, i1, i2, j1, j2 in SequenceMatcher(None, base, side, autojunk=False).get_opcodes():
        if op == "insert":
            added += [x for x in side[j1:j2] if entry(x)]
        elif op == "delete":
            out.update((k, ()) for k in range(i1, i2))
        elif op == "replace":
            rest_b, rest_s = list(range(i1, i2)), list(side[j1:j2])
            for k in range(i1, i2):
                e = entry(base[k])
                same = [x for x in rest_s if e and entry(x) and entry(x)[1] == e[1]]
                if len(same) == 1:
                    out[k] = (same[0],)
                    rest_b.remove(k)
                    rest_s.remove(same[0])
            if not rest_b:
                added += [x for x in rest_s if entry(x)]
            elif len(rest_b) == len(rest_s):
                out.update((k, (x,)) for k, x in zip(rest_b, rest_s))
            else:
                out.update((k, tuple(rest_s)) for k in rest_b)
    return out, added


def merge(base, ours, theirs):
    """Return (result lines, None) or (None, reason)."""
    for name, lines in (("BASE", base), ("OURS", ours), ("THEIRS", theirs)):
        dup = [line for line, n in Counter(lines).items() if n > 1 and entry(line)]
        if dup:
            return None, f"entry repeated in {name}: {dup[0]!r}"
    (ch_ours, add_ours), (ch_theirs, add_theirs) = changes(base, ours), changes(base, theirs)
    for k in sorted(ch_ours.keys() & ch_theirs.keys()):
        if entry(base[k]) and ch_ours[k] != ch_theirs[k]:
            return None, (f"line {base[k]!r} changed differently on both sides: OURS {list(ch_ours[k])!r}, "
                          f"THEIRS {list(ch_theirs[k])!r}")
    # Both sides removed one BASE entry and a side added a line not paired with it: the additions may be two different
    # replacements that moved past an unchanged line (m7-symunion1fix2 #1). Refused; the orchestrator resolves it.
    for k in sorted(ch_ours.keys() & ch_theirs.keys()):
        if entry(base[k]) and ch_ours[k] == () and (add_ours or add_theirs):
            return None, (f"line {base[k]!r} removed on both sides while lines were added "
                          f"(OURS {add_ours!r}, THEIRS {add_theirs!r}): possibly two different replacements")
    # Structural lines that repeat (blank, a repeated comment) are never anchors and never removed.
    counts = Counter(base) + Counter(ours) + Counter(theirs)
    repeated = {line for line, n in counts.items() if not line.strip() or (n > 3 and not entry(line))}
    bset, tset = set(base), set(theirs)
    removed_by_theirs = {line for line in bset - tset if line not in repeated}
    result = [line for line in ours if line not in removed_by_theirs]
    present = set(result)
    for i, line in enumerate(theirs):
        if line in bset or line in present or line in repeated:
            continue
        lo = 0  # insert after the anchor (the start of the file without one)
        for j in range(i - 1, -1, -1):
            if theirs[j] in present and theirs[j] not in repeated:
                lo = len(result) - result[::-1].index(theirs[j])
                break
        hi = len(result)  # up to the next THEIRS line that is in the result
        for later in theirs[i + 1:]:
            if later in present and later not in repeated:
                k = result.index(later)
                if k >= lo:
                    hi = k
                break
        k = lo
        e = entry(line)
        if e:
            gap = [x for x in range(lo, hi) if entry(result[x])]
            higher = [x for x in gap if entry(result[x])[1] > e[1]]
            if higher:
                k = higher[0]
            elif gap:
                k = gap[-1] + 1
        result.insert(k, line)
        present.add(line)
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
