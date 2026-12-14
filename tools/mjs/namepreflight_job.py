#!/usr/bin/env python3
"""Run `tools/namepreflight.py --evidence BASE..TIP` as an MJS job, with master, the lane refs and a Servbot snapshot staged
(docs/mjs.md, "Name preflight in MJS"; m7-retrotool21, retro 2026-12-04 #3).

    namepreflight_job.py BASE..TIP [--tree DIR] [--master REV] [--lane NAME] [--task ID] [--rule 23|base]
                         [--late STEP0 --base BASE] [--servbot-state FILE] [--tool REV] [--wait] [--dry-run] [-n NAME]
    namepreflight_job.py --collect JOB_ID        (wait for a job submitted earlier and print its output; submits nothing)

A job's clone has no `master` ref (`master: not a commit`) and no Servbot (`servbot ls --all`), so the evidence run cannot work
there on its own. This helper, run in the pane (it is the MJS client, not a job):
1. resolves BASE, TIP and the master commit the caller names (default: the local integration branch) in the tree;
2. takes the lane refs reportlint [E2] expects (the integration branch and every worktree's branch, by sha:
   reportlint_job.published_heads) and a Servbot snapshot at submit time: `servbot ls --all --json` and `servbot tip ls --all
   --json` as one `{"tasks": [...], "tips": [...]}` object (`--servbot-state FILE` replays a saved one; a guarded `.team/` file);
3. stages the snapshot, the in-job entry (tools/mjs/namepreflight_entry.py) and the review reports the evidence reads (the
   `report` file of every finished review whose note holds a verdict: namepreflight.reviewed_tip), each through
   reportlint_job.guard (small `.team/` text only; a report that fails it is left out and counted in the output header);
4. publishes master at the named sha, the lane refs, BASE, TIP and the tool revision to /mjs/repos/mml.git under the private ref
   `refs/mjs/namepreflight-<key>` and submits ONE plain image job (no disc, no --home-only, no /opt/mml/entry.sh).
In the job the entry builds a clone with those branches, points the snapshot's review reports at their staged copies, and runs
namepreflight (as committed at --tool, default this helper's own HEAD) with `--evidence --servbot-state` over the range. The
output starts with `namepreflight-job: master <sha>`, `lane refs: master <sha10>, lane3 <sha10>, ...` (the clone's branches as
the run saw them) and a `servbot snapshot:` line, then namepreflight's own output, so a report can paste it as is.

Without --wait: prints the job id (park on `mjswake.py ID`, then `--collect ID`); a detached waiter deletes the staging folder
when the job ends. With --wait: waits (mjswake.py), prints the output and exits with namepreflight's exit code (2 when the job
ended before namepreflight ran). The key hashes the plan, the snapshot and the staged reports: the same submission is the same
MJS job. Staging, guard, publication lock, waiter and confirmed-end cleanup are reportlint_job's (imported, not forked).
"""
import argparse
import datetime
import fcntl
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE), str(ROOT / "tools")]

import mjs_priority  # noqa: E402
import reportlint_job as shared  # noqa: E402
import namepreflight  # noqa: E402
import run as mjsrun  # noqa: E402
from host import require_caller  # noqa: E402

STAGE_ROOT = Path.home() / ".cache/mml-tmp/namepreflightmjs"
TOOL_REPO = ROOT        # where the tool revision is pushed from (tests point it at a fixture)
PREFIX = "mml-namepreflight-"
BEGIN, EXIT = "namepreflight-job: begin", "namepreflight-job: exit="


def snapshot_now():
    """{"tasks", "tips"} from live Servbot (read-only), taken now; namepreflight.Error when Servbot cannot be read."""
    return {"tasks": namepreflight.servbot_tasks(), "tips": namepreflight.servbot_tips()}


def load_snapshot(path):
    """A saved snapshot (the object form, or the tasks-only list from `servbot ls --json`), through the guard."""
    path = Path(os.path.abspath(path))
    shared.guard([path])
    data = json.loads(path.read_text())
    return data if isinstance(data, dict) else {"tasks": data, "tips": None}


def review_reports(tasks):
    """([report Path to stage], {unstaged path: why}, {snapshot path: staged name}, [missing path]): the `report` of every
    finished review with a verdict in its note (namepreflight.Evidence reads only those, through reviewed_tip), resolved and
    guarded one by one. The map is taken here, on the submitting host: a report reached through a symlink (a lane
    `.team/X-review.md` -> the shared `.team/`) is staged under its canonical path, and the job, where the host link does not
    exist, finds it only through this map (m7-retrotool21fix1, retrotool21 review P2)."""
    staged, skipped, mapping, missing = [], {}, {}, []
    for t in tasks:
        rpt = t.get("report") if isinstance(t, dict) else None
        if not (t.get("of") and t.get("state") == namepreflight.DONE_TASK and isinstance(rpt, str) and rpt
                and namepreflight.VERDICT.search(t.get("note") or "")):
            continue
        if not os.path.isfile(rpt):
            missing.append(rpt)     # a missing report reads as missing in the job too: the same result
            continue
        real = Path(os.path.realpath(rpt))
        try:
            shared.guard([real])
        except shared.Refused as e:
            skipped[rpt] = str(e)
            continue
        staged.append(real)
        mapping[rpt] = str(real)[1:]
    return sorted(set(staged)), skipped, mapping, sorted(set(missing))


def plan(a, snapshot=None):
    """(job dict, [input Path], snapshot bytes, key)."""
    tree = Path(os.path.abspath(a.tree or os.getcwd()))
    if ".." not in a.range:
        raise shared.Refused("the range must be BASE..TIP")
    base, tip = a.range.split("..", 1)
    rev = lambda r: shared.git(tree, "rev-parse", "--verify", (r or "HEAD") + "^{commit}")  # noqa: E731
    base, tip = rev(base), rev(tip or "HEAD")
    integration = shared.reportlint.integration_branch()
    master = rev(a.master or integration)
    branch = subprocess.run(["git", "branch", "--show-current"], cwd=tree, capture_output=True, text=True).stdout.strip()
    lane = a.lane or branch or None
    heads = shared.published_heads(tree)
    heads[integration] = master            # the master the caller names, not necessarily the local branch
    if snapshot is None:
        snapshot = load_snapshot(a.servbot_state) if a.servbot_state else snapshot_now()
    tasks = snapshot.get("tasks")
    if not isinstance(tasks, list):
        raise shared.Refused("the Servbot snapshot holds no task list")
    reports, skipped, mapping, missing = review_reports(tasks)
    shared.guard(reports)
    taken = snapshot.pop("taken", None) or datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    state = {"tasks": tasks, "tips": snapshot.get("tips")} if snapshot.get("tips") is not None else tasks
    blob = json.dumps(state, sort_keys=True).encode()
    task = a.task or os.environ.get("SERVBOT_TASK") or None
    argv = [f"{base}..{tip}", "--evidence", "--master", integration, "--rule", a.rule]
    argv += ["--lane", lane] if lane else []
    argv += ["--task", task] if task else []
    argv += ["--late", rev(a.late), "--base", rev(a.base)] if a.late else []
    job = {"tree": str(tree), "branch": branch or None, "lane": lane, "master_rev": master, "integration": integration,
           "base": base, "tip": tip, "heads": heads,
           "tool": shared.git(TOOL_REPO, "rev-parse", "--verify", (a.tool or "HEAD") + "^{commit}"),
           "argv": argv, "taken": taken, "snapshot_sha256": hashlib.sha256(blob).hexdigest(),
           "tips_in_snapshot": isinstance(state, dict), "files": [str(p)[1:] for p in reports],
           "unstaged_reports": skipped, "report_map": mapping, "missing_reports": missing}
    # The key leaves out the snapshot's time: the same state, range and refs are the same job (MJS --key), not a second copy.
    digest = hashlib.sha256(json.dumps({k: v for k, v in job.items() if k != "taken"}, sort_keys=True).encode())
    digest.update(blob)
    for p in reports:
        digest.update(p.read_bytes())
    key = digest.hexdigest()[:20]
    job["ref"] = "refs/mjs/namepreflight-" + key
    return job, reports, blob, key


def stage(job, inputs, blob, key):
    """The staging folder (one --input) with files/<absolute path>, servbot.json, entry.py and job.json (last: complete)."""
    shared.STAGE_ROOT = STAGE_ROOT
    folder, fresh = shared.stage(job, inputs, key)
    if fresh:
        marker = folder / "job.json"
        marker.unlink()
        try:
            (folder / "servbot.json").write_bytes(blob)
            shutil.copyfile(HERE / "namepreflight_entry.py", folder / "entry.py")
            marker.write_text(json.dumps(job, indent=1, sort_keys=True) + "\n")
        except BaseException:
            shutil.rmtree(folder.parent, ignore_errors=True)
            raise
    return folder, fresh


def publish(job):
    """Push master (at the named sha), the lane refs, BASE, TIP and the tool revision under the job's private ref. Master,
    the own branch, BASE, TIP and the tool must go; another lane the share's pre-push hook refuses is left out with a note
    (the job's `lane refs:` line then lacks it). -> the image tag."""
    target = mjsrun.SHARE / "mml.git"
    ref = job["ref"]
    specs = [(f"{sha}:{ref}/heads/{name}", name in (job["integration"], job["branch"])) for name, sha in job["heads"].items()]
    specs += [(f"{job['base']}:{ref}/base", True), (f"{job['tip']}:{ref}/tip", True)]
    mjsrun.SHARE.mkdir(parents=True, exist_ok=True)
    with (mjsrun.SHARE / ".mml-submit.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not target.exists():
            subprocess.run(["git", "init", "--bare", "-q", str(target)], check=True)
        for spec, must in specs + [(f"{job['tool']}:{ref}/tool", True)]:
            source = TOOL_REPO if spec.endswith("/tool") else job["tree"]
            r = subprocess.run(["git", "-C", str(source), "push", "-q", "--force", str(target), spec],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if r.returncode and must:
                raise shared.Refused(f"the share refused {spec.split(':')[1]} (pre-push hook); nothing submitted")
            if r.returncode:
                print(f"namepreflight-job: note: {spec.split(':')[1]} not published (pre-push hook); the job has no such branch",
                      file=sys.stderr)
    return mjsrun.image_tag()


def submit(folder, key, image, name):
    command = f'exec /opt/venv/bin/python "$MJS_INPUTS/{folder.name}/entry.py" "$MJS_INPUTS/{folder.name}"'
    # A plain image job like reportlint's (MJS ruling 2026-12-02 22:2x): the image's Python and git, /mjs/repos and the staged
    # --input; no disc, so neither --home-only nor /opt/mml/entry.sh.
    args = ["mjs", "run", "-d", "-c", "1", "-m", "2G", "-t", "45m", "--priority", str(mjs_priority.DEFAULT),
            "--image", image, "-n", name, "--key", PREFIX + key,
            "--input", str(folder), "--", "bash", "-c", command]
    out = subprocess.run(args, capture_output=True, text=True)
    if out.returncode or not out.stdout.split():
        raise shared.Refused("mjs run failed: " + (out.stderr or out.stdout).strip())
    return out.stdout.split()[-1]


def jobs_with_key(key):
    """[job id] MJS holds under PREFIX+KEY, or None when the list cannot be read."""
    try:
        out = subprocess.run(["mjs", "ls", "-a", "--json"], capture_output=True, text=True)
        jobs = json.loads(out.stdout) if out.returncode == 0 else None
    except (OSError, ValueError):
        return None
    jobs = jobs.get("jobs") if isinstance(jobs, dict) else jobs
    if not isinstance(jobs, list):
        return None
    return [j["id"] for j in jobs if isinstance(j, dict) and j.get("key") == PREFIX + key and j.get("id")]


def result(job_id):
    """(the output lines between the markers, namepreflight's exit code or None) from the job log."""
    log = subprocess.run(["mjs", "logs", job_id], capture_output=True, text=True).stdout.splitlines()
    begin = next((i for i, x in enumerate(log) if x.strip() == BEGIN), None)
    end = next((i for i, x in enumerate(log) if x.startswith(EXIT)), None)
    if begin is None or end is None or end < begin:
        return log[-40:], None
    return log[begin + 1:end], int(log[end][len(EXIT):])


def collect(job_id):
    shared.wait(job_id)
    lines, rc = result(job_id)
    print(f"namepreflight-job: MJS job {job_id}")
    print("\n".join(lines))
    if rc is None:
        print(f"namepreflight-job: job {job_id} ended before namepreflight ran "
              f"({(shared.status(job_id) or {}).get('reason')})", file=sys.stderr)
        return 2
    return rc


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("range", nargs="?")
    ap.add_argument("--tree", help="the lane worktree (default: the current directory)")
    ap.add_argument("--master", help="the master commit the job's `master` ref points at (default: the local integration branch)")
    ap.add_argument("--lane", help="as namepreflight --lane (default: the tree's branch)")
    ap.add_argument("--task", help="as namepreflight --task (default $SERVBOT_TASK)")
    ap.add_argument("--rule", choices=("23", "base"), default="23")
    ap.add_argument("--late")
    ap.add_argument("--base")
    ap.add_argument("--servbot-state", help="a saved snapshot (.team/ text) in place of live Servbot")
    ap.add_argument("--tool", help="run namepreflight as committed at this revision (default: this helper's HEAD)")
    ap.add_argument("--wait", action="store_true")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--collect", metavar="JOB_ID")
    ap.add_argument("-n", "--name")
    ap.add_argument("--cleanup", nargs=2, metavar=("JOB", "FOLDER"), help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    if a.cleanup:
        shared.cleanup(*a.cleanup)
        return 0
    if a.collect:
        return collect(a.collect)
    if not a.range:
        ap.error("BASE..TIP is required")
    if a.late and not a.base:
        ap.error("--late needs --base")
    try:
        require_caller("tools/mjs/namepreflight_job.py")
        job, inputs, blob, key = plan(a)
        if a.dry_run:
            print(f"namepreflight-job: dry run key={key} master={job['master_rev']} range={job['base'][:10]}..{job['tip'][:10]} "
                  f"tool={job['tool'][:10]} reports={len(inputs)} unstaged={len(job['unstaged_reports'])}")
            print("lane refs: " + ", ".join(f"{n} {s[:10]}" for n, s in job["heads"].items()))
            return 0
        STAGE_ROOT.mkdir(parents=True, exist_ok=True)
        shared.STAGE_ROOT = STAGE_ROOT
        shared.sweep()
        folder, fresh = stage(job, inputs, blob, key)
        submitting = False
        try:
            image = publish(job)
            submitting = True
            job_id = submit(folder, key, image, a.name or (PREFIX + (job["lane"] or "run"))[:60])
        except BaseException:
            if fresh and not submitting:
                shutil.rmtree(folder.parent, ignore_errors=True)
            else:
                shared.release(jobs_with_key(key), folder)
            raise
    except shared.Refused as error:
        print(f"namepreflight-job: MJS GAP: {error}; not submitted", file=sys.stderr)
        return 2
    except (OSError, ValueError, subprocess.CalledProcessError, namepreflight.Error) as error:
        print(f"namepreflight-job: {error}", file=sys.stderr)
        return 2
    (folder.parent / "job-id").write_text(job_id + "\n")
    print(f"namepreflight-job: MJS job {job_id} key={PREFIX}{key} reports={len(inputs)} staged={folder}", flush=True)
    if not a.wait:
        subprocess.Popen([sys.executable, __file__, "--cleanup", job_id, str(folder)], stdin=subprocess.DEVNULL,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
        return 0
    shared.wait(job_id)
    lines, rc = result(job_id)
    shared.release([job_id], folder)
    print("\n".join(lines))
    if rc is None:
        print(f"namepreflight-job: job {job_id} ended before namepreflight ran "
              f"({(shared.status(job_id) or {}).get('reason')})", file=sys.stderr)
        return 2
    return rc


if __name__ == "__main__":
    sys.exit(main())
