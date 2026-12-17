"""macOS build/test entry points (issue #13): `make mac-test`, `make mac-smoke`, tools/pc/mac_smoke.py, the Makefile
platform guards and docs, plus the Darwin-safe process-group lookup that game_run.py uses without /proc. Synthetic
disc files and shell stubs only: no game data, no disc image and no PS1 build artifacts are needed."""
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import mac_smoke  # noqa: E402
import permute_guard  # noqa: E402


def make(*args, check=False):
    r = subprocess.run(["make", *args], cwd=ROOT, capture_output=True, text=True, timeout=60)
    if check and r.returncode != 0:
        pytest.fail(f"make {' '.join(args)} failed ({r.returncode}):\n{r.stdout}\n{r.stderr}")
    return r


def write(path, data=b"x", mode=None):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    if mode is not None:
        path.chmod(mode)
    return path


# --- Makefile targets, help and platform guards ---------------------------------------------------------------------

def test_makefile_declares_macos_test_and_smoke_targets_and_help():
    text = (ROOT / "Makefile").read_text()
    assert re.search(r"^\.PHONY:.*\bmac-test\b.*\bmac-smoke\b", text, re.M)
    assert re.search(r"^mac-test:\n\t\$\(PYTHON\) -m pytest", text, re.M)
    assert re.search(r"^mac-smoke:\n\t\$\(PYTHON\) tools/pc/mac_smoke\.py", text, re.M)
    assert 'echo "mac-test: macOS-only' in text and 'echo "mac-smoke: macOS-only' in text
    r = make("help", check=True)
    assert "make mac-test" in r.stdout and "make mac-smoke" in r.stdout
    assert "tools/pc/mac_smoke.py" in r.stdout


def test_mac_test_dry_run_is_pytest_over_the_darwin_group_without_build_prerequisites():
    r = make("-n", "HOST_OS=Darwin", "mac-test", check=True)
    line = r.stdout
    assert ".venv/bin/python -m pytest -q" in line
    for test in ("tests/test_pc_build_macos.py", "tests/test_pc_macho_arena.py", "tests/test_pc_runtime_macos.py",
                 "tests/test_pc_posix_macos.py", "tests/test_pc_macos_app.py", "tests/test_pc_metadata.py",
                 "tests/test_pc_metadata_wiring.py", "tests/test_pc_macos_entrypoints.py"):
        assert test in line, test
    for forbidden in ("tools/pc/configure_pc.py", "ninja ", "make check", "tools/pc/ps1_metadata.py", "tools/smoke.py"):
        assert forbidden not in line, forbidden
    # MAC_TEST_ARGS are extra pytest options, not a prerequisite.
    r = make("-n", "HOST_OS=Darwin", "mac-test", "MAC_TEST_ARGS=-k smoke -x", check=True)
    assert r.stdout.strip().endswith("MAC_TEST_ARGS=-k smoke -x".replace("MAC_TEST_ARGS=", "")) or "-k smoke -x" in r.stdout
    assert "tools/pc/configure_pc.py" not in r.stdout


def test_mac_smoke_dry_run_forwards_disc_and_script_options_without_a_build_prerequisite():
    r = make("-n", "HOST_OS=Darwin", "mac-smoke", "DISC=/tmp/own.chd", "PRESS=cd:9+400 START",
             "PRESS_FILE=config/pc_frame_newgame.press", "FRAMES=900", "TIMEOUT=30", "TRACE=1",
             "DUMP=300 600", "LOG=build/pc/mac-smoke/test.log", "MAC_SMOKE_ARGS=-- --no-audio", check=True)
    line = r.stdout
    assert ".venv/bin/python tools/pc/mac_smoke.py" in line
    for piece in ("--disc '/tmp/own.chd'", "--press cd:9+400 START", "--press-file 'config/pc_frame_newgame.press'",
                  "--frames 900", "--timeout 30", "--log 'build/pc/mac-smoke/test.log'", "--trace-state",
                  "--dump 300 600", "-- --no-audio"):
        assert piece in line, (piece, line)
    for forbidden in ("tools/pc/configure_pc.py", "ninja", "tools/smoke.py", "pcsx-redux"):
        assert forbidden not in line, forbidden


@pytest.mark.parametrize("host", ["Linux", "Windows"])
@pytest.mark.parametrize("target, words", [("mac-test", "pytest"), ("mac-smoke", "tools/pc/mac_smoke.py")])
def test_non_darwin_mac_targets_refuse_cleanly_without_running(host, target, words):
    r = make(f"HOST_OS={host}", target)
    assert r.returncode == 2, (r.returncode, r.stdout, r.stderr)
    assert f"{target}: macOS-only" in r.stdout + r.stderr
    assert words not in r.stdout + r.stderr


# --- tools/pc/mac_smoke.py: preflight, env, command line and exit codes ---------------------------------------------

def test_resolve_disc_accepts_chd_cue_and_bin_with_its_cue(tmp_path):
    chd = write(tmp_path / "own.chd")
    cue = write(tmp_path / "own.cue")
    binp = write(tmp_path / "raw.bin")
    bincue = write(tmp_path / "raw.cue")
    assert mac_smoke.resolve_disc(disc=str(chd), env={}, root=tmp_path, cwd=tmp_path) == ["--chd", str(chd.resolve())]
    assert mac_smoke.resolve_disc(cue=str(cue), env={}, root=tmp_path, cwd=tmp_path) == ["--cue", str(cue.resolve())]
    assert mac_smoke.resolve_disc(chd=str(chd), env={}, root=tmp_path, cwd=tmp_path) == ["--chd", str(chd.resolve())]
    assert mac_smoke.resolve_disc(disc=str(binp), env={}, root=tmp_path, cwd=tmp_path) == ["--cue", str(bincue.resolve())]
    only_bin = write(tmp_path / "alone.bin")
    with pytest.raises(mac_smoke.SetupError, match="needs its CUE"):
        mac_smoke.resolve_disc(disc=str(only_bin), env={}, root=tmp_path, cwd=tmp_path)
    bad = write(tmp_path / "own.iso")
    with pytest.raises(mac_smoke.SetupError, match="not a CUE/BIN or CHD"):
        mac_smoke.resolve_disc(disc=str(bad), env={}, root=tmp_path, cwd=tmp_path)
    missing = tmp_path / "absent.chd"
    with pytest.raises(mac_smoke.SetupError, match="no disc image"):
        mac_smoke.resolve_disc(disc=str(missing), env={}, root=tmp_path, cwd=tmp_path)
    with pytest.raises(mac_smoke.SetupError, match="only one of"):
        mac_smoke.resolve_disc(disc=str(chd), cue=str(cue), env={}, root=tmp_path, cwd=tmp_path)


def test_resolve_disc_uses_env_then_repository_defaults(tmp_path):
    root = tmp_path / "repo"
    (root / "disks" / "us").mkdir(parents=True)
    chd = write(root / "disks/us/MEGAMAN_LEGENDS.chd")
    assert mac_smoke.resolve_disc(env={}, root=root, cwd=root) == ["--chd", str(chd.resolve())]
    cue = write(root / "disks/us/MML.cue")
    # CUE is preferred over CHD when both exist.
    assert mac_smoke.resolve_disc(env={}, root=root, cwd=root) == ["--cue", str(cue.resolve())]
    env_cue = write(tmp_path / "user.cue")
    env_chd = write(tmp_path / "user.chd")
    assert mac_smoke.resolve_disc(env={"MML_DISC": str(env_cue)}, root=root, cwd=root) == ["--cue", str(env_cue.resolve())]
    assert mac_smoke.resolve_disc(env={"DISC": str(env_chd)}, root=root, cwd=root) == ["--chd", str(env_chd.resolve())]
    chd.unlink()
    cue.unlink()
    with pytest.raises(mac_smoke.SetupError, match=r"no disc image.*MML_DISC.*make mac-smoke DISC=PATH"):
        mac_smoke.resolve_disc(env={}, root=root, cwd=root)


def test_resolve_program_uses_arg_env_then_default(tmp_path):
    root = tmp_path / "repo"
    prog = write(root / "build/pc/pc_game", mode=0o755)
    assert mac_smoke.resolve_program(env={}, root=root) == prog.resolve()
    other = write(tmp_path / "other_pc_game", mode=0o755)
    assert mac_smoke.resolve_program(env={"MML_PC_GAME": str(other)}, root=root) == other.resolve()
    assert mac_smoke.resolve_program(program=str(other), env={}, root=root) == other.resolve()
    prog.unlink()
    with pytest.raises(mac_smoke.SetupError, match=r"built pc_game not found.*make mac"):
        mac_smoke.resolve_program(env={}, root=root)


def test_resolve_log_keeps_outputs_under_build(tmp_path):
    root = tmp_path / "repo"
    (root / "build").mkdir(parents=True)
    log = mac_smoke.resolve_log(root=root)
    assert log == (root / "build/pc/mac-smoke/pc_game.log").resolve()
    custom = mac_smoke.resolve_log("build/pc/custom.log", root=root)
    assert custom == (root / "build/pc/custom.log").resolve()
    with pytest.raises(mac_smoke.SetupError, match="under build/"):
        mac_smoke.resolve_log(str(tmp_path / "outside.log"), root=root)
    link = root / "build" / "link.log"
    link.symlink_to(tmp_path / "outside.log")
    with pytest.raises(mac_smoke.SetupError, match="symlink"):
        mac_smoke.resolve_log("build/link.log", root=root)


def test_mac_smoke_main_builds_the_game_run_command_and_propagates_exit_codes(tmp_path):
    root = tmp_path / "repo"
    (root / "tools" / "pc").mkdir(parents=True)
    (root / "build" / "pc").mkdir(parents=True)
    disc = write(tmp_path / "own.chd")
    program = write(root / "build/pc/pc_game", data=b"#!/bin/sh\nexit 0\n", mode=0o755)
    log = root / "build/pc/mac-smoke/pc_game.log"
    seen = []

    def fake_run(cmd, **kw):
        seen.append((cmd, kw))
        return subprocess.CompletedProcess(cmd, 0)

    argv = ["--disc", str(disc), "--frames", "120", "--press-file", "config/own.press", "--", "--no-audio"]
    assert mac_smoke.main(argv, root=root, env={}, cwd=root, run=fake_run) == 0
    cmd, kw = seen[0]
    assert cmd == [sys.executable, str(root / "tools/pc/game_run.py"), "--program", str(program.resolve()),
                   "--log", str(log.resolve()), "--chd", str(disc.resolve()), "--frames", "120",
                   "--press-file", "config/own.press", "--", "--no-audio"]
    assert kw["cwd"] == str(root)

    for code, expected in ((1, 1), (-signal.SIGTERM, 128 + signal.SIGTERM), (-signal.SIGINT, 128 + signal.SIGINT)):
        assert mac_smoke.main(argv, root=root, env={}, cwd=root,
                              run=lambda cmd, _code=code, **kw: subprocess.CompletedProcess(cmd, _code)) == expected


def test_mac_smoke_refuses_missing_disc_program_and_bad_log_before_running(tmp_path, capsys):
    root = tmp_path / "repo"
    (root / "build" / "pc").mkdir(parents=True)
    program = write(root / "build/pc/pc_game", data=b"#!/bin/sh\nexit 0\n", mode=0o755)
    disc = write(tmp_path / "own.chd")
    ran = []
    fail_run = lambda *a, **kw: ran.append((a, kw))

    assert mac_smoke.main(["--disc", str(tmp_path / "absent.chd")], root=root, env={}, cwd=root, run=fail_run) == 2
    err = capsys.readouterr().err
    assert "mac-smoke: error: no disc image" in err and "absent.chd" in err

    assert mac_smoke.main([], root=root, env={}, cwd=root, run=fail_run) == 2
    err = capsys.readouterr().err
    assert "mac-smoke: error: no disc image" in err and "MML_DISC" in err and "make mac-smoke DISC=PATH" in err

    program.unlink()
    assert mac_smoke.main(["--disc", str(disc)], root=root, env={}, cwd=root, run=fail_run) == 2
    err = capsys.readouterr().err
    assert "built pc_game not found" in err and "make mac" in err

    program = write(root / "build/pc/pc_game", data=b"#!/bin/sh\nexit 0\n", mode=0o755)
    assert mac_smoke.main(["--disc", str(disc), "--log", str(tmp_path / "outside.log")], root=root, env={},
                          cwd=root, run=fail_run) == 2
    assert "under build/" in capsys.readouterr().err
    assert ran == []


def test_mac_smoke_end_to_end_with_synthetic_game_run_stub(tmp_path):
    """A synthetic repo root with copies of game_run/smoke/permute_guard, a shell pc_game stub that stops at a closure
    stub, and an empty synthetic disc file: exercises the wrapper, game_run's classification and its process-group
    cleanup on this host (ps fallback on macOS, /proc on Linux). No game data."""
    root = tmp_path / "repo"
    (root / "tools" / "pc").mkdir(parents=True)
    for rel in ("tools/pc/game_run.py", "tools/pc/pressscript.py", "tools/smoke.py", "tools/permute_guard.py"):
        shutil.copyfile(ROOT / rel, root / rel)
    (root / "config").mkdir()
    shutil.copyfile(ROOT / "config/disc.us.yaml", root / "config/disc.us.yaml")
    (root / "build/pc").mkdir(parents=True)
    disc = write(tmp_path / "own.chd")
    stub = root / "build/pc/pc_game"
    stub.write_text('#!/bin/sh\necho "pc_missing_func: stub (0x80010100, 4 bytes asm)" >&2\nkill -ABRT $$\n')
    stub.chmod(0o755)
    rc = mac_smoke.main(["--disc", str(disc), "--frames", "10", "--", "--no-audio"], root=root, env={}, cwd=root)
    assert rc == 0
    log = root / "build/pc/mac-smoke/pc_game.log"
    assert log.is_file() and "pc_missing_func: stub" in log.read_text()
    assert sorted(p.relative_to(root / "build").as_posix() for p in (root / "build").rglob("*")) == [
        "pc", "pc/mac-smoke", "pc/mac-smoke/pc_game.log", "pc/pc_game"]


# --- Darwin-safe process-group lookup (no /proc on macOS) -----------------------------------------------------------

def _wait_group_member(proc, finder):
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if proc.pid in finder(proc.pid):
            return True
        time.sleep(0.05)
    return False


def test_ps_group_members_and_group_members_find_a_live_process_group():
    proc = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(30)"], start_new_session=True)
    try:
        assert _wait_group_member(proc, lambda pgid: permute_guard._ps_group_members(pgid, os.getpid()))
        assert proc.pid not in permute_guard._ps_group_members(proc.pid, proc.pid)
        assert proc.pid in permute_guard.group_members(proc.pid)
    finally:
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        proc.wait(timeout=5)


def test_group_members_falls_back_to_ps_without_proc(monkeypatch):
    def no_proc(pgid, me):
        raise FileNotFoundError("/proc")

    monkeypatch.setattr(permute_guard, "_proc_group_members", no_proc)
    proc = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(30)"], start_new_session=True)
    try:
        assert _wait_group_member(proc, lambda pgid: permute_guard.group_members(pgid))
    finally:
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        proc.wait(timeout=5)


# --- docs ------------------------------------------------------------------------------------------------------------

def test_docs_document_new_targets_and_the_macos_linux_split():
    commands = (ROOT / "docs/commands.md").read_text() + "\n" + "\n".join(p.read_text() for p in sorted((ROOT / "docs/commands").glob("*.md")))
    for text in ("make mac-test", "make mac-smoke", "## macOS support", "make check", "pc_functest", "Redux oracle",
                 "pc-san", "ps1_metadata.py", "tools/mjs/Containerfile", "Linux x86-64"):
        assert text in commands, text
    playing = (ROOT / "docs/playing-macos.md").read_text()
    for text in ("make mac-test", "make mac-smoke", "make check", "pc_functest", "Redux oracle", "pc-san", "Linux"):
        assert text in playing, text


# --- macOS architecture selection in the Makefile (issue #24) --------------------------------------------------------

def test_make_mac_arch_targets_and_universal_dry_runs():
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "mac", check=True)
    assert "--arch arm64 --build-dir build/pc" in r.stdout
    assert "ninja -f build/pc/build.ninja -j2" in r.stdout
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "mac", "MAC_ARCH=x86_64", check=True)
    assert "--arch x86_64 --build-dir build/pc-x86_64" in r.stdout
    assert "ninja -f build/pc-x86_64/build.ninja -j2" in r.stdout
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "mac", "MAC_ARCHS=arm64 x86_64", check=True)
    assert "--arch universal --build-dir build/pc-universal" in r.stdout
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "mac-universal", check=True)
    assert "--arch universal --build-dir build/pc-universal" in r.stdout
    assert "ninja -f build/pc-universal/build.ninja -j2" in r.stdout
    assert "tools/pc/macos_app.py --arch universal --build-dir build/pc-universal --out build/pc-universal" in r.stdout
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "mac-app", "MAC_ARCH=universal", check=True)
    assert "macos_app.py --arch universal --build-dir build/pc-universal --out build/pc-universal" in r.stdout
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "dist-macos", "MAC_ARCH=universal", check=True)
    assert "--arch universal --build-dir build/pc-universal" in r.stdout
    assert "tools/pc/dist.py --platform macos --arch universal" in r.stdout
    r = make("-n", "HOST_OS=Darwin", "PC_JOBS=2", "dist-macos-universal", check=True)
    assert "tools/pc/dist.py --platform macos --arch universal" in r.stdout
    r = make("HOST_OS=Darwin", "mac", "MAC_ARCH=powerpc")
    assert r.returncode != 0 and "MAC_ARCH/MAC_ARCHS must be arm64, x86_64 or universal" in r.stderr
    r = make("HOST_OS=Linux", "mac-universal")
    assert r.returncode == 2 and "mac-universal: macOS-only" in r.stdout + r.stderr
