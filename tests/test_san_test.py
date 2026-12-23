"""tools/pc/san_test.py (the ASan+UBSan run): the pure parts and the setup errors, no sanitizer build needed."""
import json
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import ready_clock  # noqa: E402
import san_test  # noqa: E402


def test_every_control_of_the_program_is_run_and_named():
    src = (ROOT / "src" / "pc" / "santest" / "santest.c").read_text()
    in_c = set(re.findall(r'strcmp\(what, "([a-z-]+)"\) == 0', src))
    in_py = [name for name, _ in san_test.CONTROLS]
    assert set(in_py) == in_c and len(in_py) == len(set(in_py))
    assert dict(san_test.CONTROLS)["none"] is None            # the clean control must pass; every other one names its report
    assert all(report for name, report in san_test.CONTROLS if name != "none")
    for name, report in san_test.CONTROLS:
        if report:
            re.compile(report)


def test_environment_defaults_and_an_existing_value_wins(monkeypatch):
    monkeypatch.delenv("ASAN_OPTIONS", raising=False)
    monkeypatch.setenv("UBSAN_OPTIONS", "halt_on_error=0")
    env = san_test.environment()
    assert "detect_leaks=1" in env["ASAN_OPTIONS"]
    # the fake stacks of abandoned coroutines (pc_threadtest's resource test) exist only with this option
    assert "detect_stack_use_after_return=1" in env["ASAN_OPTIONS"]
    assert env["UBSAN_OPTIONS"] == "halt_on_error=0"


def test_sanitizer_report_pattern_matches_what_the_tools_print():
    for text in ("==1==ERROR: AddressSanitizer: heap-buffer-overflow", "x.c:3:4: runtime error: division by zero",
                 "==1==ERROR: LeakSanitizer: detected memory leaks"):
        assert san_test.SANITIZER_REPORT.search(text)
    assert not san_test.SANITIZER_REPORT.search("pc-gputest: PASS (384 checks)")


def test_a_tree_that_is_not_built_is_a_setup_error(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(san_test, "ROOT", tmp_path)
    (tmp_path / "build" / "pc-san").mkdir(parents=True)
    assert san_test.main([]) == 2
    assert "run `make pc-san`" in capsys.readouterr().err


def test_a_build_dir_outside_build_is_a_setup_error(tmp_path, capsys, monkeypatch):
    monkeypatch.setattr(san_test, "ROOT", tmp_path)
    (tmp_path / "build").mkdir()
    (tmp_path / "elsewhere").mkdir()
    assert san_test.main(["--build-dir", "elsewhere"]) == 2
    assert "not under build/" in capsys.readouterr().err


def test_check_program_judges_exit_report_and_pass_line(tmp_path, capsys):
    prog = tmp_path / "p.sh"
    prog.write_text('#!/bin/sh\necho "$1"\nif [ -n "$2" ]; then echo "$2" >&2; fi\nexit ${3:-0}\n')
    prog.chmod(0o755)
    env = san_test.environment()

    def judge(*args):
        rep = san_test.Report()
        san_test.check_program(rep, "p", [str(prog), *args], env, 30, r"pc-x: PASS")
        return rep.failed

    assert judge("pc-x: PASS (1)") == []
    assert judge("pc-x: FAIL (1)") == ["p"]                                          # no PASS line
    assert judge("pc-x: PASS (1)", "x.c:1:1: runtime error: shift", "0") == ["p"]    # exit 0 but a report on stderr
    assert judge("pc-x: PASS (1)", "", "3") == ["p"]                                 # nonzero exit


# --- the four review findings of r1 ---------------------------------------------------------------------------------------------

import os  # noqa: E402
import signal  # noqa: E402
import subprocess  # noqa: E402
import textwrap  # noqa: E402
import time  # noqa: E402

import smoke  # noqa: E402

SIGNAL_WAIT = 60.0   # m7-harden6 r1: the generous upper bound of a wait for the runner's own exit or the game's death

PROGRAMS = ["pc_selftest", "pc_gputest", "pc_gpusoft", "pc_gtetest", "pc_cdtest", "pc_xatest", "pc_xaplay", "pc_padtest",
            "pc_padinput", "pc_datatest", "pc_threadtest", "pc_libgtetest", "pc_sndtest", "pc_sputest", "pc_videotest", "pc_functest", "pc_cardtest",
            "pc_santest", "pc_launcher_demo",
            "pc_cdcheck", "pc_xacheck",
            "pc_datacheck", "pc_game"]


def alive(pid):
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] != "Z"
    except OSError:
        return False


def wait_for(path):
    ready_clock.wait_ready(ready_clock.published(path))
    return int(path.read_text())


def gone(pid, secs=ready_clock.GUARD):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        if not alive(pid):
            return True
        time.sleep(0.05)
    return False


# finding 4: the whole process group stops

def test_a_timeout_stops_the_programs_child_too(tmp_path, monkeypatch):
    pidfile = tmp_path / "pid"
    ready_clock.install(monkeypatch, san_test, ready_clock.published(pidfile))
    env = san_test.environment()
    code, out, err, secs = san_test.run(["sh", "-c", f"sleep 300 & echo $! > {pidfile}.new; mv {pidfile}.new {pidfile}; wait"], env, 1.0, grace=1.0)
    assert code is None and secs < ready_clock.GUARD           # the child sleeps 300 s
    assert gone(wait_for(pidfile))


def test_a_child_left_behind_by_a_program_that_exited_is_stopped(tmp_path):
    pidfile = tmp_path / "pid"
    code, out, err, _ = san_test.run(["sh", "-c", f"sleep 300 > /dev/null 2>&1 & echo $! > {pidfile}"], san_test.environment(), 30,
                                     grace=1.0)
    assert code == 0
    assert gone(wait_for(pidfile))


def test_a_terminating_signal_stops_the_group_and_is_reported(tmp_path):
    pidfile = tmp_path / "pid"
    script = textwrap.dedent(f"""
        import sys
        sys.path.insert(0, {str(ROOT / "tools" / "pc")!r})
        import san_test, smoke
        try:
            san_test.run(["sh", "-c", "sleep 300 & echo $! > {pidfile}; wait"], san_test.environment(), 120, grace=1.0)
        except smoke.Terminated as e:
            sys.exit(128 + e.signum)
        """)
    runner = subprocess.Popen([sys.executable, "-c", script], start_new_session=True)
    try:
        child = wait_for(pidfile)
        os.kill(runner.pid, signal.SIGTERM)
        assert runner.wait(timeout=ready_clock.GUARD) == 128 + signal.SIGTERM
        assert gone(child)
    finally:
        try:
            os.killpg(runner.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass


def test_ci_local_style_group_kill_of_the_runner_leaves_nothing(tmp_path):
    """ci_local.sh's `on_signal`: TERM to the step's process group (the runner's; the child's session is not in it, the handler
    forwards), `sleep 2`, then KILL to the same group. Production timing (the default grace and signal grace) and a child that ignores
    SIGINT: the runner's own SIGKILL must come before that KILL. Both times are read on the runner's clock, which only its own sleeps move
    (ready_clock.StepClock): a machine that is late with the runner is late with ci_local.sh too, and is no fault of either. The runner
    must end by itself (143)."""
    pidfile, times = tmp_path / "pid", tmp_path / "times"
    child_py = tmp_path / "child.py"
    child_py.write_text(textwrap.dedent(f"""
        import os, signal, time
        signal.signal(signal.SIGINT, signal.SIG_IGN)
        with open({str(pidfile)!r} + ".new", "w") as f:             # armed: only now does the test know its pid
            f.write(str(os.getpid()))
        os.rename({str(pidfile)!r} + ".new", {str(pidfile)!r})
        time.sleep(600)
        """))
    script = textwrap.dedent(f"""
        import json, os, sys
        sys.path[:0] = [{str(ROOT / "tools" / "pc")!r}, {str(ROOT / "tests")!r}]
        import ready_clock, san_test, smoke
        san_test.time = clock = ready_clock.StepClock()
        killpg, sent = os.killpg, {{}}
        def recorded(pgid, sig):
            sent.setdefault(int(sig), clock.monotonic())
            killpg(pgid, sig)
        os.killpg = recorded
        try:
            san_test.run(["sh", "-c", {f"{sys.executable} {child_py} & wait"!r}], san_test.environment(), 120)
        except smoke.Terminated as e:
            with open({str(times)!r}, "w") as f:
                json.dump([sent.get(2), sent.get(9)], f)
            sys.exit(128 + e.signum)
        """)
    runner = subprocess.Popen([sys.executable, "-c", script], start_new_session=True)
    child = None
    try:
        child = wait_for(pidfile)
        assert alive(child)
        os.killpg(runner.pid, signal.SIGTERM)
        assert runner.wait(timeout=SIGNAL_WAIT) == 128 + signal.SIGTERM
        asked, forced = json.loads(times.read_text())
        assert asked is not None and forced is not None, f"SIGINT at {asked}, SIGKILL at {forced}: the child was not forced"
        assert forced - asked < 2, f"the forced kill came {forced - asked:.2f} s after the signal: ci_local's KILL comes after 2 s"
        assert gone(child, SIGNAL_WAIT), "the detached program group outlived the runner"
    finally:
        try:
            os.killpg(runner.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        runner.wait()
        if child and alive(child):
            os.kill(child, signal.SIGKILL)


# the nested topology of the game step: san_test.run() -> game_run.run() -> the game, three process groups in three sessions

STUBBORN_GAME = textwrap.dedent("""\
    #!%(py)s
    import os, signal, subprocess, sys, time
    for s in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):
        signal.signal(s, signal.SIG_IGN)
    child = subprocess.Popen([sys.executable, "-c", "import signal, time\\nfor s in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP): signal.signal(s, signal.SIG_IGN)\\ntime.sleep(300)"])
    # the child ignores the signals from its birth (inherited); the leader outlives SIGTERM too, and leaves a mark when it comes
    signal.signal(signal.SIGTERM, lambda *a: open(%(pids)r + ".term", "w").close())
    with open(%(pids)r + ".new", "w") as f:
        f.write("%%d %%d" %% (os.getpid(), child.pid))
    os.rename(%(pids)r + ".new", %(pids)r)
    time.sleep(300)
    """)


def test_the_forced_kill_reaches_a_descendant_in_a_session_of_its_own(tmp_path):
    """m7-harden6 r1: a program that ignores SIGINT and has started a child in a session of its own (game_run.py and its game,
    when a loaded host has not let game_run finish its cleanup by the deadline): the forced SIGKILL at the signal deadline takes
    the descendant too, so nothing outlives the runner. Before the fix the child slept on in its own session.
    m7-d16sweep4 r1 (harden6 review P3): the child writes its pid itself, after setsid() and before exec'ing the sleep (written whole,
    by rename), so a pid read here is the readiness the test means: the child already leads its own session."""
    pidfile = tmp_path / "pid"
    script = textwrap.dedent(f"""
        import sys
        sys.path.insert(0, {str(ROOT / "tools" / "pc")!r})
        import san_test, smoke
        try:
            san_test.run(["sh", "-c", "trap '' INT; setsid sh -c 'echo $$ > {pidfile}.new && mv {pidfile}.new {pidfile} && exec sleep 300' & wait"],
                         san_test.environment(), 120)
        except smoke.Terminated as e:
            sys.exit(128 + e.signum)
        """)
    runner = subprocess.Popen([sys.executable, "-c", script], start_new_session=True)
    child = None
    try:
        child = wait_for(pidfile)
        assert alive(child) and os.getsid(child) == child          # the child leads a session of its own
        os.killpg(runner.pid, signal.SIGTERM)
        assert runner.wait(timeout=60) == 128 + signal.SIGTERM
        assert gone(child), "the descendant in its own session outlived the runner"
    finally:
        try:
            os.killpg(runner.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        if child and alive(child):
            os.kill(child, signal.SIGKILL)


GAME_GRACE = 2.0     # game_run.run's default: how long its cleanup after a timeout waits for the game


@pytest.mark.parametrize("when", ["start", "mid-run", "timeout-cleanup", "timeout-cleanup-late"])
def test_a_signal_to_the_runner_leaves_the_game_and_its_child_nowhere(tmp_path, when):
    """The real run() around the real game_run.run() around a game (and a child of its own) that ignores SIGTERM, SIGINT and SIGHUP,
    in the production timing: ci_local.sh's TERM to the runner's group. The signal comes as soon as the game is up, in the middle of
    the run, and in game_run's cleanup after a 1 s timeout (the game's mark says that its SIGTERM has come). The timeout begins when the
    game is up (tests/ready_clock.py). That cleanup is HELD: its clock stands still from its start until game_run itself has the signal, so
    the 2 s grace cannot run out first however late this test is (`-late`: later than the whole grace); then the production deadlines run.
    The outer runner's clock begins there too: its own forced kill would otherwise end the cleanup under test. The runner must end by
    itself (143), and the game and its child must then end with no help from this test: nothing else would ever stop them (they
    ignore every signal but SIGKILL, sleep 300 s and sit in sessions of their own), so their death proves game_run killed them.
    m7-harden6 r1 (a flake under merge load, t284 04:44: the runner had ended at 1.1 s, both game processes still listed): both waits
    are on the condition, bounded by SIGNAL_WAIT, not a fixed 1.5 s plus one instant look; a process that has been sent SIGKILL
    still shows as running until a loaded host schedules it to die. The production deadlines (game_run's 0.3 s, san_test's 0.75 s,
    ci_local's 2 s) are the code's, unchanged; the time taken is in the failure messages."""
    pids = tmp_path / "pids"
    game = tmp_path / "game"
    game.write_text(STUBBORN_GAME % {"py": sys.executable, "pids": str(pids)})
    game.chmod(0o755)
    cleanup = when.startswith("timeout-cleanup")
    timeout = 1.0 if cleanup else 120
    seen = tmp_path / "seen"                 # game_run's cleanup writes it when the signal has reached it
    inner = textwrap.dedent(f"""
        import sys
        sys.path.insert(0, {str(ROOT / "tools" / "pc")!r})
        sys.path.insert(0, {str(ROOT / "tests")!r})
        import game_run, ready_clock, smoke
        game_run.time = clock = ready_clock.ReadyClock(ready_clock.published({str(pids)!r}, 2))
        stop_group = game_run.stop_group
        def held(pgid, grace, guard):
            def arrived():
                if guard.signum is None:
                    return False
                open({str(seen)!r}, "w").close()
                return True
            assert grace == {GAME_GRACE}
            clock.hold(arrived, "the signal never reached game_run's cleanup")
            stop_group(pgid, grace, guard)
        if {cleanup}:
            game_run.stop_group = held
        try:
            ok, msg = game_run.run({str(game)!r}, {timeout!r}, {str(tmp_path / "log")!r}, [])
        except smoke.Terminated as e:
            sys.exit(128 + e.signum)
        """)
    outer = textwrap.dedent(f"""
        import sys
        sys.path.insert(0, {str(ROOT / "tools" / "pc")!r})
        sys.path.insert(0, {str(ROOT / "tests")!r})
        import os, ready_clock, san_test, smoke
        if {cleanup}:
            san_test.time = ready_clock.ReadyClock(lambda: os.path.exists({str(seen)!r}))
        try:
            san_test.run([{sys.executable!r}, "-c", {inner!r}], san_test.environment(), 300)
        except smoke.Terminated as e:
            sys.exit(128 + e.signum)
        """)
    runner = subprocess.Popen([sys.executable, "-c", outer], start_new_session=True)
    victims = []
    try:
        ready_clock.wait_ready(ready_clock.published(pids, 2))
        victims = [int(x) for x in pids.read_text().split()]
        if when == "mid-run":
            time.sleep(1.5)
        elif cleanup:
            ready_clock.wait_ready(Path(f"{pids}.term").exists)
            if when.endswith("-late"):
                time.sleep(GAME_GRACE + 1)
            assert not seen.exists()
        assert all(alive(v) for v in victims)
        t0 = time.monotonic()
        os.killpg(runner.pid, signal.SIGTERM)
        try:
            rc = runner.wait(timeout=SIGNAL_WAIT)
        except subprocess.TimeoutExpired:
            rc = None
        took = time.monotonic() - t0
        assert rc == 128 + signal.SIGTERM, f"the runner had not ended by itself {took:.1f} s after the signal (poll: {rc})"
        left = [v for v in victims if not gone(v, SIGNAL_WAIT)]
        assert seen.exists() is cleanup, "the signal did not come during game_run's cleanup"
        assert not left, (f"{len(left)} of the game's processes were still alive {time.monotonic() - t0:.1f} s after the signal"
                          f" (the runner ended at {took:.1f} s): nothing stopped them")
    finally:
        try:
            os.killpg(runner.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        for v in victims:
            if alive(v):
                os.kill(v, signal.SIGKILL)


# finding 2: the output paths

def fake_tree(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    build = root / "build" / "pc-san"
    build.mkdir(parents=True)
    ran = root / "ran"
    for n in PROGRAMS:
        p = build / n
        p.write_text(f"#!/bin/sh\necho x >> {ran}\nexit 0\n")
        p.chmod(0o755)
    monkeypatch.setattr(san_test, "ROOT", root)
    return root, build, ran


def test_a_work_directory_that_is_a_symlink_is_exit_2_and_nothing_runs(tmp_path, monkeypatch, capsys):
    root, build, ran = fake_tree(tmp_path, monkeypatch)
    outside = tmp_path / "outside"
    outside.mkdir()
    (build / "gte").symlink_to(outside)
    assert san_test.main(["--no-disc"]) == 2
    assert "not under" in capsys.readouterr().err         # it resolves outside build/ (a link to a place inside is "a symbolic link")
    assert not ran.exists() and list(outside.iterdir()) == []


def test_a_work_directory_symlinked_to_a_place_inside_build_is_exit_2(tmp_path, monkeypatch, capsys):
    root, build, ran = fake_tree(tmp_path, monkeypatch)
    (build / "elsewhere").mkdir()
    (build / "gte").symlink_to(build / "elsewhere")
    assert san_test.main(["--no-disc"]) == 2
    assert "a symbolic link" in capsys.readouterr().err and not ran.exists()


def test_a_planted_leaf_symlink_or_hard_link_is_exit_2_and_the_target_untouched(tmp_path, monkeypatch, capsys):
    root, build, ran = fake_tree(tmp_path, monkeypatch)
    victim = tmp_path / "victim"
    victim.write_text("keep me")
    (build / "gte").mkdir()
    (build / "gte" / "vectors.bin").symlink_to(victim)
    assert san_test.main(["--no-disc"]) == 2
    assert "a symbolic link" in capsys.readouterr().err
    (build / "gte" / "vectors.bin").unlink()
    os.link(victim, build / "gte" / "san.out")
    assert san_test.main(["--no-disc"]) == 2
    assert "another hard link" in capsys.readouterr().err
    assert victim.read_text() == "keep me" and not ran.exists()


def test_a_symlinked_build_directory_is_exit_2(tmp_path, monkeypatch, capsys):
    root, build, ran = fake_tree(tmp_path, monkeypatch)
    real = tmp_path / "real-build"
    build.rename(real)
    build.symlink_to(real)
    assert san_test.main(["--no-disc"]) == 2
    assert "not under build/" in capsys.readouterr().err and not ran.exists()


def test_prepare_dir_empties_an_old_plain_directory(tmp_path, monkeypatch):
    root, build, _ = fake_tree(tmp_path, monkeypatch)
    (build / "xa" / "sub").mkdir(parents=True)
    (build / "xa" / "sub" / "old").write_text("x")
    p = san_test.prepare_dir("build/pc-san/xa")
    assert p.is_dir() and list(p.iterdir()) == []


def test_a_directory_outside_build_is_refused(tmp_path, monkeypatch):
    fake_tree(tmp_path, monkeypatch)
    with pytest.raises(san_test.SetupError):
        san_test.prepare_dir("elsewhere/gte")


# finding 1: the wrappers' logs

def fake_wrappers(tmp_path, monkeypatch, log_text, code=0, log_name_for=None):
    root, build, ran = fake_tree(tmp_path, monkeypatch)
    (root / "tools" / "pc").mkdir(parents=True)
    for tool, prog, out_dir, label, log_name in san_test.WRAPPERS:
        (build / out_dir).mkdir()
        body = textwrap.dedent(f"""
            import sys
            out = sys.argv[sys.argv.index("--out") + 1]
            text = {log_text!r} if {label!r} == {(log_name_for or label)!r} else ""
            if text is not None and {log_name!r}:
                open(out + "/{log_name}", "w").write(text)
            print("{label}: PASS (fake)")
            sys.exit({code})
            """)
        (root / "tools" / "pc" / tool).write_text(body)
    monkeypatch.setattr(san_test, "PYTHON", sys.executable)
    return root, build


def run_wrappers_of(build):
    rep = san_test.Report()
    san_test.run_wrappers(rep, build, san_test.environment(), 60)
    return rep


def test_wrappers_with_clean_logs_pass(tmp_path, monkeypatch, capsys):
    root, build = fake_wrappers(tmp_path, monkeypatch, "== image: exit 0\npc-cdcheck: PASS\n")
    assert run_wrappers_of(build).failed == []
    capsys.readouterr()


def test_a_sanitizer_report_in_a_log_fails_even_with_exit_0_and_a_pass_line(tmp_path, monkeypatch, capsys):
    root, build = fake_wrappers(tmp_path, monkeypatch, "==1==ERROR: AddressSanitizer: heap-buffer-overflow\n", log_name_for="pc-xa")
    rep = run_wrappers_of(build)
    assert [n for n in rep.failed] == ["pc-xa on pc_xacheck"]
    assert "AddressSanitizer" in capsys.readouterr().out


def test_a_leak_report_after_an_expected_failure_run_is_caught(tmp_path, monkeypatch, capsys):
    """The CD check's negative run prints its expected FAIL, then LeakSanitizer reports and the exit is the one the wrapper wants:
    its verdict is a PASS, the report is only in the log."""
    log = "== wrong LBA: exit 1\npc-cdcheck: FAIL (negative)\n==7==ERROR: LeakSanitizer: detected memory leaks\n"
    root, build = fake_wrappers(tmp_path, monkeypatch, log, log_name_for="pc-cd")
    assert run_wrappers_of(build).failed == ["pc-cd on pc_cdcheck"]
    capsys.readouterr()


def test_a_ubsan_report_in_a_log_is_caught(tmp_path, monkeypatch, capsys):
    root, build = fake_wrappers(tmp_path, monkeypatch, "x.c:3:4: runtime error: shift exponent 32 is too large\n",
                                log_name_for="pc-data")
    assert run_wrappers_of(build).failed == ["pc-data on pc_datacheck"]
    capsys.readouterr()


def test_a_wrapper_that_leaves_no_log_is_a_failure(tmp_path, monkeypatch, capsys):
    root, build = fake_wrappers(tmp_path, monkeypatch, None)
    assert len(run_wrappers_of(build).failed) == len(san_test.WRAPPERS)
    assert "no log" in capsys.readouterr().out


# the sanitized game (run_game): game_run.py faked

def fake_game(tmp_path, monkeypatch, *, code=0, line="pc-game: stopped at pc_missing_func: st00:func_X (0x80112568, 372 bytes asm)",
              presses="pc-game: presses: all 2 went down", log_text="pc_game: ok\n", write_log=True):
    root, build, ran = fake_tree(tmp_path, monkeypatch)
    (root / "tools" / "pc").mkdir(parents=True)
    (build / "game").mkdir()
    body = textwrap.dedent(f"""
        import sys
        log = sys.argv[sys.argv.index("--log") + 1]
        assert "--program" in sys.argv and "--press" in sys.argv and "--frames" in sys.argv
        if {write_log!r}:
            open(log.replace("build/pc-san", {str(build)!r}), "w").write({log_text!r})
        print({line!r})
        print({presses!r})
        print("pc-game: output in " + log)
        sys.exit({code})
        """)
    (root / "tools" / "pc" / "game_run.py").write_text(body)
    monkeypatch.setattr(san_test, "PYTHON", sys.executable)
    return build


def run_game_of(build):
    rep = san_test.Report()
    san_test.run_game(rep, build, san_test.environment(), 60)
    return rep


def test_the_game_stopped_at_a_stub_with_a_clean_log_passes(tmp_path, monkeypatch, capsys):
    assert run_game_of(fake_game(tmp_path, monkeypatch)).failed == []
    capsys.readouterr()


def test_the_game_returning_with_its_frame_bound_passes(tmp_path, monkeypatch, capsys):
    build = fake_game(tmp_path, monkeypatch, line="pc-game: exited with status 0 (pc_game: frames 9000 reached)")
    assert run_game_of(build).failed == []
    capsys.readouterr()


def test_a_sanitizer_report_in_the_games_log_fails_with_exit_0(tmp_path, monkeypatch, capsys):
    build = fake_game(tmp_path, monkeypatch, log_text="==1==ERROR: LeakSanitizer: detected memory leaks\n")
    assert len(run_game_of(build).failed) == 1
    assert "LeakSanitizer" in capsys.readouterr().out


def test_a_ubsan_stop_of_the_game_fails(tmp_path, monkeypatch, capsys):
    build = fake_game(tmp_path, monkeypatch, code=1, line="pc-game: FAIL (exit status 1)",
                      log_text="x.c:1:2: runtime error: store to address 0x1 with insufficient space\n")
    assert len(run_game_of(build).failed) == 1
    capsys.readouterr()


def test_a_game_that_neither_stopped_nor_returned_or_missed_a_press_fails(tmp_path, monkeypatch, capsys):
    assert len(run_game_of(fake_game(tmp_path, monkeypatch, line="pc-game: something else")).failed) == 1
    assert len(run_game_of(fake_game(tmp_path / "b", monkeypatch, presses="pc-game: presses: 1 of 2 went down")).failed) == 1
    capsys.readouterr()


def test_a_game_that_leaves_no_log_is_a_failure(tmp_path, monkeypatch, capsys):
    assert len(run_game_of(fake_game(tmp_path, monkeypatch, write_log=False)).failed) == 1
    assert "no log" in capsys.readouterr().out


# ---- the parallel sanitized pc_functest (m7-sanpar r1) ------------------------------------------------------------------------------

import shutil  # noqa: E402

FAKE_FUNCTEST = r'''#!{python}
import json, os, sys
here = os.path.dirname(os.path.abspath(__file__))
cfg = json.load(open(os.path.join(here, "fake.json")))
a = sys.argv[1:]
if a == ["--list"]:
    print("\n".join(cfg["names"]))
    sys.exit(0)
name = a[1]
kind = cfg["behaviour"].get(name, "pass")
open(os.path.join(here, "seen.log"), "a").write("%s %s\n" % (name, os.environ.get("ASAN_OPTIONS", "unset")))
if kind == "report":
    print("src/x.c:7:3: runtime error: load of misaligned address 0x1 for type 'u32'", file=sys.stderr)
    print("pc-functest: PASS (3 checks, 1 function(s))")
elif kind == "sleep":
    import time
    open(os.path.join(here, "sleeping"), "w").close()
    time.sleep(600)
elif kind == "halt":
    print("src/x.c:7:3: runtime error: member access within misaligned address")
    sys.exit(1)
else:
    print("pc-functest: PASS (5 checks, 1 function(s))")
'''


@pytest.fixture
def san_root(tmp_path, monkeypatch):
    """A scratch checkout holding functest_par.py and its imports, a sanitizer build directory with a fake pc_functest."""
    pc = tmp_path / "tools" / "pc"
    pc.mkdir(parents=True)
    for f in ("functest_par.py", "functest_select.py", "jobs.py"):
        shutil.copy(ROOT / "tools" / "pc" / f, pc / f)
    shutil.copy(ROOT / "tools/mml_temp.py", pc.parent)
    shutil.copy(ROOT / "tools/localslot.py", pc.parent)
    monkeypatch.setenv("MML_TMPDIR", str(tmp_path / "scratch"))
    build = tmp_path / "build" / "pc-san"
    build.mkdir(parents=True)
    exe = build / "pc_functest"
    exe.write_text(FAKE_FUNCTEST.format(python=sys.executable))
    exe.chmod(0o755)
    monkeypatch.setattr(san_test, "ROOT", tmp_path)
    monkeypatch.setattr(san_test, "PYTHON", sys.executable)

    def configure(names, behaviour=None):
        import json
        (build / "fake.json").write_text(json.dumps({"names": names, "behaviour": behaviour or {}}))
        return build
    return configure


def test_functest_runs_one_process_per_function_with_the_sanitizer_environment(san_root, capsys):
    build = san_root(["a", "b", "c"])
    rep = san_test.Report()
    env = san_test.environment()
    san_test.run_functest(rep, build, env, 30, 2)
    out = capsys.readouterr().out
    assert rep.failed == [] and rep.programs == 1                     # one program in the count, as before
    assert out.startswith("pc-san: pc_functest ok (") and "pc-functest: PASS (15 checks, 3 function(s))" in out and "2 at once" in out
    seen = sorted((build / "seen.log").read_text().splitlines())
    assert [l.split()[0] for l in seen] == ["a", "b", "c"]
    assert all(l.split(" ", 1)[1] == env["ASAN_OPTIONS"] for l in seen)      # ASAN_OPTIONS reached every child


FARM_LINE = ("pc-functest FARM: PASS (234138212 checks, 1142 function(s); 24 job(s) in group(s) g0000001,g0000002, 1729 s wall, peak 70 MB, "
             "rev 0123456789ab+dirty)")


def test_a_farm_line_longer_than_300_characters_survives_whole(san_root, capsys, monkeypatch):
    # m7-farmid1fix review [P2]: 24 group ids plus the rev pass 300 characters; the pc-san line keeps all of it
    groups = ",".join(f"g{i:07d}" for i in range(1, 25))
    line = (f"pc-functest FARM: PASS (234138212 checks, 1142 function(s); 26 job(s) in group(s) {groups}, 1729 s wall, peak 70 MB, "
            "rev 0123456789ab+dirty)")
    assert len(line) > 300
    monkeypatch.setattr(san_test, "run", lambda argv, env, timeout: (0, "noise\n" + line + "\n", "", 9.0))
    rep = san_test.Report()
    san_test.run_functest(rep, san_root(["a"]), san_test.environment(), 30, 2, farm=True)
    out = capsys.readouterr().out
    assert rep.failed == [] and f"pc-san: pc_functest ok (9.0 s): {line}\n" in out
    assert out.count("g0000024") == 1 and "rev 0123456789ab+dirty)" in out


def test_functest_farm_mode_runs_the_farm_script_and_judges_its_summary_line(san_root, capsys, monkeypatch):
    build = san_root(["a"])
    calls = []

    totals = []

    def fake_run(argv, env, timeout):
        calls.append(argv)
        totals.append(timeout)
        return 0, FARM_LINE + "\n", "", 9.0
    monkeypatch.setattr(san_test, "run", fake_run)
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 30, 2, farm=True)
    out = capsys.readouterr().out
    assert rep.failed == [] and rep.programs == 1 and FARM_LINE in out      # m7-farmid1: whole, with its group ids and rev
    assert calls[0][1].endswith("functest_farm.py") and "--san" in calls[0] and "functest_par.py" not in " ".join(calls[0])
    assert calls[0][calls[0].index("--cap-times") + 1] == "build/pc/functest-farm-times.json"    # caps from the plain run's times
    # m7-fttimeout4: on the farm a function's cap is 4x the per-program timeout (3600 s at the default 900), the whole run 32x (8 h), the farm's own
    # --deadline all of it (review r1: 8 h, not 0.9 x), the process limit that plus FUNCTEST_FARM_HEADROOM; the local run keeps 2x and 4x
    assert calls[0][calls[0].index("--timeout") + 1] == str(30 * 4)
    assert calls[0][calls[0].index("--deadline") + 1] == str(30 * 32)
    assert totals == [30 * 32 + san_test.FUNCTEST_FARM_HEADROOM] and san_test.FUNCTEST_FARM_HEADROOM > 0
    assert "--local-in-window" not in calls[0] and "--local-timeout" not in calls[0]
    assert san_test.TIMEOUT * san_test.FUNCTEST_FARM_FACTOR == 28800      # the effective default deadline
    # the local fallback (make pc-san-test-farm): the pre-change local policy, 2x the timeout (1800 s at 900) and caps at most 0.9 x 16 x (12960 s)
    calls.clear(), totals.clear()
    san_test.run_functest(san_test.Report(), build, san_test.environment(), 900, 2, farm=True, local_in_window=True)
    argv = calls[0]
    assert argv[argv.index("--timeout") + 1] == "3600" and argv[argv.index("--deadline") + 1] == "28800"
    assert "--local-in-window" in argv and argv[argv.index("--local-timeout") + 1] == "1800" and argv[argv.index("--local-deadline") + 1] == "12960"
    assert totals == [28800 + san_test.FUNCTEST_FARM_HEADROOM]
    capsys.readouterr()
    assert san_test.TIMEOUT * san_test.FUNCTEST_FARM_CHILD_FACTOR == 3600 and san_test.TIMEOUT * san_test.FUNCTEST_FARM_FACTOR == 8 * 3600
    assert san_test.TIMEOUT * san_test.FUNCTEST_CHILD_FACTOR == 1800 and san_test.FUNCTEST_FACTOR == 4
    # a local run's PASS line is not a farm PASS
    monkeypatch.setattr(san_test, "run", lambda argv, env, timeout: (0, "pc-functest: PASS (15 checks, 3 function(s))\n", "", 1.0))
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 30, 2, farm=True)
    assert rep.failed == ["pc_functest"]


def test_a_sanitizer_report_in_an_otherwise_passing_child_fails_it(san_root, capsys):
    build = san_root(["a", "b"], {"b": "report"})
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 30, 2)
    out = capsys.readouterr().out
    assert rep.failed == ["pc_functest [b]"]
    assert "pc-san: pc_functest [b] FAIL" in out and "runtime error: load of misaligned address" in out


def test_every_failing_function_is_named_and_printed(san_root, capsys):
    build = san_root(["a", "b", "c", "d"], {"a": "halt", "c": "report"})
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 30, 4)
    out = capsys.readouterr().out
    assert rep.failed == ["pc_functest [a, c]"]
    assert "--- a: FAIL" in out and "--- c: FAIL" in out and "--- b" not in out
    assert "member access within misaligned address" in out and "load of misaligned address" in out      # both outputs, not only the first


def test_the_sanitized_timings_have_a_file_of_their_own(san_root, capsys):
    build = san_root(["a", "b"])
    normal = build.parent / "pc"
    normal.mkdir()
    (normal / "functest-times.json").write_text("{\"a\": 99.0}\n")
    san_test.run_functest(san_test.Report(), build, san_test.environment(), 30, 2)
    capsys.readouterr()
    import json
    times = json.loads((build / "functest-times.json").read_text())
    assert set(times) == {"a", "b"} and times["a"] < 50                    # this run's seconds, not the normal build's 99
    assert json.loads((normal / "functest-times.json").read_text()) == {"a": 99.0}


def test_a_functest_list_that_fails_is_a_failure_of_the_program(san_root, capsys):
    build = san_root([])                                                    # no usable list: functest_par exits 2
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 30, 2)
    assert rep.failed == ["pc_functest"] and "exit 2" in capsys.readouterr().out


def test_a_total_timeout_keeps_the_failures_found_before_it(san_root, capsys, monkeypatch):
    """The real scheduler, one job: `a_bad` fails at once (a sanitizer halt), then the slow functions run into the total timeout. The failure
    is named in the label and in `rep.failed`, its output is printed, and the FAIL line says it was the timeout."""
    monkeypatch.setattr(san_test, "FUNCTEST_FACTOR", 1)
    build = san_root(["a_bad", "slow1", "slow2", "slow3"], {"a_bad": "halt", "slow1": "sleep", "slow2": "sleep", "slow3": "sleep"})
    # the copy of functest_par reads a clock that stands still until the first slow function sleeps: `a_bad` has finished by then
    copy = san_test.ROOT / "tools/pc/functest_par.py"
    text = copy.read_text()
    assert text.count("\nimport time\n") == 1
    copy.write_text(text.replace("\nimport time\n", f"\nsys.path.insert(0, {str(ROOT / 'tests')!r})\nimport ready_clock\n"
                                 f"time = ready_clock.ReadyClock(lambda: os.path.exists({str(build / 'sleeping')!r}))\n"))
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 2, 1)
    out = capsys.readouterr().out
    assert rep.failed == ["pc_functest [a_bad]"]
    assert "pc-san: pc_functest [a_bad] FAIL: timeout after 2 s" in out
    assert "--- a_bad: FAIL" in out and "member access within misaligned address" in out      # the finished failure's whole output
    assert "--- slow" not in out and "failed: a_bad (" in out                    # the unfinished ones are not blamed (m7-localload1: functest_par's
    assert "whole-run deadline: 2 s passed, stopped: slow1, not run: slow2, slow3" in out     # own --deadline now stops them and names them apart)


def test_a_total_timeout_without_any_finished_failure_is_still_the_program_failing(san_root, capsys, monkeypatch):
    monkeypatch.setattr(san_test, "FUNCTEST_FACTOR", 1)
    build = san_root(["slow1", "slow2"], {"slow1": "sleep", "slow2": "sleep"})
    rep = san_test.Report()
    san_test.run_functest(rep, build, san_test.environment(), 2, 1)
    assert rep.failed == ["pc_functest"] and "timeout after 2 s" in capsys.readouterr().out


# the CHD game run (m7-chdsan1): the same scripted path with --chd, its own log directory

def test_the_chd_game_run_passes_chd_and_uses_its_own_log(tmp_path, monkeypatch, capsys):
    build = fake_game(tmp_path, monkeypatch)
    (build / "game-chd").mkdir()
    (build / "game").rmdir()      # the CHD run must not read the CUE run's log
    script = san_test.ROOT / "tools" / "pc" / "game_run.py"
    script.write_text('import sys\nassert sys.argv[sys.argv.index("--chd") + 1] == "disks/us/MEGAMAN_LEGENDS.chd"\n' + script.read_text())
    rep = san_test.Report()
    san_test.run_game(rep, build, san_test.environment(), 60, chd=san_test.CHD)
    assert rep.failed == []
    assert "--chd" in capsys.readouterr().out


def test_a_libchdr_runtime_error_in_the_chd_runs_log_fails(tmp_path, monkeypatch, capsys):
    build = fake_game(tmp_path, monkeypatch, log_text="libchdr_bitstream.c:55:62: runtime error: left shift of 165 by 24 places\n")
    (build / "game-chd").mkdir()
    (build / "game").rmdir()
    rep = san_test.Report()
    san_test.run_game(rep, build, san_test.environment(), 60, chd=san_test.CHD)
    assert len(rep.failed) == 1
    assert "runtime error" in capsys.readouterr().out
