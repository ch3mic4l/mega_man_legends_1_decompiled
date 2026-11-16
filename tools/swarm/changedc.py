#!/usr/bin/env python3
"""changedc.py ORIG NEW FUNC... : the C functions of NEW (other than FUNC...) whose text changed against ORIG, or that use a name on a declaration/typedef line
that ORIG had outside the function bodies and NEW no longer has (swarm.sh finish's 'already C' re-check). Prints them on one line."""
import re, sys
# a function is func_<ADDR> until it is named (docs/naming.md): any identifier is a definition's name (names1)
def bodies(p):
    t = open(p).read(); d = {}
    for m in re.finditer(r"^[A-Za-z][^;{}\n]*\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\([^;{}]*\)\s*\{(?:[^\n]*\}[ \t]*$|.*?^\})", t, re.M | re.S):
        d[m.group(1)] = m.group(0)
    return d
a, b = bodies(sys.argv[1]), bodies(sys.argv[2])
out = [fn for fn in b if fn in a and a[fn] != b[fn] and fn not in sys.argv[3:]]
def outside(p, d):
    t = open(p).read()
    for v in d.values(): t = t.replace(v, "")
    return set(l.strip() for l in t.splitlines() if l.strip() and not l.startswith("INCLUDE_ASM"))
gone = outside(sys.argv[1], a) - outside(sys.argv[2], b)
names = set(n for l in gone for n in re.findall(r"\b(?:D_[0-9A-Fa-f]+|jtbl_\w+|func_[0-9A-Fa-f]+|[A-Z][A-Za-z0-9_]*[a-z][A-Za-z0-9_]*)\b", l))
out += [fn for fn in b if fn in a and fn not in out and fn not in sys.argv[3:] and any(re.search(r"\b" + n + r"\b", b[fn]) for n in names)]
print(" ".join(out))
