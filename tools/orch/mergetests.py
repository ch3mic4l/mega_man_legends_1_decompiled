#!/usr/bin/env python3
"""The pytest files a merge touches (m7-mergetests1): mergetip.sh runs them after `make pc`, so a merged tip that breaks a test fails at
the merge, not at the next gate (gate 155: t171's `include/psyq/libgpu.h` broke tests/test_ps1_macro_identity.py, t183's Makefile
recipe broke tests/test_configure_pc.py; the automerge ran no pytest).

Selection, from the paths the merge changes (merge base -> the staged merged tree, both sides, renames as delete + add):
  (a) a changed tests/test_*.py file itself (when the merged tree still has it), the gate's long suites too;
  (b) a test file that names a changed path: its repo path, or its basename (`libgpu.h`, `Makefile`, `configure.py`); a changed .py
      file also by its module (`import x`, `from x import`, `"x"` for tools/x.py, as tests do with sys.path.insert); a basename that
      every tree has many of (`README.md`, `__init__.py`, ...) counts by its full path only.
Rule (b) leaves out the gate's own exclusions (test_team_sh.py, test_session_cycle.py, test_pc_shutdown.py: the long orchestration
suites and the pc-san cases); rule (a) takes them (m7-mergetests1fix), test_pc_shutdown.py with the gate's filter `-k 'not san'` in a
pytest call of its own (FILTERS; its pc-san cases stay with the gate, logged). The run is capped (default 600 s, MERGETESTS_CAP overrides;
the cap is also the hard timeout of the whole run): each file costs its seconds in TIMES (.team/orch/pytest-times.tsv, `secs<TAB>file`,
as the gate records) or 10 s (LONG_SECS for the two long suites). The files run in order: the changed test files first, then the rest,
each group in stored-time order (cheapest first, then by name). Over the cap, the files are taken in that order while they fit; without
TIMES only the changed test files are (at 10 s each, or LONG_SECS), none of the rest; every file left out is logged as
`mergetests: skipped FILE (cap N s; the gate covers it)`. The pytest calls keep that order: a run of plain files is one call, a filtered
file a call of its own where it stands; each call's timeout is what is left of the cap, and once it is used up no call starts (the run
fails with `timeout: the N s cap was used up before FILES started`; m7-orchharden1).

usage: mergetests.py --base REV [--cap SECS] [--times TSV] [--failed FILE] [--dry-run]
exit 0: no selection, or every selected test passed; 1: a test failed (the ids `tests/x.py::name` one per line in FILE and on the last
stdout line), or the run hit its hard timeout (the cap); 2: usage or git error.
MERGETESTS_PYTEST overrides the pytest command (default: tools/mml_temp.py run --grace 30 --timeout T+40 pytest .venv/bin/python -m
pytest; the extra 40 s are a backstop only).

At the cap (m7-orchtool1; t232 and gate 163 on 2026-11-21): this script owns the deadline. It sends SIGINT to the pytest call's process
group first, so pytest runs its finally blocks and fixture teardown (a killed tests/test_configure.py shifted-tree test had left
build/us-pytest-shift behind), waits up to GRACE (30) s, then SIGKILLs the group. pytest runs with -v, so the progress names each test
as it starts: the INCONCLUSIVE line names the test that was running when the cap hit. Any FAILED/ERROR outcome (-v) or F/E progress
character (-q output) seen before the cap makes the run FAILED, never INCONCLUSIVE.
"""
import argparse
import os
from pathlib import Path
import re
import shlex
import signal
import subprocess
import sys
import time

DEFAULT_CAP = 600.0
DEFAULT_SECS = 10.0
EXCLUDED = {"tests/test_team_sh.py", "tests/test_session_cycle.py", "tests/test_pc_shutdown.py"}
FILTERS = {"tests/test_pc_shutdown.py": "not san"}      # a changed file run with the gate's -k filter (gate_pytest.sh)
LONG_SECS = {"tests/test_team_sh.py": 600.0, "tests/test_session_cycle.py": 120.0}   # their cost without a stored time
GENERIC = {"README.md", "__init__.py", "conftest.py", "Makefile.in", "CMakeLists.txt", "index.md", ".gitignore", "main.c", "main.py"}
TEST = re.compile(r"tests/test_[^/]*\.py")
GRACE = 30.0          # seconds from the SIGINT at the cap to SIGKILL
BACKSTOP = 40.0       # mml_temp's own --timeout is the cap plus this: it never fires before GRACE has run out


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
        if TEST.fullmatch(p) and p in tests:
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
    """(run, skipped) for SELECTED ({file: reason}): run in order, the changed files first, each group cheapest first by TIMES; all of
    them when they fit the cap, else taken in that order while they fit (without TIMES, the changed files only)."""
    cost = {f: (times or {}).get(f, LONG_SECS.get(f, DEFAULT_SECS)) for f in selected}
    order = sorted(selected, key=lambda f: (selected[f] != "changed", cost[f], f))
    if sum(cost.values()) <= cap:
        return order, []
    run, total = [], 0.0
    for f in order:
        if (times is not None or selected[f] == "changed") and total + cost[f] <= cap:
            run.append(f)
            total += cost[f]
    return run, sorted(set(selected) - set(run))


def pytest_cmd(timeout):
    """The pytest command for one call that this script stops after TIMEOUT seconds (run_call); mml_temp gets a SIGINT grace of GRACE
    and a backstop timeout BACKSTOP s later (MERGETESTS_PYTEST overrides, without either)."""
    cmd = os.environ.get("MERGETESTS_PYTEST")
    if cmd:
        return shlex.split(cmd)
    return [sys.executable, "tools/mml_temp.py", "run", "--grace", f"{GRACE:g}", "--timeout", f"{round(timeout + BACKSTOP, 3):g}",
            "pytest", ".venv/bin/python", "-m", "pytest"]


def run_call(cmd, timeout):
    """(returncode, stdout, stderr, hit the cap) for CMD stopped at TIMEOUT: SIGINT to its process group, GRACE s, then SIGKILL."""
    p = subprocess.Popen(cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL,
                         start_new_session=True)
    try:
        out, err = p.communicate(timeout=timeout)
        return p.returncode, out, err, False
    except subprocess.TimeoutExpired:
        pass
    for sig, wait in ((signal.SIGINT, GRACE), (signal.SIGKILL, 10.0)):
        try:
            os.killpg(p.pid, sig)
        except ProcessLookupError:
            pass
        try:
            out, err = p.communicate(timeout=wait)
            return p.returncode, out, err, True
        except subprocess.TimeoutExpired:
            pass
    p.kill()            # a descendant outside the group still holds the pipes: take what was read and go on
    out, err = p.communicate()
    return p.returncode, out, err, True


FAILED = re.compile(r"^(?:FAILED|ERROR) (tests/\S+?)(?: - .*)?$", re.M)
NODE = re.compile(r"^(tests/\S+?::\S+)(?:[ \t]+(PASSED|FAILED|ERROR|SKIPPED|XFAIL|XPASS)\b)?", re.M)    # a -v progress line
QUIET = re.compile(r"^(tests/\S+\.py )?([.FEsxX]+)[ \t]*(?:\[\s*\d+%\])?[ \t]*$", re.M)                 # a -q progress line


def progress(stdout):
    """(failed ids, running test or None) from a pytest run's progress: -v outcome words name the failed tests, a test line with no
    outcome yet is the one running; -q progress characters F/E count as a failure without an id."""
    bad, running = [], None
    for m in NODE.finditer(stdout):
        node, outcome = m.group(1), m.group(2)
        if outcome in ("FAILED", "ERROR"):
            bad.append(node)
        running = None if outcome else node
    if not bad:
        for m in QUIET.finditer(stdout):
            if "F" in m.group(2) or "E" in m.group(2):
                bad.append(f"{(m.group(1) or 'pytest progress ').strip()} showed {'F' if 'F' in m.group(2) else 'E'} before the cap")
                break
    return list(dict.fromkeys(bad)), running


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
    for f in run:
        print(f"mergetests: selected {f} ({sel[f]})" + (f" with -k '{FILTERS[f]}' (its other cases: the gate)" if f in FILTERS else ""))
    for f in skipped:
        print(f"mergetests: skipped {f} (cap {a.cap:g} s; the gate covers it)")
    if a.failed:
        Path(a.failed).write_text("")
    if not run:
        print(f"mergetests: no test to run ({len(paths)} changed paths, {len(sel)} selected)")
        return 0
    if a.dry_run:
        return 0
    # the calls in plan order (changed first, then stored time): each run of plain files is one call, a filtered file a call of its own
    # where it stands (m7-orchharden1); together within the cap: each call gets what is left, and none starts once it is used up
    calls = []
    for f in run:
        if f in FILTERS:
            calls.append(["-k", FILTERS[f], f])
        elif calls and "-k" not in calls[-1]:
            calls[-1].append(f)
        else:
            calls.append([f])
    deadline = time.monotonic() + a.cap
    ids = []
    for files in calls:
        left = deadline - time.monotonic()
        if left <= 0:
            rest = files[2:] if files[0] == "-k" else files
            ids.append(f"timeout: the {a.cap:g} s cap was used up before {' '.join(rest)} started")
            break
        left = round(left, 3)
        rc, out, err, capped = run_call([*pytest_cmd(left), "-v", "-p", "no:cacheprovider", "-rfE", *files], left)
        sys.stdout.write(out[-20000:])
        sys.stdout.write(err[-4000:])
        capped = capped or rc == 124
        if rc != 0 or capped:
            bad, running = progress(out)
            found = list(dict.fromkeys(FAILED.findall(out) + bad))
            if capped and not found:
                # the cap ran out with no failure seen: inconclusive, not a failure (t193/t194 2026-11-20 aborted on bare timeouts);
                # the merge goes on and the gate runs the full suite
                print(f"mergetests: INCONCLUSIVE timeout after {left} s with no failure (running: {running or 'not known'}; "
                      f"stopped with SIGINT, SIGKILL after {GRACE:g} s); the gate covers the rest")
                return 0
            if capped:
                print(f"mergetests: the {left} s cap hit (running: {running or 'not known'}) after a failure; the run FAILED")
            ids += found or [f"pytest exit {rc}"]
            break
    if not ids:
        print(f"mergetests: {len(run)} test files passed")
        return 0
    if a.failed:
        Path(a.failed).write_text("".join(i + "\n" for i in ids))
    print("mergetests: FAILED " + " ".join(ids))
    return 1


if __name__ == "__main__":
    sys.exit(main())
