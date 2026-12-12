"""m7-tipverdict1: tools/mjs/tip_test.py check mode exit codes and Servbot result line.

Servbot's command-job check contract (~/servbot/servbot/watch.py): exit 0 done, 1 failed, 2 still running,
first non-empty stdout line = the job's result; any other exit = warning, job stays open and retries next pass.
No real MJS calls: all scheduler and git calls are faked.
"""
import json
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gateplan  # noqa: E402
import tip_test as tip  # noqa: E402

REV = "98e0dec561cec083cbdbbe835d288c21529e404b"
PLAN_ID = "71f72b3dc9bc"
HOME_JOB = "261210-192703-b79753"
CODE_JOB = "261210-192708-9e5504"
HOST_BAD_JOB = "261210-192719-0e0bc1"

J4619_TAIL = [
    f"gate: home half {HOME_JOB}: done exit 0; 3/3 passed",
    f"gate: code half {CODE_JOB}: done exit 0; 4/4 passed",
    (
        f"gate: functest-san half (host): exit 2; functest_mjs: NO VERDICT: "
        f"binary build failed or lacks strict provenance: {HOST_BAD_JOB} (no verdict)"
    ),
    f"gate: combined: NO VERDICT (plan {PLAN_ID} tip-test {REV[:10]}, 3 half(s); 8 checks)",
    f"mjstest {REV}: NO VERDICT (plan {PLAN_ID})",
]


def fake_git_rev(monkeypatch, rev=REV):
    monkeypatch.setattr(tip.subprocess, "check_output", lambda *a, **k: rev + "\n")


def write_plan(tmp_path, *, rev=REV, complete=True):
    plan = {
        "version": gateplan.VERSION,
        "plan": PLAN_ID,
        "task": "tip-test",
        "kind": "tip-test",
        "rev": rev,
        "route": "mjstest: route: split (test)",
        "complete": complete,
        "halves": [
            {"half": "home", "key": "k-home", "checks": ["make check"], "job": HOME_JOB},
            {"half": "code", "key": "k-code", "checks": ["make pc-check"], "job": CODE_JOB},
            {
                "half": "functest-san",
                "host": True,
                "checks": ["pc-functest (pc-san-test)"],
                "result": {
                    "exit": 2,
                    "line": (
                        "functest_mjs: NO VERDICT: binary build failed or lacks strict provenance: "
                        f"{HOST_BAD_JOB}"
                    ),
                },
            },
        ],
    }
    p = tmp_path / f"tip-test-tip-test-{rev[:12]}-{PLAN_ID}.json"
    p.write_text(json.dumps(plan))
    return p


def write_out(tmp_path, lines):
    out = tmp_path / "out.log"
    out.write_text("\n".join(lines) + "\n")
    return out


def test_check_plan_final_no_verdict_j4619_shape(tmp_path, monkeypatch, capsys):
    """A complete plan whose host half gave NO VERDICT closes as failed (exit 1) with the NO VERDICT summary first."""
    fake_git_rev(monkeypatch)
    plan_path = write_plan(tmp_path)
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}", *J4619_TAIL])
    monkeypatch.setattr(gateplan, "evaluate", lambda rec, fetch: (2, J4619_TAIL[:4]))

    rc = tip.main(["check", REV, "--steps", "check,pc-check,pc-san-test", "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0] == f"mjstest {REV}: NO VERDICT (plan {PLAN_ID})"
    assert lines[1:] == J4619_TAIL[:4]


def test_check_plan_still_running_exits_2_with_summary_first(tmp_path, monkeypatch, capsys):
    fake_git_rev(monkeypatch)
    plan_path = write_plan(tmp_path)
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    eval_lines = [
        f"gate: home half {HOME_JOB}: done exit 0; 3/3 passed",
        f"gate: code half {CODE_JOB}: running (no verdict yet)",
        f"gate: combined: NO VERDICT (plan {PLAN_ID} tip-test {REV[:10]}, 2 half(s); 4 checks)",
    ]
    monkeypatch.setattr(gateplan, "evaluate", lambda rec, fetch: (2, eval_lines))

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 2
    assert lines[0] == f"mjstest {REV}: RUNNING (plan {PLAN_ID})"
    assert lines[1:] == eval_lines


@pytest.mark.parametrize("eval_rc,word", [(0, "PASS"), (1, "FAIL")])
def test_check_plan_pass_and_fail_keep_exit_code_with_summary_first(tmp_path, monkeypatch, capsys, eval_rc, word):
    fake_git_rev(monkeypatch)
    plan_path = write_plan(tmp_path)
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    eval_lines = [
        f"gate: home half {HOME_JOB}: done exit 0; 1/1 passed",
        f"gate: combined: {word} (plan {PLAN_ID} tip-test {REV[:10]}, 1 half(s); 1 checks)",
    ]
    monkeypatch.setattr(gateplan, "evaluate", lambda rec, fetch: (eval_rc, eval_lines))

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == eval_rc
    assert lines[0] == f"mjstest {REV}: {word} (plan {PLAN_ID})"
    assert lines[1:] == eval_lines


def test_check_out_log_without_plan_or_id_exits_1(tmp_path, monkeypatch, capsys):
    fake_git_rev(monkeypatch)
    out = write_out(tmp_path, ["some unrelated log line"])

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0].startswith("mjstest: NO VERDICT:")
    assert "no retained MJS ID" in lines[0]


def test_check_permanent_plan_wrong_rev_exits_1(tmp_path, monkeypatch, capsys):
    fake_git_rev(monkeypatch)
    other = "b" * 40
    plan_path = write_plan(tmp_path, rev=other)
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0].startswith("mjstest: NO VERDICT:")
    assert "is for" in lines[0]


def test_check_permanent_single_job_key_mismatch_and_no_record_exit_1(tmp_path, monkeypatch, capsys):
    fake_git_rev(monkeypatch)
    out = write_out(tmp_path, [f"mjstest: {REV} job {HOME_JOB}"])

    # Key mismatch -> permanent exit 1
    bad_key = json.dumps({"id": HOME_JOB, "key": "wrong-key", "state": "done", "exit": 0})
    monkeypatch.setattr(tip.subprocess, "run", lambda a, *r, **k: subprocess.CompletedProcess(a, 0, stdout=bad_key, stderr=""))
    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0].startswith("mjstest: NO VERDICT:")
    assert "key" in lines[0]

    # No retained record (mjs status exits 0 with null) -> permanent exit 1
    monkeypatch.setattr(tip.subprocess, "run", lambda a, *r, **k: subprocess.CompletedProcess(a, 0, stdout="null\n", stderr=""))
    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0].startswith("mjstest: NO VERDICT:")
    assert "no retained record" in lines[0]


@pytest.mark.parametrize("mode", ["single_nonzero", "single_timeout", "plan_status_nonzero", "plan_logs_nonzero"])
def test_check_transient_mjs_client_failure_exits_3(tmp_path, monkeypatch, capsys, mode):
    fake_git_rev(monkeypatch)
    if mode.startswith("single_"):
        out = write_out(tmp_path, [f"mjstest: {REV} job {HOME_JOB}"])
    else:
        plan_path = write_plan(tmp_path)
        out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])

    def fake_run(argv, *a, **k):
        if mode == "single_timeout":
            raise subprocess.TimeoutExpired(argv, 60)
        if argv[:2] == ["mjs", "status"]:
            if mode in ("single_nonzero", "plan_status_nonzero"):
                return subprocess.CompletedProcess(argv, 1, stdout="", stderr="scheduler unreachable")
            return subprocess.CompletedProcess(
                argv, 0, stdout=json.dumps({"id": argv[2], "key": "k-home", "state": "done", "exit": 0}), stderr=""
            )
        if argv[:2] == ["mjs", "logs"] and mode == "plan_logs_nonzero":
            return subprocess.CompletedProcess(argv, 1, stdout="", stderr="log service busy")
        raise AssertionError(f"unexpected subprocess.run: {argv}")

    monkeypatch.setattr(tip.subprocess, "run", fake_run)
    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 3
    assert lines[0].startswith("mjstest: NO VERDICT:")


def _passing_log(plan_id, half, checks, rev=REV):
    lines = [gateplan.header(plan_id, "tip-test", "tip-test", rev, half)]
    lines += [f"gate: {c}: PASS" for c in checks]
    lines.append(f"gate: {len(checks)}/{len(checks)} passed")
    return "\n".join(lines) + "\n"


def _failing_log(plan_id, half, checks, rev=REV):
    lines = [gateplan.header(plan_id, "tip-test", "tip-test", rev, half)]
    lines += [f"gate: {c}: FAIL (exit 1)" for c in checks]
    lines.append(f"gate: 0/{len(checks)} passed")
    return "\n".join(lines) + "\n"


def _fake_mjs_subprocess(records_by_job, logs_by_job):
    def fake_run(argv, *a, **k):
        if argv[:2] == ["mjs", "status"]:
            return subprocess.CompletedProcess(argv, 0, stdout=json.dumps(records_by_job[argv[2]]), stderr="")
        if argv[:2] == ["mjs", "logs"]:
            return subprocess.CompletedProcess(argv, 0, stdout=logs_by_job[argv[2]], stderr="")
        raise AssertionError(f"unexpected subprocess.run: {argv}")
    return fake_run


def test_check_incomplete_plan_with_host_batch_running_real_evaluator_exits_2(tmp_path, monkeypatch, capsys):
    """Reviewer's probe (m7-tipverdict1 r1 finding 1): completed MJS halves + pending host result -> RUNNING (exit 2)."""
    fake_git_rev(monkeypatch)
    rec = gateplan.new(
        "tip-test",
        "tip-test",
        REV,
        "mjstest: route: split (test)",
        [
            ("home", "k-home", ["make check"], False),
            ("code", "k-code", ["make pc-check"], False),
            ("functest", None, ["pc-functest (pc-test)"], True),
        ],
        PLAN_ID,
    )
    rec["halves"][0]["job"] = HOME_JOB
    rec["halves"][1]["job"] = CODE_JOB
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    records = {
        HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "done", "exit": 0},
        CODE_JOB: {"id": CODE_JOB, "key": "k-code", "state": "done", "exit": 0},
    }
    logs = {
        HOME_JOB: _passing_log(PLAN_ID, "home", ["make check"]),
        CODE_JOB: _passing_log(PLAN_ID, "code", ["make pc-check"]),
    }

    # Direct check_plan() call with real gateplan.evaluate (matches reviewer probe MJS 261211-063838-c45cf3)
    rc_direct = tip.check_plan(REV, plan_path, fetch=lambda j: (records[j], logs[j]))
    lines_direct = capsys.readouterr().out.splitlines()
    assert rc_direct == 2
    assert lines_direct[0] == f"mjstest {REV}: RUNNING (plan {PLAN_ID})"
    assert any("no result (no verdict)" in x for x in lines_direct[1:])
    assert any("the plan is incomplete" in x for x in lines_direct[1:])

    # Full CLI main(["check", ...]) with nonexistent --exit-file (launch still active)
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, logs))
    rc_cli = tip.main([
        "check", REV, "--out-file", str(out), "--exit-file", str(tmp_path / "missing.exit"),
    ])
    lines_cli = capsys.readouterr().out.splitlines()
    assert rc_cli == 2
    assert lines_cli[0] == f"mjstest {REV}: RUNNING (plan {PLAN_ID})"
    assert any("no result (no verdict)" in x for x in lines_cli[1:])
    assert any("the plan is incomplete" in x for x in lines_cli[1:])


def test_check_incomplete_plan_pre_first_submission_real_evaluator_exits_2(tmp_path, monkeypatch, capsys):
    """Pre-first-submission state: plan published before any MJS submit returns -> RUNNING (exit 2)."""
    fake_git_rev(monkeypatch)
    rec = gateplan.new(
        "tip-test",
        "tip-test",
        REV,
        "mjstest: route: split (test)",
        [
            ("home", "k-home", ["make check"], False),
            ("code", "k-code", ["make pc-check"], False),
            ("functest", None, ["pc-functest (pc-test)"], True),
        ],
        PLAN_ID,
    )
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 2
    assert lines[0] == f"mjstest {REV}: RUNNING (plan {PLAN_ID})"
    assert any("home half: never submitted (no verdict)" in x for x in lines[1:])
    assert any("the plan is incomplete" in x for x in lines[1:])


def test_check_incomplete_plan_mid_submission_no_host_half_real_evaluator_exits_2(tmp_path, monkeypatch, capsys):
    """Neighbouring form: home half done, code half not yet submitted, no host half -> RUNNING (exit 2)."""
    fake_git_rev(monkeypatch)
    rec = gateplan.new(
        "tip-test",
        "tip-test",
        REV,
        "mjstest: route: split (test)",
        [
            ("home", "k-home", ["make check"], False),
            ("code", "k-code", ["make pc-check"], False),
        ],
        PLAN_ID,
    )
    rec["halves"][0]["job"] = HOME_JOB
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    records = {HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "done", "exit": 0}}
    logs = {HOME_JOB: _passing_log(PLAN_ID, "home", ["make check"])}
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, logs))

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 2
    assert lines[0] == f"mjstest {REV}: RUNNING (plan {PLAN_ID})"
    assert any("code half: never submitted (no verdict)" in x for x in lines[1:])


def test_check_incomplete_plan_with_exit_file_present_is_terminal_no_verdict_exits_1(tmp_path, monkeypatch, capsys):
    """Launch exited while plan stayed incomplete (exit_file exists) -> terminal NO VERDICT (exit 1)."""
    fake_git_rev(monkeypatch)
    rec = gateplan.new(
        "tip-test",
        "tip-test",
        REV,
        "mjstest: route: split (test)",
        [
            ("home", "k-home", ["make check"], False),
            ("functest", None, ["pc-functest (pc-test)"], True),
        ],
        PLAN_ID,
    )
    rec["halves"][0]["job"] = HOME_JOB
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    exit_file = tmp_path / "exit"
    exit_file.write_text("2\n")
    records = {HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "done", "exit": 0}}
    logs = {HOME_JOB: _passing_log(PLAN_ID, "home", ["make check"])}
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, logs))

    rc = tip.main(["check", REV, "--out-file", str(out), "--exit-file", str(exit_file)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0] == f"mjstest {REV}: NO VERDICT (plan {PLAN_ID})"
    assert any("the plan is incomplete" in x for x in lines[1:])


def test_check_complete_plan_running_mjs_half_ignores_exit_file_exits_2(tmp_path, monkeypatch, capsys):
    """Complete plan with a dead waiter (exit_file exists) but running MJS half stays RUNNING (exit 2)."""
    fake_git_rev(monkeypatch)
    rec = gateplan.new(
        "tip-test",
        "tip-test",
        REV,
        "mjstest: route: split (test)",
        [("home", "k-home", ["make check"], False)],
        PLAN_ID,
    )
    rec["halves"][0]["job"] = HOME_JOB
    rec["complete"] = True
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    exit_file = tmp_path / "exit"
    exit_file.write_text("137\n")
    records = {HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "running", "active": True}}
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, {}))

    rc = tip.main(["check", REV, "--out-file", str(out), "--exit-file", str(exit_file)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 2
    assert lines[0] == f"mjstest {REV}: RUNNING (plan {PLAN_ID})"
    assert any("running (no verdict yet)" in x for x in lines[1:])


def test_check_complete_plan_completed_host_no_verdict_real_evaluator_exits_1(tmp_path, monkeypatch, capsys):
    """Completed plan with completed host NO VERDICT (j4619 shape) through real gateplan.evaluate -> exit 1."""
    fake_git_rev(monkeypatch)
    plan_path = write_plan(tmp_path, complete=True)
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    records = {
        HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "done", "exit": 0},
        CODE_JOB: {"id": CODE_JOB, "key": "k-code", "state": "done", "exit": 0},
    }
    logs = {
        HOME_JOB: _passing_log(PLAN_ID, "home", ["make check"]),
        CODE_JOB: _passing_log(PLAN_ID, "code", ["make pc-check"]),
    }
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, logs))

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0] == f"mjstest {REV}: NO VERDICT (plan {PLAN_ID})"
    assert any("functest-san half (host): exit 2;" in x for x in lines[1:])


def test_check_incomplete_plan_failed_mjs_half_exits_1_fail(tmp_path, monkeypatch, capsys):
    """An already-failed MJS half in an incomplete plan reports FAIL (exit 1), not RUNNING."""
    fake_git_rev(monkeypatch)
    rec = gateplan.new(
        "tip-test",
        "tip-test",
        REV,
        "mjstest: route: split (test)",
        [
            ("home", "k-home", ["make check"], False),
            ("functest", None, ["pc-functest (pc-test)"], True),
        ],
        PLAN_ID,
    )
    rec["halves"][0]["job"] = HOME_JOB
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    records = {HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "failed", "exit": 1}}
    logs = {HOME_JOB: _failing_log(PLAN_ID, "home", ["make check"])}
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, logs))

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0] == f"mjstest {REV}: FAIL (plan {PLAN_ID})"


@pytest.mark.parametrize("corrupt_halves", [
    [],
    [
        {"half": "home", "key": "k-home", "checks": ["make check"], "job": HOME_JOB},
        {"half": "code", "key": "k-code", "checks": ["make pc-check"], "job": HOME_JOB},
        {"half": "functest", "host": True, "checks": ["pc-functest (pc-test)"], "result": None},
    ],
])
def test_check_corrupt_incomplete_plan_exits_1_no_verdict(tmp_path, monkeypatch, capsys, corrupt_halves):
    """Structurally corrupt incomplete plans (empty halves or duplicate job IDs) fail closed with exit 1."""
    fake_git_rev(monkeypatch)
    rec = {
        "version": gateplan.VERSION,
        "plan": PLAN_ID,
        "task": "tip-test",
        "kind": "tip-test",
        "rev": REV,
        "route": "mjstest: route: split (test)",
        "complete": False,
        "halves": corrupt_halves,
    }
    plan_path = gateplan.save(rec, tmp_path / f"tip-test-tip-test-{REV[:12]}-{PLAN_ID}.json")
    out = write_out(tmp_path, [f"mjstest: {REV} plan {plan_path}"])
    records = {HOME_JOB: {"id": HOME_JOB, "key": "k-home", "state": "done", "exit": 0}}
    logs = {HOME_JOB: _passing_log(PLAN_ID, "home", ["make check"])}
    monkeypatch.setattr(tip.subprocess, "run", _fake_mjs_subprocess(records, logs))

    rc = tip.main(["check", REV, "--out-file", str(out)])
    lines = capsys.readouterr().out.splitlines()
    assert rc == 1
    assert lines[0] == f"mjstest {REV}: NO VERDICT (plan {PLAN_ID})"
