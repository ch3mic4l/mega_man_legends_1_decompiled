"""tools/orch/gate.sh and tools/orch/mergetip.sh hold one revision for the whole run (m7-retrolint3, retro 2026-11-17 proposal 3: immutable
revision inputs), and the gate/merge bring `expected/` up to date (gate128). The scripts run from a copy in a temporary git repo with stub
build commands (python, ninja, make, gate_pytest.sh), so nothing here builds or touches this tree."""
import os
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
GIT_ENV = {"GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t"}
STUB = """#!/bin/bash
echo "{name} $*" >> "$CMDLOG"
[ "{name}" = make ] && [ "$1" = check ] && [ -n "$MOVE_ON_CHECK" ] && git commit -q --allow-empty -m "landed under the run"
[ "{name}" = make ] && [ "$1" = check ] && [ -n "$MOVE_BRANCH" ] && git update-ref refs/heads/$MOVE_BRANCH $(git commit-tree "$MOVE_BRANCH^{{tree}}" -p "$MOVE_BRANCH" -m moved)
exit 0
"""


def sh(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, capture_output=True, text=True, check=True, env={**os.environ, **GIT_ENV}).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    (r / "tools/orch").mkdir(parents=True)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".team/orch").mkdir(parents=True)
    for f in ("gate.sh", "mergetip.sh"):
        shutil.copy(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    bins = tmp_path / "bin"
    bins.mkdir()
    for name, path in (("python", r / ".venv/bin/python"), ("ninja", bins / "ninja"), ("make", bins / "make"),
                       ("gate_pytest", r / "tools/orch/gate_pytest.sh")):
        path.write_text(STUB.format(name=name) if name != "gate_pytest" else '#!/bin/bash\necho "gate_pytest rev=$GATE_PYTEST_REV" >> "$CMDLOG"\n')
        path.chmod(0o755)
    (r / ".gitignore").write_text(".team/\n.venv/\n")
    (r / "a.txt").write_text("a\n")
    sh(r, "init", "-q", "-b", "master")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "base")
    env = {**os.environ, **GIT_ENV, "PATH": f"{bins}:{os.environ['PATH']}", "CMDLOG": str(tmp_path / "cmds")}

    def run(*argv, **kw):
        p = subprocess.run(["bash", str(r / "tools/orch" / argv[0]), *argv[1:]], cwd=r, capture_output=True, text=True, timeout=60,
                           env={**env, **kw})
        cmds = (tmp_path / "cmds").read_text().splitlines() if (tmp_path / "cmds").exists() else []
        return p, cmds
    return r, run


def test_gate_green_names_the_revision_it_started_on_and_passes_it_to_the_pytest_part(repo):
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    p, cmds = run("gate.sh", "7")
    log = (r / ".team/orch/gate7.log").read_text()
    assert log.splitlines()[-1] == f"GATE60 GREEN {head[:len(log.split()[-1])]}"
    assert f"gate_pytest rev={head}" in cmds


def test_a_head_that_moves_during_the_gate_is_not_green(repo):
    r, run = repo
    head = sh(r, "rev-parse", "HEAD")
    p, cmds = run("gate.sh", "8", MOVE_ON_CHECK="1")
    log = (r / ".team/orch/gate8.log").read_text()
    assert sh(r, "rev-parse", "HEAD") != head
    assert "GATE: HEAD moved during the gate" in log and log.splitlines()[-1] == "GATE60 FAILED"


def test_mergetip_merges_the_commit_the_branch_named_when_it_started(repo):
    r, run = repo
    sh(r, "checkout", "-qb", "lane9")
    (r / "b.txt").write_text("b\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "lane work")
    tip = sh(r, "rev-parse", "HEAD")
    sh(r, "checkout", "-q", "master")
    p, cmds = run("mergetip.sh", "lane9", "lane9", "the work", MOVE_BRANCH="lane9")    # the lane moves while the checks run
    assert p.returncode == 0, p.stdout + p.stderr
    assert sh(r, "rev-parse", "lane9") != tip
    assert sh(r, "rev-parse", "HEAD^2") == tip
    assert sh(r, "log", "-1", "--format=%s") == f"Merge lane9 at {tip}: the work"


def test_mergetip_refuses_a_name_that_is_no_commit(repo):
    r, run = repo
    p, cmds = run("mergetip.sh", "lane9", "no-such-branch", "x")
    assert p.returncode == 2 and p.stdout.strip() == "mergetip.sh: no-such-branch names no commit"


def test_mergetip_union_merges_claims_in_a_scratch_folder_of_its_own(repo):
    # the conflict files went to a fixed scratchpad of an old orchestrator session; with that folder gone the union merge broke
    r, run = repo
    (r / "docs").mkdir()
    (r / "docs/claims.md").write_text("| a | x | open |\n")
    sh(r, "add", "-A")
    sh(r, "commit", "-qm", "claims")
    sh(r, "checkout", "-qb", "lane9")
    (r / "docs/claims.md").write_text("| a | x | open |\n| lane9 | y | open |\n")
    sh(r, "commit", "-qam", "lane row")
    sh(r, "checkout", "-q", "master")
    (r / "docs/claims.md").write_text("| a | x | open |\n| master | z | open |\n")
    sh(r, "commit", "-qam", "master row")
    p, cmds = run("mergetip.sh", "lane9", "lane9", "rows")
    assert p.returncode == 0, p.stdout + p.stderr
    text = (r / "docs/claims.md").read_text()
    assert "| lane9 | y | open |" in text and "| master | z | open |" in text
