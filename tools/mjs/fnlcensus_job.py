#!/usr/bin/env python3
"""Snapshot live holds and run one git-only census job in MJS.

The host is a submitter only. Publish/stage/guard and terminal-state cleanup
come from reportlint_job; the job never invokes Servbot or an MJS client.
"""
import argparse
import hashlib
import inspect
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE), str(ROOT / "tools")]

from fnlcensus import DEFAULT_LANES  # noqa: E402
import gitrec  # noqa: E402
import mjs_priority  # noqa: E402
import reportlint_job as shared  # noqa: E402
from host import require_caller  # noqa: E402

STAGE_ROOT = Path.home() / ".cache/mml-tmp/censustool3"
MIRROR = "file:///mjs/repos/mml.git"
LIVE = {"queued", "ready", "running", "parked"}


def snapshot(tasks):
    """Keep only census inputs, never queue notes, commands or environment."""
    if not isinstance(tasks, list) or any(not isinstance(t, dict) for t in tasks):
        raise shared.Refused("Servbot snapshot must be a list of task objects")
    return [{k: t[k] for k in ("id", "state", "role", "brief", "lane", "run_lane", "worktree") if k in t}
            for t in tasks if t.get("state") in LIVE]


def worktree_branch(worktree):
    """The branch checked out in WORKTREE, or None (no worktree, a detached HEAD, or a folder that is gone)."""
    if not worktree:
        return None
    r = subprocess.run(["git", "-C", str(worktree), "branch", "--show-current"], capture_output=True, text=True,
                       stdin=subprocess.DEVNULL)
    return r.stdout.strip() or None if r.returncode == 0 else None


def plan(tree, rev="HEAD", tasks_file=None):
    tree = Path(tree).resolve()
    if tasks_file:
        source = Path(os.path.abspath(tasks_file))
        shared.guard([source])
        tasks = json.loads(source.read_text())
    else:
        tasks = json.loads(subprocess.check_output(["servbot", "ls", "--json"], text=True,
                                                   stdin=subprocess.DEVNULL, timeout=300))
    tasks = snapshot(tasks)
    inputs = sorted({Path(t["brief"]) for t in tasks if t.get("role") == "code" and t.get("brief")})
    # A missing live brief is a setup failure, never a silently lost hold.
    shared.guard(inputs)
    head = shared.git(tree, "rev-parse", "--verify", rev + "^{commit}")
    tool = shared.git(ROOT, "rev-parse", "HEAD")
    integration = shared.reportlint.integration_branch()
    wanted = {integration, *DEFAULT_LANES}
    wanted.update(t[k] for t in tasks for k in ("run_lane", "lane") if t.get(k))
    refs = shared.git(tree, "for-each-ref", "--format=%(refname:lstrip=2) %(objectname)", "refs/heads/")
    local = dict(line.split() for line in refs.splitlines())
    # A live task whose lane names no branch (a queue lane such as lane1) is the branch checked out in its
    # worktree (fnlcensus.resolve_lanes' fallback): plan that branch too, or its holds would be dropped.
    fallback = {}
    for i, t in enumerate(tasks):
        names = [t[k] for k in ("run_lane", "lane") if t.get(k)]
        if any(n in local for n in names):
            continue
        candidate = worktree_branch(t.get("worktree"))
        if candidate in local:
            fallback[i] = candidate
            wanted.add(candidate)
        else:
            for name in dict.fromkeys(names):
                print(f"fnlcensus-job: note: planned lane {name} has no local branch", file=sys.stderr)
    heads = {name: sha for name, sha in local.items() if name in wanted}
    if integration not in heads:
        raise shared.Refused(f"missing integration branch {integration}")
    for name in sorted(shared.published_heads(tree).keys() - wanted):
        print(f"fnlcensus-job: note: skipping worktree branch {name} outside the census lane list", file=sys.stderr)
    integration_tip = heads[integration]
    excluded = {}
    for name, sha in list(heads.items()):
        result = subprocess.run(["git", "merge-base", "--is-ancestor", sha, integration_tip],
                                cwd=tree, capture_output=True, text=True)
        try:
            merged = gitrec.ancestor(result.returncode, stderr=result.stderr)
        except gitrec.GitRecordError as e:
            raise shared.Refused(f"cannot determine whether lane {name} is merged: {e}") from e
        if merged:
            excluded[name] = heads.pop(name)
    for i, t in enumerate(tasks):
        if i in fallback:
            t["run_lane"] = fallback[i]
        t.pop("worktree", None)
    branch = shared.git(tree, "branch", "--show-current") or None
    job = {"tree": str(tree), "head": head, "linter": tool, "branch": branch, "publish": shared.PUBLISH_FORMAT,
           "heads": {**heads, integration: integration_tip},
           "integration_tip": integration_tip, "excluded": excluded,
           "tasks": tasks, "files": [str(p)[1:] for p in inputs],
           "input_hashes": {str(p)[1:]: hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs}}
    # Before the key (m7-mirrorpush1fix1): the publication record. A census needs every planned lane at its exact tip, so
    # each one is required: a lane the pre-push hook refuses is refused here, by name, and nothing is submitted.
    shared.settle(job, required=sorted(job["heads"]))
    digest = hashlib.sha256(json.dumps(job, sort_keys=True).encode())
    for p in inputs:
        digest.update(p.read_bytes())
    key = digest.hexdigest()[:20]
    job["ref"] = "refs/mjs/fnlcensus-" + key
    return job, inputs, key


def stage(job, inputs, key):
    # Reuse the text staging implementation; replace its entry only for a fresh
    # folder, never an input folder a queued submission may still be reading.
    shared.STAGE_ROOT = STAGE_ROOT
    folder, fresh = shared.stage(job, inputs, key)
    if fresh:
        marker = folder / "job.json"
        marker.unlink()  # complete only after our own entry has been installed
        try:
            for rel, digest in job["input_hashes"].items():
                p = folder / "files" / rel
                shared.guard([p])
                if hashlib.sha256(p.read_bytes()).hexdigest() != digest:
                    raise shared.Refused(f"input changed while staging: {rel}")
            bootstrap = "import json, shutil, subprocess, sys\nfrom pathlib import Path\n"
            bootstrap += f"MIRROR = {MIRROR!r}\n\n" + inspect.getsource(entry)
            bootstrap += "\nsys.exit(entry(sys.argv[1]))\n"
            (folder / "entry.py").write_text(bootstrap)
            marker.write_text(json.dumps(job, indent=1, sort_keys=True) + "\n")
        except BaseException:
            shutil.rmtree(folder.parent, ignore_errors=True)
            raise
    return folder, fresh


def publish(job):
    """One ref, at most one push (shared.publish_bundle, tools/mjs/mirrorpush.py). A report lint tolerates a refused side
    branch; a census needs all of them at their exact planned tips: fail rather than undercount. The bundle's parents are
    the shas of the plan, so a branch that moves during publication no longer changes what the job reads."""
    import run as mjsrun  # tools/mjs/run.py
    left_out = shared.publish_bundle(job)
    if left_out:
        raise shared.Refused(f"lane {left_out[0]} was refused during publication; nothing submitted")
    return mjsrun.image_tag()


def submit(folder, key, image):
    command = f'exec /opt/venv/bin/python "$MJS_INPUTS/{folder.name}/entry.py" "$MJS_INPUTS/{folder.name}"'
    args = ["mjs", "run", "-d", "-c", "1", "-m", "2G", "-t", "30m", "--priority", str(mjs_priority.DEFAULT), "--image", image,
            "-n", "mml-fnlcensus", "--key", "mml-fnlcensus-" + key, "--input", str(folder),
            "--", "bash", "-o", "pipefail", "-ec", command]
    shared.filenames.check_inputs(args)
    out = subprocess.run(args, capture_output=True, text=True)
    if out.returncode or not out.stdout.split():
        raise shared.Refused("mjs run failed: " + (out.stderr or out.stdout).strip())
    return out.stdout.split()[-1]


def entry(folder):
    """Inside the image: only git, staged text and the committed census tool."""
    folder = Path(folder).resolve()
    job = json.loads((folder / "job.json").read_text())
    tree = folder / "repo"
    if tree.exists():
        shutil.rmtree(tree)  # owned job output; retries must work too
    subprocess.run(["git", "init", "-q", str(tree)], check=True)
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
                               env=env).stdout.split("\n")
        tree, author, committer, line = (shown + [""] * 4)[:4]
        who = "mjs-bundle <mjs-bundle@localhost> 1700000000 +0000"
        if tree != empty or author != who or committer != who:
            gap(f"{ref} is not a bundle commit (an ordinary commit: its tree is not empty or its identity is not the bundle's)")
        if not line.split() or sorted(line.split()) != sorted(set(parents)):
            gap(f"{ref} is not the planned bundle: its parents are not exactly the {len(set(parents))} planned commits")
        return {name: sha for name, sha in heads.items() if name in kept}, excluded

    # One ref holds everything (m7-mirrorpush1), checked against job.json's record first (m7-mirrorpush1fix1); every
    # planned lane must be kept (plan refused the submit otherwise): a census with a lane left out is no census.
    have, left = bundle_heads(tree, job, MIRROR)
    if have != job["heads"] or left:
        raise SystemExit(f"fnlcensus-job: MJS GAP: the bundle lacks {sorted(set(job['heads']) - set(have))}; no census")
    for name, sha in have.items():
        subprocess.run(["git", "-C", str(tree), "update-ref", f"refs/mjs/census/heads/{name}", sha], check=True)
    subprocess.run(["git", "-C", str(tree), "checkout", "-q", "--detach", job["linter"]], check=True)
    tasks = job["tasks"]
    for t in tasks:
        if t.get("brief") and t.get("role") == "code":
            t["brief"] = str(folder / "files" / Path(t["brief"]).relative_to("/"))
    task_path = folder / "tasks.json"
    task_path.write_text(json.dumps(tasks))
    # Merged lane objects are reachable from the pinned integration tip. Read
    # their claims/promotions/effort without publishing their refused lane refs.
    lanes = ",".join([f"{name}=refs/mjs/census/heads/{name}" for name in job["heads"]]
                     + [f"{name}={sha}" for name, sha in job.get("excluded", {}).items()
                        if name not in job["heads"]])
    args = [sys.executable, str(tree / "tools/fnlcensus.py"), job["head"], "--md", "--holds", "--why",
            "--tasks", str(task_path), "--lanes", lanes]
    print(f"fnlcensus-job: revision={job['head']} tool={job['linter']}", flush=True)
    for name, sha in job.get("excluded", {}).items():
        print(f"fnlcensus-job: lane {name} {sha} excluded: merged into integration branch ({job['integration_tip']}); pinned holds retained", flush=True)
    print("fnlcensus-job: begin", flush=True)
    result = subprocess.run(args, cwd=tree, stdin=subprocess.DEVNULL)
    print(f"fnlcensus-job: exit={result.returncode}", flush=True)
    return result.returncode


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("rev", nargs="?", default="HEAD")
    ap.add_argument("--tree", default=str(ROOT))
    ap.add_argument("--tasks", help="guarded .team/*.txt saved Servbot snapshot")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--entry", help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    if a.entry:
        return entry(a.entry)
    folder = None
    submitting = False
    try:
        require_caller("tools/mjs/fnlcensus_job.py")
        job, inputs, key = plan(a.tree, a.rev, a.tasks)
        if a.dry_run:
            print(json.dumps(job, indent=2, sort_keys=True))
            return 0
        STAGE_ROOT.mkdir(parents=True, exist_ok=True)
        shared.STAGE_ROOT = STAGE_ROOT
        shared.sweep()
        folder, fresh = stage(job, inputs, key)
        image = publish(job)
        submitting = True
        job_id = submit(folder, key, image)
        (folder.parent / "job-id").write_text(job_id + "\n")
        print(f"fnlcensus-job: MJS job {job_id} key=mml-fnlcensus-{key} staged={folder}", flush=True)
        # Retain until a confirmed end. The next submission's shared sweep
        # cleans it; the caller parks on its one mjswake waiter.
        return 0
    except (shared.Refused, OSError, ValueError, subprocess.SubprocessError) as error:
        if folder is not None and fresh and not submitting:
            shutil.rmtree(folder.parent, ignore_errors=True)
        # A failed submission might already exist in MJS; keep its inputs.
        print(f"fnlcensus-job: MJS GAP: {error}; inputs retained if submission was attempted", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
