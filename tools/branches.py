#!/usr/bin/env python3
"""Read the integration branch; stdlib only so shell callers can use python3.

Also keeps Servbot's literal git.base in config/servbot.yaml equal to it (servbot-check, servbot-sync; m7-cutprep1).
"""
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "config/branches.yaml"
SERVBOT = ROOT / "config/servbot.yaml"
SERVBOT_OVERLAY = ROOT / "config/local/servbot.local.yaml"
# The `base:` scalar of the top-level `git:` block (two-space indent, the block ends at the next top-level key).
GIT_BLOCK = re.compile(r"^git:[ \t]*(?:#.*)?\n((?:(?:[ \t]+.*|[ \t]*#.*|[ \t]*)\n)*)", re.M)
BASE_LINE = re.compile(r"^(  base:[ \t]*)([^#\s]*)([ \t]*(?:#.*)?)$", re.M)


def integration_branch():
    """The configured branch, overridden by MML_INTEGRATION_BRANCH for tests.

    branches.yaml uses plain, unquoted scalar values. Missing or malformed
    configuration fails closed rather than silently selecting another branch.
    release_1_0_tag is unused metadata.
    """
    branch = os.environ.get("MML_INTEGRATION_BRANCH")
    if branch is None:
        values = re.findall(r"^integration:[ \t]*([^#\n]*?)[ \t]*(?:#.*)?$", CONFIG.read_text(), re.M)
        if len(values) != 1:
            raise ValueError(f"{CONFIG}: expected exactly one integration scalar")
        branch = values[0].strip()
    # A conservative subset of git check-ref-format --branch, with no shell
    # metacharacters. The value is also used in revision expressions and regexes.
    if (not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_./-]*", branch)
            or any(x in branch for x in ("..", "//", "/.", ".lock/"))
            or branch.endswith(("/", ".", ".lock"))):
        raise ValueError(f"invalid integration branch: {branch!r}")
    return branch


def servbot_base(text):
    """(value, span of the value) of `git.base` in Servbot's queue config text; ValueError unless exactly one."""
    block = GIT_BLOCK.search(text)
    if not block:
        raise ValueError("no top-level git: block")
    hits = list(BASE_LINE.finditer(block.group(1)))
    if len(hits) != 1:
        raise ValueError(f"expected exactly one git.base line, found {len(hits)}")
    start = block.start(1) + hits[0].start(2)
    return hits[0].group(2), (start, start + len(hits[0].group(2)))


def servbot_check(servbot=SERVBOT, overlay=SERVBOT_OVERLAY):
    """Problems (list of text) between config/branches.yaml and Servbot's literal git.base (m7-cutprep1).

    Servbot reads git.base as a literal (its lanegit.base_ref); it cannot run tools/branches.py. So branches.yaml stays the
    one setting and `servbot-sync` writes its value into config/servbot.yaml; this check fails when the two differ, or when
    the untracked overlay (config/local/servbot.local.yaml) sets a git block of its own, which would override both.
    """
    want = integration_branch()
    problems = []
    try:
        have, _ = servbot_base(Path(servbot).read_text())
    except (OSError, ValueError) as error:
        return [f"{servbot}: {error}"]
    if have != want:
        problems.append(f"{servbot}: git.base is {have!r}, config/branches.yaml integration is {want!r} "
                        "(run python3 tools/branches.py servbot-sync)")
    overlay = Path(overlay)
    if overlay.exists() and re.search(r"^git:", overlay.read_text(), re.M):
        problems.append(f"{overlay}: sets a git: block, which overrides git.base; remove it")
    return problems


def servbot_sync(servbot=SERVBOT):
    """Write branches.yaml's integration into config/servbot.yaml's git.base (comments kept). True when it changed."""
    want = integration_branch()
    path = Path(servbot)
    text = path.read_text()
    have, (a, b) = servbot_base(text)
    if have == want:
        return False
    path.write_text(text[:a] + want + text[b:])
    return True


USAGE = "usage: python3 tools/branches.py integration | servbot-check | servbot-sync"


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    if args not in (["integration"], ["servbot-check"], ["servbot-sync"]):
        print(USAGE, file=sys.stderr)
        return 2
    try:
        if args == ["integration"]:
            print(integration_branch())
        elif args == ["servbot-check"]:
            problems = servbot_check()
            for p in problems:
                print(f"branches: {p}", file=sys.stderr)
            if problems:
                return 1
            print(f"branches: servbot git.base = integration = {integration_branch()}")
        else:
            changed = servbot_sync()
            print(f"branches: servbot git.base {'set to' if changed else 'already'} {integration_branch()}")
    except (OSError, ValueError) as error:
        print(f"branches: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
