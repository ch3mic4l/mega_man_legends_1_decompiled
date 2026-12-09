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


# m7-gatexp1: `make expected` is its own check, once per job, right before the first check that reads expected/; a job with none
# of them does not build it (a tip gate's `--also` formlint failed 13/14 while it ran inside the pytest check only, MJS
# 261208-194505-8f9ac8)
def built(kind, files=(), also=(), halves=None):
    checks = gate.steps(kind, "mml-m7-x-r1", B if kind != "commit" else None, R, list(files), [], list(also))
    _rec, out = gate.build_plan("m7-x-r1", kind, R, halves(checks) if halves else [(None, checks)], "gate: route: home (test)")
    return [(h, names(part), argv[-1]) for h, part, argv in out]


def test_formlint_without_pytest_builds_expected_first():
    [(_h, got, body)] = built("tip", ["tools/x.py"], [".venv/bin/python tools/formlint.py --range " + B])
    i = got.index("make expected")
    assert got[i + 1] == ".venv/bin/python tools/formlint.py --range " + B and got.count("make expected") == 1
    assert "pytest" not in got and "run 'make expected' 'make expected 2>&1 | tail -n 5'" in body


def test_demotecheck_also_builds_expected_first():
    [(_h, got, _b)] = built("commit", also=[f".venv/bin/python tools/demotecheck.py {R} --base {B}"])
    assert got == ["make check", "make expected", f".venv/bin/python tools/demotecheck.py {R} --base {B}"]


def test_no_reader_no_expected():
    [(_h, got, body)] = built("tip", ["tools/x.py", "docs/a.md"], ["tools/routelint.py"])
    assert "make expected" not in got and "make expected" not in body
    [(_h, got, body)] = built("commit")
    assert got == ["make check"] and "make expected" not in body


def test_pytest_builds_expected_once_before_it_and_not_inside():
    [(_h, got, body)] = built("tip", ["tests/test_x.py", "config/a.yaml"], [".venv/bin/python tools/formlint.py --range " + B])
    assert got.count("make expected") == 1 and got[got.index("make expected") + 1] == "pytest"
    assert "make expected >/dev/null" not in body


def test_each_split_half_builds_its_own_expected():
    farm = {"tests/test_farm_a.py"}
    split = lambda checks: gate.split_routes(checks, farm)  # noqa: E731
    halves = lambda checks: [("home", split(checks)[0]), ("code", split(checks)[1])]  # noqa: E731
    got = dict((h, n) for h, n, _b in built("tip", ["tests/test_farm_a.py", "tests/test_local_b.py"], halves=halves))
    assert got["home"].count("make expected") == 1 and got["home"][got["home"].index("make expected") + 1] == "pytest"
    assert got["code"].count("make expected") == 1 and got["code"][got["code"].index("make expected") + 1] == "pytest (code)"


@pytest.mark.parametrize("cmd,want", [("tools/diff.py func_1", True), ("make mergetests-range BASE=x", True),
                                      ("git diff --check a b", False), ("make check", False), ("make hygiene", False),
                                      (".venv/bin/python tools/claimslint.py --range a..b", False),
                                      (".venv/bin/python tools/dataclash.py --version us", False)])
def test_needs_expected_reads_the_command(cmd, want):
    assert bool(gate.NEEDS_EXPECTED.search(cmd)) is want
