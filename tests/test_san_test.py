"""tools/pc/san_test.py (the ASan+UBSan run): the pure parts and the setup errors, no sanitizer build needed."""
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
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

PROGRAMS = ["pc_selftest", "pc_gputest", "pc_gpusoft", "pc_gtetest", "pc_cdtest", "pc_xatest", "pc_xaplay", "pc_padtest",
            "pc_padinput", "pc_datatest", "pc_threadtest", "pc_libgtetest", "pc_sndtest", "pc_videotest", "pc_functest", "pc_cardtest", "pc_santest", "pc_cdcheck", "pc_xacheck",
            "pc_datacheck"]


def alive(pid):
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] != "Z"
    except OSError:
        return False


def wait_for(path, secs=10):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        if path.is_file() and path.read_text().strip():
            return int(path.read_text())
        time.sleep(0.05)
    raise AssertionError(f"{path} never written")


def gone(pid, secs=10):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        if not alive(pid):
            return True
        time.sleep(0.05)
    return False


# finding 4: the whole process group stops

def test_a_timeout_stops_the_programs_child_too(tmp_path):
    pidfile = tmp_path / "pid"
    env = san_test.environment()
    code, out, err, secs = san_test.run(["sh", "-c", f"sleep 300 & echo $! > {pidfile}; wait"], env, 1.0, grace=1.0)
    assert code is None and secs < 20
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
        assert runner.wait(timeout=30) == 128 + signal.SIGTERM
        assert gone(child)
    finally:
        try:
            os.killpg(runner.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass


def test_ci_local_style_group_kill_of_the_runner_leaves_nothing(tmp_path):
    """ci_local.sh's `on_signal`: TERM to the step's process group (the runner's; the child's session is not in it, the handler
    forwards), `sleep 2`, then KILL to the same group. Production timing (the default grace and signal grace) and a child that ignores
    SIGINT: the child must be forcibly gone before that KILL, and the runner must have ended by itself (143), not been killed."""
    pidfile = tmp_path / "pid"
    child_py = "import signal, time; signal.signal(signal.SIGINT, signal.SIG_IGN); time.sleep(300)"
    script = textwrap.dedent(f"""
        import sys
        sys.path.insert(0, {str(ROOT / "tools" / "pc")!r})
        import san_test, smoke
        try:
            san_test.run(["sh", "-c", {f"{sys.executable} -c '{child_py}' & echo $! > {pidfile}; wait"!r}], san_test.environment(), 120)
        except smoke.Terminated as e:
            sys.exit(128 + e.signum)
        """)
    runner = subprocess.Popen([sys.executable, "-c", script], start_new_session=True)
    try:
        child = wait_for(pidfile)
        time.sleep(0.5)                      # let the child install its SIGINT handler
        assert alive(child)
        os.killpg(runner.pid, signal.SIGTERM)
        time.sleep(2)                        # ci_local.sh: `sleep 2`
        survivors = alive(child)
        rc = runner.poll()
        try:
            os.killpg(runner.pid, signal.SIGKILL)   # ci_local.sh: `kill -KILL -- -$CHILD`
        except ProcessLookupError:
            pass
        runner.wait(timeout=30)
        assert not survivors, "the detached program group outlived ci_local's TERM + 2 s"
        assert rc == 128 + signal.SIGTERM, f"the runner was still cleaning up when ci_local's KILL came (poll: {rc})"
        assert gone(child)
    finally:
        try:
            os.killpg(runner.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        if pidfile.is_file() and pidfile.read_text().strip() and alive(int(pidfile.read_text())):
            os.kill(int(pidfile.read_text()), signal.SIGKILL)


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
