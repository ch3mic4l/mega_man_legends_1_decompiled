"""The comparison tree for a lane range. Never substitute it for a history bound."""
from functools import lru_cache
import os
import subprocess
import sys

import gitrec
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


def _restore_paths(root, tree, base, paths):
    """Rewrite only affected directories. Keep raw Git names, modes and object IDs."""
    def entries(rev):
        if not rev:
            return {}
        data = subprocess.check_output(["git", "ls-tree", "-z", rev], cwd=root)
        return {os.fsencode(e.path): os.fsencode(f"{e.mode} {e.kind} {e.oid}\t{e.path}") for e in gitrec.tree_entries(data)}

    def subtree(row):
        if row.startswith(b"040000 tree "):
            return gitrec.tree_entries(row + b"\0")[0].oid

    merged, original = entries(tree), entries(base)
    groups = {}
    for path in paths:
        name, _, rest = path.partition(b"/")
        groups.setdefault(name, []).append(rest)
    for name, children in groups.items():
        old = original.get(name, b"")
        current = merged.pop(name, b"")
        # At a file/directory collision keep the entire BASE entry.
        if b"" in children or (old and not subtree(old)) or (current and not subtree(current)):
            if old:
                merged[name] = old
        else:
            child = _restore_paths(root, subtree(current), subtree(old), children)
            if child:
                merged[name] = b"040000 tree " + child.encode("ascii") + b"\t" + name
    if not merged and not base:
        return None
    return subprocess.check_output(["git", "mktree", "-z"], cwd=root,
                                   input=b"".join(row + b"\0" for row in merged.values())).decode().strip()


def comparison_base(root, base, tip, integration=None):
    """Replay integration onto BASE alone, excluding the lane's work on both sides
    of the merge. Diffing against the side alone would count older lane work.
    All earlier verified sides are already on this side's first-parent line.
    merge-tree writes only Git objects, leaving the index, refs and files alone.
    A conflict in this hypothetical merge must never silently drop a finding.
    """
    if base == tip:
        return base
    # Pin mutable refs (including HEAD) and the current repository before caching.
    ref = integration or os.environ.get("MML_RANGE_INTEGRATION") or integration_branch()
    revs = subprocess.run(["git", "rev-parse", "--revs-only", base, tip, ref],
                          cwd=root, text=True, capture_output=True, check=True).stdout.splitlines()
    if len(revs) != 3:
        return base
    return _comparison_tree(os.path.abspath(root), *revs) or base


@lru_cache(maxsize=128)
def _comparison_tree(root, base, tip, integration):
    side = integration_parent(root, base, tip, integration)
    if not side:
        return None
    result = subprocess.run(["git", "merge-tree", "--write-tree", "--name-only", "-z",
                             "--no-messages", base, side], cwd=root, capture_output=True)
    if result.returncode not in (0, 1):
        raise RuntimeError(f"cannot merge integration {side} into range base {base}: "
                           f"{result.stderr or result.stdout}")
    tree, *names = result.stdout.split(b"\0")
    if not result.returncode:
        return tree.decode("ascii")
    paths = [name for name in names if name]
    print("rangebase: merge conflicts, comparing against BASE for " +
          (", ".join(repr(os.fsdecode(p)) for p in paths) or "all paths"), file=sys.stderr)
    if not paths or not tree:
        return base
    return _restore_paths(root, tree.decode("ascii"), base, paths)


if __name__ == "__main__":
    print(comparison_base(".", *sys.argv[1:]))
