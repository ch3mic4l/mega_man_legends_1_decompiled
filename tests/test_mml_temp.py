"""Managed temp directories, with only fake roots and subprocesses."""

import os
from pathlib import Path
import signal
import subprocess
import sys
import time
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import mml_temp


@pytest.fixture
def temp_env(tmp_path, monkeypatch):
    home = tmp_path / "home"
    home.mkdir()
    monkeypatch.setenv("HOME", str(home))
    monkeypatch.setenv("TMPDIR", str(tmp_path / "legacy"))
    monkeypatch.delenv("MML_TMPDIR", raising=False)
    return home


def test_temp_root_default_and_override(temp_env, monkeypatch):
    default = temp_env / ".cache/mml-tmp"
    assert mml_temp.temp_root() == default
    assert not default.exists()
    with mml_temp.scratch("pc") as work:
        assert work.parent == default
    override = temp_env / "custom root" / "nested"
    monkeypatch.setenv("MML_TMPDIR", str(override))
    with mml_temp.scratch("pc") as work:
        assert work.parent == override
    assert list(override.iterdir()) == []


def test_scratch_removed_on_failure_even_with_read_only_subdir(temp_env):
    with pytest.raises(ValueError, match="test failed"):
        with mml_temp.scratch("farm") as work:
            readonly = work / "readonly"
            readonly.mkdir()
            (readonly / "data").touch()
            readonly.chmod(0o500)
            raise ValueError("test failed")
    assert not work.exists()


def test_sweep_uses_only_old_unlocked_managed_dirs(temp_env):
    root = mml_temp.temp_root()
    root.mkdir(parents=True)
    outside = temp_env / "outside"
    outside.mkdir()
    (outside / "keep").touch()
    (root / "mml-gate-12345678").symlink_to(outside, target_is_directory=True)

    now = time.time()
    old = now - mml_temp.STALE_SECONDS - 1

    def make(name, stamp):
        path = root / name
        path.mkdir()
        (path / ".lease").touch()
        (path / "external-link").symlink_to(outside, target_is_directory=True)
        os.utime(path, (stamp, stamp))
        return path

    stale = make("mml-gate-abcdefgh", old)
    active = make("mml-ci-abcdefgh", old)
    recent = make("mml-farm-abcdefgh", old + 2)
    unrelated = make("lane-scratch", old)
    lookalike = root / "mml-ci-12345678"
    lookalike.mkdir()
    os.utime(lookalike, (old, old))
    with mml_temp.lock(active / ".lease"):
        mml_temp.sweep(root, now)
        assert active.exists()
    mml_temp.sweep(root, now)
    assert not stale.exists() and not active.exists()
    assert recent.exists() and unrelated.exists() and lookalike.exists()
    assert (root / "mml-gate-12345678").is_symlink() and (outside / "keep").is_file()


def test_warn_reports_both_filesystems_in_one_line(tmp_path, monkeypatch, capsys):
    system = tmp_path / "system"
    system.mkdir()
    root = tmp_path / "root"
    root.mkdir()

    def usage(path):
        return SimpleNamespace(f_favail=9 if path == system else 10, f_files=100,
                               f_bavail=100 if path == system else 0, f_blocks=100)

    monkeypatch.setattr(mml_temp.os, "statvfs", usage)
    mml_temp.warn_if_low(root, "gate.sh", system)
    lines = capsys.readouterr().err.splitlines()
    assert len(lines) == 1 and lines[0].startswith("gate.sh: warning:")
    assert f"{system} inodes 9.0% free" in lines[0] and f"{root} space 0.0% free" in lines[0]
    assert f"{root} inodes" not in lines[0]


def command(kind, *args):
    return [sys.executable, str(ROOT / "tools/mml_temp.py"), "run", kind, *args]


def test_pytest_basetemp_cleanup_and_failed_run_limit(temp_env):
    script = """
import os, sys
from pathlib import Path
assert sys.argv[2] == "--basetemp"
base = Path(sys.argv[3])
assert base.parent == Path(os.environ["TMPDIR"])
base.mkdir()
(base / "counter").write_text(sys.argv[1])
sys.exit(bool(int(sys.argv[1])))
"""
    root = mml_temp.temp_root()
    for i in range(5):
        process = subprocess.run(command("pytest", sys.executable, "-c", script, str(i)), capture_output=True, text=True)
        assert process.returncode == bool(i), process.stderr
    failed = [path for path in root.glob("mml-pytest-*") if (path / mml_temp.FAILED_MARKER).is_file()]
    assert len(failed) == mml_temp.FAILED_PYTEST_RUNS
    assert sorted((p / "pytest/counter").read_text() for p in failed) == ["2", "3", "4"]


def test_command_start_failure_removes_its_scratch(temp_env):
    process = subprocess.run(command("pc", str(temp_env / "missing-program")), capture_output=True, text=True)
    assert process.returncode == 2 and "missing-program" in process.stderr
    assert not list(mml_temp.temp_root().iterdir())


def test_sigterm_stops_child_before_removing_its_scratch(temp_env):
    script = """
import os, signal, time
from pathlib import Path
work = Path(os.environ["TMPDIR"])
def stop(*args):
    (work / "stopped").touch()
    os.write(1, b"stopped\\n")
    raise SystemExit(0)
signal.signal(signal.SIGTERM, stop)
# Publish readiness after installing the handler. The parent can signal while
# this write is returning, so neither write may use Python's buffered stdout.
os.write(1, (str(work) + "\\n").encode())
while True:
    signal.pause()
"""
    with subprocess.Popen(command("pc", sys.executable, "-c", script),
                          stdout=subprocess.PIPE, text=True) as process:
        try:
            import select
            assert select.select([process.stdout], [], [], 120)[0], "child never became ready"
            work = Path(process.stdout.readline().strip())
            assert work.is_dir()
            process.send_signal(signal.SIGTERM)
            assert process.communicate(timeout=120)[0].strip() == "stopped"
            assert process.returncode == 143 and not work.exists()
        finally:
            if process.poll() is None:
                process.kill()


def test_scratch_closes_its_lease_before_removing_the_dir(temp_env, monkeypatch):
    # On NFS an unlinked open file becomes .nfsXXXX and the rmdir fails (ENOTEMPTY): the lease must be closed first.
    seen = []
    real = mml_temp.remove_tree

    def checked(path):
        with mml_temp.lock(path / ".lease", nonblocking=True):      # BlockingIOError while scratch() still holds it
            seen.append(path)
        real(path)

    monkeypatch.setattr(mml_temp, "remove_tree", checked)
    with mml_temp.scratch("pc") as path:
        (path / "listing").write_text("x")
    assert seen == [path] and not path.exists()
    with pytest.raises(RuntimeError):
        with mml_temp.scratch("pc") as path:
            raise RuntimeError("body failed")
    assert seen[-1] == path and not path.exists()


def test_sweep_removes_only_after_the_lease_is_closed(tmp_path, monkeypatch):
    # m7-dualpath1fix1: on NFS (farm job scratch) removing a directory whose .lease is still open leaves a .nfsXXXX file and the
    # rmdir fails (ENOTEMPTY); the sweep claims the dir by a rename under its lease and removes it after closing the lease.
    root = tmp_path / "root"
    root.mkdir()
    old = time.time() - mml_temp.STALE_SECONDS - 10
    path = root / "mml-gate-abcdefgh"
    path.mkdir()
    (path / ".lease").touch()
    os.utime(path, (old, old))
    seen = []
    real = mml_temp.remove_tree

    def remove(target):
        assert not mml_temp.MANAGED.fullmatch(target.name)          # claimed out of the managed names
        with mml_temp.lock(target / ".lease", nonblocking=True):     # the sweep's own lease is closed by now
            seen.append(target.name)
        real(target)

    monkeypatch.setattr(mml_temp, "remove_tree", remove)
    mml_temp.sweep(root)
    assert seen and not path.exists() and not list(root.iterdir())
