"""Inside the MJS job of tools/mjs/reportlint_job.py: rebuild the lane's git layout and its staged `.team/` text at the same
absolute paths, then run reportlint there (docs/mjs.md, "Report lint in MJS"). Usage: python entry.py STAGE_DIR.

STAGE_DIR (the job's `--input` copy) holds job.json and files/<absolute path>. No disc data, no make extract: the job needs only
git (/mjs/repos) and the image's Python. Each `unchecked_evidence` path goes to reportlint as `--unchecked-evidence PATH`
(m7-toolcarry9). Its last lines are `reportlint-job: begin`, one `reportlint-job: branch NAME SHA excluded (...)` line per
branch the submitting host's pre-push hook refused (m7-mirrorpush1fix1), reportlint's output, one
`reportlint-job: unchecked [V1] evidence PATH ...` note per job.json `unchecked_evidence` path, `reportlint-job: exit=N`.

Verdict versus job failure (m7-lintverdict1): once reportlint has RUN and given its verdict (exit 0: no findings, exit 1: findings),
the job exits 0 and the verdict travels only on the `reportlint-job: exit=N` line, which tools/mjs/reportlint_job.py reads back.
MJS reruns a farm job that exits non-zero at home ("may have missed something only home has"); a lint verdict is the same answer
at home, only hours later behind the disc jobs (12-12: 261212-082735-c497c2, 261212-091119-b8aee9). Everything else is a job
failure and exits non-zero, so that rerun still covers it: the entry failing (bad job.json, a missing input, the rebuild's git
steps, a fetched ref that is not the bundle job.json's record describes: `bundle-heads: MJS GAP: ...`), and a reportlint run that gave no verdict (a traceback, its exit 2 for an unreadable input or bad arguments, a signal),
which also prints `reportlint-job: no verdict ...` before its exit line."""
import hashlib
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
    # One ref holds everything (m7-mirrorpush1). It is checked against job.json's record first (m7-mirrorpush1fix1): a
    # branch missing by mistake, a changed sha or an ordinary commit in the bundle's place ends the job here (MJS GAP, no
    # verdict); the branches are the kept ones, and each one the hook refused is named in the lint's output below.
    kept, excluded = bundle_heads(main_tree, job, MIRROR, env)
    for name, sha in kept.items():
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
    facts_path = None
    if "job_facts" in job:
        facts_name = job["job_facts"]
        if (not isinstance(facts_name, str) or not facts_name or Path(facts_name).name != facts_name
                or facts_name in (".", "..")):
            raise SystemExit(f"reportlint-job: MJS GAP: invalid job_facts name {facts_name!r}; no lint verdict")
        facts_path = stage / facts_name
        if not facts_path.is_file() or facts_path.is_symlink():
            raise SystemExit(f"reportlint-job: MJS GAP: staged job facts {facts_path} missing; no lint verdict")
        if "job_facts_sha256" in job:
            try:
                loaded = json.loads(facts_path.read_text(encoding="utf-8"))
                if not isinstance(loaded, dict):
                    raise ValueError("not a JSON object")
                body = {"format": loaded.get("format"), "jobs": loaded.get("jobs")}
                got = hashlib.sha256(json.dumps(body, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest()
            except (OSError, UnicodeDecodeError, ValueError) as error:
                raise SystemExit(f"reportlint-job: MJS GAP: staged job facts unreadable ({error}); no lint verdict") from error
            if got != job["job_facts_sha256"]:
                raise SystemExit("reportlint-job: MJS GAP: staged job facts digest mismatch; no lint verdict")
    # The linter judges only the host logs the submit listed as left out (m7-toolcarry9): one flag per job.json entry, host
    # paths as written (the linter maps them under --path-root). A linter revision from before the flag gets none (its own
    # heuristic stands); the job's own lines below name each path either way.
    script = linter_script(linter)
    script_text = script.read_text(errors="replace")
    if "--unchecked-evidence" in script_text:
        for path in job.get("unchecked_evidence", []):
            argv += ["--unchecked-evidence", path]
    if facts_path is not None and "--job-facts" in script_text:
        argv += ["--job-facts", str(facts_path)]
    r = subprocess.run([sys.executable, str(script), *argv], cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                       capture_output=True, text=True)
    host = lambda text: text.replace(str(root) + "/", "/")  # noqa: E731
    print("reportlint-job: begin", flush=True)
    for name, left in sorted(excluded.items()):
        print(f"reportlint-job: branch {name} {left['sha']} excluded (the share's pre-push hook refused it: "
              f"{left['reason']}); the lint saw no such branch")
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
