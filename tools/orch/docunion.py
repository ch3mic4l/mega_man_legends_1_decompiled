#!/usr/bin/env python3
"""Refuse a `git merge-file --union` result for docs/naming.md or docs/naming-log.md that copies a section or a row (m7-uniondup1).

usage: docunion.py BASE OURS THEIRS UNION [BASE2 ...]   (the merge stages and the merged file; exit 0 ok, 1 refused, 2 usage/read error)

`tools/orch/mergetip.sh` resolves a conflict in these files with `git merge-file --union`, which keeps both sides of every conflict
hunk. When both sides hold the same lines in a hunk (a section the lane already merged from master, next to new text that differs),
the union keeps both copies: t353 (2026-11-24 12:30, merged as 42fe69e015) put `### m7-stgapply38 r1` into docs/naming.md twice in
full, and each lane's Step 0 merge then carried the copy on.

Counted lines are the heading lines (`#` to `######`) and every other non-blank line except a table separator (`|---|---|`). A
line the union holds more times than the larger of OURS and THEIRS is refused when either
- (a) it is a line each side holds at most once (a row, a section's own heading or prose): two sides that both hold one copy merge
  to one copy, whatever BASE holds (the clean merges that copied naming-log.md sections had it once on each side, none in BASE); or
- (b) the union holds it more times than a three-way merge can produce (OURS + THEIRS - BASE: the copies each side added, kept).
A line held more than once on a side (a table header `| Address | Name | Kind | Source |`, a `### Fix round 1` heading) is only
held to (b), so two sides that each append their own new section with the same table header still merge. A copy already in OURS or
THEIRS is never counted against the merge (those are cleaned apart, in a docs commit). The cost of (a): two sides that each add the
same new boilerplate line for the first time are refused, and the orchestrator resolves that merge by hand.

mergetip.sh runs it twice: on the union of a conflicted file (stage 1 is BASE), and on the staged result of every merge that changed
either file, conflicted or clean (a clean three-way merge copied the naming-log.md sections: m7-uniondup1 measured 23 such merges).
For the second run with more than one merge base (criss-cross), each base is given and a line's BASE count is the smallest of them
(the bound is then the most lenient one, so no base choice refuses a merge another base would pass)."""
import re
import sys
from collections import Counter

SEPARATOR = re.compile(r"\s*\|?(\s*:?-+:?\s*\|)+\s*(:?-+:?\s*)?")


def counted(line):
    s = line.strip()
    return bool(s) and not SEPARATOR.fullmatch(s)


def count(text):
    return Counter(line for line in text.split("\n") if counted(line))


def excess(base, ours, theirs, union, *more_bases):
    """[(line, union count, allowed count)] for every line the union holds more often than either side and the three-way bound."""
    o, t, u = count(ours), count(theirs), count(union)
    bases = [count(x) for x in (base, *more_bases)]
    b = Counter({line: min(c[line] for c in bases) for line in u})
    out = []
    for line, n in u.items():
        most = max(o[line], t[line])
        if n <= most:
            continue
        allowed = most if most <= 1 else max(most, o[line] + t[line] - b[line])
        if n > allowed:
            out.append((line, n, allowed))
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
    for line, n, allowed in bad:
        kind = "heading" if line.lstrip().startswith("#") else "line"
        print(f"docunion: {kind} {n} times in the union, at most {allowed} allowed: {line[:160]}")
    if bad:
        print(f"docunion: REFUSED: {len(bad)} line(s) copied by the union")
        return 1
    print("docunion: ok (no heading or line copied by the union)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
