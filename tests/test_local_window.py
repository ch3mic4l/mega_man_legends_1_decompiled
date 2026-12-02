"""tools/local_window.py: the always-open local window (user 2026-12-01) in which a function-test suite may run on this host."""
import datetime as dt
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import local_window as lw  # noqa: E402


@pytest.mark.parametrize("weekday", range(7))
@pytest.mark.parametrize("hour", range(24))
def test_the_window_is_open_at_every_hour(weekday, hour):
    now = dt.datetime(2026, 11, 2) + dt.timedelta(days=weekday, hours=hour)
    inside, reason = lw.in_window(now)
    assert inside is True
    assert reason.startswith("inside the local window (")
    assert "any hour; user 2026-12-01 ruling" in reason


def test_an_offset_is_converted_to_local_time():
    t = dt.datetime(2026, 11, 2, 5, 30).astimezone()            # this host's 05:30, written with its offset
    assert lw.parse_now(t.isoformat()) == dt.datetime(2026, 11, 2, 5, 30)


def run(*args, env=None):
    e = dict(os.environ)
    e.pop("LOCAL_WINDOW_NOW", None)
    e.update(env or {})
    return subprocess.run([sys.executable, str(ROOT / "tools/local_window.py"), *args], capture_output=True, text=True, env=e)


def test_the_command_exits_0_at_any_hour_2_bad():
    for now in ("2026-11-02T05:30", "2026-11-01T21:00", "2026-12-01T10:00"):
        p = run("--now", now)
        assert p.returncode == 0 and "user 2026-12-01 ruling" in p.stdout
    p = run("--now", "yesterday")
    assert p.returncode == 2 and "local_window: --now / LOCAL_WINDOW_NOW:" in p.stderr and p.stdout == ""


def test_the_env_hook_and_now_overrides_it():
    assert run(env={"LOCAL_WINDOW_NOW": "2026-11-07T06:30"}).returncode == 0
    assert run("--now", "2026-11-04T12:00", env={"LOCAL_WINDOW_NOW": "2026-11-07T06:30"}).returncode == 0
    assert run().returncode == 0                             # the clock


def test_bad_env_is_rejected_and_now_can_override_it():
    assert run(env={"LOCAL_WINDOW_NOW": "bad"}).returncode == 2
    assert run("--now", "2026-12-01T10:00", env={"LOCAL_WINDOW_NOW": "bad"}).returncode == 0
