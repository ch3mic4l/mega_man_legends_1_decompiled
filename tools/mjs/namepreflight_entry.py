"""Inside the MJS job of tools/mjs/namepreflight_job.py: build a clone with master and the lane refs at their published shas,
point the Servbot snapshot's review reports at their staged copies, and run namepreflight --evidence there (docs/mjs.md,
"Name preflight in MJS"). Usage: python entry.py STAGE_DIR.

STAGE_DIR (the job's `--input` copy) holds job.json, servbot.json and files/<absolute path>. No disc data, no Servbot, no
MJS client: only git (/mjs/repos) and the image's Python. Its last lines are `namepreflight-job: begin`, the header
(`namepreflight-job: master SHA`, `lane refs: ...`, one `namepreflight-job: branch NAME SHA excluded (...)` line per lane
the submitting host's pre-push hook refused, `servbot snapshot: ...`), namepreflight's output and
`namepreflight-job: exit=N`; the job exits N."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

MIRROR = "file:///mjs/repos/mml.git"


def tool_script(tool):
    """The namepreflight the job runs: the one committed at the tool revision (tests point it elsewhere)."""
    return tool / "tools/namepreflight.py"


def git(repo, *args, **kw):
    return subprocess.run(["git", "-C", str(repo), "-c", "safe.directory=*", *map(str, args)], check=True, text=True,
                          stdin=subprocess.DEVNULL, capture_output=True, **kw).stdout.strip()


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


def staged_report(stage, rpt, staged, mapping, missing, unstaged):
    """The staged copy the job reads for the snapshot's report path RPT, or "" (no report). The submitting host's map
    (job.json `report_map`: snapshot path -> staged canonical name) decides; realpath() is never called here, since a host
    symlink does not exist in the job (m7-retrotool21fix1, retrotool21 review P2). A guarded report the host meant to stage
    whose copy is absent is counted in UNSTAGED, never dropped silently; a report the host found missing or refused reads as
    none, as it does live; any other task's report is one namepreflight never reads. A job.json from before the map (no
    `report_map`) falls back to the snapshot path itself."""
    if mapping is None:
        rel = rpt[1:] if rpt[1:] in staged else None
        return str(stage / "files" / rel) if rel else ""
    rel = mapping.get(rpt)
    if rel is not None:
        copy = stage / "files" / rel
        if rel in staged and copy.is_file():
            return str(copy)
        unstaged[rpt] = f"mapped to {rel} on the submitting host, but no staged copy is in the job"
        return ""
    if rpt in missing or rpt in unstaged:
        return ""               # missing or refused on the host: reads as none, as it does live
    return ""                   # not a review report namepreflight reads (reviewed_tip): its value never matters


def main(stage):
    stage = Path(stage).resolve()
    job = json.loads((stage / "job.json").read_text())
    work = Path(os.path.realpath(os.environ.get("TMPDIR") or "/tmp")) / ("namepreflight-" + job["ref"].rsplit("-", 1)[-1])
    if work.exists():
        shutil.rmtree(work)                  # this job's own folder from an earlier try: a rerun starts clean
    repo, tool = work / "repo", work / "tool"
    repo.mkdir(parents=True)
    git(repo, "init", "-q")
    # One ref holds everything (m7-mirrorpush1). It is checked against job.json's record first (m7-mirrorpush1fix1): a
    # mismatch ends the job (MJS GAP, no verdict); the branches are the kept ones, a refused one is named below.
    have, excluded = bundle_heads(repo, job, MIRROR)
    for name, sha in have.items():
        git(repo, "update-ref", f"refs/heads/{name}", sha)
    if job["master_rev"] != have.get(job["integration"]):
        raise SystemExit(f"namepreflight-job: the clone's {job['integration']} is not {job['master_rev']}")
    # HEAD names the lane's branch (namepreflight reads git only, never the checkout); the tool runs from its own worktree.
    if job.get("branch") in have:
        git(repo, "symbolic-ref", "HEAD", f"refs/heads/{job['branch']}")
    git(repo, "worktree", "add", "-q", "--detach", tool, job["tool"])
    snapshot = json.loads((stage / "servbot.json").read_text())
    tasks = snapshot["tasks"] if isinstance(snapshot, dict) else snapshot
    staged = set(job["files"])
    unstaged = dict(job.get("unstaged_reports") or {})
    mapping = job.get("report_map")
    missing = set(job.get("missing_reports") or ())
    for t in tasks:
        rpt = t.get("report") if isinstance(t, dict) else None
        if isinstance(rpt, str) and rpt:
            t["report"] = staged_report(stage, rpt, staged, mapping, missing, unstaged)
    state = work / "servbot.json"
    state.write_text(json.dumps(snapshot))
    argv = [x for x in job["argv"]] + ["--repo", str(repo), "--servbot-state", str(state)]
    env = {k: v for k, v in os.environ.items() if k not in ("SERVBOT_TASK", "MML_INTEGRATION_BRANCH")}
    r = subprocess.run([sys.executable, str(tool_script(tool)), *argv], cwd=tool, env=env,
                       stdin=subprocess.DEVNULL, capture_output=True, text=True)
    print("namepreflight-job: begin", flush=True)
    print(f"namepreflight-job: master {job['master_rev']} (the job clone's `{job['integration']}`); range "
          f"{job['base']}..{job['tip']}; tool {job['tool']}")
    print("lane refs: " + ", ".join(f"{n} {s[:10]}" for n, s in have.items()))
    for name, left in sorted(excluded.items()):
        print(f"namepreflight-job: branch {name} {left['sha']} excluded (the share's pre-push hook refused it: "
              f"{left['reason']}); the preflight saw no such branch")
    tips = len(snapshot["tips"]) if isinstance(snapshot, dict) else "none (tasks-only)"
    print(f"servbot snapshot: taken {job['taken']} on the submitting host, {len(tasks)} tasks, {tips} tips; review reports "
          f"staged {len(staged)}, not staged {len(unstaged)}" + ("".join(f"\n  not staged: {p}: {why}" for p, why in
                                                                   sorted(unstaged.items())[:5])))
    sys.stdout.write(r.stdout)
    sys.stdout.flush()
    sys.stderr.write(r.stderr)
    sys.stderr.flush()
    print(f"namepreflight-job: exit={r.returncode}", flush=True)
    return r.returncode


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: entry.py STAGE_DIR", file=sys.stderr)
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
