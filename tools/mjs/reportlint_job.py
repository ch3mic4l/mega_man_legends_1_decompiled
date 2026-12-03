#!/usr/bin/env python3
"""Run tools/reportlint.py as an MJS job, with the `.team/` text it reads staged read-only (docs/mjs.md, "Report lint in MJS").

    reportlint_job.py REPORT --brief BRIEF [--tree T] [--pre-review] [--rev SHA] [--head SHA] [--linter REV] [--wait] [--dry-run]

1. `reportlint.py --list-inputs` (its own discovery code) names the files outside git the lint reads.
2. Guard: each must be a small text file (.md .txt .log .out, at most 64 MiB, 256 MiB in all, no NUL byte) under a `.team/` folder,
   reached through no symlink, nothing under disks/ extract/ assets/; anything else is refused (exit 2, `MJS GAP`), never staged.
3. The files are copied, under their absolute paths, into ONE folder `~/.cache/mml-tmp/reportmjs/<key>/reportlint-<key>/`
   (with job.json and the in-job entry, tools/mjs/reportlint_entry.py), the tree's branches and HEAD are published to
   /mjs/repos/mml.git under the private ref `refs/mjs/reportlint-<key>`, and ONE job is submitted (`--input` = that folder; no
   `--home-only`, no /opt/mml/entry.sh, no disc). In the job the entry rebuilds the main worktree and the lane worktree at their
   own paths, puts the staged files back where they were, and runs reportlint there with the same arguments.
4. Without --wait: prints the job id; a detached waiter deletes the staging folder when the job ends. With --wait: waits with
   mjswake.py (no polling loop), prints reportlint's output from the job log, deletes the staging folder, exits with reportlint's
   exit code (2 when the job ended before reportlint ran).

--linter REV runs reportlint as committed at REV of the helper's own repository (it must know `--path-root`); the default is
the helper's own HEAD, so master's helper (Servbot's pre-review gate) runs master's reportlint, a lane's helper the lane's. --head SHA rebuilds the lane with its branch at SHA (to replay a run recorded at an earlier
HEAD; the other branches stay as they are now). The key hashes the staged files, the arguments and every published sha: the same submission returns
the same job (MJS --key), never a second copy.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(HERE)]

import reportlint  # noqa: E402

STAGE_ROOT = Path.home() / ".cache/mml-tmp/reportmjs"
WAKE = Path(os.environ.get("MJS_WAKE") or Path.home() / "mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py")
SUFFIXES = (".md", ".txt", ".log", ".out")
MAX_FILE = 64 << 20
MAX_TOTAL = 256 << 20
FORBIDDEN = ("disks", "extract", "assets")


class Refused(Exception):
    pass


def git(tree, *args):
    return subprocess.check_output(["git", *map(str, args)], cwd=tree, text=True).strip()


def guard(paths):
    """PATHS checked as staged text: absolute, reached through no symlink, under a `.team/` folder, not under disks/ extract/
    assets/, a regular file with an allowed suffix, small, no NUL byte. Raises Refused naming the first bad one."""
    total = 0
    for p in paths:
        p = Path(p)
        if not p.is_absolute():
            raise Refused(f"{p}: not an absolute path")
        if Path(os.path.realpath(p)) != p:
            raise Refused(f"{p}: reached through a symlink ({os.path.realpath(p)})")
        parts = p.parts[:-1]
        if ".team" not in parts:
            raise Refused(f"{p}: not under a .team/ folder")
        if any(x in FORBIDDEN for x in parts):
            raise Refused(f"{p}: under a disc-data folder ({'/'.join(FORBIDDEN)})")
        if p.suffix not in SUFFIXES:
            raise Refused(f"{p}: suffix {p.suffix or '(none)'} is not one of {' '.join(SUFFIXES)}")
        if not p.is_file() or p.is_symlink():
            raise Refused(f"{p}: not a regular file")
        size = p.stat().st_size
        if size > MAX_FILE:
            raise Refused(f"{p}: {size} bytes, over the {MAX_FILE} cap for one file")
        total += size
        if total > MAX_TOTAL:
            raise Refused(f"the inputs pass the {MAX_TOTAL}-byte cap in all at {p}")
        if b"\0" in p.read_bytes():
            raise Refused(f"{p}: holds a NUL byte (not text)")


def published_heads(tree):
    """{branch: sha} the job gets: the integration branch and every worktree's branch (the lane refs checksummary records).
    Other local branches (backups, scratch) are left out: the share's pre-push hook refuses old layouts, and reportlint
    reads them only as names for lane-ref matching, where its fixed lane list stands in."""
    names = {reportlint.integration_branch()}
    for block in git(tree, "worktree", "list", "--porcelain").split("\n\n"):
        for line in block.splitlines():
            if line.startswith("branch refs/heads/"):
                names.add(line[len("branch refs/heads/"):])
    out = {}
    for name in sorted(names):
        sha = subprocess.run(["git", "rev-parse", "--verify", "--quiet", f"refs/heads/{name}"], cwd=tree, text=True,
                             capture_output=True).stdout.strip()
        if sha:
            out[name] = sha
    return out


def plan(a):
    """(job dict, [absolute input Path], key)."""
    report = Path(os.path.abspath(a.report))
    brief = Path(os.path.abspath(a.brief)) if a.brief else None
    tree = Path(os.path.abspath(a.tree)) if a.tree else reportlint.find_tree(report)
    if tree is None:
        raise Refused(f"no git tree for {report} (give --tree DIR)")
    inputs = reportlint.list_inputs(report, brief, tree)
    guard(inputs)
    common = Path(git(tree, "rev-parse", "--path-format=absolute", "--git-common-dir"))
    main_tree = common.parent
    branch = git(tree, "rev-parse", "--abbrev-ref", "HEAD")
    main_branch = subprocess.run(["git", "symbolic-ref", "--quiet", "--short", "HEAD"], cwd=main_tree, text=True,
                                 capture_output=True).stdout.strip()
    heads = published_heads(tree)
    argv = [str(report)] + (["--brief", str(brief)] if brief else []) + ["--tree", str(tree)]
    argv += ["--pre-review"] if a.pre_review else []
    argv += ["--rev", git(tree, "rev-parse", "--verify", a.rev + "^{commit}")] if a.rev else []
    head = git(tree, "rev-parse", "--verify", (a.head or "HEAD") + "^{commit}")
    job = {"tree": str(tree), "main": str(main_tree), "branch": None if branch == "HEAD" else branch,
           "main_branch": main_branch or None, "head": head,
           "linter": git(ROOT, "rev-parse", "--verify", (a.linter or "HEAD") + "^{commit}"),
           "home": str(Path.home()), "cwd": os.getcwd(), "argv": argv, "heads": heads,
           "files": [str(p)[1:] for p in inputs]}
    digest = hashlib.sha256(json.dumps(job, sort_keys=True).encode())
    for p in inputs:
        digest.update(p.read_bytes())
    key = digest.hexdigest()[:20]
    job["ref"] = "refs/mjs/reportlint-" + key
    return job, inputs, key


def stage(job, inputs, key):
    """The staging folder (one --input), filled: entry.py, job.json, files/<absolute path>."""
    folder = STAGE_ROOT / key / f"reportlint-{key}"
    if (folder / "job.json").is_file():
        return folder           # the same key: the same bytes, perhaps still waited on by a queued job (a retried --wait)
    if folder.exists():
        shutil.rmtree(folder)
    (folder / "files").mkdir(parents=True)
    for p in inputs:
        dest = folder / "files" / str(p)[1:]
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, dest)
    shutil.copyfile(HERE / "reportlint_entry.py", folder / "entry.py")
    (folder / "job.json").write_text(json.dumps(job, indent=1, sort_keys=True) + "\n")     # last: marks the folder complete
    return folder


def publish(job):
    """Push the tree's branches, HEAD and the linter revision to the share under the job's private ref only."""
    import fcntl
    import run  # tools/mjs/run.py: the share and its lock, as every MML submit uses them
    target = run.SHARE / "mml.git"
    specs = [f"refs/heads/{name}:{job['ref']}/heads/{name}" for name in job["heads"]]
    specs += [f"{job['head']}:{job['ref']}/head", f"{job['linter']}:{job['ref']}/linter"]
    run.SHARE.mkdir(parents=True, exist_ok=True)
    with (run.SHARE / ".mml-submit.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not target.exists():
            subprocess.run(["git", "init", "--bare", "-q", str(target)], check=True)
        # The tree's own refs must go; another lane's branch the pre-push hook refuses (a tip that still tracks a file the
        # layout rules now refuse) is left out with a note: reportlint reads it only as a lane name.
        must = {specs[-2], specs[-1]} | {s for s in specs if job["branch"] and s.startswith(f"refs/heads/{job['branch']}:")}
        for spec in specs:
            source = ROOT if spec == specs[-1] else job["tree"]           # the linter is the helper's own revision
            r = subprocess.run(["git", "-C", str(source), "push", "-q", "--force", str(target), spec], stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL)
            if r.returncode and spec in must:
                raise Refused(f"the share refused {spec.split(':')[0]} (pre-push hook); nothing submitted")
            if r.returncode:
                print(f"reportlint-job: note: {spec.split(':')[0]} not published (the share's pre-push hook refused it); "
                      "the job sees no such branch", file=sys.stderr)
    return run.image_tag()


def submit(folder, key, image, name):
    command = f'exec /opt/venv/bin/python "$MJS_INPUTS/{folder.name}/entry.py" "$MJS_INPUTS/{folder.name}"'
    args = ["mjs", "run", "-d", "-c", "1", "-m", "2G", "-t", "45m", "--image", image, "-n", name,
            "--key", "mml-reportlint-" + key, "--input", str(folder), "--", "bash", "-c", command]
    out = subprocess.run(args, capture_output=True, text=True)
    if out.returncode != 0:
        raise Refused("mjs run failed: " + (out.stderr or out.stdout).strip())
    words = out.stdout.split()
    if not words:
        raise Refused("mjs run printed no job id")
    return words[-1]


def status(job_id):
    out = subprocess.run(["mjs", "status", job_id, "--json"], capture_output=True, text=True)
    return json.loads(out.stdout) if out.returncode == 0 else None


def wait(job_id):
    """Block until JOB_ID is terminal (mjswake.py: one waiter, no polling loop of ours)."""
    subprocess.run([sys.executable, str(WAKE), job_id], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)


def result(job_id):
    """(reportlint's output lines, its exit code or None) from the job log."""
    log = subprocess.run(["mjs", "logs", job_id], capture_output=True, text=True).stdout.splitlines()
    begin = next((i for i, x in enumerate(log) if x.strip() == "reportlint-job: begin"), None)
    end = next((i for i, x in enumerate(log) if x.startswith("reportlint-job: exit=")), None)
    if begin is None or end is None or end < begin:
        return log[-40:], None
    return log[begin + 1:end], int(log[end].split("=", 1)[1])


def cleanup(job_id, folder):
    """Wait for the job to end, then delete its staging folder (MJS copies inputs at start and again on a retry)."""
    wait(job_id)
    st = status(job_id)
    if st is None or not st.get("active"):
        shutil.rmtree(Path(folder).parent, ignore_errors=True)


def sweep():
    """Delete leftover staging folders whose job is over (a waiter that died, a host restart)."""
    for marker in STAGE_ROOT.glob("*/job-id"):
        st = status(marker.read_text().strip())
        if st is not None and not st.get("active"):
            shutil.rmtree(marker.parent, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("report", nargs="?")
    ap.add_argument("--brief")
    ap.add_argument("--tree")
    ap.add_argument("--pre-review", action="store_true")
    ap.add_argument("--rev")
    ap.add_argument("--head", help="rebuild the lane with its branch at this commit (a replay of an earlier run; default HEAD)")
    ap.add_argument("--linter", help="run reportlint as committed at this revision of the helper's repository (default: "
                    "the helper's own HEAD; it must know --path-root)")
    ap.add_argument("--wait", action="store_true")
    ap.add_argument("--dry-run", action="store_true", help="list and guard the inputs, print the plan; stage and submit nothing")
    ap.add_argument("-n", "--name", help="MJS job label (default: mml-reportlint-<report stem>)")
    ap.add_argument("--cleanup", nargs=2, metavar=("JOB", "FOLDER"), help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    if a.cleanup:
        cleanup(*a.cleanup)
        return 0
    if not a.report:
        ap.error("REPORT is required")
    try:
        job, inputs, key = plan(a)
        if a.dry_run:
            print(f"reportlint-job: dry run key={key} tree={job['tree']} head={job['head']} linter={job['linter']}")
            for p in inputs:
                print(f"reportlint-job: input {p}")
            return 0
        STAGE_ROOT.mkdir(parents=True, exist_ok=True)
        sweep()
        folder = stage(job, inputs, key)
        try:
            image = publish(job)
            name = a.name or "mml-reportlint-" + Path(a.report).name.removesuffix("-report.md")[:40]
            job_id = submit(folder, key, image, name)
        except BaseException:
            shutil.rmtree(folder.parent, ignore_errors=True)     # nothing submitted: nothing will read the staged copies
            raise
    except Refused as error:
        print(f"reportlint-job: MJS GAP: {error}; not submitted", file=sys.stderr)
        return 2
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"reportlint-job: {error}", file=sys.stderr)
        return 2
    (folder.parent / "job-id").write_text(job_id + "\n")
    print(f"reportlint-job: MJS job {job_id} key=mml-reportlint-{key} inputs={len(inputs)} staged={folder}", flush=True)
    if not a.wait:
        subprocess.Popen([sys.executable, __file__, "--cleanup", job_id, str(folder)], stdin=subprocess.DEVNULL,
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
        return 0
    wait(job_id)
    lines, rc = result(job_id)
    st = status(job_id)
    if st is None or not st.get("active"):
        shutil.rmtree(folder.parent, ignore_errors=True)
    print("\n".join(lines))
    if rc is None:
        print(f"reportlint-job: job {job_id} ended before reportlint ran ({(st or {}).get('reason')})", file=sys.stderr)
        return 2
    return rc


if __name__ == "__main__":
    sys.exit(main())
