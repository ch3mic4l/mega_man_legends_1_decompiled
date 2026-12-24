#!/usr/bin/env python3
"""Run COMMAND with {tree} selected by REPORT's first line, or LANE_TREE for legacy reports."""
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
HEADER = re.compile(r"Worktree: (.+), branch (\S+), tip ([0-9a-f]{40})\.?")
# Underscores can be Markdown emphasis even though they are word characters.
# Also catch list numbers (1. / 1)), tags ([tag] / (tag) / <tag>), slash labels (Worktree/branch:),
# and bare Worktree lines without a colon on any line.
HEADER_LIKE = re.compile(
    r"[\W_]*(?:(?:\d+[.)]|\[[^\]]+\]|\([^)]+\)|<[^>]+>|[a-z0-9_-]+:)[\W_]*)?worktree(?:/[a-z0-9_-]+)?(?=\W|_|$)",
    re.I,
)
# Servbot validates {word} itself. A hyphen keeps this token for us.
TOKENS = ("{tree}", "{report-tree}")


def git(root, *args):
    result = subprocess.run(["git", "-C", root, *args], capture_output=True, timeout=15, check=True)
    return os.fsdecode(result.stdout)


def parse_header(lines):
    """Return the declared identity, or None only for a legacy report."""
    if not lines or not lines[0].strip():
        raise ValueError("line 1: empty report or first line")
    identity = None
    for number, line in enumerate(lines, 1):
        if not HEADER_LIKE.match(line):
            continue
        if number != 1:
            raise ValueError(f"line {number}: misplaced or duplicate Worktree line ({line.strip()!r})")
        match = HEADER.fullmatch(line.strip())
        if not match:
            raise ValueError(f"line 1: expected Worktree: PATH, branch NAME, tip FULL_SHA (got {line.strip()!r})")
        identity = match.groups()
    return identity


def select(report, lane):
    identity = parse_header(Path(report).read_text(encoding="utf-8-sig").splitlines())
    if identity is None:
        if not Path(lane).is_dir():
            raise ValueError(f"missing lane tree {lane}")
        return lane, "no Worktree line"
    name, branch, tip = identity
    tree = Path(name).expanduser()
    if not tree.is_absolute() or tree.resolve(strict=True) != tree:
        raise ValueError(f"{tree} is not a canonical absolute path")

    # NUL framing keeps spaces, quotes and newlines in unrelated paths intact.
    listing = git(ROOT, "worktree", "list", "--porcelain", "-z")
    if not listing.endswith("\0\0"):
        raise ValueError("incomplete git worktree list")
    rows = [row.split("\0") for row in listing[:-2].split("\0\0")]
    matches = [row for row in rows if row[0] == f"worktree {tree}"]
    if len(matches) != 1:
        raise ValueError(f"{tree} is not uniquely registered under {ROOT}")
    _, *fields = matches[0]
    if fields and (fields[-1] == "locked" or fields[-1].startswith("locked ")):
        fields.pop()
    if fields != [f"HEAD {tip}", f"branch refs/heads/{branch}"]:
        raise ValueError(f"{tree} expected {branch} at {tip}, git reports {fields!r}")
    # A stale registration can still name a directory now occupied by a different clone.
    actual = git(tree, "rev-parse", "--show-toplevel", "--path-format=absolute", "--git-common-dir", "HEAD")
    if actual != f"{tree}\n{ROOT / '.git'}\n{tip}\n":
        raise ValueError(f"{tree} checkout or HEAD disagrees with registration")
    return str(tree), f"registered {branch} at {tip}"


def main(args):
    if len(args) < 4 or args[2] != "--" or not args[3]:
        sys.exit("usage: report_tree.py REPORT LANE_TREE -- COMMAND ...")
    try:
        tree, why = select(*args[:2])
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
        sys.exit(f"report_tree: {args[0]}: {exc}")
    print(f"report_tree: {tree} ({why})", file=sys.stderr, flush=True)
    command = [tree if word in TOKENS else word for word in args[3:]]
    try:
        os.execvp(command[0], command)
    except OSError as exc:
        print(f"report_tree: {command[0]}: {exc}", file=sys.stderr)
        return 127 if isinstance(exc, FileNotFoundError) else 126


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
