#!/usr/bin/env python3
"""Run tools/reportlint.py as an MJS job, with the `.team/` text it reads staged read-only (docs/mjs.md, "Report lint in MJS").

    reportlint_job.py REPORT --brief BRIEF [--tree T] [--pre-review] [--rev SHA] [--head SHA] [--linter REV] [--wait] [--dry-run]

1. `reportlint.py --list-inputs` (its own discovery code) names the files outside git the lint reads.
2. Guard: each must be a small text file (.md .txt .log .out, at most 64 MiB, 256 MiB in all, no NUL byte) under a `.team/` folder,
   nothing under disks/ extract/ assets/. Lane links into ~/MML1/.team resolve to guarded real text; other links are refused.
   Absolute host evidence from changed documents outside .team is omitted, listed in job.json's `unchecked_evidence`, and
   printed by the job as `reportlint-job: unchecked [V1] PATH ...` notes (never a pass); such a log that is not a file on the
   host, and other unsafe inputs (a report's own Evidence line outside .team among them), are refused (exit 2, `MJS GAP`),
   never staged (m7-toolcarry8).
3. The files are copied, under their absolute paths, into ONE folder `~/.cache/mml-tmp/reportmjs/<key>/reportlint-<key>/`
   (with job.json and the in-job entry, tools/mjs/reportlint_entry.py), the tree's branches and HEAD are published to
   /mjs/repos/mml.git as ONE ref, `refs/mjs/reportlint-<key>`, with at most one push (a bundle commit whose parents are
   those commits: tools/mjs/mirrorpush.py, m7-mirrorpush1), and ONE job is submitted (`--input` = that folder; no
   `--home-only`, no /opt/mml/entry.sh, no disc). In the job the entry rebuilds the main worktree and the lane worktree at their
   own paths, puts the staged files back where they were, and runs reportlint there with the same arguments.
4. Without --wait: prints the job id; a detached waiter deletes the staging folder when the job ends. With --wait: waits with
   mjswake.py (no polling loop), prints reportlint's output from the job log, deletes the staging folder, exits with reportlint's
   exit code (2 when the job ended before reportlint ran). The verdict is the job log's `reportlint-job: exit=N` line, never
   MJS's job state or exit: the job exits 0 once the lint gave a verdict, findings included (m7-lintverdict1, so MJS does not
   rerun a farm verdict at home), and a job that ended `done` with no exit line is a job failure (2), never a pass. The folder is deleted only when MJS confirms the job done, failed or
   cancelled; an unknown state (a failed waiter or status read, `lost`) keeps it and prints where it is. A failed submit that
   reused an earlier submission's folder, or that may have reached MJS, reads the key's jobs back first (same key, same job).
   The job is a plain image job: `--image TAG` plus the staged `--input`, neither `--portable` nor `--home-only` (MJS ruling
   2026-12-02 22:2x: it needs the mml-job image's Python and /mjs/repos, so MJS places it where that image runs).

--linter REV runs reportlint as committed at REV of the helper's own repository (it must know `--path-root`); the default is
the helper's own HEAD, so master's helper (Servbot's pre-review gate) runs master's reportlint, a lane's helper the lane's. --head SHA rebuilds the lane with its branch at SHA (to replay a run recorded at an earlier
HEAD; the other branches stay as they are now). The key hashes the staged files, the arguments and every published sha: the same submission returns
the same job (MJS --key), never a second copy.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(HERE)]

import checksummary  # noqa: E402
import filenames  # noqa: E402
import mjs_priority  # noqa: E402
import reportlint  # noqa: E402
import rowproof  # noqa: E402

STAGE_ROOT = Path.home() / ".cache/mml-tmp/reportmjs"
WAKE = Path(os.environ.get("MJS_WAKE") or Path.home() / "mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py")
SUFFIXES = (".md", ".txt", ".log", ".out")
MAX_FILE = 64 << 20
MAX_TOTAL = 256 << 20
FORBIDDEN = ("disks", "extract", "assets")
SHARED_TEAM = Path.home() / "MML1/.team"
JOB_FACTS_NAME = "jobfacts.json"
MAX_JOBFACTS_BYTES = 1 << 20
MAX_JOB_LOG_BYTES = 64 << 10
MAX_LOG_LINE_BYTES = 4096
JOB_FACTS_WORKERS = 16
JOB_FACTS_BATCH_THRESHOLD = 8
ACTIVE_STATES = ("queued", "starting", "running")
INACTIVE_STATES = ("done", "failed", "cancelled", "lost")
FORBIDDEN_TEXT_RE = re.compile(r"(?:^|[/\s\"'=:(])(?:disks|extract|assets)/|\.chd\b|MEGAMAN_LEGENDS", re.I)
_STAGED_FACTS = {}
# How the job's commits reach the mirror: 2 = one bundle commit under the job's one ref (tools/mjs/mirrorpush.py). It is in
# job.json and so in the key: a submission in this form never reuses the ref or the job of an older one-ref-per-branch one.
PUBLISH_FORMAT = 2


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


def guard_job_facts(raw_bytes, existing_total=0):
    """Guard serialized jobfacts.json bytes: small, within MAX_TOTAL, no NUL byte, no disc-data paths."""
    size = len(raw_bytes)
    if size > MAX_JOBFACTS_BYTES or size > MAX_FILE:
        raise Refused(f"{JOB_FACTS_NAME}: {size} bytes, over the {MAX_JOBFACTS_BYTES} cap")
    if existing_total + size > MAX_TOTAL:
        raise Refused(f"the inputs pass the {MAX_TOTAL}-byte cap in all at {JOB_FACTS_NAME}")
    if b"\0" in raw_bytes:
        raise Refused(f"{JOB_FACTS_NAME}: holds a NUL byte (not text)")
    try:
        text = raw_bytes.decode("utf-8")
    except UnicodeDecodeError as error:
        raise Refused(f"{JOB_FACTS_NAME}: not valid UTF-8 ({error})") from error
    if FORBIDDEN_TEXT_RE.search(text):
        raise Refused(f"{JOB_FACTS_NAME}: contains a forbidden disc-data path")


def job_facts_digest(snapshot):
    """Hash the semantic content of SNAPSHOT (everything except captured_at) for the MJS job key."""
    body = {"format": snapshot["format"], "jobs": snapshot["jobs"]}
    return hashlib.sha256(json.dumps(body, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest()


def serialize_job_facts(snapshot):
    return (json.dumps(snapshot, indent=1, sort_keys=True) + "\n").encode("utf-8")


def _safe_log_line(line):
    if "\0" in line:
        return False
    if len(line.encode("utf-8")) > MAX_LOG_LINE_BYTES:
        return False
    if FORBIDDEN_TEXT_RE.search(line):
        return False
    return True


def _extract_log_lines(log_text, quotes):
    """Return (log_state, lines) for LOG_TEXT against QUOTES, guarding line content and byte caps."""
    if not log_text or not log_text.strip():
        return "empty", []
    if not quotes:
        return "ok", []
    kept = []
    kept_set = set()
    used_bytes = 0
    log_lines = log_text.splitlines()
    for quote in quotes:
        matched_any = False
        matched_safe = False
        for line in log_lines:
            if quote not in line:
                continue
            matched_any = True
            if not _safe_log_line(line):
                continue
            if line in kept_set:
                matched_safe = True
                break
            line_bytes = len(line.encode("utf-8")) + 1
            if used_bytes + line_bytes > MAX_JOB_LOG_BYTES:
                return "cut", []
            kept.append(line)
            kept_set.add(line)
            used_bytes += line_bytes
            matched_safe = True
            break
        if matched_any and not matched_safe:
            return "cut", []
    return "ok", kept


def _batch_status_index(client):
    """One `mjs ls -a --json` lookup -> {id: record} dict of unique IDs, or None when unavailable.
    Any ID appearing more than once in the batch is ambiguous and omitted so it takes the same
    single-status lookup path as a missing ID (never picking either record from the batch)."""
    try:
        r = subprocess.run([*client, "ls", "-a", "--json"], capture_output=True, text=True,
                           stdin=subprocess.DEVNULL, timeout=30)
    except (OSError, subprocess.TimeoutExpired):
        return None
    if r.returncode != 0:
        return None
    try:
        data = json.loads(r.stdout)
    except ValueError:
        return None
    jobs = data.get("jobs") if isinstance(data, dict) else data
    if not isinstance(jobs, list):
        return None
    index = {}
    dups = set()
    for j in jobs:
        if not isinstance(j, dict):
            continue
        jid = j.get("id")
        if type(jid) is not str:
            continue
        if jid in dups:
            continue
        if jid in index:
            del index[jid]
            dups.add(jid)
        else:
            index[jid] = j
    return index


def _validate_status_record(raw, jid):
    """Validate one MJS status record for JID: every read field (id, state, active, exit) must be present,
    have its exact type, and agree with the scheduler state. Returns (state, exit) or None."""
    if not isinstance(raw, dict):
        return None
    if "id" not in raw or type(raw["id"]) is not str or raw["id"] != jid:
        return None
    if "state" not in raw or type(raw["state"]) is not str or raw["state"] not in rowproof.MJS_STATES:
        return None
    state = raw["state"]
    if "active" not in raw or type(raw["active"]) is not bool:
        return None
    active = raw["active"]
    if active is not (state in ACTIVE_STATES):
        return None
    if "exit" not in raw:
        return None
    ex = raw["exit"]
    if ex is not None and type(ex) is not int:
        return None
    if state == "done" and ex is None:
        return None
    if active and ex is not None:
        return None
    return state, ex


def _fetch_one_job_fact(jid, quotes, client, preloaded=None):
    """Query MJS once for JID's status (using PRELOADED from batch ls when present) and (if final) its log."""
    if preloaded is not None:
        raw = preloaded
    else:
        try:
            st = subprocess.run([*client, "status", jid, "--json"], capture_output=True, text=True,
                                stdin=subprocess.DEVNULL, timeout=30)
        except (OSError, subprocess.TimeoutExpired):
            return {"status": "unavailable", "record": None, "log_state": "not_read", "log_lines": []}
        if st.returncode != 0:
            return {"status": "unavailable", "record": None, "log_state": "not_read", "log_lines": []}
        try:
            raw = json.loads(st.stdout)
        except ValueError:
            return {"status": "unavailable", "record": None, "log_state": "not_read", "log_lines": []}
        if raw is None:
            return {"status": "unknown", "record": None, "log_state": "not_read", "log_lines": []}
    validated = _validate_status_record(raw, jid)
    if validated is None:
        return {"status": "unavailable", "record": None, "log_state": "not_read", "log_lines": []}
    state, ex = validated
    record = {"id": jid, "state": state, "exit": ex}
    if state not in rowproof.FINAL_STATES or type(ex) is not int:
        return {"status": "record", "record": record, "log_state": "not_final", "log_lines": []}
    try:
        lg = subprocess.run([*client, "logs", jid], capture_output=True, text=True,
                            stdin=subprocess.DEVNULL, timeout=30)
    except (OSError, subprocess.TimeoutExpired):
        return {"status": "record", "record": record, "log_state": "unreadable", "log_lines": []}
    if lg.returncode != 0:
        return {"status": "record", "record": record, "log_state": "unreadable", "log_lines": []}
    log_state, log_lines = _extract_log_lines(lg.stdout, quotes)
    return {"status": "record", "record": record, "log_state": log_state, "log_lines": log_lines}


def collect_job_facts(lines, brief_text, *, client=None, now=None):
    """Collect one snapshot of all MJS jobs cited by rowproof in LINES under BRIEF_TEXT (one call per lint)."""
    cited = rowproof.cited_jobs(lines, brief_text)
    captured_at = float(time.time() if now is None else now)
    if not cited:
        return {"format": rowproof.SNAPSHOT_FORMAT, "captured_at": captured_at, "jobs": {}}
    cmd = list(checksummary.mjs_client() if client is None else client)
    if not cmd or shutil.which(cmd[0]) is None:
        jobs = {jid: {"status": "unavailable", "record": None, "log_state": "not_read", "log_lines": []}
                for jid in cited}
        return {"format": rowproof.SNAPSHOT_FORMAT, "captured_at": captured_at, "jobs": jobs}
    batch = _batch_status_index(cmd) if len(cited) >= JOB_FACTS_BATCH_THRESHOLD else None
    workers = min(JOB_FACTS_WORKERS, len(cited))
    if workers <= 1:
        jobs = {jid: _fetch_one_job_fact(jid, quotes, cmd, batch.get(jid) if batch else None)
                for jid, quotes in cited.items()}
    else:
        with ThreadPoolExecutor(max_workers=workers) as pool:
            futs = [(jid, pool.submit(_fetch_one_job_fact, jid, quotes, cmd, batch.get(jid) if batch else None))
                    for jid, quotes in cited.items()]
            jobs = {jid: fut.result() for jid, fut in futs}
    snapshot = {"format": rowproof.SNAPSHOT_FORMAT, "captured_at": captured_at, "jobs": jobs}
    return rowproof.validate_snapshot(snapshot)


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
    first = report.read_text(errors="replace").splitlines()[0:1]
    named = reportlint.WORKTREE_LINE_RE.match(first[0]) if first else None
    tree = (Path(os.path.abspath(a.tree)) if a.tree else
            Path(named.group(1)).expanduser() if named else reportlint.find_tree(report))
    if tree is None:
        raise Refused(f"no git tree for {report} (give --tree DIR)")
    extra = [x for x in (a.head, a.rev) if x]
    inputs = reportlint.list_inputs(report, brief, tree, revisions=extra)
    # Only explicitly absolute evidence cited by changed documents is omitted.
    # Relative evidence, attachments and release results still face the guard.
    text = report.read_text()
    omitted = set(reportlint.changed_doc_evidence(text, tree, report, extra, absolute_only=True))
    # A path the report's own Evidence lines cite too stays an input, so the guard names it (lane3carry6 review P3 #2).
    cited = set(reportlint.evidence_paths(text, tree))
    omitted = {p for p in omitted if ".team" not in p.parts and p not in cited}
    for p in sorted(omitted):
        if not p.is_file():     # a mistyped or deleted log: no note may stand for it (m7-toolcarry8, lane3carry6 P3 #2)
            raise Refused(f"{p}: cited as evidence by a changed document and not a file on the host; fix the citation")
    inputs = [p for p in inputs if p not in omitted]
    aliases = {}
    resolved = []
    for p in inputs:
        real = Path(os.path.realpath(p))
        if real != p:
            if (".team" not in p.parts[:-1] or p.suffix not in SUFFIXES or SHARED_TEAM not in real.parents
                    or any(x in FORBIDDEN for x in p.parts + real.parts)):
                raise Refused(f"{p}: reached through a symlink ({real})")
            aliases[str(p)[1:]] = str(real)[1:]
            p = real
        resolved.append(p)
    inputs = list(dict.fromkeys(resolved))
    guard(inputs)
    inputs_total = sum(p.stat().st_size for p in inputs)
    brief_text = brief.read_text(errors="replace") if brief else ""
    facts = collect_job_facts(reportlint.report_lines(text), brief_text)
    facts_bytes = serialize_job_facts(facts)
    guard_job_facts(facts_bytes, inputs_total)
    facts_sha = job_facts_digest(facts)
    _STAGED_FACTS[facts_sha] = facts_bytes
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
           "files": [str(p)[1:] for p in inputs] + list(aliases), "aliases": aliases,
           "unchecked_evidence": sorted(map(str, omitted)),
           "job_facts": JOB_FACTS_NAME, "job_facts_sha256": facts_sha}
    job["publish"] = PUBLISH_FORMAT
    settle(job)         # before the key: the same key is the same publication record and the same bundle commit
    digest = hashlib.sha256(json.dumps(job, sort_keys=True).encode())
    for p in inputs:
        digest.update(p.read_bytes())
    key = digest.hexdigest()[:20]
    job["ref"] = "refs/mjs/reportlint-" + key
    return job, inputs, key


def stage(job, inputs, key, job_facts=None):
    """(the staging folder (one --input), fresh) filled: entry.py, job.json, jobfacts.json (read-only, when job declares
    job_facts), files/<absolute path>. FRESH is False when an earlier submission's complete folder is reused: a job of
    that submission may still need it (m7-reportmjs1fix1)."""
    try:
        extra_names = (job["job_facts"],) if job.get("job_facts") else ()
        for name in (*job.get("files", ()), *inputs, *job.get("aliases", {}), *job.get("aliases", {}).values(), *extra_names):
            filenames.check(name)
    except filenames.NameTooLong as e:
        raise Refused(f"{e}; nothing submitted") from e
    folder = STAGE_ROOT / key / f"reportlint-{key}"
    if (folder / "job.json").is_file():
        return folder, False    # the same key: the same bytes, perhaps still waited on by a queued job (a retried --wait)
    if folder.exists():
        shutil.rmtree(folder)
    (folder / "files").mkdir(parents=True)
    for p in inputs:
        dest = folder / "files" / str(p)[1:]
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, dest)
    for alias, real in job.get("aliases", {}).items():
        dest = folder / "files" / alias
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(folder / "files" / real, dest)
    if job.get("job_facts"):
        raw = serialize_job_facts(job_facts) if job_facts is not None else _STAGED_FACTS.get(job.get("job_facts_sha256"))
        if raw is None:
            raise Refused("staged job facts payload missing; nothing submitted")
        facts_dest = folder / job["job_facts"]
        facts_dest.write_bytes(raw)
        os.chmod(facts_dest, 0o444)
    shutil.copyfile(HERE / "reportlint_entry.py", folder / "entry.py")
    (folder / "job.json").write_text(json.dumps(job, indent=1, sort_keys=True) + "\n")     # last: marks the folder complete
    return folder, True


def settle(job, required=None, must=None, also=None, stats=None):
    """Decide, before the key and with no push, what the job's one ref is meant to hold, and record it as job["bundle"]
    (tools/mjs/mirrorpush.py `decide`; m7-mirrorpush1fix1): every planned branch of job["heads"] as kept (name, sha) or
    excluded (name, sha, the pre-push hook's reason), and the bundle's parents. The job's entry checks its fetched commit
    against this record, so a branch missing by mistake is an MJS GAP there, never a branch quietly left out.
    The defaults are a report lint's (and a census's): HEAD and the tree's own branch must be accepted (Refused
    otherwise); the linter revision is a parent too, shown to the hook in publish_bundle (the tree may not hold it yet)."""
    import mirrorpush
    import run  # tools/mjs/run.py: the share, as every MML submit uses it
    own = job.get("branch")
    required = [own] if required is None and own else (required or [])
    must = {"HEAD": job["head"]} if must is None else must
    also = {"the linter revision": job["linter"]} if also is None else also
    try:
        job["bundle"] = mirrorpush.decide(job["tree"], run.SHARE, job["heads"], required, must, also, stats)
    except mirrorpush.PublishError as error:
        raise Refused(f"{error}; nothing submitted") from error
    job["bundle"]["late"] = {label: sha for label, sha in also.items()
                             if sha not in must.values() and sha not in job["heads"].values()}
    return job["bundle"]


def publish_bundle(job, stats=None, other=None):
    """Publish what job["bundle"] (settle) says under the job's ONE private ref, with at most one push
    (tools/mjs/mirrorpush.py: the hook's check ran locally in settle, outside the submit lock; no push at all when the
    mirror holds the commits already). A parent the tree did not hold then (the linter revision, from the repository
    OTHER, default the helper's own) is brought and shown to the hook now: Refused when it refuses. -> the names of the
    branches the record excludes: the job sees no such branch and prints each one."""
    import mirrorpush
    import run  # tools/mjs/run.py: the share and its lock, as every MML submit uses them
    record = job.get("bundle")
    if not isinstance(record, dict):
        raise Refused("the job has no publication record (settle did not run); nothing submitted")
    try:
        for sha in record["late"].values():
            mirrorpush.bring(job["tree"], sha, other or ROOT)       # the linter is the helper's own revision
        mirrorpush.push(job["tree"], run.SHARE, job["ref"], record["parents"], run.submit_lock, stats, record["late"])
    except mirrorpush.PublishError as error:
        raise Refused(f"{error}; nothing submitted") from error
    return sorted(record["excluded"])


def excluded_notes(job, prefix):
    """One stderr note per branch the record excludes, with the hook's reason (the job's output names it too)."""
    for name, left in sorted(job["bundle"]["excluded"].items()):
        print(f"{prefix}: note: refs/heads/{name} {left['sha']} not published (the share's pre-push hook refused it: "
              f"{left['reason']}); the job sees no such branch and says so", file=sys.stderr)


def publish(job):
    """publish_bundle, with a note per branch left out. -> the image tag."""
    import run
    publish_bundle(job)
    excluded_notes(job, "reportlint-job")
    return run.image_tag()


def submit(folder, key, image, name):
    command = f'exec /opt/venv/bin/python "$MJS_INPUTS/{folder.name}/entry.py" "$MJS_INPUTS/{folder.name}"'
    # A plain image job (MJS ruling 2026-12-02 22:2x): it needs the mml-job image's Python and /mjs/repos, so neither --portable
    # (jobs that need no particular image) nor --home-only (no disc here); --image and the staged --input decide its placement.
    # Short, and it gates a reviewer: REPORT_LINT, above the default (m7-mjsdefprio1)
    args = ["mjs", "run", "-d", "-c", "1", "-m", "2G", "-t", "45m", "--priority", str(mjs_priority.REPORT_LINT),
            "--image", image, "-n", name,
            "--key", "mml-reportlint-" + key, "--input", str(folder), "--", "bash", "-c", command]
    filenames.check_inputs(args)
    out = subprocess.run(args, capture_output=True, text=True)
    if out.returncode != 0:
        raise Refused("mjs run failed: " + (out.stderr or out.stdout).strip())
    words = out.stdout.split()
    if not words:
        raise Refused("mjs run printed no job id")
    return words[-1]


# The states after which MJS reads a job's inputs no more. "lost" is left out on purpose: whether MJS runs a lost job again
# is not this helper's to know, so its inputs stay (m7-reportmjs1fix1, review P2 #1).
TERMINAL = ("done", "failed", "cancelled")


def status(job_id):
    """`mjs status --json` as a dict, or None when it cannot be read (the command fails or prints no JSON)."""
    try:
        out = subprocess.run(["mjs", "status", job_id, "--json"], capture_output=True, text=True)
        return json.loads(out.stdout) if out.returncode == 0 else None
    except (OSError, ValueError):
        return None


def ended(job_id):
    """JOB_ID's state when MJS confirms it is over (TERMINAL and active is False), else None: unknown means not over."""
    st = status(job_id)
    if (isinstance(st, dict) and type(st.get("id")) is str and st["id"] == job_id
            and type(st.get("state")) is str and st["state"] in TERMINAL
            and type(st.get("active")) is bool and st["active"] is False):
        return st["state"]
    return None


def jobs_with_key(key):
    """[job id] MJS holds under `mml-reportlint-KEY` (finished ones too), or None when the list or any record in it
    cannot be read (non-dict entry, missing/non-string `key`, or matching key without a usable non-empty string `id`)."""
    try:
        out = subprocess.run(["mjs", "ls", "-a", "--json"], capture_output=True, text=True)
        jobs = json.loads(out.stdout) if out.returncode == 0 else None
    except (OSError, ValueError):
        return None
    if isinstance(jobs, dict):
        jobs = jobs.get("jobs")
    if not isinstance(jobs, list):
        return None
    target = "mml-reportlint-" + key
    matches = []
    for j in jobs:
        if not isinstance(j, dict) or type(j.get("key")) is not str:
            return None
        if j["key"] != target:
            continue
        jid = j.get("id")
        if type(jid) is not str or not jid.strip():
            return None
        matches.append(jid)
    return matches


def release(job_ids, folder):
    """Delete FOLDER's staging root only when every job in JOB_IDS is confirmed over; else keep it and say where it is.
    True when deleted."""
    root = Path(folder).parent
    if job_ids is not None and all(ended(j) for j in job_ids):
        shutil.rmtree(root, ignore_errors=True)
        return True
    which = ", ".join(job_ids) if job_ids else "a job of this key"
    print(f"reportlint-job: note: {which} has no confirmed end (done/failed/cancelled); the staged inputs stay in {root}: "
          f"delete that folder once `mjs status` says the job ended (the next submit's sweep does it)", file=sys.stderr)
    return False


def wait(job_id):
    """Block until JOB_ID is terminal (mjswake.py: one waiter, no polling loop of ours). -> the waiter's exit code (not a
    status: release() reads the state back from MJS itself)."""
    try:
        return subprocess.run([sys.executable, str(WAKE), job_id], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL).returncode
    except OSError:
        return None


def result(job_id):
    """(reportlint's output lines, its exit code or None) from the job log: the code is the `reportlint-job: exit=N` line's
    N, whatever MJS says of the job (its entry exits 0 on a verdict, findings included: m7-lintverdict1); no such line after
    `reportlint-job: begin` is None, a job failure, even for a job MJS calls done."""
    log = subprocess.run(["mjs", "logs", job_id], capture_output=True, text=True).stdout.splitlines()
    begin = next((i for i, x in enumerate(log) if x.strip() == "reportlint-job: begin"), None)
    end = next((i for i, x in enumerate(log) if x.startswith("reportlint-job: exit=")), None)
    if begin is None or end is None or end < begin:
        return log[-40:], None
    return log[begin + 1:end], int(log[end].split("=", 1)[1])


def cleanup(job_id, folder):
    """Wait for the job to end, then delete its staging folder only on a confirmed end (MJS copies inputs at start and again
    on a retry); a failed waiter or an unreadable status keeps it."""
    wait(job_id)
    release([job_id], folder)


def sweep():
    """Delete leftover staging folders whose job MJS confirms is over (a waiter that died, a host restart); others stay."""
    for marker in STAGE_ROOT.glob("*/job-id"):
        job_id = marker.read_text().strip()
        if job_id and ended(job_id):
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
            excluded_notes(job, "reportlint-job")
            for p in inputs:
                print(f"reportlint-job: input {p}")
            return 0
        STAGE_ROOT.mkdir(parents=True, exist_ok=True)
        sweep()
        folder, fresh = stage(job, inputs, key)
        submitting = False
        try:
            image = publish(job)
            name = a.name or "mml-reportlint-" + Path(a.report).name.removesuffix("-report.md")[:40]
            submitting = True
            job_id = submit(folder, key, image, name)
        except BaseException:
            if fresh and not submitting:
                shutil.rmtree(folder.parent, ignore_errors=True)     # this call made it and submitted nothing: nobody reads it
            else:
                # a reused folder (an earlier submit's job may still need it) or a submit that may have reached MJS: the
                # same key is the same job, so read the key's jobs back and delete only when every one is over
                release(jobs_with_key(key), folder)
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
    release([job_id], folder)
    print("\n".join(lines))
    if rc is None:
        print(f"reportlint-job: job {job_id} ended before reportlint ran ({(status(job_id) or {}).get('reason')})", file=sys.stderr)
        return 2
    return rc


if __name__ == "__main__":
    sys.exit(main())
