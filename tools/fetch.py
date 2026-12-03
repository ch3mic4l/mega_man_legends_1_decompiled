#!/usr/bin/env python3
"""Download pinned third-party tools into bin/ and verify them against tools/tools.lock.

Usage:
  fetch.py                 install anything missing or out of date; fail on a sha256 mismatch
  fetch.py --census        also install the optional signature reference for census tools
  fetch.py --update-lock   also record the sha256 of entries that have none yet (first pin)

Uses only the standard library.
"""
import argparse
import hashlib
import json
import shutil
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LOCK = ROOT / "tools" / "tools.lock"
BIN = ROOT / "bin"
CACHE = BIN / ".cache"


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def download(url, dest):
    tmp = dest.with_suffix(dest.suffix + ".part")
    with urllib.request.urlopen(url) as resp, open(tmp, "wb") as out:
        shutil.copyfileobj(resp, out)
    tmp.rename(dest)


def strip_top_dir_members(tar, name):
    """Rewrite every member's path to drop its single common top-level directory, in place, so
    `extractall`'s own `filter="data"` validates symlink/hardlink containment against each member's
    real final location -- not its pre-move one. Moving members *after* extracting them (the
    previous approach) let a link that resolves safely inside the extraction root become unsafe once
    relocated, e.g. an archive member `top/link` -> `..`, which points harmlessly at `target/top/..`
    (== `target`) before the move but at `target/..` (the parent of the install root) after it; the
    `data` filter has no way to know about that future move, so it can't catch this
    (psyq-r1-review.md finding 6). Stripping paths first means there is no separate move step for a
    validated link to be invalidated by."""
    members = tar.getmembers()
    tops = {m.name.split("/", 1)[0] for m in members if m.name}
    if len(tops) != 1:
        raise ValueError(f"strip_top_dir set for {name} but the archive has {len(tops)} top-level "
                          f"entries, not a single common directory")
    top = tops.pop()
    prefix = top + "/"
    stripped = []
    for m in members:
        if m.name == top:
            continue  # the top-level directory entry itself: becomes the extraction root, drop it
        if not m.name.startswith(prefix):
            raise ValueError(f"strip_top_dir set for {name} but member {m.name!r} is not under "
                              f"{top!r}")
        m.name = m.name[len(prefix):]
        if m.type == tarfile.LNKTYPE and m.linkname.startswith(prefix):
            m.linkname = m.linkname[len(prefix):]  # hardlink target is an archive-internal path too
        stripped.append(m)
    return stripped


def install(tool, archive):
    target = BIN / tool["name"]
    if target.is_dir():
        shutil.rmtree(target)
    elif target.exists():
        target.unlink()
    if tool["kind"] == "tar.gz":
        target.mkdir(parents=True)
        with tarfile.open(archive) as tar:
            members = strip_top_dir_members(tar, tool["name"]) if tool.get("strip_top_dir") else None
            tar.extractall(target, members=members, filter="data")
    elif tool["kind"] == "file":
        shutil.copyfile(archive, target)
        target.chmod(0o755)
    else:
        raise ValueError(f"unknown kind {tool['kind']!r} for {tool['name']}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--update-lock", action="store_true", help="record sha256 for unpinned entries")
    ap.add_argument("--census", action="store_true", help="include optional census tools")
    args = ap.parse_args()

    lock = json.loads(LOCK.read_text())
    CACHE.mkdir(parents=True, exist_ok=True)
    lock_changed = False

    for tool in lock["tools"]:
        optional = tool.get("optional")
        selected = args.census and optional == "census"
        if optional and not (selected or (args.update_lock and not tool.get("sha256"))):
            continue
        name, url, pinned = tool["name"], tool["url"], tool.get("sha256", "")
        marker = BIN / f".{name}.sha256"
        if pinned and marker.exists() and marker.read_text().strip() == pinned:
            continue  # already installed at the pinned version

        archive = CACHE / url.rsplit("/", 1)[1]
        if not archive.exists():
            print(f"fetch: downloading {name}")
            download(url, archive)
        actual = sha256_of(archive)
        if not pinned:
            if not args.update_lock:
                sys.exit(f"fetch: {name} has no sha256 in {LOCK.name}; rerun with --update-lock to pin it")
            tool["sha256"] = pinned = actual
            lock_changed = True
            print(f"fetch: pinned {name} sha256={actual}")
        if actual != pinned:
            archive.unlink()
            sys.exit(f"fetch: sha256 mismatch for {name}: expected {pinned}, got {actual}")

        if optional and not selected:
            continue  # lock maintenance may pin optional tools without installing them
        install(tool, archive)
        marker.write_text(pinned + "\n")
        print(f"fetch: installed {name}")

    if lock_changed:
        LOCK.write_text(json.dumps(lock, indent=2) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
