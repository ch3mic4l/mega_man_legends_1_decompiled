"""m7-rerunfail1: MJS F75 `--rerun-failed` through run.py (every route) and gate.py (every half), synthetic only.

With `--key`, `mjs run/map --rerun-failed` queues a fresh job when the key's newest job ended failed, cancelled or lost, and
returns the existing id when it is done, queued or running. run.py passes it on the generic (--home-only) route, `--map`, the
audited portable kinds and the --code-portable route (its preparation job and its child), refuses it without a key, with a
value or twice; gate.py --rerun-failed adds it to every half's submission without changing a key, and the plan file follows the
id the submission prints. No MJS job, no publication: the scheduler is faked (one record list per key)."""
import json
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
