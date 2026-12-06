"""The gate lock (m7-gatelock1): tools/orch/gate.sh holds .team/orch/gate.lock and refuses a second gate; mergetip.sh refuses to merge
under a gate; tools/orch_gatelock.gate_running() tells a gate's exclusive hold from a merge's shared one. The scripts run from a copy in
a temporary git repo, so nothing here builds or touches this tree."""
import fcntl
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import install

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from orch_gatelock import gate_running  # noqa: E402


@pytest.fixture
def repo(tmp_path):
    (tmp_path / "tools/orch").mkdir(parents=True)
    install(tmp_path)
    shutil.copyfile(ROOT / "tools/branches.py", tmp_path / "tools/branches.py")
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("gate.sh", "mergetip.sh"):
        shutil.copy(ROOT / "tools/orch" / f, tmp_path / "tools/orch" / f)
    shutil.copy(ROOT / "tools/mml_temp.py", tmp_path / "tools")
    subprocess.run(["git", "init", "-q", str(tmp_path)], check=True)
    subprocess.run(["git", "-c", "user.name=gate", "-c", "user.email=gate@localhost",
                    "commit", "-q", "--allow-empty", "-m", "base"], cwd=tmp_path, check=True)
    (tmp_path / ".team/orch").mkdir(parents=True)
    return tmp_path


def hold(repo, mode, text=None):
    f = open(repo / ".team/orch/gate.lock", "a+")
    if text is not None:
        f.truncate(0)
        f.write(text)
        f.flush()
    fcntl.flock(f, mode)
    return f


def run(repo, *argv):
    return subprocess.run(["bash", str(repo / "tools/orch" / argv[0]), *argv[1:]], cwd=repo,
                          env=dict(os.environ, MML_TMPDIR=str(repo / "test scratch")), capture_output=True, text=True, timeout=60)


def test_mergetip_refuses_under_a_gate_and_touches_nothing(repo):
    lock = hold(repo, fcntl.LOCK_EX, "127 pid 1 started 2026-11-17 03:30\n")
    r = run(repo, "mergetip.sh", "lane6", "1" * 40, "x")
    assert r.returncode == 3 and r.stdout.strip() == f"mergetip.sh: gate 127 is running (.team/orch/gate.lock); not merging lane6 {'1' * 40}"
    assert not (repo / ".team/orch/mergetip.log").exists() and not (repo / ".git/MERGE_HEAD").exists()
    lock.close()


def test_a_second_gate_refuses_and_keeps_the_running_gates_log(repo):
    log = repo / ".team/orch/gate127.log"
    log.write_text("building\n")
    for mode in (fcntl.LOCK_EX, fcntl.LOCK_SH):                                   # a running gate, then a running merge
        lock = hold(repo, mode, "127 pid 1 started\n")
        r = run(repo, "gate.sh", "127")
        assert r.returncode == 4 and r.stdout.startswith("gate.sh: not starting gate 127: .team/orch/gate.lock is held (gate 127 or")
        assert log.read_text() == "building\n"
        lock.close()


def test_a_gate_holds_the_lock_while_it_runs_and_frees_it_on_exit(repo):
    # in the temporary repo the gate's first step (configure.py) is missing, so it fails at once: GATE60 FAILED, lock written and freed
    r = run(repo, "gate.sh", "128")
    assert r.returncode == 0 and (repo / ".team/orch/gate128.log").read_text().splitlines()[-1] == "GATE60 FAILED"
    assert (repo / ".team/orch/gate.lock").read_text().startswith("128 pid ")
    assert gate_running(repo) is None


def test_gate_running_tells_a_gate_from_a_merge(repo):
    assert gate_running(repo) is None                                            # no lock file
    lock = hold(repo, fcntl.LOCK_SH, "127 pid 1\n")
    assert gate_running(repo) is None                                            # a merge's shared hold
    lock.close()
    lock = hold(repo, fcntl.LOCK_EX, "")
    assert gate_running(repo) == "?"                                             # a gate whose file names no number
    lock.close()
