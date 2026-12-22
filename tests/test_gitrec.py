"""tools/gitrec.py against real git children, and its failing ones (m7-toolfix20a). The record forms themselves are the corpus's
git-* families (tests/test_foreign_syntax.py)."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "mjs"), str(ROOT / "tools" / "orch")]
import fnlcensus_job  # noqa: E402
import gitrec  # noqa: E402
import msmerge  # noqa: E402
import namepreflight  # noqa: E402
import reportlint  # noqa: E402

BODY = "".join(f"line {i}\n" for i in range(20))


def git(repo, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=repo, check=True, capture_output=True,
                          text=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    """Two commits: keep/gone/old, then keep changed, gone deleted, old renamed to a name with a tab, new added."""
    (tmp_path / "old").write_text(BODY)
    (tmp_path / "keep").write_text("1\n")
    (tmp_path / "gone").write_text("something else\n")
    git(tmp_path, "init", "-q", "-b", "main")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-q", "-m", "first")
    git(tmp_path, "mv", "old", "a\tb")
    git(tmp_path, "rm", "-q", "gone")
    (tmp_path / "keep").write_text("2\n")
    (tmp_path / "new").write_text("n\n")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-q", "-m", "second\twith a tab")
    return tmp_path


def test_changes_of_a_real_diff(repo):
    assert sorted(gitrec.changes(repo, "-M", "HEAD~1", "HEAD")) == [
        ("A", None, None, "new"), ("D", None, "gone", None), ("M", None, "keep", "keep"), ("R", 100, "old", "a\tb")]
    assert gitrec.changes(repo, "HEAD", "HEAD") == []


def test_log_of_a_real_history_and_the_line_form(repo):
    first, second = git(repo, "rev-list", "--reverse", "HEAD").split()
    want = [(second, first, "second\twith a tab"), (first, "", "first")]
    assert gitrec.log(repo, ("%H", "%P", "%s")) == want
    assert gitrec.log(repo, ("%H", "%P", "%s"), "HEAD..HEAD") == []
    lines = gitrec.git(repo, "log", "--format=%H%x00%P%x00%s")
    assert gitrec.log_records(lines, 3, z=False) == want


@pytest.mark.parametrize("out, error", [
    ("0" * 40 + "\0a", "cut off"), ("0" * 40 + "\n", "has 1 fields, want 2"), ("0" * 40 + "\0a\0b\n", "has 3 fields"),
    ("abc\0a\n", "full commit sha"), ("\n", "has 1 fields")])
def test_line_records_refused(out, error):
    with pytest.raises(gitrec.GitRecordError, match=error):
        gitrec.log_records(out, 2, z=False)


def test_tree_and_index_entries_of_a_real_tree(repo):
    oid = git(repo, "rev-parse", "HEAD:new")
    assert ("100644", "blob", oid, "new") in gitrec.tree_entries(gitrec.git(repo, "ls-tree", "-r", "-z", "HEAD"))
    assert ("100644", oid, 0, "new") in gitrec.stage_entries(gitrec.git(repo, "ls-files", "--stage", "-z"))
    rows = gitrec.git(repo, "ls-tree", "-r", "HEAD", "--", "new", "keep")
    assert [e.path for e in gitrec.tree_entries(rows, z=False)] == ["keep", "new"]


def test_a_quoted_path_of_the_line_form_is_refused(repo):
    with pytest.raises(gitrec.GitRecordError, match="not `mode type"):
        gitrec.tree_entries(gitrec.git(repo, "ls-tree", "-r", "HEAD"), z=False)


def test_remote_refs_of_a_real_repository(repo):
    head = git(repo, "rev-parse", "HEAD")
    assert gitrec.remote_refs(gitrec.git(repo, "ls-remote", str(repo))) == [(head, "HEAD"), (head, "refs/heads/main")]


def test_a_path_that_is_not_utf8_keeps_its_bytes():
    change, = gitrec.name_status(b"A\0src/\xff.c\0")
    assert os.fsencode(change.new) == b"src/\xff.c"


# --- children: exit status, start, time -------------------------------------------------------------------------------------

def test_a_failed_child_raises(repo, tmp_path):
    for call in (lambda: gitrec.changes(repo, "nosuch", "HEAD"), lambda: gitrec.log(repo, ("%H",), "nosuch"),
                 lambda: gitrec.git(tmp_path / "missing", "status")):
        with pytest.raises(gitrec.GitRecordError):
            call()


def test_is_ancestor_yes_no_and_cannot_tell(repo, capsys):
    assert gitrec.is_ancestor(repo, "HEAD~1", "HEAD") is True
    assert gitrec.is_ancestor(repo, "HEAD", "HEAD~1") is False
    with pytest.raises(gitrec.GitRecordError, match="exited 128"):
        gitrec.is_ancestor(repo, "nosuch", "HEAD")
    assert gitrec.known_ancestor(repo, "HEAD", "HEAD~1", "tool") is False
    assert capsys.readouterr().err == ""
    assert gitrec.known_ancestor(repo, "nosuch", "HEAD", "tool") is False
    assert "tool: GAP: git merge-base --is-ancestor nosuch HEAD exited 128" in capsys.readouterr().err


@pytest.mark.parametrize("error", [subprocess.TimeoutExpired("git", 1), FileNotFoundError("git")])
def test_a_child_that_does_not_run_raises(monkeypatch, error):
    def fail(*_a, **_k):
        raise error
    monkeypatch.setattr(gitrec.subprocess, "run", fail)
    with pytest.raises(gitrec.GitRecordError, match=type(error).__name__):
        gitrec.is_ancestor(".", "a", "b")
    with pytest.raises(gitrec.GitRecordError, match=type(error).__name__):
        gitrec.git(".", "log")


# --- callers whose "no" would accept something: a git that cannot tell stops them ----------------------------------------------

@pytest.fixture
def cannot_tell(monkeypatch):
    def fail(*_a, **_k):
        raise gitrec.GitRecordError("git merge-base exited 128")
    monkeypatch.setattr(gitrec, "is_ancestor", fail)


def test_msmerge_chooses_no_order(repo, cannot_tell):
    with pytest.raises(msmerge.MergeError, match="exited 128.*--order"):
        msmerge.default_order(repo, "HEAD", "HEAD~1")


def test_chronology_is_unchecked_and_never_settled_by_dates(repo, cannot_tell):
    old, new = git(repo, "rev-parse", "HEAD~1"), git(repo, "rev-parse", "HEAD")
    found, notes = reportlint.chronology([f"{new} precedes {old}."], repo, lambda _i: False)
    assert found == []
    assert [rule for rule, _line, _text in notes] == ["U2"] and "exited 128" in notes[0][2] and "unchecked" in notes[0][2]


def test_namepreflight_ends_with_its_error(monkeypatch, capsys):
    def fail(_a):
        raise gitrec.GitRecordError("git merge-base exited 128")
    monkeypatch.setattr(namepreflight, "run", fail)
    assert namepreflight.main(["A..B"]) == 2
    assert "namepreflight: error: git merge-base exited 128" in capsys.readouterr().out


def test_the_census_job_refuses_a_failed_publication(monkeypatch):
    """The census publishes the plan's own shas under one ref (m7-mirrorpush1): it reads no branch list back from the mirror
    any more, so the state left to refuse is the publisher's own failure (a git child of it, an unreadable share)."""
    import mirrorpush

    def fail(*_a, **_k):
        raise mirrorpush.PublishError("git ls-remote exited 128")
    monkeypatch.setattr(mirrorpush, "bring", lambda *_a, **_k: None)
    monkeypatch.setattr(mirrorpush, "push", fail)
    job = {"ref": "refs/mjs/x", "heads": {"x": "1" * 40}, "head": "1" * 40, "linter": "2" * 40, "tree": ".",
           "bundle": {"parents": ["1" * 40, "2" * 40], "kept": {"x": "1" * 40}, "excluded": {}, "late": {}}}
    with pytest.raises(fnlcensus_job.shared.Refused, match="git ls-remote exited 128; nothing submitted"):
        fnlcensus_job.publish(job)
