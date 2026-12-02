#!/usr/bin/env python3
"""Read the integration branch; stdlib only so shell callers can use python3."""
import os
from pathlib import Path
import re
import sys

CONFIG = Path(__file__).resolve().parents[1] / "config/branches.yaml"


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


def main(argv=None):
    if (sys.argv[1:] if argv is None else argv) != ["integration"]:
        print("usage: python3 tools/branches.py integration", file=sys.stderr)
        return 2
    try:
        print(integration_branch())
    except (OSError, ValueError) as error:
        print(f"branches: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
