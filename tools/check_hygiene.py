#!/usr/bin/env python3
"""Keep game data, assembly and SDK files out of git (see docs/legal.md).

Usage:
  check_hygiene.py --staged     pre-commit: check the staged index
  check_hygiene.py --pre-push   pre-push: read "<lref> <lsha> <rref> <rsha>" lines on stdin
  check_hygiene.py --all        check every tracked file at HEAD

Uses only the standard library so it runs before the project venv exists.
"""
import argparse
import re
import subprocess
import sys
from pathlib import PurePosixPath

FORBIDDEN_DIRS = ("disks/", "extract/", "asm/", "assets/", "build/", "expected/", "bin/", ".venv/")
FORBIDDEN_EXTS = {
    ".chd", ".bin", ".cue", ".iso", ".img", ".exe", ".xa", ".str", ".tim", ".vab", ".sep",
    ".mcd", ".mcr", ".srm", ".gme", ".vmp", ".psv", ".sstate", ".state", ".dump", ".elf", ".o", ".a",
}
ASM_EXTS = {".s"}
ASM_ALLOWED_PREFIXES = ("tools/", "tests/")
BINARY_ALLOWED_EXTS = set()  # nothing yet; add deliberately, never for game-derived files
MAX_BYTES = 512 * 1024
# Hand-written logs that only ever grow; still text-checked below, just allowed past MAX_BYTES.
# docs/naming.md and docs/naming-log.md are split per unit since m7-namesplit1 (docs/naming/, docs/naming-log/): no exception, so a
# merge that brought the old 3.3 MB single file back is refused here
MAX_BYTES_BY_PATH = {"docs/claims.md": 2 * 1024 * 1024,
                     "docs/pc-playthrough.md": 2 * 1024 * 1024}
PSX_EXE_MAGIC = b"PS-X EXE\0"  # real headers are NUL-padded; plain text mentions are not
HEX_LITERAL = re.compile(rb"\b0x[0-9A-Fa-f]+\b")
MAX_HEX_LITERALS = 1024  # per C/H file, unless the file is marked DATA-OK
DATA_OK_MARKER = b"DATA-OK"
GITLINK_MODE = "160000"
ZERO_SHA = "0" * 40


def git(*args, stdin=None):
    return subprocess.run(["git", *args], input=stdin, capture_output=True, check=True).stdout


def parse_raw_z(out):
    """Parse `git diff --raw -z --no-abbrev` output into (mode, sha, path) for added/changed files."""
    entries = []
    fields = out.split(b"\0")
    i = 0
    while i < len(fields) and fields[i]:
        meta = fields[i].decode().lstrip(":").split()
        status = meta[4]
        if status[0] in "RC":  # renames/copies carry source and destination paths
            path = fields[i + 2].decode()
            i += 3
        else:
            path = fields[i + 1].decode()
            i += 2
        if status[0] in "ACMRT":
            entries.append((meta[1], meta[3], path))
    return entries


def staged_entries():
    return parse_raw_z(git("diff", "--cached", "--raw", "-z", "--no-abbrev", "--diff-filter=ACMRT"))


def head_entries():
    entries = []
    for rec in git("ls-tree", "-r", "-z", "HEAD").split(b"\0"):
        if rec:
            meta, path = rec.decode().split("\t", 1)
            mode, _type, sha = meta.split()
            entries.append((mode, sha, path))
    return entries


def push_entries(lines):
    entries = {}
    for line in lines:
        parts = line.split()
        if len(parts) != 4 or parts[1] == ZERO_SHA:
            continue  # malformed line or branch deletion
        _lref, lsha, _rref, rsha = parts
        if rsha == ZERO_SHA:
            revs = git("rev-list", lsha, "--not", "--remotes")
        else:
            revs = git("rev-list", f"{rsha}..{lsha}")
        for commit in revs.decode().split():
            out = git("diff-tree", "-r", "-m", "--root", "--no-commit-id", "--raw", "-z", "--no-abbrev", commit)
            for mode, sha, path in parse_raw_z(out):
                entries[(sha, path)] = (mode, sha, path)
    return list(entries.values())


def check_entry(mode, sha, path):
    problems = []
    if mode == GITLINK_MODE:
        return problems  # submodule pointer, no content here
    if PurePosixPath(path).parent == PurePosixPath("docs") and PurePosixPath(path).match("hard-m7-*.md"):
        problems.append(f"hard logs belong in docs/hard/; fix: git mv {path} docs/hard/")
    ext = PurePosixPath(path).suffix.lower()
    if path.startswith(FORBIDDEN_DIRS):
        problems.append("lives in a directory reserved for game data or generated files")
    if ext in FORBIDDEN_EXTS:
        problems.append(f"has a forbidden extension ({ext})")
    if ext in ASM_EXTS and not path.startswith(ASM_ALLOWED_PREFIXES):
        problems.append("is assembly outside tools/ or tests/ (game asm must stay generated)")
    size = int(git("cat-file", "-s", sha))
    limit = MAX_BYTES_BY_PATH.get(path, MAX_BYTES)
    if size > limit:
        problems.append(f"is too large ({size} bytes > {limit})")
        return problems
    data = git("cat-file", "blob", sha)
    if PSX_EXE_MAGIC in data:
        problems.append("contains a PlayStation executable header (PS-X EXE)")
    if b"\0" in data[:8192] and ext not in BINARY_ALLOWED_EXTS:
        problems.append("is a binary file")
    if ext in (".c", ".h") and DATA_OK_MARKER not in data:
        count = len(HEX_LITERAL.findall(data))
        if count > MAX_HEX_LITERALS:
            problems.append(f"has {count} hex literals (possible data dump); mark with DATA-OK if intended")
    return problems


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--staged", action="store_true")
    mode.add_argument("--pre-push", action="store_true")
    mode.add_argument("--all", action="store_true")
    args = ap.parse_args()

    if args.staged:
        entries = staged_entries()
    elif args.pre_push:
        entries = push_entries(sys.stdin.read().splitlines())
    else:
        entries = head_entries()

    failures = [(path, p) for mode_, sha, path in entries for p in check_entry(mode_, sha, path)]
    if failures:
        print("check_hygiene: refusing, these files look like game data or generated output:", file=sys.stderr)
        for path, problem in failures:
            print(f"  {path}: {problem}", file=sys.stderr)
        print("See docs/legal.md. If this is a false positive, fix the rule in tools/check_hygiene.py.",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
