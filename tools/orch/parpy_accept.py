#!/usr/bin/env python3
"""The acceptance runs of mergetests' parallel pytest (m7-parpytest1, its fix round m7-parpytest1fix, review P2 #3): the merge's test
selection given straight to `mergetests.main`, timed, with its outcome, peak memory and supervision read from its output.

The selection is the 45-file set of one real automerge (`.team/orch/mergetip.log`, the lane3 1e68895df6 merge of 2026-11-24 12:51:03,
whose serial run hit the 1200 s cap INCONCLUSIVE), listed below as MERGE_SET. It reaches `mergetests.main` this way: `changed_paths`
returns MERGE_SET and `select` returns {file: "acceptance set"} for each of them, so `plan` (the stored times, the cap, FILTERS'
-k files) and everything after it run exactly as at a merge. The stored times are `--times` (default: the orchestrator's
`~/MML1/.team/orch/pytest-times.tsv`).

    .venv/bin/python tools/orch/parpy_accept.py serial      [--cap 3000]          # MERGETESTS_WORKERS=0, the serial baseline
    .venv/bin/python tools/orch/parpy_accept.py parallel    [--runs 5] [--cap 3000] # MERGETESTS_WORKERS=8 (the default), MEMMAX 16G
    .venv/bin/python tools/orch/parpy_accept.py contention  [--cpus 24-31] [--burners 16] [--cap 3000]
    .venv/bin/python tools/orch/parpy_accept.py supervision [--cap 90]            # MERGE_SET + a synthetic hanging test file

`contention` starts BURNERS busy loops (`nice -n 19`, `taskset -c CPUS`) and runs the selection with pytest pinned to the same CPUs at
nice 19 (the pinned-contention recipe, scaled to a CPU set; docs/memory flake-repro notes), then stops the burners. `supervision`
writes `tests/test_zz_parpy_hang.py` (untracked, removed afterwards): a fixture that makes `build/us-pytest-hang` and a test that
sleeps 3000 s in it; with the cap at 90 s the run must end INCONCLUSIVE, naming the hanging test, with the fixture's teardown run
(no `build/us-pytest-hang` left) and no new process left with the tree as its working directory.

Each run prints one line `parpy_accept: <mode> run N: exit E, wall S s, P passed, F failed, K skipped, peak M MiB[, ...]` (the
counts from pytest's summary lines, the peak from mergetests' `peak memory` line), and the run's full output goes to
`--log-dir` (default `~/.cache/mml-tmp/parpy-accept`). Exit 0 when every run met its check (parallel/serial/contention: exit 0
and no failure; supervision: INCONCLUSIVE naming the hanging test, teardown done, nothing left), else 1.
"""
import argparse
import contextlib
import io
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/orch"))
import mergetests as mt  # noqa: E402

MERGE_SET = (
    "tests/test_formlint.py", "tests/test_configure_pc.py", "tests/test_family_apply.py", "tests/test_branchclash.py",
    "tests/test_families.py", "tests/test_functest_select.py", "tests/test_wrappers.py", "tests/test_gen_syms.py",
    "tests/test_ovl_link.py", "tests/test_claimslint.py", "tests/test_datawalk.py", "tests/test_split_ovl_text.py",
    "tests/test_extentlint.py", "tests/test_devicelint.py", "tests/test_tablecheck.py", "tests/test_untested_functional.py",
    "tests/test_decompile.py", "tests/test_pc_farm_build.py", "tests/test_pc_check.py", "tests/test_xdeclcheck.py",
    "tests/test_autodecomp_farm.py", "tests/test_callmap.py", "tests/test_fakematch.py", "tests/test_functest_names.py",
    "tests/test_functriage.py", "tests/test_lint_accepted.py", "tests/test_namepreflight.py", "tests/test_namepreflight_evidence.py",
    "tests/test_namepreflight_manifest.py", "tests/test_orch_claimsunion.py", "tests/test_orch_gate_rev.py",
    "tests/test_orch_mergetests.py", "tests/test_orch_regcheck.py", "tests/test_orch_renamemerge.py", "tests/test_reportlint.py",
    "tests/test_split_matrix.py", "tests/test_ci_remote.py", "tests/test_progress.py", "tests/test_configure.py",
    "tests/test_expected.py", "tests/test_closure.py", "tests/test_redux_gte.py", "tests/test_rename.py",
    "tests/test_release_check.py", "tests/test_next.py",
)
assert len(MERGE_SET) == 45 and len(set(MERGE_SET)) == 45

HANG = "tests/test_zz_parpy_hang.py"
HANG_DIR = ROOT / "build/us-pytest-hang"
HANG_TEST = f"{HANG}::test_hangs_in_a_fixture"
HANG_SOURCE = '''"""parpy_accept.py's supervision control (written for one run, removed afterwards)."""
import shutil
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


@pytest.fixture
def held():
    d = ROOT / "build/us-pytest-hang"
    d.mkdir(parents=True, exist_ok=True)
    yield d
    shutil.rmtree(d, ignore_errors=True)        # the teardown the cap's SIGINT must reach


def test_hangs_in_a_fixture(held):
    time.sleep(3000)
'''


def run_main(files, cap, times, env, log):
    """mergetests.main on FILES (the selection as a merge makes it, see the docstring) under ENV; (exit, wall s, output)."""
    saved = {k: os.environ.get(k) for k in env}
    os.environ.update(env)
    real_changed, real_select = mt.changed_paths, mt.select
    mt.changed_paths = lambda base: list(files)
    mt.select = lambda paths, tests: {f: "acceptance set" for f in files}
    buf = io.StringIO()
    t0 = time.monotonic()
    try:
        with contextlib.redirect_stdout(buf):
            rc = mt.main(["--base", "HEAD", "--cap", str(cap), "--times", str(times)])
    finally:
        wall = time.monotonic() - t0
        mt.changed_paths, mt.select = real_changed, real_select
        for k, v in saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v
    out = buf.getvalue()
    log.write_text(out)
    return rc, wall, out


def counts(out):
    """(passed, failed, skipped) summed over pytest's summary lines (`== N passed, M skipped in S s ==`)."""
    tot = {"passed": 0, "failed": 0, "skipped": 0, "error": 0}
    for line in out.splitlines():
        if re.search(r"\d+ (passed|failed|skipped|errors?)\b.* in [\d.]+s", line):
            for n, word in re.findall(r"(\d+) (passed|failed|skipped|errors?)\b", line):
                tot["error" if word.startswith("error") else word] += int(n)
    return tot["passed"], tot["failed"] + tot["error"], tot["skipped"]


def peak(out):
    m = re.findall(r"mergetests: peak memory (\d+) MiB", out)
    return max(map(int, m)) if m else None


def summary(mode, n, rc, wall, out, extra=""):
    p, f, s = counts(out)
    pk = peak(out)
    print(f"parpy_accept: {mode} run {n}: exit {rc}, wall {wall:.1f} s, {p} passed, {f} failed, {s} skipped, "
          f"peak {pk if pk is not None else 'n/a'} MiB{extra}", flush=True)
    return p, f


def in_tree():
    """pids of the processes (other than this one) whose working directory is the tree."""
    me, found = os.getpid(), set()
    for d in Path("/proc").iterdir():
        if d.name.isdigit() and int(d.name) != me:
            with contextlib.suppress(OSError):
                if os.readlink(d / "cwd") == str(ROOT):
                    found.add(int(d.name))
    return found


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("mode", choices=("serial", "parallel", "contention", "supervision"))
    ap.add_argument("--runs", type=int, default=1)
    ap.add_argument("--cap", type=float)
    ap.add_argument("--times", default=str(Path.home() / "MML1/.team/orch/pytest-times.tsv"))
    ap.add_argument("--cpus", default="24-31")
    ap.add_argument("--burners", type=int, default=16)
    ap.add_argument("--log-dir", default=str(Path.home() / ".cache/mml-tmp/parpy-accept"))
    a = ap.parse_args(argv)
    os.chdir(ROOT)
    logs = Path(a.log_dir)
    logs.mkdir(parents=True, exist_ok=True)
    cap = a.cap if a.cap is not None else (90.0 if a.mode == "supervision" else 3000.0)
    env = {"MERGETESTS_WORKERS": "0" if a.mode == "serial" else "8", "MERGETESTS_MEMMAX": "16G"}
    print(f"parpy_accept: {a.mode}, {len(MERGE_SET)} files, cap {cap:g} s, times {a.times}, env {env}", flush=True)
    ok = True
    if a.mode in ("serial", "parallel"):
        for n in range(1, a.runs + 1):
            rc, wall, out = run_main(MERGE_SET, cap, a.times, env, logs / f"{a.mode}-{n}.log")
            _, f = summary(a.mode, n, rc, wall, out)
            ok &= rc == 0 and f == 0 and "INCONCLUSIVE" not in out
    elif a.mode == "contention":
        burners = [subprocess.Popen(["taskset", "-c", a.cpus, "nice", "-n", "19", "sh", "-c", "while :; do :; done"],
                                    stdin=subprocess.DEVNULL, start_new_session=True) for _ in range(a.burners)]
        real_cmd = mt.pytest_cmd                # pytest pinned to the burners' CPU set at nice 19 (inside the memory cap's prefix)
        mt.pytest_cmd = lambda timeout: ["taskset", "-c", a.cpus, "nice", "-n", "19", *real_cmd(timeout)]
        try:
            rc, wall, out = run_main(MERGE_SET, cap, a.times, env, logs / "contention-1.log")
        finally:
            mt.pytest_cmd = real_cmd
            for b in burners:
                with contextlib.suppress(ProcessLookupError):
                    os.killpg(b.pid, signal.SIGKILL)
                b.wait()
        _, f = summary("contention", 1, rc, wall, out, f", {a.burners} burners on CPUs {a.cpus}")
        ok &= rc == 0 and f == 0 and "INCONCLUSIVE" not in out
    else:
        hang = ROOT / HANG
        if hang.exists():
            print(f"parpy_accept: {HANG} exists already; not overwritten")
            return 2
        hang.write_text(HANG_SOURCE)
        before = in_tree()                      # the shells and editors already there are not the run's
        try:
            rc, wall, out = run_main((*MERGE_SET, HANG), cap, a.times, env, logs / "supervision-1.log")
        finally:
            hang.unlink(missing_ok=True)
        line = next((ln for ln in out.splitlines() if ln.startswith("mergetests: INCONCLUSIVE")), "")
        named = HANG_TEST in line
        torn = not HANG_DIR.exists()
        left = sorted(in_tree() - before)       # a worker or a child the supervision missed
        summary("supervision", 1, rc, wall, out, f", INCONCLUSIVE {'names' if named else 'does NOT name'} the hanging test, "
                f"teardown {'ran' if torn else 'did NOT run'} ({HANG_DIR.relative_to(ROOT)} {'gone' if torn else 'left'}), "
                f"{len(left)} process(es) left in the tree {left}")
        print(f"parpy_accept: {line[:600]}")
        ok &= rc == 0 and named and torn and not left
        if HANG_DIR.exists():
            shutil.rmtree(HANG_DIR, ignore_errors=True)
    print(f"parpy_accept: {a.mode}: {'PASS' if ok else 'FAIL'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
