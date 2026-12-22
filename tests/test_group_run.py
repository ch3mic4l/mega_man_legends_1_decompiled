"""tools/pc/group_run.py and the two T6 runners that use it (tools/pc/card_image_check.py, the refused replay of tools/pc/libcard_check.py): the
program runs in a process group of its own, and the whole group is gone after a timeout, a normal exit and a terminating signal sent to the
wrapper, a descendant included (and a descendant that holds the output open does not make the wrapper wait). No game data. Run with `--basetemp`
outside the repository."""
import io
import os
import signal
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import card_image_check as ci  # noqa: E402
import group_run  # noqa: E402
import libcard_check as lc  # noqa: E402
from cd_check import SetupError  # noqa: E402


def alive(pid):
    try:
        with open(f"/proc/{pid}/stat") as f:
            return f.read().rsplit(")", 1)[1].split()[0] not in "ZX"
    except OSError:
        return False


def wait_dead(pid, limit=10.0):
    end = time.monotonic() + limit
    while time.monotonic() < end:
        if not alive(pid):
            return True
        time.sleep(0.05)
    return not alive(pid)


START = 5.0     # seconds a fake program has to start its descendant before the timeout under test stops it (0.5 s was too few on a busy machine)


def wait_file(path, limit=120.0):
    end = time.monotonic() + limit
    while time.monotonic() < end:
        if path.exists() and path.read_text().strip():
            return int(path.read_text().split()[0])
        time.sleep(0.02)
    raise AssertionError(f"{path} never appeared")


def fake_program(tmp_path, pidfile, leader="sleep 120", body=""):
    """A program that starts a descendant (its pid in `pidfile`), holds the output open in it, then runs `leader` (a foreground command)."""
    p = tmp_path / "fake.sh"
    p.write_text(f"#!/bin/sh\n{body}\nsleep 120 &\necho $! > {pidfile}\n{leader}\n")
    p.chmod(0o755)
    return p


@pytest.fixture
def cleanup():
    pids = []
    yield pids
    for pid in pids:
        try:
            os.kill(pid, signal.SIGKILL)
        except OSError:
            pass


def test_a_normal_exit_returns_the_output_and_stops_a_leftover_descendant(tmp_path, cleanup):
    pidfile = tmp_path / "pid"
    prog = fake_program(tmp_path, pidfile, leader="echo out; echo err >&2; exit 3")
    t0 = time.monotonic()
    r = group_run.run_captured([prog], 30)
    pid = wait_file(pidfile)
    cleanup.append(pid)
    assert (r.returncode, r.stdout.strip(), r.stderr.strip(), r.timed_out) == (3, "out", "err", False)
    assert time.monotonic() - t0 < 100                  # the descendant holds stdout open: a pipe-based wrapper would have waited for it
    assert wait_dead(pid)


def test_a_timeout_stops_the_whole_group_descendant_included(tmp_path, cleanup):
    pidfile = tmp_path / "pid"
    prog = fake_program(tmp_path, pidfile)
    r = group_run.run_captured([prog], START)
    pid = wait_file(pidfile)
    cleanup.append(pid)
    assert r.timed_out and r.returncode is None
    assert wait_dead(pid)


def test_a_program_that_ignores_sigterm_is_killed_after_the_grace(tmp_path, cleanup):
    pidfile = tmp_path / "pid"
    prog = fake_program(tmp_path, pidfile, body="trap '' TERM", leader="sleep 120")
    t0 = time.monotonic()
    r = group_run.run_captured([prog], START, grace=0.5)
    pid = wait_file(pidfile)
    cleanup.append(pid)
    assert r.timed_out and wait_dead(pid) and time.monotonic() - t0 < 100


def test_card_image_run_program_times_out_with_a_setup_error_and_no_survivor(tmp_path, cleanup):
    pidfile = tmp_path / "pid"
    prog = fake_program(tmp_path, pidfile)
    log = io.StringIO()
    with pytest.raises(SetupError, match="timed out"):
        ci.run_program(prog, ["read"], log, "a run", timeout=START)
    pid = wait_file(pidfile)
    cleanup.append(pid)
    assert wait_dead(pid)


def test_the_refused_replay_times_out_with_a_setup_error_and_no_survivor(tmp_path, cleanup):
    pidfile = tmp_path / "pid"
    prog = fake_program(tmp_path, pidfile)
    log = io.StringIO()
    with pytest.raises(SetupError, match="timed out"):
        lc.run_refused(prog, tmp_path / "in", tmp_path / "out", log, "message", timeout=0.5)
    pid = wait_file(pidfile)
    cleanup.append(pid)
    assert wait_dead(pid)


WRAPPER = """
import sys
sys.path.insert(0, {tools!r}); sys.path.insert(0, {pc!r})
import io
import {module} as m
def check(args):
    return {call}
m.check = check
sys.exit(m.main([]))
"""


@pytest.mark.parametrize("sig", [signal.SIGTERM, signal.SIGHUP, signal.SIGINT])
@pytest.mark.parametrize("module, call", [
    ("card_image_check", "m.run_program({prog!r}, ['read'], io.StringIO(), 'a run', timeout=120)"),
    ("libcard_check", "m.run_refused({prog!r}, 'in', 'out', io.StringIO(), 'message', timeout=120)"),
])
def test_a_terminating_signal_to_the_wrapper_stops_the_program_and_its_descendant(tmp_path, cleanup, module, call, sig):
    pidfile = tmp_path / "pid"
    prog = fake_program(tmp_path, pidfile)
    src = WRAPPER.format(tools=str(ROOT / "tools"), pc=str(ROOT / "tools" / "pc"), module=module, call=call.format(prog=str(prog)))
    w = subprocess.Popen([sys.executable, "-c", src], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, cwd=ROOT)
    try:
        pid = wait_file(pidfile)
        cleanup.append(pid)
        assert alive(pid)
        w.send_signal(sig)
        out, err = w.communicate(timeout=30)
    finally:
        if w.poll() is None:
            w.kill()
    assert w.returncode == 128 + sig, (out, err)
    assert "stopped by signal" in out
    assert wait_dead(pid)
