#!/usr/bin/env python3
"""The reviewer range-lint batch as ONE MJS job, run and COLLECTED for the reviewer (m7-revlintbatch1, RETRO1216-Q1 (a), user 2026-12-16).

    revlint_job.py REPORT --tree TREE --out FILE [--review ID] [--base REV --head REV] [--wait S] [--route auto|code|plain] [--dry-run]
    revlint_job.py REPORT --tree TREE --resolve [--base REV --head REV]

Servbot runs this (`config/servbot.yaml` `review_rangelint`, a detached run: the dispatch pass never waits on it) on its first pass after the
coder's `servbot done` (m7-retrotool34, retro 2026-12-18 #3: a review waits on the task and its pre-review check passed), else at review
dispatch, with `{out}` = `<Servbot data dir>/reviewlint/<review>.rangelint.txt`. The reviewer reads that file and runs no lint of its own
except where the file shows an `MJS GAP:` line for it (docs/lane-rules.md, "Lean reviews"); while it is PENDING the review prompt names
one waiter on the job id of the PENDING note (`review_rangelint_wait`: mjswake.py JOB).

1. Range: --base/--head, else the report's review range (its `Review range:` field, else the first line that says "review range" and holds
   `A..B`: the same range the review brief names; a fix round's report names the fix round's range). Both ends resolve to full SHAs in
   TREE now: HEAD is the coder's tip at dispatch.
2. ONE MJS job (`tools/mjs/run.py HEAD ... --key mml-revlint-<review>-<BASE sha>-<HEAD sha>`: a re-dispatch of the same
   resolved range returns the same job, never a second copy; a moved BASE or HEAD is a new key, m7-revlintbatch1fix3).
   Route (farm-first): `--code-portable` (the lints read only tracked files, git history, the venv and, for tablecheck, the code
   build: no disc), so MJS may place it on the farm; when HEAD has no code-only snapshot yet, the plain route
   (`--game-data`, run.py's default; it may run anywhere too). The job builds the code graph (`ninja`) only when the range changes
   src/, include/ or config/ (tablecheck reads the built ELFs), then runs each lint of LINTS between `revlint: >>> NAME` and
   `revlint: <<< NAME exit=N` lines.
3. While the job runs FILE says `state: PENDING: MJS job ID ...`. One `mjs wait ID --timeout S` (no polling loop), then `mjs logs ID`:
   FILE gets, per lint, its exit code and verdict word and its last TAIL lines (with an `N lines cut` note), written whole.
4. Never silent: a range that cannot be read, a failed submit, a job that ended failed/lost/cancelled, a wait that timed out, a lint
   missing from the log, a lint that exited without a verdict (not its findings exit, or a crash: FINDINGS_EXIT, FATAL_MARKERS), or a
   build-dependent lint (NEEDS_BUILD) after a planned code build that failed or left no result is an `MJS GAP: ...` line in FILE;
   so is a job log whose `revlint: plan base=... head=...` line names another range than the one requested (or has none).
5. `--resolve` (m7-revlintbatch1fix2, review P2): print only `revlint-range: BASE_SHA HEAD_SHA`, the range step 1 resolves now (the
   same review_range(), no second resolver), and exit 0; an unresolvable range prints its `MJS GAP:` line and exits 3. Servbot runs it
   (`review_rangelint.identity`) before it reuses an earlier run, so a named end that moved (`B..candidate`, a symbolic BASE) starts a
   new run even when the report's bytes and the checkout's HEAD did not change; no reuse when it fails.
6. Re-adoption (m7-revlintcollect1): when FILE is still the PENDING note of a job submitted for the SAME key (Servbot ran this command
   again at its start because a dispatcher stop or a reboot killed the collector), that job is collected: no second submit, and the
   wait is what is left of WAIT since its first submit. A file of another key (a moved range) submits as usual.
Exit: 0 collected (every lint section read; findings are a result, not a failure), 3 not collected (an `MJS GAP:` for the whole batch),
2 usage. Servbot records the job id (`revlint-job: MJS job ID`) only on exit 0, so a later dispatch collects again (same key, same job).
"""
import argparse
import datetime
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(HERE)]

import mjs_priority  # noqa: E402
import rangebase  # noqa: E402

PY = ".venv/bin/python"
# The batch: exactly the reviewer lints of docs/lane-rules.md "Lean reviews", over BASE..HEAD. (name, command template)
LINTS = (
    ("extentlint", PY + " tools/extentlint.py --range {base} {head}"),
    ("xdeclcheck", PY + " tools/xdeclcheck.py --base {base} --head {head}"),
    ("devicelint", PY + " tools/devicelint.py --range {base} {head}"),
    ("tablecheck", PY + " tools/tablecheck.py --range {base} {head}"),
    ("routelint", PY + " tools/routelint.py --range {base} {head}"),
    ("git diff --check", "git diff --check {base} {head}"),
    ("mergeloss", PY + " tools/mergeloss.py --range {base}..{head}{integration}"),
)
# The code build tablecheck reads (its ELFs); only when the range changes code (a docs/tools range needs none). A code-only snapshot
# installs build.ninja; the plain route's checkout has none until configure.py writes it (`make`'s own first step; live proof MJS
# 261216-091105-875766: `ninja: error: loading 'build.ninja'`).
BUILD = ('{ [ -f build.ninja ] || ' + PY + ' configure.py --version us; } 2>&1 | tail -n 20 && '
         'ninja -j"$(( ${MJS_CPUS:-2} < 16 ? ${MJS_CPUS:-2} : 16 ))" 2>&1 | tail -n 20')
BUILD_PATHS = ("src", "include", "config")
TAIL = 60
# -c/-m/-t: lints only (single-threaded Python), or with the code build (gate.py CODE_SIZES: a portable code build takes up to ~25 min)
SIZE = {False: ("2", "4G", "30m"), True: ("4", "8G", "45m")}
WAIT = 3600
ID_RE = re.compile(r"^\d{6}-\d{6}-[0-9a-f]{6}$")
SHA_RE = re.compile(r"^[0-9a-f]{7,40}$")
NO_SNAPSHOT = "code-only snapshot missing"
# The exit that means "ran and found something": `git diff --check` exits 2 on whitespace errors (128 fatal, 129 usage); the Python lints
# exit 1 on findings (2 usage). Any other nonzero exit is a gap.
FINDINGS_EXIT = {"git diff --check": 2}
# A findings-exit run that is really a crash: Python exits 1 on an uncaught exception, and routelint ends a failed git call with
# `SystemExit("routelint: git ...")` (exit 1, the same code as its findings).
FATAL_MARKERS = (re.compile(r"^Traceback \(most recent call last\):"), re.compile(r"^routelint: git "), re.compile(r"^fatal: "))
# The lints that read the code build (tablecheck: build/us/main.elf and the overlay ELFs, tools/tablecheck.py ~:1557 derives its overlay
# set from them, so a missing ELF is a clean early return). A planned build that failed or left no result makes them a gap.
NEEDS_BUILD = ("tablecheck",)


class Gap(Exception):
    """A reason the batch cannot be collected: one `MJS GAP:` line."""


TIME_FMT = "%Y-%m-%d %H:%M:%S %z"


def now():
    return datetime.datetime.now().astimezone().strftime(TIME_FMT)


def adopted(out, key):
    """(job, route, submitted) when FILE is still the PENDING note of a job this script submitted for the same key (m7-revlintcollect1: Servbot
    re-adopts a run whose collector a dispatcher stop or a reboot killed by running this command again), else None. The job is reused, never
    submitted a second time, and the wait counts from its first submit."""
    try:
        text = Path(out).read_text(errors="replace")
    except OSError:
        return None
    m = re.search(r"^MJS job: (\S+) \(key (\S+); route (.*)\)$", text, re.M)
    s = re.search(r"^state: PENDING: MJS job (\S+) submitted (\d{4}-\d\d-\d\d \d\d:\d\d:\d\d [+-]\d{4})", text, re.M)
    if not (m and s and ID_RE.match(m.group(1)) and m.group(2) == key and s.group(1) == m.group(1)):
        return None
    return m.group(1), m.group(3), s.group(2)


def write_whole(path, text):
    """Write by a temporary file and a rename: a reader sees the old text or the new, never half."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(f"{path.name}.{os.getpid()}.tmp")
    tmp.write_text(text)
    os.replace(tmp, path)


def rev(tree, r):
    p = subprocess.run(["git", "rev-parse", "--verify", "--quiet", r + "^{commit}"], cwd=tree, capture_output=True, text=True)
    return p.stdout.strip() if p.returncode == 0 and p.stdout.strip() else None


def report_range(report):
    """(BASE, TIP) as written in the report: its `Review range:` field, else its first "review range" line with `A..B` (reportlint's own
    readers, so the batch lints the range the review brief names)."""
    import reportlint
    text = Path(report).read_text(errors="replace")
    f = reportlint.field_range(reportlint.report_lines(text))
    return f[0] if f else reportlint.report_range(text)


def review_range(tree, report=None, base=None, head=None):
    """(BASE sha, HEAD sha). Explicit ends win; else the report's range. A missing or unresolvable end raises Gap."""
    if not (base and head):
        if not report:
            raise Gap("no --base/--head and no report to read the review range from")
        try:
            got = report_range(report)
        except OSError as e:
            raise Gap(f"cannot read the report {report} ({e.strerror or e}): no review range")
        if not got:
            raise Gap(f"the report {report} names no review range (`BASE..TIP` on a `Review range:` line or a line that says "
                      "\"review range\")")
        base, head = base or got[0], head or got[1]
    b, h = rev(tree, base), rev(tree, head)
    if not b or not h:
        raise Gap(f"git cannot resolve {base if not b else head} in {tree}")
    return b, h


def key_for(review, base, head):
    """Both resolved ends: moving only BASE (same HEAD, same report bytes) is a new range and must not get the old keyed job back
    (m7-revlintbatch1fix3)."""
    return f"mml-revlint-{review}-{base}-{head}"


def needs_build(tree, base, head):
    p = subprocess.run(["git", "diff", "--quiet", base, head, "--", *BUILD_PATHS], cwd=tree)
    return p.returncode != 0


def integration_side(tree, base, head):
    """` --integration SHA` for mergeloss: the merges the integration branch brought into the range are not this task's. "" when the range
    merged none in; "" with a note on stderr when git cannot tell: every merge is then read (m7-mergeguard20a)."""
    try:
        side = rangebase.integration_parent(tree, base, head)
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as e:
        print(f"revlint-job: note: the integration side of {base[:10]}..{head[:10]} is unknown, every merge is read: {e}", file=sys.stderr)
        side = None
    return f" --integration {side}" if side else ""


def job_body(base, head, build, integration=""):
    """The job's bash script: every lint runs (a failing one does not stop the rest); the job exits 0 once all have run."""
    lines = [f"echo 'revlint: plan base={base} head={head} build={'yes' if build else 'no'}'",
             f"git cat-file -e {base}^{{commit}} 2>/dev/null || git fetch -q --no-tags origin {base} || true"]
    if build:
        lines.append(f"echo 'revlint: >>> code build'; bash -o pipefail -c {shlex.quote(BUILD)}; echo \"revlint: <<< code build exit=$?\"")
    for name, cmd in LINTS:
        c = cmd.format(base=base, head=head, integration=integration)
        lines.append(f"echo {shlex.quote('revlint: >>> ' + name)}; {c} 2>&1; echo \"revlint: <<< {name} exit=$?\"")
    lines.append("echo 'revlint: end'; exit 0")
    return "\n".join(lines)


def submit_argv(head, key, name, body, route, build=True):
    c, m, t = SIZE[build]
    argv = [sys.executable, str(HERE / "run.py"), head]
    argv += ["--code-portable"] if route == "code" else []
    return argv + ["-d", "-c", c, "-m", m, "-t", t, "--priority", str(mjs_priority.REPORT_LINT), "-n", name, "--key", key,
                   "--", "bash", "-c", body]


def run_cmd(argv, timeout=None):
    """(exit, stdout, stderr); an OSError or a timeout is exit 127/124."""
    try:
        p = subprocess.run(argv, cwd=ROOT, capture_output=True, text=True, stdin=subprocess.DEVNULL, timeout=timeout)
        return p.returncode, p.stdout, p.stderr
    except OSError as e:
        return 127, "", str(e)
    except subprocess.TimeoutExpired:
        return 124, "", f"timed out after {timeout} s"


def submit(head, key, name, body, route="auto", build=True):
    """(job id, route used). The code-portable route first (farm-first); the plain route when HEAD has no code-only snapshot."""
    routes = ["code", "plain"] if route == "auto" else [route]
    why = ""
    for r in routes:
        rc, out, err = run_cmd(submit_argv(head, key, name, body, r, build))
        ids = [x.strip() for x in out.splitlines() if ID_RE.match(x.strip())]
        if rc == 0 and ids:
            if r == "code" and "mjs-submit: no code-only snapshot for " in err:
                return ids[-1], f"plain after: no code-only snapshot for {head[:10]}"
            return ids[-1], ("code-portable" if r == "code" else "plain (--game-data)") + (f" after: {why}" if why else "")
        last = (err.strip() or out.strip() or f"exit {rc}").splitlines()[-1][:300]
        if r == "code" and NO_SNAPSHOT in err + out and len(routes) > 1:
            why = f"no code-only snapshot for {head[:10]}"
            continue
        raise Gap(f"the submit failed (run.py exit {rc}{', no job id printed' if rc == 0 else ''}): {last}")
    raise Gap("the submit printed no job id")


def wait(job, seconds):
    """`mjs wait JOB --timeout S` once (0 done, 1 failed/cancelled/lost, 124 still active) -> its exit code."""
    rc, _, _ = run_cmd(["mjs", "wait", job, "--timeout", str(seconds)], timeout=seconds + 120)
    return rc


def state(job):
    import json
    rc, out, _ = run_cmd(["mjs", "status", job, "--json"], timeout=120)
    try:
        d = json.loads(out) if rc == 0 else {}
    except ValueError:
        d = {}
    return d.get("state") or "unknown", d.get("reason")


def logs(job):
    rc, out, err = run_cmd(["mjs", "logs", job], timeout=300)
    if rc != 0:
        raise Gap(f"`mjs logs {job}` failed (exit {rc}): {(err.strip() or 'no output').splitlines()[-1][:200]}")
    return out


def verdict(name, rc, lines):
    """Verdict: "clean" (exit 0), "findings" (the lint's own findings exit, FINDINGS_EXIT, with no FATAL_MARKERS line), else None: a fatal,
    usage or signal exit (git 128/129, a Python traceback, routelint's `SystemExit("routelint: git ...")`) is a gap, never findings
    (m7-revlintbatch1fix1: `git diff --check` exit 128 `fatal: bad object` was read as findings by its output alone)."""
    if rc == 0:
        return "clean"
    if rc == FINDINGS_EXIT.get(name, 1) and not any(m.search(x) for x in lines for m in FATAL_MARKERS):
        return "findings"
    return None


def parse(log):
    """{name: (exit, [lines])} of the sections in a job log, and whether the `revlint: end` line was seen."""
    found, cur, buf = {}, None, []
    end = False
    for line in log.splitlines():
        m = re.match(r"^revlint: >>> (.+)$", line)
        if m:
            cur, buf = m.group(1), []
            continue
        m = re.match(r"^revlint: <<< (.+) exit=(-?\d+)$", line)
        if m and cur == m.group(1):
            found[cur] = (int(m.group(2)), buf)
            cur = None
            continue
        if line.strip() == "revlint: end":
            end = True
            continue
        if cur is not None:
            buf.append(line)
    return found, end


def planned_build(log):
    """True/False from the job's `revlint: plan ... build=yes|no` line; None when the log has none."""
    m = re.search(r"^revlint: plan .*\bbuild=(yes|no)\b", log, re.M)
    return None if m is None else m.group(1) == "yes"


def planned_range(log):
    """(base, head) from the job's `revlint: plan base=... head=...` line; None when the log has none."""
    m = re.search(r"^revlint: plan base=(\S+) head=(\S+)", log, re.M)
    return None if m is None else (m.group(1), m.group(2))


def collect(log, tail=TAIL, base=None, head=None):
    """(text, gaps): one summary line per lint, then each lint's last TAIL lines. A lint without a section or without a verdict is a gap.
    With base and head: a log whose plan line names another range (or none) raises Gap; its results are not this range's
    (m7-revlintbatch1fix3)."""
    if base or head:
        got = planned_range(log)
        if got is None:
            raise Gap(f"the job log has no plan line: cannot tell which range it linted (requested {base}..{head})")
        if got != (base, head):
            raise Gap(f"the job log is for {got[0]}..{got[1]}, not the requested {base}..{head} (a reused job of another range): "
                      "its results are not this range's")
    found, _end = parse(log)
    summary, body, gaps = [], [], []
    planned = planned_build(log)
    build_bad = None
    if "code build" in found and found["code build"][0] != 0:
        build_bad = f"exit {found['code build'][0]}"
    elif planned and "code build" not in found:
        build_bad = "no result in the job log"
    elif planned is None and "code build" not in found:
        build_bad = "the job log has no plan line (cannot tell whether the build ran)"
    if build_bad:
        summary.append(f"code build: {build_bad} (the build-dependent lints {', '.join(NEEDS_BUILD)} are gaps)")
    for name, _cmd in LINTS:
        if name not in found:
            g = f"MJS GAP: {name}: no result in the job log (the job ended before it ran): run it yourself"
            summary.append(g)
            gaps.append(g)
            continue
        rc, lines = found[name]
        v = verdict(name, rc, lines)
        if build_bad and name in NEEDS_BUILD:
            g = f"MJS GAP: {name}: prerequisite build failed (code build: {build_bad}; exit {rc} not trusted): run it yourself"
            summary.append(g)
            gaps.append(g)
        elif v is None:
            g = f"MJS GAP: {name}: exit {rc}, no verdict (a fatal, usage, signal or setup error in the job): run it yourself"
            summary.append(g)
            gaps.append(g)
        else:
            summary.append(f"{name}: exit {rc} ({v})")
        cut = max(0, len(lines) - tail)
        body.append(f"--- {name} (exit {rc}, {len(lines)} line(s)) ---")
        if cut:
            body.append(f"[{cut} lines cut; the first {cut} of {len(lines)}: `mjs logs JOB` has them all]")
        body += lines[cut:]
    if "code build" in found:
        rc, lines = found["code build"]
        body.append(f"--- code build (exit {rc}, {len(lines)} line(s)) ---")
        body += lines[-20:]
    return "\n".join(summary) + "\n\n" + "\n".join(body) + "\n", gaps


def header(review, report, base, head, job=None, key=None, route=None):
    h = [f"reviewer range-lint batch for {review or '-'} (report {report or '-'})", f"range: {base}..{head}"]
    if job:
        h.append(f"MJS job: {job} (key {key}; route {route})")
    h.append("lints: " + ", ".join(n for n, _ in LINTS) + " (docs/lane-rules.md \"Lean reviews\")")
    return "\n".join(h) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("report", nargs="?")
    ap.add_argument("--tree", default=".")
    ap.add_argument("--out", help="the collected file (Servbot: {out}); required except with --resolve")
    ap.add_argument("--review", help="the review's id (Servbot: {review}); default the report's stem")
    ap.add_argument("--base")
    ap.add_argument("--head")
    ap.add_argument("--wait", type=int, default=WAIT, help=f"seconds to wait for the job (default {WAIT})")
    ap.add_argument("--route", choices=("auto", "code", "plain"), default="auto")
    ap.add_argument("--dry-run", action="store_true", help="print the range, key and job script; submit nothing")
    ap.add_argument("--resolve", action="store_true", help="print `revlint-range: BASE HEAD` (full SHAs, resolved now) and exit: Servbot's "
                    "reuse identity (review_rangelint.identity); exit 3 with an MJS GAP line when the range cannot be resolved")
    a = ap.parse_args(argv)
    if a.resolve:
        try:
            b, h = review_range(Path(a.tree).resolve(), a.report, a.base, a.head)
        except Gap as e:
            print(f"MJS GAP: the range-lint batch: {e}")
            return 3
        print(f"revlint-range: {b} {h}")
        return 0
    if not a.out:
        ap.error("--out is required (except with --resolve)")
    review = a.review or (Path(a.report).name.removesuffix("-report.md") if a.report else "range")
    out = Path(a.out)
    tree = Path(a.tree).resolve()
    base = head = job = key = route = None

    def gap(why):
        text = (header(review, a.report, base or "?", head or "?", job, key, route)
                + f"state: NOT COLLECTED at {now()}\nMJS GAP: the range-lint batch: {why}; the reviewer runs the range lints as its brief says\n")
        write_whole(out, text)
        print(text, end="")
        return 3

    try:
        base, head = review_range(tree, a.report, a.base, a.head)
    except Gap as e:
        return gap(str(e))
    key = key_for(review, base, head)
    build = needs_build(tree, base, head)
    body = job_body(base, head, build, integration_side(tree, base, head))
    if a.dry_run:
        print(f"revlint-job: dry run range={base}..{head} key={key}\n{body}")
        return 0
    prior = adopted(out, key)
    if prior:   # a re-adopted run (Servbot restarted this command after its collector died): the job it already submitted, no second submit
        job, route, submitted = prior
        print(f"revlint-job: MJS job {job} key={key} route={route}", flush=True)
        write_whole(out, header(review, a.report, base, head, job, key, route)
                    + f"state: PENDING: MJS job {job} submitted {submitted}; re-adopted {now()} (no second submit); "
                    + "this file gets the collected results when it ends\n")
        try:
            spent = (datetime.datetime.now().astimezone() - datetime.datetime.strptime(submitted, TIME_FMT)).total_seconds()
        except ValueError:
            spent = 0
        left = max(1, int(a.wait - max(0, spent)))
    else:
        write_whole(out, header(review, a.report, base, head) + f"state: PENDING: submitting the MJS job (key {key}) since {now()}\n")
        try:
            job, route = submit(head, key, ("mml-revlint-" + review)[:60], body, a.route, build)
        except Gap as e:
            return gap(str(e))
        print(f"revlint-job: MJS job {job} key={key} route={route}", flush=True)
        write_whole(out, header(review, a.report, base, head, job, key, route)
                    + f"state: PENDING: MJS job {job} submitted {now()}; this file gets the collected results when it ends\n")
        left = a.wait
    w = wait(job, left)
    if w == 124:
        return gap(f"MJS job {job} still running after the {a.wait} s wait (read `mjs logs {job}` once it ends, or a later dispatch collects it)")
    st, reason = state(job)
    if st != "done":
        return gap(f"MJS job {job} ended {st}" + (f" ({reason})" if reason else "") + f" (mjs wait exit {w})")
    try:
        text, gaps = collect(logs(job), base=base, head=head)
    except Gap as e:
        return gap(str(e))
    full = (header(review, a.report, base, head, job, key, route) + f"state: COLLECTED at {now()} ({len(gaps)} lint gap(s))\n\n" + text)
    write_whole(out, full)
    print(full, end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
