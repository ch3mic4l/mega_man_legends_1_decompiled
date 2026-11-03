"""tools/local_window.py: the local window (user 2026-11-01) in which a function-test suite may run on this host."""
import datetime as dt
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import local_window as lw  # noqa: E402


@pytest.mark.parametrize("now, inside, kind", [
    ("2026-11-02T05:30", True, "Mon-Fri 00:00-06:00"),      # Monday morning
    ("2026-11-02T05:59", True, "Mon-Fri 00:00-06:00"),
    ("2026-11-02T06:00", False, None),
    ("2026-11-02T06:30", False, None),                      # a weekday morning ends at 06:00
    ("2026-11-07T06:30", True, "Sat-Sun 00:00-07:00"),      # Saturday
    ("2026-11-08T06:59", True, "Sat-Sun 00:00-07:00"),      # Sunday
    ("2026-11-08T07:00", False, None),
    ("2026-11-01T21:00", False, None),                      # Sunday evening before 23:00
    ("2026-11-01T22:59", False, None),
    ("2026-11-01T23:00", True, "every day 23:00-24:00"),
    ("2026-11-06T23:59", True, "every day 23:00-24:00"),    # Friday night
    ("2026-11-04T12:00", False, None),
])
def test_the_window(now, inside, kind):
    got, reason = lw.in_window(lw.parse_now(now))
    assert got is inside
    assert reason.startswith("inside the local window (" if inside else "outside the local window (")
    if kind:
        assert reason.endswith(f", {kind})")
    else:
        assert reason.endswith("; next opens 23:00)")


def test_an_offset_is_converted_to_local_time():
    t = dt.datetime(2026, 11, 2, 5, 30).astimezone()            # this host's 05:30, written with its offset
    assert lw.parse_now(t.isoformat()) == dt.datetime(2026, 11, 2, 5, 30)


def run(*args, env=None):
    e = dict(os.environ)
    e.pop("LOCAL_WINDOW_NOW", None)
    e.update(env or {})
    return subprocess.run([sys.executable, str(ROOT / "tools/local_window.py"), *args], capture_output=True, text=True, env=e)


def test_the_command_exits_0_inside_1_outside_2_bad():
    p = run("--now", "2026-11-02T05:30")
    assert p.returncode == 0 and p.stdout == "inside the local window (Mon 05:30, Mon-Fri 00:00-06:00)\n"
    p = run("--now", "2026-11-01T21:00")
    assert p.returncode == 1 and p.stdout == "outside the local window (Sun 21:00; next opens 23:00)\n"
    p = run("--now", "yesterday")
    assert p.returncode == 2 and "local_window: --now / LOCAL_WINDOW_NOW:" in p.stderr and p.stdout == ""


def test_the_env_hook_and_now_overrides_it():
    assert run(env={"LOCAL_WINDOW_NOW": "2026-11-07T06:30"}).returncode == 0
    assert run("--now", "2026-11-04T12:00", env={"LOCAL_WINDOW_NOW": "2026-11-07T06:30"}).returncode == 1
    assert run().returncode in (0, 1)                             # the clock
