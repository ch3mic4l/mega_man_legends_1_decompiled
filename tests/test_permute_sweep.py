"""tools/permute_sweep.py with a fake permute_farm client and a fake ssh/farm (no network, no farm, no game data, no build): the ledger rows and their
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
    log({"collect": job})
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
(state / f"launch-{n}-{func}").write_text(" ".join(args))
log({"start": func, "t": time.time()})
stop = []
signal.signal(signal.SIGTERM, lambda *a: stop.append(1))
if mode == "error":
    print("permute_farm: error: no such function", file=sys.stderr); sys.exit(2)
d = work / "nonmatchings" / func
d.mkdir(parents=True, exist_ok=True)
print(f"permute: {func} (main/game): permuter directory {d}", flush=True)
job = f"jx{n:04d}{func[-1].lower()}"
time.sleep(cfg.get("stage", 0))
log({"job": func, "t": time.time()})
print(f"permute_farm: job {job} submitted (8 cores, 1G, 60 s); waiting", file=sys.stderr, flush=True)
t0 = time.time()
while time.time() - t0 < cfg.get("sleep", 0.3) or (mode in ("slow", "unclean-slow") and not stop):
    if stop:
        break
    time.sleep(0.02)
log({"end": func, "t": time.time()})
if stop or mode == "unclean":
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

FAKE_SSH = """#!/usr/bin/env bash
shift
exec bash -c "$1"
"""

FAKE_FARM = r'''#!/usr/bin/env python3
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
    st = "running" if a[1] in cfg.get("stuck", []) else "cancelled"
    print(json.dumps({"id": a[1], "state": st, "active": st == "running"}))
    sys.exit(0)
sys.exit(3)
'''


class Env:
    def __init__(self, tmp, monkeypatch):
        self.tmp = tmp
        self.state = tmp / "state"
        self.state.mkdir()
        self.bin = tmp / "bin"
        self.bin.mkdir()
        for name, text in (("client.py", FAKE_CLIENT), ("ssh", FAKE_SSH), ("farm", FAKE_FARM)):
            p = self.bin / name
            p.write_text(text)
            p.chmod(0o755)
        monkeypatch.setenv("PATH", f"{self.bin}:{os.environ['PATH']}")
        monkeypatch.setenv("FAKE_STATE", str(self.state))
        monkeypatch.setenv("FAKE_CFG", str(tmp / "cfg.json"))
        self.ledger = tmp / "ledger.tsv"
        self.pool = tmp / "pool.txt"
        self.cfg(modes={})

    def cfg(self, **kw):
        (self.tmp / "cfg.json").write_text(json.dumps(kw))

    def write_pool(self, *funcs):
        self.pool.write_text("## Retry pool\nRetry evidence: required\n" + "".join(f"- {f}\n" for f in funcs) + "Allowed exclusions: x\n")

    def run(self, *extra, resolver=None):
        argv = [str(self.pool), "--ledger", str(self.ledger), "--work", str(self.tmp / "work"), "--client", str(self.bin / "client.py"),
                "--ssh", str(self.bin / "ssh"), "--remote", "me@fake", "--poll", "0.02", "--collect-every", "0.05", "--stop-wait", "10", "--time", "60s", *extra]
        res = resolver or (lambda root, pairs: {p: "main/game" if p[1] != "func_nounit" else None for p in pairs})
        return ps.main(argv, root=self.tmp, resolver=res)

    def rows(self):
        return ps.Ledger(self.ledger).rows

    def events(self):
        p = self.state / "events"
        return [json.loads(x) for x in p.read_text().splitlines()] if p.exists() else []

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
    assert p.match("- main:func_800176A4").groups() == ("main", "func_800176A4")
    assert p.match("- shl_06:func_800D8854").groups() == ("shl_06", "func_800D8854")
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


def stop_soon(after=1.0):
    threading.Timer(after, lambda: os.kill(os.getpid(), signal.SIGTERM)).start()


def test_sigterm_stops_clients_cleanly(env):
    env.write_pool("main:func_A", "main:func_B", "main:func_C")
    env.cfg(modes={"func_A": "slow", "func_B": "slow", "func_C": "slow"})
    stop_soon()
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
    stop_soon()
    assert env.run() == 130
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "stopped" and "cancelled by the sweep" in r["note"]
    assert env.cancels() == [r["job"]]


def test_unconfirmed_cancel_keeps_the_row_running(env):
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "unclean-slow"}, stuck=[])
    stop_soon()
    # the job id is only known once the client printed it: make every id stuck
    orig = ps.Farm.ended
    ps.Farm.ended = lambda self, job: False
    try:
        assert env.run() == 2
    finally:
        ps.Farm.ended = orig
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
    assert r["main:func_B#1"]["state"] == "failed"             # gone and ended: no result
    assert r["main:func_C#1"]["state"] == "failed"
    assert env.run() == 0                                        # failed rows run again (attempt 2)
    assert env.rows()["main:func_B#1"]["state"] == "done"


def test_adopted_partial_job_is_asked_again(env):
    env.write_pool("main:func_A")
    led = ps.Ledger(env.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row="main:func_A#1", unit="main", func="func_A", seed="1", objunit="main/game", state="running", job="jobpart01", attempts="1")
    led.rows[r["row"]] = r
    led.save()
    env.cfg(modes={}, collect={"jobpart01": "partial"})
    threading.Timer(0.5, lambda: env.cfg(modes={}, collect={"jobpart01": "hit"})).start()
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


def test_adopts_a_live_client_from_a_dead_sweep(env):
    import subprocess
    env.write_pool("main:func_A")
    env.cfg(modes={"func_A": "hit"}, sleep=0.8)
    w = ps.Sweep.workdir(type("S", (), {"work": env.tmp / "work"})(), "main:func_A#1")
    w.mkdir(parents=True)
    with open(w / "client.log", "w") as log:
        p = subprocess.Popen([sys.executable, str(env.bin / "client.py"), "func_A", "--workdir", str(w)], stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
    led = ps.Ledger(env.ledger)
    r = {k: "" for k in ps.FIELDS}
    r.update(row="main:func_A#1", unit="main", func="func_A", seed="1", objunit="main/game", state="running", pid=str(p.pid), attempts="1")
    led.rows[r["row"]] = r
    led.save()
    assert env.run() == 0
    p.wait()
    r = env.rows()["main:func_A#1"]
    assert r["state"] == "done" and r["score"] == "0" and r["job"] == "jx0000a"
    assert len(env.launches()) == 1                  # only the adopted client ran
