#!/usr/bin/env python3
"""Run function-test batches on MJS; report gaps instead of falling back locally.

The historical filename is retained for callers. One disc-reading build (or a
verified caller binary) feeds portable plain batches; only the binary is staged.
No farm/SSH/node-copy code is used by this entry point. Legacy protocol helpers
remain below for synthetic regression controls and are not called by the CLI.
The in-job backend requires --local and execution inside an MJS job.
Dirty work, unavailable MJS and custom binaries otherwise stop with exit 2.
"""
import argparse
import hashlib
import heapq
import io
import json
import math
import os
import re
import secrets
import shlex
import shutil
import signal
import statistics
import subprocess
import sys
import tarfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import functest_par as fp  # noqa: E402
import build_rev  # noqa: E402
sys.path.insert(0, str(ROOT / "tools"))
from mml_temp import scratch
import local_window  # noqa: E402
import farm_gate  # noqa: E402

REMOTE = os.environ.get("FARM_REMOTE", "chris@chris")
DATA_DIR = "/farm/data/chris/mml"
RUNS_DIR = "/farm/home/chris/ftruns"   # NOT under .../mml: a job whose cwd is /farm/home/chris/mml (permjob.sh) landed on the node when its copy held an `mml/` folder (2026-10-24)
KEY_PREFIX = "mml-ft-"
MAX_ACTIVE_JOBS = 24                # per run, even if all land on one node; leave headroom after newfarm's keyring quota failure
MIN_JOB = 30.0                      # seconds of estimated work per job, at least (the farm guide: about 30 s: a job costs ~1 s to start)
SCALE = 0.03                        # first run: the local (load-inflated) seconds times this (measured 2026-10-23: 0.0125 plain, 0.027 sanitized)
MEM_PLAIN, MEM_SAN, MEM_CAP = "256M", "512M", "6G"      # peaks measured on big-box: 22 MB plain, 63 MB sanitized for the longest function
TIMEOUT = 3600.0                    # a function's farm cap (m7-fttimeout4, user 2026-11-19: 1800 -> 3600; newfarm under load ran Camera_scene_step sanitized
                                    # for over 3600 s that big-box ran in 33-74 s; local functest_par keeps its own 1800)
LEGACY_TIMES_CAP = 1800             # historical default; bare numbers carry no outcome or cap
CAP_FACTOR = 8.0                    # --cap-times: a function's cap = this times its plain farm seconds, at least --timeout (measured 2026-11-07: sanitized/plain up to
                                    # 4.4x on the same farm, 1117 s plain -> over 1800 s sanitized; 8 leaves room for a plain run on a Ryzen machine and a sanitized one on dl360)
RERUN_CAP_FACTOR = 2               # a clean timeout's rerun: this times the function's own cap (m7-fttimeout2: gates 146/147/149 timed out five sanitized
                                    # functions at 1800 s under farm load that gate 148 passed under it on a quieter farm; the same cap again only times out again,
                                    # m7-fttimeout4: at the 3600 s cap 2x is 7200 s, -t 7500 s, inside an 8 h --deadline after a first wave of up to ~5 h)
RERUN_MARGIN = 300                  # a rerun job's -t = its raised cap + this (timeout -k 10, the job's start and the result write; bounded: no estimate term,
                                    # since a timed-out function's estimate is unknown and its own cap already bounds it)
DEADLINE = 28800.0                  # 8 h (m7-fttimeout4, user 2026-11-19; was 4 h): a deadline is for a hung farm, not a busy one (user 2026-10-24: longer runs are fine); a crowded farm with dl360 doing a share has taken 1900 s
LOCAL_TIMEOUT = fp.TIMEOUT          # legacy synthetic protocol controls only: pre-m7-fttimeout4 per-function cap (1800 s)
LOCAL_DEADLINE = 14400.0            # legacy synthetic protocol controls only: old 4 h adaptive cap ceiling
MIXED_CPU_SLOWDOWN = 3              # Allow up to 3x estimated work time when the farm can use older CPUs.
WAIT_SECS = 300
NODE_START_ERROR = re.compile(r"OCI runtime error|\bcrun:|(?:keyring.*quota|quota.*keyring)", re.I)
BATCH_ID = r"b[0-9]{3,}"
CHECK_FAILED_RE = re.compile(r"^\S+:\d+: FAILED: .*$", re.M)       # one failed check, as src/pc/functest/main.c functest_check() prints it (stderr)
FARM_WAIT = 1800.0                  # legacy synthetic protocol only: queued-wait control (30 min)
QUEUED_POLL = 15.0                  # seconds between two looks at the queued jobs
REACH_PAUSES = (20.0, 60.0, 120.0)  # legacy synthetic protocol only: seconds before subsequent reachability probes
REACH_TIMEOUT = 60.0                # one probe's limit (ssh's own ConnectTimeout is 20 s)
SSH_OUTAGE_RE = re.compile(r"connection (?:refused|timed out|reset|closed)|timed out|no route to host|network is (?:unreachable|down)|host is down|broken pipe",
                           re.I)    # ssh exit 255 with one of these: the network or the container is down; any other failure is ssh's setup (config, key, host key)
LOCAL_JOBS = 8                      # legacy synthetic protocol only: local-backend process cap (at nice 19)
STALE_RUN_SECS = 12 * 3600
NODE_HOST = os.environ.get("FARM_NODE_HOST", "chris@192.168.0.108")      # chris-compiler, reachable from this machine only (the farm's jobs cannot reach the LAN)
NODE_NAME = "chris-box"
NODE_CONFIG = "~/.config/farm-node/node.json"
WHERE = ("any", "nfs", "local")
NAME_RE = re.compile(r"^[A-Za-z0-9_]{1,80}$")
RUN_RE = re.compile(r"^ft-[0-9a-f]{16}$")
BIN_RE = re.compile(r"^pc_functest-(plain|san)-[0-9a-f]{64}$")
UP_RE = re.compile(r"^pc_functest-(plain|san)-[0-9a-f]{64}\.up-[0-9a-f]{16}$")
PATH_RE = re.compile(r"^/[A-Za-z0-9_][A-Za-z0-9_./-]{0,200}$")
HOST_RE = re.compile(r"^[A-Za-z0-9_][A-Za-z0-9._@-]{0,100}$")
SIZE_RE = re.compile(r"^[1-9][0-9]{0,3}[MG]$")
ENV_VALUE_RE = re.compile(r"^[A-Za-z0-9_=:.,/+-]*$")
META_RE = re.compile(r"^rc=(\d+) secs=(\d+) node=(\S+) cap=(\d+)\s*$")

FTJOB = r'''#!/bin/bash
# generated by tools/pc/functest_farm.py: runs one batch of pc_functest functions, one result per function (no game data in this file)
set -u
batch=${1:-}
if [[ ! $batch =~ ^b[0-9]{3,}$ ]]; then echo "ftjob: bad batch '$batch'"; exit 2; fi
. ./env.sh      # BIN TIMEOUT (a function's cap when its line has none) VMEM_KB and the sanitizer options
[ -x "$BIN" ] || { echo "ftjob: no binary $BIN"; exit 2; }
mkdir -p res
n=0; bad=0
while read -r f t; do
  case $f in ''|*[!A-Za-z0-9_]*) echo "ftjob: bad function name"; exit 2;; esac
  t=${t:-$TIMEOUT}
  case $t in *[!0-9]*) echo "ftjob: bad timeout for $f"; exit 2;; esac
  [ -e "res/$f.meta" ] && continue
  s=$(date +%s%N)
  ( [ "$VMEM_KB" = 0 ] || ulimit -v "$VMEM_KB"; exec /usr/bin/time -f '%M %e' -o "res/$f.time.tmp" timeout -k 10 "$t" "$BIN" --only "$f" ) > "res/$f.out.tmp" 2>&1 < /dev/null
  rc=$?
  e=$(date +%s%N)
  mv -f "res/$f.out.tmp" "res/$f.out"; [ ! -e "res/$f.time.tmp" ] || mv -f "res/$f.time.tmp" "res/$f.time"
  printf 'rc=%s secs=%s node=%s cap=%s\n' "$rc" "$(( (e - s) / 1000000 ))" "${FARM_NODE:-?}" "$t" > "res/$f.meta.tmp" && mv -f "res/$f.meta.tmp" "res/$f.meta"
  n=$((n + 1)); [ "$rc" = 0 ] || bad=$((bad + 1))
done < "in/$batch.txt"
echo "ftjob $batch functions=$n nonzero=$bad node=${FARM_NODE:-?}"
'''


class FarmError(Exception):
    """A setup or farm problem (exit 2)."""


class Cancelled(Exception):
    """SIGINT/SIGTERM arrived (exit 130)."""


class FarmFull(Exception):
    """--local-in-window: inside the local window, the farm is unreachable or its wait is over --farm-wait (the run's jobs are cancelled and the functions
    run here). The message is the LOCAL line's reason."""


def window():
    """-> (inside, reason) of tools/local_window.py, its clock $LOCAL_WINDOW_NOW when set. A bad $LOCAL_WINDOW_NOW is a setup error."""
    try:
        return local_window.in_window(local_window.from_env_or(None))
    except ValueError as e:
        raise FarmError(f"LOCAL_WINDOW_NOW: {e}") from e


def pause(sig, secs):
    """Sleep `secs`, cut short by a signal (the next ssh call then raises Cancelled)."""
    end = time.monotonic() + secs
    while not sig.num and time.monotonic() < end:
        time.sleep(min(1.0, end - time.monotonic()))


def probe_farm(rem, say, fast, local=True):
    """The farm's reachability before anything is uploaded (functest_farm and pc_farm_build --local-in-window): a `true` over the farm's ssh, tried up
    to 1 + len(REACH_PAUSES) times. Only a confirmed outage (every try timed out or was ssh's exit 255 with a network error, SSH_OUTAGE_RE) inside the
    local window raises FarmFull (the caller runs here; `local` False: never); outside it, a farm error. Any other failure (ssh config, key, host key,
    a refused command) is a farm error at once, in or out of the window: exit 2, no local run. `fast` skips the pauses (tests)."""
    for k in range(len(REACH_PAUSES) + 1):
        if k:
            pause(rem.sig, 0 if fast else REACH_PAUSES[k - 1])
        rc, out, err = rem.text("true", timeout=REACH_TIMEOUT)
        if rc == 0:
            if k:
                say(f"the farm answered on try {k + 1}")
            return
        msg = (err or out).strip()[:160]
        if not (rc == -1 or (rc == 255 and SSH_OUTAGE_RE.search(msg))):
            raise FarmError(f"the farm's ssh failed (exit {rc}: {msg}): not an outage (ssh config, key or host key?): no local run, fix it and retry the farm")
        say(f"farm probe {k + 1} of {len(REACH_PAUSES) + 1}: no answer (exit {rc}: {msg})")
    inside, reason = window() if local else (False, "no --local-in-window")
    if inside:
        raise FarmFull("window + farm unreachable")
    raise FarmError(f"farm unreachable (exit {rc}: {msg}, {len(REACH_PAUSES) + 1} tries); {reason}: no local run, retry the farm")


def check_farm_wait(ap, a, hook):
    """The --farm-wait rules of functest_farm and pc_farm_build (ap.error, exit 2): it needs --local-in-window and is never under FARM_WAIT; the tests
    move the queued wait's clock with $<hook>_TEST_CLOCK instead."""
    if a.farm_wait != FARM_WAIT and not a.local_in_window:
        ap.error("--farm-wait needs --local-in-window")
    if a.farm_wait < FARM_WAIT:
        ap.error(f"--farm-wait must be at least {FARM_WAIT:g} s (the 30 min farm wait, 2026-12-01; tests move the clock with ${hook}_TEST_CLOCK)")

def wait_queued(still_queued, farm_wait, deadline_at, say, what, hook, fast, since=None):
    """The --local-in-window wait after the submit (functest_farm and pc_farm_build): returns once still_queued() is false (a job left the queue).
    Queued for `farm_wait` seconds raises FarmFull inside the local window (the caller cancels through its cleanup and runs here); outside it says so
    once (`what` names the jobs) and goes on waiting, the window looked at again on every poll, until one starts or deadline_at (the caller's own wait
    then reports it). TEST ONLY (never in production): $<hook>_TEST_FORCE_FULL=1 takes the jobs as queued for the whole farm_wait (outside the window
    it then returns after the line); $<hook>_TEST_CLOCK moves the wait's clock that many seconds per look (farm_wait itself is never under 30 min).
    `since` (time.monotonic() of the run's first submit, m7-farmfit1fix): the clock starts there, so the PC build's core fallback does not restart it; no poll sleeps past deadline_at."""
    t0 = time.monotonic() if since is None else since
    forced = os.environ.get(f"{hook}_TEST_FORCE_FULL") == "1"
    step = float(os.environ.get(f"{hook}_TEST_CLOCK") or 0)
    looks = 0
    said = False
    while True:
        waited = time.monotonic() - t0 + step * looks
        looks += 1
        if forced:
            waited = max(waited, farm_wait)
        elif not still_queued():
            return
        if waited >= farm_wait:
            hours = f"{waited / 3600:.1f}h"
            tag = f" (forced: {hook}_TEST_FORCE_FULL=1)" if forced else ""
            inside, reason = window()
            if inside:
                raise FarmFull(f"window + farm wait {hours}{tag}")
            if not said:
                say(f"{what} queued for {hours}{tag}, but {reason}: staying on the farm")
                said = True
            if forced:
                return
        if time.monotonic() >= deadline_at:
            return
        left = farm_wait - waited
        nap = min(QUEUED_POLL, left + 0.1) if left > 0 else QUEUED_POLL
        time.sleep(0 if fast else max(0.0, min(nap, deadline_at - time.monotonic())))


def q(s):
    return shlex.quote(str(s))


def rq(path):
    """`q` for a path that may start with `~/` (the remote shell expands it)."""
    return '"$HOME"/' + q(path[2:]) if path.startswith("~/") else q(path)


class NodeError(Exception):
    """The farm node cannot be used for this run (the run goes on with `nfs`, or fails with `--where local`)."""


class Node:
    """The node's side of a run: its own ssh, its copy of the runs folder (the farm folder's mirror) and its data share."""

    def __init__(self, rem, name, runs_dir, data_dir):
        self.rem, self.name, self.runs_dir, self.data_dir = rem, name, runs_dir, data_dir


def probe_node(a, rem, need_data=True):
    """The node's paths for this run from its own config, or NodeError(why). `<home_root>` holds the copy of the farm folder (`/farm/home` in a job), `<data_root>`
    the data share (`/farm/data`); without a `data_root` a job there would not find the binary, so the node is not used. `need_data` False (pc_farm_build, whose job
    reads nothing from /farm/data): no data_root needed, the Node's data_dir is None."""
    rc, out, err = rem.text(f"cat -- {rq(a.node_config)}", timeout=60)
    if rc != 0:
        raise NodeError(f"cannot read {a.node_config} on {a.node_host} (exit {rc}): {err.strip()[:120]}")
    try:
        cfg = json.loads(out)
    except ValueError as e:
        raise NodeError(f"{a.node_config} on {a.node_host} is not JSON: {e}") from e
    if not isinstance(cfg, dict) or cfg.get("id") != a.node_name or cfg.get("home_mode") != "local":
        raise NodeError(f"{a.node_config} on {a.node_host} is not the config of the local-copy node {a.node_name}")
    home, data = cfg.get("home_root"), cfg.get("data_root")
    if not isinstance(home, str) or not PATH_RE.match(home):
        raise NodeError(f"{a.node_config} has no usable home_root")
    runs = a.node_runs_dir or home + a.runs_dir.removeprefix("/farm/home")
    if not need_data:
        return Node(rem, a.node_name, runs, None)
    if not isinstance(data, str) or not PATH_RE.match(data):
        raise NodeError(f"{a.node_config} has no data_root: the node has no /farm/data, so a job there could not find the binary (docs/commands.md, 'The farm node')")
    dat = a.node_data_dir or data + a.data_dir.removeprefix("/farm/data")
    return Node(rem, a.node_name, runs, dat)


class Signals:
    """Handlers that only set a flag (nothing raises between a Popen and its bookkeeping); the remote calls look at it."""

    def __init__(self):
        self.num = None

    def __enter__(self):
        self._old = {s: signal.signal(s, self._handler) for s in (signal.SIGINT, signal.SIGTERM)}
        return self

    def _handler(self, signum, frame):
        if self.num is None:
            self.num = signum

    def __exit__(self, *exc):
        for s, h in self._old.items():
            signal.signal(s, h)
        return False


class Remote:
    """Commands on the container over ssh, each in a process group of its own (the terminal's Ctrl-C reaches only this script, which then cancels the run)."""

    def __init__(self, ssh, host, sig, log):
        self.ssh, self.host, self.sig, self.log = ssh, host, sig, log
        self.cancellable = True

    def run(self, cmd, stdin_path=None, timeout=120):
        """(rc, stdout bytes, stderr text). rc -1: timed out. Raises Cancelled when a signal arrived (unless `cancellable` is off, during cleanup)."""
        if self.cancellable and self.sig.num:
            raise Cancelled()
        stdin = open(stdin_path, "rb") if stdin_path else subprocess.DEVNULL
        try:
            p = subprocess.Popen(self.ssh + [self.host, cmd], stdin=stdin, stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=True)
        finally:
            if stdin_path:
                stdin.close()
        t0 = time.monotonic()
        while True:
            try:
                out, err = p.communicate(timeout=0.2)
                return p.returncode, out, err.decode("utf-8", "replace")
            except subprocess.TimeoutExpired:
                pass
            stop = (self.cancellable and self.sig.num) or time.monotonic() - t0 > timeout
            if stop:
                try:
                    os.killpg(p.pid, signal.SIGKILL)
                except (ProcessLookupError, PermissionError):
                    pass
                p.communicate()
                if self.cancellable and self.sig.num:
                    raise Cancelled()
                return -1, b"", f"ssh timed out after {timeout:g} s"

    def text(self, cmd, **kw):
        rc, out, err = self.run(cmd, **kw)
        return rc, out.decode("utf-8", "replace"), err

    def farm(self, cwd, args, **kw):
        return self.text(f"cd {q(cwd)} && farm {args}", **kw)

    def ls_all(self, cwd, active=False):
        """`farm ls -a --json` (`--active` added when asked): the newest LS_ALL_CAP records (plain `ls` gives only the newest ~200, and
        `--active` filters after that cut, so it is capped too)."""
        rc, out, err = self.farm(cwd, "ls -a --json" + (" --active" if active else ""))
        if rc != 0:
            raise FarmError(f"`farm ls -a --json` failed (exit {rc}): {(err or out).strip()[:200]}")
        try:
            recs = json.loads(out)
        except ValueError as e:
            raise FarmError(f"`farm ls -a --json` gave unparsable output: {e}") from e
        if not isinstance(recs, list):
            raise FarmError("`farm ls -a --json` gave no list")
        return [r for r in recs if isinstance(r, dict)]

    def statuses(self, cwd, ids):
        """{id: record, or None when the farm has forgotten the job} for every id, by `farm status ID --json` (all of them over one ssh).
        FarmError unless every id got exactly one parsable answer."""
        ids = sorted(set(ids))
        if not ids:
            return {}
        rc, out, err = self.text(f"cd {q(cwd)} && for j in " + " ".join(q(j) for j in ids)
                                 + "; do printf '%s ' \"$j\"; farm status \"$j\" --json || exit; echo; done", timeout=60 + 5 * len(ids))
        if rc != 0:
            raise FarmError(f"`farm status --json` failed (exit {rc}): {(err or out).strip()[:200]}")
        got = {}
        for line in out.splitlines():
            if not line.strip():
                continue
            j, _, js = line.strip().partition(" ")
            if j not in ids or j in got:
                raise FarmError(f"`farm status --json` gave an answer for an id not asked for once: {j[:40]!r}")
            try:
                r = json.loads(js)
            except ValueError as e:
                raise FarmError(f"`farm status --json {j}` gave unparsable output: {e}") from e
            if isinstance(r, list):
                r = r[0] if r else None
            got[j] = r if isinstance(r, dict) else None
        if len(got) != len(ids):
            raise FarmError(f"`farm status --json` answered for {len(got)} of {len(ids)} jobs")
        return got

    def view(self, cwd, ids=()):
        """A FarmView for stale-folder sweeps: `farm ls -a --json`, plus statuses() of the known `ids` not in that list. FarmError on any
        doubt (the caller then keeps every folder)."""
        listed = self.ls_all(cwd)
        have = {r.get("id") for r in listed}
        return FarmView(listed, self.statuses(cwd, [j for j in set(ids) if j not in have]))

    def records(self, cwd, prefix, active=False, ids=()):
        """The farm's own records of this run's jobs: cwd == the run folder and key starting with `prefix`. Read from `farm ls -a --json` (plain
        `ls` lists only the newest ~200 records, which other lanes' jobs push this run's out of); a known job id still missing there is asked
        for by `farm status ID --json` (all of them over one ssh)."""
        mine = [r for r in self.ls_all(cwd, active) if r.get("cwd") == cwd and str(r.get("key") or "").startswith(prefix)]
        lost = [] if active else sorted(set(ids) - {r.get("id") for r in mine})
        for r in self.statuses(cwd, lost).values():
            if isinstance(r, dict) and r.get("cwd") == cwd and str(r.get("key") or "").startswith(prefix):
                mine.append(r)
        return mine


LS_ALL_CAP = 2001                       # `farm ls -a` lists the newest 2001 records by submit time (/opt/farm-cli/farm: zrevrange(0, 2000))
FARM_ACTIVE = frozenset(("queued", "starting", "running"))
VERDICT_MARGIN = 600.0                  # seconds: a folder made this long after the list's oldest submit has all its jobs in the list


def job_active(r):
    return bool(r.get("active")) or r.get("state") in FARM_ACTIVE


def job_started(r):
    return bool(r.get("started")) or r.get("state") in ("running", "done", "failed")


class FarmView:
    """What the farm knows, for the stale-folder sweeps of pc_farm_build and permute_farm (the `farm ls` cap: a busy run must never be
    swept because its job fell off the list). `listed` = `farm ls -a --json`, `found` = {id: record or None} for known ids not listed."""

    def __init__(self, listed, found):
        self.listed, self.found = listed, found
        self.byid = {r.get("id"): r for r in listed}
        times = [float(r["submitted"]) for r in listed if isinstance(r.get("submitted"), (int, float))]
        # a list shorter than the cap is complete; a full one covers only jobs submitted at or after its oldest submit
        self.since = None if len(listed) < LS_ALL_CAP else (min(times) if times else math.inf)

    def verdict(self, path, created=None, ids=(), ended=False, ids_complete=False, margin=VERDICT_MARGIN):
        """-> "busy", "free" or "unknown" (keep it: cannot tell) for a run folder at `path` made at `created` (epoch s, None unknown) whose
        recorded job ids are `ids` and whose own end marker says its last job ended (`ended`). busy: an active listed job runs in it or
        below it, or a recorded job is active. free: its end marker says so, or the list is complete, or the folder was made `margin` s
        after the list's oldest submit (so any job of it is listed), or, only when `ids_complete` (the caller proves `ids` name every job
        the folder ever had), every recorded job was found and none is active (None = forgotten = long ended). Best-effort ids alone never
        prove a folder free: an unrecorded later job may run past the list's cap. Anything else: unknown."""
        def inside(r):
            c = str(r.get("cwd") or "")
            return c == path or c.startswith(path + "/")
        if any(job_active(r) and inside(r) for r in self.listed):
            return "busy"
        ids = list(ids)
        known = {j: (self.byid[j] if j in self.byid else self.found[j]) for j in ids if j in self.byid or j in self.found}
        if any(r is not None and job_active(r) for r in known.values()):
            return "busy"
        if ended or (ids_complete and ids and len(known) == len(ids)):
            return "free"
        if self.since is None or (created is not None and created >= self.since + margin):
            return "free"
        return "unknown"


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def load_estimates(names, farm_times, local_times, scale):
    """Seconds per function: the last farm run's, else the local run's times `scale`; a function with neither gets the median of the others (5 s if none)."""
    est = {}
    for n in names:
        if n in farm_times:
            est[n] = farm_times[n]
        elif n in local_times:
            est[n] = local_times[n] * scale
    fallback = statistics.median(est.values()) if est else 5.0
    return {n: max(est.get(n, fallback), 0.1) for n in names}


def load_farm_samples(path):
    """Migrate legacy numbers below the historical cap as unverified estimates.

    Discard numbers at or above that fixed cutoff, including the gate's 1800.1 s timeouts.
    Legacy files produced with a lower custom cap may need clearing because their numbers have no provenance.
    """
    try:
        data = json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return {}
    if not isinstance(data, dict):
        return {}
    samples = {}
    for name, row in data.items():
        if type(row) in (int, float) and 0 <= row < LEGACY_TIMES_CAP:
            samples[name] = {"legacy": row}
        elif isinstance(row, dict):
            samples[name] = row
    return samples


def load_farm_estimates(path):
    """Use completed samples (or migrated legacy estimates), irrespective of the next run's cap."""
    estimates = {}
    for name, row in load_farm_samples(path).items():
        completed = row.get("completed")
        seconds = completed.get("seconds") if isinstance(completed, dict) else row.get("legacy")
        if type(seconds) in (int, float) and 0 <= seconds < math.inf:
            estimates[name] = seconds
    return estimates


def plan(names, est, min_job=MIN_JOB, max_jobs=MAX_ACTIVE_JOBS):
    """Batches of roughly equal estimated time, longest first: as many bins as `min_job` seconds of work allows (1..max_jobs), the longest function
    first into the lightest bin (so a function longer than a bin's share is alone in it). Returns [[name, ...], ...] ordered by estimate, longest first."""
    total = sum(est[n] for n in names)
    nbins = max(1, min(len(names), max_jobs, int(total // min_job)))
    heap = [(0.0, i) for i in range(nbins)]
    bins = [[] for _ in range(nbins)]
    for n in sorted(names, key=lambda n: (-est[n], n)):
        load, i = heapq.heappop(heap)
        bins[i].append(n)
        heapq.heappush(heap, (load + est[n], i))
    bins = [b for b in bins if b]
    bins.sort(key=lambda b: (-sum(est[n] for n in b), b[0]))
    return bins


def caps_for(names, plain_times, timeout, factor, deadline):
    """--cap-times: each function's own timeout in whole seconds, `factor` times its plain farm seconds, at least `timeout`, at most `deadline`
    (a function with no plain time gets `timeout`). The sanitized build runs a function several times slower than the plain one, so one fixed cap
    ended the slowest sanitized functions with 0 checks (st05_func_8010301C, Camera_scene_step: about 1000 s plain, 1800 s sanitized)."""
    return {n: int(math.ceil(min(deadline, max(timeout, factor * plain_times.get(n, 0.0))))) for n in names}


def job_seconds(batch, est, timeout, slow=1, caps=None):
    """`-t` for a batch: the longest cap of one function in it (`caps`, else `timeout`; a hang must end as that function's FAIL, not as a job's time
    limit) plus four times the estimate, times `slow` (MIXED_CPU_SLOWDOWN when the farm can use older CPUs, 1 with --avx2)."""
    cap = max((caps or {}).get(n, timeout) for n in batch) if batch else timeout
    return int(math.ceil(cap + 4 * slow * sum(est[n] for n in batch) + 120))


def rerun_caps(first, remaining):
    """Raise each cap up to twice its first value, omitting functions whose cap cannot increase."""
    room = math.floor(remaining - RERUN_MARGIN) if remaining != math.inf else math.inf
    return {n: min(RERUN_CAP_FACTOR * cap, room) for n, cap in first.items() if cap < room}


def rerun_seconds(caps):
    """A rerun job's -t per function: its raised cap plus RERUN_MARGIN (no estimate term: a timeout's estimate is unknown, the cap bounds the run)."""
    return {n: c + RERUN_MARGIN for n, c in caps.items()}


def mem_bytes(size):
    return int(size[:-1]) * (1 << (20 if size[-1] == "M" else 30))


def bump_mem(size):
    return f"{min(mem_bytes(size) * 2, mem_bytes(MEM_CAP)) >> 20}M" if mem_bytes(size) < mem_bytes(MEM_CAP) else size


def make_tar(files):
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w") as tf:
        for name, (data, mode) in sorted(files.items()):
            ti = tarfile.TarInfo(name)
            ti.size, ti.mode, ti.mtime = len(data), mode, int(time.time())
            tf.addfile(ti, io.BytesIO(data))
    return buf.getvalue()


def read_results(blob):
    """{function: {"out": str, "meta": str, "time": str}} from the tar of the run's res/ folder; unexpected names and big files are ignored."""
    res = {}
    if not blob:
        return res
    with tarfile.open(fileobj=io.BytesIO(blob), mode="r") as tf:
        for m in tf:
            base = os.path.basename(m.name)
            mm = re.match(r"^([A-Za-z0-9_]{1,80})\.(out|meta|time|info)$", base)
            if not m.isreg() or not mm or m.size > 16 << 20:
                continue
            res.setdefault(mm.group(1), {})[mm.group(2)] = tf.extractfile(m).read().decode("utf-8", "replace")
    return res


def timeout_evidence(out, fail_on):
    """The real failures a timed-out function's output already holds (fp.classify stops at the timeout and never reads them): lines matching `fail_on`
    (--san: a sanitizer report such as UBSan's `runtime error:`), `pc-functest: FAIL` lines and failed-check lines (`file:line: FAILED: what`). Each
    is one string, at most 150 characters of the line; [] when there are none (m7-fttimeout1 r2: such a function is never rerun and stays FAILED)."""
    ev = []
    for line in out.splitlines():
        if fail_on and fail_on.search(line):
            ev.append(f"output matches /{fail_on.pattern}/: {line.strip()[:150]}")
        elif fp.FAIL_LINE_RE.match(line) or CHECK_FAILED_RE.match(line):
            ev.append(f"FAIL line: {line.strip()[:150]}")
    return ev


def judge(entry, timeout, fail_on):
    """(ok, checks, failed_checks, reason, seconds, peak_kb) of one function's result files, or None when it has none (never ran). A timeout whose output
    already holds a real failure (timeout_evidence) names the first one in its reason."""
    if entry is None or "meta" not in entry or "out" not in entry:
        return None
    m = META_RE.match(entry["meta"])
    if not m:
        return None
    rc, ms = int(m.group(1)), int(m.group(2))
    secs = ms / 1000.0
    timed_out = rc == 124
    if rc > 128:
        rc = -(rc - 128)
    ok, checks, failed, reason = fp.classify(rc, entry["out"], timed_out, secs, fail_on)
    ev = timeout_evidence(entry["out"], fail_on) if timed_out else []
    if ev:
        reason = f"{reason}; before it, {ev[0]}" + (f" (+{len(ev) - 1} more)" if len(ev) > 1 else "")
    peak = 0
    t = entry.get("time", "").strip().splitlines()
    tm = re.match(r"^(\d+) ", t[-1]) if t else None
    if tm:
        peak = int(tm.group(1))
    return ok, checks, failed, reason, secs, peak, m.group(3)


def env_file(binary_path, timeout, vmem_kb, san_env):
    lines = [f"BIN={q(binary_path)}", f"TIMEOUT={int(timeout)}", f"VMEM_KB={int(vmem_kb)}"]
    for k, v in san_env.items():
        if not re.match(r"^[A-Z_]+$", k) or not ENV_VALUE_RE.match(v):
            raise FarmError(f"environment value {k}={v[:40]!r} is not plain enough to hand to a farm job")
        lines.append(f"export {k}={q(v)}")
    return "\n".join(lines) + "\n"


# ---- the Servbot task tag -------------------------------------------------------------------------------------------------------------------------

KEY_MAX = 100                           # the farm's limit on a --key
TAG_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*$")


def binary_rev(binary, sha=None):
    """The tested revision for the verdict line (m7-farmid1fix): the build revision recorded beside BINARY when it was linked (build_rev.py), only when the
    sidecar names this binary's sha256; "" (left out) otherwise. Never the runner's checkout: `--binary` may be older than the tree."""
    return build_rev.read(binary, sha)


def servbot_tag():
    """The Servbot task this process works for (`servbot current`), or "" when there is none (no `servbot`, exit 1, empty or odd output). Asked once per run:
    the farm keys of a task's jobs end in `@TASK` (Servbot links the jobs to the task by that suffix)."""
    try:
        r = subprocess.run(["servbot", "current"], capture_output=True, text=True, timeout=20)
    except (OSError, subprocess.SubprocessError):
        return ""
    tag = r.stdout.strip() if r.returncode == 0 else ""
    return tag if TAG_RE.match(tag) else ""


def tag_room(key_prefix, tag):
    """How many characters of the run's token a key can hold beside the prefix, `-a99@` and the tag (KEY_MAX in all)."""
    return KEY_MAX - len(key_prefix) - len("-a99@") - len(tag)


def check_tag(key_prefix, tag):
    """Fail clearly when the tag leaves no room for even a short token (the tag is never cut)."""
    if tag and tag_room(key_prefix, tag) < 4:
        raise FarmError(f"the Servbot task id {tag!r} is too long for a farm key ({KEY_MAX} characters)")


def run_prefix(key_prefix, token, tag=""):
    """`<key_prefix><token>-`: the run's records are found by it (startswith). With a tag the token is cut to fit the key limit, never the tag."""
    if tag:
        check_tag(key_prefix, tag)
        token = token[:max(0, tag_room(key_prefix, tag))]
    return f"{key_prefix}{token}-"


def tagged_key(prefix, attempt, tag=""):
    """The farm key of one attempt: `<prefix>a<N>`, plus `@TASK` for a Servbot task (a retry builds the same key again: idempotent within the run)."""
    return f"{prefix}a{attempt}" + (f"@{tag}" if tag else "")


class Run:
    run_prefix = "ft-"                  # the run folder's name, the key prefix and the job name: tools/pc/walk_farm.py runs the same machinery under its own names
    run_re = RUN_RE
    key_prefix = KEY_PREFIX
    job_name = "mml-ft"

    def __init__(self, a, rem, sig, names, binary, sha, kind, est, fail_on, san_env, out=None, tag="", quick=None, full="make pc-test-farm", rev=""):
        self.a, self.rem, self.sig = a, rem, sig
        self.quick, self.full = quick, full     # --quick: (listed, skipped, why) for the summary line (functest_par.quick_names); `full`: the full run it names
        self.names, self.binary, self.sha, self.kind, self.est = names, binary, sha, kind, est
        self.fail_on, self.san_env = fail_on, san_env
        self.out = out or sys.stdout
        self.token = secrets.token_hex(8)
        self.name = f"{self.run_prefix}{self.token}"
        self.cwd = f"{a.runs_dir}/{self.name}"
        self.tag = tag                  # the Servbot task (asked once, by main); "" = none
        self.prefix = run_prefix(self.key_prefix, self.token, tag)
        self.bin_path = f"{a.data_dir}/functest/pc_functest-{kind}-{sha}"
        self.tmp_upload = None
        self.tmp_upload_node = None
        self.where = a.where            # what every submit says (`any`, `nfs`, `local`); `any` becomes `nfs` when the node cannot be used
        self.node = None                # the Node whose copy of the folder and data share this run uses (None: `nfs` only)
        self.node_cwd = None
        self.created_node = False       # as `created`, for the node's copy of the run folder
        self.fn_batch = {}              # function -> the id of the last batch that holds it (where its result is read from)
        self.groups = []                # (group id, key) of every map this run submitted
        self.rev = rev                  # binary_rev(): the tested revision on the verdict line ("" = unknown, left out)
        self.rerun_caps = {}            # a timeout rerun's raised cap per function (retry_timeouts), above any --cap-times cap
        self.job_ids = []               # farm job id of every batch this run submitted (their records are looked up by id past the `ls` cap)
        self.timed_out = []             # "job b001 on newfarm" / "f_e on X": every timed-out job and function, for the summary line
        self.why_missing = {}           # function -> why its time-limit retry left no result (the summary names it)
        self.nstaged = 0                # the highest batch number staged so far (the next batch id is b{nstaged + 1:03d})
        self.created = False            # the run folder may exist: set BEFORE the remote mkdir, so a lost reply still gets its removal
        self.submitting = False         # jobs may exist: set BEFORE the first `farm map` (a lost or interrupted reply does not undo it)

    def say(self, msg):
        print(f"functest_farm: {msg}", file=sys.stderr, flush=True)

    # ---- the binary ---------------------------------------------------------------------------------------------------------------------
    def ensure_binary(self):
        self.put_binary(self.rem, self.a.data_dir, self.a.runs_dir, self.bin_path, "farm", "tmp_upload")
        if self.node:
            nbin = f"{self.node.data_dir}/functest/pc_functest-{self.kind}-{self.sha}"
            self.put_binary(self.node.rem, self.node.data_dir, self.node.runs_dir, nbin, self.node.name, "tmp_upload_node")

    def put_binary(self, rem, data_dir, runs_dir, bin_path, label, tmp_attr, src=None, sha=None, what=None, mode="555"):
        """The binary is a file named by its sha256 in `data_dir`/functest: there and matching is used (touched, for --gc's order), absent is uploaded here ->
        `rem` and checked, present with another sha is refused. Run for the container's share and for the node's: the node's copy refreshes itself with every new binary.
        `src`, `sha`, `what`, `mode` default to the run's binary; walk_farm.py puts its program and the disc image the same way (any file named by its sha256)."""
        src, sha = src or self.binary, sha or self.sha
        what = what or f"{self.kind} binary"
        rc, out, err = rem.text(f"mkdir -p {q(os.path.dirname(bin_path))} && test -d {q(runs_dir)} || mkdir -p {q(runs_dir)}")
        if rc != 0:
            raise FarmError(f"cannot reach the {label} folders over ssh (exit {rc}): {err.strip()[:200]}")
        rc, out, err = rem.text(f"test -f {q(bin_path)} && sha256sum {q(bin_path)}")
        if rc == 0:
            if out.split()[:1] != [sha]:
                raise FarmError(f"{bin_path} exists on {label} but its sha256 is {out.split()[:1]}: refusing to use or replace it")
            rem.text(f"touch {q(bin_path)}")
            self.say(f"{what} already on {label} ({sha[:12]})")
            return
        tmp_upload = f"{bin_path}.up-{self.token}"
        setattr(self, tmp_attr, tmp_upload)
        size = os.path.getsize(src)
        self.say(f"uploading the {what} to {label} ({size >> 20} MB, sha256 {sha[:12]})")
        rc, out, err = rem.text(f"cat > {q(tmp_upload)}", stdin_path=src, timeout=3600)
        if rc != 0:
            raise FarmError(f"upload to {label} failed (exit {rc}): {err.strip()[:200]}")
        rc, out, err = rem.text(f"sha256sum {q(tmp_upload)}")
        if rc != 0 or out.split()[:1] != [sha]:
            raise FarmError(f"the uploaded copy on {label} does not match (sha256 {out.split()[:1]}, exit {rc}); it is removed")
        rc, out, err = rem.text(f"chmod {mode} {q(tmp_upload)} && mv -n -- {q(tmp_upload)} {q(bin_path)} && test -f {q(bin_path)}")
        if rc != 0:
            raise FarmError(f"cannot move the upload on {label} into place (exit {rc}): {err.strip()[:200]}")
        # the temporary name stays set: cleanup removes it anyway (a no-op after a successful mv, the fix after a lost reply or a `mv -n` that skipped)

    # ---- the run folder -----------------------------------------------------------------------------------------------------------------
    def job_files(self):
        """{path in the run folder: (bytes, mode)} the first staging adds to the batch lists: the job script and its environment."""
        vmem_kb = 0 if self.kind == "san" else int(self.a.mem_gb * (1 << 20))
        return {"ftjob.sh": (FTJOB.encode(), 0o755),
                "env.sh": (env_file(self.bin_path, self.a.timeout, vmem_kb, self.san_env).encode(), 0o644)}

    def batch_line(self, n):
        """One line of a batch file: the name, and its own cap when --cap-times gave it one above --timeout (FTJOB's `read -r f t`)."""
        cap = self.rerun_caps.get(n) or (getattr(self.a, "caps", None) or {}).get(n)
        return f"{n} {cap}" if cap is not None and cap > self.a.timeout else n

    def stage(self, batches, first_index):
        files = {}
        for i, batch in enumerate(batches):
            files[f"in/b{first_index + i:03d}.txt"] = ("\n".join(self.batch_line(n) for n in batch).encode() + b"\n", 0o644)
        if first_index == 1:
            files.update(self.job_files())
        for i, batch in enumerate(batches):
            for n in batch:
                self.fn_batch[n] = f"b{first_index + i:03d}"
        self.nstaged = max(self.nstaged, first_index + len(batches) - 1)
        blob = make_tar(files)
        with scratch("farm") as work:
            tmp = work / "batches.tar"
            tmp.write_bytes(blob)
            if not self.created:
                self.created = True
                rc, out, err = self.rem.text(f"mkdir -p {q(self.cwd + '/in')} {q(self.cwd + '/res')} && cd -- {q(self.cwd)} && pwd -P")
                if rc != 0 or out.strip() != self.cwd:
                    raise FarmError(f"cannot make the run folder {self.cwd} (exit {rc}, canonical {out.strip()!r}): {err.strip()[:200]}")
            rc, out, err = self.rem.text(f"cd {q(self.cwd)} && tar --no-same-owner -xf -", stdin_path=tmp)
            if rc != 0:
                raise FarmError(f"cannot stage the batches (exit {rc}): {err.strip()[:200]}")
            if self.node:                   # the same files at the same path in the node's copy: a job placed there finds its batch and its script
                if not self.created_node:
                    self.created_node = True
                    rc, out, err = self.node.rem.text(f"mkdir -p {q(self.node_cwd + '/in')} {q(self.node_cwd + '/res')} && cd -- {q(self.node_cwd)} && pwd -P")
                    if rc != 0 or out.strip() != self.node_cwd:
                        raise FarmError(f"cannot make the run folder {self.node_cwd} on {self.node.name} (exit {rc}, canonical {out.strip()!r}): {err.strip()[:200]}")
                rc, out, err = self.node.rem.text(f"cd {q(self.node_cwd)} && tar --no-same-owner -xf -", stdin_path=tmp)
                if rc != 0:
                    raise FarmError(f"cannot stage the batches on {self.node.name} (exit {rc}): {err.strip()[:200]}")

    def job_key(self, attempt):
        """The farm key of one attempt's `farm map`: always starts with `self.prefix` (the run's records are found by that prefix); ends in `@TASK` under a Servbot task."""
        return tagged_key(self.prefix, attempt, self.tag)

    # ---- submit / wait / collect --------------------------------------------------------------------------------------------------------
    def submit(self, ids, mem, tsecs, attempt):
        """`farm map -d --key` over the batch ids; returns (group id, {batch id: job id}).
        A doubtful reply is settled by sending the identical command again, then by the farm's records."""
        key = self.job_key(attempt)
        self.submitting = True
        avx2 = " --avx2" if self.a.avx2 else ""
        cmd = (f"map -d --key {q(key)} -c 1 -m {mem} -t {int(tsecs)}s --where {self.where}{avx2}"
               f" -n {self.job_name} bash ftjob.sh ::: " + " ".join(ids))
        reply = None
        for k in range(4):
            rc, out, err = self.rem.farm(self.cwd, cmd, timeout=120)
            if rc > 0 and rc != 255:
                raise FarmError(f"`farm map` was rejected (exit {rc}): {(err or out).strip()[:300]}")
            lines = out.strip().splitlines()
            jobs = {}
            for line in lines[1:]:
                m = re.match(rf"^([0-9a-z]{{6,12}})\s+({BATCH_ID})\s*$", line)
                if m:
                    jobs[m.group(2)] = m.group(1)
            if rc == 0 and lines and re.match(r"^[0-9a-z]{6,12}$", lines[0]) and set(jobs) == set(ids):
                reply = (lines[0], jobs)
                break
            self.say(f"doubtful reply to `farm map` (exit {rc}); sending the identical command again (same key {key})")
            time.sleep(min(2 ** k, 5) * (0 if os.environ.get("FUNCTEST_FARM_FAST") else 1))
        if reply is None:
            recs = self.rem.records(self.cwd, key)
            if len({r["id"] for r in recs}) != len(ids):
                raise FarmError(f"submit of {len(ids)} jobs not confirmed (the farm's records show {len(recs)} for key {key})")
            by = {re.sub(rf".*\[({BATCH_ID})\]$", r"\1", r.get("name", "")): r["id"] for r in recs}
            if set(by) != set(ids):
                raise FarmError(f"the farm's records for key {key} do not name the batches")
            reply = (recs[0].get("group") or "", by)
        self.groups.append((reply[0], key))
        self.job_ids.extend(reply[1].values())
        return reply

    def wait(self, group, jobs, deadline_at):
        """Block until the group ended: `farm wait GROUP --timeout N` over ssh in a loop. A timeout (124) means again, never a resubmit."""
        errors = 0
        while True:
            if time.monotonic() > deadline_at:
                try:                            # m7-tiptest1: say how many never left the queue (a full farm, not a hung one)
                    recs = [r for r in self.rem.records(self.cwd, self.prefix, ids=self.job_ids) if not jobs or r.get("id") in set(jobs)]
                    queued = sum(1 for r in recs if r.get("state") == "queued")
                    more = f"; {queued} of {len(recs)} job(s) still queued" if recs else ""
                except FarmError:
                    more = ""
                raise FarmError(f"deadline: the jobs had not ended after {self.a.deadline:g} s (they are cancelled{more})")
            left = max(1, min(WAIT_SECS, int(deadline_at - time.monotonic())))
            target = q(group) if group else " ".join(q(j) for j in jobs)
            rc, out, err = self.rem.farm(self.cwd, f"wait {target} --timeout {left}", timeout=left + 60)
            if rc in (0, 1):
                return rc
            if rc == 124:
                errors = 0
                continue
            errors += 1
            self.say(f"`farm wait` gave exit {rc}: {(err or out).strip()[:120]} ({errors}/10)")
            if errors >= 10:
                raise FarmError(f"`farm wait` failed {errors} times in a row (last exit {rc})")
            time.sleep(0 if os.environ.get("FUNCTEST_FARM_FAST") else 5)

    def fetch(self):
        """The results of the run, read from the side where each function's job ran: the container's copy for the lab machines, the node's copy for the node.
        Exactly that side is read, for the function's LAST batch's job (`farm ls --json`): a stale result on the other side is ignored and a result missing on the
        recorded side stays missing (`finish` reports it lost); a batch without a record is left missing like one that never reached a machine (the retry pass resubmits it
        once), a malformed machine is an error."""
        rc, blob, err = self.rem.run(f"cd {q(self.cwd + '/res')} && tar -cf - .", timeout=300)
        if rc != 0:
            raise FarmError(f"cannot fetch the results (exit {rc}): {err.strip()[:200]}")
        results = read_results(blob)
        if not self.node:
            return results
        rc, blob, err = self.node.rem.run(f"cd {q(self.node_cwd + '/res')} && tar -cf - .", timeout=300)
        if rc != 0:
            raise FarmError(f"cannot fetch the results from {self.node.name} (exit {rc}): {err.strip()[:200]}")
        on_node = read_results(blob)
        node_of = {}
        for r in self.rem.records(self.cwd, self.prefix, ids=self.job_ids):       # a resubmitted batch has several records under one name: the last one is where it ended
            m = re.search(rf"\[({BATCH_ID})\]$", r.get("name", ""))
            if m:
                node_of[m.group(1)] = r.get("node")
        chosen = {}
        for n in set(results) | set(on_node) | set(self.fn_batch):
            batch = self.fn_batch.get(n)
            if batch not in node_of:                            # no record: where it ran is unknown, so neither side is read; the retry pass resubmits it (a late record still dedups: same key)
                continue
            side = node_of[batch]
            if not side:                                        # the job never reached a machine (lost in the queue): nothing was written anywhere, the retry pass handles it
                continue
            if not isinstance(side, str):
                raise FarmError(f"the farm's record of batch {batch} names an unknown machine ({side!r})")
            src = on_node if side == self.node.name else results
            if n in src:                                        # absent on the recorded side stays absent: `finish` reports it lost
                chosen[n] = src[n]
        results = chosen
        return results

    # ---- cleanup ------------------------------------------------------------------------------------------------------------------------
    def cleanup(self):
        """Cancel this run's active jobs, delete the run folder and the upload's temporary file, and say what could not be confirmed. Returns a list of problems."""
        problems = []
        remotes = [self.rem] + ([self.node.rem] if self.node else [])     # after a signal the shared flag stays set: neither client may abort the cleanup
        was = [r.cancellable for r in remotes]
        for r in remotes:
            r.cancellable = False
        try:
            try:
                if self.submitting:
                    left = []
                    for r in self.rem.records(self.cwd, self.prefix, active=True):
                        rc, out, err = self.rem.farm(self.cwd, f"cancel --wait --timeout 60 {q(r['id'])}", timeout=100)
                        if rc != 0:
                            left.append(r["id"])
                    if left:
                        problems.append(f"jobs not confirmed cancelled: {', '.join(left)}")
                    still = [r["id"] for r in self.rem.records(self.cwd, self.prefix, active=True)]
                    if still:
                        problems.append(f"jobs still active: {', '.join(still)}")
            except FarmError as e:
                problems.append(f"cannot list or cancel this run's jobs: {e}")
            if self.created:                # the path is removed even when its creation was never acknowledged (removing a missing path succeeds)
                if problems:
                    problems.append(f"run folder kept: {self.cwd}")
                else:
                    rc, out, err = self.rem.text(f"rm -rf -- {q(self.cwd)}; test ! -e {q(self.cwd)} && {{ rmdir -- {q(self.a.runs_dir)} 2>/dev/null; true; }}", timeout=300)
                    if rc != 0:
                        problems.append(f"run folder {self.cwd} still exists (exit {rc})")
            if self.created_node:
                if problems:
                    problems.append(f"run folder kept on {self.node.name}: {self.node_cwd}")
                else:
                    rc, out, err = self.node.rem.text(f"rm -rf -- {q(self.node_cwd)}; test ! -e {q(self.node_cwd)} && {{ rmdir -- {q(self.node.runs_dir)} 2>/dev/null; true; }}", timeout=300)
                    if rc != 0:
                        problems.append(f"run folder {self.node_cwd} on {self.node.name} still exists (exit {rc})")
            if self.tmp_upload:
                rc, out, err = self.rem.text(f"rm -f -- {q(self.tmp_upload)}; test ! -e {q(self.tmp_upload)}")
                if rc != 0:
                    problems.append(f"upload file {self.tmp_upload} still exists")
            if self.tmp_upload_node:
                rc, out, err = self.node.rem.text(f"rm -f -- {q(self.tmp_upload_node)}; test ! -e {q(self.tmp_upload_node)}")
                if rc != 0:
                    problems.append(f"upload file {self.tmp_upload_node} still exists on {self.node.name}")
        finally:
            for r, c in zip(remotes, was):
                r.cancellable = c
        return problems

    # ---- the run ------------------------------------------------------------------------------------------------------------------------
    def execute(self):
        """(exit code, summary line); raises FarmError / Cancelled."""
        a, rem = self.a, self.rem
        t0 = time.monotonic()
        deadline_at = t0 + a.deadline
        if getattr(a, "local_in_window", False):
            self.check_reachable()
        self.setup_node()
        self.ensure_binary()
        self.expire_stale()
        batches = self.plan_batches(self.names)
        self.slow = 1 if a.avx2 else MIXED_CPU_SLOWDOWN
        ids = [f"b{i + 1:03d}" for i in range(len(batches))]
        self.stage(batches, 1)
        mem = a.mem
        tsecs = max(job_seconds(b, self.est, a.timeout, self.slow, getattr(a, "caps", None)) for b in batches)
        submitted_at = time.monotonic()
        group, jobs = self.submit(ids, mem, tsecs, 1)
        njobs = len(batches)
        if getattr(a, "local_in_window", False):
            self.wait_started(njobs, deadline_at, submitted_at)
        self.wait(group, jobs.values(), deadline_at)
        results = self.fetch()
        missing = [n for n in self.names if judge(results.get(n), a.timeout, self.fail_on) is None]
        if missing:
            retry, slow, lost, start_failures = self.retry_batches(batches, ids, missing)
            if retry:
                rbatches, rmem = retry
                njobs += self.retry_missing(rbatches, rmem, "missing", deadline_at)
            slow_first = self.nstaged + 1
            if slow:
                njobs += self.retry_missing(slow, mem, "time-limit jobs' missing", deadline_at)
            if lost:
                njobs += self.retry_missing(lost, mem, "lost jobs' missing", deadline_at)
            if start_failures:
                njobs += self.retry_missing(self.plan_batches(start_failures), mem,
                                            "container start failures' missing", deadline_at)
            results = self.fetch()
            if slow:
                missing = [n for n in self.names if judge(results.get(n), a.timeout, self.fail_on) is None]
                self.time_limit_again(slow, slow_first, missing)
        results, extra = self.retry_timeouts(results, deadline_at)
        njobs += extra
        recs = self.rem.records(self.cwd, self.prefix, ids=self.job_ids)
        self.report_nodes(recs)
        return self.finish(results, self.job_records(recs), njobs, time.monotonic() - t0)

    def plan_batches(self, names):
        return plan(names, self.est, self.a.min_job, min(self.a.max_jobs, MAX_ACTIVE_JOBS))

    def retry_missing(self, batches, mem, label, deadline_at):
        first = self.nstaged + 1
        ids = [f"b{first + i:03d}" for i in range(len(batches))]
        self.stage(batches, first)
        tsecs = max(job_seconds(b, self.est, self.a.timeout, self.slow, getattr(self.a, "caps", None)) for b in batches)
        if time.monotonic() >= deadline_at:
            raise FarmError(f"deadline: no time to rerun {label} functions")
        group, jobs = self.submit(ids, mem, tsecs, len(self.groups) + 1)
        self.say(f"resubmitted {label} {sum(map(len, batches))} function(s) once as {len(batches)} job(s)"
                 f" (group {group}, {mem})")
        self.wait(group, jobs.values(), deadline_at)
        return len(batches)

    def check_reachable(self):
        """--local-in-window, before anything is uploaded: probe_farm (a confirmed outage inside the local window raises FarmFull)."""
        probe_farm(self.rem, self.say, bool(os.environ.get("FUNCTEST_FARM_FAST")))

    def wait_started(self, njobs, deadline_at, since=None):
        """--local-in-window, after the submit: wait_queued on this run's jobs (FUNCTEST_FARM_TEST_FORCE_FULL / _TEST_CLOCK, TEST ONLY), its clock
        from `since` (the first submit)."""
        wait_queued(lambda: all(r.get("state") == "queued" and not r.get("started")
                                for r in self.rem.records(self.cwd, self.prefix, ids=self.job_ids)),
                    self.a.farm_wait, deadline_at,
                    self.say, f"all {njobs} job(s)", "FUNCTEST_FARM", bool(os.environ.get("FUNCTEST_FARM_FAST")), since)

    def setup_node(self):
        """`any` and `local` use the node's own copy of the files: find its paths. A node that cannot be used: `any` says so and goes on with `nfs`, `local` fails."""
        a = self.a
        if self.where == "nfs":
            return
        try:
            node = probe_node(a, Remote(a.ssh, a.node_host, self.sig, None))
        except NodeError as e:
            if self.where == "local":
                raise FarmError(f"--where local: {e}") from e
            self.say(f"the node {a.node_name} is not used for this run ({e}); going on with --where nfs (the lab machines)")
            self.where = "nfs"
            return
        self.node = node
        self.node_cwd = f"{node.runs_dir}/{self.name}"
        self.say(f"the node {node.name} takes jobs from its own copy ({node.runs_dir}, data {node.data_dir}); --where {self.where}")

    def job_records(self, records=None):
        """{batch id: farm record} of this run's jobs."""
        recs = {}
        if records is None:
            records = self.rem.records(self.cwd, self.prefix, ids=self.job_ids)
        for r in records:
            m = re.search(rf"\[({BATCH_ID})\]$", r.get("name", ""))
            if m:
                recs[m.group(1)] = r
        return recs

    def time_limit_again(self, slow, first, missing):
        """After the retry: a function still without a result whose retry job also hit the farm's time limit gets the reason the summary names."""
        recs = self.job_records()
        for i, b in enumerate(slow):
            r = recs.get(f"b{first + i:03d}", {})
            reason = str(r.get("reason") or "")
            if r.get("state") == "failed" and "time limit" in reason:
                self.timed_out.append(f"job b{first + i:03d} on {r.get('node') or '?'}")
            for n in b:
                if n in missing:
                    self.why_missing[n] = (f"retry job {r.get('id', '?')} on {r.get('node') or '?'} {r.get('state', 'not in the records')}"
                                           f"{': ' + reason[:60] if reason else ''}")

    def retry_batches(self, batches, ids, missing):
        """(again, slow, lost, start_failures): the work to resubmit once. `again`: (batches, memory) of functions from jobs that died of `out of memory`
        or that the farm has no record of, or None; `slow`: the missing functions of jobs the farm ended by its time limit, and `lost`: those of jobs
        the farm reports `lost` (their node went offline, m7-ftslow2), each as small batches ([] for none).
        `start_failures` lists the missing functions of jobs with a logged container start failure. Any other missing result is an error."""
        recs = self.job_records()
        again, slow, lost, lost_tags, hopeless, mem = [], [], [], [], [], self.a.mem
        start_failures, start_failed = [], {}
        index = {n: ids[i] for i, b in enumerate(batches) for n in b}
        for n in missing:
            r = recs.get(index[n], {})
            reason = str(r.get("reason") or "")
            if index[n] in recs and r.get("state") == "lost":
                lost.append(n)
                tag = f"job {index[n]} on {r.get('node') or '?'}{' (' + reason[:60] + ')' if reason else ''}"
                if tag not in lost_tags:
                    lost_tags.append(tag)
            elif index[n] not in recs:                                  # no record at all counts as lost, resubmitted as it was
                again.append(n)
            elif r.get("state") == "failed" and "out of memory" in reason:
                again.append(n)
                mem = bump_mem(self.a.mem)
            elif r.get("state") == "failed" and "time limit" in reason:
                slow.append(n)
                tag = f"job {index[n]} on {r.get('node') or '?'}"
                if tag not in self.timed_out:
                    self.timed_out.append(tag)
            else:
                batch = index[n]
                if r.get("state") == "done" and r.get("exit") == 0:
                    if batch not in start_failed:
                        rc, out, err = self.rem.farm(self.cwd, f"logs {q(r['id'])}")
                        start_failed[batch] = rc == 0 and bool(NODE_START_ERROR.search(f"{out}\n{err}"))
                        if start_failed[batch]:
                            self.say(f"job {r['id']} on {r.get('node') or '?'}: container start failure")
                    if start_failed[batch]:
                        start_failures.append(n)
                        continue
                hopeless.append(f"{n} (job {r.get('id', '?')} {r.get('state', 'not in the records')}: {reason[:80] or 'no result'})")
        if hopeless:
            raise FarmError("no result and no retry for: " + ", ".join(hopeless))
        if slow:
            self.say("the farm's time limit ended: " + ", ".join(t for t in self.timed_out if t.startswith("job ")) + f" ({len(slow)} function(s) without a result)")
        if lost:
            self.say("lost: " + ", ".join(lost_tags) + f" ({len(lost)} function(s) without a result)")  # where they go again is the caller's message (gatefix130)
        return ((self.plan_batches(again), mem) if again else None,
                self.plan_batches(slow) if slow else [],
                self.plan_batches(lost) if lost else [], start_failures)

    def retry_timeouts(self, results, deadline_at):
        """Return (results, jobs added). Retry clean timeouts once, one function per job.
        Submit the retries in quota-sized waves.
        Each wave shares the original deadline. Keep the first result if the rerun produces none."""
        a = self.a
        first = {n: judge(e, a.timeout, self.fail_on) for n, e in results.items() if n in self.fn_batch and re.match(r"^rc=124 ", e.get("meta", ""))}
        timed = sorted(n for n, v in first.items() if v is not None)
        if not timed:
            return results, 0
        self.say("timed out: " + ", ".join(f"{n} ({first[n][4]:.0f} s on {first[n][6]})" for n in timed))
        self.timed_out += [f"{n} on {first[n][6]}" for n in timed]
        for n in list(timed):
            ev = timeout_evidence(results[n]["out"], self.fail_on)
            if ev:
                timed.remove(n)
                self.say(f"{n} is not rerun: its timed-out output already holds {len(ev)} real failure line(s), so it stays FAILED:")
                for line in ev[:20]:
                    self.say(f"  {n}: {line}")
        if not timed:
            return results, 0
        first_caps = {n: int(META_RE.match(results[n]["meta"]).group(4)) for n in timed}
        rerun = []
        while first_caps:
            eligible = rerun_caps(first_caps, deadline_at - time.monotonic())
            for n, cap in first_caps.items():
                if n not in eligible:
                    minimum = cap + 1 + RERUN_MARGIN
                    self.say(f"{n}: no rerun: --deadline leaves less than the minimum -t {minimum}s; its timeout stands")
            if not eligible:
                break
            wave = list(eligible)[:MAX_ACTIVE_JOBS]
            caps = {n: eligible[n] for n in wave}
            self.rerun_caps.update(caps)
            secs = rerun_seconds(caps)
            self.say("rerun caps: " + ", ".join(f"{n} {caps[n]} s (was {first_caps[n]} s; -t {secs[n]}s)" for n in wave))
            self.retry_timeout_wave([[n] for n in wave], max(secs.values()), deadline_at)
            rerun.extend(wave)
            first_caps = {n: first_caps[n] for n in eligible if n not in caps}
        if not rerun:
            return results, 0
        again = self.fetch()
        for n in rerun:
            v = judge(again.get(n), a.timeout, self.fail_on)
            if v is None:
                again[n] = results[n]
                self.say(f"rerun of {n}: no result; its timeout stands")
            else:
                self.say(f"rerun of {n}: {'PASS' if v[0] else 'FAIL'} ({v[4]:.0f} s on {v[6]}{'; ' + v[3] if v[3] else ''})")
        for n, e in results.items():
            again.setdefault(n, e)
        return again, len(rerun)

    def retry_timeout_wave(self, batches, tsecs, deadline_at):
        """One wave of timeout reruns, each function alone with its raised cap (self.rerun_caps, written into its batch line)."""
        names = " ".join(q(f"res/{n}.{ext}") for (n,) in batches for ext in ("out", "meta", "time"))
        for rem, cwd, side in [(self.rem, self.cwd, "the container")] + ([(self.node.rem, self.node_cwd, self.node.name)] if self.node else []):
            rc, out, err = rem.text(f"cd {q(cwd)} && rm -f -- {names}")       # ftjob.sh skips a function whose res/F.meta exists
            if rc != 0:
                raise FarmError(f"cannot clear the timed-out results on {side} (exit {rc}): {err.strip()[:200]}")
        first_index = self.nstaged + 1
        rids = [f"b{first_index + i:03d}" for i in range(len(batches))]
        self.stage(batches, first_index)
        group, jobs = self.submit(rids, self.a.mem, tsecs, len(self.groups) + 1)
        self.say(f"rerunning {len(batches)} timed-out function(s) once, each alone (--where {self.where}, -t {tsecs}s, group {group})")
        self.wait(group, jobs.values(), deadline_at)

    def report_nodes(self, recs):
        count = {}
        events = {}
        for r in recs:
            node = r.get("node")
            if not node:
                continue
            count[node] = count.get(node, 0) + 1
            start, end = r.get("started"), r.get("ended")
            if isinstance(start, (int, float)) and isinstance(end, (int, float)) and start < end:
                events.setdefault(node, []).extend(((start, 1), (end, -1)))
        if count:
            self.say("jobs ran on: " + ", ".join(f"{n} ({c})" for n, c in sorted(count.items())))
        if events:
            peaks = {}
            for node, times in events.items():
                active = peak = 0
                for _, change in sorted(times):
                    active += change
                    peak = max(peak, active)
                peaks[node] = peak
            self.say("peak concurrent jobs by node: " + ", ".join(f"{n} ({p})" for n, p in sorted(peaks.items())))

    def finish(self, results, batches, njobs, wall):
        """(exit code, summary line) from the result files; prints the failing functions' output (all of them with -v)."""
        a, out = self.a, self.out
        verdicts = {n: judge(results.get(n), a.timeout, self.fail_on) for n in self.names}
        done = {n: v for n, v in verdicts.items() if v is not None}
        missing = sorted(n for n in self.names if n not in done)
        count = {}
        for n, verdict in done.items():
            node = batches.get(self.fn_batch[n], {}).get("node")
            if node and node == verdict[6]:
                count[node] = count.get(node, 0) + 1
        if count:
            self.say("functions by final batch node: " + ", ".join(f"{node} ({n})" for node, n in sorted(count.items())))
        for n in sorted(done, key=lambda n: (-done[n][4], n)):
            ok, checks, _, reason, secs, peak, node = done[n]
            if a.verbose or not ok:
                if a.verbose:
                    print(f"--- {n}: {'PASS' if ok else 'FAIL'} ({checks} checks, {secs:.1f} s on {node}){'; ' + reason if reason else ''}", file=out)
                else:
                    print(f"--- {n}: FAIL ({reason})", file=out)
                text = results[n]["out"]
                print(text, end="" if text.endswith("\n") else "\n", file=out)
        failed = sorted(n for n in done if not done[n][0])
        if not missing:
            self.save_times(done, results)
            self.save_results({n: [bool(done[n][0]), done[n][1]] for n in done})
        missing = [f"{n} ({self.why_missing[n]})" if n in self.why_missing else n for n in missing]
        slow = f"; timed out: {', '.join(self.timed_out)}" if self.timed_out else ""
        if missing and not failed:
            raise FarmError("no result for: " + ", ".join(missing) + slow)
        checks = sum(v[1] for v in done.values())
        peak_mb = max((v[5] for v in done.values()), default=0) // 1024
        groups = ",".join(dict.fromkeys(g for g, _ in self.groups if g)) or "?"     # m7-farmid1: the farm group ids a review asks for (`farm ls`/`farm status` find them)
        tail = f"{njobs} job(s) in group(s) {groups}, {wall:.0f} s wall"
        rev = f", rev {self.rev}" if self.rev else ""
        label, count = "FARM", f"{len(done)} function(s)"
        if self.quick is not None:      # functest_par's QUICK wording: "N of LISTED functions", the skipped count and the full run's name
            label, count = "FARM QUICK", f"{len(done)} of {self.quick[0]} functions"
            tail = f"{fp.quick_tail(self.quick, self.full)}; {tail}"
        if failed:
            bad = sum(done[n][2] for n in failed)
            names_ = ", ".join(f"{n} ({done[n][3]})" for n in failed)
            more = f"; no result: {', '.join(missing)}" if missing else ""
            return 1, f"pc-functest {label}: FAIL ({bad} of {checks} checks, {count}; {tail}{rev}); failed: {names_}{more}{slow}"
        return 0, f"pc-functest {label}: PASS ({checks} checks, {count}; {tail}, peak {peak_mb} MB{rev}){slow}"

    def save_times(self, done, results):
        path = fp.confine_times(self.a.farm_times)
        if path is None:
            self.say(f"--farm-times {self.a.farm_times} is not a file inside {fp.BUILD_DIR.resolve()}; the seconds are not kept")
            return
        samples = load_farm_samples(path)     # a --quick run measures only some functions
        for n, verdict in done.items():
            meta = META_RE.match(results[n]["meta"])
            status = "timed_out" if meta.group(1) == "124" else "completed"
            row = samples.setdefault(n, {})
            row[status] = {"seconds": round(verdict[4], 1), "cap": int(meta.group(4))}
            if status == "completed":
                row.pop("legacy", None)
        fp.save_times(path, samples)

    def save_results(self, results):
        """`functest-farm-results.json` beside the times file: {function: [passed, checks]}, to compare with a local run (`functest_par.py -v` prints the same numbers)."""
        path = fp.confine_times(self.a.farm_times)
        if path is not None:
            res = path.with_name("functest-farm-results.json")
            try:
                old = json.loads(res.read_text())
                old = old if isinstance(old, dict) else {}
            except (OSError, ValueError):
                old = {}
            fp.save_times(res, {**old, **results})

    def expire_stale(self):
        """Remove ft-* run folders over 12 hours old that no active job uses (a run killed with -9 leaves one), in the container's folder and in the node's copy."""
        sides = [(self.rem, self.a.runs_dir, "")]
        if self.node:
            sides.append((self.node.rem, self.node.runs_dir, f" on {self.node.name}"))
        for rem, runs_dir, where in sides:
            rc, out, err = rem.text(f"cd {q(runs_dir)} && for d in {self.run_prefix}*; do [ -d \"$d\" ] && [ -n \"$(find \"$d\" -maxdepth 0 -mmin +{STALE_RUN_SECS // 60})\" ] && echo \"$d\"; done; true")
            if rc != 0:
                continue
            old = [d for d in out.split() if self.run_re.match(d) and d != self.name]
            if not old:
                continue
            rc, out, err = self.rem.farm(self.a.runs_dir, "ls --json --active")      # the farm's records name the job's path as the job sees it, the same on both sides
            if rc != 0:
                continue
            try:
                busy = {str(r.get("cwd")) for r in json.loads(out)}
            except ValueError:
                continue
            for d in old:
                if f"{self.a.runs_dir}/{d}" in busy:
                    continue
                path = q(runs_dir + '/' + d)
                rc, _, _ = rem.text(f"rm -rf -- {path}; test ! -e {path}")
                self.say(f"removed the stale run folder {d}{where} (over {STALE_RUN_SECS // 3600} h old, no active job)" if rc == 0 else f"could not confirm the removal of the stale run folder {d}{where} (the next run tries again)")


def gc(a, rem):
    """Keep the newest `a.gc` binaries per kind in <data dir>/functest, remove the older ones and any upload leftover over a day old. Refused while a job
    with an mml-ft- key is active (it may be running one of them)."""
    rc, out, err = rem.farm(a.runs_dir, "ls --json --active")
    if rc != 0:
        raise FarmError(f"`farm ls --json --active` failed (exit {rc}): {(err or out).strip()[:200]}")
    try:
        busy = [r["id"] for r in json.loads(out) if str(r.get("key") or "").startswith(KEY_PREFIX)]
    except (ValueError, KeyError, TypeError) as e:
        raise FarmError(f"`farm ls --json --active` gave unparsable output: {e}") from e
    if busy:
        raise FarmError(f"--gc refused: active functest jobs: {', '.join(busy)}")
    gc_dir(a, rem, f"{a.data_dir}/functest")
    if a.where != "nfs":
        try:
            node = probe_node(a, Remote(a.ssh, a.node_host, rem.sig, None))
        except NodeError as e:
            print(f"functest_farm: gc: the node's data share is not cleaned ({e})", file=sys.stderr)
        else:
            gc_dir(a, node.rem, f"{node.data_dir}/functest", node.name)
    return 0


def gc_dir(a, rem, d, label="farm"):
    """Keep the newest `a.gc` binaries per kind in `d` (on `rem`), remove the older ones and any upload leftover over a day old."""
    rc, out, err = rem.text(f"cd {q(d)} && ls -t")
    if rc != 0:
        raise FarmError(f"cannot list {d} (exit {rc}): {err.strip()[:200]}")
    names = out.split()
    removed, kept = [], []
    seen = {"plain": 0, "san": 0}
    for n in names:
        m = BIN_RE.match(n)
        if m:
            seen[m.group(1)] += 1
            (kept if seen[m.group(1)] <= a.gc else removed).append(n)
    leftovers = [n for n in names if UP_RE.match(n)]
    if leftovers:
        rc, old, _ = rem.text(f"cd {q(d)} && find . -maxdepth 1 -name 'pc_functest-*.up-*' -mmin +1440 -printf '%f\\n'")
        removed += [n for n in old.split() if UP_RE.match(n)]
    for n in removed:
        rc, _, err = rem.text(f"rm -f -- {q(d + '/' + n)}; test ! -e {q(d + '/' + n)}")
        if rc != 0:
            raise FarmError(f"cannot remove {n}: {err.strip()[:120]}")
    print(f"functest_farm: gc: kept {len(kept)}, removed {len(removed)} in {d} ({label})" + "".join(f"\n  removed {n}" for n in removed))


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--san", action="store_true", help="the sanitizer build (build/pc-san/pc_functest): san_test's options and report pattern, no RLIMIT_AS")
    ap.add_argument("--binary", default=None, help="the pc_functest program (default build/pc/pc_functest, or build/pc-san/ with --san)")
    ap.add_argument("--times", default=None, help="the local run's seconds per function, the first run's estimates (default beside the binary: functest-times.json)")
    ap.add_argument("--farm-times", default=None, help="the farm run's seconds per function, kept after a complete run, inside build/ (default beside the binary: functest-farm-times.json)")
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help="wall-clock seconds per function, the least cap with --cap-times (default %(default)s)")
    ap.add_argument("--local-timeout", type=float, default=LOCAL_TIMEOUT, help="legacy synthetic protocol control: local-backend per-function cap (default %(default)s)")
    ap.add_argument("--local-deadline", type=float, default=LOCAL_DEADLINE, help="legacy synthetic protocol control: local-backend adaptive cap ceiling (default %(default)s)")
    ap.add_argument("--list-timeout", type=float, default=fp.LIST_TIMEOUT, help="wall-clock seconds for `--list` (default %(default)s)")
    ap.add_argument("--cap-times", default=None, metavar="FILE", help="a times file of the plain build (build/pc/functest-farm-times.json): each function's "
                    "timeout becomes --cap-factor times its seconds there, at least --timeout (make pc-san-test-farm passes it; default: --timeout for every function)")
    ap.add_argument("--cap-factor", type=float, default=CAP_FACTOR, help="with --cap-times: a function's timeout over its plain seconds (default %(default)s)")
    ap.add_argument("--deadline", type=float, default=DEADLINE, help="seconds the whole run may wait for the jobs; then they are cancelled, exit 2 (default %(default)s)")
    ap.add_argument("--min-job", type=float, default=MIN_JOB, help="estimated seconds of work per job, at least (default %(default)s)")
    ap.add_argument("--max-jobs", type=int, default=MAX_ACTIVE_JOBS,
                    help=f"at most this many planned batches (default and effective ceiling {MAX_ACTIVE_JOBS})")
    ap.add_argument("--mem", default=None, help=f"memory cap per job (default {MEM_PLAIN}, {MEM_SAN} with --san; at most {MEM_CAP})")
    ap.add_argument("--mem-gb", type=float, default=fp.MEM_GB, help="address-space cap per function in GiB for the plain build, as functest_par.py (default %(default)s)")
    ap.add_argument("--scale", type=float, default=SCALE, help="first run: local seconds times this are the estimates (default %(default)s)")
    ap.add_argument("--remote", default=REMOTE, help="user@host of the container that has `farm` (default $FARM_REMOTE or %(default)s)")
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"), help="the ssh command (default %(default)s)")
    ap.add_argument("--data-dir", default=DATA_DIR, help="persistent inputs on the container (default %(default)s)")
    ap.add_argument("--runs-dir", default=RUNS_DIR, help="per-run folders on the container (default %(default)s)")
    ap.add_argument("--avx2", action="store_true", help="require AVX2 support for every attempt")
    ap.add_argument("--no-avx2", "--any-node", dest="avx2", action="store_false",
                    help="allow jobs on CPUs without AVX2 (default)")
    ap.add_argument("--where", choices=WHERE, default="any", help="which copy of the files the jobs use, said in every submit: any = the lab machines and the node (default; the run folder and "
                    "the binary are put in both copies), nfs = the lab machines only (the share, as before the node), local = the node only (default %(default)s)")
    ap.add_argument("--node-host", default=NODE_HOST, help="user@host of the farm node, reached from this machine (default $FARM_NODE_HOST or %(default)s)")
    ap.add_argument("--node-name", default=NODE_NAME, help="the node's id in the farm (default %(default)s)")
    ap.add_argument("--node-config", default=NODE_CONFIG, help="the node's own config on the node: home_root (its copy of the farm folder) and data_root (its /farm/data) (default %(default)s)")
    ap.add_argument("--node-runs-dir", default=None, help="the run folders' parent in the node's copy (default: home_root + the --runs-dir path below /farm/home)")
    ap.add_argument("--node-data-dir", default=None, help="the data dir in the node's data share (default: data_root + the --data-dir path below /farm/data)")
    ap.add_argument("--gc", type=int, default=None, metavar="N", help="do nothing else: keep the newest N binaries per kind on the farm, remove the rest")
    ap.add_argument("--quick", action="store_true", help="the quick tier, the same selection as `functest_par.py --quick` (functest_select.py): the functions whose "
                    "sources changed since --since plus every function under --slow-over seconds in the local times file; the line says FARM QUICK and the skipped count")
    ap.add_argument("--since", default=None, metavar="REF", help="with --quick: the git ref to compare with (default: the merge base with master)")
    ap.add_argument("--slow-over", type=float, default=fp.SLOW_OVER, metavar="S", help="with --quick: skip unchanged functions slower than S seconds (default %(default)s)")
    ap.add_argument("--local-in-window", action="store_true", help="legacy synthetic protocol control; inert in the MJS CLI and does not opt into local execution")
    ap.add_argument("--farm-wait", type=float, default=FARM_WAIT, metavar="S", help="legacy synthetic protocol control: queued-wait limit, at least the default (%(default)g)")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every function's output, not only a failure's")
    a = ap.parse_args(argv)
    if (a.since is not None or a.slow_over != fp.SLOW_OVER) and not a.quick:
        ap.error("--since and --slow-over need --quick")
    check_farm_wait(ap, a, "FUNCTEST_FARM")
    if a.slow_over < 0:
        ap.error("--slow-over must not be negative")
    for opt in ("remote", "node_host"):
        if not HOST_RE.match(getattr(a, opt)):
            ap.error(f"--{opt.replace('_', '-')} {getattr(a, opt)[:40]!r}: expected user@host")
    for opt in ("data_dir", "runs_dir", "node_data_dir", "node_runs_dir"):
        if getattr(a, opt) is None:
            continue
        v = getattr(a, opt)
        if not PATH_RE.match(v) or ".." in v or v.endswith("/") or "//" in v:
            ap.error(f"--{opt.replace('_', '-')} {v[:40]!r}: expected an absolute path of plain names")
    a.mem = a.mem or (MEM_SAN if a.san else MEM_PLAIN)
    if not SIZE_RE.match(a.mem) or mem_bytes(a.mem) > mem_bytes(MEM_CAP):
        ap.error(f"--mem {a.mem[:20]!r}: expected a size such as 256M, at most {MEM_CAP}")
    if a.gc is not None and a.gc < 1:
        ap.error("--gc N: N must be at least 1")
    # finite as well as positive (review r1 of m7-fttimeout4fix): `inf` would disable a timeout, `nan` passes `<= 0` and breaks caps_for
    positive = (a.min_job, a.timeout, a.deadline, a.local_timeout, a.local_deadline, a.scale, a.cap_factor)
    if not all(math.isfinite(v) and v > 0 for v in positive) or a.max_jobs < 1 or a.max_jobs > 64 \
            or not (math.isfinite(a.mem_gb) and a.mem_gb >= 0):
        ap.error("--min-job, --timeout, --deadline, --local-timeout, --local-deadline, --scale and --cap-factor must be finite and positive, "
                 "--max-jobs 1..64, --mem-gb finite and not negative")
    a.ssh = shlex.split(a.ssh)
    return a


def run_local(a, names, binary, mem, quick, fail_on, san_env, full, why):
    """--local-in-window, inside the window, when the farm cannot give a verdict in time: functest_par's runner on this machine (it nices each child to 19),
    at most LOCAL_JOBS jobs, its times file beside the binary; (exit code, line), the line's label LOCAL instead of FARM and `why` added in its parentheses."""
    jobs = min(LOCAL_JOBS, fp.clamp_jobs(LOCAL_JOBS))
    print(f"functest_farm: local window ({why}), running locally -j {jobs}", file=sys.stderr, flush=True)
    times_file = fp.confine_times(a.times or binary.parent / "functest-times.json")
    if times_file is None:
        print(f"functest_farm: --times {a.times} is not a file inside {fp.BUILD_DIR.resolve()}", file=sys.stderr)
        return 2, None
    # the local policy, not the farm's (review r1 of m7-fttimeout4): --local-timeout and caps from it, at most --local-deadline
    caps = caps_for(names, load_farm_estimates(a.cap_times), a.local_timeout, a.cap_factor, a.local_deadline) if a.cap_times else {}
    os.environ.update(san_env)
    try:
        with fp.Supervisor() as sup:
            code, line = fp.run(sup, names, binary, jobs, a.local_timeout, mem, a.verbose, times_file, quick=quick, fail_on=fail_on, full=full, caps=caps)
    except OSError as e:
        print(f"functest_farm: local run: {e}", file=sys.stderr)
        return 2, None
    if line is None:
        return 130, None
    line = line.replace("pc-functest QUICK:", "pc-functest LOCAL QUICK:", 1).replace("pc-functest:", "pc-functest LOCAL:", 1)
    return code, with_reason(line, why)


def with_reason(line, why):
    """`pc-functest LOCAL: PASS (N checks, M function(s))...` -> `... M function(s); why)...`: the reason inside the verdict's first parentheses."""
    start, depth = line.find("("), 0
    if start < 0:
        return line
    for i in range(start, len(line)):
        depth += {"(": 1, ")": -1}.get(line[i], 0)
        if depth == 0:
            return f"{line[:i]}; {why}{line[i:]}"
    return line


def legacy_main(argv=None):
    farm_gate.require()
    a = parse(argv)
    sig_ = Signals()
    if a.gc is not None:
        try:
            with sig_:
                return gc(a, Remote(a.ssh, a.remote, sig_, None))
        except Cancelled:
            return 130
        except FarmError as e:
            print(f"functest_farm: {e}", file=sys.stderr)
            return 2
    build = "build/pc-san" if a.san else "build/pc"
    binary = Path(a.binary or ROOT / build / "pc_functest")
    if not os.access(binary, os.X_OK):
        print(f"functest_farm: {binary} is not built (make {'pc-san' if a.san else 'pc'})", file=sys.stderr)
        return 2
    a.farm_times = a.farm_times or str(binary.parent / "functest-farm-times.json")
    local_times = fp.load_times(a.times or binary.parent / "functest-times.json")
    san_env, fail_on = {}, None
    if a.san:
        import san_test     # noqa: PLC0415    (its import pulls in the PC test helpers; only the sanitizer run needs them)
        env = san_test.environment()
        san_env = {k: env[k] for k in ("ASAN_OPTIONS", "UBSAN_OPTIONS")}
        fail_on = san_test.SANITIZER_REPORT
    mem = 0 if a.san else int(a.mem_gb * (1 << 30))
    with fp.Supervisor() as sup:
        names, why = fp.discover(sup, binary, a.list_timeout, mem)
    if names is None:
        if sup.signum:
            print("functest_farm: interrupted", file=sys.stderr)
            return 130
        print(f"functest_farm: {why}", file=sys.stderr)
        return 2
    bad = [n for n in names if not NAME_RE.match(n)]
    if bad:
        print(f"functest_farm: function names a farm job cannot take: {', '.join(bad[:5])}", file=sys.stderr)
        return 2
    quick, full = None, "make pc-san-test-farm" if a.san else "make pc-test-farm"
    if a.quick:
        listed = len(names)
        names, skipped, why = fp.quick_names(names, local_times, a.since, a.slow_over, who="functest_farm")
        quick = (listed, skipped, why)
        if not names:
            print(f"pc-functest FARM QUICK: PASS (0 checks, 0 of {listed} functions; {fp.quick_tail(quick, full)}; nothing to run)")
            return 0
    sha = sha256_file(binary)
    a.caps = caps_for(names, load_farm_estimates(a.cap_times), a.timeout, a.cap_factor, a.deadline) if a.cap_times else {}
    est = load_estimates(names, load_farm_estimates(a.farm_times), local_times, a.scale)
    kind = "san" if a.san else "plain"
    code, line, problems = 2, None, []
    tag = servbot_tag()
    try:
        check_tag(KEY_PREFIX, tag)
    except FarmError as e:
        print(f"functest_farm: {e}", file=sys.stderr)
        return 2
    with sig_:
        rem = Remote(a.ssh, a.remote, sig_, None)
        run = Run(a, rem, sig_, names, binary, sha, kind, est, fail_on, san_env, tag=tag, quick=quick, full=full, rev=binary_rev(binary, sha))
        full_why, code, line, why = None, 2, None, None
        try:
            code, line = run.execute()
        except Cancelled:
            code = 130
        except FarmFull as e:
            full_why = str(e)
        except FarmError as e:
            print(f"functest_farm: {e}", file=sys.stderr)
            code, why = 2, str(e)
        finally:
            problems = run.cleanup()
    for p in problems:
        print(f"functest_farm: cleanup: {p}", file=sys.stderr)
    if problems:                        # an interrupt does not hide an unconfirmed cleanup: 130 only when the cleanup was confirmed
        if code == 130:
            print("functest_farm: interrupted, and NOT everything was cleaned up (see above); exit 2", file=sys.stderr)
        if line:
            print(f"functest_farm: the verdict was: {line}", file=sys.stderr)
        code, line, why = 2, None, "cleanup not confirmed: " + "; ".join(problems)
    elif full_why is not None:          # this run's jobs are cancelled (the cleanup above): the same functions here, if the window is still open
        try:
            inside, reason = window()
        except FarmError as e:
            inside, reason = False, str(e)
        if inside:
            code, line = run_local(a, names, binary, mem, quick, fail_on, san_env, full, full_why)
        else:
            print(f"functest_farm: {full_why}, but the window closed before the local run ({reason}): no local run", file=sys.stderr)
            code, line, why = 2, None, f"{full_why}, the local window closed"
    if code == 130:
        print("functest_farm: cancelled", file=sys.stderr)
        return 130
    if line:
        print(line)
    elif code == 2:
        try:
            inside, reason = window()
        except FarmError as e:
            inside, reason = False, str(e)
        if inside:
            print(f"functest_farm: no verdict; {reason}: one local `make pc-test-quick` only if the farm cannot give a verdict or its wait is over 30 min "
                  "(docs/lane-rules.md, \"Farm first\"); else retry the farm", file=sys.stderr)
        else:
            print(f"functest_farm: no verdict; {reason}: no local run, retry the farm later", file=sys.stderr)
        # m7-tiptest1: the stdout line tools/ci_local.sh reads (neither PASS nor FAIL: the orchestrator's automerge tests the tip again)
        print(f"pc-functest FARM: NO VERDICT: {' '.join(str(why or 'see the lines above').split())[:300]}", flush=True)
    return code


# MJS production entry. The legacy implementation above is test-only history.
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite as mjs_suite  # noqa: E402
import tip_policy
import functest_mjs as mjs_binary  # noqa: E402


def mjs_worker(payload):
    import base64
    spec = json.loads(base64.urlsafe_b64decode(payload).decode())
    names = spec['names']
    if not names or any(not NAME_RE.fullmatch(n) for n in names) or len(names) != len(set(names)):
        raise ValueError('invalid batch names')
    san = spec['san']
    if 'binary' in spec:
        binary = Path(spec['binary'])
        if (binary.parent.parent != mjs_binary.RUNS or binary.is_symlink()
                or not BIN_RE.fullmatch(binary.name)
                or build_rev.sha256_file(binary) != spec['sha256']):
            raise ValueError('invalid house binary/hash')
    else:
        # Compatibility for older committed callers; new batches supply the one
        # verified build instead of building separately for each function group.
        subprocess.run(['nice', 'make', 'all', 'pc-san' if san else 'pc'], check=True)
        binary = ROOT / ('build/pc-san' if san else 'build/pc') / 'pc_functest'
    fail_on = None
    if san:
        import san_test
        os.environ.update(san_test.environment())
        fail_on = san_test.SANITIZER_REPORT
    mem = 0 if san else int(spec['mem_gb'] * (1 << 30))
    with fp.Supervisor() as sup:
        available, why = fp.discover(sup, binary, 60, mem)
        if available is None or not set(names) <= set(available):
            raise ValueError('batch differs from committed binary: ' + str(why))
        code, line = fp.run(sup, names, binary, min(16, max(1, int(os.environ.get('MJS_CPUS', '8')))),
                            spec['timeout'], mem, spec['verbose'], binary.parent / 'functest-times.json',
                            fail_on=fail_on, caps=spec['caps'])
    print(line or 'pc-functest: interrupted', flush=True)
    print('mjs-ft-batch: ' + json.dumps({'names': names, 'code': code, 'summary': line,
          'node': os.environ.get('MJS_NODE', '?'), 'cpus': os.environ.get('MJS_CPUS', '?')}), flush=True)
    return code


# A portable batch's PASS summary as functest_par.run prints it: `pc-functest: PASS (N checks, M function(s))`, optionally with
# `; rerun alone after a timeout: NAME PASS S s, ...` before the closing parenthesis (a function that hit its cap and passed alone;
# m7-ftrerun1: MJS 261213-063652-1981e2 was refused for the suffix).
BATCH_PASS_RE = re.compile(r'pc-functest: PASS \((\d+) checks, (\d+) function\(s\)(?:; rerun alone after a timeout: (.+))?\)')
BATCH_RERUN_RE = re.compile(r'(\w+) (PASS|FAIL) \d+ s')


def batch_pass_checks(summary, names):
    """The check count of a batch's PASS summary, or None when it is not a valid PASS for exactly `names`: the function count must
    equal the batch's, at least one check, and every rerun it names must be one of the batch's functions and say PASS."""
    match = BATCH_PASS_RE.fullmatch(summary or '')
    if not match or int(match[1]) < 1 or int(match[2]) != len(names):
        return None
    if match[3] is not None:
        reruns = match[3].split(', ')
        for rerun in reruns:
            part = BATCH_RERUN_RE.fullmatch(rerun)
            if not part or part[2] != 'PASS' or part[1] not in names:
                return None
        if len({r.split(' ', 1)[0] for r in reruns}) != len(reruns):
            return None
    return int(match[1])


def mjs_parse(argv):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--san', action='store_true')
    ap.add_argument('--binary')
    ap.add_argument('--times')
    ap.add_argument('--quick', action='store_true')
    ap.add_argument('--since')
    ap.add_argument('--slow-over', type=float, default=fp.SLOW_OVER)
    ap.add_argument('--timeout', type=float, default=fp.TIMEOUT)
    ap.add_argument('--list-timeout', type=float, default=fp.LIST_TIMEOUT)
    ap.add_argument('--mem-gb', type=float, default=fp.MEM_GB)
    ap.add_argument('--cap-times')
    ap.add_argument('--cap-factor', type=float, default=CAP_FACTOR)
    ap.add_argument('--deadline', type=float, default=14400)
    tip_policy.options(ap)
    ap.add_argument('--max-jobs', type=int, default=4)
    ap.add_argument('-j', '--jobs', type=int, default=8)
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--local', action='store_true', help='explicitly select the local backend (run heavy batches inside an MJS job)')
    ap.add_argument('--local-in-window', action='store_true', help=argparse.SUPPRESS)
    ap.add_argument('--mjs-worker', help=argparse.SUPPRESS)
    ap.add_argument('--only', action='append', default=[], help='select an exact registered function (repeatable)')
    ap.add_argument('--non-portable', action='store_true', help='house-only batch comparison or runtime constraint')
    ap.add_argument('--send-raw', action='store_true',
                    help='send portable batches the unstripped, uncompressed binary (the form before m7-shrinkbin1; comparison runs)')
    a = ap.parse_args(argv)
    if (a.since is not None or a.slow_over != fp.SLOW_OVER) and not a.quick:
        ap.error('--since and --slow-over need --quick')
    if not math.isfinite(a.slow_over) or a.slow_over < 0:
        ap.error('--slow-over must be finite and nonnegative')
    if not all(math.isfinite(v) and v > 0 for v in (a.timeout, a.list_timeout, a.deadline, a.cap_factor)):
        ap.error('timeouts and cap factor must be finite and positive')
    if not 1 <= a.max_jobs <= 4 or not 1 <= a.jobs <= 16 or not math.isfinite(a.mem_gb) or a.mem_gb < 0:
        ap.error('--max-jobs 1..4, --jobs 1..16, --mem-gb finite and nonnegative')
    return a


def main(argv=None):
    import base64
    a = mjs_parse(argv)
    staged = None
    staged_in_use = False
    deadline = tip_policy.Budget(a.deadline, a.queue_wait_cap)
    try:
        if a.mjs_worker:
            return mjs_worker(a.mjs_worker)
        if a.local:
            if not mjs_binary.mjs_host.inside_job():
                raise ValueError('--local is an explicit in-job backend; run it inside an MJS job')
        else:
            mjs_binary.mjs_host.require_caller('tools/pc/functest_farm.py')
        binary = Path(a.binary or ROOT / ('build/pc-san' if a.san else 'build/pc') / 'pc_functest')
        standard_binary = ROOT / ('build/pc-san' if a.san else 'build/pc') / 'pc_functest'
        local_reason = 'requested' if a.local else None
        if not local_reason and binary.resolve() != standard_binary.resolve():
            local_reason = 'custom binary'
        if not local_reason:
            try:
                rev = mjs_suite.committed(ROOT)
            except ValueError:
                local_reason = 'uncommitted work'
            if not local_reason and not mjs_suite.reachable():
                local_reason = 'MJS unavailable'
        if local_reason and not a.local:
            raise ValueError(f'MJS GAP: {local_reason}; function-test batches are MJS jobs only '
                             '(user 2026-12-01 22:11); report it')
        times = fp.confine_times(a.times or binary.parent / 'functest-times.json')
        if times is None:
            raise ValueError('times must be inside build/')
        fail_on, env = None, {}
        if a.san:
            import san_test
            env, fail_on = san_test.environment(), san_test.SANITIZER_REPORT
        os.environ.update(env)
        mem = 0 if a.san else int(a.mem_gb * (1 << 30))
        if not local_reason:
            # Build before discovery: a missing/stale binary must not become a
            # local test run, nor be rebuilt once per submitted batch.
            binary = mjs_binary.ensure_binary(binary, rev, san=a.san, timeout=deadline, priority=a.priority)
            names = mjs_binary.prepared_names(binary, rev, san=a.san)
        else:
            with fp.Supervisor() as sup:
                names, why = fp.discover(sup, binary, a.list_timeout, mem)
            if names is None:
                raise ValueError(str(why))
        if a.only:
            if len(a.only) != len(set(a.only)) or not set(a.only) <= set(names):
                raise ValueError('--only names must be unique registered functions')
            names = [n for n in names if n in a.only]
        quick = None
        if a.quick:
            listed = len(names)
            names, skipped, why = fp.quick_names(names, fp.load_times(times), a.since, a.slow_over)
            quick = (listed, skipped, why)
        caps = caps_for(names, load_farm_estimates(a.cap_times), a.timeout, a.cap_factor, a.deadline) if a.cap_times else {}
        if local_reason:
            print('functest_mjs: local backend: ' + local_reason, flush=True)
            with fp.Supervisor() as sup:
                code, line = fp.run(sup, names, binary, a.jobs, a.timeout, mem, a.verbose, times,
                                    quick=quick, fail_on=fail_on, caps=caps)
            print(line or 'pc-functest: interrupted', flush=True)
            return code
        if not names:
            print('pc-functest MJS: NO VERDICT (empty selection)', flush=True)
            return 2
        if any(not NAME_RE.fullmatch(n) for n in names) or len(names) != len(set(names)):
            raise ValueError('invalid or duplicate function names')
        portable = not (a.non_portable or (not a.san and a.mem_gb > 5))
        # Reserve 1 GiB for Python/runtime overhead. Split portable work into
        # more batches when each job fits fewer children than a house job.
        portable_cpus = a.jobs if a.san else (min(a.jobs, max(1, int(5 / a.mem_gb))) if a.mem_gb else 1)
        batch_limit = a.max_jobs * max(1, a.jobs // portable_cpus) if portable else a.max_jobs
        # Keep longest-first packing: a dominant function bounds its own batch.
        estimates = {n: fp.load_times(times).get(n, 1) for n in names}
        batches = plan(names, estimates, 1, min(batch_limit, len(names)))
        payloads = []
        for batch in batches:
            spec = dict(names=batch, san=a.san, timeout=a.timeout, mem_gb=a.mem_gb,
                        verbose=a.verbose, caps={n: caps[n] for n in batch if n in caps})
            if a.san:
                spec.update(mem_gb=0, asan_options=env['ASAN_OPTIONS'], ubsan_options=env['UBSAN_OPTIONS'])
            payloads.append(base64.urlsafe_b64encode(json.dumps(spec).encode()).decode())
        command = ['.venv/bin/python', 'tools/pc/functest_farm.py', '--mjs-worker', '{}']
        # only a portable batch uploads the binary: house batches read the staged copy at home (m7-shrinkbin1 r2)
        staged = mjs_binary.stage_binary(binary, rev, san=a.san, shrink=portable and not a.send_raw)
        if a.san and portable:
            print('functest_mjs: portable sanitizer batches use the build runtime image', flush=True)
        token = secrets.token_hex(8)
        remaining = payloads
        summaries = []
        groups = []
        for attempt in range(2):
            budget = int(deadline.run)
            if budget < 1:
                raise ValueError('deadline exhausted before retry')
            limit = max(1, budget // 2) if attempt == 0 else budget
            key = f'mml-ft-{rev}-{token}-a{attempt}'
            # Even an unconfirmed submit may have queued a job. A waiter error
            # cannot prove that MJS no longer needs the submitter's input.
            staged_in_use = True
            if not (portable and attempt == 0):
                remaining = mjs_binary.house_payloads(staged, remaining, rev=rev)
            mjs_binary.submitting(staged, remaining, key=key)
            if portable and attempt == 0:
                group = mjs_binary.submit_portable(rev, staged, remaining, cpus=portable_cpus, timeout=limit, key=key, priority=a.priority)
            else:
                group = mjs_suite.submit_map(rev, command, remaining, cpus=a.jobs, timeout=limit,
                            memory='12G' if attempt == 0 else '24G', key=key, name='functest', priority=a.priority)
            mjs_binary.submitting(staged, remaining, key=key, group=group)
            groups.append(group)
            print('functest_mjs: group ' + group, flush=True)
            result = mjs_suite.wait_group(group, deadline)
            if not mjs_binary.terminal_group(result):
                raise ValueError('group still needs staged input: ' + group)
            staged_in_use = False
            for directory in mjs_binary.house_directories(remaining):
                mjs_binary.remove_copy(directory)
            retry = []
            if sorted(j.get('item','') for j in result['jobs']) != sorted(remaining):
                raise ValueError('group item coverage differs from submitted batches')
            for job in result['jobs']:
                log = subprocess.check_output(['mjs', 'logs', job['id']], text=True, timeout=60)
                records = re.findall(r'^mjs-ft-batch: (.+)$', log, re.M)
                if attempt == 0 and mjs_suite.retryable(job):
                    retry.append(job['item'])
                    print(f"functest_mjs: retry {job['id']}: {job.get('reason') or job.get('exit')}", flush=True)
                    continue
                if len(records) == 1:
                    failed_record = json.loads(records[0])
                    expected_names = json.loads(base64.urlsafe_b64decode(job['item']))['names']
                    if (job['state'] == 'failed' and job['exit'] == 1 and failed_record.get('code') == 1
                            and failed_record.get('names') == expected_names
                            and re.fullmatch(r'pc-functest: FAIL \(.*\)(?:; failed: .+)?', failed_record.get('summary') or '')):
                        # the stripped binary's frames get file:line from the debug file kept home (m7-shrinkbin1)
                        print(mjs_binary.symbolize(log[-12000:], staged.parent))
                        print(f"pc-functest MJS: FAIL (group {group}; job {job['id']}; rev {rev})", flush=True)
                        return 1
                if job['state'] != 'done' or job['exit'] != 0 or len(records) != 1:
                    print(mjs_binary.symbolize(log[-12000:], staged.parent))
                    raise ValueError('batch failed or no unique strict verdict: ' + job['id'])
                record = json.loads(records[0])
                expected = json.loads(base64.urlsafe_b64decode(job['item']))['names']
                if record['code'] != 0 or record['names'] != expected or batch_pass_checks(record['summary'], expected) is None:
                    raise ValueError('invalid batch verdict: ' + job['id'])
                summaries.append(record)
            if not retry:
                break
            remaining = retry
        got = [n for r in summaries for n in r['names']]
        if sorted(got) != sorted(names):
            raise ValueError('missing or duplicate batch coverage')
        checks = sum(batch_pass_checks(r['summary'], r['names']) for r in summaries)
        print(f"pc-functest MJS{' QUICK' if quick else ''}: PASS ({checks} checks, {len(names)} function(s); groups {','.join(groups)}; rev {rev})")
        return 0
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print('functest_mjs: NO VERDICT: ' + str(error), file=sys.stderr)
        return 2
    finally:
        if staged is not None:
            if staged_in_use:
                print('functest_mjs: retained input until group is terminal: ' + str(staged), flush=True)
            else:
                mjs_binary.remove_copy(staged.parent)


if __name__ == "__main__":
    sys.exit(main())
