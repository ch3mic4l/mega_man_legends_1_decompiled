#!/usr/bin/env python3
"""treemtime.py TREE [BASE]   give every tracked file of TREE that is byte-identical in BASE (default ~/MML1-swarmw) BASE's mtime, so the
build state linked from BASE (build/, expected/, build.ninja) is not seen as stale by ninja (tools/diff.py refuses an out-of-date
expected object). Files that differ keep their own (new) mtime: ninja then rebuilds nothing, it only reports them dirty, as in BASE."""
import filecmp, os, subprocess, sys
tree = sys.argv[1]; base = sys.argv[2] if len(sys.argv) > 2 else os.path.expanduser("~/MML1-swarmw")
files = subprocess.run(["git", "-C", tree, "ls-files", "-z"], capture_output=True, check=True).stdout.decode().split("\0")
n = same = 0
for f in filter(None, files):
    a, b = os.path.join(tree, f), os.path.join(base, f)
    if os.path.islink(a) or not os.path.isfile(a) or not os.path.isfile(b):
        continue
    n += 1
    if filecmp.cmp(a, b, shallow=False):
        st = os.stat(b); os.utime(a, ns=(st.st_atime_ns, st.st_mtime_ns)); same += 1
print(f"{tree}: {same} of {n} tracked files take the base's mtime")
