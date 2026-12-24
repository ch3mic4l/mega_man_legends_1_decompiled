"""Opt in only the pre-retirement fake-farm protocol suites; no core dumps from the programs the tests crash."""
import resource

import pytest

# Several tests crash a child on purpose (SIGSEGV, abort()) with the checkout as its working directory. Where the kernel's core_pattern is a
# plain file name and the job's core limit is not 0, each crash leaves a `core.PID` in the repository root, and a test that inventories the
# tree at that moment sees it: tools/rename.py's real-tree dry run refused with exit 2 (m7-flaketest1). Set at import, so every test's
# children inherit it, in each xdist worker too.
resource.setrlimit(resource.RLIMIT_CORE, (0, resource.getrlimit(resource.RLIMIT_CORE)[1]))


@pytest.fixture(autouse=True)
def fake_farm_opt_in(request, monkeypatch):
    # These suites use fake ssh/farm or retained synthetic records, never real hosts.
    if request.module.__name__.split(".")[-1] in {
        "test_functest_farm", "test_farm_node_setup", "test_pc_farm_build", "test_permute_farm",
        "test_permute_sweep", "test_permute_sweep_matrix", "test_autodecomp_farm",
        "test_walk_farm", "test_gate_pytest_farm", "test_release_check",
        "test_san_test", "test_ci_remote", "test_checksummary", "test_reportlint",
        "test_reportlint_packet",
    }:
        monkeypatch.setenv("MML_FARM", "1")


# The CPU allocation an MJS job exports (tools/mjs/entry.sh: MAKEFLAGS="JOBS=N PC_JOBS=N", MML_*_JOBS; MJS: MJS_CPUS, MJS_JOB_ID) is the
# job's, not a test's: tests that read the defaults (configure_pc's 16-job cap, the permuter fake jobs' FARM_CPUS) would see the job's
# share instead. Each test starts without it, as on a workstation; a test that wants a value sets it itself (m7-mjsenv1).
ALLOCATION = ("MJS_CPUS", "MJS_NODE", "MJS_JOB_ID", "JOBS", "PC_JOBS", "MML_SPLAT_JOBS", "MML_ARC_JOBS")


# Every MJS_* and FARM_* variable too (m7-retrotool16, retro 2026-12-02 #2): the scheduler's and the farm's whole environment is the
# job's, and the synthetic jobs the tests start inherit os.environ (mjswire1fix1: an inherited MJS_CPUS overrode the count a
# fake permuter job asked for, 56 tip-only failures). A test that wants one sets it itself, after this fixture.
SCHEDULER_PREFIXES = ("MJS_", "FARM_")


@pytest.fixture(autouse=True)
def no_job_allocation(monkeypatch):
    import os
    # The one input a test needs from its job: MJS's mjswake.py (tools/mjs/run.py wait_script_input; m7-smalltools20a)
    if os.environ.get("MJS_INPUTS") and not os.environ.get("MJSWAKE_SCRIPT"):
        monkeypatch.setenv("MJSWAKE_SCRIPT", os.path.join(os.environ["MJS_INPUTS"], "mjswake.py"))
    for name in ALLOCATION:
        monkeypatch.delenv(name, raising=False)
    for name in [n for n in os.environ if n.startswith(SCHEDULER_PREFIXES)]:
        monkeypatch.delenv(name, raising=False)
    flags = os.environ.get("MAKEFLAGS")
    if flags is not None:
        kept = " ".join(w for w in flags.split() if not w.startswith(("JOBS=", "PC_JOBS=")))
        if kept:
            monkeypatch.setenv("MAKEFLAGS", kept)
        else:
            monkeypatch.delenv("MAKEFLAGS")


@pytest.fixture(autouse=True)
def synthetic_orch_mjs(request, monkeypatch):
    if request.module.__name__.split(".")[-1] in {
        "test_orch_mjs", "test_orch_gate_rev", "test_orch_gatelock", "test_orch_mergefail",
        "test_orch_mergeguard", "test_orch_mergetests", "test_orch_submodule", "test_orch_claimsunion",
        "test_orch_docunion", "test_orch_regcheck", "test_orch_renamemerge", "test_mergeharden",
        "test_namingsplit", "test_playthrough_split", "test_symmerge", "test_demotecheck",
    }:
        from orch_mjs import setup
        setup(request.getfixturevalue("tmp_path") / "mjs", monkeypatch)


# Since the cutover (2026-12-06, docs/cutover.md) config/branches.yaml says `integration: mml1-1.0`, but the fixture repositories the
# tests build are on `master`, and the tools they start read tools/branches.py's integration_branch() (343 failures at mml1-1.0,
# "unknown revision 'mml1-1.0'"; m7-cutfix1). Every test therefore starts with the fixture repos' branch as the override; the real
# configuration is read only by a test that removes it (monkeypatch.delenv, after this fixture: tests/test_branches.py,
# tests/test_branches_servbot.py, tests/test_cutover.py), or whose fixture repository has a branch configuration of its own
# (tests/test_orch_submodule.py). The tools that act on a real checkout strip the variable themselves
# (tools/mjs/namepreflight_entry.py, tools/mjs/reportlint_entry.py, tools/orch/cutover.py).
@pytest.fixture(autouse=True)
def fixture_integration_branch(monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "master")
