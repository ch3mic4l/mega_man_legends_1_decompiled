#!/usr/bin/env python3
"""Per-commit `make check` gate (SR7-Q1 (b), user 2026-12-06): every code commit's own MJS `make check` was started before
the next code commit was built on it.

    .venv/bin/python tools/commitgate.py --range BASE..TIP [--tree PATH] [--task ID] [--jobs FILE] [--save [FILE]]
                                         [--time submitted|started]

The commits are BASE..TIP's first-parent non-merge commits (merges from master and master's own commits are exempt, as in
reportlint [H1]). A commit is a code commit when it changes a make-check input: the `covered()` test of tools/reportaudit.py,
so a commit of documents only is exempt (RETRO-Q1). For each code commit:

- it needs a green `make check` at its own SHA (no such run: `missing`, as [H1]);
- unless it is the range's last code commit, the earliest green run's start time must be at or before the committer time of
  its first descendant code commit in the range (`late` otherwise; a run that started in time but ended later is fine: the rule
  is "started before building on it"); a green run with no recorded start time is `untimed`.

Evidence (each run: revision, exit status, start time, source):
- MJS jobs, read through the `mjs` client (`mjs ls -a --json`; `$CHECKSUMMARY_MJS` names another client, for tests) or from a
  snapshot `--jobs FILE` that an earlier `--save` wrote. A job counts when its state is `done` and its command runs
  `make check`. A job that runs at one revision (`/opt/mml/entry.sh SHA ...`) and checks out no other revision is a run at SHA
  with the job's exit status. A job that checks out other revisions (`git checkout`/`switch`/`reset`/`worktree`) proves only
  the revisions its log reports, one line each in the lanes' form `CHECK [HEAD] SHA exit N` (or `make check SHA: exit N`); the
  rest of such a job is unattributed (listed, never a pass). A job in state `failed` is the scheduler's failure verdict and
  proves nothing (tools/checksummary.py).
- tools/checksummary.py records of the task (`--task ID`: `.team/<stem>-*` in the tree) whose check is `make check`, exit 0
  and clean tree; their start time comes from the MJS job they name, else they are untimed.

Start time: MJS job records carry `submitted` (when the coder's submit reached MJS), `started` (when a host picked it up) and
`ended`. The default `--time submitted` takes the submission as the run's start: the coder rule is "submit each code commit's
MJS make check before your next code commit", and a queue wait is not the coder's doing. `--time started` uses the host start
(falling back to `submitted` when a record has no `started`). Both times are printed on a failure line. A loop job's revisions
all take the job's time (the earliest time the records carry for them).

--save [FILE] writes the evidence at the range's revisions as JSON (default `.team/commitgate-<stem>.txt` with --task) so the
check can run where no MJS client exists (an MJS job, reportlint [H6] in its job); --jobs FILE reads it back instead of the
client. Without a client or a snapshot every code commit is missing (fail closed).

Output: one `commitgate: FAIL ...` line per failing commit, `commitgate: note ...` lines for unattributed jobs, then
`commitgate: N code commit(s) in BASE..TIP (D documents-only exempt): P pass, F fail (L late, M missing, U untimed); evidence:
J MJS job(s), R record(s)`. Exit 0 when nothing fails, 1 when something does, 2 usage or git errors.
Tests: tests/test_commitgate.py. reportlint [H6] runs the same evaluation (tools/reportaudit.py commit_gate).
"""
import argparse
import json
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import checksummary  # noqa: E402
import reportaudit  # noqa: E402

MAKE_CHECK_RE = re.compile(r"\bmake\s+(?:-[\w=]+\s+)*check\b(?![-\w])")
MOVES_RE = re.compile(r"\bgit\s+(?:-C\s+\S+\s+)?(?:checkout|switch|reset|worktree)\b")
LOG_RE = re.compile(r"^(?:CHECK|make check)(?:\s+HEAD)?\s+([0-9a-f]{40}):?\s+exit\s*[:=]?\s*(-?\d+)\b", re.M)
HEX_RE = re.compile(r"(?<![0-9a-f])[0-9a-f]{7,40}(?![0-9a-f])")


def code_commits(tree, base, tip):
    """[(sha, committer time, is_code)] of BASE..TIP's first-parent non-merge commits, oldest first."""
    out = []
    for line in reportaudit.git(tree, "log", "--first-parent", "--no-merges", "--format=%H %ct",
                                f"{base}..{tip}").splitlines()[::-1]:
        sha, ct = line.split()
        paths = reportaudit.git(tree, "diff-tree", "--no-commit-id", "--name-only", "-r", sha).splitlines()
        out.append((sha, int(ct), any(reportaudit.covered(p) for p in paths)))
    return out


def job_time(job, which):
    t = job.get(which) if which == "started" else None
    t = t if isinstance(t, (int, float)) and not isinstance(t, bool) else job.get("submitted")
    return float(t) if isinstance(t, (int, float)) and not isinstance(t, bool) else None


def entry_rev(job):
    argv = job.get("argv") if isinstance(job.get("argv"), list) else None
    if argv is None or len(argv) == 1:
        try:
            argv = shlex.split(str(job.get("cmd") or (argv or [""])[0]))
        except ValueError:
            argv = []
    if len(argv) > 1 and Path(str(argv[0])).name == "entry.sh" and re.fullmatch(r"[0-9a-f]{40}", str(argv[1])):
        return str(argv[1])
    return None


def mjs_jobs():
    """Every MJS job record (`mjs ls -a --json`), or None when the client cannot be read."""
    out = checksummary.mjs_out("ls", "-a", "--json")
    try:
        data = json.loads(out) if out else None
    except ValueError:
        return None
    jobs = data.get("jobs") if isinstance(data, dict) else data
    return [j for j in jobs if isinstance(j, dict)] if isinstance(jobs, list) else None


def job_runs(jobs, revs, logs=None):
    """(runs, notes) from MJS job records: each run {rev, exit, submitted, started, job, source}; REVS the range's full SHAs.
    LOGS(job_id) returns a job's log text (default: `mjs logs ID`)."""
    logs = logs or (lambda jid: checksummary.mjs_out("logs", jid))
    runs, notes = [], []
    for job in jobs:
        cmd = str(job.get("cmd") or " ".join(map(str, job.get("argv") or [])))
        if job.get("state") != "done" or not MAKE_CHECK_RE.search(cmd):
            continue
        named = {r for tok in HEX_RE.findall(cmd) for r in revs if r.startswith(tok)}
        if not named:
            continue
        base = {"submitted": job.get("submitted"), "started": job.get("started"), "job": job.get("id"), "source": "mjs"}
        at = entry_rev(job)
        if not MOVES_RE.search(cmd):
            if at in revs and isinstance(job.get("exit"), int):
                runs.append({**base, "rev": at, "exit": job["exit"]})
            continue
        found = LOG_RE.findall(logs(job.get("id")) or "")
        for sha, code in found:
            if sha in revs:
                runs.append({**base, "rev": sha, "exit": int(code)})
        missing = sorted(named - {s for s, _ in found} - {at})
        if missing:
            notes.append(f"MJS job {job.get('id')} runs make check and names {', '.join(m[:10] for m in missing)} but its log "
                         "reports no `CHECK SHA exit N` line for it: unattributed, no pass")
    return runs, notes


def record_runs(tree, task, revs, jobs_by_id):
    """Runs from tools/checksummary.py records of TASK at the range's revisions (make check, exit 0 or not, clean tree)."""
    runs = []
    for p in checksummary.retained_files(tree, task):
        o = checksummary.parse_output(p, Path(p).read_text(errors="replace"), tree, None)
        if o["kind"] != "make check" or not o["recorded"] or str(o.get("dirty")) != "0" or o.get("failed_closed"):
            continue
        rev = checksummary.resolve(tree, o["rev"]) if o.get("rev") else None
        if rev not in revs or o.get("exit") is None:
            continue
        job = jobs_by_id.get(o.get("mjs_job")) or {}
        runs.append({"rev": rev, "exit": o["exit"], "submitted": job.get("submitted"), "started": job.get("started"),
                     "job": o.get("mjs_job"), "source": checksummary.rel(tree, p)})
    return runs


def evaluate(commits, runs, which="submitted"):
    """[(kind, sha, message)] for each failing code commit of COMMITS (code_commits()), from RUNS; kind late|missing|untimed."""
    code = [(sha, ct) for sha, ct, is_code in commits if is_code]
    green = {}
    for r in runs:
        if r.get("exit") == 0:
            green.setdefault(r["rev"], []).append(r)
    out = []
    for i, (sha, _ct) in enumerate(code):
        own = green.get(sha, [])
        if not own:
            out.append(("missing", sha, f"{sha[:10]} changes make-check inputs but has no green `make check` at its own SHA"))
            continue
        if i + 1 == len(code):
            continue
        nxt, nct = code[i + 1]
        timed = [(job_time(r, which), r) for r in own if job_time(r, which) is not None]
        if not timed:
            out.append(("untimed", sha, f"{sha[:10]} has a green `make check` ({describe(own[0])}) but no recorded start time, "
                        f"so it cannot show it started before {nxt[:10]} was committed {stamp(nct)}"))
            continue
        t, r = min(timed, key=lambda x: x[0])
        if t > nct:
            out.append(("late", sha, f"{sha[:10]}'s earliest green `make check` was {which} {stamp(t)} ({describe(r)}), after "
                        f"its first code descendant {nxt[:10]} was committed {stamp(nct)}"))
    return out


def describe(r):
    parts = [f"MJS {r['job']}" if r.get("job") else None, r.get("source") if r.get("source") != "mjs" else None]
    times = [f"{k} {stamp(r[k])}" for k in ("submitted", "started") if isinstance(r.get(k), (int, float))]
    return "; ".join(x for x in parts + times if x) or "unrecorded"


def stamp(t):
    return time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t))


def default_snapshot(tree, task):
    return Path(tree) / ".team" / f"commitgate-{checksummary.task_stem(task)}.txt"


def load_snapshot(path):
    data = json.loads(Path(path).read_text())
    return list(data.get("runs") or []), list(data.get("notes") or [])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--range", required=True, metavar="BASE..TIP")
    ap.add_argument("--tree", default=".")
    ap.add_argument("--task", help="servbot task id: its checksummary records count, and --save's default path")
    ap.add_argument("--jobs", metavar="FILE", help="read MJS evidence from a --save snapshot instead of the mjs client")
    ap.add_argument("--save", nargs="?", const="", metavar="FILE", help="write the evidence at the range's revisions")
    ap.add_argument("--time", choices=("submitted", "started"), default="submitted")
    a = ap.parse_args(argv)
    if ".." not in a.range:
        ap.error("--range takes BASE..TIP")
    tree = Path(a.tree).resolve()
    base, tip = a.range.split("..", 1)
    try:
        base, tip = (reportaudit.git(tree, "rev-parse", "--verify", x + "^{commit}").strip() for x in (base, tip or "HEAD"))
        commits = code_commits(tree, base, tip)
    except (ValueError, subprocess.SubprocessError) as error:
        print(f"commitgate: {error}", file=sys.stderr)
        return 2
    revs = {sha for sha, _ct, _c in commits}
    notes = []
    if a.jobs:
        runs, notes = load_snapshot(a.jobs)
        runs = [r for r in runs if r.get("rev") in revs]
        jobs = []
    else:
        jobs = mjs_jobs()
        if jobs is None:
            notes.append("no MJS client could be read and no --jobs snapshot was given: MJS evidence unchecked (fail closed)")
            jobs = []
        runs, more = job_runs(jobs, revs)
        notes += more
    if a.task:
        runs += record_runs(tree, a.task, revs, {j.get("id"): j for j in jobs})
    if a.save is not None:
        if not a.save and not a.task:
            ap.error("--save without FILE needs --task")
        path = Path(a.save) if a.save else default_snapshot(tree, a.task)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps({"range": f"{base}..{tip}", "saved": time.time(), "runs": runs, "notes": notes},
                                   indent=1) + "\n")
        print(f"commitgate: saved {len(runs)} run(s) to {path}")
    fails = evaluate(commits, runs, a.time)
    for kind, _sha, msg in fails:
        print(f"commitgate: FAIL {kind}: {msg}")
    for n in notes:
        print(f"commitgate: note: {n}")
    ncode = sum(1 for c in commits if c[2])
    count = lambda k: sum(1 for f in fails if f[0] == k)
    njobs = len({r["job"] for r in runs if r.get("source") == "mjs" and r.get("job")})
    nrec = sum(1 for r in runs if r.get("source") != "mjs")
    print(f"commitgate: {ncode} code commit(s) in {base[:10]}..{tip[:10]} ({len(commits) - ncode} documents-only exempt): "
          f"{ncode - len(fails)} pass, {len(fails)} fail ({count('late')} late, {count('missing')} missing, "
          f"{count('untimed')} untimed); evidence: {njobs} MJS job(s), {nrec} record(s); start = {a.time}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
