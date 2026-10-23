#!/usr/bin/env python3
"""Status lines for Servbot's web view (config/servbot.yaml `web.status`): one line on stdout, read-only, nothing here changes state.

  tools/servbot_status.py swarm    the Haiku swarm daemon's log (.team/swarm/daemon.log): running or not, OKs and rejects today, the last line
  tools/servbot_status.py runner   busy or free of the default runner host (config/runners.yaml): a read-only `ps` over ssh for ci_local.sh
Exit: 0 a line was printed, 1 the source could not be read (no line)."""
import re
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def swarm_summary(log):
    """OKs and rejects since local midnight (the lines carry HH:MM:SS only: going backwards, the clock wrapping ends the day), whether the last
    start/stop line says running, and the last line. The counters stop at the date boundary; the search for the latest daemon start/stop line does
    not (a daemon started yesterday and still running has its start line before midnight)."""
    log = Path(log)
    try:
        st = log.stat()
        lines = log.read_text(errors="replace").splitlines()
    except OSError:
        return None
    ok = rej = 0
    running = None
    last = None
    prev = None
    counting = datetime.fromtimestamp(st.st_mtime).date() == datetime.now().date()
    for l in reversed(lines):
        m = re.match(r"^(\d\d):(\d\d):(\d\d) (\S+)", l)
        if not m:
            continue
        t = int(m.group(1)) * 3600 + int(m.group(2)) * 60 + int(m.group(3))
        if last is None:
            last = l[:120]
        if running is None and m.group(4) == "daemon":
            running = "daemon stop" not in l
        if prev is not None and t > prev:
            counting = False  # the previous day: no more counting, but the daemon marker may still be further back
        prev = t
        if counting:
            if m.group(4) == "OK":
                ok += 1
            elif m.group(4) == "REJECT":
                rej += 1
        if not counting and running is not None:
            break
    fresh = (time.time() - st.st_mtime) < 3 * 3600
    return {"running": bool(running) and fresh, "ok_today": ok, "reject_today": rej, "last": last}


def swarm_line(log):
    s = swarm_summary(log)
    if s is None:
        return "no daemon log"
    return f"{'running' if s['running'] else 'idle'}: OK {s['ok_today']}, rejected {s['reject_today']} today" + (f" . {s['last']}" if s["last"] else "")


def runner_line(ssh="ssh"):
    p = subprocess.run([sys.executable, str(ROOT / "tools/runner_hosts.py")], capture_output=True, text=True, timeout=20, cwd=ROOT)
    if p.returncode != 0 or not p.stdout.strip():
        raise RuntimeError("no runner host configured")
    name, address, user = p.stdout.strip().split("\t")[:3]
    ps = subprocess.run([ssh, "-o", "BatchMode=yes", "-o", "ConnectTimeout=10", f"{user}@{address}", "ps -eo args="], capture_output=True, text=True,
                        timeout=40, stdin=subprocess.DEVNULL)
    if ps.returncode != 0:
        raise RuntimeError(f"ssh exit {ps.returncode}")
    return f"{name} " + ("busy" if any("ci_local.sh" in l for l in ps.stdout.splitlines()) else "free")


def main(argv):
    if len(argv) != 2 or argv[1] not in ("swarm", "runner"):
        print(__doc__, file=sys.stderr)
        return 1
    try:
        print(swarm_line(ROOT / ".team" / "swarm" / "daemon.log") if argv[1] == "swarm" else runner_line())
    except (RuntimeError, OSError, subprocess.TimeoutExpired) as e:
        print(f"servbot_status: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
