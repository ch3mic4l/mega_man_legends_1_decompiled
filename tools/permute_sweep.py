#!/usr/bin/env python3
"""Many committed MJS `tools/permute_farm.py` runs over a pool, with a resumable ledger (docs/commands.md).

The default client uses MJS status/key resolution/cancel and shared result collection; no node copies. The explicit custom-client seam retains the old synthetic protocol controls below.

  .venv/bin/python tools/permute_sweep.py POOL --ledger LEDGER.tsv [--jobs 24] [--seeds 1] [--where any] [--time 25m] [--deadline 1800]
                                          [--cores 8] [--mem 1G] [--queue-wait S] [--work DIR] [--prepare-slots 8] [--attempts 2]
  .venv/bin/python tools/permute_sweep.py --status --ledger LEDGER.tsv

POOL: one `- unit:function` line per function (a brief's `## Retry pool` list; `unit` is the segment as the briefs write it: `main`, `st1a`,
`shl_06`, `support`), other lines ignored; `- unit:function start=PATH` (PATH relative to POOL) starts that function's rows from PATH, e.g. a
first round's best `output-*/source.c`, through `permute_farm.py --seed PATH` (ledger column `startfile`). Each function runs `--seeds K` times (K rows `unit:function#k`; the permuter picks fresh random seeds
in every run, so two runs of one function search different sequences). The segment is resolved to the one objdiff unit that has the function
(`--unit` for permute_farm); a function no unit of that segment has is a `failed` row (`no unit`).

Each row is one client, `permute_farm.py FUNC --unit U --time T --deadline D --cores C --mem M --where W --workdir ATTEMPT` under `nice`, in a
session of its own, its output in `ATTEMPT/client.log`. ATTEMPT = `WORK/<ledger name>-<path hash>/<row percent-encoded>/a<N>`: one folder per ledger,
row and attempt, never reused, recorded in the ledger before the process starts; the process waits at a gate until its pid is recorded too. `--jobs N` clients at once (default 24); at most `--prepare-slots` (default 8) of them
before their submit at a time: the local preparation (cpp, cc1, import.py: the build-parallelism rule) and the staging over ssh (the farm's
sshd drops connections when dozens of clients stage at once); a client leaves that phase when it prints its job id. The farm rules are permute_farm's own (docs/commands.md, its row): its keys (`mml-pm-...@TASK`), its run folder,
uploads and cleanup on every exit path. `--deadline` above 1800 is refused (the sweep rule of 2026-11-19).

The ledger (TSV, rewritten atomically after every change, one sweep at a time under `LEDGER.lock`): per row the state, the client pid, the farm
job id(s) as soon as the client prints them, start and end, the best score (`0` a hit, `none` nothing better than the start), the result
folder, the attempts, a note and the attempt folder. States: `pending`, `running` (a client, or a recorded job whose end is not known yet), `done`, `failed`
(retried on a rerun while attempts are left), `stopped` (ended by a signal with the cleanup confirmed; a rerun runs it again).

A failed job is a finished attempt (m7-sweepretry1): when a row's job has no whole result to collect and its status shows a final state that is
not success (`failed`, `cancelled`, `lost`), the attempt is recorded in the row's `fails` column (`a<N> job ID ...: job state S (reason): first
error line of its log`, attempts joined by ` || `) and the row is launched again in the same run, in a new folder under a new submit key, while
its attempts are below `--attempts`; past that it is `failed` for good (`final: out of attempts` in its note). A job still active keeps its row
`running`. A state this sweep does not know, or a status that cannot be read, is no answer: the row stays `running` (a `GAP:` line is printed for
an unknown state), never relaunched and never `done`. A whole collected result is `done` whatever the status says.

Resumable: a rerun skips `done` rows and rows out of attempts. A `running` row from a sweep that died (kill -9) is adopted: its client, still
alive in its own session, is watched through its log until it ends; a client that is gone leaves its log: the result line decides, else the
recorded job is collected (`permute_farm.py --collect JOB --out <result>`: `partial` = no job.txt yet, asked again while the farm shows the job
active, settled from the partial package once it ended; gone and ended = `failed`, run again; exit 2, or a farm status that cannot be read = no
answer: the job id stays, asked again, at most `--collect-tries` times). An adopted client is known by its argv (`[gate] [nice -n 10] python CLIENT
... --workdir ATTEMPT`, CLIENT the sweep's client file by its real path, a relative CLIENT or `--workdir` of an older launcher resolved against the
process's cwd), this user's uid and the (uid, start time) it had when adopted (a pid reused since is never polled as it nor signalled), never by a
substring. A row recorded without its pid (the sweep died at the launch) has its gated client stopped only when its whole argv is the one this sweep
builds for that row (the gate, nice, python, client, function and every option; pinned by its start time and a pidfd); other processes that name the
folder, a gate with another function or other options among them, are reported in the row's note and left alone (a gate gives up on its own), and
the row runs again in a new folder.

Safe to stop: SIGINT/SIGTERM stops new launches and sends SIGTERM to every client (each cancels its own job and deletes its folders); a client
that ends without a confirmed cleanup, or one adopted job, is cancelled here (`farm cancel --wait --timeout 60 ID`, then `farm status` must show
it `cancelled`: `stopped`); a client whose job had already ended done fetches its result (`done`) or keeps its folder (not `cancelled`: such a row is never cancelled here, whatever the farm status says, and keeps its job id for collection); a job that
ended another way first is
left `running` with its id for the next run to collect. A row whose job could not be confirmed ended stays `running` with its job id (the ledger keeps it until a terminal state), and the
exit is 2. A client gone during its submit (its log names the attempt's key, announced before `farm run`, and no id for it) leaves the key in the
row (`key`: KEY RUNFOLDER): its job is found by the key in the farm's records before it is collected or cancelled, never run again while unresolved.
`--status` prints the counts per state, the hits, the active jobs and the failed rows with their reasons (the note and each recorded attempt).

Exit 0 every row reached `done` or `failed` (see the ledger), 2 setup error, a stop that left a recorded job unconfirmed, or rows left `running` after
`--collect-tries` inconclusive collects, 130 stopped cleanly.
Tests: `tests/test_permute_sweep.py` (a fake client and a fake ssh/farm; no real farm).
"""
import argparse
import csv
import datetime
import fcntl
import hashlib
import io
import os
import re
import shlex
import signal
import subprocess
import sys
import time
import urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import farm_gate  # noqa: E402

FIELDS = ["row", "unit", "func", "seed", "objunit", "state", "pid", "job", "jobs", "start", "end", "score", "result", "attempts", "note", "work", "key",
          "startfile", "fails"]
POOL_RE = re.compile(r"^\s*-?\s*([A-Za-z0-9_]+):([A-Za-z_][A-Za-z0-9_]*)(?:\s+start=(\S+))?\s*$")
JOB_SUBMIT_RE = re.compile(r"permute_farm: job (\S+) submitted")
JOB_RESUB_RE = re.compile(r"permute_farm: resubmitted once: job (\S+)[,;]")
# the key a client announces before each `farm run` (m7-checkhard2): a submit whose reply a signal cut short is found by it
KEY_RE = re.compile(r"^permute_farm: submitting attempt (\d+) as key (\S+) in (\S+)$", re.M)
BEST_RE = re.compile(r"^permute: best result: (\S+)/source\.c \(permuter score (\d+)\)", re.M)
NONE_RE = re.compile(r"^permute: no output written", re.M)
# the client kept its run folder for `--collect` after a signal (its job ended done, its state was uncertain, or its submit is unconfirmed): never
# cancelled by the sweep (m7-checkhard2, permsweep1fix3 P2)
KEPT_RE = re.compile(r"^permute_farm: interrupted; .*\bkept\b.*not cancelled; exit 2$", re.M)
PREP_RE = re.compile(r"^permute: \S+ \(.*\): permuter directory (\S+)", re.M)
COLLECT_RE = re.compile(r"^\S+ (\S+) score (\d+|none)( partial)?$", re.M)
MAX_DEADLINE = 1800
ACTIVE = frozenset(("queued", "starting", "running"))
# a job's final states that are not success (m7-sweepretry1): a finished attempt, relaunched while attempts are left
FAILED_FINAL = frozenset(("failed", "cancelled", "lost"))
ERROR_LINE_RE = re.compile(r"error|No such file|Traceback|fatal|FAILED|cannot ", re.I)
# the launch gate: the client's process waits for GO (written once its pid is in the ledger), so a sweep that dies between the process creation and
# that record leaves a client that never started its work (it gives up after the gate wait; the next sweep stops it and launches a new attempt)
GATE = ('go=$1; n=$2; shift 2; i=0; while [ ! -e "$go" ]; do i=$((i+1)); if [ "$i" -gt "$n" ]; then '
        'echo "permute_sweep: the sweep never released this launch; not started" >&2; exit 97; fi; sleep 0.1; done; exec "$@"')


def now():
    return datetime.datetime.now().strftime("%Y-%m-%dT%H:%M:%S")


def say(msg):
    print(f"permute_sweep: {msg}", file=sys.stderr, flush=True)


# --- the pool and the ledger ----------------------------------------------------------------------------

def read_pool(path, starts=None):
    """[(segment, function)] of the pool; with a dict `starts`, also {(segment, function): absolute path} of the lines that
    name a start (`- unit:function start=PATH`, PATH relative to the pool file): a second round from a first round's
    `output-*/source.c`, passed to the client as `permute_farm.py --seed PATH`."""
    out, seen = [], set()
    for line in Path(path).read_text().splitlines():
        m = POOL_RE.match(line)
        if m and (m.group(1), m.group(2)) not in seen:
            seen.add((m.group(1), m.group(2)))
            out.append((m.group(1), m.group(2)))
            if m.group(3) and starts is not None:
                starts[(m.group(1), m.group(2))] = str((Path(path).parent / m.group(3)).resolve())
    return out


def resolve_units(root, pairs):
    """{(segment, func): objdiff unit name or None}: the one unit of the segment whose expected object has the function."""
    import diff
    units = diff.load_units(root)
    syms = {}
    got = {}
    for seg, func in pairs:
        found = []
        for u in units:
            if u["name"].split("/")[0] != seg:
                continue
            t = Path(root) / u["target"]
            if t not in syms:
                syms[t] = diff.function_symbols(t) if t.is_file() else set()
            if func in syms[t]:
                found.append(u["name"])
        got[(seg, func)] = found[0] if len(found) == 1 else None
    return got


class Ledger:
    def __init__(self, path):
        self.path = Path(path)
        self.rows = {}
        if self.path.exists():
            with open(self.path, newline="") as f:
                for r in csv.DictReader(f, delimiter="\t"):
                    self.rows[r["row"]] = {k: r.get(k, "") or "" for k in FIELDS}

    def save(self):
        buf = io.StringIO()
        w = csv.DictWriter(buf, FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        for r in self.rows.values():
            w.writerow(r)
        tmp = self.path.with_name(self.path.name + ".tmp")
        with open(tmp, "w") as f:
            f.write(buf.getvalue())
            f.flush()
            os.fsync(f.fileno())
        os.replace(tmp, self.path)

    def set(self, row, **kw):
        self.rows[row].update({k: str(v) for k, v in kw.items()})
        self.save()


# --- the farm (only to cancel and confirm a job a client left) ------------------------------------------

class Farm:
    def __init__(self, ssh, remote):
        import functest_farm as ff
        self.ff = ff

        class NoSig:
            num = 0
        self.rem = ff.Remote(shlex.split(ssh), remote, NoSig(), None)
        self.rem.cancellable = False

    def state(self, job):
        """(ended, state): ended True when the farm shows `job` ended (or has forgotten it: state None), False while it is active, None when the farm
        cannot be read."""
        try:
            r = self.rem.statuses("/", [job]).get(job)
        except self.ff.FarmError as e:
            say(f"farm status {job}: {e}")
            return None, None
        if r is None:
            return True, None
        if not isinstance(r, dict):
            say(f"farm status {job}: not a record")
            return None, None
        return not (bool(r.get("active")) or r.get("state") in ACTIVE), r.get("state")

    def failure_detail(self, job):
        """The record's own reason of a job that ended without success (`exit code 2`, `time limit`), or empty."""
        try:
            r = self.rem.statuses("/", [job]).get(job)
        except self.ff.FarmError:
            return ""
        return one_line(r.get("reason") or "")[:80] if isinstance(r, dict) else ""

    def ended(self, job):
        return self.state(job)[0]

    def resolve(self, key, cwd):
        """The one job the farm's records hold under `key` in the run folder `cwd`, or None (none, several, or the records cannot be read)."""
        try:
            recs = self.rem.ls_all("/")
        except self.ff.FarmError as e:
            say(f"farm ls (key {key}): {e}")
            return None
        ids = sorted({r.get("id") for r in recs if r.get("key") == key and r.get("cwd") == cwd and r.get("id")})
        return ids[0] if len(ids) == 1 else None

    def cancel(self, job):
        """Cancel `job`: `cancelled` (the farm shows it cancelled), `ended` (it ended another way before the cancel took: done, failed or forgotten; its
        result is collected later), `unconfirmed` (still active, or the farm cannot be read)."""
        ended, st = self.state(job)
        if ended is not True:
            rc, out, err = self.rem.farm("/", f"cancel --wait --timeout 60 {self.ff.q(job)}", timeout=100)
            if rc != 0:
                say(f"farm cancel {job}: exit {rc}: {(err or out).strip()[:200]}")
            ended, st = self.state(job)
        if ended is not True:
            return "unconfirmed"
        return "cancelled" if st == "cancelled" else "ended"


class MJSFarm:
    """Scheduler operations for the default MJS client; never uses SSH/farm."""
    def state(self, job):
        """(ended, state) as Farm.state; a job MJS has no record of is unreadable (None), never ended."""
        sys.path.insert(0, str(ROOT / 'tools/mjs'))
        from tip_test import status
        try:
            r = status(job)
            if not isinstance(r.get('state'), str):
                say(f'MJS status {job}: the record names no state')
                return None, None
            return not (r.get('active') or r.get('state') in ACTIVE), r.get('state')
        except (OSError, ValueError, subprocess.SubprocessError) as error:
            say(f'MJS status {job}: {error}')
            return None, None

    def failure_detail(self, job):
        """`(the record's reason): the first line of the job's log that names an error` (else the log's last line); either part is left out when
        it cannot be read."""
        sys.path.insert(0, str(ROOT / 'tools/mjs'))
        from tip_test import status
        reason = line = ''
        try:
            reason = one_line(status(job).get('reason') or '')[:80]
        except (OSError, ValueError, subprocess.SubprocessError):
            pass
        try:
            p = subprocess.run(['mjs', 'logs', job], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, timeout=60)
            if p.returncode == 0:
                line = first_error_line(p.stdout)
        except (OSError, subprocess.SubprocessError):
            pass
        return ': '.join(x for x in (f'({reason})' if reason else '', line) if x)

    def ended(self, job):
        return self.state(job)[0]

    def resolve(self, key, cwd):
        try:
            p = subprocess.run(['mjs','ls','-a','--json'], text=True, capture_output=True, timeout=60)
            if p.returncode:
                return None
            import json
            records = json.loads(p.stdout)
            # MJS cwd is the submitting checkout; worker argv pins its private run.
            ids = {r['id'] for r in records if r.get('key') == key and cwd in (r.get('argv') or [])}
            return next(iter(ids)) if len(ids) == 1 else None
        except (OSError, ValueError, subprocess.SubprocessError):
            return None

    def cancel(self, job):
        ended, state = self.state(job)
        if ended is not True:
            try:
                subprocess.run(['mjs','cancel','--wait','--timeout','60',job], timeout=90, check=True)
            except (OSError, subprocess.SubprocessError):
                return 'unconfirmed'
            ended, state = self.state(job)
        return ('cancelled' if state == 'cancelled' else 'ended') if ended else 'unconfirmed'


def first_error_line(text):
    """The first line of a job log that names an error, else its last non-empty line; one line, at most 200 characters."""
    lines = [x.strip() for x in text.splitlines() if x.strip()]
    hit = next((x for x in lines if ERROR_LINE_RE.search(x)), lines[-1] if lines else "")
    return one_line(hit)[:200]


def one_line(text):
    return re.sub(r"\s+", " ", str(text)).strip()


def classify(ended, state):
    """A job's end from its status read (the contract of m7-sweepretry1): `unreadable` (no answer), `active`, `done`, `failed` (a final state that
    is not success: FAILED_FINAL), `gone` (ended and forgotten: no state), `unknown` (any other state: never treated as an end)."""
    if ended is None:
        return "unreadable"
    if ended is False:
        return "active"
    if state is None:
        return "gone"
    if state == "done":
        return "done"
    if state in FAILED_FINAL:
        return "failed"
    return "unknown"


# --- one client -----------------------------------------------------------------------------------------

def parse_log(text):
    """(outcome, score, result folder, prepared): outcome `done` (a result line), `stopped` (cancelled with the cleanup confirmed), `unclean`
    (a cleanup problem), `kept` (the client kept its run folder for `--collect`: not cancelled), None (no end line)."""
    prepared = bool(PREP_RE.search(text))
    m = None
    for m in BEST_RE.finditer(text):
        pass
    if m:
        return "done", m.group(2), m.group(1), prepared
    if NONE_RE.search(text):
        return "done", "none", "", prepared
    if "NOT everything was cleaned up" in text or "permute_farm: cleanup:" in text:
        return "unclean", "", "", prepared
    if KEPT_RE.search(text):
        return "kept", "", "", prepared
    if re.search(r"^permute_farm: cancelled$", text, re.M):
        return "stopped", "", "", prepared
    return None, "", "", prepared


def ledger_space(ledger):
    """The work folder of one ledger under the work root: its name and a hash of its absolute path (two ledgers never share a folder)."""
    p = os.path.abspath(ledger)
    name = re.sub(r"[^A-Za-z0-9_.-]", "_", Path(p).name)[:40]
    return f"{name}-{hashlib.sha1(p.encode()).hexdigest()[:10]}"


def row_folder(row):
    """A row's folder name: percent-encoded (`_` stays, `:` `#` `%` `/` do not), so two rows never share one (`a_b:c` and `a:b_c`)."""
    return urllib.parse.quote(row, safe="")


def legacy_workdir(base, row):
    """The folder of a row in a ledger written before the per-ledger folders (no `work` column): kept so such a ledger still resumes."""
    return Path(base) / re.sub(r"[^A-Za-z0-9_.-]", "_", row)


PROC = Path("/proc")     # the process table (tests point it at a fake one)


def proc_argv(pid):
    """The argument list of `pid` (its NUL-separated /proc cmdline, never flattened), or None when it cannot be read."""
    try:
        raw = (PROC / str(int(pid)) / "cmdline").read_bytes()
    except (OSError, ValueError):
        return None
    if not raw:
        return None
    return [x.decode("utf-8", "surrogateescape") for x in raw.removesuffix(b"\0").split(b"\0")]


def proc_ident(pid):
    """(real uid, start time in clock ticks) of `pid`, or None when it is gone: the pair pins one process (a reused pid has another start time)."""
    try:
        status = (PROC / str(int(pid)) / "status").read_text(errors="replace")
        stat = (PROC / str(int(pid)) / "stat").read_text(errors="replace")
    except (OSError, ValueError):
        return None
    uid = re.search(r"^Uid:\s+(\d+)", status, re.M)
    fields = stat.rpartition(")")[2].split()           # field 22 (starttime) is the 20th after the `(comm)` field
    if not uid or len(fields) < 20 or not fields[19].isdigit():
        return None
    return int(uid.group(1)), int(fields[19])


def proc_cwd(pid):
    try:
        return os.readlink(PROC / str(int(pid)) / "cwd")
    except (OSError, ValueError):
        return None


def workdir_arg(argv, cwd):
    """The client's `--workdir` (the last one, as argparse takes it) as a normalised absolute path: a relative one (a launcher from before the absolute
    attempt folders passed `--work` verbatim) is resolved against the process's own cwd. None without one, or relative with no cwd known."""
    v = None
    for i, x in enumerate(argv[:-1]):
        if x == "--workdir":
            v = argv[i + 1]
    if v is None:
        return None
    if not os.path.isabs(v):
        if not cwd:
            return None
        v = os.path.join(cwd, v)
    return os.path.normpath(v)


PYTHON_RE = re.compile(r"^python[0-9.]*$")


def client_path(arg, cwd):
    """The client script an argv names, as a real absolute path: a relative one (a launcher started with a relative `--client`) is resolved against the
    process's own cwd. None when it is relative and no cwd is known."""
    if not os.path.isabs(arg):
        if not cwd:
            return None
        arg = os.path.join(cwd, arg)
    return os.path.realpath(arg)


def launcher_matches(argv, cwd, work, client, expected=None):
    """True when `argv` is this sweep's launcher of the attempt folder `work`.
    With `expected` (the unrecorded-launch recovery: a launch held at its gate): `argv` must equal `expected`, the whole argv this sweep builds for
    that row (Sweep.launch_argv: the gate, its wait, nice, the python, the client, the function and every option), element by element; any
    difference (another function, other options, another gate wait, another python) is not this launch.
    Without it (adoption of a recorded pid): [`sh -c GATE sh WORK/go N`] [`nice -n 10`] `python CLIENT ... --workdir WORK ...`, the prefixes optional
    (the gate and nice exec the client in the same pid, and a ledger from before the gate launched without one), CLIENT the sweep's `client` file
    (its real path, a relative argv resolved against the process's cwd: never only its file name, so another checkout's client is not this one)."""
    if expected is not None:
        return list(argv) == [str(x) for x in expected]
    if argv[:4] == ["sh", "-c", GATE, "sh"]:
        if len(argv) < 6 or argv[4] != str(Path(work) / "go") or not argv[5].isdigit():
            return False
        argv = argv[6:]
    if argv[:3] == ["nice", "-n", "10"]:
        argv = argv[3:]
    if len(argv) < 2 or not PYTHON_RE.match(Path(argv[0]).name):
        return False
    if client_path(argv[1], cwd) != os.path.realpath(str(client)):
        return False
    return workdir_arg(argv, cwd) == os.path.normpath(os.path.abspath(str(work)))


def is_launcher(pid, work, client, expected=None):
    """(uid, start time) of `pid` when it is this user's process and its argv is the launcher of `work` (launcher_matches), else None."""
    ident = proc_ident(pid)
    if ident is None or ident[0] != os.getuid():
        return None
    argv = proc_argv(pid)
    if not argv or not launcher_matches(argv, proc_cwd(pid), work, client, expected):
        return None
    return ident if proc_ident(pid) == ident else None      # the same process from the first read to the last


def find_launchers(work, client, expected):
    """([(pid, ident)], [(pid, why)]): the live processes held at the gate of the attempt folder `work` whose whole argv is `expected` (is_launcher),
    and the other processes whose arguments name that folder (an editor, a shell, a diagnosis command, another user's process, a gate of the same
    folder with another function or other options): those are reported, never signalled."""
    hits, refused, w = [], [], str(work)
    for d in PROC.iterdir():
        if not d.name.isdigit() or int(d.name) == os.getpid():
            continue
        pid = int(d.name)
        argv = proc_argv(pid)
        if not argv or not any(w in x for x in argv):
            continue
        ident = is_launcher(pid, work, client, expected)
        if ident:
            hits.append((pid, ident))
            continue
        owner = proc_ident(pid)
        if owner is None:
            continue                                    # gone meanwhile
        refused.append((pid, f"uid {owner[0]}, not this user's" if owner[0] != os.getuid() else "not the launcher's exact command line"))
    return hits, refused


def signal_pinned(pid, check, sig):
    """Send `sig` to `pid` only while check() still holds, through a pidfd opened first (a pid reused after the check never gets it). True when sent,
    False when the process is gone or no longer passes the check; OSError when the signal cannot be sent."""
    try:
        fd = os.pidfd_open(pid)
    except ProcessLookupError:
        return False
    try:
        if not check():
            return False
        try:
            signal.pidfd_send_signal(fd, sig)
        except ProcessLookupError:
            return False
        return True
    finally:
        os.close(fd)


def stop_launcher(pid, ident, work, client, expected, wait=5.0):
    """SIGTERM, then SIGKILL after `wait`, to a held launcher found by find_launchers: each signal only while `pid` is still the process `ident` pinned
    with the same exact argv `expected`. True when it is gone (or the pid now holds another process), False when it could not be stopped."""
    def same():
        return is_launcher(pid, work, client, expected) == ident
    for sig in (signal.SIGTERM, signal.SIGKILL):
        try:
            if not signal_pinned(pid, same, sig):
                return proc_ident(pid) != ident      # gone (or reused): done; still the same process but its argv changed: refused
        except OSError:
            return False
        t0 = time.monotonic()
        while time.monotonic() - t0 < wait:
            try:
                os.waitpid(pid, os.WNOHANG)
            except ChildProcessError:
                pass
            if proc_ident(pid) != ident:
                return True
            try:
                if "State:\tZ" in (PROC / str(pid) / "status").read_text(errors="replace"):
                    return True             # a zombie (not our child): it does nothing more
            except OSError:
                return True
            time.sleep(0.05)
    return False


def job_ids(text):
    return [m.group(1) for m in JOB_SUBMIT_RE.finditer(text)] + [m.group(1) for m in JOB_RESUB_RE.finditer(text)]


class Client:
    def __init__(self, row, work, proc=None, pid=None, client=None, ident=None):
        self.row, self.work, self.proc, self.client = row, Path(work), proc, client
        self.pid = proc.pid if proc else int(pid)
        self.ident = ident          # an adopted client: (uid, start time) when it was adopted; a pid that holds another process since is not it
        self.prepared = False
        self.started = False        # its job id is known (or it was adopted): out of the local preparation and the staging over ssh
        self.jobs = []

    @property
    def log(self):
        return self.work / "client.log"

    def text(self):
        try:
            return self.log.read_text(errors="replace")
        except OSError:
            return ""

    def same(self):
        """An adopted client is still the process adopted: its (uid, start time) and the launcher's argv (a reused pid is not, whatever it runs)."""
        return self.ident is not None and is_launcher(self.pid, self.work, self.client) == self.ident

    def poll(self):
        """None while running, else the exit code (-1 for an adopted client: unknown)."""
        if self.proc:
            return self.proc.poll()
        return None if self.same() else -1

    def term(self):
        try:
            if self.proc:
                self.proc.send_signal(signal.SIGTERM)
            else:                       # adopted: only while the pid is still the process adopted (its identity and argv), pinned by a pidfd
                signal_pinned(self.pid, self.same, signal.SIGTERM)
        except (ProcessLookupError, PermissionError, OSError):
            pass


# --- the sweep ------------------------------------------------------------------------------------------

class Sweep:
    def __init__(self, a, root=ROOT):
        self.a, self.root = a, Path(root)
        self.ledger = Ledger(a.ledger)
        self.base = Path(os.path.abspath(a.work))
        self.work = self.base / ledger_space(a.ledger)     # this ledger's own folders: another sweep's rows never land here
        self.clients = {}
        self.orphans = {}           # row -> next check time (a recorded job whose client is gone: collected later)
        self.partial_ended = {}     # row -> partial replies since the farm showed its job ended
        self.inconclusive = {}      # row -> collects that could not decide (exit 2: a side not searched, a transport error)
        self.kept = set()           # rows whose job ended before the stop: left `running` with the job id, collected on the next run
        self.retained = set()       # rows whose client kept its run folder (`kept for --collect`): collected, never cancelled
        self.requeue = []           # rows whose job ended failed, cancelled or lost with attempts left: launched again in this run
        self.gaps = set()           # rows whose GAP (an unknown job state) was printed
        self.stop = 0
        self._farm = None

    def farm(self):
        if self._farm is None:
            self._farm = (MJSFarm() if Path(self.a.client).resolve() == (ROOT / 'tools/permute_farm.py').resolve() else Farm(self.a.ssh, self.a.remote))
        return self._farm

    def add_rows(self, pool, starts=None):
        units = None
        fresh = [(s, f) for s, f in pool if not all(f"{s}:{f}#{k}" in self.ledger.rows for k in range(1, self.a.seeds + 1))]
        if fresh:
            units = self.a.resolver(self.root, fresh)
        for seg, func in pool:
            for k in range(1, self.a.seeds + 1):
                row = f"{seg}:{func}#{k}"
                if row in self.ledger.rows:
                    continue
                ou = units.get((seg, func)) if units else None
                r = {f: "" for f in FIELDS}
                r.update(row=row, unit=seg, func=func, seed=str(k), objunit=ou or "", attempts="0", startfile=(starts or {}).get((seg, func), ""),
                         state="pending" if ou else "failed", note="" if ou else f"no unit of {seg} has {func} (or more than one)")
                self.ledger.rows[row] = r
        self.ledger.save()

    def rowwork(self, row):
        """The folder of the row's current attempt (the ledger's `work`; a ledger from before that column: the old per-row folder)."""
        r = self.ledger.rows[row]
        return Path(r["work"]) if r["work"] else legacy_workdir(self.base, row)

    def launch(self, row):
        """One attempt in a folder of its own, recorded in the ledger before its process exists; the process waits at the gate until its pid is
        recorded too (record()), so a sweep that dies in between never leaves an unrecorded client at work."""
        r = self.ledger.rows[row]
        n = int(r["attempts"] or 0) + 1
        w = self.work / row_folder(row) / f"a{n}"
        k = 1
        while w.exists():                       # never reuse a folder: a client of a lost launch may still write there
            k += 1
            w = self.work / row_folder(row) / f"a{n}-{k}"
        self.ledger.set(row, state="running", pid="", work=w, job="", jobs="", key="", start=now(), end="", score="", result="", note="launching", attempts=n)
        w.mkdir(parents=True)
        a = self.a
        log = open(w / "client.log", "w")
        try:
            p = subprocess.Popen(self.launch_argv(row, w), cwd=self.root, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        finally:
            log.close()
        self.clients[row] = Client(row, w, proc=p, client=a.client)
        self.record(row, p.pid)
        (w / "go").touch()

    def launch_argv(self, row, w):
        """The whole argv of a row's launch in the attempt folder `w`: the gate, then the client under nice. The unrecorded-launch recovery accepts
        only a process with exactly this argv (launcher_matches), so a rerun with other options leaves an older gate alone (it gives up on its own)."""
        r, a = self.ledger.rows[row], self.a
        cmd = ["nice", "-n", "10", sys.executable, str(a.client), r["func"], "--unit", r["objunit"], "--time", a.time, "--deadline", str(int(a.deadline)),
               "--cores", str(a.cores), "--mem", a.mem, "--where", a.where, "--workdir", str(w), "--remote", a.remote, "--ssh", a.ssh]
        if a.queue_wait:
            cmd += ["--queue-wait", str(int(a.queue_wait))]
        if r.get("startfile"):
            cmd += ["--seed", r["startfile"]]
        return ["sh", "-c", GATE, "sh", str(w / "go"), str(max(1, int(a.gate_wait * 10)))] + cmd

    def record(self, row, pid):
        self.ledger.set(row, pid=pid, note="")

    def adopt(self):
        """Rows a dead sweep left `running`: watch a live client, stop a client still held at the gate, else settle them from the log or the farm."""
        for row, r in self.ledger.rows.items():
            if r["state"] != "running":
                continue
            w = self.rowwork(row)
            ident = is_launcher(r["pid"], w, self.a.client) if r["pid"] else None
            if ident:
                if r["work"]:
                    (w / "go").touch()          # its pid is recorded: release it if the sweep died before it did
                self.clients[row] = Client(row, w, pid=r["pid"], client=self.a.client, ident=ident)
                self.clients[row].prepared = self.clients[row].started = True
                say(f"{row}: adopted the running client {r['pid']}")
            elif not r["pid"] and r["work"] and not r["job"] and not (w / "go").exists():
                # the sweep died between the process creation and its record: the client never passed the gate (no work done, no job)
                want = self.launch_argv(row, w)
                held, refused = find_launchers(w, self.a.client, want)
                left = [pid for pid, ident in held if not stop_launcher(pid, ident, w, self.a.client, want)]
                note = "launch interrupted before its pid was recorded" + (f"; gated pid(s) {left} could not be stopped (they give up at the gate)" if left else "")
                if refused:
                    note += "; left alone (not the launcher): " + ", ".join(f"pid {pid} ({why})" for pid, why in refused)
                self.ledger.set(row, state="stopped", pid="", end=now(), note=note)
                say(f"{row}: {note}")
            else:
                self.finish(row, Client(row, w, pid=r["pid"] or 0, client=self.a.client), rc=-1)

    def check_log(self, c):
        t = c.text()
        if not c.prepared and PREP_RE.search(t):
            c.prepared = True
        ids = job_ids(t)
        known = self.ledger.rows[c.row]["jobs"].split()
        if len(known) > len(ids) and known[:len(ids)] == ids:
            # the ledger already holds a later attempt's id, resolved by its submit key while the log still ends at that key (m7-checkhard2 r1
            # P2): the log never regresses it (launch() clears `jobs`, so these are this attempt folder's ids)
            ids = known
        if ids:
            c.started = True
        if ids and ids != c.jobs:
            c.jobs = ids
            self.ledger.set(c.row, job=ids[-1], jobs=" ".join(ids))
        keys = KEY_RE.findall(t)
        # a key whose attempt has no job id yet: the submit is unconfirmed (its reply may have been cut short); the row keeps `KEY RUNFOLDER`
        pending = f"{keys[-1][1]} {keys[-1][2]}" if keys and int(keys[-1][0]) > len(ids) else ""
        if pending != self.ledger.rows[c.row]["key"] and (pending or ids):
            self.ledger.set(c.row, key=pending)

    def finish(self, row, c, rc):
        t = c.text()
        self.check_log(c)
        outcome, score, result, _ = parse_log(t)
        r = self.ledger.rows[row]
        if outcome == "done":
            res = Path(result) if result else c.work
            if not res.is_absolute():
                res = self.root / res
            self.ledger.set(row, state="done", pid="", end=now(), score=score, result=str(res), note="")
        elif outcome == "stopped":
            self.ledger.set(row, state="stopped", pid="", end=now(), note="cancelled; the client confirmed its cleanup")
        elif outcome == "kept" and (r["job"] or r["key"]):
            # the client kept the run folder on purpose (done, or its state uncertain): the sweep never cancels it, whatever its own status read
            # says (permsweep1fix3 P2); the job id stays and the job is collected now, or on the next run after a stop
            self.retained.add(row)
            what = f"the submit of key {r['key'].split()[0]} (unconfirmed)" if r["key"] else f"job {r['job']}"
            note = f"{what}: kept by its client (ended done, its state uncertain, or its submit unconfirmed): collected, never cancelled"
            if self.stop:
                self.kept.add(row)
                note += "; collected on the next run"
            else:
                self.orphans[row] = 0.0
            self.ledger.set(row, pid="", note=note)
        elif r["job"] or r["key"]:          # a key: a job may exist under it (a client gone during its submit); resolved, never run twice
            if self.stop:
                self.cancel_row(row)
            else:
                self.orphans[row] = 0.0          # collect it (or learn it ended without a result)
        else:
            tail = " | ".join(t.strip().splitlines()[-2:])[:300]
            self.ledger.set(row, state="failed", pid="", end=now(), note=f"exit {rc}: {tail}" if tail else f"exit {rc}, no output")

    def collect(self, row):
        """A recorded job whose client is gone: fetch its result. True when the row is settled (or left `running` with its job after
        `--collect-tries` inconclusive answers)."""
        r = self.ledger.rows[row]
        out = self.rowwork(row) / "collected"
        out.mkdir(parents=True, exist_ok=True)
        a = self.a
        m = None

        def unsure(why):
            # no answer (a side not searched, a transport error, an unreadable farm status, a key not resolved): the job id (or key) stays,
            # asked again, at most --collect-tries times
            k = self.inconclusive[row] = self.inconclusive.get(row, 0) + 1
            what = f"job {r['job']}" if not r["key"] else f"the submit of key {r['key'].split()[0]}"
            if k >= a.collect_tries:
                self.ledger.set(row, note=f"{what}: collect inconclusive {k} times ({why}); kept `running`: rerun the sweep to collect it")
                return True
            self.ledger.set(row, note=f"{what}: collect inconclusive ({why}), asked again")
            return False

        if r["key"] and not self.resolve_key(row):
            return unsure("its job is not found under the key: the farm's records cannot be read, or name no single job")
        r = self.ledger.rows[row]
        p = subprocess.run([sys.executable, str(a.client), "--collect", r["job"], "--out", str(out), "--remote", a.remote, "--ssh", a.ssh],
                           cwd=self.root, stdin=subprocess.DEVNULL, capture_output=True, text=True)
        m = COLLECT_RE.search(p.stdout)

        def settle_done(note):
            best = sorted(out.glob("output-*-*"), key=lambda d: int(d.name.split("-")[1]) if d.name.split("-")[1].isdigit() else 1 << 30)
            self.ledger.set(row, state="done", pid="", end=now(), score=m.group(2), result=str(best[0]) if best else str(out), note=note)
            return True

        if p.returncode == 0 and m and not m.group(3):
            return settle_done("collected")             # a whole result is present: done, whatever the status says
        # no whole result: the job's own state decides (m7-sweepretry1). Unknown or unreadable = no answer: never relaunched, never done.
        try:
            ended, st = self.farm().state(r["job"])
        except Exception as e:  # noqa: BLE001  (a status reader that breaks is an unreadable status, not a crash of the sweep)
            say(f"{row}: status of job {r['job']}: {one_line(e)[:200]}")
            ended, st = None, None
        kind = classify(ended, st)
        if kind == "unknown":
            if row not in self.gaps:
                self.gaps.add(row)
                say(f"GAP: {row}: job {r['job']} is in a state this sweep does not know ({st!r}): kept `running`, not relaunched, not settled")
            return unsure(f"GAP: unknown job state {st!r}")
        if p.returncode == 0 and m:
            # partial = the package has no job.txt: the job still runs, or it ended before writing it (a staging package that survived). The farm decides.
            if kind == "unreadable":
                return unsure("partial, and the farm status cannot be read")
            if kind == "active":
                self.partial_ended.pop(row, None)
                return False
            k = self.partial_ended[row] = self.partial_ended.get(row, 0) + 1
            if k < 2:
                return False                    # ask once more: the node's copy may still be on its way
            if m.group(2) != "none":
                return settle_done(f"collected; job {r['job']} ended without job.txt (its partial result)")
            return self.attempt_failed(row, kind, st, f"job {r['job']} ended without job.txt and without an output")
        if p.returncode == 1:
            # gone or unknown (permute_farm --collect exit 1: every side searched): failed once the farm shows the job ended
            if kind == "active":
                return False
            if kind == "unreadable":
                return unsure("gone, and the farm status cannot be read")
            return self.attempt_failed(row, kind, st, f"job {r['job']} ended without a result to collect (collect exit 1)")
        # exit 2 (a side not searched, a transport error) or anything else: no answer from the collect
        tail = " | ".join((p.stderr or p.stdout).strip().splitlines()[-1:])[:200]
        if kind == "failed":
            # the job itself ended failed, cancelled or lost: nothing will ever be there to collect; a finished attempt
            return self.attempt_failed(row, kind, st, f"job {r['job']} has no result to collect (collect exit {p.returncode})")
        return unsure(f"exit {p.returncode}: {tail}")

    def attempt_failed(self, row, kind, st, what):
        """A finished attempt without a result. The row becomes `failed` with the reason, and the attempt is added to its `fails` record (job id,
        final state, the job's first error line). A job that ended failed, cancelled or lost (`kind` failed) is launched again in this run while
        attempts are left; past --attempts the failure is final. Other ends (done or forgotten without a result) keep the older rule: `failed`,
        run again by a rerun while attempts are left. Always True (the row is settled)."""
        r = self.ledger.rows[row]
        n, att = int(r["attempts"] or 0), self.a.attempts
        reason = what
        if kind == "failed":
            try:
                detail = one_line(self.farm().failure_detail(r["job"]))[:300]
            except Exception:  # noqa: BLE001  (the log is a detail of the record, never a reason to lose the result)
                detail = ""
            reason = f"{what}: job state {st}" + (f" {detail}" if detail else "")
        left = n < att and bool(r["objunit"])
        again = kind == "failed" and left and not self.stop
        tail = "relaunched" if again else ("a rerun launches it again" if left else "final: out of attempts")
        fails = (r["fails"] + " || " if r["fails"] else "") + f"a{n} {reason}"
        self.ledger.set(row, state="failed", pid="", end=now(), note=f"{reason}; attempt {n} of {att}: {tail}", fails=fails)
        say(f"{row}: {reason}; attempt {n} of {att}: {tail}")
        if again:
            self.requeue.append(row)
        return True

    def resolve_key(self, row):
        """A row's unconfirmed submit (`key` = KEY RUNFOLDER): its job found in the farm's records becomes the row's job (True), else False."""
        r = self.ledger.rows[row]
        key, _, cwd = r["key"].partition(" ")
        job = self.farm().resolve(key, cwd)
        if not job:
            return False
        jobs = r["jobs"].split()
        self.ledger.set(row, job=job, jobs=" ".join(jobs + [job] if job not in jobs else jobs), key="",
                        note=f"job {job} found by its submit key {key}")
        return True

    def cancel_row(self, row):
        """Stop a recorded job at a stop: True when nothing is left unconfirmed. `stopped` only for a confirmed cancellation; a job that ended another
        way keeps the row `running` with its id, and the next run collects it. An unconfirmed submit is resolved by its key first; a key that names
        no single job leaves the row `running` with the key (never a cancel of an older job)."""
        r = self.ledger.rows[row]
        if r["key"] and not self.resolve_key(row):
            self.ledger.set(row, pid="", note=f"the submit of key {r['key'].split()[0]} is unconfirmed and its job not found: kept `running`; "
                                              "the next run resolves and collects it")
            return False
        r = self.ledger.rows[row]
        got = self.farm().cancel(r["job"])
        if got == "cancelled":
            self.ledger.set(row, state="stopped", pid="", end=now(), note=f"job {r['job']} cancelled by the sweep")
            return True
        if got == "ended":
            self.kept.add(row)
            self.ledger.set(row, pid="", note=f"job {r['job']} ended before the stop: collected on the next run")
            return True
        self.ledger.set(row, note=f"job {r['job']}: cancel not confirmed; collect or cancel it by hand")
        return False

    def runnable(self):
        att = self.a.attempts
        return [row for row, r in self.ledger.rows.items()
                if row not in self.clients and row not in self.orphans
                and (r["state"] in ("pending", "stopped") or (r["state"] == "failed" and r["objunit"] and int(r["attempts"] or 0) < att))]

    def on_signal(self, num, _frame):
        self.stop = num

    def run(self):
        a = self.a
        self.adopt()
        queue = self.runnable()
        say(f"{len(self.ledger.rows)} rows, {len(queue)} to run, {len(self.clients)} adopted, {len(self.orphans)} to collect")
        while (queue or self.clients or self.orphans) and not self.stop:
            for row, c in list(self.clients.items()):
                self.check_log(c)
                rc = c.poll()
                if rc is not None:
                    del self.clients[row]
                    self.finish(row, c, rc)
            for row, due in list(self.orphans.items()):
                if time.monotonic() >= due:
                    if self.collect(row):
                        del self.orphans[row]
                    else:
                        self.orphans[row] = time.monotonic() + a.collect_every
            if self.requeue:                    # attempts whose job ended failed, cancelled or lost: launched again, in a new folder
                queue += [row for row in self.requeue if row not in queue]
                self.requeue = []
            preparing = sum(1 for c in self.clients.values() if not c.started)
            while queue and len(self.clients) < a.jobs and preparing < a.prepare_slots and not self.stop:
                self.launch(queue.pop(0))
                preparing += 1
            time.sleep(a.poll)
        if self.stop:
            return self.shutdown()
        left = [r["row"] for r in self.ledger.rows.values() if r["state"] == "running"]
        if left:
            say(f"{len(left)} rows left `running` with their jobs (collect inconclusive): {' '.join(left[:10])}; rerun the sweep to collect them")
            return 2
        if Path(a.client).resolve() == (ROOT / 'tools/permute_farm.py').resolve():
            for row, record in self.ledger.rows.items():
                if record["state"] != "done":
                    continue
                try:
                    log = (self.rowwork(row) / "client.log").read_text(errors="replace")
                    for _, key, folder in KEY_RE.findall(log):
                        match = re.fullmatch(r"mml-pm-[0-9a-f]{40}-([0-9a-f]{16})", key)
                        if not match or folder != "/mjs/runs/mml-permute/pf-" + match[1]:
                            continue
                        run = Path(folder)
                        if not run.is_symlink() and (run / "harvest.json").is_file():
                            with (run / "sweep.done").open("x") as receipt:
                                receipt.write(match[1] + "\n")
                except FileExistsError:
                    pass
                except OSError as exc:
                    say(f"{row}: sweep receipt skipped: {exc}")
        return 0

    def shutdown(self):
        say(f"signal {self.stop}: stopping {len(self.clients)} clients")
        for c in self.clients.values():
            c.term()
        t0 = time.monotonic()
        while self.clients and time.monotonic() - t0 < self.a.stop_wait:
            for row, c in list(self.clients.items()):
                rc = c.poll()
                if rc is not None:
                    del self.clients[row]
                    self.finish(row, c, rc)
            time.sleep(min(self.a.poll, 1.0))
        ok = not self.clients
        for row, c in self.clients.items():
            say(f"{row}: client {c.pid} still running after {self.a.stop_wait:g} s; left in the ledger")
        for row in list(self.orphans):
            if row in self.retained:        # its client kept it for collection: left `running` with its job, never cancelled
                self.kept.add(row)
                self.ledger.set(row, note=self.ledger.rows[row]["note"].split("; collected on the next run")[0] + "; collected on the next run")
                continue
            if not self.cancel_row(row):
                ok = False
        left = [r["row"] for r in self.ledger.rows.values() if r["state"] == "running" and r["row"] not in self.kept]
        if self.kept:
            say(f"{len(self.kept)} rows kept `running`: their jobs ended before the stop; the next run collects them")
        if left:
            say(f"{len(left)} rows still `running` in {self.ledger.path} (recorded jobs not confirmed ended): {' '.join(left[:10])}")
        return 130 if ok and not left else 2


def status(ledger):
    led = Ledger(ledger)
    counts = {}
    for r in led.rows.values():
        counts[r["state"]] = counts.get(r["state"], 0) + 1
    print("rows " + str(len(led.rows)) + ": " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())))
    hits = [r for r in led.rows.values() if r["state"] == "done" and r["score"] == "0"]
    print(f"hits {len(hits)}")
    for r in hits:
        print(f"  hit {r['row']} job {r['job']} {r['result']}")
    for r in led.rows.values():
        if r["state"] == "running":
            print(f"  running {r['row']} pid {r['pid'] or '-'} job {r['job'] or '-'} since {r['start']}")
    for r in led.rows.values():
        if r["state"] == "failed":
            print(f"  failed {r['row']} attempts {r['attempts'] or '0'} job {r['job'] or '-'}: {r['note'] or 'no reason recorded'}")
            for one in filter(None, (x.strip() for x in r["fails"].split(" || "))):
                print(f"    attempt {one}")
    return 0


def parse(argv=None):
    import permute_farm as pf
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("pool", nargs="?", help="pool file: `- unit:function` lines")
    ap.add_argument("--ledger", required=True, help="the sweep's ledger (TSV); its lock is LEDGER.lock")
    ap.add_argument("--status", action="store_true", help="print the ledger's counts, hits and active rows, then exit")
    ap.add_argument("--jobs", type=int, default=4, help="clients at once (default %(default)s)")
    ap.add_argument("--seeds", type=int, default=1, help="runs per function (default %(default)s)")
    ap.add_argument("--where", choices=("any", "nfs", "local"), default="any")
    ap.add_argument("--time", default="25m", help="permuter search time per job (default %(default)s)")
    ap.add_argument("--deadline", type=float, default=MAX_DEADLINE, help=f"permute_farm --deadline (default and at most {MAX_DEADLINE})")
    ap.add_argument("--queue-wait", type=float, default=None, help="permute_farm --queue-wait (default its own)")
    ap.add_argument("--cores", type=int, default=8)
    ap.add_argument("--mem", default="12G")
    ap.add_argument("--work", default=str(Path.home() / ".cache/mml-tmp/permsweep"), help="one folder per row under this (default %(default)s)")
    ap.add_argument("--prepare-slots", type=int, default=8, help="clients before their submit (preparation and staging) at once (default %(default)s)")
    ap.add_argument("--attempts", type=int, default=2, help="launches per row before a failure is final (default %(default)s)")
    ap.add_argument("--remote", default=pf.REMOTE)
    ap.add_argument("--ssh", default=pf.SSH_DEFAULT)
    ap.add_argument("--client", default=str(ROOT / "tools/permute_farm.py"), help=argparse.SUPPRESS)
    ap.add_argument("--poll", type=float, default=5.0, help=argparse.SUPPRESS)
    ap.add_argument("--collect-every", type=float, default=300.0, help=argparse.SUPPRESS)
    ap.add_argument("--stop-wait", type=float, default=600.0, help=argparse.SUPPRESS)
    ap.add_argument("--gate-wait", type=float, default=120.0, help=argparse.SUPPRESS)
    ap.add_argument("--collect-tries", type=int, default=12, help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    if not a.status and not a.pool:
        ap.error("POOL is required (or --status)")
    if not 0 < a.deadline <= MAX_DEADLINE:
        ap.error(f"--deadline: more than 0, at most {MAX_DEADLINE}")
    try:
        secs = pf.parse_time(a.time)
    except Exception as e:  # noqa: BLE001
        ap.error(f"--time: {e}")
    if secs >= a.deadline:
        ap.error("--time must be shorter than --deadline")
    for opt in ("jobs", "seeds", "prepare_slots", "attempts"):
        if getattr(a, opt) < 1:
            ap.error(f"--{opt.replace('_', '-')}: at least 1")
    a.resolver = resolve_units
    return a


def main(argv=None, root=ROOT, resolver=None):
    a = parse(argv)
    if a.status:
        return status(a.ledger)
    if Path(a.client).resolve() == (ROOT / 'tools/permute_farm.py').resolve():
        if a.jobs > 4 or a.where != 'any':
            print('permute_sweep: MJS allows --jobs at most 4; retired placement options are refused', file=sys.stderr)
            return 2
    else:
        # Explicit custom-client seam used by the retained fake-SSH controls.
        farm_gate.require()
    if resolver:
        a.resolver = resolver
    try:
        starts = {}
        pool = read_pool(a.pool, starts)
    except (OSError, UnicodeError) as error:
        say(f"cannot read pool: {str(error).replace(chr(10), ' ')}")
        return 2
    missing = sorted(f for f in starts.values() if not Path(f).is_file())
    if missing:
        say(f"pool start files missing: {' '.join(missing)}")
        return 2
    Path(a.work).mkdir(parents=True, exist_ok=True)
    lock = open(str(a.ledger) + ".lock", "a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        say(f"another sweep holds {a.ledger}.lock")
        return 2
    s = Sweep(a, root)
    s.add_rows(pool, starts)
    old = {n: signal.signal(n, s.on_signal) for n in (signal.SIGINT, signal.SIGTERM)}
    try:
        return s.run()
    finally:
        for n, h in old.items():
            signal.signal(n, h)
        lock.close()


if __name__ == "__main__":
    sys.exit(main())
