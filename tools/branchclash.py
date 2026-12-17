#!/usr/bin/env python3
"""Does this branch's work merge cleanly with master and every other open lane branch? (the section-level skip rule)

    .venv/bin/python tools/branchclash.py [--master REF] [--base SHA] [--branches b1,b2,...] [--repo DIR]

The skip rule (user 2026-11-11, `docs/lane-rules.md`, "Skip rule") lets a lane edit a file that another open branch or master
also changed, as long as the edits merge without a conflict. After committing a function, run this: for master and every other
open branch it runs `git merge-tree --write-tree --name-only <branch> HEAD` (no working tree is touched) and lists the
conflicting files. A conflict in a game-code file (`src/`, `include/`, not the functest registry) that `BASE..HEAD` changed fails
the check; the lane then reverts its own commit for that function (`git revert`, never reset) and skips it. Other conflicts (docs,
registries, config lists) are listed as "not counted": the orchestrator resolves them at merge time, keeping both sides.

`--base` defaults to the merge base of HEAD and master. `--branches` defaults to the open lane branches below, minus the current
branch. In a detached job clone use `--master SHA` for the integration commit. To include
other lanes without named refs, pass `--branches MASTER_SHA,LANE_SHA,...` with commits present
in the clone. A branch that does not exist is reported and ignored. Exit 0: no conflict in a file the range changed; 1: at least one;
2: usage or git error. Last line `branchclash: OK|CONFLICT ...`.
"""
from branches import integration_branch
import argparse
import subprocess
import sys

# Stable coder branches only. Temporary tip, batch and scratch worktrees are not additional lanes.
OPEN_BRANCHES = ["decomp", "farmhits", "lane3", "lane4", "swfix", "lane6", "lane7", "lane8", "lane9"]
# Only game code counts: a conflict there means two lanes rewrote the same function. Shared lists (docs, the functest registry,
# config/compilers.yaml) conflict on nearly every merge and the orchestrator resolves them at merge time, keeping both sides.
COUNTED_PREFIXES = ("src/", "include/")
NEVER_COUNTS = {"src/pc/functest/functest.h", "src/pc/functest/main.c"}


def counts(path):
    return path.startswith(COUNTED_PREFIXES) and path not in NEVER_COUNTS


def git(repo, *args, check=True):
    r = subprocess.run(["git", "-C", repo, *args], capture_output=True, text=True)
    if check and r.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r


def conflicts(repo, branch):
    """Files that conflict when `branch` and HEAD merge (empty list: clean)."""
    r = git(repo, "merge-tree", "--write-tree", "--name-only", branch, "HEAD", check=False)
    if r.returncode == 0:
        return []
    if r.returncode != 1:
        raise RuntimeError(f"git merge-tree {branch} HEAD: {r.stderr.strip()}")
    # Output: tree id, the conflicted file names, a blank line, then informational messages.
    lines = r.stdout.splitlines()[1:]
    files = []
    for line in lines:
        if not line.strip():
            break
        files.append(line.strip())
    return files


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--base")
    ap.add_argument("--master", help="integration ref or commit (default: configured integration branch)")
    ap.add_argument("--branches")
    ap.add_argument("--repo", default=".")
    a = ap.parse_args(argv)
    try:
        own = git(a.repo, "branch", "--show-current").stdout.strip()
        master = a.master or integration_branch()
        if a.master:
            git(a.repo, "rev-parse", "--verify", f"{master}^{{commit}}")
        base = a.base or git(a.repo, "merge-base", "HEAD", master).stdout.strip()
        from rangebase import comparison_base
        diff_base = comparison_base(a.repo, base, "HEAD", master)
        changed = set(git(a.repo, "diff", "--name-only", diff_base, "HEAD").stdout.split())
        branches = a.branches.split(",") if a.branches else [b for b in [master, *OPEN_BRANCHES] if b != own]
        bad = []
        for b in branches:
            if git(a.repo, "rev-parse", "--verify", "--quiet", f"{b}^{{commit}}", check=False).returncode != 0:
                print(f"branchclash: {b}: no such branch, ignored")
                continue
            files = conflicts(a.repo, b)
            mine = sorted(f for f in files if f in changed and counts(f))
            other = sorted(f for f in files if f not in mine)
            print(f"branchclash: {b}: " + (", ".join(mine) if mine else "clean")
                  + (f" (not counted: {', '.join(other)})" if other else ""))
            bad += [(b, f) for f in mine]
    except RuntimeError as e:
        print(f"branchclash: error: {e}")
        return 2
    if bad:
        print("branchclash: CONFLICT " + "; ".join(f"{f} with {b}" for b, f in bad))
        return 1
    print(f"branchclash: OK ({len(changed)} file(s) in {base[:9]}..HEAD)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
