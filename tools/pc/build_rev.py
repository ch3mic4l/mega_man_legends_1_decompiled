#!/usr/bin/env python3
"""The build revision of a PC test binary (m7-farmid1fix): a sidecar `<binary>.rev` that the link step writes next to the executable.

  .venv/bin/python tools/pc/build_rev.py --write BINARY
  .venv/bin/python tools/pc/build_rev.py --state PATH

configure_pc.py checks --state on every Ninja invocation and uses its output as a pc_functest link dependency (normal and sanitized).
It changes only when HEAD/dirty or snapshot provenance changes; Ninja restat avoids an unnecessary relink otherwise. This makes a new
revision relink even when all compiled inputs are unchanged. The link still writes the hash-bound sidecar at link time via --write.

The sidecar is one JSON object: `{"rev": <HEAD, 40 hex>, "dirty": <bool>, "sha256": <the binary's sha256>}`, the tree's HEAD and `git status --porcelain`
--untracked-files=all at link time (`dirty` when it lists anything: a tracked change or an untracked, unignored file, whatever
status.showUntrackedFiles says). Outside git (or when git fails) the sidecar records no `rev`. A build from an unpacked snapshot without `.git` (the farm
build, tools/pc/pc_farm_build.py) names the snapshot's provenance in MML_BUILD_REV (`REV40[+dirty]`, from prov_text() when the snapshot was packed; `none`
or anything else: no `rev`), which takes the place of git when it is set. A reader (`functest_farm.py`'s verdict line) trusts it only for the binary whose hash it names, so a binary built at A and run from a checkout at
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


ENV = "MML_BUILD_REV"


def prov_text(rev, dirty):
    """MML_BUILD_REV's value for tree_state()'s pair: `REV40`, `REV40+dirty`, or `none` when there is no revision."""
    return "none" if not rev else rev + ("+dirty" if dirty else "")


def parse_prov(text):
    """prov_text()'s inverse: (rev, dirty), or (None, False) for `none` or anything malformed."""
    m = re.fullmatch(r"([0-9a-f]{40})(\+dirty)?", (text or "").strip())
    return (m.group(1), bool(m.group(2))) if m else (None, False)


def tree_state(root=None):
    """(HEAD's 40 hex digits, dirty flag), or (None, False) when git cannot tell. MML_BUILD_REV, when set, answers instead of git (a snapshot build:
    the link step in the unpacked farm job reads it here). A checkout's own state is git_state()'s."""
    if ENV in os.environ:
        return parse_prov(os.environ[ENV])
    return git_state(root)


def git_state(root=None):
    """tree_state() from git alone, never from MML_BUILD_REV (m7-farmid1fix3): the packer's view of the checkout it packs, so an inherited value
    cannot name another tree's revision."""
    root = root or ROOT
    try:
        head = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True, text=True, timeout=60)
        # --untracked-files=all: a status.showUntrackedFiles=no config must not hide a new input (the CI clean-tree check's rule)
        st = subprocess.run(["git", "-C", str(root), "status", "--porcelain", "--untracked-files=all"], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.SubprocessError):
        return None, False
    sha = head.stdout.strip()
    if head.returncode or st.returncode or not re.fullmatch(r"[0-9a-f]{40}", sha):
        return None, False
    return sha, bool(st.stdout.strip())


def _atomic_write(out, text):
    tmp = out.with_name(out.name + ".tmp")
    try:
        tmp.write_text(text)
        os.replace(tmp, out)
    except BaseException:
        tmp.unlink(missing_ok=True)
        raise


def write(binary, root=None):
    rev, dirty = tree_state(root)
    rec = {"rev": rev, "dirty": dirty, "sha256": sha256_file(binary)}
    out = sidecar(binary)
    _atomic_write(out, json.dumps(rec) + "\n")
    return rec


def write_state(path, root=None):
    """Ninja's relink input: refresh only when HEAD/dirty (or snapshot provenance) changes."""
    out = Path(path)
    text = prov_text(*tree_state(root)) + "\n"
    if not out.exists() or out.read_text() != text:
        out.parent.mkdir(parents=True, exist_ok=True)
        _atomic_write(out, text)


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
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write", metavar="BINARY")
    mode.add_argument("--state", metavar="PATH", help="write a restat-friendly relink input")
    a = p.parse_args(argv)
    if a.state:
        write_state(a.state)
        return 0
    try:
        write(a.write)
    except OSError as e:
        print(f"build_rev: {e}", file=sys.stderr)
        sidecar(a.write).unlink(missing_ok=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
