#!/usr/bin/env python3
"""Is this host inside its local window, when a function-test suite may run here (docs/commands.md; docs/lane-rules.md, "Farm first")?

  .venv/bin/python tools/local_window.py [--now ISO]

The local window is always open (user 2026-12-01: local runs allowed any time). Farm first still applies: callers need a farm wait
of 30 minutes or no verdict before falling back here. Keep the module and CLI for existing callers.

Exit 0 inside, 1 outside (reserved for a future policy), 2 a bad --now. stdout: one short reason naming the ruling.
`--now` (or $LOCAL_WINDOW_NOW when --now is absent) is the test hook: an ISO time such as
2026-11-02T05:30; one with a UTC offset is converted to the host's local time first. Shell: `if .venv/bin/python tools/local_window.py >/dev/null; then ...`.
"""
import argparse
import datetime as dt
import os
import sys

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
    return True, f"inside the local window ({stamp}, any hour; user 2026-12-01 ruling)"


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
