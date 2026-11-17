#!/usr/bin/env python3
"""swarm.sh finish guard (b): a C function definition of the original file must still be there in the new one, unless the batch lists it.
Usage: defgone.py ORIG NEW [FUNC...]   exit 1 and one line per vanished definition.
A definition is a line at column 0 that ends a prototype with '{' (the first line of a function body); the name is the identifier before the '('.
Counts a function turned back into INCLUDE_ASM as vanished too (the batch only ever turns INCLUDE_ASM into C)."""
import re, sys

def defs(path):
    t = open(path).read()
    out = set()
    lines = t.splitlines()
    for i, l in enumerate(lines):
        if not l or l[0] in " \t#/}*" or l.startswith("INCLUDE_"):
            continue
        # join a prototype that continues over lines until its '{' or ';'
        j, s = i, l
        while j + 1 < len(lines) and "{" not in s and ";" not in s and j - i < 6:
            j += 1; s += " " + lines[j].strip()
        m = re.match(r"^(?!(?:typedef|extern|return|if|for|while|switch|else|do|struct|union|enum)\b)[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", s)
        if m:
            out.add(m.group(1))
    return out

if len(sys.argv) < 3:
    print(__doc__); sys.exit(2)
orig, new, batch = defs(sys.argv[1]), defs(sys.argv[2]), set(sys.argv[3:])
gone = sorted(f for f in orig - new if f not in batch)
for f in gone:
    print(f"GONE: the C definition of {f} is no longer in the file (and is not in your batch): put it back as it was")
sys.exit(1 if gone else 0)
