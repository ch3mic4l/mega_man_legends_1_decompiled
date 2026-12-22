"""tools/mjslog.py (m7-mirrorpush1 item 5): an ended job's log comes from the share's file (no ssh); every other state goes to
the client or is a GAP, never an empty log read as a result."""
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import mjslog  # noqa: E402

JOB = "261221-205740-8a7d7d"


@pytest.fixture
def jobs(tmp_path, monkeypatch):
    monkeypatch.setattr(mjslog, "JOBS", tmp_path)
    return tmp_path


def ended(jobs, code="1\n", log="one\ntwo\nreportlint-job: exit=1\n"):
    (jobs / JOB).mkdir()
    (jobs / JOB / "exit").write_text(code)
    if log is not None:
        (jobs / JOB / "out.log").write_text(log)


def client(monkeypatch, returncode=0, stdout="live line\n", stderr="", error=None):
    calls = []

    def run(args, **_kw):
        calls.append(args)
        if error:
            raise error
        return subprocess.CompletedProcess(args, returncode, stdout, stderr)
    monkeypatch.setattr(mjslog.subprocess, "run", run)
    return calls


def test_ended_job_is_read_from_the_share_without_the_client(jobs, monkeypatch, capsys):
    ended(jobs)
    calls = client(monkeypatch)
    assert mjslog.main([JOB]) == 0 and not calls
    out = capsys.readouterr()
    assert out.out == "one\ntwo\nreportlint-job: exit=1\n"
    assert f"mjslog: {JOB} ended, exit 1 (source: {jobs / JOB / 'out.log'})" in out.err


def test_tail(jobs, monkeypatch, capsys):
    ended(jobs)
    client(monkeypatch)
    assert mjslog.main([JOB, "--tail", "1"]) == 0 and capsys.readouterr().out == "reportlint-job: exit=1\n"
    assert mjslog.main([JOB, "--tail", "0"]) == 2


@pytest.mark.parametrize("folder", [True, False])
def test_a_job_not_ended_goes_to_the_client(jobs, monkeypatch, capsys, folder):
    if folder:
        (jobs / JOB).mkdir()
        (jobs / JOB / "out.log").write_text("half a log\n")      # a running job's partial file is never the answer
    calls = client(monkeypatch)
    assert mjslog.main([JOB]) == 0 and calls == [["mjs", "logs", JOB]]
    out = capsys.readouterr()
    assert out.out == "live line\n" and "source: mjs logs" in out.err


@pytest.mark.parametrize("kw", [{"returncode": 255, "stdout": "", "stderr": "Bad owner or permissions on /etc/ssh/x.conf\n"},
                                {"error": OSError("no mjs")},
                                {"error": subprocess.TimeoutExpired("mjs", 300)}])
def test_a_failing_client_is_a_gap_not_an_empty_log(jobs, monkeypatch, capsys, kw):
    client(monkeypatch, **kw)
    assert mjslog.main([JOB]) == 2
    out = capsys.readouterr()
    assert out.out == "" and "mjslog: MJS GAP:" in out.err


@pytest.mark.parametrize("code,log", [("", "x\n"), ("done\n", "x\n"), ("0\n", None)])
def test_broken_share_states_are_gaps(jobs, monkeypatch, capsys, code, log):
    """An exit file with no integer, or an ended job without its log: a GAP, and the client is not asked to paper over it."""
    ended(jobs, code, log)
    calls = client(monkeypatch)
    assert mjslog.main([JOB]) == 2 and not calls
    out = capsys.readouterr()
    assert out.out == "" and "mjslog: MJS GAP:" in out.err


@pytest.mark.parametrize("job", ["261221-205740-8a7d7d", "000000-000000-abcdef"])
def test_job_id_forms_accepted(jobs, monkeypatch, job):
    client(monkeypatch)
    assert mjslog.main([job]) == 0


@pytest.mark.parametrize("job", ["g261217-212257-0ea76c", "261221-205740-8A7D7D", "../261221-205740-8a7d7d", "261221-205740",
                                 "261221-205740-8a7d7d/exit", ""])
def test_other_job_id_forms_are_refused(jobs, monkeypatch, capsys, job):
    calls = client(monkeypatch)
    assert mjslog.main([job]) == 2 and not calls
    assert "is not an MJS job id" in capsys.readouterr().err
