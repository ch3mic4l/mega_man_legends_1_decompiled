#!/usr/bin/env python3
"""Resolve a conflicted line registry (src/pc/functest/functest.h, main.c, wraps.c) during a merge.

    regmerge.py BASE OURS THEIRS OUT

Each line is an entry. The result is OURS with the lines THEIRS removed from BASE taken out, and the lines THEIRS added
inserted after the nearest preceding THEIRS line that is in the result (the end of the file if none). A line both sides
added is kept once. Exit 0 and write OUT; exit 1 (nothing written) when a THEIRS-added line has no anchor or a line
entry (a line that is not structural) repeats in one side, so the orchestrator resolves it by hand.
"""
import sys


def main(base_p, ours_p, theirs_p, out_p):
    base, ours, theirs = (open(p).read().splitlines() for p in (base_p, ours_p, theirs_p))
    from collections import Counter
    # Structural lines (`}`, blank, `#endif`) repeat; they are never entries: kept as OURS has them, never anchors.
    repeated = {line for line, n in (Counter(base) + Counter(ours) + Counter(theirs)).items() if n > 3 or not line.strip()}
    for name, lines in (("BASE", base), ("OURS", ours), ("THEIRS", theirs)):
        dup = [line for line, n in Counter(lines).items() if n > 1 and line not in repeated]
        if dup:
            print(f"regmerge: entry repeated in {name}: {dup[0]!r}")
            return 1
    bset, tset = set(base), set(theirs)
    removed_by_theirs = {line for line in bset - tset if line not in repeated}
    result = [line for line in ours if line not in removed_by_theirs]
    present = set(result)
    for i, line in enumerate(theirs):
        if line in bset or line in present or line in repeated:
            continue
        anchor = None
        for j in range(i - 1, -1, -1):
            if theirs[j] in present and theirs[j] not in repeated:
                anchor = theirs[j]
                break
        if anchor is None:
            print(f"regmerge: no anchor for {line!r}")
            return 1
        k = len(result) - 1 - result[::-1].index(anchor)
        result.insert(k + 1, line)
        present.add(line)
    with open(out_p, "w") as f:
        f.write("\n".join(result) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:5]))
