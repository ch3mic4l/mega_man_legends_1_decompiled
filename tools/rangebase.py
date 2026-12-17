"""The comparison tree for a lane range. Never substitute it for a history bound."""
import os
import subprocess
import sys

from branches import integration_branch


def integration_parent(root, base, tip, integration=None):
    """Newest integration parent imported along the lane, regardless of merge subject.

    The gate passes that immutable parent to detached jobs without branch refs.
    Without an integration history we keep the full diff, never guess from a subject.
    """
    if base == tip:
        return None

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=root, text=True).splitlines()

    merges = git("log", "--first-parent", "--merges", "--format=%P", f"{base}..{tip}")
    sides = [parents[1] for row in merges if len(parents := row.split()) == 2]
    if not sides:
        return None
    ref = integration or os.environ.get("MML_RANGE_INTEGRATION") or integration_branch()
    if subprocess.run(["git", "rev-parse", "--verify", "--quiet", f"{ref}^{{commit}}"],
                      cwd=root, stdout=subprocess.DEVNULL).returncode:
        return None
    history = set(git("rev-list", "--first-parent", ref))
    return next((side for side in sides if side in history), None)


def comparison_base(root, base, tip, integration=None):
    """Replay integration onto BASE alone, excluding the lane's work on both sides
    of the merge. Diffing against the side alone would count older lane work.
    All earlier verified sides are already on this side's first-parent line.
    merge-tree writes only Git objects, leaving the index, refs and files alone.
    A conflict in this hypothetical merge must never silently drop a finding.
    """
    side = integration_parent(root, base, tip, integration)
    if not side:
        return base
    result = subprocess.run(["git", "merge-tree", "--write-tree", "--name-only", base, side],
                            cwd=root, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(f"cannot merge integration {side} into range base {base}: "
                           f"{result.stderr or result.stdout}")
    return result.stdout.strip()


if __name__ == "__main__":
    print(comparison_base(".", *sys.argv[1:]))
