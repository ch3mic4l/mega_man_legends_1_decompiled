"""tools/pc/functest_par.py with a fake `pc_functest` program (no game data, no build): a pass, a failure, a crash by signal, a hang
(timeout), a child that exits 0 without a PASS line, the summary line's sums, the longest-first order and PC_JOBS' clamping."""
import importlib.util
import json
import os
import stat
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("functest_par", ROOT / "tools/pc/functest_par.py")
fp = importlib.util.module_from_spec(spec)
sys.modules["functest_par"] = fp
spec.loader.exec_module(fp)

FAKE = r'''#!{python}
import json, os, signal, sys, time
cfg = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "fake.json")))
a = sys.argv[1:]
if a == ["--list"]:
    print("\n".join(cfg["names"]))
    sys.exit(cfg.get("list_rc", 0))
name = a[1]
b = cfg["behaviour"].get(name, {{}})
log = os.path.join(os.path.dirname(os.path.abspath(__file__)), "started.log")
with open(log, "a") as f:
    f.write("%s %f\n" % (name, time.time()))
time.sleep(b.get("sleep", 0))
kind = b.get("kind", "pass")
checks = b.get("checks", 10)
if kind == "pass":
    print("some noise from " + name)
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "fail":
    print("FAIL check x in " + name)
    print("pc-functest: FAIL (%d of %d checks, 1 function(s))" % (b.get("bad", 2), checks))
    sys.exit(1)
elif kind == "signal":
    print("about to crash in " + name, flush=True)
    os.kill(os.getpid(), signal.SIGSEGV)
elif kind == "nopass":
    print("finished quietly")
elif kind == "hang":
    time.sleep(600)
elif kind == "exit3":
    sys.exit(3)
elif kind == "grandchild":
    import subprocess
    subprocess.Popen(["sleep", "600.77"])
    time.sleep(600)
'''


def make_fake(tmp_path, names, behaviour=None, **extra):
    d = tmp_path / "fake"
    d.mkdir()
    exe = d / "pc_functest"
    exe.write_text(FAKE.format(python=sys.executable))
    exe.chmod(exe.stat().st_mode | stat.S_IXUSR)
    (d / "fake.json").write_text(json.dumps({"names": names, "behaviour": behaviour or {}, **extra}))
    return exe


def run_main(tmp_path, exe, *args, capsys):
    code = fp.main(["--binary", str(exe), "--times", str(tmp_path / "times.json"), "--mem-gb", "0", *args])
    cap = capsys.readouterr()
    return code, cap.out, cap.err


def test_all_pass_sums_checks_and_functions(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b", "c"], {"a": {"checks": 5}, "b": {"checks": 7}, "c": {"checks": 100}})
    code, out, _ = run_main(tmp_path, exe, "-j", "3", capsys=capsys)
    assert code == 0
    assert out == "pc-functest: PASS (112 checks, 3 function(s))\n"       # the passing functions' noise is not printed


def test_verbose_prints_every_output(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"])
    code, out, _ = run_main(tmp_path, exe, "-v", capsys=capsys)
    assert code == 0 and "some noise from a" in out and "some noise from b" in out
    assert out.splitlines()[-1] == "pc-functest: PASS (20 checks, 2 function(s))"


def test_failure_prints_whole_output_and_names_it(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b", "c"], {"b": {"kind": "fail", "checks": 50, "bad": 4}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 1
    assert "FAIL check x in b" in out and "some noise from a" not in out
    assert out.splitlines()[-1] == "pc-functest: FAIL (4 of 70 checks, 3 function(s)); failed: b (exit 1)"


def test_crash_by_signal_is_a_failure(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"], {"a": {"kind": "signal"}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 1
    assert "about to crash in a" in out
    assert out.splitlines()[-1].startswith("pc-functest: FAIL (") and "a (killed by SIGSEGV)" in out.splitlines()[-1]


def test_nonzero_exit_without_summary_is_a_failure(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"], {"a": {"kind": "exit3"}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 1 and out.splitlines()[-1].endswith("failed: a (exit 3)")


def test_exit_zero_without_pass_line_is_a_failure(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"], {"b": {"kind": "nopass"}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 1
    assert "finished quietly" in out
    assert out.splitlines()[-1].endswith("failed: b (exit 0 without a PASS line)")


def test_hang_times_out_and_is_killed(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "h"], {"h": {"kind": "grandchild"}})
    t0 = time.monotonic()
    code, out, _ = run_main(tmp_path, exe, "--timeout", "1", capsys=capsys)
    assert time.monotonic() - t0 < 30
    assert code == 1 and "h (timeout after" in out.splitlines()[-1]
    # the group was killed, grandchild included: no `sleep 600` left from this test
    time.sleep(0.2)
    leftovers = [p for p in Path("/proc").glob("[0-9]*/cmdline") if _is_sleep600(p)]
    assert not leftovers


def _is_sleep600(p):
    try:
        return p.read_bytes() == b"sleep\x00600.77\x00"
    except OSError:
        return False


def test_no_such_test_and_bad_list_are_setup_errors(tmp_path, capsys):
    exe = make_fake(tmp_path, [], {})
    code, _, err = run_main(tmp_path, exe, capsys=capsys)
    assert code == 2 and "no usable list" in err
    code = fp.main(["--binary", str(tmp_path / "missing")])
    assert code == 2 and "not built" in capsys.readouterr().err


def test_duplicate_names_are_a_setup_error(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "a"])
    code, _, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 2


def test_order_unknown_first_then_longest_first():
    assert fp.order(["a", "b", "c", "d", "e"], {"a": 1.0, "b": 50.0, "c": 7.0, "d": 7.0}) == ["e", "b", "c", "d", "a"]
    assert fp.order(["y", "x"], {}) == ["x", "y"]


def test_start_order_follows_recorded_times(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b", "c", "d"])
    (tmp_path / "times.json").write_text(json.dumps({"a": 1, "b": 30, "c": 10}))
    code, _, _ = run_main(tmp_path, exe, "-j", "1", capsys=capsys)
    assert code == 0
    started = [l.split()[0] for l in (exe.parent / "started.log").read_text().splitlines()]
    assert started == ["d", "b", "c", "a"]                         # d is unknown, then 30, 10, 1
    times = json.loads((tmp_path / "times.json").read_text())      # the run refreshed the file with every function
    assert set(times) == {"a", "b", "c", "d"}


def test_at_most_jobs_at_once(tmp_path, capsys):
    names = [f"f{i}" for i in range(6)]
    exe = make_fake(tmp_path, names, {n: {"sleep": 0.5} for n in names})
    code, _, _ = run_main(tmp_path, exe, "-j", "2", capsys=capsys)
    assert code == 0
    starts = sorted(float(l.split()[1]) for l in (exe.parent / "started.log").read_text().splitlines())
    # six 0.5 s functions two at a time: the third starts after the first two have finished
    assert starts[2] - starts[0] >= 0.45 and starts[4] - starts[0] >= 0.95
    assert starts[1] - starts[0] < 0.4


@pytest.mark.parametrize("given,expected", [(0, 1), (-5, 1), (1, 1), (7, 7), (12, 12), (13, 12), (1000, 12)])
def test_jobs_are_clamped(given, expected):
    assert fp.clamp_jobs(given) == expected


def test_job_cap_agrees_with_jobs_py():
    assert fp.JOBS_MAX == 12


def test_memory_cap_applies(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"])
    # an address-space cap far below what Python needs: the child cannot even start, which must be a failure and not a hang
    code, out, _ = run_main(tmp_path, exe, "--mem-gb", "0.001", capsys=capsys)
    assert code == 1 and "failed: a" in out.splitlines()[-1]
