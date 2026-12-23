"""tools/commitgate.py: each code commit's MJS `make check` started (submitted) before its first code descendant was committed
(SR7-Q1 (b), user 2026-12-06), on synthetic git trees with fixed committer times and synthetic MJS job records."""
import json
import os
import shlex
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


def snapshot(tree, jobs, logs=None, records=None, name="snap.txt"):
    """A raw --collect-only snapshot of JOBS (all of them; evaluation selects), their LOGS {id: text} and RECORDS."""
    snap = tree / ".team" / name
    snap.parent.mkdir(exist_ok=True)
    snap.write_text(json.dumps({"version": cg.SNAPSHOT_VERSION, "jobs": jobs, "logs": logs or {}, "records": records or {}}))
    return snap


def run_gate(tree, base, tip, jobs, *extra, logs=None, capsys=None):
    """main() evaluating JOBS (and LOGS {id: text}) through a --jobs snapshot in the --collect-only format."""
    snap = snapshot(tree, jobs, logs)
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
    assert run_gate(tree, base, c, [loop, job("j3", c, 4)], logs=logs) == 1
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
    assert run_gate(tree, base, b, [loop], logs=logs) == 1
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


def test_collect_only_round_trip_and_fake_client(tree, tmp_path_factory, monkeypatch, capsys):
    """--collect-only (host, MJS client calls only) writes the raw evidence and prints no verdict; a later --jobs run (an MJS
    job, reportlint [H6]) evaluates it; the mjs client is $CHECKSUMMARY_MJS. No snapshot: no verdict at all (exit 2)."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    d = tmp_path_factory.mktemp("client")
    (d / "jobs.json").write_text(json.dumps([job("j1", a, 2, exit=2), job("j2", b, 6), job("other", "0" * 40, 1)]))
    client = d / "mjs"
    client.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'}\n[ \"$1\" = logs ] && echo \"log of $2\"\nexit 0\n")
    client.chmod(0o755)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    # a's check is red: collecting still exits 0 and prints no FAIL, pass or summary line
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--task", "mml-m7-x-r1", "--collect-only"]) == 0
    out = capsys.readouterr().out
    assert "collected 2 job record(s), 2 log(s)" in out and "no verdict" in out
    assert "FAIL" not in out and " pass" not in out and "code commit(s)" not in out
    snap = tree / ".team" / "commitgate-m7-x-r1.txt"
    saved = json.loads(snap.read_text())
    assert saved["version"] == cg.SNAPSHOT_VERSION and {j["id"] for j in saved["jobs"]} == {"j1", "j2"}
    assert saved["logs"] == {"j1": "log of j1\n", "j2": "log of j2\n"} and "runs" not in saved
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(d / "absent"))
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap)]) == 1
    assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree)]) == 2       # no snapshot: no verdict
    assert "no verdict" in capsys.readouterr().err
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--task", "mml-m7-x-r1", "--save"]) == 2   # no client
    with pytest.raises(SystemExit):
        cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap), "--collect-only", str(snap)])


def test_old_runs_snapshot_refused(tree, capsys):
    """A pre-evaluated `runs` snapshot (the old --save format) is refused: it may hold the old whole-job attribution."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    old = tree / ".team" / "old.txt"
    old.parent.mkdir(exist_ok=True)
    old.write_text(json.dumps({"runs": [{"rev": a, "exit": 0, "job": "j1", "source": "mjs", "submitted": T0}]}))
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(old)]) == 2
    assert "collect it again" in capsys.readouterr().err


# review commitgate1 r1 #1: a job's exit status counts as the check's only when the command propagates the check's status


def test_red_check_then_success_is_not_green(tree, capsys):
    """(a) `make check; echo finished` (no errexit) ends 0 even when the check failed: no evidence, never green."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    for cmd in (f"/opt/mml/entry.sh {a} bash -c 'make check; echo finished'",
                f"/opt/mml/entry.sh {a} bash -c 'make check 2>&1 | tail -6'",
                f"/opt/mml/entry.sh {a} bash -ec 'make check | tail -6'",
                f"/opt/mml/entry.sh {a} bash -ec 'make check || true'",
                f"/opt/mml/entry.sh {a} bash -ec 'ninja && make check; echo done'",
                f"/opt/mml/entry.sh {a} bash -ec 'make check & wait'"):
        assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 1, cmd
        out = capsys.readouterr().out
        assert f"FAIL missing: {a[:10]}" in out and "unattributed" in out, cmd


def test_mention_is_no_evidence(tree, capsys):
    """(b) a command that mentions `make check` without running it (echo, grep, comment, conditional, loop, an argument of
    another tool) is no evidence."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    for script in ("echo make check", "grep 'make check' log.txt", "# make check\necho ok", "true # make check",
                   "if false; then make check; fi", "for x in 1; do echo done; make check; done",
                   "tools/checksummary.py run --check x -- make check", "(make check)", "! make check",
                   "cat <<'EOF'\nmake check\nEOF\necho ok"):
        cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
        assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 1, script
        assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out, script


def test_explicit_failing_line_wins(tree, tmp_path_factory, monkeypatch, capsys):
    """(c) an explicit `CHECK SHA exit 2` log line in a job that ended 0 is red, whatever the command form; through real
    collection and cutting, a kept green line never proves green while a kept red line stays red."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    for cmd in (None, f"/opt/mml/entry.sh {a} bash -c 'make check; echo \"CHECK {a} exit $?\"'"):
        logs = {"j1": f"CHECK {a} exit 2\nmjs-entry: exit=0 rev={a}\n"}
        assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)], logs=logs) == 1
        assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out
    # a green line next to a red one for the same revision in the same job: the red one wins
    logs = {"j1": f"CHECK {a} exit 0\nCHECK {a} exit 1\n"}
    assert run_gate(tree, base, a, [job("j1", a, 2)], logs=logs) == 1
    capsys.readouterr()
    # and an explicit green line makes a non-propagating form attributable on an uncut log
    cmd = f"/opt/mml/entry.sh {a} bash -c 'make check; echo \"CHECK {a} exit $?\"'"
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)], logs={"j1": f"CHECK {a} exit 0\n"}) == 0
    capsys.readouterr()

    # Through real collection and cutting: green in head/tail/both + omitted red must NEVER pass; kept red stays red.
    pad = "".join(f"pad-{i:04d}-0123456789abcdef\n" for i in range(40))
    ok = f"CHECK HEAD {a} exit 0\n"
    red = f"CHECK HEAD {a} exit 2\n"
    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    for label, text, expect_red_run in (
        ("head-green-mid-red", ok + pad + red + pad, False),
        ("tail-green-mid-red", pad + red + pad + ok, False),
        ("both-green-mid-red", ok + pad + red + pad + ok, False),
        ("head-red-mid-green", red + pad + ok + pad, True),
    ):
        client = fake_client(tmp_path_factory.mktemp(f"explicit-{label}"), [job("j1", a, 2, cmd=cmd)], {"j1": text})
        monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
        snap = tree / ".team" / f"explicit-{label}.txt"
        assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
        capsys.readouterr()
        saved = json.loads(snap.read_text())
        assert "j1" in saved["cut"] and saved["cut"]["j1"]["omitted"] > 0, label
        runs, notes = cg.load_snapshot(snap, {a}, tree)
        if expect_red_run:
            assert any(r["rev"] == a and r["exit"] == 2 and r["via"] == "log line" for r in runs), (label, runs)
        else:
            assert runs == [], (label, runs)
            assert any("not proven: log cut" in n for n in notes), (label, notes)
        assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 1, label
        out = capsys.readouterr().out
        assert f"FAIL missing: {a[:10]}" in out, (label, out)
        if not expect_red_run:
            assert "not proven: log cut" in out, (label, out)


@pytest.mark.parametrize("script", [
    None,                                                       # the default `bash -ec 'make check'`
    "make check; make pc-check",
    "make check >/dev/null; make hygiene",
    "nice make check; nice make pc-check; nice make pc-san-test",
    "ninja && tools/diff.py A && tools/diff.py B && make check",        # the coders' standard batch
    ".venv/bin/python configure.py --version us && ninja -j$MJS_CPUS && ninja -j$MJS_CPUS expected && make check && "
    "make pc-check && make pc && .venv/bin/python tools/orch/mergetests.py --base HEAD^1 --failed /tmp/mt.failed || "
    "{ cat /tmp/mt.failed 2>/dev/null; exit 1; }",                       # the orchestrator's merge job
    "make check >mk.log 2>&1 || { tail -30 mk.log; exit 1; }; tail -2 mk.log",
    "set -eu\nmake check\necho done",
])
def test_propagating_forms_stay_green(tree, script):
    """(d) the forms whose exit status is the check's stay green."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = None if script is None else f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 0
    direct = {**job("j2", a, 2), "cmd": f"/opt/mml/entry.sh {a} make check"}
    assert run_gate(tree, base, a, [direct]) == 0
    plain = {**job("j3", a, 2), "cmd": f"/opt/mml/entry.sh {a} bash -c {shlex.quote('set -o pipefail; set -e; make check | tail -5; echo ok')}"}
    assert run_gate(tree, base, a, [plain]) == 0


def test_embedded_record_counts(tree):
    """The checksummary records --collect-only embeds count in the evaluation job, where the tree has no `.team/`."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    rec = (f"# checksummary: record v1\n# check: make check\n# label: \n# command: make check\n# rev: {a}\n"
           "# dirty: 0\n# exit: 0\n# ---\nmake check: all 3 files byte-identical\n")
    snap = snapshot(tree, [], records={".team/m7-x-r1-make-check.txt": rec})
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 0


# review commitgate1fix1 r1 #1: status-only attribution only for forms that prove the check ran and its failure ends the job


@pytest.mark.parametrize("script", [
    "make check || false; echo finished",           # the reviewer's probe: `false` does not end a shell without -e
    "make check || { echo red; false; }; echo finished",
    "exit 0; make check",                           # the reviewer's probe: the check is unreachable
    "exit; make check",
    "true && exit 0\nmake check",
    "exec true; make check",
    "make() { true; }; make check",                 # a function that replaces make
    "function make { true; }; make check",
    "export MAKEFLAGS=n; make check",
    "PATH=/fake:$PATH; make check",
    "make -n check",                                # the reviewer's probe: make only prints the recipes
    "make --dry-run check", "make --just-print check", "make --recon check", "make --dry check",
    "make -q check", "make --question check", "make -t check", "make --touch check",
    "make -i check", "make --ignore-errors check",
    "make -sn check", "make -kq check", "make -ns check",      # inside combined short flags
    "make check MAKEFLAGS=n", "nice make -n check",
])
def test_unproven_forms_not_attributed(tree, capsys, script):
    """Without -e (and for the make options and earlier exits, with it too) these forms can end 0 although the check failed
    or never ran: no status-only attribution, an `unattributed` note, the commit missing."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    for flag in ("-c", "-ec") if "||" not in script else ("-c",):
        cmd = f"/opt/mml/entry.sh {a} bash {flag} {shlex.quote(script)}"
        assert not cg.propagates({"cmd": cmd}), cmd
        assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 1, cmd
        out = capsys.readouterr().out
        assert f"FAIL missing: {a[:10]}" in out and "unattributed" in out, cmd
    for direct in ("make -n check", "make --question check", "make -sn check"):
        assert not cg.propagates({"cmd": f"/opt/mml/entry.sh {a} {direct}"}), direct


@pytest.mark.parametrize("script", [
    "make check || false; echo finished",           # under errexit the failing `false` ends the script
    "cd . || exit 1; make check",                   # an earlier failure exit cannot make the check look green
    "make -s check", "make -j16 check", "make --no-print-directory -k check", "make --jobs=8 check",
])
def test_errexit_and_safe_options_stay_green(tree, script):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
    assert cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 0


# review commitgate1fix2 r1 #1/#2: status-only attribution is an allowlisted grammar; these forms fail closed


@pytest.mark.parametrize("script", [
    "make check || { set +e; false; }; echo finished",      # the reviewer's grouped handler that turns errexit off
    "make check || { true || exit 1; }; echo finished",     # the reviewer's conditional `exit 1`
    "eval 'exit 0'; make check",                            # the reviewer's indirect exit before the check
    "source x; make check", ". x; make check",
    "trap 'exit 0' ERR; make check",
    "set +e; make check; echo finished",
    "make check || { cat log; exit 0; }",
    "make check || { cat log; exit 1; echo x; }",
    "make check || { echo red; exit 1; }",
    "true $(exit 0); make check; echo finished",
    "unknowntool; make check; echo finished",
    "cd sub || true; make check",                           # a `cd` whose failure is neutralised changes where make runs
    "ninja && make check || true",                          # `|| true` on the check's own list hides its failure
    "make check || true; echo finished",
    "ninja || true || true; make check",
    "ninja || exit 0; make check",
])
def test_allowlist_fails_closed(tree, capsys, script):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
    assert not cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 1, cmd
    out = capsys.readouterr().out
    assert f"FAIL missing: {a[:10]}" in out and "unattributed" in out, cmd


def test_posix_shell_evidence():
    argv = ["entry.sh", "a" * 40, "bash", "--posix", "-c", "set -o pipefail\nmake check"]
    assert cg.propagates({"argv": argv})
    assert cg.abort_shape({"argv": argv})
    assert not cg.propagates({"argv": argv[:-1] + ["make check | tail"]})
    assert not cg.propagates({"argv": argv + ["extra"]})


def test_allowlist_outer_options():
    """Only enabling `-e/-u/-x/-c` letters and `-o pipefail|errexit|nounset` before the script; nothing after it."""
    a = "a" * 40
    assert cg.propagates({"cmd": f"/opt/mml/entry.sh {a} bash -o pipefail -ec 'make check | tail -5'"})
    for opts in ("+e -c", "--norc -ec", "-ec", "-c"):
        tail = " extra" if opts in ("-ec", "-c") else ""
        assert not cg.propagates({"cmd": f"/opt/mml/entry.sh {a} bash {opts} 'make check; echo x'{tail}"}), opts


# review commitgate1fix1 r1 #2: host collection takes revision IDs from git and never classifies commits


def test_collect_does_not_classify(tree, tmp_path_factory, monkeypatch, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "docs/x.md", "doc\n", 3)
    d = tmp_path_factory.mktemp("client")
    (d / "jobs.json").write_text(json.dumps([job("j1", a, 2), job("j2", b, 4)]))
    client = d / "mjs"
    client.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'}\n[ \"$1\" = logs ] && echo \"log of $2\"\nexit 0\n")
    client.chmod(0o755)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))

    def boom(*_a, **_k):
        raise AssertionError("host collection classified commits")
    monkeypatch.setattr(cg, "code_commits", boom)
    monkeypatch.setattr(cg.reportaudit, "covered", boom)
    snap = tree / ".team" / "c.txt"
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    assert "collected 2 job record(s), 2 log(s)" in capsys.readouterr().out
    assert {j["id"] for j in json.loads(snap.read_text())["jobs"]} == {"j1", "j2"}
    monkeypatch.undo()
    # evaluation still classifies with covered(): the docs-only commit b is exempt, a is the only code commit
    calls = []
    real = cg.reportaudit.covered
    monkeypatch.setattr(cg.reportaudit, "covered", lambda p: calls.append(p) or real(p))
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    assert "1 code commit(s)" in capsys.readouterr().out and "src/a.c" in calls and "docs/x.md" in calls


# review commitgate1fix3 r1 #1: bash keeps only the low 8 bits of an exit status, so `exit 256` ends the script 0; only plain
# decimal 1..255 counts as a handler's non-zero exit


@pytest.mark.parametrize("n", ["256", "512", "0256", "-1", "0", "01", "+1", "0x1", "1000", "$?", "$RC"])
@pytest.mark.parametrize("form", ["make check || exit {n}", "make check || {{ cat /dev/null; exit {n}; }}"])
def test_exit_literal_outside_1_255_fails_closed(tree, capsys, form, n):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(form.format(n=n))}"
    assert not cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 1, cmd
    out = capsys.readouterr().out
    assert f"FAIL missing: {a[:10]}" in out and "unattributed" in out, cmd


@pytest.mark.parametrize("n", ["1", "2", "99", "255"])
@pytest.mark.parametrize("form", ["make check || exit {n}", "make check || {{ cat /dev/null; exit {n}; }}"])
def test_exit_literal_1_255_attributes(tree, form, n):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(form.format(n=n))}"
    assert cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 0, cmd


# review commitgate1fix3 r1 sweep: literals the grammar accepted by shape that bash or make read otherwise


@pytest.mark.parametrize("script", [
    "echo '<<X'\nexit 0\nX\nmake check",           # a quoted heredoc marker hid `exit 0` from the old body skip
    "true <<X\nexit 0\nX\nmake check",              # any heredoc fails closed (the grammar accepts none)
    "true x#; exit 0\n\nmake check",                # shlex read `#` inside a word as a comment, bash does not
    "true #; make check",                           # bash: the check is a comment
    "make check # || exit 1",
    "make check SHELL=true", "make check PYTHON=true", "make check VERSION=jp", "make check JOBS=x",
    "make check MAKEFLAGS=n", "make check .SHELLFLAGS=-c",
    "nice --version make check", "nice --help make check", "nice -n x make check", "nice --adjustment=5 make check",
])
def test_sweep_shape_literals_fail_closed(tree, capsys, script):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
    assert not cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 1, cmd
    out = capsys.readouterr().out
    assert f"FAIL missing: {a[:10]}" in out and "unattributed" in out, cmd


@pytest.mark.parametrize("direct", ["nice --version make check", "nice --help make check", "make check SHELL=true",
                                    "make check PYTHON=true", "nice -n x make check"])
def test_sweep_direct_forms_fail_closed(direct):
    assert not cg.propagates({"cmd": f"/opt/mml/entry.sh {'a' * 40} {direct}"}), direct


@pytest.mark.parametrize("script", ["make check JOBS=8", "nice -n 5 make check", "nice -5 make check", "nice -n5 make check",
                                    "nice make check PC_JOBS=4", "echo a#b; make check"])
def test_sweep_kept_forms_stay_green(tree, script):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
    assert cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 0, cmd
    assert cg.propagates({"cmd": f"/opt/mml/entry.sh {a} {script}"}) == (";" not in script), script


# m7-h6gate1: same-second ties, the self-attributing CHECK line, record-named jobs, exact-SHA retries


@pytest.mark.parametrize("script", [
    "ninja || true; make check; echo finished",             # under errexit the check alone still ends the script
    "set -o pipefail; ninja -C . >/dev/null 2>&1 || true; make check 2>&1 | tail -25",   # subrec35fix1's 5aea4862a8 job
    "ninja >/dev/null || true; make check",
])
def test_neutralised_warmup_stays_green(tree, script):
    """`|| true` after a list with no check and no `cd` only neutralises that list: the check's status still reaches the job's."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    cmd = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"
    assert cg.propagates({"cmd": cmd}), cmd
    assert run_gate(tree, base, a, [job("j1", a, 2, cmd=cmd)]) == 0


def tie_jobs(a, b, offset):
    """a's check submitted OFFSET seconds after b's commit (b is committed at minute 5), b's own check later."""
    j1 = job("j1", a, 0)
    j1["submitted"] = j1["started"] = T0 + 300 + offset
    return [j1, job("j2", b, 6)]


def test_same_second_is_a_tie_note(tree, capsys):
    """A submission in the same whole second as the descendant's (whole-second) commit time is a tie: a note, no FAIL,
    no pass."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    assert run_gate(tree, base, b, tie_jobs(a, b, 0.4)) == 0
    out = capsys.readouterr().out
    assert f"commitgate: note tie: {a[:10]}" in out and b[:10] in out and "commitgate: FAIL" not in out
    assert "1 pass, 0 fail (0 late, 0 missing, 0 untimed), 1 tie, 0 retry" in out
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snapshot(tree, tie_jobs(a, b, 0.0))),
                    "--time", "started"]) == 0
    assert "1 tie" in capsys.readouterr().out


def test_one_second_late_stays_late(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    assert run_gate(tree, base, b, tie_jobs(a, b, 1.0)) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and "0 tie" in out


def test_one_second_early_passes(tree, capsys):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    assert run_gate(tree, base, b, tie_jobs(a, b, -0.1)) == 0
    assert "2 pass, 0 fail (0 late, 0 missing, 0 untimed), 0 tie" in capsys.readouterr().out


def test_batched_job_with_check_line_attributes_entry_sha(tree, capsys):
    """A batched job (no pipefail, a red probe next to `make check | tail`) keeps make check's own last line
    `CHECK HEAD <sha> exit 0`: the job's exit status proves nothing, the explicit line attributes green to its entry SHA."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    cmd = f"/opt/mml/entry.sh {a} bash -c 'tools/probe.py --fail; make check | tail -3'"
    assert not cg.propagates({"cmd": cmd})
    jobs = [job("j1", a, 2, exit=1, state="failed", cmd=cmd), job("j2", b, 6)]   # MJS marks the batch `failed`
    logs = {"j1": f"probe: FAIL\nmake check: all 251 files byte-identical (EXEs, payloads, archives)\n"
                  f"dualentry: 3 site(s)\nCHECK HEAD {a} exit 0\nmjs-entry: exit=1 wall=60s rev={a}\n"}
    assert run_gate(tree, base, b, jobs, logs=logs) == 0
    assert "2 pass, 0 fail" in capsys.readouterr().out
    # a red CHECK line in a failed job stays red; a failed job's own exit status never counts
    assert run_gate(tree, base, b, jobs, logs={"j1": f"CHECK HEAD {a} exit 1\n"}) == 1
    assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out
    plain = f"/opt/mml/entry.sh {a} bash -ec 'make check'"
    assert run_gate(tree, base, b, [job("j1", a, 2, exit=0, state="failed", cmd=plain), job("j2", b, 6)]) == 1
    capsys.readouterr()
    # the same job without the line (a job from before m7-h6gate1): unattributed, a's green is missing
    assert run_gate(tree, base, b, jobs, logs={"j1": "make check: all 251 files byte-identical\n"}) == 1
    out = capsys.readouterr().out
    assert f"FAIL missing: {a[:10]}" in out and "unattributed" in out


def test_check_line_for_unnamed_sha_ignored(tree, capsys):
    """A `CHECK` line for a SHA the job neither names nor sits at gives nothing (existing rule)."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    cmd = f"/opt/mml/entry.sh {b} bash -c 'make check | tail -3'"
    jobs = [job("j2", b, 6, cmd=cmd)]
    assert run_gate(tree, base, b, jobs, logs={"j2": f"CHECK HEAD {a} exit 0\nCHECK HEAD {b} exit 0\n"}) == 1
    assert f"FAIL missing: {a[:10]}" in capsys.readouterr().out


def recipe_tail():
    """The `check` recipe's CHECK-line tail from the Makefile, as one bash script (make's `$$` -> `$`)."""
    text = (ROOT / "Makefile").read_text()
    body = text[text.index("\ncheck: disc\n"):]
    body = body[:body.index("\n\n")]
    lines = [x.strip().rstrip("\\").strip() for x in body.splitlines()]
    k = next(i for i, x in enumerate(lines) if x.startswith("if ! head="))
    return " ".join(lines[k:]).replace("$$", "$")


@pytest.mark.parametrize("rc", [0, 1])
def test_makefile_check_line(tmp_path, rc):
    """The recipe prints `CHECK HEAD <sha> exit <rc>` last on a clean tracked tree (in the form LOG_RE reads), a reason line
    on a dirty tree or without git, and leaves with the check's own status every time."""
    script = f"rc={rc}; " + recipe_tail()
    nogit = tmp_path / "nogit"
    nogit.mkdir()
    env = {**os.environ, "GIT_CEILING_DIRECTORIES": str(tmp_path)}
    r = subprocess.run(["bash", "-c", script], cwd=nogit, capture_output=True, text=True, env=env)
    assert r.returncode == rc and r.stdout.strip().splitlines()[-1] == "make check: no CHECK line (no git HEAD)"
    repo = tmp_path / "repo"
    repo.mkdir()
    git(repo, "init", "-q")
    (repo / "f").write_text("x\n")
    git(repo, "add", "f")
    git(repo, "commit", "-qm", "f", when=T0)
    head = git(repo, "rev-parse", "HEAD")
    (repo / "untracked").write_text("u\n")                   # untracked files do not count
    r = subprocess.run(["bash", "-c", script], cwd=repo, capture_output=True, text=True, env=env)
    last = r.stdout.strip().splitlines()[-1]
    assert r.returncode == rc and last == f"CHECK HEAD {head} exit {rc}"
    assert cg.LOG_RE.findall(last) == [(head, str(rc))]
    (repo / "f").write_text("changed\n")
    r = subprocess.run(["bash", "-c", script], cwd=repo, capture_output=True, text=True, env=env)
    assert r.returncode == rc and r.stdout.strip().splitlines()[-1] == "make check: no CHECK line (tracked tree dirty)"


def fake_client(d, jobs, logs):
    (d / "jobs.json").write_text(json.dumps(jobs))
    (d / "logs").mkdir()
    for jid, text in logs.items():
        (d / "logs" / jid).write_text(text)
    client = d / "mjs"
    client.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'}\n"
                      f"[ \"$1\" = logs ] && cat {d / 'logs'}/\"$2\" 2>/dev/null\nexit 0\n")
    client.chmod(0o755)
    return client


def test_collect_keeps_record_named_job(tree, tmp_path_factory, monkeypatch, capsys):
    """--collect-only keeps the job a retained record names even when its command does not mention make check; the
    evaluation times the record from it. A record naming a job the client does not list stays untimed."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    c = commit(tree, "src/c.c", "int C;\n", 9)
    rec = ("# checksummary: record v1\n# check: make check\n# label: \n# command: tools/mjs/run.py {rev} -- tools/x.sh\n"
           "# rev: {rev}\n# dirty: 0\n# exit: 0\n# mjs job: {jid}\n# mjs state: done\n# ---\n"
           "make check: all 3 files byte-identical\n")
    (tree / ".team").mkdir(exist_ok=True)
    (tree / ".team" / "m7-x-r1-make-check-a.txt").write_text(rec.format(rev=a, jid="ja"))
    (tree / ".team" / "m7-x-r1-make-check-b.txt").write_text(rec.format(rev=b, jid="jgone"))
    other = job("ja", a, 2, cmd=f"/opt/mml/entry.sh {a} bash -ec tools/x.sh")
    client = fake_client(tmp_path_factory.mktemp("client"), [other, job("jc", c, 10)], {"ja": "x\n", "jc": "y\n"})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    assert cg.main(["--range", f"{base}..{c}", "--tree", str(tree), "--task", "mml-m7-x-r1", "--collect-only"]) == 0
    capsys.readouterr()
    snap = tree / ".team" / "commitgate-m7-x-r1.txt"
    assert {j["id"] for j in json.loads(snap.read_text())["jobs"]} == {"ja", "jc"}
    assert cg.main(["--range", f"{base}..{c}", "--tree", str(tree), "--jobs", str(snap)]) == 1
    out = capsys.readouterr().out
    assert f"FAIL untimed: {b[:10]}" in out and a[:10] not in out.split("commitgate: 3 code")[0]
    assert "2 pass, 1 fail (0 late, 0 missing, 1 untimed)" in out


CONFIGURE_LOG = ("verify: disc matches SLUS-00603\nmjs-entry: rev={rev} cpus=8\n.venv/bin/python configure.py --version us\n"
                 "configure: splat failed for config/splat.us.ovl.shl_0a.yaml:\n  warnings.warn(\n\n"
                 "make: *** [Makefile:128: configure] Error 1\nmjs-entry: exit=2 wall=11s rev={rev}\n")


def retry_case(tree, first_minute=2, log=CONFIGURE_LOG, state="failed"):
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    cmd = f"/opt/mml/entry.sh {a} bash -ec 'set -o pipefail; make check 2>&1 | tail -25'"
    jobs = [job("j1", a, first_minute, exit=2, state=state, cmd=cmd), job("j2", a, 7, cmd=cmd), job("j3", b, 8)]
    return base, a, b, jobs, {"j1": log.format(rev=a)}


def test_retry_after_configure_crash_is_a_note(tree, capsys):
    """subrec46's 271a448960: the in-time job died in configure (make's configure error is its last step line, no check or
    build output); the same SHA passed after the descendant. A `retry` note, no FAIL, no pass."""
    base, a, b, jobs, logs = retry_case(tree)
    assert cg.abort_proof(jobs[0], logs["j1"]) == "configure"
    assert run_gate(tree, base, b, jobs, logs=logs) == 0
    out = capsys.readouterr().out
    assert f"commitgate: note retry: {a[:10]}" in out and "proof: configure" in out and "commitgate: FAIL" not in out
    assert "1 pass, 0 fail (0 late, 0 missing, 0 untimed), 0 tie, 1 retry" in out


def test_retry_tie_counts_in_time(tree, capsys):
    """The earlier job's submission in the descendant's commit second counts as in time (ties per the tie rule)."""
    base, a, b, jobs, logs = retry_case(tree)
    jobs[0]["submitted"] = T0 + 300 + 0.7
    assert run_gate(tree, base, b, jobs, logs=logs) == 0
    assert "1 retry" in capsys.readouterr().out


@pytest.mark.parametrize("log", [
    # the earlier job ran make check and went red: not a retry
    "make check: all 251 files byte-identical (EXEs, payloads, archives)\nabsrefs: FAIL\nmake: *** [Makefile:156: check] "
    "Error 1\nmjs-entry: exit=2\n",
    # the build failed (a compile error is a real red at that SHA)
    "[12/400] cc1 src/a.c\nsrc/a.c:1: error\nmake: *** [Makefile:90: build] Error 1\nmjs-entry: exit=2\n",
    # configure's error is not the last step line
    "make: *** [Makefile:128: configure] Error 1\nsomething else ran\nmjs-entry: exit=2\n",
    # configure failed but a check line is in the log anyway
    "CHECK HEAD 0000000000000000000000000000000000000000 exit 1\nmake: *** [Makefile:128: configure] Error 1\n",
    # no step line at all: nothing proves where it stopped
    "mjs-entry: exit=2 wall=1s\n",
])
def test_retry_needs_an_accepted_proof(tree, capsys, log):
    base, a, b, jobs, logs = retry_case(tree, log=log)
    assert run_gate(tree, base, b, jobs, logs=logs) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and "0 retry" in out


def test_retry_earlier_job_late_stays_late(tree, capsys):
    """The aborted job was itself submitted after the descendant's commit: still late."""
    base, a, b, jobs, logs = retry_case(tree, first_minute=6)
    assert run_gate(tree, base, b, jobs, logs=logs) == 1
    assert f"FAIL late: {a[:10]}" in capsys.readouterr().out


def test_retry_cancelled_or_moving_job_no_proof(tree):
    """Only a failed (or done, non-zero) job at one revision that names make check can carry a proof."""
    _base, a, _b, jobs, logs = retry_case(tree)
    assert cg.abort_proof({**jobs[0], "state": "cancelled"}, logs["j1"]) is None
    assert cg.abort_proof({**jobs[0], "exit": 0}, logs["j1"]) is None
    moving = {**jobs[0], "cmd": f"/opt/mml/entry.sh {a} bash -ec 'git checkout x; make check'"}
    assert cg.abort_proof(moving, logs["j1"]) is None
    assert cg.abort_proof({**jobs[0], "cmd": f"/opt/mml/entry.sh {a} bash -ec 'make pc-check'"}, logs["j1"]) is None


@pytest.mark.parametrize("script", [
    # review m7-h6gate1 r1 #1, the reviewer's negative control: the first check ran with its output redirected away, the
    # configure error in the log is a later step's
    "make check >check.log 2>&1; make configure",
    # (c) an opaque step: a script file could run a check (or print anything)
    "tools/check_all.sh",
    "set -o pipefail; tools/run_check.sh 2>&1 | tail -25",
    # an earlier check whose output a pipe or redirection hides, then the visible one
    "make check >/dev/null 2>&1 || true; make check 2>&1 | tail -25",
    "make check 2>&1 | tail -1 >/dev/null; make check 2>&1 | tail -25",
    # any second step at all, a cd to an unchecked directory, an output redirection or a sink that drops the log's end
    ".venv/bin/python configure.py --version us && make check 2>&1 | tail -25",
    "cd /tmp/other && make check 2>&1 | tail -25",
    "make check >check.log 2>&1",
    "make check 2>&1 | head -25",
    "make check 2>&1 | tail -25 >out.log",
    "make check 2>&1 | tee -a out.log",
    "make check || make configure",
])
def test_retry_needs_a_single_check_command(tree, capsys, script):
    """A configure error ends the log, the job was in time and the SHA passed later, but the command is not a single make
    check attempt whose whole output reaches the log: no proof, the finding stays late (review m7-h6gate1 r1 #1)."""
    base, a, b, jobs, logs = retry_case(tree)
    jobs[0]["cmd"] = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"      # the aborted in-time job; j2 stays green
    assert cg.abort_proof(jobs[0], logs["j1"]) is None
    assert run_gate(tree, base, b, jobs, logs=logs) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and "0 retry" in out


def test_retry_script_file_command_stays_late(tree, capsys):
    """(c) an opaque shape: entry.sh runs a script file named on the command line (not `bash -c`)."""
    base, a, b, jobs, logs = retry_case(tree)
    jobs[0]["cmd"] = f"/opt/mml/entry.sh {a} bash -e tools/make_check.sh make check"
    assert cg.abort_proof(jobs[0], logs["j1"]) is None
    assert run_gate(tree, base, b, jobs, logs=logs) == 1
    assert f"FAIL late: {a[:10]}" in capsys.readouterr().out


@pytest.mark.parametrize("script", [
    # (a) review m7-h6gate1fix1 r1 #1, the reviewer's control (MJS 261208-155541-f978e2): bash splits the -O word into
    # `-O -C ../unchecked`, so the check runs in another directory; `tee make check` only names two files
    "set -o pipefail; make --no-print-directory -O$IFS-C$IFS../unchecked check 2>&1 | tee make check",
    # (b) glob and brace expansion (and tilde) in a make option word
    "set -o pipefail; make -O{line,-C../unchecked} check 2>&1 | tee make check",
    "set -o pipefail; make -O* check 2>&1 | tee make check",
    "set -o pipefail; make -O[l]ine check 2>&1 | tee make check",
    "set -o pipefail; make --output-sync=~ check 2>&1 | tee make check",
    # (c) no real make check of the entry checkout: a long option suffix turned into a dry run, the only `make check`
    # text being tee's file operands
    "set -o pipefail; make --output-sync=line$IFS--dry-run check 2>&1 | tee make check",
    "set -o pipefail; make -Oline check 2>&1 | tee make check",
])
def test_retry_shell_expansions_stay_late(tree, capsys, script):
    """A configure error ends the log, the job was in time and the SHA passed later, but the single-check script holds a
    shell expansion or a make option outside the complete list: what make ran is not what the words say, so no proof and
    the finding stays late (review m7-h6gate1fix1 r1 #1)."""
    base, a, b, jobs, logs = retry_case(tree)
    jobs[0]["cmd"] = f"/opt/mml/entry.sh {a} bash -ec {shlex.quote(script)}"      # the aborted in-time job; j2 stays green
    assert cg.abort_proof(jobs[0], logs["j1"]) is None
    assert run_gate(tree, base, b, jobs, logs=logs) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and "0 retry" in out


def test_make_check_text_needs_make_as_command_word(tree):
    """(c) MAKE_CHECK_CMD_RE (abort_proof's prefilter): `make` must be a command word; `tee make check` names files (review
    m7-h6gate1fix1 r1 #1). candidates() keeps the wide MAKE_CHECK_RE: a wrapped check's CHECK log lines still count."""
    sha = "a" * 40
    no = [f"/opt/mml/entry.sh {sha} bash -ec 'set -o pipefail; ninja 2>&1 | tee make check'",
          f"/opt/mml/entry.sh {sha} bash -ec 'echo make check'", f"/opt/mml/entry.sh {sha} tools/x.sh make check"]
    yes = [f"/opt/mml/entry.sh {sha} make check", f"/opt/mml/entry.sh {sha} nice -n 10 make -k check JOBS=8",
           f"/opt/mml/entry.sh {sha} bash -ec 'set -o pipefail; make check 2>&1 | tail -25'",
           f"/opt/mml/entry.sh {sha} bash -c \"make -j8 check\"", f"/opt/mml/entry.sh {sha} bash -ec 'ninja && make check'",
           "make check", f"/opt/mml/entry.sh {sha} bash -ec 'for r in x; do make check; done'"]
    assert [c for c in no if cg.MAKE_CHECK_CMD_RE.search(c)] == []
    assert [c for c in yes if not cg.MAKE_CHECK_CMD_RE.search(c)] == []
    wrapped = f"/opt/mml/entry.sh {sha} bash -c 'run() {{ \"$@\"; }}; run make check'"
    assert not cg.MAKE_CHECK_CMD_RE.search(wrapped) and cg.candidates([{"state": "done", "cmd": wrapped}], [sha])
    assert cg.abort_proof({"state": "failed", "exit": 2, "cmd": no[0]}, CONFIGURE_LOG.format(rev=sha)) is None


def test_make_options_complete_list():
    """Only listed make options keep a check real; -O/--output-sync (no real job uses them) and any suffix fail closed."""
    assert all(cg.safe_make_option(w) for w in ["-j8", "-j", "-sj16", "-k", "--jobs=4", "--no-print-directory"])
    assert not any(cg.safe_make_option(w) for w in ["-O", "-Oline", "-O$IFS-C", "--output-sync", "--output-sync=line",
                                                    "-j$N", "-k$IFS-n", "--jobs=$N", "-n", "-sn"])


@pytest.mark.parametrize("rest", [
    "bash -ec 'set -o pipefail; make check 2>&1 | tail -25'",     # (b) the real 271a448960 shape (MJS 261208-065642-0f9697)
    "make check",
    "nice -n 10 make -k check JOBS=8",
    "bash -c 'make check 2>&1 | tee check.log | tail -n 40'",
    "bash -e -o pipefail -c 'set -x; make check'",
])
def test_retry_single_check_shapes_accepted(tree, rest):
    """The accepted shapes: one make check attempt in the entry checkout, its whole output reaching the log."""
    _base, a, _b, jobs, logs = retry_case(tree)
    assert cg.abort_proof({**jobs[0], "cmd": f"/opt/mml/entry.sh {a} {rest}"}, logs["j1"]) == "configure"


def test_collect_keeps_failed_jobs_for_proofs(tree, tmp_path_factory, monkeypatch, capsys):
    """--collect-only keeps failed make-check jobs at range revisions (with their logs) so the evaluation can read a proof."""
    base, a, b, jobs, logs = retry_case(tree)
    client = fake_client(tmp_path_factory.mktemp("client"), jobs, {**logs, "j2": "", "j3": ""})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--task", "mml-m7-x-r1", "--collect-only"]) == 0
    capsys.readouterr()
    snap = tree / ".team" / "commitgate-m7-x-r1.txt"
    saved = json.loads(snap.read_text())
    assert {j["id"] for j in saved["jobs"]} == {"j1", "j2", "j3"} and "configure] Error 1" in saved["logs"]["j1"]
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    assert "1 retry" in capsys.readouterr().out


# m7-gatecut20a: log cap, cut-log fail-closed evaluation, legacy snapshots, total-size refusal, contract matrix


def test_cap_log_under_at_over_and_whole_lines():
    """Just under, at, and over the cap: under/at kept verbatim with cut=None; over keeps whole-line head and tail with
    ONE marker line naming job and omitted byte count, and encoded output <= cap."""
    import io

    cap = 200
    under = b"a" * (cap - 1)
    text, cut = cg.cap_log_stream(io.BytesIO(under), "j-under", max_bytes=cap)
    assert text == under.decode("ascii") and cut is None

    exact = b"b" * cap
    text, cut = cg.cap_log_stream(io.BytesIO(exact), "j-at", max_bytes=cap)
    assert text == exact.decode("ascii") and cut is None

    lines = [f"line-{i:04d}-payload\n".encode("ascii") for i in range(40)]
    raw = b"".join(lines)
    assert len(raw) > cap
    text, cut = cg.cap_log_stream(io.BytesIO(raw), "j-over", max_bytes=cap)
    assert cut is not None and cut["bytes"] == len(raw) and cut["omitted"] > 0
    assert cut["kept"] + cut["omitted"] == len(raw)
    assert len(text.encode("utf-8")) <= cap
    out_lines = text.splitlines(keepends=True)
    markers = [ln for ln in out_lines if cg.LOG_CUT_MARKER in ln]
    assert len(markers) == 1
    assert "j-over" in markers[0] and f"{cut['omitted']} bytes omitted" in markers[0]
    mi = out_lines.index(markers[0])
    head_lines = [ln.encode("ascii") for ln in out_lines[:mi]]
    tail_lines = [ln.encode("ascii") for ln in out_lines[mi + 1:]]
    assert head_lines and tail_lines
    assert head_lines == lines[:len(head_lines)]
    assert tail_lines == lines[len(lines) - len(tail_lines):]
    assert sum(len(x) for x in head_lines + tail_lines) == cut["kept"]

    # Empty log and single giant line without newlines
    t0, c0 = cg.cap_log_stream(io.BytesIO(b""), "j-empty", max_bytes=cap)
    assert t0 == "" and c0 is None
    giant = b"x" * (cap + 50)
    tg, cg_info = cg.cap_log_stream(io.BytesIO(giant), "j-giant", max_bytes=cap)
    assert cg_info == {"bytes": len(giant), "kept": 0, "omitted": len(giant)}
    assert tg.count("\n") == 1 and "j-giant" in tg


def test_cap_log_multibyte_utf8_at_cut():
    """Multi-byte UTF-8 characters straddling both head and tail cut boundaries are never split mid-character."""
    import io

    # Each line has multi-byte chars: 3-byte € and 4-byte 😀
    lines = [f"L{i:02d}-€€€-😀😀\n".encode("utf-8") for i in range(30)]
    raw = b"".join(lines)
    # Pick caps that land inside multi-byte sequences in both head and tail windows
    for cap in (180, 181, 182, 183, 185, 190):
        text, cut = cg.cap_log_stream(io.BytesIO(raw), "j-utf8", max_bytes=cap)
        assert cut is not None and "\ufffd" not in text
        out_lines = text.splitlines(keepends=True)
        markers = [ln for ln in out_lines if cg.LOG_CUT_MARKER in ln]
        assert len(markers) == 1 and markers[0].startswith(cg.LOG_CUT_MARKER)
        mi = out_lines.index(markers[0])
        for ln in out_lines[:mi] + out_lines[mi + 1:]:
            assert ln.encode("utf-8") in lines
    # Invalid raw UTF-8 bytes outside the cut still decode safely without raising
    bad = b"ok\n\xff\xfe\nend\n"
    tbad, cbad = cg.cap_log_stream(io.BytesIO(bad), "j-bad", max_bytes=1024)
    assert cbad is None and "ok\n" in tbad and "end\n" in tbad


@pytest.mark.parametrize("where", ["head", "tail", "middle"])
def test_cut_log_check_line_head_tail_middle(tree, tmp_path_factory, monkeypatch, capsys, where):
    """From a cut log, green `CHECK` lines alone NEVER give a run wherever they stand (head, tail, or omitted middle):
    the revision stays `FAIL missing` with `not proven: log cut`. An uncut log with the same line still passes."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    pad = "".join(f"pad-{i:04d}-0123456789abcdef\n" for i in range(40))
    check_line = f"CHECK HEAD {a} exit 0\n"
    if where == "head":
        log_text = check_line + pad + pad
    elif where == "tail":
        log_text = pad + pad + check_line
    else:
        log_text = pad + check_line + pad

    # Uncut log gives today's passing result
    client_uncut = fake_client(tmp_path_factory.mktemp(f"uncut-{where}"), [job("j1", a, 2)], {"j1": log_text})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client_uncut))
    snap_uncut = tree / ".team" / f"uncut-check-{where}.txt"
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap_uncut)]) == 0
    capsys.readouterr()
    assert json.loads(snap_uncut.read_text())["cut"] == {}
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap_uncut)]) == 0
    assert "1 pass, 0 fail" in capsys.readouterr().out

    # Cut log refuses green attribution in all positions
    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    client = fake_client(tmp_path_factory.mktemp(f"cut-{where}"), [job("j1", a, 2)], {"j1": log_text})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / f"cut-check-{where}.txt"
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    capsys.readouterr()
    saved = json.loads(snap.read_text())
    assert "j1" in saved["cut"] and saved["cut"]["j1"]["omitted"] > 0

    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, out


@pytest.mark.parametrize("state,jexit", [("done", 0), ("failed", 1)])
@pytest.mark.parametrize("case", [
    "green_head_red_omitted",
    "green_tail_red_omitted",
    "green_both_red_omitted",
    "red_head_green_omitted",
    "red_tail_green_omitted",
])
def test_cut_log_check_lines_conflicting_done_and_failed(tree, tmp_path_factory, monkeypatch, capsys, state, jexit, case):
    """Through real collection and cutting (done and failed jobs): green in head/tail/both with omitted red never gives a
    run (stays missing with `not proven: log cut`); red kept with omitted green still records the red run."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    pad = "".join(f"pad-{i:04d}-0123456789abcdef\n" for i in range(40))
    ok = f"CHECK HEAD {a} exit 0\n"
    red = f"CHECK HEAD {a} exit 1\n"
    logs_by_case = {
        "green_head_red_omitted": ok + pad + red + pad,
        "green_tail_red_omitted": pad + red + pad + ok,
        "green_both_red_omitted": ok + pad + red + pad + ok,
        "red_head_green_omitted": red + pad + ok + pad,
        "red_tail_green_omitted": pad + ok + pad + red,
    }
    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    j = job("j1", a, 2, exit=jexit, state=state)
    client = fake_client(tmp_path_factory.mktemp(f"conflict-{state}-{case}"), [j], {"j1": logs_by_case[case]})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / f"conflict-{state}-{case}.txt"
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    capsys.readouterr()
    saved = json.loads(snap.read_text())
    assert "j1" in saved["cut"] and saved["cut"]["j1"]["omitted"] > 0

    runs, notes = cg.load_snapshot(snap, {a}, tree)
    if case.startswith("red_"):
        assert len(runs) == 1 and runs[0]["rev"] == a and runs[0]["exit"] == 1 and runs[0]["via"] == "log line"
        if state == "done":
            assert notes == []
        else:
            assert all("abort proof not proven: log cut" in n for n in notes)
            assert not any("unattributed" in n for n in notes)
    else:
        assert runs == []
        assert any("not proven: log cut" in n for n in notes)

    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 1 and f"FAIL missing: {a[:10]}" in out, out
    if not case.startswith("red_"):
        assert "not proven: log cut" in out, out


@pytest.mark.parametrize("state,jexit", [("done", 0), ("failed", 1)])
def test_cut_log_two_revisions_done_and_failed(tree, tmp_path_factory, monkeypatch, capsys, state, jexit):
    """Two revisions in one job (done or failed) through real collection and cutting: when the log is cut, a green line for
    one revision and an omitted red for the other never attributes a green run to either; a kept red still records red; an
    uncut log gives today's exact result."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    b = commit(tree, "src/b.c", "int B;\n", 5)
    cmd = (f"/opt/mml/entry.sh {b} bash -c 'for x in {a} {b}; do git checkout -q $x && "
           "{ make check; echo \"CHECK $x exit $?\"; }; done'")
    pad = "".join(f"pad-{i:04d}-0123456789abcdef\n" for i in range(40))
    j = job("loop", b, 1, exit=jexit, state=state, cmd=cmd)

    # Cut log: a green in head, b red omitted in middle, b green in tail -> neither passes, both missing with log cut note
    log_omitted_red = f"CHECK {a} exit 0\n" + pad + f"CHECK {b} exit 1\n" + pad + f"CHECK {b} exit 0\n"
    # First verify uncut log: a passes (green), b fails (red wins over green)
    client_uncut = fake_client(tmp_path_factory.mktemp(f"two-uncut-{state}"), [j], {"loop": log_omitted_red})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client_uncut))
    snap_uncut = tree / ".team" / f"two-uncut-{state}.txt"
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--collect-only", str(snap_uncut)]) == 0
    capsys.readouterr()
    assert json.loads(snap_uncut.read_text())["cut"] == {}
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap_uncut)]) == 1
    out = capsys.readouterr().out
    assert f"FAIL missing: {b[:10]}" in out and f"FAIL missing: {a[:10]}" not in out and "1 pass, 1 fail" in out

    # Now cut the exact same log: neither a nor b may pass
    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    client_cut = fake_client(tmp_path_factory.mktemp(f"two-cut-{state}"), [j], {"loop": log_omitted_red})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client_cut))
    snap_cut = tree / ".team" / f"two-cut-{state}.txt"
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--collect-only", str(snap_cut)]) == 0
    capsys.readouterr()
    assert "loop" in json.loads(snap_cut.read_text())["cut"]
    runs, notes = cg.load_snapshot(snap_cut, {a, b}, tree)
    assert runs == [] and any("not proven: log cut" in n for n in notes)
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap_cut)]) == 1
    out = capsys.readouterr().out
    assert f"FAIL missing: {a[:10]}" in out and f"FAIL missing: {b[:10]}" in out and "not proven: log cut" in out

    # Cut log with a green in head and b red kept in tail: b gets red run, a stays missing with log cut note
    log_kept_red = f"CHECK {a} exit 0\n" + pad + pad + f"CHECK {b} exit 1\n"
    client_kept = fake_client(tmp_path_factory.mktemp(f"two-kept-{state}"), [j], {"loop": log_kept_red})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client_kept))
    snap_kept = tree / ".team" / f"two-kept-{state}.txt"
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--collect-only", str(snap_kept)]) == 0
    capsys.readouterr()
    runs, notes = cg.load_snapshot(snap_kept, {a, b}, tree)
    assert len(runs) == 1 and runs[0]["rev"] == b and runs[0]["exit"] == 1
    assert any(a[:10] in n and "not proven: log cut" in n for n in notes)


@pytest.mark.parametrize("where", ["head", "tail", "middle", "green_head_red_tail", "spoofed_marker_head", "spoofed_head_green_tail"])
def test_cut_log_code_gate_summary_head_tail_middle(tree, tmp_path_factory, monkeypatch, capsys, where):
    """Commit gate summary on a cut log counts ONLY when it stands after the exact cut marker `collect()` wrote for THIS
    job (the tail runs to EOF). Head-only, middle, green-head + red-tail, spoofed marker in head, or missing marker in a cut
    log all fail closed; tail-only passes; an uncut log gives today's exact result."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    pad = "".join(f"pad-{i:04d}-0123456789abcdef\n" for i in range(40))
    ok = "gate: 2/2 passed\n"
    red = "gate: 1/2 passed\n"
    spoof = f"{cg.LOG_CUT_MARKER}: job jg1: 999 bytes omitted (of 1000)\n"
    logs_by_case = {
        "head": ok + pad + pad,
        "tail": pad + pad + ok,
        "middle": pad + ok + pad,
        "green_head_red_tail": ok + pad + pad + red,
        "spoofed_marker_head": spoof + ok + pad + pad,
        "spoofed_head_green_tail": spoof + pad + pad + ok,
    }
    log_text = logs_by_case[where]
    argv = ["/opt/mml/entry.sh", a, "bash", "-ec", f"echo 'gate: plan p task t kind commit rev {a} half home'; make check"]
    gjob = {"id": "jg1", "state": "done", "exit": 0, "argv": argv, "cmd": " ".join(argv),
            "submitted": T0 + 120, "started": T0 + 125}
    monkeypatch.setattr(cg, "home_gate_rev", lambda j: a if j.get("id") == "jg1" else None)

    # First verify uncut log for head-only passes (today's result)
    if where == "head":
        client_uncut = fake_client(tmp_path_factory.mktemp("gate-uncut"), [gjob], {"jg1": log_text})
        monkeypatch.setenv("CHECKSUMMARY_MJS", str(client_uncut))
        snap_uncut = tree / ".team" / "uncut-gate.txt"
        assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap_uncut)]) == 0
        capsys.readouterr()
        assert json.loads(snap_uncut.read_text())["cut"] == {}
        assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap_uncut)]) == 0
        assert "1 pass, 0 fail" in capsys.readouterr().out

    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    client = fake_client(tmp_path_factory.mktemp(f"gate-{where}"), [gjob], {"jg1": log_text})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / f"cut-gate-{where}.txt"
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    capsys.readouterr()
    assert "jg1" in json.loads(snap.read_text())["cut"]
    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    if where in ("tail", "spoofed_head_green_tail"):
        assert rc == 0 and "1 pass, 0 fail" in out, out
    elif where == "green_head_red_tail":
        assert rc == 1 and f"FAIL missing: {a[:10]}" in out, out
        runs, _ = cg.load_snapshot(snap, {a}, tree)
        assert len(runs) == 1 and runs[0]["exit"] == 1 and runs[0]["via"] == "home gate"
    else:
        assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, out


def test_cut_log_code_gate_missing_or_duplicate_marker_fails_closed(tree, monkeypatch, capsys):
    """A commit gate listed in `cut` with no exact marker, list-only `cut` metadata, or a duplicate exact marker fails
    closed (`not proven: log cut`, no pass)."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    argv = ["/opt/mml/entry.sh", a, "bash", "-ec", f"echo 'gate: plan p task t kind commit rev {a} half home'; make check"]
    gjob = {"id": "jg1", "state": "done", "exit": 0, "argv": argv, "cmd": " ".join(argv),
            "submitted": T0 + 120, "started": T0 + 125}
    monkeypatch.setattr(cg, "home_gate_rev", lambda j: a if j.get("id") == "jg1" else None)
    exact = cg._cut_marker("jg1", 500, 900)
    for label, cut_field, log_text in (
        ("no-marker", {"jg1": {"bytes": 900, "kept": 400, "omitted": 500}}, "gate: 2/2 passed\n"),
        ("list-cut-no-meta", ["jg1"], exact + "gate: 2/2 passed\n"),
        ("dup-marker", {"jg1": {"bytes": 900, "kept": 400, "omitted": 500}}, exact + "gate: 2/2 passed\n" + exact + "gate: 2/2 passed\n"),
        ("wrong-job-marker", {"jg1": {"bytes": 900, "kept": 400, "omitted": 500}}, cg._cut_marker("jg2", 500, 900) + "gate: 2/2 passed\n"),
    ):
        snap = tree / ".team" / f"cut-gate-bad-{label}.txt"
        snap.parent.mkdir(exist_ok=True)
        snap.write_text(json.dumps({"version": 2, "jobs": [gjob], "logs": {"jg1": log_text}, "cut": cut_field, "records": {}}))
        rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
        out = capsys.readouterr().out
        assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, (label, out)


def _collect_cut_gate_snapshot(tree, tmp_path_factory, monkeypatch, capsys, label):
    """Collect a real cut snapshot whose tail holds `gate: 2/2 passed` and return (base, a, snap, saved)."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    pad = "".join(f"pad-{i:04d}-0123456789abcdef\n" for i in range(40))
    log_text = pad + pad + "gate: 2/2 passed\n"
    argv = ["/opt/mml/entry.sh", a, "bash", "-ec", f"echo 'gate: plan p task t kind commit rev {a} half home'; make check"]
    gjob = {"id": "jg1", "state": "done", "exit": 0, "argv": argv, "cmd": " ".join(argv),
            "submitted": T0 + 120, "started": T0 + 125}
    monkeypatch.setattr(cg, "home_gate_rev", lambda j: a if j.get("id") == "jg1" else None)
    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    client = fake_client(tmp_path_factory.mktemp(f"cut-meta-{label}"), [gjob], {"jg1": log_text})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / f"cut-meta-{label}.txt"
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    capsys.readouterr()
    saved = json.loads(snap.read_text())
    info = saved["cut"]["jg1"]
    assert info["omitted"] > 0 and info["bytes"] > 400
    assert cg._cut_marker("jg1", info["omitted"], info["bytes"]) in saved["logs"]["jg1"]
    return base, a, snap, saved


def test_cut_tail_unchanged_collected_snapshot_accepted(tree, tmp_path_factory, monkeypatch, capsys):
    """Positive control: a genuinely collected cut snapshot with a passing tail stays accepted unchanged."""
    base, a, snap, _saved = _collect_cut_gate_snapshot(tree, tmp_path_factory, monkeypatch, capsys, "unchanged")
    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 0 and "1 pass, 0 fail" in out, out


def test_cut_tail_change_only_omitted_refused(tree, tmp_path_factory, monkeypatch, capsys):
    """Changing only `cut[jid]['omitted']` on a really cut snapshot (keeping log and `bytes` fixed) is refused."""
    base, a, snap, saved = _collect_cut_gate_snapshot(tree, tmp_path_factory, monkeypatch, capsys, "only-omitted")
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    capsys.readouterr()
    saved["cut"]["jg1"]["omitted"] += 1
    snap.write_text(json.dumps(saved))
    assert cg._cut_tail(saved["logs"]["jg1"], "jg1", saved["cut"]["jg1"]) is None
    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, out


def test_cut_tail_change_only_bytes_refused(tree, tmp_path_factory, monkeypatch, capsys):
    """Changing only `cut[jid]['bytes']` on a really cut snapshot (keeping log and `omitted` fixed) is refused."""
    base, a, snap, saved = _collect_cut_gate_snapshot(tree, tmp_path_factory, monkeypatch, capsys, "only-bytes")
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    capsys.readouterr()
    saved["cut"]["jg1"]["bytes"] += 1
    snap.write_text(json.dumps(saved))
    assert cg._cut_tail(saved["logs"]["jg1"], "jg1", saved["cut"]["jg1"]) is None
    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, out


@pytest.mark.parametrize("field", ["omitted", "bytes"])
@pytest.mark.parametrize("kind", ["missing", "string", "bool", "zero", "negative"])
def test_cut_tail_malformed_count_refused(tree, tmp_path_factory, monkeypatch, capsys, field, kind):
    """For each of `omitted` and `bytes`: missing, string, bool, zero, and negative are refused with `not proven: log cut`,
    both on the untouched collected log and when the marker line carries matching literal text (so rejection is proven by
    the numeric check itself, not merely a marker mismatch)."""
    base, a, snap, saved = _collect_cut_gate_snapshot(tree, tmp_path_factory, monkeypatch, capsys, f"{field}-{kind}")
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    capsys.readouterr()
    info = saved["cut"]["jg1"]
    orig_omitted, orig_bytes = info["omitted"], info["bytes"]
    orig_marker = cg._cut_marker("jg1", orig_omitted, orig_bytes)
    if kind == "missing":
        del info[field]
    elif kind == "string":
        info[field] = str(info[field])
    elif kind == "bool":
        info[field] = True
    elif kind == "zero":
        info[field] = 0
    elif kind == "negative":
        info[field] = -1

    # 1. Untouched really cut log
    snap.write_text(json.dumps(saved))
    assert cg._cut_tail(saved["logs"]["jg1"], "jg1", info) is None
    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, (field, kind, out)

    # 2. Same really cut log with literal marker text matching the malformed value
    lit_marker = cg._cut_marker("jg1", info.get("omitted"), info.get("bytes"))
    saved["logs"]["jg1"] = saved["logs"]["jg1"].replace(orig_marker, lit_marker, 1)
    snap.write_text(json.dumps(saved))
    assert cg._cut_tail(saved["logs"]["jg1"], "jg1", info) is None
    rc = cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)])
    out = capsys.readouterr().out
    assert rc == 1 and f"FAIL missing: {a[:10]}" in out and "not proven: log cut" in out, (field, kind, "literal", out)


def test_cut_log_abort_proof_is_not_a_proof(tree, tmp_path_factory, monkeypatch, capsys):
    """An abort proof (`configure` error at the end) from a cut log is NOT a proof: stays `FAIL late`, emits
    `not proven: log cut`, never `retry`."""
    base, a, b, jobs, logs = retry_case(tree)
    pad = "".join(f"noise-{i:04d}-0123456789abcdef\n" for i in range(40))
    big_log = pad + logs["j1"]
    assert cg.abort_proof(jobs[0], big_log, cut=False) == "configure"
    assert cg.abort_proof(jobs[0], big_log, cut=True) is None

    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    client = fake_client(tmp_path_factory.mktemp("client"), jobs, {"j1": big_log, "j2": f"CHECK HEAD {a} exit 0\n",
                                                                    "j3": f"CHECK HEAD {b} exit 0\n"})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / "cut-abort.txt"
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    capsys.readouterr()
    assert cg.main(["--range", f"{base}..{b}", "--tree", str(tree), "--jobs", str(snap)]) == 1
    out = capsys.readouterr().out
    assert f"FAIL late: {a[:10]}" in out and "0 retry" in out and "not proven: log cut" in out, out


def test_cut_log_record_plans_refuses_to_record(tree, tmp_path_factory, monkeypatch, capsys):
    """record_plans() never records PASS sections from a cut gate-half log: prints `not proven: log cut`."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    plans = tree / ".team" / "gate-plans"
    plans.mkdir(parents=True, exist_ok=True)
    plan_rec = {
        "version": 1, "plan": "aaaaaaaaaaaa", "task": "m7-x-r1", "kind": "tip", "rev": a,
        "halves": [{"half": "home", "job": "261222-100000-aaaaaa", "key": "k-home", "checks": ["make check"]}],
    }
    (plans / "tip-aaaaaaaaaaaa.json").write_text(json.dumps(plan_rec))
    pad = "".join(f"noise-{i:04d}-0123456789abcdef\n" for i in range(40))
    header = f"gate: plan aaaaaaaaaaaa task m7-x-r1 kind tip rev {a} half home\n"
    log_text = header + pad + "gate: >>> make check\ngate: make check: PASS (exit 0)\n"
    gjob = {"id": "261222-100000-aaaaaa", "state": "done", "exit": 0, "key": "k-home",
            "cmd": f"/opt/mml/entry.sh {a} bash -ec 'make check'", "submitted": T0 + 120, "started": T0 + 125}
    monkeypatch.setattr(cg, "MAX_LOG_BYTES", 400)
    client = fake_client(tmp_path_factory.mktemp("client"), [gjob], {"261222-100000-aaaaaa": log_text})
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--task", "mml-m7-x-r1", "--collect-only"]) == 0
    out = capsys.readouterr().out
    assert "not recorded: make check" in out and "not proven: log cut" in out, out
    assert not list((tree / ".team").glob("m7-x-r1-make-check*.txt"))


def test_old_snapshot_without_cut_key_reads_as_before(tree, capsys):
    """An old version-2 snapshot with no `cut` key still evaluates cleanly as before."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    snap = tree / ".team" / "legacy-v2.txt"
    snap.parent.mkdir(exist_ok=True)
    snap.write_text(json.dumps({"version": 2, "jobs": [job("j1", a, 2)], "logs": {"j1": ""}, "records": {}}))
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    assert "1 pass, 0 fail" in capsys.readouterr().out


def test_snapshot_total_size_printed_and_over_cap_refused_after_writing(tree, tmp_path_factory, monkeypatch, capsys):
    """Total snapshot size is always printed; over MAX_SNAPSHOT_BYTES the file is STILL written, the five largest logs are
    named on stderr, and --collect-only exits non-zero (1)."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    sizes = [("j1", 100), ("j2", 900), ("j3", 400), ("j4", 1200), ("j5", 700), ("j6", 200), ("j7", 1500)]
    jobs = [job(jid, a, 2) for jid, _ in sizes]
    logs = {jid: "x" * n for jid, n in sizes}
    client = fake_client(tmp_path_factory.mktemp("client"), jobs, logs)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / "big-snap.txt"

    # Under/at cap: exits 0 and prints total bytes
    monkeypatch.setattr(cg.time, "time", lambda: 1700000000.5)
    monkeypatch.setattr(cg, "MAX_SNAPSHOT_BYTES", 100_000)
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 0
    out, err = capsys.readouterr()
    actual = snap.stat().st_size
    assert f"({actual} bytes)" in out and err == ""

    # Over cap: file is written, stderr names the 5 largest logs in descending order, exits 1
    monkeypatch.setattr(cg, "MAX_SNAPSHOT_BYTES", actual - 1)
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 1
    out, err = capsys.readouterr()
    actual2 = snap.stat().st_size
    assert snap.is_file() and actual2 == actual
    assert f"({actual2} bytes)" in out
    assert f"{actual2} bytes" in err and "largest logs:" in err
    # Five largest are j7 (1500), j4 (1200), j2 (900), j5 (700), j3 (400); j6 (200) and j1 (100) are not in top 5
    top5 = ["j7 (1500 bytes)", "j4 (1200 bytes)", "j2 (900 bytes)", "j5 (700 bytes)", "j3 (400 bytes)"]
    positions = [err.index(tok) for tok in top5]
    assert positions == sorted(positions), err
    assert "j6 (" not in err and "j1 (" not in err


def test_mjs_logs_nonzero_and_timeout_fail_closed(tree, tmp_path_factory, monkeypatch, capsys):
    """Contract (b)/(c): `mjs logs ID` exiting non-zero or timing out fails closed (exit 2), never silently empty."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    d = tmp_path_factory.mktemp("failclient")
    (d / "jobs.json").write_text(json.dumps([job("j1", a, 2)]))
    client = d / "mjs"
    client.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'} && exit 0\nexit 3\n")
    client.chmod(0o755)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))
    snap = tree / ".team" / "fail-log.txt"
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 2
    assert "exited 3" in capsys.readouterr().err and not snap.exists()

    # Timed-out `mjs logs`
    slow = d / "mjs-slow"
    slow.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'} && exit 0\nsleep 5\n")
    slow.chmod(0o755)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(slow))
    orig_stream = cg.stream_mjs_log
    monkeypatch.setattr(cg, "stream_mjs_log", lambda jid, max_bytes=cg.MAX_LOG_BYTES: orig_stream(jid, max_bytes, timeout=0.1))
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--collect-only", str(snap)]) == 2
    assert not snap.exists()
    capsys.readouterr()


def test_snapshot_invalid_fields_and_states_fail_closed(tree, capsys):
    """Contract (b)/(e)/(f): invalid `cut`, `logs`, `records`, malformed JSON, missing file, bad git rev, and non-done/failed
    job states all fail closed."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)

    # Missing snapshot file
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(tree / ".team/absent.txt")]) == 2
    capsys.readouterr()

    # Malformed JSON
    bad = tree / ".team" / "bad.txt"
    bad.parent.mkdir(exist_ok=True)
    bad.write_text("{not json")
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(bad)]) == 2
    capsys.readouterr()

    # Invalid `cut`, `logs`, `records` types
    for payload in (
        {"version": 2, "jobs": [], "logs": {}, "cut": "j1"},
        {"version": 2, "jobs": [], "logs": {}, "cut": 42},
        {"version": 2, "jobs": [], "logs": {}, "cut": [1]},
        {"version": 2, "jobs": [], "logs": ["not-a-dict"]},
        {"version": 2, "jobs": [], "logs": {"j1": 123}},
        {"version": 2, "jobs": [], "logs": {}, "records": ["not-a-dict"]},
    ):
        bad.write_text(json.dumps(payload))
        assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(bad)]) == 2, payload
        capsys.readouterr()

    # Valid list form for `cut` works and scopes only to its named job ID (identity)
    j1, j2 = job("j1", a, 2), job("j2", a, 3)
    snap = tree / ".team" / "cut-list.txt"
    snap.write_text(json.dumps({"version": 2, "jobs": [j1], "logs": {"j1": ""}, "cut": ["j1"], "records": {}}))
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 1
    assert "not proven: log cut" in capsys.readouterr().out
    # j2 is NOT in `cut`, so j2 still passes
    snap.write_text(json.dumps({"version": 2, "jobs": [j1, j2], "logs": {"j1": "", "j2": ""}, "cut": ["j1"], "records": {}}))
    assert cg.main(["--range", f"{base}..{a}", "--tree", str(tree), "--jobs", str(snap)]) == 0
    capsys.readouterr()

    # Job states outside ("done", "failed") are never green
    for state in ("running", "queued", "cancelled", "lost", "unknown"):
        assert run_gate(tree, base, a, [job("j1", a, 2, state=state)]) == 1, state
        capsys.readouterr()

    # Bad git revision fails closed (exit 2)
    assert cg.main(["--range", f"{base}..deadbeefdeadbeef", "--tree", str(tree), "--jobs", str(snap)]) == 2
    capsys.readouterr()


def test_collect_fetches_each_log_once(tree, tmp_path_factory, monkeypatch):
    """Streaming collection reads each job's log at most once even when both record_plans and candidates reference it."""
    base = git(tree, "rev-parse", "HEAD")
    a = commit(tree, "src/a.c", "int A;\n", 1)
    plans = tree / ".team" / "gate-plans"
    plans.mkdir(parents=True, exist_ok=True)
    (plans / "tip-bbbbbbbbbbbb.json").write_text(json.dumps({
        "version": 1, "plan": "bbbbbbbbbbbb", "task": "m7-x-r1", "kind": "tip", "rev": a,
        "halves": [{"half": "home", "job": "261222-100000-bbbbbb", "key": "k-home", "checks": ["make check"]}],
    }))
    gjob = {"id": "261222-100000-bbbbbb", "state": "done", "exit": 0, "key": "k-home",
            "cmd": f"/opt/mml/entry.sh {a} bash -ec 'make check'", "submitted": T0 + 120, "started": T0 + 125}
    calls = []

    def count_logs(jid):
        calls.append(jid)
        return f"gate: plan bbbbbbbbbbbb task m7-x-r1 kind tip rev {a} half home\ngate: >>> make check\ngate: make check: PASS (exit 0)\n"

    snap = cg.collect(tree, base, a, "mml-m7-x-r1", [gjob], logs=count_logs)
    assert calls == ["261222-100000-bbbbbb"] and snap["cut"] == {}
