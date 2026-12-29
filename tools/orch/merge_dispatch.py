"""Host MJS caller for a merge's whole-file pytest parts. No scheduler inside workers."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import redirect_stdout
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import tempfile

import merge_parts as parts
from mjs_job import AdmissionUnavailable, PRIORITY, WAKE, accepted, call, collect, poll_file, reject_red, status, submit


def checked(*args):
    return call(list(args), capture_output=True, timeout=150, check=True).stdout


def recover(text):
    rows = [json.loads(line[7:]) for line in text.splitlines() if line.startswith("mt-row ")]
    return parts.read_rows(rows, False)


def reconcile(files, prior, text, success):
    old, done = parts.read_rows(prior, False)
    selected, current = recover(text)
    if any(n.split("::")[0] not in files for n in selected | old):
        raise ValueError("foreign node")
    if selected.intersection(done):
        raise ValueError("repeated node")
    if success and old - done.keys() - selected:
        raise ValueError("changed collection")
    selected.update(old)
    done.update(current)
    missing = sorted(selected - done.keys())
    absent = sorted(set(files) - {n.split("::")[0] for n in selected})
    if success:
        if missing or absent:
            raise ValueError("not run: " + " ".join(absent + missing))
        if re.findall(r"^mt-complete (.*)$", text, re.M) != [str(len(done))]:
            raise ValueError("missing completion verdict")
    return [["selected", sorted(selected)], *done.values()], absent + missing


def terminal(record, job, key):
    if (not isinstance(record, dict) or record.get("id") != job or record.get("key") != key
            or record.get("active") is not False):
        raise ValueError("wrong or active job " + job)
    state = record.get("state", "unknown")
    if state == "done" and type(record.get("exit")) is int and record["exit"] == 0:
        return True
    if state == "cancelled":
        reason = record.get("reason")
        detail = f" ({reason})" if reason and reason != "cancelled" else ""
        raise ValueError(f"{job} cancelled{detail}")
    if state == "lost" or state == "failed" and (
            record.get("exit") in (137, 143) or re.search(
                "time limit|timeout|killed|exit code (137|143)", record.get("reason") or "", re.I)):
        return False
    raise ValueError(job + " " + state + " " + str(record.get("reason")))


def part_key(identity, index, payload, retry, replay):
    # The rehearsal checks out a historical target. Never share its receipts.
    fields = [identity, index, payload]
    if not replay:
        fields.append("production")
    return "mml-mergetests-" + hashlib.sha256(json.dumps(fields).encode()).hexdigest() + f"-{retry}"


class PartFailure(ValueError):
    def __init__(self, job, message, jobs=(), *, deferred=False):
        super().__init__(message)
        self.deferred = deferred
        self.job = job
        self.jobs = tuple(jobs) if jobs else ((job,) if job else ())


def replacement(key):
    # Only keys confirmed ended by --rerun are replaced. Repeated requests
    # against the same hold are idempotent, including after a caller restart.
    for old in os.environ.get("MML_ORCH_PART_RERUN", "").split(","):
        if old == key:
            key = "mml-mergetests-" + hashlib.sha256(key.encode()).hexdigest()
    return key


def stage_checkpoint(folder, prior):
    if not prior:
        return "", []
    payload = json.dumps(prior, separators=(",", ":")).encode()
    digest = hashlib.sha256(payload).hexdigest()
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"merge-{digest}.json"
    with tempfile.NamedTemporaryFile(dir=folder, delete=False) as tmp:
        tmp.write(payload)
    Path(tmp.name).chmod(0o644)
    Path(tmp.name).replace(path)
    return digest, ["--merge-checkpoint", str(path)]


def run_part(index, files, identity, runner, log, replay, products="", submitted=None,
             prior=None, folder=None, force="0"):
    rev, base, target, task, attempt = identity
    interpreter = sys.executable if "MML_ORCH_MJS_RUN" in os.environ else str(Path.cwd()/".venv/bin/python")
    folder = folder or Path.cwd() / ".team/orch/mjs-inputs"
    prior = prior or []
    for retry in range(int(bool(prior)), 2):
        digest, inputs = stage_checkpoint(folder, dict(prior=prior, products=products))
        payload = [files, digest, force, "products"]
        key = replacement(part_key(identity, index, payload, retry, replay))
        script = 'set -eo pipefail\n'
        if replay:
            script += ('mkdir -p "$TMPDIR/driver/tools"\ncp -r tools/orch tools/gitrec.py "$TMPDIR/driver/tools/"\n'
                       'git checkout --detach "$1"\nshift\ndriver="$TMPDIR/driver/tools/orch"\n')
        else:
            script += 'driver=tools/orch\nshift\n'
        script += ('force=$1; shift\nproducts_only=1\nstep() { shift; "$@"; }\nsource "$driver/merge_build.sh"\n')
        if replay:
            script += '.venv/bin/python "$driver/merge_probe.py" "$3"\n'
        script += 'exec .venv/bin/python "$driver/merge_parts.py" "$@"'
        cmd = [interpreter, runner, rev, "--game-data", "-d", "-c", "8", "-m", "16G", "-t", "90m" if replay else "7h",
               *inputs, *([] if replay else ["--priority", PRIORITY]), "-n", f"mml-{task}-part{index}",
               "--key", key, "--", "bash", "-ec", script, "mergetests", target, force, base,
               json.dumps(files), digest]
        job = accepted(submit, cmd, key, Path.cwd())
        if submitted is not None:
            submitted.append(job)
        print(f"orch-mjs: {key} job {job}", file=log)
        print(f"mergetests: part {index} MJS {job} files={len(files)} retry={retry}", file=log, flush=True)
        if replay and "--submit" in sys.argv:
            return job
        try:
            wait = call([sys.executable, os.environ.get("MML_ORCH_MJS_WAKE", str(WAKE)), job],
                        stdout=log, stderr=subprocess.STDOUT)
            if wait.returncode:
                print(f"mergetests: {job} waiter exit {wait.returncode}", file=log)
        except OSError as error:
            print(f"mergetests: {job} waiter unavailable: {error}", file=log)
        failure = r"^mergetests: (?:FAILED|SETUP FAILED|NO VERDICT)\b.*"
        record = status(checked, job, key, failure=failure)
        def fetch_logs():
            try:
                return checked("mjs", "logs", job)
            except (OSError, subprocess.SubprocessError) as error:
                reject_red(error, failure)
                if record["state"] == "failed":
                    raise ValueError(str(error)) from error
                raise

        text = collect(key, fetch_logs)
        print("\n".join(line for line in text.splitlines() if not line.startswith("mt-row ")), file=log, flush=True)
        if record["state"] == "cancelled":
            if re.search(failure + r"|^mt-complete ", text, re.M):
                raise ValueError(f"{job} cancelled with worker verdict")
            if retry:
                raise ValueError(f"{job} cancelled again after one retry; holding merge")
            print(f"mergetests: {job} cancelled without verdict; one retry", file=log, flush=True)
            continue
        try:
            if record.get("state") == "failed" and "mt-interrupted pytest" in text.splitlines():
                record = dict(record, reason="killed pytest")
            ok = terminal(record, job, key)
        except ValueError as error:
            why = [line for line in text.splitlines() if "running:" in line or "not run=" in line
                   or line.startswith(("mergetests: FAILED", "mergetests: NO VERDICT"))]
            raise ValueError(f"{error}: " + (" ".join(why[-4:]) or " ".join(files))) from error
        # The copy-back file has no log line limit. On a lost node only
        # the streamed prefix may have made it back to the scheduler.
        journal = Path("/mjs/jobs") / job / "work/merge.jsonl"
        def journal_rows():
            try:
                return journal.read_text()
            except FileNotFoundError:
                return None  # streamed rows below must independently reconcile

        rows = collect(key, journal_rows) if ok else journal_rows()
        if rows is not None:
            text = "\n".join(line for line in text.splitlines() if not line.startswith("mt-row "))
            text += "".join("\nmt-row " + line for line in rows.splitlines())
        prior, missing = reconcile(files, prior, text, ok)
        poll_file(key).unlink(missing_ok=True)
        if ok:
            return job, prior, text
        print(f"mergetests: {job} interrupted, missing " + " ".join(missing), file=log, flush=True)
    raise ValueError("missing after retry: " + " ".join(missing or files))


def dispatch(files, identity, runner, log, times, replay=False, products="", force="0"):
    start = time.monotonic()
    if not files or len(files) != len(set(files)) or any(not parts.mt.TEST.fullmatch(f) for f in files):
        raise ValueError("malformed merge selection")
    parts.manifest(products)
    # At least one part: a selection cut off in the build job comes here with a short expected time.
    groups = parts.split(files, times, max(1, parts.count(files, times)))
    with ThreadPoolExecutor(max_workers=4) as pool:
        submitted = [[] for group in groups]
        futures = [pool.submit(run_part, i, group, identity, runner, log, replay, products, submitted[i], force=force)
                   for i, group in enumerate(groups)]
    if replay and "--submit" in sys.argv:
        print("submitted", [f.result() for f in futures])
        return
    all_done = {}
    jobs = []
    errors = []
    pending = []
    failed_jobs = []
    for i, (group, future, ids) in enumerate(zip(groups, futures, submitted)):
        if future.exception():
            if isinstance(future.exception(), AdmissionUnavailable):
                pending.append(f"part {i}: {future.exception()}")
                continue
            jid = ids[-1] if ids else ""
            if jid:
                failed_jobs.append(jid)
            tag = f"part {i} ({jid})" if jid else f"part {i}"
            errors.append(f"{tag}: {future.exception()} (unverified: {' '.join(group)})")
            continue
        job, rows, text = future.result()
        try:
            _, done = parts.read_rows(rows)
            if done.keys() & all_done.keys():
                raise ValueError("overlapping parts")
        except ValueError as err:
            failed_jobs.append(job)
            errors.append(f"part {i} ({job}): {err} (unverified: {' '.join(group)})")
            continue
        all_done.update(done)
        jobs.append(job)
    if errors or pending:
        msg = " | ".join(errors + pending)
        if not errors:
            raise PartFailure("", msg, deferred=True)
        print("mergetests: FAILED " + msg, file=log, flush=True)
        raise PartFailure(failed_jobs[0] if failed_jobs else "", msg, failed_jobs)
    with redirect_stdout(log):
        times.update(parts.summary(all_done))
        print(f"mergetests: {len(files)} files wall={time.monotonic()-start:.2f}s jobs={jobs}")
    save_times(times)
    return jobs


def save_times(times):
    path = Path(".team/orch/pytest-times.tsv")
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(".new")
    tmp.write_text("".join(f"{t:.6f}\t{f}\n" for f,t in sorted(times.items())))
    tmp.replace(path)


def confirm_inline(files, journal, log, times):
    """The host's own look at a PASS whose tests ran in the build job: each selected file collected, each collected test finished."""
    try:
        rows = journal.read_text()
    except FileNotFoundError as error:
        # An inline PASS requires its journal. Missing proof invalidates
        # that verdict even when the scheduler is answering normally.
        raise ValueError(f"missing inline results: {error}") from error
    selected, done = parts.read_rows([json.loads(line) for line in rows.splitlines()])
    absent = sorted(set(files) - {n.split("::")[0] for n in selected})
    if absent:
        raise ValueError("not run: " + " ".join(absent))
    with redirect_stdout(log):
        times.update(parts.summary(done))
    save_times(times)


if __name__ == "__main__":
    # Submit one recorded part plus a killed redux checkpoint through the real transport.
    reference = parts.required(Path(sys.argv[sys.argv.index("--paths")+1]).read_text().splitlines())
    parts.manifest(reference)
    if sys.argv[1] == "--resume-audit":
        rev, target, base, part, redux, folder = sys.argv[2:8]
        def journal(job):
            path = Path("/mjs/jobs") / job / "work/merge.jsonl"
            return parts.read_rows([json.loads(line) for line in path.read_text().splitlines()])
        nodes, _ = journal(part)
        files = sorted({node.split("::")[0] for node in nodes})
        assert len(files) == 56 and "tests/test_buildpath.py" in files
        extra = "tests/test_redux_ramhash.py"
        _, results = journal(redux)
        ids = sorted(n for n in results if n.startswith(extra + "::"))
        assert extra not in files and len(ids) > 1
        prior = [["selected", ids], *(results[n] for n in ids[:-1])]
        print("resume", len(ids)-1, "finished, one missing, alongside", len(files), "files")
        run_part(2, files + [extra], (rev, base, target, "m7-mergeall20afix2-r1", 1),
                 "tools/mjs/run.py", sys.stdout, True, products=reference, prior=prior, folder=Path(folder))
        sys.exit(0)
    # Rehearse the original selection with only the driver supplied by the newer revision.
    rev, target, base, old_job, times_path = sys.argv[1:6]
    files = re.findall(r"^mergetests: selected (tests/\S+\.py) ", checked("mjs", "logs", old_job), re.M)
    if len(files) != 220:
        raise ValueError(f"expected 220 files, got {len(files)}")
    dispatch(files, (rev, base, target, "m7-mergeall20a-r1", 1), "tools/mjs/run.py", sys.stdout,
             parts.mt.load_times(times_path), True, products=reference)
