#!/usr/bin/env python3
"""Check a merged functest registry (src/pc/functest/functest.h or main.c) against both sides' registered tests (m7-sceneal1).

    regcheck.py BASE OURS THEIRS MERGED

The four files are texts of one registry file: the merge base, the two sides and the merged result. The registered tests of
each are read from its preprocessed text (`gcc -E -P -nostdinc`, its `#include` lines taken out first), so a comment, a
backslash-continued comment or an `#if 0` block registers nothing: functest.h registers `void functest_NAME(void);`, main.c a
table row `{"NAME", functest_NAME}`. The merged set must be the union of the two sides' sets, less the tests a side removed
from BASE (with nothing removed, the plain union). Exit 0 when it is; 1 with the missing and the extra names when not, so
tools/orch/mergetip.sh stops the merge for a hand resolve (m7-harden8fix4 r1 review P2 #1: tools/orch/regmerge.py can put a
side's added entry inside a backslash-continued comment, which compiles and drops the test); 2 when a text cannot be
preprocessed.
"""
import os
import re
import subprocess
import sys

DECL = re.compile(r"\bvoid\s+functest_(\w+)\s*\(\s*void\s*\)\s*;")
ROW = re.compile(r'\{\s*"([^"\\]*)"\s*,\s*functest_(\w+)\s*\}')
INCLUDE = re.compile(r"^\s*#\s*include\b.*$", re.M)
CPP = os.environ.get("REGCHECK_CPP", "gcc")


def preprocess(text: str) -> str:
    """The text as the compiler sees it, without its includes (their names stay unexpanded: nothing here needs them)."""
    res = subprocess.run([CPP, "-E", "-P", "-nostdinc", "-x", "c", "-"], input=INCLUDE.sub("", text), text=True,
                         capture_output=True)
    if res.returncode:
        raise ValueError(res.stderr.strip() or f"{CPP} exit {res.returncode}")
    return res.stdout


def registered(text: str) -> set:
    """The registered tests of a functest.h or main.c text: the table rows when it has any, else the declarations."""
    out = preprocess(text)
    rows = ROW.findall(out)
    if rows:
        return {f"{name}={fn}" for name, fn in rows}
    return set(DECL.findall(out))


def expected(base: set, ours: set, theirs: set) -> set:
    return (ours | theirs) - (base - ours) - (base - theirs)


def check(base_t: str, ours_t: str, theirs_t: str, merged_t: str) -> tuple:
    """(missing, extra) of the merged text's registered tests against the expected set."""
    b, o, t, m = (registered(x) for x in (base_t, ours_t, theirs_t, merged_t))
    want = expected(b, o, t)
    return sorted(want - m), sorted(m - want)


def main(argv):
    if len(argv) != 4:
        print(__doc__.split("\n\n")[1].strip(), file=sys.stderr)
        return 2
    try:
        texts = [open(p, errors="replace").read() for p in argv]
        missing, extra = check(*texts)
    except (OSError, ValueError) as e:
        print(f"regcheck: cannot read the registered tests: {e}")
        return 2
    if missing or extra:
        for name in missing:
            print(f"regcheck: missing from the merged registry: {name}")
        for name in extra:
            print(f"regcheck: in the merged registry but on neither side: {name}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
