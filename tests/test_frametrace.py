"""The buffer-phase trace tools (m7-bufphase r2): the trace validator, the Redux wrapper's evidence checks and output confinement, and the PC
runner `tools/pc/frametrace_pc.py` (confinement before any subprocess, supervision of a stalled or interrupted run, the partial trace
kept). A fake debugger stands in for gdb; synthetic data only, no Redux, no game data."""
import json
import os
import signal
import stat
import subprocess
import sys
import textwrap
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import frametrace_pc as fp  # noqa: E402
import game_run  # noqa: E402
import ready_clock  # noqa: E402
import redux_frame as rf  # noqa: E402
import redux_frametrace as rt  # noqa: E402
import redux_otmap  # noqa: E402


def trace_text(tops=5, cds=((3, 1),), marker=True, over=None):
    """A whole trace: passes 1..tops, a `C` line before the first top after each pass listed in `cds` (a pass, then the line's count)."""
    lines, c = [], 0
    for p in range(1, tops + 1):
        if any(p == at for at, _ in cds):
            lines.append("C vbl=1")
            c += 1
        lines.append(f"T {p} cd={c} since={p} vbl={2 * p} buf={p % 2}")
        lines.append(f"V a0=1 vbl={2 * p}")
    n = len(lines)
    text = "\n".join(lines) + "\n"
    if marker:
        end = dict(lines=n, tops=tops, cds=c, pass_=tops)
        end.update(over or {})
        text += f"E lines={end['lines']} tops={end['tops']} cds={end['cds']} pass={end['pass_']}\n"
    return text


# --- validate_trace -----------------------------------------------------------------------------------------------------

def test_a_whole_trace_validates():
    assert rf.validate_trace(trace_text()) == []
    assert rf.validate_trace(trace_text(), stop={"pass": 4, "cd": 1, "since": 4}, min_pass=5) == []


@pytest.mark.parametrize("text, why", [
    ("", "empty"),
    (trace_text(marker=False), "no completion marker"),
    (trace_text().rsplit("\n", 2)[0] + "\n", "no completion marker"),             # cut off before the marker
    (trace_text() + "T 6 cd=1 since=6 vbl=1\n", "not the last line"),
    (trace_text() + trace_text().splitlines()[-1] + "\n", "several"),
    ("E lines=x\n", "malformed completion marker"),
    (trace_text(over=dict(lines=999)), "marker counts lines=999"),
    (trace_text(over=dict(tops=7)), "marker counts tops=7"),
    (trace_text(over=dict(cds=2)), "marker counts cds=2"),
    (trace_text(over=dict(pass_=9)), "marker counts pass=9"),
])
def test_a_missing_cut_off_or_miscounted_trace_is_refused(text, why):
    problems = rf.validate_trace(text)
    assert problems and any(why in p for p in problems), problems


def test_a_gap_a_repeat_and_a_wrong_cd_are_refused():
    base = trace_text().splitlines()
    gap = "\n".join(l for l in base if not l.startswith("T 3 ")) + "\n"
    assert "pass 4 where pass 3 was expected" in rf.validate_trace(gap)[0]
    again = "\n".join(base[:5] + [l for l in base if l.startswith("T 2 ")] + base[5:]) + "\n"
    assert "where pass" in rf.validate_trace(again)[0]
    wrong = trace_text().replace("T 4 cd=1", "T 4 cd=0")
    assert any("says cd=0, 1 `C` line(s) came before it" in p for p in rf.validate_trace(wrong))


def test_the_trace_must_reach_the_stopping_moment_with_its_own_counters():
    t = trace_text(tops=5)
    assert any("no pass 9" in p for p in rf.validate_trace(t, stop={"pass": 9, "cd": 1, "since": 9}))
    assert any("says cd=1 since=4, the moment says cd=1 since=5" in p for p in rf.validate_trace(t, stop={"pass": 4, "cd": 1, "since": 5}))
    assert any("reaches pass 5, not the 6 asked for" in p for p in rf.validate_trace(t, min_pass=6))


# --- the Redux wrapper ----------------------------------------------------------------------------------------------------

PRESSES = []
LOG_OK = ("frame 1\nmoment 1 cd:1+3 pass=4 cd=1 since=4 frame=1 stage=0 window=0x00000000 buf=0 counter=3 db=0x800c0c48 off=0 sx=0 sy=0 mode=1 "
          "w=320 h=240 bpp=16 bytes=153600\nend errors=0 moments=1\n")


@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "pc").mkdir(parents=True)
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    monkeypatch.setattr(rf, "BUILD", build)
    monkeypatch.setattr(rf, "SCRATCH_PARENT", build / "pc" / "frame-work")
    mfile = tmp_path / "moments.yaml"
    mfile.write_text("moments: []\n")
    return type("World", (), {"tmp": tmp_path, "build": build, "out": build / "pc" / "bufphase", "moments": mfile})


def run_wrapper(world, capsys, monkeypatch, result, trace=None, extra=()):
    """Runs redux_frametrace.main with run_once mocked: `result` its (ok, message, log text) and `trace` the file text it publishes."""
    calls = []

    def fake_run_once(index, moments, cue, elf, exe, timeout, out, redux, **kw):
        calls.append(kw)
        Path(out).mkdir(parents=True, exist_ok=True)          # run_once makes the directory
        if trace is not None:
            rf.publish_bytes(kw["trace"], trace.encode(), "the pass trace")
        return result[0], result[1], result[2], [None], None

    monkeypatch.setattr(rf, "run_once", fake_run_once)
    rc = rt.main(["--until", "cd:1+3", "--moments", str(world.moments), "--out", str(world.out), *extra])
    cap = capsys.readouterr()
    return rc, cap.out, cap.err, calls


def test_a_clean_log_and_a_whole_trace_pass_and_both_files_are_published(world, capsys, monkeypatch):
    rc, out, err, calls = run_wrapper(world, capsys, monkeypatch, (True, "all moments taken", LOG_OK), trace_text(tops=5, cds=((2, 1),)))
    assert rc == 0 and err == "", out
    assert (world.out / "redux.trace").read_text().endswith("\n") and (world.out / "trace-run.log").read_text() == LOG_OK


def test_a_probe_error_in_the_log_fails_even_when_the_run_said_ok(world, capsys, monkeypatch):
    """the review's reproduction: a failed trace-only breakpoint leaves `end errors=1` while every moment is reachable"""
    log = LOG_OK.replace("end errors=0", "error 1 breakpoint 0x80012345 not set: x\nend errors=1")
    rc, out, err, _ = run_wrapper(world, capsys, monkeypatch, (True, "all moments taken", log), trace_text(tops=5, cds=((2, 1),)))
    assert rc == 1 and "the probe recorded 1 error(s)" in out and "FAIL" in out.strip().splitlines()[-1]


@pytest.mark.parametrize("log, why", [
    ("", "does not parse"),
    ("frame 1\nend errors=0 moments=0\n", "was never reached"),
    (LOG_OK.replace("\nend errors=0 moments=1\n", "\n"), "no `end` line"),
])
def test_a_missing_or_unfinished_probe_log_fails(world, capsys, monkeypatch, log, why):
    rc, out, err, _ = run_wrapper(world, capsys, monkeypatch, (True, "all moments taken", log), trace_text(tops=5, cds=((2, 1),)))
    assert rc == 1 and why in out


@pytest.mark.parametrize("trace, why", [
    (None, "the trace cannot be read"),
    ("", "the trace is empty"),
    (trace_text(tops=5, cds=((2, 1),), marker=False), "no completion marker"),
    (trace_text(tops=5, cds=((2, 1),), over=dict(lines=1)), "marker counts lines=1"),
    (trace_text(tops=3, cds=((2, 1),)), "no pass 4"),                                      # ends before the stopping moment
    (trace_text(tops=5, cds=((2, 1),)).replace("T 4 cd=1 since=4", "T 4 cd=1 since=9"), "says cd=1 since=9"),      # another moment's counters
])
def test_a_missing_empty_cut_off_or_short_trace_fails(world, capsys, monkeypatch, trace, why):
    rc, out, err, _ = run_wrapper(world, capsys, monkeypatch, (True, "all moments taken", LOG_OK), trace)
    assert rc == 1 and why in out, out


def test_a_failed_run_is_exit_1_without_judging_the_evidence(world, capsys, monkeypatch):
    rc, out, err, _ = run_wrapper(world, capsys, monkeypatch, (False, "wall-clock timeout of 5 s", ""), None)
    assert rc == 1 and "wall-clock timeout" in out, err


def test_the_wrapper_publishes_trace_run_log_through_the_checked_helpers(world):
    src = (ROOT / "tools" / "pc" / "redux_frametrace.py").read_text()
    assert ".replace(" not in src and "publish_bytes(run_log" in src and 'checked_destination(out / "trace-run.log"' in src


def test_the_wrapper_refuses_an_unsafe_output_before_redux_starts(world, capsys, monkeypatch, tmp_path):
    outside = tmp_path / "outside"
    outside.mkdir()
    victim = tmp_path / "victim.txt"
    victim.write_text("keep")
    world.out.mkdir(parents=True)
    # an outside --out
    rc, out, err, calls = run_wrapper(world, capsys, monkeypatch, (True, "x", LOG_OK), None, extra=["--out", str(outside)])
    assert rc == 2 and "setup error" in err and calls == []
    # the final trace is a link, the final run log is a link, a hard link
    for name in ("redux.trace", "trace-run.log"):
        (world.out / name).symlink_to(victim)
        rc, out, err, calls = run_wrapper(world, capsys, monkeypatch, (True, "x", LOG_OK), None)
        assert rc == 2 and "symbolic link" in err and calls == [] and victim.read_text() == "keep"
        (world.out / name).unlink()
        os.link(victim, world.out / name)
        rc, out, err, calls = run_wrapper(world, capsys, monkeypatch, (True, "x", LOG_OK), None)
        assert rc == 2 and "setup error" in err and calls == [] and victim.read_text() == "keep"
        (world.out / name).unlink()
    # a directory link among the components
    real = world.build / "pc" / "real"
    real.mkdir()
    (world.build / "pc" / "linked").symlink_to(real)
    rc, out, err, calls = run_wrapper(world, capsys, monkeypatch, (True, "x", LOG_OK), None, extra=["--out", str(world.build / "pc" / "linked" / "x")])
    assert rc == 2 and "setup error" in err and calls == [] and not (real / "x").exists()


# --- the probe's trace, run for real under libluajit (tests/test_redux_frame_probe.py's harness) ------------------------------

sys.path.insert(0, str(ROOT / "tests"))
import test_redux_frame_probe as tp  # noqa: E402

pytestmark_lua = pytest.mark.skipif(not tp.lua_available(), reason="libluajit-5.1 is not installed")
TRACE_SYMS = tp.SYMS.replace("Frame_buf = 0x80098934 }", """Frame_buf = 0x80098934, Cd_state = 0x80098800, Cd_state_ticks = 0x80098828,
    Cd_result = 0x80098A98, Cd_last_status = 0x80098AB8, VSync = 0x80012400, DrawSync = 0x80012410, PutDispEnv = 0x80012420, DrawOTag = 0x80012430,
    CdControl = 0x80012440, CdControlB = 0x80012450, Cd_ready_cb_ring = 0x80012460, Cd_ready_cb_buffer = 0x80012470, Cd_sync_cb = 0x80012480,
    Cd_state_read_chunks = 0x80012490 }""")


def run_traced(tmp_path, steps, trace_path):
    """The probe with MML_FRAME_TRACE=`trace_path`; steps as in the press tests plus `F` (the smoke's on_finish: the final dump)."""
    driver = tp.DRIVER.replace('''    elseif step == "C" then bps[0x80012345]()''', '''    elseif step == "C" then bps[0x80012345]()
    elseif step == "F" then MML_SMOKE.on_finish()''')
    assert driver != tp.DRIVER
    (tmp_path / "syms.lua").write_text(TRACE_SYMS)
    (tmp_path / "out").mkdir(exist_ok=True)
    (tmp_path / "driver.lua").write_text(driver)
    env = dict(os.environ, MML_FRAME_LOG=str(tmp_path / "frame.log"), MML_FRAME_OUT=str(tmp_path / "out"), MML_FRAME_SYMS=str(tmp_path / "syms.lua"),
               MML_FRAME_MOMENTS="pass:999999", MML_FRAME_PRESS="", MML_TEST_PROBE=str(tp.PROBE), MML_TEST_STEPS=steps,
               MML_FRAME_TRACE=str(trace_path))
    child = (
        "import ctypes, sys\n"
        f"L = ctypes.CDLL({tp.LIB!r})\n"
        "L.luaL_newstate.restype = ctypes.c_void_p\n"
        "st = L.luaL_newstate(); L.luaL_openlibs(ctypes.c_void_p(st))\n"
        "L.luaL_loadfile.argtypes = [ctypes.c_void_p, ctypes.c_char_p]\n"
        "L.lua_pcall.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int]\n"
        "L.lua_tolstring.restype = ctypes.c_char_p; L.lua_tolstring.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]\n"
        f"rc = L.luaL_loadfile(ctypes.c_void_p(st), {str(tmp_path / 'driver.lua').encode()!r})\n"
        "rc = rc or L.lua_pcall(ctypes.c_void_p(st), 0, 0, 0)\n"
        "if rc:\n"
        "    sys.stderr.write((L.lua_tolstring(ctypes.c_void_p(st), -1, None) or b'?').decode()); sys.exit(3)\n"
        "sys.stdout.flush()\n"
    )
    r = subprocess.run([sys.executable, "-c", child], capture_output=True, text=True, timeout=120, env=env)
    assert r.returncode == 0, r.stderr
    assert "LOAD-ERROR" not in r.stdout, r.stdout
    return (tmp_path / "frame.log").read_text() if (tmp_path / "frame.log").is_file() else ""


@pytestmark_lua
def test_the_probes_final_dump_writes_a_whole_trace_with_its_marker(tmp_path):
    trace = tmp_path / "t.trace"
    log = run_traced(tmp_path, "TVTVCTVTVF", trace)
    text = trace.read_text()
    assert rf.validate_trace(text) == []
    assert text.splitlines()[-1].startswith("E lines=") and "tops=4 cds=1 pass=4" in text.splitlines()[-1]
    parsed = rf.parse_log(log)
    assert parsed["end"] == {"errors": 0, "moments": 0} and parsed["errors"] == []


@pytestmark_lua
def test_a_trace_cut_off_before_the_final_dump_has_no_marker_and_no_end_line(tmp_path):
    trace = tmp_path / "t.trace"
    log = run_traced(tmp_path, "TVTVTV", trace)          # no `F`: the 300-frame dumps never came
    assert rf.validate_trace(trace.read_text()) != []
    assert "end errors=" not in log


@pytestmark_lua
def test_a_trace_that_cannot_be_written_is_a_probe_error_not_silence(tmp_path):
    """/dev/full accepts the open and fails the flush with ENOSPC: the probe records an error, `end errors=1`, and validate_log says so"""
    if not Path("/dev/full").exists():
        pytest.skip("no /dev/full")
    log = run_traced(tmp_path, "TVTVF", Path("/dev/full"))
    parsed = rf.parse_log(log)
    assert parsed["end"] is not None and parsed["end"]["errors"] >= 1
    assert any("trace" in e and "No space left" in e for e in parsed["errors"]), parsed["errors"]
    assert any("the probe recorded" in p for p in rf.validate_log(parsed, []))


# --- the PC runner ------------------------------------------------------------------------------------------------------

FAKE = textwrap.dedent("""\
    #!{python}
    import os, signal, subprocess, sys, time
    mode = {mode!r}
    out = os.fdopen(int(os.environ["TRACE_FD"]), "w", closefd=False)
    open({ran!r}, "w").write("ran")
    def passes(n):
        for p in range(1, n + 1):
            out.write("T %d cd=0 since=%d vbl=%d\\n" % (p, p, 2 * p))
        out.flush()
    if mode == "good":
        passes(6)
        out.write("E lines=6 tops=6 cds=0 pass=6\\n"); out.flush()
        print("pc_game: frames 6 reached")
        sys.exit(0)
    if mode == "badexit":
        passes(6)
        out.write("E lines=6 tops=6 cds=0 pass=6\\n"); out.flush()
        print("pc_game: frames 6 reached")
        sys.exit(3)
    if mode == "nomarker":
        passes(6)
        print("pc_game: frames 6 reached")
        sys.exit(0)
    if mode == "noframes":
        passes(6)
        out.write("E lines=6 tops=6 cds=0 pass=6\\n"); out.flush()
        sys.exit(0)
    child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(600)"])
    with open({kid!r}, "w") as f:                      # written here, before the stop: the child may not have started by then
        f.write(str(child.pid))
    passes(3)
    if mode == "interrupt":
        os.kill(os.getppid(), signal.SIGTERM)
    signal.signal(signal.SIGTERM, signal.SIG_IGN)      # a stubborn debugger: only SIGKILL stops it
    open({kid!r} + "-ready.new", "w").write("up")
    os.rename({kid!r} + "-ready.new", {kid!r} + "-ready")
    time.sleep(600)
""")


@pytest.fixture
def runner(world, monkeypatch):
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra: ["--cue", "x.cue"])
    prog = world.tmp / "pc_game"
    prog.write_text("")

    def make(mode):
        fake = world.tmp / f"fake-gdb-{mode}"
        ran, kid = world.tmp / f"ran-{mode}", world.tmp / f"kid-{mode}"
        fake.write_text(FAKE.format(python=sys.executable, mode=mode, ran=str(ran), kid=str(kid)))
        fake.chmod(0o755)
        return fake, ran, kid

    def run(mode, *extra, name="t.trace", out=None):
        fake, ran, kid = make(mode)
        rc = fp.main(["--frames", "6", "--moments", str(world.moments), "--out", str(out or world.out), "--name", name,
                      "--program", str(prog), "--gdb", str(fake), "--timeout", "30", "--grace", "0.5", *extra])
        return rc, ran, kid

    return run


def test_a_whole_run_passes_and_publishes_the_trace_and_the_gdb_log(runner, world, capsys):
    rc, ran, kid = runner("good")
    cap = capsys.readouterr()
    assert rc == 0 and "frametrace-pc: PASS" in cap.out
    assert (world.out / "t.trace").read_text().splitlines()[-1] == "E lines=6 tops=6 cds=0 pass=6"
    assert "frames 6 reached" in (world.out / "t.trace.log").read_text()
    assert not list((world.build / "pc" / "frame-work").glob("mml-frametrace-*"))              # the scratch directory is gone


@pytest.mark.parametrize("mode, why", [("badexit", "gdb exited with status 3"), ("nomarker", "no completion marker"),
                                       ("noframes", "did not end by its frame bound")])
def test_a_bad_exit_a_missing_marker_or_a_missing_frame_bound_line_fails(runner, world, capsys, mode, why):
    rc, ran, kid = runner(mode)
    out = capsys.readouterr().out
    assert rc == 1 and why in out and "FAIL" in out.strip().splitlines()[-1]
    assert (world.out / "t.trace").is_file()                                                   # kept


def alive(pid):
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    return True


def wait_dead(pid, seconds=ready_clock.GUARD):
    end = time.monotonic() + seconds
    while alive(pid) and time.monotonic() < end:
        time.sleep(0.05)
    return not alive(pid)


def test_a_stalled_inferior_is_stopped_with_its_group_and_the_partial_trace_is_kept(runner, world, capsys, monkeypatch):
    ready_clock.install(monkeypatch, fp, ready_clock.published(world.tmp / "kid-stall-ready"))     # the passes are written by then
    t0 = time.monotonic()
    rc, ran, kid = runner("stall", "--timeout", "10")                # 10 s (from 1.0 d860c01b56): the fake must have written its passes
    cap = capsys.readouterr()
    assert rc == 1 and "no exit within 10 s" in cap.out and "no completion marker" in cap.out
    assert time.monotonic() - t0 < 300                                   # a hang guard: the fake sleeps 600 s
    text = (world.out / "t.trace").read_text()
    assert text.splitlines() == ["T 1 cd=0 since=1 vbl=2", "T 2 cd=0 since=2 vbl=4", "T 3 cd=0 since=3 vbl=6"]       # the partial trace, nothing invented
    pid = int(kid.read_text())
    assert wait_dead(pid), "the debugger's child outlived the run"


def test_an_interruption_stops_the_whole_group_keeps_the_partial_trace_and_exits_128_plus_the_signal(runner, world, capsys):
    rc, ran, kid = runner("interrupt")
    cap = capsys.readouterr()
    assert rc == 128 + signal.SIGTERM and "stopped by signal 15" in cap.out
    assert (world.out / "t.trace").read_text().startswith("T 1 cd=0")
    assert wait_dead(int(kid.read_text())), "the debugger's child outlived the interruption"


def test_the_runner_refuses_an_unsafe_output_before_any_subprocess(runner, world, capsys, tmp_path):
    outside = tmp_path / "outside"
    outside.mkdir()
    victim = tmp_path / "victim.txt"
    victim.write_text("keep")
    world.out.mkdir(parents=True)
    real = world.build / "pc" / "real"
    real.mkdir()
    (world.build / "pc" / "linked").symlink_to(real)
    # outside, a link among the components, a link as the final file (trace and log), a hard-linked file, a name that is a path
    cases = [dict(out=outside), dict(out=world.build / "pc" / "linked" / "x")]
    for rc_case in cases:
        rc, ran, kid = runner("good", **rc_case)
        assert rc == 2 and not ran.exists() and not (outside / "t.trace").exists() and not (real / "x").exists()
    for final in ("t.trace", "t.trace.log"):
        (world.out / final).symlink_to(victim)
        rc, ran, kid = runner("good")
        assert rc == 2 and not ran.exists() and victim.read_text() == "keep"
        (world.out / final).unlink()
        os.link(victim, world.out / final)
        rc, ran, kid = runner("good")
        assert rc == 2 and not ran.exists() and victim.read_text() == "keep"
        (world.out / final).unlink()
    for bad in ("../x", "a/b", ".hidden", ""):
        rc, ran, kid = runner("good", name=bad)
        assert rc == 2 and not ran.exists()
    err = capsys.readouterr().err
    assert "symbolic link" in err and "setup error" in err


def test_the_frame_bound_and_the_debugger_are_checked_first(world, capsys, runner):
    assert fp.main(["--frames", "0", "--out", str(world.out)]) == 2
    assert fp.main(["--frames", "5", "--out", str(world.out), "--program", str(world.tmp / "nope")]) == 2
    assert "not found" in capsys.readouterr().err


# --- the gdb script ---------------------------------------------------------------------------------------------------------

SCRIPT = ROOT / "tools" / "pc" / "frametrace_gdb.py"


def test_the_gdb_script_has_no_path_of_its_own_to_open():
    src = SCRIPT.read_text()
    assert "TRACE_OUT" not in src.split('"""', 2)[2] and 'open("' not in src and "open(os.environ" not in src
    assert 'os.environ["TRACE_FD"]' in src and "S_ISREG" in src and "st_nlink" in src
    assert 'os.environ.get("TRACE_PATH"' in src and "st_ino" in src and "S_ISLNK" in src


@pytest.mark.skipif(not __import__("shutil").which("gdb"), reason="no gdb")
def test_the_gdb_script_refuses_without_a_descriptor_or_with_a_shared_file(tmp_path):
    env = {k: v for k, v in os.environ.items() if k not in ("TRACE_FD", "TRACE_OUT")}
    r = subprocess.run(["gdb", "-batch", "-nx", "-x", str(SCRIPT)], capture_output=True, text=True, env=env, timeout=60, cwd=tmp_path)
    assert "TRACE_FD is not set to an open descriptor" in r.stdout + r.stderr
    assert list(tmp_path.iterdir()) == []                      # no file of its own, whatever TRACE_OUT says
    env["TRACE_OUT"] = str(tmp_path / "wanted")
    subprocess.run(["gdb", "-batch", "-nx", "-x", str(SCRIPT)], capture_output=True, text=True, env=env, timeout=60, cwd=tmp_path)
    assert not (tmp_path / "wanted").exists()
    a = tmp_path / "a"
    a.write_text("keep")
    os.link(a, tmp_path / "b")                                # two links: refused
    fd = os.open(a, os.O_WRONLY)
    r = subprocess.run(["gdb", "-batch", "-nx", "-x", str(SCRIPT)], capture_output=True, text=True, timeout=60, pass_fds=(fd,),
                       env=dict(env, TRACE_FD=str(fd)), cwd=tmp_path)
    os.close(fd)
    assert "not a regular file with one link" in r.stdout + r.stderr and a.read_text() == "keep"


def run_gdb_script(tmp_path, fd, trace_path, marker):
    """The script under gdb with an inferior that would leave `marker` if it ran (the script's own `run` comes after the checks)."""
    env = {k: v for k, v in os.environ.items() if k not in ("TRACE_FD", "TRACE_PATH", "TRACE_OUT")}
    env["TRACE_FD"] = str(fd)
    if trace_path is not None:
        env["TRACE_PATH"] = str(trace_path)
    return subprocess.run(["gdb", "-batch", "-nx", "-x", str(SCRIPT), "--args", "/bin/sh", "-c", f"echo ran > {marker}"],
                          capture_output=True, text=True, timeout=60, pass_fds=(fd,), env=env, cwd=tmp_path)


@pytest.fixture
def build_scratch():
    parent = ROOT / "build" / "pc" / "frame-work"
    parent.mkdir(parents=True, exist_ok=True)
    d = Path(__import__("tempfile").mkdtemp(prefix="mml-test-frametrace-", dir=parent))
    yield d
    __import__("shutil").rmtree(d, ignore_errors=True)


@pytest.mark.skipif(not __import__("shutil").which("gdb"), reason="no gdb")
def test_the_gdb_script_refuses_a_descriptor_that_is_not_the_checked_scratch_file(tmp_path, build_scratch):
    victim = tmp_path / "victim"
    victim.write_text("keep me")
    marker = tmp_path / "marker"
    link = tmp_path / "link"
    link.symlink_to(victim)
    inside_link = build_scratch / "inside"
    inside_link.symlink_to(victim)
    scratch = build_scratch / "trace"
    scratch.write_text("")
    cases = [
        ("outside file, its own path", os.open(victim, os.O_WRONLY), victim, "not under build/"),
        ("outside file through a symlink", os.open(link, os.O_WRONLY), link, "not under build/"),
        ("outside file, a path under build/ that is a symlink to it", os.open(inside_link, os.O_WRONLY), inside_link, "symbolic link"),
        ("outside file, the scratch path claimed", os.open(victim, os.O_WRONLY), scratch, "device/inode differ"),
        ("no path", os.open(victim, os.O_WRONLY), None, "normalized absolute path"),
        ("relative path", os.open(victim, os.O_WRONLY), Path("build/pc/x"), "normalized absolute path"),
        ("read-only descriptor of the scratch file", os.open(scratch, os.O_RDONLY), scratch, "not open for writing"),
    ]
    for what, fd, path, why in cases:
        try:
            r = run_gdb_script(tmp_path, fd, path, marker)
        finally:
            os.close(fd)
        assert why in r.stdout + r.stderr, (what, r.stdout, r.stderr)
        assert not marker.exists(), what                       # the inferior never started
        assert victim.read_text() == "keep me", what
    assert (scratch.read_text(), list(tmp_path.glob("marker"))) == ("", [])


@pytest.mark.skipif(not __import__("shutil").which("gdb"), reason="no gdb")
def test_the_gdb_script_accepts_the_checked_scratch_file(tmp_path, build_scratch):
    """the control: the same call with the runner's own file gets past the checks (it then reaches its breakpoints, which a program without
    pc_game's symbols cannot take: that error is not this test's business)"""
    scratch = build_scratch / "trace"
    fd = os.open(scratch, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
    marker = tmp_path / "marker"
    try:
        r = run_gdb_script(tmp_path, fd, scratch, marker)
    finally:
        os.close(fd)
    out = r.stdout + r.stderr
    assert "TRACE_FD" not in out and "TRACE_PATH" not in out, out
    assert "Breakpoint 1 (pc_hook_frame) pending" in out, out
    assert not marker.exists()                                 # the script's own `run` was never reached either
