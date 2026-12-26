"""m7-mergefail1 (orchestrator 2026-11-27 12:34: git refused decomp's merge, `Your local changes to the following files would be
overwritten by merge ... Aborting`, and tools/orch/mergetip.sh ran make check, pc-check, make pc and mergetests on the unmerged master
tree, failing only at `git commit`): a merge git refuses (nonzero exit, no MERGE_HEAD) stops at once with one `MERGE REFUSED (git: ...)`
line and exit 1, no build or test run, nothing touched; a real conflict still reaches the resolvers and a clean merge is unchanged.
tmp repos with stub build tools that record each call; never ~/MML1's tree."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import install

ROOT = Path(__file__).resolve().parents[1]


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    """base: a.txt, c.txt, docs/naming-log/u.md; branch `lane` changes c.txt and adds b.txt; master changes a.txt (a clean merge)."""
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Mergefail test")
    git(r, "config", "user.email", "mergefail@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("orch/mergetip.sh", "orch/mergetests.py", "orch/docunion.py", "claimslint.py"):
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "docs/naming-log").mkdir(parents=True)
    (r / "docs/naming-log/u.md").write_text("# u\n\n## m7-old r1\n- old row\n")
    for name, text in (("a.txt", "base\n"), ("c.txt", "base\n")):
        (r / name).write_text(text)
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    git(r, "checkout", "-q", "-b", "lane")
    (r / "b.txt").write_text("lane\n")
    (r / "c.txt").write_text("lane\n")
    git(r, "add", "b.txt", "c.txt")
    git(r, "commit", "-qm", "lane")
    git(r, "checkout", "-q", "master")
    (r / "a.txt").write_text("master\n")
    git(r, "commit", "-qam", "master")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    calls = tmp_path / "calls.log"
    for tool in ("ninja", "make"):
        (fake / tool).write_text(f"#!/bin/sh\necho \"{tool} $*\" >> {calls}\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake, calls


def mergetip(r, fake):
    tip = git(r, "rev-parse", "lane")
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return tip, subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True,
                               capture_output=True, stdin=subprocess.DEVNULL, timeout=300)


def state(r):
    """HEAD, the index's tree and the worktree status: what "nothing touched" compares."""
    return git(r, "rev-parse", "HEAD"), git(r, "write-tree"), git(r, "status", "--porcelain", "--untracked-files=all")


def assert_refused(r, calls, tip, res, before, why):
    out = res.stdout.strip().splitlines()
    assert res.returncode == 1, res.stdout + res.stderr
    assert out[-1].startswith("MERGE REFUSED (git: error: ") and why in out[-1], out
    assert out[-1].endswith(") in lane (nothing touched; the tip stays open; see "
                            f"{r / '.team/orch/mergetip.log'})"), out[-1]
    assert not calls.exists(), calls.read_text()                                 # no configure/ninja/make check/pc-check/pc ran
    assert not (r / ".git/MERGE_HEAD").exists() and state(r) == before          # nothing touched: no merge, no commit, the edit kept
    log = (r / ".team/orch/mergetip.log").read_text()
    assert why in log and log.rstrip().endswith(out[-1])  # git's own message and the wake line in the log
    assert "CHECK FAILED" not in res.stdout and "MERGE CONFLICT" not in res.stdout and tip in log


def test_a_dirty_tracked_file_the_tip_changes_is_refused_at_once(repo):
    """Failing control at BASE: mergetip.sh went on to the stub builds (calls.log written) and failed only at `git commit`."""
    r, fake, calls = repo
    (r / "c.txt").write_text("a hand edit on master, not committed\n")
    before = state(r)
    tip, res = mergetip(r, fake)
    assert_refused(r, calls, tip, res, before, "not uptodate")
    assert "c.txt" in res.stdout.splitlines()[-1]
    assert (r / "c.txt").read_text() == "a hand edit on master, not committed\n"


def test_an_untracked_file_the_tip_adds_is_refused_at_once(repo):
    r, fake, calls = repo
    (r / "b.txt").write_text("untracked on master\n")
    before = state(r)
    tip, res = mergetip(r, fake)
    assert_refused(r, calls, tip, res, before, "would be overwritten")
    assert (r / "b.txt").read_text() == "untracked on master\n"


def test_a_real_conflict_still_reaches_the_resolvers_and_commits(repo):
    """Control (passes before and after): both sides add a section to docs/naming-log/u.md; the union resolver stages it, the checks
    run on the merged tree and the merge commits."""
    r, fake, calls = repo
    git(r, "checkout", "-q", "lane")
    with open(r / "docs/naming-log/u.md", "a") as f:
        f.write("\n## m7-lane r1\n- lane row\n")
    git(r, "commit", "-qam", "lane naming")
    git(r, "checkout", "-q", "master")
    with open(r / "docs/naming-log/u.md", "a") as f:
        f.write("\n## m7-master r1\n- master row\n")
    git(r, "commit", "-qam", "master naming")
    tip, res = mergetip(r, fake)
    assert res.returncode == 0, res.stdout + res.stderr
    assert "CONFLICT (content): Merge conflict in docs/naming-log/u.md" in (r / ".team/orch/mergetip.log").read_text()
    msg = git(r, "log", "-1", "--format=%B")
    assert msg.startswith(f"Merge lane at {tip}: test") and "docs/naming-log/u.md: both sides' rows kept (union)." in msg
    text = (r / "docs/naming-log/u.md").read_text()
    assert "- lane row" in text and "- master row" in text and "<<<<<<<" not in text
    assert "make check" in calls.read_text() and "MERGE REFUSED" not in res.stdout


def test_a_clean_merge_is_unchanged(repo):
    """Control (passes before and after): the checks run and the merge commits with both parents."""
    r, fake, calls = repo
    tip, res = mergetip(r, fake)
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s") == f"Merge lane at {tip}: test" and git(r, "rev-parse", "HEAD^2") == tip
    assert [l.split()[0:2] for l in calls.read_text().splitlines()] == [["ninja", "-j8"], ["ninja", "-j8"], ["make", "check"],
                                                                        ["make", "pc-check"], ["make", "pc"]]
    assert "MERGE REFUSED" not in res.stdout


@pytest.mark.parametrize("same_head", [False, True], ids=["ancestor", "equal-head"])
def test_a_contained_tip_skips_checks_and_automerge_marks_master_head(repo, monkeypatch, same_head):
    """Synthetic repo and Servbot stub: exercise the real shell/dispatcher boundary."""
    sys.path.insert(0, str(ROOT / "tools"))
    import orch_automerge as am

    r, fake, calls = repo
    git(r, "merge", "--no-ff", "-qm", "already landed", "lane")
    if same_head:
        git(r, "branch", "-f", "lane", "HEAD")
    tip = git(r, "rev-parse", "lane")
    # Any check path is a failure, including the pre-merge demotion tripwire.
    (r / "tools/demotecheck.py").write_text("raise SystemExit('unexpected demotion check')\n")
    git(r, "add", "tools/demotecheck.py")
    git(r, "commit", "-qm", "check sentinel")
    if same_head:
        git(r, "branch", "-f", "lane", "HEAD")
        tip = git(r, "rev-parse", "lane")
    before = state(r)
    marks = fake.parent / "marks.log"
    (fake / "servbot").write_text(f'#!/bin/sh\nprintf "%s\\n" "$*" >> "{marks}"\n')
    (fake / "servbot").chmod(0o755)
    monkeypatch.setenv("PATH", f"{fake}:{os.environ['PATH']}")
    sh = am.Shell(r)
    tip_rec = dict(id="t7", lane="lane", rev=tip, title="test", created=1)
    monkeypatch.setattr(sh, "ready_tips", lambda queue: [tip_rec])
    monkeypatch.setattr(sh, "tip", lambda tid: dict(tip_rec, state="open", status="ready") if tid == "t7" else None)
    event, tail = am.step(sh, "mml", "bash tools/orch/mergetip.sh")
    head = git(r, "rev-parse", "--short", "HEAD")
    assert event == f"AUTOMERGE tip t7 already in master at {head}: marked merged, no checks"
    assert marks.read_text().splitlines() == [f"tip merged t7 --as {head}"]
    assert not calls.exists()
    assert state(r) == before and not (r / ".git/MERGE_HEAD").exists()
    assert f"already in master at {git(r, 'rev-parse', 'HEAD')}: no checks" in (r / ".team/orch/mergetip.log").read_text()
