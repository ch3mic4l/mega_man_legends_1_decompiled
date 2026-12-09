#!/usr/bin/env python3
"""Build and submit a lane's standard gate job to MJS (m7-slmjs1; session-log review 2026-12-07 item 1d).

    .venv/bin/python tools/mjs/gate.py --task ID --kind commit|tip|final [--base BASE] [--rev REV] [--also CMD]... [--dry-run]

One command instead of a hand-built `tools/mjs/run.py` line (1,845 of those in a week, 109 jobs dead within 60 s from broken
commands). It submits the committed REV (default HEAD) through `tools/mjs/run.py REV --home-only -d` with honest sizes, a
`--key` that names task, kind, revision and a digest of the job script (the same plan at the same revision is the same job; a
changed BASE, `--also` or other-tip list is a new key, since MJS refuses one key with another command: `KeyConflict`;
m7-slmjs1fix1), and one bash script that runs
each check in order, keeps going after a failure and prints one `gate: <check>: PASS|FAIL (exit N)` line per check and a last
`gate: N/M passed` line; the job exits non-zero when any check failed.

Kinds (quick checks first, the long suites last: the 2026-12-01 evidence rule):
  commit  `make check` (configure, ninja, byte-compare; -c 4 -m 8G -t 1h). Submit it and keep working: do not park on it.
  tip     commit + `make pc-check`, `make hygiene`, `git diff --check BASE REV`, `claimslint --range BASE..REV --task ID`,
          `branchclash` against the integration branch and the other open lane branches (their SHAs are published to the
          mirror first and fetched in the job: a job clone holds only its own revision), the changed `tests/test_*.py` files
          present at REV with pytest (after `make expected`; a deleted test file is left out) and `make mergetests-range BASE=BASE` when the range touches `config/` or `tests/`
          ([C7]); -c 4 -m 12G -t 2h.
  final   tip + `make pc-test` and `make pc-san-test` (-c 8 -m 16G -t 4h).
`--also CMD` appends a brief's own check (runs after the kind's quick checks, before the long suites). `--dry-run` prints the
run.py command line and the job script and submits nothing (no publication either). `--priority N` passes MJS's priority.

Routing (m7-gatecode1): a tip or final gate whose REV has a code-only snapshot (its own, or the split snapshot of its split
digest: tools/mjs/codesnap.py) runs as two jobs. The CODE half (`run.py --code-only`: no disc data, so MJS may place it on the
farm) builds the code graph and runs the checks that read only code: `make pc-check`, `git diff --check`,
claimslint, branchclash and the pytest files `config/gate_pytest.tsv` classes `farm`. The HOME half (`--home-only`) keeps
everything that reads disc data, LOGO or is not classified: `make check` whole (byte-identical rebuild incl. the archives,
disc verify, -G tripwire, absrefs census), `make hygiene` (it reads LOGO's link script), the other pytest files, `make mergetests-range`, every `--also` command, `make pc-test` and
`make pc-san-test`. Without a snapshot, or with `--route home`, one home job runs everything (a `gate: route:` line says why).
A commit gate is `make check` alone, which needs the disc: it always runs home. The gate's verdict is PASS only when both halves
pass: `gate.py --verdict ID [ID]` prints the combined line from the jobs' logs.

Prints the MJS job id (`gate: job ID`), the waiter line and the `tools/checksummary.py record` lines to paste once the job is
finished. Exit 0 on a submit, 2 on a usage error or a failed submit.
"""
import argparse
import hashlib
import re
import shlex
import subprocess
import sys
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))

SIZES = {"commit": ("4", "8G", "1h"), "tip": ("4", "12G", "2h"), "final": ("8", "16G", "4h")}
PY = ".venv/bin/python"
WAKE = "/home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py"
# the full output goes to a file; the summary line checksummary reads (`make check: all N files byte-identical`) is printed first, then the
# tail without it (a plain `| tail` cut that line: 40 lines of absrefs notes follow it; job 261208-144308-1eac98), the status is make's
MAKE_CHECK = ('f="${TMPDIR:-/tmp}/gate-make-check.log"; make check >"$f" 2>&1; rc=$?; grep -E "^make check: all [0-9]+ files" "$f"; '
              'tail -n 30 "$f" | grep -v -E "^make check: all [0-9]+ files"; exit $rc')


def git(*args, check=True):
    r = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
    if check and r.returncode != 0:
        raise SystemExit(f"gate: git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip() if r.returncode == 0 else None


def slug(task):
    """`mml-m7-x-r1`, `m7-x-r1` or `m7-x r1` -> `m7-x-r1` (key and name safe)."""
    t = re.sub(r"\s+", "-", task.strip())
    t = t[4:] if t.startswith("mml-") else t
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]*", t):
        raise SystemExit(f"gate: --task {task!r}: expected an id such as mml-m7-NAME-rN")
    return t


def changed(base, rev):
    """Every path the range touches, deletions included (the mergetests trigger)."""
    return [p for p in (git("diff", "--name-only", base, rev) or "").splitlines() if p]


def deleted(base, rev):
    """The paths the range deletes (not at REV: never handed to pytest; m7-slmjs1fix1)."""
    return [p for p in (git("diff", "--name-only", "--diff-filter=D", base, rev) or "").splitlines() if p]


def other_tips(current):
    """[(name, sha)] of the integration branch and every other open lane branch present here (branchclash's list)."""
    import branchclash
    from branches import integration_branch
    names = [integration_branch()] + [b for b in branchclash.OPEN_BRANCHES if b != current]
    out = []
    for n in dict.fromkeys(names):
        sha = git("rev-parse", "--verify", "-q", f"refs/heads/{n}^{{commit}}", check=False)
        if sha:
            out.append((n, sha))
    return out


def steps(kind, task, base, rev, files, tips, also, gone=()):
    """[(check name, shell command)] for KIND at REV, quick checks first and the long suites last. FILES: the range's changed
    paths (deletions too); GONE: those deleted at REV (out of the pytest selection, still a mergetests trigger)."""
    out = [("make check", MAKE_CHECK)]
    if kind == "commit":
        return out + [(c, c) for c in also]
    out += [("make pc-check", "make pc-check 2>&1 | tail -n 30"),
            ("make hygiene", "make hygiene 2>&1 | tail -n 30"),
            ("git diff --check", f"git diff --check {base} {rev}"),
            ("claimslint", f"{PY} tools/claimslint.py --range {base}..{rev} --task {shlex.quote(task)}")]
    if tips:
        shas = [s for _n, s in tips]
        out.append(("branchclash",
                    f"git fetch -q --no-tags origin {' '.join(shas)} && {PY} tools/branchclash.py --base {base} "
                    f"--master {shas[0]} --branches {','.join(shas[1:]) or shas[0]}"))
    tests = sorted(p for p in files if re.fullmatch(r"tests/test_[^/]+\.py", p) and p not in set(gone))
    if tests:
        out.append(("pytest", f"make expected >/dev/null && {PY} -m pytest -q -n 4 {' '.join(tests)} 2>&1 | tail -n 30"))
    if any(p.startswith(("config/", "tests/")) for p in files):
        out.append(("make mergetests-range", f"make mergetests-range BASE={base} 2>&1 | tail -n 30"))
    out += [(c, c) for c in also]
    if kind == "final":
        out += [("make pc-test", "make pc-test 2>&1 | tail -n 40"),
                ("make pc-san-test", "make pc-san-test 2>&1 | tail -n 40")]
    return out


def script(checks):
    """One bash script: every check runs (pipefail), one verdict line each, a summary line, exit 1 if any failed."""
    lines = ["fail=0; n=0",
             'run() { n=$((n+1)); echo "gate: >>> $1"; if bash -o pipefail -c "$2"; then echo "gate: $1: PASS"; '
             'else e=$?; echo "gate: $1: FAIL (exit $e)"; fail=$((fail+1)); fi; }']
    lines += [f"run {shlex.quote(name)} {shlex.quote(cmd)}" for name, cmd in checks]
    lines.append('echo "gate: $((n-fail))/$n passed"; [ "$fail" -eq 0 ]')
    return "\n".join(lines)


def plan_digest(body):
    """12 hex digits of the job script: it holds BASE, the `--also` commands and the other tips' SHAs."""
    return hashlib.sha256(body.encode()).hexdigest()[:12]


# the code half's checks (each reads only tracked files, the venv, bin/ and the code graph a snapshot installs); anything else,
# `--also` commands included, is home: an unclassified check never leaves home
# (`make hygiene` stays home: tools/pc/untested_functional.py reads build/us/logo.ld, and LOGO is never in a code-only tree;
# measured MJS 261209-094201-466a6d)
CODE_CHECKS = ("make pc-check", "git diff --check", "claimslint", "branchclash")
CODE_BUILD = ("code build", 'ninja -j"$(( ${MJS_CPUS:-4} < 16 ? ${MJS_CPUS:-4} : 16 ))" 2>&1 | tail -n 20')
CODE_SIZE = ("4", "8G", "1h")
GATE_PYTEST = ROOT / "config" / "gate_pytest.tsv"


def farm_tests(path=GATE_PYTEST):
    """The pytest files config/gate_pytest.tsv classes `farm` (they pass in a game-free copy with no skips)."""
    out = set()
    for line in path.read_text().splitlines():
        cells = line.split("\t")
        if len(cells) >= 2 and cells[1] == "farm" and cells[0].startswith("tests/"):
            out.add(cells[0])
    return out


def split_routes(checks, farm=frozenset()):
    """(home checks, code checks): `make check` and every unclassified check stay home; a pytest check is split by file into the
    `farm` files (code) and the rest (home). The code half starts with the code build."""
    home, code = [], []
    for name, cmd in checks:
        if name in CODE_CHECKS:
            code.append((name, cmd))
        elif name == "pytest":
            files = cmd.split(" -n 4 ", 1)[1].split(" 2>&1", 1)[0].split()
            here = [f for f in files if f not in farm]
            away = [f for f in files if f in farm]
            if away:
                code.append(("pytest (code)", pytest_cmd(away)))
            if here:
                home.append(("pytest", pytest_cmd(here)))
        else:
            home.append((name, cmd))
    return home, ([CODE_BUILD, *code] if code else [])


def pytest_cmd(tests):
    return f"make expected >/dev/null && {PY} -m pytest -q -n 4 {' '.join(tests)} 2>&1 | tail -n 30"


def run_argv(kind, task, sha, body, half=None, priority=None):
    """run.py's argv for one job. HALF None: the single home job (today's key); "home"/"code": one half of a routed gate."""
    c, m, t = CODE_SIZE if half == "code" else SIZES[kind]
    name = f"mml-{task}-gate-{kind}" + (f"-{half}" if half else "")
    route = "--code-only" if half == "code" else "--home-only"
    extra = ["--priority", str(priority)] if priority is not None else []
    return [PY, "tools/mjs/run.py", sha, route, "-d", "-c", c, "-m", m, "-t", t, *extra, "-n", name,
            "--key", f"{name}-{sha[:12]}-{plan_digest(body)}", "--", "bash", "-c", body]


def plan(kind, checks, sha, route="auto", resolve=None, farm=None):
    """[(half, checks)] to submit and one `gate: route:` line. RESOLVE(sha) -> snapshot or None (codesnap.resolve)."""
    if kind == "commit":
        return [(None, checks)], "gate: route: home (a commit gate is make check, which reads the disc)"
    if route == "home":
        return [(None, checks)], "gate: route: home (--route home)"
    home, code = split_routes(checks, farm_tests() if farm is None else farm)
    if not code:
        return [(None, checks)], "gate: route: home (no code-only check in this gate)"
    import codesnap
    try:
        found = (resolve or (lambda r: codesnap.resolve(r, ROOT)))(sha)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        return [(None, checks)], f"gate: route: home (code-only snapshot unusable: {e})"
    if found is None:
        return [(None, checks)], ("gate: route: home (no code-only snapshot for this revision or its split digest; produce one: "
                                  "docs/mjs.md, \"Gate routing\")")
    if codesnap.needs_home(script(code)):
        return [(None, checks)], "gate: route: home (a code check names LOGO, whose data holds pictures)"
    return [("home", home), ("code", code)], f"gate: route: split (code half on the {found[2]} snapshot {found[0]})"


def job_verdicts(log):
    """{check: PASS|FAIL} and the (passed, total) summary from one gate job's log, None when it has no summary."""
    checks = {m[1]: m[2] for m in re.finditer(r"^gate: (.+): (PASS|FAIL)(?: \(exit \d+\))?$", log, re.M)}
    summary = re.findall(r"^gate: (\d+)/(\d+) passed$", log, re.M)
    return checks, (tuple(map(int, summary[-1])) if summary else None)


def combine(results):
    """RESULTS: [(job, state, exit, log)]. The combined verdict: PASS only when every job is done with exit 0, printed a
    summary and every check passed. Returns (exit code, lines)."""
    lines, ok, passed, total = [], True, 0, 0
    for job, state, rc, log in results:
        checks, summary = job_verdicts(log or "")
        good = state == "done" and rc == 0 and summary is not None and summary[0] == summary[1] \
            and all(v == "PASS" for v in checks.values())
        ok &= good
        if summary:
            passed, total = passed + summary[0], total + summary[1]
        lines.append(f"gate: job {job}: {state} exit {rc}; " + (f"{summary[0]}/{summary[1]} passed" if summary
                                                                else "no summary line (no verdict)"))
    lines.append(f"gate: combined: {passed}/{total} passed: {'PASS' if ok else 'FAIL'} ({len(results)} job(s))")
    return (0 if ok else 1), lines


def verdict(jobs):
    """`--verdict`: read each job's MJS record and log, print the combined verdict; exit 0 only when it is PASS."""
    import json
    results = []
    for job in jobs:
        st = subprocess.run(["mjs", "status", job, "--json"], capture_output=True, text=True, timeout=60)
        lg = subprocess.run(["mjs", "logs", job], capture_output=True, text=True, timeout=120)
        rec = json.loads(st.stdout) if st.returncode == 0 else {}
        results.append((job, rec.get("state", "unknown"), rec.get("exit"), lg.stdout if lg.returncode == 0 else ""))
    rc, lines = combine(results)
    print("\n".join(lines))
    return rc


def publish_tips(tips):
    """Put each other branch's SHA in the job mirror under a private ref (as run.py does for REV); a refused one is dropped
    with a note (the share's pre-push hook refuses, e.g., a tip that still tracks a `.team/` file)."""
    import run
    kept = []
    with run.submit_lock(run.SHARE):
        for name, sha in tips:
            try:
                run.publish(ROOT, run.SHARE / "mml.git", sha, "refs/mjs/" + uuid.uuid4().hex)
                kept.append((name, sha))
            except (OSError, subprocess.CalledProcessError, ValueError) as e:
                print(f"gate: note: branch {name} ({sha[:10]}) not published, left out of branchclash: {e}", file=sys.stderr)
    return kept


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--verdict", nargs="+", metavar="JOB", help="print the combined verdict of these gate jobs and exit")
    ap.add_argument("--task", help="the queue task id (mml-m7-NAME-rN)")
    ap.add_argument("--kind", choices=sorted(SIZES))
    ap.add_argument("--route", choices=("auto", "home"), default="auto",
                    help="auto (default): code-only checks of a tip/final gate on the code-only route when a snapshot exists")
    ap.add_argument("--priority", type=int, help="MJS --priority for the job(s)")
    ap.add_argument("--base", help="the task's BASE (required for tip and final)")
    ap.add_argument("--rev", default="HEAD", help="the committed revision to check (default HEAD)")
    ap.add_argument("--also", action="append", default=[], metavar="CMD", help="a brief's own extra check (repeatable)")
    ap.add_argument("--dry-run", action="store_true", help="print the command and the job script; submit nothing")
    a = ap.parse_args(argv)
    if a.verdict:
        return verdict(a.verdict)
    if not a.task or not a.kind:
        ap.error("--task and --kind are required (or --verdict JOB...)")
    task = slug(a.task)
    if a.kind != "commit" and not a.base:
        ap.error(f"--kind {a.kind} needs --base")
    sha = git("rev-parse", "--verify", a.rev + "^{commit}")
    base = git("rev-parse", "--verify", a.base + "^{commit}") if a.base else None
    if base and subprocess.run(["git", "merge-base", "--is-ancestor", base, sha], cwd=ROOT).returncode != 0:
        print(f"gate: --base {a.base} is not an ancestor of {sha[:10]}", file=sys.stderr)
        return 2
    if a.kind != "commit" and not a.dry_run and git("status", "--porcelain", "--untracked-files=no"):
        print("gate: note: uncommitted changes are not in the job (it checks the committed revision)", file=sys.stderr)
    files = changed(base, sha) if base else []
    gone = deleted(base, sha) if base else []
    tips = []
    if a.kind != "commit":
        tips = other_tips(git("rev-parse", "--abbrev-ref", "HEAD", check=False) or "")
        if not a.dry_run:
            tips = publish_tips(tips)
    checks = steps(a.kind, a.task, base, sha, files, tips, a.also, gone)
    halves, why = plan(a.kind, checks, sha, a.route)
    print(why)
    argvs = [(half, part, run_argv(a.kind, task, sha, script(part), half, a.priority)) for half, part in halves]
    if a.dry_run:
        print("gate: dry run, nothing submitted")
        for half, part, argv_run in argvs:
            print(shlex.join(argv_run[:-1]) + " \\\n  " + shlex.quote(argv_run[-1]))
            for name, _cmd in part:
                print(f"gate: check {name}" + (f" [{half}]" if half else ""))
        return 0
    jobs = []
    for half, part, argv_run in argvs:
        r = subprocess.run(argv_run, cwd=ROOT, stdin=subprocess.DEVNULL, text=True, stdout=subprocess.PIPE)
        sys.stdout.write(r.stdout or "")
        job = (r.stdout or "").strip().splitlines()[-1:] if r.returncode == 0 else []
        if r.returncode != 0 or not job or not re.fullmatch(r"[A-Za-z0-9][\w.-]*", job[0]):
            print(f"gate: submit failed (run.py exit {r.returncode}); nothing to wait on"
                  + (f"; already submitted: {' '.join(j for j, _h, _p in jobs)}" if jobs else ""), file=sys.stderr)
            return 2
        jobs.append((job[0], half, part))
        print(f"gate: job {job[0]} ({a.kind}{', ' + half + ' half' if half else ''}, {sha[:10]}, {len(part)} checks)")
    ids = " ".join(j for j, _h, _p in jobs)
    if a.kind == "commit":
        print("gate: keep working; collect it before the tip gate (tools/commitgate.py --collect-only)")
    else:
        print(f"gate: wait: servbot job launch --kind local --task {a.task} -- python3 {WAKE} {ids}")
    if len(jobs) > 1:
        print(f"gate: verdict: {PY} tools/mjs/gate.py --verdict {ids}  (PASS only when both halves pass)")
    for job, _half, part in jobs:
        for name, _cmd in part:
            print(f"gate: record: {PY} tools/checksummary.py record --task {a.task} --check {shlex.quote(name)} "
                  f"--mjs-job {job} --rev {sha}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
