"""tools/mjs/gate.py (m7-slmjs1 r1; session-log review 2026-12-07 item 1b and 1d): the gate job command it builds (checks per
kind, sizes, key, the branchclash fetch of the other tips, the pytest and mergetests selection) and the job script's verdict
lines, without submitting anything."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gate  # noqa: E402

B, R = "b" * 40, "a" * 40


def names(checks):
    return [n for n, _c in checks]


def test_commit_gate_is_make_check_only():
    assert names(gate.steps("commit", "mml-m7-x-r1", None, R, [], [], [])) == ["make check"]


def test_tip_gate_checks_in_order_quick_first():
    files = ["tools/x.py", "tests/test_x.py", "docs/a.md"]
    tips = [("mml1-1.0", "1" * 40), ("lane3", "3" * 40)]
    got = names(gate.steps("tip", "mml-m7-x-r1", B, R, files, tips, ["tools/routelint.py"]))
    assert got == ["make check", "make pc-check", "make hygiene", "git diff --check", "claimslint", "branchclash", "pytest",
                   "make mergetests-range", "tools/routelint.py"]


def test_final_gate_runs_the_long_suites_last():
    got = names(gate.steps("final", "t", B, R, [], [], ["x"]))
    assert got[-3:] == ["x", "make pc-test", "make pc-san-test"]


def test_branchclash_fetches_the_other_tips_first():
    tips = [("mml1-1.0", "1" * 40), ("lane3", "3" * 40), ("lane6", "6" * 40)]
    cmd = dict(gate.steps("tip", "t", B, R, [], tips, []))["branchclash"]
    assert cmd.startswith(f"git fetch -q --no-tags origin {'1' * 40} {'3' * 40} {'6' * 40} && ")
    assert f"--master {'1' * 40} --branches {'3' * 40},{'6' * 40}" in cmd and f"--base {B}" in cmd


def test_no_tips_no_branchclash_and_no_tests_no_pytest():
    got = names(gate.steps("tip", "t", B, R, ["docs/a.md", "tools/x.py"], [], []))
    assert "branchclash" not in got and "pytest" not in got and "make mergetests-range" not in got


def test_mergetests_when_config_changes():
    assert "make mergetests-range" in names(gate.steps("tip", "t", B, R, ["config/a.yaml"], [], []))


def test_claimslint_range_names_the_task():
    assert dict(gate.steps("tip", "mml-m7-x-r1", B, R, [], [], []))["claimslint"] == (
        f".venv/bin/python tools/claimslint.py --range {B}..{R} --task mml-m7-x-r1")


@pytest.mark.parametrize("kind,size", [("commit", ("4", "8G", "15m")), ("tip", ("4", "12G", "40m")),
                                       ("final", ("8", "16G", "4h"))])
def test_sizes_and_key(kind, size):
    argv = gate.run_argv(kind, "m7-x-r1", R, "true")
    assert argv[:5] == [".venv/bin/python", "tools/mjs/run.py", R, "--home-only", "-d"]
    i = argv.index("-c")
    assert tuple(argv[i + 1:i + 6:2]) == size
    assert argv[argv.index("--key") + 1] == f"mml-m7-x-r1-gate-{kind}-{R[:12]}-{gate.plan_digest('true')}"
    assert argv[-3:] == ["bash", "-c", "true"]


def test_checks_never_ask_for_eight_cores_below_final():
    for kind in ("commit", "tip"):
        assert int(gate.SIZES[kind][0]) <= 4


@pytest.mark.parametrize("task,want", [("mml-m7-x-r1", "m7-x-r1"), ("m7-x r1", "m7-x-r1"), ("m7-x-r2", "m7-x-r2")])
def test_slug(task, want):
    assert gate.slug(task) == want


def test_slug_refuses_shell_text():
    with pytest.raises(SystemExit):
        gate.slug("x; rm -rf /")


def test_script_runs_every_check_and_reports_each(tmp_path):
    body = gate.script([("one", "true"), ("two", "false | true"), ("three", "exit 3"), ("four's", "echo hi")])
    r = subprocess.run(["bash", "-c", body], capture_output=True, text=True, cwd=tmp_path)
    lines = [x for x in r.stdout.splitlines() if x.startswith("gate: ") and ">>>" not in x]
    assert lines == ["gate: one: PASS", "gate: two: FAIL (exit 1)", "gate: three: FAIL (exit 3)", "gate: four's: PASS",
                     "gate: 2/4 passed"]
    assert r.returncode == 1


def test_script_exit_zero_when_all_pass(tmp_path):
    r = subprocess.run(["bash", "-c", gate.script([("a", "true")])], capture_output=True, text=True, cwd=tmp_path)
    assert r.returncode == 0 and r.stdout.splitlines()[-1] == "gate: 1/1 passed"


def test_dry_run_submits_nothing(capsys, monkeypatch):
    def no_submit(*a, **k):
        raise AssertionError("dry run must not submit or publish")
    monkeypatch.setattr(gate, "publish_tips", no_submit)
    import codesnap
    monkeypatch.setattr(codesnap, "resolve", lambda *_a, **_k: None)   # no snapshot: the one home job
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    real_run = subprocess.run

    def guarded(args, *a, **k):
        if args[:2] == [gate.PY, "tools/mjs/run.py"]:
            raise AssertionError("dry run must not call run.py")
        return real_run(args, *a, **k)
    monkeypatch.setattr(gate.subprocess, "run", guarded)
    assert gate.main(["--task", "mml-m7-x-r1", "--kind", "commit", "--dry-run"]) == 0
    out = capsys.readouterr().out
    assert "gate: dry run, nothing submitted" in out and f"--key mml-m7-x-r1-gate-commit-{head[:12]}-" in out
    assert "gate: check make check" in out


def test_tip_needs_base():
    with pytest.raises(SystemExit):
        gate.main(["--task", "t", "--kind", "tip", "--dry-run"])


@pytest.mark.parametrize("rc", [0, 2])
def test_make_check_step_keeps_the_summary_line_and_makes_status(tmp_path, rc):
    """The census line checksummary reads survives 100 lines of notes after it (a plain `| tail -n 40` cut it), and the
    step's status is make's."""
    (tmp_path / "bin").mkdir()
    fake = tmp_path / "bin" / "make"
    fake.write_text("#!/bin/sh\necho 'make check: all 12 files byte-identical (EXEs, payloads, archives)'\n"
                    f"i=0; while [ $i -lt 100 ]; do echo \"absrefs: note: $i\"; i=$((i+1)); done\nexit {rc}\n")
    fake.chmod(0o755)
    env = {"PATH": f"{tmp_path / 'bin'}:/usr/bin:/bin", "TMPDIR": str(tmp_path)}
    r = subprocess.run(["bash", "-o", "pipefail", "-c", dict(gate.steps("commit", "t", None, R, [], [], []))["make check"]],
                       capture_output=True, text=True, env=env)
    assert r.returncode == rc
    lines = r.stdout.splitlines()
    assert lines[0].startswith("make check: all 12 files byte-identical") and lines.count(lines[0]) == 1
    assert lines[-1] == "absrefs: note: 99" and len(lines) == 31


# m7-slmjs1fix1 (slmjs1 r1 review P2 #1): the key carries a digest of the effective script, so a changed plan at the same
# revision is a new MJS job instead of a KeyConflict (MJS `_same` compares the command).
def key_of(kind="tip", base=B, tips=(("mml1-1.0", "1" * 40), ("lane3", "3" * 40)), also=("tools/routelint.py",),
           files=("tools/x.py",)):
    body = gate.script(gate.steps(kind, "m7-x-r1", base, R, list(files), list(tips), list(also)))
    argv = gate.run_argv(kind, "m7-x-r1", R, body)
    return argv[argv.index("--key") + 1]


def test_key_same_plan_same_key():
    assert key_of() == key_of()
    assert key_of().startswith(f"mml-m7-x-r1-gate-tip-{R[:12]}-")


@pytest.mark.parametrize("change", [
    {"also": ("tools/routelint.py", "tools/formlint.py --range BASE")},
    {"also": ()},
    {"base": "c" * 40},
    {"tips": (("mml1-1.0", "1" * 40), ("lane3", "4" * 40))},
    {"tips": (("mml1-1.0", "1" * 40), ("lane3", "3" * 40), ("lane6", "6" * 40))},
])
def test_key_changes_with_the_plan(change):
    assert key_of(**change) != key_of()


# m7-slmjs1fix1 (slmjs1 r1 review P2 #2): a test file the range deletes never reaches pytest; a deletion still triggers
# mergetests.
def test_deleted_test_left_out_survivor_kept():
    files = ["tests/test_gone.py", "tests/test_kept.py"]
    cmd = dict(gate.steps("tip", "t", B, R, files, [], [], gone=["tests/test_gone.py"]))
    assert "tests/test_kept.py" in cmd["pytest"] and "tests/test_gone.py" not in cmd["pytest"]
    assert "make mergetests-range" in cmd


def test_deletion_only_range_no_pytest_but_mergetests():
    got = names(gate.steps("tip", "t", B, R, ["tests/test_gone.py"], [], [], gone=["tests/test_gone.py"]))
    assert "pytest" not in got and "make mergetests-range" in got


def test_deleted_and_changed_read_from_git(tmp_path, monkeypatch):
    def g(*args):
        return subprocess.run(["git", *args], cwd=tmp_path, check=True, capture_output=True, text=True).stdout.strip()
    g("init", "-q")
    g("config", "user.email", "t@example.invalid")
    g("config", "user.name", "t")
    (tmp_path / "tests").mkdir()
    for n in ("test_gone.py", "test_kept.py"):
        (tmp_path / "tests" / n).write_text("x = 1\n")
    g("add", "-A")
    g("commit", "-q", "-m", "base")
    base = g("rev-parse", "HEAD")
    (tmp_path / "tests" / "test_gone.py").unlink()
    (tmp_path / "tests" / "test_kept.py").write_text("x = 2\n")
    g("add", "-A")
    g("commit", "-q", "-m", "rev")
    rev = g("rev-parse", "HEAD")
    monkeypatch.setattr(gate, "ROOT", tmp_path)
    files, gone = gate.changed(base, rev), gate.deleted(base, rev)
    assert sorted(files) == ["tests/test_gone.py", "tests/test_kept.py"] and gone == ["tests/test_gone.py"]
    cmd = dict(gate.steps("tip", "t", base, rev, files, [], [], gone))
    assert cmd["pytest"].split("pytest -q -n 4 ")[1].split(" 2>&1")[0] == "tests/test_kept.py"
    assert "make mergetests-range" in cmd


# m7-retrotool29: a host `--brief` path in an `--also` check is staged into the job (retro 2026-12-09 #3; subrec90/92 MJS GAP)
HOST_BRIEF = "/home/chris/MML1/.team/m7-subrec92-r1-task.md"
PROTECT = f"{gate.PY} tools/protectlint.py --range {B}..{R} --brief {HOST_BRIEF}"


def test_host_brief_is_staged_and_protectlint_reads_the_copy(tmp_path):
    data = b"# brief\nProtect-allow: D_800B51C4\n"
    also, notes = gate.stage_briefs([PROTECT], store=tmp_path, read=lambda p: data if p == HOST_BRIEF else 1 / 0)
    import hashlib
    staged = tmp_path / "briefs" / (hashlib.sha256(data).hexdigest() + ".md")
    assert staged.read_bytes() == data
    checks = gate.steps("tip", "t", B, R, [], [], also)
    name, cmd = checks[-1]
    assert name == PROTECT                           # the check keeps the brief's own command as its name
    run = cmd.rsplit("; ", 1)[1]                     # the guard's own failure line names the host path; the check does not
    assert HOST_BRIEF not in run and run == f"{gate.PY} tools/protectlint.py --range {B}..{R} --brief {staged}"
    assert any(n.startswith(f"gate: brief: {HOST_BRIEF} -> {staged}") for n in notes)
    # the staged copy's guard passes as is, and fails with a clear line once the copy is gone
    guard = cmd.split("; " + gate.PY, 1)[0]
    assert subprocess.run(["bash", "-o", "pipefail", "-c", guard]).returncode == 0
    staged.chmod(0o644)
    staged.unlink()
    r = subprocess.run(["bash", "-o", "pipefail", "-c", guard], capture_output=True, text=True)
    assert r.returncode == 1 and "gate: brief not staged:" in r.stdout


def test_unreadable_brief_fails_the_check_never_skips(tmp_path):
    also, notes = gate.stage_briefs([PROTECT], store=tmp_path, read=lambda p: (_ for _ in ()).throw(FileNotFoundError(p)))
    name, cmd = gate.pair(also[0])
    assert name == PROTECT and "protectlint" not in cmd.split("echo", 1)[0]
    r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], capture_output=True, text=True)
    assert r.returncode == 1 and r.stdout.startswith(f"gate: brief not staged: {HOST_BRIEF}")
    assert not (tmp_path / "briefs").exists()


@pytest.mark.parametrize("cmd", ["tools/protectlint.py --range X --brief docs/b.md", "tools/routelint.py", "echo --briefly"])
def test_relative_or_no_brief_unchanged(cmd, tmp_path):
    assert gate.stage_briefs([cmd], store=tmp_path, read=lambda p: 1 / 0) == ([(cmd, cmd)], [])


def test_quoted_and_equals_forms(tmp_path):
    data = b"x"
    for form in (f"--brief '{HOST_BRIEF}'", f'--brief="{HOST_BRIEF}"'):
        also, _n = gate.stage_briefs([f"tools/protectlint.py {form} --range A..B"], store=tmp_path, read=lambda p: data)
        run = also[0][1].rsplit("; ", 1)[1]
        assert HOST_BRIEF not in run and "/briefs/" in run and run.endswith("--range A..B")


def test_dry_run_writes_no_brief(tmp_path):
    also, notes = gate.stage_briefs([PROTECT], publish=False, store=tmp_path, read=lambda p: b"y")
    assert "/briefs/" in also[0][1] and not (tmp_path / "briefs").exists() and "dry run" in notes[0]


def test_dry_run_plan_stages_a_subrec_brief(capsys, monkeypatch, tmp_path):
    brief = tmp_path / "m7-subrec92-r1-task.md"
    brief.write_text("Checks: tools/protectlint.py --range BASE..TIP --brief BRIEF\n")
    import verdicts
    monkeypatch.setattr(verdicts, "STORE", tmp_path / "store")
    monkeypatch.setattr(gate, "publish_tips", lambda t: (_ for _ in ()).throw(AssertionError("no publish")))
    import codesnap
    monkeypatch.setattr(codesnap, "resolve", lambda *_a, **_k: None)
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    base = subprocess.check_output(["git", "rev-parse", "HEAD~1"], cwd=ROOT, text=True).strip()
    also = f"{gate.PY} tools/protectlint.py --range {base}..{head} --brief {brief}"
    assert gate.main(["--task", "mml-m7-subrec92-r1", "--kind", "tip", "--base", base, "--also", also, "--dry-run"]) == 0
    out = capsys.readouterr().out
    assert f"gate: brief: {brief} -> {tmp_path / 'store' / 'briefs'}/" in out
    staged = f"--brief {tmp_path / 'store' / 'briefs'}/"
    assert staged in out.split("gate: dry run", 1)[1] and f"gate: check {also} [single]" in out
    assert not (tmp_path / "store").exists()
