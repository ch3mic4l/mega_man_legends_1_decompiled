"""Inside the MJS job of tools/mjs/namepreflight_job.py: build a clone with master and the lane refs at their published shas,
point the Servbot snapshot's review reports at their staged copies, and run namepreflight --evidence there (docs/mjs.md,
"Name preflight in MJS"). Usage: python entry.py STAGE_DIR.

STAGE_DIR (the job's `--input` copy) holds job.json, servbot.json and files/<absolute path>. No disc data, no Servbot, no
MJS client: only git (/mjs/repos) and the image's Python. Its last lines are `namepreflight-job: begin`, the header
(`namepreflight-job: master SHA`, `lane refs: ...`, `servbot snapshot: ...`), namepreflight's output and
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
    ref = job["ref"]
    # One ref holds everything (m7-mirrorpush1): the branches come from job.json's map, kept when the bundle has their commit.
    have = bundle_heads(repo, ref, job["heads"], MIRROR)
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
