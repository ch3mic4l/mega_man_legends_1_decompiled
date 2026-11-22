#!/usr/bin/env python3
"""Resolve a conflicted line registry (src/pc/functest/functest.h, main.c, wraps.c) during a merge.

    regmerge.py BASE OURS THEIRS OUT

Each line is an entry. The result is OURS with the lines THEIRS removed from BASE taken out, and the lines THEIRS added
inserted after the nearest preceding THEIRS line that is in the result (the end of the file if none). A line both sides
added is kept once. Two lines that differ only in leading or trailing whitespace are the same row (m7-automerge2: a
re-indented row on one side): rows are compared stripped, and the result keeps OURS's text of a row. Structural lines
(m7-automerge2fix: only blank lines, lines of braces and punctuation such as `}` or `};`, and preprocessor conditionals such
as `#endif`) may repeat; they are kept as OURS has them and are never anchors. Any other line that repeats in a side must
repeat the same number of times in BASE, OURS and THEIRS (a code line such as `return 0;` neither side touched): it is then
kept as OURS has it, never removed and never an anchor. Exit 0 and write OUT; exit 1 (nothing written) when a THEIRS-added
line has no anchor or a non-structural line repeats in a side with counts that differ between the three (a row repeated in
BASE that a side replaced once: which copy went is unknown), so the orchestrator resolves it by hand.
"""
import re
import sys
from collections import Counter

STRUCTURAL = re.compile(r"^(?:[{}()\[\];,\\\s]*|#\s*(?:if|ifdef|ifndef|elif|else|endif)\b.*)$")


def structural(k):
    """True for a stripped line that is structure, not an entry: blank, braces/punctuation only, a preprocessor conditional."""
    return bool(STRUCTURAL.match(k))


def merge(base, ours, theirs):
    """Return (result lines, None) or (None, reason)."""
    key = str.strip
    # Structural lines (`}`, blank, `#endif`) repeat; they are never entries: kept as OURS has them, never anchors. Another
    # repeated line is exempt only when its count is the same in all three (untouched); else refused (m7-automerge2fix).
    sides = (("BASE", base), ("OURS", ours), ("THEIRS", theirs))
    per = {name: Counter(map(key, lines)) for name, lines in sides}
    repeated = {k for c in per.values() for k in c if structural(k)}
    for name, _ in sides:
        for k, n in per[name].items():
            if n > 1 and k not in repeated:
                if len({per[x][k] for x, _ in sides}) != 1:
                    return None, f"entry repeated in {name}: {k!r}"
                repeated.add(k)
    bset, tset = set(map(key, base)), set(map(key, theirs))
    removed_by_theirs = {k for k in bset - tset if k not in repeated}
    result = [line for line in ours if key(line) not in removed_by_theirs]
    present = {key(line) for line in result}
    for i, line in enumerate(theirs):
        k = key(line)
        if k in bset or k in present or k in repeated:
            continue
        anchor = None
        for j in range(i - 1, -1, -1):
            a = key(theirs[j])
            if a in present and a not in repeated:
                anchor = a
                break
        if anchor is None:
            return None, f"no anchor for {line!r}"
        at = len(result) - 1 - [key(x) for x in result][::-1].index(anchor)
        result.insert(at + 1, line)
        present.add(k)
    return result, None


def main(base_p, ours_p, theirs_p, out_p):
    base, ours, theirs = (open(p).read().splitlines() for p in (base_p, ours_p, theirs_p))
    result, why = merge(base, ours, theirs)
    if result is None:
        print(f"regmerge: {why}")
        return 1
    with open(out_p, "w") as f:
        f.write("\n".join(result) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:5]))
