#!/usr/bin/env python3
"""The build revision of a PC test binary (m7-farmid1fix): a sidecar `<binary>.rev` that the link step writes next to the executable.

  .venv/bin/python tools/pc/build_rev.py --write BINARY

The sidecar is one JSON object: `{"rev": <HEAD, 40 hex>, "dirty": <bool>, "sha256": <the binary's sha256>}`, the tree's HEAD and `git status --porcelain`
at link time (`dirty` when it lists anything: a tracked change or an untracked, unignored file). Outside git (or when git fails) the sidecar records no
`rev`. A reader (`functest_farm.py`'s verdict line) trusts it only for the binary whose hash it names, so a binary built at A and run from a checkout at
B reports A, and a binary without a matching sidecar reports no revision at all. Writing never fails the build (exit 0 even when git cannot tell).
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def sidecar(binary):
    return Path(str(binary) + ".rev")


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def tree_state(root=None):
    """(HEAD's 40 hex digits, dirty flag), or (None, False) when git cannot tell."""
    root = root or ROOT
    try:
        head = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True, text=True, timeout=60)
        st = subprocess.run(["git", "-C", str(root), "status", "--porcelain"], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.SubprocessError):
        return None, False
    sha = head.stdout.strip()
    if head.returncode or st.returncode or not re.fullmatch(r"[0-9a-f]{40}", sha):
        return None, False
    return sha, bool(st.stdout.strip())


def write(binary, root=None):
    rev, dirty = tree_state(root)
    rec = {"rev": rev, "dirty": dirty, "sha256": sha256_file(binary)}
    out = sidecar(binary)
    tmp = out.with_name(out.name + ".tmp")
    tmp.write_text(json.dumps(rec) + "\n")
    os.replace(tmp, out)
    return rec


def read(binary, sha=None):
    """The verdict line's `SHA12[+dirty]` for BINARY, or "" when its sidecar is missing, unreadable, names no revision or names another binary's hash."""
    try:
        rec = json.loads(sidecar(binary).read_text())
        sha = sha or sha256_file(binary)
    except (OSError, ValueError):
        return ""
    if not isinstance(rec, dict) or rec.get("sha256") != sha:
        return ""
    rev = rec.get("rev")
    if not isinstance(rev, str) or not re.fullmatch(r"[0-9a-f]{40}", rev):
        return ""
    return rev[:12] + ("+dirty" if rec.get("dirty") is True else "")


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--write", metavar="BINARY", required=True)
    a = p.parse_args(argv)
    try:
        write(a.write)
    except OSError as e:
        print(f"build_rev: {e}", file=sys.stderr)
        sidecar(a.write).unlink(missing_ok=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
