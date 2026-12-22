#!/usr/bin/env python3
"""Print an MJS job's log without ssh, for a pane whose sandbox cannot run `mjs logs` (m7-mirrorpush1 item 5).

    mjslog.py JOB_ID [--tail N]

In the Codex sandbox `mjs logs ID` of a farm job fails with `Bad owner or permissions on
/etc/ssh/ssh_config.d/20-systemd-ssh-proxy.conf` (the sandbox shows root's files as another owner's, and the client reaches a
farm job's log over ssh). MJS also keeps every job's log on the share: `/mjs/jobs/<ID>/out.log`, complete once the job has
ended (`/mjs/jobs/<ID>/exit` then holds its exit code; checked byte for byte against `mjs logs` on 261221-205740-8a7d7d, a
farm job). This reader prints that file. Reading only: no ssh, no change to any system file, no MJS call for an ended job.

Closed lists:
- JOB_ID forms accepted: an MJS job id `YYMMDD-HHMMSS-xxxxxx` (six lower-case hex digits). Anything else: exit 2.
- job states: ENDED (the `exit` file holds an integer and `out.log` is a file): the share's log, then on stderr
  `mjslog: JOB ended, exit N (source: PATH)`. NOT ENDED or NO FOLDER (no `exit` file, or no job folder on this host): the
  client, `mjs logs JOB`, with its own exit status; when that fails, `mjslog: MJS GAP: ...` and exit 2. BROKEN (an `exit` file
  that holds no integer, or an ended job with no `out.log`): `mjslog: MJS GAP: ...` and exit 2, never an empty log.
Exit: 0 the whole log was printed; 2 a gap (nothing to rely on). The job's own exit code is on the stderr line, not this
tool's status.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys

JOBS = Path(os.environ.get("MJS_JOBS_DIR") or "/mjs/jobs")
JOB_ID = re.compile(r"\d{6}-\d{6}-[0-9a-f]{6}")


def gap(text):
    print(f"mjslog: MJS GAP: {text}", file=sys.stderr)
    return 2


def read(job, jobs=None):
    """(state, text or None, detail): state is `ended`, `live` (ask the client) or `broken`."""
    folder = (jobs or JOBS) / job
    marker, log = folder / "exit", folder / "out.log"
    if not marker.is_file():
        return "live", None, "no exit file" if folder.is_dir() else "no job folder on this host"
    try:
        code = int(marker.read_text().strip())
    except (OSError, ValueError):
        return "broken", None, f"{marker} holds no exit code"
    try:
        return "ended", log.read_text(errors="replace"), f"exit {code} (source: {log})"
    except OSError as error:
        return "broken", None, f"the job ended (exit {code}) and its log cannot be read: {error}"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("job")
    ap.add_argument("--tail", type=int, metavar="N", help="print only the last N lines")
    a = ap.parse_args(argv)
    if not JOB_ID.fullmatch(a.job):
        return gap(f"{a.job!r} is not an MJS job id (YYMMDD-HHMMSS-xxxxxx)")
    if a.tail is not None and a.tail < 1:
        return gap("--tail needs a positive line count")
    state, text, detail = read(a.job)
    if state == "broken":
        return gap(detail)
    if state == "live":
        try:
            r = subprocess.run(["mjs", "logs", a.job], capture_output=True, text=True, stdin=subprocess.DEVNULL, timeout=300)
        except (OSError, subprocess.TimeoutExpired) as error:
            return gap(f"{detail} for {a.job}, and `mjs logs` could not run: {error}")
        if r.returncode:
            last = (r.stderr.strip() or "no output").splitlines()[-1][:200]
            return gap(f"{detail} for {a.job}, and `mjs logs` failed (exit {r.returncode}): {last}")
        text, detail = r.stdout, "not ended on the share (source: mjs logs)"
    lines = text.splitlines(keepends=True)
    sys.stdout.write("".join(lines[-a.tail:] if a.tail else lines))
    sys.stdout.flush()
    print(f"mjslog: {a.job} {'ended, ' if state == 'ended' else ''}{detail}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
