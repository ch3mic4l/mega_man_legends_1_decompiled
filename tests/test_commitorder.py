"""tools/commitorder.py, the pre-commit check order gate (m7-retrotool25), and tools/mjs/run.py's submission record.

Synthetic git repositories in pytest's tmp dirs only (run with --basetemp under ~/.cache/mml-tmp/retrotool25 or a job's
own folder), never a real lane; no MJS calls (the submit is faked)."""
import importlib.util
import json
import os
import shlex
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/mjs"))
import commitorder as co  # noqa: E402

spec = importlib.util.spec_from_file_location("commitorder_runner", ROOT / "tools/mjs/run.py")
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)

CLAIMS = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n| lane9 | m7-synthetic r1: `src/` | live |\n"


def git(tree, *args):
    env = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}
    return subprocess.run(["git", *args], cwd=tree, check=True, capture_output=True, text=True, env=env).stdout.strip()


def commit(tree, path, text="x\n"):
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(p.read_text() + text if p.exists() else text)
    git(tree, "add", path)
    git(tree, "commit", "-qm", f"edit {path}")
    return git(tree, "rev-parse", "HEAD")


def stage(tree, path, text="staged\n"):
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(p.read_text() + text if p.exists() else text)
    git(tree, "add", path)


def record(tree, sha, argv, kind="submit"):
    co.append_record({"kind": kind, "job": "job-1", "rev": sha, "submitted": 1.0, "argv": argv,
                      "cmd": shlex.join(argv)}, cwd=tree)


def entry(sha, *cmd):
    return ["/opt/mml/entry.sh", sha, *cmd]


@pytest.fixture(autouse=True)
def integration(monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "integ")
    monkeypatch.delenv(co.SKIP_ENV, raising=False)


@pytest.fixture
def lane(tmp_path):
    """A repo: integ (base commit with the claims table naming lane9), lane9 checked out at it."""
    git(tmp_path, "init", "-q", "-b", "integ")
    (tmp_path / "docs").mkdir()
    (tmp_path / "docs/claims.md").write_text(CLAIMS)
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base")
    git(tmp_path, "branch", "master")
    git(tmp_path, "checkout", "-q", "-b", "lane9")
    return tmp_path


def gate(tree):
    return co.staged(cwd=tree)


# --- the hook's decisions ---------------------------------------------------------------------------------------------

def test_first_code_commit_of_a_lane_is_allowed(lane):
    stage(lane, "src/a.c")
    assert gate(lane) == (0, None)


def test_code_after_an_unchecked_code_commit_is_refused(lane):
    prev = commit(lane, "src/a.c")
    commit(lane, "docs/notes.md")                       # a documents-only commit between them changes nothing
    stage(lane, "src/b.c")
    code, msg = gate(lane)
    assert code == 1 and prev in msg and "tools/mjs/run.py " + prev in msg and "make check" in msg


def test_code_after_a_recorded_make_check_is_allowed(lane):
    prev = commit(lane, "src/a.c")
    record(lane, prev, entry(prev, "make", "check"))
    stage(lane, "src/b.c")
    assert gate(lane) == (0, None)


@pytest.mark.parametrize("script", [
    "make check; make pc-check",                        # bash -ec: the check is a step of its own
    "make check && make pc-check && make hygiene",      # the script's last && chain
])
def test_allowlisted_bash_forms_are_allowed(lane, script):
    prev = commit(lane, "src/a.c")
    record(lane, prev, entry(prev, "bash", "-ec", script))
    stage(lane, "src/b.c")
    assert gate(lane) == (0, None)


@pytest.mark.parametrize("cmd", [
    ["bash", "-ec", "echo make check"],                 # a mere mention
    ["bash", "-ec", "grep 'make check' Makefile"],      # a mention as an argument
    ["make", "-n", "check"],                            # dry run
    ["bash", "-c", "make check || true"],               # status swallowed
    ["bash", "-c", "make check | tail -5; make pc-check"],   # pipe without pipefail, not last
    ["bash", "-ec", "exit 0; make check"],              # ends before the check
    ["bash", "-ec", "git checkout HEAD~1; make check"], # moves the tree
    ["make", "pc-check"],                               # another check
])
def test_negative_controls_are_refused(lane, cmd):
    prev = commit(lane, "src/a.c")
    record(lane, prev, entry(prev, *cmd))
    stage(lane, "src/b.c")
    assert gate(lane)[0] == 1


def test_record_at_another_revision_is_refused(lane):
    prev = commit(lane, "src/a.c")
    other = "b" * 40
    record(lane, other, entry(other, "make", "check"))  # the right form, the wrong commit
    record(lane, prev, entry(other, "make", "check"))   # rev field says prev, the job runs another SHA
    record(lane, prev, entry(prev[:10], "make", "check"))   # abbreviated SHA in the entry
    record(lane, prev, entry(prev, "make", "check"), kind="skip")
    stage(lane, "src/b.c")
    assert gate(lane)[0] == 1


def test_garbled_record_lines_prove_nothing(lane):
    prev = commit(lane, "src/a.c")
    path = co.record_path(lane)
    path.write_text("not json\n[1, 2]\n" + json.dumps({"kind": "submit", "rev": prev, "argv": "make check"}) + "\n")
    stage(lane, "src/b.c")
    assert gate(lane)[0] == 1


def test_documents_only_commit_is_allowed(lane):
    commit(lane, "src/a.c")
    stage(lane, "docs/notes.md")
    stage(lane, "tools/some_tool.py")                  # a tool outside covered() is no make-check input
    assert gate(lane) == (0, None)


def test_first_code_commit_after_an_integration_merge_is_allowed(lane):
    commit(lane, "src/a.c")                            # unchecked, but before the merge
    git(lane, "checkout", "-q", "integ")
    commit(lane, "docs/integ.md")
    git(lane, "checkout", "-q", "lane9")
    git(lane, "merge", "-q", "--no-ff", "--no-edit", "integ")
    stage(lane, "src/b.c")
    assert gate(lane) == (0, None)
    git(lane, "commit", "-qm", "b")                    # the next one after it needs b's check
    stage(lane, "src/c.c")
    assert gate(lane)[0] == 1


def test_merge_of_another_branch_does_not_reset_the_order(lane):
    prev = commit(lane, "src/a.c")
    git(lane, "checkout", "-q", "-b", "side")
    commit(lane, "docs/side.md")
    git(lane, "checkout", "-q", "lane9")
    git(lane, "merge", "-q", "--no-ff", "--no-edit", "side")
    stage(lane, "src/b.c")
    code, msg = gate(lane)
    assert code == 1 and prev in msg


def test_direct_merge_of_a_topic_integration_holds_does_not_reset_the_order(lane):
    """Review m7-retrotool25 r1 #1: T forked from the lane base, merged into integ --no-ff, integ advances; the lane makes
    unchecked code commit A, then merges T directly. T is an ancestor of integ but no integ tip: A still needs its check."""
    git(lane, "checkout", "-q", "-b", "topic", "integ")
    commit(lane, "src/t.c")
    git(lane, "checkout", "-q", "integ")
    git(lane, "merge", "-q", "--no-ff", "--no-edit", "topic")
    commit(lane, "docs/integ.md")                      # integ advances past the topic merge
    git(lane, "checkout", "-q", "lane9")
    a = commit(lane, "src/a.c")                        # unchecked code commit A
    git(lane, "merge", "-q", "--no-ff", "--no-edit", "topic")
    assert git(lane, "merge-base", "--is-ancestor", "topic", "integ") == ""   # T is held by integ
    stage(lane, "src/b.c")
    code, msg = gate(lane)
    assert code == 1 and a in msg
    record(lane, a, entry(a, "make", "check"))         # with A's record the same commit goes through
    assert gate(lane) == (0, None)


def test_merge_of_an_older_integration_tip_keeps_its_exemption(lane):
    """Positive control: a merge of a tip integ has since moved past (still on its first-parent history) resets."""
    commit(lane, "src/a.c")                            # unchecked, but before the merge
    git(lane, "checkout", "-q", "-b", "topic", "integ")
    commit(lane, "src/t.c")
    git(lane, "checkout", "-q", "integ")
    git(lane, "merge", "-q", "--no-ff", "--no-edit", "topic")
    old_tip = git(lane, "rev-parse", "HEAD")           # an integration tip that is itself a merge
    commit(lane, "docs/integ.md")                      # integ advances
    git(lane, "checkout", "-q", "lane9")
    git(lane, "merge", "-q", "--no-ff", "--no-edit", old_tip)
    stage(lane, "src/b.c")
    assert gate(lane) == (0, None)


def test_unreadable_integration_history_is_refused(lane, monkeypatch):
    commit(lane, "src/a.c")
    git(lane, "checkout", "-q", "integ")
    commit(lane, "docs/integ.md")
    git(lane, "checkout", "-q", "lane9")
    git(lane, "merge", "-q", "--no-ff", "--no-edit", "integ")
    real = co.git
    monkeypatch.setattr(co, "git", lambda *a, cwd=None: (128, "") if a[:2] == ("rev-list", "--first-parent")
                        and "HEAD" not in a else real(*a, cwd=cwd))
    stage(lane, "src/b.c")
    code, msg = gate(lane)
    assert code == 1 and "fail closed" in msg


def test_merge_in_progress_is_allowed(lane):
    commit(lane, "src/a.c")
    git(lane, "checkout", "-q", "integ")
    commit(lane, "src/integ.c")
    git(lane, "checkout", "-q", "lane9")
    commit(lane, "src/b.c")
    git(lane, "merge", "-q", "--no-ff", "--no-commit", "integ")
    assert git(lane, "rev-parse", "-q", "--verify", "MERGE_HEAD")
    assert gate(lane) == (0, None)


@pytest.mark.parametrize("branch", ["integ", "master"])
def test_integration_and_master_are_allowed(lane, branch):
    commit(lane, "src/a.c")
    git(lane, "checkout", "-q", branch)
    commit(lane, "src/x.c")
    stage(lane, "src/y.c")
    assert gate(lane) == (0, None)


def test_detached_head_is_allowed(lane):
    commit(lane, "src/a.c")
    git(lane, "checkout", "-q", "--detach")
    stage(lane, "src/b.c")
    assert gate(lane) == (0, None)


def test_branch_that_is_no_lane_is_allowed(lane):
    git(lane, "checkout", "-q", "-b", "scratch")
    commit(lane, "src/a.c")
    stage(lane, "src/b.c")
    assert gate(lane) == (0, None)


def test_unresolvable_integration_branch_is_refused(lane, monkeypatch):
    commit(lane, "src/a.c")
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "gone")
    stage(lane, "src/b.c")
    code, msg = gate(lane)
    assert code == 1 and "fail closed" in msg


def test_unreadable_record_is_refused(lane):
    prev = commit(lane, "src/a.c")
    record(lane, prev, entry(prev, "make", "check"))
    path = co.record_path(lane)
    path.write_bytes(b"\xff\xfe not utf-8\n")          # unreadable as text
    stage(lane, "src/b.c")
    code, msg = gate(lane)
    assert code == 1 and "cannot be read" in msg
    path.unlink()
    path.mkdir()                                       # unreadable as a file
    code, msg = gate(lane)
    assert code == 1 and "cannot be read" in msg


def test_override_is_allowed_and_logged(lane, monkeypatch):
    commit(lane, "src/a.c")
    stage(lane, "src/b.c")
    monkeypatch.setenv(co.SKIP_ENV, "orchestrator rebuild")
    code, msg = gate(lane)
    assert code == 0 and "orchestrator rebuild" in msg
    logged = [json.loads(x) for x in co.record_path(lane).read_text().splitlines()]
    assert logged[-1]["kind"] == "skip" and logged[-1]["reason"] == "orchestrator rebuild"
    assert logged[-1]["branch"] == "lane9"


def test_override_that_cannot_be_logged_is_refused(lane, monkeypatch):
    commit(lane, "src/a.c")
    stage(lane, "src/b.c")
    co.record_path(lane).mkdir()
    monkeypatch.setenv(co.SKIP_ENV, "reason")
    assert gate(lane)[0] == 1


def test_hook_refuses_through_git_commit(lane):
    """End to end: git runs the gate as its pre-commit hook and the refused commit is not made."""
    hooks = lane / ".hooks"
    hooks.mkdir()
    (hooks / "pre-commit").write_text(f"#!/bin/sh\nexec {shlex.quote(sys.executable)} "
                                      f"{shlex.quote(str(ROOT / 'tools/commitorder.py'))} --staged\n")
    (hooks / "pre-commit").chmod(0o755)
    git(lane, "config", "core.hooksPath", str(hooks))
    prev = commit(lane, "src/a.c")
    stage(lane, "src/b.c")
    env = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}
    r = subprocess.run(["git", "commit", "-qm", "b"], cwd=lane, capture_output=True, text=True, env=env)
    assert r.returncode != 0 and prev in r.stderr and git(lane, "rev-parse", "HEAD") == prev
    record(lane, prev, entry(prev, "make", "check"))
    r = subprocess.run(["git", "commit", "-qm", "b"], cwd=lane, capture_output=True, text=True, env=env)
    assert r.returncode == 0 and git(lane, "rev-parse", "HEAD") != prev


# --- tools/mjs/run.py writes the record --------------------------------------------------------------------------------

SHA = "a" * 40


@pytest.fixture
def submit(lane, monkeypatch):
    """run.py with every side effect faked; ROOT is the synthetic lane, `mjs run` prints OUT and exits CODE."""
    calls, result = [], {"out": "job-synthetic\n", "code": 0}
    monkeypatch.setattr(runner, "ROOT", lane)
    monkeypatch.setattr(runner, "SHARE", lane / "share")
    (lane / "requirements.txt").write_bytes(b"invented pins")
    monkeypatch.setattr(runner, "git", lambda *a, **kw: SHA)
    monkeypatch.setattr(runner, "image_tag", lambda: "synthetic-image")
    monkeypatch.setattr(runner, "publish", lambda *a: None)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(runner.verdicts, "publish_rev", lambda *a: (None, []))
    monkeypatch.setattr(runner.subprocess, "check_output", lambda *a, **kw: b"invented pins")
    real = subprocess.run                               # runner.subprocess IS subprocess: fake only the `mjs` calls

    def fake(args, **kw):
        if not (isinstance(args, list) and args[:1] == ["mjs"]):
            return real(args, **kw)
        calls.append((args, kw))
        return subprocess.CompletedProcess(args, result["code"], result["out"])
    monkeypatch.setattr(runner.subprocess, "run", fake)
    return calls, result


def records(tree):
    path = co.record_path(tree)
    return [json.loads(x) for x in path.read_text().splitlines()] if path.exists() else []


def test_detached_submit_writes_the_record(submit, lane, capsys):
    assert runner.main(["HEAD", "-d", "-c", "1", "-m", "1G", "-t", "60", "--key", "k", "--", "make", "check"]) == 0
    assert "job-synthetic" in capsys.readouterr().out                       # the job id still reaches the caller
    [rec] = records(lane)
    assert rec["kind"] == "submit" and rec["job"] == "job-synthetic" and rec["rev"] == SHA
    assert rec["argv"] == ["/opt/mml/entry.sh", SHA, "make", "check"] and isinstance(rec["submitted"], float)
    assert co.proves_check(rec, SHA)


def test_detach_long_option_and_abbreviation_record(submit, lane):
    for flag in ("--detach", "--det"):
        assert runner.main(["HEAD", flag, "--", "make", "check"]) == 0
    assert len(records(lane)) == 2


@pytest.mark.parametrize("argv", [
    ["HEAD", "--", "make", "check"],                    # not detached: mjs follows the job, prints no bare id
    ["--map", "HEAD", "-d", "--", "make", "check"],     # map: one id per argument, not recorded
])
def test_attached_or_map_submit_writes_no_record(submit, lane, argv):
    assert runner.main(argv) == 0
    assert records(lane) == []


def test_failed_submit_writes_no_record(submit, lane):
    _calls, result = submit
    result.update(out="", code=1)
    assert runner.main(["HEAD", "-d", "--", "make", "check"]) == 1
    assert records(lane) == []


def test_record_failure_only_warns(submit, lane, capsys):
    co.record_path(lane).mkdir()                        # the record cannot be appended
    assert runner.main(["HEAD", "-d", "--", "make", "check"]) == 0
    assert "submission record not written" in capsys.readouterr().err


def test_output_without_a_job_id_only_warns(submit, lane, capsys):
    _calls, result = submit
    result.update(out="mjs: something odd\nmore\n")
    assert runner.main(["HEAD", "-d", "--", "make", "check"]) == 0
    assert "submission record not written" in capsys.readouterr().err and records(lane) == []
