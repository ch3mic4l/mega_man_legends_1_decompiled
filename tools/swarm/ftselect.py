#!/usr/bin/env python3
"""ftselect.py UNIT FILE [--slow-over S] [--main src/pc/functest/main.c] [--times build/pc/functest-times.json]   (m7-swpipe, part 2; local orchestration)

The functests the daemon runs PER PATCH for a change to FILE (src/ovl/UNIT/....c), one name per line. Of the tests named `UNIT_*` in main.c (the daemon calls it with --slow-over 0: only the second kind):
  - every test whose last full run took S seconds or less (default 30), or that has no recorded time, and
  - every test, slow or not, whose function under test is DEFINED in FILE (a change to the function's own file always runs its test).
The slow tests of the other files of the unit (st05 has eight of 30-240 s: one single test takes 2 CPU minutes, 7 wall minutes on a loaded machine) wait for the
full run, which runs all of the unit's tests. Same idea as tools/pc/functest_select.py's quick tier, restricted to the unit's own names."""
import argparse, json, os, re, sys


def defines(src, func):
    """FUNC has a DEFINITION (not just a prototype or a call) in SRC"""
    for m in re.finditer(r"^[A-Za-z_][\w \t\*]*[ \t\*]%s[ \t]*\(" % func, src, re.M):
        i, depth = m.end(), 1
        while i < len(src) and depth:
            depth += {"(": 1, ")": -1}.get(src[i], 0); i += 1
        if re.match(r"\s*\{", src[i:i + 40]):
            return True
    return False


def select(unit, path, main_c, times, slow_over=30.0):
    names = re.findall(r'"(%s_[A-Za-z0-9_]+)"' % re.escape(unit), open(main_c).read())
    names = list(dict.fromkeys(names))
    try:
        t = json.load(open(times))
    except (OSError, ValueError):
        t = {}
    src = open(path).read() if os.path.exists(path) else ""
    out = []
    for n in names:
        m = re.match(r"^%s_(func_[0-9A-Fa-f]{8})(?:_dbl)?$" % re.escape(unit), n)
        defined = bool(m) and defines(src, m.group(1))
        if defined or n not in t or t[n] <= slow_over:
            out.append(n)
    return out


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("unit"); ap.add_argument("file")
    ap.add_argument("--slow-over", type=float, default=30.0)
    ap.add_argument("--main", default="src/pc/functest/main.c")
    ap.add_argument("--times", default="build/pc/functest-times.json")
    a = ap.parse_args()
    if not os.path.exists(a.times):    # the integration tree has no pc-test history of its own: take the main checkout's
        a.times = os.path.expanduser("~/MML1/build/pc/functest-times.json")
    print("\n".join(select(a.unit, a.file, a.main, a.times, a.slow_over)))
