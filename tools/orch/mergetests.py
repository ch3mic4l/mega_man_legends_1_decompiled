#!/usr/bin/env python3
"""The pytest files a merge touches (m7-mergetests1): mergetip.sh runs them after `make pc`, so a merged tip that breaks a test fails at
the merge, not at the next gate (gate 155: t171's `include/psyq/libgpu.h` broke tests/test_ps1_macro_identity.py, t183's Makefile
recipe broke tests/test_configure_pc.py; the automerge ran no pytest).

Selection, from the paths the merge changes (base revision -> the index, including a checked-out merge commit, renames as delete + add):
  (a) a changed tests/test_*.py file itself (when the merged tree still has it), the gate's long suites too;
  (b) a test file that names a changed path: its repo path, or its basename (`libgpu.h`, `Makefile`, `configure.py`); a changed .py
      file also by its module (`import x`, `from x import`, `"x"` for tools/x.py, as tests do with sys.path.insert); a basename that
      every tree has many of (`README.md`, `__init__.py`, ...) counts by its full path only;
  (b2) a test file that names a DIRECTORY holding a changed path (m7-baselinered1: tests/test_lint_baseline.py names
      `config/lint_baseline` and missed t1146's st00 file): a path token of two or more parts (`config/lint_baseline`, with or
      without a trailing `/`) that a changed path starts with, plus `/`; reason `names DIR/ (holds PATH)`. A bare top folder
      (`tools/`, `src/`) never counts: tree scanners over such a folder are rule (c); nor does a token on a `sys.path` line (an
      import folder such as `tools/pc`: its modules select by rule (b));
  (c) a tree-scanning test (SCANS: it asserts over every tracked file under a prefix and names none of them) when a changed path
      starts with one of its prefixes, reason `scans PREFIX` (m7-mergesel1).
Rules (b) and (c) leave out the gate's own exclusions (test_team_sh.py, test_session_cycle.py, test_pc_shutdown.py: the long orchestration
suites and the pc-san cases); rule (a) takes them (m7-mergetests1fix), test_pc_shutdown.py with the gate's filter `-k 'not san'` in a
pytest call of its own (FILTERS; its pc-san cases stay with the gate, logged). The cap is a hang guard only. Every selected file runs.
usage: mergetests.py --base REV [--cap SECS] [--times TSV] [--failed FILE] [--dry-run] [--base-compare [--known FILE]]
       mergetests.py --record-known LOG --known FILE [--job ID]
exit 0: no selection, or every selected test passed; 1: a test failed (the ids `tests/x.py::name` one per line in FILE and on the last
stdout line), or the run hit its hard timeout (the cap); 2: usage or git error, or no memory cap could be set (SETUP FAILED);
3 (--base-compare only): NO VERDICT, the BASE run could not start or stopped short of a TIP failure (an MJS GAP, never a pass).

BASE compare (--base-compare; m7-mergebase1, retro 2026-12-14 #2, user ruling: the gate PASSES when the tip adds no failure over BASE
on the same host). Without it the run is strict as before (any failing selected test fails it): `make mergetests-range MT_STRICT=1`.
With it the tip's run goes on past a failing call (every call within the cap), and only when the tip has a failure the SAME selection
(the files of it BASE has) runs again, in the same job on the same host with the same workers, memory cap and cap, in a detached
worktree of BASE (`git worktree add` in a temporary folder; the tree's untracked inputs LINK_DIRS and every submodule whose gitlink is
unchanged can link to this tree, but BASE builds in its own directory; any other submodule is checked out; the worktree is removed
after). Each failing tip node needs matching evidence at BASE for every failed phase, including the qualified exception type
and first nonblank normalized message line. Collection errors always block integration. Missing proof fails. The last line names the new, shared and
BASE-only failures with their counts (`mergetests: N test files passed vs BASE X: 0 new; M shared: ...; K BASE-only: ...` or
`mergetests: FAILED vs BASE X: N new: ...; ...`; --failed gets the new ids only). Each shared failure prints `mergetests: KNOWN DATE MJS
JOB BASE SHA ID` (JOB: $MJS_JOB_ID, else none); --known FILE marks those already listed `(listed)`. The list
(docs/mergetests-known-failures.md) is information, never a skip list: a listed test that fails on the tip only is a new failure.
--record-known LOG appends LOG's KNOWN lines (of MJS job --job when given) to --known as table rows, once per job and id
(mergetip.sh does it on the host after each merge). No verdict (exit 3), never PASS: the BASE worktree or a submodule cannot be set
up, or the BASE run was incomplete (cap, unsettled group, unreadable output). A tip
failure that is no node id (timeout, unsettled, `pytest exit N`, unreadable progress) cannot be compared: FAILED as in strict mode;
so is a TIP run the cap cut off after a failure (m7-mergebase1fix1), with no BASE run. --base is needed by every mode but
--record-known (the merge hook's call names none).
MERGETESTS_PYTEST overrides the pytest command (default: tools/mml_temp.py run --same-group --grace 30 --timeout T+40 pytest
.venv/bin/python -m pytest; the extra 40 s are a backstop only).

Workers (m7-parpytest1, user 2026-11-24 12:10): each pytest call runs with pytest-xdist, `-n N --dist loadgroup` (N = 8;
MERGETESTS_WORKERS overrides; 0 runs serially as before, with no `-n`, no memory cap and the stored times as they are). With
workers, the call runs under a memory cap (MERGETESTS_MEMMAX, default 16G; 0 or `none` turns it off; the desktop ran out of
memory on 2026-11-23): in a systemd user scope (`systemd-run --user --scope -p MemoryMax=M -p MemorySwapMax=0`, no sudo; the
command keeps its pid and process group, so the supervision below is unchanged), else the memory.max the cgroup we run in already
has (an MJS job's container, its -m; m7-mjsgap1: prlimit there broke ASan), else `prlimit --as=M` (each process at most M),
each probed first; when neither works the run stops before pytest with `mergetests: SETUP FAILED: ...` (exit 2; fail closed,
m7-parpytest1fix), and only an explicit 0 or `none` runs uncapped; the summary line names it and the scope's peak memory (mergetests_hook reads the cgroup's memory.peak). Under xdist several tests run at once: the
INCONCLUSIVE line names every test that had started and not finished (the hook's events, else xdist's -v start lines without
their `[gwN] [ NN%] OUTCOME` completion line).

Temporary files (m7-mergecap1): when the temp root (MML_TMPDIR, else ~/.cache/mml-tmp) is on a network filesystem (an MJS farm
node's scratch is NFS), the pytest calls get MML_TMPDIR in a new folder of the first local, not memory-backed candidate (/var/tmp)
with 4 GiB free (MERGETESTS_LOCAL_MIN_KB), so tools/mml_temp.py puts TMPDIR and --basetemp there; the folder is removed when the
run ends and a `mergetests: temp root ...` line names it (or why none fit). MERGETESTS_LOCAL_TMP=0 turns it off; =DIR uses DIR.

At the cap (m7-orchtool1; t232 and gate 163 on 2026-11-21): this script owns the deadline. It sends SIGINT to the pytest call's process
group first, so pytest runs its finally blocks and fixture teardown (a killed tests/test_configure.py shifted-tree test had left
build/us-pytest-shift behind), waits up to GRACE (30) s, then SIGKILLs the group. pytest runs with -v, so the progress names each test
as it starts: the INCONCLUSIVE line names the test that was running when the cap hit. Any FAILED/ERROR outcome (-v) or F/E progress
character (-q output) seen before the cap makes the run FAILED, never INCONCLUSIVE.
m7-orchtool1fix: one supervisor. mml_temp runs pytest with --same-group, in the process group this script started, and this script
returns only once that whole group is gone (after the SIGKILL too, however long it takes); the output goes to files, so a child that
closes its descriptors or leaves them open cannot cut the wait short. The failures and the running test come first from
pytest's own report hooks (tools/orch/pytest_hook/mergetests_hook.py, `-p mergetests_hook`: whole node ids, spaces too, as in
`test_x[MML Coder]`), then from the progress text.
At the cap the active identities are captured before SIGINT teardown finishes their hook events; the result explicitly says
`cut off`, retains those names, and fails the merge even without a failure before the cutoff.
"""
import argparse
import contextlib
import json
import math
import os
from pathlib import Path
import re
import shlex
import shutil
import signal
import subprocess
import sys
import tempfile
import time

DEFAULT_CAP = 10800.0
PART = JOURNAL = None
PRIOR = {}
STREAM = True         # mirror journal rows into the job log (a part's retry reads them); off for tests in the build job
DEFAULT_SECS = 10.0
EXCLUDED = {"tests/test_team_sh.py", "tests/test_session_cycle.py", "tests/test_pc_shutdown.py"}
FILTERS = {"tests/test_pc_shutdown.py": "not san"}      # a changed file run with the gate's -k filter (gate_pytest.sh)
LONG_SECS = {"tests/test_team_sh.py": 600.0, "tests/test_session_cycle.py": 120.0}   # their cost without a stored time
GENERIC = {"README.md", "__init__.py", "conftest.py", "Makefile.in", "CMakeLists.txt", "index.md", ".gitignore", "main.c", "main.py"}
TEST = re.compile(r"tests/test_[^/]*\.py")
# Tests that assert over the committed tree as a whole (they walk `git ls-files`, a glob of a repo folder) and so never name the files
# they cover (m7-mergesel1; t788 broke tests/test_branches.py unselected). A test here is selected, reason `scans PREFIX`, when a
# changed path starts with one of its prefixes. To add one: the test file and the path prefixes its real-tree assertion reads; a test
# the guard pattern in tests/test_orch_mergetests.py finds that is no such scanner goes in that test's NOT_SCANNERS with a reason.
SCANS = {
    "tests/test_vk_shaders.py": ("src/pc/gpu/vk/", "src/pc/gpuvk/"),   # shader consumers against both Ninja generators
    "tests/test_interp_keys.py": ("src/main/", "src/ovl/"),    # all Pool_take_ definitions
    "tests/test_interp_elements.py": ("src/main/", "src/ovl/"),   # every writer of the effect and shadow queues (N9)
    "tests/test_compare_guard.py": ("src/pc/",),                # the fallback list against every line src/pc prints
    "tests/test_elemcensus.py": ("src/main/", "src/ovl/"),        # the table of every place that queues an element (N9)
    "tests/test_branches.py": ("tools/",),                      # no operational "master" literal in tools/**.py, **.sh
    "tests/test_branches_servbot.py": ("config/branches.yaml", "config/servbot.yaml"),   # git.base = integration (m7-cutprep1)
    "tests/test_extentlint.py": ("src/", "include/"),           # every byte buffer mark that stands in src/ and include/ is accepted
    "tests/test_farm_placement.py": ("tools/",),                # no farm-host selection option in any tools/ file
    "tests/test_gatecode.py": ("config/splat.us.",),           # every config/splat.us.*.yaml has the C scan codesnap keys (m7-codesnapkey1)
    "tests/test_gitrec_guard.py": ("tools/", "tests/"),        # no hand-written tab split of git output (m7-toolfix20a)
    "tests/test_gpu_run.py": ("tools/pc/",),                    # no tool of tools/pc/ has the name of one in tools/pc/win/
    "tests/test_mergetests_range.py": ("tools/orch/pytest_hook/",),   # copies the real hook files into its lane fixture
    "tests/test_original_callers.py": ("tools/", "tests/"),     # every caller of original.options and every --play with a renderer has its row
    "tests/test_orch_mergetests.py": ("tests/",),               # its guard reads every tests/test_*.py (m7-mergesel1fix1)
    "tests/test_namingsplit.py": ("docs/naming.md", "docs/naming-log.md", "docs/naming/", "docs/naming-log/"),   # the split, sizes
    "tests/test_pc_skip.py": ("src/main/", "src/ovl/", "src/logo/"),   # every game function that reads the pad is in its table
    "tests/test_permute.py": ("src/",),                         # a real INCLUDE_ASM function of src/**.c is refused
    "tests/test_redux_gtemat.py": ("src/pc/psyq/",),            # no *_table.h of library results in src/pc/psyq/
    "tests/test_release_check.py": ("config/pc_play_",),        # every config/pc_play_seg_*.press file has a milestone
    "tests/test_rename.py": ("src/",),                          # live src/**.c stems; a rename of the real main file in a tree copy
    "tests/test_sink_wiring.py": ("src/pc/", "tests/"),         # drawing sites and C test programs that include other tests
}
DEFAULT_WORKERS = 8   # pytest-xdist workers per call (m7-parpytest1); MERGETESTS_WORKERS overrides, 0 = serial
DEFAULT_MEMMAX = "16G"   # the cap of a call with workers; MERGETESTS_MEMMAX overrides, 0 or none = no cap
PAR_SPEEDUP = 5.0     # serial seconds / wall seconds at DEFAULT_WORKERS workers (m7-parpytest1: the 2026-11-24 merge set)
GRACE = 30.0          # seconds from the SIGINT at the cap to SIGKILL
BACKSTOP = 40.0       # mml_temp's own --timeout is the cap plus this: it never fires before GRACE has run out
# m7-mergecap1: pytest's temporary files leave a network temp root for the first of these that is local (local_tmp)
NETWORK_FS = {"nfs", "nfs4", "cifs", "smb", "smb2", "9p", "ceph", "lustre", "glusterfs", "afs", "unknown"}
LOCAL_CANDIDATES = ("/var/tmp",)
LOCAL_MIN_KB = 4 * 2**20   # 4 GiB free in the candidate (MERGETESTS_LOCAL_MIN_KB overrides)


def git(*args):
    return subprocess.run(["git", *args], text=True, capture_output=True, check=True).stdout


def changed_paths(base):
    """Paths changed since BASE, including both paths of a rename. In a clean worker the index is HEAD."""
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


DIR_TOKEN = re.compile(r"(?<![\w./{}$-])([\w.-]+(?:/[\w.-]+)+)/?(?![\w./-])")


def dir_tokens(text):
    """Path tokens of TEXT with two or more parts (`config/lint_baseline`, `src/ovl/st05/`), without a trailing `/`; lines that
    name `sys.path` (import folders) are left out."""
    return {m.group(1) for line in text.splitlines() if "sys.path" not in line for m in DIR_TOKEN.finditer(line)}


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
    for t, text in tests.items():
        if t in out or t in EXCLUDED:
            continue
        hit = next(((d, p) for d in sorted(dir_tokens(text)) for p in paths if p.startswith(d + "/")), None)
        if hit:
            out[t] = f"names {hit[0]}/ (holds {hit[1]})"
    for t, prefixes in SCANS.items():
        if t in tests and t not in out and t not in EXCLUDED:
            hit = next((q for q in prefixes if any(p.startswith(q) for p in paths)), None)
            if hit:
                out[t] = f"scans {hit}"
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


def speedup(workers):
    """The factor a file's stored serial seconds are divided by with WORKERS xdist workers (1 when serial)."""
    return 1.0 if workers <= 0 else max(1.0, workers * PAR_SPEEDUP / DEFAULT_WORKERS)


def plan(selected, times, cap, workers=0):
    """Time estimates order work. Even an unknown or enormous cost cannot drop a file."""
    def order(f):
        return selected[f] != "changed", (times or {}).get(f, LONG_SECS.get(f, DEFAULT_SECS)), f
    return sorted(selected, key=order), []


def read_rows(rows, complete=True):
    expected, results = set(), {}
    for row in rows:
        if row[0] == "selected":
            _, nodes = row
            if not isinstance(nodes, list) or len(set(nodes)) != len(nodes) or expected.intersection(nodes):
                raise ValueError("invalid or repeated collection")
            expected.update(nodes)
        elif row[0] == "done":
            _, node, outcome, reason, seconds = row
            if node not in expected or node in results or outcome not in {"passed", "skipped", "failed"}:
                raise ValueError("unexpected result " + node)
            if not isinstance(reason, str) or not math.isfinite(seconds) or seconds < 0:
                raise ValueError("invalid result " + node)
            results[node] = row
        else:
            raise ValueError("unknown journal event")
    missing = sorted(expected - results.keys())
    if complete and (missing or not expected):
        raise ValueError(f"not run={len(missing)} " + (" ".join(missing) or "missing collection"))
    return expected, results


HOOK_DIR = Path(__file__).resolve().parent / "pytest_hook"      # mergetests_hook.py: pytest's report hooks write the events


def pytest_cmd(timeout):
    """The pytest command for one call that this script stops after TIMEOUT seconds (run_call): mml_temp with --same-group, so the
    pytest process stays in the group run_call owns, a backstop timeout BACKSTOP s after the cap (MERGETESTS_PYTEST overrides)."""
    cmd = os.environ.get("MERGETESTS_PYTEST")
    if cmd:
        return shlex.split(cmd)
    return [sys.executable, "tools/mml_temp.py", "run", "--same-group", "--grace", f"{GRACE:g}", "--timeout",
            f"{round(timeout + BACKSTOP, 3):g}", "pytest", ".venv/bin/python", "-m", "pytest"]


def workers_from_env():
    """MERGETESTS_WORKERS as a count (DEFAULT_WORKERS when unset or empty); None when it is no whole number >= 0."""
    v = os.environ.get("MERGETESTS_WORKERS", "").strip()
    if not v:
        return DEFAULT_WORKERS
    return int(v) if v.isdigit() else None


def mem_bytes(text):
    """'16G' (K/M/G/T, base 1024) or a byte count as bytes; 0 for '0' or 'none'; None when unreadable."""
    t = text.strip().lower()
    if t in ("0", "none", ""):
        return 0
    m = re.fullmatch(r"(\d+)([kmgt]?)", t)
    if not m:
        return None
    return int(m.group(1)) * 1024 ** " kmgt".index(m.group(2) or " ")


def mem_prefix(limit):
    """(command prefix, extra env, description) that caps a call at LIMIT bytes: a systemd user scope (MemoryMax, no swap; the
    command is exec'd, so it keeps its pid and process group), else the memory.max this process's own cgroup v2 already has (an
    MJS job's container: no prefix; m7-mjsgap1), else prlimit --as (per process; it breaks every sanitizer binary, whose shadow
    memory is terabytes of address space, so it is the last resort). The scope and prlimit are probed first by capping `true`. LIMIT 0 (an explicit MERGETESTS_MEMMAX of 0 or none) gives no prefix; when LIMIT asks for a cap and neither
    mechanism works the prefix is None and the description says why (fail closed: main stops before pytest, m7-parpytest1 review
    P2 #2)."""
    if limit <= 0:
        return [], {}, "no memory cap (MERGETESTS_MEMMAX=0)"
    why = []
    scope = ["systemd-run", "--user", "--scope", "--quiet", "-p", f"MemoryMax={limit}", "-p", "MemorySwapMax=0", "--"]
    plim = ["prlimit", f"--as={limit}", "--"]
    for name, cmd in (("systemd-run --user --scope", scope), ("cgroup memory.max", None), ("prlimit --as", plim)):
        if cmd is None:
            # m7-mjsgap1: no user scope (an MJS container has no systemd), but the cgroup we run in already has a limit: rely on
            # it, not on prlimit --as, under which AddressSanitizer cannot reserve its shadow memory
            have = cgroup_memmax()
            if have is None:
                why.append(f"{name}: none set")
                continue
            return [], {"MERGETESTS_MEMCAP": str(have)}, (f"memory cap {have / 2**20:g} MiB (this cgroup's memory.max, e.g. the "
                                                          f"MJS job's -m; no systemd user scope; asked {limit / 2**20:g} MiB)")
        if not shutil.which(cmd[0]):
            why.append(f"{name}: {cmd[0]} not found")
            continue
        try:
            rc = subprocess.run([*cmd, "true"], stdin=subprocess.DEVNULL, capture_output=True, timeout=30).returncode
        except (OSError, subprocess.SubprocessError) as e:
            why.append(f"{name}: {type(e).__name__}")
            continue
        if rc != 0:
            why.append(f"{name}: probe exit {rc}")
            continue
        if cmd is scope:
            return scope, {"MERGETESTS_MEMCAP": str(limit)}, f"memory cap {limit / 2**20:g} MiB (systemd user scope, MemoryMax)"
        return plim, {}, f"memory cap {limit / 2**20:g} MiB per process (prlimit --as; no systemd user scope)"
    return None, {}, "; ".join(why)


def cgroup_memmax(proc_cgroup="/proc/self/cgroup", root="/sys/fs/cgroup"):
    """The memory.max in bytes of this process's own cgroup (v2), or None when it is `max`, unreadable or there is no v2 cgroup.
    An MJS job runs in a container whose cgroup has the job's -m as memory.max (m7-mjsgap1): the kernel caps the whole job there,
    sanitizer binaries included, as a systemd scope's MemoryMax does on the desktop."""
    try:
        rel = next(l.split(":", 2)[2] for l in Path(proc_cgroup).read_text().splitlines() if l.startswith("0::"))
        mx = Path(root + rel.strip()).joinpath("memory.max").read_text().strip()
    except (OSError, StopIteration, IndexError):
        return None
    return int(mx) if mx.isdigit() and int(mx) > 0 else None


def fstype(path):
    """The filesystem type of PATH as `stat -f -c %T` names it ('nfs', 'ext2/ext3', 'overlayfs', ...), or 'unknown'.
    MERGETESTS_FSTYPES ("PATH=TYPE ...") overrides exact paths, for tests (as entry.sh's MML_ENTRY_FSTYPES)."""
    for pair in os.environ.get("MERGETESTS_FSTYPES", "").split():
        p, _, t = pair.partition("=")
        if p == str(path):
            return t
    try:
        r = subprocess.run(["stat", "-f", "-c", "%T", str(path)], capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.SubprocessError):
        return "unknown"
    return (r.stdout.strip() or "unknown") if r.returncode == 0 else "unknown"


def network_fs(kind):
    """True for a network (or unreadable) filesystem type: the list entry.sh's workbase uses."""
    return kind in NETWORK_FS or kind.startswith("fuse")


def local_tmp(candidates=None):
    """(folder, note) for the pytest calls' MML_TMPDIR (tools/mml_temp.py puts TMPDIR and --basetemp there), m7-mergecap1.
    On a farm node the MJS scratch, and so MML_TMPDIR, is NFS: every git call in a test's tmp_path cost ~150 ms there against
    ~3 ms on the container's local /var/tmp (MJS 261215-070125-9bb488), which put the 91-file merge selection at 1592 s
    (261215-053323-ccdf0b) over the 1200 s cap. entry.sh's workbase keeps the scratch when no local folder has 30 GiB for
    the whole work tree (the farm containers' overlay has 16), so mergetests moves only pytest's temporary files: when the
    current temp root is on a network filesystem, a new folder in the first candidate that is local, not memory-backed, writable
    and has MERGETESTS_LOCAL_MIN_KB free (default 4 GiB). FOLDER is None (nothing moved) on a local temp root, when no
    candidate fits, or with MERGETESTS_LOCAL_TMP=0 (silent: the tests' default); MERGETESTS_LOCAL_TMP=DIR uses DIR's own new subfolder. The caller removes
    FOLDER when the run ends. NOTE is the line to print (empty when the temp root is local)."""
    want = os.environ.get("MERGETESTS_LOCAL_TMP", "").strip()
    if want == "0":
        return None, ""
    root = Path(os.environ.get("MML_TMPDIR") or Path.home() / ".cache/mml-tmp")
    probe = next((p for p in (root, *root.parents) if p.exists()), root)
    kind = fstype(probe)
    if not want and not network_fs(kind):
        return None, ""
    need_kb = int(os.environ.get("MERGETESTS_LOCAL_MIN_KB") or LOCAL_MIN_KB)
    why = []
    for c in ([want] if want else candidates or LOCAL_CANDIDATES):
        c = Path(c)
        ckind = fstype(c)
        if not (c.is_dir() and os.access(c, os.W_OK)):
            why.append(f"{c}: not a writable folder")
        elif network_fs(ckind) or ckind in ("tmpfs", "ramfs"):
            why.append(f"{c}: {ckind}")
        elif (free := shutil.disk_usage(c).free // 1024) < need_kb:
            why.append(f"{c}: {free // 2**20} GiB free, under {need_kb // 2**20} GiB")
        else:
            d = tempfile.mkdtemp(prefix="mergetests-tmp.", dir=c)
            return d, (f"mergetests: temp root {probe} is {kind}; pytest temp (MML_TMPDIR, so TMPDIR and --basetemp) in local {d} "
                       f"({ckind}, {free // 2**20} GiB free)")
    return None, f"mergetests: temp root {probe} is {kind} and no local folder fits ({'; '.join(why)}): pytest temp stays there (slow)"


def group_census(pgid, proc="/proc"):
    """({pid: state letter} of the processes in process group PGID (Linux /proc), lost) where LOST is True when a listed process
    went away before its stat was read (it may have forked a member the listing missed); (None, False) when /proc cannot be read."""
    try:
        names = os.listdir(proc)
    except OSError:
        return None, False
    out, lost = {}, False
    for n in names:
        if not n.isdigit():
            continue
        try:
            stat = Path(proc, n, "stat").read_text(errors="replace")
        except OSError:
            # m7-harden3 (m7-harden2 review P2 #3): a stat error is a lost candidate only when the process may be ours. Ask the
            # kernel for its group: another group is no member (an unrelated process whose stat stays unreadable no longer keeps a
            # zombie-only group live forever); gone, or a group we cannot learn, is a lost candidate (retry); ours is a member
            # whose state is unknown, so live ("?")
            try:
                g = os.getpgid(int(n))
            except OSError:
                lost = True
                continue
            if g == pgid:
                out[int(n)] = "?"
            continue
        fields = stat[stat.rfind(")") + 2:].split()   # after `pid (comm)`: state, ppid, pgrp, ...
        if len(fields) > 2 and fields[2] == str(pgid):
            out[int(n)] = fields[0]
    return out, lost


def group_members(pgid, proc="/proc"):
    """{pid: state letter} of the processes in process group PGID (Linux /proc), or None when /proc cannot be read."""
    return group_census(pgid, proc)[0]


CENSUS_TRIES = 50
KILL_WAIT = 300.0     # seconds the wait after SIGKILL lasts before the call is a failure (m7-harden3, harden2 review P2 #3)
UNSETTLED = -1000     # run_call's returncode when the group did not empty within KILL_WAIT after SIGKILL


def group_alive(p, proc="/proc"):
    """True while process group P.pid (that run_call started) has a live member; P itself is reaped once it exits. A member that
    has exited and waits only to be reaped (state Z, or X) is no live member (m7-orchtool2, review P3 #3): its parent, outside the
    group, may never reap it and no signal clears it, so the wait would hang after pytest has gone. The group counts as gone only
    after two censuses in a row, each with no process lost during its scan, find the same zombie-only members while the signal
    probe still finds the group (m7-harden2, m7-orchtool2 review P2 #2: a member that forked and was reaped mid-scan hid its live
    replacement); a census that never settles keeps the group live (fail closed)."""
    p.poll()
    last = None
    for _ in range(CENSUS_TRIES):
        try:
            os.killpg(p.pid, 0)
        except ProcessLookupError:
            return False
        except PermissionError:
            return True
        members, lost = group_census(p.pid, proc)
        if members is None:                           # no /proc: the signal probe is all there is
            return True
        if any(state not in ("Z", "X") for state in members.values()):
            return True
        if not lost and members == last:
            return False
        last = None if lost else members
        time.sleep(0.01)
    return True


def wait_group(p, secs):
    """Wait until P's process group is empty, at most SECS (None: no limit). True when it is."""
    end = None if secs is None else time.monotonic() + secs
    note = time.monotonic() + 30
    while group_alive(p):
        if end is not None and time.monotonic() >= end:
            return False
        if end is None and time.monotonic() >= note:
            print(f"mergetests: process group {p.pid} still alive after SIGKILL; waiting", file=sys.stderr, flush=True)
            note = time.monotonic() + 60
        time.sleep(0.05)
    return True


def run_call(cmd, timeout, extra_env=None, cwd=None):
    """(returncode, stdout, stderr, hit the cap, events) for CMD stopped at TIMEOUT. CMD runs in a process group of its own that this
    script alone supervises (m7-orchtool1fix, review P2 #3: the wrapper had started pytest in another group, so the kill at the cap
    missed it): at the cap SIGINT to the group, GRACE s for it to empty, then SIGKILL, and this returns once the group is empty, or
    UNSETTLED after KILL_WAIT s (every wait bounded, m7-harden3/harden4). The output goes to files, not pipes, so a child that
    closes or keeps them cannot block the read. EVENTS
    is the text mergetests_hook wrote ($MERGETESTS_EVENTS)."""
    with tempfile.TemporaryDirectory(prefix="mergetests-") as d:
        ev = Path(d) / "events"
        ev.write_text("")
        env = dict(os.environ, **(extra_env or {}), MERGETESTS_EVENTS=str(ev),
                   PYTHONPATH=os.pathsep.join(x for x in (str(HOOK_DIR), os.environ.get("PYTHONPATH")) if x))
        verify = "mergetests_hook" in cmd and "pytest" in cmd and "merge_progress" not in cmd
        if verify:
            journal = Path(d) / "journal"
            env.update(MT_JOURNAL=str(journal), MT_PRIOR="", MT_STREAM="")
            cmd = [*cmd, "-p", "merge_progress"]
        with open(Path(d) / "out", "w+", encoding="utf-8", errors="replace") as fo, \
                open(Path(d) / "err", "w+", encoding="utf-8", errors="replace") as fe:
            p = subprocess.Popen(cmd, text=True, stdout=fo, stderr=fe, stdin=subprocess.DEVNULL, env=env, start_new_session=True,
                                 cwd=cwd)
            capped, settled = False, True
            cutoff = ""
            try:
                p.wait(timeout=timeout)
            except subprocess.TimeoutExpired:
                capped = True
                # Save the active identities before SIGINT teardown writes finish events.
                fo.flush()
                cutoff = (xdist_progress if workers_from_env() else progress)(
                    Path(d, "out").read_text(errors="replace"), ev.read_text(errors="replace"))[1] or ""
                with contextlib.suppress(ProcessLookupError):
                    os.killpg(p.pid, signal.SIGINT)
                if not wait_group(p, GRACE):
                    with contextlib.suppress(ProcessLookupError):
                        os.killpg(p.pid, signal.SIGKILL)
                    settled = wait_group(p, KILL_WAIT)
            # m7-harden4 (harden3 review P2 #4): never a bare wait here. A group that did not settle may hold a leader in
            # uninterruptible sleep that is never reaped: poll it and fail at the deadline. A settled group's leader is reaped
            # within KILL_WAIT, else the call fails the same way.
            leader = ""
            if not settled:
                p.poll()
            else:
                try:
                    p.wait(timeout=KILL_WAIT)
                except subprocess.TimeoutExpired:
                    settled, leader = False, f"its leader {p.pid} was not reaped"
            if settled and group_alive(p):  # the command exited and left a member of its group running (backstop timeout, a leak)
                with contextlib.suppress(ProcessLookupError):
                    os.killpg(p.pid, signal.SIGKILL)
                settled = wait_group(p, KILL_WAIT)
            fo.seek(0)
            fe.seek(0)
            out, err = fo.read(), fe.read()
            if not settled:             # m7-harden3 (harden2 review P2 #3): bounded; a group that never empties fails the call
                return (UNSETTLED, out, err + f"\nmergetests: process group {p.pid} did not empty within {KILL_WAIT:g} s after "
                        f"SIGKILL ({leader or 'its census never settled'})\n", capped, ev.read_text(errors="replace"))
            events = ev.read_text(errors="replace")
            if capped:
                events += "\n" + json.dumps(["cutoff", cutoff]) + "\n"
            if verify and not capped and p.returncode in (0, 1):
                try:
                    expected, _ = read_rows(json.loads(line) for line in journal.read_text().splitlines())
                    absent = set(f for f in cmd if TEST.fullmatch(f)) - {n.split("::")[0] for n in expected}
                    if absent:
                        raise ValueError("not run: " + " ".join(sorted(absent)))
                except (ValueError, OSError, TypeError, IndexError) as exc:
                    return 96, out, err + f"\nmissing pytest evidence: {exc}\n", False, events
            return p.returncode, out, err, capped, events


NODEID = r"tests/[^\s:]+\.py(?:::[^\s\[]+(?:\[[^\n]*?\])?)"      # a param id may hold spaces: `test_x[MML Coder]`
FAILED = re.compile(rf"^(?:FAILED|ERROR) ({NODEID}|tests/[^\s:]+\.py)(?: - .*)?[ \t]*$", re.M)
# a -v progress line, read from its end (m7-orchtool1fix2, review P2 #2): the node id runs up to the LAST outcome word, which only
# an optional `[ NN%]` follows, so a bracket or a space inside the parameter id (`test_x[a[b]c] FAILED [ 50%]`) stays in the id
NODE_LINE = re.compile(r"^tests/[^\s:]+\.py::\S")
# m7-harden4 row 5: pytest -v (7+) writes a skip-type outcome's reason after the word, `SKIPPED (needs [asm] at 50%) [ 40%]`;
# only SKIPPED, XFAIL and XPASS take one, and it closes with `)` before the suffix, so a node id (which ends in its name or `]`)
# can never pass for a reason and a FAILED line is never read as a skip. The reason may hold brackets, `%` and outcome words.
# Merged with master 12cda3ef4dc (orchestrator 2026-11-23, reason read only after SKIPPED/XFAIL): one rule keeps both, so
# PASSED/FAILED/ERROR followed by `(...)` stays an unreadable line, and XPASS keeps its reason too.
DONE_LINE = re.compile(r"^(tests/[^\s:]+\.py::\S.*?)[ \t]+(?:(PASSED|FAILED|ERROR)|(SKIPPED|XFAIL|XPASS)(?:[ \t]+\(.*\))?)"
                       r"(?:[ \t]+\[\s*\d+%\])?[ \t]*$")
QUIET = re.compile(r"^(tests/\S+\.py )?([.FEsxX]+)[ \t]*(?:\[\s*\d+%\])?[ \t]*$", re.M)                 # a -q progress line


def hook_events(text):
    """(failed ids, running tests or None) from mergetests_hook's JSON lines; a torn last line is ignored. RUNNING joins, in start
    order, every test whose start has no finish yet (one when serial; under xdist each worker's own), `, ` between them."""
    bad, running = [], {}
    for line in text.splitlines():
        try:
            kind, node = json.loads(line)
        except (ValueError, TypeError):
            continue
        if kind == "failed":
            bad.append(node)
        elif kind == "start" and isinstance(node, str):
            running.pop(node, None)
            running[node] = True
        elif kind == "finish":
            running.pop(node, None)
    return bad, ", ".join(running) or None


def hook_peak(text):
    """[peak bytes, max bytes] from mergetests_hook's last `peak` event, or None."""
    peak = None
    for line in text.splitlines():
        try:
            kind, val = json.loads(line)
        except (ValueError, TypeError):
            continue
        if kind == "peak" and isinstance(val, list) and len(val) == 2 and all(isinstance(x, int) for x in val):
            peak = val
    return peak


def bare_node(line):
    """True when LINE is one whole pytest node id: `tests/F.py::name[::name...]` and an optional `[...]` that balances and closes
    at the line's end (a torn `test_x[a [ 50%` or a trailing word `test_x UNKNOWN` is no node id)."""
    m = re.fullmatch(r"tests/[^\s:]+\.py(?:::[^\s\[\]:]+)+(.*)", line)
    if not m:
        return False
    rest = m.group(1)
    if not rest:
        return True
    if not rest.startswith("["):
        return False
    depth = 0
    for i, ch in enumerate(rest):
        depth += (ch == "[") - (ch == "]")
        if depth == 0:
            return i == len(rest) - 1
    return False


# pytest-xdist -v (m7-parpytest1): a test's start is its bare node id on a line of its own (the serial -v start line), its end
# `[gwN] [ NN%] OUTCOME nodeid` (outcome first; no reason). With --dist loadgroup a grouped test's id ends in `@group` (both lines).
XDIST_LINE = re.compile(r"^\[gw\d+\] \[\s*\d+%\]")
XDIST_DONE = re.compile(r"^\[gw\d+\] \[\s*\d+%\] (PASSED|FAILED|ERROR|SKIPPED|XFAIL|XPASS) (tests/[^\s:]+\.py::\S.*?)[ \t]*$")


def xdist_progress(stdout, events=""):
    """progress() for a run with xdist workers: the hook's events first, then the text. Every `[gwN] [ NN%]` line must be a
    completion (XDIST_DONE), else it is an unreadable progress line, a failure. Under xdist an outcome is written on those lines
    only, so every other test line is a start, whatever its parameter id holds (unbalanced brackets, `\n`: tests in the merge set
    have both; m7-parpytest1 run 1 named them unreadable). The running tests are the started ones with no completion, in order."""
    bad, running = hook_events(events)
    started, done, unread = {}, set(), []
    for raw in stdout.splitlines():
        line = raw.rstrip()
        if XDIST_LINE.match(line):
            m = XDIST_DONE.match(line)
            if not m:
                unread.append(line)
                continue
            done.add(m.group(2))
            if m.group(1) in ("FAILED", "ERROR"):
                bad.append(m.group(2))
        elif NODE_LINE.match(line):
            started[line] = True
    seen = ", ".join(n for n in started if n not in done) or None
    bad += [f"unreadable progress line: {x[:160]}" for x in unread]
    return list(dict.fromkeys(bad)), running or seen


def progress(stdout, events=""):
    """(failed ids, running test or None) from a pytest run: the hook's EVENTS first (whole node ids, spaces too), then the progress
    text: -v outcome words name the failed tests, a test line with no outcome yet is the one running; -q progress characters F/E count
    as a failure without an id. A test line it cannot read (no outcome yet another test line follows, or an outcome word it does not
    end with, or a `[ NN%]` suffix with no outcome it can read) is a failure too, named `unreadable progress line: ...`, so a capped
    run with one is FAILED, never INCONCLUSIVE, whatever lines follow it."""
    bad, running = hook_events(events)
    # by construction (m7-orchtool1fix3, review P2 #4): every test line must be a completed one (DONE_LINE) except the LAST test
    # line, which may be the running one only when it holds no outcome word and no `[ NN%]` completion suffix. Any other test line
    # is unreadable and stays a failure whatever lines follow it (sticky: a later completion never clears it)
    nodes = [x.rstrip() for x in stdout.splitlines() if NODE_LINE.match(x)]
    # the last line may be the running test only when it is a bare node id, all of it (m7-orchtool2, review P2 #3): a test name, then
    # at most one bracketed parameter id whose brackets balance and close at the end (spaces and nested brackets inside); the hook's
    # running id, when it wrote one, counts as is
    seen, unread = None, []
    for i, line in enumerate(nodes):
        m = DONE_LINE.match(line)
        if m:
            if m.group(2) in ("FAILED", "ERROR"):     # group 3 is a skip-type outcome (with or without its reason)
                bad.append(m.group(1))
        elif i == len(nodes) - 1 and (line == running or bare_node(line)):
            seen = line
        else:
            unread.append(line)
    running = running or seen
    bad += [f"unreadable progress line: {x[:160]}" for x in unread]
    if not bad:
        for m in QUIET.finditer(stdout):
            if "F" in m.group(2) or "E" in m.group(2):
                bad.append(f"{(m.group(1) or 'pytest progress ').strip()} showed {'F' if 'F' in m.group(2) else 'E'} before the cap")
                break
    return list(dict.fromkeys(bad)), running


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--base", help="compare the index to this revision (the first parent for a committed merge); needed by every "
                    "mode but --record-known (m7-mergebase1fix1: the merge hook's recording call names no BASE)")
    ap.add_argument("--cap", type=float, default=float(os.environ.get("MERGETESTS_CAP") or DEFAULT_CAP))
    ap.add_argument("--times", default=".team/orch/pytest-times.tsv")
    ap.add_argument("--failed", help="write the failing test ids here")
    ap.add_argument("--write-plan", help="emit the file selection for the host controller instead of running pytest")
    ap.add_argument("--dry-run", action="store_true", help="print the selection only")
    ap.add_argument("--base-compare", action="store_true",
                    help="PASS when the tip adds no failure over BASE (same host; m7-mergebase1); default: strict, any failure fails")
    ap.add_argument("--known", help="the tracked known-failure list: shared failures it holds are marked (listed); information only")
    ap.add_argument("--record-known", metavar="LOG", help="append LOG's `mergetests: KNOWN` lines to --known and exit (host side)")
    ap.add_argument("--job", action="append", help="with --record-known: restrict to these MJS jobs (repeatable)")
    a = ap.parse_args(argv)
    if a.record_known:
        if not a.known:
            print("mergetests: --record-known needs --known FILE")
            return 2
        n = record_known(a.record_known, a.job, a.known)
        print(f"mergetests: {n} known failure row(s) appended to {a.known}")
        return 0
    if not a.base:
        print("mergetests: --base REV is needed (only --record-known runs without it)")
        return 2
    workers = workers_from_env()
    if workers is None:
        print(f"mergetests: MERGETESTS_WORKERS={os.environ.get('MERGETESTS_WORKERS')!r} is no whole number >= 0")
        return 2
    memmax = mem_bytes(os.environ.get("MERGETESTS_MEMMAX") or DEFAULT_MEMMAX) if workers else 0
    if memmax is None:
        print(f"mergetests: MERGETESTS_MEMMAX={os.environ.get('MERGETESTS_MEMMAX')!r} is no size (16G, 8192M, bytes, 0 or none)")
        return 2
    try:
        paths = changed_paths(a.base)
        files = [f for f in git("ls-files", "-z", "--", "tests/test_*.py").split("\0") if TEST.fullmatch(f)]
    except subprocess.CalledProcessError as e:
        print(f"mergetests: git failed: {e.stderr.strip()[:200]}")
        return 2
    tests = {f: Path(f).read_text(errors="replace") for f in files}
    sel = select(paths, tests)
    run, _ = plan(sel, load_times(a.times), a.cap, workers)
    if PART is not None:
        run = list(PART)
    for f in run:
        print(f"mergetests: selected {f} ({sel[f]})" + (f" with -k '{FILTERS[f]}' (its other cases: the gate)" if f in FILTERS else ""))
    if a.failed:
        Path(a.failed).write_text("")
    if not run:
        print(f"mergetests: no test to run ({len(paths)} changed paths, {len(sel)} selected)")
        return 0
    if a.write_plan:
        Path(a.write_plan).write_text(json.dumps(run))
        return 0
    if a.dry_run:
        return 0
    prefix, xenv, memnote = mem_prefix(memmax) if workers else ([], {}, "")
    if prefix is None:              # a cap was asked for (MERGETESTS_MEMMAX nonzero) and none works: no uncapped run (fail closed)
        print(f"mergetests: SETUP FAILED: no memory cap of {memmax / 2**20:g} MiB could be set ({memnote}); pytest not started "
              "(MERGETESTS_MEMMAX=0 or none runs uncapped on purpose)")
        if a.failed:
            Path(a.failed).write_text("setup: no memory cap could be set\n")
        return 2
    xargs = ["-n", str(workers), "--dist", "loadgroup"] if workers else []
    print(f"mergetests: {f'{workers} xdist workers (-n {workers} --dist loadgroup), {memnote}' if workers else 'serial (no -n)'}",
          flush=True)
    # m7-mergecap1: every pytest call (the TIP selection and the --base-compare BASE run) gets MML_TMPDIR in a local folder when the
    # temp root is on a network filesystem; the folder goes when the run ends (m7-mergecap1land1: re-ported onto run_selection)
    local, note = local_tmp()
    if note:
        print(note, flush=True)
    if local:
        xenv = {**xenv, "MML_TMPDIR": local}
    try:
        return run_and_judge(a, run, prefix, xenv, xargs, workers)
    finally:
        if local:
            shutil.rmtree(local, ignore_errors=True)


def run_and_judge(a, run, prefix, xenv, xargs, workers):
    """Run the selection RUN (and, with --base-compare, the BASE run) with the env XENV; main's exit code."""
    calls = make_calls(run)
    res = run_selection(calls, a.cap, prefix, xenv, xargs, workers, keep_going=a.base_compare)
    if res["inconclusive"] and not res["ids"]:
        if a.failed:
            Path(a.failed).write_text(res["missing"] + "\n")
        return 1
    ids = res["ids"]
    ids.extend(n for n, row in PRIOR.items() if row[2] == "failed")
    for node, row in PRIOR.items():
        if row[2] == "failed" and row[3]:
            res["proofs"].update(failure_proofs(row[3], workers))
    if not ids:
        print(f"mergetests: {len(run)} test files passed")
        return 0
    if any(i.endswith(".py") and "::" not in i for i in ids):
        if a.failed:
            Path(a.failed).write_text("\n".join(ids) + "\n")
        print("mergetests: FAILED collection: " + " ".join(ids))
        return 1
    if a.base_compare:
        return compare_verdict(a, run, ids, res, prefix, xenv, xargs, workers)
    if a.failed:
        Path(a.failed).write_text("".join(i + "\n" for i in ids))
    print_tracebacks(res.get("out"), ids, res.get("tbs"))
    print("mergetests: FAILED " + " ".join(ids))
    return 1


def make_calls(run):
    """The calls in plan order (changed first, then stored time): each run of plain files is one call, a filtered file a call of its
    own where it stands (m7-orchharden1); together within the cap: each call gets what is left, and none starts once it is used up."""
    calls = []
    for f in run:
        if f in FILTERS:
            calls.append(["-k", FILTERS[f], f])
        elif calls and "-k" not in calls[-1]:
            calls[-1].append(f)
        else:
            calls.append([f])
    return calls


def failure_proofs(events, workers=0):
    """One complete failed/proof/traceback triple per phase, in emission order.
    Only compare hook data. Terminal sections can be ambiguous or truncated."""
    result = {}
    unavailable = set()
    collections = {}
    pending = None
    phases = ("collect", "setup", "call", "teardown")
    for line in events.splitlines():
        try:
            record = json.loads(line)
        except ValueError:
            return {}
        if not isinstance(record, list) or len(record) != 2:
            return {}
        kind, value = record
        if pending is None:
            if kind in ("start", "finish", "peak", "cutoff"):
                continue
            if kind != "failed" or not isinstance(value, str) or not is_node(value):
                return {}
            pending = (value,)
        elif len(pending) == 1:
            if (kind != "proof" or not isinstance(value, list) or len(value) != 4
                    or not all(isinstance(s, str) for s in value)):
                return {}
            node, when, name, message = value
            if node != pending[0] or when not in phases:
                return {}
            if not name.strip() or not message.strip():
                unavailable.add(node)
            pending = (node, when, name, message)
        else:
            node, when, name, message = pending
            if (kind != "traceback" or not isinstance(value, list) or len(value) != 3
                    or value[:2] != [node, when] or not isinstance(value[2], str) or not value[2]):
                return {}
            seen = result.setdefault(node, [])
            # xdist deduplicates by rendered longrepr, which can vary
            # between workers even for one identical collection error.
            if when == "collect":
                collections[node] = collections.get(node, 0) + 1
                if collections[node] > max(1, workers):
                    return {}
                if seen == [(when, name, message)]:
                    pending = None
                    continue
            if seen and (when != "teardown" or seen[-1][0] not in ("setup", "call")):
                return {}
            seen.append((when, name, message))
            pending = None
    for node in unavailable:
        result.pop(node, None)
    return result if pending is None else {}


def run_selection(calls, cap, prefix, xenv, xargs, workers, keep_going=False, cwd=None, label=""):
    """Run CALLS within CAP seconds; {"ids": failures (node ids and notes), "inconclusive": the cap hit with no failure seen,
    "capped": the cap hit}. Strict mode stops at the first failing call; KEEP_GOING (--base-compare) runs every call so every
    failure of the selection is known. CWD runs the calls in another tree (the BASE worktree); LABEL prefixes its notes."""
    deadline = time.monotonic() + cap
    ids, capped_any, texts, tbs = [], False, [], {}
    proofs = {}
    for files in calls:
        left = deadline - time.monotonic()
        if left <= 0:
            rest = files[2:] if files[0] == "-k" else files
            ids.append(f"timeout: the {cap:g} s cap was used up before {' '.join(rest)} started")
            capped_any = True
            break
        left = round(left, 3)
        plugins, env = [], xenv
        if JOURNAL and not cwd:
            prior = [n for n in PRIOR if n.split("::")[0] in files]
            checkpoint = JOURNAL.with_suffix(".prior")
            checkpoint.write_text(json.dumps(prior))
            env = dict(xenv, MT_JOURNAL=str(JOURNAL), MT_PRIOR=str(checkpoint),
                       MT_STREAM=f"/proc/{os.getpid()}/fd/1" if STREAM else "")
            plugins = ["-p", "merge_progress"]
        rc, out, err, capped, events = run_call([*prefix, *pytest_cmd(left), *xargs, *plugins, "-v", "-p", "no:cacheprovider", "-p",
                                                 "mergetests_hook", "-rfE",
                                                 *(["--continue-on-collection-errors", "-o", "verbosity_assertions=2"]
                                                   if keep_going else []),
                                                 *files], left, env, **({"cwd": cwd} if cwd else {}))
        texts.append(out)
        if JOURNAL and not cwd and rc == 5 and prior and not capped and not hook_events(events)[0]:
            # All items may have completed before interruption. The worker
            # still compares the full manifest with the checkpoint.
            rc = 0
        if rc and keep_going:
            evidence = failure_proofs(events, workers)
            if rc == 1:
                proofs.update(evidence)
            elif not capped and rc not in (96, 124):
                ids.append(f"pytest exit {rc} without comparable results")
        for node, tb in hook_tracebacks(events).items():
            tbs[node] = tbs[node] + "\n" + tb if node in tbs else tb
        sys.stdout.write(out[-20000:])
        sys.stdout.write(err[-4000:])
        peak = hook_peak(events)
        if peak:
            print(f"mergetests: {label}peak memory {peak[0] / 2**20:.0f} MiB of the {peak[1] / 2**20:.0f} MiB cap")
        if JOURNAL and not cwd and not capped and rc in (-9, -15, 137, 143):
            print("mt-interrupted pytest", flush=True)
        if rc == 96:
            ids.extend(hook_events(events)[0])
            ids.append("incomplete pytest evidence: " + err.strip().split("\n")[-1])
            break
        if rc == UNSETTLED:             # m7-harden3: never inconclusive, never a pass
            ids.append(f"unsettled: the pytest process group of {' '.join(files)} did not empty within {KILL_WAIT:g} s after SIGKILL")
            break
        capped = capped or rc == 124
        capped_any = capped_any or capped
        if rc != 0 or capped:
            bad, running = (xdist_progress if workers else progress)(out, events)
            if capped:
                for line in events.splitlines():
                    try:
                        kind, node = json.loads(line)
                    except (ValueError, TypeError):
                        continue
                    if kind == "cutoff" and isinstance(node, str) and node:
                        running = node
            found = list(dict.fromkeys(FAILED.findall(out) + bad))
            if capped and not found:
                missing = "cut off running " + (running or " ".join(files))
                print(f"mergetests: {label}INCONCLUSIVE timeout after {left} s with no failure; cut off (running: "
                      f"{running or 'not known'}; stopped with SIGINT, SIGKILL after {GRACE:g} s); merge refused")
                return {"ids": ids, "missing": missing, "inconclusive": True, "capped": True, "out": "".join(texts), "tbs": tbs, "proofs": proofs}
            if capped:
                print(f"mergetests: {label}the {left} s cap hit; cut off (running: {running or 'not known'}) after a failure; "
                      "the run FAILED")
            ids += found or [f"pytest exit {rc}"]
            if capped or not keep_going:
                break
    return {"ids": list(dict.fromkeys(ids)), "inconclusive": False, "capped": capped_any, "out": "".join(texts), "tbs": tbs, "proofs": proofs}


# m7-sigintflake1 (brief item 3): a gate keeps only the last 30 lines of this script's output, so a new failure's traceback (printed by
# pytest far above the verdict) was lost (m7-ps1exact8 r1, tip gate 261217-233047-0082c0). Each failure named in a FAILED verdict gets
# its pytest section printed again, every line prefixed TB_PREFIX, just above the verdict; tools/mjs/gate.py keeps those lines.
TB_PREFIX = "mergetests| "
TB_LINES = 200        # per failure: the section's last lines (the assertion or exception is at its end)
SECTION = re.compile(r"^_{3,} (.+?) _{3,}$", re.M)
SECTION_END = re.compile(r"^(?:={3,} .* ={3,}|-{3,} (?:Captured|generated) .*)$", re.M)


# m7-sigintflake1fix1 (r1 review P2 #2): a section title drops the file (`tests/a.py::test_bad` and `tests/b.py::test_bad` are both
# `test_bad`), so a title alone never picks a traceback. First choice: mergetests_hook's `traceback` events, keyed by the whole node id
# (hook_tracebacks). Fallback (no hook: a MERGETESTS_PYTEST command, or a report pytest could not render): a pytest section of the
# text, taken only when it is tied to the node's file (a `path:line:` location line of that file); any other match (two sections of one
# title, none tied; a lone one naming only other files; m7-sigintflake1fix2: a lone one naming no file at all, which has no file
# identity and could be any same-titled node's) is AMBIGUOUS and said so, never attributed.
LOCATION = re.compile(r"^(\S+?\.py):\d+:", re.M)
TB_RULE = "_" * 12


def hook_tracebacks(events):
    """{node id: its traceback text} from mergetests_hook's `["traceback", [node, when, text]]` lines, each phase's text under a
    pytest-style `____ NODE (PHASE) ____` title line (the report text has none); a node with several failed phases (call, then
    teardown) gets each, in order. A torn or foreign line is skipped."""
    parts = {}
    for line in (events or "").splitlines():
        try:
            kind, val = json.loads(line)
        except (ValueError, TypeError):
            continue
        if kind != "traceback" or not (isinstance(val, list) and len(val) == 3 and all(isinstance(v, str) for v in val)):
            continue
        lines = val[2].splitlines()
        if len(lines) > TB_LINES:
            lines = lines[:40] + [f"... {len(lines) - TB_LINES} lines left out ..."] + lines[40 - TB_LINES:]
        parts.setdefault(val[0], []).append((val[1], "\n".join(lines)))
    return {node: "\n".join(f"{TB_RULE} {node} ({w}) {TB_RULE}\n{t}" for w, t in ps) for node, ps in parts.items()}


def section_heads(node):
    """The section titles pytest gives node id NODE (`tests/a.py::TestX::test_y[p]`: `TestX.test_y[p]`; an error in a fixture:
    `ERROR at setup of test_y[p]`)."""
    if "::" not in node:
        return ()
    head = node.split("::", 1)[1].replace("::", ".")
    return (head, f"ERROR at setup of {head}", f"ERROR at teardown of {head}")


def failure_sections(text, nodes, ambiguous=None):
    """{node: its pytest section text (title line to the next section, summary or captured block)} for the NODES text holds, by
    title AND file (see LOCATION's note); a node with no section is absent (pytest did not print it, or the output was cut). A node
    whose title matches but whose file cannot be told goes into AMBIGUOUS (a dict, when given) with the reason, never into the
    result."""
    secs = []
    marks = list(SECTION.finditer(text))
    for i, m in enumerate(marks):
        end = marks[i + 1].start() if i + 1 < len(marks) else len(text)
        stop = SECTION_END.search(text, m.end(), end)
        secs.append((m.group(1), text[m.start():stop.start() if stop else end].rstrip("\n")))
    found = {}
    for node in nodes:
        heads, path = section_heads(node), node.split("::", 1)[0]
        cands = [(t, body) for t, body in secs if t in heads]
        if not cands:
            continue
        picked, why = [], None
        for head in dict.fromkeys(t for t, _ in cands):
            same = [body for t, body in cands if t == head]
            tied = [b for b in same if path in LOCATION.findall(b)]
            if len(tied) == 1:
                picked.append(tied[0])
            else:
                files = sorted({f for b in same for f in LOCATION.findall(b)})
                why = (f"{len(same)} section(s) titled `{head}`, {len(tied)} tied to {path}"
                       + (f" (files named: {', '.join(files)})" if files else " (none names a file: no file identity)"))
                break
        if why:
            if ambiguous is not None:
                ambiguous[node] = why
        else:
            found[node] = "\n".join(picked)
    return found


def print_tracebacks(text, nodes, tbs=None):
    """Print the traceback of each failure in NODES (node ids; notes are skipped), TB_PREFIX on every line: the hook's record of
    that node id (TBS) first, else its tied pytest section of TEXT; an ambiguous or missing one is said, never another's printed."""
    nodes = [n for n in nodes if is_node(n)]
    tbs = tbs or {}
    ambiguous = {}
    found = failure_sections(text or "", [n for n in nodes if n not in tbs], ambiguous)
    found.update({n: tbs[n] for n in nodes if n in tbs})
    for node in nodes:
        if node in ambiguous:
            print(f"{TB_PREFIX}traceback of {node}: AMBIGUOUS in the TIP output ({ambiguous[node]}); not printed, see the full "
                  "output above")
            continue
        if node not in found:
            print(f"{TB_PREFIX}traceback of {node}: not found in the TIP output (not printed by pytest, or cut)")
            continue
        lines = found[node].splitlines()
        if node in tbs and found[node].startswith(TB_RULE):
            print(f"{TB_PREFIX}traceback of {node}:")
            for line in lines:
                print(TB_PREFIX + line)
            continue
        if len(found[node]) > 24000:
            lines = (found[node][:12000] + "\n... traceback middle cut ...\n" + found[node][-12000:]).splitlines()
        cut = len(lines) - TB_LINES
        print(f"{TB_PREFIX}traceback of {node}" + (f" (its first {cut} lines left out)" if cut > 0 else "") + ":")
        for line in lines[max(cut, 0):]:
            print(TB_PREFIX + line)


# m7-mergebase1 (retro 2026-12-14 #2, user ruling): BASE compare. A failure needs matching phase, qualified exception class and normalized message line for its pytest node id as pytest prints it (a
# parametrized id as is); a collection error is its file path (`ERROR tests/x.py`), on both sides alike.
NODE_KEY = re.compile(r"tests/[^\s:]+\.py(?:::.*)?")
# the untracked top-level inputs of the tree under test that the BASE worktree reads through a symlink (same host, separate builds):
LINK_DIRS = (".venv", "bin", "expected", "extract", "disks")
NO_VERDICT = 3


def is_node(entry):
    """True when ENTRY (one of run_selection's ids) is a pytest node id or a file path, not a note (timeout, unsettled, pytest exit,
    unreadable progress line, `... showed F`): only node ids can be compared with BASE."""
    return bool(NODE_KEY.fullmatch(entry))


def base_tree(base, root, dest):
    """Check out BASE at DEST (a detached worktree of this repo) for the BASE run: the gitignored inputs in LINK_DIRS link to ROOT's,
    a submodule whose gitlink BASE and HEAD share links to ROOT's checkout, any other submodule is checked out. Returns the
    symlinks made (removed before the worktree), or raises RuntimeError with the reason the BASE run cannot start."""
    r = subprocess.run(["git", "worktree", "add", "-q", "--detach", str(dest), base], cwd=root, text=True, capture_output=True,
                       stdin=subprocess.DEVNULL)
    if r.returncode:
        raise RuntimeError(f"git worktree add {base} failed: {(r.stderr or r.stdout).strip()[:200]}")
    links = []
    for name in LINK_DIRS:
        src, dst = Path(root, name), Path(dest, name)
        if src.exists() and not os.path.lexists(dst):
            dst.symlink_to(src.resolve())
            links.append(dst)
    # imported here: fixture repos and the merge scratch trees run this script without the rest of tools/
    sys.path.append(str(Path(__file__).resolve().parents[1]))
    import gitrec
    def gitlinks(rev):
        out = subprocess.run(["git", "ls-tree", "-r", "-z", rev], cwd=root, text=True, capture_output=True, check=True).stdout
        return {e.path: e.oid for e in gitrec.tree_entries(out) if e.kind == "commit"}
    try:
        at_base, at_head = gitlinks(base), gitlinks("HEAD")
    except subprocess.CalledProcessError as e:
        raise RuntimeError(f"git ls-tree failed: {e.stderr.strip()[:200]}")
    except gitrec.GitRecordError as e:
        raise RuntimeError(str(e)) from e
    for path, sha in at_base.items():
        src, dst = Path(root, path), Path(dest, path)
        if at_head.get(path) == sha and src.is_dir() and any(src.iterdir()):
            if path in ("tools/imgui", "tools/libchdr") and Path(root, "build/pc").exists():
                # configure_pc checks git submodule status. A symlink is not a checkout.
                subprocess.run(["git", "clone", "-q", "--no-checkout", str(src), str(dst)], check=True, timeout=600)
                subprocess.run(["git", "checkout", "-q", "--detach", sha], cwd=dst, check=True, timeout=600)
                continue
            if dst.is_dir() and not any(dst.iterdir()):
                dst.rmdir()
            if not os.path.lexists(dst):
                dst.symlink_to(src.resolve())
                links.append(dst)
            continue
        r = subprocess.run(["git", "submodule", "update", "--init", "--recursive", "--checkout", "--", path], cwd=dest, text=True,
                           capture_output=True, stdin=subprocess.DEVNULL, timeout=600)
        if r.returncode:
            raise RuntimeError(f"submodule {path} at BASE: {(r.stderr or r.stdout).strip()[:200]}")
    return links


def drop_tree(root, dest, links):
    """Remove the BASE worktree: our symlinks first (never followed), then the worktree."""
    for l in links:
        with contextlib.suppress(OSError):
            l.unlink()
    subprocess.run(["git", "worktree", "remove", "--force", str(dest)], cwd=root, capture_output=True, stdin=subprocess.DEVNULL)
    subprocess.run(["git", "worktree", "prune"], cwd=root, capture_output=True, stdin=subprocess.DEVNULL)
    shutil.rmtree(dest, ignore_errors=True)


def build_base(root, dest):
    """Recreate the products present in the gate, never reuse a TIP object.
    make pc needs the matching ELF first. The range gate may have no PC build."""
    source = Path(root, "build")
    target = dest / "build"
    if os.path.lexists(target):
        raise RuntimeError("unexpected BASE build directory or link")
    targets = []
    if (source / "us").exists() or (source / "pc").exists():
        targets.append("all")
    if (source / "pc").exists():
        targets.append("pc")
    if not targets:
        return
    jobs = os.environ.get("MJS_CPUS", "8")
    for goal in targets:
        print(f"mergetests: BASE make {goal}", flush=True)
        result = subprocess.run(["make", goal, f"JOBS={jobs}", f"PC_JOBS={jobs}"], cwd=dest, stdin=subprocess.DEVNULL, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=1800)
        if result.returncode:
            raise RuntimeError(f"BASE make {goal} exit {result.returncode}: {result.stdout[-2000:]}")
        if target.is_symlink() or not target.is_dir():
            raise RuntimeError(f"BASE make {goal} did not create a private build")
    for name in ("us/main.elf", "pc/pc_game", "pc/libpcrt.a"):
        if (source / name).is_file() and not (target / name).is_file():
            raise RuntimeError(f"BASE make left out {name}")


def run_base(base, run, cap, prefix, xenv, xargs, workers):
    """The same selection (those of its files BASE has), the same worker count and cap, on this host, in a worktree of BASE: the
    run_selection result, or {"error": reason} when the BASE run cannot start (no verdict, never a pass)."""
    root = git("rev-parse", "--show-toplevel").strip()
    try:
        sibling = os.environ.get("MML_DISC") and Path(root, "extract").is_symlink()
        # The game entry verifies extract against the checkout parent.
        tmp = Path(tempfile.mkdtemp(prefix="mergetests-base-", dir=Path(root).parent if sibling else None))
    except OSError as e:
        return {"error": f"no temporary folder for the BASE worktree: {e}"}
    dest, links = (tmp if sibling else tmp / "tree"), []
    try:
        try:
            links = base_tree(base, root, dest)
        except (RuntimeError, OSError, subprocess.SubprocessError) as e:
            return {"error": str(e)}
        have = [f for f in run if Path(dest, f).is_file()]
        print(f"mergetests: BASE {base[:12]}: {len(have)} of the {len(run)} selected files exist there"
              + (f" (not at BASE: {' '.join(f for f in run if f not in have)})" if len(have) < len(run) else ""), flush=True)
        if not have:
            return {"ids": [], "inconclusive": False, "capped": False}
        try:
            build_base(root, dest)
        except (RuntimeError, OSError, subprocess.SubprocessError) as e:
            return {"error": str(e)}
        print("mergetests: BASE-only failures from linked build: 0 (no build link)", flush=True)
        return run_selection(make_calls(have), cap, prefix, xenv, xargs, workers, keep_going=True, cwd=str(dest), label="BASE ")
    finally:
        drop_tree(root, dest, links)
        shutil.rmtree(tmp, ignore_errors=True)


def known_ids(path):
    """The node ids the tracked known-failure list holds (its table's last cell), or an empty set."""
    try:
        text = Path(path).read_text()
    except OSError:
        return set()
    return {m.group(1) for m in re.finditer(r"^\|[^|\n]*\|[^|\n]*\|[^|\n]*\|\s*`([^`\n]+)`\s*\|\s*$", text, re.M)}


def compare_verdict(a, run, tip_ids, tip, prefix, xenv, xargs, workers):
    """--base-compare: PASS when TIP adds no failure over BASE (same job, same host, same selection, same workers); see main."""
    base = git("rev-parse", "--verify", a.base + "^{commit}").strip()
    print_tracebacks(tip.get("out"), tip_ids, tip.get("tbs"))
    notes = [i for i in tip_ids if not is_node(i)]
    tip_nodes = [i for i in tip_ids if is_node(i)]
    if notes:
        print("mergetests: UNPROVED", *tip_nodes)
        if a.failed:
            Path(a.failed).write_text("".join(i + "\n" for i in tip_ids))
        print(f"mergetests: FAILED (not comparable with BASE: {'; '.join(notes)}) " + " ".join(tip_ids))
        return 1
    if tip.get("capped"):
        print("mergetests: UNPROVED", *tip_nodes)
        # m7-mergebase1fix1 (review P2 #1): the cap cut the TIP run off after a failure (the failing call itself, or a later call
        # with none of its own): what it did not run is unknown, so it FAILS as in strict mode, whatever BASE shares; no BASE run
        if a.failed:
            Path(a.failed).write_text("".join(i + "\n" for i in tip_nodes))
        print(f"mergetests: FAILED (the TIP run hit the cap after a failure; not compared with BASE) " + " ".join(tip_nodes))
        return 1
    print(f"mergetests: TIP has {len(tip_nodes)} failure(s); running the same selection at BASE {base[:12]} on this host", flush=True)
    b = run_base(base, run, a.cap, prefix, xenv, xargs, workers)
    if "error" in b:
        print("mergetests: UNPROVED", *tip_nodes)
        msg = (f"mergetests: NO VERDICT (MJS GAP: the BASE run could not start: {b['error']}); TIP failures "
               f"{len(tip_nodes)}: {' '.join(tip_nodes)}")
        if a.failed:
            Path(a.failed).write_text(f"no verdict: BASE run could not start: {b['error']}\n")
        print(msg)
        return NO_VERDICT
    base_nodes = [i for i in b["ids"] if is_node(i)]
    base_notes = [i for i in b["ids"] if not is_node(i)]
    incomplete = bool(base_notes) or b["inconclusive"] or b["capped"]
    left, right = tip.get("proofs", {}), b.get("proofs", {})
    shared = [i for i in tip_nodes if not incomplete and i in base_nodes and left.get(i) and left[i] == right.get(i)]
    new = [i for i in tip_nodes if i not in shared]
    for i in new:
        print(f"mergetests: UNPROVED {i} (BASE incomplete, missing or different failure evidence)")
    base_only = [i for i in base_nodes if i not in tip_nodes]
    listed = known_ids(a.known) if a.known else set()
    stamp, job = time.strftime("%Y-%m-%d"), os.environ.get("MJS_JOB_ID") or "none"
    for i in shared:
        print(f"mergetests: KNOWN {stamp} MJS {job} BASE {base[:12]} {i}" + (" (listed)" if i in listed else ""))
    def part(name, xs):
        return f"{len(xs)} {name}" + (f": {' '.join(xs)}" if xs else "")
    tail = f"{part('shared', shared)}; {part('BASE-only', base_only)}"
    if incomplete:
        why = "; ".join(base_notes) or "the BASE run hit the cap"
        if a.failed:
            Path(a.failed).write_text(f"no verdict: BASE run incomplete ({why})\n")
        print(f"mergetests: NO VERDICT vs BASE {base[:12]} (MJS GAP: the BASE run is incomplete: {why}); "
              f"{part('TIP failures not seen at BASE', new)}; {tail}")
        return NO_VERDICT
    if new:
        if a.failed:
            Path(a.failed).write_text("".join(i + "\n" for i in new))
        print(f"mergetests: FAILED vs BASE {base[:12]}: {part('new', new)}; {tail}")
        return 1
    print(f"mergetests: {len(run)} test files passed vs BASE {base[:12]}: 0 new; {tail}")
    return 0


def record_known(log, job, known):
    """--record-known: append the `mergetests: KNOWN` lines of LOG (those of MJS job JOB when given) to the tracked list KNOWN as
    table rows (date | MJS job | BASE | node id), once per (job, id); returns the count appended. Host side: mergetip.sh after a
    merge (the gate's own clone is thrown away)."""
    pat = re.compile(r"^mergetests: KNOWN (\d{4}-\d\d-\d\d) MJS (\S+) BASE ([0-9a-f]+) (.+?)(?: \(listed\))?$")
    try:
        text = Path(known).read_text()
    except OSError:
        return 0
    have = set(re.findall(r"^\|[^|\n]*\|\s*(\S+)\s*\|[^|\n]*\|\s*`([^`\n]+)`\s*\|\s*$", text, re.M))
    rows = []
    jobs = {job} if isinstance(job, str) else set(job or [])
    for line in Path(log).read_text(errors="replace").splitlines():
        m = pat.match(line.strip())
        if not m or (job and m.group(2) not in jobs) or (m.group(2), m.group(4)) in have:
            continue
        have.add((m.group(2), m.group(4)))
        rows.append(f"| {m.group(1)} | {m.group(2)} | {m.group(3)} | `{m.group(4)}` |\n")
    if rows:
        with open(known, "a") as fh:
            if not text.endswith("\n"):
                fh.write("\n")
            fh.writelines(rows)
    return len(rows)


if __name__ == "__main__":
    sys.exit(main())
