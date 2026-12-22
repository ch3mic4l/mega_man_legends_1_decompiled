"""Inside the MJS job of tools/mjs/reportlint_job.py: rebuild the lane's git layout and its staged `.team/` text at the same
absolute paths, then run reportlint there (docs/mjs.md, "Report lint in MJS"). Usage: python entry.py STAGE_DIR.

STAGE_DIR (the job's `--input` copy) holds job.json and files/<absolute path>. No disc data, no make extract: the job needs only
git (/mjs/repos) and the image's Python. Each `unchecked_evidence` path goes to reportlint as `--unchecked-evidence PATH`
(m7-toolcarry9). Its last lines are `reportlint-job: begin`, reportlint's output, one
`reportlint-job: unchecked [V1] evidence PATH ...` note per job.json `unchecked_evidence` path, `reportlint-job: exit=N`.

Verdict versus job failure (m7-lintverdict1): once reportlint has RUN and given its verdict (exit 0: no findings, exit 1: findings),
the job exits 0 and the verdict travels only on the `reportlint-job: exit=N` line, which tools/mjs/reportlint_job.py reads back.
MJS reruns a farm job that exits non-zero at home ("may have missed something only home has"); a lint verdict is the same answer
at home, only hours later behind the disc jobs (12-12: 261212-082735-c497c2, 261212-091119-b8aee9). Everything else is a job
failure and exits non-zero, so that rerun still covers it: the entry failing (bad job.json, a missing input, the rebuild's git
steps), and a reportlint run that gave no verdict (a traceback, its exit 2 for an unreadable input or bad arguments, a signal),
which also prints `reportlint-job: no verdict ...` before its exit line."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

MIRROR = "file:///mjs/repos/mml.git"


def linter_script(linter):
    """The reportlint the job runs: the one committed at the linter revision (tests point it elsewhere)."""
    return linter / "tools/reportlint.py"


VERDICTS = (0, 1)   # reportlint's own exit codes for a finished lint: 0 no findings, 1 findings (2: it could not lint)


def job_exit(returncode, stderr):
    """The job's process exit for a reportlint run that ended with RETURNCODE and STDERR: 0 when it gave a verdict (the verdict
    is on the exit line), else non-zero (a job failure MJS may rerun at home). A traceback is no verdict even with exit 1."""
    if returncode in VERDICTS and "Traceback (most recent call last):" not in stderr:
        return 0
    return returncode if returncode > 0 else 1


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


def run(*args, **kw):
    subprocess.run([str(a) for a in args], check=True, stdin=subprocess.DEVNULL, **kw)


def main(stage):
    stage = Path(stage)
    job = json.loads((stage / "job.json").read_text())
    # The job cannot write the host's own paths (no root, no namespaces): the host's / is ROOT here, and reportlint gets
    # --path-root ROOT so the paths a report names resolve under it; its output names host paths again.
    root = Path(os.path.realpath(os.environ.get("TMPDIR") or "/tmp")) / "root"
    jp = lambda p: root / Path(p).relative_to("/")  # noqa: E731
    tree, main_tree, home = jp(job["tree"]), jp(job["main"]), jp(job["home"])
    for path in (tree, main_tree):
        if path.exists():
            raise SystemExit(f"reportlint-job: {path} exists already in the job; refusing to reuse it")
    home.mkdir(parents=True, exist_ok=True)
    env = {**os.environ, "HOME": str(home)}
    for name in ("MML_FARM", "MML_INTEGRATION_BRANCH", "XDG_DATA_HOME", "XDG_CONFIG_HOME"):
        env.pop(name, None)
    run("git", "config", "--global", "--add", "safe.directory", MIRROR.removeprefix("file://"), env=env)
    main_tree.parent.mkdir(parents=True, exist_ok=True)
    run("git", "init", "-q", main_tree, env=env)
    # One ref holds everything (m7-mirrorpush1): the branches come from job.json's map, kept when the bundle has their commit.
    for name, sha in bundle_heads(main_tree, job["ref"], job["heads"], MIRROR, env).items():
        run("git", "-C", main_tree, "update-ref", "refs/heads/" + name, sha, env=env)
    # The main worktree's HEAD names its branch as on the submitting host, with no files checked out (reportlint reads it
    # only through `git worktree list` and the common git dir).
    if job.get("main_branch"):
        run("git", "-C", main_tree, "symbolic-ref", "HEAD", "refs/heads/" + job["main_branch"], env=env)
    if tree == main_tree:
        target = ["-B", job["branch"], job["head"]] if job.get("branch") else ["--detach", job["head"]]
        run("git", "-C", main_tree, "checkout", "-q", *target, env=env)
    elif job.get("branch"):
        tree.parent.mkdir(parents=True, exist_ok=True)
        run("git", "-C", main_tree, "worktree", "add", "-q", "-B", job["branch"], tree, job["head"], env=env)
    else:
        tree.parent.mkdir(parents=True, exist_ok=True)
        run("git", "-C", main_tree, "worktree", "add", "-q", "--detach", tree, job["head"], env=env)
    files = stage / "files"
    for rel in job["files"]:
        dest = root / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(files / rel, dest)
    linter = tree
    if job["linter"] != job["head"]:
        linter = root.parent / "reportlint-linter"
        run("git", "-C", main_tree, "worktree", "add", "-q", "--detach", linter, job["linter"], env=env)
    cwd = jp(job["cwd"]) if jp(job["cwd"]).is_dir() else tree
    argv = [str(jp(x)) if x.startswith("/") else x for x in job["argv"]] + ["--path-root", str(root)]
    # The linter judges only the host logs the submit listed as left out (m7-toolcarry9): one flag per job.json entry, host
    # paths as written (the linter maps them under --path-root). A linter revision from before the flag gets none (its own
    # heuristic stands); the job's own lines below name each path either way.
    script = linter_script(linter)
    if "--unchecked-evidence" in script.read_text(errors="replace"):
        for path in job.get("unchecked_evidence", []):
            argv += ["--unchecked-evidence", path]
    r = subprocess.run([sys.executable, str(script), *argv], cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                       capture_output=True, text=True)
    host = lambda text: text.replace(str(root) + "/", "/")  # noqa: E731
    print("reportlint-job: begin", flush=True)
    sys.stdout.write(host(r.stdout))
    # The host logs the submit left out on purpose (absolute, outside .team, a file on the host): listed from job.json, so the
    # job's output names each one whatever the linter revision prints (m7-toolcarry8, lane3carry6 review P3 #2).
    for path in job.get("unchecked_evidence", []):
        print(f"reportlint-job: unchecked [V1] evidence {path}: host log cited by a changed document, not staged; "
              "unchecked, not a pass")
    sys.stdout.flush()
    sys.stderr.write(host(r.stderr))
    sys.stderr.flush()
    code = job_exit(r.returncode, r.stderr)
    if code:
        print(f"reportlint-job: no verdict: reportlint ended with {r.returncode} without a lint verdict; the job fails "
              f"(exit {code})", flush=True)
    print(f"reportlint-job: exit={r.returncode}", flush=True)
    return code


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: entry.py STAGE_DIR", file=sys.stderr)
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
