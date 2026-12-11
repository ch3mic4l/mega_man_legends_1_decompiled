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
