"""tools/pc/functest_par.py with a fake `pc_functest` program (no game data, no build): a pass, a failure, a crash by signal, a hang
(timeout), a child that exits 0 without a PASS line, the summary line's sums, the longest-first order and PC_JOBS' clamping; and the review
fixes of m7-functest-par r1 (a pass needs exactly one PASS line naming one function with checks and no FAIL line, supervised `--list`,
no group left behind, no child untracked, the times file confined to build/)."""
import contextlib
import importlib.util
import io
import json
import os
import stat
import sys
import threading
import time
from pathlib import Path

import pytest

import ready_clock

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
    here = os.path.dirname(os.path.abspath(__file__))
    if cfg.get("list_marker"):
        import subprocess
        subprocess.Popen(["sleep", cfg["list_marker"]])
    open(os.path.join(here, "list.started"), "w").close()       # the sleeper runs by then
    time.sleep(cfg.get("list_sleep", 0))
    if cfg.get("list_signal"):
        os.kill(os.getppid(), getattr(signal, cfg["list_signal"]))
    print("\n".join(cfg["names"]))
    sys.exit(cfg.get("list_rc", 0))
name = a[1]
b = cfg["behaviour"].get(name, {{}})
def say(what):                     # NAME.up (at the start) and NAME.hanging (from now on it only sleeps): this process's pid, by rename
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), name + "." + what)
    with open(p + ".new", "w") as f:
        f.write(str(os.getpid()))
    os.rename(p + ".new", p)
say("up")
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
    say("hanging")
    time.sleep(600)
elif kind == "exit3":
    sys.exit(3)
elif kind == "pass0":
    print("pc-functest: PASS (0 checks, 0 function(s))")
elif kind == "pass2":
    print("pc-functest: PASS (%d checks, 2 function(s))" % checks)
elif kind == "passchecks0":
    print("pc-functest: PASS (0 checks, 1 function(s))")
elif kind == "failthenpass":
    print("pc-functest: FAIL (no test named " + name + ")")
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "twopass":
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "passleft":
    import subprocess
    subprocess.Popen(["sleep", b["marker"]])
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "crashleft":
    import subprocess
    subprocess.Popen(["sleep", b["marker"]])
    time.sleep(0.3)
    os.kill(os.getpid(), signal.SIGSEGV)
elif kind == "mem":
    x = bytearray(2 << 30)
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "report":
    print("x.c:1:1: runtime error: shift exponent 40 is too large for 32-bit type 'int'", file=sys.stderr)
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "reportexit":
    print("==1==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x1")
    sys.exit(1)
elif kind == "env":
    print("asan=" + os.environ.get("ASAN_OPTIONS", "unset") + " ubsan=" + os.environ.get("UBSAN_OPTIONS", "unset"))
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "grandchild":
    import subprocess
    subprocess.Popen(["sleep", cfg.get("gc_marker", "600.77")])
    say("hanging")
    time.sleep(600)
elif kind == "slowonce":           # m7-localload1: the first run sleeps past a short cap, every later one passes at once
    mark = os.path.join(os.path.dirname(os.path.abspath(__file__)), name + ".ran")
    first = not os.path.exists(mark)
    open(mark, "a").close()
    if first:
        say("hanging")
        time.sleep(b["first"])
    print("pc-functest: PASS (%d checks, 1 function(s))" % checks)
elif kind == "failedhang":         # a real failed check, then a hang: the timeout must not hide it (never rerun)
    print("src/pc/functest/x.c:12: FAILED: a == b", file=sys.stderr, flush=True)
    say("hanging")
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


@pytest.fixture(autouse=True)
def build_dir(tmp_path, monkeypatch):
    """The times file may only live in this checkout's build/: point that at a scratch directory."""
    monkeypatch.setattr(fp, "BUILD_DIR", tmp_path / "build")
    (tmp_path / "build").mkdir()
    return tmp_path / "build"


def _runs(mark):
    """The process whose pid the fake left in `mark` is running (no file yet, or a zombie: no)."""
    try:
        pid = mark.read_text()
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] not in "ZX"
    except (FileNotFoundError, ProcessLookupError):
        return False


def time_the_hang(monkeypatch, exe, hangs, others=()):
    """The caps and the deadline of functest_par count only while `hangs` hangs and every one of `others` has ended."""
    d = exe.parent
    clock = ready_clock.HangClock(lambda: _runs(d / f"{hangs}.hanging") and all((d / f"{o}.up").exists() and not _runs(d / f"{o}.up") for o in others))
    monkeypatch.setattr(fp, "time", clock)
    return clock


def run_main(tmp_path, exe, *args, capsys):
    code = fp.main(["--binary", str(exe), "--times", str(tmp_path / "build" / "times.json"), "--mem-gb", "0", *args])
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


def gone(sleepers):
    """The runner has killed them: a killed process may take a moment to go. They sleep 600 s, far past the guard: none goes by itself."""
    ready_clock.wait_ready(lambda: not sleepers())


def test_hang_times_out_and_is_killed(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "h"], {"h": {"kind": "grandchild"}}, gc_marker=_gc_marker(tmp_path))
    clock = time_the_hang(monkeypatch, exe, "h", ["a"])
    code, out, _ = run_main(tmp_path, exe, "--timeout", "1", "-j", "2", capsys=capsys)
    assert clock.started
    assert code == 1 and "h (timeout after" in out.splitlines()[-1]
    # the group was killed, grandchild included: no `sleep 600` left from this test
    gone(lambda: [p for p in Path("/proc").glob("[0-9]*/cmdline") if _is_sleep600(p, _gc_marker(tmp_path))])


def _gc_marker(tmp_path):
    """The grandchild's `sleep` argument, unique to this test: the /proc scan must not see another test's sleeper (xdist workers, other lanes)."""
    import zlib
    return f"600.77{zlib.crc32(str(tmp_path).encode()):010d}"


def _is_sleep600(p, marker):
    try:
        return p.read_bytes() == b"sleep\x00" + marker.encode() + b"\x00"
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
    (tmp_path / "build" / "times.json").write_text(json.dumps({"a": 1, "b": 30, "c": 10}))
    code, _, _ = run_main(tmp_path, exe, "-j", "1", capsys=capsys)
    assert code == 0
    started = [l.split()[0] for l in (exe.parent / "started.log").read_text().splitlines()]
    assert started == ["d", "b", "c", "a"]                         # d is unknown, then 30, 10, 1
    times = json.loads((tmp_path / "build" / "times.json").read_text())      # the run refreshed the file with every function
    assert set(times) == {"a", "b", "c", "d"}


def test_at_most_jobs_at_once(tmp_path, capsys, monkeypatch):
    names = [f"f{i}" for i in range(6)]
    exe = make_fake(tmp_path, names, {n: {"sleep": 0.5} for n in names})
    live, start = [], fp.Job.__init__

    def counted(self, sup, *a, **kw):           # counted by the pool's own list at each start: how fast a child comes up plays no part
        start(self, sup, *a, **kw)
        live.append(sum(isinstance(c, fp.Job) for c in sup.live))
    monkeypatch.setattr(fp.Job, "__init__", counted)
    code, _, _ = run_main(tmp_path, exe, "-j", "2", capsys=capsys)
    assert code == 0 and len((exe.parent / "started.log").read_text().splitlines()) == 6
    assert len(live) == 6 and live[:2] == [1, 2] and max(live) == 2, live


@pytest.mark.parametrize("given,expected", [(0, 1), (-5, 1), (1, 1), (7, 7), (12, 12), (16, 16), (17, 16), (1000, 16)])
def test_jobs_are_clamped(given, expected):
    assert fp.clamp_jobs(given) == expected


def test_job_cap_agrees_with_jobs_py():
    assert fp.JOBS_MAX == 16


def test_memory_cap_applies(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"], {"a": {"kind": "mem"}})
    # a 1 GiB address-space cap: `--list` and b fit, a (which maps 2 GiB) does not and must be a failure, not a hang
    code, out, _ = run_main(tmp_path, exe, "--mem-gb", "1", capsys=capsys)
    assert code == 1 and "failed: a (exit 1)" in out.splitlines()[-1]




# ---- the review fixes (m7-functest-par r2) ----

def _sleepers(marker):
    return [p for p in Path("/proc").glob("[0-9]*/cmdline") if _is_marker(p, marker)]


def _is_marker(p, marker):
    try:
        return p.read_bytes() == b"sleep\x00" + marker.encode() + b"\x00"
    except OSError:
        return False


def _gone(pid):
    try:
        os.killpg(pid, 0)
    except ProcessLookupError:
        return True
    return False


@pytest.mark.parametrize("kind,reason", [
    ("pass0", "PASS line names 0 functions, not 1"),
    ("pass2", "PASS line names 2 functions, not 1"),
    ("passchecks0", "PASS line has 0 checks"),
    ("failthenpass", "exit 0 with a FAIL line"),
    ("twopass", "exit 0 with 2 PASS lines"),
])
def test_a_pass_needs_one_pass_line_for_one_function_with_checks_and_no_fail(tmp_path, capsys, kind, reason):
    exe = make_fake(tmp_path, ["a", "b"], {"a": {"kind": kind}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 1
    last = out.splitlines()[-1]
    assert last.startswith("pc-functest: FAIL (") and "failed: a (" in last and reason in last


def test_list_that_hangs_is_a_setup_error_and_its_group_is_killed(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a"], list_sleep=600, list_marker="600.80")
    clock = ready_clock.install(monkeypatch, fp, (exe.parent / "list.started").exists)
    code, out, err = run_main(tmp_path, exe, "--list-timeout", "1", capsys=capsys)
    assert clock.started
    assert code == 2 and "timed out" in err and out == ""
    gone(lambda: _sleepers("600.80"))
    assert not (exe.parent / "started.log").exists()                # no test was run


DRIVER = """
import importlib.util, sys
from pathlib import Path
spec = importlib.util.spec_from_file_location("functest_par", sys.argv[1])
fp = importlib.util.module_from_spec(spec)
sys.modules["functest_par"] = fp
spec.loader.exec_module(fp)
fp.BUILD_DIR = Path(sys.argv[2])
sys.exit(fp.main(sys.argv[3:]))
"""


def _spawn_runner(tmp_path, exe, *args):
    import subprocess
    return subprocess.Popen([sys.executable, "-c", DRIVER, str(ROOT / "tools/pc/functest_par.py"), str(tmp_path / "build"), "--binary", str(exe),
                             "--times", str(tmp_path / "build" / "times.json"), "--mem-gb", "0", *args],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


@pytest.mark.parametrize("sig", ["SIGTERM", "SIGINT"])
def test_signal_during_list_kills_the_list_group(tmp_path, sig):
    import signal as sg
    exe = make_fake(tmp_path, ["a"], list_sleep=600, list_marker="600.81")
    p = _spawn_runner(tmp_path, exe)
    ready_clock.wait_ready((exe.parent / "list.started").exists)      # the sleeper runs by then
    p.send_signal(getattr(sg, sig))
    out, err = p.communicate(timeout=ready_clock.GUARD)
    assert p.returncode == 130 and "interrupted" in err
    gone(lambda: _sleepers("600.81"))


@pytest.mark.parametrize("sig", ["SIGTERM", "SIGINT"])
def test_signal_during_run_kills_every_group(tmp_path, sig):
    import signal as sg
    exe = make_fake(tmp_path, ["a", "b"], {"a": {"kind": "grandchild"}, "b": {"kind": "grandchild"}}, gc_marker=_gc_marker(tmp_path))
    p = _spawn_runner(tmp_path, exe)
    ready_clock.wait_ready(lambda: all((exe.parent / f"{n}.hanging").exists() for n in "ab"))       # both grandchildren run by then
    p.send_signal(getattr(sg, sig))
    _, err = p.communicate(timeout=ready_clock.GUARD)
    assert p.returncode == 130
    gone(lambda: [q for q in Path("/proc").glob("[0-9]*/cmdline") if _is_sleep600(q, _gc_marker(tmp_path))])


def test_grandchild_left_by_a_passing_child_is_killed(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"], {"a": {"kind": "passleft", "marker": "600.78"}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 0 and out == "pc-functest: PASS (10 checks, 1 function(s))\n"
    gone(lambda: _sleepers("600.78"))


def test_grandchild_left_by_a_crashing_child_is_killed(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"], {"a": {"kind": "crashleft", "marker": "600.79"}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 1 and "a (killed by SIGSEGV)" in out.splitlines()[-1]
    gone(lambda: _sleepers("600.79"))


def test_launch_oserror_with_a_job_running_kills_it(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b"], {"a": {"kind": "hang"}, "b": {"kind": "hang"}})
    real, pids, calls = fp.subprocess.Popen, [], []

    def popen(argv, *a, **k):
        calls.append(argv)
        if "--only" in argv and argv[-1] == "b":
            raise OSError("fork failed (test)")
        p = real(argv, *a, **k)
        if "--only" in argv:
            pids.append(p.pid)
        return p

    monkeypatch.setattr(fp.subprocess, "Popen", popen)
    code, out, err = run_main(tmp_path, exe, "-j", "2", capsys=capsys)
    assert code == 2 and "cannot start a test program" in err
    assert len(pids) == 1 and _gone(pids[0])


def test_signal_right_after_popen_leaves_no_untracked_child(tmp_path, capsys, monkeypatch):
    import signal as sg
    exe = make_fake(tmp_path, ["a"], {"a": {"kind": "hang"}})
    real, pids = fp.subprocess.Popen, []

    def popen(argv, *a, **k):
        p = real(argv, *a, **k)
        if "--only" in argv:
            pids.append(p.pid)
            os.kill(os.getpid(), sg.SIGTERM)                        # delivered before Popen's caller registers the child
        return p

    monkeypatch.setattr(fp.subprocess, "Popen", popen)
    code, _, err = run_main(tmp_path, exe, capsys=capsys)
    assert code == 130 and "interrupted" in err
    assert len(pids) == 1 and _gone(pids[0])


@pytest.mark.parametrize("sig", ["SIGINT", "SIGTERM"])
def test_signal_in_the_last_run_iteration_still_cancels(tmp_path, capsys, monkeypatch, sig):
    """The signal lands while the only (fast) child is launched, and the child has finished by the next poll: the loop would end with
    nothing running or pending, and must still give 130, no PASS and no times file."""
    import signal as sg
    exe = make_fake(tmp_path, ["a"], {"a": {"sleep": 0.01}})
    real = fp.subprocess.Popen

    def popen(argv, *a, **k):
        p = real(argv, *a, **k)
        if "--only" in argv:
            os.kill(os.getpid(), getattr(sg, sig))
            time.sleep(0.3)                                         # the child is done before the next poll
        return p

    monkeypatch.setattr(fp.subprocess, "Popen", popen)
    code, out, err = run_main(tmp_path, exe, capsys=capsys)
    assert code == 130 and "interrupted" in err and "PASS" not in out
    assert not (tmp_path / "build" / "times.json").exists()


@pytest.mark.parametrize("sig", ["SIGINT", "SIGTERM"])
def test_signal_in_the_last_list_iteration_still_cancels(tmp_path, capsys, sig):
    """Same for `--list`: the fake signals the runner and exits at once, with a bad exit status (a setup error, exit 2, if the signal were
    ignored), so the list is finished in the iteration the signal lands in; cancellation wins and nothing runs after it."""
    exe = make_fake(tmp_path, ["a"], {"a": {}}, list_rc=1, list_signal=sig)
    code, out, err = run_main(tmp_path, exe, capsys=capsys)
    assert code == 130 and "interrupted" in err and "PASS" not in out
    assert not (exe.parent / "started.log").exists()


def test_times_outside_build_is_refused_before_running(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"])
    outside = tmp_path / "outside"
    outside.mkdir()
    sentinel = outside / "existing.txt"
    sentinel.write_text("keep")
    for bad in (sentinel, tmp_path / "other.json", tmp_path / "build" / ".." / "up.json"):
        code = fp.main(["--binary", str(exe), "--times", str(bad), "--mem-gb", "0"])
        err = capsys.readouterr().err
        assert code == 2 and "not a file inside" in err
    assert sentinel.read_text() == "keep" and not (tmp_path / "up.json").exists()
    assert not (exe.parent / "started.log").exists() and not (exe.parent / "list.started").exists()


def test_times_symlink_escapes_are_refused(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"])
    build = tmp_path / "build"
    outside = tmp_path / "outside"
    outside.mkdir()
    (build / "pc").symlink_to(outside)                              # a symlinked directory
    (build / "ok.json.tmp").symlink_to(outside / "t.json")          # a symlinked .tmp
    (build / "link.json").symlink_to(outside / "l.json")            # a symlinked file
    for bad in (build / "pc" / "t.json", build / "ok.json", build / "link.json"):
        code = fp.main(["--binary", str(exe), "--times", str(bad), "--mem-gb", "0"])
        assert code == 2 and "not a file inside" in capsys.readouterr().err
    assert list(outside.iterdir()) == []
    assert not (exe.parent / "list.started").exists()


def test_times_inside_build_is_written(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"])
    code = fp.main(["--binary", str(exe), "--times", str(tmp_path / "build" / "pc" / "t.json"), "--mem-gb", "0"])
    assert code == 0 and set(json.loads((tmp_path / "build" / "pc" / "t.json").read_text())) == {"a"}
    assert not (tmp_path / "build" / "pc" / "t.json.tmp").exists()


# ---- the quick tier (m7-pctest-quick): --quick, --since, --slow-over ----

def quick_main(tmp_path, exe, capsys, monkeypatch, *args, changed=(), times=None, why=""):
    """--quick with git replaced: `changed` is what git would report, `times` the last full run's seconds, `why` what the selector says
    when every function must run."""
    monkeypatch.setattr(fp.functest_select, "default_base", lambda root: "0123456789abcdef")
    monkeypatch.setattr(fp.functest_select, "changed_files", lambda root, ref: list(changed))
    monkeypatch.setattr(fp.functest_select, "changed_tests", lambda root, names, ch: ({c for c in ch if c in names}, [], why))
    if times is not None:
        (tmp_path / "build" / "times.json").write_text(json.dumps(times))
    return run_main(tmp_path, exe, "--quick", *args, capsys=capsys)


def test_quick_skips_the_slow_ones_and_says_so_on_the_last_line(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b", "c", "d"], {"a": {"checks": 5}, "b": {"checks": 7}})
    code, out, err = quick_main(tmp_path, exe, capsys, monkeypatch, times={"a": 1.0, "b": 2.0, "c": 300.0, "d": 40.5})
    assert code == 0
    assert out == "pc-functest QUICK: PASS (12 checks, 2 of 4 functions; 2 skipped, full run: make pc-test)\n"
    assert "c 300s, d 40s" in err or "c 300s, d 41s" in err
    assert "pc-functest: PASS" not in out                       # never the full run's line


def test_quick_runs_a_changed_slow_function_and_a_function_without_a_time(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b", "c"])
    code, out, err = quick_main(tmp_path, exe, capsys, monkeypatch, changed=["c"], times={"a": 1.0, "b": 99.0, "c": 99.0})
    assert code == 0 and out == "pc-functest QUICK: PASS (20 checks, 2 of 3 functions; 1 skipped, full run: make pc-test)\n"
    assert "1 function(s) selected as changed: c" in err and "b 99s" in err
    code, out, _ = quick_main(tmp_path, exe, capsys, monkeypatch, times={})      # no times: nothing skipped
    assert out == "pc-functest QUICK: PASS (30 checks, 3 of 3 functions; 0 skipped, full run: make pc-test)\n"


def test_quick_failure_is_labelled_too_and_fails(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b", "c"], {"a": {"kind": "fail", "checks": 50, "bad": 4}})
    code, out, _ = quick_main(tmp_path, exe, capsys, monkeypatch, times={"a": 1.0, "b": 1.0, "c": 200.0})
    assert code == 1
    assert out.splitlines()[-1] == "pc-functest QUICK: FAIL (4 of 60 checks, 2 of 3 functions; 1 skipped, full run: make pc-test); failed: a (exit 1)"


def test_quick_slow_over_moves_the_cut(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b"])
    _, out, _ = quick_main(tmp_path, exe, capsys, monkeypatch, "--slow-over", "0.5", times={"a": 1.0, "b": 0.2})
    assert out == "pc-functest QUICK: PASS (10 checks, 1 of 2 functions; 1 skipped, full run: make pc-test)\n"


def test_quick_updates_only_the_times_of_what_it_ran(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b"])
    quick_main(tmp_path, exe, capsys, monkeypatch, times={"a": 1.25, "b": 250.0})
    t = json.loads((tmp_path / "build" / "times.json").read_text())
    assert t["b"] == 250.0 and t["a"] != 1.25           # a written time has one decimal: however long `a` took, it is not 1.25


def test_the_full_run_is_unchanged_by_the_quick_options(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"])
    (tmp_path / "build" / "times.json").write_text(json.dumps({"a": 1.0, "b": 999.0}))
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 0 and out == "pc-functest: PASS (20 checks, 2 function(s))\n"


def test_since_and_slow_over_need_quick(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"])
    for opt in (["--since", "HEAD"], ["--slow-over", "5"]):
        with pytest.raises(SystemExit) as e:
            run_main(tmp_path, exe, *opt, capsys=capsys)
        assert e.value.code == 2


def test_quick_with_a_git_failure_runs_every_function(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b"])

    def boom(root, ref):
        raise RuntimeError("no git")
    monkeypatch.setattr(fp.functest_select, "changed_files", boom)
    monkeypatch.setattr(fp.functest_select, "default_base", lambda root: "HEAD")
    (tmp_path / "build" / "times.json").write_text(json.dumps({"a": 1.0, "b": 99.0}))        # b is slow and "changed": it must run
    code, out, err = run_main(tmp_path, exe, "--quick", capsys=capsys)
    assert code == 0 and "cannot tell what changed" in err and "every function runs" in err
    assert out == ("pc-functest QUICK: PASS (20 checks, 2 of 2 functions; 0 skipped, all run because cannot tell what changed since HEAD (no git), "
                   "full run: make pc-test)\n")


def test_quick_with_a_bad_since_ref_runs_every_function(tmp_path, capsys, monkeypatch):
    """The real git, a ref that does not exist: the slow function is not skipped and a failing one is found."""
    exe = make_fake(tmp_path, ["a", "b"], {"b": {"kind": "fail", "checks": 5, "bad": 1}})
    (tmp_path / "build" / "times.json").write_text(json.dumps({"a": 1.0, "b": 99.0}))
    code, out, err = run_main(tmp_path, exe, "--quick", "--since", "no-such-ref", capsys=capsys)
    assert code == 1 and "every function runs" in err
    assert out.splitlines()[-1].startswith("pc-functest QUICK: FAIL (1 of 15 checks, 2 of 2 functions; 0 skipped, all run because")
    assert "failed: b" in out.splitlines()[-1]


def test_quick_runs_everything_when_the_selector_says_so(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "b", "c"])
    code, out, err = quick_main(tmp_path, exe, capsys, monkeypatch, changed=["include/x.h"], times={"a": 1.0, "b": 99.0, "c": 99.0},
                                why="include/x.h is part of src/pc/runtime/r.c, shared code")
    assert code == 0
    assert out == ("pc-functest QUICK: PASS (30 checks, 3 of 3 functions; 0 skipped, all run because include/x.h is part of src/pc/runtime/r.c, "
                   "shared code, full run: make pc-test)\n")
    assert "every function runs: include/x.h" in err


# ---- --fail-on (m7-sanpar r1): the sanitizer run's way to fail a child on a report in its output ----

SAN = r"AddressSanitizer|LeakSanitizer|runtime error:|UndefinedBehaviorSanitizer"


def test_fail_on_fails_a_child_that_passes_with_a_report_in_its_output(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b", "c"], {"b": {"kind": "report"}})
    code, out, _ = run_main(tmp_path, exe, "--fail-on", SAN, capsys=capsys)
    assert code == 1
    assert "runtime error: shift exponent 40" in out                              # b's whole output is printed
    last = out.splitlines()[-1]
    assert last.startswith("pc-functest: FAIL (") and "failed: b (output matches /" in last and "a (" not in last and "c (" not in last
    assert "x.c:1:1: runtime error: shift exponent 40 is too large" in last      # the reason names the first matching line


def test_without_fail_on_the_same_child_passes(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"], {"b": {"kind": "report"}})
    code, out, _ = run_main(tmp_path, exe, capsys=capsys)
    assert code == 0 and out == "pc-functest: PASS (20 checks, 2 function(s))\n"


def test_fail_on_reports_every_failing_function_not_only_the_first(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b", "c", "d"], {"a": {"kind": "report"}, "c": {"kind": "reportexit"}, "d": {"kind": "fail", "bad": 1}})
    code, out, _ = run_main(tmp_path, exe, "--fail-on", SAN, "-j", "1", capsys=capsys)
    assert code == 1
    for needle in ("--- a: FAIL", "--- c: FAIL", "--- d: FAIL", "AddressSanitizer: heap-buffer-overflow", "FAIL check x in d"):
        assert needle in out
    last = out.splitlines()[-1]
    assert last.startswith("pc-functest: FAIL (") and "a (" in last and "c (exit 1, output matches" in last and "d (exit 1)" in last and "b (" not in last


def test_fail_on_leaves_clean_children_alone(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a", "b"])
    code, out, _ = run_main(tmp_path, exe, "--fail-on", SAN, capsys=capsys)
    assert code == 0 and out == "pc-functest: PASS (20 checks, 2 function(s))\n"


def test_a_bad_fail_on_regex_is_a_usage_error(tmp_path, capsys):
    exe = make_fake(tmp_path, ["a"])
    with pytest.raises(SystemExit) as e:
        fp.main(["--binary", str(exe), "--fail-on", "("])
    assert e.value.code == 2 and "--fail-on" in capsys.readouterr().err


def test_the_children_inherit_the_environment(tmp_path, capsys, monkeypatch):
    monkeypatch.setenv("ASAN_OPTIONS", "detect_leaks=1:x=y")
    monkeypatch.setenv("UBSAN_OPTIONS", "halt_on_error=1")
    exe = make_fake(tmp_path, ["a"], {"a": {"kind": "env"}})
    code, out, _ = run_main(tmp_path, exe, "-v", capsys=capsys)
    assert code == 0 and "asan=detect_leaks=1:x=y ubsan=halt_on_error=1" in out


# m7-localload1: machine-wide local test slots (tools/localslot.py) and the lone rerun of a timed-out function

import subprocess  # noqa: E402
import localslot  # noqa: E402    (tools/ is on sys.path through functest_par)

HOLDER = """import sys, time
sys.path.insert(0, {tools!r})
import localslot
with localslot.hold("holder") as k:
    print("held", k, flush=True)
    sys.stdin.read()
"""


@pytest.fixture
def slots(tmp_path, monkeypatch):
    """A slot folder of this test's own, N = 1; returns a starter of an outside holder (a separate process) that holds the slot
    until it is killed (or the test process is gone), never for a time."""
    d = tmp_path / "slots"
    monkeypatch.setenv("MML_LOCAL_SLOT_DIR", str(d))
    monkeypatch.setenv("MML_LOCAL_SLOTS", "1")
    monkeypatch.delenv("MML_LOCAL_SLOT_HOLDER", raising=False)
    procs = []

    def hold_outside():
        p = subprocess.Popen([sys.executable, "-c", HOLDER.format(tools=str(ROOT / "tools"))], stdin=subprocess.PIPE,
                             stdout=subprocess.PIPE, text=True)
        procs.append(p)
        assert p.stdout.readline().startswith("held 0")
        return p
    yield hold_outside
    for p in procs:
        p.kill()
        p.wait()


class Says(io.StringIO):
    """The runner's messages; `then()` is called once, when WORDS have been said."""

    def __init__(self, words, then):
        super().__init__()
        self.words, self.then = words, then

    def write(self, text):
        n = super().write(text)
        if self.then and self.words in self.getvalue():
            then, self.then = self.then, None
            then()
        return n


def test_a_second_run_waits_for_the_slot_and_its_timeout_starts_after(tmp_path, capsys, slots, monkeypatch):
    holder = slots()
    exe = make_fake(tmp_path, ["a"])
    real, t0, said = localslot.hold, [], []

    @contextlib.contextmanager
    def hold(*a, **k):                                             # the holder goes 5 s after the run has found the slot taken, however late that is
        def waiting():
            t0.append(time.monotonic())
            threading.Timer(5, holder.kill).start()
        said.append(Says("waiting for a local test slot", waiting))
        with real(*a, **dict(k, out=said[0])) as slot:
            holder.wait()                                          # a dying process frees its lock first: the clock stands still before the run goes on
            yield slot
    monkeypatch.setattr(fp.localslot, "hold", hold)
    # the runner's clock counts the whole wait, and stands still from the holder's end: only a wait that was counted can pass a cap
    monkeypatch.setattr(fp, "time", ready_clock.HangClock(lambda: holder.poll() is None, step=float("inf")))
    code, out, err = run_main(tmp_path, exe, "--timeout", "4", "--deadline", "4", capsys=capsys)
    assert time.monotonic() - t0[0] >= 5                         # it waited 5 s for the holder (more than either cap) ...
    assert code == 0 and out.splitlines()[-1] == "pc-functest: PASS (10 checks, 1 function(s))"     # ... and neither clock counted the wait
    assert f"functest_par: waiting for a local test slot (1 in use: {holder.pid} in " in said[0].getvalue()
    assert "got local test slot 0 after" in said[0].getvalue()


def test_a_killed_holder_frees_its_slot(tmp_path, capsys, slots):
    holder = slots()
    holder.kill()
    holder.wait()
    exe = make_fake(tmp_path, ["a"])
    code, out, err = run_main(tmp_path, exe, capsys=capsys)
    assert code == 0 and "waiting" not in err


def test_a_nested_caller_takes_no_second_slot(tmp_path, slots, capsys):
    exe = make_fake(tmp_path, ["a"])
    with localslot.hold("outer") as k:                             # the outer caller (as san_test or a wrapper would) holds the only slot
        assert k == 0 and os.environ["MML_LOCAL_SLOT_HOLDER"] == str(os.getpid())
        r = subprocess.run([sys.executable, str(ROOT / "tools/pc/functest_par.py"), "--binary", str(exe), "--mem-gb", "0", "--times",
                            str(ROOT / "build/pc/test-localload1-unused.json")], capture_output=True, text=True, timeout=60)
        # a nested functest_par (a child: its ancestor holds the slot) runs at once
        assert r.returncode in (0, 2) and "waiting" not in r.stderr, r.stderr
    assert "MML_LOCAL_SLOT_HOLDER" not in os.environ


def test_an_unrelated_process_with_a_stale_holder_mark_still_waits(tmp_path, slots, monkeypatch):
    holder = slots()
    monkeypatch.setenv("MML_LOCAL_SLOT_HOLDER", "1")               # not an ancestor holding anything: ignored
    says = Says("waiting for a local test slot", holder.kill)      # the slot is free only when the caller has said that it waits
    with localslot.hold("t", out=says, poll=0.05) as k:
        assert k == 0
    assert says.then is None, "it did not wait: " + says.getvalue()


def test_no_gate_with_zero_slots(tmp_path, slots, monkeypatch, capsys):
    holder = slots()                                               # the one slot is busy ...
    monkeypatch.setenv("MML_LOCAL_SLOTS", "0")                     # ... but 0 = no gate
    exe = make_fake(tmp_path, ["a"])
    code, _, err = run_main(tmp_path, exe, capsys=capsys)
    assert code == 0 and "waiting" not in err
    assert holder.poll() is None                                   # it was busy to the end
    holder.kill()


def test_the_wait_reminds_and_a_signal_cancels_it(tmp_path, slots):
    slots()
    exe = make_fake(tmp_path, ["a"])
    sup = fp.Supervisor()
    with sup:
        says = Says("still waiting for a local test slot after", lambda: setattr(sup, "signum", 15))       # the signal comes after the reminder
        guard = threading.Timer(ready_clock.GUARD, lambda: setattr(sup, "signum", 15))
        guard.start()
        try:
            code, line = fp.run(sup, ["a"], exe, 1, 5, 0, False, tmp_path / "build" / "t.json", remind=0.5, err=says)
        finally:
            guard.cancel()
    assert (code, line) == (130, None)
    assert says.then is None, "no reminder: " + says.getvalue()


def test_under_pytest_without_a_slot_folder_the_gate_is_off(monkeypatch):
    monkeypatch.delenv("MML_LOCAL_SLOT_DIR", raising=False)
    monkeypatch.delenv("MML_LOCAL_SLOTS", raising=False)
    assert localslot.gate_off_reason() == "under pytest"


def test_a_timeout_reruns_alone_with_twice_the_cap_and_its_rerun_is_the_verdict(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "s", "b"], {"s": {"kind": "slowonce", "first": 600}})
    time_the_hang(monkeypatch, exe, "s", ["a", "b"])
    code, out, err = run_main(tmp_path, exe, "--timeout", "3", "-j", "3", capsys=capsys)
    assert code == 0, out
    assert "functest_par: timed out: s (3 s); it runs again alone after the others, cap 6 s" in err and "functest_par: rerun of s: PASS (" in err
    assert out.splitlines()[-1].startswith("pc-functest: PASS (30 checks, 3 function(s); rerun alone after a timeout: s PASS ")
    assert "--- s: FAIL" not in out
    started = [l.split() for l in (exe.parent / "started.log").read_text().splitlines()]
    assert [n for n, _ in started].count("s") == 2 and started[-1][0] == "s"        # the rerun came last, after the pool


def test_a_function_that_times_out_twice_fails_naming_both(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "h"], {"h": {"kind": "hang"}})
    time_the_hang(monkeypatch, exe, "h", ["a"])
    t0 = time.monotonic()
    code, out, err = run_main(tmp_path, exe, "--timeout", "3", "-j", "2", capsys=capsys)
    assert 9 <= time.monotonic() - t0 < 300                         # 3 s, then 6 s alone
    assert code == 1 and "rerun of h: FAIL (" in err
    assert out.splitlines()[-1].endswith("; failed: h (timeout after 3 s, rerun alone: timeout after 6 s)")
    assert "rerun alone after a timeout: h FAIL 6 s" in out.splitlines()[-1]


def test_a_timeout_whose_output_holds_a_failed_check_is_not_rerun(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["a", "f"], {"f": {"kind": "failedhang"}})
    time_the_hang(monkeypatch, exe, "f", ["a"])
    code, out, err = run_main(tmp_path, exe, "--timeout", "3", "-j", "2", capsys=capsys)
    assert code == 1 and "rerun" not in err and "rerun" not in out
    assert "--- f: FAIL (timeout after 3 s)" in out and "x.c:12: FAILED: a == b" in out
    assert [l.split()[0] for l in (exe.parent / "started.log").read_text().splitlines()].count("f") == 1


def test_no_rerun_flag_and_the_deadline_grows_by_each_rerun(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["s"], {"s": {"kind": "slowonce", "first": 600}})
    time_the_hang(monkeypatch, exe, "s")
    code, out, _ = run_main(tmp_path, exe, "--timeout", "3", "--no-rerun", capsys=capsys)
    assert code == 1 and "s (timeout after 3 s)" in out
    (exe.parent / "s.ran").unlink()
    # a deadline of 3.5 s: the pool's 3 s timeout fits, the rerun (cap 6 s) runs past 3.5 s yet passes, since it raised the deadline by its cap
    code, out, _ = run_main(tmp_path, exe, "--timeout", "3", "--deadline", "3.5", capsys=capsys)
    assert code == 0 and "rerun alone after a timeout: s PASS" in out


def test_the_deadline_stops_the_pool_without_blaming_the_unfinished(tmp_path, capsys, monkeypatch):
    exe = make_fake(tmp_path, ["bad", "h1", "h2"], {"bad": {"kind": "fail"}, "h1": {"kind": "hang"}, "h2": {"kind": "hang"}})
    times = tmp_path / "build" / "times.json"
    times.write_text(json.dumps({"bad": 9.0, "h1": 5.0, "h2": 1.0}))
    time_the_hang(monkeypatch, exe, "h1")
    code, out, _ = run_main(tmp_path, exe, "-j", "1", "--timeout", "60", "--deadline", "1", capsys=capsys)
    last = out.splitlines()[-1]
    assert code == 1 and "--- h" not in out and "--- bad: FAIL" in out
    assert last.endswith("; whole-run deadline: 1 s passed, stopped: h1, not run: h2; failed: bad (exit 1)"), last      # only `bad` is blamed


class _Clock:
    """A fake time for _run: sleep() moves it on, monotonic() reads it; no process, no file but the times file."""
    def __init__(self):
        self.t = 100.0

    def monotonic(self):
        return self.t

    def sleep(self, s):
        self.t += s


def _fake_jobs(monkeypatch, clock, plan):
    """fp.Job replaced by an in-memory job: plan[name] is a list of kinds, one per start ("hang" or "pass" after 1 s, "fail" after 1 s)."""
    starts = []

    class FakeJob:
        def __init__(self, sup, name, binary, mem_bytes, fail_on=None):
            self.name, self.fail_on, self.start, self.timed_out = name, fail_on, clock.t, False
            self.kind = plan[name][sum(1 for n in starts if n == name)]
            starts.append(name)
            self.status, self.output, self.seconds = None, "", 0.0

        def poll(self, cap):
            el = clock.t - self.start
            if self.kind == "hang":
                if el <= cap:
                    return None
                self.timed_out = True
                return -9
            return None if el < 1 else (0 if self.kind == "pass" else 1)

        def finish(self, rc):
            self.seconds = clock.t - self.start
            self.output = "pc-functest: PASS (10 checks, 1 function(s))\n" if rc == 0 else ""
            self.status = fp.classify(rc, self.output, self.timed_out, self.seconds, self.fail_on)

        def close(self):
            pass

    monkeypatch.setattr(fp, "Job", FakeJob)
    monkeypatch.setattr(fp.time, "monotonic", clock.monotonic)
    monkeypatch.setattr(fp.time, "sleep", clock.sleep)
    return starts


class _Sup:
    signum = 0


def _run_fake(tmp_path, names, timeout, deadline, poll, jobs=1):
    import io
    out, err = io.StringIO(), io.StringIO()
    code, line = fp._run(_Sup(), names, "fake", jobs, timeout, 0, False, tmp_path / "times.json", poll, out, None, None, "make pc-test", None,
                         deadline, True, err)
    return code, line, err.getvalue()


@pytest.mark.parametrize("poll", [1.0, 1.5])         # the timeout lands exactly at the deadline (3 s), or is seen just past it (4.5 s)
def test_a_clean_timeout_at_the_deadline_still_gets_its_lone_rerun(tmp_path, monkeypatch, poll):
    clock = _Clock()
    starts = _fake_jobs(monkeypatch, clock, {"s": ["hang", "pass"]})
    code, line, err = _run_fake(tmp_path, ["s"], 3, 3, poll)
    assert starts == ["s", "s"], (starts, line)                      # two invocations: the pool's, then the lone rerun
    assert "functest_par: rerun of s: PASS (" in err and "not rerun" not in line
    assert code == 0 and line.startswith("pc-functest: PASS (10 checks, 1 function(s); rerun alone after a timeout: s PASS "), line


def test_a_rerun_that_times_out_past_the_deadline_still_fails_as_a_timeout(tmp_path, monkeypatch):
    clock = _Clock()
    _fake_jobs(monkeypatch, clock, {"h": ["hang", "hang"]})
    code, line, _ = _run_fake(tmp_path, ["h"], 3, 3, 1.0)
    assert code == 1 and line.endswith("; failed: h (timeout after 4 s, rerun alone: timeout after 7 s)"), line


def test_a_real_failure_at_the_deadline_gets_no_rerun(tmp_path, monkeypatch):
    clock = _Clock()
    starts = _fake_jobs(monkeypatch, clock, {"s": ["hang", "pass"], "f": ["fail", "pass"]})
    code, line, err = _run_fake(tmp_path, ["f", "s"], 3, 3, 1.0, jobs=2)
    assert starts.count("f") == 1 and starts.count("s") == 2, starts
    assert code == 1 and line.endswith("; failed: f (exit 1)") and "rerun of f" not in err, line
