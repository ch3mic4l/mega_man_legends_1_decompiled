"""tools/pc/win/mjs_win.py: the reused-key message and the script-folder prune (carried row 214 #1/#2).

Synthetic only: subprocess is faked, no MJS job or Windows host is used."""
import json
import os
import sys
import time
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc/win"))
import mjs_win  # noqa: E402

DIGEST = "ab" * 32


@pytest.fixture
def fake_mjs(tmp_path, monkeypatch):
    """Fake `mjs run/status/logs` and the waiter; `submitted` is the job's MJS submit time."""
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    monkeypatch.setattr(mjs_win, "SHARE", tmp_path / "share")
    state = {"submitted": None, "argv": []}

    class Done:
        def __init__(self, stdout=""):
            self.returncode, self.stdout, self.stderr = 0, stdout, ""

    def run(argv, **kwargs):
        state["argv"].append(argv)
        if argv[:2] == ["mjs", "run"]:
            if state["submitted"] is None:
                state["submitted"] = time.time()  # a fresh job: MJS stamps it now
            (tmp_path / "share/job-0001/work").mkdir(parents=True, exist_ok=True)
            return Done("job-0001\n")
        return Done()  # the waiter

    def check_output(argv, **kwargs):
        if argv[1] == "status":
            return json.dumps({"state": "done", "reason": None, "exit": 0, "submitted": state["submitted"]})
        return "log line\n"

    monkeypatch.setattr(mjs_win.subprocess, "run", run)
    monkeypatch.setattr(mjs_win.subprocess, "check_output", check_output)
    return state


def test_fresh_job_prints_no_reuse_message(fake_mjs, capsys):
    assert mjs_win.step("t", r"C:\MML1\mml-test", ["echo hi"])[0] == 0
    assert "reused MJS job" not in capsys.readouterr().err


def test_old_job_for_a_repeated_key_prints_reuse_message(fake_mjs, capsys):
    fake_mjs["submitted"] = time.time() - 3600  # MJS hands back a job from an hour ago
    assert mjs_win.step("t", r"C:\MML1\mml-test", ["echo hi"])[0] == 0
    assert "reused MJS job job-0001 (pass --rerun for a fresh run)" in capsys.readouterr().err


def test_rerun_never_prints_reuse_message(fake_mjs, capsys):
    fake_mjs["submitted"] = time.time() - 3600
    mjs_win.step("t", r"C:\MML1\mml-test", ["echo hi"], rerun=True)
    assert "reused MJS job" not in capsys.readouterr().err


def test_prune_removes_only_old_digest_folders(tmp_path):
    now = time.time()
    old, fresh = tmp_path / DIGEST, tmp_path / ("cd" * 32)
    other, link = tmp_path / "notes", tmp_path / ("ef" * 32)
    for path in (old, fresh, other):
        path.mkdir()
        (path / "win-step.cmd").write_text("@echo off\r\n")
    link.symlink_to(other)
    stale = now - mjs_win.SCRIPT_KEEP_S - 60
    for path in (old, other):
        os.utime(path, (stale, stale))
    os.utime(link, (stale, stale), follow_symlinks=False)
    assert mjs_win.prune_scripts(tmp_path, mjs_win.SCRIPT_KEEP_S, now) == [DIGEST]
    assert not old.exists() and fresh.is_dir() and other.is_dir() and link.is_symlink()


def test_step_prunes_before_submitting_and_keeps_its_own_folder(fake_mjs, tmp_path):
    scratch = tmp_path / "scratch/winmjs1"
    (scratch / DIGEST).mkdir(parents=True)
    stale = time.time() - mjs_win.SCRIPT_KEEP_S - 60
    os.utime(scratch / DIGEST, (stale, stale))
    mjs_win.step("t", r"C:\MML1\mml-test", ["echo hi"])
    left = [p.name for p in scratch.iterdir()]
    assert DIGEST not in left and len(left) == 1  # the step's own fresh folder
