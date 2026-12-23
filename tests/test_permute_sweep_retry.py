"""The permuter sweep's failed-job contract (m7-sweepretry1; retro 2026-12-17 #1): a row whose job ended in a final state that is not success
(failed, cancelled, lost) is a finished attempt, recorded and launched again while attempts are left, never left `running`.

The contract matrix: one case per input that decides the row's next state (the job's state, the attempts used, `--attempts`, a result
present), and the fail-closed cases (a state the sweep does not know, a status that cannot be read: no relaunch, no `done`). Through the real
entry point `permute_sweep.main` with the fake client, ssh and farm of tests/test_permute_sweep.py. No real farm, no MJS; synthetic data only."""
import importlib.util
import subprocess
import sys
import types
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def _load(name, rel):
    if name in sys.modules:
        return sys.modules[name]
    spec = importlib.util.spec_from_file_location(name, ROOT / rel)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


tps = _load("test_permute_sweep", "tests/test_permute_sweep.py")
ps = tps.ps

# The fake client plus one mode: `jobfail` submits its job, then ends without a result line (its job failed on the scheduler).
CLIENT = tps.FAKE_CLIENT.replace(
    'if mode == "hit":',
    'if mode == "jobfail":\n'
    '    print("permute_farm: error: the job ended failed", file=sys.stderr); sys.exit(2)\n'
    'if mode == "hit":')
assert CLIENT.count('"jobfail"') == 1

ROW = "main:func_A#1"
JOB = "jobfin01"


@pytest.fixture(autouse=True)
def fake_farm_opt_in(monkeypatch):
    """The fake custom client is the retired-farm seam (tools/farm_gate.py): opt in here, as tests/conftest.py does for the suites it lists
    by name (first MJS run of this file, 261217-121545-fe9e90: 31 cases stopped at the gate with exit 2)."""
    monkeypatch.setenv("MML_FARM", "1")


@pytest.fixture
def renv(tmp_path, monkeypatch):
    e = tps.Env(tmp_path, monkeypatch)
    (e.bin / "client.py").write_text(CLIENT)
    e.write_pool("main:func_A")
    return e


def seed(env, attempts="1", **kw):
    """One row a dead sweep left `running` with its job recorded (its client is gone)."""
    tps.running_row(env, "func_A", job=JOB)
    led = ps.Ledger(env.ledger)
    led.rows[ROW].update(attempts=attempts, **kw)
    led.save()


def run(env, *extra):
    return env.run("--collect-tries", "2", *extra)


# --- (a) the inputs that decide the next state -----------------------------------------------------------

@pytest.mark.parametrize("state", sorted(ps.FAILED_FINAL))
@pytest.mark.parametrize("answer", ["fail2", "gone"])
def test_a_job_that_ended_without_success_is_a_finished_attempt_and_is_relaunched(renv, state, answer):
    """Input: the job's state. failed / cancelled / lost with nothing to collect (the collect inconclusive, exit 2: the incident's shape; or
    gone, exit 1) and an attempt left: the attempt is recorded (job id, state) and the row is launched again in the same run."""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: answer}, farmstate={JOB: state})
    assert run(renv) == 0
    r = renv.rows()[ROW]
    assert len(renv.launches()) == 1 and r["attempts"] == "2" and r["state"] == "done" and r["score"] == "none"
    assert r["job"] != JOB and r["work"].endswith("/a2")
    assert r["fails"].startswith(f"a1 job {JOB} ") and f"job state {state}" in r["fails"] and " || " not in r["fails"]


@pytest.mark.parametrize("used,limit,launches", [("1", "1", 0), ("2", "2", 0), ("3", "2", 0), ("1", "2", 1), ("2", "3", 1)])
def test_attempts_used_and_the_limit_decide_between_relaunch_and_final(renv, used, limit, launches):
    """Inputs: the attempts used and --attempts. Below the limit: launched again. At or past it: `failed` for good, with the reason."""
    seed(renv, attempts=used)
    renv.cfg(modes={}, collect={JOB: "fail2"}, farmstate={JOB: "failed"})
    assert run(renv, "--attempts", limit) == 0
    r = renv.rows()[ROW]
    assert len(renv.launches()) == launches
    if launches:
        assert r["state"] == "done" and r["attempts"] == str(int(used) + 1)
    else:
        assert r["state"] == "failed" and r["attempts"] == used and r["job"] == JOB
        assert "final: out of attempts" in r["note"] and f"job {JOB}" in r["note"] and "job state failed" in r["note"]
    assert r["fails"].startswith(f"a{used} job {JOB} ")


def test_every_failed_attempt_is_recorded_until_the_limit(renv):
    """A relaunch whose own job fails too is a finished attempt as well: three attempts, three records, then final; never a fourth launch."""
    seed(renv)
    renv.cfg(modes={"func_A": "jobfail"}, collect={JOB: "fail2", "jx0000a": "fail2", "jx0001a": "gone"},
             farmstate={JOB: "failed", "jx0000a": "cancelled", "jx0001a": "lost"})
    assert run(renv, "--attempts", "3") == 0
    r = renv.rows()[ROW]
    assert len(renv.launches()) == 2 and r["state"] == "failed" and r["attempts"] == "3" and r["job"] == "jx0001a"
    fails = r["fails"].split(" || ")
    assert [f.split()[0] for f in fails] == ["a1", "a2", "a3"]
    assert f"job {JOB} " in fails[0] and "job state failed" in fails[0]
    assert "job jx0000a " in fails[1] and "job state cancelled" in fails[1]
    assert "job jx0001a " in fails[2] and "job state lost" in fails[2]
    assert "final: out of attempts" in r["note"]
    assert run(renv, "--attempts", "3") == 0 and len(renv.launches()) == 2      # final: a rerun launches nothing


@pytest.mark.parametrize("state", ["failed", "cancelled", "lost", "weird", "done", "running"])
def test_a_result_present_is_done_whatever_the_job_state(renv, state):
    """Input: a result present. A whole collected result settles the row `done`; the state is not asked and nothing is launched."""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: "hit"}, farmstate={JOB: state})
    assert run(renv) == 0
    r = renv.rows()[ROW]
    assert r["state"] == "done" and r["score"] == "0" and r["job"] == JOB and r["fails"] == "" and renv.launches() == []


@pytest.mark.parametrize("answer", ["fail2", "gone", "partial"])
def test_a_job_still_active_stays_running(renv, answer):
    """Input: the job's state, active: the row stays `running` with its job; no relaunch, no failure recorded. (A `fail2` collect uses up the
    collect tries and ends the run with exit 2; a gone or partial collect of an active job is asked again until the stop.)"""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: answer}, farmstate={JOB: "running"})
    if answer == "fail2":
        assert run(renv) == 2
    else:
        tps.stop_soon(renv, renv.collects(JOB, 2))                            # it has been asked again
        renv.mp.setattr(ps.Sweep, "cancel_row", lambda self, row: False)      # this case is about the collect, not the stop's cancel
        assert run(renv) == 2
    r = renv.rows()[ROW]
    assert r["state"] == "running" and r["job"] == JOB and r["attempts"] == "1" and r["fails"] == "" and renv.launches() == []


def test_a_done_job_whose_collect_gives_no_answer_stays_running(renv):
    """Input: the job's state, done, with an inconclusive collect: its result may still be fetched: `running`, collected by a rerun."""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: "fail2"}, farmstate={JOB: "done"})
    assert run(renv) == 2
    r = renv.rows()[ROW]
    assert r["state"] == "running" and "inconclusive 2 times" in r["note"] and r["fails"] == "" and renv.launches() == []


def test_a_done_job_without_a_result_keeps_the_older_rule(renv):
    """Input: the job's state, done, and the collect says gone (exit 1): `failed` and recorded, launched again by a rerun, not in this run."""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: "gone"}, farmstate={JOB: "done"})
    assert run(renv) == 0
    r = renv.rows()[ROW]
    assert r["state"] == "failed" and renv.launches() == [] and "a rerun launches it again" in r["note"] and r["fails"].startswith(f"a1 job {JOB} ")
    assert run(renv) == 0
    assert len(renv.launches()) == 1 and renv.rows()[ROW]["state"] == "done"


# --- (b) unknown or unreadable state fails closed --------------------------------------------------------

@pytest.mark.parametrize("answer", ["fail2", "gone", "partial"])
def test_an_unknown_job_state_fails_closed_with_a_gap(renv, capsys, answer):
    """A state the sweep does not know is no end: the row stays `running` with its job, a GAP line is printed once, nothing is launched and
    nothing is settled, whatever the collect answered."""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: answer}, farmstate={JOB: "weird"})
    assert run(renv) == 2
    r = renv.rows()[ROW]
    assert r["state"] == "running" and r["job"] == JOB and r["attempts"] == "1" and r["fails"] == "" and renv.launches() == []
    assert "GAP: unknown job state 'weird'" in r["note"]
    err = capsys.readouterr().err
    assert err.count(f"GAP: {ROW}: job {JOB} is in a state this sweep does not know ('weird')") == 1


@pytest.mark.parametrize("answer", ["fail2", "gone", "partial"])
def test_an_unreadable_job_state_fails_closed(renv, answer):
    """The status cannot be read: no answer. `running`, no relaunch, no `done`, no failure recorded."""
    seed(renv)
    renv.cfg(modes={}, collect={JOB: answer}, statusfail=[JOB])
    assert run(renv) == 2
    r = renv.rows()[ROW]
    assert r["state"] == "running" and r["job"] == JOB and r["attempts"] == "1" and r["fails"] == "" and renv.launches() == []
    assert "inconclusive 2 times" in r["note"]


def test_a_status_reader_that_breaks_is_an_unreadable_status(renv, monkeypatch):
    seed(renv)
    renv.cfg(modes={}, collect={JOB: "fail2"}, farmstate={JOB: "failed"})

    def broken(self, job):
        raise RuntimeError("status reader broke")
    monkeypatch.setattr(ps.Farm, "state", broken)
    assert run(renv) == 2
    r = renv.rows()[ROW]
    assert r["state"] == "running" and r["fails"] == "" and renv.launches() == []


@pytest.mark.parametrize("ended,state,kind", [
    (None, None, "unreadable"), (None, "failed", "unreadable"), (False, "running", "active"), (False, "failed", "active"),
    (True, None, "gone"), (True, "done", "done"), (True, "failed", "failed"), (True, "cancelled", "failed"), (True, "lost", "failed"),
    (True, "weird", "unknown"), (True, "", "unknown"), (True, "Failed", "unknown"), (True, "timeout", "unknown")])
def test_classify(ended, state, kind):
    assert ps.classify(ended, state) == kind


# --- the scheduler side (no MJS: its client calls are faked) ---------------------------------------------

def fake_tip_test(monkeypatch, status):
    monkeypatch.setitem(sys.modules, "tip_test", types.SimpleNamespace(status=status))


@pytest.mark.parametrize("record,want", [
    ({"state": "failed", "active": False}, "failed"), ({"state": "cancelled"}, "failed"), ({"state": "lost"}, "failed"),
    ({"state": "done"}, "done"), ({"state": "running"}, "active"), ({"state": "queued"}, "active"), ({"state": "starting"}, "active"),
    ({"state": "failed", "active": True}, "active"), ({"state": "paused"}, "unknown"), ({}, "unreadable"), ({"state": None}, "unreadable")])
def test_the_mjs_state_reader_feeds_the_contract(monkeypatch, record, want):
    fake_tip_test(monkeypatch, lambda job: dict(record, id=job))
    assert ps.classify(*ps.MJSFarm().state("J1")) == want


@pytest.mark.parametrize("error", [ValueError("MJS job has no retained record"), OSError("no mjs"), subprocess.TimeoutExpired("mjs", 60)])
def test_an_mjs_status_that_cannot_be_read_is_unreadable(monkeypatch, error):
    def status(job):
        raise error
    fake_tip_test(monkeypatch, status)
    assert ps.MJSFarm().state("J1") == (None, None) and ps.classify(None, None) == "unreadable"


def test_the_mjs_failure_detail_is_the_reason_and_the_first_error_line(monkeypatch):
    fake_tip_test(monkeypatch, lambda job: {"id": job, "state": "failed", "reason": "exit code 2"})
    log = "preparing\nninja: error: 'asm/x/one.s', needed by 'build/one.o', missing\nninja: build stopped\nlast line\n"
    calls = []

    def fake_run(argv, **kw):
        calls.append(argv)
        return subprocess.CompletedProcess(argv, 0, stdout=log)
    monkeypatch.setattr(ps.subprocess, "run", fake_run)
    assert ps.MJSFarm().failure_detail("J1") == "(exit code 2): ninja: error: 'asm/x/one.s', needed by 'build/one.o', missing"
    assert calls == [["mjs", "logs", "J1"]]

    def no_logs(argv, **kw):
        raise OSError("no mjs")
    monkeypatch.setattr(ps.subprocess, "run", no_logs)
    assert ps.MJSFarm().failure_detail("J1") == "(exit code 2)"


def test_first_error_line():
    assert ps.first_error_line("a\nb: No such file or directory\nc error\n") == "b: No such file or directory"
    assert ps.first_error_line("a\n\n  the last one  \n\n") == "the last one"
    assert ps.first_error_line("") == ""
    assert len(ps.first_error_line("error " + "x" * 500)) == 200


# --- --status ---------------------------------------------------------------------------------------------

def test_status_shows_failed_rows_and_their_reasons(renv, capsys):
    seed(renv)
    renv.cfg(modes={"func_A": "jobfail"}, collect={JOB: "fail2", "jx0000a": "fail2"}, farmstate={JOB: "failed", "jx0000a": "lost"})
    assert run(renv) == 0
    capsys.readouterr()
    assert ps.main(["--status", "--ledger", str(renv.ledger)]) == 0
    out = capsys.readouterr().out
    assert "failed 1" in out.splitlines()[0]
    assert f"  failed {ROW} attempts 2 job jx0000a: " in out and "final: out of attempts" in out
    assert f"    attempt a1 job {JOB} " in out and "    attempt a2 job jx0000a " in out and "job state lost" in out


def test_status_reads_a_ledger_written_before_the_fails_column(tmp_path, capsys):
    fields = [f for f in ps.FIELDS if f != "fails"]
    row = {f: "" for f in fields}
    row.update(row=ROW, unit="main", func="func_A", seed="1", objunit="main/game", state="failed", attempts="2", note="exit 2: old")
    ledger = tmp_path / "old.tsv"
    ledger.write_text("\t".join(fields) + "\n" + "\t".join(row[f] for f in fields) + "\n")
    assert ps.main(["--status", "--ledger", str(ledger)]) == 0
    assert f"  failed {ROW} attempts 2 job -: exit 2: old" in capsys.readouterr().out
