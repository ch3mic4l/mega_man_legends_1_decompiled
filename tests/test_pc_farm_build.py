"""tools/pc/pc_farm_build.py against a fake Remote (no network, no farm, no build): the remote shell commands run with `bash -c` on this machine in a
temporary runs folder; `cd DIR && farm ...` goes to a small fake farm that "runs" a job by writing what job.sh would leave (status, build.log, the
programs' out.tar.zst and its sha256). Covered: PASS (programs unpacked, folder gone), a failed build (exit 1, the log's tail, folder gone), the forced
failure hook, a doubtful submit reply (the identical command again, the same key, one job), the local window (unreachable and forced full, inside and
outside; functest_farm's shared probe retry, --farm-wait rules and test clock; the window re-checked after the cleanup), Ctrl-C (own job cancelled,
folder gone), the pins in the job, and removals that fail or leave the path (FakeFarm.rewrites: the lock after a PASS and in reconcile() is a
cleanup error, exit 2; a stale-sweep removal is "cannot delete", never "deleted"), the stale-run sweep against a capped `farm ls -a` (a busy
run past the cap kept, an unknown folder kept and said, free ones swept, an ls error keeps all), the job id file, and the gcc line (both
compilers named; a major mismatch warns, never fails)."""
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

import pytest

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

INSIDE, OUTSIDE = "2026-11-02T05:30", "2026-11-02T06:30"
NODE_HOST = "chris@fakenode"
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
                                        # "cut" (Ctrl-C killed it at cut_at), "slow" (Ctrl-C while it still runs: proc, sleeping `sleep` s)
        self.cut_at, self.sleep, self.proc = None, 0, None
        self.rewrites = []              # (regex, replacement) applied to a shell command before bash runs it: a removal that fails or does nothing
        self.others = []                # other runs' and lanes' farm records (listed and `farm status`-able like this run's job)
        self.ls_cap = 200               # the real `ls` lists only the newest records (~200; ~2000 with -a; `--active` filters after the cut)
        self.ls_all_cap = None          # None: uncapped
        self.gcc = "13.3.0"             # what job.sh's `gcc -dumpfullversion` leaves in the run folder (None: no gcc file)
        self.job_files = []             # the run folder's job file at each `farm wait` (record_job() ran before it)
        self.node_runs = None           # the node's copy of the runs folder (the fixture sets it)
        self.node_online = True         # `farm nodes` lists chris-box (MODE local)
        self.any_lands = "big-box"      # where a `--where any` job runs
        self.force_node = None          # the machine every job's record names, whatever --where said (a farm that misplaces a job)
        self.decoy = False              # job.sh's outputs are also planted, with other programs, on the side the job did NOT use
        self.node_staged = []           # at each `farm run`: whether the node's copy of the run folder existed
        self.decoys = 0                 # how many decoys were planted

    def record(self, jid):
        return self.jobs[jid]

    def farm(self, cwd, argv):
        self.calls.append(argv)
        cmd = argv[0]
        if cmd == "run":
            key = argv[argv.index("--key") + 1]
            old = [j for j in self.jobs.values() if j["key"] == key]
            if old:
                jid = old[0]["id"]
            else:
                jid = f"job{len(self.jobs) + 1:04d}"
                job = argv[argv.index("bash"):]           # bash job.sh REPO_ROOT FORCE JOBS
                where = argv[argv.index("--where") + 1]
                node = self.force_node or {"local": "chris-box", "nfs": "big-box"}.get(where, self.any_lands)
                self.node_staged.append(bool(self.node_runs) and (self.node_runs / Path(cwd).name).is_dir())
                self.jobs[jid] = {"id": jid, "key": key, "cwd": cwd, "state": "queued", "exit": None, "node": node, "reason": None,
                                  "argv": job, "polls": 0, "submitted": time.time(), "where": where}
                self.run_job(cwd, job[3] == "1")
            if self.lose_run_reply:
                self.lose_run_reply -= 1
                return 255, b"", "ssh: connection reset\n"
            return 0, f"{jid}\n".encode(), ""
        if cmd == "status":
            j = self.jobs[argv[-1]]
            if j["state"] in ("queued", "running", "done") and j["state"] != "cancelled":
                j["state"] = self.states[min(j["polls"], len(self.states) - 1)]
                j["polls"] += 1
                if j["state"] in ("done", "failed"):
                    j["exit"] = 0 if j.get("ok") else 1
                    j["state"] = "done" if j.get("ok") else "failed"
            return 0, json.dumps({k: v for k, v in j.items() if k != "polls"}).encode(), ""
        if cmd == "wait":
            f = Path(cwd) / pfb.JOB_FILE
            self.job_files.append(f.read_text() if f.exists() else None)
            if self.cancel_on_wait:
                raise ff.Cancelled()
            return 0, b"", ""
        if cmd == "ls":
            recs = sorted(self.listable(), key=lambda r: r.get("submitted", 0))
            cap = self.ls_all_cap if "-a" in argv else self.ls_cap
            if cap is not None:
                recs = recs[len(recs) - cap:] if cap else []
            if "--active" in argv:
                recs = [r for r in recs if r["state"] in ("queued", "running")]
            return 0, json.dumps(recs).encode(), ""
        if cmd == "nodes":
            lines = ["NODE            CPU                AVX2  DATA  MODE   USERS      ORDER        FREE CPU   FREE MEM   RUNNING",
                     "big-box         Ryzen 9 7950X3D    yes   ro    nfs    all        first        16/16      6.0G/6.0G  0 job(s)"]
            if self.node_online:
                lines.append("chris-box       AMD Ryzen 9 3900X  yes   ro    local  chris      first        22/22      58G/58G    0 job(s)")
            return 0, ("\n".join(lines) + "\n").encode(), ""
        if cmd == "cancel":
            j = self.jobs[argv[-1]]
            j["state"] = "cancelled"
            return 0, b"", ""
        return 2, b"", f"fake farm: unknown {argv}\n"

    def listable(self):
        return [{k: v for k, v in j.items() if k != "polls"} for j in [*self.jobs.values(), *self.others]]

    def lookup(self, jid):
        """`farm status ID --json` of another job (the sweep's statuses() loop): its record, or null once the farm forgot it."""
        self.calls.append(["status", jid, "--json"])
        return ([r for r in self.listable() if r["id"] == jid] or [None])[0]

    def side_dir(self, cwd, node):
        """The run folder as it is on the machine's side: the node's copy for chris-box, the share for the lab machines."""
        return self.node_runs / Path(cwd).name if node == "chris-box" else Path(cwd)

    def run_job(self, cwd, force_fail):
        """What job.sh leaves in the run folder, on the side of the machine the job ran on (nothing when that copy has no run folder: the
        job fails). With `decoy`, other programs with a matching sha256 and an ok status are planted on the other side."""
        j = [j for j in self.jobs.values() if j["cwd"] == cwd][-1]
        d = self.side_dir(cwd, j["node"])
        if not d.is_dir():
            j["ok"] = False
            return
        if self.decoy:
            other = self.side_dir(cwd, "big-box" if j["node"] == "chris-box" else "chris-box")
            if other.is_dir():
                self.write_outputs(other, "DECOY", "== decoy log\n")
                self.decoys += 1
        self.write_job(d, j, force_fail)

    def write_outputs(self, d, tag, log):
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode="w") as t:
            for name in ("build/pc/pc_selftest", "build/pc-san/pc_selftest"):
                data = f"#!/bin/sh\necho {name}{tag}\n".encode()
                ti = tarfile.TarInfo(name)
                ti.size, ti.mode = len(data), 0o755
                t.addfile(ti, io.BytesIO(data))
        blob = subprocess.run([ZSTD, "-q", "-c"], input=buf.getvalue(), capture_output=True, check=True).stdout
        (d / "out.tar.zst").write_bytes(blob)
        (d / "out.sha256").write_text(f"{hashlib.sha256(blob).hexdigest()}  out.tar.zst\n")
        (d / "build.log").write_text(log)
        (d / "status").write_text("ok 2 300 3221225472 100,900,60 200,1900,90\n")

    def write_job(self, d, j, force_fail):
        tag = " on chris-box" if j["node"] == "chris-box" else ""
        if self.gcc:
            (d / "gcc").write_text(self.gcc + "\n")
        if force_fail:
            log = "".join(f"compile line {i}{tag}\n" for i in range(100)) + 'selftest.c:1: error: #error "PC_FARM_BUILD_FORCE_FAIL=1"\n== FAILED: ninja build/pc\n'
            (d / "build.log").write_text(log)
            (d / "status").write_text("fail ninja build/pc\n")
            j["ok"] = False
            return
        self.write_outputs(d, tag, "== ok\n")
        j["ok"] = True


class FakeRemote(ff.Remote):
    """ff.Remote with `run` replaced: `cd DIR && farm ARGS` goes to the fake farm, the rest runs with bash here. `node`: the node's own ssh
    (never a farm command; its own `node_down`, `node_drop`, `node_mkdir` and `node_rewrites`)."""

    def __init__(self, fake, sig=None, node=False):
        super().__init__([], "fake", sig, lambda m: None)
        self.fake, self.node = fake, node
        self.cmds = []

    def run(self, cmd, stdin_path=None, timeout=120):
        self.cmds.append(cmd)
        if self.node:
            assert not re.match(r"^cd \S+ && (for j in .*)?farm ", cmd), f"a farm command over the node's ssh: {cmd}"
            for i, (pat, down_after) in enumerate(self.fake.node_drop):
                if re.search(pat, cmd):          # the node's ssh drops on this command (once; it never ran there), and stays down if asked
                    del self.fake.node_drop[i]
                    self.fake.node_down = self.fake.node_down or down_after
                    return 255, b"", "client_loop: send disconnect: Broken pipe"
            if self.fake.node_down:
                return 255, b"", "ssh: connect to host 192.168.0.108 port 22: No route to host"
            return self.bash(cmd, stdin_path, self.fake.node_mkdir, self.fake.node_rewrites, self.fake.node_runs)
        if cmd == "true" and self.fake.probes:
            return self.fake.probes.pop(0)
        if self.fake.unreachable:
            return 255, b"", "ssh: connect to host chris port 22: No route to host"
        m = re.match(r"^cd (\S+) && for j in (.*?); do printf '%s ' \"\$j\"; farm status \"\$j\" --json \|\| exit; echo; done$", cmd)
        if m:                           # functest_farm's statuses(): one ssh, `ID json` per id
            return 0, "".join(f"{j} {json.dumps(self.fake.lookup(j))}\n" for j in shlex.split(m.group(2))).encode(), ""
        m = re.match(r"^cd (\S+) && farm (.*)$", cmd)
        if m:
            return self.fake.farm(shlex.split(m.group(1))[0], shlex.split(m.group(2)))
        return self.bash(cmd, stdin_path, self.fake.mkdir, self.fake.rewrites, self.fake.runs)

    def bash(self, cmd, stdin_path, mkdir, rewrites, runs):
        mk = mkdir if cmd.startswith("mkdir -p -- ") and " && echo made >&9" in cmd else None   # the creation, not reconcile()
        if mk == "cancel-first":
            raise ff.Cancelled()
        if mk == "cut":                 # Ctrl-C killed the creation's shell at fake.cut_at: what ran before it stays done
            subprocess.run(["bash", "-c", cmd[:cmd.index(self.fake.cut_at)]], capture_output=True)
            raise ff.Cancelled()
        if mk == "slow":                # Ctrl-C while the creation still runs there (it sleeps fake.sleep s after recording its nonce)
            i = cmd.index(" && mkdir -- ")
            self.fake.proc = subprocess.Popen(["bash", "-c", f"{cmd[:i]} && sleep {self.fake.sleep}{cmd[i:]}"], start_new_session=True,
                                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            end = time.monotonic() + 10
            while not any(p.stat().st_size for p in runs.glob(".pcb-*.lock")) and time.monotonic() < end:
                time.sleep(0.02)
            raise ff.Cancelled()
        for pat, rep in rewrites:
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
    fake.node_runs = (tmp_path / "nodehome/chris/ftruns").resolve()
    fake.node_down, fake.node_mkdir, fake.node_rewrites, fake.node_drop = False, None, [], []
    node_cfg = tmp_path / "node.json"
    made = {}

    def remote(ssh, host, sig, log):
        if host == NODE_HOST:
            made["node"] = FakeRemote(fake, sig, node=True)
            return made["node"]
        made["rem"] = FakeRemote(fake, sig)
        return made["rem"]

    def node_ok(**cfg):
        """The node's config: usable (home_root, no data_root needed) unless `cfg` overrides its keys (None drops one)."""
        c = {"id": "chris-box", "home_mode": "local", "home_root": str((tmp_path / "nodehome").resolve()), **cfg}
        node_cfg.write_text(json.dumps({k: v for k, v in c.items() if v is not None}))

    def pack(root, dest, zstd):
        dest.write_bytes(b"pack")
        return 1, 4

    monkeypatch.setattr(ff, "Remote", remote)
    monkeypatch.setattr(pfb, "make_pack", pack)
    monkeypatch.setattr(pfb, "local_gcc", lambda: "13.3.0")
    monkeypatch.setenv("PC_FARM_BUILD_FAST", "1")
    for v in ("PC_FARM_BUILD_FORCE_FAIL", "PC_FARM_BUILD_TEST_FORCE_FULL", "PC_FARM_BUILD_TEST_CLOCK", "LOCAL_WINDOW_NOW"):
        monkeypatch.delenv(v, raising=False)

    def main(*extra):
        return pfb.main(["--runs-dir", str(runs), "--tag", "", "--repo-root", str(tree), "--node-host", NODE_HOST, "--node-config", str(node_cfg),
                         "--node-runs-dir", str(fake.node_runs), *extra], root=tree)

    return {"tree": tree, "runs": runs, "fake": fake, "main": main, "made": made, "node_ok": node_ok, "node_runs": fake.node_runs}


def run_dirs(env):
    return sorted(p.name for p in env["runs"].iterdir()) if env["runs"].exists() else []


@needs_zstd
def test_pass_fetches_the_programs_and_deletes_the_folder(env, capsys):
    assert env["main"]() == 0
    out = capsys.readouterr().out
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0001 on big-box, 2 programs, build 300 s wall, peak 3072 MB, fetched", out, re.M)
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == "#!/bin/sh\necho build/pc/pc_selftest\n"
    assert (env["tree"] / "build/pc-san/pc_selftest").stat().st_mode & 0o111
    assert run_dirs(env) == []
    run = [c for c in env["fake"].calls if c[0] == "run"]
    assert len(run) == 1
    assert run[0][:3] == ["run", "-d", "--key"] and run[0][3].startswith("mml-pcb-")
    for opt, val in (("-c", "16"), ("-m", "4G"), ("-t", "45m"), ("--where", "nfs")):
        assert run[0][run[0].index(opt) + 1] == val
    assert run[0][-4:] == ["job.sh", str(env["tree"]), "0", "16"]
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
    assert [c for c in env["fake"].calls if c[0] == "run"][0][-2] == "1"


@needs_zstd
def test_a_lost_submit_reply_sends_the_same_key_again(env, capsys):
    env["fake"].lose_run_reply = 2
    assert env["main"]() == 0
    keys = [c[c.index("--key") + 1] for c in env["fake"].calls if c[0] == "run"]
    assert len(keys) == 3 and len(set(keys)) == 1
    assert len(env["fake"].jobs) == 1
    assert run_dirs(env) == []


def test_unreachable_outside_the_window_never_builds_here(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here outside the window"))
    env["fake"].unreachable = True
    assert env["main"]("--local-in-window") == 2
    cap = capsys.readouterr()
    assert "pc-farm-build: no verdict (nothing was built here; retry the farm)" in cap.out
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
    assert "pc-farm-build: no verdict" in cap.out and env["made"]["rem"].cmds.count("true") == 1


@pytest.mark.parametrize("extra, msg", [
    (("--farm-wait", "9000"), "--farm-wait needs --local-in-window"),
    (("--local-in-window", "--farm-wait", "60"), "--farm-wait must be at least 7200 s"),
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
    env["fake"].states = ["queued"]
    assert env["main"]("--local-in-window") == 1
    assert "pc-farm-build: LOCAL FAIL (window + farm wait 2.0h (forced: PC_FARM_BUILD_TEST_FORCE_FULL=1))" in capsys.readouterr().out
    assert env["fake"].jobs["job0001"]["state"] == "cancelled"
    assert ["cancel", "--wait", "--timeout", "60", "job0001"] in env["fake"].calls
    assert run_dirs(env) == []


@needs_zstd
def test_forced_full_outside_the_window_stays_on_the_farm(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_FORCE_FULL", "1")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here outside the window"))
    assert env["main"]("--local-in-window") == 0
    cap = capsys.readouterr()
    assert "pc-farm-build: PASS" in cap.out
    assert cap.err.count("but outside the local window") == 1 and "staying on the farm" in cap.err
    assert run_dirs(env) == []


@needs_zstd
def test_ctrl_c_cancels_only_its_own_job_and_deletes_the_folder(env, capsys):
    other = {"id": "other001", "key": "nesgf-x-a1", "cwd": "/farm/home/chris/nesgf-r1", "state": "running", "exit": None}
    env["fake"].jobs["other001"] = other
    env["fake"].cancel_on_wait = True
    assert env["main"]() == 130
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
    assert "pc-farm-build: no verdict" in cap.out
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


def test_ctrl_c_while_the_creation_still_runs_waits_for_it(env, capsys):
    env["fake"].mkdir, env["fake"].sleep = "slow", 2
    try:
        assert env["main"]() == 130
        assert env["fake"].proc.wait(timeout=10) == 0                  # it finished its folder before the cleanup looked
    finally:
        if env["fake"].proc.poll() is None:
            os.killpg(env["fake"].proc.pid, signal.SIGKILL)
    assert "the mkdir reply was lost, but the run folder was made: deleted" in capsys.readouterr().err
    assert run_dirs(env) == []


def test_a_creation_that_outlasts_the_lock_wait_is_a_cleanup_error(env, capsys, monkeypatch):
    monkeypatch.setattr(pfb.Build, "LOCK_WAIT", 1)
    env["fake"].mkdir, env["fake"].sleep = "slow", 60
    try:
        assert env["main"]() != 0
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
def test_a_lock_that_will_not_go_after_a_pass_is_a_cleanup_error(env, capsys, rm):
    env["fake"].rewrites = [(LOCK_RM, rm)]
    assert env["main"]() == 2
    cap = capsys.readouterr()
    assert "PASS" not in cap.out and "pc-farm-build: no verdict" in cap.out
    assert re.search(r"lock \S+\.pcb-\S+\.lock still exists after rm -f", cap.err)
    assert [n for n in run_dirs(env) if n.endswith(".lock")] and not [n for n in run_dirs(env) if n.startswith("pcb-")]


@pytest.mark.parametrize("rm", RM_FAILS)
@pytest.mark.parametrize("mode", ["lost", "cancel"])
def test_a_lock_that_will_not_go_in_reconcile_is_a_cleanup_error(env, capsys, rm, mode):
    env["fake"].mkdir = mode
    env["fake"].rewrites = [(LOCK_RM, rm)]
    assert env["main"]() == 2                               # Ctrl-C with an unconfirmed cleanup is no clean 130 either
    cap = capsys.readouterr()
    assert "pc-farm-build: no verdict" in cap.out and "cancelled (the job is cancelled and its folder deleted)" not in cap.err
    assert "the run folder was made: deleted" in cap.err                       # the folder itself went
    assert re.search(r"lock \S+\.pcb-\S+\.lock still exists after rm -f", cap.err)
    assert "cleanup complete" not in cap.err and "PASS" not in cap.out
    assert [n for n in run_dirs(env) if n.endswith(".lock")] and not [n for n in run_dirs(env) if n.startswith("pcb-")]


@pytest.mark.parametrize("rm", RM_FAILS)
def test_a_sweep_removal_that_fails_is_never_said_deleted(env, capsys, rm):
    env["runs"].mkdir()
    old = time.time() - (pfb.STALE_MIN + 60) * 60
    aux = env["runs"] / ".pcb-111111111111-1111111111111111.lock"
    run = env["runs"] / "pcb-111111111111-1111111111111111"
    aux.write_text("closed\n")
    run.mkdir()
    for p in (aux, run):
        os.utime(p, (old, old))
    env["fake"].rewrites = [(r"rm -rf -- \S*1111111111111111(\.lock)?'?", rm)]
    env["main"]()
    err = capsys.readouterr().err
    assert "deleted a stale" not in err
    assert f"cannot delete a stale creation leftover {aux}" in err and f"cannot delete a stale run folder {run}" in err
    assert aux.exists() and run.exists()


STALE_RUN = "pcb-333333333333-3333333333333333"


def stale_run(env, owner_age_h=None, job=None, status=None):
    """A run folder older than the sweep's 12 h (a SIGKILLed run's), with its .owner made owner_age_h hours ago, its `job` file and status."""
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
    fill_the_cap(env, monkeypatch)
    env["fake"].others.append({"id": "lane9x1", "key": None, "cwd": str(d), "state": "running", "exit": None, "node": "n2",
                               "reason": None, "submitted": time.time() - 20 * 3600})     # older than every listed record: not in `ls -a`
    assert env["main"]() == 0
    err = capsys.readouterr().err
    assert ["status", "lane9x1", "--json"] in env["fake"].calls                       # asked for by id, past the cap
    assert "stale run folder" not in err and run_dirs(env) == [STALE_RUN]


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
    monkeypatch.setenv("PC_FARM_BUILD_TEST_CLOCK", "3600")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: 0)
    env["fake"].states = ["queued"]
    assert env["main"]("--local-in-window") == 0
    assert "pc-farm-build: LOCAL PASS (window + farm wait 2.0h)" in capsys.readouterr().out
    assert sum(1 for c in env["fake"].calls if c[0] == "status") == 3     # looks at 0, 1 h and 2 h on the injected clock
    assert env["fake"].jobs["job0001"]["state"] == "cancelled" and run_dirs(env) == []


@needs_zstd
def test_a_window_that_closed_during_the_cleanup_builds_nothing_here(env, capsys, monkeypatch):
    monkeypatch.setenv("LOCAL_WINDOW_NOW", INSIDE)
    monkeypatch.setenv("PC_FARM_BUILD_TEST_FORCE_FULL", "1")
    monkeypatch.setattr(pfb, "local_build", lambda root, reason: pytest.fail("built here after the window closed"))
    cleanup = pfb.Build.cleanup

    def slow_cleanup(self):
        problems = cleanup(self)
        monkeypatch.setenv("LOCAL_WINDOW_NOW", OUTSIDE)     # the cleanup ran past the window's end
        return problems

    monkeypatch.setattr(pfb.Build, "cleanup", slow_cleanup)
    env["fake"].states = ["queued"]
    assert env["main"]("--local-in-window") == 2
    cap = capsys.readouterr()
    assert "but the window closed before the local build (outside the local window" in cap.err and "no local build" in cap.err
    assert "pc-farm-build: no verdict (nothing was built here; retry the farm)" in cap.out
    assert env["fake"].jobs["job0001"]["state"] == "cancelled" and run_dirs(env) == []


# --- the node chris-box (m7-farmnode1): its own copy of the farm folder, reached over its own ssh ---------------------------------------

def node_dirs(env):
    return sorted(p.name for p in env["node_runs"].iterdir()) if env["node_runs"].exists() else []


def submits(env):
    return [c for c in env["fake"].calls if c[0] == "run"]


@needs_zstd
@pytest.mark.parametrize("where", ["any", "local"])
def test_a_build_that_lands_on_the_node_is_read_from_the_nodes_copy(env, capsys, where):
    env["node_ok"]()
    env["fake"].any_lands = "chris-box"
    assert env["main"](*([] if where == "any" else ["--where", "local"])) == 0
    cap = capsys.readouterr()
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0001 on chris-box, 2 programs", cap.out, re.M)
    assert [s[s.index("--where") + 1] for s in submits(env)] == [where]
    assert env["fake"].node_staged == [True]
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == "#!/bin/sh\necho build/pc/pc_selftest on chris-box\n"
    assert run_dirs(env) == [] and node_dirs(env) == []
    assert re.search(r"deleted the run folder \S+ and its lock on chris-box", cap.err)
    assert re.search(r"deleted the run folder \S+ and its lock \(the share\)", cap.err)


@needs_zstd
def test_a_build_that_lands_on_nfs_with_the_node_staged_is_read_from_the_share(env, capsys):
    env["node_ok"]()
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert "job job0001 on big-box" in cap.out
    assert [s[s.index("--where") + 1] for s in submits(env)] == ["any"]
    assert env["fake"].node_staged == [True]                 # the node's copy was there too: the farm could have placed it on chris-box
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == "#!/bin/sh\necho build/pc/pc_selftest\n"
    assert run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("case", ["no config", "ssh down", "offline", "no home_root", "not local"])
def test_a_node_that_cannot_be_used_goes_on_with_nfs(env, capsys, case):
    if case != "no config":
        env["node_ok"](**({"home_root": None} if case == "no home_root" else {"home_mode": "nfs"} if case == "not local" else {}))
    env["fake"].node_down = case == "ssh down"
    env["fake"].node_online = case != "offline"
    env["fake"].any_lands = "chris-box"                      # would land there if the submit said any
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert "job job0001 on big-box" in cap.out
    assert "the node chris-box is not used for this run" in cap.err and "going on with --where nfs" in cap.err
    assert [s[s.index("--where") + 1] for s in submits(env)] == ["nfs"]
    assert not env["node_runs"].exists()                     # nothing was staged on the node
    assert run_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("case", ["ssh down", "offline", "no config"])
def test_where_local_with_the_node_unusable_is_exit_2(env, capsys, case):
    if case != "no config":
        env["node_ok"]()
    env["fake"].node_down = case == "ssh down"
    env["fake"].node_online = case != "offline"
    assert env["main"]("--where", "local") == 2
    cap = capsys.readouterr()
    assert "pc-farm-build: no verdict" in cap.out and "--where local: the node chris-box cannot be used" in cap.err
    assert submits(env) == [] and run_dirs(env) == [] and not env["node_runs"].exists()


@needs_zstd
def test_a_failed_build_on_the_node_shows_the_nodes_log_and_cleans_both_sides(env, capsys, monkeypatch):
    env["node_ok"]()
    env["fake"].any_lands = "chris-box"
    monkeypatch.setenv("PC_FARM_BUILD_FORCE_FAIL", "1")
    assert env["main"]() == 1
    cap = capsys.readouterr()
    assert "pc-farm-build: FAIL (000000000000: job job0001 on chris-box: ninja build/pc)" in cap.out
    assert "compile line 99 on chris-box" in cap.err                # the log of the side the job ran on
    assert run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
@pytest.mark.parametrize("lands", ["chris-box", "big-box"])
def test_ctrl_c_cancels_the_job_and_cleans_both_sides(env, capsys, lands):
    env["node_ok"]()
    env["fake"].any_lands = lands
    env["fake"].cancel_on_wait = True
    assert env["main"]() == 130
    cap = capsys.readouterr()
    assert env["fake"].jobs["job0001"]["state"] == "cancelled"
    assert run_dirs(env) == [] and node_dirs(env) == []
    assert re.search(r"deleted the run folder \S+ and its lock on chris-box", cap.err)


@needs_zstd
@pytest.mark.parametrize("lands", ["chris-box", "big-box"])
def test_the_results_are_never_read_from_the_side_the_job_did_not_use(env, capsys, lands):
    env["node_ok"]()
    env["fake"].any_lands = lands
    env["fake"].decoy = True                                 # a valid out.tar.zst (other programs) on the other side
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert env["fake"].decoys == 1                           # the other side really held valid programs
    want = " on chris-box" if lands == "chris-box" else ""
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == f"#!/bin/sh\necho build/pc/pc_selftest{want}\n"
    assert f"job job0001 on {lands}" in cap.out
    assert run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_a_record_naming_the_node_when_its_copy_was_not_staged_is_a_farm_error(env, capsys):
    env["fake"].force_node = "chris-box"                     # the farm says the job ran on the node, but this run used --where nfs
    assert env["main"]("--where", "nfs") == 2
    cap = capsys.readouterr()
    assert "whose copy this run did not stage" in cap.err and "pc-farm-build: no verdict" in cap.out
    assert not (env["tree"] / "build/pc/pc_selftest").exists()
    assert run_dirs(env) == [] and not env["node_runs"].exists()


@needs_zstd
def test_the_stale_sweep_covers_the_nodes_copy(env, capsys):
    env["node_ok"]()
    nr = env["node_runs"]
    nr.mkdir(parents=True)
    old = time.time() - 13 * 3600
    stale = nr / "pcb-0123456789ab-0123456789abcdef"
    stale.mkdir()
    (stale / "status").write_text("ok 2 300 1 1,1,1 1,1,1\n")
    lock = nr / ".pcb-0123456789ab-fedcba9876543210.lock"
    lock.write_text("")
    young = nr / "pcb-0123456789ab-1111111111111111"
    young.mkdir()
    for p in (stale, lock):
        os.utime(p, (old, old))
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert f"deleted a stale run folder {stale} on chris-box" in cap.err
    assert f"deleted a stale creation leftover {lock} on chris-box" in cap.err
    assert node_dirs(env) == [young.name]                    # under 12 h: kept


def assert_fell_back_to_nfs(env, cap):
    """One submit, with --where nfs (the job would have landed on chris-box with `any`), a PASS read from the share, both copies clean."""
    assert "the node chris-box cannot take this run after all" in cap.err and "going on with --where nfs" in cap.err
    assert [s[s.index("--where") + 1] for s in submits(env)] == ["nfs"]
    assert env["fake"].node_staged == [False]
    assert re.search(r"^pc-farm-build: PASS \(000000000000: job job0001 on big-box, 2 programs", cap.out, re.M)
    assert (env["tree"] / "build/pc/pc_selftest").read_text() == "#!/bin/sh\necho build/pc/pc_selftest\n"
    assert re.search(r"deleted the run folder \S+ and its lock \(the share\)", cap.err)
    assert run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_a_lost_mkdir_reply_on_the_node_is_reconciled_then_goes_on_with_nfs(env, capsys):
    env["node_ok"]()
    env["fake"].any_lands = "chris-box"
    env["fake"].node_mkdir = "lost"
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert re.search(r"the mkdir reply was lost, but the run folder was made: deleted \S+ on chris-box", cap.err)
    assert_fell_back_to_nfs(env, cap)


@needs_zstd
@pytest.mark.parametrize("case", ["runs folder not writable", "stage mkdir fails"])
def test_a_node_mkdir_failure_after_the_probe_goes_on_with_nfs(env, capsys, case):
    env["node_ok"]()
    env["fake"].any_lands = "chris-box"
    parent = env["node_runs"].parent
    if case == "runs folder not writable":          # the probe passes (it reads only the config); `mkdir -p` of the runs folder fails
        if os.geteuid() == 0:
            pytest.skip("root ignores the mode")
        parent.mkdir(parents=True)
        parent.chmod(0o555)
    else:                                           # the runs folder is there, the staging folder's mkdir fails (a full disk)
        env["fake"].node_rewrites = [(r"mkdir -- (\.pcb-\S+\.stage)", "false")]
    try:
        assert env["main"]() == 0
    finally:
        parent.chmod(0o755) if parent.exists() else None
    cap = capsys.readouterr()
    assert "cannot create the run folder" in cap.err and "on chris-box" in cap.err
    if case == "runs folder not writable":
        assert re.search(r"the creation of \S+ on chris-box ended without making \S+: nothing of it to delete", cap.err)
        assert not env["node_runs"].exists()
    assert_fell_back_to_nfs(env, cap)


@needs_zstd
@pytest.mark.parametrize("case", ["write fails", "ssh drops"])
def test_a_node_upload_failure_after_the_probe_goes_on_with_nfs(env, capsys, case):
    env["node_ok"]()
    env["fake"].any_lands = "chris-box"
    if case == "write fails":
        env["fake"].node_rewrites = [(r"cat > src\.tar\.zst\.part", "false")]
    else:
        env["fake"].node_drop = [(r"cat > src\.tar\.zst\.part", False)]
    assert env["main"]() == 0
    cap = capsys.readouterr()
    assert "cannot upload src.tar.zst on chris-box" in cap.err
    assert re.search(r"deleted the run folder \S+ and its lock on chris-box", cap.err)
    assert_fell_back_to_nfs(env, cap)


@needs_zstd
@pytest.mark.parametrize("case", ["lost mkdir, rm fails", "upload fails, ssh gone"])
def test_a_node_failure_whose_cleanup_is_not_confirmed_is_exit_2_with_no_submit(env, capsys, case):
    env["node_ok"]()
    if case == "lost mkdir, rm fails":
        env["fake"].node_mkdir = "lost"
        env["fake"].node_rewrites = [(r"if rm -rf -- (\S+) &&", r"if true &&")]
    else:
        env["fake"].node_drop = [(r"cat > src\.tar\.zst\.part", True)]
    assert env["main"]() == 2
    cap = capsys.readouterr()
    assert "its partial run folder is not confirmed cleaned" in cap.err and "not going on with --where nfs" in cap.err
    assert "going on with --where nfs (the lab machines)" not in cap.err
    assert "pc-farm-build: no verdict" in cap.out and "PASS" not in cap.out
    assert submits(env) == []
    assert run_dirs(env) == []                               # the share's copy is still cleaned
    assert len([n for n in node_dirs(env) if n.startswith("pcb-")]) == 1     # kept and reported (cleanup() tried it again), never said deleted
    if case == "lost mkdir, rm fails":
        assert re.search(r"cleanup: .*run folder \S+ on chris-box still exists after rm -rf", cap.err)
    else:
        assert re.search(r"cleanup: .*run folder \S+ on chris-box and its lock not confirmed removed", cap.err)
    assert not re.search(r"deleted the run folder \S+ and its lock on chris-box", cap.err)


@needs_zstd
def test_where_local_with_a_node_upload_failure_is_exit_2(env, capsys):
    env["node_ok"]()
    env["fake"].node_rewrites = [(r"cat > src\.tar\.zst\.part", "false")]
    assert env["main"]("--where", "local") == 2
    cap = capsys.readouterr()
    assert "cannot upload src.tar.zst on chris-box" in cap.err and "going on with --where nfs" not in cap.err
    assert "pc-farm-build: no verdict" in cap.out
    assert submits(env) == [] and run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_ctrl_c_during_the_nodes_fallback_cleanup_cancels_with_no_submit(env, capsys, monkeypatch):
    env["node_ok"]()
    env["fake"].node_rewrites = [(r"cat > src\.tar\.zst\.part", "false")]
    real, calls = pfb.Build.remove_created, []

    def remove_created(self, side):
        calls.append(side.on)
        if len(calls) == 1:                         # the signal arrives as drop_node() starts the node's cleanup
            raise ff.Cancelled()
        return real(self, side)
    monkeypatch.setattr(pfb.Build, "remove_created", remove_created)
    assert env["main"]() == 130
    cap = capsys.readouterr()
    assert calls[0] == " on chris-box" and " on chris-box" in calls[1:]     # cleanup() removed the node's copy after the signal
    assert "going on with --where nfs" not in cap.err
    assert submits(env) == [] and run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_ctrl_c_during_the_nodes_mkdir_cleans_both_sides(env, capsys):
    env["node_ok"]()
    env["fake"].node_mkdir = "cancel"
    assert env["main"]() == 130
    assert submits(env) == [] and run_dirs(env) == [] and node_dirs(env) == []


@needs_zstd
def test_a_node_folder_that_will_not_go_is_a_cleanup_error(env, capsys):
    env["node_ok"]()
    env["fake"].any_lands = "chris-box"
    env["fake"].node_rewrites = [(r"if rm -rf -- (\S+) &&", r"if true &&")]
    assert env["main"]() == 2
    cap = capsys.readouterr()
    assert re.search(r"run folder \S+ on chris-box still exists after rm -rf", cap.err)
    assert "pc-farm-build: PASS" not in cap.out
    assert run_dirs(env) == []                               # the share's side is still cleaned
    assert len(node_dirs(env)) == 1                          # kept, never reported deleted


@needs_zstd
def test_the_job_id_is_recorded_on_both_sides(env, capsys, monkeypatch):
    env["node_ok"]()
    seen = []
    real = pfb.Build.wait

    def wait(self, deadline_at):
        seen.append([(Path(s.dir) / pfb.JOB_FILE).read_text() for s in self.sides()])
        return real(self, deadline_at)
    monkeypatch.setattr(pfb.Build, "wait", wait)
    assert env["main"]() == 0
    assert seen == [["job0001\n", "job0001\n"]]
