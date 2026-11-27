"""tools/orch/mergetip.sh on a docs/claims.md conflict (m7-orchtool1): after `git merge-file --union` the result must pass
tools/claimslint.py and add no exact copy of a row the ours side (master) already has (t234 2026-11-21: 89 copied rows after a blank
line); else the automerge is refused with Git's conflict left open. tmp repos with fake build tools (configure.py, ninja and make are
no-ops); nothing here needs game data."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"
TAIL = "\n## Coordination\n\ntext\n"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Claimsunion test")
    git(r, "config", "user.email", "claimsunion@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    for f in ("orch/mergetip.sh", "orch/mergetests.py", "orch/docunion.py", "claimslint.py"):  # docunion: m7-uniondup4
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "docs").mkdir()
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def rows(*names):
    """Claims rows named NAMES; None is a blank line."""
    return "".join("\n" if n is None else f"| lane | {n} | open |\n" for n in names)


def merge(r, fake, base, ours, theirs):
    claims = r / "docs/claims.md"
    claims.write_text(HEAD + base + TAIL)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    claims.write_text(HEAD + theirs + TAIL)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    claims.write_text(HEAD + ours + TAIL)
    git(r, "commit", "-qam", "master")
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


REFUSED = ("MERGE CONFLICT in lane: docs/claims.md (the union merge fails tools/claimslint.py or copies a row master already has; "
           "see ")


def assert_refused(r, res):
    assert res.returncode == 1, res.stdout + res.stderr
    assert REFUSED in res.stdout
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", "docs/claims.md")
    assert "<<<<<<<" in (r / "docs/claims.md").read_text()
    assert git(r, "log", "-1", "--format=%s") == "master"


def test_a_clean_union_merges(repo):
    r, fake = repo
    res = merge(r, fake, rows("a"), rows("a", "x"), rows("a", "y"))
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s").startswith("Merge lane at ")
    assert (r / "docs/claims.md").read_text() == HEAD + rows("a", "x", "y") + TAIL


def test_a_union_that_copies_an_ours_row_is_refused(repo):
    """ours adds r1 then x, theirs y then r1: the union holds r1 twice; master already has it."""
    r, fake = repo
    res = merge(r, fake, rows("a"), rows("a", "r1", "x"), rows("a", "y", "r1"))
    assert_refused(r, res)
    assert "an exact copy of a row the ours side already has: | lane | r1 | open |" in (r / ".team/orch/mergetip.log").read_text()


def test_a_union_that_splits_the_table_is_refused(repo):
    """t234's shape: the union puts a blank line among the rows."""
    r, fake = repo
    res = merge(r, fake, rows("a", "b"), rows("a", "x", "b"), rows("a", "y", None, "z", "b"))
    assert_refused(r, res)
    assert "splits it" in (r / ".team/orch/mergetip.log").read_text()


def test_a_clean_merge_that_splits_the_table_is_refused(repo):
    """No conflict, but the lane's blank line lands among the rows: refused before any build, the merge staged, nothing committed."""
    r, fake = repo
    res = merge(r, fake, rows("a"), rows("a", "x"), rows("a", None, "y"))
    assert res.returncode == 1, res.stdout + res.stderr
    assert ("MERGE CONFLICT in lane: docs/claims.md (the merged table fails tools/claimslint.py; see " in res.stdout
            and "merge left staged for the orchestrator)" in res.stdout)
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "log", "-1", "--format=%s") == "master"
    assert "splits it" in (r / ".team/orch/mergetip.log").read_text()


def test_a_failed_union_stages_nothing(repo):
    """m7-orchtool1fix (review P2 #1): a NUL on the incoming side makes `git merge-file --union` exit 255 with no union; the unchanged
    ours text passed claimslint and was staged, the incoming rows dropped. Now refused with the conflict stages still in the index."""
    r, fake = repo
    res = merge(r, fake, rows("a"), rows("a", "x"), rows("a") + "| lane | y\0 | open |\n")
    assert res.returncode == 1, res.stdout + res.stderr
    assert "MERGE CONFLICT in lane: docs/claims.md (git merge-file --union failed; see " in res.stdout
    stages = {line.split()[2] for line in git(r, "ls-files", "-u", "docs/claims.md").splitlines()}
    assert stages == {"1", "2", "3"}
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "log", "-1", "--format=%s") == "master"


def test_a_merge_that_brings_an_archived_row_back_is_refused(repo):
    """m7-claimsarch1: master swept row `a` into docs/claims-archive.md while the lane added `y` beside it; Git's union driver (the
    repo's .gitattributes) keeps the lane's copy of `a`, a row the archive holds word for word: refused, the sweep named, staged."""
    r, fake = repo
    (r / ".gitattributes").write_text("docs/claims.md merge=union\ndocs/claims-archive.md merge=union\n")
    archive = r / "docs/claims-archive.md"
    archive.write_text("# Claims archive\n\n" + "| lane | scope | state |\n|---|---|---|\n")
    git(r, "add", "-A")
    git(r, "commit", "-qm", "archive")
    claims = r / "docs/claims.md"
    claims.write_text(HEAD + "| lane | a | released |\n" + rows("b") + TAIL)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    claims.write_text(HEAD + rows("y") + "| lane | a | released |\n" + rows("b") + TAIL)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    assert subprocess.run([sys.executable, "tools/claimslint.py", "--archive"], cwd=r, capture_output=True).returncode == 0
    assert claims.read_text() == HEAD + rows("b") + TAIL and archive.read_text().endswith("| lane | a | released |\n")
    git(r, "commit", "-qam", "master")
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    res = subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                         stdin=subprocess.DEVNULL)
    assert res.returncode == 1, res.stdout + res.stderr
    assert ("MERGE CONFLICT in lane: docs/claims.md (the merged table fails tools/claimslint.py; see " in res.stdout
            and "run tools/claimslint.py --archive, stage both files" in res.stdout)
    assert "a row docs/claims-archive.md already holds" in (r / ".team/orch/mergetip.log").read_text()
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "log", "-1", "--format=%s") == "master"
    # the fix the message names: the sweep drops the copy, the lane's new row stays
    assert subprocess.run([sys.executable, "tools/claimslint.py", "--archive"], cwd=r, capture_output=True).returncode == 0
    assert claims.read_text() == HEAD + rows("y", "b") + TAIL
