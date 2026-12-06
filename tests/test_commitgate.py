"""tools/commitgate.py: each code commit's MJS `make check` started (submitted) before its first code descendant was committed
(SR7-Q1 (b), user 2026-12-06), on synthetic git trees with fixed committer times and synthetic MJS job records."""
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import commitgate as cg  # noqa: E402

T0 = 1_800_000_000          # the base commit's time; each test commit adds minutes


def git(tree, *args, when=None):
    env = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}
    if when is not None:
        env["GIT_AUTHOR_DATE"] = env["GIT_COMMITTER_DATE"] = f"@{when} +0000"
    return subprocess.run(["git", *args], cwd=tree, check=True, capture_output=True, text=True, env=env).stdout.strip()


def commit(tree, path, text, minute):
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    git(tree, "add", path)
    git(tree, "commit", "-qm", f"edit {path}", when=T0 + 60 * minute)
    return git(tree, "rev-parse", "HEAD")


@pytest.fixture
def tree(tmp_path):
    git(tmp_path, "init", "-q", "-b", "master")
    (tmp_path / ".gitignore").write_text(".team/\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base", when=T0)
    return tmp_path


def job(jid, rev, minute, exit=0, state="done", cmd=None, started=None):
    return {"id": jid, "state": state, "exit": exit, "cmd": cmd or f"/opt/mml/entry.sh {rev} bash -ec 'make check'",
            "submitted": T0 + 60 * minute, "started": T0 + 60 * (started if started is not None else minute) + 5}


def run_gate(tree, base, tip, jobs, *extra, logs=None, capsys=None):
    """main() against JOBS through a --jobs snapshot built by job_runs (the same path --save writes)."""
    revs = {sha for sha, _ct, _c in cg.code_commits(tree, base, tip)}
    runs, notes = cg.job_runs(jobs, revs, logs or (lambda jid: ""))
    snap = tree / ".team" / "snap.txt"
    snap.parent.mkdir(exist_ok=True)
    snap.write_text(json.dumps({"runs": runs, "notes": notes}))
    return cg.main(["--range", f"{base}..{tip}", "--tree", str(tree), "--jobs", str(snap), *extra])


def test_green_in_time_passes(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    jobs = [job("j1", a, 2), job("j2", b, 6)]
    assert run_gate(tree, base, b, jobs) == 0
    out = capsys.readouterr().out
    assert "2 code commit(s)" in out and "2 pass, 0 fail" in out


def test_check_after_descendant_fails(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "include/b.h", "int B;\n", 5)
    jobs = [job("j1", a, 6), job("j2", b, 7)]          # a's check submitted after b was committed
    assert run_gate(tree, base, b, jobs) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and b[:10] in out and "1 late" in out


def test_started_late_but_submitted_in_time(tree, capsys):
    """The default start is the submission; --time started uses the host start (a queue wait then fails)."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    jobs = [job("j1", a, 2, started=9), job("j2", b, 6)]
    assert run_gate(tree, base, b, jobs) == 0
    assert run_gate(tree, base, b, jobs, "--time", "started") == 1
    assert "was started" in capsys.readouterr().out


def test_ended_after_descendant_is_fine(tree):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    j = job("j1", a, 2)
    j["ended"] = T0 + 60 * 30
    assert run_gate(tree, base, b, [j, job("j2", b, 6)]) == 0


def test_missing_run_fails(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    assert run_gate(tree, base, b, [job("j2", b, 6)]) == 1
    assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out


def test_red_run_is_no_run(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    jobs = [job("j1", a, 2, exit=2), job("j1b", a, 3, state="failed"), job("j2", b, 6)]
    assert run_gate(tree, base, b, jobs) == 1
    assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out


def test_tip_only_needs_a_green_run(tree):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    assert run_gate(tree, base, a, [job("j1", a, 90)]) == 0
    assert run_gate(tree, base, a, []) == 1


def test_docs_only_commits_exempt_and_not_descendants(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    commit(tree, "docs/notes.md", "prose\n", 2)          # no run needed; not a's first code descendant
    b = commit(tree, "config/b.txt", "b\n", 5)
    tip = commit(tree, "docs/more.md", "prose\n", 6)
    assert run_gate(tree, base, tip, [job("j1", a, 3), job("j2", b, 7)]) == 0
    assert "2 documents-only exempt" in capsys.readouterr().out


def test_master_merge_exempt(tree):
    """A merge from master: master's commits and the merge commit itself need no run (first parent, no merges)."""
    base = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-qb", "lane")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    git(tree, "checkout", "-q", "master")
    commit(tree, "src/m.c", "int M;\n", 2)               # master's code commit: no run anywhere
    git(tree, "checkout", "-q", "lane")
    git(tree, "merge", "-q", "--no-ff", "--no-edit", "master", when=T0 + 180)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    assert [c[0] for c in cg.code_commits(tree, base, b)] == [a, b]
    assert run_gate(tree, base, b, [job("j1", a, 2), job("j2", b, 6)]) == 0


def test_loop_job_log_lines(tree, capsys):
    """A job that checks out other revisions proves only the revisions its log reports; the rest is a note, never a pass."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 2)
    c = commit(tree, "src/c.c", "int C;\n", 3)
    cmd = (f"/opt/mml/entry.sh {c} bash -c 'for x in {a} {b}; do git checkout -q $x && "
           "{ make check; echo \"CHECK $x exit $?\"; }; done'")
    loop = {**job("loop", c, 1), "cmd": cmd}
    logs = {"loop": f"CHECK {a} exit 0\nmjs-entry: exit=0 rev={c}\n"}
    assert run_gate(tree, base, c, [loop, job("j3", c, 4)], logs=logs.get) == 1
    out = capsys.readouterr().out
    assert f"FAIL missing: {b[:10]}" in out and "unattributed" in out and f"FAIL missing: {a[:10]}" not in out
    # the job's own revision is not a log-attributed pass when it checked out another revision
    assert f"FAIL missing: {c[:10]}" not in out


def test_loop_job_late_when_descendants_exist(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 2)
    cmd = f"/opt/mml/entry.sh {b} bash -c 'git checkout -q {a} && make check; echo CHECK {a} exit $?; git checkout -q {b}; make check'"
    loop = {**job("loop", b, 10), "cmd": cmd}
    logs = {"loop": f"CHECK {a} exit 0\nCHECK HEAD {b} exit 0\n"}
    assert run_gate(tree, base, b, [loop], logs=logs.get) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and "0 missing" in out


def test_untimed_record_fails(tree, capsys):
    """A checksummary record with no MJS job (no start time) shows a green run but cannot show when it started."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    rec = tree / ".team" / "m7-x-r1-make-check.txt"
    rec.parent.mkdir(exist_ok=True)
    rec.write_text(f"# checksummary: record v1\n# check: make check\n# label: \n# command: make check\n# rev: {a}\n"
                   "# dirty: 0\n# exit: 0\n# ---\nmake check: all 3 files byte-identical\n")
    assert run_gate(tree, base, b, [job("j2", b, 6)], "--task", "mml-m7-x-r1") == 1
    assert f"FAIL untimed: {a[:10]}" in capsys.readouterr().out


def test_save_round_trip_and_fake_client(tree, tmp_path_factory, monkeypatch, capsys):
    """--save writes the evidence a later --jobs run (an MJS job, reportlint [H6]) reads; the mjs client is $CHECKSUMMARY_MJS."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    d = tmp_path_factory.mktemp("client")
    (d / "jobs.json").write_text(json.dumps([job("j1", a, 2), job("j2", b, 6), job("other", "0" * 40, 1)]))
    client = d / "mjs"
    client.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'}\n")
    client.chmod(0o755)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--task", "mml-m7-x-r1", "--save"]) == 0
    snap = tree / ".team" / "commitgate-m7-x-r1.txt"
    saved = json.loads(snap.read_text())
    assert {r["job"] for r in saved["runs"]} == {"j1", "j2"}
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(d / "absent"))
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree)]) == 1       # no client, no snapshot: fail closed
    assert "fail closed" in capsys.readouterr().out
