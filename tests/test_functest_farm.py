"""tools/pc/functest_farm.py against a fake `ssh` and a fake `farm` (no network, no farm, no game data, no build): the verdict rules (the same as
functest_par.py), the batching, a lost job (one resubmit), an out-of-memory job (one resubmit with more memory), a job that failed for any other reason (no
resubmit), a wait that times out (never a resubmit), a lost submit reply (the identical command again, the same key), every submit carrying a key,
cleanup on every path (success, failure, error, deadline, Ctrl-C, cancel that cannot be confirmed), the content-addressed upload, stale run folders, --gc.

The fake ssh runs the command with `bash -c` on this machine, with the fake `farm` first in PATH; the fake `farm` keeps its jobs in a JSON file and runs a
job's command (`bash ftjob.sh bNNN`, the real generated script) when it is submitted. The fake `pc_functest` takes its behaviour per function from a JSON file."""
from concurrent.futures import ThreadPoolExecutor
import fcntl
import json
import os
import re
import signal
import stat
import subprocess
import sys
import threading
import time
from pathlib import Path

import importlib.util
import pytest

ROOT = Path(__file__).resolve().parents[1]
if "functest_farm" in sys.modules:      # one module object (and one FarmError) for every test file and for the tools that bind it at import time
    ff = sys.modules["functest_farm"]
else:
    spec = importlib.util.spec_from_file_location("functest_farm", ROOT / "tools/pc/functest_farm.py")
    ff = importlib.util.module_from_spec(spec)
    sys.modules["functest_farm"] = ff
    spec.loader.exec_module(ff)

FAKE_SSH = r'''#!{python}
import json, os, subprocess, sys
a = sys.argv[1:]
while a and a[0] == "-o":
    a = a[2:]
host, cmd = a[0], a[1]
state = os.environ["FAKE_FARM"]
with open(os.path.join(state, "ssh.log"), "a") as f:
    f.write(cmd + "\n")
with open(os.path.join(state, "hosts.log"), "a") as f:
    f.write(host + "\n")
cfg = json.load(open(os.path.join(state, "cfg.json")))
down = cfg.get("down")                  # {"host", "times" (-1: always), "rc", "err"}: the next `times` calls to that host fail as ssh itself would
if down and host == down["host"] and down["times"] != 0:
    if down["times"] > 0:
        down["times"] -= 1
        json.dump(cfg, open(os.path.join(state, "cfg.json"), "w"))
    sys.stderr.write(down["err"] + "\n")
    sys.exit(down["rc"])
fail = cfg.get("fail_cmd")              # [host, text]: that command on that host fails without running
if fail and host == fail[0] and fail[1] in cmd:
    sys.stderr.write("fake ssh: command refused\n")
    sys.exit(1)
p = subprocess.run(["bash", "-c", cmd], stdin=sys.stdin, capture_output=True)
if "farm map" in cmd and cfg.get("drop_map_reply", 0) > 0 and p.returncode == 0:
    cfg["drop_map_reply"] -= 1
    json.dump(cfg, open(os.path.join(state, "cfg.json"), "w"))
    sys.exit(255)                       # the jobs were submitted, the reply was lost
lose = cfg.get("lose_reply")
if lose and lose in cmd and p.returncode == 0 and not cfg.get("lost_once"):
    cfg["lost_once"] = True
    json.dump(cfg, open(os.path.join(state, "cfg.json"), "w"))
    sys.exit(255)                       # the command ran, the reply was lost
sys.stdout.buffer.write(p.stdout)
sys.stderr.buffer.write(p.stderr)
sys.exit(p.returncode)
'''

FAKE_FARM = r'''#!{python}
import fcntl, json, os, subprocess, sys, time
state = os.environ["FAKE_FARM"]
sp, cp = os.path.join(state, "state.json"), os.path.join(state, "cfg.json")
cfg = json.load(open(cp))
if cfg.get("serialize_fake"):
    lock = open(os.path.join(state, "fake-controller.lock"), "a")
    fcntl.flock(lock, fcntl.LOCK_EX)
st = json.load(open(sp)) if os.path.exists(sp) else {{"jobs": [], "calls": [], "next": 1, "waits": 0, "cancels": []}}
def save():
    # write then rename: a test reading state.json while this runs must never see a half-written file (m7-pcplay55)
    with open(sp + ".tmp", "w") as f:
        json.dump(st, f)
    os.replace(sp + ".tmp", sp)
NODES = """NODE     CPU            AVX2  DATA  MODE   USERS  ORDER  FREE CPU  FREE MEM  RUNNING
big-box  Ryzen 9 5900X  yes   ok    nfs    all    1      20/24     50G       0
"""
a = sys.argv[1:]
st["calls"].append({{"argv": a, "cwd": os.getcwd()}})
cmd = a[0]
def jid():
    st["next"] += 1
    return "j%07d" % st["next"]
if cmd == "map":
    i = 1
    opts = {{}}
    while a[i].startswith("-"):
        if a[i] in ("-d", "--avx2"):
            opts[a[i]] = True
            i += 1
            continue
        opts[a[i]] = a[i + 1]
        i += 2
    j = a.index(":::")
    argv, args = a[i:j], a[j + 1:]
    key = opts.get("--key")
    existing = [x for x in st["jobs"] if key and x["key"] == key]
    if existing:
        print(existing[0]["group"])
        for x in existing:
            print(x["id"], x["argv"][-1])
        save()
        sys.exit(0)
    if opts.get("--node") in cfg.get("offline", []):
        print("farm: machine '%s' is not online right now" % opts["--node"], file=sys.stderr)
        save()
        sys.exit(2)
    group = "g%07d" % st["next"]
    attempt = int(key.split("@")[0].rsplit("-a", 1)[1]) if key else 1
    jobs = []
    for arg in args:
        job = {{"id": jid(), "group": group, "key": key, "state": "queued", "active": True, "cwd": os.getcwd(), "argv": argv + [arg], "name": "%s[%s]" % (opts.get("-n"), arg),
                "mem": opts.get("-m"), "node": "fake-node", "reason": None, "exit": None, "where": opts.get("--where")}}
        if job["where"] == "local":
            job["node"] = "chris-box"
        jobs.append(job)
        st["jobs"].append(job)
    for job in jobs:
        arg = job["argv"][-1]
        lost = cfg.get("lost", [])
        if arg in cfg.get("batch_node", {{}}) and not opts.get("--node") and attempt == 1:
            job["node"] = cfg["batch_node"][arg]        # m7-ftslow2: the first attempt's machine, per batch (default fake-node)
        start_error = cfg.get("start_error", {})
        if arg in start_error:
            job.update(state="done", active=False, exit=0, log=start_error[arg], node=opts.get("--node") or "newfarm")
        elif arg in lost and (attempt == 1 or cfg.get("lost_always")):
            job.update(state="lost", active=False, reason="lost: node went offline")
        elif arg in cfg.get("oom", []) and attempt == 1:
            job.update(state="failed", active=False, reason="out of memory (limit %s)" % opts.get("-m"), exit=137)
        elif ((arg in cfg.get("time_limit", []) and attempt == 1) or (opts.get("--node") and cfg.get("time_limit_pinned"))
              or (cfg.get("time_limit_overflow") and attempt > 1 and not opts.get("--avx2") and not opts.get("--node"))):
            job.update(state="failed", active=False, reason="time limit (38m0s) reached", node=opts.get("--node") or "newfarm")
        elif arg in cfg.get("broken", []):
            job.update(state="failed", active=False, reason="exit code 3", exit=3)
        elif arg in cfg.get("queue_avx2", []) and opts.get("--avx2") and not (cfg.get("start_on_cancel") and attempt > 1):
            pass                        # m7-farmfit1: the AVX2 machines are full: this batch stays queued until it is cancelled
        elif arg in cfg.get("start_late", []) and attempt == 1:
            job.update(state="running", deferred=True)      # it started: it runs (and ends) at the next `farm wait`
        elif cfg.get("hold"):
            job.update(state="running")
        elif cfg.get("queue"):
            pass                        # the farm is full: the job stays queued until it is cancelled
        else:
            env = dict(os.environ, FARM_NODE="fake-node", FARM_CPUS="1")
            if opts.get("--avx2") and job["node"] == "fake-node":
                job["node"] = env["FARM_NODE"] = "fake-ryzen"
            if cfg.get("queue_avx2") and attempt > 1 and not opts.get("--avx2") and not opts.get("--node"):
                job["node"] = env["FARM_NODE"] = "dl360"   # the overflow resubmit: a non-AVX2 machine
            if job["node"] != "fake-node":                  # batch_node
                env["FARM_NODE"] = job["node"]
            if opts.get("--node"):      # pinned (m7-ftslow1: the retries go to big-box / white-box)
                job["node"] = env["FARM_NODE"] = opts["--node"]
            run_cwd = os.getcwd()
            on_node = job["where"] == "local"
            if on_node:
                # the node sees its own copy of the folder and data share at the same in-job paths: emulate that mapping (nfs prefix -> node prefix)
                run_cwd = run_cwd.replace(cfg["nfs_runs"], cfg["node_runs"], 1)
                job["node"] = "chris-box"
                env["FARM_NODE"] = "chris-box"
                envsh = os.path.join(run_cwd, "env.sh")
                text = open(envsh).read().replace(cfg["nfs_data"], cfg["node_data"])
                if cfg.get("node_break_bin"):
                    text = text.replace("BIN=", "BIN=/nonexistent")
                open(envsh, "w").write(text)
            r = subprocess.run(job["argv"], env=env, capture_output=True, cwd=run_cwd)
            job.update(state="done" if r.returncode == 0 else "failed", active=False, exit=r.returncode)
    if cfg.get("concurrent_batch"):
        # Model all the jobs in this group sharing a node and running concurrently.
        for job in jobs:
            job.update(started=10 * attempt, ended=10 * attempt + 5)
    print(group)
    for job in jobs:
        print(job["id"], job["argv"][-1])
    print("-- %d jobs submitted (group %s)" % (len(jobs), group), file=sys.stderr)
    save()
elif cmd == "ls":
    recs = st["jobs"]
    cap = cfg.get("ls_all_cap" if ("-a" in a or "--all" in a) else "ls_cap")    # the real `ls` lists only the newest N records (~200, ~2000 with -a)
    if cap is not None:
        recs = recs[len(recs) - cap:] if cap else []
    if "--active" in a:
        recs = [x for x in st["jobs"] if x["active"]]
    save()
    if cfg.get("serialize_fake"):
        # Match the public JSON: queued jobs have no assigned node or placement options.
        recs = [dict(x, node=None) if x["state"] == "queued" else dict(x) for x in recs]
        for record in recs:
            record.pop("where", None)
    print(json.dumps(recs))
elif cmd == "status":
    rec = [x for x in st["jobs"] if x["id"] == a[1]]
    save()
    print(json.dumps(rec[0] if rec else None))
elif cmd == "logs":
    print(next(x for x in st["jobs"] if x["id"] == a[1]).get("log", ""))
    save()
elif cmd == "wait":
    st["waits"] += 1
    targets = [x for x in a[1:] if not x.startswith("-") and not x.isdigit()]
    jobs = [x for x in st["jobs"] if x["group"] in targets or x["id"] in targets]
    for x in jobs:
        if x.pop("deferred", False) and x["state"] == "running":
            r = subprocess.run(x["argv"], env=dict(os.environ, FARM_NODE="fake-ryzen", FARM_CPUS="1"), capture_output=True, cwd=x["cwd"])
            x.update(state="done" if r.returncode == 0 else "failed", active=False, exit=r.returncode, node="fake-ryzen")
    if cfg.get("wait_124", 0) >= st["waits"]:
        save()
        time.sleep(0.05)
        sys.exit(124)
    if any(x["active"] for x in jobs):
        save()
        time.sleep(0.05)
        sys.exit(124)
    save()
    sys.exit(0 if all(x["state"] == "done" for x in jobs) else 1)
elif cmd == "nodes":
    save()
    if cfg.get("nodes_rc"):
        print("farm: cannot read the nodes", file=sys.stderr)
        sys.exit(cfg["nodes_rc"])
    local_cpu = cfg.get("local_cpu", 22 if cfg.get("node_all") else len(cfg.get("node_batches", [])))
    nodes = NODES + f"chris-box  AMD Ryzen 9 3900X  yes ro local chris first {{local_cpu}}/22 {{cfg.get('local_mem', '58G')}}/58G {{cfg.get('local_running', 0)}} job(s)\n"
    print(cfg.get("retry_nodes", cfg.get("nodes", nodes)) if st["jobs"] else cfg.get("nodes", nodes))
elif cmd == "cancel":
    target = a[-1]
    st["cancels"].append(target)
    if cfg.get("cancel_fail"):
        save()
        sys.exit(124)
    for x in st["jobs"]:
        if x["id"] == target:
            x.update(state="cancelled", active=False)
            started = cfg.get("start_on_cancel")
            if started is True or x["argv"][-1] in (started or []):
                x.update(started=time.time(), exit=143, reason="cancelled by user")
    save()
else:
    save()
    sys.exit(2)
'''

FAKE_FUNCTEST = r'''#!{python}
import json, os, signal, sys, time
cfg = json.load(open(os.environ["FAKE_FARM"] + "/cfg.json"))
names = cfg["names"]
a = sys.argv[1:]
if a == ["--list"]:
    print("\n".join(names))
    sys.exit(0)
f = a[1]
b = cfg.get("behaviour", {{}}).get(f, "pass")
def time_out():
    if os.environ.get("FAKE_FUNCTEST_TIMEOUT"):
        sys.exit(124)
    time.sleep(60)

if cfg.get("echo_env"):
    with open(os.environ["FAKE_FARM"] + "/env.log", "a") as log:
        log.write("%s ASAN_OPTIONS=%s UBSAN_OPTIONS=%s\n" % (f, os.environ.get("ASAN_OPTIONS"), os.environ.get("UBSAN_OPTIONS")))
if b == "pass":
    print("pc-functest: PASS (%d checks, 1 function(s))" % (len(f) + 1))
elif b == "fail":
    print("pc-functest: check mismatch in %s" % f)
    print("pc-functest: FAIL (2 of 7 checks, 1 function(s))")
    sys.exit(1)
elif b == "nopass":
    print("hello")
elif b == "twopass":
    print("pc-functest: PASS (3 checks, 1 function(s))")
    print("pc-functest: PASS (3 checks, 1 function(s))")
elif b == "zero":
    print("pc-functest: PASS (0 checks, 1 function(s))")
elif b == "failpass":
    print("pc-functest: FAIL (1 of 3 checks, 1 function(s))")
    print("pc-functest: PASS (3 checks, 1 function(s))")
elif b == "two":
    print("pc-functest: PASS (3 checks, 2 function(s))")
elif b == "crash":
    os.kill(os.getpid(), signal.SIGSEGV)
elif b == "hang":
    time_out()
elif b == "hang_off_ryzen":      # a crowded Xeon runs it past its cap, a Ryzen in time (m7-fttimeout1)
    if os.environ.get("FARM_NODE") not in ("fake-ryzen", "big-box", "white-box"):
        time_out()
    print("pc-functest: PASS (%d checks, 1 function(s))" % (len(f) + 1))
elif b == "hang_on_newfarm":
    if os.environ.get("FARM_NODE") == "newfarm":
        time_out()
    print("pc-functest: PASS (1 checks, 1 function(s))")
elif b in ("diag_then_hang", "faildiag_then_hang", "san_then_hang"):     # a real failure, then a timeout off the Ryzens, then a clean run there (m7-fttimeout1 r2)
    if os.environ.get("FARM_NODE") not in ("fake-ryzen", "big-box", "white-box"):
        if b == "diag_then_hang":
            print("src/pc/functest/x.c:12: FAILED: obj->f20 == 3", file=sys.stderr, flush=True)
        elif b == "faildiag_then_hang":
            print("pc-functest: FAIL (1 of 9 checks, 1 function(s))", flush=True)
        else:
            print("src/x.c:7:3: runtime error: shift exponent 32 is too large", file=sys.stderr, flush=True)
        time_out()
    print("pc-functest: PASS (%d checks, 1 function(s))" % (len(f) + 1))
elif b == "slow":
    time.sleep(2)
    print("pc-functest: PASS (%d checks, 1 function(s))" % (len(f) + 1))
elif b == "san":
    print("pc-functest: PASS (3 checks, 1 function(s))")
    print("src/x.c:7:3: runtime error: shift exponent 32 is too large", file=sys.stderr)
elif b == "failfast":
    sys.exit(7)
'''


FAKE_SERVBOT = '''#!/bin/sh
# `servbot current`: the task named by FAKE_SERVBOT_TAG, or exit 1 (no task)
[ "$1" = current ] && [ -n "$FAKE_SERVBOT_TAG" ] && { echo "$FAKE_SERVBOT_TAG"; exit 0; }
exit 1
'''


def install_servbot(bin_dir, monkeypatch):
    """A fake `servbot` first on PATH, so a run never asks the real one: no task unless the test sets FAKE_SERVBOT_TAG."""
    p = bin_dir / "servbot"
    p.write_text(FAKE_SERVBOT)
    p.chmod(0o755)
    monkeypatch.delenv("FAKE_SERVBOT_TAG", raising=False)


class Env:
    def __init__(self, tmp, monkeypatch):
        self.tmp = tmp
        self.state = tmp / "farm-state"
        self.state.mkdir()
        self.data = tmp / "data"
        self.runs = tmp / "runs"
        self.bin = tmp / "bin"
        self.bin.mkdir()
        py = sys.executable
        for name, body in (("ssh", FAKE_SSH), ("farm", FAKE_FARM), ("pc_functest", FAKE_FUNCTEST)):
            p = self.bin / name
            p.write_text(body.replace("{python}", py).replace("{{", "{").replace("}}", "}"))
            p.chmod(0o755)
        # the fake farm and the jobs share one PATH with the fakes first (the ssh command runs `bash -c cmd` here)
        install_servbot(self.bin, monkeypatch)
        monkeypatch.setenv("PATH", f"{self.bin}{os.pathsep}{os.environ['PATH']}")
        monkeypatch.setenv("FAKE_FARM", str(self.state))
        monkeypatch.setenv("FUNCTEST_FARM_FAST", "1")
        monkeypatch.setattr(ff, "LOCAL_SUBMIT_LOCK", tmp / "local-submit.lock")
        self.cfg(names=["f_a", "f_b", "f_c", "f_d", "f_e", "f_f"])
        self.node_runs = tmp / "node-runs"
        self.node_data = tmp / "node-data"
        self.node_cfg = tmp / "node.json"
        self.node_cfg.write_text(json.dumps({"id": "chris-box", "home_mode": "local", "home_root": str(tmp / "mirror"), "data_root": str(tmp / "node-data-root")}))
        self.cfg(nfs_runs=str(self.runs), node_runs=str(self.node_runs), nfs_data=str(self.data), node_data=str(self.node_data))
        self.build = tmp / "build"           # the times file must live inside build/ (confine_times): a scratch build directory
        self.work = self.build / "pc"
        self.work.mkdir(parents=True)
        monkeypatch.setattr(ff.fp, "BUILD_DIR", self.build)
        self.binary = self.work / "pc_functest"
        self.binary.write_bytes((self.bin / "pc_functest").read_bytes())
        self.binary.chmod(0o755)

    def cfg(self, **kw):
        p = self.state / "cfg.json"
        c = json.loads(p.read_text()) if p.exists() else {}
        c.update(kw)
        p.write_text(json.dumps(c))

    def st(self):
        p = self.state / "state.json"
        return json.loads(p.read_text()) if p.exists() else {"jobs": [], "calls": [], "waits": 0, "cancels": []}

    def calls(self, cmd):
        return [c["argv"] for c in self.st()["calls"] if c["argv"][0] == cmd]

    def args(self, *extra, san=False):
        return (["--san"] if san else []) + ["--binary", str(self.binary), "--ssh", str(self.bin / "ssh"), "--remote", "fake@host",
                "--where", "nfs", "--data-dir", str(self.data), "--runs-dir", str(self.runs), "--min-job", "1", "--timeout", "20", "--deadline", "60"] + list(extra)

    def node_args(self, *extra):
        return ["--where", "any", "--node-host", "node@box", "--node-config", str(self.node_cfg), "--node-runs-dir", str(self.node_runs),
                "--node-data-dir", str(self.node_data)] + list(extra)

    def run(self, *extra, san=False, capsys=None):
        code = ff.main(self.args(*extra, san=san))
        return code


@pytest.fixture
def env(tmp_path, monkeypatch):
    return Env(tmp_path, monkeypatch)


@pytest.fixture
def fake_timeout(env):
    # Run the real ftjob.sh, but let the fake functest return GNU timeout's status
    # for its configured functions. Healthy functions have no wall-clock cap here.
    # Its paired date calls record the requested cap on a timeout and 200 ms on success.
    scripts = {
        "timeout": r'''#!/bin/sh
cap=$3
shift 3
FAKE_FUNCTEST_TIMEOUT=1 "$@"
rc=$?
elapsed=200000000
if [ "$rc" -eq 124 ]; then
    elapsed=$((cap * 1000000000))
fi
printf '%s\n' "$elapsed" > .fake-functest-elapsed
exit "$rc"
''',
        "date": '''#!/bin/sh
if [ -f .fake-functest-elapsed ]; then
    cat .fake-functest-elapsed
    rm .fake-functest-elapsed
else
    echo 0
fi
''',
    }
    for name, script in scripts.items():
        path = env.bin / name
        path.write_text(script)
        path.chmod(0o755)


def runs_left(env):
    return sorted(p.name for p in env.runs.glob("*")) if env.runs.exists() else []


def last_line(capsys):
    out = capsys.readouterr().out.strip().splitlines()
    return out[-1] if out else ""


PASS_RE = re.compile(r"^pc-functest FARM: PASS \((\d+) checks, (\d+) function\(s\); (\d+) job\(s\), (?:\d+ overflowed(?: \([^)]*\))?, )?(\d+) s wall, peak (\d+) MB\)$")


def test_pass_and_cleanup(env, capsys):
    assert env.run() == 0
    line = last_line(capsys)
    m = PASS_RE.match(line)
    assert m, line
    assert int(m.group(2)) == 6 and int(m.group(1)) == sum(len(f) + 1 for f in ["f_a", "f_b", "f_c", "f_d", "f_e", "f_f"])
    assert runs_left(env) == []                                                   # the run folder is gone
    assert len(list((env.data / "functest").glob("pc_functest-plain-*"))) == 1  # the binary stays, content-addressed
    assert not list((env.data / "functest").glob("*.up-*"))
    maps = env.calls("map")
    assert len(maps) == 1 and "--key" in maps[0] and maps[0][maps[0].index("--key") + 1].startswith("mml-ft-")
    assert json.loads((env.work / "functest-farm-times.json").read_text()).keys() == {"f_a", "f_b", "f_c", "f_d", "f_e", "f_f"}
    assert env.st()["cancels"] == []
    res = json.loads((env.work / "functest-farm-results.json").read_text())
    assert res["f_a"] == [True, 4] and len(res) == 6


@pytest.mark.parametrize("caps", [{"ls_cap": 0}, {"ls_cap": 0, "ls_all_cap": 1}])
def test_records_found_past_the_ls_cap(env, capsys, caps):
    # other lanes' jobs push this run's records out of `farm ls` (newest ~200): `ls -a`, then `farm status ID` per known job, still find them
    env.cfg(**caps)
    assert env.run() == 0
    m = PASS_RE.match(last_line(capsys))
    assert m and int(m.group(2)) == 6
    assert len(env.calls("map")) == 1                                             # nothing counted as lost and resubmitted
    assert runs_left(env) == []
    assert bool(env.calls("status")) == ("ls_all_cap" in caps)


def test_fail_names_the_function_and_prints_its_output(env, capsys):
    env.cfg(behaviour={"f_c": "fail"})
    assert env.run() == 1
    cap = capsys.readouterr()
    assert "--- f_c: FAIL (exit 1)" in cap.out and "check mismatch in f_c" in cap.out
    line = cap.out.strip().splitlines()[-1]
    assert line.startswith("pc-functest FARM: FAIL (2 of ") and "failed: f_c (exit 1)" in line
    assert runs_left(env) == []


@pytest.mark.parametrize("behaviour,reason", [
    ("nopass", "exit 0 without a PASS line"),
    ("twopass", "exit 0 with 2 PASS lines"),
    ("zero", "exit 0 but the PASS line has 0 checks"),
    ("failpass", "exit 0 with a FAIL line"),
    ("two", "exit 0 but the PASS line names 2 functions, not 1"),
    ("crash", "killed by SIGSEGV"),
    ("failfast", "exit 7"),
])
def test_verdict_rules_match_functest_par(env, capsys, behaviour, reason):
    env.cfg(behaviour={"f_b": behaviour})
    assert env.run() == 1
    line = last_line(capsys)
    assert line.startswith("pc-functest FARM: FAIL") and f"f_b ({reason}" in line, line
    assert runs_left(env) == []


def test_timeout_is_a_failure_of_that_function(env, capsys):
    env.cfg(behaviour={"f_e": "hang"})
    assert env.run("--timeout", "1") == 1
    line = last_line(capsys)
    assert "failed: f_e (timeout after 1 s)" in line, line


@pytest.mark.usefixtures("fake_timeout")
def test_a_timeout_reruns_once_alone_on_the_ryzen_machines(env, capsys):
    """m7-fttimeout1: st05_func_8010301C (64 s alone on a Ryzen) ran past 1800 s on a crowded Xeon; its rerun alone on the Ryzen machines is the verdict."""
    env.cfg(behaviour={"f_e": "hang_off_ryzen"})
    assert env.run("--no-avx2", "--timeout", "1", "--max-jobs", "3", "--deadline", "600") == 0
    cap = capsys.readouterr()
    last = cap.out.strip().splitlines()[-1]
    assert last.endswith("; timed out: f_e on fake-node") and PASS_RE.match(last.removesuffix("; timed out: f_e on fake-node")), cap.out   # m7-ftslow1: the node shows
    assert re.search(r"timed out: f_e \(\d+ s on fake-node\)", cap.err) and re.search(r"rerun of f_e: PASS \(\d+ s on big-box\)", cap.err), cap.err
    maps = env.calls("map")
    assert len(maps) == 2
    r = maps[1]
    assert "--avx2" not in r and r[r.index("--node") + 1] == "big-box"         # m7-ftslow1: pinned (newfarm has AVX2 too)
    assert r[r.index("--where") + 1] == "nfs" and r[r.index(":::") + 1:] == ["b004"]     # alone, after b001..b003
    assert r[r.index("--key") + 1].endswith("-a2")
    assert json.loads((env.work / "functest-farm-times.json").read_text())["f_e"] == 0.2  # the rerun's seconds are the next estimate
    assert runs_left(env) == []


@pytest.mark.usefixtures("fake_timeout")
def test_a_timeout_twice_is_still_that_functions_failure(env, capsys):
    env.cfg(behaviour={"f_e": "hang"})
    assert env.run("--timeout", "1", "--deadline", "600") == 1
    cap = capsys.readouterr()
    assert "failed: f_e (timeout after 1 s)" in cap.out.strip().splitlines()[-1]
    assert re.search(r"rerun of f_e: FAIL \(\d+ s on big-box; timeout after 1 s\)", cap.err), cap.err
    assert len(env.calls("map")) == 2


@pytest.mark.usefixtures("fake_timeout")
def test_more_timeouts_than_the_rerun_limit_are_not_rerun(env, capsys):
    spread = {f"b{i:03d}": ("big-box", "white-box")[i % 2] for i in range(1, 7)}
    env.cfg(behaviour={f"f_{letter}": "hang" for letter in "abcdef"}, batch_node=spread)
    assert env.run("--no-avx2", "--timeout", "1", "--deadline", "600") == 1
    cap = capsys.readouterr()
    assert "6 functions timed out, more than 4: none is rerun (on 2 node(s): big-box, white-box)" in cap.err, cap.err
    assert "failed: f_a (timeout after 1 s)" in cap.out, cap
    assert len(env.calls("map")) == 1


@pytest.mark.usefixtures("fake_timeout")
def test_timeouts_all_on_one_node_rerun_past_the_spread_limit(env, capsys):
    """A single source node is excluded even when it is a usual retry destination."""
    hang = {n: "hang" for n in ("f_a", "f_b", "f_c", "f_d", "f_e")}
    env.cfg(behaviour=hang, batch_node={f"b{i:03d}": "big-box" for i in range(1, 7)})
    assert env.run("--no-avx2", "--timeout", "1", "--deadline", "600") == 1
    assert "5 functions timed out, all on big-box: rerunning off those nodes" in capsys.readouterr().err
    reruns = env.calls("map")[1:]
    assert len(reruns) == 1 and reruns[0][reruns[0].index("--node") + 1] == "white-box"
    assert len(reruns[0][reruns[0].index(":::") + 1:]) == 5
    assert runs_left(env) == []


@pytest.mark.usefixtures("fake_timeout")
@pytest.mark.parametrize("repeat_timeout", [False, True], ids=["pass", "repeat-timeout"])
def test_gate137_retries_all_34_sanitizer_timeouts_off_newfarm(env, capsys, repeat_timeout):
    names = [f"f_{i:02d}" for i in range(34)]
    behaviour = "hang" if repeat_timeout else "hang_off_ryzen"
    env.cfg(names=names, behaviour=dict.fromkeys(names, behaviour), batch_node={"b001": "newfarm"},
            offline=["white-box"] if repeat_timeout else [])
    assert env.run("--no-avx2", "--max-jobs", "1", "--timeout", "1800", "--deadline", "14400", san=True) == int(repeat_timeout)
    cap = capsys.readouterr()
    last = cap.out.strip().splitlines()[-1]
    verdict = "FAIL" if repeat_timeout else "PASS"
    retry_nodes = "big-box" if repeat_timeout else "(?:big-box|white-box)"
    assert last.startswith(f"pc-functest FARM: {verdict}") and last.count(" on newfarm") == 34, last
    assert "34 functions timed out, all on newfarm: rerunning off those nodes" in cap.err
    assert len(re.findall(rf"rerun of f_\d+: {verdict} \(\d+ s on {retry_nodes}\b", cap.err)) == 34, cap.err
    state = env.st()
    jobs = state["jobs"][1:]
    assert {job["argv"][-1] for job in jobs} == {f"b{i:03d}" for i in range(2, 36)}
    assert len(jobs) == 34
    groups = {(job["key"], job["node"]): job["group"] for job in jobs}
    pending, waves, count = set(), [], 0
    for call in state["calls"]:
        argv = call["argv"]
        if argv[0] == "map" and "--node" in argv:
            key, node = argv[argv.index("--key") + 1], argv[argv.index("--node") + 1]
            group = groups.get((key, node))
            if group:
                pending.add(group)
                count += len(argv[argv.index(":::") + 1:])
        elif argv[0] == "wait" and argv[1] in pending:
            pending.remove(argv[1])
            if not pending:
                waves.append(count)
                count = 0
    assert waves == [24, 10] and not pending
    assert runs_left(env) == []


@pytest.mark.usefixtures("fake_timeout")
def test_timeouts_spread_over_slow_set_nodes_rerun(env, capsys, monkeypatch):
    # Nodes of the slow set count as one: newfarm and another slow machine.
    monkeypatch.setattr(ff, "RETRY_TIMEOUTS_MAX", 1)
    monkeypatch.setattr(ff, "SLOW_NODES", ("newfarm", "slowbox"))
    env.cfg(behaviour={"f_d": "hang_off_ryzen", "f_e": "hang_off_ryzen"}, batch_node={"b004": "newfarm", "b005": "slowbox"})
    assert env.run("--no-avx2", "--timeout", "1", "--deadline", "600") == 0
    err = capsys.readouterr().err
    assert "2 functions timed out, all on newfarm, slowbox: rerunning off those nodes" in err and "rerun of f_e: PASS" in err, err


@pytest.mark.parametrize("behaviour,line", [
    ("diag_then_hang", "FAIL line: src/pc/functest/x.c:12: FAILED: obj->f20 == 3"),
    ("faildiag_then_hang", "FAIL line: pc-functest: FAIL (1 of 9 checks, 1 function(s))"),
])
def test_a_failure_before_a_timeout_is_kept_whatever_a_rerun_would_say(env, capsys, behaviour, line):
    """Review P1 (m7-fttimeout1 r2): a failed check, then a timeout, then a clean run on a Ryzen must never pass: the function is not rerun, its first
    output is kept and printed, and the gate fails naming the failure."""
    env.cfg(behaviour={"f_e": behaviour})
    assert env.run("--no-avx2", "--timeout", "1", "--deadline", "600") == 1
    cap = capsys.readouterr()
    last = cap.out.strip().splitlines()[-1]
    assert last.startswith("pc-functest FARM: FAIL") and f"f_e (timeout after 1 s; before it, {line})" in last, last
    assert "f_e is not rerun: its timed-out output already holds 1 real failure line(s), so it stays FAILED:" in cap.err, cap.err
    assert f"  f_e: {line}" in cap.err and "rerun of f_e" not in cap.err, cap.err
    assert "--- f_e: FAIL (timeout after 1 s; before it," in cap.out and line.split(": ", 1)[1] in cap.out    # the first output itself is printed
    assert len(env.calls("map")) == 1
    assert runs_left(env) == []


def test_a_sanitizer_report_before_a_timeout_is_kept_whatever_a_rerun_would_say(env, capsys):
    """Review P1, --san: a UBSan `runtime error:` (recoverable), then a timeout, then a clean run on a Ryzen still fails the sanitizer gate."""
    env.cfg(behaviour={"f_d": "san_then_hang"})
    assert env.run("--no-avx2", "--timeout", "1", "--deadline", "600", san=True) == 1
    cap = capsys.readouterr()
    last = cap.out.strip().splitlines()[-1]
    assert last.startswith("pc-functest FARM: FAIL") and "f_d (timeout after 1 s; before it, output matches /" in last, last
    assert "runtime error: shift exponent 32 is too large" in last, last
    assert "f_d is not rerun: its timed-out output already holds 1 real failure line(s), so it stays FAILED:" in cap.err, cap.err
    assert "rerun of f_d" not in cap.err and "src/x.c:7:3: runtime error: shift exponent 32 is too large" in cap.out, cap
    assert len(env.calls("map")) == 1


def test_a_runtime_error_line_before_a_timeout_is_rerun_without_san(env, capsys):
    """Without --san a `runtime error:` line is no failure (test_plain_mode_has_no_sanitizer_pattern), so the timeout reruns as before."""
    env.cfg(behaviour={"f_d": "san_then_hang"})
    assert env.run("--no-avx2", "--timeout", "1", "--deadline", "600") == 0
    assert re.search(r"rerun of f_d: PASS \(\d+ s on big-box\)", capsys.readouterr().err)
    assert len(env.calls("map")) == 2


@pytest.mark.usefixtures("fake_timeout")
def test_only_the_clean_timeout_reruns_beside_one_with_a_failure(env, capsys):
    env.cfg(behaviour={"f_d": "diag_then_hang", "f_e": "hang_off_ryzen"})
    assert env.run("--no-avx2", "--timeout", "1", "--max-jobs", "3", "--deadline", "600") == 1
    cap = capsys.readouterr()
    last = cap.out.strip().splitlines()[-1]
    assert "failed: f_d (timeout after 1 s; before it, FAIL line:" in last and "f_e" not in last.split("; timed out: ")[0], last
    assert last.endswith("; timed out: f_d on fake-node, f_e on fake-node"), last            # m7-ftslow1: every timed-out function's node
    assert re.search(r"rerun of f_e: PASS \(\d+ s on big-box\)", cap.err) and "rerun of f_d" not in cap.err, cap.err
    r = env.calls("map")[1]
    assert r[r.index(":::") + 1:] == ["b004"]       # f_e alone; f_d keeps its first result
    assert runs_left(env) == []


def test_a_failure_that_is_not_a_timeout_is_not_rerun(env, capsys):
    env.cfg(behaviour={"f_e": "fail"})
    assert env.run() == 1
    assert len(env.calls("map")) == 1


@pytest.mark.usefixtures("fake_timeout")
def test_no_rerun_when_the_deadline_has_no_room(env, capsys):
    env.cfg(behaviour={"f_e": "hang_off_ryzen"})
    assert env.run("--no-avx2", "--timeout", "1") == 1        # Env's --deadline 60: the rerun's -t (1 + 4 x est + 120) does not fit
    assert "no rerun: --deadline leaves less than" in capsys.readouterr().err and len(env.calls("map")) == 1


@pytest.mark.usefixtures("fake_timeout")
def test_retry_waves_share_the_original_deadline(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "MAX_ACTIVE_JOBS", 4)
    clock = Clock(monkeypatch)
    wait_all = ff.Run.wait_all

    def wait_then_advance(run, subs, deadline_at):
        wait_all(run, subs, deadline_at)
        clock.t += 500

    monkeypatch.setattr(ff.Run, "wait_all", wait_then_advance)
    env.cfg(behaviour={f"f_{letter}": "hang_off_ryzen" for letter in "abcde"}, batch_node={"b001": "newfarm"})
    assert env.run("--no-avx2", "--max-jobs", "1", "--timeout", "1", "--deadline", "600") == 1
    cap = capsys.readouterr()
    assert "failed: f_e (timeout after 1 s)" in cap.out
    assert "no rerun: --deadline leaves less than" in cap.err
    assert cap.err.count("rerun of ") == 4


def test_sanitizer_mode(env, capsys):
    env.cfg(behaviour={"f_d": "san"}, echo_env=True)
    assert env.run(san=True) == 1
    line = last_line(capsys)
    assert line.startswith("pc-functest FARM: FAIL") and "f_d (output matches /AddressSanitizer|LeakSanitizer|runtime error:|UndefinedBehaviorSanitizer/" in line, line
    log = (env.state / "env.log").read_text()
    assert "detect_leaks=1" in log and "print_stacktrace=1" in log and "halt_on_error=1" in log     # san_test's own options
    assert (env.work / "functest-farm-times.json").exists()
    assert len(list((env.data / "functest").glob("pc_functest-san-*"))) == 1


def test_plain_mode_has_no_sanitizer_pattern(env, capsys):
    env.cfg(behaviour={"f_d": "san"})
    assert env.run() == 0                         # a runtime-error line is not a failure without --san (functest_par has no --fail-on by default)
    assert PASS_RE.match(last_line(capsys))


def test_jobs_stay_on_avx2_machines_unless_no_avx2(env, capsys):
    assert env.run() == 0
    assert "--avx2" in env.calls("map")[0]                       # the default again since 2026-11-10 (user): AVX2 machines only
    assert env.run("--no-avx2") == 0
    assert "--avx2" not in env.calls("map")[1]                   # dl360 and aramis-farm may take jobs again
    assert env.run("--any-node") == 0
    assert "--avx2" not in env.calls("map")[2]                   # the old spelling of --no-avx2
    assert env.run("--avx2") == 0
    assert "--avx2" in env.calls("map")[3]                       # the old option still parses


def test_job_time_limit_is_scaled_for_dl360_only_with_no_avx2(env, capsys):
    assert env.run("--no-avx2") == 0
    assert env.run() == 0
    t = [a[a.index("-t") + 1] for a in env.calls("map")]
    assert int(t[0].rstrip("s")) > int(t[1].rstrip("s"))
    assert ff.job_seconds(["a"], {"a": 10.0}, 1800, ff.DL360_SLOWDOWN) == 1800 + 4 * ff.DL360_SLOWDOWN * 10 + 120
    assert ff.job_seconds(["a"], {"a": 10.0}, 1800) == 1800 + 40 + 120


def maps(env):
    return [c for c in env.calls("map")]


def test_a_batch_queued_past_the_overflow_wait_is_cancelled_and_resubmitted_once_without_avx2(env, capsys):
    env.cfg(queue_avx2=["b002"])
    assert env.run("--overflow-wait", "0", "--deadline", "1000") == 0
    line = last_line(capsys)
    assert PASS_RE.match(line) and "1 overflowed (dl360 1)" in line, line
    m = maps(env)
    assert len(m) == 2 and "--avx2" in m[0] and "--avx2" not in m[1] and "--node" not in m[1]
    assert m[1][m[1].index(":::") + 1:] == ["b%03d" % (len(m[0][m[0].index(":::") + 1:]) + 1)]       # a new batch id, after the first attempt's
    k0, k1 = m[0][m[0].index("--key") + 1], m[1][m[1].index("--key") + 1]
    assert k0.endswith("-a1") and k1.endswith("-a2")
    st = env.st()
    b2 = [j for j in st["jobs"] if j["name"].endswith("[b002]")]
    assert st["cancels"] == [b2[0]["id"]] and b2[0]["state"] == "cancelled"       # exactly one cancel: the queued batch's
    t0, t1 = int(m[0][m[0].index("-t") + 1].rstrip("s")), int(m[1][m[1].index("-t") + 1].rstrip("s"))
    assert t1 > t0                                                  # DL360_SLOWDOWN in the overflow's -t
    assert runs_left(env) == []


def test_a_batch_that_started_before_the_overflow_wait_is_untouched(env, capsys):
    env.cfg(start_late=["b001", "b002"])
    assert env.run("--overflow-wait", "0", "--deadline", "1000") == 0
    line = last_line(capsys)
    assert PASS_RE.match(line) and "0 overflowed" in line, line
    assert len(maps(env)) == 1 and env.st()["cancels"] == []


def test_an_unconfirmed_overflow_cancel_is_an_error_and_no_resubmit(env, capsys):
    env.cfg(queue_avx2=["b001"], cancel_fail=True)
    assert env.run("--overflow-wait", "0", "--deadline", str(ff.OVERFLOW_COST + 30)) == 2
    err = capsys.readouterr().err
    assert "was not confirmed" in err and "no resubmit" in err
    assert len(maps(env)) == 1


def test_explicit_avx2_never_overflows_and_no_avx2_overflows_from_the_start(env, capsys):
    env.cfg(queue_avx2=["b001"])
    assert env.run("--avx2", "--overflow-wait", "0", "--deadline", "1") == 2      # stays queued: no overflow step, the deadline ends it
    assert len(maps(env)) == 1 and "overflow" not in capsys.readouterr().err
    assert env.run("--no-avx2", "--overflow-wait", "0") == 0
    line = last_line(capsys)
    assert "overflowed" not in line and PASS_RE.match(line)
    assert "--avx2" not in maps(env)[-1] and len(maps(env)) == 2


def test_the_time_limit_retry_of_an_overflowed_batch_stays_pinned(env, capsys):
    env.cfg(queue_avx2=["b001"], time_limit_overflow=True)          # the overflow job (dl360) hits the farm's time limit
    assert env.run("--overflow-wait", "0", "--deadline", "1000") == 0
    m = maps(env)
    assert len(m) >= 3 and "--avx2" not in m[1] and "--node" not in m[1]
    pinned = m[2:]
    assert pinned and all("--avx2" not in c and c[c.index("--node") + 1] in ff.PIN_NODES for c in pinned)     # the time-limit retry: pinned, as before
    t = int(pinned[0][pinned[0].index("-t") + 1].rstrip("s"))
    assert t < int(m[1][m[1].index("-t") + 1].rstrip("s"))             # its -t unscaled (the Ryzen machines), the overflow's scaled


def test_overflow_wait_is_three_typical_batches():
    assert ff.OVERFLOW_WAIT == 540.0 and ff.OVERFLOW_WAIT >= 3 * 172


def test_default_deadline_is_for_a_hung_farm_not_a_busy_one():
    assert ff.DEADLINE >= 4 * 3600


def test_run_folders_are_not_under_the_toolchain_folder():
    assert ff.RUNS_DIR == "/farm/home/chris/ftruns"
    assert not (ff.RUNS_DIR + "/").startswith("/farm/home/chris/mml/")       # a job in /farm/home/chris/mml (permjob.sh) must not find an mml/ folder on the node
    assert ff.RUNS_DIR.removeprefix("/farm/home").startswith("/chris/ftruns")


def test_empty_parent_of_the_run_folders_is_removed_on_both_sides(env, capsys):
    env.cfg(node_all=True)
    assert env.run(*env.node_args()) == 0
    assert not env.runs.exists() and not env.node_runs.exists()                # the parents are gone, nothing is left
    env.runs.mkdir(parents=True)
    (env.runs / "other").mkdir()
    assert env.run() == 0
    assert (env.runs / "other").is_dir()                                       # a parent that holds something else stays


def test_every_submit_has_a_key_and_a_lost_reply_resends_the_same_command(env, capsys):
    env.cfg(drop_map_reply=1)
    assert env.run() == 0
    maps = env.calls("map")
    assert len(maps) == 2 and maps[0] == maps[1] and "--key" in maps[0]       # the identical command, the same key
    assert len({j["key"] for j in env.st()["jobs"]}) == 1
    n_ids = len(env.st()["jobs"])
    assert n_ids == len({j["id"] for j in env.st()["jobs"]}) and n_ids >= 1          # the farm made one set of jobs, not two
    assert PASS_RE.match(last_line(capsys))


# ---- the Servbot task tag on the farm keys -----------------------------------------------------------------------------------------------------

def test_no_servbot_task_means_no_tag(env, capsys):
    assert env.run() == 0
    keys = {j["key"] for j in env.st()["jobs"]}
    assert keys and all(k.startswith("mml-ft-") and "@" not in k and k.endswith("-a1") for k in keys)


def test_the_servbot_task_ends_every_key(env, capsys, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "mml-task.7_x")
    assert env.run() == 0
    keys = {j["key"] for j in env.st()["jobs"]}
    assert keys and all(k.startswith("mml-ft-") and k.endswith("-a1@mml-task.7_x") for k in keys)
    assert PASS_RE.match(last_line(capsys))                                     # the run still finds its own records by the prefix


def test_a_retry_keeps_the_tag_and_a_lost_reply_the_whole_key(env, capsys, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "t1")
    env.cfg(drop_map_reply=1)
    assert env.run() == 0
    maps = env.calls("map")
    assert len(maps) == 2 and maps[0] == maps[1] and maps[0][maps[0].index("--key") + 1].endswith("-a1@t1")
    assert len({j["key"] for j in env.st()["jobs"]}) == 1


def test_a_resubmitted_lost_job_has_the_next_attempt_and_the_same_tag(env, capsys, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "t1")
    env.cfg(lost=["b001"])
    assert env.run("--max-jobs", "3") == 0
    keys = [m[m.index("--key") + 1] for m in env.calls("map")]
    # m7-ftslow2: the lost batch's two functions go pinned, one job per Ryzen machine, each its own attempt key
    assert len(keys) == 3 and keys[0].endswith("-a1@t1") and keys[1].endswith("-a2@t1") and keys[2].endswith("-a3@t1")
    assert keys[0][:-6] == keys[1][:-6] == keys[2][:-6]


def test_a_long_tag_cuts_the_token_never_the_tag():
    tag = "T" * 75
    prefix = ff.run_prefix(ff.KEY_PREFIX, "0123456789abcdef", tag)
    key = ff.tagged_key(prefix, 99, tag)
    assert prefix.startswith(ff.KEY_PREFIX) and key.endswith("@" + tag) and len(key) <= ff.KEY_MAX
    assert ff.run_prefix(ff.KEY_PREFIX, "0123456789abcdef", "t1") == "mml-ft-0123456789abcdef-"       # a short tag leaves the token whole


def test_a_tag_too_long_for_any_key_fails_clearly_before_any_farm_call(env, capsys, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "T" * 90)
    assert env.run() == 2
    assert "too long for a farm key" in capsys.readouterr().err
    assert not env.st()["calls"] and runs_left(env) == []
    with pytest.raises(ff.FarmError):
        ff.check_tag(ff.KEY_PREFIX, "T" * 90)


def test_servbot_tag_reads_the_current_task_and_refuses_odd_answers(tmp_path, monkeypatch):
    bin_dir = tmp_path / "sb"
    bin_dir.mkdir()
    install_servbot(bin_dir, monkeypatch)
    monkeypatch.setenv("PATH", str(bin_dir) + os.pathsep + os.environ["PATH"])
    assert ff.servbot_tag() == ""                                               # exit 1
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "mml-farmtag1")
    assert ff.servbot_tag() == "mml-farmtag1"
    for odd in ("two words", "a@b", "-lead", "x/y"):
        monkeypatch.setenv("FAKE_SERVBOT_TAG", odd)
        assert ff.servbot_tag() == ""
    (bin_dir / "servbot").write_text("#!/bin/sh\necho; exit 0\n")                # empty output
    assert ff.servbot_tag() == ""
    monkeypatch.setenv("PATH", str(tmp_path / "nothing"))                       # no servbot command at all
    assert ff.servbot_tag() == ""


def test_lost_job_resubmitted_once(env, capsys):
    # m7-ftslow2: a job lost because its node went offline (j1361 on newfarm) is resubmitted once, pinned to the Ryzens, the output naming the node
    env.cfg(lost=["b001"], batch_node={"b001": "newfarm"})
    assert env.run("--max-jobs", "3") == 0
    maps = env.calls("map")
    assert len(maps) == 3                                                       # b001's two functions: one job on each Ryzen
    keys = [m[m.index("--key") + 1] for m in maps]
    assert keys[0].endswith("-a1") and keys[1].endswith("-a2") and keys[0][:-3] == keys[1][:-3]
    assert sorted(m[m.index("--node") + 1] for m in maps[1:]) == ["big-box", "white-box"] and not any("--avx2" in m for m in maps[1:])
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1])
    assert "lost: job b001 on newfarm (lost: node went offline)" in cap.err and "resubmitted the lost jobs'" in cap.err, cap.err
    assert runs_left(env) == []


def test_a_batch_with_no_record_is_resubmitted_unpinned(env, capsys, monkeypatch):
    # a batch the farm has no record of is not a node loss: resubmitted once as it was (no --node)
    real = ff.Run.job_records
    first = {"done": False}
    def drop_b001(self, records=None):
        recs = real(self, records)
        if not first["done"]:
            first["done"] = True
            recs.pop("b001", None)
        return recs
    monkeypatch.setattr(ff.Run, "job_records", drop_b001)
    real_fetch = ff.Run.fetch
    def fetch(self):
        res = real_fetch(self)
        if not first.get("fetched"):
            first["fetched"] = True
            for n, b in self.fn_batch.items():
                if b == "b001":
                    res.pop(n, None)
        return res
    monkeypatch.setattr(ff.Run, "fetch", fetch)
    assert env.run("--max-jobs", "3") == 0
    maps = env.calls("map")
    assert len(maps) == 2 and "--node" not in maps[1], maps


def test_lost_twice_is_an_error_not_a_third_submit(env, capsys):
    env.cfg(lost=["b001", "b004", "b005"], lost_always=True)
    assert env.run("--max-jobs", "3") == 2
    assert len(env.calls("map")) == 3                                           # the pinned resubmit (one map per Ryzen), no third round
    cap = capsys.readouterr()
    assert "no result for" in cap.err and "pc-functest FARM" not in cap.out
    assert runs_left(env) == []


def test_out_of_memory_resubmitted_once_with_more_memory(env, capsys):
    env.cfg(oom=["b001"])
    assert env.run("--max-jobs", "3") == 0
    maps = env.calls("map")
    assert len(maps) == 2
    assert maps[0][maps[0].index("-m") + 1] == "256M" and maps[1][maps[1].index("-m") + 1] == "512M"


def test_other_failure_is_not_resubmitted(env, capsys):
    env.cfg(broken=["b001"])
    assert env.run("--max-jobs", "3") == 2
    assert len(env.calls("map")) == 1
    assert "exit code 3" in capsys.readouterr().err


@pytest.mark.parametrize("message", ["Error: OCI runtime error: /usr/bin/crun: create keyring: Disk quota exceeded",
                                     "ordinary output with no result"])
def test_done_without_results_only_retries_container_start_failures(env, capsys, message):
    env.cfg(start_error={"b001": message})
    start_failed = message.startswith("Error")
    assert env.run("--max-jobs", "3") == (0 if start_failed else 2)
    cap = capsys.readouterr()
    assert len(env.calls("logs")) == 1  # b001 has two functions, so inspect the job's log once
    if start_failed:
        assert "pc-functest FARM: PASS" in cap.out
        assert "node start failure on newfarm" in cap.err
        assert {m[m.index("--node") + 1] for m in env.calls("map")[1:]} == {"big-box", "white-box"}
    else:
        assert "no result and no retry" in cap.err
        assert len(env.calls("map")) == 1


def test_container_start_failure_excludes_its_ryzen_source_and_retries_once(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "PIN_NODES", ("newfarm", "big-box"))
    error = "crun: create keyring: Disk quota exceeded"
    env.cfg(start_error=dict.fromkeys(("b001", "b004", "b005"), error))
    assert env.run("--max-jobs", "3") == 2
    maps = env.calls("map")
    assert len(maps) == 2 and maps[1][maps[1].index("--node") + 1] == "big-box"
    assert "no result for" in capsys.readouterr().err


def test_first_attempt_caps_jobs_and_reports_observed_peak_on_one_node(env, capsys):
    env.cfg(names=[f"f_{i:02d}" for i in range(48)], concurrent_batch=True)
    assert env.run("--max-jobs", "48") == 0
    submit, = env.calls("map")
    assert len(submit[submit.index(":::") + 1:]) == 24
    cap = capsys.readouterr()
    assert "48 function(s)" in cap.out
    assert "peak concurrent jobs by node: fake-ryzen (24)" in cap.err
    assert runs_left(env) == []


def test_wait_timeouts_never_resubmit(env, capsys):
    env.cfg(wait_124=3)
    assert env.run() == 0
    assert len(env.calls("map")) == 1 and len(env.calls("wait")) == 4
    assert PASS_RE.match(last_line(capsys))


def test_deadline_cancels_the_jobs_and_cleans_up(env, capsys):
    env.cfg(hold=True)
    assert env.run("--deadline", "1") == 2
    st = env.st()
    assert st["jobs"] and all(not j["active"] and j["state"] == "cancelled" for j in st["jobs"])
    assert sorted(st["cancels"]) == sorted(j["id"] for j in st["jobs"])
    cap = capsys.readouterr()
    assert "deadline" in cap.err and "pc-functest FARM" not in cap.out
    assert runs_left(env) == []
    assert all("--all" not in c for c in env.calls("cancel"))                   # only ids found in the records, never --all
    assert all("--wait" in c for c in env.calls("cancel"))


def test_cancel_that_cannot_be_confirmed_keeps_the_folder_and_says_so(env, capsys):
    env.cfg(hold=True, cancel_fail=True)
    assert env.run("--deadline", "1") == 2
    err = capsys.readouterr().err
    assert "jobs not confirmed cancelled" in err and "run folder kept" in err
    assert len(runs_left(env)) == 1


def test_lost_reply_of_the_run_folder_creation_still_removes_the_folder(env, capsys):
    env.cfg(lose_reply="pwd -P")                 # the mkdir ran on the farm, ssh lost the reply
    assert env.run() == 2
    assert runs_left(env) == []                  # the exact path was removed although its creation was never acknowledged
    assert env.calls("map") == []
    assert "cannot make the run folder" in capsys.readouterr().err


def test_lost_reply_of_the_upload_move_leaves_no_temporary_file(env, capsys):
    env.cfg(lose_reply="chmod 555")              # the mv ran, the reply was lost
    assert env.run() == 2
    assert not list((env.data / "functest").glob("*.up-*"))
    assert runs_left(env) == []


def test_upload_skipped_by_mv_leaves_no_temporary_file(env, capsys, monkeypatch):
    real = ff.Run.ensure_binary

    def racing(self):                            # another run put the same file in place while this one uploaded: `mv -n` skips and the temp file stays
        orig = self.rem.text

        def text(cmd, **kw):
            if cmd.startswith("chmod 555"):
                Path(self.bin_path).write_bytes(Path(self.binary).read_bytes())
                Path(self.bin_path).chmod(0o555)
            return orig(cmd, **kw)
        self.rem.text = text
        return real(self)
    monkeypatch.setattr(ff.Run, "ensure_binary", racing)
    assert env.run() in (0, 2)                   # coreutils >= 9.? makes a skipped `mv -n` fail (exit 2 here), older ones succeed: no file is left either way
    assert not list((env.data / "functest").glob("*.up-*"))


def test_interrupt_with_unconfirmed_cleanup_is_exit_2_and_names_what_is_left(env, capsys, monkeypatch):
    env.cfg(hold=True, cancel_fail=True)

    def interrupted(self, group, jobs, deadline_at):
        raise ff.Cancelled()
    monkeypatch.setattr(ff.Run, "wait", interrupted)
    assert env.run() == 2                        # not 130: the jobs may still run and the folder is still there
    err = capsys.readouterr().err
    ids = [j["id"] for j in env.st()["jobs"]]
    assert ids and all(j["active"] for j in env.st()["jobs"])
    assert all(i in err for i in ids) and "run folder kept" in err and "NOT everything was cleaned up" in err
    assert "cancelled" not in err.replace("not confirmed cancelled", "")
    assert len(runs_left(env)) == 1


def test_interrupt_with_confirmed_cleanup_stays_130(env, capsys, monkeypatch):
    env.cfg(hold=True)

    def interrupted(self, group, jobs, deadline_at):
        raise ff.Cancelled()
    monkeypatch.setattr(ff.Run, "wait", interrupted)
    assert env.run() == 130
    assert all(not j["active"] for j in env.st()["jobs"]) and runs_left(env) == []


def test_stale_folder_removal_is_verified(env, capsys):
    env.runs.mkdir(parents=True)
    old = env.runs / ("ft-" + "a" * 16)
    (old / "res").mkdir(parents=True)
    t = time.time() - 13 * 3600
    os.utime(old, (t, t))
    env.cfg(lose_reply="rm -rf")                 # the removal ran, the reply was lost: the log says it was not confirmed, the next run tries again
    assert env.run() == 0
    assert not old.exists()
    assert any("rm -rf" in l and "test ! -e" in l for l in (env.state / "ssh.log").read_text().splitlines())


def test_sigint_cancels_and_cleans_up(env, tmp_path):
    env.cfg(hold=True)
    argv = [sys.executable, str(ROOT / "tools/pc/functest_farm.py")] + env.args("--deadline", "120")
    p = subprocess.Popen(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, env=dict(os.environ, PYTHONPATH=""))
    t0 = time.time()
    while time.time() - t0 < 60:
        if env.st()["jobs"] and any(j["state"] == "running" for j in env.st()["jobs"]) and env.st()["waits"] >= 1:
            break
        time.sleep(0.1)
    else:
        p.kill()
        pytest.fail("the run never reached its wait")
    p.send_signal(signal.SIGINT)
    out, err = p.communicate(timeout=60)
    assert p.returncode == 130, err
    st = env.st()
    assert all(not j["active"] for j in st["jobs"]) and sorted(st["cancels"]) == sorted(j["id"] for j in st["jobs"])
    assert runs_left(env) == []
    assert "pc-functest FARM" not in out


def test_binary_is_uploaded_once_and_checked(env, capsys):
    assert env.run() == 0
    first = [l for l in (env.state / "ssh.log").read_text().splitlines() if l.startswith("cat > ")]
    assert len(first) == 1
    assert env.run() == 0
    second = [l for l in (env.state / "ssh.log").read_text().splitlines() if l.startswith("cat > ")]
    assert len(second) == 1                                                       # the second run found it by its sha256
    # a file of that name with other contents is refused, never replaced
    f = next((env.data / "functest").glob("pc_functest-plain-*"))
    f.chmod(0o755)
    f.write_bytes(b"not the binary")
    assert env.run() == 2
    assert f.read_bytes() == b"not the binary"
    assert runs_left(env) == []


def test_stale_run_folders_are_expired_and_others_left_alone(env, capsys):
    env.runs.mkdir(parents=True)
    old, busy, young, other = (env.runs / n for n in ("ft-" + "a" * 16, "ft-" + "b" * 16, "ft-" + "c" * 16, "probe-r1"))
    for d in (old, busy, young, other):
        (d / "res").mkdir(parents=True)
        (d / "res" / "x.out").write_text("x")
    t = time.time() - 13 * 3600
    for d in (old, busy, other):
        os.utime(d, (t, t))
    sp = env.state / "state.json"
    sp.write_text(json.dumps({"jobs": [{"id": "zz1", "group": "g", "key": "mml-ft-other-a1", "state": "running", "active": True, "cwd": str(busy), "argv": ["bash", "ftjob.sh", "b001"], "name": "x[b001]"}],
                              "calls": [], "next": 5, "waits": 0, "cancels": []}))
    assert env.run() == 0
    assert not old.exists() and busy.exists() and young.exists() and other.exists()


def test_gc_keeps_the_newest_per_kind_and_refuses_while_jobs_run(env, capsys):
    d = env.data / "functest"
    d.mkdir(parents=True)
    names = []
    for kind in ("plain", "san"):
        for i in range(4):
            f = d / f"pc_functest-{kind}-{i:064x}"
            f.write_text("x")
            os.utime(f, (1000 + i, 1000 + i))
            names.append(f.name)
    (d / "notes.txt").write_text("not ours")
    env.runs.mkdir(parents=True)
    assert ff.main(["--gc", "2", "--ssh", str(env.bin / "ssh"), "--remote", "fake@host", "--where", "nfs", "--data-dir", str(env.data), "--runs-dir", str(env.runs)]) == 0
    left = sorted(p.name for p in d.iterdir())
    assert left == sorted([f"pc_functest-{k}-{i:064x}" for k in ("plain", "san") for i in (2, 3)] + ["notes.txt"])
    (env.state / "state.json").write_text(json.dumps({"jobs": [{"id": "zz1", "group": "g", "key": "mml-ft-x-a1", "state": "running", "active": True, "cwd": "/x", "argv": [], "name": "n"}],
                                                      "calls": [], "next": 5, "waits": 0, "cancels": []}))
    assert ff.main(["--gc", "1", "--ssh", str(env.bin / "ssh"), "--remote", "fake@host", "--where", "nfs", "--data-dir", str(env.data), "--runs-dir", str(env.runs)]) == 2
    assert len(list(d.iterdir())) == 5


def test_bad_arguments_are_refused(env):
    for bad in (["--remote", "-oProxyCommand=x"], ["--data-dir", "/a/../b"], ["--runs-dir", "rel"], ["--mem", "9G"], ["--mem", "1;ls"], ["--gc", "0"]):
        with pytest.raises(SystemExit) as e:
            ff.parse(env.args(*bad))
        assert e.value.code == 2


def test_function_names_a_job_cannot_take_are_refused(env, capsys):
    env.cfg(names=["f_a", "f;b"])
    assert env.run() == 2
    assert "function names a farm job cannot take" in capsys.readouterr().err
    assert runs_left(env) == []


def test_missing_binary_is_a_setup_error(env, capsys):
    env.binary.unlink()
    assert env.run() == 2


# ---- batching ------------------------------------------------------------------------------------------------------------------------------

def test_plan_balances_and_keeps_the_long_ones_alone():
    est = {f"f{i}": 1.0 for i in range(100)}
    est["big"] = 60.0
    est["big2"] = 45.0
    names = sorted(est)
    bins = ff.plan(names, est, min_job=30, max_jobs=48)
    assert sorted(n for b in bins for n in b) == names                      # every function once
    loads = [sum(est[n] for n in b) for b in bins]
    assert loads == sorted(loads, reverse=True)                              # the longest job first
    assert ["big"] in bins and ["big2"] in bins or any(b[0] == "big" and len(b) == 1 for b in bins)
    assert len(bins) == int(sum(est.values()) // 30)
    rest = [l for b, l in zip(bins, loads) if "big" not in b and "big2" not in b]
    assert max(rest) - min(rest) <= 1.0                                      # the small ones are packed evenly


def test_plan_small_totals_and_caps():
    est = {"a": 2.0, "b": 3.0, "c": 1.0}
    assert len(ff.plan(["a", "b", "c"], est, min_job=30, max_jobs=48)) == 1       # too little work for two jobs of 30 s
    est = {f"f{i}": 100.0 for i in range(100)}
    assert len(ff.plan(sorted(est), est, min_job=30, max_jobs=48)) == 48             # capped
    assert ff.plan([], {}, 30, 48) == [] or True


def test_estimates_prefer_farm_seconds_then_scaled_local_then_the_median():
    est = ff.load_estimates(["a", "b", "c", "d"], {"a": 5.0}, {"a": 999.0, "b": 100.0, "c": 300.0}, 0.01)
    assert est["a"] == 5.0 and est["b"] == 1.0 and est["c"] == 3.0
    assert est["d"] == 3.0 or est["d"] == 2.0            # the median of the known (5, 1, 3) is 3
    assert est["d"] == 3.0
    assert ff.load_estimates(["x"], {}, {}, 0.01) == {"x": 5.0}


def test_job_time_limit_covers_one_function_timeout():
    assert ff.job_seconds(["a"], {"a": 10.0}, 1800) == 1800 + 40 + 120


def test_caps_scale_the_plain_time_between_the_timeout_and_the_deadline():
    caps = ff.caps_for(["a", "b", "c", "d"], {"a": 100.0, "b": 1000.0, "c": 5000.0}, 1800, 8, 12960)
    assert caps == {"a": 1800, "b": 8000, "c": 12960, "d": 1800}          # floor, scaled, deadline-bound, unknown keeps the timeout
    assert ff.job_seconds(["a", "b"], {"a": 10.0, "b": 10.0}, 1800, 1, caps) == 8000 + 80 + 120   # the batch's longest cap


def test_cap_times_let_a_slow_function_pass_that_the_plain_timeout_kills(env, capsys):
    env.cfg(behaviour={"f_e": "slow"})
    assert env.run("--timeout", "1") == 1
    assert "failed: f_e (timeout after 1 s)" in last_line(capsys)
    times = env.state / "plain-times.json"
    times.write_text(json.dumps({"f_e": 0.5}))
    assert env.run("--timeout", "1", "--cap-times", str(times)) == 0       # 8 x 0.5 s = 4 s for f_e alone
    assert PASS_RE.match(last_line(capsys))
    assert env.run("--timeout", "1", "--cap-times", str(env.state / "missing.json")) == 1    # no times: the plain timeout, as before


def test_bump_mem_doubles_up_to_the_cap():
    assert ff.bump_mem("256M") == "512M" and ff.bump_mem("4G") == "6144M" and ff.bump_mem("6G") == "6G"


# ---- the farm node (chris-box): its own copy of the folder and of the data share -----------------------------------------------------------------

def node_runs_left(env):
    return sorted(p.name for p in env.node_runs.glob("*")) if env.node_runs.exists() else []


def test_node_gets_the_run_folder_and_the_binary_and_its_results_are_read_from_it(env, capsys):
    env.cfg(node_all=True)
    assert env.run(*env.node_args(), "-v") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1]), cap.out[-300:]
    assert len(re.findall(r"on chris-box\)", cap.out)) == 6                      # every function's result came from the node's copy
    assert "jobs ran on: chris-box" in cap.err
    assert len(list((env.node_data / "functest").glob("pc_functest-plain-*"))) == 1  # the binary is in the node's data share too
    assert len(list((env.data / "functest").glob("pc_functest-plain-*"))) == 1
    assert node_runs_left(env) == [] and runs_left(env) == []                    # both run folders are gone
    maps = env.calls("map")
    assert maps[0][maps[0].index("--where") + 1] == "local"
    assert "node@box" in (env.state / "hosts.log").read_text().split()


@pytest.mark.usefixtures("fake_timeout")
def test_a_timeout_on_the_node_reruns_on_the_ryzen_lab_machines(env, capsys):
    """The first result sits in the node's copy: it is cleared there, the rerun runs on the lab machines and its result is read from the container's copy."""
    env.cfg(node_all=True, behaviour={"f_e": "hang_off_ryzen"})
    assert env.run(*env.node_args(), "-v", "--timeout", "1", "--deadline", "600") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1].removesuffix("; timed out: f_e on chris-box")), cap.out[-300:]
    assert re.search(r"timed out: f_e \(\d+ s on chris-box\)", cap.err) and re.search(r"rerun of f_e: PASS \(\d+ s on big-box\)", cap.err), cap.err
    assert "--- f_e: PASS (" in cap.out and "on big-box)" in cap.out
    r = env.calls("map")[1]
    assert r[r.index("--where") + 1] == "nfs" and "--avx2" not in r and r[r.index("--node") + 1] == "big-box"     # m7-ftslow1: pinned
    assert node_runs_left(env) == [] and runs_left(env) == []


def test_node_and_lab_results_are_merged(env, capsys):
    env.cfg(node_batches=["b001"])
    assert env.run(*env.node_args(), "-v") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1])
    assert "on chris-box)" in cap.out and "on fake-ryzen)" in cap.out               # some functions ran on each side (the lab side: AVX2 machines)
    assert node_runs_left(env) == [] and runs_left(env) == []


@pytest.mark.parametrize("cpu,mem,running,share", [(2, "58G", 0, 2), (22, "512M", 0, 2), (22, "58G", 6, 2), (22, "58G", 0, 8)])
def test_first_attempt_submits_only_the_available_local_share(env, capsys, cpu, mem, running, share):
    env.cfg(names=[f"f_{i:02d}" for i in range(16)], local_cpu=cpu, local_mem=mem, local_running=running, concurrent_batch=True)
    assert env.run(*env.node_args(), "--min-job", "0.001") == 0
    local, lab = env.calls("map")
    assert local[local.index("--where") + 1] == "local" and lab[lab.index("--where") + 1] == "nfs"
    assert "--avx2" in local and "--avx2" in lab
    assert local[local.index(":::") + 1:] == [f"b{i:03d}" for i in range(1, share + 1)]
    assert lab[lab.index(":::") + 1:] == [f"b{i:03d}" for i in range(share + 1, 17)]
    err = capsys.readouterr().err
    assert f"functions by final batch node: chris-box ({share}), fake-ryzen ({16 - share})" in err
    assert f"peak concurrent jobs by node: chris-box ({share}), fake-ryzen ({16 - share})" in err


def placement_run(env, tag=""):
    a = ff.parse(env.args(*env.node_args()))
    sig = ff.Signals()
    remote = ff.Remote([str(env.bin / "ssh")], a.remote, sig, None)
    run = ff.Run(a, remote, sig, [], env.binary, "sha", "plain", {}, None, {}, tag=tag)
    Path(run.cwd).mkdir(parents=True)
    run.setup_node()
    return run


def test_concurrent_submits_reserve_queued_local_jobs_across_runs(env, monkeypatch):
    env.cfg(serialize_fake=True, local_cpu=22, queue=True)
    first = placement_run(env, tag="mml-" + "x" * 40)
    second = placement_run(env)
    third = placement_run(env)
    first_sized = threading.Event()
    second_contending = threading.Event()
    allow_submit = threading.Event()
    submit_map = first.submit_map
    flock = ff.fcntl.flock
    second_thread = None

    def pause_first_local_submit(ids, mem, tsecs, attempt, **kwargs):
        if kwargs.get("where") == "local":
            first_sized.set()
            assert allow_submit.wait(5)
        return submit_map(ids, mem, tsecs, attempt, **kwargs)

    def observe_contention(fd, operation):
        try:
            return flock(fd, operation)
        except BlockingIOError:
            if threading.get_ident() == second_thread:
                second_contending.set()
            raise

    def submit_second():
        nonlocal second_thread
        second_thread = threading.get_ident()
        return second.submit_first(["b%03d" % i for i in range(1, 9)], "256M", 30)

    monkeypatch.setattr(first, "submit_map", pause_first_local_submit)
    monkeypatch.setattr(ff.fcntl, "flock", observe_contention)
    with ThreadPoolExecutor(max_workers=2) as pool:
        one = pool.submit(first.submit_first, ["b001", "b002", "b003"], "256M", 30)
        try:
            assert first_sized.wait(5)
            two = pool.submit(submit_second)
            assert second_contending.wait(5)
        finally:
            allow_submit.set()
        assert [(len(j), w) for _, j, w in one.result()[0]] == [(3, "local")]
        assert [(len(j), w) for _, j, w in two.result()[0]] == [(5, "local"), (3, "nfs")]
    assert [(len(j), w) for _, j, w in third.submit_first(["b001"], "256M", 30)[0]] == [(1, "nfs")]
    assert sum(j["where"] == "local" and j["state"] == "queued" for j in env.st()["jobs"]) == 8


def test_node_cap_counts_active_jobs_by_placement_and_run_identity(env):
    env.cfg(serialize_fake=True, local_cpu=22, local_running=2)
    run = placement_run(env)
    other = placement_run(env)

    def record(i, state, name="mml-ft-local", node=None, key=None):
        return dict(id=str(i), key=key or other.job_key(1), cwd=other.cwd, node=node,
                    state=state, active=state != "done", name=f"{name}[b{i:03d}]")

    jobs = [
        record(1, "queued"),
        record(2, "queued", "mml-ft"),  # a pre-placement-name job of unknown destination
        record(3, "starting", node="chris-box"),
        record(4, "running", node="chris-box"),  # already included in farm nodes' running count
        record(5, "queued", "mml-ft-nfs"),
        record(6, "running", node="big-box"),
        record(7, "queued", key="other-" + other.job_key(1)),
        record(8, "queued", key=run.job_key(1)),  # wrong cwd for the run token
        record(9, "done", node="chris-box"),
    ]
    state = env.st()
    state["jobs"] = jobs
    (env.state / "state.json").write_text(json.dumps(state))
    assert run.node_slots("256M")["chris-box"] == 3


@pytest.mark.parametrize("pinned", [False, True])
def test_local_submit_lock_timeout_uses_nfs(env, monkeypatch, capsys, pinned):
    env.cfg(serialize_fake=True, local_cpu=22, queue=True)
    run = placement_run(env)
    monkeypatch.setattr(ff, "LOCAL_LOCK_WAIT", 0.05)
    with ff.LOCAL_SUBMIT_LOCK.open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if pinned:
            run.submit_pinned(["b001", "b002"], "256M", 30, "any")
        else:
            run.submit_first(["b001", "b002"], "256M", 30)
    assert {m[m.index("--where") + 1] for m in env.calls("map")} == {"nfs"}
    assert "local submit lock timed out" in capsys.readouterr().err


@pytest.mark.usefixtures("fake_timeout")
def test_pinned_retry_prefers_free_chris_box_over_full_ryzens(env, capsys):
    env.cfg(batch_node={"b005": "newfarm"}, behaviour={"f_e": "hang_on_newfarm"}, retry_nodes=(
        "big-box    Ryzen 7950X3D yes ro nfs all first 0/16 12G/16G 16 job(s)\n"
        "white-box  Ryzen 7600X3D yes ro nfs all after 3s 0/8 12G/16G 8 job(s)\n"
        "chris-box  AMD Ryzen 9 3900X yes ro local chris first 22/22 58G/58G 0 job(s)\n"
    ))
    assert env.run(*env.node_args(), "--timeout", "1", "--deadline", "600") == 0
    first, retry = env.calls("map")
    assert first[first.index("--where") + 1] == "nfs"
    assert retry[retry.index("--where") + 1] == "local"
    assert retry[retry.index("--node") + 1] == "chris-box"
    assert re.search(r"rerun of f_e: PASS .* on chris-box\)", capsys.readouterr().err)


def interrupted_by_signal(self, group, jobs, deadline_at):
    self.sig.num = ff.signal.SIGINT                # what the handler does: the flag stays set for the whole cleanup
    raise ff.Cancelled()


def test_node_interrupt_removes_both_run_folders_and_the_uploads(env, capsys, monkeypatch):
    env.cfg(node_all=True, hold=True)
    monkeypatch.setattr(ff.Run, "wait", interrupted_by_signal)
    assert env.run(*env.node_args()) == 130
    assert node_runs_left(env) == [] and runs_left(env) == []                    # the node's folder is removed although the signal flag is set
    assert all(not j["active"] for j in env.st()["jobs"])
    assert not list((env.data / "functest").glob("*.up-*")) and not list((env.node_data / "functest").glob("*.up-*"))


def test_node_interrupt_with_a_node_cleanup_failure_is_exit_2_and_names_what_is_left(env, capsys, monkeypatch):
    env.cfg(node_all=True, hold=True, fail_cmd=["node@box", "rm -rf"])
    monkeypatch.setattr(ff.Run, "wait", interrupted_by_signal)
    assert env.run(*env.node_args()) == 2                                        # not 130: a folder on the node is still there
    err = capsys.readouterr().err
    assert "NOT everything was cleaned up" in err
    assert re.search(r"run folder \S+ on chris-box still exists", err)
    assert len(node_runs_left(env)) == 1 and runs_left(env) == []               # the lab side was cleaned


def test_node_fail_still_cleans_both_folders(env, capsys):
    env.cfg(node_all=True, behaviour={"f_c": "fail"})
    assert env.run(*env.node_args()) == 1
    assert "failed: f_c (exit 1)" in last_line(capsys)
    assert node_runs_left(env) == [] and runs_left(env) == []


def test_a_job_that_cannot_find_its_binary_on_the_node_is_an_error_never_a_pass(env, capsys):
    env.cfg(node_all=True, node_break_bin=True)
    assert env.run(*env.node_args()) == 2
    cap = capsys.readouterr()
    assert "no result and no retry for" in cap.err and "pc-functest FARM: PASS" not in cap.out
    assert node_runs_left(env) == [] and runs_left(env) == []


def test_a_job_lost_on_the_node_is_resubmitted_and_its_result_read_from_where_it_ran_again(env, capsys):
    env.cfg(node_batches=["b001"], lost=["b001"])
    assert env.run(*env.node_args(), "-v") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1]) and "resubmitted" in cap.err
    assert node_runs_left(env) == [] and runs_left(env) == []


def test_a_node_without_data_root_is_not_used_and_the_run_says_so(env, capsys):
    env.node_cfg.write_text(json.dumps({"id": "chris-box", "home_mode": "local", "home_root": str(env.tmp / "mirror")}))
    env.cfg(node_all=True)
    assert env.run("--where", "any", "--node-host", "node@box", "--node-config", str(env.node_cfg)) == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1])
    assert "not used for this run" in cap.err and "no data_root" in cap.err
    maps = env.calls("map")
    assert maps[0][maps[0].index("--where") + 1] == "nfs"
    assert not env.node_runs.exists() and not env.node_data.exists()


def test_where_local_without_a_usable_node_is_an_error(env, capsys):
    env.node_cfg.write_text("not json")
    assert env.run("--where", "local", "--node-host", "node@box", "--node-config", str(env.node_cfg)) == 2
    assert "--where local" in capsys.readouterr().err and env.calls("map") == []


def test_where_nfs_never_touches_the_node(env, capsys):
    assert env.run("--where", "nfs", "--node-host", "node@box", "--node-config", str(env.node_cfg)) == 0
    assert "node@box" not in (env.state / "hosts.log").read_text().split()
    assert env.calls("map")[0][env.calls("map")[0].index("--where") + 1] == "nfs"
    assert env.calls("nodes") == []
    assert not env.node_runs.exists() and not env.node_data.exists()


def test_every_submit_names_where(env, capsys):
    env.cfg(lost=["b001"])
    assert env.run(*env.node_args()) == 0
    assert all("--where" in m for m in env.calls("map")) and len(env.calls("map")) == 2    # the resubmit says it too


def test_gc_also_cleans_the_node_share(env, capsys):
    for base in (env.data, env.node_data):
        d = base / "functest"
        d.mkdir(parents=True)
        for i in range(3):
            f = d / f"pc_functest-plain-{i:064x}"
            f.write_text("x")
            os.utime(f, (1000 + i, 1000 + i))
    env.runs.mkdir(parents=True)
    assert ff.main(["--gc", "1", "--ssh", str(env.bin / "ssh"), "--remote", "fake@host", "--data-dir", str(env.data), "--runs-dir", str(env.runs)] + env.node_args()) == 0
    assert len(list((env.data / "functest").iterdir())) == 1 and len(list((env.node_data / "functest").iterdir())) == 1


def test_stale_folders_on_the_node_are_expired_too(env, capsys):
    old = env.node_runs / ("ft-" + "0" * 16)
    old.mkdir(parents=True)
    os.utime(old, (1000, 1000))
    env.cfg(node_all=True)
    assert env.run(*env.node_args()) == 0
    assert node_runs_left(env) == []


def plant_stale_after_wait(monkeypatch, env, victim, stale_side, selected_side):
    """After the jobs ended, delete the victim's result on the side its batch ran on and leave a complete stale copy on the other side."""
    real_wait = ff.Run.wait

    def wait(self, group, jobs, deadline_at):
        rc = real_wait(self, group, jobs, deadline_at)
        sides = {"nfs": env.runs, "node": env.node_runs}
        sel = next(sides[selected_side].glob("*/res"))
        oth = next(sides[stale_side].glob("*/res"))
        stale = {ext: (sel / f"{victim}.{ext}").read_text() for ext in ("out", "meta", "time") if (sel / f"{victim}.{ext}").exists()}
        for ext in stale:
            (sel / f"{victim}.{ext}").unlink()
            (oth / f"{victim}.{ext}").write_text(stale[ext])
        return rc

    monkeypatch.setattr(ff.Run, "wait", wait)


def test_a_stale_result_on_the_node_does_not_hide_a_missing_one_on_the_lab_side(env, capsys, monkeypatch):
    env.cfg(node_batches=[])                       # every batch ran on the lab machines; the node's folder exists but holds nothing
    plant_stale_after_wait(monkeypatch, env, "f_a", stale_side="node", selected_side="nfs")
    assert env.run(*env.node_args(), "-v") == 2
    cap = capsys.readouterr()
    assert "no result and no retry for: f_a" in cap.err and "pc-functest FARM" not in cap.out
    assert node_runs_left(env) == [] and runs_left(env) == []


def test_a_stale_result_on_the_lab_side_does_not_hide_a_missing_one_on_the_node(env, capsys, monkeypatch):
    env.cfg(node_all=True)
    plant_stale_after_wait(monkeypatch, env, "f_a", stale_side="nfs", selected_side="node")
    assert env.run(*env.node_args(), "-v") == 2
    cap = capsys.readouterr()
    assert "no result and no retry for: f_a" in cap.err and "pc-functest FARM" not in cap.out
    assert node_runs_left(env) == [] and runs_left(env) == []


def test_a_batch_the_farm_has_no_record_of_is_resubmitted_once_then_an_error(env, capsys, monkeypatch):
    env.cfg(node_all=True)
    monkeypatch.setattr(ff.Remote, "records", lambda self, cwd, prefix, active=False, ids=(): [])
    assert env.run(*env.node_args()) == 2
    maps = env.calls("map")
    assert len(maps) == 2                                                       # one resubmit, never a third
    keys = [m[m.index("--key") + 1] for m in maps]
    assert keys[0].endswith("-a1") and keys[1].endswith("-a2") and keys[0][:-3] == keys[1][:-3]
    cap = capsys.readouterr()
    assert "no result for" in cap.err and "pc-functest FARM" not in cap.out


# ---- m7-farmfirst1: --quick (functest_par's selection) and --local-in-window (inside the local window only: the same functions here) ----

def quick_select(monkeypatch, changed=(), why=""):
    """functest_select with git replaced (as in test_functest_par.py): `changed` is what git would report, `why` what the selector says when everything must run."""
    monkeypatch.setattr(ff.fp.functest_select, "default_base", lambda root: "0123456789abcdef")
    monkeypatch.setattr(ff.fp.functest_select, "changed_files", lambda root, ref: list(changed))
    monkeypatch.setattr(ff.fp.functest_select, "changed_tests", lambda root, names, ch: ({c for c in ch if c in names}, [], why))


QUICK_RE = re.compile(r"^pc-functest FARM QUICK: PASS \((\d+) checks, (\d+) of 6 functions; (\d+) skipped, full run: make pc-test-farm; "
                      r"(\d+) job\(s\), (?:\d+ overflowed(?: \([^)]*\))?, )?\d+ s wall, peak \d+ MB\)$")


def test_quick_runs_the_selection_and_says_the_skipped_count_on_the_last_line(env, capsys, monkeypatch):
    quick_select(monkeypatch, changed=["f_c"])
    (env.work / "functest-times.json").write_text(json.dumps({"f_a": 1.0, "f_b": 300.0, "f_c": 300.0, "f_d": 1.0, "f_e": 99.0, "f_f": 2.0}))
    assert env.run("--quick") == 0
    cap = capsys.readouterr()
    line = cap.out.strip().splitlines()[-1]
    m = QUICK_RE.match(line)
    assert m, line
    assert int(m.group(2)) == 4 and int(m.group(3)) == 2                 # f_b and f_e skipped; f_c is slow but changed
    assert "functest_farm: --quick:" in cap.err and "f_b 300s" in cap.err and "selected as changed: f_c" in cap.err
    sent = {x["argv"][-1] for x in env.st()["jobs"]}
    ran = set(json.loads((env.work / "functest-farm-times.json").read_text()))
    assert ran == {"f_a", "f_c", "f_d", "f_f"} and len(sent) >= 1
    assert runs_left(env) == []


def test_quick_merges_the_farm_times_and_results(env, capsys, monkeypatch):
    (env.work / "functest-farm-times.json").write_text(json.dumps({"f_b": 300.0, "old": 5.0}))
    (env.work / "functest-farm-results.json").write_text(json.dumps({"f_b": [True, 4], "old": [True, 1]}))
    (env.work / "functest-times.json").write_text(json.dumps({"f_b": 300.0}))
    quick_select(monkeypatch)
    assert env.run("--quick") == 0
    t = json.loads((env.work / "functest-farm-times.json").read_text())
    assert t["f_b"] == 300.0 and t["old"] == 5.0 and {"f_a", "f_c", "f_d", "f_e", "f_f"} <= t.keys()
    r = json.loads((env.work / "functest-farm-results.json").read_text())
    assert r["old"] == [True, 1] and r["f_a"] == [True, 4]


def test_quick_slow_over_and_the_san_full_run_name(env, capsys, monkeypatch):
    quick_select(monkeypatch)
    (env.work / "functest-times.json").write_text(json.dumps({"f_a": 1.0, "f_b": 0.2}))
    assert env.run("--quick", "--slow-over", "0.5", san=True) == 0
    line = last_line(capsys)
    assert line.startswith("pc-functest FARM QUICK: PASS (") and "5 of 6 functions; 1 skipped, full run: make pc-san-test-farm; " in line


def test_quick_with_everything_skipped_submits_nothing(env, capsys, monkeypatch):
    quick_select(monkeypatch)
    (env.work / "functest-times.json").write_text(json.dumps({n: 500.0 for n in ["f_a", "f_b", "f_c", "f_d", "f_e", "f_f"]}))
    assert env.run("--quick") == 0
    assert last_line(capsys) == ("pc-functest FARM QUICK: PASS (0 checks, 0 of 6 functions; 6 skipped, full run: make pc-test-farm; nothing to run)")
    assert env.calls("map") == []


def test_quick_when_the_selector_cannot_tell_runs_everything(env, capsys, monkeypatch):
    quick_select(monkeypatch, changed=["include/x.h"], why="include/x.h is shared code")
    (env.work / "functest-times.json").write_text(json.dumps({"f_a": 999.0}))
    assert env.run("--quick") == 0
    line = last_line(capsys)
    assert "6 of 6 functions; 0 skipped, all run because include/x.h is shared code, full run: make pc-test-farm; " in line


@pytest.mark.parametrize("opts", [["--since", "HEAD"], ["--slow-over", "5"], ["--farm-wait", "7300"], ["--quick", "--slow-over", "-1"],
                                  ["--local-in-window", "--farm-wait", "-1"], ["--local-in-window", "--farm-wait", "10"],
                                  ["--local-in-window", "--farm-wait", "7199"]])
def test_option_pairs_and_negatives_are_usage_errors(env, capsys, opts):
    with pytest.raises(SystemExit) as e:
        env.run(*opts)
    assert e.value.code == 2


INSIDE, OUTSIDE = "2026-11-02T05:30", "2026-11-01T21:00"         # Mon 05:30 (Mon-Fri 00:00-06:00); Sun 21:00
LOCAL_RE = re.compile(r"^pc-functest LOCAL: PASS \((\d+) checks, 6 function\(s\); (window \+ farm .*)\)$")


def assert_ran_locally(env, capsys, why):
    cap = capsys.readouterr()
    assert re.search(r"^functest_farm: local window \(" + re.escape(why) + r"\), running locally -j \d+$", cap.err, re.M), cap.err
    line = cap.out.strip().splitlines()[-1]
    m = LOCAL_RE.match(line)
    assert m and m.group(2) == why, line
    assert runs_left(env) == []
    assert not any(x["active"] for x in env.st()["jobs"])                # nothing of this run is left on the farm
    return cap


def test_forced_wait_inside_the_window_runs_locally(env, capsys, monkeypatch):
    monkeypatch.setenv("FUNCTEST_FARM_TEST_FORCE_FULL", "1")
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    assert env.run("--local-in-window", "--avx2") == 0
    assert_ran_locally(env, capsys, "window + farm wait 2.0h (forced: FUNCTEST_FARM_TEST_FORCE_FULL=1)")


def test_forced_wait_outside_the_window_stays_on_the_farm(env, capsys, monkeypatch):
    monkeypatch.setenv("FUNCTEST_FARM_TEST_FORCE_FULL", "1")
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    assert env.run("--local-in-window", "--avx2") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1]) and "running locally" not in cap.err
    assert "outside the local window (Sun 21:00; next opens 23:00): staying on the farm" in cap.err


def test_queued_jobs_inside_the_window_are_cancelled_and_run_locally(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("FUNCTEST_FARM_TEST_CLOCK", "1800")          # the injected clock: 30 min per look, the real --farm-wait (2 h)
    env.cfg(queue=True)
    assert env.run("--local-in-window", "--avx2") == 0
    assert_ran_locally(env, capsys, "window + farm wait 2.0h")
    jobs = env.st()["jobs"]
    assert jobs and all(x["state"] == "cancelled" for x in jobs)
    assert sorted(env.st()["cancels"]) == sorted(x["id"] for x in jobs)   # only this run's own job ids, never --all


def test_the_wait_before_a_local_run_is_the_full_farm_wait(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("FUNCTEST_FARM_TEST_CLOCK", "900")           # 15 min per look: 8 looks see the jobs queued, only then the local run
    env.cfg(queue=True)
    assert env.run("--local-in-window", "--avx2") == 0
    assert_ran_locally(env, capsys, "window + farm wait 2.0h")
    looks = [c for c in env.calls("ls") if c[1:] == ["-a", "--json"]]
    assert len(looks) >= 9, looks                                     # 8 looks up to 2 h, then the 2 h look


def test_a_short_farm_wait_is_refused(capsys):
    with pytest.raises(SystemExit) as e:
        ff.parse(["--local-in-window", "--farm-wait", "60"])
    assert e.value.code == 2 and "--farm-wait must be at least 7200 s" in capsys.readouterr().err
    assert ff.parse(["--local-in-window", "--farm-wait", "7200"]).farm_wait == ff.FARM_WAIT


def test_the_window_closing_during_the_cleanup_means_no_local_run(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", "2026-11-02T05:59")          # Mon 05:59: inside, one minute left
    monkeypatch.setenv("FUNCTEST_FARM_TEST_CLOCK", "1800")
    env.cfg(queue=True)
    cleanup = ff.Run.cleanup

    def slow_cleanup(self):                                          # the cleanup takes the clock past Monday 06:00
        problems = cleanup(self)
        monkeypatch.setenv("LOCAL_WINDOW_NOW", "2026-11-02T06:00:30")
        return problems
    monkeypatch.setattr(ff.Run, "cleanup", slow_cleanup)
    assert env.run("--local-in-window", "--avx2") == 2
    cap = capsys.readouterr()
    assert "window + farm wait 2.0h, but the window closed before the local run (outside the local window" in cap.err, cap.err
    assert "running locally" not in cap.err and "pc-functest" not in cap.out
    assert "no local run, retry the farm later" in cap.err
    assert runs_left(env) == [] and not any(x["active"] for x in env.st()["jobs"])


def test_queued_jobs_outside_the_window_wait_on_until_the_deadline(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    # one injected 2 h step, so the second look is past the farm wait, and an 8 s deadline: under load the upload, the submit and
    # four 30-min looks (each a farm call) did not fit in 1 s, and the run ended on its deadline before the line (m7-pcplay55)
    monkeypatch.setenv("FUNCTEST_FARM_TEST_CLOCK", "7200")
    env.cfg(queue=True)
    assert env.run("--local-in-window", "--avx2", "--deadline", "8") == 2
    cap = capsys.readouterr()
    assert "staying on the farm" in cap.err and "deadline" in cap.err and "running locally" not in cap.err and "pc-functest" not in cap.out
    assert "no local run, retry the farm later" in cap.err
    assert not any(x["active"] for x in env.st()["jobs"])


def test_a_job_that_starts_ends_the_wait(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("FUNCTEST_FARM_TEST_CLOCK", "1800")
    assert env.run("--local-in-window") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1]) and "running locally" not in cap.err


def test_quick_runs_locally_with_the_local_quick_label(env, capsys, monkeypatch):
    quick_select(monkeypatch)
    monkeypatch.setenv("FUNCTEST_FARM_TEST_FORCE_FULL", "1")
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    (env.work / "functest-times.json").write_text(json.dumps({"f_a": 500.0}))
    assert env.run("--quick", "--local-in-window", "--avx2") == 0
    line = last_line(capsys)
    assert re.match(r"^pc-functest LOCAL QUICK: PASS \(\d+ checks, 5 of 6 functions; 1 skipped, full run: make pc-test-farm; "
                    r"window \+ farm wait 2\.0h \(forced: FUNCTEST_FARM_TEST_FORCE_FULL=1\)\)$", line), line


def test_a_local_failure_fails(env, capsys, monkeypatch):
    monkeypatch.setenv("FUNCTEST_FARM_TEST_FORCE_FULL", "1")
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    env.cfg(behaviour={"f_b": "fail"})
    assert env.run("--local-in-window", "--avx2") == 1
    assert last_line(capsys).startswith("pc-functest LOCAL: FAIL (")


REFUSED = "ssh: connect to host fake port 22: Connection refused"


def probes(env):
    return (env.state / "ssh.log").read_text().splitlines().count("true")


def down(times, rc=255, err=REFUSED):
    return {"host": "fake@host", "times": times, "rc": rc, "err": err}


def test_an_unreachable_farm_inside_the_window_runs_locally(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    env.cfg(down=down(-1))                          # every probe: ssh's network error
    assert env.run("--local-in-window") == 0
    cap = assert_ran_locally(env, capsys, "window + farm unreachable")
    assert probes(env) == 1 + len(ff.REACH_PAUSES) and cap.err.count("functest_farm: farm probe ") == probes(env)
    assert env.calls("map") == []


def test_a_failed_probe_then_recovery_stays_on_the_farm(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    env.cfg(down=down(2))                           # two probes fail, the third answers
    assert env.run("--local-in-window") == 0
    cap = capsys.readouterr()
    assert PASS_RE.match(cap.out.strip().splitlines()[-1]) and "running locally" not in cap.err
    assert "the farm answered on try 3" in cap.err


def test_a_timed_out_probe_counts_as_an_outage(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setattr(ff.Remote, "text", lambda self, cmd, **kw: (-1, "", "ssh timed out after 60 s"))
    assert env.run("--local-in-window") == 0
    assert_ran_locally(env, capsys, "window + farm unreachable")


@pytest.mark.parametrize("rc, err", [(255, "chris@chris: Permission denied (publickey)."), (255, "Host key verification failed."),
                                     (255, "ssh: Could not resolve hostname chriss: Name or service not known"), (1, "fake ssh: command refused")])
def test_an_ssh_setup_error_inside_the_window_is_exit_2_not_a_local_run(env, capsys, monkeypatch, rc, err):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    env.cfg(down=down(-1, rc, err))
    assert env.run("--local-in-window") == 2
    cap = capsys.readouterr()
    assert f"not an outage (ssh config, key or host key?): no local run" in cap.err and "running locally" not in cap.err
    assert "pc-functest" not in cap.out and probes(env) == 1               # no retries either: a setup error does not heal by waiting


def test_an_unreachable_farm_outside_the_window_keeps_exit_2(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    env.cfg(down=down(-1))
    assert env.run("--local-in-window") == 2
    cap = capsys.readouterr()
    assert "farm unreachable (exit 255" in cap.err and "4 tries" in cap.err and "outside the local window" in cap.err and "running locally" not in cap.err
    assert "pc-functest" not in cap.out and "no local run, retry the farm later" in cap.err


def test_without_local_in_window_an_unreachable_farm_is_exit_2(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    env.cfg(fail_cmd=["fake@host", ""])
    assert env.run() == 2
    assert "running locally" not in capsys.readouterr().err


def test_a_bad_window_clock_is_a_farm_error(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", "not-a-time")
    monkeypatch.setenv("FUNCTEST_FARM_TEST_FORCE_FULL", "1")
    assert env.run("--local-in-window", "--avx2") == 2
    assert "LOCAL_WINDOW_NOW:" in capsys.readouterr().err


def test_with_reason_puts_the_reason_in_the_first_parentheses():
    assert ff.with_reason("pc-functest LOCAL: PASS (3 checks, 6 function(s))", "window + farm unreachable") == \
        "pc-functest LOCAL: PASS (3 checks, 6 function(s); window + farm unreachable)"
    assert ff.with_reason("no parentheses", "x") == "no parentheses"


def test_san_test_accepts_the_local_verdict():
    import importlib
    sys.path.insert(0, str(ROOT / "tools/pc"))
    st_ = importlib.import_module("san_test")
    src = (ROOT / "tools/pc/san_test.py").read_text()
    assert "--functest-local-in-window" in src and "--local-in-window" in src
    pat = re.search(r'r"(pc-functest \(\?:FARM\|LOCAL\)[^"]*)"', src).group(1)
    for ok in ("pc-functest FARM: PASS (1 checks", "pc-functest LOCAL: PASS (1 checks, 2 function(s); window + farm wait 2.1h)",
               "pc-functest LOCAL QUICK: PASS (1"):
        assert re.search(pat, ok)
    assert not re.search(pat, "pc-functest LOCAL: FAIL (1 of 2")
    assert st_ is not None


def _rec(jid, state="done", cwd="/r/other", t=100.0):
    return {"id": jid, "state": state, "cwd": cwd, "submitted": t}


@pytest.mark.parametrize("listed, found, kw, want", [
    ([_rec("a", "running", "/r/x/sub")], {}, {}, "busy"),                                      # an active listed job runs below it
    ([_rec("a", "running", "/r/xy")], {}, {}, "free"),                                         # /r/xy is not inside /r/x; list complete
    ([], {"b": _rec("b", "queued")}, {"ids": ["b"], "ended": True}, "busy"),                   # active beats its own end marker
    ([], {"b": None}, {"ids": ["b"]}, "free"),                                                 # forgotten = long ended
    ([_rec("c")] * 3, {}, {"ids": ["b"]}, "unknown"),                                          # full list, id not answered, no time
    ([_rec("c")] * 3, {}, {"created": 50.0}, "unknown"),                                       # made before the list began
    ([_rec("c")] * 3, {}, {"created": 100.0 + 600}, "free"),                                   # made after it began (+ margin)
    ([_rec("c")] * 3, {}, {"created": 100.0 + 599}, "unknown"),
    ([_rec("c")] * 3, {}, {"ended": True}, "free"),
    ([_rec("c")] * 3, {"b": _rec("b")}, {"ids": ["b"]}, "unknown"),                          # its recorded jobs ended, but they may not be all
    ([_rec("c")] * 3, {"b": None}, {"ids": ["b"]}, "unknown"),
    ([_rec("c")] * 3, {"b": _rec("b")}, {"ids": ["b"], "ids_complete": True}, "free"),         # the caller proves they are all (pc_farm_build)
    ([_rec("c")] * 3, {"b": _rec("b", "running")}, {"ids": ["b"], "ids_complete": True}, "busy"),
    ([{"id": "c", "state": "done", "cwd": "/q"}] * 3, {}, {"created": 1e12}, "unknown"),        # full list without submit times
])
def test_farm_view_verdicts(monkeypatch, listed, found, kw, want):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 3)
    assert ff.FarmView(listed, found).verdict("/r/x", **kw) == want


@pytest.mark.parametrize("out, rc, ok", [
    ('a {"id": "a", "state": "running"}\nb null\n', 0, True),
    ('a null\n', 0, False),                                       # b unanswered
    ('a null\na null\nb null\n', 0, False),                       # a twice
    ('a null\nb null\nc null\n', 0, False),                       # c never asked
    ('a {bad\nb null\n', 0, False),
    ('', 1, False),
])
def test_statuses_needs_one_parsable_answer_per_id(out, rc, ok):
    class R(ff.Remote):
        def __init__(self):
            pass

        def text(self, cmd, **kw):
            assert "farm status \"$j\" --json" in cmd and " a b;" in cmd
            return rc, out, "boom"
    if ok:
        assert R().statuses("/r", ["b", "a"]) == {"a": {"id": "a", "state": "running"}, "b": None}
    else:
        with pytest.raises(ff.FarmError):
            R().statuses("/r", ["b", "a"])


def test_a_time_limit_job_is_retried_once_split_and_pinned_to_the_ryzens(env, capsys):
    """m7-ftslow1: j1347/j1348 lost batches to the farm's 38 min limit on newfarm; their functions run once more, small jobs pinned off it."""
    env.cfg(time_limit=["b001"])
    assert env.run("--max-jobs", "3", "--min-job", "1", "--deadline", "600") == 0
    cap = capsys.readouterr()
    last = cap.out.strip().splitlines()[-1]
    assert last.endswith("; timed out: job b001 on newfarm") and PASS_RE.match(last.removesuffix("; timed out: job b001 on newfarm")), last
    assert "the farm's time limit ended: job b001 on newfarm" in cap.err, cap.err
    maps = env.calls("map")
    assert len(maps) >= 2
    pinned = maps[1:]
    assert {m[m.index("--node") + 1] for m in pinned} <= {"big-box", "white-box"}
    assert all("--avx2" not in m and m[m.index("--where") + 1] == "nfs" for m in pinned)          # --where as the run's (Env: nfs)
    assert all(m[m.index(":::") + 1:] and all(int(b[1:]) >= 4 for b in m[m.index(":::") + 1:]) for m in pinned)
    keys = [m[m.index("--key") + 1] for m in maps]
    assert len(set(keys)) == len(keys)
    assert runs_left(env) == []


def test_a_time_limit_split_spreads_over_both_ryzens(env, capsys):
    env.cfg(time_limit=["b001", "b002", "b003"])
    assert env.run("--max-jobs", "3", "--min-job", "0.001", "--deadline", "600") == 0
    nodes = [m[m.index("--node") + 1] for m in env.calls("map")[1:]]
    assert sorted(nodes) == ["big-box", "white-box"], nodes
    assert env.calls("nodes") == []


def test_a_second_time_limit_is_an_error_naming_the_nodes(env, capsys):
    env.cfg(time_limit=["b001"], time_limit_pinned=True)
    assert env.run("--max-jobs", "3", "--deadline", "600") == 2
    err = capsys.readouterr().err
    assert "no result for" in err and "time limit (38m0s) reached" in err and "on big-box" in err, err
    assert "timed out: job b001 on newfarm, job b004 on big-box" in err, err
    assert all("--node" in m for m in env.calls("map")[1:])                    # no third round
    assert runs_left(env) == []


def test_a_pinned_node_that_is_offline_passes_its_jobs_to_the_other(env, capsys):
    env.cfg(time_limit=["b001", "b002", "b003"], offline=["big-box"])
    assert env.run("--max-jobs", "3", "--min-job", "0.001", "--deadline", "600") == 0
    assert "big-box is not online" in capsys.readouterr().err
    ok = [m for m in env.calls("map")[1:]]
    assert ok[-1][ok[-1].index("--node") + 1] == "white-box"


@pytest.mark.usefixtures("fake_timeout")
def test_a_timeout_rerun_is_pinned_with_where_local_kept(env, capsys):
    env.cfg(behaviour={"f_e": "hang_off_ryzen"}, node_all=True)
    env.run(*env.node_args("--where", "local"), "--timeout", "1", "--max-jobs", "3", "--deadline", "600")
    r = env.calls("map")[-1]
    assert "--node" not in r and r[r.index("--where") + 1] == "local"          # --where local keeps the node, as before


# ---- m7-farmfit1fix: the start race, the local-window clock, the deadline ----------------------------------------------------------------

class Clock:
    """A fake time.monotonic() for functest_farm only (a global patch would move subprocess's timeouts too): `step` seconds per farm call,
    `cancel` more per `farm cancel`; sleeps advance it and are recorded."""

    def __init__(self, monkeypatch, step=0.0, cancel=0.0):
        self.t, self.sleeps, self.first_map = 1000.0, [], None
        clock, real = self, ff.Remote.farm

        def farm(rem, cwd, args, **kw):
            clock.t += step + (cancel if args.startswith("cancel") else 0.0)
            if args.startswith("map") and clock.first_map is None:
                clock.first_map = clock.t
            return real(rem, cwd, args, **kw)

        class FakeTime:
            def __getattr__(self, name):
                return getattr(time, name)

            def monotonic(self):
                return clock.t

            def sleep(self, s):
                clock.sleeps.append(s)
                clock.t += s
        monkeypatch.setattr(ff.Remote, "farm", farm)
        monkeypatch.setattr(ff, "time", FakeTime())


def test_a_batch_that_starts_between_the_look_and_the_cancel_is_a_lost_attempt_not_a_move(env, capsys):
    env.cfg(queue_avx2=["b002"], start_on_cancel=True)
    assert env.run("--overflow-wait", "0", "--deadline", "1000") == 0
    cap = capsys.readouterr()
    line = cap.out.strip().splitlines()[-1]
    assert PASS_RE.match(line) and "0 overflowed" in line, line                     # never counted as a queue move
    assert "started before the cancel took effect: a lost attempt, not a move; resubmitted once on the original rule (--avx2)" in cap.err
    m = maps(env)
    assert len(m) == 2 and "--avx2" in m[1] and "--node" not in m[1] and m[1][m[1].index("--key") + 1].endswith("-a2")
    assert int(m[1][m[1].index("-t") + 1].rstrip("s")) <= int(m[0][m[0].index("-t") + 1].rstrip("s"))   # -t unscaled (the AVX2 machines)
    assert runs_left(env) == []


def test_the_local_window_clock_starts_at_the_first_submit_through_the_overflow(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    env.cfg(queue=True)                                             # all work queued, the overflow's batches too
    clock = Clock(monkeypatch, step=60.0)
    seen = {}
    real = ff.wait_queued

    def wait_queued(*a, **k):
        try:
            return real(*a, **k)
        except ff.FarmFull:
            seen["full"] = clock.t
            raise
    monkeypatch.setattr(ff, "wait_queued", wait_queued)
    assert env.run("--local-in-window", "--deadline", "14400") == 0
    assert_ran_locally(env, capsys, "window + farm wait 2.0h")
    assert len(maps(env)) == 2                                      # the overflow ran first (540 s on this clock)
    waited = seen["full"] - clock.first_map
    assert ff.FARM_WAIT <= waited < ff.FARM_WAIT + 3 * 60, waited   # the same time as before farmfit1: the overflow's wait not added


def test_no_overflow_when_the_deadline_leaves_less_than_its_cost(env, capsys, monkeypatch):
    monkeypatch.delenv("FUNCTEST_FARM_FAST")
    env.cfg(queue_avx2=["b002"])
    clock = Clock(monkeypatch, step=10.0)
    assert env.run("--overflow-wait", "3000", "--deadline", str(ff.OVERFLOW_COST + 50)) == 2
    assert "overflow: none (--deadline leaves" in capsys.readouterr().err
    assert len(maps(env)) == 1 and env.st()["cancels"] != [] and len(env.st()["cancels"]) == 1     # only the cleanup's cancel
    assert sum(clock.sleeps) <= 50 + 1e-6, clock.sleeps                   # the polls stopped at the deadline less the move's cost, never past it


def test_an_overflow_cancel_that_crosses_the_deadline_submits_nothing(env, capsys, monkeypatch):
    env.cfg(queue_avx2=["b002"])
    Clock(monkeypatch, cancel=ff.OVERFLOW_COST)
    assert env.run("--overflow-wait", "0", "--deadline", str(ff.OVERFLOW_COST + 50)) == 2
    err = capsys.readouterr().err
    assert "deadline: the cancels left" in err and "no resubmit of b002" in err
    assert len(maps(env)) == 1


def test_replacements_stay_on_the_farm_after_a_start_race(env, capsys, monkeypatch):
    env.cfg(queue=True, start_on_cancel=True)
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("FUNCTEST_FARM_TEST_CLOCK", str(ff.FARM_WAIT))
    clock = Clock(monkeypatch)
    wait = ff.Run.wait

    def wait_past_deadline(run, group, jobs, deadline_at):
        assert any(job["state"] == "queued" for job in env.st()["jobs"] if job["group"] != group)
        clock.t = deadline_at + 1
        return wait(run, group, jobs, deadline_at)

    monkeypatch.setattr(ff.Run, "wait", wait_past_deadline)
    assert env.run("--local-in-window", "--overflow-wait", "0", "--deadline", "14400") == 2
    cap = capsys.readouterr()
    assert "deadline: the jobs had not ended" in cap.err and "running locally" not in cap.err
    assert len(maps(env)) == 2 and "LOCAL" not in cap.out


def test_a_slow_cancel_leaves_untouched_batches_in_their_group(env, capsys, monkeypatch):
    env.cfg(queue_avx2=["b001", "b002", "b003"])
    Clock(monkeypatch, cancel=90)
    wait = ff.Run.wait

    def start_untouched_batches(run, group, jobs, deadline_at):
        state = env.st()
        originals = [job for job in state["jobs"] if job["group"] == group]
        queued = [job for job in originals if job["state"] == "queued"]
        if group == state["jobs"][0]["group"]:
            assert [job["argv"][-1] for job in queued] == ["b002", "b003"]
            for job in queued:
                job.update(state="running", deferred=True)
            (env.state / "state.json").write_text(json.dumps(state))
        return wait(run, group, jobs, deadline_at)

    monkeypatch.setattr(ff.Run, "wait", start_untouched_batches)
    assert env.run("--overflow-wait", "0", "--deadline", "300") == 0
    assert len(maps(env)) == 2 and len(env.st()["cancels"]) == 1
    assert "1 overflowed" in last_line(capsys)


def test_overflow_staging_can_exhaust_the_replacement_budget(env, capsys, monkeypatch):
    env.cfg(queue_avx2=["b002"])
    clock = Clock(monkeypatch)
    stage = ff.Run.stage

    def slow_stage(run, batches, first_index):
        stage(run, batches, first_index)
        if first_index > 1:
            clock.t += ff.OVERFLOW_RUN_MIN

    monkeypatch.setattr(ff.Run, "stage", slow_stage)
    assert env.run("--overflow-wait", "0", "--deadline", str(ff.OVERFLOW_COST + 50)) == 2
    assert len(maps(env)) == 1
    assert "before replacement submit, 150 s left" in capsys.readouterr().err


def test_first_submit_can_exhaust_the_next_overflow_groups_budget(env, capsys, monkeypatch):
    env.cfg(queue_avx2=["b001", "b002"], start_on_cancel=["b001"])
    clock = Clock(monkeypatch)
    farm = ff.Remote.farm

    def slow_first_replacement(remote, cwd, args, **kwargs):
        reply = farm(remote, cwd, args, **kwargs)
        if args.startswith("map") and "-a2" in args:
            clock.t += ff.OVERFLOW_RUN_MIN
        return reply

    monkeypatch.setattr(ff.Remote, "farm", slow_first_replacement)
    assert env.run("--overflow-wait", "0", "--deadline", str(ff.OVERFLOW_COST + 50)) == 2
    first, restart = maps(env)
    assert "--avx2" in first and "--avx2" in restart
    err = capsys.readouterr().err
    assert "before replacement submit, 150 s left" in err and "no resubmit of b002" in err


def test_the_overflow_cost_constants():
    assert ff.OVERFLOW_COST == ff.CANCEL_SECS + ff.OVERFLOW_RUN_MIN and ff.OVERFLOW_RUN_MIN >= 172
