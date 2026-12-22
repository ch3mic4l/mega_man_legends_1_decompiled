"""One push and one ref for a set of commits a lint job needs from the job mirror (m7-mirrorpush1; docs/mjs.md, "Report
lint in MJS", "One push, one ref").

Before, reportlint_job / namepreflight_job / fnlcensus_job pushed one ref per worktree branch under the shared submit lock
(about 70 pushes, 97 s for a 10-branch tree on 2026-12-21 with /mjs on NFS over Wi-Fi). Now:

1. the pre-push hook's own check runs locally, outside the lock, on every commit as a new ref (`hook_check`: the tree's real
   hook file, found as git finds it, with the stdin lines git would give it). All at once first; only when that refuses,
   runs on halves of the set name the refused ones (about 2 x log2(n) runs per refused commit, not n). A refused REQUIRED commit is a PublishError; a refused optional one is left out
   and returned by name (the caller prints its note). No push is needed to find it;
2. a synthetic commit (`bundle_commit`: the empty tree, the kept commits as parents, a fixed identity and date, so the same
   set is the same commit) stands for the whole set;
3. when the mirror already holds every kept commit with all its objects (`mirror_holds`, read-only, no lock) the bundle commit
   is written straight into the mirror and the job's ref pointed at it: no push, no lock. Otherwise the lock is taken, the
   test repeated inside it (another submitter may have pushed meanwhile) and ONE `git push` of the bundle commit to the job's
   ref is made (the git pre-push hook runs on it as on any push);
4. the job fetches that one ref and makes its branches from job.json's name-to-sha map, keeping exactly the names whose
   commit is a parent of the bundle (`BUNDLE_HEADS`, the text the three job entries carry: each entry is staged as one file,
   so it cannot import this module).

Closed lists (contract rows (b), (c), (f)):
- hook file states: absent or not executable (git runs no hook: nothing refuses), present and exit 0 (accepted), present and
  any other exit or not startable (refused);
- mirror states: no mirror (made under the lock, then pushed), holds every commit (no push), lacks one (one push);
- every git child is checked: a failed one raises PublishError or CalledProcessError, never a quiet pass.
"""
import os
from pathlib import Path
import subprocess
import time

ZERO = "0" * 40
# A fixed identity and date: the same parents give the same commit, so a repeated submit is a no-op in the mirror.
IDENT = {"GIT_AUTHOR_NAME": "mjs-bundle", "GIT_AUTHOR_EMAIL": "mjs-bundle@localhost", "GIT_AUTHOR_DATE": "1700000000 +0000",
         "GIT_COMMITTER_NAME": "mjs-bundle", "GIT_COMMITTER_EMAIL": "mjs-bundle@localhost",
         "GIT_COMMITTER_DATE": "1700000000 +0000"}
MESSAGE = "mjs bundle (tools/mjs/mirrorpush.py): the parents are the commits one job needs\n"


class PublishError(Exception):
    pass


def _git(where, *args, env=None, stdin=None):
    """stdout of `git WHERE... ARGS`; a non-zero exit raises CalledProcessError (never ignored)."""
    return subprocess.run(["git", *where, *map(str, args)], check=True, capture_output=True, text=True, input=stdin,
                          stdin=None if stdin is not None else subprocess.DEVNULL,
                          env={**os.environ, **env} if env else None).stdout.strip()


def bundle_commit(where, shas):
    """The synthetic commit over SHAS (full commit ids) written into the repository WHERE names (`["-C", tree]` or
    `["--git-dir", mirror]`): the empty tree, the sorted distinct SHAS as parents, IDENT. -> its id."""
    parents = sorted(set(shas))
    if not parents:
        raise PublishError("no commit to publish")
    tree = _git(where, "hash-object", "-t", "tree", "-w", "--stdin", stdin="")
    return _git(where, "commit-tree", tree, *(a for p in parents for a in ("-p", p)), "-m", MESSAGE, env=IDENT)


def hook_file(source):
    """The pre-push hook git would run for a push from SOURCE (core.hooksPath honoured), or None when git would run none."""
    path = Path(_git(["-C", str(source)], "rev-parse", "--path-format=absolute", "--git-path", "hooks/pre-push"))
    return path if path.is_file() and os.access(path, os.X_OK) else None


def hook_check(source, shas, ref, target):
    """True when SOURCE's pre-push hook accepts every commit of SHAS pushed as a new ref (so its layout rules judge each
    one as a pushed tip, which a push of the bundle commit alone would not). No hook: True, as git itself. A hook that
    cannot be started counts as a refusal."""
    hook = hook_file(source)
    if hook is None:
        return True
    top = _git(["-C", str(source)], "rev-parse", "--show-toplevel")
    lines = "".join(f"{ref} {sha} {ref} {ZERO}\n" for sha in sorted(set(shas)))
    try:
        return subprocess.run([str(hook), str(target), str(target)], cwd=top, input=lines, text=True,
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    except OSError:
        return False


def mirror_holds(target, shas):
    """True when the mirror TARGET holds every commit of SHAS with its trees, blobs and ancestors (read-only; no lock)."""
    if not Path(target).exists():
        return False
    return subprocess.run(["git", "--git-dir", str(target), "rev-list", "--objects", "--quiet", *sorted(set(shas)), "--"],
                          stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0


def bring(source, sha, other):
    """Make SOURCE's object store hold SHA, a commit of the repository OTHER (the linter's own checkout when it is not a
    worktree of SOURCE's repository). Objects only: no ref is written."""
    if subprocess.run(["git", "-C", str(source), "cat-file", "-e", sha + "^{commit}"], stdin=subprocess.DEVNULL,
                      stderr=subprocess.DEVNULL).returncode == 0:
        return
    r = subprocess.run(["git", "-C", str(source), "fetch", "-q", "--no-tags", "--no-write-fetch-head", str(other), sha],
                       stdin=subprocess.DEVNULL, capture_output=True, text=True)
    if r.returncode:
        raise PublishError(f"cannot bring {sha} from {other} into {source}: {(r.stderr or '').strip()[:200]}")


def point(target, ref, bundle, kept):
    """Without a push: write the bundle commit into the mirror TARGET (every parent is there) and point REF at it."""
    where = ["--git-dir", str(target)]
    made = bundle_commit(where, kept)
    if made != bundle:
        raise PublishError(f"the mirror made bundle {made}, the tree {bundle}")
    _git(where, "update-ref", ref, bundle)


def publish(source, share, ref, must, optional, lock, stats=None):
    """Make the mirror SHARE/mml.git hold, under the one ref REF, a bundle commit whose parents are MUST's commits
    ({label: sha}; a refused one raises PublishError naming its label) and those of OPTIONAL ({branch name: sha}) the
    pre-push hook accepts. LOCK(share) is the submit lock's context manager (tools/mjs/run.py `submit_lock`), taken only
    when a push is needed. -> (the bundle commit, [the optional names left out]). STATS (a dict) gets `pushes`, `refs`,
    `lock_s` (seconds the lock was held) and `hook_runs`."""
    stats = stats if stats is not None else {}
    stats.update(pushes=0, refs=0, lock_s=0.0, hook_runs=0)
    target = Path(share) / "mml.git"
    everything = [*must.values(), *optional.values()]

    def accepted(shas):
        stats["hook_runs"] += 1
        return hook_check(source, shas, ref, target)

    def refused_of(shas):
        """The commits of SHAS (a set the hook refused as a whole) it refuses alone, by halving: still no push."""
        if len(shas) == 1:
            return set(shas)
        half = len(shas) // 2
        return set().union(*(refused_of(part) for part in (shas[:half], shas[half:]) if not accepted(part)))

    refused = set()
    distinct = sorted(set(everything))
    if not accepted(distinct):
        refused = refused_of(distinct)
        if not refused:
            raise PublishError("the pre-push hook refuses the commits together and none alone")
    for label, sha in must.items():
        if sha in refused:
            raise PublishError(f"the share refused {label} (pre-push hook)")
    left_out = sorted(name for name, sha in optional.items() if sha in refused)
    kept = sorted({sha for sha in everything if sha not in refused})
    bundle = bundle_commit(["-C", str(source)], kept)
    if mirror_holds(target, kept):
        point(target, ref, bundle, kept)
        stats["refs"] = 1
        return bundle, left_out
    Path(share).mkdir(parents=True, exist_ok=True)
    with lock(Path(share)):
        began = time.monotonic()
        try:
            if not target.exists():
                _git([], "init", "--bare", "-q", str(target))
            if mirror_holds(target, kept):          # another submitter pushed them while this one waited
                point(target, ref, bundle, kept)
            else:
                stats["pushes"] += 1
                r = subprocess.run(["git", "-C", str(source), "push", "-q", str(target), f"{bundle}:{ref}"],
                                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
                if r.returncode:
                    raise PublishError(f"the share refused the bundle of {len(kept)} commits (git push exit "
                                       f"{r.returncode}: {(r.stderr or '').strip()[-200:]})")
        finally:
            stats["lock_s"] = round(time.monotonic() - began, 3)
    stats["refs"] = 1
    return bundle, left_out


# The job side, as text: each job entry is staged as ONE file and so carries its own copy (tests/test_mirrorpush.py checks
# that the three entries hold this text unchanged). bundle_heads(repo, ref, heads, mirror) fetches the one ref and returns
# {name: sha} for the names of HEADS whose commit is a parent of the bundle: exactly the branches that were published.
BUNDLE_HEADS = '''
def bundle_heads(repo, ref, heads, mirror, env=None):
    """Fetch the job's one ref (a bundle commit, tools/mjs/mirrorpush.py) and return {name: sha} for the names of HEADS whose
    commit is one of its parents: the branches the submitting host published (a refused one is not a parent)."""
    import subprocess
    git = ["git", "-C", str(repo), "-c", "safe.directory=*"]
    subprocess.run([*git, "fetch", "-q", "--no-tags", mirror, f"+{ref}:refs/mjs/bundle"], check=True,
                   stdin=subprocess.DEVNULL, env=env)
    line = subprocess.run([*git, "rev-list", "--parents", "-n", "1", "refs/mjs/bundle"], check=True, capture_output=True,
                          text=True, stdin=subprocess.DEVNULL, env=env).stdout.split()
    if len(line) < 2:
        raise SystemExit(f"bundle-heads: {ref} is not a bundle commit (no parents)")
    parents = set(line[1:])
    return {name: sha for name, sha in heads.items() if sha in parents}
'''
