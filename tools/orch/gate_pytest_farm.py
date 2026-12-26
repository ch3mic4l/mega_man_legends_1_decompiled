#!/usr/bin/env python3
"""Run committed class-farm pytest shards through MJS (historical filename).

The CLI accepts only clean HEAD and at most four shards, publishes per-shard
revision/list/rc/log/JUnit evidence, and retries timeout/lost/137 once. No farm,
SSH, archive upload or node copies are used. --plan-only stays read-only except
for local shard lists. An unavailable scheduler gives no verdict (exit 2);
report the MJS gap. Heavy pytest shards are MJS jobs only. The gate shell's
legacy routing needs a separate MJS repair.
"""
import argparse
import json
import math
import os
import re
import secrets
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/pc"))
import functest_farm as ff          # noqa: E402  (the memory size rules)

TARGET = 90.0                       # seconds of (local, loaded) test time per shard
MAX_SHARDS = 16
DEFAULT_SECS = 10.0                 # a file with no time in the times file


def load_times(path):
    out = {}
    try:
        for line in Path(path).read_text().splitlines():
            f = line.split("\t")
            if len(f) >= 2:
                try:
                    out[f[1]] = float(f[0])
                except ValueError:
                    pass
    except OSError:
        pass
    return out


def plan(files, times, shards=None, target=TARGET, max_shards=MAX_SHARDS):
    """Greedy longest-first into N shards (N = total seconds / target, 1..max_shards, at most one per file) -> [[file, ...], ...]."""
    est = {f: times.get(f, DEFAULT_SECS) for f in files}
    n = shards or max(1, min(max_shards, len(files), math.ceil(sum(est.values()) / target)))
    n = max(1, min(n, len(files)))
    load, out = [0.0] * n, [[] for _ in range(n)]
    for f in sorted(files, key=lambda f: (-est[f], f)):
        i = min(range(n), key=lambda i: load[i])
        load[i] += est[f]
        out[i].append(f)
    return [sorted(s) for s in out if s]


sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite as mjs_suite
import tip_policy

MJS_RUNS = Path('/mjs/runs/mml-mjswire1-pytest')


def allowed_files(files, root):
    allowed = set()
    for line in (Path(root) / 'config/gate_pytest.tsv').read_text().splitlines():
        fields = line.split('\t')
        if len(fields) > 1 and fields[1] == 'farm':
            allowed.add(fields[0])
    if not files or len(files) != len(set(files)) or any(
            not re.fullmatch(r'tests/test_[A-Za-z0-9_]+\.py', f) or f not in allowed
            or not (Path(root) / f).is_file() for f in files):
        raise ValueError('only distinct committed class-farm test files are allowed')


def mjs_shard_worker(payload, root=ROOT):
    import base64
    spec = json.loads(base64.urlsafe_b64decode(payload))
    if not re.fullmatch(r'[0-9a-f]{16}', spec['token']) or not re.fullmatch(r'farm\d{2}-a[01]', spec['shard']):
        raise ValueError('bad shard identity')
    actual = subprocess.check_output(['git','rev-parse','HEAD'], cwd=root, text=True).strip()
    if actual != spec['rev']:
        raise ValueError('shard revision mismatch')
    allowed_files(spec['files'], root)
    out = MJS_RUNS / spec['token'] / spec['shard']
    stage = out.with_name(out.name + '.tmp')
    stage.mkdir(parents=True)
    log = stage / 'pytest.log'
    with log.open('w') as stream:
        p = subprocess.run(['nice',sys.executable,'-m','pytest','-q','-p','no:cacheprovider','-rs',
            '--junitxml=' + str(stage / 'junit.xml'), '--basetemp=' + str(Path(os.environ['TMPDIR']) / spec['shard']),
            *spec['files']], cwd=root, stdout=stream, stderr=subprocess.STDOUT, timeout=spec['timeout'])
    if p.returncode not in (0, 1):
        raise ValueError('pytest provided no test verdict: ' + str(p.returncode))
    if not (stage / 'junit.xml').is_file():
        raise ValueError('pytest did not produce JUnit evidence')
    (stage / 'result.json').write_text(json.dumps(dict(rev=actual, files=spec['files'], rc=p.returncode)))
    mjs_suite.readable_tree(stage)
    stage.rename(out)
    print('mjs-pytest: ' + json.dumps(dict(shard=spec['shard'], rc=p.returncode, rev=actual)), flush=True)
    print('\n'.join((out / 'pytest.log').read_text().splitlines()[-5:]), flush=True)
    return 0


def mjs_shards(a, shards, root):
    import base64
    rev = mjs_suite.committed(root)
    selected = subprocess.check_output(['git','rev-parse','--verify',a.rev+'^{commit}'], cwd=root, text=True).strip()
    if rev != selected:
        raise ValueError('MJS pytest requires clean HEAD matching --rev')
    allowed_files(a.files, root)
    if not mjs_suite.reachable():
        raise ValueError('MJS unavailable; pytest shards are MJS jobs only '
                         '(user 2026-12-01 22:11); report the MJS gap')
    token = secrets.token_hex(8)
    mjs_suite.shared_run(MJS_RUNS / token)
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    # Remove stale verdicts before any submission; list/revision/rc/log/xml form one obligation.
    for name, files in shards.items():
        for suffix in ('', '.rev', '.rc', '.log', '.xml'):
            path = out / (name + suffix)
            if path.exists() or path.is_symlink(): path.unlink()
        (out / name).write_text('\n'.join(files) + '\n')
    pending = dict(shards)
    groups, failed = [], 0
    deadline = tip_policy.Budget(a.deadline, getattr(a, 'queue_wait_cap', None))
    for attempt in range(2):
        specs = [dict(token=token, shard=name+'-a'+str(attempt), files=files,
                      rev=rev, timeout=a.shard_timeout) for name, files in pending.items()]
        payloads = [base64.urlsafe_b64encode(json.dumps(s).encode()).decode() for s in specs]
        budget = int(deadline.run)
        if budget < 1: raise ValueError('pytest deadline exhausted')
        group = mjs_suite.submit_map(rev, ['.venv/bin/python','tools/orch/gate_pytest_farm.py','--mjs-worker','{}'],
                payloads, cpus=a.cpus, memory=a.mem if attempt == 0 else '24G',
                timeout=min(int(a.shard_timeout)+300, max(1,budget//2) if attempt == 0 else budget),
                key=f'mml-mjswire1-pytest-{rev}-{token}-a{attempt}', name='pytest', priority=getattr(a, 'priority', None))
        groups.append(group)
        result = mjs_suite.wait_group(group, deadline)
        jobs = result['jobs']
        if len(jobs) != len(payloads) or sorted(j.get('item','') for j in jobs) != sorted(payloads):
            raise ValueError('missing or duplicate pytest shard coverage')
        retry = {}
        for job in jobs:
            spec = specs[payloads.index(job['item'])]
            name = spec['shard'].rsplit('-a', 1)[0]
            if attempt == 0 and mjs_suite.retryable(job):
                retry[name] = spec['files']
                continue
            if job.get('state') != 'done' or job.get('exit') != 0:
                raise ValueError('shard did not publish a verdict: ' + job['id'])
            src = MJS_RUNS / token / spec['shard']
            if src.is_symlink() or any((src / f).is_symlink() for f in ('result.json','pytest.log','junit.xml')):
                raise ValueError('symlink in shard output')
            proof = json.loads((src / 'result.json').read_text())
            if proof.get('rev') != rev or proof.get('files') != spec['files'] or type(proof.get('rc')) is not int or proof['rc'] not in (0,1):
                raise ValueError('shard proof mismatch')
            # Publish rc last: readers never accept a partially fetched shard.
            (out / (name+'.rev')).write_text(rev+'\n')
            shutil.copyfile(src / 'pytest.log', out / (name+'.log'))
            shutil.copyfile(src / 'junit.xml', out / (name+'.xml'))
            (out / (name+'.rc')).write_text(str(proof['rc'])+'\n')
            failed += proof['rc']
        pending = retry
        if not pending: break
    if pending: raise ValueError('pytest retry exhausted')
    print(f"gate-pytest-farm: {'FAIL' if failed else 'PASS'} ({rev}: {len(shards)} shards, {failed} failed, groups {','.join(groups)})", flush=True)
    return 1 if failed else 0


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description='Run committed class-farm pytest shards on MJS (historical filename).')
    ap.add_argument('files', nargs='*')
    ap.add_argument('--out')
    ap.add_argument('--rev', default='HEAD')
    ap.add_argument('--times', default=str(Path(root) / '.team/orch/pytest-times.tsv'))
    ap.add_argument('--shards', type=int, default=None)
    ap.add_argument('--cpus', type=int, default=2)
    ap.add_argument('--mem', default='12G')
    ap.add_argument('--shard-timeout', type=float, default=2400)
    ap.add_argument('--deadline', type=float, default=10800)
    tip_policy.options(ap)
    ap.add_argument('--plan-only', action='store_true')
    ap.add_argument('--mjs-worker', help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    try:
        if a.mjs_worker: return mjs_shard_worker(a.mjs_worker, root)
        if not a.out or not a.files or (a.shards is not None and not 1 <= a.shards <= 4) or not 1 <= a.cpus <= 16 or not ff.SIZE_RE.fullmatch(a.mem) or not 0 < ff.mem_bytes(a.mem) <= 24*(1<<30):
            raise ValueError('--out and files required; --shards 1..4, --cpus 1..16, --mem SIZE')
        if not all(math.isfinite(v) and 1 <= v <= 14400 for v in (a.deadline,a.shard_timeout)):
            raise ValueError('timeouts must be finite and 1..14400 seconds')
        allowed_files(a.files, root)
        shards = {f'farm{i:02d}': files for i, files in enumerate(plan(a.files, load_times(a.times), a.shards, max_shards=4))}
        if a.plan_only:
            Path(a.out).mkdir(parents=True, exist_ok=True)
            for name, files in shards.items(): (Path(a.out)/name).write_text('\n'.join(files)+'\n')
            return 0
        return mjs_shards(a, shards, root)
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print('gate-pytest-farm: no verdict (MJS): ' + str(error), flush=True)
        return 2


if __name__ == "__main__":
    sys.exit(main())
