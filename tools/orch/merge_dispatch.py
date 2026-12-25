"""Host MJS caller for a merge's whole-file pytest parts. No scheduler inside workers."""
import base64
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
import zlib

import merge_parts as parts
from mjs_job import JOB, PRIORITY, WAKE, call, submit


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
    if state in ("lost", "cancelled") or state == "failed" and (
            record.get("exit") in (137, 143) or re.search(
                "time limit|timeout|killed|exit code (137|143)", record.get("reason") or "", re.I)):
        return False
    raise ValueError(job + " " + state + " " + str(record.get("reason")))


def part_key(identity, index, payload, retry, replay):
    # Keep the original rehearsal keys. Production never checks out a
    # historical target and must not reuse a rehearsal receipt.
    fields = [identity, index, payload]
    if not replay:
        fields.append("production")
    return "mml-mergetests-" + hashlib.sha256(json.dumps(fields).encode()).hexdigest() + f"-{retry}"


def run_part(index, files, identity, runner, log, replay):
    rev, base, target, task, attempt = identity
    interpreter = sys.executable if "MML_ORCH_MJS_RUN" in os.environ else str(Path.cwd()/".venv/bin/python")
    prior = []
    for retry in range(2):
        payload = json.dumps(dict(files=files, prior=prior), separators=(",", ":"))
        spec = base64.b64encode(zlib.compress(payload.encode())).decode()
        key = part_key(identity, index, payload, retry, replay)
        script = 'set -eo pipefail\n'
        if replay:
            script += ('mkdir -p "$TMPDIR/driver/tools"\ncp -r tools/orch tools/gitrec.py "$TMPDIR/driver/tools/"\n'
                       'git checkout --detach "$1"\nshift\ndriver="$TMPDIR/driver/tools/orch"\n')
        else:
            script += 'driver=tools/orch\nshift\n'
        script += ('make expected\nninja -j8\nmake pc\n'
                   'exec .venv/bin/python "$driver/merge_parts.py" "$@"')
        cmd = [interpreter, runner, rev, "--game-data", "-d", "-c", "8", "-m", "16G", "-t", "7h",
               *([] if replay else ["--priority", PRIORITY]), "-n", f"mml-{task}-part{index}", "--key", key, "--", "bash", "-ec", script, "mergetests", target, base,
               *[spec[i:i+64000] for i in range(0, len(spec), 64000)]]
        reply = submit(cmd, key, cwd=Path.cwd())
        ids = re.findall("^(" + JOB + ")$", reply.stdout, re.M)
        if reply.returncode or len(ids) != 1:
            raise ValueError("part submission: " + reply.stdout[-500:])
        job, = ids
        print(f"orch-mjs: {key} job {job}", file=log)
        print(f"mergetests: part {index} MJS {job} files={len(files)} retry={retry}", file=log, flush=True)
        if replay and "--submit" in sys.argv:
            return job
        wait = call([sys.executable, os.environ.get("MML_ORCH_MJS_WAKE", str(WAKE)), job], stdout=log, stderr=subprocess.STDOUT)
        record = json.loads(checked("mjs", "status", job, "--json"))
        text = checked("mjs", "logs", job)
        print(text, file=log, flush=True)
        try:
            if record.get("state") == "failed" and "mt-interrupted pytest" in text.splitlines():
                record = dict(record, reason="killed pytest")
            ok = terminal(record, job, key)
        except ValueError as error:
            why = [line for line in text.splitlines() if "running:" in line or "not run=" in line
                   or line.startswith(("mergetests: FAILED", "mergetests: NO VERDICT"))]
            raise ValueError(f"{error}: " + (" ".join(why[-4:]) or " ".join(files))) from error
        if ok and wait.returncode:
            raise ValueError("waiter failed " + job)
        # The copy-back file has no log line limit. On a lost node only
        # the streamed prefix may have made it back to the scheduler.
        journal = Path("/mjs/jobs") / job / "work/merge.jsonl"
        if journal.is_file():
            text = "\n".join(line for line in text.splitlines() if not line.startswith("mt-row "))
            text += "".join("\nmt-row " + line for line in journal.read_text().splitlines())
        prior, missing = reconcile(files, prior, text, ok)
        if ok:
            return job, prior, text
        print(f"mergetests: {job} interrupted, missing " + " ".join(missing), file=log, flush=True)
    raise ValueError("missing after retry: " + " ".join(missing or files))


def dispatch(files, identity, runner, log, times, replay=False):
    start = time.monotonic()
    if not files or len(files) != len(set(files)) or any(not parts.mt.TEST.fullmatch(f) for f in files):
        raise ValueError("malformed merge selection")
    groups = parts.split(files, times)
    with ThreadPoolExecutor(max_workers=4) as pool:
        futures = [pool.submit(run_part, i, group, identity, runner, log, replay) for i, group in enumerate(groups)]
    if replay and "--submit" in sys.argv:
        print("submitted", [f.result() for f in futures])
        return
    all_done = {}
    jobs = []
    errors = []
    for group, future in zip(groups, futures):
        if future.exception():
            errors.append(f"{future.exception()} (unverified: {' '.join(group)})")
            continue
        job, rows, text = future.result()
        _, done = parts.read_rows(rows)
        if done.keys() & all_done.keys():
            raise ValueError("overlapping parts")
        all_done.update(done)
        jobs.append(job)
    if errors:
        print("mergetests: FAILED " + " | ".join(errors), file=log, flush=True)
        raise ValueError(" | ".join(errors))
    with redirect_stdout(log):
        times.update(parts.summary(all_done))
        print(f"mergetests: {len(files)} files wall={time.monotonic()-start:.2f}s jobs={jobs}")
    path = Path(".team/orch/pytest-times.tsv")
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(".new")
    tmp.write_text("".join(f"{t:.6f}\t{f}\n" for f,t in sorted(times.items())))
    tmp.replace(path)
    return jobs


if __name__ == "__main__":
    # Rehearse the original selection with only the driver supplied by the newer revision.
    rev, target, base, old_job, times_path = sys.argv[1:6]
    files = re.findall(r"^mergetests: selected (tests/\S+\.py) ", checked("mjs", "logs", old_job), re.M)
    if len(files) != 220:
        raise ValueError(f"expected 220 files, got {len(files)}")
    dispatch(files, (rev, base, target, "m7-mergeall20a-r1", 1), "tools/mjs/run.py", sys.stdout,
             parts.mt.load_times(times_path), True)
