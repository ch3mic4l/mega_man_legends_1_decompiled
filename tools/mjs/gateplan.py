#!/usr/bin/env python3
"""Gate plans: one record of every job a gate (or tip test) needs, and the one combined verdict over exactly that record
(m7-gatecode1fix1; review of m7-gatecode1 r1, finding 1).

A routed gate is several jobs (a home half, a code half, host-run function batches). A verdict read from a free list of job
IDs could PASS on the code half alone, on a repeated ID or on halves of another revision. So the submitter writes a PLAN
before it submits anything and fills in each job ID as its submit returns:

    {"version": 1, "plan": PLAN, "task": TASK, "kind": KIND, "rev": SHA, "route": "...", "complete": true|false,
     "halves": [{"half": "home"|"code"|"suite"|"single", "key": MJS_KEY, "checks": [NAME, ...], "job": ID|null}, ...,
                {"half": "functest", "host": true, "checks": [...], "result": {"exit": N, "line": "pc-functest MJS: ..."}}]}

PLAN is 12 hex digits of SHA-256 over (task, kind, rev, each half's name and job script), so the same plan at the same
revision is the same plan (and, with run.py's key, the same MJS jobs). Every MJS half's script prints a first line
`gate: plan PLAN task TASK kind KIND rev SHA half HALF` (`header`), then `gate: <check>: PASS|WARN|FAIL` lines and `gate: N/M passed`.

`evaluate(plan, fetch)` is PASS (exit 0) only when the plan is complete, has at least one half, its halves are distinct, every
MJS half has its own job ID (no ID twice), and for each half: the MJS record has that ID and the half's key, is `done` with exit
0, its log carries the half's exact header line (task, kind, revision, plan and half) and exactly the half's checks, each PASS or authorized WARN,
and a warning-counted `gate: N/N passed` line with N the number of checks; a host half has exit 0 and a strict PASS line naming the plan's
revision. A half that failed is FAIL (exit 1); a plan that is incomplete, has a missing or repeated job, or a half still
running or unreadable is NO VERDICT (exit 2). Never PASS on part of a plan.
"""
import hashlib
import json
import sys
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import filenames  # noqa: E402
import gateresult  # noqa: E402
PLANS = ROOT / ".team" / "gate-plans"
VERSION = 1
HALVES = ("single", "home", "code", "suite", "functest", "functest-san")   # suite: a final gate's suites (m7-homeshrink1)
RUNNING = ("queued", "starting", "running")
FUNCTEST_PASS = r"pc-functest MJS(?: QUICK)?: PASS \((\d+) checks, (\d+) function\(s\)(?:; .*)?; rev ([0-9a-f]{40})\)"


def plan_id(task, kind, rev, scripts):
    """12 hex digits over the plan's identity: SCRIPTS [(half, script text)] (the header is not part of it)."""
    body = json.dumps([task, kind, rev, [[h, s] for h, s in scripts]], sort_keys=True)
    return hashlib.sha256(body.encode()).hexdigest()[:12]


def header(plan, task, kind, rev, half):
    return f"gate: plan {plan} task {task} kind {kind} rev {rev} half {half}"


def new(task, kind, rev, route, halves, plan):
    """A plan record. HALVES: [(half, key or None, [check names], host)]; no job yet, not complete."""
    out = {"version": VERSION, "plan": plan, "task": task, "kind": kind, "rev": rev, "route": route, "complete": False,
           "halves": []}
    for half, key, checks, host in halves:
        h = {"half": half, "checks": list(checks)}
        if host:
            h.update(host=True, result=None)
        else:
            h.update(key=key, job=None)
        out["halves"].append(h)
    return out


def path_for(rec, root=None):
    base = (Path(root) / ".team" / "gate-plans") if root else PLANS
    return base / filenames.cap(f"{rec['task']}-{rec['kind']}-{rec['rev'][:12]}-{rec['plan']}", ".json", limit=filenames.CAP - len(".tmp"))


def save(rec, path):
    """Write REC atomically (a temporary sibling, then a rename)."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + ".tmp")
    tmp.write_text(json.dumps(rec, indent=1, sort_keys=True) + "\n")
    tmp.replace(path)
    return path


def load(path):
    rec = json.loads(Path(path).read_text())
    if not isinstance(rec, dict) or rec.get("version") != VERSION:
        raise ValueError(f"{path}: not a gate plan of version {VERSION}")
    return rec


def job_lines(log):
    """(header lines, {check: [PASS|FAIL, ...]}, [(passed, total)]) from one job's log."""
    heads = re.findall(r"^gate: plan .+$", log, re.M)
    checks = {}
    for m in gateresult.STEP.finditer(log):
        checks.setdefault(m[1], []).append(m[2])
    sums = [(int(m[1]), int(m[2])) for m in gateresult.TOTAL.finditer(log)]
    return heads, checks, sums


# m7-snapchain2: run.py's plain fallback (--code-only / --code-portable with no code-only snapshot at submit time) runs another
# command than the snapshot route, so it submits under KEY + PLAIN_SUFFIX (MJS refuses one key with two commands). A plan names
# the snapshot route's key; an MJS record under either form is the plan's job.
PLAIN_SUFFIX = "-plain"


def plain_key(key):
    """The MJS key of the plain fallback route for caller key KEY."""
    return key + PLAIN_SUFFIX


def key_matches(recorded, planned):
    """True when an MJS job's RECORDED key is the PLANNED key or its plain-fallback form."""
    return recorded is not None and planned is not None and recorded in (planned, plain_key(planned))


def judge_job(rec, h, record, log):
    """(state, line) for one MJS half: state PASS, FAIL or WAIT (no verdict)."""
    job, want = h["job"], header(rec["plan"], rec["task"], rec["kind"], rec["rev"], h["half"])
    label = f"gate: {h['half']} half {job}"
    if not isinstance(record, dict) or record.get("id") != job:
        return "WAIT", f"{label}: no MJS record (no verdict)"
    if not key_matches(record.get("key"), h["key"]):
        return "WAIT", f"{label}: key {record.get('key')!r} is not the plan's {h['key']!r} (no verdict)"
    state, rc = record.get("state"), record.get("exit")
    if state in RUNNING or record.get("active"):
        return "WAIT", f"{label}: {state} (no verdict yet)"
    heads, checks, sums = job_lines(log or "")
    if heads != [want]:
        return "WAIT", f"{label}: {state} exit {rc}; plan line {heads[:1] or 'missing'} is not `{want}` (no verdict)"
    n = len(h["checks"])
    if set(checks) != set(h["checks"]) or any(len(v) != 1 for v in checks.values()):
        failed = sorted(c for c, v in checks.items() if "FAIL" in v)
        if failed:
            return "FAIL", f"{label}: {state} exit {rc}; FAIL: {', '.join(failed)}"
        missing = sorted(set(h["checks"]) - set(checks))
        return ("FAIL" if state == "done" or rc not in (None, 0) else "WAIT"), \
            f"{label}: {state} exit {rc}; checks differ from the plan (missing: {', '.join(missing) or '-'})"
    warnings = gateresult.warning_count(log)
    if warnings is None or list(checks) != h["checks"]:
        return "FAIL", f"{label}: invalid warnings or checks out of order"
    failed = sorted(c for c, v in checks.items() if v == ["FAIL"])
    ok = state == "done" and rc == 0 and not failed and sums == [(n, n)]
    line = f"{label}: {state} exit {rc}; " + (f"{sums[-1][0]}/{sums[-1][1]} passed" if sums else "no summary line")
    if warnings:
        line += f", {warnings} WARN"
    if ok:
        return "PASS", line
    if failed or state in ("done", "failed") or rc not in (None, 0):
        return "FAIL", line + (f"; FAIL: {', '.join(failed)}" if failed else "")
    return "WAIT", line + " (no verdict)"


def judge_host(rec, h):
    r = h.get("result")
    label = f"gate: {h['half']} half (host)"
    if not isinstance(r, dict):
        return "WAIT", f"{label}: no result (no verdict)"
    m = re.fullmatch(FUNCTEST_PASS, str(r.get("line") or ""))
    if r.get("exit") == 0 and m and m[3] == rec["rev"] and int(m[1]) >= 1:
        return "PASS", f"{label}: {r['line']}"
    if r.get("exit") == 1:
        return "FAIL", f"{label}: exit 1; {r.get('line')}"
    return "WAIT", f"{label}: exit {r.get('exit')}; {r.get('line')} (no verdict)"


def evaluate(rec, fetch):
    """REC: a plan record. FETCH(job) -> (MJS record dict or None, log text). Returns (exit code, lines): 0 PASS, 1 FAIL,
    2 NO VERDICT."""
    lines, states = [], []
    halves = rec.get("halves") or []
    names = [h.get("half") for h in halves]
    jobs = [h.get("job") for h in halves if not h.get("host")]
    problems = []
    if not rec.get("complete"):
        problems.append("the plan is incomplete (a submit did not return; partial submission)")
    if not halves:
        problems.append("the plan has no half")
    if len(set(names)) != len(names) or any(n not in HALVES for n in names):
        problems.append(f"halves {names} are not distinct known halves")
    if "single" in names and len(names) != 1:
        problems.append("a single-job plan has other halves")
    if any(j is None for j in jobs):
        problems.append("a half has no job ID")
    if len(set(j for j in jobs if j)) != len([j for j in jobs if j]):
        problems.append("one job ID is named for two halves")
    warnings = 0
    for h in halves:
        if h.get("host"):
            st, line = judge_host(rec, h)
        elif h.get("job"):
            record, log = fetch(h["job"])
            st, line = judge_job(rec, h, record, log)
            warnings += gateresult.warning_count(log or "") or 0
            if (isinstance(record, dict) and record.get("id") == h["job"] and record.get("key") == h["key"]
                    and record.get("state") == "failed" and record.get("exit") == 0
                    and re.search(r"work folder could not (?:all )?be copied back", str(record.get("reason")), re.I)):
                lines.append(f"gate: {h['half']} half {h['job']}: copy-back stop after a PASSing command")
        else:
            st, line = "WAIT", f"gate: {h.get('half')} half: never submitted (no verdict)"
        states.append(st)
        lines.append(line)
    lines += [f"gate: plan problem: {p}" for p in problems]
    total = sum(len(h.get("checks") or []) for h in halves)
    tag = f"plan {rec.get('plan')} {rec.get('kind')} {str(rec.get('rev'))[:10]}, {len(halves)} half(s)"
    if "FAIL" in states:
        rc, word = 1, "FAIL"
    elif problems or "WAIT" in states:
        rc, word = 2, "NO VERDICT"
    else:
        rc, word = 0, "PASS"
    suffix = f", {warnings} WARN" if warnings else ""
    lines.append(f"gate: combined: {word} ({tag}; {total} checks{suffix})")
    return rc, lines


def mjs_fetch(job):
    """The live FETCH: `mjs status JOB --json` and `mjs logs JOB` (None / '' when unreadable)."""
    import subprocess
    try:
        st = subprocess.run(["mjs", "status", job, "--json"], capture_output=True, text=True, timeout=60)
        lg = subprocess.run(["mjs", "logs", job], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.SubprocessError):
        return None, ""
    try:
        record = json.loads(st.stdout) if st.returncode == 0 else None
    except ValueError:
        record = None
    return record, (lg.stdout if lg.returncode == 0 else "")
