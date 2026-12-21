#!/usr/bin/env python3
"""Pre-commit gate for the per-commit check order ([C1], SR7-Q1 (b); m7-retrotool25, retro 2026-12-07 #2).

    python3 tools/commitorder.py --staged          (.githooks/pre-commit)
    python3 tools/commitorder.py --record-file     (print this worktree's submission record path)

The rule: submit each code commit's MJS `make check` before the next code commit. tools/commitgate.py measures it after
the fact; this hook refuses the commit that would break it. A commit being made is a CODE commit when a staged path is a
make-check input (`covered()` of tools/reportaudit.py, as commitgate). For a code commit on a lane branch, the previous
code commit is HEAD's most recent first-parent non-merge commit that changes a make-check input, walking back no further
than the last merge of the integration branch (`tools/branches.py integration`) and never into commits the integration
branch already holds. A merge counts as a merge of the integration branch only when a merged parent lies on the
integration branch's FIRST-PARENT history (one of its own tips); a topic merged directly that integration merely contains
(an ancestor off that history) resets nothing (m7-retrotool25fix1). When one exists, this worktree's submission record (below) must hold a `submit` line for exactly
that SHA whose command is an allowlisted `make check` form; otherwise the commit is refused, naming the SHA and the
command to submit.

Red gate (m7-commitred1, retro 2026-12-09: three tasks committed code on top of a red gate before anyone read it): when
records prove the previous code commit, the LATEST of them (by `submitted`, then file order: a resubmit decides) names
the job, and the hook asks MJS for its state (`mjs status --json JOB`; `MML_COMMITORDER_MJS` names another mjs command,
for tests). A FINISHED RED job (state `failed`, or `done` with a non-zero exit: the gate's verdict) refuses the commit,
naming the SHA, the job and the way out, UNLESS that previous code commit is HEAD itself: the commit made directly on top
of a red commit is its repair, and is allowed with a note. The rule looks only at the previous code commit; a red gate
further back is not looked at (once a repair is on top, the repair's own gate decides the next commit). So a red commit
blocks every later code commit that does not sit directly on it: a documents commit (a claim release, the end of a
task) in between, and the next task's code is refused. When a documents commit already sits on the red commit, a fix can
no longer land directly on it (coders never rewrite history), so the repair is DECLARED: `MML_COMMITORDER_REPAIR=<full
SHA of the red commit>` on the fix commit allows it, logged as `{"kind": "repair", ...}` (a repair that cannot be logged,
or a SHA that is not exactly the red previous code commit, is refused). Unlike MML_COMMITORDER_SKIP, a coder may set it,
for that one fix; it passes only a red gate, never a missing submit. A gate still queued,
starting or running, or green, allows the commit as before (a queued gate must not block the lane).
The ONE path that is not fail closed: MJS that cannot be asked (no `mjs`, an error, a timeout, unparsable output) or a
job it no longer knows (pruned, `null`), or one that ended without a verdict (cancelled, lost) allows the commit with a
one-line warning on stderr. The submit itself is already proven by the record; a scheduler that is down must not brick
every lane's commits.

Not checked (exit 0): a detached HEAD, the integration branch, a branch no row of docs/claims.md or its archive names (as
the claim-coverage hook, m7-retrotool20; the docs-only default branch is no lane, so it falls here: no branch literal,
tests/test_branches.py), a merge in progress (MERGE_HEAD), a commit of documents only, and the
first code commit after a merge of the integration branch (or the first of a new lane).

Submission record: `tools/mjs/run.py` appends one JSON line per successful nonportable submit to
`$(git rev-parse --absolute-git-dir)/mml-mjs-submissions.jsonl` (per worktree, never tracked):
`{"kind": "submit", "job": ID, "rev": SHA, "submitted": EPOCH, "argv": [the job's command], "cmd": TEXT}`.

Attribution is an ALLOWLIST (retro 2026-12-07 #3): a record proves a submitted check only when its argv is
`/opt/mml/entry.sh SHA ...` at that exact full SHA, the command does not move the tree (no git checkout/switch/reset/
worktree), and tools/commitgate.py's propagates() accepts it (`make check` as the whole command, or a `bash -ec` script
of the exact grammar commitgate documents), or the argv is exactly a code-only commit gate at that SHA
(`tools/mjs/gate.py` code_commit_gate(); GATECODE-Q1 (b), user 2026-12-09) and the commit touches no packer input
(gate.py packer_commit()), or exactly a home commit gate at that SHA (gate.py home_commit_gate(); m7-homegate1: the
full `make check` first, any commit). Everything else, a mere mention of make check included, is not proven.

Fail closed: a record file that exists but cannot be read is a refusal. The one way out is for the ORCHESTRATOR only:
`MML_COMMITORDER_SKIP=<reason>` allows the commit and appends `{"kind": "skip", ...}` with the reason to the record file
(a skip that cannot be logged is refused). Coders never set it; `--no-verify` stays forbidden (golden rule 1).
Exit 0 allowed, 1 refused, 2 usage. Tests: tests/test_commitorder.py.
"""
import json
import os
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from branches import integration_branch  # noqa: E402

RECORD_NAME = "mml-mjs-submissions.jsonl"
SKIP_ENV = "MML_COMMITORDER_SKIP"
REPAIR_ENV = "MML_COMMITORDER_REPAIR"                   # a fix of the red previous code commit, declared by its SHA
MJS_ENV = "MML_COMMITORDER_MJS"                         # the mjs command (tests point it at a fake); default `mjs`
MJS_TIMEOUT = 20                                        # seconds for one `mjs status --json`
CLAIMS, ARCHIVE = "docs/claims.md", "docs/claims-archive.md"


def git(*args, cwd=None):
    """(returncode, stdout) of a git command."""
    r = subprocess.run(["git", *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout


def record_path(cwd=None):
    """This worktree's submission record file (under its own git dir), or None outside a repository."""
    rc, out = git("rev-parse", "--absolute-git-dir", cwd=cwd)
    return Path(out.strip()) / RECORD_NAME if rc == 0 and out.strip() else None


def append_record(entry, cwd=None):
    """Append ENTRY as one JSON line to the record file; raises OSError when it cannot."""
    path = record_path(cwd)
    if path is None:
        raise OSError("not in a git repository")
    with open(path, "a", encoding="utf-8") as f:
        f.write(json.dumps(entry, sort_keys=True) + "\n")
    return path


def read_records(path):
    """The record file's entries (dicts); [] when it does not exist; OSError/UnicodeError when it cannot be read. A line
    that is not a JSON object is skipped: it proves nothing."""
    if not path.exists():
        return []
    out = []
    for line in path.read_text(encoding="utf-8").splitlines():
        try:
            item = json.loads(line)
        except ValueError:
            continue
        if isinstance(item, dict):
            out.append(item)
    return out


def proves_check(record, sha):
    """RECORD is a submitted `make check` at exactly SHA, by the allowlist in the module doc."""
    import commitgate  # deferred: only code commits need it
    if record.get("kind") != "submit" or record.get("rev") != sha:
        return False
    argv = record.get("argv")
    if not isinstance(argv, list) or len(argv) < 3 or not all(isinstance(a, str) for a in argv):
        return False
    job = {"argv": argv}
    if commitgate.code_gate_rev(job) == sha:            # a code-only commit gate (GATECODE-Q1 (b)), never at a packer commit
        return not commitgate.packer_commit(sha)
    if commitgate.home_gate_rev(job) == sha:            # a home commit gate (m7-homegate1): the full make check, any commit
        return True
    return (commitgate.entry_rev(job) == sha and not commitgate.MOVES_RE.search(" ".join(argv))
            and commitgate.propagates(job))


def latest_proof(records, sha):
    """The latest record proving SHA's check (largest `submitted`, then the later line), or None."""
    proofs = [(i, r) for i, r in enumerate(records) if proves_check(r, sha)]
    if not proofs:
        return None
    def when(item):
        t = item[1].get("submitted")
        return (t if isinstance(t, (int, float)) and not isinstance(t, bool) else float("-inf"), item[0])
    return max(proofs, key=when)[1]


def mjs_status(job):
    """MJS's record of JOB (a dict) from `mjs status --json JOB`, or a string saying why there is none."""
    cmd = os.environ.get(MJS_ENV, "").strip() or "mjs"
    try:
        r = subprocess.run([cmd, "status", "--json", str(job)], capture_output=True, text=True, timeout=MJS_TIMEOUT,
                           stdin=subprocess.DEVNULL)
    except (OSError, subprocess.SubprocessError) as error:
        return f"mjs cannot be asked ({error})"
    if r.returncode:
        return f"`mjs status` exited {r.returncode}"
    try:
        data = json.loads(r.stdout)
    except ValueError:
        return "`mjs status --json` printed no JSON"
    if data is None:
        return "MJS no longer knows the job"
    if not isinstance(data, dict) or not isinstance(data.get("state"), str):
        return "`mjs status --json` printed no job state"
    return data


def gate_state(job):
    """("red" | "ok" | "unknown", detail) for the gate job JOB (module doc, "Red gate")."""
    if not isinstance(job, str) or not job:
        return "unknown", "the record names no job"
    data = mjs_status(job)
    if isinstance(data, str):
        return "unknown", data
    state, code = data["state"], data.get("exit")
    if state == "failed" or (state == "done" and code not in (0, None)):
        return "red", f"state {state}, exit {code}"
    if state == "done" and code == 0:
        return "ok", "green"
    if state in ("pending", "queued", "starting", "running"):
        return "ok", state
    return "unknown", f"state {state} (no verdict)"


def is_code(paths):
    import reportaudit  # deferred: reportaudit pulls in checksummary
    return any(reportaudit.covered(p) for p in paths)


def lane_named(lane, cwd=None):
    """LANE names a lane: a row of docs/claims.md or its archive at HEAD has it in its lane cell (claimslint's test)."""
    import claimslint
    rows = []
    for name in (CLAIMS, ARCHIVE):
        rc, text = git("show", f"HEAD:{name}", cwd=cwd)
        if rc == 0:
            rows += claimslint.lane_rows(text, lane)
    return bool(rows)


def previous_code_commit(integration, cwd=None):
    """HEAD's most recent first-parent non-merge code commit since the last merge of an INTEGRATION tip (a merged parent
    on its first-parent history) and not held by it, or None. ValueError when the integration branch or its history
    cannot be read (fail closed)."""
    rc, ref = git("rev-parse", "-q", "--verify", f"refs/heads/{integration}^{{commit}}", cwd=cwd)
    if rc:
        raise ValueError(f"the integration branch {integration!r} does not resolve here")
    ref = ref.strip()
    rc, out = git("rev-list", "--first-parent", "--parents", "HEAD", "--not", ref, cwd=cwd)
    if rc:
        return None                                     # no HEAD yet (first commit of a repository)
    spine = None                                        # INTEGRATION's first-parent history, read at the first merge
    for line in out.splitlines():
        sha, *parents = line.split()
        if len(parents) > 1:
            if spine is None:
                rc, hist = git("rev-list", "--first-parent", ref, cwd=cwd)
                if rc:
                    raise ValueError(f"the history of the integration branch {integration!r} cannot be read")
                spine = set(hist.split())
            if any(p in spine for p in parents[1:]):
                return None                             # a merge of an integration tip: the next code commit is first
            continue                                    # any other merge (a topic integration also holds) resets nothing
        _rc, paths = git("diff-tree", "--no-commit-id", "--name-only", "-r", "--root", sha, cwd=cwd)
        if is_code(paths.splitlines()):
            return sha
    return None


def staged(cwd=None):
    """(code, message) for the commit being made: code 0 allowed, 1 refused."""
    rc, branch = git("symbolic-ref", "-q", "--short", "HEAD", cwd=cwd)
    branch = branch.strip()
    if rc or not branch:
        return 0, None                                  # detached HEAD
    try:
        integration = integration_branch()
    except (OSError, ValueError) as error:
        return 1, f"commitorder: the integration branch cannot be read ({error}); commit refused"
    if branch == integration or git("rev-parse", "-q", "--verify", "MERGE_HEAD", cwd=cwd)[0] == 0:
        return 0, None
    _rc, paths = git("diff", "--cached", "--no-renames", "--name-only", "-z", cwd=cwd)
    if not is_code([p for p in paths.split("\0") if p]):
        return 0, None                                  # documents only
    if not lane_named(branch, cwd):
        return 0, None                                  # a branch that is no lane
    skip = os.environ.get(SKIP_ENV, "").strip()
    if skip:
        head = git("rev-parse", "-q", "--verify", "HEAD", cwd=cwd)[1].strip()
        try:
            path = append_record({"kind": "skip", "reason": skip, "branch": branch, "head": head, "time": time.time()}, cwd)
        except OSError as error:
            return 1, f"commitorder: {SKIP_ENV} is set but the skip cannot be logged ({error}); commit refused"
        return 0, f"commitorder: {SKIP_ENV} skip logged to {path} (reason: {skip}); orchestrator only"
    try:
        prev = previous_code_commit(integration, cwd)
    except ValueError as error:
        return 1, f"commitorder: {error}; commit refused (fail closed)"
    if prev is None:
        return 0, None                                  # first code commit after the integration merge
    path = record_path(cwd)
    try:
        records = read_records(path)
    except (OSError, UnicodeError) as error:
        return 1, (f"commitorder: the submission record {path} cannot be read ({error}); commit refused (fail closed). "
                   f"Fix the file's permissions; the orchestrator alone may override with {SKIP_ENV}=<reason>")
    proof = latest_proof(records, prev)
    if proof is not None:
        return red_gate(prev, proof.get("job"), cwd)
    return 1, (f"commitorder: code commit refused: the previous code commit {prev} has no MJS `make check` submitted from "
               f"this worktree ([C1]: submit each code commit's MJS make check before the next code commit). Submit it, then "
               f"commit again:\n  .venv/bin/python tools/mjs/run.py {prev} -d -c 8 -m 12G -t 2h -n mml-check-{prev[:10]} "
               f"--key mml-check-{prev} -- make check\n(or `-- bash -ec 'make check; ...'` as tools/commitgate.py accepts; "
               f"record: {path}). Never --no-verify; only the orchestrator may set {SKIP_ENV}=<reason>.")


def red_gate(prev, job, cwd=None):
    """(code, message) once PREV's check is proven submitted as JOB: refuse a finished red gate unless PREV is HEAD."""
    verdict, detail = gate_state(job)
    if verdict == "unknown":
        return 0, (f"commitorder: warning: the gate of {prev} (MJS {job}) has no verdict ({detail}); commit allowed "
                   f"(the submit is recorded)")
    if verdict == "ok":
        return 0, None
    head = git("rev-parse", "-q", "--verify", "HEAD", cwd=cwd)[1].strip()
    if head == prev:
        return 0, (f"commitorder: note: the gate of HEAD {prev} is RED (MJS {job}: {detail}); this commit lands on it "
                   f"as its repair: submit its make check")
    repair = os.environ.get(REPAIR_ENV, "").strip()
    if repair:
        if repair != prev:
            return 1, (f"commitorder: {REPAIR_ENV}={repair} is not the red previous code commit {prev}; commit refused")
        try:
            path = append_record({"kind": "repair", "rev": prev, "job": job, "head": head, "time": time.time()}, cwd)
        except OSError as error:
            return 1, f"commitorder: {REPAIR_ENV} is set but the repair cannot be logged ({error}); commit refused"
        return 0, f"commitorder: repair of the red {prev} (MJS {job}) declared and logged to {path}: submit its make check"
    return 1, (f"commitorder: code commit refused: the previous code commit {prev} has a RED make check (MJS {job}: "
               f"{detail}; `mjs logs {job} | tail -60`). [C1]: a red result is fixed before anything else. Fix it FIRST: "
               f"commit the fix as its repair with\n  {REPAIR_ENV}={prev} git commit ...\n(only that fix; a commit made "
               f"directly on the red commit needs no declaration). If the red result was the scheduler's fault, resubmit "
               f"the check at {prev[:10]}: the latest record decides. Never --no-verify; only the orchestrator may set "
               f"{SKIP_ENV}=<reason>.")


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if argv == ["--staged"]:
        code, msg = staged()
        if msg:
            print(msg, file=sys.stderr)
        return code
    if argv == ["--record-file"]:
        path = record_path()
        if path is None:
            return 2
        print(path)
        return 0
    print(__doc__.split("\n\n")[1], file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())
