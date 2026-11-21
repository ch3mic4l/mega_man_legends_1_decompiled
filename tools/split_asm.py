#!/usr/bin/env python3
"""Run one normal splat split and prune obsolete generated files in its asm directory."""

import fcntl
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from splat.scripts import split


def split_asm(config, asm_dir, root):
    asm_dir = Path(os.path.abspath(asm_dir))
    if root / "asm" not in asm_dir.parents or asm_dir.resolve() != asm_dir:
        raise ValueError(f"expected a generated directory below asm/: {asm_dir}")
    asm_dir.mkdir(parents=True, exist_ok=True)
    # Splits of distinct units can run in parallel. Serialize retries for this directory.
    fd = os.open(asm_dir, os.O_RDONLY | os.O_DIRECTORY)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX)
        split_locked(config, asm_dir, root)
    finally:
        os.close(fd)


def split_locked(config, asm_dir, root):
    tracked = subprocess.check_output(
        ["git", "ls-files", "-z", "--", str(asm_dir.relative_to(root))], cwd=root
    )
    tracked = {root / os.fsdecode(path) for path in tracked.split(b"\0") if path}
    stamp = asm_dir / ".splat-stamp"
    if stamp in tracked or stamp.is_symlink():
        raise ValueError(f"cannot replace protected split stamp: {stamp}")

    manifest = stamp.read_text() if stamp.exists() else ""
    if manifest:
        previous = {Path(name) for name in json.loads(manifest)}
    else:
        # Older builds used an empty stamp. Their unit directories contain generated .s files.
        previous = {path.relative_to(asm_dir) for path in asm_dir.rglob("*.s")}
    stamp.unlink(missing_ok=True)  # An interrupted split must be retried.

    current = set()
    recording = True

    def record_write(event, args):
        if not recording or event != "open":
            return
        name, _, flags = args
        if isinstance(name, int) or not flags & (os.O_WRONLY | os.O_RDWR):
            return
        path = Path(os.path.abspath(os.fsdecode(name)))
        if not path.is_relative_to(asm_dir):
            return
        if path in tracked or path.resolve() != path or (path.exists() and path.stat().st_nlink > 1):
            raise ValueError(f"cannot overwrite protected asm file: {path}")
        current.add(path.relative_to(asm_dir))

    # Record real writes without changing the paths splat embeds in linker scripts and depfiles.
    sys.addaudithook(record_write)
    try:
        split.main([Path(config)], modes=None, verbose=False, use_cache=False)
    finally:
        recording = False

    obsolete = []
    for name in sorted(previous - current):
        if name.is_absolute() or ".." in name.parts:
            raise ValueError(f"invalid split manifest entry: {name}")
        path = asm_dir / name
        if path not in tracked and path.resolve() == path and path.is_file():
            obsolete.append(path)
    for path in obsolete:
        print(f"split_asm: would remove {path.relative_to(root)}", flush=True)
    for path in obsolete:
        path.unlink()

    with tempfile.NamedTemporaryFile(mode="w", dir=asm_dir, delete=False) as out:
        pending = Path(out.name)
        try:
            json.dump(sorted(path.as_posix() for path in current), out)
            out.close()
            pending.replace(stamp)
        finally:
            pending.unlink(missing_ok=True)


if __name__ == "__main__":
    config, asm_dir = sys.argv[1:]
    split_asm(config, asm_dir, Path.cwd())
