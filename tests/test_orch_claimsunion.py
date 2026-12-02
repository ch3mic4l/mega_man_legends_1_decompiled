"""Synthetic claims-union merges: drop exact copied rows, then require claimslint; malformed tables leave the merge open.
Fake build tools need no game data. Includes the t234 duplicate block and refusal controls."""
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
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("orch/mergetip.sh", "orch/mergetests.py", "orch/docunion.py", "claimslint.py"):  # docunion: m7-uniondup4
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n__pycache__/\n")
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


REFUSED = ("MERGE CONFLICT in lane: docs/claims.md (the union merge fails tools/claimslint.py after exact-row deduplication; "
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


def test_a_union_that_copies_an_ours_row_is_deduplicated(repo):
    """ours adds r1 then x, theirs y then r1: the union holds r1 twice; master already has it."""
    r, fake = repo
    res = merge(r, fake, rows("a"), rows("a", "r1", "x"), rows("a", "y", "r1"))
    assert res.returncode == 0, res.stdout + res.stderr
    claims = (r / "docs/claims.md").read_text()
    assert claims.count(rows("r1")) == 1
    assert claims == HEAD + rows("a", "r1", "x", "y") + TAIL
    assert not (r / ".git/MERGE_HEAD").exists()
    assert git(r, "log", "-1", "--format=%s").startswith("Merge lane at ")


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


def run_tip(r, fake, tip):
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def table(path):
    return [x for x in path.read_text().splitlines() if x.startswith("| ") and x != "| lane | scope | state |"]


def test_a_merge_that_brings_an_archived_row_back_is_swept(repo):
    """m7-claimsarch1: master swept row `a` into docs/claims-archive.md while the lane added `y` beside it; Git's union driver (the
    repo's .gitattributes) keeps the lane's copy of `a`, a row the archive holds word for word. m7-claimsarch1fix (orchestrator
    request): that is the only claims finding, so mergetip runs the sweep on the staged merge itself, stages both files, logs it
    and goes on: the merge commits with the copy dropped, the lane's new row kept and the archive holding `a` once."""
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
    res = run_tip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert not (r / ".git/MERGE_HEAD").exists() and git(r, "log", "-1", "--format=%P").split()[1] == tip
    assert git(r, "show", "HEAD:docs/claims.md") + "\n" == HEAD + rows("y", "b") + TAIL
    assert table(archive).count("| lane | a | released |") == 1 and git(r, "status", "--porcelain") == ""
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "a row docs/claims-archive.md already holds" in log
    assert "docs/claims.md: the union brought back rows docs/claims-archive.md holds; swept on the staged merge" in log
    assert "1 row(s): already archived (dropped)" in log
    body = git(r, "log", "-1", "--format=%B")
    assert "rows the union brought back from docs/claims-archive.md swept (tools/claimslint.py --archive)" in body
    assert "  1 row(s): already archived (dropped)" in body and "mt.claims" not in body and "out of" not in body


def test_an_old_format_lane_tip_merges_with_no_row_lost(repo):
    """A lane tip from before the archive (no docs/claims-archive.md on its side) that edited docs/claims.md: master since moved
    rows `a` (released) and `b` (finished) into the archive; the lane added `y` and released `c`. The union keeps the lane's copies
    of `a` and `b`; mergetip sweeps them and goes on. Every row of either side ends in docs/claims.md or the archive."""
    r, fake = repo
    (r / ".gitattributes").write_text("docs/claims.md merge=union\ndocs/claims-archive.md merge=union\n")
    claims, archive = r / "docs/claims.md", r / "docs/claims-archive.md"
    a, b, c = "| lane | a | released |", "| lane3 | m7-b r1: x | in review |", "| lane6 | m7-c r1: y | in progress |"
    c2 = "| lane6 | m7-c r1: y | released: done |"
    claims.write_text(HEAD + "\n".join((a, b, c)) + "\n" + TAIL)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base (old format: no archive)")
    git(r, "checkout", "-q", "-b", "lane")
    claims.write_text(HEAD + "\n".join((a, b, c2)) + "\n" + rows("y") + TAIL)
    git(r, "commit", "-qam", "lane: y added, c released")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    archive.write_text("# Claims archive\n\n| lane | scope | state |\n|---|---|---|\n" + a + "\n" + b + "\n")
    claims.write_text(HEAD + c + "\n" + rows("m") + TAIL)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "master: the m7-claimsarch1 move (a, b archived), m added")
    before = set(table(claims)) | set(table(archive)) | {a, b, c2, "| lane | y | open |"}
    res = run_tip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert not (r / ".git/MERGE_HEAD").exists() and git(r, "status", "--porcelain") == ""
    live, arch = table(claims), table(archive)
    assert set(live) | set(arch) == before                              # no row lost
    assert a not in live and b not in live and "| lane | y | open |" in live and "| lane | m | open |" in live
    assert len(arch) == len(set(arch)) and not set(live) & set(arch)    # each row once
    assert subprocess.run([sys.executable, "tools/claimslint.py"], cwd=r, capture_output=True).returncode == 0
    assert "swept on the staged merge" in (r / ".team/orch/mergetip.log").read_text()      # through the new path


def test_an_archived_row_beside_another_finding_is_still_refused(repo):
    """Only archive-held rows are swept: with a split table besides, mergetip refuses as before, the merge left staged."""
    r, fake = repo
    (r / ".gitattributes").write_text("docs/claims.md merge=union\ndocs/claims-archive.md merge=union\n")
    claims, archive = r / "docs/claims.md", r / "docs/claims-archive.md"
    archive.write_text("# Claims archive\n\n| lane | scope | state |\n|---|---|---|\n")
    claims.write_text(HEAD + "| lane | a | released |\n" + rows("b") + TAIL)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    claims.write_text(HEAD + rows("y") + "| lane | a | released |\n" + rows("b", None, "z") + TAIL)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    assert subprocess.run([sys.executable, "tools/claimslint.py", "--archive"], cwd=r, capture_output=True).returncode == 0
    git(r, "commit", "-qam", "master")
    res = run_tip(r, fake, tip)
    assert res.returncode == 1, res.stdout + res.stderr
    assert ("MERGE CONFLICT in lane: docs/claims.md (the merged table fails tools/claimslint.py; see " in res.stdout
            and "merge left staged for the orchestrator)" in res.stdout)
    log = (r / ".team/orch/mergetip.log").read_text()
    assert "a row docs/claims-archive.md already holds" in log and "splits it" in log and "swept on the staged merge" not in log
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "log", "-1", "--format=%s") == "master"
    assert table(archive) == ["| lane | a | released |"]                # nothing swept, nothing staged by the sweep
