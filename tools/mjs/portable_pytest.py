#!/usr/bin/env python3
"""Host-only image/input shard for the audited synthetic function-batch tests.

The allowlist is deliberately per file. test_functest_portable.py reads the
image recipe through a mocked git caller, creates invented executables/git
repositories under tmp_path, and mocks scheduler calls. Its real subprocesses
execute only those synthetic workers and git. It needs no disc-derived paths.
Other pytest files require a separate read/import/subprocess closure audit.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

import mjs_priority
import run as mjs_run

ROOT = Path(__file__).resolve().parents[2]
TEST = 'tests/test_functest_portable.py'
# This is the source closure proved in MJS 261204-032149-ed6be2. No ignored
# build, disc, extract, asset, assembly or executable directories are archived.
SOURCES = ('tools', 'tests', 'config', 'Makefile', 'configure.py',
           'requirements.txt', 'include', 'src')
# m7-scratchwork1: the extracted source tree and pytest's caches go to MJS's scratch folder (never copied back) when it is an
# absolute directory outside the job folder; else (older MJS) the job folder, with one note. A rerun starts clean.
# m7-farmtail1fix1: when that scratch is a network filesystem (a farm node's NFS /tmp), the game entry's `--workbase` rule
# (tools/mjs/game/entry.sh, read from source.tar) names a local folder (default /var/tmp; MML_ENTRY_LOCAL_DIRS) and the tree goes
# to a private folder there, removed on exit; pytest's output is the job's log as before. The job folder (no usable scratch,
# as on newfarm in 261215-012754-06ab38) is checked the same way.
WORKER = r'''job=$(pwd -P); w=
 case "${MJS_SCRATCH:-}" in /*) [ -d "$MJS_SCRATCH" ] && w=$(cd "$MJS_SCRATCH" && pwd -P) ;; esac
 case "$w/" in /|"$job"/*) echo 'pytest-shard: no usable MJS_SCRATCH: work tree in the job folder' >&2; w=$job ;; esac
 rm -rf "$job/source" "$w/source"
 lw=
 b=$(tar -xOf "$MJS_INPUTS/source.tar" tools/mjs/game/entry.sh 2>/dev/null \
  | MML_ENTRY_LOCAL_MIN_KB=${MML_ENTRY_LOCAL_MIN_KB:-2097152} bash -s -- --workbase "$w" ${MML_ENTRY_LOCAL_DIRS:-/var/tmp}) || b=
 case "$b" in /*) if [ "$b" != "$w" ] && [ -d "$b" ]; then
  lw=$(mktemp -d "$b/pytest-work.XXXXXX"); trap 'rm -rf "$lw"' EXIT
  echo "pytest-shard: $w is a network filesystem: work tree in local $lw" >&2; w=$lw
 fi ;; esac
 mkdir "$w/source"
 tar -xf "$MJS_INPUTS/source.tar" -C "$w/source"
 cd "$w/source"
 set -- -m pytest -q tests/test_functest_portable.py
 [ -n "$lw" ] || exec /opt/venv/bin/python "$@"
 /opt/venv/bin/python "$@"
'''


# m7-carrysweep4 (farmmore1fix1 review #1): staged bundles live in one tool-owned folder, not a task's scratch.
# m7-carrysweep4fix1 (carrysweep4 review #1): MJS copies an --input when the job STARTS and a queue wait has no proven bound, so
# age proves nothing. Each accepted submit leaves a receipt (RECEIPT: the MJS job id and key) in its stage; the next run removes
# a stage only when `mjs status` confirms that job reached a terminal state (the policy of portable.prune, docs/mjs.md
# "Source-only portable kinds"). Queued, starting and running jobs keep their input quietly; an empty or unknown state keeps
# it with a GAP line; a stage without a readable receipt (a submit that failed, timed out or is still in progress) stays
# and prints a GAP line. Only `pytest-*` folders directly in that folder
# are candidates; a link is never followed.
SCRATCH = Path('.cache/mml-tmp/portable-pytest')
RECEIPT = 'job.json'
JOB_ID = re.compile(r'[0-9]{6}-[0-9]{6}-[0-9a-f]{6}')
TERMINAL = frozenset({'done', 'failed', 'cancelled', 'lost'})  # the set portable.prune uses
# m7-carrysweep4fix2 (carrysweep4fix1 review P2): the live states MJS documents (mjs/db.py: 'queued' plus ACTIVE 'starting',
# 'running'; docs/mjs.md "Source-only portable kinds"). A live job keeps its stage quietly; any other state (empty, unknown,
# a name MJS may add later) also keeps it but prints a GAP line, so a state this tool does not know is never silent.
LIVE = frozenset({'queued', 'starting', 'running'})


class StatusError(Exception):
    """`mjs status` gave no usable answer."""


def mjs_status(job):
    """Return JOB's state from `mjs status JOB --json`; raise StatusError on a non-zero exit, a timeout or a reply that is not
    one JSON object (RFC 8259) whose string `id` is JOB and whose `state` is a string."""
    try:
        reply = subprocess.run(['mjs', 'status', job, '--json'], capture_output=True, text=True, timeout=10)
    except (OSError, subprocess.SubprocessError) as e:
        raise StatusError(f'mjs status {job} did not run ({e})') from None
    if reply.returncode != 0:
        raise StatusError(f'mjs status {job} exited {reply.returncode}')
    try:
        status = json.loads(reply.stdout)
    except ValueError:
        raise StatusError(f'mjs status {job} printed no JSON') from None
    if not isinstance(status, dict) or status.get('id') != job or not isinstance(status.get('state'), str):
        raise StatusError(f'mjs status {job} gave no state for that job')
    return status['state']


def read_receipt(stage):
    """Return the job id in STAGE's receipt; raise StatusError when it is missing, unreadable or not {"job": ID, ...}."""
    path = stage / RECEIPT
    try:
        if path.is_symlink():
            raise StatusError(f'{path} is a link')
        data = json.loads(path.read_text())
    except FileNotFoundError:
        raise StatusError('no job receipt (submit unresolved or in progress)') from None
    except (OSError, ValueError) as e:
        raise StatusError(f'unreadable job receipt ({e})') from None
    job = data.get('job') if isinstance(data, dict) else None
    if not isinstance(job, str) or not JOB_ID.fullmatch(job):
        raise StatusError('job receipt names no MJS job id')
    return job


def prune_stages(scratch, status=None):
    """Remove `pytest-*` stages whose recorded MJS job is terminal; return GAP lines for anything it could not judge or remove.
    STATUS(job) -> state (default mjs_status) may raise StatusError."""
    status = mjs_status if status is None else status
    gaps = []
    try:
        entries = sorted(scratch.iterdir())
    except FileNotFoundError:
        return gaps
    except OSError as e:
        return [f'pytest-shard: GAP: cannot list {scratch} ({e}); nothing pruned']
    for entry in entries:
        if not entry.name.startswith('pytest-'):
            continue
        try:
            if entry.is_symlink() or not entry.is_dir():
                gaps.append(f'pytest-shard: GAP: {entry} is not a plain folder; left in place')
                continue
            try:
                state = status(read_receipt(entry))
            except StatusError as e:
                gaps.append(f'pytest-shard: GAP: {entry}: {e}; left in place')
                continue
            if state in LIVE:
                continue  # MJS may still copy this input
            if state not in TERMINAL:
                gaps.append(f'pytest-shard: GAP: {entry}: MJS state {state!r} is neither live nor terminal; left in place')
                continue
            shutil.rmtree(entry)
        except FileNotFoundError:
            continue  # another caller pruned it first
        except OSError as e:
            gaps.append(f'pytest-shard: GAP: cannot prune {entry} ({e})')
    return gaps


def submit(argv, stage, key):
    """Run the detached `mjs run` ARGV; on acceptance write STAGE's receipt. Return the caller's exit status: the client's
    non-zero exit as it is, 124 when it timed out, 2 when it exited 0 without exactly one job id (GAP lines on stderr)."""
    try:
        if mjs_run.input_refused(argv):
            return 2
        reply = subprocess.run(argv, cwd=ROOT, capture_output=True, text=True, timeout=300)
    except subprocess.TimeoutExpired:
        print(f'pytest-shard: GAP: mjs run timed out; resolve key {key}, then remove {stage} after its terminal state',
              file=sys.stderr, flush=True)
        return 124
    sys.stdout.write(reply.stdout or '')
    sys.stderr.write(reply.stderr or '')
    jobs = re.findall(r'^(?:mjs: job )?(' + JOB_ID.pattern + r')$', (reply.stdout or '') + '\n' + (reply.stderr or ''), re.M)
    if reply.returncode != 0:
        print(f'pytest-shard: GAP: mjs run exited {reply.returncode}; stage {stage} kept without a receipt',
              file=sys.stderr, flush=True)
        return reply.returncode
    if len(set(jobs)) != 1:
        print(f'pytest-shard: GAP: mjs run printed no single job id; resolve key {key}, then remove {stage} after its '
              'terminal state', file=sys.stderr, flush=True)
        return 2
    (stage / RECEIPT).write_text(json.dumps({'job': jobs[0], 'key': key}) + '\n')
    print('pytest-shard: job=' + jobs[0] + ' receipt=' + str(stage / RECEIPT), flush=True)
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('rev')
    ap.add_argument('--only', choices=[TEST], default=TEST)
    args = ap.parse_args()
    if any(os.environ.get(k) for k in ('MJS_NODE', 'MJS_JOB_ID')):
        ap.error('run this caller on the submitting host, never inside a job')
    rev = mjs_run.git('rev-parse', args.rev + '^{commit}')
    # A content-tagged runtime must match the committed input recipe.
    for name in ('tools/mjs/Containerfile', 'tools/mjs/entry.sh', 'requirements.txt'):
        saved = subprocess.check_output(['git', 'show', rev + ':' + name], cwd=ROOT)
        if saved != (ROOT / name).read_bytes():
            ap.error('runtime image inputs differ from revision: ' + name)
    image = mjs_run.image_tag()
    scratch = Path.home() / SCRATCH
    for gap in prune_stages(scratch):
        print(gap, file=sys.stderr, flush=True)
    scratch.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix='pytest-', dir=scratch))
    bundle = stage / 'source.tar'
    try:
        subprocess.run(['git', 'archive', '--format=tar', '-o', str(bundle), rev,
                        *SOURCES], cwd=ROOT, check=True)
    except BaseException:
        shutil.rmtree(stage, ignore_errors=True)  # nothing was submitted: no job can need this stage
        raise
    # Retain staged input until MJS reports a terminal state (prune_stages). A repeated revision attaches by key; the
    # retained archive is never replaced in place.
    print('pytest-shard: rev=' + rev + ' input=' + str(bundle), flush=True)
    key = 'mml-source-pytest-' + rev
    return submit(['mjs', 'run', '-d', '-c', '1', '-m', '2G', '-t', '5m', '--priority', str(mjs_priority.DEFAULT),
        '-n', 'mml-source-pytest', '--key', key,
        '--image', image, '--input', str(bundle),
        '--', 'bash', '-o', 'pipefail', '-ec', WORKER], stage, key)


if __name__ == '__main__':
    raise SystemExit(main())
