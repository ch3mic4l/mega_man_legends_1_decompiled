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
4. job.json records what was meant (`decide`, m7-mirrorpush1fix1): `"bundle": {"parents": [...], "kept": {branch: sha},
   "excluded": {branch: {"sha": ..., "reason": the hook's own words}}}`, every planned branch in exactly one of the two
   maps. The record is made BEFORE the job's key, so the same key is the same record and the same bundle commit;
5. the job fetches that one ref and checks it before anything is linted (`BUNDLE_HEADS`, the text the three job entries
   carry: each entry is staged as one file, so it cannot import this module): every planned branch is kept or excluded
   at its planned sha, the fetched commit is a bundle (the empty tree, the fixed identity) and its parents are exactly
   the record's. Anything else is `MJS GAP` and no lint verdict: a branch missing by mistake is an error, never a
   branch quietly left out. The branches are the kept ones; the excluded ones are returned to be printed.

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


def hook_verdict(source, shas, ref, target):
    """(accepted, the hook's reason) for SOURCE's pre-push hook on every commit of SHAS pushed as a new ref (so its layout
    rules judge each one as a pushed tip, which a push of the bundle commit alone would not). No hook: accepted, as git
    itself. A hook that cannot be started counts as a refusal. The reason of a refusal is the last line the hook printed
    (at most 200 characters), with its exit code; it is never empty."""
    hook = hook_file(source)
    if hook is None:
        return True, ""
    top = _git(["-C", str(source)], "rev-parse", "--show-toplevel")
    lines = "".join(f"{ref} {sha} {ref} {ZERO}\n" for sha in sorted(set(shas)))
    try:
        r = subprocess.run([str(hook), str(target), str(target)], cwd=top, input=lines, text=True,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except OSError as error:
        return False, f"pre-push hook could not be started ({type(error).__name__})"
    if r.returncode == 0:
        return True, ""
    said = [x.strip() for x in (r.stdout or "").splitlines() if x.strip()]
    return False, f"pre-push hook exit {r.returncode}" + (f": {said[-1][:200]}" if said else "")


def hook_check(source, shas, ref, target):
    """True when SOURCE's pre-push hook accepts every commit of SHAS pushed as a new ref (hook_verdict's first value)."""
    return hook_verdict(source, shas, ref, target)[0]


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


CHECK_REF = "refs/mjs/bundle"     # the ref name the hook is told before the job's own ref exists (the key comes after)


def decide(source, share, heads, required=(), must=None, also=None, stats=None, ref=CHECK_REF):
    """What a job's one ref is meant to hold, decided by the pre-push hook alone (no push, no lock, nothing written): the
    record job.json carries as `bundle` and the job checks its fetched commit against.
    HEADS {branch: sha} are the planned branches; one named in REQUIRED, and every commit of MUST {label: sha}, must be
    accepted (PublishError naming it otherwise); any other refused branch is excluded with the hook's reason. ALSO
    {label: sha} are parents the hook is not asked about here (a commit SOURCE may not hold yet: `push` checks them).
    -> {"parents": [the bundle's parents, sorted], "kept": {branch: sha}, "excluded": {branch: {"sha", "reason"}}}: every
    name of HEADS is in exactly one of the two maps. STATS (a dict) gets `hook_runs`."""
    stats = stats if stats is not None else {}
    stats["hook_runs"] = stats.get("hook_runs", 0)
    must, also = dict(must or {}), dict(also or {})
    target = Path(share) / "mml.git"
    checked = sorted({*must.values(), *heads.values()})
    reasons = {}

    def accepted(shas):
        stats["hook_runs"] += 1
        ok, reason = hook_verdict(source, shas, ref, target)
        if not ok and len(shas) == 1:
            reasons[shas[0]] = reason
        return ok, reason

    def refused_of(shas, reason):
        """The commits of SHAS (a set the hook refused as a whole, saying REASON) it refuses alone, by halving."""
        if len(shas) == 1:
            reasons.setdefault(shas[0], reason)
            return set(shas)
        half = len(shas) // 2
        out = set()
        for part in (shas[:half], shas[half:]):
            ok, why = accepted(part)
            if not ok:
                out |= refused_of(part, why)
        return out

    refused = set()
    if checked:
        ok, why = accepted(checked)
        if not ok:
            refused = refused_of(checked, why)
            if not refused:
                raise PublishError("the pre-push hook refuses the commits together and none alone")
    for label, sha in [*must.items(), *((name, heads[name]) for name in required if name in heads)]:
        if sha in refused:
            raise PublishError(f"the share refused {label} (pre-push hook)")
    kept = {name: sha for name, sha in sorted(heads.items()) if sha not in refused}
    excluded = {name: {"sha": sha, "reason": reasons[sha]} for name, sha in sorted(heads.items()) if sha in refused}
    parents = sorted({*must.values(), *kept.values(), *also.values()})
    if not parents:
        raise PublishError("no commit to publish")
    return {"parents": parents, "kept": kept, "excluded": excluded}


def push(source, share, ref, parents, lock, stats=None, late=None):
    """Make the mirror SHARE/mml.git hold, under the one ref REF, the bundle commit over PARENTS (a `decide` record's
    `parents`). LATE {label: sha} are parents `decide` did not show the hook (its ALSO): they are shown now, before
    anything is written, and a refused one raises PublishError naming its label. LOCK(share) is the submit lock's context
    manager (tools/mjs/run.py `submit_lock`), taken only when a push is needed. -> the bundle commit. STATS (a dict)
    gets `pushes`, `refs`, `lock_s` (seconds the lock was held) and adds to `hook_runs`."""
    stats = stats if stats is not None else {}
    stats.update(pushes=0, refs=0, lock_s=0.0, hook_runs=stats.get("hook_runs", 0))
    target = Path(share) / "mml.git"
    kept = sorted(set(parents))
    for label, sha in (late or {}).items():
        if sha not in kept:
            raise PublishError(f"{label} ({sha}) is not a parent of the planned bundle")
        stats["hook_runs"] += 1
        if not hook_verdict(source, [sha], ref, target)[0]:
            raise PublishError(f"the share refused {label} (pre-push hook)")
    bundle = bundle_commit(["-C", str(source)], kept)
    if mirror_holds(target, kept):
        point(target, ref, bundle, kept)
        stats["refs"] = 1
        return bundle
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
    return bundle


def publish(source, share, ref, must, optional, lock, stats=None):
    """`decide` then `push` in one call: MUST's commits ({label: sha}; a refused one raises PublishError naming its label)
    and those of OPTIONAL ({branch name: sha}) the pre-push hook accepts, under the one ref REF.
    -> (the bundle commit, [the optional names left out])."""
    stats = stats if stats is not None else {}
    stats.clear()
    record = decide(source, share, optional, must=must, stats=stats, ref=ref)
    return push(source, share, ref, record["parents"], lock, stats), sorted(record["excluded"])


# The job side, as text: each job entry is staged as ONE file and so carries its own copy (tests/test_mirrorpush.py checks
# that the three entries hold this text unchanged). bundle_heads(repo, job, mirror) checks job.json's record and the one
# fetched ref against each other and returns ({name: sha} of the kept branches, the excluded map); a mismatch stops the job.
BUNDLE_HEADS = '''
def bundle_heads(repo, job, mirror, env=None):
    """Fetch the job's one ref (a bundle commit, tools/mjs/mirrorpush.py) and check it against what JOB (job.json) says was
    meant, before anything is linted (m7-mirrorpush1fix1). -> ({name: sha} of the kept branches, {name: {"sha", "reason"}}
    of the branches the submitting host's pre-push hook refused, for the caller to print). Checked, each an MJS GAP that
    ends the job with no verdict: job.json holds the record (`ref`, `heads`, `bundle` with `parents`, `kept`, `excluded`);
    every planned branch of `heads` is kept at its planned sha or excluded at it with the hook's reason, and nothing else
    is; each kept sha is a planned parent; the fetched commit has the empty tree and the bundle's fixed identity; its
    parents are exactly the planned ones. A branch missing by mistake is thus an error, never a branch left out."""
    import subprocess

    def gap(why):
        raise SystemExit(f"bundle-heads: MJS GAP: {why}; no lint verdict")
    ref, heads, plan = job.get("ref"), job.get("heads"), job.get("bundle")
    if not (isinstance(ref, str) and isinstance(heads, dict) and isinstance(plan, dict)):
        gap("job.json holds no publication record (ref, heads, bundle)")
    kept, excluded, parents = plan.get("kept"), plan.get("excluded"), plan.get("parents")
    if not (isinstance(kept, dict) and isinstance(excluded, dict) and isinstance(parents, list) and parents):
        gap("job.json's bundle record lacks parents, kept or excluded")
    for name, sha in sorted(heads.items()):
        left = excluded.get(name)
        if name in kept and name in excluded:
            gap(f"planned branch {name} is both kept and excluded")
        if name in kept:
            if kept[name] != sha:
                gap(f"planned branch {name} is {sha}, the record kept {kept[name]}")
            if sha not in parents:
                gap(f"kept branch {name} {sha} is not a planned parent of the bundle")
        elif not (isinstance(left, dict) and left.get("sha") == sha and left.get("reason")):
            gap(f"planned branch {name} {sha} is neither kept nor excluded at that commit with the hook's reason")
    stray = sorted((set(kept) | set(excluded)) - set(heads))
    if stray:
        gap(f"the record names branches that were not planned: {', '.join(stray)}")
    git = ["git", "-C", str(repo), "-c", "safe.directory=*"]
    subprocess.run([*git, "fetch", "-q", "--no-tags", mirror, f"+{ref}:refs/mjs/bundle"], check=True,
                   stdin=subprocess.DEVNULL, env=env)
    empty = subprocess.run([*git, "hash-object", "-t", "tree", "--stdin"], check=True, capture_output=True, text=True,
                           input="", env=env).stdout.strip()
    shown = subprocess.run([*git, "show", "-s", "--date=raw", "--format=%T%n%an <%ae> %ad%n%cn <%ce> %cd%n%P",
                            "refs/mjs/bundle"], check=True, capture_output=True, text=True, stdin=subprocess.DEVNULL,
                           env=env).stdout.split("\\n")
    tree, author, committer, line = (shown + [""] * 4)[:4]
    who = "mjs-bundle <mjs-bundle@localhost> 1700000000 +0000"
    if tree != empty or author != who or committer != who:
        gap(f"{ref} is not a bundle commit (an ordinary commit: its tree is not empty or its identity is not the bundle's)")
    if not line.split() or sorted(line.split()) != sorted(set(parents)):
        gap(f"{ref} is not the planned bundle: its parents are not exactly the {len(set(parents))} planned commits")
    return {name: sha for name, sha in heads.items() if name in kept}, excluded
'''
