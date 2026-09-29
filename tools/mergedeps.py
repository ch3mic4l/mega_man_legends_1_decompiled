#!/usr/bin/env python3
"""Merges make-style depfiles (cpp -MD, gas --MD) into one that ninja's `deps = gcc` can read.

Usage: mergedeps.py OUT.d IN.d... The inputs are deleted once merged. All inputs must name the same
target; the output is `target: dep dep ...` with each prerequisite once, in first-seen order.
"""
import re
import sys
from pathlib import Path


def parse(text):
    """(targets, prerequisites) of one depfile; handles `\\` continuations and `\\ ` escapes."""
    text = text.replace("\\\r\n", " ").replace("\\\n", " ")
    parts = re.split(r"(?<!\\):(?=\s|$)", text, maxsplit=1)
    head, rest = (parts + [""])[:2]
    split = lambda t: [w.replace("\\ ", " ") for w in re.split(r"(?<!\\)\s+", t.strip()) if w]
    return split(head), split(rest)


def merge(texts):
    target, deps = None, {}
    for text in texts:
        targets, prereqs = parse(text)
        if len(targets) != 1:
            raise ValueError(f"expected one target, got {targets}")
        if target is not None and targets[0] != target:
            raise ValueError(f"targets differ: {target} vs {targets[0]}")
        target = targets[0]
        deps.update(dict.fromkeys(prereqs))
    if target is None:
        raise ValueError("no depfiles given")
    return f"{target}: " + " ".join(d.replace(" ", "\\ ") for d in deps) + "\n"


def main(argv):
    out, ins = Path(argv[1]), [Path(a) for a in argv[2:]]
    out.write_text(merge([p.read_text() for p in ins]))
    for p in ins:
        p.unlink()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
