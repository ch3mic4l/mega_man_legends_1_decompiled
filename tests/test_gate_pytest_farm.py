"""tools/orch/gate_pytest_farm.py's timing file and shard plan, and tools/orch/gate_pytest.sh's split, fallback and retries with a fake pytest and
a fake runner (test_gate_pytest_sh_*). The runner's MJS shards and their evidence: tests/test_mjs_wire.py."""
import importlib.util
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
spec = importlib.util.spec_from_file_location("gate_pytest_farm", ROOT / "tools/orch/gate_pytest_farm.py")
gpf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gpf)


def test_pass_fetches_every_shard_and_deletes_the_folder(tmp_path):
    """The timing file (`SECONDS<TAB>FILE` lines) decides the shards; every file is in exactly one of them, with or without a usable row."""
    times = tmp_path / "pytest-times.tsv"
    times.write_text("70\ttests/test_a.py\n60.5\ttests/test_b.py\t9 tests\nslow\ttests/test_c.py\njunk\n")
    seconds = gpf.load_times(times)
    assert seconds == {"tests/test_a.py": 70.0, "tests/test_b.py": 60.5}
    files = ["tests/test_a.py", "tests/test_b.py", "tests/test_c.py"]
    shards = gpf.plan(files, seconds, target=80)
    assert sorted(f for s in shards for f in s) == files and ["tests/test_a.py"] in shards and len(shards) == 2
    assert gpf.load_times(tmp_path / "missing.tsv") == {}


def test_plan_balances_longest_first():
    t = {"a": 100, "b": 90, "c": 50, "d": 40, "e": 5}
    s = gpf.plan(list(t), t, target=100)
    assert len(s) == 3 and sorted(sum(t[f] for f in x) for x in s) == [90, 95, 100]
    assert gpf.plan(["a"], {}, shards=4) == [["a"]]
    assert len(gpf.plan([f"f{i}" for i in range(40)], {}, target=10)) == gpf.MAX_SHARDS


# --- tools/orch/gate_pytest.sh: the split by config/gate_pytest.tsv, the farm verdict, the local-window fallback and the retries ----------

FAKE_PYTEST = r"""#!/bin/bash
# fake pytest: records its files, fails when one of them holds FAIL; KILL in a file: its runner (the shard's subshell) dies, no rc written
for a in "$@"; do case $a in tests/*) grep -q KILL "$a" && kill -9 $(ps -o ppid= -p $PPID) $PPID;; esac; done
for a in "$@"; do case $a in tests/*) echo "$a" >> "$GP_RAN";; esac; done
for a in "$@"; do case $a in tests/*) grep -q FAIL "$a" && { echo "FAILED $a::t"; echo "1 failed in 0.1s"; exit 1; };; esac; done
for ((i=1; i<$#; i++)); do
  if [[ ${!i} = --basetemp ]]; then
    next=$((i + 1))
    printf '%s\n' "${!next}" >> "$GP_BASETEMPS"
  fi
done
# FLAKY in a file: it fails the first time only (a marker beside $GP_RAN remembers)
for a in "$@"; do case $a in tests/*) grep -q FLAKY "$a" && [ ! -e "$GP_RAN.flaked" ] && { touch "$GP_RAN.flaked"; echo "FAILED $a::t_flaky"; echo "1 failed in 0.1s"; exit 1; };; esac; done
echo "$# passed in 0.1s"
"""
FAKE_FARM = r"""#!/bin/bash
# fake gate_pytest_farm.py: --out DIR --rev R --times T FILE...; $GP_FARM_RC: 0 pass, 1 one failing shard, 2 no verdict,
# crash (a traceback, exit 1, no results), partial (exit 0 but only the first file's shard fetched), norc (exit 1, a shard without rc),
# norcpass (exit 0 and PASS, a shard without rc); $GP_FARM_RC2, when set, is the mode from the second call on (the retry)
echo try >> "$GP_FARM_CALLS"; echo "$4" >> "$GP_FARM_CALLS.rev"
# GP_MOVE: the branch moves while the first try runs (a commit lands on HEAD)
[ -n "$GP_MOVE" ] && git commit -q --allow-empty -m moved
[ -n "$GP_FARM_RC2" ] && [ "$(wc -l < "$GP_FARM_CALLS")" -ge 2 ] && GP_FARM_RC=$GP_FARM_RC2
out=$2; rev=$4; shift 6
[ "$GP_FARM_RC" = 2 ] && { echo "gate_pytest_farm: error: farm unreachable" >&2; echo "gate-pytest-farm: no verdict (farm unreachable)"; exit 2; }
# die: the coordinator (farm_part, this runner's parent) is killed before it records any result or fallback (review m7-retrolint3fix P1)
[ "$GP_FARM_RC" = die ] && { kill -9 $PPID; exit 1; }
printf '%s\n' "$rev" > "$out/farm00.rev"
# stale: no verdict (exit 2) but a complete set of rc-0 shards left, in a folder that cannot be written (it cannot be cleared either);
# pubfail: no verdict, and a folder farml0 beside the results blocks the fallback shard lists (review m7-retrolint3fix2 P1)
[ "$GP_FARM_RC" = stale ] && { printf '%s\n' "$@" > "$out/farm00"; echo "$# passed" > "$out/farm00.log"; echo 0 > "$out/farm00.rc"; chmod a-w "$out"
  echo "gate_pytest_farm: cleanup: rm failed" >&2; echo "gate-pytest-farm: no verdict (cleanup)"; exit 2; }
[ "$GP_FARM_RC" = pubfail ] && { mkdir -p "$(dirname "$out")/farml0"; echo "gate-pytest-farm: no verdict (farm unreachable)"; exit 2; }
[ "$GP_FARM_RC" = crash ] && { echo "FileNotFoundError: [Errno 2] No such file or directory: 'zstd'" >&2; exit 1; }
[ "$GP_FARM_RC" = partial ] && { echo "$1" > "$out/farm00"; echo "1 passed" > "$out/farm00.log"; echo 0 > "$out/farm00.rc"; echo "gate-pytest-farm: PASS (fake)"; exit 0; }
[ "$GP_FARM_RC" = norcpass ] && { printf '%s\n' "$@" > "$out/farm00"; echo "$# passed" > "$out/farm00.log"; echo "gate-pytest-farm: PASS (fake)"; exit 0; }
[ "$GP_FARM_RC" = norc ] && { printf '%s\n' "$@" > "$out/farm00"; echo "1 failed" > "$out/farm00.log"; echo "gate-pytest-farm: FAIL (fake)"; exit 1; }
printf '%s\n' "$@" > "$out/farm00"; echo "$# passed in 1.0s" > "$out/farm00.log"; echo 0 > "$out/farm00.rc"
[ "$GP_FARM_RC" = otherrev ] && printf '%s0000000000000000000000000000\n' "${rev:0:12}" > "$out/farm00.rev"
[ "$GP_FARM_RC" = norev ] && rm "$out/farm00.rev"
[ "$GP_FARM_RC" = nosummary ] && exit 0
case "$GP_FARM_RC" in
  split|swapped)
    a=$1 b=$2
    [ "$GP_FARM_RC" = swapped ] && { a=$2; b=$1; }
    printf '%s\n' "$a" > "$out/farm00"
    printf '%s\n' "$b" > "$out/farm01"
    cp "$out/farm00.rev" "$out/farm01.rev"
    cp "$out/farm00.log" "$out/farm01.log"
    cp "$out/farm00.rc" "$out/farm01.rc"
    ;;
esac
case "$GP_FARM_RC" in otherrev|norev|split|swapped|merged) echo "gate-pytest-farm: PASS (fake)"; exit 0;; esac
[ "$GP_FARM_RC" = flaky ] && [ "$(wc -l < "$GP_FARM_CALLS")" = 1 ] && { printf 'FAILED tests/test_a.py::t_net\n1 failed in 1.0s\n' > "$out/farm00.log"; echo 1 > "$out/farm00.rc"; echo "gate-pytest-farm: FAIL (fake)"; exit 1; }
[ "$GP_FARM_RC" = 1 ] && { printf 'FAILED tests/test_a.py::t_bad\n1 failed in 1.0s\n' > "$out/farm00.log"; echo 1 > "$out/farm00.rc"; echo "gate-pytest-farm: FAIL (fake)"; exit 1; }
echo "gate-pytest-farm: PASS (fake)"; [ "$GP_FARM_RC" = flaky ] && exit 0; exit $GP_FARM_RC
"""


@pytest.fixture
def shenv(tmp_path):
    t = tmp_path / "repo"
    for d in ("tools/orch", "tests", "config", ".team/orch"):
        (t / d).mkdir(parents=True)
    (t / "tools/orch/gate_pytest.sh").write_text((ROOT / "tools/orch/gate_pytest.sh").read_text())
    shutil.copy(ROOT / "tools/mml_temp.py", t / "tools/mml_temp.py")
    shutil.copy(ROOT / "tools/orch/gate_pytest_farm.py", t / "tools/orch")
    (t / "tools/pc").symlink_to(ROOT / "tools/pc", target_is_directory=True)
    (t / "tools/local_window.py").write_text((ROOT / "tools/local_window.py").read_text())
    (t / ".venv").symlink_to(ROOT / ".venv")
    for n in ("a", "b", "c", "pc_shutdown", "team_sh"):
        (t / f"tests/test_{n}.py").write_text("ok\n")
    (t / "config/gate_pytest.tsv").write_text("file\tclass\treason\ntests/test_a.py\tfarm\tx\ntests/test_b.py\tfarm\tx\ntests/test_c.py\tlocal\textract/\n")
    subprocess.run(["git", "init", "-q"], cwd=t, check=True)
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "base"], cwd=t, check=True)
    for name, body in (("pytest", FAKE_PYTEST), ("farm", FAKE_FARM)):
        p = tmp_path / name
        p.write_text(body)
        p.chmod(0o755)
    e = dict(os.environ, GATE_PYTEST_PYTEST=str(tmp_path / "pytest"), GATE_PYTEST_FARM=str(tmp_path / "farm"), GATE_PYTEST_RETRY_SECS="0",
             GATE_PYTEST_TRIES="2", GP_RAN=str(tmp_path / "ran"), GP_FARM_CALLS=str(tmp_path / "calls"), GP_FARM_RC="0",
             LOCAL_WINDOW_NOW="invalid-policy-clock", GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t",
             GIT_COMMITTER_EMAIL="t@t")
    log = tmp_path / "gate.log"

    scratch = tmp_path / "temp root"
    e.update(MML_TMPDIR=str(scratch), GP_BASETEMPS=str(tmp_path / "basetemps"))

    def run(**kw):
        r = subprocess.run(["bash", str(t / "tools/orch/gate_pytest.sh"), str(log)], env={**e, **kw}, capture_output=True, text=True, timeout=120)
        ran = sorted(set((tmp_path / "ran").read_text().split())) if (tmp_path / "ran").exists() else []
        calls = len((tmp_path / "calls").read_text().split()) if (tmp_path / "calls").exists() else 0
        return r.returncode, log.read_text(), ran, calls
    return {"repo": t, "run": run, "scratch": scratch, "basetemps": tmp_path / "basetemps"}


def test_gate_pytest_sh_gives_each_local_shard_its_own_cleaned_basetemp(shenv):
    rc, _, _, _ = shenv["run"]()
    bases = list(map(Path, shenv["basetemps"].read_text().splitlines()))
    assert rc == 0 and len(set(bases)) == len(bases) == 2
    assert all(base.parent.parent == shenv["scratch"] for base in bases)
    assert not list(shenv["scratch"].glob("mml-*"))


def test_gate_pytest_sh_cleans_scratch_on_invalid_revision(shenv):
    rc, log, _, _ = shenv["run"](GATE_PYTEST_REV="missing")
    assert rc and "names no commit" in log
    assert not list(shenv["scratch"].glob("mml-*"))


def test_gate_pytest_sh_farm_files_go_to_the_farm_the_rest_runs_here(shenv):
    rc, log, ran, calls = shenv["run"]()
    assert rc == 0 and calls == 1
    assert ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]                  # the farm's files never ran here; team_sh is out
    assert "gate-pytest farm00 (2 files): rc 0: 2 passed in 1.0s" in log
    assert "gate-pytest shard0 (1 files): rc 0:" in log and "gate-pytest shardS (1 files): rc 0:" in log


def test_gate_pytest_sh_a_failing_farm_shard_fails_twice_and_keeps_both_logs(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="1")
    assert rc == 1 and calls == 2 and "gate-pytest farm00 (2 files): rc 1: 1 failed in 1.0s" in log
    assert "FLAKY: farm00 tests/test_a.py::t_bad FAILED twice (retry rc 1: gate-pytest-farm: FAIL (fake))" in log
    kept = sorted(p.name for p in (shenv["repo"] / ".team/orch").iterdir())
    assert len(kept) == 2 and all(k.startswith("gate-pytest-farm00-") for k in kept) and sum(k.endswith("-retry.log") for k in kept) == 1


def test_gate_pytest_sh_a_flaky_farm_shard_passes_on_retry_and_is_named(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="flaky")
    assert rc == 0 and calls == 2 and "gate-pytest farm00 (2 files): rc 1:" in log
    assert "FLAKY: farm00 tests/test_a.py::t_net failed once, passed on retry" in log
    kept = [p.name for p in (shenv["repo"] / ".team/orch").iterdir()]
    assert len(kept) == 1 and kept[0].startswith("gate-pytest-farm00-") and "FAILED tests/test_a.py::t_net" in (shenv["repo"] / ".team/orch" / kept[0]).read_text()


@pytest.mark.parametrize("mode,why", [("partial", "farm00: file list differs from the required shard"),
                                      ("norcpass", "farm00: no exit code")])
def test_gate_pytest_sh_an_incomplete_farm_retry_that_says_pass_keeps_the_gate_failing(shenv, mode, why):
    # review m7-loopfix1 P2: a complete failing first attempt, then a retry that exits 0 with PASS but without every file's verdict
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="1", GP_FARM_RC2=mode)
    assert rc == 1 and calls == 2 and "passed on retry" not in log
    assert f"FLAKY: farm00 tests/test_a.py::t_bad FAILED twice (retry rc 2: the farm gave no verdict on the retry (exit 0, incomplete results: {why}))" in log


def test_gate_pytest_sh_a_retry_with_a_different_full_revision_cannot_pass(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="1", GP_FARM_RC2="otherrev")
    assert rc == 1 and calls == 2 and "passed on retry" not in log
    assert "FAILED twice (retry rc 2:" in log and "farm00: archive revision" in log


@pytest.mark.parametrize("mode,diagnostic", [("split", ""), ("merged", "missing required shard farm01"),
                                           ("swapped", "file list differs from the required shard")])
def test_gate_pytest_sh_requires_each_planned_shard_even_with_full_file_coverage(shenv, mode, diagnostic):
    times = shenv["repo"] / ".team/orch/pytest-times.tsv"
    times.write_text("70\ttests/test_a.py\n60\ttests/test_b.py\n")
    rc, log, ran, calls = shenv["run"](GP_FARM_RC=mode)
    if diagnostic:
        assert rc == 1 and calls == 2 and diagnostic in log and "(0 recorded): no verdict" in log
        assert "gate-pytest farm00 (" not in log
    else:
        assert rc == 0 and calls == 1 and "gate-pytest farm01 (1 files): rc 0" in log


@pytest.mark.parametrize("mode,diagnostic", [("otherrev", "farm00: archive revision"),
                                           ("norev", "archive revision (missing)"),
                                           ("nosummary", "its last line disagree")])
def test_gate_pytest_sh_rejects_complete_lists_without_revision_and_verdict(shenv, mode, diagnostic):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC=mode)
    assert rc == 1 and calls == 2 and diagnostic in log and "(0 recorded): no verdict" in log
    assert "gate-pytest farm00 (" not in log


def test_gate_pytest_sh_a_flaky_local_shard_passes_on_retry_and_a_broken_one_fails_twice(shenv):
    (shenv["repo"] / "tests/test_c.py").write_text("FLAKY\n")
    rc, log, ran, calls = shenv["run"]()
    assert rc == 0 and "FLAKY: shard0 tests/test_c.py::t_flaky failed once, passed on retry" in log
    (shenv["repo"] / "tests/test_c.py").write_text("FAIL\n")
    rc, log, ran, calls = shenv["run"]()
    assert rc == 1 and "FLAKY: shard0 tests/test_c.py::t FAILED twice (retry rc 1: 1 failed in 0.1s)" in log


@pytest.mark.parametrize("now", ["2026-11-02T05:30", "2026-12-01T10:00", "2026-11-01T21:00"])
def test_gate_pytest_sh_no_verdict_at_any_hour_runs_the_farm_files_here(shenv, now):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="2", LOCAL_WINDOW_NOW=now)
    assert rc == 0 and calls == 1 and "inside the local window" in log
    assert ran == ["tests/test_a.py", "tests/test_b.py", "tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest farml0 (1 files): rc 0" in log and "gate-pytest farml1 (1 files): rc 0" in log


def test_gate_pytest_sh_invalid_policy_clock_retries_the_farm_then_fails(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="2")
    assert rc == 1 and calls == 2 and "retry the farm in 0 min (try 1)" in log
    assert "the farm gave no verdict after 2 tries" in log and "gate-pytest none (2 files): rc 2: no farm verdict" in log
    assert "tests/test_a.py" not in ran


@pytest.mark.parametrize("mode", ["crash", "partial", "norc"])
def test_gate_pytest_sh_a_runner_crash_or_partial_results_is_no_verdict(shenv, mode):
    # review m7-gatefarm1 P1: a runner that exits 0/1 without a complete set of shard results must never give a green gate
    rc, log, ran, calls = shenv["run"](GP_FARM_RC=mode)
    assert rc == 1 and calls == 2 and "incomplete results" in log
    assert "the farm gave no verdict after 2 tries" in log and "gate-pytest none (2 files): rc 2: no farm verdict" in log
    assert "tests/test_a.py" not in ran and "tests/test_b.py" not in ran


def test_gate_pytest_sh_a_moving_branch_keeps_one_revision_for_the_try_and_the_retry(shenv, tmp_path):
    # m7-retrolint3 (immutable revision input): HEAD was resolved per call, so a retry after a commit landed tested another revision
    base = subprocess.run(["git", "rev-parse", "HEAD"], cwd=shenv["repo"], capture_output=True, text=True).stdout.strip()
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="flaky", GP_MOVE="1")
    moved = subprocess.run(["git", "rev-parse", "HEAD"], cwd=shenv["repo"], capture_output=True, text=True).stdout.strip()
    assert rc == 0 and calls == 2 and moved != base
    assert (tmp_path / "calls.rev").read_text().split() == [base, base]


def test_gate_pytest_sh_a_given_branch_is_resolved_once_before_the_first_submit(shenv, tmp_path):
    # review m7-retrolint3 P2: GATE_PYTEST_REV went to the farm as given, so a branch name was re-resolved per try; it is now one commit
    repo = shenv["repo"]
    subprocess.run(["git", "branch", "lane9"], cwd=repo, check=True)
    subprocess.run(["git", "checkout", "-q", "lane9"], cwd=repo, check=True)
    base = subprocess.run(["git", "rev-parse", "HEAD"], cwd=repo, capture_output=True, text=True).stdout.strip()
    rc, log, ran, calls = shenv["run"](GATE_PYTEST_REV="lane9", GP_FARM_RC="flaky", GP_MOVE="1")   # lane9 moves during the first try
    moved = subprocess.run(["git", "rev-parse", "lane9"], cwd=repo, capture_output=True, text=True).stdout.strip()
    assert rc == 0 and moved != base and (tmp_path / "calls.rev").read_text().split() == [base, base]


def test_gate_pytest_sh_a_given_revision_that_names_no_commit_fails_before_any_submit(shenv, tmp_path):
    rc, log, ran, calls = shenv["run"](GATE_PYTEST_REV="1" * 40)
    assert rc == 1 and calls == 0 and f"gate-pytest: GATE_PYTEST_REV={'1' * 40} names no commit" in log


def test_gate_pytest_sh_a_local_shard_without_an_exit_code_fails_the_gate(shenv):
    # m7-retrolint3 (every shard accounted for): a local shard whose runner died left no .rc and was skipped, so the gate passed
    (shenv["repo"] / "tests/test_c.py").write_text("KILL\n")
    rc, log, ran, calls = shenv["run"]()
    assert rc == 1 and "gate-pytest shard0: no exit code (its runner died): no verdict" in log


def test_gate_pytest_sh_a_fallback_farm_shard_without_an_exit_code_fails_the_gate(shenv):
    # review m7-retrolint3 P1: inside the window the farm's files run here as farmlN; a farmlN runner that died left no .rc and was
    # skipped, so the gate passed with a farm-assigned file untested
    (shenv["repo"] / "tests/test_a.py").write_text("KILL\n")
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="crash", LOCAL_WINDOW_NOW="2026-11-02T05:30")
    assert rc == 1 and re.search(r"gate-pytest farml[01]: no exit code \(its runner died\): no verdict", log)


@pytest.mark.parametrize("now", ["2026-11-02T12:00", "2026-11-02T05:30"])
def test_gate_pytest_sh_a_dead_farm_coordinator_fails_the_gate(shenv, now):
    # review m7-retrolint3fix P1: the coordinator died after clearing the farm results and before recording a fallback; the farm files
    # had neither a farm result nor a fallback .rc, and the gate passed on the local shards alone
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="die", LOCAL_WINDOW_NOW=now)
    assert rc == 1 and calls == 1 and ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest: the farm coordinator exited 137: no verdict" in log
    assert "gate-pytest: the farm files' recorded verdicts do not cover the 2 farm files exactly once (0 recorded): no verdict" in log


@pytest.mark.parametrize("now", ["2026-11-02T12:00", "2026-11-02T05:30"])
def test_gate_pytest_sh_a_rejected_try_s_stale_complete_results_never_count(shenv, now):
    # review m7-retrolint3fix2 P1: a no-verdict runner left complete rc-0 shards in a folder the coordinator could not clear (nor
    # publish the fallback lists into); the coordinator returned 0 and the final coverage check counted the rejected try's shards
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="stale", LOCAL_WINDOW_NOW=now)
    assert rc == 1 and calls == 1 and ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest: farm try 1: cannot clear its rejected results: no verdict" in log
    assert "gate-pytest: the farm coordinator exited 1: no verdict" in log
    assert "(0 recorded): no verdict" in log and "gate-pytest farm00" not in log


def test_gate_pytest_sh_a_fallback_that_cannot_be_published_fails_the_coordinator(shenv):
    # review m7-retrolint3fix2 P1: the fallback shard lists could not be written, and the coordinator still returned 0
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="pubfail", LOCAL_WINDOW_NOW="2026-11-02T05:30")
    assert rc == 1 and calls == 1 and ran == ["tests/test_c.py", "tests/test_pc_shutdown.py"]
    assert "gate-pytest: cannot publish the fallback shard lists: no verdict" in log
    assert "gate-pytest: the farm coordinator exited 1: no verdict" in log


def test_gate_pytest_sh_a_runner_crash_inside_the_window_runs_the_farm_files_here(shenv):
    rc, log, ran, calls = shenv["run"](GP_FARM_RC="crash", LOCAL_WINDOW_NOW="2026-11-02T05:30")
    assert rc == 0 and calls == 1 and "incomplete results (missing required shard farm00)" in log
    assert ran == ["tests/test_a.py", "tests/test_b.py", "tests/test_c.py", "tests/test_pc_shutdown.py"]


def test_no_farm_file_passes_silently_without_a_build_or_game_input():
    # review m7-gatefarm1 P2: a test that returns early when build/, expected/, objdiff or game data is missing counts as passed in the
    # farm's game-free archive, so the skip-count check cannot see the lost coverage; such a file must be class `local`
    guard = re.compile(r"^\s*(if|elif) .*(ROOT|build|expected|extract|asm/|objdiff|OBJDIFF|disks|assets).*(exists\(|is_file\(|is_dir\(|isfile|isdir)")
    rows = [l.split("\t") for l in (ROOT / "config/gate_pytest.tsv").read_text().splitlines() if l and not l.startswith(("#", "file\t"))]
    bad = []
    for f in (r[0] for r in rows if r[1] == "farm"):
        lines = (ROOT / f).read_text().splitlines()
        for i, l in enumerate(lines):
            if guard.match(l):
                nxt = " ".join(x.strip() for x in lines[i:i + 3])
                if re.search(r"\b(return|continue|pass)\b", nxt) and "skip" not in nxt:
                    bad.append(f"{f}:{i + 1}")
    assert bad == []


def test_gate_default_runs_all_classes_locally(shenv):
    rc, log, ran, calls = shenv["run"](MML_FARM='')
    assert rc == 0, log
    assert calls == 0
    assert {'tests/test_a.py', 'tests/test_b.py', 'tests/test_c.py'} <= set(ran)
