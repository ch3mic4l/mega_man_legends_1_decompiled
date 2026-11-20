#!/usr/bin/env python3
"""Many `tools/permute_farm.py` runs at once over a pool of functions, with a resumable ledger (docs/commands.md).

  .venv/bin/python tools/permute_sweep.py POOL --ledger LEDGER.tsv [--jobs 24] [--seeds 1] [--where any] [--time 25m] [--deadline 1800]
                                          [--cores 8] [--mem 1G] [--queue-wait S] [--work DIR] [--prepare-slots 8] [--attempts 2]
  .venv/bin/python tools/permute_sweep.py --status --ledger LEDGER.tsv

POOL: one `- unit:function` line per function (a brief's `## Retry pool` list; `unit` is the segment as the briefs write it: `main`, `st1a`,
`shl_06`, `support`), other lines ignored. Each function runs `--seeds K` times (K rows `unit:function#k`; the permuter picks fresh random seeds
in every run, so two runs of one function search different sequences). The segment is resolved to the one objdiff unit that has the function
(`--unit` for permute_farm); a function no unit of that segment has is a `failed` row (`no unit`).

Each row is one client, `permute_farm.py FUNC --unit U --time T --deadline D --cores C --mem M --where W --workdir WORK/<row>` under `nice`, in a
session of its own, its output in `WORK/<row>/client.log`. `--jobs N` clients at once (default 24); at most `--prepare-slots` (default 8) of them
before their submit at a time: the local preparation (cpp, cc1, import.py: the build-parallelism rule) and the staging over ssh (the farm's
sshd drops connections when dozens of clients stage at once); a client leaves that phase when it prints its job id. The farm rules are permute_farm's own (docs/commands.md, its row): its keys (`mml-pm-...@TASK`), its run folder,
uploads and cleanup on every exit path. `--deadline` above 1800 is refused (the sweep rule of 2026-11-19).

The ledger (TSV, rewritten atomically after every change, one sweep at a time under `LEDGER.lock`): per row the state, the client pid, the farm
job id(s) as soon as the client prints them, start and end, the best score (`0` a hit, `none` nothing better than the start), the result
folder, the attempts and a note. States: `pending`, `running` (a client, or a recorded job whose end is not known yet), `done`, `failed`
(retried on a rerun while attempts are left), `stopped` (ended by a signal with the cleanup confirmed; a rerun runs it again).

Resumable: a rerun skips `done` rows and rows out of attempts. A `running` row from a sweep that died (kill -9) is adopted: its client, still
alive in its own session, is watched through its log until it ends; a client that is gone leaves its log: the result line decides, else the
recorded job is collected (`permute_farm.py --collect JOB --out <result>`: `partial` = the job still runs, asked again later; gone = run again).

Safe to stop: SIGINT/SIGTERM stops new launches and sends SIGTERM to every client (each cancels its own job and deletes its folders); a client
that ends without a confirmed cleanup, or one adopted job, is cancelled here (`farm cancel --wait --timeout 60 ID`, then `farm status` must show
it ended). A row whose job could not be confirmed ended stays `running` with its job id (the ledger keeps it until a terminal state), and the
exit is 2. `--status` prints the counts per state, the hits and the active jobs.

Exit 0 every row reached `done` or `failed` (see the ledger), 2 setup error or a stop that left a recorded job unconfirmed, 130 stopped cleanly.
Tests: `tests/test_permute_sweep.py` (a fake client and a fake ssh/farm; no real farm).
"""
import argparse
import csv
import datetime
import fcntl
import io
import os
import re
import shlex
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))

FIELDS = ["row", "unit", "func", "seed", "objunit", "state", "pid", "job", "jobs", "start", "end", "score", "result", "attempts", "note"]
POOL_RE = re.compile(r"^\s*-?\s*([A-Za-z0-9_]+):([A-Za-z_][A-Za-z0-9_]*)\s*$")
JOB_SUBMIT_RE = re.compile(r"permute_farm: job (\S+) submitted")
JOB_RESUB_RE = re.compile(r"permute_farm: resubmitted once: job (\S+)[,;]")
BEST_RE = re.compile(r"^permute: best result: (\S+)/source\.c \(permuter score (\d+)\)", re.M)
NONE_RE = re.compile(r"^permute: no output written", re.M)
PREP_RE = re.compile(r"^permute: \S+ \(.*\): permuter directory (\S+)", re.M)
COLLECT_RE = re.compile(r"^\S+ (\S+) score (\d+|none)( partial)?$", re.M)
MAX_DEADLINE = 1800
ACTIVE = frozenset(("queued", "starting", "running"))


def now():
    return datetime.datetime.now().strftime("%Y-%m-%dT%H:%M:%S")


def say(msg):
    print(f"permute_sweep: {msg}", file=sys.stderr, flush=True)


# --- the pool and the ledger ----------------------------------------------------------------------------

def read_pool(path):
    out, seen = [], set()
    for line in Path(path).read_text().splitlines():
        m = POOL_RE.match(line)
        if m and (m.group(1), m.group(2)) not in seen:
            seen.add((m.group(1), m.group(2)))
            out.append((m.group(1), m.group(2)))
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

    def ended(self, job):
        """True when the farm shows `job` ended (or has forgotten it), False while it is active, None when the farm cannot be read."""
        try:
            r = self.rem.statuses("/", [job]).get(job)
        except self.ff.FarmError as e:
            say(f"farm status {job}: {e}")
            return None
        return r is None or not (bool(r.get("active")) or r.get("state") in ACTIVE)

    def cancel(self, job):
        """Cancel `job` and confirm it ended: True/False."""
        rc, out, err = self.rem.farm("/", f"cancel --wait --timeout 60 {self.ff.q(job)}", timeout=100)
        if rc != 0:
            say(f"farm cancel {job}: exit {rc}: {(err or out).strip()[:200]}")
        return self.ended(job) is True


# --- one client -----------------------------------------------------------------------------------------

def parse_log(text):
    """(outcome, score, result folder, prepared): outcome `done` (a result line), `stopped` (cancelled with the cleanup confirmed), `unclean`
    (a cleanup problem), None (no end line)."""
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
    if re.search(r"^permute_farm: cancelled$", text, re.M):
        return "stopped", "", "", prepared
    return None, "", "", prepared


def job_ids(text):
    return [m.group(1) for m in JOB_SUBMIT_RE.finditer(text)] + [m.group(1) for m in JOB_RESUB_RE.finditer(text)]


def pid_alive(pid, marker):
    """True when `pid` runs and its command line holds `marker` (the row's work folder: never another program that got the pid)."""
    try:
        cmd = Path(f"/proc/{int(pid)}/cmdline").read_bytes().replace(b"\0", b" ").decode("utf-8", "replace")
    except (OSError, ValueError):
        return False
    return marker in cmd


class Client:
    def __init__(self, row, work, proc=None, pid=None):
        self.row, self.work, self.proc = row, Path(work), proc
        self.pid = proc.pid if proc else int(pid)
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

    def poll(self):
        """None while running, else the exit code (-1 for an adopted client: unknown)."""
        if self.proc:
            return self.proc.poll()
        return None if pid_alive(self.pid, str(self.work)) else -1

    def term(self):
        try:
            os.kill(self.pid, signal.SIGTERM)
        except (ProcessLookupError, PermissionError):
            pass


# --- the sweep ------------------------------------------------------------------------------------------

class Sweep:
    def __init__(self, a, root=ROOT):
        self.a, self.root = a, Path(root)
        self.ledger = Ledger(a.ledger)
        self.work = Path(a.work)
        self.clients = {}
        self.orphans = {}           # row -> next check time (a recorded job whose client is gone: collected later)
        self.stop = 0
        self._farm = None

    def farm(self):
        if self._farm is None:
            self._farm = Farm(self.a.ssh, self.a.remote)
        return self._farm

    def add_rows(self, pool):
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
                r.update(row=row, unit=seg, func=func, seed=str(k), objunit=ou or "", attempts="0",
                         state="pending" if ou else "failed", note="" if ou else f"no unit of {seg} has {func} (or more than one)")
                self.ledger.rows[row] = r
        self.ledger.save()

    def workdir(self, row):
        return self.work / re.sub(r"[^A-Za-z0-9_.-]", "_", row)

    def launch(self, row):
        r = self.ledger.rows[row]
        w = self.workdir(row)
        w.mkdir(parents=True, exist_ok=True)
        a = self.a
        cmd = ["nice", "-n", "10", sys.executable, str(a.client), r["func"], "--unit", r["objunit"], "--time", a.time, "--deadline", str(int(a.deadline)),
               "--cores", str(a.cores), "--mem", a.mem, "--where", a.where, "--workdir", str(w), "--remote", a.remote, "--ssh", a.ssh]
        if a.queue_wait:
            cmd += ["--queue-wait", str(int(a.queue_wait))]
        log = open(w / "client.log", "w")
        try:
            p = subprocess.Popen(cmd, cwd=self.root, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        finally:
            log.close()
        self.clients[row] = Client(row, w, proc=p)
        self.ledger.set(row, state="running", pid=p.pid, job="", jobs="", start=now(), end="", score="", result="", note="",
                        attempts=int(r["attempts"] or 0) + 1)

    def adopt(self):
        """Rows a dead sweep left `running`: watch a live client, else settle them from the log or the farm."""
        for row, r in self.ledger.rows.items():
            if r["state"] != "running":
                continue
            w = self.workdir(row)
            if r["pid"] and pid_alive(r["pid"], str(w)):
                self.clients[row] = Client(row, w, pid=r["pid"])
                self.clients[row].prepared = self.clients[row].started = True
                say(f"{row}: adopted the running client {r['pid']}")
            else:
                self.finish(row, Client(row, w, pid=r["pid"] or 0), rc=-1)

    def check_log(self, c):
        t = c.text()
        if not c.prepared and PREP_RE.search(t):
            c.prepared = True
        ids = job_ids(t)
        if ids:
            c.started = True
        if ids and ids != c.jobs:
            c.jobs = ids
            self.ledger.set(c.row, job=ids[-1], jobs=" ".join(ids))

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
        elif r["job"]:
            if self.stop:
                self.cancel_row(row)
            else:
                self.orphans[row] = 0.0          # collect it (or learn it ended without a result)
        else:
            tail = " | ".join(t.strip().splitlines()[-2:])[:300]
            self.ledger.set(row, state="failed", pid="", end=now(), note=f"exit {rc}: {tail}" if tail else f"exit {rc}, no output")

    def collect(self, row):
        """A recorded job whose client is gone: fetch its result. True when the row is settled."""
        r = self.ledger.rows[row]
        out = self.workdir(row) / "collected"
        out.mkdir(parents=True, exist_ok=True)
        a = self.a
        p = subprocess.run([sys.executable, str(a.client), "--collect", r["job"], "--out", str(out), "--remote", a.remote, "--ssh", a.ssh],
                           cwd=self.root, stdin=subprocess.DEVNULL, capture_output=True, text=True)
        m = COLLECT_RE.search(p.stdout)
        if p.returncode == 0 and m and not m.group(3):
            best = sorted(out.glob("output-*-*"), key=lambda d: int(d.name.split("-")[1]) if d.name.split("-")[1].isdigit() else 1 << 30)
            self.ledger.set(row, state="done", pid="", end=now(), score=m.group(2), result=str(best[0]) if best else str(out), note="collected")
            return True
        if p.returncode == 0 and m:
            return False                        # partial: the job still runs
        ended = self.farm().ended(r["job"])
        if ended is True:
            self.ledger.set(row, state="failed", pid="", end=now(), note=f"job {r['job']} ended without a result to collect (collect exit {p.returncode})")
            return True
        return False

    def cancel_row(self, row):
        r = self.ledger.rows[row]
        if self.farm().cancel(r["job"]):
            self.ledger.set(row, state="stopped", pid="", end=now(), note=f"job {r['job']} cancelled by the sweep")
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
            preparing = sum(1 for c in self.clients.values() if not c.started)
            while queue and len(self.clients) < a.jobs and preparing < a.prepare_slots and not self.stop:
                self.launch(queue.pop(0))
                preparing += 1
            time.sleep(a.poll)
        if self.stop:
            return self.shutdown()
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
            if not self.cancel_row(row):
                ok = False
        left = [r["row"] for r in self.ledger.rows.values() if r["state"] == "running"]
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
    return 0


def parse(argv=None):
    import permute_farm as pf
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("pool", nargs="?", help="pool file: `- unit:function` lines")
    ap.add_argument("--ledger", required=True, help="the sweep's ledger (TSV); its lock is LEDGER.lock")
    ap.add_argument("--status", action="store_true", help="print the ledger's counts, hits and active rows, then exit")
    ap.add_argument("--jobs", type=int, default=24, help="clients at once (default %(default)s)")
    ap.add_argument("--seeds", type=int, default=1, help="runs per function (default %(default)s)")
    ap.add_argument("--where", choices=("any", "nfs", "local"), default="any")
    ap.add_argument("--time", default="25m", help="permuter search time per job (default %(default)s)")
    ap.add_argument("--deadline", type=float, default=MAX_DEADLINE, help=f"permute_farm --deadline (default and at most {MAX_DEADLINE})")
    ap.add_argument("--queue-wait", type=float, default=None, help="permute_farm --queue-wait (default its own)")
    ap.add_argument("--cores", type=int, default=8)
    ap.add_argument("--mem", default="1G")
    ap.add_argument("--work", default=str(Path.home() / ".cache/mml-tmp/permsweep"), help="one folder per row under this (default %(default)s)")
    ap.add_argument("--prepare-slots", type=int, default=8, help="clients before their submit (preparation and staging) at once (default %(default)s)")
    ap.add_argument("--attempts", type=int, default=2, help="launches per row before a failure is final (default %(default)s)")
    ap.add_argument("--remote", default=pf.REMOTE)
    ap.add_argument("--ssh", default=pf.SSH_DEFAULT)
    ap.add_argument("--client", default=str(ROOT / "tools/permute_farm.py"), help=argparse.SUPPRESS)
    ap.add_argument("--poll", type=float, default=5.0, help=argparse.SUPPRESS)
    ap.add_argument("--collect-every", type=float, default=300.0, help=argparse.SUPPRESS)
    ap.add_argument("--stop-wait", type=float, default=600.0, help=argparse.SUPPRESS)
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
    if resolver:
        a.resolver = resolver
    Path(a.work).mkdir(parents=True, exist_ok=True)
    lock = open(str(a.ledger) + ".lock", "a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        say(f"another sweep holds {a.ledger}.lock")
        return 2
    s = Sweep(a, root)
    s.add_rows(read_pool(a.pool))
    old = {n: signal.signal(n, s.on_signal) for n in (signal.SIGINT, signal.SIGTERM)}
    try:
        return s.run()
    finally:
        for n, h in old.items():
            signal.signal(n, h)
        lock.close()


if __name__ == "__main__":
    sys.exit(main())
