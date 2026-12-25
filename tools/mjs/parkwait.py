#!/usr/bin/env python3
"""Wait on one or more MJS jobs and wake at the FIRST failed, cancelled, or lost job.

Replaces mjswake.py for parked Servbot tasks so a task waiting on several MJS jobs
learns of a failure within one poll interval instead of waiting for the slowest job
to finish. Still-running jobs are left running (never cancelled).

Usage:
    python3 tools/mjs/parkwait.py MJS_ID [MJS_ID ...]

Behavior:
  * Queries all jobs together via `mjs ls -a --json` at most once per `--interval`
    (default 60 s) and waits between polls with `mjs wait MJS_ID... --json --timeout N`.
    Never issues per-job status queries and never cancels running jobs.
  * Exits 0 when every watched job has ended in state `done` with `exit == 0`.
  * Exits 1 immediately when any watched job has ended in `failed`, `cancelled`,
    or `lost` (or `done` with non-zero exit), printing the failed job(s), exit
    status, reason, last `--log-lines` (default 15) lines of its log, and the jobs
    that are still active.
  * Transient query failures (e.g. during an MJS restart) are logged and retried
    up to `--max-fails` consecutive failures (default 10), then fail closed (exit 1).
  * Unknown job/group IDs, unknown job states, duplicate IDs, malformed JSON, or
    deadline expiry fail closed with a `parkwait: GAP:` line and exit 1.
  * Usage errors exit 2.
"""

import argparse
import json
import os
import re
import subprocess
import sys
import time

ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{3,63}$")

# Closed set of MJS job states (from mjs/db.py: ACTIVE, TERMINAL, plus 'queued').
ACTIVE_STATES = frozenset({"queued", "starting", "running"})
DONE_STATE = "done"
FAIL_STATES = frozenset({"failed", "cancelled", "lost"})
KNOWN_STATES = ACTIVE_STATES | {DONE_STATE} | FAIL_STATES


def _env_float(name, default):
    raw = os.environ.get(name)
    if raw is None or raw == "":
        return default
    try:
        return float(raw)
    except ValueError:
        return default


def _env_int(name, default):
    raw = os.environ.get(name)
    if raw is None or raw == "":
        return default
    try:
        return int(raw)
    except ValueError:
        return default


def _log(msg):
    print(f"parkwait: {msg}", flush=True)


def _format_timeout_arg(secs):
    if secs >= 1.0:
        return str(int(secs))
    return f"{max(0.01, secs):.3f}"


def _run_mjs(mjs_bin, args, timeout):
    """Run one mjs subprocess. Returns (rc, stdout, stderr, err_detail)."""
    cmd = [mjs_bin, *args]
    try:
        proc = subprocess.run(
            cmd,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=timeout,
        )
        return proc.returncode, proc.stdout, proc.stderr, None
    except subprocess.TimeoutExpired:
        return None, "", "", f"timed out after {timeout:.1f}s"
    except OSError as exc:
        return None, "", "", f"cannot run {mjs_bin}: {exc}"


def query_all_jobs(mjs_bin, cmd_timeout):
    """Run `mjs ls -a --json` once for all jobs.

    Returns (records, err_msg): records is a list[dict] on success, or None with
    a diagnostic string on any subprocess or JSON/schema error.
    """
    rc, stdout, stderr, err = _run_mjs(mjs_bin, ["ls", "-a", "--json"], cmd_timeout)
    if err is not None:
        return None, f"mjs ls -a --json failed: {err}"
    if rc != 0:
        detail = (stderr.strip() or stdout.strip())[-300:]
        return None, f"mjs ls -a --json exited {rc}" + (f": {detail}" if detail else "")
    try:
        data = json.loads(stdout)
    except ValueError as exc:
        return None, f"mjs ls -a --json returned invalid JSON: {exc}"
    if not isinstance(data, list):
        return None, f"mjs ls -a --json returned {type(data).__name__}, expected list"
    for idx, item in enumerate(data):
        if not isinstance(item, dict):
            return None, f"mjs ls -a --json entry {idx} is {type(item).__name__}, expected dict"
        jid = item.get("id")
        state = item.get("state")
        if not isinstance(jid, str) or not jid:
            return None, f"mjs ls -a --json entry {idx} missing string 'id'"
        if not isinstance(state, str) or not state:
            return None, f"mjs ls -a --json entry {jid!r} missing string 'state'"
    return data, None


def select_watched_jobs(records, req_ids):
    """Select exact matching job records for req_ids (by exact id or exact group).

    Returns (matched_jobs, missing_ids, gap_error).
    """
    by_id = {}
    by_group = {}
    for rec in records:
        jid = rec["id"]
        if jid in by_id:
            return None, [], f"duplicate job id in mjs ls output: {jid}"
        by_id[jid] = rec
        grp = rec.get("group")
        if isinstance(grp, str) and grp:
            by_group.setdefault(grp, []).append(rec)

    matched = []
    seen = set()
    missing = []
    for rid in req_ids:
        if rid in by_id:
            if rid not in seen:
                matched.append(by_id[rid])
                seen.add(rid)
        elif rid in by_group:
            for rec in by_group[rid]:
                if rec["id"] not in seen:
                    matched.append(rec)
                    seen.add(rec["id"])
        else:
            missing.append(rid)
    return matched, missing, None


def classify_jobs(jobs):
    """Classify job records into (done_jobs, failed_jobs, active_jobs, unknown_jobs).

    `done` requires `exit == 0`; `done` with any other exit value is classified as failed.
    """
    done_jobs = []
    failed_jobs = []
    active_jobs = []
    unknown_jobs = []
    for job in jobs:
        state = job.get("state")
        if state not in KNOWN_STATES:
            unknown_jobs.append(job)
        elif state in FAIL_STATES:
            failed_jobs.append(job)
        elif state == DONE_STATE:
            if job.get("exit") == 0:
                done_jobs.append(job)
            else:
                failed_jobs.append(job)
        else:
            active_jobs.append(job)
    return done_jobs, failed_jobs, active_jobs, unknown_jobs


def fetch_log_tail(mjs_bin, job_id, log_lines, cmd_timeout):
    """Fetch the last `log_lines` lines of `mjs logs <job_id>`.

    Returns (lines_list, gap_error). Never silently hides a failing `mjs logs` call.
    """
    rc, stdout, stderr, err = _run_mjs(mjs_bin, ["logs", job_id], cmd_timeout)
    if err is not None:
        return None, f"mjs logs {job_id} failed: {err}"
    if rc != 0:
        detail = (stderr.strip() or stdout.strip())[-300:]
        return None, f"mjs logs {job_id} exited {rc}" + (f": {detail}" if detail else "")
    lines = stdout.splitlines()
    return lines[-log_lines:], None


def report_failure(mjs_bin, failed_jobs, active_jobs, done_jobs, log_lines, cmd_timeout):
    """Print failure details, last log lines, and still-active jobs."""
    for job in failed_jobs:
        jid = job["id"]
        state = job.get("state")
        exit_code = job.get("exit")
        reason = " ".join(str(job.get("reason") or "").split())
        exit_str = "none" if exit_code is None else str(exit_code)
        _log(
            f"FAILED {jid} state={state} exit={exit_str}"
            + (f" reason={reason}" if reason else "")
        )
        tail, log_err = fetch_log_tail(mjs_bin, jid, log_lines, cmd_timeout)
        if log_err is not None:
            _log(f"GAP: {log_err}")
        elif not tail:
            _log(f"--- last {log_lines} lines of {jid} log (empty) ---")
        else:
            _log(f"--- last {len(tail)} lines of {jid} log ---")
            for line in tail:
                print(line, flush=True)
            _log(f"--- end of {jid} log ---")

    if active_jobs:
        active_desc = ", ".join(f"{j['id']} ({j['state']})" for j in active_jobs)
        _log(f"still active (left running, not cancelled): {active_desc}")
    else:
        _log("still active: none")

    if done_jobs:
        done_desc = ", ".join(j["id"] for j in done_jobs)
        _log(f"already done: {done_desc}")


def wait_round(mjs_bin, req_ids, wait_secs, cmd_timeout):
    """Run one `mjs wait ID... --json --timeout S` round.

    Returns (kind, payload, detail) where kind is one of:
      'done'    - exit 0 with valid JSON jobs list
      'failed'  - exit 1 with valid JSON jobs list
      'timeout' - exit 124 with valid JSON {"timeout": true}
      'unknown' - exit 2 (mjs does not know an id)
      'error'   - transient transport/process/JSON error
    """
    arg_secs = _format_timeout_arg(wait_secs)
    rc, stdout, stderr, err = _run_mjs(
        mjs_bin,
        ["wait", *req_ids, "--json", "--timeout", arg_secs],
        wait_secs + cmd_timeout,
    )
    if err is not None:
        return "error", None, f"mjs wait failed: {err}"
    if rc == 2:
        detail = (stderr.strip() or stdout.strip())[-300:]
        return "unknown", None, f"mjs wait exited 2 (unknown id)" + (f": {detail}" if detail else "")

    try:
        doc = json.loads(stdout)
    except ValueError:
        detail = (stderr.strip() or stdout.strip())[-300:]
        return "error", None, f"mjs wait exited {rc} with invalid JSON" + (f": {detail}" if detail else "")

    if not isinstance(doc, dict):
        return "error", None, f"mjs wait exited {rc} with {type(doc).__name__}, expected object"

    if rc == 124:
        if doc.get("timeout") is not True:
            return "error", None, "mjs wait exited 124 without timeout=true"
        return "timeout", None, ""

    if rc in (0, 1):
        jobs = doc.get("jobs")
        if doc.get("timeout") is not False or not isinstance(jobs, list) or not jobs:
            return "error", None, f"mjs wait exited {rc} without a non-empty jobs list"
        for idx, item in enumerate(jobs):
            if not isinstance(item, dict) or not isinstance(item.get("id"), str) or not isinstance(item.get("state"), str):
                return "error", None, f"mjs wait exited {rc} with malformed job entry {idx}"
        return ("done" if rc == 0 else "failed"), jobs, ""

    detail = (stderr.strip() or stdout.strip())[-300:]
    return "error", None, f"mjs wait exited {rc}" + (f": {detail}" if detail else "")


def watch(
    req_ids,
    *,
    mjs_bin="mjs",
    interval=60.0,
    timeout_hours=24.0,
    retry_secs=30.0,
    max_fails=10,
    log_lines=15,
    cmd_timeout=60.0,
    monotonic=time.monotonic,
    sleep=time.sleep,
):
    """Watch req_ids until all are done (0) or the first fails / GAP occurs (1)."""
    deadline = monotonic() + timeout_hours * 3600.0
    fails = 0
    known_job_ids = None
    last_ls_at = None

    while True:
        now = monotonic()
        if last_ls_at is not None:
            elapsed = now - last_ls_at
            if elapsed < interval:
                remain_before_deadline = deadline - now
                if remain_before_deadline <= 0:
                    _log("GAP: deadline passed while waiting for next status poll")
                    return 1
                sleep(min(interval - elapsed, remain_before_deadline))
                now = monotonic()

        if now >= deadline:
            _log(f"GAP: deadline passed; watched ids: {', '.join(req_ids)}")
            return 1

        last_ls_at = now
        records, ls_err = query_all_jobs(mjs_bin, cmd_timeout)
        if ls_err is not None:
            fails += 1
            _log(f"query failed ({fails}/{max_fails}): {ls_err}; continuing")
            if fails >= max_fails:
                _log(f"GAP: mjs not working after {fails} consecutive query failure(s)")
                return 1
            left = deadline - monotonic()
            if left <= 0:
                _log("GAP: deadline passed during query retry")
                return 1
            if retry_secs > 0:
                sleep(min(retry_secs, left))
            continue

        fails = 0
        matched, missing, sel_err = select_watched_jobs(records, req_ids)
        if sel_err is not None:
            _log(f"GAP: {sel_err}")
            return 1
        if missing:
            _log(f"GAP: unknown job or group id(s): {', '.join(missing)}")
            return 1

        known_job_ids = {j["id"] for j in matched}
        done_jobs, failed_jobs, active_jobs, unknown_jobs = classify_jobs(matched)

        if unknown_jobs:
            bad = ", ".join(f"{j['id']}={j.get('state')!r}" for j in unknown_jobs)
            _log(f"GAP: unknown MJS job state(s): {bad}")
            return 1

        if failed_jobs:
            report_failure(mjs_bin, failed_jobs, active_jobs, done_jobs, log_lines, cmd_timeout)
            return 1

        if not active_jobs:
            _log(f"DONE: all {len(done_jobs)} job(s) done with exit 0: {', '.join(j['id'] for j in done_jobs)}")
            return 0

        left = deadline - monotonic()
        if left <= 0:
            active_desc = ", ".join(f"{j['id']} ({j['state']})" for j in active_jobs)
            _log(f"GAP: deadline passed; still active: {active_desc}")
            return 1

        wait_secs = min(interval, left)
        kind, wait_jobs, detail = wait_round(mjs_bin, req_ids, wait_secs, cmd_timeout)

        if kind == "unknown":
            _log(f"GAP: {detail}")
            return 1

        if kind == "error":
            fails += 1
            _log(f"wait failed ({fails}/{max_fails}): {detail}; continuing")
            if fails >= max_fails:
                _log(f"GAP: mjs not working after {fails} consecutive query failure(s)")
                return 1
            left = deadline - monotonic()
            if left <= 0:
                _log("GAP: deadline passed during wait retry")
                return 1
            if retry_secs > 0:
                sleep(min(retry_secs, left))
            continue

        fails = 0
        if kind == "timeout":
            continue

        # kind is 'done' or 'failed': verify every returned job against our closed state list.
        w_done, w_failed, w_active, w_unknown = classify_jobs(wait_jobs)
        if w_unknown:
            bad = ", ".join(f"{j['id']}={j.get('state')!r}" for j in w_unknown)
            _log(f"GAP: mjs wait returned unknown job state(s): {bad}")
            return 1

        if kind == "done":
            returned_ids = {j["id"] for j in wait_jobs}
            if w_failed:
                report_failure(mjs_bin, w_failed, w_active, w_done, log_lines, cmd_timeout)
                return 1
            if w_active or (known_job_ids is not None and not known_job_ids.issubset(returned_ids)):
                _log("GAP: mjs wait exited 0 without all watched jobs done")
                return 1
            _log(f"DONE: all {len(w_done)} job(s) done with exit 0: {', '.join(j['id'] for j in w_done)}")
            return 0

        # kind == "failed"
        if not w_failed:
            _log("GAP: mjs wait exited 1 without a failed job in JSON")
            return 1
        report_failure(mjs_bin, w_failed, w_active, w_done, log_lines, cmd_timeout)
        return 1


def build_parser():
    ap = argparse.ArgumentParser(
        description="Wait on MJS jobs and exit 1 at the first failed/cancelled/lost job (exit 0 when all are done)."
    )
    ap.add_argument("ids", nargs="+", metavar="MJS_ID", help="MJS job or map group IDs to watch")
    ap.add_argument(
        "--interval",
        type=float,
        default=_env_float("PARKWAIT_INTERVAL", 60.0),
        help="seconds between status queries (default 60)",
    )
    ap.add_argument(
        "--timeout",
        type=float,
        default=_env_float("PARKWAIT_TIMEOUT", 24.0),
        help="hours to wait before failing closed (default 24)",
    )
    ap.add_argument(
        "--retry-secs",
        type=float,
        default=_env_float("PARKWAIT_RETRY_SECS", 30.0),
        help="seconds to pause after a transient query failure (default 30)",
    )
    ap.add_argument(
        "--max-fails",
        type=int,
        default=_env_int("PARKWAIT_MAX_FAILS", 10),
        help="consecutive query failures before exiting 1 (default 10)",
    )
    ap.add_argument(
        "--log-lines",
        type=int,
        default=15,
        help="tail lines of a failed job's log to print (default 15)",
    )
    ap.add_argument(
        "--cmd-timeout",
        type=float,
        default=_env_float("PARKWAIT_CMD_TIMEOUT", 60.0),
        help="per-command timeout in seconds for mjs ls / mjs logs (default 60)",
    )
    ap.add_argument(
        "--mjs",
        default=os.environ.get("PARKWAIT_MJS", "mjs"),
        help="path to mjs executable (default: mjs on PATH)",
    )
    return ap


def main(argv=None):
    ap = build_parser()
    args = ap.parse_args(argv)

    seen = set()
    req_ids = []
    bad = []
    for raw in args.ids:
        if not ID_RE.match(raw):
            bad.append(raw)
        elif raw not in seen:
            seen.add(raw)
            req_ids.append(raw)

    if bad:
        print(f"parkwait: invalid MJS id(s): {', '.join(bad)}", file=sys.stderr)
        return 2
    if args.interval <= 0 or args.timeout <= 0 or args.retry_secs < 0 or args.max_fails < 1 or args.log_lines < 1 or args.cmd_timeout <= 0:
        print("parkwait: invalid numeric option", file=sys.stderr)
        return 2

    return watch(
        req_ids,
        mjs_bin=args.mjs,
        interval=args.interval,
        timeout_hours=args.timeout,
        retry_secs=args.retry_secs,
        max_fails=args.max_fails,
        log_lines=args.log_lines,
        cmd_timeout=args.cmd_timeout,
    )


if __name__ == "__main__":
    sys.exit(main())
