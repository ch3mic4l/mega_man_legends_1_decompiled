"""tools/pc/pc_farm_build.py against a fake Remote (no network, no farm, no build): the remote shell commands run with `bash -c` on this machine in a
temporary runs folder; `cd DIR && farm ...` goes to a small fake farm that "runs" a job by writing what job.sh would leave (status, build.log, the
programs' out.tar.zst and its sha256). Covered: PASS (programs unpacked, folder gone), a failed build (exit 1, the log's tail, folder gone), the forced
failure hook, a doubtful submit reply (the identical command again, the same key, one job), the local window (unreachable and forced full, inside and
outside; functest_farm's shared probe retry, --farm-wait rules and test clock; the window re-checked after the cleanup), Ctrl-C (own job cancelled,
folder gone), the pins in the job, and removals that fail or leave the path (FakeFarm.rewrites: a failed deletion after verification preserves PASS and is retried;
a failed reconcile exits 2; a failed stale-sweep removal prints "cannot delete"), the stale-run sweep against a capped `farm ls -a` (a busy
run past the cap kept, an unknown folder kept and said, free ones swept, an ls error keeps all), the job id file, and the gcc line (both
compilers named; a major mismatch warns, never fails), and a `lost` job (resubmitted once with the next key; a second loss fails)."""
import hashlib
import importlib.util
import io
import json
import os
import re
import shlex
import signal
import subprocess
import sys
import tarfile
import time
from pathlib import Path
from types import SimpleNamespace

import pytest
import ready_clock

ROOT = Path(__file__).resolve().parents[1]
if "functest_farm" in sys.modules:      # one module object (and one FarmError) for every test file
    ff = sys.modules["functest_farm"]
else:
    spec = importlib.util.spec_from_file_location("functest_farm", ROOT / "tools/pc/functest_farm.py")
    ff = importlib.util.module_from_spec(spec)
    sys.modules["functest_farm"] = ff
    spec.loader.exec_module(ff)
spec = importlib.util.spec_from_file_location("pc_farm_build", ROOT / "tools/pc/pc_farm_build.py")
pfb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pfb)
import build_rev  # noqa: E402  (tools/pc is on sys.path once pc_farm_build is loaded)

INSIDE, OUTSIDE = "2026-11-02T05:30", "2026-11-02T06:30"
ZSTD = pfb.find_zstd()
needs_zstd = pytest.mark.skipif(ZSTD is None, reason="no zstd")


class FakeFarm:
    def __init__(self, runs):
        self.runs = runs
        self.jobs = {}                  # id -> record
        self.calls = []                 # every farm argv
        self.unreachable = False
        self.probes = []                # replies to the reachability probe `true`, in turn (then it runs here: exit 0)
        self.lose_run_reply = 0         # the next N `farm run` replies are lost (the job is submitted all the same)
        self.states = ["done"]          # what `farm status` reports, in turn (the last one stays)
        self.cancel_on_wait = False     # Ctrl-C arrives during `farm wait`
        self.mkdir = None               # the run folder's mkdir: "lost" (made, reply lost), "cancel" (made, Ctrl-C), "cancel-first" (Ctrl-C before it ran),
                                        # "cut" (Ctrl-C killed it at cut_at), "slow" (Ctrl-C while it still runs: proc, held until `held` exists)
        self.cut_at, self.held, self.proc = None, None, None
        self.interrupted = False        # "slow": the Ctrl-C came while the creation stood still. The tool takes the guard's error for a failed command: a test asserts this
        self.rewrites = []              # (regex, replacement) applied to a shell command before bash runs it: a removal that fails or does nothing
        self.others = []                # other runs' and lanes' farm records (listed and `farm status`-able like this run's job)
        self.ls_cap = 200               # the real `ls` lists only the newest records (~200; ~2000 with -a; `--active` filters after the cut)
        self.ls_all_cap = None          # None: uncapped
        self.functest = None            # m7-farmid1fix2: the pc_functest bytes the job builds in both trees (None: no pc_functest)
        self.functest_no_sidecar = False  # with no provenance, the job's archive holds no sidecar at all
        self.gcc = "13.3.0"             # what job.sh's `gcc -dumpfullversion` leaves in the run folder (None: no gcc file)
        self.job_files = []             # the run folder's job file at each `farm wait` (record_job() ran before it)
        self.time_limit = 0             # the next N jobs end by the farm's time limit (using the assigned host)
        self.lose_jobs = 0              # the first N jobs submitted end `lost` (a farm agent restart: exit 143, "please resubmit")
        self.fail_jobs = 0              # m7-ftslow2: the next N jobs fail `ninja build/pc-san` with a ninja log whose tail is a sub-build's
        self.first_node = None          # assigned host (None: big-box)
        self.queue_cores = ()           # m7-farmfit1: jobs of these -c values stay queued (no machine has that many free cores) until cancelled
        self.cancel_rc = 0              # what `farm cancel --wait` exits with (124: not confirmed; the job stays as it is)
        self.start_on_cancel = False    # m7-farmfit1fix: the job starts between the last look and the cancel (its record: cancelled, with `started`)
        self.node_runs = None           # m7-tiptest1: the node's copy of the runs folder (set by the fixture)
        self.on_node = 0                # the next N jobs submitted --where any|local run on chris-box, in the node's copy
        self.wheres = []                # every submit's --where
        self.wait_times_out = False     # `farm wait` on a job queue_cores keeps queued exits 124 (its --timeout ran out), as the real one does
        self.node_drop = []             # m7-farmnode2fix: (regex, ran, stays_down) for the node's ssh: the first node command matching it gets
                                        # exit 255 (ran: it ran there first, a lost reply); stays_down: every later node command too
        self.node_down = False
        self.node_submit_dirs = []      # the node's run folders at each submit (the fallback's cleanup comes before it)

    def record(self, jid):
        return self.jobs[jid]

    def farm(self, cwd, argv):
        self.calls.append(argv)
        argv_cwd = cwd
        cmd = argv[0]
        if cmd == "run":
            key = argv[argv.index("--key") + 1]
            self.node_submit_dirs.append(sorted(p.name for p in self.node_runs.iterdir()) if self.node_runs and self.node_runs.exists() else [])
            old = [j for j in self.jobs.values() if j["key"] == key]
            if old:
                jid = old[0]["id"]
            else:
                jid = f"job{len(self.jobs) + 1:04d}"
                job = argv[argv.index("bash"):]           # bash job.sh REPO_ROOT FORCE JOBS
                where = argv[argv.index("--where") + 1]
                self.wheres.append(where)
                node = None
                if where in ("any", "local") and self.on_node:
                    self.on_node -= 1
                    node = "chris-box"
                    cwd = str(self.node_runs / Path(cwd).name)             # the same path in the node's copy (here: its own folder)
                    assert (Path(cwd) / "job.sh").is_file(), "the job landed on the node, but its copy has no run folder"
                self.jobs[jid] = {"id": jid, "key": key, "cwd": cwd, "state": "queued", "exit": None, "node": "big-box", "reason": None,
                                  "argv": job, "polls": 0, "submitted": time.time(), "c": argv[argv.index("-c") + 1]}
                if len(self.jobs) <= self.lose_jobs:
                    self.jobs[jid]["lose"] = True
                    (Path(cwd) / "tree").mkdir(exist_ok=True)       # what a lost job.sh may have left: the next attempt's `mkdir tree` must work
                self.run_job(cwd, job[3] == "1", *job[5:6])
                assert "--node" not in argv
                if node:
                    self.jobs[jid].update(node=node, cwd=str(Path(argv_cwd)), ran_in=cwd)
                elif self.first_node:
                    self.jobs[jid]["node"] = self.first_node
                if self.time_limit:
                    self.time_limit -= 1
                    self.jobs[jid].update(state="failed", reason="time limit (45m0s) reached")
            if self.lose_run_reply:
                self.lose_run_reply -= 1
                return 255, b"", "ssh: connection reset\n"
            return 0, f"{jid}\n".encode(), ""
        if cmd == "status":
            j = self.jobs[argv[-1]]
            if j.get("lose"):
                j.update(state="lost", exit=143, reason="farm agent restarted - please resubmit")
            elif j["c"] in self.queue_cores and j["state"] != "cancelled":
                j["state"] = "queued"
            elif j["state"] in ("queued", "running", "done") and j["state"] != "cancelled":
                j["state"] = self.states[min(j["polls"], len(self.states) - 1)]
                j["polls"] += 1
                if j["state"] in ("done", "failed"):
                    j["exit"] = 0 if j.get("ok") else 1
                    j["state"] = "done" if j.get("ok") else "failed"
            return 0, json.dumps({k: v for k, v in j.items() if k not in ("polls", "lose", "ran_in")}).encode(), ""
        if cmd == "wait":
            f = Path(cwd) / pfb.JOB_FILE
            self.job_files.append(f.read_text() if f.exists() else None)
            if self.cancel_on_wait:
                raise ff.Cancelled()
            if self.wait_times_out and self.jobs[argv[1]]["c"] in self.queue_cores and self.jobs[argv[1]]["state"] == "queued":
                return 124, b"", ""                       # still queued: `farm wait --timeout` ran out
            return 0, b"", ""
        if cmd == "ls":
            recs = sorted(self.listable(), key=lambda r: r.get("submitted", 0))
            cap = self.ls_all_cap if "-a" in argv else self.ls_cap
            if cap is not None:
                recs = recs[len(recs) - cap:] if cap else []
            if "--active" in argv:
                recs = [r for r in recs if r["state"] in ("queued", "running")]
            return 0, json.dumps(recs).encode(), ""
        if cmd == "cancel":
            j = self.jobs[argv[-1]]
            if self.cancel_rc:
                return self.cancel_rc, b"", "farm: still active\n"
            j["state"] = "cancelled"
            if self.start_on_cancel:
                j.update(started=time.time(), exit=143, reason="cancelled by user")
                self.queue_cores = ()           # the machine it started on had the cores after all
            return 0, b"", ""
        return 2, b"", f"fake farm: unknown {argv}\n"

    def listable(self):
        return [{k: v for k, v in j.items() if k not in ("polls", "lose", "ran_in")} for j in [*self.jobs.values(), *self.others]]

    def lookup(self, jid):
        """`farm status ID --json` of another job (the sweep's statuses() loop): its record, or null once the farm forgot it."""
        self.calls.append(["status", jid, "--json"])
        return ([r for r in self.listable() if r["id"] == jid] or [None])[0]

    def run_job(self, cwd, force_fail, prov=None):
        """What job.sh leaves in the run folder. With functest set, pc_functest in both trees too, each with the sidecar the link step's
        build_rev.py writes from job.sh's 4th argument (MML_BUILD_REV)."""
        d = Path(cwd)
        j = list(self.jobs.values())[-1]                  # the job just recorded (its cwd may be the node's copy)
        if self.gcc:
            (d / "gcc").write_text(self.gcc + "\n")
        if self.fail_jobs:
            self.fail_jobs -= 1
            log = ("[1/90] CC build/pc-san/obj/a.o\nFAILED: [code=1] build/pc-san/obj/src/pc/x.c.o\ngcc -c -fsanitize=address src/pc/x.c -o x.o\n"
                   "src/pc/x.c:12:3: error: 'foo' undeclared (first use in this function)\ncompilation terminated.\n"
                   + "".join(f"[{i}/90] libchdr sub-build line {i}\n" for i in range(2, 90))
                   + "ninja: build stopped: subcommand failed.\n== FAILED: ninja build/pc-san\n")
            (d / "build.log").write_text(log)
            (d / "status").write_text("fail ninja build/pc-san\n")
            j["ok"] = False
            return
        if force_fail:
            log = "".join(f"compile line {i}\n" for i in range(100)) + 'selftest.c:1: error: #error "PC_FARM_BUILD_FORCE_FAIL=1"\n== FAILED: ninja build/pc\n'
            (d / "build.log").write_text(log)
            (d / "status").write_text("fail ninja build/pc\n")
            j["ok"] = False
            return
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode="w") as t:
            for name in ("build/pc/pc_selftest", "build/pc-san/pc_selftest"):
                data = f"#!/bin/sh\necho {name}\n".encode()
                ti = tarfile.TarInfo(name)
                ti.size, ti.mode = len(data), 0o755
                t.addfile(ti, io.BytesIO(data))
            if self.functest:
                for name in ("build/pc/pc_functest", "build/pc-san/pc_functest"):
                    data = self.functest.encode()
                    rev, dirty = build_rev.parse_prov(prov)
                    side = (json.dumps({"rev": rev, "dirty": dirty, "sha256": hashlib.sha256(data).hexdigest()}) + "\n").encode()
                    for n, b, mode in ((name, data, 0o755), (name + ".rev", side, 0o644)):
                        if n.endswith(".rev") and rev is None and self.functest_no_sidecar:
                            continue
                        ti = tarfile.TarInfo(n)
                        ti.size, ti.mode = len(b), mode
                        t.addfile(ti, io.BytesIO(b))
        blob = subprocess.run([ZSTD, "-q", "-c"], input=buf.getvalue(), capture_output=True, check=True).stdout
        (d / "out.tar.zst").write_bytes(blob)
        (d / "out.sha256").write_text(f"{hashlib.sha256(blob).hexdigest()}  out.tar.zst\n")
        (d / "build.log").write_text("== ok\n")
        (d / "status").write_text("ok 2 300 3221225472 100,900,60 200,1900,90\n")
        j["ok"] = True


class FakeRemote(ff.Remote):
    """ff.Remote with `run` replaced: `cd DIR && farm ARGS` goes to the fake farm, the rest runs with bash here. `node`: the node's own
    ssh (fake.node_drop and fake.node_down apply to it only)."""

    def __init__(self, fake, sig=None, node=False):
        super().__init__([], "fake", sig, lambda m: None)
        self.fake = fake
        self.cmds = []
        self.node = node

    def run(self, cmd, stdin_path=None, timeout=120):
        self.cmds.append(cmd)
        if self.node:
            if self.fake.node_down:
                return 255, b"", "ssh: connect to host 192.168.0.108 port 22: No route to host"
            for i, (pat, ran, down) in enumerate(self.fake.node_drop):
                if re.search(pat, cmd):
                    del self.fake.node_drop[i]
                    self.fake.node_down = down
                    if ran:
                        self.node = False                   # run it once as an ordinary command, then lose its reply
                        try:
                            self.run(cmd, stdin_path, timeout)
                        finally:
                            self.node = True
                    return 255, b"", "client_loop: send disconnect: Broken pipe"
        if cmd == "true" and self.fake.probes:
            return self.fake.probes.pop(0)
        if self.fake.unreachable:
            return 255, b"", "ssh: connect to host chris port 22: No route to host"
        mk = self.fake.mkdir if cmd.startswith("mkdir -p -- ") and " && echo made >&9" in cmd else None   # the creation, not reconcile()
        if mk == "cancel-first":
            raise ff.Cancelled()
        if mk == "cut":                 # Ctrl-C killed the creation's shell at fake.cut_at: what ran before it stays done
            subprocess.run(["bash", "-c", cmd[:cmd.index(self.fake.cut_at)]], capture_output=True)
            raise ff.Cancelled()
        if mk == "slow":                # Ctrl-C while the creation still runs there (it stands still after recording its nonce, until fake.held exists)
            i = cmd.index(" && mkdir -- ")
            hold = f"{{ i=0; until [ -e {shlex.quote(str(self.fake.held))} ]; do i=$((i + 1)); [ $i -lt 12000 ] || exit 9; sleep 0.05; done; }}"
            self.fake.proc = subprocess.Popen(["bash", "-c", f"{cmd[:i]} && {hold}{cmd[i:]}"], start_new_session=True,
                                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            ready_clock.wait_ready(lambda: any(p.stat().st_size for p in self.fake.runs.glob(".pcb-*.lock")))
            self.fake.interrupted = True
            raise ff.Cancelled()
        m = re.match(r"^cd (\S+) && for j in (.*?); do printf '%s ' \"\$j\"; farm status \"\$j\" --json \|\| exit; echo; done$", cmd)
        if m:                           # functest_farm's statuses(): one ssh, `ID json` per id
            return 0, "".join(f"{j} {json.dumps(self.fake.lookup(j))}\n" for j in shlex.split(m.group(2))).encode(), ""
        m = re.match(r"^cd (\S+) && farm (.*)$", cmd)
        if m:
            return self.fake.farm(shlex.split(m.group(1))[0], shlex.split(m.group(2)))
        for pat, rep in self.fake.rewrites:
            cmd = re.sub(pat, rep, cmd)
        stdin = open(stdin_path, "rb") if stdin_path else subprocess.DEVNULL
        try:
            p = subprocess.run(["bash", "-c", cmd], stdin=stdin, capture_output=True)
        finally:
            if stdin_path:
                stdin.close()
        if mk == "lost":
            return 255, b"", "client_loop: send disconnect: Broken pipe"
        if mk == "cancel":
            raise ff.Cancelled()
        return p.returncode, p.stdout, p.stderr.decode()


@pytest.fixture
def env(tmp_path, monkeypatch):
    tree = tmp_path / "tree"
    tree.mkdir()
    runs = (tmp_path / "runs").resolve()
    fake = FakeFarm(runs)
    made = {}

    def remote(ssh, host, sig, log):
        if host == "nodefake":                       # the node chris-box's own ssh (--where any|local): its copy is node/ here
            made["node"] = FakeRemote(fake, sig, node=True)
            return made["node"]
        made["rem"] = FakeRemote(fake, sig)
        return made["rem"]

    real_pack = pfb.make_pack

    def pack(root, dest, zstd):
        """A git tree (git_tree()) gets the real make_pack of its tracked files, so snapshot_prov() checks a real archive; fake.on_pack
        (before, after) changes the checkout inside the pack, between the provenance lookup and the re-read."""
        before, after = fake.on_pack
        before()
        if not (Path(root) / ".git").exists():
            dest.write_bytes(b"pack")
            n = (1, 4)
        else:
            n = real_pack(root, dest, zstd)
        after()
        return n

    fake.on_pack = (lambda: None, lambda: None)
    monkeypatch.setattr(ff, "Remote", remote)
    monkeypatch.setattr(pfb, "make_pack", pack)
    monkeypatch.setattr(pfb, "pack_list", lambda root: sorted(subprocess.run(["git", "ls-files", "-z"], cwd=root, check=True,
                                                                             capture_output=True).stdout.decode().split("\0")[:-1]))
    monkeypatch.setattr(pfb, "local_gcc", lambda: "13.3.0")
    monkeypatch.setenv("PC_FARM_BUILD_FAST", "1")
    monkeypatch.setenv("XDG_CACHE_HOME", str(tmp_path / "cache"))
    for v in ("PC_FARM_BUILD_FORCE_FAIL", "PC_FARM_BUILD_TEST_FORCE_FULL", "PC_FARM_BUILD_TEST_CLOCK", "LOCAL_WINDOW_NOW", "MML_BUILD_REV"):
        monkeypatch.delenv(v, raising=False)

    node = (tmp_path / "node").resolve()
    (node / "data").mkdir(parents=True)
    conf = tmp_path / "node.json"
    conf.write_text(json.dumps({"id": "chris-box", "home_mode": "local", "home_root": str(node / "home"), "data_root": str(node / "data")}))
    fake.node_runs = node / "runs"

    def main(*extra):
        # --where nfs unless the test asks for the node (a later --where wins): the node's paths are this test's own
        return pfb.legacy_main(["--runs-dir", str(runs), "--tag", "", "--repo-root", str(tree), "--where", "nfs", "--node-host", "nodefake",
                         "--node-config", str(conf), "--node-runs-dir", str(fake.node_runs), *extra], root=tree)

    return {"tree": tree, "runs": runs, "fake": fake, "main": main, "made": made, "node_runs": fake.node_runs, "conf": conf}


def run_dirs(env):
    return sorted(p.name for p in env["runs"].iterdir()) if env["runs"].exists() else []


@needs_zstd
def test_pass_fetches_the_programs_and_deletes_the_folder(env, capsys):
    assert env["main"]() == 0
    out = capsys.readouterr().out
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0001 on big-box, -c 16, 2 programs, build 300 s wall, peak 3072 MB, fetched", out, re.M)
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == "#!/bin/sh\necho build/pc/pc_selftest\n"
    assert (env["tree"] / "build/pc-san/pc_selftest").stat().st_mode & 0o111
    assert run_dirs(env) == []
    run = [c for c in env["fake"].calls if c[0] == "run"]
    assert len(run) == 1
    assert run[0][:3] == ["run", "-d", "--key"] and run[0][3].startswith("mml-pcb-")
    for opt, val in (("-c", "16"), ("-m", "4G"), ("-t", "45m"), ("--where", "nfs")):
        assert run[0][run[0].index(opt) + 1] == val
    assert run[0][-5:] == ["job.sh", str(env["tree"]), "0", "16", "none"]       # the fake tree is no git checkout: no provenance
    assert not (env["tree"] / "build/pc-farm/out.tar.zst").exists() and not (env["tree"] / "build/pc-farm/src.tar.zst").exists()


@needs_zstd
def test_a_failed_build_fails_with_the_log_tail_and_deletes_the_folder(env, capsys, monkeypatch):
    monkeypatch.setenv("PC_FARM_BUILD_FORCE_FAIL", "1")
    assert env["main"]() == 1
    cap = capsys.readouterr()
    assert "pc-farm-build: FAIL (000000000000: job job0001 on big-box: ninja build/pc)" in cap.out
    assert 'error: #error "PC_FARM_BUILD_FORCE_FAIL=1"' in cap.err
    assert "compile line 99" in cap.err and "compile line 40" not in cap.err       # the last 60 lines only
    assert run_dirs(env) == []
    assert [c for c in env["fake"].calls if c[0] == "run"][0][-3] == "1"


@needs_zstd
def test_a_lost_submit_reply_sends_the_same_key_again(env, capsys):
    env["fake"].lose_run_reply = 2
    assert env["main"]() == 0
    keys = [c[c.index("--key") + 1] for c in env["fake"].calls if c[0] == "run"]
    assert len(keys) == 3 and len(set(keys)) == 1
    assert len(env["fake"].jobs) == 1
    assert run_dirs(env) == []


def test_unreachable_outside_the_window_never_builds_here(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "window", lambda: (False, "outside the local window (injected closed policy)"))
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here outside the window"))
    env["fake"].unreachable = True
    assert env["main"]("--local-in-window") == 2
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: NO VERDICT: .* \(nothing was built here; retry the farm\)$", cap.out, re.M)
    assert "farm unreachable" in cap.err and "outside the local window" in cap.err


def test_unreachable_inside_the_window_builds_here(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    seen = []
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: seen.append(reason) or 0)
    env["fake"].unreachable = True
    assert env["main"]("--local-in-window") == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: LOCAL PASS (window + farm unreachable)" in cap.out
    assert seen == ["window + farm unreachable"]
    n = 1 + len(ff.REACH_PAUSES)                       # functest_farm's retry: a confirmed outage only after every try
    assert env["made"]["rem"].cmds.count("true") == n and cap.err.count("pc_farm_build: farm probe ") == n


OUTAGE = (255, b"", "ssh: connect to host chris port 22: No route to host")


@needs_zstd
def test_a_probe_that_answers_on_a_later_try_stays_on_the_farm(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here although the farm answered"))
    env["fake"].probes = [OUTAGE, (-1, b"", "")]
    assert env["main"]("--local-in-window") == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: PASS" in cap.out and "the farm answered on try 3" in cap.err
    assert env["made"]["rem"].cmds.count("true") == 3


def test_an_ssh_failure_that_is_no_outage_never_builds_here(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here on an ssh setup error"))
    env["fake"].probes = [(255, b"", "chris@chris: Permission denied (publickey).")]
    assert env["main"]("--local-in-window") == 2
    cap = capsys.readouterr()
    assert "not an outage (ssh config, key or host key?): no local run" in cap.err
    assert "pc-farm-build: NO VERDICT: " in cap.out and env["made"]["rem"].cmds.count("true") == 1


@pytest.mark.parametrize("extra, msg", [
    (("--farm-wait", "9000"), "--farm-wait needs --local-in-window"),
    (("--local-in-window", "--farm-wait", "60"), "--farm-wait must be at least 1800 s"),
])
def test_farm_wait_rules_are_functest_farms(env, capsys, extra, msg):
    with pytest.raises(SystemExit) as e:
        env["main"](*extra)
    assert e.value.code == 2 and msg in capsys.readouterr().err
    assert env["fake"].calls == [] and run_dirs(env) == []


def test_unreachable_inside_the_window_without_the_option_stays_off(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here without --local-in-window"))
    env["fake"].unreachable = True
    assert env["main"]() == 2


@needs_zstd
def test_forced_full_inside_the_window_cancels_the_job_and_builds_here(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_FORCE_FULL", "1")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: 1)
    env["fake"].states = ["queued"]                                  # -c 8: no core fallback (m7-farmfit1), the farm wait alone
    assert env["main"]("--local-in-window", "--cpus", "8") == 1
    assert "pc-farm-build: LOCAL FAIL (window + farm wait 0.5h (forced: PC_FARM_BUILD_TEST_FORCE_FULL=1))" in capsys.readouterr().out
    assert env["fake"].jobs["job0001"]["state"] == "cancelled"
    assert ["cancel", "--wait", "--timeout", "60", "job0001"] in env["fake"].calls
    assert run_dirs(env) == []


@needs_zstd
def test_forced_full_outside_the_window_stays_on_the_farm(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "window", lambda: (False, "outside the local window (injected closed policy)"))
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_FORCE_FULL", "1")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here outside the window"))
    assert env["main"]("--local-in-window", "--cpus", "8") == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: PASS" in cap.out
    assert cap.err.count("but outside the local window") == 1 and "staying on the farm" in cap.err
    assert run_dirs(env) == []


@needs_zstd
def test_ctrl_c_cancels_only_its_own_job_and_deletes_the_folder(env, capsys):
    other = {"id": "other001", "key": "nesgf-x-a1", "cwd": "/farm/home/chris/nesgf-r1", "state": "running", "exit": None}
    env["fake"].jobs["other001"] = other
    env["fake"].cancel_on_wait = True
    assert env["main"]("--cpus", "8") == 130                         # -c 8: no core fallback look (its `farm status` would end the fake job)
    assert env["fake"].jobs["job0002"]["state"] == "cancelled"
    assert other["state"] == "running"
    assert [c for c in env["fake"].calls if c[0] == "cancel"] == [["cancel", "--wait", "--timeout", "60", "job0002"]]
    assert run_dirs(env) == []


def test_bad_options_are_refused(env):
    assert env["main"]("--cpus", "17") == 2
    assert env["main"]("--mem", "lots") == 2
    assert env["main"]("--repo-root", "relative/tree") == 2


def test_the_job_installs_requirements_pins():
    pins = {l.split("#")[0].strip() for l in (ROOT / "requirements.txt").read_text().splitlines()}
    assert set(pfb.PIPS) <= pins
    sh = pfb.job_script()
    assert "@PIPS@" not in sh and "@FORCE_FAIL_FILE@" not in sh and "@DISC@" not in sh
    assert (ROOT / pfb.FORCE_FAIL_FILE).is_file()
    assert "MML_SDL3_HEADLESS=1" in sh and "--repo-root \"$REPO_ROOT\"" in sh
    assert subprocess.run(["bash", "-n"], input=sh, text=True).returncode == 0


def test_the_job_packs_each_trees_syms_ld():
    # san_test's disc checks (pc-cd, pc-gtelib) run --no-build and read syms.ld beside the program (j520's FAIL)
    sh = pfb.job_script()
    pack = next(l for l in sh.splitlines() if "tar -cf" in l)
    assert "build/pc/syms.ld" in pack and "build/pc-san/syms.ld" in pack
    assert 'fail "$s not built"' in sh


def test_the_job_builds_every_disc_checks_program():
    # tools/ci_local.sh runs the four disc checks --no-build on the fetched programs (m7-farmfirst3): each check's default --program
    # must be built by the farm job (DISC_PROGRAMS, which `pc` leaves out, or pc_libgtetest, which `pc` builds)
    sh = pfb.job_script()
    assert re.search(r'ninja -f build/pc/build\.ninja -j"\$JOBS" pc ' + re.escape(" ".join(pfb.DISC_PROGRAMS)) + ";", sh)
    for name in ("cd", "xa", "data", "gtelib"):
        src = (ROOT / f"tools/pc/{name}_check.py").read_text()
        prog = re.search(r'add_argument\("--program", default="([^"]+)"', src).group(1)
        assert "--no-build" in src
        assert prog in pfb.DISC_PROGRAMS or prog == "build/pc/pc_libgtetest", (name, prog)
    ninja = (ROOT / "tools/pc/configure_pc.py").read_text()
    for prog in pfb.DISC_PROGRAMS:
        assert prog.rsplit("/", 1)[1] in ninja


def test_a_lost_mkdir_reply_still_deletes_the_run_folder(env, capsys):
    env["fake"].mkdir = "lost"
    assert env["main"]() == 2
    cap = capsys.readouterr()
    assert "pc-farm-build: NO VERDICT: " in cap.out
    assert "cannot create the run folder" in cap.err and "the mkdir reply was lost, but the run folder was made: deleted" in cap.err
    assert run_dirs(env) == []
    assert not [c for c in env["fake"].calls if c[0] == "run"]


def test_ctrl_c_during_the_mkdir_deletes_the_run_folder(env, capsys):
    env["fake"].mkdir = "cancel"
    assert env["main"]() == 130
    assert "the mkdir reply was lost, but the run folder was made: deleted" in capsys.readouterr().err
    assert run_dirs(env) == []


def test_ctrl_c_before_the_mkdir_ran_leaves_nothing(env, capsys):
    env["runs"].mkdir()
    env["fake"].mkdir = "cancel-first"
    assert env["main"]() == 130
    err = capsys.readouterr().err
    assert "mkdir reply was lost" not in err and "cleanup" not in err
    lock = [n for n in run_dirs(env) if n.endswith(".lock")]
    assert run_dirs(env) == lock and len(lock) == 1 and (env["runs"] / lock[0]).read_text() == "closed\n"     # the tombstone
    late = next(c for c in env["made"]["rem"].cmds if " && echo made >&9" in c)       # the creation arrives after the cleanup: refused
    assert subprocess.run(["bash", "-c", late], capture_output=True).returncode != 0
    assert run_dirs(env) == lock


def test_ctrl_c_right_after_the_mkdir_is_an_unresolved_ownership(env, capsys):
    env["fake"].mkdir, env["fake"].cut_at = "cut", " && echo made >&9"     # the staging folder made, `made` not yet recorded
    assert env["main"]() != 0
    err = capsys.readouterr().err
    assert "ownership unresolved" in err and "cleanup: " in err and "deleted" not in err
    names = run_dirs(env)
    assert len(names) == 2 and all(pfb.AUX_RE.match(n) for n in names)                # the stage and its record kept, no run folder


def test_ctrl_c_before_the_owner_write_deletes_the_staging_folder(env, capsys):
    env["fake"].mkdir, env["fake"].cut_at = "cut", " && printf "
    assert env["main"]() == 130
    err = capsys.readouterr().err
    assert "the mkdir reply was lost, but the staging folder was made: deleted" in err and "cleanup" not in err
    assert run_dirs(env) == []


def test_ctrl_c_while_the_creation_still_runs_waits_for_it(env, capsys, tmp_path):
    """The creation goes on only when the cleanup has found its lock taken: it says so between a try that fails and its own wait."""
    held = tmp_path / "lock-found-taken"
    env["fake"].mkdir, env["fake"].held = "slow", held
    env["fake"].rewrites = [(r"\nflock -w (\d+) 9 \|\|", lambda m: f"\nflock -n 9 || : > {shlex.quote(str(held))}\nflock -w {m.group(1)} 9 ||")]
    try:
        assert env["main"]() == 130
        assert env["fake"].interrupted, "the creation never recorded its nonce"
        assert held.exists(), "the cleanup did not find the creation's lock taken"
        assert env["fake"].proc.wait(timeout=120) == 0                  # it finished its folder before the cleanup looked
    finally:
        if env["fake"].proc.poll() is None:
            os.killpg(env["fake"].proc.pid, signal.SIGKILL)
    assert "the mkdir reply was lost, but the run folder was made: deleted" in capsys.readouterr().err
    assert run_dirs(env) == []


def test_a_creation_that_outlasts_the_lock_wait_is_a_cleanup_error(env, capsys, monkeypatch, tmp_path):
    monkeypatch.setattr(pfb.Build, "LOCK_WAIT", 1)
    env["fake"].mkdir, env["fake"].held = "slow", tmp_path / "never"        # it holds the lock until it is killed
    try:
        assert env["main"]() != 0
        assert env["fake"].interrupted, "the creation never recorded its nonce"
    finally:
        os.killpg(env["fake"].proc.pid, signal.SIGKILL)
        env["fake"].proc.wait()
    err = capsys.readouterr().err
    assert "ownership unresolved: its creation command still held" in err and "cleanup: " in err and "deleted" not in err


@needs_zstd
def test_stale_creation_leftovers_are_swept(env, capsys):
    env["runs"].mkdir()
    old = time.time() - (pfb.STALE_MIN + 60) * 60
    names = {n: env["runs"] / n for n in (".pcb-111111111111-1111111111111111.lock", ".pcb-111111111111-1111111111111111.stage",
                                          ".pcb-222222222222-2222222222222222.lock", ".pcb-x.lock")}
    for n, p in names.items():
        p.mkdir() if n.endswith(".stage") else p.write_text("closed\n")
        if not n.startswith(".pcb-2"):
            os.utime(p, (old, old))
    assert env["main"]() == 0
    assert "deleted a stale creation leftover" in capsys.readouterr().err
    assert run_dirs(env) == [".pcb-222222222222-2222222222222222.lock", ".pcb-x.lock"]     # fresh, and not a creation's name


# a removal that fails: rm exits non-zero (and does nothing), or rm exits 0 but the path is still there
RM_FAILS = ["false", "true"]
LOCK_RM = r"rm -f -- \S*\.pcb-[0-9a-f]{12}-[0-9a-f]{16}\.lock'?"


@needs_zstd
@pytest.mark.parametrize("rm", RM_FAILS)
def test_a_lock_that_will_not_go_preserves_pass(env, capsys, rm):
    env["fake"].rewrites = [(LOCK_RM, rm)]
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: PASS" in cap.out
    assert re.search(r"warning: cleanup: lock \S+\.pcb-\S+\.lock still exists after rm -f", cap.err)
    assert [n for n in run_dirs(env) if n.endswith(".lock")] and not [n for n in run_dirs(env) if n.startswith("pcb-")]



@needs_zstd
@pytest.mark.parametrize("bad_transfer", [False, True])
def test_slow_delete_is_recorded_and_retried_before_the_next_run(env, capsys, monkeypatch, bad_transfer):
    run = FakeRemote.run
    attempts = []
    def remote(self, cmd, stdin_path=None, timeout=120):
        if bad_transfer and cmd.startswith("cat -- ") and cmd.endswith("/out.tar.zst"):
            return 0, b"corrupt output", ""
        if "dir=$r lock=$l" in cmd:
            attempts.append(cmd)
            if len(attempts) == 1:
                assert timeout == pfb.CLEANUP_TIMEOUT
                return -1, b"", f"ssh timed out after {timeout} s"
        return run(self, cmd, stdin_path, timeout)
    monkeypatch.setattr(FakeRemote, "run", remote)
    assert env["main"]() == (2 if bad_transfer else 0)
    cap = capsys.readouterr()
    assert ("pc-farm-build: PASS" in cap.out) == (not bad_transfer)
    if not bad_transfer:
        assert cap.err.count("warning: cleanup:") == 1
    name, = [n for n in run_dirs(env) if pfb.RUN_RE.fullmatch(n)]
    receipt, = (env["tree"].parent / "cache/mml-pc-farm-cleanup").glob(f"*/{name}")

    bad_transfer = False
    assert env["main"]() == 0
    assert name in attempts[1] and name not in attempts[2]
    assert "confirmed pending deletion" in capsys.readouterr().err
    assert not receipt.exists()
    assert run_dirs(env) == []


@pytest.mark.parametrize("outcome", ["ok", "failed replay", "mismatch", "time limit", "out of memory", "cancel", "upload"])
def test_release_removes_disc_on_every_exit(env, monkeypatch, capsys, outcome):
    import release_farm as rf

    base, fake = env["tree"], env["fake"]
    cue = outcome == "failed replay"
    disc = base / ("disc.cue" if cue else "disc.chd")
    disc.write_bytes(b"synthetic disc")
    image, exe = base / "disc.bin", base / "source.exe"
    image.write_bytes(b"synthetic BIN")
    exe.write_bytes(b"synthetic EXE")
    expected_inputs = ("MML.cue", "MML.bin", "ROCK_NEO.EXE") if cue else ("MML.chd",)
    monkeypatch.setattr(rf, "pb", pfb)
    monkeypatch.setattr(rf.gr, "ROOT", base)
    monkeypatch.setattr(rf.gr, "disc_args", lambda *args: ["--cue" if cue else "--chd", disc])
    monkeypatch.setattr(rf.walk_farm, "cue_text", lambda source: ("synthetic CUE", image))
    monkeypatch.setattr(rf, "rc_uses_equipment", lambda doc: cue)
    monkeypatch.setattr(pfb, "find_zstd", lambda: "fake-zstd")
    monkeypatch.setattr(ff, "RUNS_DIR", str(env["runs"]))
    fake.cancel_on_wait = outcome == "cancel"
    paths = []
    post_commands = []

    def job(cwd, force_fail, prov=None):
        path = Path(cwd)
        assert all((path / name).is_file() for name in expected_inputs)
        post_commands.append(fake.calls[-1][fake.calls[-1].index("--post") + 1])
        record = next(j for j in fake.jobs.values() if j["cwd"] == cwd)
        if outcome in ("time limit", "out of memory"):
            record.update(state="failed", exit=137, reason=outcome)
        elif outcome != "cancel":
            passed = outcome != "failed replay"
            if outcome != "mismatch":
                # On a regular exit the farm executes --post before the client fetches results.
                subprocess.run(["bash", "-c", post_commands[-1]], cwd=cwd, check=True)
                assert not any((path / name).exists() for name in expected_inputs)
            (path / "status").write_text(f"{int(not passed)}\n")
            (path / "release.log").write_text("release-check: " + ("PASS" if passed else "FAIL") + "\n")
            (path / "results.json").write_text(json.dumps({
                "revision": "f" * 40 if outcome == "mismatch" else "0" * 40,
                "results": [{"id": "test", "pass": passed}],
            }))
            record["ok"] = passed

    remote_run = FakeRemote.run

    def remote(self, cmd, stdin_path=None, timeout=120):
        if outcome in ("ok", "failed replay", "time limit") and "dir=$r lock=$l" in cmd:
            # Let the client unlink inputs, then simulate a timeout in recursive deletion.
            rc, _, _ = remote_run(self, cmd.split("if rm -rf", 1)[0], stdin_path, timeout)
            assert rc == 0
            return -1, b"", "ssh timed out"
        if stdin_path == (image if cue else disc):
            result = remote_run(self, cmd, stdin_path, timeout)
            (path,) = env["runs"].glob("pcb-*")
            paths.append(path)
            if outcome == "upload":
                return -1, b"", "upload timed out"
            return result
        return remote_run(self, cmd, stdin_path, timeout)

    monkeypatch.setattr(fake, "run_job", job)
    monkeypatch.setattr(FakeRemote, "run", remote)
    args = SimpleNamespace(cue=str(disc) if cue else None, chd=None if cue else str(disc), exe=exe,
                           jobs=1, timeout=10, cd_timing="cpu")
    expected = {"ok": 0, "failed replay": 1, "cancel": 130}.get(outcome, 2)
    if outcome == "time limit":
        with pytest.raises(ValueError, match="cleanup: .*ssh timed out"):
            rf.run(args, {"milestones": [{"id": "test"}]})
    else:
        assert rf.run(args, {"milestones": [{"id": "test"}]}) == expected
    path, = paths
    assert not any((path / name).exists() for name in expected_inputs)
    assert path.exists() == (outcome in ("ok", "failed replay", "time limit"))
    output = capsys.readouterr()
    assert ("release-check: PASS" in output.out) == (outcome == "ok")
    if outcome in ("ok", "failed replay"):
        assert output.err.count("warning: cleanup:") == 1
        evidence, = base.glob("build/pc/release-check/farm-*/results.json")
        assert json.loads(evidence.read_text())["results"][0]["pass"] == (outcome == "ok")
    if outcome == "cancel":
        assert next(iter(fake.jobs.values()))["state"] == "cancelled"

@pytest.mark.parametrize("rm", RM_FAILS)
@pytest.mark.parametrize("mode", ["lost", "cancel"])
def test_a_lock_that_will_not_go_in_reconcile_is_a_cleanup_error(env, capsys, rm, mode):
    env["fake"].mkdir = mode
    env["fake"].rewrites = [(LOCK_RM, rm)]
    assert env["main"]() == 2                               # Ctrl-C with an unconfirmed cleanup is no clean 130 either
    cap = capsys.readouterr()
    assert "pc-farm-build: NO VERDICT: " in cap.out and "cancelled (the job is cancelled and its folder deleted)" not in cap.err
    assert "the run folder was made: deleted" in cap.err                       # the folder itself went
    assert re.search(r"lock \S+\.pcb-\S+\.lock still exists after rm -f", cap.err)
    assert "cleanup complete" not in cap.err and "PASS" not in cap.out
    assert [n for n in run_dirs(env) if n.endswith(".lock")] and not [n for n in run_dirs(env) if n.startswith("pcb-")]


RECONCILE_RM = {                                        # reconcile()'s own removals (relative names after its cd; remove_run() uses full paths)
    "dir": r"rm -rf -- '?pcb-[0-9a-f]{12}-[0-9a-f]{16}'?(?= &&)",
    "stage": r"rm -rf -- '?\.pcb-[0-9a-f]{12}-[0-9a-f]{16}\.stage'?(?= &&)",
    "lock": r"rm -f -- '?\.pcb-[0-9a-f]{12}-[0-9a-f]{16}\.lock'?(?= &&)",
}


@needs_zstd
@pytest.mark.parametrize("stuck", ["dir", "stage", "lock"])
def test_a_confirmed_owned_reconcile_removal_that_fails_records_a_receipt_a_later_run_completes(env, capsys, stuck):
    """m7-farmclean2fix: the creation's reply is lost (or Ctrl-C cut it after `made`), reconcile() confirms the run folder, the staging
    folder or the lock is this run's, and its removal fails. BASE kept them with no receipt (only expire_stale() after STALE_MIN); now the
    share's part goes into the pending-deletion receipt, and the next run's retry_deletions() removes the leftovers and expires it."""
    if stuck == "stage":
        env["fake"].mkdir, env["fake"].cut_at = "cut", " && printf "        # the staging folder made and `made` recorded
    else:
        env["fake"].mkdir = "lost"
    env["fake"].rewrites = [(RECONCILE_RM[stuck], "false")]
    assert env["main"]() == 2
    err = capsys.readouterr().err
    assert "cleanup: " in err and "ownership unresolved" not in err
    lock, = [n for n in run_dirs(env) if n.endswith(".lock")]
    name = lock[1:-len(".lock")]
    left = {"dir": [name, lock], "stage": [f".{name}.stage", lock], "lock": [lock]}[stuck]
    assert run_dirs(env) == sorted(left)
    receipt, = receipts(env)
    assert receipt.name == name and receipt.read_text().splitlines() == [(env["runs"] / lock).read_text().splitlines()[0]]   # share
    env["fake"].mkdir, env["fake"].rewrites = None, []
    assert env["main"]() == 0
    assert f"confirmed pending deletion of {name}" in capsys.readouterr().err
    assert run_dirs(env) == [] and receipts(env) == []


@pytest.mark.parametrize("how", ["reply", "unresolved"])
def test_a_reconcile_that_cannot_settle_ownership_records_no_receipt(env, capsys, how):
    """m7-farmclean2fix's guard: ownership that stays unresolved (reconcile()'s own reply lost, or the creation cut between its mkdir and
    recording `made`) is no receipt: expire_stale() settles it after STALE_MIN."""
    if how == "reply":
        env["fake"].mkdir = "lost"
        env["fake"].rewrites = [(r"flock -w \d+ 9 \|\| \{ echo busy; exit 0; \}", "exit 255")]
    else:
        env["fake"].mkdir, env["fake"].cut_at = "cut", " && echo made >&9"
    assert env["main"]() != 0
    err = capsys.readouterr().err
    assert ("not reconciled after a lost mkdir reply" if how == "reply" else "ownership unresolved") in err
    assert run_dirs(env) and receipts(env) == []


@pytest.mark.parametrize("rm", RM_FAILS)
def test_a_sweep_removal_that_fails_is_never_said_deleted(env, capsys, rm):
    env["runs"].mkdir()
    old = time.time() - (pfb.STALE_MIN + 60) * 60
    aux = env["runs"] / ".pcb-222222222222-2222222222222222.lock"
    run = env["runs"] / "pcb-111111111111-1111111111111111"
    aux.write_text("closed\n")
    run.mkdir()
    for p in (aux, run):
        os.utime(p, (old, old))
    env["fake"].rewrites = [(r"rm -rf -- \S*(1111111111111111|2222222222222222\.lock)'?", rm)]
    env["main"]()
    err = capsys.readouterr().err
    assert "deleted a stale" not in err
    assert f"cannot delete a stale creation leftover {aux}" in err and f"cannot delete a stale run folder {run}" in err
    assert aux.exists() and run.exists()


STALE_RUN = "pcb-333333333333-3333333333333333"


def stale_run(env, owner_age_h=None, job=None, status=None):
    """A run folder older than the sweep threshold, with optional owner age, recorded job and status."""
    env["runs"].mkdir(exist_ok=True)
    d = env["runs"] / STALE_RUN
    d.mkdir()
    if owner_age_h is not None:
        (d / pfb.OWNER).write_text("3333333333333333\n")
        t = time.time() - owner_age_h * 3600
        os.utime(d / pfb.OWNER, (t, t))
    if job:
        (d / pfb.JOB_FILE).write_text(job + "\n")
    if status:
        (d / "status").write_text(status + "\n")
    old = time.time() - (pfb.STALE_MIN + 60) * 60
    os.utime(d, (old, old))
    return d


def fill_the_cap(env, monkeypatch, cap=5, age_h=1):
    """Other lanes' jobs fill a capped `farm ls -a` (cap records), all submitted age_h hours ago: older jobs fall past the list."""
    monkeypatch.setattr(ff, "LS_ALL_CAP", cap)
    env["fake"].ls_all_cap = cap
    t = time.time() - age_h * 3600
    env["fake"].others += [{"id": f"oth{k:04d}", "key": None, "cwd": f"/elsewhere/{k}", "state": "done", "exit": 0, "node": "n1",
                            "reason": None, "submitted": t + k} for k in range(cap)]


@needs_zstd
def test_a_busy_run_past_the_ls_cap_is_never_swept(env, capsys, monkeypatch):
    d = stale_run(env, owner_age_h=20, job="lane9x1")
    disc = d / "MML.chd"
    disc.write_bytes(b"synthetic disc")
    old = time.time() - (pfb.STALE_MIN + 60) * 60
    os.utime(d, (old, old))
    fill_the_cap(env, monkeypatch)
    env["fake"].others.append({"id": "lane9x1", "key": "mml-pcb-3333333333333333-a1", "cwd": str(d), "state": "running", "exit": None, "node": "n2",
                               "reason": None, "submitted": time.time() - 20 * 3600})     # older than every listed record: not in `ls -a`
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert ["status", "lane9x1", "--json"] in env["fake"].calls                       # asked for by id, past the cap
    assert "stale run folder" not in err and run_dirs(env) == [STALE_RUN]
    assert disc.read_bytes() == b"synthetic disc"

    env["fake"].others[-1].update(state="failed", exit=137, reason="time limit")
    assert env["main"]() == 0
    assert f"deleted a stale run folder {d}" in capsys.readouterr().err
    assert not disc.exists() and run_dirs(env) == []


@needs_zstd
def test_a_run_folder_it_cannot_tell_about_is_kept_and_said(env, capsys, monkeypatch):
    stale_run(env, owner_age_h=20)                      # no job id, no end marker, made before the oldest listed record
    fill_the_cap(env, monkeypatch)
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert f"stale run folder {env['runs']}/{STALE_RUN} kept: cannot tell whether a farm job still uses it" in err
    assert run_dirs(env) == [STALE_RUN]


@needs_zstd
@pytest.mark.parametrize("case", ["forgotten", "ended", "made-after-the-list-began", "uncapped"])
def test_a_free_stale_run_folder_is_swept_under_the_cap(env, capsys, monkeypatch, case):
    if case == "forgotten":                             # its job's id is no longer known to the farm (`farm status` says null)
        stale_run(env, owner_age_h=20, job="gone001")
    elif case == "ended":                               # job.sh wrote its verdict (no job id: a run from before the job file)
        stale_run(env, owner_age_h=20, status="ok 2 300")
    elif case == "made-after-the-list-began":           # every job since its folder was made is in the list, and none uses it
        stale_run(env, owner_age_h=13)
    else:                                               # a list shorter than the cap is whole
        stale_run(env, owner_age_h=20)
    if case != "uncapped":
        fill_the_cap(env, monkeypatch, age_h=20 if case == "made-after-the-list-began" else 1)
    assert env["main"]() == 0
    assert f"deleted a stale run folder {env['runs']}/{STALE_RUN}" in capsys.readouterr().err
    assert run_dirs(env) == []


@needs_zstd
def test_a_farm_ls_error_keeps_every_stale_run_folder(env, capsys, monkeypatch):
    stale_run(env, owner_age_h=20, job="gone001")
    real, lss = env["fake"].farm, []

    def farm(cwd, argv):                                # the sweep's `farm ls` (the first) fails; the run's own cleanup lists fine
        if argv[0] == "ls":
            lss.append(argv)
            if len(lss) == 1:
                return 1, b"", "farm: redis down\n"
        return real(cwd, argv)
    monkeypatch.setattr(env["fake"], "farm", farm)
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert "cannot read the farm's jobs" in err and "1 stale run folder(s) kept" in err
    assert run_dirs(env) == [STALE_RUN]


@needs_zstd
def test_the_run_folder_records_its_job_id_before_the_wait(env):
    assert env["main"]() == 0
    assert env["fake"].job_files == ["job0001\n"]


@needs_zstd
@pytest.mark.parametrize("fail", [False, True])
def test_the_gcc_line_names_both_compilers(env, capsys, monkeypatch, fail):
    if fail:
        monkeypatch.setenv("PC_FARM_BUILD_FORCE_FAIL", "1")
    assert env["main"]() == (1 if fail else 0)
    err = capsys.readouterr().err
    assert "pc_farm_build: gcc farm 13.3 (big-box), here 13.3\n" in err and "WARNING" not in err


@needs_zstd
def test_a_gcc_major_that_differs_warns_and_never_fails(env, capsys, monkeypatch):
    monkeypatch.setattr(pfb, "local_gcc", lambda: "15.2.0")
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert "pc_farm_build: gcc farm 13.3 (big-box), here 15.2\n" in cap.err
    assert "WARNING: gcc major differs: farm gcc 13.3 (big-box), here gcc 15.2" in cap.err
    assert "pc-farm-build: PASS" in cap.out


@needs_zstd
def test_a_minor_gcc_difference_does_not_warn(env, capsys, monkeypatch):
    monkeypatch.setattr(pfb, "local_gcc", lambda: "13.2.0")
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert "gcc farm 13.3 (big-box), here 13.2" in err and "WARNING" not in err


@needs_zstd
def test_an_unknown_gcc_prints_a_question_mark(env, capsys, monkeypatch):
    env["fake"].gcc = None
    monkeypatch.setattr(pfb, "local_gcc", lambda: "")
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert "pc_farm_build: gcc farm ? (big-box), here ?\n" in err and "WARNING" not in err


@pytest.mark.parametrize("owner", [None, "0123456789abcdef", "feedfacecafebeef"])     # the last: .owner holds the name's own token
def test_a_name_collision_never_deletes_the_other_folder(env, capsys, monkeypatch, owner):
    real = pfb.secrets.token_hex
    monkeypatch.setattr(pfb.secrets, "token_hex", lambda n: "feedfacecafebeef" if n == 8 else real(n))
    other = env["runs"] / "pcb-000000000000-feedfacecafebeef"
    other.mkdir(parents=True)
    (other / "keep.txt").write_text("not ours\n")
    if owner:
        (other / pfb.OWNER).write_text(owner + "\n")
    assert env["main"]() == 2
    err = capsys.readouterr().err
    assert "cannot create the run folder" in err and f"kept: it does not hold this run's {pfb.OWNER}" in err
    assert (other / "keep.txt").read_text() == "not ours\n"
    assert ((other / pfb.OWNER).read_text() == owner + "\n") if owner else not (other / pfb.OWNER).exists()


@needs_zstd
def test_the_run_folder_holds_this_runs_owner_nonce(env, monkeypatch):
    seen = []
    real = pfb.Build.submit

    def submit(self):
        seen.append(((Path(self.dir) / pfb.OWNER).read_text(), self.nonce, self.token))
        return real(self)
    monkeypatch.setattr(pfb.Build, "submit", submit)
    assert env["main"]() == 0
    assert len(seen) == 1
    owner, nonce, token = seen[0]
    assert owner == nonce + "\n" and re.fullmatch(r"[0-9a-f]{32}", nonce) and token not in nonce
    assert run_dirs(env) == []


@needs_zstd
def test_the_test_clock_reaches_the_farm_wait_inside_the_window(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_CLOCK", "900")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: 0)
    env["fake"].states = ["queued"]                                  # -c 8: no core fallback (m7-farmfit1), the farm wait alone
    assert env["main"]("--local-in-window", "--cpus", "8") == 0
    assert "pc-farm-build: LOCAL PASS (window + farm wait 0.5h)" in capsys.readouterr().out
    assert sum(1 for c in env["fake"].calls if c[0] == "status") == 3     # looks at 0, 15 min and 30 min on the injected clock
    assert env["fake"].jobs["job0001"]["state"] == "cancelled" and run_dirs(env) == []


@needs_zstd
def test_a_window_that_closed_during_the_cleanup_builds_nothing_here(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_FORCE_FULL", "1")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here after the window closed"))
    cleanup = pfb.Build.cleanup

    def slow_cleanup(self, verified=False):
        problems = cleanup(self, verified)
        monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)     # the cleanup ran past the window's end
        monkeypatch.setattr(ff, "window", lambda: (False, "outside the local window (injected closed policy)"))
        return problems

    monkeypatch.setattr(pfb.Build, "cleanup", slow_cleanup)
    env["fake"].states = ["queued"]                                  # -c 8: no core fallback (m7-farmfit1), the farm wait alone
    assert env["main"]("--local-in-window", "--cpus", "8") == 2
    cap = capsys.readouterr()
    assert "but the window closed before the local build (outside the local window" in cap.err and "no local build" in cap.err
    assert re.search(r"^pc-farm-build: NO VERDICT: .* \(nothing was built here; retry the farm\)$", cap.out, re.M)
    assert env["fake"].jobs["job0001"]["state"] == "cancelled" and run_dirs(env) == []


@needs_zstd
def test_a_time_limit_is_resubmitted_once_without_host_constraints(env, capsys):
    env["fake"].time_limit = 1
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0002 on big-box,", cap.out, re.M), cap.out
    assert "hit the farm's time limit (45m) on big-box" in cap.err and "resubmitting once (attempt 2" in cap.err
    run = [c for c in env["fake"].calls if c[0] == "run"]
    assert len(run) == 2 and all("--node" not in r for r in run)
    keys = [r[r.index("--key") + 1] for r in run]
    assert keys[0].endswith("-a1") and keys[1].endswith("-a2")
    assert run_dirs(env) == []


@needs_zstd
def test_a_second_time_limit_fails_the_run(env, capsys):
    env["fake"].time_limit = 2
    assert env["main"]() == 1
    cap = capsys.readouterr()
    assert "on attempt 2, no more resubmits" in cap.err
    assert "pc-farm-build: FAIL" in cap.out and "on big-box" in cap.out
    assert len([c for c in env["fake"].calls if c[0] == "run"]) == 2
    assert run_dirs(env) == []


class Killed(BaseException):
    """SIGKILL of pc_farm_build: no except, no finally cleanup (Build.cleanup is stubbed while it is set)."""


@needs_zstd
def test_a_killed_retry_with_an_unrecorded_id_is_never_swept(env, capsys, monkeypatch):
    """m7-ftslow1 review: the first job ended by its time limit, the retry's submit reached the farm but its reply was lost and the run
    was killed. The folder must not still name the first, ended job, or a later sweep (the retry past the `farm ls -a` cap, the first job
    still answering `farm status`) would call it free and delete it under the running retry."""
    fake = env["fake"]
    fake.time_limit = 1
    real_farm, real_cleanup, seen = fake.farm, pfb.Build.cleanup, {}
    killing = {"on": True}

    def farm(cwd, argv):
        if argv[0] == "run" and killing["on"] and len([c for c in fake.calls if c[0] == "run"]) == 1:
            d = Path(cwd)                               # the retry's submit: the marker is down and the old id gone before it is sent
            seen["at_submit"] = ((d / pfb.JOB_FILE).exists(), (d / pfb.RETRY_FILE).exists())
            real_farm(cwd, argv)                        # the farm takes the job; the reply is lost and the run killed
            raise Killed()
        return real_farm(cwd, argv)
    monkeypatch.setattr(fake, "farm", farm)
    monkeypatch.setattr(pfb.Build, "cleanup", lambda self, verified=False: [] if killing["on"] else real_cleanup(self, verified))
    with pytest.raises(Killed):
        env["main"]()
    killing["on"] = False
    capsys.readouterr()
    assert seen["at_submit"] == (False, True)
    (name,) = [n for n in run_dirs(env) if n.startswith(pfb.RUN_PREFIX)]
    d = env["runs"] / name
    assert fake.jobs["job0001"]["state"] == "failed" and fake.jobs["job0002"]["cwd"] == str(d)
    for f in pfb.JOB_OUTPUTS:                           # the retry still runs: job.sh has only said so
        (d / f).unlink(missing_ok=True)
    (d / "status").write_text("running\n")
    long_ago = time.time() - 20 * 3600
    fake.jobs["job0001"].update(submitted=long_ago - 60)    # the first job is still discoverable by `farm status`
    fake.jobs["job0002"].update(state="running", submitted=long_ago)
    os.utime(d / pfb.OWNER, (long_ago - 120, long_ago - 120))
    old = time.time() - (pfb.STALE_MIN + 60) * 60
    os.utime(d, (old, old))
    fill_the_cap(env, monkeypatch)                      # the retry (and the first job) fall past the capped list
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert f"deleted a stale run folder {d}" not in err
    assert f"stale run folder {d} kept: cannot tell" in err
    assert name in run_dirs(env)


@needs_zstd
def test_a_lost_job_is_resubmitted_once_with_the_next_key(env, capsys):
    """2026-11-16: farm agent restarts ended jobs `lost` (exit 143, "please resubmit"); the build resubmits once, its outputs cleared, key a2."""
    env["fake"].lose_jobs = 1
    assert env["main"]() == 0
    out, err = capsys.readouterr()
    assert "pc-farm-build: PASS" in out and "job job0002 on big-box" in out
    keys = [c[c.index("--key") + 1] for c in env["fake"].calls if c[0] == "run"]
    assert len(keys) == 2 and keys[0].endswith("-a1") and keys[1].endswith("-a2") and keys[0][:-2] == keys[1][:-2]
    assert "job job0001 lost on big-box (exit 143, reason 'farm agent restarted - please resubmit'): resubmitting once (attempt 2" in err
    run = [c for c in env["fake"].calls if c[0] == "run"]
    assert all("--node" not in r for r in run)
    assert (env["tree"] / "build/pc/pc_selftest").exists() and run_dirs(env) == []


@needs_zstd
def test_a_second_loss_fails_the_build(env, capsys):
    env["fake"].lose_jobs = 2
    assert env["main"]() == 1
    out, err = capsys.readouterr()
    assert "pc-farm-build: FAIL" in out and "job job0002" in out and "job lost" in out
    assert "lost again on attempt 2, no more resubmits" in err
    assert len([c for c in env["fake"].calls if c[0] == "run"]) == 2 and len(env["fake"].jobs) == 2 and run_dirs(env) == []


@needs_zstd
def test_a_loss_and_a_time_limit_share_one_resubmit(env, capsys):
    """master merge of m7-ftslow1 with the lost-job resubmit: a run gets one resubmit in all (attempt 2 is the last), whichever end caused it."""
    env["fake"].lose_jobs = 1
    env["fake"].time_limit = 2                          # the lost first job takes one; the retry ends by its time limit
    assert env["main"]() == 1
    out, err = capsys.readouterr()
    assert "resubmitting once (attempt 2" in err and "on attempt 2" in err and "no more resubmits" in err
    assert "pc-farm-build: FAIL" in out
    assert len([c for c in env["fake"].calls if c[0] == "run"]) == 2 and run_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("host", ["big-box", "newfarm"])
def test_a_build_failure_prints_the_failed_block_without_retry(env, capsys, host):
    env["fake"].fail_jobs, env["fake"].first_node = 1, host
    assert env["main"]() == 1
    out, err = capsys.readouterr()
    assert f"pc-farm-build: FAIL (000000000000: job job0001 on {host}: ninja build/pc-san)" in out
    assert "resubmitting" not in err and len([c for c in env["fake"].calls if c[0] == "run"]) == 1
    block = err.split("first FAILED: block of build.log:\n", 1)[1].split("\n---\n", 1)[0].splitlines()
    assert block == ["FAILED: [code=1] build/pc-san/obj/src/pc/x.c.o", "gcc -c -fsanitize=address src/pc/x.c -o x.o",
                     "src/pc/x.c:12:3: error: 'foo' undeclared (first use in this function)", "compilation terminated."], block
    assert "libchdr sub-build line 89" in err                                       # the tail is still printed after it


def test_failed_block_caps_long_output_and_keeps_its_error_lines(monkeypatch):
    monkeypatch.setattr(pfb, "FAILED_BLOCK_MAX", 3)
    log = "[1/2] x\nFAILED: t.o\ncmd\nnote a\nnote b\nt.c:9: error: boom\nnote c\n[2/2] y\nFAILED: u.o\n"
    assert pfb.failed_block(log) == ["FAILED: t.o", "cmd", "note a", "... (3 more lines of the block; 1 error line(s) among them follow)", "t.c:9: error: boom"]
    assert pfb.failed_block("== FAILED: ninja build/pc\nno ninja block\n") == []


# ---- m7-farmfit1: the core fallback ---------------------------------------------------------------------------------------------------

def runs_of(env):
    return [c for c in env["fake"].calls if c[0] == "run"]


@needs_zstd
def test_a_build_queued_past_the_fallback_wait_is_cancelled_and_resubmitted_once_at_8_cores(env, capsys, monkeypatch):
    env["fake"].queue_cores = ("16",)
    seen = {}
    real = pfb.Build.record_job

    def record(self):
        real(self)
        seen["all"] = (Path(self.dir) / pfb.JOBS_FILE).read_text().split()
    monkeypatch.setattr(pfb.Build, "record_job", record)
    assert env["main"]("--fallback-wait", "0") == 0
    out = capsys.readouterr().out
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0002 on big-box, -c 8 after a fallback from -c 16 \(job job0001 cancelled\), 2 programs", out, re.M), out
    run = runs_of(env)
    assert len(run) == 2
    assert [c for c in env["fake"].calls if c[0] == "cancel"] == [["cancel", "--wait", "--timeout", "60", "job0001"]]
    first, second = run
    assert first[first.index("-c") + 1] == "16" and second[second.index("-c") + 1] == "8" and second[-2] == "8"        # -c and ninja -j
    assert second[second.index("-t") + 1] == "90m" and second[second.index("-m") + 1] == first[first.index("-m") + 1]
    k1, k2 = first[first.index("--key") + 1], second[second.index("--key") + 1]
    assert k1 != k2 and k1.endswith("-a1") and k2.endswith("-a2")
    assert seen["all"] == ["job0001", "job0002"]                    # the run folder lists both ids
    assert run_dirs(env) == []


@needs_zstd
def test_a_build_that_started_before_the_fallback_wait_is_untouched(env, capsys):
    env["fake"].states = ["running", "done"]
    assert env["main"]("--fallback-wait", "0") == 0
    assert "-c 16, 2 programs" in capsys.readouterr().out
    assert len(runs_of(env)) == 1 and not [c for c in env["fake"].calls if c[0] == "cancel"]


@needs_zstd
def test_an_unconfirmed_fallback_cancel_is_an_error_and_no_resubmit(env, capsys):
    env["fake"].queue_cores = ("16",)
    env["fake"].cancel_rc = 124
    assert env["main"]("--fallback-wait", "0") == 2
    cap = capsys.readouterr()
    assert "was not confirmed" in cap.err and "no resubmit" in cap.err and "NO VERDICT: " in cap.out
    assert len(runs_of(env)) == 1


@needs_zstd
def test_no_fallback_at_8_cores_or_fewer(env, capsys):
    env["fake"].states = ["queued", "done"]
    assert env["main"]("--cpus", "8", "--fallback-wait", "0") == 0
    assert len(runs_of(env)) == 1


@needs_zstd
def test_a_fallen_back_build_keeps_the_time_limit_resubmit(env, capsys):
    env["fake"].queue_cores = ("16",)
    env["fake"].time_limit = 0

    real = env["fake"].farm

    def farm(cwd, argv):                # the first -c 8 job hits the farm's time limit
        rc = real(cwd, argv)
        if argv[0] == "run" and argv[argv.index("-c") + 1] == "8" and rc[1].decode().strip() == "job0002":
            jid = rc[1].decode().strip()
            env["fake"].jobs[jid].update(state="failed", reason="time limit (90m0s) reached", node="newfarm", c="time-limited")
        return rc
    env["fake"].farm = farm
    assert env["main"]("--fallback-wait", "0") == 0
    run = runs_of(env)
    assert len(run) == 3 and "--node" not in run[2] and run[2][run[2].index("-c") + 1] == "8"
    assert run[2][run[2].index("--key") + 1].endswith("-a3")
    assert "hit the farm's time limit (90m)" in capsys.readouterr().err         # the effective -t of the fallen-back job (m7-farmfit1fix)


def test_scale_time_and_the_constants():
    assert pfb.scale_time("45m", 16, 8) == "90m" and pfb.scale_time("100s", 16, 8) == "200s" and pfb.scale_time("1h", 16, 8) == "120m"
    assert pfb.FALLBACK_WAIT == 300.0 and pfb.FALLBACK_CPUS == 8


# ---- m7-farmfit1fix: the start race, the local-window clock, the deadline ----------------------------------------------------------------

class Clock:
    """A fake time.monotonic(): `step` seconds per farm call, `cancel` more per `farm cancel`; sleeps advance it (and are recorded)."""

    def __init__(self, monkeypatch, env, step=0.0, cancel=0.0):
        self.t, self.sleeps, self.first_run = 1000.0, [], None
        real = env["fake"].farm

        def farm(cwd, argv):
            self.t += step + (cancel if argv[0] == "cancel" else 0.0)
            if argv[0] == "run" and self.first_run is None:
                self.first_run = self.t
            return real(cwd, argv)
        env["fake"].farm = farm
        clock = self

        class FakeTime:                 # only the tools' own `time` (a global patch would also move subprocess's timeouts)
            def __getattr__(self, name):
                return getattr(time, name)

            def monotonic(self):
                return clock.t

            def sleep(self, s):
                clock.sleep(s)
        monkeypatch.setattr(pfb, "time", FakeTime())
        monkeypatch.setattr(ff, "time", FakeTime())

    def sleep(self, s):
        self.sleeps.append(s)
        self.t += s


@needs_zstd
def test_a_job_that_starts_between_the_look_and_the_cancel_is_a_lost_attempt_not_the_fallback(env, capsys):
    env["fake"].queue_cores = ("16",)
    env["fake"].start_on_cancel = True
    assert env["main"]("--fallback-wait", "0") == 0
    cap = capsys.readouterr()
    assert "job job0001 started on big-box before its cancel took effect (cancelled after the start): a lost attempt, not the fallback" in cap.err
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0002 on big-box, -c 16 \(job job0001 cancelled after its start: "
                     r"resubmitted on the original rule\), 2 programs", cap.out, re.M), cap.out
    first, second = runs_of(env)
    assert second[second.index("-c") + 1] == "16" and second[-2] == "16" and second[second.index("-t") + 1] == "45m"   # the original rule
    assert "--node" not in second and second[second.index("--key") + 1].endswith("-a2")
    assert run_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("token", [None, "a2"])
def test_a_restarted_job_keeps_the_one_resubmit(env, capsys, monkeypatch, token):
    if token:                           # m7-stgapply45: a run token that starts with the attempt text ("mml-pcb-a2...-a3") marks no other job
        real_hex = pfb.secrets.token_hex
        monkeypatch.setattr(pfb.secrets, "token_hex", lambda n=None: token + real_hex(n)[len(token):])
    env["fake"].queue_cores = ("16",)
    env["fake"].start_on_cancel = True
    real = env["fake"].farm

    def farm(cwd, argv):                # the resubmitted job hits the time limit once: it still gets attempt 3
        rc = real(cwd, argv)
        if argv[0] == "run" and argv[argv.index("--key") + 1].endswith("-a2"):   # the attempt suffix only: the random token may hold "-a2"
            env["fake"].jobs[rc[1].decode().strip()].update(state="failed", reason="time limit (45m0s) reached", node="newfarm", c="time-limited")
        return rc
    env["fake"].farm = farm
    assert env["main"]("--fallback-wait", "0") == 0
    run = runs_of(env)
    assert len(run) == 3 and "--node" not in run[2] and run[2][run[2].index("--key") + 1].endswith("-a3")


@needs_zstd
def test_the_local_window_clock_starts_at_the_first_submit_through_the_fallback(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: 0)
    env["fake"].queue_cores = ("16", "8")                            # all work queued: the 16-core job and its 8-core fallback
    clock = Clock(monkeypatch, env, step=60.0)
    seen = {}
    real = ff.wait_queued

    def wait_queued(*a, **k):
        try:
            return real(*a, **k)
        except ff.FarmFull:
            seen["full"] = clock.t
            raise
    monkeypatch.setattr(ff, "wait_queued", wait_queued)
    assert env["main"]("--local-in-window") == 0
    assert "pc-farm-build: LOCAL PASS (window + farm wait 0.5h)" in capsys.readouterr().out
    assert len(runs_of(env)) == 2                                   # the fallback ran first
    waited = seen["full"] - clock.first_run
    assert ff.FARM_WAIT <= waited < ff.FARM_WAIT + 3 * 60, waited   # the same time as before farmfit1: the fallback's 300 s not added


@needs_zstd
def test_no_fallback_when_the_deadline_leaves_less_than_its_cost(env, capsys, monkeypatch):
    monkeypatch.delenv("PC_FARM_BUILD_FAST")
    env["fake"].queue_cores = ("16",)
    clock = Clock(monkeypatch, env)
    env["main"]("--fallback-wait", "3000", "--deadline", str(pfb.FALLBACK_COST + 50))
    err = capsys.readouterr().err
    assert "core fallback: none (--deadline leaves" in err
    assert len(runs_of(env)) == 1
    fb = [s for s in clock.sleeps if s > 0]
    assert sum(fb) <= 50 + 1e-6, clock.sleeps                       # the polls stopped at the deadline less the move's cost, never past it


@needs_zstd
def test_a_cancel_that_crosses_the_deadline_submits_nothing(env, capsys, monkeypatch):
    env["fake"].queue_cores = ("16",)
    Clock(monkeypatch, env, cancel=pfb.FALLBACK_COST)
    assert env["main"]("--fallback-wait", "0", "--deadline", str(pfb.FALLBACK_COST + 50)) == 2
    cap = capsys.readouterr()
    assert "deadline: the cancel of job job0001 left" in cap.err and "no resubmit" in cap.err and "NO VERDICT: " in cap.out
    assert len(runs_of(env)) == 1


@needs_zstd
@pytest.mark.parametrize("start_race", [True, False], ids=["start-race", "time-limit"])
def test_a_queued_replacement_stays_on_the_farm_after_a_start(env, capsys, monkeypatch, start_race):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_CLOCK", str(ff.FARM_WAIT))
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built locally after a confirmed start"))
    fake = env["fake"]
    fake.queue_cores = ("16",) if start_race else ()
    fake.start_on_cancel = start_race
    fake.time_limit = 0 if start_race else 1
    clock = Clock(monkeypatch, env)
    farm = fake.farm

    def farm_with_queued_replacement(cwd, argv):
        reply = farm(cwd, argv)
        if argv[0] == "run" and len(fake.jobs) == 2:
            fake.queue_cores = ("16",)
        if argv[0] == "wait" and argv[1] == "job0002":
            assert fake.jobs["job0002"]["state"] == "queued"
            clock.t = clock.first_run + ff.FARM_WAIT + 1
            fake.queue_cores = ()
        return reply

    fake.farm = farm_with_queued_replacement
    assert env["main"]("--local-in-window", "--fallback-wait", "0") == 0
    assert len(runs_of(env)) == 2 and clock.t > clock.first_run + ff.FARM_WAIT
    assert "pc-farm-build: PASS" in capsys.readouterr().out


@needs_zstd
def test_output_cleanup_can_exhaust_the_replacement_budget(env, capsys, monkeypatch):
    env["fake"].queue_cores = ("16",)
    clock = Clock(monkeypatch, env)
    mark = pfb.Build.mark_resubmit

    def slow_output_cleanup(build, why):
        key = mark(build, why)
        clock.t += pfb.FALLBACK_RUN_MIN
        return key

    monkeypatch.setattr(pfb.Build, "mark_resubmit", slow_output_cleanup)
    assert env["main"]("--fallback-wait", "0", "--deadline", str(pfb.FALLBACK_COST + 50)) == 2
    assert len(runs_of(env)) == 1 and run_dirs(env) == []
    assert "before replacement submit, 150 s left" in capsys.readouterr().err


def test_the_fallback_cost_constants():
    assert pfb.FALLBACK_COST == pfb.CANCEL_SECS + pfb.FALLBACK_RUN_MIN and pfb.FALLBACK_RUN_MIN >= 650


# --- m7-tiptest1: the node chris-box (`--where any`, its own copy of the farm folder) and NO VERDICT -------------------------------------------

def node_dirs(env):
    return sorted(p.name for p in env["node_runs"].iterdir()) if env["node_runs"].exists() else []


@needs_zstd
def test_where_any_runs_on_the_node_and_reads_its_outputs_there(env, capsys):
    env["fake"].on_node = 1
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert env["fake"].wheres == ["any"]
    assert "copied the run folder to chris-box" in cap.err
    assert re.search(r"^pc-farm-build: PASS \(.*job job0001 on chris-box, ", cap.out, re.M)
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == "#!/bin/sh\necho build/pc/pc_selftest\n"
    assert run_dirs(env) == [] and node_dirs(env) == []           # both copies of the run folder are gone


@needs_zstd
def test_where_any_on_a_lab_machine_reads_the_nfs_copy_and_removes_both(env, capsys):
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert env["fake"].wheres == ["any"] and "on big-box" in cap.out
    assert run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_an_unusable_node_goes_on_with_nfs(env, capsys):
    env["conf"].write_text(json.dumps({"id": "chris-box", "home_mode": "local", "data_root": "/x"}))      # no home_root
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert env["fake"].wheres == ["nfs"] and "the node chris-box is not used for this run" in cap.err
    assert node_dirs(env) == []


@needs_zstd
def test_a_node_without_data_root_is_still_used(env, capsys):
    """m7-farmnode1: the build job reads nothing from /farm/data, so probe_node(need_data=False) needs only home_root."""
    conf = json.loads(env["conf"].read_text())
    del conf["data_root"]
    env["conf"].write_text(json.dumps(conf))
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert env["fake"].wheres == ["any"] and "is not used for this run" not in cap.err
    assert run_dirs(env) == [] and node_dirs(env) == []


def test_where_local_with_an_unusable_node_is_no_verdict(env, capsys):
    env["conf"].write_text("not json")
    assert env["main"]("--where", "local") == 2
    cap = capsys.readouterr()
    assert env["fake"].wheres == [] and re.search(r"^pc-farm-build: NO VERDICT: --where local: ", cap.out, re.M)
    assert run_dirs(env) == []


NODE_MKDIR = r"^mkdir -p -- \S+ && cd -- \S+ && \[ ! -e pcb-"       # stage_node()'s creation of the node's copy
NODE_UPLOAD = r"&& cat > src\.tar\.zst\.part "                   # an upload of the pack (to the node when it is in fake.node_drop)


def assert_node_fell_back_to_nfs(env, cap, why):
    """m7-farmnode2fix: the node's partial copy was confirmed removed BEFORE the one submit (--where nfs), and the share's copy PASSes."""
    assert env["fake"].wheres == ["nfs"] and env["fake"].node_submit_dirs == [[]]
    assert f"the node chris-box is not used for this run ({why}" in cap.err and "its partial copy is confirmed removed" in cap.err
    assert re.search(r"^pc-farm-build: PASS \(", cap.out, re.M)
    assert run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_a_failed_copy_to_the_node_goes_on_with_nfs_and_removes_the_partial_copy(env, capsys):
    nr = re.escape(str(env["node_runs"]))
    env["fake"].rewrites.append((rf"^cd -- {nr}/(\S+) && cat > src\.tar\.zst\.part .*$", "false"))     # the node's copy of the pack only
    assert env["main"]("--where", "any") == 0
    assert_node_fell_back_to_nfs(env, capsys.readouterr(), "cannot copy src.tar.zst to chris-box")


@needs_zstd
def test_a_lost_mkdir_reply_on_the_node_is_removed_then_goes_on_with_nfs(env, capsys):
    """The node's creation ran but its reply was lost (the ssh is back for the cleanup): the folder it made is removed before the submit."""
    env["fake"].node_drop = [(NODE_MKDIR, True, False)]
    assert env["main"]("--where", "any") == 0
    assert_node_fell_back_to_nfs(env, capsys.readouterr(), "cannot make ")


@needs_zstd
@pytest.mark.parametrize("case", ["upload, ssh gone", "lost mkdir reply, rm fails"])
def test_a_node_failure_whose_cleanup_is_not_confirmed_is_exit_2_with_no_submit(env, capsys, case):
    """m7-farmnode1 r2's guarantee: a node path the fallback cannot confirm removed is no verdict, and nothing is submitted (not even
    --where nfs); the node's copy is kept and reported (cleanup() tried it again), the share's copy is still removed."""
    if case == "upload, ssh gone":
        env["fake"].node_drop = [(NODE_UPLOAD, False, True)]
    else:
        nr = re.escape(str(env["node_runs"]))
        env["fake"].node_drop = [(NODE_MKDIR, True, False)]
        env["fake"].rewrites.append((rf"rm -rf -- '?{nr}/pcb-[^ ;']*'?;", "true;"))          # remove_node_run()'s rm does nothing
    assert env["main"]("--where", "any") == 2
    cap = capsys.readouterr()
    assert "its partial run folder is not confirmed cleaned" in cap.err and "not going on with --where nfs" in cap.err
    assert "going on with --where nfs (the lab machines)" not in cap.err
    assert re.search(r"^pc-farm-build: NO VERDICT: cleanup: .*the node's run folder chris-box:\S+ not confirmed removed", cap.out, re.M)
    assert "PASS" not in cap.out
    assert env["fake"].wheres == [] and env["fake"].node_submit_dirs == []
    assert run_dirs(env) == []
    assert len([n for n in node_dirs(env) if n.startswith("pcb-")]) == 1


@needs_zstd
def test_ctrl_c_during_the_nodes_fallback_cleanup_cancels_with_no_submit(env, capsys, monkeypatch):
    env["fake"].node_drop = [(NODE_UPLOAD, False, False)]
    real, calls = pfb.Build.remove_node_run, []

    def remove_node_run(self):
        calls.append(self.where)
        if len(calls) == 1:                         # the signal arrives as drop_node() starts the node's cleanup
            raise ff.Cancelled()
        return real(self)
    monkeypatch.setattr(pfb.Build, "remove_node_run", remove_node_run)
    assert env["main"]("--where", "any") == 130
    cap = capsys.readouterr()
    assert len(calls) == 2                          # cleanup() removed the node's copy after the signal
    assert "going on with --where nfs" not in cap.err
    assert env["fake"].wheres == [] and run_dirs(env) == [] and node_dirs(env) == []


NODE_REMOVE = r"^\[ ! -L \S+ \] \|\| exit 3; if \[ -e "          # remove_node_run()'s removal of the node's copy
SHARE_REMOVE = "dir=$r lock=$l"                                  # remove_run()'s removal of the share's folder


def receipts(env):
    return sorted((env["tree"].parent / "cache/mml-pc-farm-cleanup").glob("*/pcb-*"))


def fail_share_removals(monkeypatch, n):
    """remove_run()'s next n removals of the share's folder time out (nothing removed)."""
    run, left = FakeRemote.run, [n]

    def remote(self, cmd, stdin_path=None, timeout=120):
        if SHARE_REMOVE in cmd and not self.node and left[0]:
            left[0] -= 1
            return -1, b"", f"ssh timed out after {timeout} s"
        return run(self, cmd, stdin_path, timeout)
    monkeypatch.setattr(FakeRemote, "run", remote)


@needs_zstd
@pytest.mark.parametrize("node_fails", [0, 1, 2])
def test_a_failed_share_cleanup_is_retried_and_the_nodes_copy_is_not_left_without_a_receipt(env, capsys, monkeypatch, node_fails):
    """m7-farmclean2: the share's removal fails after a PASS on the node. The node's copy is still removed when no job can use it (BASE
    kept it, with no receipt); a node removal that fails too goes into the same receipt. A later run (--where nfs) removes what is left;
    a part that goes is dropped from the receipt (node_fails 2: the second run removes the share's folder, the node's stays pending)."""
    env["fake"].on_node = 1
    fail_share_removals(monkeypatch, 1)
    env["fake"].node_drop = [(NODE_REMOVE, False, False)] * node_fails
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: PASS" in cap.out and "warning: cleanup:" in cap.err
    name, = [n for n in run_dirs(env) if pfb.RUN_RE.fullmatch(n)]
    assert node_dirs(env) == ([name] if node_fails else [])
    receipt, = receipts(env)
    lines = receipt.read_text().splitlines()
    assert len(lines) == (3 if node_fails else 1) and re.fullmatch(r"[0-9a-f]{32}", lines[0])
    if node_fails:
        assert lines[1:] == ["share", f"node\tnodefake\tchris-box\t{env['node_runs']}/{name}"]
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert run_dirs(env) == []
    if node_fails == 2:
        assert f"warning: pending deletion {name}: the node's run folder chris-box:" in err
        assert node_dirs(env) == [name] and receipt.read_text().splitlines() == [lines[0], lines[2]]     # only the node's part is left
        assert env["main"]() == 0
        err = capsys.readouterr().err
    assert f"confirmed pending deletion of {name}" in err
    assert node_dirs(env) == [] and receipts(env) == []


@needs_zstd
def test_a_failed_node_cleanup_records_a_receipt_that_a_later_run_completes(env, capsys):
    """m7-farmclean2: the share's copy goes, the node's does not (its ssh drops on the removal): BASE left the node's folder with no
    receipt; now the receipt names only the node's part, and a later --where nfs run removes it over the node's own ssh."""
    env["fake"].on_node = 1
    env["fake"].node_drop = [(NODE_REMOVE, False, False)]
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: PASS" in cap.out and re.search(r"warning: cleanup: the node's run folder chris-box:\S+ not confirmed removed", cap.err)
    assert run_dirs(env) == []
    name, = node_dirs(env)
    receipt, = receipts(env)
    assert receipt.name == name and receipt.read_text().splitlines()[1:] == [f"node\tnodefake\tchris-box\t{env['node_runs']}/{name}"]
    assert env["main"]() == 0
    assert f"confirmed pending deletion of {name}" in capsys.readouterr().err
    assert node_dirs(env) == [] and receipts(env) == [] and run_dirs(env) == []


@needs_zstd
def test_an_unresolved_node_fallback_records_a_receipt_for_its_copy(env, capsys):
    """m7-farmclean2 with farmnode2's guarantee kept: the node's ssh is gone after an upload (exit 2, nothing submitted, the node's copy
    unresolved); the receipt names the node's copy, and a later run once the node is back removes it."""
    env["fake"].node_drop = [(NODE_UPLOAD, False, True)]
    assert env["main"]("--where", "any") == 2
    cap = capsys.readouterr()
    assert "not going on with --where nfs" in cap.err and env["fake"].wheres == [] and env["fake"].node_submit_dirs == []
    name, = node_dirs(env)
    receipt, = receipts(env)
    assert receipt.read_text().splitlines()[1:] == [f"node\tnodefake\tchris-box\t{env['node_runs']}/{name}"]
    assert env["main"]() == 0                                        # still down: a warning, the receipt stays
    assert f"warning: pending deletion {name}: the node's run folder chris-box:" in capsys.readouterr().err
    assert node_dirs(env) == [name] and receipts(env) == [receipt]
    env["fake"].node_down = False
    assert env["main"]() == 0
    assert f"confirmed pending deletion of {name}" in capsys.readouterr().err
    assert node_dirs(env) == [] and receipts(env) == []


@needs_zstd
def test_a_job_not_confirmed_stopped_keeps_both_copies_with_no_receipt(env, capsys):
    """The retry does not look at jobs, so a copy a job may still use gets no receipt (expire_stale()/expire_node() settle it)."""
    env["fake"].on_node, env["fake"].queue_cores, env["fake"].cancel_rc = 1, ("16",), 124
    assert env["main"]("--where", "any", "--fallback-wait", "0") == 2
    cap = capsys.readouterr()
    assert "job not confirmed cancelled" in cap.out + cap.err and "the node's run folder kept" in cap.out + cap.err
    assert len(node_dirs(env)) == 1 and receipts(env) == []


@needs_zstd
@pytest.mark.parametrize("where", ["nfs", "any"])
def test_a_confirmed_cleanup_records_no_receipt(env, capsys, where):
    env["fake"].on_node = 1
    assert env["main"]("--where", where) == 0
    assert "warning: cleanup:" not in capsys.readouterr().err
    assert run_dirs(env) == [] and node_dirs(env) == [] and receipts(env) == []
    assert not (env["tree"].parent / "cache/mml-pc-farm-cleanup").exists()


@pytest.mark.parametrize("line", ["node\tnodefake\tchris-box\t{node}/pcb-000000000000-0000000000000000",
                                  "node\tnodefake\tchris-box\t{node}/../{name}", "node\tno de\tchris-box\t{node}/{name}", "share\tx"])
def test_a_receipt_with_a_bad_node_line_deletes_nothing(env, capsys, line):
    """A receipt's node path must be a plain absolute path ending in the receipt's own run name; anything else is a warning, kept."""
    name = "pcb-0123456789ab-0123456789abcdef"
    victim = env["node_runs"] / "pcb-000000000000-0000000000000000"
    for d in (victim, env["node_runs"] / name):
        d.mkdir(parents=True)
    pending = env["tree"].parent / "cache/mml-pc-farm-cleanup/x"
    pending.mkdir(parents=True)
    b = pfb.Build(SimpleNamespace(runs_dir=str(env["runs"]), tag="", remote="r", cpus=16, time="45m", where="nfs", node_host="nodefake"),
                  ff.Remote([], "fake", SimpleNamespace(num=None), None), env["tree"])
    b.pending = pending
    (pending / name).write_text("0" * 32 + "\n" + line.format(node=env["node_runs"], name=name) + "\n")
    b.retry_deletions()
    assert "warning: pending deletion" in capsys.readouterr().err
    assert victim.is_dir() and (env["node_runs"] / name).is_dir() and (pending / name).exists()


@needs_zstd
def test_a_lost_job_on_the_node_clears_its_outputs_there_before_the_resubmit(env, capsys):
    env["fake"].on_node, env["fake"].lose_jobs = 1, 1
    nd = None

    orig = env["fake"].farm

    def farm(cwd, argv):
        nonlocal nd
        if argv[0] == "run" and len(env["fake"].jobs) == 1:           # the resubmit: the node's copy holds no job output any more
            nd = env["node_runs"] / Path(cwd).name
            assert not (nd / "tree").exists() and not (nd / "status").exists() and (nd / "job.sh").is_file()
        return orig(cwd, argv)
    env["fake"].farm = farm
    assert env["main"]("--where", "any") == 0
    cap = capsys.readouterr()
    assert nd is not None and "lost on chris-box" in cap.err and "on big-box" in cap.out
    assert run_dirs(env) == [] and node_dirs(env) == []


def test_the_node_sweep_deletes_only_old_folders_whose_nfs_folder_is_gone(env, capsys):
    old_gone, old_live, young = "pcb-aaaaaaaaaaaa-1111111111111111", "pcb-bbbbbbbbbbbb-2222222222222222", "pcb-cccccccccccc-3333333333333333"
    for n in (old_gone, old_live, young):
        (env["node_runs"] / n).mkdir(parents=True)
    for n in (old_gone, old_live):
        t = time.time() - (pfb.STALE_MIN + 5) * 60
        os.utime(env["node_runs"] / n, (t, t))
    (env["runs"] / old_live).mkdir(parents=True)
    t = time.time() - 600                                              # young on the NFS side: not this test's sweep to take
    os.utime(env["runs"] / old_live, (t, t))
    env["fake"].unreachable = False
    env["fake"].rewrites.append((r"^mkdir -p -- \S+ && cd -- \S+ && exec 9>>", "exit 9; "))      # stop at the NFS creation
    assert env["main"]("--where", "any") == 2
    cap = capsys.readouterr()
    assert f"deleted a stale node run folder {env['node_runs']}/{old_gone}" in cap.err
    assert node_dirs(env) == [old_live, young]


def test_the_node_sweep_keeps_every_folder_when_the_nfs_runs_folder_cannot_be_entered(env, capsys):
    old_gone = "pcb-aaaaaaaaaaaa-1111111111111111"
    (env["node_runs"] / old_gone).mkdir(parents=True)
    t = time.time() - (pfb.STALE_MIN + 5) * 60
    os.utime(env["node_runs"] / old_gone, (t, t))
    env["fake"].unreachable = False
    env["fake"].rewrites.append((r"^cd -- \S+ 2>/dev/null \|\| exit 7; for d in", "cd -- /nonexistent-nfs-runs 2>/dev/null || exit 7; for d in"))
    env["fake"].rewrites.append((r"^mkdir -p -- \S+ && cd -- \S+ && exec 9>>", "exit 9; "))      # stop at the NFS creation
    assert env["main"]("--where", "any") == 2
    cap = capsys.readouterr()
    assert "cannot list the NFS run folders (exit 7, cannot enter " in cap.err and "1 stale node folder(s) kept" in cap.err
    assert "deleted a stale node run folder" not in cap.err and node_dirs(env) == [old_gone]


def test_a_job_queued_past_the_deadline_is_no_verdict_queued(env, capsys, monkeypatch):
    env["fake"].queue_cores, env["fake"].wait_times_out = ("8",), True
    Clock(monkeypatch, env, step=0.1)                   # the deadline runs on the farm calls, not on the machine
    assert env["main"]("--where", "any", "--cpus", "8", "--deadline", "1") == 2
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: NO VERDICT: queued \d+ s \(job job0001 never started before the 1 s deadline, --where any; it is cancelled\) "
                     r"\(nothing was built here; retry the farm\)$", cap.out, re.M), cap.out
    assert env["fake"].jobs["job0001"]["state"] == "cancelled" and run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("rewrite,why", [("echo 'ssh: connect to host chris-box: Connection refused' >&2; exit 255", "cannot be read (exit 255: ssh"),
                                         ("cd -- /nonexistent-run && { head -n1 -- status",                     # no status file
                                          "holds no usable status record")])
def test_an_unreadable_result_on_the_node_is_no_verdict(env, capsys, rewrite, why):
    env["fake"].on_node = 1
    env["fake"].rewrites.append((r"^cd -- \S+ && \{ head -n1 -- status.*$" if "{" not in rewrite else r"^cd -- \S+ && \{ head -n1 -- status", rewrite))
    assert env["main"]("--where", "any") == 2
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: NO VERDICT: job job0001 ended OK, but ", cap.out, re.M) and why in cap.out, cap.out
    assert "FAIL" not in cap.out and run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("record", ["ok", "ok 3 120 notanumber 1,2,3 4,5,6", "ok 3 120 1048576 1,2,3",
                                    "ok 3 120 \u00b2 1,2,3 4,5,6", "ok \u00b3 120 1048576 1,2,3 4,5,6", "ok 3 -120 1048576 1,2,3 4,5,6"])
def test_an_incomplete_ok_status_record_is_no_verdict(env, capsys, record):
    env["fake"].on_node = 1
    env["fake"].rewrites.append((r"^cd -- \S+ && \{ head -n1 -- status.*$", f"echo '{record}'; echo; echo {pfb.GCC_SEP}; echo 12.2.0"))
    assert env["main"]("--where", "any") == 2
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: NO VERDICT: job job0001 ended OK, but \S+ holds an incomplete `ok` status record ", cap.out, re.M), cap.out
    assert "FAIL" not in cap.out and "Traceback" not in cap.err and run_dirs(env) == [] and node_dirs(env) == []


def test_ok_record():
    assert pfb.ok_record("ok 3 120 1048576 1,2,3 4,5,6".split()) == (3, 120, 1048576)
    assert pfb.ok_record(["ok"]) is None and pfb.ok_record("ok 3 120 x 1 2".split()) is None and pfb.ok_record("fail 3 120 1 1 2".split()) is None
    # m7-orchharden1 (tiptest1fix2 review #3): a digit str.isdigit() accepts but int() refuses is no record, nor a negative number
    assert "\u00b2".isdigit() and pfb.ok_record("ok 3 120 \u00b2 1 2".split()) is None and pfb.ok_record("ok 3 -1 1 1 2".split()) is None


def test_a_recorded_build_failure_on_the_node_stays_fail(env, capsys):
    env["fake"].on_node, env["fake"].fail_jobs = 1, 1
    assert env["main"]("--where", "any") == 1
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: FAIL \(.*job job0001 on chris-box: ", cap.out, re.M), cap.out


def test_a_started_lost_attempt_then_a_replacement_queued_past_the_deadline_is_no_verdict_queued(env, capsys, monkeypatch):
    monkeypatch.setattr(pfb, "FALLBACK_RUN_MIN", 0.0)
    fake = env["fake"]
    fake.lose_jobs, fake.queue_cores, fake.wait_times_out = 1, ("8",), True
    orig = fake.farm

    def farm(cwd, argv):
        if argv[0] == "wait" and argv[1] == "job0001":
            return 0, b"", ""                          # the first attempt ends at once (lost)
        rc, out, err = orig(cwd, argv)
        if argv[0] == "status" and argv[-1] == "job0001":
            rec = json.loads(out)
            rec["started"] = 1.0                       # it had started before it was lost: the run-wide `started` is set
            out = json.dumps(rec).encode()
        return rc, out, err
    fake.farm = farm
    Clock(monkeypatch, env, step=0.1)                   # the deadline runs on the farm calls, not on the machine
    assert env["main"]("--where", "any", "--cpus", "8", "--deadline", "2") == 2
    cap = capsys.readouterr()
    assert "lost on big-box" in cap.err
    assert re.search(r"^pc-farm-build: NO VERDICT: queued \d+ s \(job job0002 never started before the 2 s deadline, --where any; it is cancelled\) ",
                     cap.out, re.M), cap.out


def test_a_running_job_past_the_deadline_is_no_verdict_but_not_queued(env, capsys, monkeypatch):
    env["fake"].states = ["running"]
    orig = env["fake"].farm
    env["fake"].farm = lambda cwd, argv: (124, b"", "") if argv[0] == "wait" else orig(cwd, argv)
    Clock(monkeypatch, env, step=0.1)                   # the deadline runs on the farm calls, not on the machine
    assert env["main"]("--deadline", "1") == 2
    cap = capsys.readouterr()
    assert "pc-farm-build: NO VERDICT: deadline: the job had not ended after 1 s" in cap.out and "queued" not in cap.out.split("NO VERDICT")[1]


def test_release_farm_builds_never_use_the_node():
    b = pfb.Build(SimpleNamespace(remote="r", runs_dir="/farm/home/chris/ftruns", cpus=8, mem="4G", time="90m", deadline=1, repo_root="/x",
                                  local_in_window=False, tag="", farm_wait=1), None, ROOT)
    assert b.where == "nfs"


def git_tree(tree, untracked=False):
    """Make `tree` a git checkout with one commit; -> HEAD."""
    git = ["git", "-C", str(tree), "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
    subprocess.run(git + ["init", "-q"], check=True)
    (tree / "a.c").write_text("1")
    (tree / ".gitignore").write_text("build/\n")      # as in the repo: build outputs (and stale sidecars) are no build inputs
    subprocess.run(git + ["add", "a.c", ".gitignore"], check=True)
    subprocess.run(git + ["commit", "-qm", "a"], check=True)
    if untracked:
        (tree / "new.c").write_text("2")
    return subprocess.run(git + ["rev-parse", "HEAD"], check=True, capture_output=True, text=True).stdout.strip()


def stale_sidecars(env, data):
    """A sidecar from an earlier build at another revision in both trees, for the very bytes the farm builds now (a source-only change),
    and one beside a program the archive brings back without a sidecar."""
    for tree in ("build/pc", "build/pc-san"):
        d = env["tree"] / tree
        d.mkdir(parents=True, exist_ok=True)
        (d / "pc_functest.rev").write_text(json.dumps({"rev": "e" * 40, "dirty": False, "sha256": hashlib.sha256(data).hexdigest()}) + "\n")
        (d / "pc_selftest.rev").write_text(json.dumps({"rev": "e" * 40, "dirty": False, "sha256": "0" * 64}) + "\n")


@needs_zstd
@pytest.mark.parametrize("untracked", [False, True])
def test_the_packed_revision_comes_back_with_both_functest_binaries(env, capsys, monkeypatch, untracked):
    """m7-farmid1fix2: the snapshot's provenance (read when it is packed) reaches the farm job as job.sh's 4th argument, the sidecars built
    there come back with the programs, and every stale local sidecar is gone after the fetch."""
    monkeypatch.delenv(build_rev.ENV, raising=False)
    head = git_tree(env["tree"], untracked)
    data = "\x7fELF pc_functest"
    env["fake"].functest = data
    stale_sidecars(env, data.encode())
    assert env["main"]() == 0
    want = head + ("+dirty" if untracked else "")
    run = [c for c in env["fake"].calls if c[0] == "run"][0]
    assert run[-5:] == ["job.sh", str(env["tree"]), "0", "16", want]
    for tree in ("build/pc", "build/pc-san"):
        assert build_rev.read(env["tree"] / tree / "pc_functest") == head[:12] + ("+dirty" if untracked else "")
        assert not (env["tree"] / tree / "pc_selftest.rev").exists()


@needs_zstd
def test_a_farm_build_without_provenance_leaves_no_stale_sidecar(env, capsys, monkeypatch):
    """No revision for the snapshot and no sidecar in the archive: the old local sidecar (identical bytes, another revision) is deleted, so
    the fetched binary reports no revision rather than the old one."""
    monkeypatch.delenv(build_rev.ENV, raising=False)
    data = "\x7fELF pc_functest"
    env["fake"].functest, env["fake"].functest_no_sidecar = data, True
    stale_sidecars(env, data.encode())
    assert env["main"]() == 0
    for tree in ("build/pc", "build/pc-san"):
        assert (env["tree"] / tree / "pc_functest").read_text() == data
        assert not (env["tree"] / tree / "pc_functest.rev").exists() and build_rev.read(env["tree"] / tree / "pc_functest") == ""


@needs_zstd
@pytest.mark.parametrize("inherited", ["f" * 40, "f" * 40 + "+dirty", "none"])
def test_the_packer_reads_git_never_an_inherited_build_rev(env, capsys, monkeypatch, inherited):
    """m7-farmid1fix3 #1: a valid MML_BUILD_REV in the packer's environment (another tree's revision) neither reaches job.sh nor the sidecars:
    the packer asks git (build_rev.git_state()); only the unpacked job's link step reads the value it passes."""
    monkeypatch.setenv(build_rev.ENV, inherited)
    head = git_tree(env["tree"])
    data = "\x7fELF pc_functest"
    env["fake"].functest = data
    assert env["main"]() == 0
    run = [c for c in env["fake"].calls if c[0] == "run"][0]
    assert run[-1] == head
    for tree in ("build/pc", "build/pc-san"):
        assert build_rev.read(env["tree"] / tree / "pc_functest") == head[:12]


def test_git_state_ignores_the_environment_and_tree_state_honours_it(tmp_path, monkeypatch):
    head = git_tree(tmp_path)
    monkeypatch.setenv(build_rev.ENV, "f" * 40 + "+dirty")
    assert build_rev.git_state(tmp_path) == (head, False)
    assert build_rev.tree_state(tmp_path) == ("f" * 40, True)


def checkout_moves(tree, how):
    """(before, after) for fake.on_pack: the checkout change made inside the pack."""
    git = ["git", "-C", str(tree), "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
    def commit():
        (tree / "a.c").write_text("B")
        subprocess.run(git + ["commit", "-qam", "b"], check=True)
    nothing = lambda: None
    return {"new-head": (commit, nothing),
            "edited": (lambda: (tree / "a.c").write_text("X"), nothing),
            "untracked": (lambda: (tree / "new.c").write_text("2"), nothing),
            # an edit that is undone before the re-read: HEAD and the clean flag agree, but the pack holds X, not HEAD's a.c
            "edited-and-restored": (lambda: (tree / "a.c").write_text("X"), lambda: (tree / "a.c").write_text("1"))}[how]


@needs_zstd
@pytest.mark.parametrize("how", ["new-head", "edited", "untracked", "edited-and-restored"])
def test_a_checkout_change_during_the_pack_sends_no_revision(env, capsys, monkeypatch, how):
    """m7-farmid1fix3 #2: the checkout changes between the provenance lookup and the end of the pack (HEAD, the clean flag, or a packed
    file that differs from HEAD for a clean claim): the job gets `none` and the fetched binaries report no revision."""
    monkeypatch.delenv(build_rev.ENV, raising=False)
    git_tree(env["tree"])
    env["fake"].on_pack = checkout_moves(env["tree"], how)
    env["fake"].functest = "\x7fELF pc_functest"
    assert env["main"]() == 0
    run = [c for c in env["fake"].calls if c[0] == "run"][0]
    assert run[-1] == "none"
    for tree in ("build/pc", "build/pc-san"):
        assert build_rev.read(env["tree"] / tree / "pc_functest") == ""


@needs_zstd
def test_a_dirty_claim_that_stays_dirty_keeps_its_revision(env, capsys, monkeypatch):
    """A tree dirty before and after the pack (same HEAD) keeps `REV+dirty`: the flag already says the files are not HEAD's."""
    monkeypatch.delenv(build_rev.ENV, raising=False)
    head = git_tree(env["tree"], untracked=True)
    env["fake"].on_pack = (lambda: (env["tree"] / "a.c").write_text("X"), lambda: None)
    assert env["main"]() == 0
    assert [c for c in env["fake"].calls if c[0] == "run"][0][-1] == head + "+dirty"


def test_the_job_passes_the_provenance_to_the_link_step_and_packs_the_sidecars():
    js = pfb.job_script()
    assert "PROV=${4:-none}" in js and "MML_BUILD_REV=$PROV" in js
    assert "-name 'pc_*.rev'" in js and "$progs $revs build/pc/syms.ld" in js


# --- m7-checkhard4 #5 (swfix m7-farmid1fix3 review P2, user ruling 2026-11-21 17:10): every packed member is checked against the claimed
# revision, gitlink trees (tools/libchdr, the patched tools/maspsx) included; anything else sends `none` -------------------------------

GIT = ["-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false", "-c", "advice.addEmbeddedRepo=false"]


def g(tree, *a):
    return subprocess.run(["git", "-C", str(tree), *GIT, *a], check=True, capture_output=True, text=True).stdout.strip()


def sub_tree(tree, patched=False):
    """git_tree() plus a gitlink tools/libchdr (one file and an ignored __pycache__) and, with `patched`, a tools/maspsx submodule whose
    worktree keeps tools/maspsx-patches/0001.patch applied (as `make maspsx-patch` leaves it); -> HEAD."""
    git_tree(tree)
    subs = {"tools/libchdr": {"chd.c": "chd 1\n", ".gitignore": "__pycache__/\n"}}
    if patched:
        subs["tools/maspsx"] = {"maspsx.py": "a = 1\n", ".gitignore": "__pycache__/\n"}
    for sub, files in subs.items():
        d = tree / sub
        d.mkdir(parents=True)
        g(d, "init", "-q")
        for n, s in files.items():
            (d / n).write_text(s)
        g(d, "add", ".")
        g(d, "commit", "-qm", "sub")
        (d / "__pycache__").mkdir()
        (d / "__pycache__/x.pyc").write_text("pyc")
        g(tree, "add", sub)
    if patched:
        (tree / "tools/maspsx-patches").mkdir()
        (tree / "tools/maspsx-patches/0001.patch").write_text(
            "--- a/maspsx.py\n+++ b/maspsx.py\n@@ -1 +1 @@\n-a = 1\n+a = 2\n")
        (tree / "tools/maspsx/maspsx.py").write_text("a = 2\n")
        g(tree, "add", "tools/maspsx-patches")
    g(tree, "commit", "-qm", "subs")
    return g(tree, "rev-parse", "HEAD")


def tar_of(tree, paths, dest):
    """make_pack's archive of `paths` (as tar -T reads them: a directory recursively, VCS files left out) at `dest`."""
    lst = dest.with_suffix(".list")
    lst.write_text("\n".join(paths) + "\n")
    with open(dest, "wb") as f:
        tar = subprocess.Popen(["tar", "-cf", "-", "--exclude-vcs", "-T", str(lst)], cwd=tree, stdout=subprocess.PIPE)
        subprocess.run([ZSTD, "-q", "-3"], stdin=tar.stdout, stdout=f, check=True)
        tar.stdout.close()
        assert tar.wait() == 0
    return dest


def tracked(tree):
    return subprocess.run(["git", "ls-files", "-z"], cwd=tree, check=True, capture_output=True).stdout.decode().split("\0")[:-1]


@needs_zstd
def test_every_member_of_a_clean_pack_matches_its_revision(tmp_path):
    tree = tmp_path / "tree"
    tree.mkdir()
    head = sub_tree(tree, patched=True)
    (tree / "build/us/ovl").mkdir(parents=True)
    (tree / "build/us/main.elf").write_text("elf")          # generated inputs (GENERATED_INPUTS): packed, no file of the revision
    (tree / "build/us/ovl/st05.bin").write_text("ovl")
    pack = tar_of(tree, tracked(tree) + ["build/us/main.elf", "build/us/ovl/st05.bin"], tmp_path / "p.tar.zst")
    assert pfb.pack_matches_head(tree, pack, ZSTD, head)


@needs_zstd
@pytest.mark.parametrize("submodule", [False, True], ids=["main-tree", "submodule"])
@pytest.mark.parametrize("case", ["checkout", "edited-crlf", "unexpected-crlf"])
def test_clean_pack_uses_checkout_conversion_from_the_pinned_tree(tmp_path, submodule, case):
    tree = tmp_path / "tree"
    tree.mkdir()
    sub_tree(tree)
    repo = tree / "tools/libchdr" if submodule else tree
    g(repo, "config", "core.autocrlf", "false")
    attrs = repo / ".gitattributes"
    attrs.write_text("converted.txt text eol=crlf\nliteral.txt -text\n")
    converted = repo / "converted.txt"
    literal = repo / "literal.txt"
    converted.write_bytes(b"original\n")
    literal.write_bytes(b"original\n")
    g(repo, "add", ".gitattributes", converted.name, literal.name)
    g(repo, "commit", "-qm", "pin attributes and sample files")
    if submodule:
        # A main-tree rule for the same path must not govern a submodule blob.
        (tree / ".gitattributes").write_text("tools/libchdr/*.txt -text\n")
        g(tree, "add", ".gitattributes", "tools/libchdr")
        g(tree, "commit", "-qm", "pin the converted submodule")
    converted.unlink()
    g(repo, "checkout-index", "--index", converted.name)
    assert converted.read_bytes() == b"original\r\n"
    before = build_rev.git_state(tree)
    head = g(tree, "rev-parse", "HEAD")
    assert before == (head, False)

    # Simulate a file edit while tar reads the tree, restored before its status check.
    if case == "edited-crlf":
        converted.write_bytes(b"original!\r\n")
    elif case == "unexpected-crlf":
        literal.write_bytes(b"original\r\n")
    pack = tar_of(tree, tracked(tree), tmp_path / "p.tar.zst")
    g(repo, "checkout-index", "--force", "--index", converted.name, literal.name)
    assert build_rev.git_state(tree) == before
    expected = case == "checkout"
    assert pfb.snapshot_prov(tree, pack, ZSTD, before) == (head if expected else "none")

    # Neither relaxing nor tightening the current checkout's rules changes the verdict.
    attrs.write_text("converted.txt -text\nliteral.txt text eol=crlf\n")
    assert pfb.pack_matches_head(tree, pack, ZSTD, head) == expected


@needs_zstd
@pytest.mark.parametrize("case", ["extra-file", "gitlink-edit", "gitlink-untracked", "gitlink-extra-tracked", "unpatched"])
def test_a_packed_member_the_revision_does_not_hold_sends_none(tmp_path, case):
    """An archive with an extra src/pc/functest/extra.c (a commit that adds a file, checked out while tar read the tree), an edited
    tools/libchdr file, an untracked (not ignored) file in it, a file of another libchdr commit, or tools/maspsx without its patch."""
    tree = tmp_path / "tree"
    tree.mkdir()
    head = sub_tree(tree, patched=True)
    paths = tracked(tree)
    if case == "extra-file":
        (tree / "src/pc/functest").mkdir(parents=True)
        (tree / "src/pc/functest/extra.c").write_text("int extra;\n")
        paths.append("src/pc/functest/extra.c")
    elif case == "gitlink-edit":
        (tree / "tools/libchdr/chd.c").write_text("chd 2\n")
    elif case == "gitlink-untracked":
        (tree / "tools/libchdr/new.c").write_text("new\n")
    elif case == "gitlink-extra-tracked":
        (tree / "tools/libchdr/later.c").write_text("later\n")
        g(tree / "tools/libchdr", "add", "later.c")
        g(tree / "tools/libchdr", "commit", "-qm", "later")
        g(tree / "tools/libchdr", "checkout", "-q", "HEAD~1")
        (tree / "tools/libchdr/later.c").write_text("later\n")
    else:
        (tree / "tools/maspsx/maspsx.py").write_text("a = 1\n")
    pack = tar_of(tree, paths, tmp_path / "p.tar.zst")
    assert not pfb.pack_matches_head(tree, pack, ZSTD, head)


@needs_zstd
@pytest.mark.parametrize("path", ["src/pc/functest/__pycache__/extra.c", "build/main.elf", "build/us/ovl/sub/x.bin",
                                  "tools/libchdr/__pycache__/x.c"])
def test_an_ignored_member_outside_the_inventory_sends_none(tmp_path, path):
    """m7-checkhard4fix #1: git ignore rules are no proof. The checkout race with a commit that force-tracks an ignored path
    (src/pc/functest/__pycache__/extra.c, ignored by the checkout's own rules): pack_list's `git ls-files` packs it while that commit is
    checked out, the original checkout's ignore rule would pass it after the switch back; only GENERATED_INPUTS and a gitlink's
    __pycache__/*.pyc are accepted, so it (or any other ignored path outside the inventory) sends `none`."""
    tree = tmp_path / "tree"
    tree.mkdir()
    head = sub_tree(tree, patched=True)
    (tree / ".gitignore").write_text("__pycache__/\nbuild/\n")
    g(tree, "add", ".gitignore")
    g(tree, "commit", "-qm", "ignore")
    head = g(tree, "rev-parse", "HEAD")
    (tree / path).parent.mkdir(parents=True, exist_ok=True)
    (tree / path).write_text("int extra;\n")
    if path.startswith("src/"):                              # the race: a later commit force-tracks it, the pack runs on that checkout
        g(tree, "add", "-f", path)
        g(tree, "commit", "-qm", "force-track")
        paths = tracked(tree)
        g(tree, "checkout", "-q", head)
        (tree / path).parent.mkdir(parents=True, exist_ok=True)
        (tree / path).write_text("int extra;\n")         # left behind as an ignored file once HEAD is back
        assert subprocess.run(["git", "-C", str(tree), "check-ignore", "-q", path]).returncode == 0
    else:
        paths = tracked(tree) + ([path] if not path.startswith("tools/") else [])
    pack = tar_of(tree, paths, tmp_path / "p.tar.zst")
    assert not pfb.pack_matches_head(tree, pack, ZSTD, head)


def test_the_inventory_names_the_generated_inputs_and_gitlink_bytecode_only():
    subs = ["tools/maspsx", "tools/decomp-permuter"]
    for n in ("build/us/main.elf", "build/us/main.ld", "build/us/logo.undefined_funcs_auto.txt", "build/us/ovl/st05.bin",
              "extract/us/disc/CDDATA", "objdiff.json", "bin/.sdl3-src.sha256", "bin/sdl3-src/a/b.c",
              "tools/maspsx/maspsx/__pycache__/__init__.cpython-314.pyc", "tools/decomp-permuter/__pycache__/import.cpython-314.pyc"):
        assert pfb.inventory_member(n, subs), n
    for n in ("src/pc/functest/__pycache__/extra.c", "src/pc/functest/__pycache__/x.pyc", "build/us/ovl/a/b", "build/main.elf",
              "tools/maspsx/__pycache__/x.c", "tools/other/__pycache__/x.pyc", "asm/us/x.s", "build/us/main.elfx"):
        assert not pfb.inventory_member(n, subs), n
    # m7-checkhard5 #1: an overlay extract only by exact membership in the claimed revision's splat inputs
    splat = frozenset({"extract/us/ovl/st05.bin"})
    assert pfb.inventory_member("extract/us/ovl/st05.bin", subs, splat)
    for n in ("extract/us/ovl/x", "extract/us/ovl/extra.c", "extract/us/ovl/st05.bin.bak", "extract/us/ovl/a/st05.bin"):
        assert not pfb.inventory_member(n, subs, splat), n


def splat_tree(tree, patched=True):
    """sub_tree() plus a minimal committed config (configure's units, one overlay st05, two splat yamls) whose splat inputs name
    extract/us/disc/ROCK_NEO.EXE and extract/us/ovl/st05.bin; extract/ is ignored and both extracts exist; -> HEAD."""
    sub_tree(tree, patched=patched)
    cfg = {"config/units.us.yaml": "units:\n  main:\n    splat: config/splat.us.main.yaml\n"
                                   "overlays:\n  compiler: gcc\n  splat: config/splat.us.ovl.{id}.yaml\n"
                                   "  output: build/{version}/ovl/{id}.bin\n  symbols_from: main\n",
           "config/overlays.us.yaml": "units:\n- id: st05\n  archives:\n  - archive: ST05.BIN\n  kind: stage\n"
                                      "  vram: '80100000'\n  size: 4\n",
           "config/splat.us.main.yaml": "options:\n  base_path: ..\n  target_path: extract/us/disc/ROCK_NEO.EXE\n",
           "config/splat.us.ovl.st05.yaml": "options:\n  base_path: ..\n  target_path: extract/us/ovl/st05.bin\n",
           ".gitignore": "extract/\nbuild/\n"}
    for n, text in cfg.items():
        (tree / n).parent.mkdir(parents=True, exist_ok=True)
        (tree / n).write_text(text)
    g(tree, "add", *cfg)
    g(tree, "commit", "-qm", "config")
    for n in ("extract/us/disc/ROCK_NEO.EXE", "extract/us/ovl/st05.bin"):
        (tree / n).parent.mkdir(parents=True, exist_ok=True)
        (tree / n).write_text("extract")
    return g(tree, "rev-parse", "HEAD")


def test_the_splat_inputs_are_read_at_the_claimed_revision(tmp_path):
    """m7-checkhard5 #1: the overlay extracts of the revision's configs, not the working tree's: an uncommitted edit naming
    extract/us/ovl/extra.c is not read; a revision without config/units.us.yaml has none."""
    tree = tmp_path / "tree"
    tree.mkdir()
    head = splat_tree(tree)
    first = g(tree, "rev-parse", "HEAD~1")                   # sub_tree()'s commit: no config yet
    (tree / "config/splat.us.ovl.st05.yaml").write_text("options:\n  base_path: ..\n  target_path: extract/us/ovl/extra.c\n")
    got = pfb.splat_inputs_at(tree, head)
    assert {"extract/us/ovl/st05.bin", "extract/us/disc/ROCK_NEO.EXE"} <= got and "extract/us/ovl/extra.c" not in got
    assert pfb.splat_inputs_at(tree, first) == frozenset()


@needs_zstd
@pytest.mark.parametrize("case", ["splat-input", "force-tracked-extra"])
def test_an_overlay_extract_counts_only_as_a_splat_input_of_the_revision(tmp_path, case, env, monkeypatch):
    """m7-checkhard5 #1: extract/us/ovl/st05.bin, one of the revision's splat inputs, packs clean; the checkout race with a commit
    that force-tracks extract/us/ovl/extra.c (a direct child of extract/us/ovl/, but no splat input) sends `none`."""
    monkeypatch.delenv(build_rev.ENV, raising=False)
    tree = env["tree"]
    head = splat_tree(tree, patched=False)
    assert build_rev.git_state(tree) == (head, False)
    paths = tracked(tree) + ["extract/us/disc/ROCK_NEO.EXE", "extract/us/ovl/st05.bin"]
    if case == "force-tracked-extra":
        (tree / "extract/us/ovl/extra.c").write_text("int extra;\n")
        g(tree, "add", "-f", "extract/us/ovl/extra.c")
        g(tree, "commit", "-qm", "force-track")
        paths = tracked(tree) + ["extract/us/disc/ROCK_NEO.EXE", "extract/us/ovl/st05.bin"]
        g(tree, "checkout", "-q", head)
        (tree / "extract/us/ovl/extra.c").write_text("int extra;\n")   # left behind, ignored, once HEAD is back
        assert subprocess.run(["git", "-C", str(tree), "check-ignore", "-q", "extract/us/ovl/extra.c"]).returncode == 0
    pack = tar_of(tree, paths, tmp_path / "p.tar.zst")
    assert pfb.pack_matches_head(tree, pack, ZSTD, head) == (case == "splat-input")
    # Exercise the same archive at the production provenance boundary, not just its membership predicate.
    def packed(root, dest, zstd):
        dest.write_bytes(pack.read_bytes())
        return len(paths), pack.stat().st_size
    monkeypatch.setattr(pfb, "make_pack", packed)
    env["fake"].functest = "\x7fELF pc_functest"
    assert env["main"]() == 0
    want = head if case == "splat-input" else "none"
    assert [c for c in env["fake"].calls if c[0] == "run"][0][-1] == want
    for build in ("build/pc", "build/pc-san"):
        assert build_rev.read(tree / build / "pc_functest") == (head[:12] if case == "splat-input" else "")


@needs_zstd
def test_a_checkout_that_adds_a_file_and_moves_back_during_the_pack_sends_none(env, capsys, monkeypatch):
    """The carried probe through the run: the checkout moves to a commit adding src/pc/functest/extra.c while tar reads it, and back
    before the re-read (same HEAD, clean): the job gets `none`."""
    monkeypatch.delenv(build_rev.ENV, raising=False)
    tree = env["tree"]
    head = git_tree(tree)
    (tree / "src/pc/functest").mkdir(parents=True)
    (tree / "src/pc/functest/extra.c").write_text("int extra;\n")
    g(tree, "add", "src/pc/functest/extra.c")
    g(tree, "commit", "-qm", "extra")
    g(tree, "checkout", "-q", head)
    env["fake"].on_pack = (lambda: g(tree, "checkout", "-q", "master" if g(tree, "branch", "--list", "master") else "main"),
                           lambda: g(tree, "checkout", "-q", head))
    env["fake"].functest = "\x7fELF pc_functest"
    assert env["main"]() == 0
    assert [c for c in env["fake"].calls if c[0] == "run"][0][-1] == "none"


# --- --win-check (m7-wincfg1): the Windows build as the farm job ---------------------------------------------------------------------

@needs_zstd
def test_win_check_submits_the_windows_job_with_the_farm_s_mingw(env, capsys):
    assert env["main"]("--win-check") == 0
    out = capsys.readouterr().out
    assert re.search(r"^pc-farm-build: PASS \(win-check: 000000000000: job job0001 on big-box, -c 16, 2 programs", out, re.M)
    run = [c for c in env["fake"].calls if c[0] == "run"]
    assert run[0][-6:] == ["job.sh", str(env["tree"]), "0", "16", "none", pfb.WIN_MINGW]


def test_the_win_job_runs_win_check_alone_and_packs_the_exes():
    sh = pfb.job_script(True)
    assert "@PIPS@" not in sh and "@FORCE_FAIL_FILE@" not in sh
    assert "MML_MINGW=$MINGW MML_WIN_REPO_ROOT=$REPO_ROOT" in sh and "tools/pc/win/win_check.sh" in sh
    assert "configure_pc.py" not in sh and "build/pc/" not in sh                  # standalone: no Linux PC build
    assert "-name 'pc_*.exe'" in sh and 'st ok "$(printf' in sh
    assert subprocess.run(["bash", "-n"], input=sh, text=True).returncode == 0
    assert pfb.job_script() != sh


def test_win_check_defaults(monkeypatch, tmp_path):
    seen = {}

    class Stop(Exception):
        pass

    def build(a, rem, root):
        seen.update(vars(a))
        raise Stop

    monkeypatch.setattr(pfb, "Build", build)
    monkeypatch.setattr(pfb, "find_zstd", lambda: "zstd")
    with pytest.raises(Stop):
        pfb.legacy_main(["--win-check", "--tag", ""], root=tmp_path)
    assert seen["where"] == "nfs" and seen["repo_root"] == "/MML1/mml" and seen["mingw"] == pfb.WIN_MINGW
    assert pfb.LOCAL_TARGETS == ["win-check"]
    with pytest.raises(Stop):
        pfb.legacy_main(["--tag", ""], root=tmp_path)
    assert seen["where"] == "any" and seen["repo_root"] == str(tmp_path) and pfb.LOCAL_TARGETS == ["pc", "pc-san"]


def test_daytime_unreachable_farm_builds_locally(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", "2026-12-01T10:00")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: 0)
    env["fake"].unreachable = True
    assert env["main"]("--local-in-window") == 0
    assert "LOCAL PASS (window + farm unreachable)" in capsys.readouterr().out
