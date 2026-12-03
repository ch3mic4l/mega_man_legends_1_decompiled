#!/usr/bin/env python3
"""Run a committed, clean HEAD's suite through the keyed MJS tip adapter."""
import argparse
import json
import re
import uuid
import subprocess
import sys
from pathlib import Path

from tip_test import launch
import portable

ROOT = Path(__file__).resolve().parents[2]



JOB = r'\d{6}-\d{6}-[0-9a-f]{6}'
GROUP = 'g' + JOB


def shared_run(path):
    """A new unpredictable run: rootless Podman's uid differs from the host uid.

    Sticky write access lets that uid publish its own results while protecting
    the host-owned request. Never change permissions of existing shared runs.
    """
    path = Path(path)
    try:
        path.parent.mkdir(parents=True)
    except FileExistsError:
        if path.parent.is_symlink() or not path.parent.is_dir():
            raise ValueError('invalid shared run namespace')
    else:
        path.parent.chmod(0o755)
    path.mkdir()
    path.chmod(0o1777)
    return path


def readable_tree(path):
    """Make a newly produced result readable by its submitting host identity."""
    path.chmod(0o755)
    for child in path.rglob('*'):
        if child.is_symlink():
            raise ValueError('symlink in worker result')
        child.chmod(0o755 if child.is_dir() or child.stat().st_mode & 0o111 else 0o644)


def committed(root=ROOT):
    if subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal'], cwd=root, text=True).strip():
        raise ValueError('refuse dirty tree; commit first')
    return subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip()


def reachable():
    try:
        p = subprocess.run(['mjs', 'hosts'], capture_output=True, text=True, timeout=15)
        return p.returncode == 0 and bool(re.search(r'^\S+\s+online\s+(?:docker|podman)\b', p.stdout, re.M))
    except (OSError, ValueError, subprocess.TimeoutExpired):
        return False


def submit_map(rev, command, items, *, cpus=8, memory='12G', timeout=14400, key=None, name='functest'):
    key = key or 'mml-' + name + '-' + rev + '-' + uuid.uuid4().hex
    args = [sys.executable, str(ROOT / 'tools/mjs/run.py'), '--map', rev, '--home-only',
            '-d', '-c', str(cpus), '-m', memory, '-t', str(timeout),
            '-n', 'mml-' + name, '--key', key, '--', *command, ':::', *items]
    # Identical command/key can be reissued by the caller after an ambiguous reply.
    p = subprocess.run(args, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
    # Map job lines contain large batch payloads; keep identities, not payloads, in the client log.
    for line in p.stdout.splitlines():
        print(line.split()[0] if re.match(r'^' + JOB + r'\s', line) else line, flush=True)
    ids = re.findall(r'^(' + GROUP + r')$', p.stdout, re.M)
    if p.returncode or len(ids) != 1:
        raise ValueError('MJS map submission unconfirmed; retain key ' + key)
    return ids[0]


def group_result(group):
    if not re.fullmatch(GROUP, group):
        raise ValueError('invalid MJS group ID')
    p = subprocess.run(['mjs', 'result', group, '--json'], capture_output=True, text=True, timeout=60)
    result = json.loads(p.stdout)
    if result.get('group') != group or not result.get('jobs'):
        raise ValueError('missing group record')
    return result


def wait_group(group, timeout):
    if not re.fullmatch(GROUP, group):
        raise ValueError('invalid MJS group ID')
    try:
        subprocess.run(['mjs', 'wait', group, '--timeout', str(timeout), '--result'], timeout=timeout + 30, stdout=subprocess.DEVNULL, check=False)
    except (subprocess.TimeoutExpired, KeyboardInterrupt):
        # A failed waiter does not stop its containers. Retain the ID if cancellation fails.
        subprocess.run(['mjs', 'cancel', '--wait', '--timeout', '60', group], timeout=90, check=True)
        raise
    result = group_result(group)
    if not result.get('finished'):
        # Cancel only this submitted group. A deadline is never a PASS.
        subprocess.run(['mjs', 'cancel', '--wait', '--timeout', '60', group], timeout=90, check=True)
        raise ValueError('MJS group deadline expired: ' + group)
    return result


def retryable(job):
    # MJS currently has no reliable OOM reason; 137 remains the bounded retry signal.
    return job.get('reason') == 'timeout' or job.get('state') == 'lost' or job.get('exit') == 137

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('target', choices=['pc-test', 'pc-test-quick', 'pc-san-test', *portable.KINDS])
    a = ap.parse_args(argv)
    if subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal'], cwd=ROOT, text=True).strip():
        print('mjs-suite: refuse dirty tree; commit first', file=sys.stderr)
        return 2
    rev = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    if a.target in portable.KINDS:
        return subprocess.run([sys.executable, str(ROOT / 'tools/mjs/run.py'), rev,
                               '--kind', a.target, '--portable', '-d', '-c', '1', '-m', '2G', '-t', '10m',
                               '-n', 'mml-' + a.target, '--key', 'mml-' + a.target + '-' + rev,
                               '--', *portable.command(a.target)], cwd=ROOT).returncode
    return launch(rev, ['check', 'pc-check', a.target])


if __name__ == '__main__':
    sys.exit(main())
