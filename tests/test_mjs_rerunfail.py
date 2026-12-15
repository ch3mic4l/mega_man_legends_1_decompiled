"""m7-rerunfail1: MJS F75 `--rerun-failed` through run.py (every route) and gate.py (every half), synthetic only; m7-rerunfail1fix1:
the tip_test.py launch (split plan and single job) and functest_mjs.py (direct `mjs map`, build submit) keyed routes too.

With `--key`, `mjs run/map --rerun-failed` queues a fresh job when the key's newest job ended failed, cancelled or lost, and
returns the existing id when it is done, queued or running. run.py passes it on the generic (--home-only) route, `--map`, the
audited portable kinds and the --code-portable route (its preparation job and its child), refuses it without a key, with a
value or twice; gate.py --rerun-failed adds it to every half's submission without changing a key, and the plan file follows the
id the submission prints. No MJS job, no publication: the scheduler is faked (one record list per key)."""
import json
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
sys.path.insert(0, str(ROOT / "tests"))
import gate  # noqa: E402
import gateplan  # noqa: E402
import portable  # noqa: E402
import portable_code  # noqa: E402
import run as runner  # noqa: E402
import test_gate_portable as tgp  # noqa: E402

R = "a" * 40
SIZE = ["-c", "4", "-m", "8G", "-t", "1h"]


# --- option parsing -------------------------------------------------------------------------------------------------------------
@pytest.mark.parametrize("opts", [["--key", "k", "--rerun-failed"], ["--rerun-failed", "--key=k"], ["--key", "k", "--rer"]])
def test_accepted_with_a_key_in_one_exact_spelling(opts):
    out = runner.rerun_failed(opts)
    assert out.count("--rerun-failed") == 1 and len(out) == len(opts)
    assert not any(v.startswith("--rerun") and v != "--rerun-failed" for v in out)


def test_refused_without_a_key_with_a_value_or_twice():
    with pytest.raises(ValueError, match="needs --key"):
        runner.rerun_failed(["-d", "--rerun-failed", "-n", "x"])
    with pytest.raises(ValueError, match="needs --key"):                  # '--ke' is ambiguous (--key, --keep): MJS refuses it
        runner.rerun_failed(["--ke", "k", "--rerun-failed"])
    with pytest.raises(ValueError, match="no value"):
        runner.rerun_failed(["--key", "k", "--rerun-failed=yes"])
    with pytest.raises(ValueError, match="duplicate"):
        runner.rerun_failed(["--key", "k", "--rerun-failed", "--rerun-f"])
    assert runner.rerun_failed(["--key", "k"]) == ["--key", "k"]          # absent: nothing changes
    assert runner.mjs_option("--rerun-failed") == "--rerun-failed"         # a known MJS option, so no guard misreads it


def test_main_refuses_it_without_a_key_before_any_submit(monkeypatch):
    monkeypatch.setattr(runner.subprocess, "run", lambda *a, **k: pytest.fail("submitted"))
    with pytest.raises(ValueError, match="needs --key"):
        runner.main([R, "--home-only", "-d", *SIZE, "--rerun-failed", "--", "make", "check"])
    with pytest.raises(ValueError, match="needs --key"):
        runner.main([R, "--code-portable", "-d", *SIZE, "--rerun-failed", "--", "ninja"])


def test_portable_code_options_accept_it_once():
    base = [*SIZE, "--key", "k"]
    assert portable_code.options([*base, "--rerun-failed"]).count("--rerun-failed") == 1
    with pytest.raises(ValueError, match="duplicate"):
        portable_code.options([*base, "--rerun-failed", "--rerun-failed"])
    with pytest.raises(ValueError, match="unsupported"):
        portable_code.options([*base, "--rerun"])               # exact spellings only on this surface (run.py normalises)


def test_portable_kind_options_accept_it_once():
    base = ["--portable", "-c", "2", "-m", "2G", "-t", "1h", "--key", "k"]
    assert portable.options([*base, "--rerun-failed"]).count("--rerun-failed") == 1
    with pytest.raises(ValueError, match="duplicate"):
        portable.options([*base, "--rerun-failed", "--rerun-failed"])


# --- each route passes it -------------------------------------------------------------------------------------------------------
def generic_host(monkeypatch):
    # Model an unindexed home submit without touching the shared game store.
    monkeypatch.setattr(runner, "game_paths", lambda sha: None)
    monkeypatch.setattr(runner, "game_scripts", lambda sha: ("game", "game_data.py"))
    calls = []
    monkeypatch.setattr(runner, "git", lambda *a, **kw: R if a[0] == "rev-parse" else "")
    monkeypatch.setattr(runner.subprocess, "check_output", lambda *a, **kw: (ROOT / "requirements.txt").read_bytes())
    monkeypatch.setattr(runner, "publish_all", lambda items, ref, audit=True: 0)
    monkeypatch.setattr(runner, "submodules", lambda *a: iter(()))
    monkeypatch.setattr(runner, "record_submission", lambda *a: None)
    monkeypatch.setattr(runner.verdicts, "publish_rev", lambda sha, root: (None, []))
    monkeypatch.setattr(runner, "image_tag", lambda: "localhost/mml-job:test")

    def run(args, **kw):
        calls.append(list(args))
        return subprocess.CompletedProcess(args, 0, stdout="261211-000000-aaaaaa\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    return calls


@pytest.mark.parametrize("mode", [[], ["--map"]])
def test_generic_home_route_passes_it(monkeypatch, mode):
    calls = generic_host(monkeypatch)
    assert runner.main([*mode, R, "--home-only", "-d", *SIZE, "--key", "k", "--rerun-failed", "--", "make", "check"]) == 0
    [args] = calls
    head = args[:args.index("--")]
    assert head[:2] == ["mjs", "map" if mode else "run"]
    assert head.count("--rerun-failed") == 1 and "--home-only" in head and head[head.index("--key") + 1] == "k"


def test_generic_route_without_the_flag_is_unchanged(monkeypatch):
    calls = generic_host(monkeypatch)
    assert runner.main([R, "--home-only", "-d", *SIZE, "--key", "k", "--", "make", "check"]) == 0
    assert "--rerun-failed" not in calls[0]


def test_portable_kind_route_passes_it(monkeypatch, tmp_path):
    calls = generic_host(monkeypatch)
    kind = sorted(portable.KINDS)[0]
    monkeypatch.setattr(runner.portable, "bundle", lambda root, sha, k: (tmp_path / "sub-x", "e" * 64))
    monkeypatch.setattr(runner.portable, "submitted", lambda staged, rc, out: rc)
    argv = [R, "--kind", kind, "--portable", "-d", "-c", "2", "-m", "2G", "-t", "1h", "--key", "k", "--rerun-failed",
            "--", *portable.command(kind)]
    assert runner.main(argv) == 0
    [args] = calls
    assert args[:2] == ["mjs", "run"] and args[:args.index("--")].count("--rerun-failed") == 1


def test_code_portable_route_passes_it_to_preparation_and_child(tmp_path, monkeypatch):
    calls, _snap = tgp.fake_host(tmp_path, monkeypatch)
    tgp.prepared(tmp_path / "prep-base", R, (), ("bash", "-c", "ninja"))
    argv = [R, "--code-portable", "-d", *SIZE, "-n", "mml-x-gate-commit-code", "--key", "k1", "--rerun-failed",
            "--", "bash", "-c", "ninja"]
    assert runner.main(argv) == 0
    prep, wait, child = calls
    assert prep[:2] == ["mjs", "run"] and "--portable" not in prep
    assert prep[:prep.index("--")].count("--rerun-failed") == 1           # a failed preparation under its key reruns too
    assert wait[:2] == ["mjs", "wait"]
    assert child[:3] == ["mjs", "run", "--portable"] and child[:child.index("--")].count("--rerun-failed") == 1


def test_code_portable_route_without_the_flag_is_unchanged(tmp_path, monkeypatch):
    calls, _snap = tgp.fake_host(tmp_path, monkeypatch)
    tgp.prepared(tmp_path / "prep-base", R, (), ("bash", "-c", "ninja"))
    assert runner.main([R, "--code-portable", "-d", *SIZE, "--key", "k1", "--", "bash", "-c", "ninja"]) == 0
    # mml1-1.0 (gateasync) always reruns a failed preparation by its key; the child job gets the flag only when asked
    prep, _wait, child = calls
    assert prep[:prep.index("--")].count("--rerun-failed") == 1
    assert "--rerun-failed" not in child[:child.index("--")]


# --- gate.py --------------------------------------------------------------------------------------------------------------------
@pytest.mark.parametrize("kind", ["commit", "tip", "final"])
def test_gate_argv_carries_it_per_half_with_the_same_key(kind):
    for half in (None, "home", "code", "suite"):
        plain = gate.run_argv(kind, "m7-x-r1", R, "true", half)
        rerun = gate.run_argv(kind, "m7-x-r1", R, "true", half, rerun=True)
        assert "--rerun-failed" not in plain and rerun.count("--rerun-failed") == 1
        assert rerun.index("--rerun-failed") < rerun.index("--")
        assert rerun[rerun.index("--key") + 1] == plain[plain.index("--key") + 1]
        assert [v for v in rerun if v != "--rerun-failed"] == plain


def test_gate_build_plan_rerun_keeps_plan_and_keys():
    halves = [("home", [("make check", "make check")]), ("code", [("ninja", "ninja")])]
    rec0, out0 = gate.build_plan("m7-x-r1", "tip", R, halves, "gate: route: split (test)")
    rec1, out1 = gate.build_plan("m7-x-r1", "tip", R, halves, "gate: route: split (test)", rerun=True)
    assert rec0 == rec1                                                    # same plan id, keys and checks
    assert all(a.count("--rerun-failed") == 1 for _h, _p, a in out1)
    assert not any("--rerun-failed" in a for _h, _p, a in out0)


class FakeMJS:
    """MJS's keyed submit with F75: one list of (id, state) per key, newest last."""

    def __init__(self):
        self.jobs, self.seen, self.n = {}, [], 0

    def submit(self, argv):
        key = argv[argv.index("--key") + 1]
        self.seen.append(list(argv))
        jobs = self.jobs.setdefault(key, [])
        if not jobs or ("--rerun-failed" in argv[:argv.index("--")] and jobs[-1][1] in ("failed", "cancelled", "lost")):
            self.n += 1
            jobs.append((f"261211-17000{self.n}-abcde{self.n}", "queued"))
        return jobs[-1][0]


def gate_host(tmp_path, monkeypatch):
    mjs, real = FakeMJS(), subprocess.run
    plans = tmp_path / "plans"

    def run(args, **kw):
        if list(args[:2]) == [gate.PY, "tools/mjs/run.py"]:
            return subprocess.CompletedProcess(args, 0, stdout=mjs.submit(list(args)) + "\n")
        return real(args, **kw)
    monkeypatch.setattr(gate.subprocess, "run", run)
    monkeypatch.setattr(gateplan, "path_for", lambda rec, root=None: plans / f"{rec['task']}-{rec['plan']}.json")
    return mjs, plans


def gate_run(*extra):
    return gate.main(["--task", "mml-m7-x-r1", "--kind", "commit", "--route", "home", *extra])


def test_gate_rerun_follows_the_new_job_and_leaves_a_live_or_passed_one(tmp_path, monkeypatch, capsys):
    mjs, plans = gate_host(tmp_path, monkeypatch)
    assert gate_run() == 0
    [path] = plans.glob("*.json")                                        # mml1-1.0 keeps a .lock beside the plan
    first = json.loads(path.read_text())
    [half] = first["halves"]
    old = half["job"]
    assert first["complete"] and "--rerun-failed" not in mjs.seen[0]
    # the job ends failed (a false timeout): a plain resubmit returns the old failed job, the plan is byte-identical
    key = half["key"]
    mjs.jobs[key][-1] = (old, "failed")
    before = path.read_bytes()
    assert gate_run() == 0
    assert path.read_bytes() == before
    # --rerun-failed: the same key, a new job; the plan names it
    assert gate_run("--rerun-failed") == 0
    rerun = json.loads(path.read_text())
    new = rerun["halves"][0]["job"]
    assert new != old and [j for j, _s in mjs.jobs[key]] == [old, new]
    assert rerun["halves"][0]["key"] == key and rerun["plan"] == first["plan"] and rerun["complete"]
    assert mjs.seen[-1].count("--rerun-failed") == 1
    assert f"gate: job {new}" in capsys.readouterr().out
    # queued, running or done: the same id back and the plan unchanged
    for state in ("queued", "running", "done"):
        mjs.jobs[key][-1] = (new, state)
        after = path.read_bytes()
        assert gate_run("--rerun-failed") == 0
        assert path.read_bytes() == after and [j for j, _s in mjs.jobs[key]] == [old, new]


# --- m7-rerunfail1fix1: tools/mjs/tip_test.py and tools/pc/functest_mjs.py (review finding 1 of m7-rerunfail1 r1) -----------------
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import functest_mjs as fmjs  # noqa: E402
import tip_test as tip  # noqa: E402

SNAP = (Path("/mjs/runs/mml-codesnap/split-" + "c" * 64), "d" * 64, "split")
TIP_STEPS = ["check", "pc-check"]                                         # home + code halves, no host function batches


def options_of(argv):
    """The MJS options of a run.py argv (between the route/REV prefix and `--`): what run.py's guard reads."""
    return argv[argv.index("-d"):argv.index("--")]


def tip_host(tmp_path, monkeypatch):
    mjs = FakeMJS()
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    monkeypatch.setattr(tip, "ROOT", tmp_path)
    monkeypatch.setattr(tip.mjs_submit, "submit", lambda argv, key, cwd=None: subprocess.CompletedProcess(
        argv, 0, stdout=mjs.submit(list(argv)) + "\n"))
    monkeypatch.setattr(tip, "logs", lambda job: "")
    monkeypatch.setattr(tip, "plan_verdict", lambda rev, path: 0)
    monkeypatch.setattr(tip, "status", lambda job: {"id": job, "state": "queued"})
    real = subprocess.run
    monkeypatch.setattr(tip.subprocess, "run", lambda a, *r, **k: subprocess.CompletedProcess(a, 0)
                        if a[:2] == ["mjs", "wait"] else real(a, *r, **k))
    return mjs


def test_tip_retest_checkout_independent_plan(tmp_path, monkeypatch):
    plans = []
    for root in (tmp_path / "first", tmp_path / "second"):
        monkeypatch.setattr(tip, "ROOT", root)
        monkeypatch.setattr(sys, "executable", str(root / tip.PY))
        plans.append(tip.plan(R, TIP_STEPS, 0, SNAP))
    assert plans[0] == plans[1]


def test_tip_retest_mjs_identity_includes_cwd(tmp_path, monkeypatch):
    generic_host(monkeypatch)
    monkeypatch.setattr(runner.codesnap, "resolve", lambda *a: SNAP)
    monkeypatch.setattr(runner, "game_options", lambda sha: ["--portable", "--game-data"])
    monkeypatch.setattr(runner, "tools_env", lambda: ["-e", "MML_TOOLS_BIN_SUM=tools-bin-" + "b" * 64])
    submissions = []

    def capture(args, detached, *, cwd):
        submissions.append((args, cwd))
        return 0, "261211-000000-aaaaaa\n", False

    monkeypatch.setattr(runner, "timed_submit", capture)
    for root in (tmp_path / "first", tmp_path / "second"):
        root.mkdir()
        # Match the blob returned by generic_host for run.py's dependency check.
        (root / "requirements.txt").write_bytes((ROOT / "requirements.txt").read_bytes())
        monkeypatch.chdir(root)
        monkeypatch.setattr(runner, "ROOT", root)
        monkeypatch.setattr(tip, "ROOT", root)
        for _, _, argv in tip.plan(R, TIP_STEPS, 0, SNAP)[1]:
            assert runner.main(argv[2:]) == 0
    assert len(submissions) == 4 and submissions[:2] == submissions[2:]


@pytest.mark.parametrize("name,state,rc,log,retry", [
    ("home", "failed", 124, "", True),
    ("code", "lost", None, "", True),
    ("home", "failed", 1, "gate: make check: FAIL (exit 1)\ngate: 0/1 passed", False),
    ("code", "failed", 124, "gate: code build: FAIL (exit 1)", False),
])
def test_tip_retest_relaunch(tmp_path, monkeypatch, name, state, rc, log, retry):
    mjs = tip_host(tmp_path / "first", monkeypatch)
    tip.launch_split(R, TIP_STEPS, 1, 0, SNAP)
    first = gateplan.load(next((tmp_path / "first").rglob("*.json")))
    half = next(h for h in first["halves"] if h["half"] == name)
    key, old = half["key"], half["job"]
    mjs.jobs[key][-1] = old, state
    if log:
        log = gateplan.header(first["plan"], "tip-test", "tip-test", R, name) + "\n" + log
    record = dict(id=old, key=key, state=state, exit=rc)
    monkeypatch.setattr(tip, "status", lambda job: record if job == old else dict(id=job, state="queued"))
    monkeypatch.setattr(tip, "_plan_log", lambda job: log, raising=False)
    root = tmp_path / "second"
    monkeypatch.setattr(tip, "ROOT", root)
    tip.launch_split(R, TIP_STEPS, 1, 0, SNAP)
    second = gateplan.load(next(root.rglob("*.json")))
    assert second["complete"] and second["plan"] == first["plan"]
    assert len(mjs.seen) == 4 + retry
    for h in second["halves"]:
        jobs = mjs.jobs[h["key"]]
        assert len(jobs) == 1 + (retry and h["half"] == name)
        assert h["job"] == jobs[-1][0]


def test_tip_split_rerun_replaces_a_failed_half_under_its_key_and_reuses_live_ones(tmp_path, monkeypatch):
    mjs = tip_host(tmp_path, monkeypatch)
    assert tip.launch_split(R, TIP_STEPS, 1, 0, SNAP) == 0
    [path] = (tmp_path / ".team").rglob("*.json")
    first = json.loads(path.read_text())
    jobs = {h["half"]: (h["key"], h["job"]) for h in first["halves"]}
    assert set(jobs) == {"home", "code"} and not any("--rerun-failed" in a for a in mjs.seen)
    (hkey, old), (ckey, code) = jobs["home"], jobs["code"]
    mjs.jobs[hkey][-1] = (old, "failed")
    # a plain relaunch reattaches to the failed job: same ids, same plan
    assert tip.launch_split(R, TIP_STEPS, 1, 0, SNAP) == 0
    assert {h["half"]: h["job"] for h in json.loads(path.read_text())["halves"]} == {"home": old, "code": code}
    # --rerun-failed: the failed home half gets a new job under its unchanged key; the queued code half is reused
    assert tip.launch_split(R, TIP_STEPS, 1, 0, SNAP, rerun=True) == 0
    rerun = json.loads(path.read_text())
    new = next(h["job"] for h in rerun["halves"] if h["half"] == "home")
    assert new != old and [j for j, _s in mjs.jobs[hkey]] == [old, new]
    assert {h["half"]: h["key"] for h in rerun["halves"]} == {"home": hkey, "code": ckey} and rerun["plan"] == first["plan"]
    assert next(h["job"] for h in rerun["halves"] if h["half"] == "code") == code and len(mjs.jobs[ckey]) == 1
    for argv in mjs.seen[-2:]:
        assert argv[:argv.index("--")].count("--rerun-failed") == 1
        assert runner.rerun_failed(options_of(argv)) == options_of(argv)  # run.py's guard accepts it: the submit is keyed
    # queued, running or done: the same id back, the plan unchanged
    for state in ("queued", "running", "done"):
        mjs.jobs[hkey][-1] = (new, state)
        assert tip.launch_split(R, TIP_STEPS, 1, 0, SNAP, rerun=True) == 0
        assert [j for j, _s in mjs.jobs[hkey]] == [old, new] and json.loads(path.read_text())["halves"] == rerun["halves"]


def test_tip_plan_without_the_flag_is_unchanged():
    rec0, out0, _w = tip.plan(R, TIP_STEPS, 0, SNAP)
    rec1, out1, _w = tip.plan(R, TIP_STEPS, 0, SNAP, rerun=True)
    assert rec0["plan"] == rec1["plan"] and rec0["halves"] == rec1["halves"]
    assert [[v for v in a if v != "--rerun-failed"] for _h, _c, a in out1] == [a for _h, _c, a in out0]
    assert not any("--rerun-failed" in a for _h, _c, a in out0)


def test_tip_single_rerun_replaces_a_failed_job_under_its_key(tmp_path, monkeypatch, capsys):
    mjs = tip_host(tmp_path, monkeypatch)
    k = tip.key(R, TIP_STEPS)
    tip.launch_single(R, TIP_STEPS, 1)
    [(old, _s)] = mjs.jobs[k]
    assert "--rerun-failed" not in mjs.seen[-1]
    mjs.jobs[k][-1] = (old, "failed")
    tip.launch_single(R, TIP_STEPS, 1)                                  # plain: reattaches to the failed job
    assert len(mjs.jobs[k]) == 1
    tip.launch_single(R, TIP_STEPS, 1, rerun=True)
    [_o, (new, _s)] = mjs.jobs[k]
    assert new != old and mjs.seen[-1][mjs.seen[-1].index("--key") + 1] == k
    assert runner.rerun_failed(options_of(mjs.seen[-1])) == options_of(mjs.seen[-1])
    assert f"mjstest: {R} job {new}" in capsys.readouterr().out          # check() follows the newest job line
    for state in ("queued", "running", "done"):
        mjs.jobs[k][-1] = (new, state)
        tip.launch_single(R, TIP_STEPS, 1, rerun=True)
        assert [j for j, _s in mjs.jobs[k]] == [old, new]


def test_tip_main_forwards_the_flag_to_launch_and_leaves_it_off_by_default(monkeypatch):
    monkeypatch.setattr(tip.subprocess, "check_output", lambda *a, **k: R + "\n")
    seen = []
    monkeypatch.setattr(tip, "launch", lambda *a, **k: seen.append((a, k)) or 0)
    assert tip.main(["launch", R, "--steps", "check,pc-check"]) == 0
    assert tip.main(["launch", R, "--steps", "check,pc-check", "--rerun-failed"]) == 0
    # mml1-1.0 (m7-tipprio1) also passes the queue-wait cap to launch: compared apart
    assert [k.pop("cap") for _a, k in seen] == [tip.tip_policy.queue_cap(os.getenv("MML_MJS_QUEUE_WAIT_CAP", "28800"))] * 2
    assert seen == [((R, TIP_STEPS, 15000, 0), {}), ((R, TIP_STEPS, 15000, 0), {"rerun": True})]


def test_tip_launch_routes_the_flag_to_both_routes(monkeypatch):
    seen = []
    monkeypatch.setattr(tip, "launch_single", lambda *a, **k: seen.append(("single", k)) or 0)
    monkeypatch.setattr(tip, "launch_split", lambda *a, **k: seen.append(("split", k)) or 0)
    tip.launch(R, TIP_STEPS, wait=1, state=("b" * 40, False), rerun=True)
    tip.launch(R, TIP_STEPS, wait=1, state=(R, False), resolve=lambda _r: SNAP,
               entry=lambda _r: (ROOT / "tools" / "mjs" / "code_entry.py").read_text(), rerun=True)
    assert seen == [("single", {"rerun": True}), ("split", {"rerun": True})]


@pytest.fixture
def fm(tmp_path, monkeypatch):
    monkeypatch.setattr(fmjs, "RUNS", tmp_path / "runs")
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    monkeypatch.delenv("MJS_NODE", raising=False)                     # the suite itself runs as an MJS job: be the host caller
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    return fmjs


def test_functest_rerun_option_needs_a_key(fm, tmp_path):
    assert fm.rerun_option(False, "") == [] and fm.rerun_option(True, "k") == ["--rerun-failed"]
    with pytest.raises(ValueError, match="needs --key"):
        fm.rerun_option(True, "")
    with pytest.raises(ValueError, match="needs --key"):
        fm.submit_portable(R, tmp_path / "pc_functest-x", ["item"], cpus=1, timeout=60, key="", rerun_failed=True)


def test_functest_portable_map_rerun_replaces_a_failed_group_under_its_key(fm, tmp_path, monkeypatch):
    """The direct `mjs map` path (it bypasses run.py): the flag sits among the options before `--`, the key is unchanged."""
    groups, seen = {}, []

    def run(args, **kw):
        assert args[:2] == ["mjs", "map"]
        seen.append(list(args))
        key = args[args.index("--key") + 1]
        mine = groups.setdefault(key, [])
        if not mine or ("--rerun-failed" in args[:args.index("--")] and mine[-1][1] in ("failed", "cancelled", "lost")):
            mine.append((f"g261212-00000{len(seen)}-abcdef", "queued"))
        return subprocess.CompletedProcess(args, 0, mine[-1][0] + "\n")
    monkeypatch.setattr(fm.subprocess, "run", run)
    staged = tmp_path / ("pc_functest-plain-" + "a" * 64)    # a name BIN_RE accepts
    old = fm.submit_portable(R, staged, ["item"], cpus=1, timeout=60, key="mml-ft-k")
    assert "--rerun-failed" not in seen[-1]
    groups["mml-ft-k"][-1] = (old, "failed")
    assert fm.submit_portable(R, staged, ["item"], cpus=1, timeout=60, key="mml-ft-k") == old
    new = fm.submit_portable(R, staged, ["item"], cpus=1, timeout=60, key="mml-ft-k", rerun_failed=True)
    assert new != old and [g for g, _s in groups["mml-ft-k"]] == [old, new]
    assert seen[-1][:seen[-1].index("--")].count("--rerun-failed") == 1 and seen[-1][seen[-1].index("--key") + 1] == "mml-ft-k"
    assert [v for v in seen[-1] if v != "--rerun-failed"] == seen[0]    # otherwise the same submission
    for state in ("queued", "running", "done"):
        groups["mml-ft-k"][-1] = (new, state)
        assert fm.submit_portable(R, staged, ["item"], cpus=1, timeout=60, key="mml-ft-k", rerun_failed=True) == new


def test_functest_build_submit_forwards_it_to_run_py(fm, monkeypatch):
    monkeypatch.setenv("MML_CODE_PREP", "1")
    calls = []
    monkeypatch.setattr(fm.codesnap, "code_only_available", lambda rev, root: True)
    monkeypatch.setattr(fm.mjs_submit, "submit", lambda args, key: calls.append(list(args)) or subprocess.CompletedProcess(
        args, 0, "261212-123456-abcdef\n"))
    monkeypatch.setattr(fm, "wait_build", lambda job, timeout: {"state": "done", "exit": 0})
    monkeypatch.setattr(fm.subprocess, "check_output", lambda *a, **k: "invented log")
    monkeypatch.setattr(fm, "binary_digest", lambda *a: "b" * 64)
    monkeypatch.setattr(fm, "prepared_names", lambda *a, **k: ["Alpha"])
    monkeypatch.setattr(fm, "collect_portable", lambda job, run: None)   # the --code-portable route delivers (m7-sanbuildfarm1fix1)
    fm.build_binary(R, san=False, timeout=30)
    fm.build_binary(R, san=False, timeout=30, rerun_failed=True)
    plain, rerun = calls
    assert "--code-portable" in plain and "--code-portable" in rerun     # the first route's keyed submit carries it
    assert "--rerun-failed" not in plain and rerun[:rerun.index("--")].count("--rerun-failed") == 1
    assert runner.rerun_failed(options_of(rerun)) == options_of(rerun)  # keyed, so run.py accepts it
    # ensure_binary passes it on when it must build
    seen = []
    monkeypatch.setattr(fm, "prepared_names", lambda *a, **k: (_ for _ in ()).throw(ValueError("missing")))
    monkeypatch.setattr(fm, "build_binary", lambda *a, **k: seen.append(k) or "bin")
    fm.ensure_binary(fm.RUNS / "pc_functest", R, san=False, timeout=30, rerun_failed=True)
    fm.ensure_binary(fm.RUNS / "pc_functest", R, san=False, timeout=30)
    # mml1-1.0 (m7-tipprio1) passes the priority on too (None: the caller set none)
    assert seen == [dict(san=False, timeout=30, rerun_failed=True, priority=None), dict(san=False, timeout=30, priority=None)]


def test_functest_build_fallback_route_carries_it_too(fm, monkeypatch):
    monkeypatch.setenv("MML_CODE_PREP", "1")
    # Exercise the opt-in code route and its fallbacks, each
    # under its own key; --rerun-failed goes on every route's keyed submit, once
    calls = []
    monkeypatch.setattr(fm.codesnap, "code_only_available", lambda rev, root: True)
    monkeypatch.setattr(fm.mjs_submit, "submit", lambda args, key: calls.append(list(args)) or subprocess.CompletedProcess(
        args, 0, "261212-123456-abcdef\n"))
    monkeypatch.setattr(fm, "wait_build", lambda job, timeout: {"state": "done", "exit": 0})
    monkeypatch.setattr(fm.subprocess, "check_output", lambda *a, **k: "invented log")
    monkeypatch.setattr(fm, "binary_digest", lambda *a: "b" * 64)
    monkeypatch.setattr(fm, "prepared_names", lambda *a, **k: ["Alpha"])
    monkeypatch.setattr(fm, "collect_portable", lambda job, run: (_ for _ in ()).throw(fm.BuildGap("no outputs")))
    fm.build_binary(R, san=False, timeout=30, rerun_failed=True)
    # the route list is mml1-1.0's to change (it went [portable, code-only] -> [portable, game-data, home-only] and back
    # to four routes since; m7-submitflake1 tip gate 261213-201246-f5ec19): follow build_routes() instead of a fixed pair
    routes = fm.build_routes(R, san=False)
    assert routes[0] == "--code-portable" and len(calls) >= 2           # the farm route first, then at least one fallback
    for argv, route in zip(calls, routes):
        options = argv[:argv.index("--")]
        assert route in options                                         # each submit is the next route, in order
        assert options.count("--rerun-failed") == 1
        assert runner.rerun_failed(options_of(argv)) == options_of(argv)
        assert argv[argv.index("--key") + 1].endswith("-" + fm.ROUTE_KEYS[route])   # under that route's own key
