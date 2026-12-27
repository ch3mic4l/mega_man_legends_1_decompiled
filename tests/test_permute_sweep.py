"""tools/permute_sweep.py with a fake permute_farm client and a fake `mjs` (no network, no scheduler, no game data, no build): the ledger rows and their
scores, seeds, the --jobs cap, a resumed sweep that skips finished rows, a stop by SIGTERM (clients cancelled, rows `stopped`), a client that ends without
a confirmed cleanup (its job cancelled here, or the row kept `running` when the cancel is not confirmed), an adopted row collected from the farm, the
argument checks."""
import importlib.util
import json
import os
import signal
import sys
import threading
import time
from pathlib import Path

import pytest
import ready_clock

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("permute_sweep", ROOT / "tools/permute_sweep.py")
ps = importlib.util.module_from_spec(spec)
sys.modules["permute_sweep"] = ps
spec.loader.exec_module(ps)

FAKE_CLIENT = r'''#!/usr/bin/env python3
import json, os, signal, sys, time
from pathlib import Path
cfg = json.loads(Path(os.environ["FAKE_CFG"]).read_text())
state = Path(os.environ["FAKE_STATE"])
args = sys.argv[1:]
def log(event):
    with open(state / "events", "a") as f:
        f.write(json.dumps(event) + "\n")
if args[0] == "--collect":
    job = args[1]
    out = Path(args[args.index("--out") + 1])
    mode = cfg.get("collect", {}).get(job, "gone")
    if isinstance(mode, list):          # one answer per call, the last one repeated
        seen = sum(1 for l in (state / "events").read_text().splitlines() if json.loads(l).get("collect") == job) if (state / "events").exists() else 0
        mode = mode[min(seen, len(mode) - 1)]
    log({"collect": job})
    if mode == "fail2":
        print("permute_farm: ssh: connection reset", file=sys.stderr); sys.exit(2)
    if mode == "gone":
        print(f"permute_farm: {job}: gone", file=sys.stderr); sys.exit(1)
    if mode == "partial":
        print(f"func_X {job} score 7 partial"); sys.exit(0)
    (out / "output-0-1").mkdir(parents=True, exist_ok=True)
    print(f"func_X {job} score 0"); sys.exit(0)
func = args[0]
work = Path(args[args.index("--workdir") + 1])
mode = cfg["modes"].get(func, "none")
n = len(list(state.glob("launch-*")))
tag = f"-{os.getpid()}" if cfg.get("pidjobs") else ""
(state / f"launch-{n}-{func}{tag}").write_text(" ".join(args))
log({"start": func, "t": time.time()})
if cfg.get("barrier_func") == func:
    # Both clients must have started before either may finish. A fixed sleep
    # cannot guarantee overlap when the other sweep is descheduled.
    (state / f"ready-{os.getpid()}").touch()
    deadline = time.monotonic() + 120
    while len(list(state.glob("ready-*"))) < 2:
        if time.monotonic() >= deadline:
            raise RuntimeError("second sweep never reached the client barrier")
        time.sleep(0.02)
stop = []
signal.signal(signal.SIGTERM, lambda *a: stop.append(1))
if mode == "error":
    print("permute_farm: error: no such function", file=sys.stderr); sys.exit(2)
d = work / "nonmatchings" / func
d.mkdir(parents=True, exist_ok=True)
print(f"permute: {func} (main/game): permuter directory {d}", flush=True)
job = f"jx{os.getpid()}{func[-1].lower()}" if cfg.get("pidjobs") else f"jx{n:04d}{func[-1].lower()}"
time.sleep(cfg.get("stage", 0))
log({"job": func, "t": time.time()})
print(f"permute_farm: job {job} submitted (8 cores, 1G, 60 s); waiting", file=sys.stderr, flush=True)
t0 = time.time()
while time.time() - t0 < cfg.get("sleep", 0.3) or (mode in ("slow", "unclean-slow", "kept-slow", "kept-resub") and not stop):
    if (work / "stop").exists():        # the sweep's stop of a client in these tests (fake_signals: no real signal)
        stop.append(1)
    if stop:
        break
    time.sleep(0.02)
log({"end": func, "t": time.time()})
if stop or mode == "unclean":
    if mode == "kept-resub":            # the job was lost and resubmitted; the signal came during the second job's note: it is kept
        job2 = job[:-1] + "r"
        print(f"permute_farm: resubmitted once: job {job2}, 1G; collect it later: x", file=sys.stderr, flush=True)
        print(f"permute_farm: interrupted; job {job2}'s run folder is kept for `--collect` (its job ended done, or its record could not be read): not cancelled; exit 2", file=sys.stderr)
        sys.exit(2)
    if mode == "kept-slow":
        print(f"permute_farm: interrupted; job {job}'s run folder is kept for `--collect` (its job ended done, or its record could not be read): not cancelled; exit 2", file=sys.stderr)
        sys.exit(2)
    if mode in ("unclean", "unclean-slow"):
        print("permute_farm: cleanup: cannot confirm the job ended", file=sys.stderr)
        print("permute_farm: interrupted, and NOT everything was cleaned up (see above); exit 2", file=sys.stderr); sys.exit(2)
    print("permute_farm: cancelled", file=sys.stderr); sys.exit(130)
if mode == "hit":
    (d / "output-0-1").mkdir()
    print(f"permute: best result: {d}/output-0-1/source.c (permuter score 0); then `ninja && tools/diff.py {func}`")
elif mode == "near":
    (d / "output-12-1").mkdir()
    print(f"permute: best result: {d}/output-12-1/source.c (permuter score 12); then `ninja && tools/diff.py {func}`")
else:
    print("permute: no output written: nothing scored better than the start. Results go to x/output-<score>-<n>/")
sys.exit(0)
'''

# The scheduler the sweep asks (`mjs status JOB --json`, `mjs cancel ... JOB`): its states come from cfg.json.
FAKE_MJS = r'''#!/usr/bin/env python3
import json, os, sys
from pathlib import Path
state = Path(os.environ["FAKE_STATE"])
cfg = json.loads(Path(os.environ["FAKE_CFG"]).read_text())
a = sys.argv[1:]
if a[0] == "cancel":
    with open(state / "cancels", "a") as f:
        f.write(a[-1] + "\n")
    sys.exit(0)
if a[0] == "status":
    if a[1] in cfg.get("statusfail", []):
        print("mjs: scheduler offline", file=sys.stderr); sys.exit(5)
    cancelled = (state / "cancels").read_text().split() if (state / "cancels").exists() else []
    if a[1] in cfg.get("farmstate", {}):
        st = cfg["farmstate"][a[1]]
    elif a[1] in cfg.get("stuck", []):
        st = "running"
    elif a[1] in cancelled or not a[1].startswith("jx"):
        st = "cancelled"
    else:
        st = "running"                  # a job a fake client submitted runs until it is cancelled
    print(json.dumps({"id": a[1], "state": st, "active": st == "running"}))
    sys.exit(0)
sys.exit(3)
'''


class Env:
    def __init__(self, tmp, monkeypatch):
        self.tmp = tmp
        self.mp = monkeypatch
        self.state = tmp / "state"
        self.state.mkdir()
        self.bin = tmp / "bin"
        self.bin.mkdir()
        for name, text in (("client.py", FAKE_CLIENT), ("mjs", FAKE_MJS)):
            p = self.bin / name
            p.write_text(text)
            p.chmod(0o755)
        monkeypatch.setenv("PATH", f"{self.bin}:{os.environ['PATH']}")
        monkeypatch.setenv("FAKE_STATE", str(self.state))
        monkeypatch.setenv("FAKE_CFG", str(tmp / "cfg.json"))
        self.ledger = tmp / "ledger.tsv"
        self.pool = tmp / "pool.txt"
        self.late = None                    # stop_soon's guard: what the stop waited for in vain
        self.cfg(modes={})

    def cfg(self, **kw):
        (self.tmp / "cfg.json").write_text(json.dumps(kw))

    def write_pool(self, *funcs):
        self.pool.write_text("## Retry pool\nRetry evidence: required\n" + "".join(f"- {f}\n" for f in funcs) + "Allowed exclusions: x\n")

    def argv(self, *extra):
        return [str(self.pool), "--ledger", str(self.ledger), "--work", str(self.tmp / "work"), "--client", str(self.bin / "client.py"),
                "--ssh", "unused", "--remote", "me@fake", "--poll", "0.02", "--collect-every", "0.05", "--stop-wait", "10", "--time", "60s", *extra]

    def run(self, *extra, resolver=None):
        res = resolver or (lambda root, pairs: {p: "main/game" if p[1] != "func_nounit" else None for p in pairs})
        rc = ps.main(self.argv(*extra), root=self.tmp, resolver=res)
        assert not self.late, self.late
        return rc

    def want(self, row, work, *extra):
        """The whole launch argv the sweep (run with `extra`) builds for `row` in the attempt folder `work`."""
        return ps.Sweep(ps.parse(self.argv(*extra)), root=self.tmp).launch_argv(row, Path(work))

    def rows(self):
        return ps.Ledger(self.ledger).rows

    def events(self):
        p = self.state / "events"
        return [json.loads(x) for x in p.read_text().splitlines()] if p.exists() else []

    def submitted(self, n=1):
        """A condition for stop_soon: N clients have their job."""
        return lambda: sum(1 for e in self.events() if "job" in e) >= n

    def collects(self, job, n=1):
        """A condition for stop_soon: JOB's result has been asked for N times."""
        return lambda: sum(1 for e in self.events() if e.get("collect") == job) >= n

    def launches(self):
        return sorted(p.name for p in self.state.glob("launch-*"))

    def cancels(self):
        p = self.state / "cancels"
        return p.read_text().split() if p.exists() else []


@pytest.fixture
def env(tmp_path, monkeypatch):
    return Env(tmp_path, monkeypatch)


def test_pool_lines():
    p = ps.POOL_RE
    assert p.match("- main:func_800176A4").groups() == ("main", "func_800176A4", None)
    assert p.match("- shl_06:func_800D8854").groups() == ("shl_06", "func_800D8854", None)
    assert p.match("- st1d:Stg_spawn_pass_nodes start=r1/source.c").groups() == ("st1d", "Stg_spawn_pass_nodes", "r1/source.c")
    assert not p.match("Allowed exclusions: not-functional, branch-changed")
    assert not p.match("Retry evidence: required")


def test_rows_scores_and_seeds(env, capsys):
    env.write_pool("main:func_A", "st1a:func_B", "main:func_C", "main:func_nounit")
    env.cfg(modes={"func_A": "hit", "func_B": "near", "func_C": "error"})
    assert env.run("--seeds", "2") == 0
    r = env.rows()
    assert sorted(r) == sorted(f"{u}:{f}#{k}" for u, f in (("main", "func_A"), ("st1a", "func_B"), ("main", "func_C"), ("main", "func_nounit")) for k in (1, 2))
    for k in (1, 2):
        a = r[f"main:func_A#{k}"]
        assert a["state"] == "done" and a["score"] == "0" and a["result"].endswith("/nonmatchings/func_A/output-0-1") and a["job"].startswith("j")
        assert r[f"st1a:func_B#{k}"]["score"] == "12"
        assert r[f"main:func_C#{k}"]["state"] == "failed" and "no such function" in r[f"main:func_C#{k}"]["note"]
        assert r[f"main:func_nounit#{k}"]["state"] == "failed" and r[f"main:func_nounit#{k}"]["attempts"] == "0"
    # each run has its own work folder, the unit, the farm options the sweep was given
    args = [(env.state / n).read_text() for n in env.launches()]
    assert len({a.split("--workdir ")[1].split()[0] for a in args}) == len(args)
    assert all("--unit main/game" in a and "--deadline 1800" in a and "--where any" in a for a in args)
    ps.status(env.ledger)
    out = capsys.readouterr().out
    assert "hits 2" in out and "hit main:func_A#1" in out


def test_resume_skips_finished_rows_and_retries_failures(env):
    env.write_pool("main:func_A", "main:func_C")
    env.cfg(modes={"func_A": "hit", "func_C": "error"})
    assert env.run() == 0
    assert len(env.launches()) == 2
    assert env.run() == 0                       # func_A done: skipped; func_C failed once: one more attempt (default 2)
    assert len(env.launches()) == 3 and env.launches()[-1].endswith("func_C")
    assert env.run() == 0                       # out of attempts
    assert len(env.launches()) == 3
    assert env.rows()["main:func_C#1"]["attempts"] == "2"


def test_jobs_cap(env):
    env.write_pool(*[f"main:func_{i}" for i in range(6)])
    env.cfg(modes={}, sleep=0.4)
    assert env.run("--jobs", "2") == 0
    spans = {}
    for e in env.events():
        if "start" in e:
            spans.setdefault(e["start"], [None, None])[0] = e["t"]
        if "end" in e:
            spans[e["end"]][1] = e["t"]
    assert len(spans) == 6
    for f, (s, _) in spans.items():
        assert sum(1 for s2, e2 in spans.values() if s2 <= s < e2) <= 2


def fake_signals(env):
    """The sweep's signal table without a real signal (m7-checkhard2 r1 P6, m7-checkhard2fix r1 P3): main() installs its handlers through a fake
    `signal.signal` that records them (nothing reaches the process's signal table); the sweep's stop of a client (Client.term) touches `stop` in
    the client's work folder, which the fake client polls; any real signal send by the sweep fails the test. Installed once per test."""
    if getattr(env, "handlers", None) is not None:
        return env.handlers
    handlers = env.handlers = {}

    def install(num, handler):
        old = handlers.get(num, signal.SIG_DFL)
        handlers[num] = handler
        return old

    def forbid(*a, **kw):
        raise AssertionError(f"a real signal was sent: {a}")
    env.mp.setattr(ps.signal, "signal", install)
    env.mp.setattr(ps.subprocess.Popen, "send_signal", forbid)
    env.mp.setattr(ps, "signal_pinned", forbid)
    env.mp.setattr(ps.Client, "term", lambda self: (Path(self.work) / "stop").touch())
    return handlers


def fire(handlers):
    """Call the sweep's own SIGTERM handler, as the signal would (nothing is sent)."""
    h = handlers.get(signal.SIGTERM)
    if callable(h):
        h(signal.SIGTERM, None)


def stop_soon(env, when):
    """A stop: the sweep's SIGTERM handler called directly (fake_signals) once `when()` is true, however late that is. If it never is, the
    guard stops the sweep and Env.run fails with those words."""
    handlers = fake_signals(env)

    def wait():
        try:
            ready_clock.wait_ready(when)
        except Exception as e:  # noqa: BLE001  (whatever it is, the sweep must be stopped and the test told)
            env.late = f"the sweep never came to the point where the test stops it: {e}"
        fire(handlers)
    t = threading.Thread(target=wait, daemon=True)
    t.start()
    return t


def test_sigterm_stops_clients_cleanly(env):
    env.write_pool("main:func_A", "main:func_B", "main:func_C")
    env.cfg(modes={"func_A": "slow", "func_B": "slow", "func_C": "slow"})
    stop_soon(env, env.submitted(2))
    assert env.run("--jobs", "2") == 130
    r = env.rows()
    assert r["main:func_A#1"]["state"] == r["main:func_B#1"]["state"] == "stopped"
    assert r["main:func_C#1"]["state"] == "pending"            # never launched
    assert env.cancels() == []                                  # the clients cancelled their own jobs
    env.cfg(modes={"func_A": "hit"})
    assert env.run() == 0                                       # stopped rows run again
    assert all(x["state"] == "done" for x in env.rows().values())


def test_unclean_client_job_is_cancelled_here(env):
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "unclean-slow"})
    stop_soon(env, env.submitted())
    assert env.run() == 130
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "stopped" and "cancelled by the sweep" in r["note"]
    assert env.cancels() == [r["job"]]


def test_unconfirmed_cancel_keeps_the_row_running(env):
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "unclean-slow"}, stuck=[])
    stop_soon(env, env.submitted())
    # the job id is only known once the client printed it: make every id stuck
    orig = ps.MJSFarm.state
    ps.MJSFarm.state = lambda self, job: (False, "running")
    try:
        assert env.run() == 2
    finally:
        ps.MJSFarm.state = orig
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["job"] and "cancel not confirmed" in r["note"]


def test_unclean_end_without_a_stop_is_collected(env):
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "unclean"}, collect={"jx0000a": "hit"})
    assert env.run() == 0
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["note"] == "collected" and r["job"] == "jx0000a"
    assert env.cancels() == []


def test_adopted_row_is_collected(env):
    env.write_pool("main:func_A", "main:func_B", "main:func_C")
    env.cfg(modes={})
    led = ps.Ledger(env.ledger)
    for f in ("func_A", "func_B", "func_C"):
        r = {k: "" for k in ps.FIELDS}
        r.update(row=f"main:{f}#1", unit="main", func=f, seed="1", objunit="main/game", state="running", job=f"job{f[-1].lower()}aaaa", attempts="1")
        led.rows[r["row"]] = r
    led.save()
    env.cfg(modes={}, collect={"jobaaaaa": "hit", "jobbaaaa": "gone"})
    assert env.run() == 0
    r = env.rows()
    assert r["main:func_A#1"]["state"] == "done" and r["main:func_A#1"]["score"] == "0" and r["main:func_A#1"]["note"] == "collected"
    for f, job in (("func_B", "jobbaaaa"), ("func_C", "jobcaaaa")):
        # gone and ended cancelled (the fake scheduler's state of these jobs): a finished attempt, launched again in the same run (m7-sweepretry1)
        b = r[f"main:{f}#1"]
        assert b["state"] == "done" and b["attempts"] == "2" and b["score"] == "none"
        assert b["fails"] == f"a1 job {job} ended without a result to collect (collect exit 1): job state cancelled"
    assert len(env.launches()) == 2
    assert env.run() == 0 and len(env.launches()) == 2          # nothing left to run
    assert env.rows()["main:func_B#1"]["state"] == "done"


def test_adopted_partial_job_is_asked_again(env):
    env.write_pool("main:func_A")
    led = ps.Ledger(env.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row="main:func_A#1", unit="main", func="func_A", seed="1", objunit="main/game", state="running", job="jobpart01", attempts="1")
    led.rows[r["row"]] = r
    led.save()
    # The fake's response sequence advances only after a collection, regardless
    # of how long it takes to start the first client.
    env.cfg(modes={}, collect={"jobpart01": ["partial", "hit"]})
    assert env.run() == 0
    assert env.rows()["main:func_A#1"]["state"] == "done"
    assert sum(1 for e in env.events() if e.get("collect") == "jobpart01") >= 2


def test_one_sweep_per_ledger(env):
    env.write_pool("main:func_A")
    import fcntl
    with open(str(env.ledger) + ".lock", "a") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        assert env.run() == 2
    assert env.launches() == []


@pytest.mark.parametrize("bad", [["--deadline", "2400"], ["--time", "30m"], ["--jobs", "0"], ["--seeds", "0"], []])
def test_bad_arguments(tmp_path, bad):
    argv = ([] if bad == [] else [str(tmp_path / "pool")]) + ["--ledger", str(tmp_path / "l.tsv")] + bad
    with pytest.raises(SystemExit):
        ps.parse(argv)


def test_slots_hold_until_the_job_id(env):
    env.write_pool(*[f"main:func_{i}" for i in range(4)])
    env.cfg(modes={}, stage=0.3, sleep=0.1)
    assert env.run("--prepare-slots", "1") == 0
    start = {e["start"]: e["t"] for e in env.events() if "start" in e}
    job = {e["job"]: e["t"] for e in env.events() if "job" in e}
    assert len(start) == len(job) == 4
    for f, t in start.items():                  # no other client is between its start and its job line when one starts
        assert sum(1 for g in start if g != f and start[g] <= t < job[g]) == 0


@pytest.mark.parametrize("relative", [False, True])
def test_adopts_a_live_client_from_a_dead_sweep(env, relative, monkeypatch, capsys):
    """permsweep1fix2 finding 3: a pre-upgrade launcher passed `--work` verbatim, so a relative `--workdir` (resolved against the client's cwd, the
    sweep's root) is still that row's client when the new sweep runs with an absolute `--work`."""
    import subprocess
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "hit"}, barrier_func="func_A")       # the client runs until a second `ready-*` file: the one written after the adoption
    w = ps.legacy_workdir(env.tmp / "work", "main:func_A#1")      # a ledger from before the `work` column still resumes
    w.mkdir(parents=True)
    arg = os.path.relpath(w, env.tmp) if relative else str(w)
    with open(w / "client.log", "w") as log:
        p = subprocess.Popen([sys.executable, str(env.bin / "client.py"), "func_A", "--workdir", arg], cwd=env.tmp, stdout=log, stderr=subprocess.STDOUT,
                             start_new_session=True)
    led = ps.Ledger(env.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row="main:func_A#1", unit="main", func="func_A", seed="1", objunit="main/game", state="running", pid=str(p.pid), attempts="1")
    led.rows[r["row"]] = r
    led.save()
    ready_clock.wait_ready(lambda: list(env.state.glob("ready-*")))       # the sweep looks at a client that is up, and still runs
    real = ps.Sweep.adopt

    def adopt(sweep):
        real(sweep)
        (env.state / "ready-adopted").touch()
    monkeypatch.setattr(ps.Sweep, "adopt", adopt)
    assert env.run() == 0
    p.wait()
    assert f"main:func_A#1: adopted the running client {p.pid}" in "".join(capsys.readouterr())
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["job"] == "jx0000a"
    assert len(env.launches()) == 1                  # only the adopted client ran


def running_row(env, func, job="", pid=""):
    led = ps.Ledger(env.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row=f"main:{func}#1", unit="main", func=func, seed="1", objunit="main/game", state="running", job=job, pid=pid, attempts="1")
    led.rows[r["row"]] = r
    led.save()


def guard(env, after):
    """A watchdog: the sweep's SIGTERM handler called directly after `after` s unless cancelled (a sweep that would never end fails its test
    instead of hanging; fake_signals, no real signal)."""
    handlers = fake_signals(env)
    t = threading.Timer(after, lambda: fire(handlers))
    t.start()
    return t


DRIVER = r"""
import importlib.util, sys
spec = importlib.util.spec_from_file_location("permute_sweep", sys.argv[1])
ps = importlib.util.module_from_spec(spec); sys.modules["permute_sweep"] = ps; spec.loader.exec_module(ps)
sys.exit(ps.main(sys.argv[3:], root=sys.argv[2], resolver=lambda root, pairs: {p: "main/game" for p in pairs}))
"""


def test_two_ledgers_never_share_a_folder(env):
    """Finding 1 (permsweep1 review): two sweeps with their own ledgers over the same rows and the same --work at once, and two rows that the old
    encoding made one folder (`st1a_x:func_B`, `st1a:x_func_B`): every attempt has a folder of its own, and each row's log holds its own job."""
    import subprocess
    env.write_pool("main:func_A", "st1a_x:func_B", "st1a:x_func_B")
    env.cfg(modes={"func_A": "hit", "func_B": "near", "x_func_B": "near"}, sleep=0, pidjobs=True, barrier_func="func_A")
    other = env.tmp / "other.tsv"
    drv = env.tmp / "driver.py"
    drv.write_text(DRIVER)
    common = [str(env.pool), "--work", str(env.tmp / "work"), "--client", str(env.bin / "client.py"), "--ssh", "unused", "--remote", "me@fake",
              "--poll", "0.02", "--collect-every", "0.05", "--stop-wait", "10", "--time", "60s"]
    p = subprocess.Popen([sys.executable, str(drv), str(ROOT / "tools/permute_sweep.py"), str(env.tmp), "--ledger", str(other), *common], stdin=subprocess.DEVNULL)
    try:
        assert env.run() == 0
        assert p.wait(timeout=120) == 0
    finally:
        if p.poll() is None:
            p.terminate()
            p.wait(timeout=120)
    mine, theirs = env.rows(), ps.Ledger(other).rows
    folders = []
    for rows in (mine, theirs):
        assert len(rows) == 3 and all(r["state"] == "done" for r in rows.values())
        for r in rows.values():
            assert r["job"] and r["job"] in (Path(r["work"]) / "client.log").read_text()
            folders.append(r["work"])
    assert len(set(folders)) == 6
    assert ps.row_folder("st1a_x:func_B#1") != ps.row_folder("st1a:x_func_B#1")
    # the two sweeps ran the same rows at the same time
    starts = [e["t"] for e in env.events() if e.get("start") == "func_A"]
    ends = [e["t"] for e in env.events() if e.get("end") == "func_A"]
    assert len(starts) == 2 and max(starts) < min(ends)


def test_launch_interrupted_before_the_pid_record(env):
    """Finding 3: the sweep dies between the client's process creation and the record of its pid. The client waits at the gate (no work done); the
    next sweep stops it and runs a new attempt in a new folder, leaving the first attempt's log alone."""
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "hit"})

    def die(self, row, pid):
        raise RuntimeError("the sweep died here")
    orig = ps.Sweep.record
    ps.Sweep.record = die
    try:
        with pytest.raises(RuntimeError):
            env.run()
    finally:
        ps.Sweep.record = orig
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["pid"] == "" and r["work"].endswith("/a1")
    first = Path(r["work"])
    client = env.bin / "client.py"
    gated, _ = ps.find_launchers(first, client, env.want("main:func_A#1", first))
    assert gated and env.launches() == []            # alive, held at the gate
    (first / "client.log").write_text("first attempt\n")
    assert env.run() == 0
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["work"].endswith("/a2") and r["attempts"] == "2", r["note"]
    assert ps.find_launchers(first, client, env.want("main:func_A#1", first))[0] == [] and len(env.launches()) == 1
    assert (first / "client.log").read_text() == "first attempt\n"


def test_a_released_but_unrecorded_gate_times_out(env, tmp_path):
    """The gate gives up on its own after --gate-wait when no sweep releases it."""
    import subprocess
    go = tmp_path / "never"
    rc = subprocess.run(["sh", "-c", ps.GATE, "sh", str(go), "3", "true"], capture_output=True, text=True, timeout=300)  # a gate that never gives up
    assert rc.returncode == 97 and "never released" in rc.stderr
    go.touch()
    assert subprocess.run(["sh", "-c", ps.GATE, "sh", str(go), "3", "sh", "-c", "exit 5"]).returncode == 5


def test_partial_package_of_an_ended_job_is_settled(env):
    """Finding 2: the package has no job.txt (a `partial` answer) but the farm shows the job ended: settled from what is there, not polled forever."""
    env.write_pool("main:func_A", "main:func_B")
    running_row(env, "func_A", job="jobpart02")
    running_row(env, "func_B", job="jobpart03")
    env.cfg(modes={}, collect={"jobpart02": "partial", "jobpart03": "partial"}, farmstate={"jobpart02": "failed", "jobpart03": "done"})
    collect = ps.Sweep.collect
    calls = {}

    def bounded_collect(sweep, row):
        calls[row] = calls.get(row, 0) + 1
        assert calls[row] <= 2, "an ended partial package was polled instead of settled"
        return collect(sweep, row)

    env.mp.setattr(ps.Sweep, "collect", bounded_collect)
    watchdog = guard(env, 120)
    try:
        assert env.run() == 0
    finally:
        watchdog.cancel()
    assert calls == {"main:func_A#1": 2, "main:func_B#1": 2}
    for f in ("func_A", "func_B"):
        r = env.rows()[f"main:{f}#1"]
        assert r["state"] == "done" and r["score"] == "7" and "without job.txt" in r["note"]
    assert env.launches() == []


def test_first_fetch_fails_the_job_is_kept(env):
    """Finding 2: a collect that cannot decide (exit 2, a transport error) while the farm shows the job done keeps the row and its job id; the next
    fetch collects the result."""
    env.write_pool("main:func_A")
    running_row(env, "func_A", job="jobflaky1")
    env.cfg(modes={}, collect={"jobflaky1": ["fail2", "hit"]}, farmstate={"jobflaky1": "done"})
    assert env.run() == 0
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["job"] == "jobflaky1" and r["note"] == "collected"
    assert sum(1 for e in env.events() if e.get("collect") == "jobflaky1") == 2 and env.launches() == []


def test_inconclusive_collects_leave_the_row_running(env):
    env.write_pool("main:func_A")
    running_row(env, "func_A", job="jobflaky2")
    env.cfg(modes={}, collect={"jobflaky2": "fail2"}, farmstate={"jobflaky2": "done"})
    assert env.run("--collect-tries", "3") == 2
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["job"] == "jobflaky2" and "inconclusive 3 times" in r["note"]
    env.cfg(modes={}, collect={"jobflaky2": "hit"}, farmstate={"jobflaky2": "done"})
    assert env.run() == 0 and env.rows()["main:func_A#1"]["state"] == "done" and env.launches() == []


def test_completed_orphan_at_sigterm_is_kept_for_collection(env):
    """Finding 4: an orphan's job completes while it waits for its next collection poll, and SIGTERM comes first: no cancel, no `stopped`; the
    row keeps its job, and the next run collects the result instead of running the row again."""
    env.write_pool("main:func_A")
    running_row(env, "func_A", job="jobdone01")
    env.cfg(modes={}, collect={"jobdone01": "partial"}, stuck=["jobdone01"])
    orig, asked = ps.MJSFarm.state, []

    def state(self, job):
        got = orig(self, job)
        if not asked:                       # it has been seen running: from here on it is done, and the next poll is 100 s away
            env.cfg(modes={}, collect={"jobdone01": "partial"}, farmstate={"jobdone01": "done"})
        asked.append(got)
        return got
    env.mp.setattr(ps.MJSFarm, "state", state)
    stop_soon(env, lambda: asked)
    assert env.run("--collect-every", "100") == 130
    r = env.rows()["main:func_A#1"]
    assert asked[0] == (False, "running")
    assert r["state"] == "running" and r["job"] == "jobdone01" and "collected on the next run" in r["note"]
    assert env.cancels() == []
    env.cfg(modes={}, collect={"jobdone01": "hit"}, farmstate={"jobdone01": "done"})
    assert env.run() == 0
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["job"] == "jobdone01" and env.launches() == []


def test_an_active_orphan_at_sigterm_is_cancelled(env):
    env.write_pool("main:func_A")
    running_row(env, "func_A", job="jobact01")
    env.cfg(modes={}, collect={"jobact01": "partial"}, farmstate={"jobact01": "running"})
    orig = ps.MJSFarm.state
    calls = []

    def state(self, job):
        got = orig(self, job)
        if not calls:                       # from here on the fake scheduler says cancelled once it is cancelled
            env.cfg(modes={}, collect={"jobact01": "partial"})
        calls.append(job)
        return got if (env.state / "cancels").exists() else (False, "running")
    ps.MJSFarm.state = state
    stop_soon(env, lambda: calls)
    try:
        assert env.run("--collect-every", "100") == 130
    finally:
        ps.MJSFarm.state = orig
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "stopped" and env.cancels() == ["jobact01"]


def gate_argv(work, client, go=None, wait="3000"):
    return ["sh", "-c", ps.GATE, "sh", str(go or Path(work) / "go"), wait, "nice", "-n", "10", sys.executable, str(client), "func_A", "--unit", "main/game",
            "--workdir", str(work), "--remote", "me@fake"]


def by_session(work, client, want):
    """find_launchers with each process named by its session: the shell at a gate forks for every `sleep`, and until that fork has become `sleep` it
    has the gate's own arguments and is listed too. Each process of the test leads a session, its forks are in it, no other process is. A fork that
    has ended before it could be asked: read again."""
    while True:
        found = ps.find_launchers(work, client, want)
        try:
            return [{os.getsid(pid) for pid, _ in part} for part in found]
        except ProcessLookupError:
            continue


def test_unrecorded_launch_recovery_signals_only_the_exact_launcher(env):
    """permsweep1fix2 finding 1: processes that only name the attempt folder (an editor on its log, a shell command with the path in an argument, a
    look-alike gate of another client program) are reported and left alone; only the gate with the launcher's exact argv is stopped."""
    import subprocess
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "hit"})
    w = env.tmp / "work" / ps.ledger_space(env.ledger) / ps.row_folder("main:func_A#1") / "a1"
    w.mkdir(parents=True)
    running_row(env, "func_A")
    led = ps.Ledger(env.ledger)
    led.set("main:func_A#1", work=w)
    client = env.bin / "client.py"
    other = env.bin / "other.py"
    other.write_text((env.bin / "client.py").read_text())
    want = env.want("main:func_A#1", w)
    assert want[:4] == ["sh", "-c", ps.GATE, "sh"] and "--deadline" in want and "--ssh" in want      # the real launch shape, every option
    func_b = [x if x != "func_A" else "func_B" for x in want]                      # permsweep1fix3 finding 1: the same client and folder,
    opts = env.want("main:func_A#1", w, "--cores", "4")                              # another function or other options
    procs = {
        "gate": subprocess.Popen(want, stdin=subprocess.DEVNULL, start_new_session=True),
        "otherfunc": subprocess.Popen(func_b, stdin=subprocess.DEVNULL, start_new_session=True),
        "otheropts": subprocess.Popen(opts, stdin=subprocess.DEVNULL, start_new_session=True),
        "editor": subprocess.Popen([sys.executable, "-c", "import time; time.sleep(600)", str(w / "client.log")], start_new_session=True),
        "shell": subprocess.Popen(["sh", "-c", f"sleep 600; echo {w} ", "sh"], start_new_session=True),
        "lookalike": subprocess.Popen(gate_argv(w, other), stdin=subprocess.DEVNULL, start_new_session=True),
        "subfolder": subprocess.Popen(gate_argv(w / "x", client, go=w / "go"), stdin=subprocess.DEVNULL, start_new_session=True),
    }
    try:
        others = ("editor", "shell", "lookalike", "subfolder", "otherfunc", "otheropts")
        ready_clock.wait_ready(lambda: len(set.union(*by_session(w, client, want))) >= len(procs))      # each is its own program by now
        hits, refused = by_session(w, client, want)
        assert hits == {procs["gate"].pid}
        assert refused == {procs[k].pid for k in others}
        assert env.run() == 0
        procs["gate"].wait(timeout=ready_clock.GUARD)                       # (reaped by the sweep's waitpid here: the test is its parent too)
        assert ps.proc_ident(procs["gate"].pid) is None
        for k in others:
            assert procs[k].poll() is None, k                 # never signalled
        r = env.rows()["main:func_A#1"]
        assert r["state"] == "done" and r["work"].endswith("/a2") and len(env.launches()) == 1
        assert not (w / "go").exists()
    finally:
        for p in procs.values():
            if p.poll() is None:
                os.killpg(p.pid, signal.SIGKILL)         # its own session: the shell's sleep goes with it
                p.wait()


def fake_proc(root, pid, argv, uid, start=1234, cwd=None):
    d = root / str(pid)
    d.mkdir(parents=True)
    (d / "cmdline").write_bytes(b"\0".join(x.encode() for x in argv) + b"\0")
    (d / "status").write_text(f"Name:\tsh\nState:\tS (sleeping)\nUid:\t{uid}\t{uid}\t{uid}\t{uid}\n")
    (d / "stat").write_text(f"{pid} (sh) S 1 " + " ".join(["0"] * 17) + f" {start} 0 0\n")
    if cwd:
        (d / "cwd").symlink_to(cwd)


def test_launcher_identity_on_a_fake_proc(tmp_path, monkeypatch):
    """The exact-argv identity: this user's exact gate is a launcher; another user's exact gate, a flattened-substring look-alike, and a relative
    `--workdir` resolved against the wrong cwd are not."""
    proc = tmp_path / "proc"
    work = tmp_path / "work" / "a1"
    client = tmp_path / "client.py"
    me = os.getuid()
    fake_proc(proc, 101, gate_argv(work, client), me)
    fake_proc(proc, 102, gate_argv(work, client), me + 1)
    fake_proc(proc, 103, ["vim", f"{work} ", "--workdir", str(work)], me)                       # names the folder, not the launcher
    rel = [sys.executable, str(client), "func_A", "--workdir", "work/a1"]
    fake_proc(proc, 104, rel, me, cwd=tmp_path)
    fake_proc(proc, 105, rel, me, cwd=tmp_path / "elsewhere")
    fake_proc(proc, 106, [x if x != "func_A" else "func_B" for x in gate_argv(work, client)], me)   # the same gate, another function
    fake_proc(proc, 107, [sys.executable, "client.py", "func_A", "--workdir", str(work)], me, cwd=tmp_path)            # a relative client path
    fake_proc(proc, 108, [sys.executable, "client.py", "func_A", "--workdir", str(work)], me, cwd=tmp_path / "other")  # another checkout's
    fake_proc(proc, 109, [sys.executable, str(tmp_path / "other/client.py"), "func_A", "--workdir", str(work)], me)
    monkeypatch.setattr(ps, "PROC", proc)
    want = gate_argv(work, client)
    hits, refused = ps.find_launchers(work, client, want)
    assert hits == [(101, (me, 1234))]
    assert dict(refused) == {102: f"uid {me + 1}, not this user's", 103: "not the launcher's exact command line",
                             106: "not the launcher's exact command line", 107: "not the launcher's exact command line",
                             108: "not the launcher's exact command line", 109: "not the launcher's exact command line"}
    assert ps.is_launcher(104, work, client) == (me, 1234)            # a pre-upgrade client: relative --workdir from its own cwd
    assert ps.is_launcher(105, work, client) is None
    assert ps.is_launcher(107, work, client) == (me, 1234)            # permsweep1fix3 finding 4: a relative client resolved against its cwd
    assert ps.is_launcher(108, work, client) is None and ps.is_launcher(109, work, client) is None     # same file name, another checkout
    assert ps.is_launcher(101, work, client, want) and not ps.is_launcher(104, work, client, want)


def test_a_reused_pid_is_never_signalled(env):
    """stop_launcher pins the process by its start time: a pid that now holds another process (another start time) gets no signal."""
    import subprocess
    w = env.tmp / "a1"
    w.mkdir()
    client = env.bin / "client.py"
    p = subprocess.Popen(gate_argv(w, client), stdin=subprocess.DEVNULL, start_new_session=True)
    try:
        want = gate_argv(w, client)
        ready_clock.wait_ready(lambda: ps.is_launcher(p.pid, w, client, want))
        ident = ps.is_launcher(p.pid, w, client, want)
        assert ident
        assert ps.stop_launcher(p.pid, (ident[0], ident[1] + 1), w, client, want) is True     # "gone": not the pinned process
        time.sleep(0.2)
        assert p.poll() is None
        assert ps.stop_launcher(p.pid, ident, w, client, want) is True
        p.wait(timeout=ready_clock.GUARD)
        assert ps.proc_ident(p.pid) is None
    finally:
        if p.poll() is None:
            p.kill()
            p.wait()


def test_a_client_stopped_after_its_job_ended_keeps_the_row_for_collection(env):
    """permsweep1fix2 finding 2: SIGTERM reaches a client whose job has already ended done; the client keeps its run folder (permute_farm's rescue)
    and says so instead of `cancelled`: the row keeps its job id, nothing is cancelled, and the next run collects the result."""
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "kept-slow"}, farmstate={"jx0000a": "done"})
    stop_soon(env, env.submitted())
    assert env.run() == 130
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["job"] == "jx0000a" and "collected on the next run" in r["note"]
    assert env.cancels() == []
    env.cfg(modes={}, collect={"jx0000a": "hit"}, farmstate={"jx0000a": "done"})
    assert env.run() == 0
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["job"] == "jx0000a" and len(env.launches()) == 1


@pytest.mark.parametrize("answer", ["partial", "gone"])
def test_unreadable_farm_status_counts_toward_the_collect_tries(env, answer):
    """permsweep1fix2 finding 4: a partial (or gone) collect followed by a farm status that cannot be read is an inconclusive answer: it uses the
    --collect-tries budget and the row stays `running` with its job, instead of polling forever."""
    env.write_pool("main:func_A")
    running_row(env, "func_A", job="jobblind1")
    env.cfg(modes={}, collect={"jobblind1": answer}, statusfail=["jobblind1"])
    t = guard(env, ready_clock.GUARD)
    try:
        assert env.run("--collect-tries", "3") == 2
    finally:
        t.cancel()
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["job"] == "jobblind1" and "inconclusive 3 times" in r["note"] and "cannot be read" in r["note"]
    assert sum(1 for e in env.events() if e.get("collect") == "jobblind1") == 3
    env.cfg(modes={}, collect={"jobblind1": "partial"}, farmstate={"jobblind1": "done"})
    assert env.run() == 0                                # readable again: settled from the partial package
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "7" and env.launches() == []


def test_a_kept_resubmitted_job_is_the_one_collected(env):
    """permsweep1fix3 finding 3: the client printed its first job, then the resubmitted one, then kept that run folder after a signal (the
    second job's note was cut short): the ledger keeps the latest id and the next run collects that job."""
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "kept-resub"}, farmstate={"jx0000r": "done", "jx0000a": "lost"})
    stop_soon(env, env.submitted())
    assert env.run() == 130
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "running" and r["job"] == "jx0000r" and r["jobs"] == "jx0000a jx0000r" and env.cancels() == []
    env.cfg(modes={}, collect={"jx0000r": "hit"}, farmstate={"jx0000r": "done"})
    assert env.run() == 0
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and [e["collect"] for e in env.events() if "collect" in e] == ["jx0000r"]


def test_an_adopted_client_is_known_by_its_identity_not_its_pid(tmp_path, monkeypatch):
    """permsweep1fix3 finding 4: an adopted client keeps the (uid, start time) it had when adopted. A pid reused by another process with the same
    client file name and the same work folder (another start time) is not it: poll() says it ended and term() never signals it."""
    proc = tmp_path / "proc"
    work = tmp_path / "work" / "a1"
    client = tmp_path / "client.py"
    me = os.getuid()
    argv = [sys.executable, str(client), "func_A", "--workdir", str(work)]
    fake_proc(proc, 201, argv, me, start=1234)
    monkeypatch.setattr(ps, "PROC", proc)
    sent = []

    def pinned(pid, check, sig):
        if check():
            sent.append(pid)
            return True
        return False
    monkeypatch.setattr(ps, "signal_pinned", pinned)
    ident = ps.is_launcher(201, work, client)
    c = ps.Client("main:func_A#1", work, pid=201, client=client, ident=ident)
    assert c.poll() is None
    c.term()
    assert sent == [201]                                  # the process adopted: signalled
    (proc / "201" / "stat").write_text("201 (sh) S 1 " + " ".join(["0"] * 17) + " 5678 0 0\n")     # the pid now holds another process
    assert ps.is_launcher(201, work, client) == (me, 5678)     # it would pass the argv check alone
    assert c.poll() == -1
    c.term()
    assert sent == [201]                                  # never signalled


def test_the_sweep_suites_send_no_real_signal():
    """m7-checkhard2fix r1 P3: the stop tests and the watchdog call the sweep's own handler (fake_signals); neither suite sends a real signal to
    this test process, so no `os.kill`, `signal.raise_signal` or `pthread_kill` remains in them."""
    for name in ("test_permute_sweep.py", "test_permute_sweep_matrix.py"):
        text = (ROOT / "tests" / name).read_text()
        for call in ("os.kill(", "raise_signal(", "pthread_kill("):
            assert call not in text.replace('"' + call, ""), f"{name}: {call}"


def test_pool_start_file_reaches_the_client_as_seed(env):
    """m7-permtune1: a second round starts a row from the first round's best output (`start=PATH`, relative to the pool),
    recorded in the ledger and passed as `permute_farm.py --seed PATH`; rows without one get no --seed."""
    (env.tmp / "r1").mkdir()
    start = env.tmp / "r1" / "source.c"
    start.write_text("int func_A(void) { return 0; }\n")
    env.pool.write_text(f"- main:func_A start={start.relative_to(env.pool.parent)}\n- main:func_B\n")
    starts = {}
    pool = ps.read_pool(env.pool, starts)
    assert pool == [("main", "func_A"), ("main", "func_B")] and starts == {("main", "func_A"): str(start.resolve())}
    a = ps.parse(env.argv("--seeds", "2"))
    a.resolver = lambda root, pairs: {pair: "main/game" for pair in pairs}
    sweep = ps.Sweep(a, root=env.tmp)
    sweep.add_rows(pool, starts)
    for k in (1, 2):
        argv = sweep.launch_argv(f"main:func_A#{k}", env.tmp / "w")
        assert argv[argv.index("--seed") + 1] == str(start.resolve())
    assert "--seed" not in sweep.launch_argv("main:func_B#1", env.tmp / "w")
    rows = ps.Ledger(env.ledger).rows
    assert rows["main:func_A#1"]["startfile"] == str(start.resolve()) and rows["main:func_B#1"]["startfile"] == ""


def test_pool_start_file_missing_is_refused_before_any_row(env):
    env.pool.write_text("- main:func_A start=nowhere/source.c\n")
    assert env.run() == 2
    assert not env.ledger.exists() or not ps.Ledger(env.ledger).rows
