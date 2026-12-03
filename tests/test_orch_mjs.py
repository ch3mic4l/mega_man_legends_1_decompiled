"""Integration checks at the public shell entry points using a synthetic, isolated MJS worker."""
import json
import os
import shutil
import subprocess

import pytest

from orch_mjs import records
from test_orch_gate_rev import ROOT, repo as gate_repo, sh  # noqa: F401  (shared synthetic integration checkout)


@pytest.fixture
def repo(gate_repo):
    root, _ = gate_repo
    helper = "tools/mjs/submit.py"
    (root / helper).parent.mkdir(exist_ok=True)
    shutil.copyfile(ROOT / helper, root / helper)
    sh(root, "add", helper)
    sh(root, "commit", "-qm", "Install the submit helper in the synthetic checkout")
    return gate_repo


def lane(root):
    sh(root, "checkout", "-qb", "lane")
    (root / "feature").write_text("from the lane\n")
    sh(root, "add", "feature")
    sh(root, "commit", "-qm", "feature")
    tip = sh(root, "rev-parse", "HEAD")
    sh(root, "checkout", "-q", "master")
    return tip


def test_green_fast_forwards_to_the_exact_checked_merge(repo):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    result, cmds = run("mergetip.sh", "lane", tip, "feature")
    assert result.returncode == 0, result.stdout + result.stderr
    job, = records()
    assert job["rev"] == sh(root, "rev-parse", "HEAD")
    assert sh(root, "show", "-s", "--format=%P", "HEAD").split() == [base, tip]
    assert job["key"] == "mml-merge-lane-" + job["rev"][:12] and "--home-only" in job["options"]
    assert job["command"][3:7] == [job["rev"], "0", base, tip]
    assert all(arg in job["options"] for arg in ("-c", "-m", "-t", "--priority"))
    assert "make check" in cmds and "make pc" in cmds
    assert job["id"] in (root / ".team/orch/merge.log").read_text()
    assert sh(root, "worktree", "list", "--porcelain").count("worktree ") == 1


@pytest.mark.parametrize("delayed_replies", [1, 2], ids=["reattach", "submit-timeout"])
def test_merge_submit_timeout_after_the_scheduler_accepts(repo, tmp_path, delayed_replies):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    attempts = tmp_path / "submit-attempts.jsonl"
    runner = tmp_path / "delayed_submit.py"
    # Let the fake scheduler accept the job before delaying its reply to the controller.
    runner.write_text(f"""\
import json
from pathlib import Path
import subprocess
import sys
import time

reply = subprocess.check_output([sys.executable, {os.environ["MML_ORCH_MJS_RUN"]!r}, *sys.argv[1:]], text=True)
attempts = Path({str(attempts)!r})
with attempts.open("a") as stream:
    print(json.dumps([sys.argv[1:], reply.strip()]), file=stream)
if len(attempts.read_text().splitlines()) <= {delayed_replies}:
    time.sleep(3)
print(reply, end="")
""")
    result, cmds = run("mergetip.sh", "lane", tip, "feature",
                       MML_ORCH_MJS_RUN=str(runner), MML_MJS_SUBMIT_TIMEOUT="1")
    assert attempts.is_file(), result.stdout + result.stderr
    (first, first_id), (second, second_id) = [json.loads(line) for line in attempts.read_text().splitlines()]
    job, = records()
    key = "mml-merge-lane-" + job["rev"][:12]
    assert first == second
    assert first_id == second_id == job["id"]
    assert first[first.index("--key") + 1] == job["key"] == key
    if delayed_replies == 1:
        assert result.returncode == 0, result.stdout + result.stderr
        assert job["state"] == "done" and sh(root, "rev-parse", "HEAD") == job["rev"]
        assert job["id"] in (root / ".team/orch/merge.log").read_text()
    else:
        assert result.returncode == 1 and result.stdout.startswith("CHECK FAILED (")
        assert f"submission timed out twice (1 s each, MML_MJS_SUBMIT_TIMEOUT); retain key {key}" in result.stdout
        assert job["state"] == "queued" and not cmds
        assert sh(root, "rev-parse", "HEAD") == base


@pytest.mark.parametrize("script", ["mergetip.sh", "gate.sh"])
def test_refused_submission_never_builds_on_the_host(repo, script):
    root, run = repo
    tip = lane(root)
    before = sh(root, "rev-parse", "HEAD")
    args = ["lane", tip, "feature"] if script == "mergetip.sh" else ["7"]
    result, cmds = run(script, *args, FAKE_REFUSE="1")
    assert sh(root, "rev-parse", "HEAD") == before and not (root / ".git/MERGE_HEAD").exists()
    assert not any(cmd.startswith(("make ", "ninja ", "python configure.py", "gate_pytest")) for cmd in cmds)
    assert records() == []
    if script == "mergetip.sh":
        assert result.returncode == 1 and "CHECK FAILED (MJS: submission refused" in result.stdout
    else:
        log = (root / ".team/orch/gate7.log").read_text()
        assert "MJS: submission refused" in log and log.splitlines()[-1] == "GATE60 FAILED"


def test_stale_green_is_discarded_and_new_merge_checked(repo):
    root, run = repo
    original = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    result, _ = run("mergetip.sh", "lane", tip, "feature", FAKE_MOVE_MASTER_ONCE="1")
    assert result.returncode == 0, result.stdout + result.stderr
    jobs = records()
    assert len(jobs) == 2 and all(j["state"] == "done" for j in jobs)
    winner, = [j for j in jobs if j["rev"] == sh(root, "rev-parse", "HEAD")]
    stale, = [j for j in jobs if j != winner]
    assert stale["command"][5] == original
    assert winner["command"][5] == sh(root, "rev-parse", "HEAD^1") != original
    assert sh(root, "show", "-s", "--format=%s", "HEAD^1") == "hand merge"
    assert sh(root, "rev-parse", "HEAD^2") == tip
    assert subprocess.run(["git", "merge-base", "--is-ancestor", stale["rev"], "HEAD"], cwd=root).returncode == 1
    assert stale["id"] not in (root / ".team/orch/merge.log").read_text()


def test_wait_ending_early_reattaches_to_the_same_job(repo):
    root, run = repo
    tip = lane(root)
    args = ("mergetip.sh", "lane", tip, "feature")
    times = root / ".team/orch/pytest-times.tsv"
    times.write_text("tests/test_example.py\t5\n")
    first, cmds = run(*args, FAKE_WAIT_TIMEOUT="1")
    assert first.returncode == 1 and "reattach using the same key" in first.stdout and not cmds
    queued, = records()
    assert queued["state"] == "queued" and queued["cwd"] == "/mjs/repos"
    times.write_text("tests/test_example.py\t30\n")
    second, _ = run(*args)
    assert second.returncode == 0, second.stdout + second.stderr
    finished, = records()
    assert finished["id"] == queued["id"] and finished["rev"] == sh(root, "rev-parse", "HEAD")


def test_repeated_green_gate_reattaches_after_updating_the_splat_stamp(repo):
    root, run = repo
    run("gate.sh", "17")
    first, = records()
    assert first["state"] == "done" and first["command"][-1] == "1"
    run("gate.sh", "17")
    assert (root / ".team/orch/gate17.log").read_text().splitlines()[-1].startswith("GATE60 GREEN ")
    assert records() == [first]


@pytest.mark.parametrize("loss", ["once", "twice"])
def test_only_confirmed_infrastructure_loss_retries_once(repo, loss):
    root, run = repo
    base = sh(root, "rev-parse", "HEAD")
    tip = lane(root)
    result, cmds = run("mergetip.sh", "lane", tip, "feature", FAKE_LOST=loss)
    original, retry = sorted(records(), key=lambda j: len(j["key"]))
    assert retry["key"] == original["key"] + "-retry1" and retry["rev"] == original["rev"]
    assert original["state"] == "lost"
    if loss == "once":
        assert result.returncode == 0 and retry["state"] == "done"
        assert sh(root, "rev-parse", "HEAD") == retry["rev"]
    else:
        assert result.returncode == 1 and "CHECK FAILED (MJS: synthetic host loss" in result.stdout
        assert retry["id"] in result.stdout and sh(root, "rev-parse", "HEAD") == base and not cmds
