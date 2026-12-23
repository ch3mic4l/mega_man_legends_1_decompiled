"""m7-mergeguard1 (orchestrator 2026-11-27: a hand merge's checks ran on automerge's merge tree): tools/orch/mergetip.sh refuses with
exit 3, touching nothing, while a merge is open (MERGE_HEAD) or another mergetip.sh holds .team/orch/mergetip.lock; tools/orch/automerge.sh
keeps a failed attempt's line in .team/orch/pending-merges-failed.txt and writes the am log tools/orch_wake.py's AUTOMERGE wake reads,
and keeps the line pending on mergetip.sh's exit 3. tmp repos with fake build tools and a fake `servbot`; never ~/MML1's tree."""
import fcntl
import functools
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

import pytest

import ready_clock
from orch_mjs import install

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))
import orch_wake as ow  # noqa: E402
from test_orch_wake import FakeShell  # noqa: E402


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    """master with one commit beyond the base, branch `lane` with one: a clean merge."""
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Mergeguard test")
    git(r, "config", "user.email", "mergeguard@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("orch/mergetip.sh", "orch/automerge.sh", "orch/mergetests.py", "orch/docunion.py", "claimslint.py"):
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "a.txt").write_text("base\n")
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    git(r, "checkout", "-q", "-b", "lane")
    (r / "b.txt").write_text("lane\n")
    git(r, "add", "b.txt")
    git(r, "commit", "-qm", "lane")
    git(r, "checkout", "-q", "master")
    (r / "a.txt").write_text("master\n")
    git(r, "commit", "-qam", "master")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def env_of(fake, **kw):
    return dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}", **kw)


def mergetip(r, fake):
    tip = git(r, "rev-parse", "lane")
    return tip, subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env_of(fake), text=True,
                               capture_output=True, stdin=subprocess.DEVNULL, timeout=300)


def snapshot(r):
    log = r / ".team/orch/mergetip.log"
    return git(r, "rev-parse", "HEAD"), git(r, "status", "--porcelain"), log.read_text() if log.exists() else None


def test_an_open_merge_is_refused_and_left_as_it_is(repo):
    r, fake = repo
    git(r, "merge", "--no-ff", "--no-commit", "lane")                          # a hand merge left open
    mh = (r / ".git/MERGE_HEAD").read_text()
    before = snapshot(r)
    tip, res = mergetip(r, fake)
    assert res.returncode == 3, res.stdout + res.stderr
    short = git(r, "rev-parse", "--short", "MERGE_HEAD")
    assert res.stdout.strip() == f"mergetip.sh: a merge is open (MERGE_HEAD {short}); finish or abort it first; not merging lane {tip}"
    assert (r / ".git/MERGE_HEAD").read_text() == mh and snapshot(r) == before   # nothing touched: no commit, no log line


def test_a_second_mergetip_is_refused_while_the_first_holds_its_lock(repo):
    r, fake = repo
    (r / ".team/orch").mkdir(parents=True)
    with open(r / ".team/orch/mergetip.lock", "a") as held:
        fcntl.flock(held, fcntl.LOCK_EX)                                          # a mergetip.sh run holds it (exclusive, fd 8)
        before = snapshot(r)
        tip, res = mergetip(r, fake)
        assert res.returncode == 3, res.stdout + res.stderr
        assert res.stdout.strip() == f"mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock); not merging lane {tip}"
        assert not (r / ".git/MERGE_HEAD").exists() and snapshot(r) == before
    tip, res = mergetip(r, fake)                                                  # released: the control merges and commits
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s") == f"Merge lane at {tip}: test" and not (r / ".git/MERGE_HEAD").exists()


def test_two_real_mergetips_at_once_one_is_refused(repo):
    """A real concurrent run: the first holds the lock while its checks run (a fake `make` that lasts until the test has seen the second
    one refused), the second starts meanwhile."""
    r, fake = repo
    gate = r.parent / "make-started"
    refused = r.parent / "second-refused"
    (fake / "make").write_text(f"#!/bin/sh\ntouch {gate}\ni=0\nuntil [ -e {refused} ]; do\n  i=$((i + 1))\n"
                               "  [ $i -lt 6000 ] || { echo 'fake make: the second mergetip never ended'; exit 1; }\n  sleep 0.05\ndone\nexit 0\n")
    tip = git(r, "rev-parse", "lane")
    live_head = git(r, "rev-parse", "HEAD")
    first = subprocess.Popen(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env_of(fake), text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
    try:
        ready_clock.wait_ready(gate.exists)                                       # the first is inside its checks, its merge open
        assert git(r, "rev-parse", "HEAD") == live_head and not (r / ".git/MERGE_HEAD").exists()
        _, res = mergetip(r, fake)
        assert res.returncode == 3 and "another mergetip.sh is running" in res.stdout, res.stdout + res.stderr
        assert first.poll() is None
    finally:
        refused.touch()
        out, _ = first.communicate(timeout=120)
    assert first.returncode == 0, out                                             # the first was not disturbed and committed
    assert git(r, "log", "-1", "--format=%s") == f"Merge lane at {tip}: test"


# --- automerge.sh: a failed attempt keeps its record; exit 3 keeps the line pending --------------------------------------------------------

def automerge(r, fake, mergetip_body, result=": PASS", timeout=120, mark=None):
    """automerge.sh with a fake servbot (job j1 done with RESULT) and a fake mergetip.sh; -> the CompletedProcess.
    With MARK the timeout begins when mergetip.sh has written that file."""
    (fake / "servbot").write_text(f"#!/bin/sh\necho 'state done'\necho 'result farmtest x{result}'\n")
    (fake / "servbot").chmod(0o755)
    (r / "tools/orch/mergetip.sh").write_text(mergetip_body)
    (r / ".team/orch").mkdir(parents=True, exist_ok=True)
    (r / ".team/orch/pending-merges.txt").write_text("lane6 " + "1" * 40 + " j1 the title\n")
    run = functools.partial(ready_clock.run, mark=mark) if mark else subprocess.run
    return run(["bash", "tools/orch/automerge.sh"], cwd=r, env=env_of(fake, AUTOMERGE_POLL="0.2"), text=True,
                          capture_output=True, stdin=subprocess.DEVNULL, timeout=timeout)


def watcher(r):
    return ow.Watcher(FakeShell(), root=r, dry_run=True)


def test_a_failed_merge_keeps_its_line_and_wakes_the_orchestrator(repo):
    r, fake = repo
    w = watcher(r)
    time.sleep(0.05)
    res = automerge(r, fake, "echo 'MERGE CONFLICT in lane6: 1 file(s) left for the orchestrator: a.txt'\nexit 1\n")
    ev = f"AUTOMERGE merge FAILED lane6 {'1' * 40} (exit 1): MERGE CONFLICT in lane6: 1 file(s) left for the orchestrator: a.txt"
    assert res.returncode == 0 and res.stdout.splitlines()[-1] == ev, res.stdout + res.stderr
    assert (r / ".team/orch/pending-merges.txt").read_text() == ""                # out of the pending list ...
    failed = (r / ".team/orch/pending-merges-failed.txt").read_text()            # ... but kept, with what failed
    assert f"lane6 {'1' * 40} j1 the title # {ev}" in failed
    logs = list((r / ".team/orch").glob("am-*.log"))
    assert len(logs) == 1 and logs[0].read_text() == ev + "\n"
    os.utime(logs[0], (time.time() + 5, time.time() + 5))
    assert w.poll().splitlines()[1] == ev                                         # the existing AUTOMERGE wake reports it


def test_a_failed_tip_test_keeps_its_line_too(repo):
    r, fake = repo
    res = automerge(r, fake, "exit 0\n", result=": FAIL (pc-test-farm)")
    assert res.returncode == 0 and "AUTOMERGE tip test FAILED lane6" in res.stdout
    assert "lane6 " + "1" * 40 + " j1 the title # AUTOMERGE tip test FAILED" in (r / ".team/orch/pending-merges-failed.txt").read_text()
    assert "AUTOMERGE tip test FAILED" in next((r / ".team/orch").glob("am-*.log")).read_text()


def test_a_refused_merge_stays_pending_and_is_tried_again(repo):
    """mergetip.sh's exit 3 (another mergetip, an open merge, a gate) is not now: the line stays, the next poll merges it."""
    r, fake = repo
    n = r.parent / "tries"
    body = (f"echo x >> {n}\n[ $(wc -l < {n}) -ge 2 ] && exit 0\n"
            "echo 'mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock); not merging'\nexit 3\n")
    res = automerge(r, fake, body)
    assert res.returncode == 0 and res.stdout.splitlines()[-1] == f"AUTOMERGE merged lane6 {'1' * 40}", res.stdout + res.stderr
    assert len(n.read_text().splitlines()) == 2                                   # refused once, then merged
    assert not (r / ".team/orch/pending-merges-failed.txt").exists()


def test_a_refusal_alone_never_ends_the_run_or_drops_the_line(repo):
    r, fake = repo
    refused = r.parent / "refused"
    with pytest.raises(subprocess.TimeoutExpired):
        automerge(r, fake, f"echo 'mergetip.sh: a merge is open (MERGE_HEAD abc); not merging'\necho x > {refused}\nexit 3\n", timeout=2, mark=refused)
    assert (r / ".team/orch/pending-merges.txt").read_text() == "lane6 " + "1" * 40 + " j1 the title\n"
    assert not list((r / ".team/orch").glob("am-*.log")) and not (r / ".team/orch/pending-merges-failed.txt").exists()
