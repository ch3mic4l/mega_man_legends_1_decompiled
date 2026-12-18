"""m7-mjsdefprio1: every MML MJS submit path carries a non-zero default priority (synthetic only, no MJS job).

MJS's own default is 0; MML's default is tools/mjs/mjs_priority.DEFAULT (40) on every route a caller leaves unset, report-lint
jobs take REPORT_LINT (60); an explicit --priority, 0 included, always wins; the --key never changes (MJS leaves priority out of
its keyed-submit comparison), so a keyed resubmit with another priority still reattaches. Fakes stand in for `mjs`."""
import importlib.util
from pathlib import Path
import subprocess
import sys
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/mjs"), str(ROOT / "tools/pc"), str(ROOT / "tests")]  # tools/pc: functest_mjs imports build_rev
import mjs_priority  # noqa: E402
import portable  # noqa: E402
import run as runner  # noqa: E402
import test_gate_portable as tgp  # noqa: E402

R = "a" * 40
SIZE = ["-c", "4", "-m", "8G", "-t", "1h"]


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, ROOT / path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def prio(argv):
    """The scheduler-option priority of ARGV as MJS would read it (None: MJS's own default 0)."""
    return mjs_priority.value(argv)


def test_constants():
    assert (mjs_priority.DEFAULT, mjs_priority.REPORT_LINT) == (40, 60)


# --- the helper -----------------------------------------------------------------------------------------------------------------
@pytest.mark.parametrize("argv,expected", [
    (["mjs", "run", "-d", "--", "make", "check"], ["mjs", "run", "-d", "--priority", "40", "--", "make", "check"]),
    (["-d", "-c", "1"], ["-d", "-c", "1", "--priority", "40"]),
    (["mjs", "run", "--priority", "0", "--", "x"], ["mjs", "run", "--priority", "0", "--", "x"]),
    (["mjs", "run", "--priority=7", "--", "x"], ["mjs", "run", "--priority=7", "--", "x"]),
    (["mjs", "run", "--prio", "3", "--", "x"], ["mjs", "run", "--prio", "3", "--", "x"]),
    # a --priority after `--` belongs to the job's command, not to MJS
    (["mjs", "run", "--", "x", "--priority", "9"], ["mjs", "run", "--priority", "40", "--", "x", "--priority", "9"]),
])
def test_with_default(argv, expected):
    assert mjs_priority.with_default(argv) == expected


def test_with_default_other_value_and_prefix_rules():
    assert mjs_priority.with_default(["mjs", "run", "--", "x"], mjs_priority.REPORT_LINT)[2:4] == ["--priority", "60"]
    assert not mjs_priority.given(["--p", "1"]) and not mjs_priority.given(["--portable", "--post", "y"])
    assert mjs_priority.value(["--pr=5"]) == "5" and mjs_priority.value(["-d"]) is None


# --- tools/mjs/run.py: generic run/map, audited portable kinds, --code-portable preparation and child ---------------------------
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
        return subprocess.CompletedProcess(args, 0, stdout="261212-000000-aaaaaa\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    return calls


@pytest.mark.parametrize("mode", [[], ["--map"]])
@pytest.mark.parametrize("given,expected", [([], "40"), (["--priority", "0"], "0"), (["--priority", "55"], "55")])
def test_run_generic_route(monkeypatch, mode, given, expected):
    calls = generic_host(monkeypatch)
    assert runner.main([*mode, R, "--home-only", "-d", *SIZE, *given, "--key", "k", "--", "make", "check"]) == 0
    [args] = calls
    head = args[:args.index("--")]
    assert prio(args) == expected and sum(mjs_priority._names_priority(v) for v in head) == 1
    assert head[head.index("--key") + 1] == "k"


@pytest.mark.parametrize("given,expected", [([], "40"), (["--priority", "0"], "0")])
def test_run_portable_kind_route(monkeypatch, tmp_path, given, expected):
    calls = generic_host(monkeypatch)
    kind = sorted(portable.KINDS)[0]
    monkeypatch.setattr(runner.portable, "bundle", lambda root, sha, k: (tmp_path / "sub-x", "e" * 64))
    monkeypatch.setattr(runner.portable, "submitted", lambda staged, rc, out: rc)
    argv = [R, "--kind", kind, "--portable", "-d", "-c", "2", "-m", "2G", "-t", "1h", *given, "--key", "k",
            "--", *portable.command(kind)]
    assert runner.main(argv) == 0
    [args] = calls
    assert args[:2] == ["mjs", "run"] and prio(args) == expected


@pytest.mark.parametrize("given,expected", [([], "40"), (["--priority", "0"], "0")])
def test_run_code_portable_preparation_and_child(tmp_path, monkeypatch, given, expected):
    calls, _snap = tgp.fake_host(tmp_path, monkeypatch)
    tgp.prepared(tmp_path / "prep-base", R, (), ("bash", "-c", "ninja"))
    assert runner.main([R, "--code-portable", "-d", *SIZE, *given, "--key", "k1", "--", "bash", "-c", "ninja"]) == 0
    prep, wait, child = calls
    assert wait[:2] == ["mjs", "wait"]
    assert prio(prep) == expected and prio(child) == expected
    assert child[child.index("--key") + 1] == "k1"


def test_keyed_resubmit_reattaches_whatever_the_priority(monkeypatch):
    """The key is the identity: a default-priority resubmit of a key first sent at 0 (or the reverse) reattaches."""
    jobs = {}
    calls = generic_host(monkeypatch)

    def run(args, **kw):
        calls.append(list(args))
        key = args[args.index("--key") + 1]
        return subprocess.CompletedProcess(args, 0, stdout=jobs.setdefault(key, f"261212-00000{len(jobs)}-abcdef") + "\n")
    monkeypatch.setattr(runner.subprocess, "run", run)
    base = [R, "--home-only", "-d", *SIZE, "--key", "same-key"]
    assert runner.main([*base, "--priority", "0", "--", "make", "check"]) == 0
    assert runner.main([*base, "--", "make", "check"]) == 0
    first, second = calls
    assert (prio(first), prio(second)) == ("0", "40")
    assert first[first.index("--key") + 1] == second[second.index("--key") + 1] == "same-key"
    assert len(jobs) == 1                                   # one job: the second submit came back with the first id


# --- direct `mjs run/map` callers -----------------------------------------------------------------------------------------------
@pytest.fixture
def fm(tmp_path, monkeypatch):
    fmjs = load("defprio_functest_mjs", "tools/pc/functest_mjs.py")
    monkeypatch.setattr(fmjs, "RUNS", tmp_path / "runs")
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    return fmjs


def test_functest_portable_map(fm, tmp_path, monkeypatch):
    seen = []
    monkeypatch.setattr(fm.subprocess, "run", lambda args, **kw: seen.append(list(args)) or
                        subprocess.CompletedProcess(args, 0, "g261212-000000-abcdef\n"))
    fm.submit_portable(R, tmp_path / ("pc_functest-plain-" + "0" * 64), ["item"], cpus=1, timeout=60, key="mml-ft-k")
    [args] = seen
    assert args[:2] == ["mjs", "map"] and prio(args) == "40" and args[args.index("--key") + 1] == "mml-ft-k"


@pytest.mark.parametrize("module,path,call,expected", [
    ("defprio_reportlint_job", "tools/mjs/reportlint_job.py", lambda m, t: m.submit(t / "reportlint-k", "k", "img", "n"), "60"),
    ("defprio_namepreflight_job", "tools/mjs/namepreflight_job.py",
     lambda m, t: m.submit(t / "namepreflight-k", "k", "img", "n"), "40"),
    ("defprio_fnlcensus_job", "tools/mjs/fnlcensus_job.py", lambda m, t: m.submit(t / "fnlcensus-k", "k", "img"), "40"),
])
def test_staged_image_jobs(monkeypatch, tmp_path, module, path, call, expected):
    mod = load(module, path)
    seen = []
    monkeypatch.setattr(mod.subprocess, "run", lambda args, **kw: seen.append(list(args)) or
                        SimpleNamespace(stdout="J1\n", stderr="", returncode=0))
    assert call(mod, tmp_path) == "J1"
    [args] = seen
    assert args[:2] == ["mjs", "run"] and prio(args) == expected


def test_portable_pytest_shard(monkeypatch, tmp_path):
    pyt = load("defprio_portable_pytest", "tools/mjs/portable_pytest.py")
    seen = []
    monkeypatch.setattr(sys, "argv", ["portable_pytest.py", "HEAD"])
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    monkeypatch.setattr(pyt, "Path", type("P", (type(Path()),), {"home": staticmethod(lambda: tmp_path)}))
    monkeypatch.setattr(pyt.mjs_run, "git", lambda *a: R)
    monkeypatch.setattr(pyt.mjs_run, "image_tag", lambda: "img")
    monkeypatch.setattr(pyt.subprocess, "check_output", lambda argv, **kw: (ROOT / argv[-1].split(":", 1)[1]).read_bytes())
    monkeypatch.setattr(pyt.subprocess, "run", lambda args, **kw: (args[:2] == ["mjs", "run"] and seen.append(list(args)))
                        or subprocess.CompletedProcess(args, 0, "261218-150000-abc123\n", ""))
    assert pyt.main() == 0
    [args] = seen
    assert args[:2] == ["mjs", "run"] and prio(args) == "40"


def test_portable_permuter(monkeypatch, tmp_path):
    import test_permute_portable as tpp
    staged = tmp_path / "prepared"
    tpp.stage(staged)
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    calls = []
    monkeypatch.setattr(tpp.pp.subprocess, "run", lambda args, **kw: calls.append(list(args)) or
                        subprocess.CompletedProcess(args, 0, "261212-000000-abcdef\n"))
    tpp.pp.submit(tmp_path, staged, tpp.request())
    [args] = calls
    assert "--portable" in args and prio(args) == "40"


def test_portable_kind_options_take_priority_once():
    base = ["-c", "1", "-m", "1G", "-t", "60", "--key", "k"]
    assert portable.options([*base, "--priority", "0"])[-2:] == ["--priority", "0"]
    with pytest.raises(ValueError):
        portable.options([*base, "--priority", "1", "--priority", "2"])
    with pytest.raises(ValueError):
        portable.options([*base, "--priority", "high"])


def test_windows_step(monkeypatch, tmp_path):
    win = load("defprio_mjs_win", "tools/pc/win/mjs_win.py")
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    monkeypatch.setattr(win, "SHARE", tmp_path / "share")
    seen = []

    def run(argv, **kw):
        seen.append(list(argv))
        if argv[:2] == ["mjs", "run"]:
            (tmp_path / "share/job-0001/work").mkdir(parents=True, exist_ok=True)
            return SimpleNamespace(returncode=0, stdout="job-0001\n", stderr="")
        return SimpleNamespace(returncode=0, stdout="", stderr="")

    def check_output(argv, **kw):
        if argv[1] == "status":
            return '{"state": "done", "reason": null, "exit": 0, "submitted": null}'
        return "log line\n"
    monkeypatch.setattr(win.subprocess, "run", run)
    monkeypatch.setattr(win.subprocess, "check_output", check_output)
    assert win.step("t", r"C:\MML1\mml-test", ["echo hi"])[0] == 0
    submit = [a for a in seen if a[:2] == ["mjs", "run"]][0]
    assert prio(submit) == "40" and submit[submit.index("--key") + 1].startswith("mml-win-t-")
    assert submit[-2:] == ["--", "win-step.cmd"] and submit[-3].endswith("win-step.cmd")  # the script stays last (test_run_remote)
