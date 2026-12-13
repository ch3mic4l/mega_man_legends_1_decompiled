"""tools/pc/win/mjs_win.py: the reused-key message and the script-folder prune (carried row 214 #1/#2).

Synthetic only: subprocess is faked, no MJS job or Windows host is used."""
import json
import os
import shutil
import sys
import threading
import time
import types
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
    left = [p.name for p in scratch.iterdir() if p.name != ".lock"]
    assert DIGEST not in left and len(left) == 1  # the step's own fresh folder


def test_prune_skips_a_folder_another_pruner_removes_mid_inspection(tmp_path, monkeypatch):
    """toolcarry4 review #1: the folder vanishes between is_dir() and stat(); BASE raised FileNotFoundError."""
    stale = time.time() - mjs_win.SCRIPT_KEEP_S - 60
    gone, kept = tmp_path / DIGEST, tmp_path / ("cd" * 32)
    for path in (gone, kept):
        path.mkdir()
        os.utime(path, (stale, stale))
    real_is_dir = type(tmp_path).is_dir

    def is_dir(self, *args, **kwargs):
        result = real_is_dir(self, *args, **kwargs)
        if self == gone and gone.exists():
            shutil.rmtree(gone)  # the other pruner deletes it right after our check
        return result

    monkeypatch.setattr(type(tmp_path), "is_dir", is_dir)
    assert mjs_win.prune_scripts(tmp_path, mjs_win.SCRIPT_KEEP_S) == ["cd" * 32]
    assert not gone.exists() and not kept.exists()


def test_step_prunes_publishes_and_submits_only_after_the_lock_is_released(fake_mjs, tmp_path, monkeypatch):
    """decompcarry2 review #1: a stale folder makes a prune outside the lock visible.

    The test holds script_lock while a second step() runs; an event fires when
    the worker calls flock(LOCK_EX), so the worker is known to be at the
    contested acquisition before anything is asserted (no sleeps or timed joins)."""
    scratch = tmp_path / "scratch/winmjs1"
    (scratch / DIGEST).mkdir(parents=True)
    stale = time.time() - mjs_win.SCRIPT_KEEP_S - 60
    os.utime(scratch / DIGEST, (stale, stale))
    order, reached, result = [], threading.Event(), {}
    real_flock, real_prune, real_run = mjs_win.fcntl.flock, mjs_win.prune_scripts, mjs_win.subprocess.run
    worker_ident = []

    def flock(fd, op):
        if op == mjs_win.fcntl.LOCK_EX and threading.get_ident() in worker_ident:
            reached.set()  # the worker is about to block on the held lock
        return real_flock(fd, op)

    def prune(*args, **kwargs):
        order.append("prune")
        return real_prune(*args, **kwargs)

    def run(argv, **kwargs):
        if argv[:2] == ["mjs", "run"]:
            order.append("submit")
        return real_run(argv, **kwargs)

    monkeypatch.setattr(mjs_win, "fcntl", types.SimpleNamespace(
        flock=flock, LOCK_EX=mjs_win.fcntl.LOCK_EX, LOCK_UN=mjs_win.fcntl.LOCK_UN))
    monkeypatch.setattr(mjs_win, "prune_scripts", prune)
    monkeypatch.setattr(mjs_win.subprocess, "run", run)

    def work():
        worker_ident.append(threading.get_ident())
        result["code"] = mjs_win.step("t", r"C:\MML1\mml-test", ["echo hi"])[0]

    worker = threading.Thread(target=work)
    with mjs_win.script_lock(scratch):
        worker.start()
        assert reached.wait(30), "the worker never reached the script lock"
        assert (scratch / DIGEST).is_dir(), "pruned outside the lock"
        assert order == [] and not fake_mjs["argv"]  # no prune, no submit yet
        assert sorted(p.name for p in scratch.iterdir()) == sorted([".lock", DIGEST])  # nothing published
        order.append("release")  # still inside the lock: recorded before any unlock
    worker.join()
    assert result == {"code": 0}
    assert order == ["release", "prune", "submit"]
    left = [p.name for p in scratch.iterdir() if p.name != ".lock"]
    assert DIGEST not in left and len(left) == 1  # stale folder pruned; the step's own folder published


def test_script_exists_when_mjs_takes_it(fake_mjs, monkeypatch):
    """The script MJS is handed at submit time is present (the lock covers prune, publish and submit)."""
    run = mjs_win.subprocess.run

    def checked(argv, **kwargs):
        if argv[:2] == ["mjs", "run"]:
            script = Path(argv[argv.index("--input") + 1])  # MML's default --priority now sits before `--` (m7-mjsdefprio1)
            assert script.name == "win-step.cmd" and script.is_file()
        return run(argv, **kwargs)

    monkeypatch.setattr(mjs_win.subprocess, "run", checked)
    assert mjs_win.step("t", r"C:\MML1\mml-test", ["echo hi"])[0] == 0


@pytest.mark.parametrize('home_only', [False, True])
def test_disc_requirement_is_explicit_in_submit_list(fake_mjs, home_only):
    # No new input: a gameplay step can use a disc staged by an earlier job.
    assert mjs_win.step('disc-control', r'C:\MML1\mml-test', ['echo synthetic'], home_only=home_only)[0] == 0
    submit = next(args for args in fake_mjs['argv'] if args[:2] == ['mjs', 'run'])
    assert submit.count('--home-only') == int(home_only)
    assert submit[submit.index('--os') + 1] == 'windows'
    assert '--portable' not in submit


def test_home_requirement_changes_key(fake_mjs):
    for home_only in (False, True):
        mjs_win.step('key-control', r'C:\MML1\mml-test', ['echo synthetic'], home_only=home_only)
    submits = [args for args in fake_mjs['argv'] if args[:2] == ['mjs', 'run']]
    assert submits[0][submits[0].index('--key') + 1] != submits[1][submits[1].index('--key') + 1]
