#!/usr/bin/env python3
"""Servbot command job: keyed MJS submission and scheduler-backed verdicts.

The checker consults MJS even if the launch/wait process died. Relaunching the
same revision, steps and attempt reattaches to the original job, including failed jobs.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

import submit as mjs_submit

ROOT = Path(__file__).resolve().parents[2]
JOB = r'\d{6}-\d{6}-[0-9a-f]{6}'
ALLOWED = {'check', 'pc-check', 'pc-test', 'pc-test-quick', 'pc-san-test', 'hygiene'}


def steps(value):
    values = value.split(',')
    if not values or any(v not in ALLOWED for v in values):
        raise ValueError('steps must be comma-separated local make targets: ' + ','.join(sorted(ALLOWED)))
    return values


def key(rev, targets, attempt=0):
    return 'mml-tip-' + rev + '-' + hashlib.sha256(','.join(targets).encode()).hexdigest()[:12] + '-a' + str(attempt)


def status(job):
    p = subprocess.run(['mjs', 'status', job, '--json'], text=True, capture_output=True, timeout=60)
    if p.returncode:
        raise ValueError('MJS status unavailable: ' + p.stderr.strip())
    record = json.loads(p.stdout)
    if not isinstance(record, dict) or record.get('id') != job:
        raise ValueError('MJS job has no retained record')
    return record


def verdict(record):
    if record.get('state') in {'queued', 'running', 'starting'} or record.get('active'):
        return 2, 'RUNNING'
    if record.get('state') == 'done' and record.get('exit') == 0:
        return 0, 'PASS'
    return 1, 'FAIL (' + str(record.get('reason') or record.get('state')) + ')'


def logs(job):
    p = subprocess.run(['mjs', 'logs', job], text=True, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=60)
    return '\n'.join(p.stdout.splitlines()[-60:])


def check(rev, targets, out_file, attempt=0):
    # Never trust the waiter's exit file: a dead waiter says nothing about MJS.
    out = Path(out_file).read_text()
    ids = re.findall(r'^mjstest: ' + re.escape(rev) + r' job (' + JOB + r')$', out, re.M)
    if not ids:
        raise ValueError('no retained MJS ID; relaunch with the same revision/steps to reattach')
    job = ids[-1]
    record = status(job)
    if record.get('key') != key(rev, targets, attempt):
        raise ValueError('MJS job key does not match revision, steps and attempt')
    rc, word = verdict(record)
    print(f'mjstest {rev}: {word} (MJS {job})', flush=True)
    return rc


def launch(rev, targets, wait=15000, attempt=0):
    # The outer build/runtime job reads the disc; plain pc-test function batches
    # submit their verified caller binary through the portable adapter.
    command = '; '.join('nice make ' + t for t in targets)
    args = [sys.executable, str(ROOT / 'tools/mjs/run.py'), rev,
            '--home-only', '-d', '-c', '8', '-m', '12G', '-t', '14400',
            '-n', 'mml-tip', '--key', key(rev, targets, attempt),
            '--', 'bash', '-ec', command]
    # MJS de-duplicates by key: a timed-out submit is reissued once with identical arguments (submit.py).
    p = mjs_submit.submit(args, key(rev, targets, attempt), cwd=ROOT)
    print(p.stdout, end='', flush=True)
    ids = re.findall(r'^(' + JOB + r')$', p.stdout, re.M)
    if p.returncode or len(ids) != 1:
        raise ValueError('submission failed or no unique MJS ID; relaunch safely with identical arguments')
    job = ids[0]
    print(f'mjstest: {rev} job {job}', flush=True)
    try:
        subprocess.run(['mjs', 'wait', job, '--timeout', str(wait)], timeout=wait + 30, check=False)
    except subprocess.TimeoutExpired:
        print('mjstest: wait deadline expired; checker/relaunch consults MJS', flush=True)
    rc, word = verdict(status(job))
    print(logs(job), flush=True)
    print(f'mjstest {rev}: {word} (MJS {job})', flush=True)
    return rc


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('mode', choices=['launch', 'check'])
    ap.add_argument('rev')
    ap.add_argument('--steps', default='check,pc-check,pc-test')
    ap.add_argument('--exit-file')  # Servbot interface; deliberately not authoritative.
    ap.add_argument('--out-file')
    ap.add_argument('--attempt', type=int, default=0, help='explicit infrastructure retry number (default 0)')
    ap.add_argument('--wait', type=int, default=15000)
    a = ap.parse_args(argv)
    try:
        targets = steps(a.steps)
        rev = subprocess.check_output(['git', 'rev-parse', '--verify', a.rev + '^{commit}'], cwd=ROOT, text=True).strip()
        if a.attempt < 0:
            raise ValueError('--attempt must be nonnegative')
        if a.wait < 1:
            raise ValueError('--wait must be positive')
        return check(rev, targets, a.out_file, a.attempt) if a.mode == 'check' else launch(rev, targets, a.wait, a.attempt)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f'mjstest: NO VERDICT: {error}', flush=True)
        return 2


if __name__ == '__main__':
    sys.exit(main())
