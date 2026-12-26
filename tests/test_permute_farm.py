"""tools/permute_farm.py against a fake `ssh` and a fake `farm` (no network, no farm, no game data, no build): the package and compile.sh rewrite, the
result files landing in the prepared folder (a hit, no output), a lost job (one resubmit), a job that failed (no resubmit, exit 2), a wait that times out (never a
resubmit), a toolchain folder that differs from this tree's (refused before any submit), the deadline (job cancelled), a cancel that cannot be confirmed (the run
folder kept, exit 2), the key and the folder of every run, the argument checks.

The fake ssh runs the command with `bash -c` here; the fake `farm run` runs the real generated `pfjob.sh` at once (cwd = the run folder, FARM_CPUS, the `-e` variable)
against a fake toolchain folder whose `permuter.py` writes `output-N-1/` files into the package as cfg.json says."""
import datetime
import importlib.util
import json
import os
import re
import shlex
import shutil
import signal
import stat
import subprocess
import tarfile
import time
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def load(name, rel):
    if name in sys.modules:             # one module object per name: autodecomp_farm and the other test files bind it at import time
        return sys.modules[name]
    spec = importlib.util.spec_from_file_location(name, ROOT / rel)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


tf = load("test_functest_farm_helpers", "tests/test_functest_farm.py")
pf = load("permute_farm", "tools/permute_farm.py")
ff = pf.ff

FAKE_FARM = r'''#!{python}
import json, os, subprocess, sys, time
state = os.environ["FAKE_FARM"]
sp, cp = os.path.join(state, "state.json"), os.path.join(state, "cfg.json")
st = json.load(open(sp)) if os.path.exists(sp) else {{"jobs": [], "calls": [], "next": 1, "waits": 0, "cancels": []}}
cfg = json.load(open(cp))
def save():
    new = sp + ".%d" % os.getpid()       # renamed into place: a reader never sees half a file (m7-flaketest1)
    with open(new, "w") as f:
        json.dump(st, f)
    os.replace(new, sp)
def start(job):
    """The job leaves the queue: it runs at once (and is done), or, with cfg hold, stays running."""
    job.pop("pending", None)
    job["started"] = time.time()
    if cfg.get("hold"):
        job.update(state="running")
        return
    # a farm job sees the farm's variables only: a test run inside an MJS job must not hand its own MJS_CPUS/MJS_NODE to pfjob.sh, which reads them first
    env = {{k: v for k, v in os.environ.items() if k not in ("MJS_CPUS", "MJS_NODE")}}
    env.update(FARM_NODE="fake-node", FARM_CPUS=job["opts"]["-c"])
    run_cwd = job["cwd"]
    where = job["opts"].get("--where")
    if where == "local" or (where == "any" and cfg.get("node_all")):
        # the node sees its own copy of the run folder and of the toolchain at the same in-job paths: emulate that mapping (container prefix -> node prefix)
        run_cwd = run_cwd.replace(cfg["nfs_runs"], cfg["node_runs"], 1)
        job["node"] = "chris-box"
        env["FARM_NODE"] = "chris-box"
        env["NODE_JOB"] = "1"
    for kv in [job["opts"].get("-e")] if job["opts"].get("-e") else []:
        k, v = kv.split("=", 1)
        env[k] = v.replace(cfg["tool"], cfg["node_tool"]) if env.get("NODE_JOB") else v
    r = subprocess.run(job["argv"], env=env, capture_output=True, cwd=run_cwd)
    job.update(state="done" if r.returncode == 0 else "failed", active=False, exit=r.returncode)
a = sys.argv[1:]
st["calls"].append({{"argv": a, "cwd": os.getcwd()}})
cmd = a[0]
if cmd == "run":
    i, opts = 1, {{}}
    while a[i].startswith("-"):
        if a[i] in ("-d", "--avx2"):
            opts[a[i]] = True
            i += 1
        else:
            opts[a[i]] = a[i + 1]
            i += 2
    argv = a[i:]
    key = opts.get("--key")
    existing = [x for x in st["jobs"] if key and x["key"] == key]
    if existing:
        print(existing[0]["id"]); save(); sys.exit(0)
    st["next"] += 1
    attempt = int(key.split("@")[0].rsplit("-a", 1)[1])
    job = {{"id": "j%07d" % st["next"], "key": key, "state": "queued", "active": True, "cwd": os.getcwd(), "argv": argv, "opts": opts, "node": "fake-node", "reason": None, "exit": None, "started": None, "submitted": time.time()}}
    st["jobs"].append(job)
    if cfg.get("lost") and attempt == 1:
        job.update(state="lost", active=False, reason="lost: node went offline")
    elif cfg.get("oom") and attempt == 1:
        job.update(state="failed", active=False, reason="out of memory (limit %s)" % opts.get("-m"), exit=137)
    elif cfg.get("broken"):
        job.update(state="failed", active=False, reason="exit code 3", exit=3)
    elif cfg.get("queue_waits"):
        job["pending"] = True
    else:
        start(job)
    print(job["id"])
    save()
elif cmd == "ls":
    if cfg.get("ls_fail") and not st.get("ls_failed"):
        st["ls_failed"] = 1; save(); sys.exit(1)
    recs = st["jobs"]
    cap = cfg.get("ls_all_cap" if ("-a" in a or "--all" in a) else "ls_cap")    # the real `ls` lists only the newest N records (~200, 2001 with -a)
    if cap is not None:
        recs = recs[len(recs) - cap:] if cap else []
    if "--active" in a:
        recs = [x for x in recs if x["active"]]                                # after the cut, as the real one does
    save()
    print(json.dumps(recs))
elif cmd == "status":
    rec = [x for x in st["jobs"] if x["id"] == a[1]]
    save()
    print(json.dumps(rec[0] if rec else None))
elif cmd == "wait":
    st["waits"] += 1
    for x in st["jobs"]:
        if x.get("pending"):
            if st["waits"] > cfg["queue_waits"]:
                start(x)          # it starts during this wait: the caller's next poll sees it (as a real `farm wait --timeout` does)
            save(); time.sleep(cfg.get("queue_sleep", 0.05)); sys.exit(124)
    targets = [x for x in a[1:] if not x.startswith("-") and not x.isdigit()]
    jobs = [x for x in st["jobs"] if x["id"] in targets]
    if cfg.get("wait_124", 0) >= st["waits"] or any(x["active"] for x in jobs):
        save(); time.sleep(0.05); sys.exit(124)
    save()
    sys.exit(0 if all(x["state"] == "done" for x in jobs) else 1)
elif cmd == "cancel":
    target = a[-1]
    st["cancels"].append(target)
    if cfg.get("cancel_fail"):
        save(); sys.exit(124)
    for x in st["jobs"]:
        if x["id"] == target:
            x.update(state="cancelled", active=False)
    save()
else:
    save(); sys.exit(2)
'''

FAKE_PERMUTER = r'''import json, os, sys
cfg = json.load(open(os.environ["FAKE_FARM"] + "/cfg.json"))
pkg = sys.argv[1]
assert sorted(os.listdir(pkg)) == ["base.c", "compile.sh", "settings.toml", "target.o"], os.listdir(pkg)
assert "-j" in sys.argv and sys.argv[sys.argv.index("-j") + 1] == str(cfg.get("expect_j", 8))
print("base score = 60")
print("iteration 5, 2 errors, base score: 60", end="\r")
for score in cfg.get("scores", []):
    d = os.path.join(pkg, "output-%d-1" % score)
    os.makedirs(d, exist_ok=True)
    open(d + "/source.c", "w").write("int f(void) { return %d; }\n" % score)
    open(d + "/score.txt", "w").write(str(score))
    open(d + "/diff.txt", "w").write("d")
open(os.path.join(pkg, "stray.txt"), "w").write("x")
'''


class Env:
    def __init__(self, tmp, monkeypatch):
        self.tmp = tmp
        self.state = tmp / "farm-state"
        self.state.mkdir()
        self.runs = tmp / "runs"
        self.tool = tmp / "toolchain"
        self.node_runs = tmp / "node-runs"
        self.node_tool = tmp / "node-toolchain"
        self.node_cfg = tmp / "node.json"
        self.node_cfg.write_text(json.dumps({"id": "chris-box", "home_mode": "local", "home_root": str(tmp / "mirror"), "data_root": str(tmp / "node-data-root")}))
        self.bin = tmp / "bin"
        self.bin.mkdir()
        py = sys.executable
        for name, body in (("ssh", tf.FAKE_SSH), ("farm", FAKE_FARM)):
            p = self.bin / name
            p.write_text(body.replace("{python}", py).replace("{{", "{").replace("}}", "}"))
            p.chmod(0o755)
        tf.install_servbot(self.bin, monkeypatch)
        monkeypatch.setenv("PATH", f"{self.bin}{os.pathsep}{os.environ['PATH']}")
        monkeypatch.setenv("FAKE_FARM", str(self.state))
        monkeypatch.setenv("PERMUTE_FARM_FAST", "1")
        # the fake toolchain folder and this "tree" share the signed files
        self.tree = tmp / "tree"
        for rel in pf.SIGNED:
            for base in (self.tool, self.tree):
                (base / rel).parent.mkdir(parents=True, exist_ok=True)
        (self.tool / "tools/maspsx/maspsx.py").write_text("m\n")
        (self.tree / "tools/maspsx/maspsx.py").write_text("m\n")
        (self.tool / "tools/decomp-permuter/permuter.py").write_text(FAKE_PERMUTER)
        (self.tree / "tools/decomp-permuter/permuter.py").write_text(FAKE_PERMUTER)
        for base in (self.tool, self.tree):
            (base / pf.DATA_FILES[0]).write_text("[mips]\nx = 1\n")
        (self.tool / "bin").mkdir()
        (self.tool / ".venv/bin").mkdir(parents=True)
        (self.tool / ".venv/bin/python").symlink_to(sys.executable)
        monkeypatch.setattr(pf, "ROOT", self.tree)
        self.pkg = tmp / "build/us/permute/func_X/nonmatchings/func_X"
        self.pkg.mkdir(parents=True)
        (self.pkg / "base.c").write_text("int f(void) { return 1; }\n")
        (self.pkg / "compile.sh").write_text('#!/usr/bin/env bash\nset -euo pipefail\nINPUT="$(realpath "$1")"\nOUTPUT="$(realpath "$3")"\ncd /home/someone/MML1\ncc1 "$INPUT" > "$OUTPUT"\n')
        (self.pkg / "settings.toml").write_text('func_name = "func_X"\n')
        (self.pkg / "target.o").write_bytes(b"\x7fELF-fake")
        self.prepared = []
        monkeypatch.setattr(pf.pm, "prepare", lambda root, func, unit, version, workdir=None: (self.prepared.append(workdir), ({"name": "main/game"}, self.pkg))[1])
        monkeypatch.setattr(pf.pm, "check_start", lambda *args: "imported start score 5; linked diff of 1 line (score 5)", raising=False)
        self.cfg()

    def cfg(self, **kw):
        base = {"scores": [], "expect_j": 8, "nfs_runs": str(self.runs), "node_runs": str(self.node_runs), "tool": str(self.tool), "node_tool": str(self.node_tool)}
        base.update(kw)
        (self.state / "cfg.json").write_text(json.dumps(base))

    def st(self):
        p = self.state / "state.json"
        return json.loads(p.read_text()) if p.exists() else {"jobs": [], "calls": [], "waits": 0, "cancels": []}

    def node_args(self, *extra):
        return ["--where", "any", "--node-host", "node@box", "--node-config", str(self.node_cfg), "--node-runs-dir", str(self.node_runs), "--node-tool-dir", str(self.node_tool)] + list(extra)

    def run(self, *extra):
        # the sweep lists the node's copy whatever the placement: an nfs run finds this fake node too, never the real default one
        node = () if "--node-host" in extra else ("--node-host", "node@box", "--node-config", str(self.node_cfg), "--node-runs-dir", str(self.node_runs), "--node-tool-dir", str(self.node_tool))
        argv = ["func_X", "--time", "60s", "--runs-dir", str(self.runs), "--tool-dir", str(self.tool), "--ssh", "ssh", "--remote", "me@fake", *(() if "--where" in extra else ("--where", "nfs")), *node, *extra]
        return pf.legacy_main(argv, root=self.tmp)


@pytest.fixture
def env(tmp_path, monkeypatch):
    return Env(tmp_path, monkeypatch)


JOB, JOB2 = "261201-123456-abcdef", "261201-123457-abcdef"


@pytest.fixture
def results(tmp_path, monkeypatch):
    """`results(JOB, scores)`: a finished MJS permuter job with its retained run folder; the scheduler's records are synthetic. Returns its result folder."""
    records = {}
    monkeypatch.setattr(pf, "MJS_RUNS", tmp_path / "mjs-runs")
    monkeypatch.setattr(pf, "mjs_status", records.__getitem__)
    monkeypatch.setattr(pf.mjs_host, "require_caller", lambda *a: None)

    def add(job, scores, body="return 0;"):
        token = f"{len(records) + 1:016x}"
        run, rev = pf.MJS_RUNS / ("pf-" + token), "b" * 40
        out = run / "result"
        out.mkdir(parents=True)
        (run / "request.json").write_text(json.dumps(dict(rev=rev, func="func_X", version="us")))
        (out / "result.json").write_text(json.dumps(dict(rev=rev, func="func_X", rc=0)))
        for name in pf.FILES:
            (out / name).write_text("package\n")
        (out / "job.txt").write_text(f"job={job}\n")
        (out / "stray.txt").write_text("not a result\n")
        for n in scores:
            (out / f"output-{n}-1").mkdir()
            (out / f"output-{n}-1/source.c").write_text(f"int f(void) {{ {body} }}\n")
            (out / f"output-{n}-1/score.txt").write_text(f"{n}\n")
        records[job] = dict(id=job, key=f"mml-pm-{rev}-{token}", argv=["--mjs-worker", str(run)], state="done", exit=0)
        return out
    return add


def test_hit_lands_in_the_prepared_folder(results, tmp_path, capsys):
    results(JOB, [30, 0])
    assert pf.main(["--collect", JOB], root=tmp_path) == 0
    pkg = tmp_path / f"build/us/permute/func_X/mjs-{JOB}"
    assert f"permute: best result: {pkg}/output-0-1/source.c (permuter score 0)" in capsys.readouterr().out
    assert (pkg / "output-0-1/source.c").read_text() == "int f(void) { return 0; }\n"
    assert (pkg / "output-30-1/score.txt").exists() and (pkg / "job.txt").exists()
    assert not (pkg / "stray.txt").exists() and not (pkg / "settings.toml").exists()      # only the result names come back


def test_no_output_and_out_dir(results, tmp_path, capsys):
    results(JOB, [])
    out_dir = tmp_path / "answer"
    assert pf.main(["--collect", JOB, "--out", str(out_dir)], root=tmp_path) == 0
    assert "permute: no output written" in capsys.readouterr().out
    assert (out_dir / "job.txt").exists() and not (tmp_path / "build").exists()
    assert pf.best_of({"job.txt": b"", "output-7-1/score.txt": b"7"}) is None              # a score without its source is no result


def test_compile_sh_is_rewritten_and_cores_reach_the_permuter(env):
    env.cfg(expect_j=3, scores=[10])
    assert env.run("--cores", "3") == 0
    job = env.st()["jobs"][0]
    assert job["opts"]["-c"] == "3" and job["opts"]["-e"].startswith("PF_TOOL=")
    new = pf.farm_compile_sh((env.pkg / "compile.sh").read_bytes(), "/farm/home/chris/mml").decode()
    assert "\ncd /farm/home/chris/mml\n" in new and "/home/someone" not in new
    with pytest.raises(ff.FarmError):
        pf.farm_compile_sh(b"#!/bin/bash\n", "/farm/home/chris/mml")


def test_scheduler_cpus_in_the_parent_env_do_not_reach_the_job(env, monkeypatch):
    monkeypatch.setenv("MJS_CPUS", "7")                                         # what an MJS job running this suite exports
    monkeypatch.setenv("MJS_NODE", "mjs-host")
    env.cfg(expect_j=3, scores=[10])
    assert env.run("--cores", "3") == 0
    assert env.st()["jobs"][0]["opts"]["-c"] == "3"


def test_lost_job_is_resubmitted_once(env, capsys):
    env.cfg(lost=True, scores=[0])
    assert env.run() == 0
    jobs = env.st()["jobs"]
    assert [j["key"][-3:] for j in jobs] == ["-a1", "-a2"] and jobs[0]["state"] == "lost"
    assert list(env.runs.iterdir()) == []


def test_the_servbot_task_ends_every_key(env, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "mml-task.7_x")
    env.cfg(scores=[0])
    assert env.run() == 0
    keys = [j["key"] for j in env.st()["jobs"]]
    assert keys and all(k.startswith("mml-pm-") and k.endswith("-a1@mml-task.7_x") and len(k) <= 100 for k in keys)
    assert list(env.runs.iterdir()) == []                                       # the run found its own records by the prefix and cleaned up


def test_no_servbot_task_means_no_tag(env):
    env.cfg(scores=[0])
    assert env.run() == 0
    assert all("@" not in j["key"] for j in env.st()["jobs"])


def test_a_lost_job_keeps_the_tag_on_the_resubmit(env, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "t1")
    env.cfg(lost=True, scores=[0])
    assert env.run() == 0
    keys = [j["key"] for j in env.st()["jobs"]]
    assert [k[-6:] for k in keys] == ["-a1@t1", "-a2@t1"] and keys[0][:-6] == keys[1][:-6]


def test_a_long_tag_cuts_the_run_token_and_a_too_long_one_fails_before_any_farm_call(env, monkeypatch):
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "T" * 70)
    env.cfg(scores=[0])
    assert env.run() == 0
    keys = [j["key"] for j in env.st()["jobs"]]
    assert keys and all(k.startswith("mml-pm-") and k.endswith("@" + "T" * 70) and len(k) <= 100 for k in keys)
    monkeypatch.setenv("FAKE_SERVBOT_TAG", "T" * 90)
    before = len(env.st()["calls"])
    assert env.run() == 2
    assert len(env.st()["calls"]) == before


def test_oom_job_is_resubmitted_with_more_memory(env):
    env.cfg(oom=True, scores=[0])
    assert env.run() == 0
    jobs = env.st()["jobs"]
    assert jobs[0]["opts"]["-m"] == "1G" and jobs[1]["opts"]["-m"] == "1536M"


def test_failed_job_is_an_error_not_a_resubmit(env, capsys):
    env.cfg(broken=True)
    assert env.run() == 2
    err = capsys.readouterr().err
    assert "exit code 3" in err and "no result" in err
    assert len(env.st()["jobs"]) == 1 and list(env.runs.iterdir()) == []


def test_wait_timeouts_never_resubmit(env):
    env.cfg(wait_124=3, scores=[5])
    assert env.run() == 0
    assert len(env.st()["jobs"]) == 1 and env.st()["waits"] >= 4


def test_toolchain_mismatch_is_refused_before_any_submit(env, capsys):
    (env.tool / "tools/maspsx/maspsx.py").write_text("other\n")
    assert env.run() == 2
    assert "differs from the historical toolchain folder" in capsys.readouterr().err
    assert env.st()["jobs"] == [] and list(env.runs.iterdir()) == []


def _both(env, rel, text_tree, text_tool):
    for base, text in ((env.tree, text_tree), (env.tool, text_tool)):
        (base / rel).parent.mkdir(parents=True, exist_ok=True)
        (base / rel).write_text(text)


def use_absolute_externs(env):
    script = env.pkg / "compile.sh"
    script.write_text(script.read_text().replace('cc1 "$INPUT"',
                      '.venv/bin/python tools/extern_absolute.py --symbol D_test -- cc1 "$INPUT"'))
    return "tools/extern_absolute.py"


def test_absolute_extern_wrapper_is_in_the_manifest_when_used(env):
    rel = "tools/extern_absolute.py"
    script = env.pkg / "compile.sh"
    assert rel not in pf.toolchain_manifest(env.tree, script.read_bytes())
    use_absolute_externs(env)
    assert rel in pf.toolchain_manifest(env.tree, script.read_bytes())


def test_toolchain_upload_archive_ships_the_absolute_extern_wrapper(tmp_path):
    tree = tmp_path / "slot tree"
    shipped = ("bin/gcc-test/cc1", "include/common.h", "tools/maspsx/maspsx.py",
               "tools/decomp-permuter/permuter.py", "tools/extern_absolute.py")
    excluded = ("extract/game.bin", "tools/maspsx/.git/config",
                "tools/maspsx/__pycache__/cached.pyc")
    for rel in shipped + excluded:
        path = tree / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(rel + "\n")
    archive = tmp_path / "toolchain.tar"
    with archive.open("wb") as out:
        subprocess.run(["bash", str(ROOT / "tools/permute_farm_toolchain.sh"), str(tree)],
                       stdout=out, check=True, cwd=tmp_path)
    with tarfile.open(archive) as uploaded:
        files = {m.name: uploaded.extractfile(m).read() for m in uploaded if m.isfile()}
    assert files == {rel: (rel + "\n").encode() for rel in shipped}


def test_absolute_extern_wrapper_missing_or_changed_is_refused(env, capsys):
    rel = use_absolute_externs(env)
    (env.tree / rel).write_text("wrapper\n")
    assert env.run() == 2 and env.st()["jobs"] == []
    assert rel in capsys.readouterr().err
    (env.tool / rel).write_text("stale\n")
    assert env.run() == 2 and env.st()["jobs"] == []
    assert rel in capsys.readouterr().err
    (env.tool / rel).write_text("wrapper\n")
    assert env.run() == 0 and len(env.st()["jobs"]) == 1


def test_absolute_extern_wrapper_is_shipped_to_a_new_node_version(env):
    rel = use_absolute_externs(env)
    _both(env, rel, "wrapper\n", "wrapper\n")
    env.cfg(node_all=True, scores=[0])
    assert env.run(*env.node_args()) == 0
    (first,) = node_versions(env)
    assert (first / rel).read_text() == "wrapper\n"
    _both(env, rel, "updated wrapper\n", "updated wrapper\n")
    assert env.run(*env.node_args()) == 0 and tool_copies(env) == 2
    (second,) = [v for v in node_versions(env) if v != first]
    assert (second / rel).read_text() == "updated wrapper\n"
    assert (first / rel).read_text() == "wrapper\n"


@pytest.mark.parametrize("rel", ["tools/maspsx/maspsx/__init__.py", "tools/decomp-permuter/src/main.py", "tools/decomp-permuter/perm_pycparser/ast.py", "tools/maspsx/aspsx/assemble.py"])
def test_toolchain_implementation_drift_is_refused(env, capsys, rel):
    _both(env, rel, "same\n", "other\n")
    assert env.run() == 2
    assert rel in capsys.readouterr().err and env.st()["jobs"] == [] and list(env.runs.iterdir()) == []


def test_permuter_default_weights_drift_is_refused(env, capsys):
    rel = "tools/decomp-permuter/default_weights.toml"
    _both(env, rel, "[mips]\nx = 1\n", "[mips]\nx = 2\n")
    assert env.run() == 2
    assert rel in capsys.readouterr().err and env.st()["jobs"] == [] and list(env.runs.iterdir()) == []
    (env.tool / rel).unlink()                          # missing on the farm: refused too
    assert env.run() == 2 and env.st()["jobs"] == []
    _both(env, rel, "[mips]\nx = 1\n", "[mips]\nx = 1\n")
    env.cfg(scores=[0])
    assert env.run() == 0 and len(env.st()["jobs"]) == 1


def test_toolchain_file_missing_on_the_farm_is_refused(env, capsys):
    (env.tree / "tools/maspsx/maspsx").mkdir(parents=True)
    (env.tree / "tools/maspsx/maspsx/extra.py").write_text("x\n")
    assert env.run() == 2
    assert "tools/maspsx/maspsx/extra.py" in capsys.readouterr().err and env.st()["jobs"] == []


def test_the_named_compiler_binary_is_compared_and_equal_trees_pass(env, capsys):
    (env.pkg / "compile.sh").write_text('#!/usr/bin/env bash\ncd /home/someone/MML1\nbin/gcc-2.7.2-psx/cc1 "$1" > "$3"\n')
    _both(env, "bin/gcc-2.7.2-psx/cc1", "cc1-a\n", "cc1-b\n")
    assert env.run() == 2
    assert "bin/gcc-2.7.2-psx/cc1" in capsys.readouterr().err and env.st()["jobs"] == []
    _both(env, "bin/gcc-2.7.2-psx/cc1", "cc1-a\n", "cc1-a\n")
    _both(env, "tools/maspsx/maspsx/__init__.py", "same\n", "same\n")
    env.cfg(scores=[0])
    assert env.run() == 0 and len(env.st()["jobs"]) == 1


def test_compile_sh_enters_the_full_custom_toolchain_path(env, tmp_path):
    other = tmp_path / "farm data" / "tool"            # outside any home, with a space: needs the quoting
    other.mkdir(parents=True)
    script = pf.farm_compile_sh(b'#!/usr/bin/env bash\ncd /home/someone/MML1\npwd > "$1"\n', str(other)).decode()
    sh = tmp_path / "compile.sh"
    sh.write_text(script)
    out = tmp_path / "where.txt"
    r = subprocess.run(["bash", str(sh), str(out)], env={"HOME": str(tmp_path / "other-home"), "PATH": os.environ["PATH"]}, capture_output=True)
    assert r.returncode == 0, r.stderr
    assert out.read_text().strip() == str(other)


def test_compile_sh_picks_the_nodes_cpp(tmp_path):
    rest = ' -undef -nostdinc "$INPUT" | bin/gcc-2.7.2-psx/cc1 -O2 -o "$OUTPUT"'
    for word in ("cpp-12", "mipsel-linux-gnu-cpp", "/usr/bin/cpp-12", "'cpp-12'", "'/usr/bin/cpp-12'", "'/opt/cpp tools/cpp-12'",
                 '"/opt/cpp tools/mipsel-linux-gnu-cpp"', "/opt/cpp\\ tools/cpp-12"):
        src = f"#!/usr/bin/env bash\ncd /home/someone/MML1\n{word}{rest}"
        new = pf.farm_compile_sh(src.encode(), "/farm/home/chris/mml").decode()
        assert new.split("\n")[2] == pf.FARM_CPP + rest, (word, new)
    for line in ("cppx -undef", "'cpp-12x' -undef", "echo cpp-12 -undef", "'/usr/bin/gcc' -E"):   # other first words stay as they are
        src = f"#!/usr/bin/env bash\ncd /home/someone/MML1\n{line}"
        assert pf.farm_compile_sh(src.encode(), "/x").decode().split("\n")[2] == line
    fake = tmp_path / "bin"
    fake.mkdir()
    (fake / "mipsel-linux-gnu-cpp").write_text("#!/bin/sh\necho mips\n")
    (fake / "mipsel-linux-gnu-cpp").chmod(0o755)
    sh = tmp_path / "c.sh"
    sh.write_text(pf.farm_compile_sh(b"#!/usr/bin/env bash\ncd /tmp\ncpp-12 -x\n", str(tmp_path)).decode())
    r = subprocess.run(["bash", str(sh)], env={"PATH": f"{fake}:/usr/bin:/bin"}, capture_output=True, text=True)
    assert r.returncode == 0 and r.stdout.strip() == "mips", r.stderr
    r = subprocess.run(["bash", str(sh)], env={"PATH": f"{fake}:/usr/bin:/bin", "MML_CPP": "echo"}, capture_output=True, text=True)
    assert r.stdout.strip() == "-x"


def test_out_dir_beside_the_checkout_with_the_same_name_prefix(env, capsys):
    env.cfg(scores=[0])
    sibling = Path(str(env.tmp) + "-results")          # shares the checkout's string prefix, is not inside it
    try:
        assert env.run("--out", str(sibling)) == 0
        assert f"best result: {sibling}/output-0-1/source.c (permuter score 0)" in capsys.readouterr().out
        assert (sibling / "output-0-1/source.c").exists()
    finally:
        shutil.rmtree(sibling, ignore_errors=True)


def test_deadline_cancels_the_job_and_removes_the_folder(env, capsys):
    env.cfg(hold=True)
    assert env.run("--deadline", "1") == 2
    err = capsys.readouterr().err
    assert "deadline" in err
    st = env.st()
    assert len(st["cancels"]) == 1 and st["cancels"][0] == st["jobs"][0]["id"] and not st["jobs"][0]["active"]
    assert list(env.runs.iterdir()) == []


def test_queue_time_does_not_count_against_the_deadline(env, capsys):
    """The 2026-10-24 bug: --deadline ran from the submit, so a job that queued for 30+ minutes was cancelled with its search unfinished (jobs muk5n73i, muk5n8ga, mtfodt60)."""
    env.cfg(queue_waits=4, queue_sleep=0.5, scores=[0])
    assert env.run("--deadline", "1.5") == 0               # 4 waits of 0.5 s queued: more than the deadline, none of it counted
    err = capsys.readouterr().err
    assert "is running on fake-node after" in err and "s in the queue" in err
    st = env.st()
    assert st["cancels"] == [] and st["jobs"][0]["state"] == "done"
    assert list(env.runs.iterdir()) == []


def test_the_deadline_counts_from_the_start_of_the_run(env, capsys):
    env.cfg(queue_waits=2, queue_sleep=0.3, hold=True)
    assert env.run("--deadline", "1.5") == 2
    err = capsys.readouterr().err
    assert "is running on fake-node" in err and "deadline" in err and "after it started" in err
    st = env.st()
    assert len(st["cancels"]) == 1 and st["cancels"][0] == st["jobs"][0]["id"] and not st["jobs"][0]["active"]
    assert list(env.runs.iterdir()) == []


def test_a_job_queued_past_the_queue_limit_is_cancelled(env, capsys):
    env.cfg(queue_waits=1000, queue_sleep=0.3)
    assert env.run("--queue-wait", "1") == 2
    err = capsys.readouterr().err
    assert "queue limit" in err and "waiting for a node" in err and "is running" not in err
    st = env.st()
    assert len(st["cancels"]) == 1 and st["cancels"][0] == st["jobs"][0]["id"] and not st["jobs"][0]["active"]
    assert list(env.runs.iterdir()) == []


def test_unconfirmed_cancel_keeps_the_folder_and_exits_2(env, capsys):
    env.cfg(hold=True, cancel_fail=True)
    assert env.run("--deadline", "1") == 2
    err = capsys.readouterr().err
    assert "not confirmed cancelled" in err and "run folder kept" in err
    assert len(list(env.runs.iterdir())) == 1


@pytest.mark.parametrize("bad", [["--cores", "17"], ["--cores", "0"], ["--mem", "25G"], ["--time", "0s"], ["--queue-wait", "0"], ["--where", "nfs"], ["--search-mem", "7G"]])
def test_bad_arguments(bad):
    assert pf.mjs_parse(["func_X", "--time", "1s", "--cores", "16", "--mem", "24G", "--search-mem", "6G"]).seconds == 1
    with pytest.raises(SystemExit):
        pf.mjs_parse(["func_X", *bad])


@pytest.mark.parametrize("bad", [["--queue-wait", str(pf.MAX_WAIT + 1)], ["--queue-wait", "-1"], ["--deadline", str(pf.MAX_WAIT + 1)], ["--deadline", "-1"],
                                 ["--deadline", str(pf.MAX_WAIT), "--queue-wait", "1"]])
def test_a_run_longer_than_the_reference_lifetime_allows_is_refused(bad, capsys):
    """A run's toolchain references count as dead after 7 days: a deadline and queue wait together beyond 2 days could outlast them."""
    with pytest.raises(SystemExit):
        pf.parse(["func_X", *bad])
    assert "together at most" in capsys.readouterr().err


def test_the_longest_accepted_run_ends_before_its_references_count_as_dead():
    a = pf.parse(["func_X", "--deadline", str(pf.MAX_WAIT - 3600), "--queue-wait", "3600"])
    assert a.deadline + a.queue_wait <= pf.MAX_WAIT < pf.REF_LIVE_MINS * 60


def test_pfjob_script_is_syntax_clean():
    import subprocess
    r = subprocess.run(["bash", "-n"], input=pf.PFJOB.encode(), capture_output=True)
    assert r.returncode == 0, r.stderr
    assert "--stop-on-zero --stack-diffs --no-ignore-branch-targets" in pf.PFJOB


def test_linked_mismatch_refuses_before_farm_contact(env, monkeypatch, capsys):
    def mismatch(*args):
        raise pf.pm.PermuteError("imported start score 0; linked diff of 1 line (score 5); refusing to search")

    monkeypatch.setattr(pf.pm, "check_start", mismatch, raising=False)
    assert env.run() == 2
    assert "imported start score 0; linked diff of 1 line (score 5)" in capsys.readouterr().err
    assert not env.st()["calls"]


def test_the_submit_names_where_nfs(env, capsys):
    """The toolchain folder (compilers, venv) is not in the node's copy of the farm folder: the job stays on the lab machines, said explicitly."""
    assert env.run() == 0
    runs = [c["argv"] for c in env.st()["calls"] if c["argv"][0] == "run"]
    assert runs and all(r[r.index("--where") + 1] == "nfs" for r in runs)


class FakeClock:
    """A clock the fake `farm wait` advances: monotonic and wall time move together."""

    def __init__(self):
        self.t = 1000.0

    def monotonic(self):
        return self.t

    def time(self):
        return 1_700_000_000.0 + self.t


class ClockRem:
    """Stands in for ff.Remote: `farm wait` always times out (exit 124) after advancing the clock by its --timeout; the job's record says it started `started_at` (clock
    seconds) and is running from then on (`record_from`: the first moment the record query works, None = never)."""

    def __init__(self, clock, started_at, record_from=0.0):
        self.clock, self.started_at, self.record_from = clock, started_at, record_from
        self.waits = []

    def farm(self, cwd, cmd, timeout=None):
        assert cmd.startswith("wait ")
        t = int(cmd.split("--timeout ")[1])
        self.waits.append(t)
        self.clock.t += t
        return 124, "", ""

    def records(self, cwd, prefix, active=False, ids=()):
        if self.record_from is None or self.clock.t < self.record_from:
            raise ff.FarmError("farm ls failed")
        if self.clock.t < self.started_at:
            return [{"id": "j1", "state": "queued", "started": None}]
        return [{"id": "j1", "state": "running", "node": "fake-node", "started": 1_700_000_000.0 + self.started_at}]


def clock_run(monkeypatch, rem, clock, **kw):
    import types
    monkeypatch.setattr(pf.time, "monotonic", clock.monotonic)
    monkeypatch.setattr(pf.time, "time", clock.time)
    a = types.SimpleNamespace(where="nfs", runs_dir="/farm/home/x/ftruns", tool_dir="/farm/home/x/mml", deadline=kw.get("deadline", 60.0), queue_wait=kw.get("queue_wait", 6 * 3600.0))
    run = pf.Run(a, rem, {}, 60)
    return run


def test_the_deadline_counts_from_the_recorded_start_not_the_first_sight(monkeypatch, capsys):
    """The farmhits7 review: the first `farm wait` can block 300 s, and the deadline then ran from the poll that saw the job, granting its whole budget again.
    Here the job starts at once (clock 1000) with --deadline 100: the cancel decision falls at the real run time 100 s, not at poll + 100 s."""
    clock = FakeClock()
    rem = ClockRem(clock, started_at=1000.0)
    run = clock_run(monkeypatch, rem, clock, deadline=100.0)
    with pytest.raises(ff.FarmError, match="deadline"):
        run.wait("j1")
    assert clock.t - 1000.0 <= 101, clock.t       # the poll in the queue phase lasts at most --deadline, so the cancel comes at about 100 s of run time
    assert max(rem.waits) <= 100


def test_a_job_that_started_before_the_first_sight_gets_only_what_is_left(monkeypatch, capsys):
    """Default-sized poll (300 s) and --deadline 400: the job started at 1000, the first poll returns at 1300 (it ran 300 s already): 100 s are left, not 400."""
    clock = FakeClock()
    rem = ClockRem(clock, started_at=1000.0)
    run = clock_run(monkeypatch, rem, clock, deadline=400.0)
    with pytest.raises(ff.FarmError, match="deadline"):
        run.wait("j1")
    assert 1400.0 <= clock.t <= 1401.0, clock.t   # 400 s of real run time, counted from the recorded start
    assert "100 s left" in capsys.readouterr().err


def test_a_clock_ahead_of_the_farms_cannot_take_more_than_the_time_since_submit(monkeypatch, capsys):
    clock = FakeClock()
    rem = ClockRem(clock, started_at=-5000.0)    # a recorded start long before this run was even submitted: capped by the time since the submit
    run = clock_run(monkeypatch, rem, clock, deadline=400.0)
    with pytest.raises(ff.FarmError, match="deadline"):
        run.wait("j1")
    assert clock.t - 1000.0 <= 400, clock.t


def test_unreadable_records_end_the_run_instead_of_keeping_the_queue_limit(monkeypatch):
    """Records that cannot be read for --deadline seconds while every wait times out: a bounded error, not the six hours of --queue-wait."""
    clock = FakeClock()
    rem = ClockRem(clock, started_at=1000.0, record_from=None)
    run = clock_run(monkeypatch, rem, clock, deadline=100.0)
    with pytest.raises(ff.FarmError, match="unreadable"):
        run.wait("j1")
    assert clock.t - 1000.0 <= 300


# ---- the farm node (chris-box): its own copy of the run folder and of the toolchain folder ----------------------------------------------------------

def node_runs_left(env):
    return sorted(p.name for p in env.node_runs.glob("*")) if env.node_runs.exists() else []


def node_versions(env):
    """The version folders of the node's toolchain (`<node toolchain>-v<version>`, siblings of it)."""
    return sorted(env.node_tool.parent.glob(env.node_tool.name + "-v*"))


def tool_copies(env):
    return sum(1 for l in (env.state / "ssh.log").read_text().splitlines() if "--exclude=./runs" in l)


def test_node_gets_the_toolchain_and_the_package_and_the_result_is_read_from_it(env, capsys):
    (env.tool / "runs").mkdir()
    (env.tool / "runs/pf-someone").mkdir()
    (env.tool / "pkg").mkdir()
    (env.tool / "pkg/secret.o").write_text("game bytes of another run")
    env.cfg(node_all=True, scores=[0])
    assert env.run(*env.node_args()) == 0
    cap = capsys.readouterr()
    assert "toolchain folder to chris-box" in cap.err and "on chris-box" in cap.err
    assert "node=chris-box" in cap.err and "permuter score 0" in cap.out
    (vdir,) = node_versions(env)
    assert (vdir / ".venv/bin/python").is_symlink()
    assert (vdir / "tools/decomp-permuter/permuter.py").read_text() == (env.tool / "tools/decomp-permuter/permuter.py").read_text()
    assert not (vdir / "runs").exists() and not (vdir / "pkg").exists()      # no other run's folders, no game bytes
    assert not env.node_tool.exists()                                       # the node's own toolchain folder is never replaced
    assert sorted(p.name for p in env.node_tool.parent.glob("node-toolchain*")) == [vdir.name]    # the unpack folder is gone
    assert (env.tool.parent / vdir.name.replace("node-toolchain", "toolchain")).resolve() == env.tool.resolve()    # the pinned path on the container
    assert f"PF_TOOL={env.tool}{vdir.name.removeprefix('node-toolchain')}" in " ".join(env.st()["calls"][0]["argv"])    # the job is pinned to the version
    assert env.st()["jobs"][0]["opts"]["--where"] == "any"
    assert node_runs_left(env) == [] and list(env.runs.iterdir()) == []
    assert not list(Path(os.environ.get("TMPDIR", "/tmp")).glob("permute-farm-tool-*"))


def test_the_node_toolchain_is_copied_once_and_again_when_it_differs(env, capsys):
    env.cfg(node_all=True, scores=[0])
    assert env.run(*env.node_args()) == 0 and tool_copies(env) == 1
    assert env.run(*env.node_args()) == 0 and tool_copies(env) == 1                  # identical bytes: not copied again
    (vdir,) = node_versions(env)
    (vdir / "tools/decomp-permuter/permuter.py").write_text("print('stale')\n")
    (env.tree / "tools/maspsx/maspsx.py").write_text("m2\n")                         # the tree changes: a new version
    (env.tool / "tools/maspsx/maspsx.py").write_text("m2\n")
    assert env.run(*env.node_args()) == 0 and tool_copies(env) == 2
    assert len(node_versions(env)) == 2 and vdir.exists()                            # the version of a run in flight stays
    (new,) = [v for v in node_versions(env) if v != vdir]
    assert (new / "tools/decomp-permuter/permuter.py").read_text() == FAKE_PERMUTER
    (new / "tools/decomp-permuter/permuter.py").write_text("print('drift')\n")       # a version folder edited by hand is never swapped under a job: the run says so and uses the lab machines
    assert env.run(*env.node_args()) == 0
    err = capsys.readouterr().err
    assert "is not used for this run" in err and "differs" in err


def test_the_default_nested_layout_keeps_other_runs_and_their_toolchain(env, capsys):
    """Review of 44be0f33: the node's runs folder is inside its toolchain folder, as in the default layout (`~/mml/runs`). A toolchain refresh must not touch another job's package, result or toolchain version."""
    env.node_tool = env.tmp / "node-mml"
    env.node_runs = env.node_tool / "runs"
    env.cfg(node_all=True, scores=[0])
    other = env.node_runs / "pf-0123456789abcdef"
    (other / "pkg").mkdir(parents=True)
    (other / "pkg/base.c").write_text("another run's package\n")
    (other / "result.txt").write_text("another run's result\n")
    live = env.tmp / "node-mml-vlive0000000"                                      # the version that other run uses
    (live / ".venv/bin").mkdir(parents=True)
    (live / "marker").write_text("live\n")
    old = env.tmp / "node-mml-vold00000000"                                       # a version nobody has used for days
    old.mkdir()
    os.utime(old, (time.time() - 5 * 86400,) * 2)
    (env.node_tool / "stray").parent.mkdir(exist_ok=True)
    (env.node_tool / "stray").write_text("in the toolchain folder itself\n")
    for _ in range(2):                                                            # the first run copies the toolchain, the second finds it
        assert env.run(*env.node_args()) == 0
        assert (other / "pkg/base.c").read_text() == "another run's package\n" and (other / "result.txt").exists()
        assert (live / "marker").read_text() == "live\n"
        assert (env.node_tool / "stray").exists()
        assert not old.exists()                                                   # a version unused for days goes, once a run has verified its own
    mine = [v for v in node_versions(env) if v.name not in (live.name, old.name)]
    assert len(mine) == 1 and (mine[0] / ".venv/bin/python").is_symlink()
    assert tool_copies(env) == 1
    assert "permuter score 0" in capsys.readouterr().out


def age(path, days):
    os.utime(path, (time.time() - days * 86400,) * 2, follow_symlinks=False)


def test_an_aged_toolchain_version_that_an_outstanding_run_references_is_kept(env, capsys):
    """Review of the farmhits9 range: the two-day prune must not take a version a queued or running run still uses (node folder and the container's link alike); the reference goes with its run."""
    env.cfg(node_all=True, scores=[0])
    refs = env.node_tool.parent / f".{env.node_tool.name}-refs"
    crefs = env.tool.parent / f".{env.tool.name}-refs"
    used, unused = env.node_tool.parent / (env.node_tool.name + "-vused00000000"), env.node_tool.parent / (env.node_tool.name + "-vfree00000000")
    cused, cunused = env.tool.parent / (env.tool.name + "-vused00000000"), env.tool.parent / (env.tool.name + "-vfree00000000")
    for d in (used, unused):
        d.mkdir()
        age(d, 5)
    for l in (cused, cunused):
        l.symlink_to(env.tool)
        age(l, 5)
    for r in (refs, crefs):
        r.mkdir()
        (r / "-vused00000000.pf-0123456789abcdef").write_text("")                 # another run, outstanding
        (r / "-vgone00000000.pf-0123456789abcdee").write_text("")
        age(r / "-vgone00000000.pf-0123456789abcdee", 9)                          # a run killed long ago: its reference no longer counts
    (refs / "-vold-ref0000000.pf-0123456789abcdef").write_text("")
    old = env.node_tool.parent / (env.node_tool.name + "-vgone00000000")
    old.mkdir()
    age(old, 5)
    assert env.run(*env.node_args()) == 0
    assert used.exists() and cused.is_symlink()                                    # aged, but referenced
    assert not unused.exists() and not cunused.is_symlink()                        # aged and unreferenced
    assert not old.exists()                                                        # its only reference is older than the week
    assert sorted(p.name for p in refs.iterdir() if p.name != ".lock") == ["-vold-ref0000000.pf-0123456789abcdef", "-vused00000000.pf-0123456789abcdef"]      # this run's own is gone
    assert sorted(p.name for p in crefs.iterdir() if p.name != ".lock") == ["-vused00000000.pf-0123456789abcdef"]
    assert "permuter score 0" in capsys.readouterr().out


def test_a_version_is_referenced_from_the_start_of_the_run_and_the_reference_stays_while_a_job_is_not_confirmed_cancelled(env, capsys):
    env.cfg(node_all=True, hold=True, fail_cmd=["node@box", "rm -rf -- " + str(env.node_runs)])
    assert env.run(*env.node_args(), "--deadline", "1") == 2
    (vdir,) = node_versions(env)
    refs = env.node_tool.parent / f".{env.node_tool.name}-refs"
    names = [p.name for p in refs.iterdir() if p.name != ".lock"]
    assert len(names) == 1 and names[0].startswith(vdir.name.removeprefix(env.node_tool.name) + ".pf-")      # cleanup failed: the run folder is kept, so is the reference


def test_the_prune_removes_nothing_without_flock(tmp_path):
    import subprocess
    d = tmp_path / "tc-v0000000000aa"
    d.mkdir()
    age(d, 5)
    cmd = pf.prune_cmd(str(tmp_path), "tc", "-vkeep", links=False)
    bash = subprocess.run(["bash", "-c", "command -v bash"], capture_output=True, text=True).stdout.strip()
    empty = tmp_path / "nobin"
    empty.mkdir()
    r = subprocess.run([bash, "-c", cmd], env={"PATH": str(empty)}, capture_output=True, text=True)
    assert r.returncode == 0 and d.exists()
    r = subprocess.run([bash, "-c", cmd], capture_output=True, text=True)             # with flock it goes
    assert r.returncode == 0 and not d.exists()


def test_a_job_that_runs_on_a_lab_machine_is_read_from_the_container(env, capsys):
    env.cfg(scores=[0])                                    # node_all off: the farm places the job on the lab machines
    assert env.run(*env.node_args()) == 0
    cap = capsys.readouterr()
    assert "node=fake-node" in cap.err and "permuter score 0" in cap.out
    assert node_runs_left(env) == [] and list(env.runs.iterdir()) == []                # the staged copy on the node is removed too


def test_where_local_runs_on_the_node_only(env, capsys):
    env.cfg(scores=[0])
    assert env.run(*env.node_args(), "--where", "local") == 0
    assert env.st()["jobs"][0]["opts"]["--where"] == "local" and "node=chris-box" in capsys.readouterr().err


def test_a_node_that_cannot_be_used_is_said_and_any_goes_on_with_nfs(env, capsys):
    env.cfg(scores=[0])
    env.node_cfg.write_text("{}")
    assert env.run(*env.node_args()) == 0
    cap = capsys.readouterr()
    assert "is not used for this run" in cap.err and "--where nfs" in cap.err
    assert env.st()["jobs"][0]["opts"]["--where"] == "nfs" and not env.node_tool.exists()
    assert env.run(*env.node_args(), "--where", "local") == 2
    assert "--where local" in capsys.readouterr().err


def test_a_node_cleanup_failure_is_exit_2_and_names_what_is_left(env, capsys):
    env.cfg(node_all=True, hold=True, fail_cmd=["node@box", "rm -rf -- " + str(env.node_runs)])
    assert env.run(*env.node_args(), "--deadline", "1") == 2
    err = capsys.readouterr().err
    assert "still exists" in err or "kept" in err
    assert len(node_runs_left(env)) == 1 and list(env.runs.iterdir()) == []


def test_avx2_is_opt_in_without_host_targeting(env):
    env.cfg(scores=[0])
    assert env.run() == 0
    assert env.run("--avx2") == 0
    jobs = env.st()["jobs"]
    assert "--node" not in jobs[0]["opts"] and "--avx2" not in jobs[0]["opts"]
    assert jobs[1]["opts"].get("--avx2") is True


class LostThenClockRem(ClockRem):
    """The first `farm wait` ends (exit 1: the job was lost) once the clock reaches `lost_at`; every later one only times out, like ClockRem."""

    def __init__(self, clock, lost_at):
        super().__init__(clock, started_at=0.0)
        self.lost_at, self.lost = lost_at, False

    def farm(self, cwd, cmd, timeout=None):
        if not self.lost and self.clock.t >= self.lost_at:
            self.lost = True
            return 1, "", ""
        return super().farm(cwd, cmd, timeout)


def test_a_retry_gets_what_is_left_of_the_run_budget_not_fresh_time(monkeypatch, capsys):
    """The farmhits12 review: the retry's `wait` restarted --queue-wait and --deadline. One budget (--deadline 100 + --queue-wait 50 = 150 s from the start of the run):
    the first attempt is lost at 90 s, the retry may use the 60 s that are left, and the run ends at 150 s, not at 90 + 100 s."""
    monkeypatch.setattr(pf, "WAIT_SECS", 30)
    clock = FakeClock()
    rem = LostThenClockRem(clock, lost_at=1090.0)
    run = clock_run(monkeypatch, rem, clock, deadline=100.0, queue_wait=50.0)
    run.hard_end = clock.monotonic() + 100.0 + 50.0                  # what execute sets before the first submit
    assert run.wait("j1") == 1 and rem.lost and clock.t == 1090.0   # the first attempt: lost after 90 s of its own budget
    with pytest.raises(ff.FarmError, match="run budget"):
        run.wait("j1")                                               # the retry (the fake farm has one record): its own limits would run to 1190, the budget ends it
    assert clock.t == 1150.0, clock.t


def test_the_budget_caps_deadline_and_queue_wait_together():
    ok = pf.parse(["func_80010000", "--deadline", "100000", "--queue-wait", "72800"])
    assert ok.deadline + ok.queue_wait <= pf.MAX_WAIT
    with pytest.raises(SystemExit):
        pf.parse(["func_80010000", "--deadline", "100000", "--queue-wait", "72801"])
    with pytest.raises(SystemExit):
        pf.parse(["func_80010000", "--queue-wait", str(pf.MAX_WAIT)])        # --deadline defaults to --time + 30 min: together over the cap


# ---- --collect: a result outlives the client ----

TOKEN = "0123456789abcdef"


def make_run(base, token=TOKEN, scores=(30, 0), job=True, func="func_X", note="j0000002", ago_days=0):
    """A run folder as a farm job leaves it (`pf-<token>/pkg` with the permuter's outputs, the log and job.txt) plus the client's run.txt."""
    d = base / f"pf-{token}"
    pkg = d / "pkg"
    pkg.mkdir(parents=True)
    (pkg / "settings.toml").write_text(f'func_name = "{func}"\n')
    (pkg / "base.c").write_text("game code, never fetched\n")
    for s in scores:
        o = pkg / f"output-{s}-1"
        o.mkdir()
        (o / "source.c").write_text(f"int f(void) {{ return {s}; }}\n")
        (o / "score.txt").write_text(str(s))
        (o / "diff.txt").write_text("d")
    (pkg / "permuter.log").write_text("base score = 60\n")
    if job:
        (pkg / "job.txt").write_text("node=fake cpus=8 rc=0 secs=90 peak_kb=1\n")
    if note:
        (d / "run.txt").write_text(f"job={note} attempt=1\n")
    if ago_days:
        for p in [d, *d.rglob("*")]:
            age(p, ago_days)
    return d


def add_record(env, job="j0000002", token=TOKEN, key=None, ended=None):
    st = env.st()
    st.setdefault("jobs", []).append({"id": job, "key": key or f"mml-pm-{token}-a1", "state": "done", "active": False, "cwd": str(env.runs / f"pf-{token}"),
                                      "node": "fake-node", "submitted": ended or time.time(), "ended": ended or time.time()})
    (env.state / "state.json").write_text(json.dumps(st))


def collect(env, *extra):
    argv = [*extra, "--runs-dir", str(env.runs), "--ssh", "ssh", "--remote", "me@fake", *(() if "--where" in extra else ("--where", "nfs"))]
    return pf.legacy_main(argv, root=env.tmp)


def test_collect_by_the_farms_record_lands_in_the_prepared_folder(env, capsys):
    make_run(env.runs)
    add_record(env)
    assert collect(env, "--collect", "j0000002") == 0
    cap = capsys.readouterr()
    assert cap.out.strip() == "func_X j0000002 score 0"
    assert (env.pkg / "output-0-1/source.c").read_text() == "int f(void) { return 0; }\n"
    assert (env.pkg / "output-30-1/score.txt").exists() and (env.pkg / "job.txt").exists() and (env.pkg / "permuter.log").exists()
    assert (env.pkg / "base.c").read_text() == "int f(void) { return 1; }\n"          # the package's own base.c is not the run's
    assert not (env.pkg / "run.txt").exists() and (env.runs / f"pf-{TOKEN}").is_dir()   # collecting changes nothing on the farm
    assert "best output-0-1" in cap.err


def test_collect_finds_a_job_the_farm_forgot_by_the_run_folders_note(env, capsys):
    make_run(env.runs, note="j0000009")
    assert collect(env, "--collect", "j0000009") == 0
    assert capsys.readouterr().out.strip() == "func_X j0000009 score 0"


def test_collect_a_folder_name_and_several_jobs_at_once(env, capsys):
    make_run(env.runs)
    make_run(env.runs, token="fedcba9876543210", scores=(12,), note="j0000003")
    assert collect(env, "--collect", f"pf-{TOKEN}", "j0000003") == 0
    assert capsys.readouterr().out.splitlines() == ["func_X j0000002 score 0", "func_X j0000003 score 12"]
    assert (env.pkg / "output-12-1/source.c").exists()


def test_collect_says_a_gone_or_unknown_job_and_goes_on(env, capsys):
    make_run(env.runs)
    add_record(env, job="j0000005", token="aaaaaaaaaaaaaaaa")        # the record is kept, the folder was deleted
    assert collect(env, "--collect", "j0000005", "j0000002", "j0000777") == 1
    cap = capsys.readouterr()
    assert cap.out.strip() == "func_X j0000002 score 0"
    assert "job j0000005: gone" in cap.err and "job j0000777: unknown" in cap.err


def test_collect_a_running_job_is_partial_and_no_output_is_none(env, capsys):
    make_run(env.runs, job=False, scores=(25,))
    make_run(env.runs, token="fedcba9876543210", scores=(), note="j0000003")
    assert collect(env, "--collect", "j0000002", "j0000003") == 0
    out = capsys.readouterr().out.splitlines()
    assert out == ["func_X j0000002 score 25 partial", "func_X j0000003 score none"]


def test_collect_out_dir_and_a_clash_is_labelled_not_overwritten(results, tmp_path):
    results(JOB, [30, 0])
    results(JOB2, [0], body="return 99;")
    out = tmp_path / "answers"
    assert pf.main(["--collect", JOB, JOB2, "--out", str(out)], root=tmp_path) == 0
    assert (out / "output-0-1/source.c").read_text() == "int f(void) { return 0; }\n"
    assert (out / f"output-0-1.{JOB2}/source.c").read_text() == "int f(void) { return 99; }\n"
    assert (out / "job.txt").read_text() == f"job={JOB}\n" and (out / f"job.{JOB2}.txt").read_text() == f"job={JOB2}\n"
    before = {p: p.read_bytes() for p in out.rglob("*") if p.is_file()}
    assert pf.main(["--collect", JOB, "--out", str(out)], root=tmp_path) == 0             # the same bytes again: nothing new
    assert {p: p.read_bytes() for p in out.rglob("*") if p.is_file()} == before
    got = {"permuter.log": b"first\n", "output-0-1/source.c": b"int f(void) { return 0; }\n"}
    assert pf.write_results(got, out, label=JOB2) == [out / "permuter.log"]
    assert pf.write_results({"permuter.log": b"second\n"}, out, label=JOB2) == [out / f"permuter.{JOB2}.log"]
    assert (out / "permuter.log").read_bytes() == b"first\n"


def test_collect_reads_the_nodes_copy_when_only_it_has_the_finished_result(env, capsys):
    make_run(env.runs, job=False, scores=(30,))
    make_run(env.node_runs, scores=(30, 0))
    add_record(env)
    assert collect(env, "--collect", "j0000002", *env.node_args()) == 0
    assert capsys.readouterr().out.strip() == "func_X j0000002 score 0"
    assert (env.pkg / "output-0-1/source.c").exists()


def test_collect_all_since_takes_the_runs_that_ended_after_the_date(env, capsys):
    make_run(env.runs, ago_days=3)
    make_run(env.runs, token="fedcba9876543210", scores=(7,), note="j0000003")
    add_record(env, job="j0000003", token="fedcba9876543210")
    add_record(env, job="j0000004", token="bbbbbbbbbbbbbbbb", key="other-job", ended=time.time())      # not a permuter job
    since = (datetime.datetime.now() - datetime.timedelta(days=1)).strftime("%Y-%m-%d")
    assert collect(env, "--collect-all", "--since", since) == 0
    assert capsys.readouterr().out.splitlines() == ["func_X j0000003 score 7"]
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 0
    assert capsys.readouterr().out.splitlines() == ["func_X j0000002 score 0", "func_X j0000003 score 7"]


def test_collect_all_with_nothing_new_is_ok(env, capsys):
    assert collect(env, "--collect-all", "--since", "2099-01-01") == 0
    assert "no permuter run since 2099-01-01 00:00" in capsys.readouterr().err


@pytest.mark.parametrize("bad", [["--collect"], ["--collect", "J!"], ["--collect", "func_X"], ["--collect", "j0000002", "func_X"], ["--collect-all"],
                                 ["--collect-all", "--since", "yesterday"], ["--since", "2026-10-01"], ["--collect", "j0000002", "--collect-all", "--since", "2026-10-01"],
                                 ["--collect-all", "--since", "2026-10-01T00:00+02:00"], ["--collect", "pf-../../x"], [],
                                 ["--collect", "j0000002", "--workdir", "/tmp/w"]])
def test_collect_bad_arguments(bad):
    with pytest.raises(SystemExit) as e:
        pf.parse(bad)
    assert e.value.code == 2


def test_collect_a_run_folder_with_a_bad_function_name_is_refused(env, capsys):
    make_run(env.runs, func="x; rm -rf /")
    assert collect(env, "--collect", "j0000002") == 2
    assert "no usable settings.toml" in capsys.readouterr().err


def test_the_run_prints_the_job_and_the_collect_line_and_keeps_a_note(env, capsys):
    env.cfg(scores=[0])
    assert env.run() == 0
    err = capsys.readouterr().err
    job = env.st()["jobs"][0]["id"]
    assert f"collect it later, even if this client is gone: .venv/bin/python tools/permute_farm.py --collect {job}" in err
    assert "--runs-dir" in err                                                   # the test uses a non-default folder: the line names it


def test_a_failed_fetch_keeps_the_run_folder_for_collect(env, capsys, monkeypatch):
    env.cfg(scores=[0])
    real = pf.fetch_pkg

    def boom(rem, cwd, dest=None):
        raise ff.FarmError("link down")
    monkeypatch.setattr(pf, "fetch_pkg", boom)
    assert env.run() == 2
    err = capsys.readouterr().err
    job = env.st()["jobs"][0]["id"]
    assert "could not be fetched" in err and f"--collect {job}" in err
    [folder] = list(env.runs.iterdir())
    assert (folder / "pkg/output-0-1/source.c").exists() and f"job={job} attempt=1" in (folder / "run.txt").read_text()
    monkeypatch.setattr(pf, "fetch_pkg", real)
    assert collect(env, "--collect", job) == 0
    assert capsys.readouterr().out.strip() == f"func_X {job} score 0"


def test_the_prune_keeps_a_finished_result_for_days_and_drops_an_unfinished_folder_after_12_hours(env, capsys):
    done = make_run(env.runs, ago_days=2)
    stale = make_run(env.runs, token="fedcba9876543210", job=False, note="j0000003")
    old_done = make_run(env.runs, token="aaaaaaaaaaaaaaaa", ago_days=20, note="j0000004")
    age(stale, 1)
    for p in stale.rglob("*"):
        age(p, 1)
    env.cfg(scores=[0])
    assert env.run() == 0
    assert done.is_dir() and not stale.exists() and not old_done.exists()



def stale_run(env, token, note=None, made_days=None, base=None):
    """An unfinished run folder a day old (over the 12-hour sweep age), with run.txt naming `note` and, with `made_days`, the pfjob.sh its unpacking left (in `base`, else the container's runs)."""
    d = make_run(env.runs if base is None else base, token=token, job=False, note=note)
    if made_days is not None:
        (d / "pfjob.sh").write_text("#!/bin/sh\n")
        age(d / "pfjob.sh", made_days)
    for p in [d, *d.rglob("*")]:
        if p.name != "pfjob.sh":
            age(p, 1)
    return d


def farm_jobs(env, *recs, fill=0, fill_days=0):
    """Records in the double's farm, oldest first, then `fill` newer ended jobs of other runs (submitted `fill_days` ago) that push them past a capped `ls`."""
    st = env.st()
    t = time.time() - fill_days * 86400
    jobs = st.setdefault("jobs", [])
    jobs.extend(recs)
    jobs.extend({"id": f"f{i:07d}", "key": f"mml-ft-other-{i}", "state": "done", "active": False, "cwd": "/elsewhere", "node": "n", "submitted": t, "ended": t}
                for i in range(fill))
    st["next"] = 100
    (env.state / "state.json").write_text(json.dumps(st))


def test_the_prune_never_sweeps_a_busy_run_whose_job_is_past_the_ls_cap(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)                  # the tool's cap, matched to the double's
    busy = stale_run(env, "fedcba9876543210", note="j0000003", made_days=2)
    farm_jobs(env, {"id": "j0000003", "key": "mml-pm-fedcba9876543210-a1", "state": "running", "active": True, "cwd": str(busy), "node": "n",
                    "submitted": time.time() - 2 * 86400}, fill=3)
    env.cfg(scores=[0], ls_all_cap=2)
    assert env.run() == 0
    calls = [c["argv"] for c in env.st()["calls"]]
    assert busy.is_dir()                                                   # its job ran on, past the `ls -a` cap: `farm status` found it
    assert ["status", "j0000003", "--json"] in calls and ["ls", "-a", "--json"] in calls
    assert not any(c[0] == "ls" and "-a" not in c for c in calls)          # no capped plain `ls` is read


def test_the_prune_keeps_a_folder_it_cannot_place_past_the_ls_cap_and_says_so(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)                  # the tool's cap, matched to the double's
    unknown = stale_run(env, "fedcba9876543210")                          # no job recorded, no pfjob.sh: the full list cannot clear it
    farm_jobs(env, fill=3)
    env.cfg(scores=[0], ls_all_cap=2)
    assert env.run() == 0
    assert unknown.is_dir()
    assert f"stale run folder {unknown.name} kept: cannot tell whether a farm job still uses it" in capsys.readouterr().err


def test_the_prune_sweeps_folders_past_the_ls_cap_that_it_can_clear(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)                  # the tool's cap, matched to the double's
    young = stale_run(env, "aaaaaaaaaaaaaaaa", made_days=1)               # made a day after the list's oldest submit: any job of it would be listed
    marked = make_run(env.runs, token="cccccccccccccccc", note="j0000005", ago_days=20)    # its last job's end marker (pkg/job.txt) is 20 days old
    farm_jobs(env, {"id": "j0000005", "key": "mml-pm-cccccccccccccccc-a1", "state": "done", "active": False, "cwd": str(marked), "node": "n",
                    "submitted": time.time() - 21 * 86400}, fill=3, fill_days=2)
    env.cfg(scores=[0], ls_all_cap=2)
    assert env.run() == 0
    assert not young.exists() and not marked.exists()
    assert "kept" not in capsys.readouterr().err


def test_the_prune_keeps_a_folder_past_the_ls_cap_whose_recorded_jobs_all_ended(env, capsys, monkeypatch):
    """Review of m7-farmls1 [P1]: run.txt ids are best effort, so ended (or forgotten) recorded jobs never prove a folder free past the cap."""
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)
    forgotten = stale_run(env, "fedcba9876543210", note="j0000003", made_days=3)  # its job is gone from the farm (`status` says null)
    ended = stale_run(env, "bbbbbbbbbbbbbbbb", note="j0000005", made_days=3)      # the farm still holds its ended record, past the cap
    farm_jobs(env, {"id": "j0000005", "key": "mml-pm-bbbbbbbbbbbbbbbb-a1", "state": "done", "active": False, "cwd": str(ended), "node": "n",
                    "submitted": time.time() - 3 * 86400}, fill=3, fill_days=2)
    env.cfg(scores=[0], ls_all_cap=2)
    assert env.run() == 0
    assert forgotten.is_dir() and ended.is_dir()
    err = capsys.readouterr().err
    assert f"stale run folder {forgotten.name} kept" in err and f"stale run folder {ended.name} kept" in err


def retried_copies(env, node_note=None):
    """A run folder in both copies (container and node), made 3 days ago, whose run.txt records only the ended first attempt j0000003 (the node's,
    with `node_note`, records that id too): its retry j0000004 still runs, past the capped `ls`, and neither copy has pkg/job.txt."""
    token = "fedcba9876543210"
    cont = stale_run(env, token, note="j0000003", made_days=3)
    node = stale_run(env, token, note="j0000003", made_days=3, base=env.node_runs)
    if node_note:
        with open(node / "run.txt", "a") as f:
            f.write(f"job={node_note} attempt=2\n")
    farm_jobs(env, {"id": "j0000003", "key": f"mml-pm-{token}-a1", "state": "lost", "active": False, "cwd": str(cont), "node": "n",
                    "submitted": time.time() - 3 * 86400},
              {"id": "j0000004", "key": f"mml-pm-{token}-a2", "state": "running", "active": True, "cwd": str(cont), "node": "n",
               "submitted": time.time() - 3 * 86400 + 60}, fill=3)
    return cont, node


def test_the_prune_keeps_both_copies_while_an_unrecorded_retry_runs_past_the_ls_cap(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)
    cont, node = retried_copies(env)
    env.cfg(scores=[0], node_all=True, ls_all_cap=2)
    assert env.run(*env.node_args()) == 0
    assert cont.is_dir() and node.is_dir()                                 # the ended first attempt alone proves nothing
    assert f"stale run folder {cont.name} kept" in capsys.readouterr().err


def test_the_prune_keeps_both_copies_when_only_the_node_copy_records_the_live_retry(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)
    cont, node = retried_copies(env, node_note="j0000004")
    env.cfg(scores=[0], node_all=True, ls_all_cap=2)
    assert env.run(*env.node_args()) == 0
    assert cont.is_dir() and node.is_dir()                                 # the node's id makes the container's copy busy too
    assert ["status", "j0000004", "--json"] in [c["argv"] for c in env.st()["calls"]]


def test_the_prune_sweeps_both_copies_of_a_finished_run_past_the_ls_cap(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)
    token = "fedcba9876543210"
    cont = make_run(env.runs, token=token, note="j0000003", ago_days=20)   # both copies' end markers are 20 days old
    node = make_run(env.node_runs, token=token, note="j0000003", ago_days=20)
    young = stale_run(env, "aaaaaaaaaaaaaaaa", made_days=1)               # full coverage: made after the list's oldest submit
    young_node = stale_run(env, "aaaaaaaaaaaaaaaa", made_days=1, base=env.node_runs)
    farm_jobs(env, {"id": "j0000003", "key": f"mml-pm-{token}-a1", "state": "done", "active": False, "cwd": str(cont), "node": "n",
                    "submitted": time.time() - 21 * 86400}, fill=3, fill_days=2)
    env.cfg(scores=[0], node_all=True, ls_all_cap=2)
    assert env.run(*env.node_args()) == 0
    assert not cont.exists() and not node.exists() and not young.exists() and not young_node.exists()
    assert "kept" not in capsys.readouterr().err


def test_the_prune_keeps_both_copies_while_one_is_young(env, capsys):
    token = "fedcba9876543210"
    cont = stale_run(env, token, note="j0000003")                         # a day old, unfinished: alone it would go
    node = make_run(env.node_runs, token=token, note="j0000003", ago_days=2)   # the node's copy ended 2 days ago: its result stays for --collect
    env.cfg(scores=[0], node_all=True)
    assert env.run(*env.node_args()) == 0
    assert cont.is_dir() and node.is_dir()


def test_the_prune_keeps_everything_when_one_copy_cannot_be_listed(env, capsys):
    cont = stale_run(env, "fedcba9876543210", note="j0000003")
    env.cfg(scores=[0], node_all=True, fail_cmd=["node@box", "for d in pf-*"])
    assert env.run(*env.node_args()) == 0
    assert cont.is_dir()
    assert "cannot list the run folders on chris-box" in capsys.readouterr().err


def no_node_tool_args(env):
    """`--where any` on the fake node without --node-tool-dir: its runs folder does not end like the container's, so the node setup fails while its config still reads."""
    return ["--where", "any", "--node-host", "node@box", "--node-config", str(env.node_cfg), "--node-runs-dir", str(env.node_runs)]


@pytest.mark.parametrize("how", ["nfs", "failed-setup"])
def test_a_run_off_the_node_still_sweeps_both_copies_of_an_old_run(env, capsys, how):
    token = "fedcba9876543210"
    cont = stale_run(env, token, note="j0000003")
    node = stale_run(env, token, note="j0000003", base=env.node_runs)    # both a day old and unfinished, the farm knows no such job: both go
    env.cfg(scores=[0])
    assert env.run(*(() if how == "nfs" else no_node_tool_args(env))) == 0
    err = capsys.readouterr().err
    assert ("is not used for this run" in err) == (how == "failed-setup")
    assert not cont.exists() and not node.exists() and "kept" not in err


@pytest.mark.parametrize("how", ["nfs", "failed-setup"])
def test_a_run_off_the_node_keeps_both_copies_while_the_nodes_is_young(env, capsys, how):
    token = "fedcba9876543210"
    cont = stale_run(env, token, note="j0000003")                         # alone it would go
    node = make_run(env.node_runs, token=token, note="j0000003", ago_days=2)   # the node's copy holds a 2-day-old result
    env.cfg(scores=[0])
    assert env.run(*(() if how == "nfs" else no_node_tool_args(env))) == 0
    assert ("is not used for this run" in capsys.readouterr().err) == (how == "failed-setup")
    assert cont.is_dir() and node.is_dir()


@pytest.mark.parametrize("how", ["nfs", "failed-setup"])
@pytest.mark.parametrize("unreadable", ["listing", "unreachable", "config"])
def test_a_run_off_the_node_keeps_both_copies_when_the_nodes_cannot_be_read(env, capsys, how, unreadable):
    token = "fedcba9876543210"
    cont = stale_run(env, token, note="j0000003")
    node = stale_run(env, token, note="j0000003", base=env.node_runs)    # both old: only the unread node side keeps them
    if unreadable == "listing":
        env.cfg(scores=[0], fail_cmd=["node@box", "for d in pf-*"])
    elif unreadable == "unreachable":
        env.cfg(scores=[0], down={"host": "node@box", "times": -1, "rc": 255, "err": "ssh: connect to host box port 22: Connection refused"})
    else:
        env.cfg(scores=[0])
        env.node_cfg.write_text("{}")
    assert env.run(*(() if how == "nfs" else no_node_tool_args(env))) == 0
    err = capsys.readouterr().err
    want = "cannot list the run folders on chris-box" if unreadable == "listing" else "cannot inspect the node chris-box's copy"
    assert want in err and "every stale run folder kept" in err
    assert cont.is_dir() and node.is_dir()


def test_a_retry_that_cannot_clear_the_old_end_marker_is_not_submitted(env, capsys):
    env.cfg(lost=True, scores=[0], fail_cmd=["me@fake", "permuter.log job.txt"])
    assert env.run() == 2
    assert "no retry" in capsys.readouterr().err
    assert [j["key"][-3:] for j in env.st()["jobs"]] == ["-a1"]


def test_the_prune_keeps_every_folder_when_the_farm_list_fails(env, capsys):
    stale = stale_run(env, "fedcba9876543210", note="j0000003", made_days=2)
    env.cfg(scores=[0], ls_fail=True)                                     # the first `ls` fails; the run's own calls later succeed
    assert env.run() == 0
    assert stale.is_dir()
    assert "cannot read the farm's jobs" in capsys.readouterr().err


def test_collect_finds_a_job_past_the_ls_cap_by_farm_status(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "LS_ALL_CAP", 2)                  # the tool's cap, matched to the double's
    make_run(env.runs, note=None)                                          # no run.txt line: only the farm can name the folder
    add_record(env)
    farm_jobs(env, fill=3)
    env.cfg(ls_all_cap=2)
    assert collect(env, "--collect", "j0000002") == 0
    assert capsys.readouterr().out.strip().endswith("score 0")
    assert ["status", "j0000002", "--json"] in [c["argv"] for c in env.st()["calls"]]


# ---- --collect: errors that leave the result incomplete, local failures, the recovery line ----

def test_a_local_write_failure_keeps_both_remote_run_folders(results, tmp_path, capsys, monkeypatch):
    kept = [results(JOB, [0]), results(JOB2, [5])]
    real = pf.write_results

    def full_disk(got, dest, label=None):
        raise OSError(28, "No space left on device")
    monkeypatch.setattr(pf, "write_results", full_disk)
    for job in (JOB, JOB2):
        assert pf.main(["--collect", job], root=tmp_path) == 2
        assert "cannot write the results" in (err := capsys.readouterr().err) and "No space left" in err
    assert (kept[0] / "output-0-1/source.c").exists() and (kept[1] / "output-5-1/source.c").exists()
    monkeypatch.setattr(pf, "write_results", real)
    assert pf.main(["--collect", JOB, JOB2], root=tmp_path) == 0                            # the kept folders still give the results
    out = capsys.readouterr().out
    assert "score 0" in out and "score 5" in out


def test_out_naming_a_file_keeps_the_run_folder_and_exits_2(results, tmp_path, capsys):
    kept = results(JOB, [0])
    blocker = tmp_path / "afile"
    blocker.write_text("x")
    assert pf.main(["--collect", JOB, "--out", str(blocker)], root=tmp_path) == 2
    assert "cannot write the results" in capsys.readouterr().err
    assert (kept / "output-0-1/source.c").exists() and blocker.read_text() == "x"


def test_a_bad_result_archive_keeps_the_run_folder(env, capsys, monkeypatch):
    env.cfg(scores=[0])
    real = ff.Remote.run

    def junk(self, cmd, *a, **kw):
        rc, blob, err = real(self, cmd, *a, **kw)
        return (rc, b"this is not a tar archive" * 50, err) if "tar -cf - $(ls -d output-*" in cmd else (rc, blob, err)
    monkeypatch.setattr(ff.Remote, "run", junk)
    assert env.run() == 2
    assert "cannot read the result archive" in capsys.readouterr().err
    [folder] = list(env.runs.iterdir())
    assert (folder / "pkg/output-0-1/source.c").exists()


def test_collect_does_not_call_the_staging_package_a_partial_result_when_the_node_is_unreadable(env, capsys):
    make_run(env.runs, job=False, scores=())                       # the container only has the untouched staging package
    make_run(env.node_runs, scores=(30, 0))                        # the finished result is on the node, which cannot be reached
    env.node_cfg.write_text("{}")
    assert collect(env, "--collect", f"pf-{TOKEN}", *env.node_args()) == 2
    cap = capsys.readouterr()
    assert cap.out == "" and "incomplete" in cap.err and not (env.pkg / "output-0-1").exists()


def test_collect_does_not_report_success_when_the_nodes_fetch_fails(env, capsys, monkeypatch):
    make_run(env.runs, job=False, scores=())
    make_run(env.node_runs, scores=(30, 0))
    real = pf.fetch_pkg

    def flaky(rem, cwd, dest=None):
        if cwd.startswith(str(env.node_runs)):
            raise ff.FarmError("link down")
        return real(rem, cwd, dest)
    monkeypatch.setattr(pf, "fetch_pkg", flaky)
    assert collect(env, "--collect", f"pf-{TOKEN}", *env.node_args()) == 2
    cap = capsys.readouterr()
    assert cap.out == "" and "link down" in cap.err and "incomplete" in cap.err


def test_collect_a_finished_result_is_fine_when_only_the_node_is_down(env, capsys):
    make_run(env.runs)
    env.node_cfg.write_text("{}")
    assert collect(env, "--collect", f"pf-{TOKEN}", *env.node_args()) == 0
    assert capsys.readouterr().out.strip() == "func_X j0000002 score 0"


def test_collect_a_missing_folder_is_not_gone_when_a_side_could_not_be_searched(env, capsys):
    env.node_cfg.write_text("{}")
    assert collect(env, "--collect", f"pf-{TOKEN}", *env.node_args()) == 2
    assert "gone" not in capsys.readouterr().err


def test_collect_all_is_exit_2_when_the_search_failed_and_nothing_else_is_known(env, capsys):
    env.node_cfg.write_text("{}")                                   # the node cannot be listed, the farm's records are empty
    assert collect(env, "--collect-all", "--since", "2000-01-01", *env.node_args()) == 2
    err = capsys.readouterr().err
    assert "incomplete" in err and "no permuter run" not in err


def test_collect_all_is_exit_2_when_listing_a_side_raises(env, capsys, monkeypatch):
    make_run(env.runs)
    real = ff.Remote.text

    def broken(self, cmd, *a, **kw):
        if "-newermt" in cmd:
            raise ff.FarmError("ssh died")
        return real(self, cmd, *a, **kw)
    monkeypatch.setattr(ff.Remote, "text", broken)
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    assert "ssh died" in capsys.readouterr().err


def test_collect_all_is_exit_2_when_the_listing_reports_a_failure_without_raising(env, capsys, monkeypatch):
    real = ff.Remote.text

    def masked(self, cmd, *a, **kw):
        if "-newermt" in cmd:
            return 1, "", "find: ./pf-0123456789abcdef: Permission denied"
        return real(self, cmd, *a, **kw)
    monkeypatch.setattr(ff.Remote, "text", masked)
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    err = capsys.readouterr().err
    assert "Permission denied" in err and "incomplete" in err and "no permuter run" not in err


def test_collect_all_keeps_the_runs_a_failing_listing_did_print(env, capsys, monkeypatch):
    make_run(env.runs)
    real = ff.Remote.text

    def partial(self, cmd, *a, **kw):
        rc, out, err = real(self, cmd, *a, **kw)
        return (1, out, "find: ./pf-ffffffffffffffff: Permission denied") if "-newermt" in cmd else (rc, out, err)
    monkeypatch.setattr(ff.Remote, "text", partial)
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    assert capsys.readouterr().out.splitlines() == ["func_X j0000002 score 0"]


def test_collect_all_is_exit_2_when_cd_into_the_runs_directory_fails(env, capsys):
    if os.geteuid() == 0:
        pytest.skip("root reads every directory")
    env.runs.mkdir()
    env.runs.chmod(0o000)
    try:
        assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    finally:
        env.runs.chmod(0o755)
    err = capsys.readouterr().err
    assert "failed (exit 3)" in err and "no permuter run" not in err


def test_collect_all_is_exit_2_when_an_ancestor_of_the_runs_directory_is_not_searchable(env, capsys):
    if os.geteuid() == 0:
        pytest.skip("root reads every directory")
    parent = env.tmp / "locked"
    (parent / "runs").mkdir(parents=True)
    parent.chmod(0o000)
    try:
        env.runs = parent / "runs"
        assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    finally:
        parent.chmod(0o755)
    err = capsys.readouterr().err
    assert "failed (exit 4)" in err and "Permission denied" in err and "no permuter run" not in err


def test_collect_all_is_exit_2_when_the_inaccessible_path_itself_says_no_such_file_or_directory(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "PATH_RE", re.compile(r"^/.+$"))        # the CLI takes plain names only; the lookup must not depend on that
    if os.geteuid() == 0:
        pytest.skip("root reads every directory")
    parent = env.tmp / "No such file or directory"
    (parent / "runs").mkdir(parents=True)
    parent.chmod(0o000)
    try:
        env.runs = parent / "runs"
        assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    finally:
        parent.chmod(0o755)
    err = capsys.readouterr().err
    assert "failed (exit 4)" in err and "no permuter run" not in err


def test_collect_all_with_an_absent_runs_directory_under_a_searchable_parent_is_exit_0_even_when_named_like_an_error(env, capsys, monkeypatch):
    monkeypatch.setattr(ff, "PATH_RE", re.compile(r"^/.+$"))
    (env.tmp / "Permission denied").mkdir()
    env.runs = env.tmp / "Permission denied" / "runs"
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 0
    assert "no permuter run since" in capsys.readouterr().err


def test_collect_all_with_a_dangling_symlink_as_runs_directory_is_exit_2(env, capsys):
    env.runs.symlink_to(env.tmp / "nowhere")
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    assert "failed (exit 3)" in capsys.readouterr().err


def test_collect_all_with_an_unreadable_run_folder_is_exit_2(env, capsys):
    if os.geteuid() == 0:
        pytest.skip("root reads every directory")
    make_run(env.runs)
    make_run(env.runs, token="fedcba9876543210")
    bad = env.runs / "pf-fedcba9876543210"
    bad.chmod(0o000)
    try:
        assert collect(env, "--collect-all", "--since", "2000-01-01") == 2
    finally:
        bad.chmod(0o755)
    assert "failed (exit 1)" in capsys.readouterr().err


def test_collect_all_with_an_absent_runs_directory_is_a_clean_empty_result(env, capsys):
    assert not env.runs.exists()
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 0
    err = capsys.readouterr().err
    assert "no permuter run since 2000-01-01 00:00" in err and "incomplete" not in err


def test_collect_all_with_no_run_folder_in_the_runs_directory_is_a_clean_empty_result(env, capsys):
    env.runs.mkdir()
    assert collect(env, "--collect-all", "--since", "2000-01-01") == 0
    assert "no permuter run since" in capsys.readouterr().err


def test_the_recovery_line_round_trips_every_location_option(env):
    argv = ["func_X", "--runs-dir", "/farm/home/x/runs", "--remote", "me@other", "--ssh", "ssh -p 2222 -i 'my key'", "--where", "local", "--node-host", "n@h",
            "--node-name", "box2", "--node-config", "/etc/my node.json", "--node-runs-dir", "/data/runs", "--version", "eu", "--out", "/tmp/an out"]
    a = pf.parse(argv)
    line = pf.collect_line(a, "j0000007")
    toks = shlex.split(line)
    assert toks[:4] == [".venv/bin/python", "tools/permute_farm.py", "--collect", "j0000007"]
    b = pf.parse(toks[2:])
    for opt in ("remote", "runs_dir", "ssh", "where", "node_host", "node_name", "node_config", "node_runs_dir", "version", "out"):
        assert getattr(b, opt) == getattr(a, opt), opt
    assert b.collect == ["j0000007"]


def test_the_recovery_line_of_a_default_run_names_nothing_extra():
    a = pf.parse(["func_X"])
    assert pf.collect_line(a, "j0000007") == ".venv/bin/python tools/permute_farm.py --collect j0000007"


def test_workdir_is_passed_to_prepare(env):
    env.cfg(scores=[0])
    assert env.run("--workdir", "/somewhere/w1") == 0
    assert env.prepared == ["/somewhere/w1"]
    assert env.run() == 0
    assert env.prepared[-1] is None                        # no --workdir: prepare's own default folder


def test_a_relative_workdir_reaches_prepare_absolute(env, tmp_path, monkeypatch):
    """Finding 5 (permsweep1 review): `--workdir` relative to the caller's cwd is made absolute before prepare builds import.py's paths."""
    env.cfg(scores=[0])
    monkeypatch.chdir(tmp_path)
    assert env.run("--workdir", "rel/w1") == 0
    assert env.prepared == [str(tmp_path / "rel/w1")]


def signal_during_fetch(monkeypatch, fail_again=False):
    """SIGTERM arrives while the client fetches the result of a job that has already ended `done` (permsweep1fix review finding 2): the first fetch
    sees the signal and raises Cancelled; with `fail_again` the rescue's fetch fails too."""
    orig, calls = pf.Run.fetch, []

    def fetch(self, dest, node=False):
        calls.append(self.rem.cancellable)
        if len(calls) == 1:
            self.rem.sig.num = signal.SIGTERM
            raise ff.Cancelled()
        if fail_again:
            raise ff.FarmError("cannot fetch the results: ssh dropped")
        return orig(self, dest, node)
    monkeypatch.setattr(pf.Run, "fetch", fetch)
    return calls


def test_a_signal_after_the_job_ended_done_keeps_its_result(env, capsys, monkeypatch):
    env.cfg(scores=[12, 0])
    calls = signal_during_fetch(monkeypatch)
    assert env.run() == 0
    err, out = capsys.readouterr()[::-1]
    assert "ended done: its result was fetched" in err and "permute_farm: cancelled" not in err
    assert "permuter score 0" in out and (env.pkg / "output-0-1/source.c").exists()
    st = env.st()
    assert st["cancels"] == [] and st["jobs"][0]["state"] == "done"
    assert calls == [True, False]                       # the rescue's fetch is not cut short by the signal
    assert list(env.runs.iterdir()) == []               # the result is safe: the run folder goes as on any end


def test_a_signal_after_the_job_ended_done_and_a_failed_fetch_keeps_the_folder(env, capsys, monkeypatch):
    env.cfg(scores=[0])
    signal_during_fetch(monkeypatch, fail_again=True)
    assert env.run() == 2
    err = capsys.readouterr().err
    assert "run folder is kept for `--collect`" in err and "permute_farm: cancelled" not in err
    assert env.st()["cancels"] == []
    (run,) = list(env.runs.iterdir())
    assert (run / "pkg/job.txt").exists() and (run / "pkg/output-0-1/source.c").exists()


def test_a_signal_while_the_job_is_active_still_cancels_it(env, capsys, monkeypatch):
    env.cfg(hold=True)
    orig = pf.Run.wait

    def wait(self, job):
        self.rem.sig.num = signal.SIGTERM
        return orig(self, job)
    monkeypatch.setattr(pf.Run, "wait", wait)
    assert env.run() == 130
    err = capsys.readouterr().err
    assert "permute_farm: cancelled" in err and "kept" not in err
    st = env.st()
    assert st["cancels"] == [st["jobs"][0]["id"]] and list(env.runs.iterdir()) == []


def test_a_job_that_ends_done_between_the_rescue_and_the_cleanup_keeps_its_result(env, capsys, monkeypatch):
    """permsweep1fix3 finding 2: the rescue reads the job still `running`, then it ends done before the cleanup's active-only query (which then
    has nothing to cancel). The cleanup reads the final state again before it deletes anything: `done` keeps the run folder for `--collect`."""
    env.cfg(scores=[0])
    orig_wait, orig_record, stale = pf.Run.wait, pf.Run.record, []

    def wait(self, job):
        rc = orig_wait(self, job)                       # the job runs to its end (done) ...
        self.rem.sig.num = signal.SIGTERM
        stale.append(1)
        raise ff.Cancelled()                            # ... and the signal arrives as the wait returns

    def record(self, job):
        rec = orig_record(self, job)
        if stale:
            stale.clear()
            return dict(rec, state="running", active=True)   # the rescue's read: still running
        return rec
    monkeypatch.setattr(pf.Run, "wait", wait)
    monkeypatch.setattr(pf.Run, "record", record)
    assert env.run() == 2
    err = capsys.readouterr().err
    assert "ended done after the signal" in err and "run folder is kept for `--collect`" in err and "permute_farm: cancelled" not in err
    st = env.st()
    assert st["cancels"] == [] and st["jobs"][0]["state"] == "done"
    (run,) = list(env.runs.iterdir())
    assert (run / "pkg/job.txt").exists() and (run / "pkg/output-0-1/source.c").exists()


def test_a_job_whose_final_state_cannot_be_read_after_the_signal_keeps_its_folder(env, capsys, monkeypatch):
    """permsweep1fix3 finding 2, uncertain: the cleanup's second read fails: the run folder stays (never deleted on an unknown final state)."""
    env.cfg(hold=True)
    orig_wait, orig_record, reads = pf.Run.wait, pf.Run.record, []

    def wait(self, job):
        self.rem.sig.num = signal.SIGTERM
        return orig_wait(self, job)

    def record(self, job):
        reads.append(job)
        if len(reads) >= 2:
            raise ff.FarmError("farm: redis timeout")
        return orig_record(self, job)
    monkeypatch.setattr(pf.Run, "wait", wait)
    monkeypatch.setattr(pf.Run, "record", record)
    assert env.run() == 2
    err = capsys.readouterr().err
    assert "final state cannot be read" in err and "permute_farm: cancelled" not in err
    assert len(list(env.runs.iterdir())) == 1


@pytest.mark.parametrize("attempt", [1, 2])
def test_a_signal_during_the_job_note_still_prints_the_job_id(env, capsys, monkeypatch, attempt):
    """permsweep1fix3 finding 3: a signal cuts note_job() short (a remote call) right after the submit, and the rescue keeps the run folder (the job
    ended done, its fetch failed). The submitted (or resubmitted) job id is already printed, so the sweep's ledger holds the latest id to collect."""
    env.cfg(scores=[0], lost=attempt == 2)
    orig_note = pf.Run.note_job

    def note_job(self, job, n):
        if n == attempt:
            self.rem.sig.num = signal.SIGTERM
            raise ff.Cancelled()
        return orig_note(self, job, n)

    def record(self, job):
        return {"id": job, "state": "done"} if self.rem.sig.num else orig_record(self, job)

    def fetch(self, dest, node=False):
        raise ff.FarmError("cannot fetch the results: ssh dropped")
    orig_record = pf.Run.record
    monkeypatch.setattr(pf.Run, "note_job", note_job)
    monkeypatch.setattr(pf.Run, "record", record)
    monkeypatch.setattr(pf.Run, "fetch", fetch)
    assert env.run() == 2
    err = capsys.readouterr().err
    job = env.st()["jobs"][attempt - 1]["id"]
    line = f"permute_farm: job {job} submitted" if attempt == 1 else f"permute_farm: resubmitted once: job {job},"
    assert line in err and f"job {job}'s run folder is kept for `--collect`" in err
    assert err.index(line) < err.index("run folder is kept")
