#!/usr/bin/env python3
"""Is this host inside its local window, when a function-test suite may run here (docs/commands.md; docs/lane-rules.md, "Farm first")?

  .venv/bin/python tools/local_window.py [--now ISO]

The window (user 2026-11-01, host local time): every day 23:00-24:00, Monday-Friday mornings 00:00-06:00, Saturday-Sunday mornings 00:00-07:00 (a
morning goes by its own weekday: Saturday 00:00-07:00 is a weekend morning, Monday 06:30 is outside). Outside it a suite never runs here, whatever the
farm does; inside it a caller still needs its own reason (functest_farm.py: the farm wait over 2 hours, or the farm unreachable).

Exit 0 inside, 1 outside, 2 a bad --now. stdout: one short reason, e.g. `inside the local window (Mon 23:10, every day 23:00-24:00)` or
`outside the local window (Sun 21:04; next opens 23:00)`. `--now` (or $LOCAL_WINDOW_NOW when --now is absent) is the test hook: an ISO time such as
2026-11-02T05:30; one with a UTC offset is converted to the host's local time first. Shell: `if .venv/bin/python tools/local_window.py >/dev/null; then ...`.
"""
import argparse
import datetime as dt
import os
import sys

EVENING = 23            # every day from 23:00
WEEKDAY_MORNING = 6     # Monday-Friday until 06:00
WEEKEND_MORNING = 7     # Saturday-Sunday until 07:00
DAYS = ("Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun")


def parse_now(text):
    """An ISO time -> a naive local datetime. Raises ValueError."""
    t = dt.datetime.fromisoformat(text)
    if t.tzinfo is not None:
        t = t.astimezone().replace(tzinfo=None)
    return t


def in_window(now=None):
    """-> (inside, reason). `now`: a naive local datetime (default: the host's clock)."""
    now = now or dt.datetime.now()
    day = DAYS[now.weekday()]
    stamp = f"{day} {now:%H:%M}"
    weekend = now.weekday() >= 5
    morning_end = WEEKEND_MORNING if weekend else WEEKDAY_MORNING
    if now.hour >= EVENING:
        return True, f"inside the local window ({stamp}, every day {EVENING}:00-24:00)"
    if now.hour < morning_end:
        kind = "Sat-Sun" if weekend else "Mon-Fri"
        return True, f"inside the local window ({stamp}, {kind} 00:00-{morning_end:02d}:00)"
    return False, f"outside the local window ({stamp}; next opens {EVENING}:00)"


def from_env_or(text):
    """The --now value, else $LOCAL_WINDOW_NOW, else None (the clock). Raises ValueError for a bad value."""
    text = text if text is not None else os.environ.get("LOCAL_WINDOW_NOW") or None
    return parse_now(text) if text else None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--now", default=None, metavar="ISO", help="the time to judge instead of the clock (default $LOCAL_WINDOW_NOW, else now)")
    a = ap.parse_args(argv)
    try:
        now = from_env_or(a.now)
    except ValueError as e:
        print(f"local_window: --now / LOCAL_WINDOW_NOW: {e}", file=sys.stderr)
        return 2
    inside, reason = in_window(now)
    print(reason)
    return 0 if inside else 1


if __name__ == "__main__":
    sys.exit(main())
