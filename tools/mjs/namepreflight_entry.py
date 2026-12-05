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
    git(repo, "fetch", "-q", "--no-tags", MIRROR, f"+{ref}/*:refs/mjs/np/*")
    have = {}
    for name in job["heads"]:
        sha = subprocess.run(["git", "-C", str(repo), "rev-parse", "--verify", "--quiet", f"refs/mjs/np/heads/{name}"],
                             capture_output=True, text=True).stdout.strip()
        if sha:
            git(repo, "update-ref", f"refs/heads/{name}", sha)
            have[name] = sha
    if job["master"] != have.get(job["integration"]):
        raise SystemExit(f"namepreflight-job: the clone's {job['integration']} is not {job['master']}")
    # HEAD names the lane's branch (namepreflight reads git only, never the checkout); the tool runs from its own worktree.
    if job.get("branch") in have:
        git(repo, "symbolic-ref", "HEAD", f"refs/heads/{job['branch']}")
    git(repo, "worktree", "add", "-q", "--detach", tool, job["tool"])
    snapshot = json.loads((stage / "servbot.json").read_text())
    tasks = snapshot["tasks"] if isinstance(snapshot, dict) else snapshot
    staged = set(job["files"])
    for t in tasks:
        rpt = t.get("report") if isinstance(t, dict) else None
        if isinstance(rpt, str) and rpt:
            real = os.path.realpath(rpt) if os.path.isabs(rpt) else rpt
            rel = rpt[1:] if rpt[1:] in staged else real[1:] if real[1:] in staged else None
            t["report"] = str(stage / "files" / rel) if rel else ""      # an unstaged report reads as no report
    state = work / "servbot.json"
    state.write_text(json.dumps(snapshot))
    argv = [x for x in job["argv"]] + ["--repo", str(repo), "--servbot-state", str(state)]
    env = {k: v for k, v in os.environ.items() if k not in ("SERVBOT_TASK", "MML_INTEGRATION_BRANCH")}
    r = subprocess.run([sys.executable, str(tool_script(tool)), *argv], cwd=tool, env=env,
                       stdin=subprocess.DEVNULL, capture_output=True, text=True)
    unstaged = job.get("unstaged_reports") or {}
    print("namepreflight-job: begin", flush=True)
    print(f"namepreflight-job: master {job['master']} (the job clone's `{job['integration']}`); range "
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
