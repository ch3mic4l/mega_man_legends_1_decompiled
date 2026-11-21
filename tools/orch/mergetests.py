#!/usr/bin/env python3
"""The pytest files a merge touches (m7-mergetests1): mergetip.sh runs them after `make pc`, so a merged tip that breaks a test fails at
the merge, not at the next gate (gate 155: t171's `include/psyq/libgpu.h` broke tests/test_ps1_macro_identity.py, t183's Makefile
recipe broke tests/test_configure_pc.py; the automerge ran no pytest).

Selection, from the paths the merge changes (merge base -> the staged merged tree, both sides, renames as delete + add):
  (a) a changed tests/test_*.py file itself (when the merged tree still has it);
  (b) a test file that names a changed path: its repo path, or its basename (`libgpu.h`, `Makefile`, `configure.py`); a changed .py
      file also by its module (`import x`, `from x import`, `"x"` for tools/x.py, as tests do with sys.path.insert); a basename that
      every tree has many of (`README.md`, `__init__.py`, ...) counts by its full path only.
The gate's own exclusions stay out (test_team_sh.py, test_session_cycle.py, test_pc_shutdown.py: the long orchestration suites and the
pc-san cases). The run is capped (default 600 s, MERGETESTS_CAP overrides): each file costs its seconds in TIMES (.team/orch/
pytest-times.tsv, `secs<TAB>file`, as the gate records) or 10 s; a selection over the cap runs the files cheapest first while they fit
when TIMES exists, and none without it; every file left out is logged as `mergetests: skipped FILE (cap; the gate covers it)`.

usage: mergetests.py --base REV [--cap SECS] [--times TSV] [--failed FILE] [--dry-run]
exit 0: no selection, or every selected test passed; 1: a test failed (the ids `tests/x.py::name` one per line in FILE and on the last
stdout line), or the run hit its hard timeout (twice the cap); 2: usage or git error.
MERGETESTS_PYTEST overrides the pytest command (default: tools/mml_temp.py run --timeout T pytest .venv/bin/python -m pytest).
"""
import argparse
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

DEFAULT_CAP = 600.0
DEFAULT_SECS = 10.0
EXCLUDED = {"tests/test_team_sh.py", "tests/test_session_cycle.py", "tests/test_pc_shutdown.py"}
GENERIC = {"README.md", "__init__.py", "conftest.py", "Makefile.in", "CMakeLists.txt", "index.md", ".gitignore", "main.c", "main.py"}
TEST = re.compile(r"tests/test_[^/]*\.py")


def git(*args):
    return subprocess.run(["git", *args], text=True, capture_output=True, check=True).stdout


def changed_paths(base):
    """Paths that differ between BASE and the staged (merged) tree: each side's changes; a rename as both its paths."""
    return [p for p in git("diff", "--cached", "--name-only", "--no-renames", "-z", base).split("\0") if p]


def patterns(path):
    """The regexes that make a test file name PATH."""
    name = Path(path).name
    pats = [re.escape(path)]
    if name not in GENERIC:
        pats.append(r"(?<![\w.-])" + re.escape(name) + r"(?![\w-])")
        if name.endswith(".py"):
            mod = re.escape(name[:-3])
            pats.append(rf"^\s*(?:import|from)\s+(?:[\w.]+\.)?{mod}\b")
            pats.append(rf"^\s*from\s+[\w.]+\s+import\s+(?:.*[\s,(])?{mod}\b")
            pats.append(rf"""["']{mod}["']""")
    return [re.compile(p, re.M) for p in pats]


def select(paths, tests):
    """{test file: reason} for changed PATHS among TESTS ({repo path: text})."""
    out = {}
    for p in paths:
        if TEST.fullmatch(p) and p in tests and p not in EXCLUDED:
            out.setdefault(p, "changed")
    for p in paths:
        pats = patterns(p)
        for t, text in tests.items():
            if t not in out and t != p and t not in EXCLUDED and any(r.search(text) for r in pats):
                out[t] = f"names {p}"
    return out


def load_times(path):
    times = {}
    try:
        for line in Path(path).read_text().splitlines():
            secs, _, f = line.partition("\t")
            try:
                times[f.strip()] = float(secs)
            except ValueError:
                pass
    except OSError:
        return None
    return times


def plan(selected, times, cap):
    """(run, skipped): everything when it fits the cap; else, with TIMES, the cheapest first while they fit; without, nothing."""
    cost = {f: (times or {}).get(f, DEFAULT_SECS) for f in selected}
    if sum(cost.values()) <= cap:
        return sorted(selected), []
    if times is None:
        return [], sorted(selected)
    run, total = [], 0.0
    for f in sorted(selected, key=lambda f: (cost[f], f)):
        if total + cost[f] <= cap:
            run.append(f)
            total += cost[f]
    return sorted(run), sorted(set(selected) - set(run))


FAILED = re.compile(r"^(?:FAILED|ERROR) (tests/\S+?)(?: - .*)?$", re.M)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--base", required=True, help="the merge base")
    ap.add_argument("--cap", type=float, default=float(os.environ.get("MERGETESTS_CAP") or DEFAULT_CAP))
    ap.add_argument("--times", default=".team/orch/pytest-times.tsv")
    ap.add_argument("--failed", help="write the failing test ids here")
    ap.add_argument("--dry-run", action="store_true", help="print the selection only")
    a = ap.parse_args(argv)
    try:
        paths = changed_paths(a.base)
        files = [f for f in git("ls-files", "-z", "--", "tests/test_*.py").split("\0") if TEST.fullmatch(f)]
    except subprocess.CalledProcessError as e:
        print(f"mergetests: git failed: {e.stderr.strip()[:200]}")
        return 2
    tests = {f: Path(f).read_text(errors="replace") for f in files if Path(f).is_file()}
    sel = select(paths, tests)
    run, skipped = plan(sel, load_times(a.times), a.cap)
    for f in sorted(sel):
        print(f"mergetests: {'selected' if f in run else 'skipped '} {f} ({sel[f]})")
    for f in skipped:
        print(f"mergetests: skipped {f} (cap {a.cap:g} s; the gate covers it)")
    if a.failed:
        Path(a.failed).write_text("")
    if not run:
        print(f"mergetests: no test to run ({len(paths)} changed paths, {len(sel)} selected)")
        return 0
    if a.dry_run:
        return 0
    hard = int(2 * a.cap)
    cmd = os.environ.get("MERGETESTS_PYTEST")
    cmd = shlex.split(cmd) if cmd else [sys.executable, "tools/mml_temp.py", "run", "--timeout", str(hard), "pytest",
                                        ".venv/bin/python", "-m", "pytest"]
    p = subprocess.run([*cmd, "-q", "-p", "no:cacheprovider", "-rfE", *run], text=True, capture_output=True, stdin=subprocess.DEVNULL)
    sys.stdout.write(p.stdout[-20000:])
    sys.stdout.write(p.stderr[-4000:])
    if p.returncode == 0:
        print(f"mergetests: {len(run)} test files passed")
        return 0
    ids = list(dict.fromkeys(FAILED.findall(p.stdout)))
    if p.returncode == 124:
        ids = ids or [f"timeout after {hard} s"]
    ids = ids or [f"pytest exit {p.returncode}"]
    if a.failed:
        Path(a.failed).write_text("".join(i + "\n" for i in ids))
    print("mergetests: FAILED " + " ".join(ids))
    return 1


if __name__ == "__main__":
    sys.exit(main())
