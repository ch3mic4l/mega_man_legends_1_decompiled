#!/usr/bin/env python3
"""Managed scratch space for the gate, local CI and PC tests."""

import argparse
from contextlib import contextmanager, suppress
import fcntl
import os
from pathlib import Path
import re
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
import time

STALE_SECONDS = 2 * 24 * 60 * 60
FAILED_PYTEST_RUNS = 3
KINDS = ("ci", "gate", "pytest", "pc", "functest", "farm")
MANAGED = re.compile(r"mml-(?:" + "|".join(KINDS) + r")-[A-Za-z0-9_]{8}")
FAILED_MARKER = ".pytest-failed"
LOCK_FLAGS = os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW


def temp_root():
    override = os.environ.get("MML_TMPDIR")
    root = Path(override).expanduser() if override else Path.home() / ".cache/mml-tmp"
    return root.resolve()


@contextmanager
def lock(path, nonblocking=False):
    flags = LOCK_FLAGS & ~os.O_CREAT if nonblocking else LOCK_FLAGS
    fd = os.open(path, flags, 0o600)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | (fcntl.LOCK_NB if nonblocking else 0))
        yield fd
    finally:
        os.close(fd)


def remove_tree(path):
    try:
        shutil.rmtree(path)
    except PermissionError:
        # A test can leave read-only fixture directories. Only change directories
        # in this run, without following links or chmodding linked files.
        for directory, _, _ in os.walk(path):
            os.chmod(directory, 0o700)
        shutil.rmtree(path)


def managed_dirs(root):
    for path in root.iterdir():
        if MANAGED.fullmatch(path.name):
            with suppress(FileNotFoundError):
                info = path.lstat()
                if stat.S_ISDIR(info.st_mode) and info.st_uid == os.getuid():
                    yield path, info.st_mtime


def sweep(root, now=None):
    cutoff = (time.time() if now is None else now) - STALE_SECONDS
    for path, stamp in managed_dirs(root):
        if stamp >= cutoff:
            continue
        # Claimed under its lease by a rename out of the managed names, removed only after the lease is closed: on NFS (the
        # farm's job scratch) unlinking the still-open .lease leaves a .nfsXXXX file and the rmdir fails with ENOTEMPTY
        # (as scratch() below; m7-dualpath1fix1: the farm-placed merge tests). The claimed name is no managed name, so no
        # other sweep or run takes it; a removal that still fails leaves it, reported.
        claimed = path.with_name(f".mml-sweep-{path.name}-{os.getpid()}")
        try:
            with lock(path / ".lease", nonblocking=True):
                if path.stat().st_mtime >= cutoff:
                    continue
                path.rename(claimed)
        except (FileNotFoundError, BlockingIOError):
            continue
        except OSError as exc:
            print(f"mml-temp: cannot remove stale directory {path}: {exc}", file=sys.stderr)
            continue
        try:
            remove_tree(claimed)
        except OSError as exc:
            print(f"mml-temp: cannot remove stale directory {path} (claimed as {claimed.name}): {exc}", file=sys.stderr)


def retain_failure(root, path):
    with lock(root / ".mml-temp.lock"):
        # Keep the original path so pytest's links and logs still resolve.
        failures = sorted(
            (stamp, entry) for entry, stamp in managed_dirs(root)
            if entry.name.startswith("mml-pytest-") and (entry / FAILED_MARKER).is_file()
        )
        for _, old in failures[:max(0, len(failures) + 1 - FAILED_PYTEST_RUNS)]:
            with suppress(FileNotFoundError):
                remove_tree(old)
        (path / FAILED_MARKER).touch()


@contextmanager
def scratch(kind, root=None):
    root = temp_root() if root is None else root
    root.mkdir(mode=0o700, parents=True, exist_ok=True)
    path = Path(tempfile.mkdtemp(dir=root, prefix=f"mml-{kind}-"))
    keep = False
    try:
        with lock(path / ".lease"):
            try:
                yield path
            finally:
                keep = kind == "pytest" and (path / FAILED_MARKER).is_file()
    except OSError:
        # If lease creation failed, the freshly allocated directory is empty.
        with suppress(OSError):
            path.rmdir()
        raise
    finally:
        # Removed only after the lease is closed: on NFS (the farm's home) unlinking the still-open .lease leaves a
        # .nfsXXXX file behind and the rmdir fails with ENOTEMPTY (m7-winspike1fix1). sweep() takes only dirs older
        # than two days, so the unlocked moment cannot race it.
        if not keep:
            with suppress(FileNotFoundError):
                remove_tree(path)


def warn_if_low(root, label, system_tmp=Path("/tmp")):
    low = []
    for path in dict.fromkeys((system_tmp, root)):
        try:
            existing = path
            while not existing.exists() and existing != existing.parent:
                existing = existing.parent
            usage = os.statvfs(existing)
        except OSError:
            continue
        limits = (("inodes", usage.f_favail, usage.f_files), ("space", usage.f_bavail, usage.f_blocks))
        for name, free, total in limits:
            if total and free * 10 < total:
                low.append(f"{path} {name} {free / total:.1%} free")
    if low:
        print(f"{label}: warning: temp storage below 10% free ({', '.join(low)})", file=sys.stderr)


def stop_group(child, signum, grace=4.0):
    with suppress(ProcessLookupError):
        os.killpg(child.pid, signum)
    deadline = time.monotonic() + grace
    while time.monotonic() < deadline:
        child.poll()
        try:
            os.killpg(child.pid, 0)
        except ProcessLookupError:
            return
        time.sleep(0.05)
    with suppress(ProcessLookupError):
        os.killpg(child.pid, signal.SIGKILL)
    child.wait()


def stop_child(child, grace=4.0):
    """--same-group backstop: the child shares this wrapper's group, so it is signalled alone (SIGTERM, then SIGKILL)."""
    with suppress(ProcessLookupError):
        child.terminate()
    try:
        child.wait(timeout=grace)
    except subprocess.TimeoutExpired:
        with suppress(ProcessLookupError):
            child.kill()
        child.wait()


def run_command(root, kind, command, timeout, grace=4.0, same_group=False):
    child = None
    interrupted = None

    def forward(signum, _frame):
        nonlocal interrupted
        interrupted = signum
        # --same-group (tools/orch/mergetests.py, m7-orchtool1fix): the caller signals the whole group, the child included, and owns
        # the kill; forwarding would deliver a second SIGINT, which cuts pytest's teardown short
        if child is not None and not same_group:
            with suppress(ProcessLookupError):
                os.killpg(child.pid, signum)

    def launch(work):
        nonlocal child
        if interrupted:
            return 128 + interrupted
        env = dict(os.environ, MML_TMPDIR=str(work if kind == "pc" else root), TMPDIR=str(work))
        argv = [*command, "--basetemp", str(work / "pytest")] if kind == "pytest" else command
        child = subprocess.Popen(argv, env=env, start_new_session=not same_group)
        deadline = None if timeout is None else time.monotonic() + timeout
        # Check periodically so a signal to this wrapper can stop and reap a
        # child that ignores it, even without a run timeout.
        while not interrupted:
            left = 0.2 if deadline is None else min(0.2, deadline - time.monotonic())
            try:
                rc = child.wait(timeout=max(0, left))
                if not interrupted:
                    return rc if rc >= 0 else 128 - rc
            except subprocess.TimeoutExpired:
                if deadline is not None and time.monotonic() >= deadline:
                    stop_child(child) if same_group else stop_group(child, signal.SIGTERM)
                    return 124
        # a forwarded signal (SIGINT from tools/orch/mergetests.py at its cap) gets GRACE seconds before SIGKILL, so pytest can run
        # its finally blocks and fixture teardown (m7-orchtool1)
        if same_group:
            child.wait()        # the caller's group signal reached it; the caller SIGKILLs the group after its grace
        else:
            stop_group(child, interrupted, grace)
        return 128 + interrupted

    handlers = {sig: signal.signal(sig, forward) for sig in (signal.SIGHUP, signal.SIGINT, signal.SIGTERM)}
    try:
        with scratch(kind, root) as work:
            rc = launch(work)
            if rc and not interrupted and kind == "pytest":
                retain_failure(root, work)
            return rc
    finally:
        for sig, handler in handlers.items():
            signal.signal(sig, handler)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    clean = actions.add_parser("clean-ci")
    clean.add_argument("path", type=Path)
    prepare = actions.add_parser("prepare")
    prepare.add_argument("--warn", metavar="TOOL")
    prepare.add_argument("--sweep", action="store_true")
    run = actions.add_parser("run")
    run.add_argument("--sweep", action="store_true")
    run.add_argument("--timeout", type=float, metavar="SECONDS")
    run.add_argument("--grace", type=float, default=4.0, metavar="SECONDS",
                     help="after a forwarded signal, SIGKILL the command this long later (default 4)")
    run.add_argument("--same-group", action="store_true",
                     help="run the command in this wrapper's process group, which the caller signals and kills (mergetests.py)")
    run.add_argument("kind", choices=KINDS)
    run.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args(argv)
    try:
        root = temp_root()
        if args.action == "clean-ci":
            if args.path.parent != root or not re.fullmatch(r"mml-ci-[A-Za-z0-9]{8}", args.path.name):
                parser.error("clean-ci needs a managed CI directory")
            remove_tree(args.path)
            return 0
        try:
            root.mkdir(mode=0o700, parents=True, exist_ok=True)
        finally:
            if args.action == "prepare" and args.warn:
                warn_if_low(root, args.warn)
        if args.sweep:
            sweep(root)
        if args.action == "prepare":
            print(root)
            return 0
        if not args.command:
            parser.error("run needs a command")
        return run_command(root, args.kind, args.command, args.timeout, args.grace, args.same_group)
    except OSError as exc:
        print(f"mml-temp: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
