#!/usr/bin/env python3
"""Run function-test batches on MJS; report gaps instead of falling back locally.

The historical filename is retained for callers. One disc-reading build (or a
verified caller binary) feeds portable plain batches; only the binary is staged.
The in-job backend requires --local and execution inside an MJS job.
Dirty work, unavailable MJS and custom binaries otherwise stop with exit 2.
"""
import argparse
import heapq
import json
import math
import os
import re
import secrets
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import functest_par as fp  # noqa: E402
import build_rev  # noqa: E402
sys.path.insert(0, str(ROOT / "tools"))

REMOTE = os.environ.get("FARM_REMOTE", "chris@chris")
MAX_ACTIVE_JOBS = 24                # per run, even if all land on one node; leave headroom after newfarm's keyring quota failure
MIN_JOB = 30.0                      # seconds of estimated work per job, at least (the farm guide: about 30 s: a job costs ~1 s to start)
LEGACY_TIMES_CAP = 1800             # historical default; bare numbers carry no outcome or cap
CAP_FACTOR = 8.0                    # --cap-times: a function's cap = this times its plain farm seconds, at least --timeout (measured 2026-11-07: sanitized/plain up to
                                    # 4.4x on the same farm, 1117 s plain -> over 1800 s sanitized; 8 leaves room for a plain run on a Ryzen machine and a sanitized one on dl360)
NAME_RE = re.compile(r"^[A-Za-z0-9_]{1,80}$")
BIN_RE = re.compile(r"^pc_functest-(plain|san)-[0-9a-f]{64}$")
SIZE_RE = re.compile(r"^[1-9][0-9]{0,3}[MG]$")


class FarmError(Exception):
    """A setup or farm problem (exit 2)."""


def load_farm_samples(path):
    """Migrate legacy numbers below the historical cap as unverified estimates.

    Discard numbers at or above that fixed cutoff, including the gate's 1800.1 s timeouts.
    Legacy files produced with a lower custom cap may need clearing because their numbers have no provenance.
    """
    try:
        data = json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return {}
    if not isinstance(data, dict):
        return {}
    samples = {}
    for name, row in data.items():
        if type(row) in (int, float) and 0 <= row < LEGACY_TIMES_CAP:
            samples[name] = {"legacy": row}
        elif isinstance(row, dict):
            samples[name] = row
    return samples


def load_farm_estimates(path):
    """Use completed samples (or migrated legacy estimates), irrespective of the next run's cap."""
    estimates = {}
    for name, row in load_farm_samples(path).items():
        completed = row.get("completed")
        seconds = completed.get("seconds") if isinstance(completed, dict) else row.get("legacy")
        if type(seconds) in (int, float) and 0 <= seconds < math.inf:
            estimates[name] = seconds
    return estimates


def plan(names, est, min_job=MIN_JOB, max_jobs=MAX_ACTIVE_JOBS):
    """Batches of roughly equal estimated time, longest first: as many bins as `min_job` seconds of work allows (1..max_jobs), the longest function
    first into the lightest bin (so a function longer than a bin's share is alone in it). Returns [[name, ...], ...] ordered by estimate, longest first."""
    total = sum(est[n] for n in names)
    nbins = max(1, min(len(names), max_jobs, int(total // min_job)))
    heap = [(0.0, i) for i in range(nbins)]
    bins = [[] for _ in range(nbins)]
    for n in sorted(names, key=lambda n: (-est[n], n)):
        load, i = heapq.heappop(heap)
        bins[i].append(n)
        heapq.heappush(heap, (load + est[n], i))
    bins = [b for b in bins if b]
    bins.sort(key=lambda b: (-sum(est[n] for n in b), b[0]))
    return bins


def caps_for(names, plain_times, timeout, factor, deadline):
    """--cap-times: each function's own timeout in whole seconds, `factor` times its plain farm seconds, at least `timeout`, at most `deadline`
    (a function with no plain time gets `timeout`). The sanitized build runs a function several times slower than the plain one, so one fixed cap
    ended the slowest sanitized functions with 0 checks (st05_func_8010301C, Camera_scene_step: about 1000 s plain, 1800 s sanitized)."""
    return {n: int(math.ceil(min(deadline, max(timeout, factor * plain_times.get(n, 0.0))))) for n in names}


def mem_bytes(size):
    return int(size[:-1]) * (1 << (20 if size[-1] == "M" else 30))




sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite as mjs_suite  # noqa: E402
import tip_policy
import functest_mjs as mjs_binary  # noqa: E402


def mjs_worker(payload):
    import base64
    spec = json.loads(base64.urlsafe_b64decode(payload).decode())
    names = spec['names']
    if not names or any(not NAME_RE.fullmatch(n) for n in names) or len(names) != len(set(names)):
        raise ValueError('invalid batch names')
    san = spec['san']
    if 'binary' in spec:
        binary = Path(spec['binary'])
        if (binary.parent.parent != mjs_binary.RUNS or binary.is_symlink()
                or not BIN_RE.fullmatch(binary.name)
                or build_rev.sha256_file(binary) != spec['sha256']):
            raise ValueError('invalid house binary/hash')
    else:
        # Compatibility for older committed callers; new batches supply the one
        # verified build instead of building separately for each function group.
        subprocess.run(['nice', 'make', 'all', 'pc-san' if san else 'pc'], check=True)
        binary = ROOT / ('build/pc-san' if san else 'build/pc') / 'pc_functest'
    fail_on = None
    if san:
        import san_test
        os.environ.update(san_test.environment())
        fail_on = san_test.SANITIZER_REPORT
    mem = 0 if san else int(spec['mem_gb'] * (1 << 30))
    with fp.Supervisor() as sup:
        available, why = fp.discover(sup, binary, 60, mem)
        if available is None or not set(names) <= set(available):
            raise ValueError('batch differs from committed binary: ' + str(why))
        code, line = fp.run(sup, names, binary, min(16, max(1, int(os.environ.get('MJS_CPUS', '8')))),
                            spec['timeout'], mem, spec['verbose'], binary.parent / 'functest-times.json',
                            fail_on=fail_on, caps=spec['caps'])
    print(line or 'pc-functest: interrupted', flush=True)
    print('mjs-ft-batch: ' + json.dumps({'names': names, 'code': code, 'summary': line,
          'node': os.environ.get('MJS_NODE', '?'), 'cpus': os.environ.get('MJS_CPUS', '?')}), flush=True)
    return code


# A portable batch's PASS summary as functest_par.run prints it: `pc-functest: PASS (N checks, M function(s))`, optionally with
# `; rerun alone after a timeout: NAME PASS S s, ...` before the closing parenthesis (a function that hit its cap and passed alone;
# m7-ftrerun1: MJS 261213-063652-1981e2 was refused for the suffix).
BATCH_PASS_RE = re.compile(r'pc-functest: PASS \((\d+) checks, (\d+) function\(s\)(?:; rerun alone after a timeout: (.+))?\)')
BATCH_RERUN_RE = re.compile(r'(\w+) (PASS|FAIL) \d+ s')


def batch_pass_checks(summary, names):
    """The check count of a batch's PASS summary, or None when it is not a valid PASS for exactly `names`: the function count must
    equal the batch's, at least one check, and every rerun it names must be one of the batch's functions and say PASS."""
    match = BATCH_PASS_RE.fullmatch(summary or '')
    if not match or int(match[1]) < 1 or int(match[2]) != len(names):
        return None
    if match[3] is not None:
        reruns = match[3].split(', ')
        for rerun in reruns:
            part = BATCH_RERUN_RE.fullmatch(rerun)
            if not part or part[2] != 'PASS' or part[1] not in names:
                return None
        if len({r.split(' ', 1)[0] for r in reruns}) != len(reruns):
            return None
    return int(match[1])


def mjs_parse(argv):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--san', action='store_true')
    ap.add_argument('--binary')
    ap.add_argument('--times')
    ap.add_argument('--quick', action='store_true')
    ap.add_argument('--since')
    ap.add_argument('--slow-over', type=float, default=fp.SLOW_OVER)
    ap.add_argument('--timeout', type=float, default=fp.TIMEOUT)
    ap.add_argument('--list-timeout', type=float, default=fp.LIST_TIMEOUT)
    ap.add_argument('--mem-gb', type=float, default=fp.MEM_GB)
    ap.add_argument('--cap-times')
    ap.add_argument('--cap-factor', type=float, default=CAP_FACTOR)
    ap.add_argument('--deadline', type=float, default=14400)
    tip_policy.options(ap)
    ap.add_argument('--max-jobs', type=int, default=4)
    ap.add_argument('-j', '--jobs', type=int, default=8)
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--local', action='store_true', help='explicitly select the local backend (run heavy batches inside an MJS job)')
    ap.add_argument('--local-in-window', action='store_true', help=argparse.SUPPRESS)
    ap.add_argument('--mjs-worker', help=argparse.SUPPRESS)
    ap.add_argument('--only', action='append', default=[], help='select an exact registered function (repeatable)')
    ap.add_argument('--non-portable', action='store_true', help='house-only batch comparison or runtime constraint')
    ap.add_argument('--send-raw', action='store_true',
                    help='send portable batches the unstripped, uncompressed binary (the form before m7-shrinkbin1; comparison runs)')
    a = ap.parse_args(argv)
    if (a.since is not None or a.slow_over != fp.SLOW_OVER) and not a.quick:
        ap.error('--since and --slow-over need --quick')
    if not math.isfinite(a.slow_over) or a.slow_over < 0:
        ap.error('--slow-over must be finite and nonnegative')
    if not all(math.isfinite(v) and v > 0 for v in (a.timeout, a.list_timeout, a.deadline, a.cap_factor)):
        ap.error('timeouts and cap factor must be finite and positive')
    if not 1 <= a.max_jobs <= 4 or not 1 <= a.jobs <= 16 or not math.isfinite(a.mem_gb) or a.mem_gb < 0:
        ap.error('--max-jobs 1..4, --jobs 1..16, --mem-gb finite and nonnegative')
    return a


def main(argv=None):
    import base64
    a = mjs_parse(argv)
    staged = None
    staged_in_use = False
    deadline = tip_policy.Budget(a.deadline, a.queue_wait_cap)
    try:
        if a.mjs_worker:
            return mjs_worker(a.mjs_worker)
        if a.local:
            if not mjs_binary.mjs_host.inside_job():
                raise ValueError('--local is an explicit in-job backend; run it inside an MJS job')
        else:
            mjs_binary.mjs_host.require_caller('tools/pc/functest_farm.py')
        binary = Path(a.binary or ROOT / ('build/pc-san' if a.san else 'build/pc') / 'pc_functest')
        standard_binary = ROOT / ('build/pc-san' if a.san else 'build/pc') / 'pc_functest'
        local_reason = 'requested' if a.local else None
        if not local_reason and binary.resolve() != standard_binary.resolve():
            local_reason = 'custom binary'
        if not local_reason:
            try:
                rev = mjs_suite.committed(ROOT)
            except ValueError:
                local_reason = 'uncommitted work'
            if not local_reason and not mjs_suite.reachable():
                local_reason = 'MJS unavailable'
        if local_reason and not a.local:
            raise ValueError(f'MJS GAP: {local_reason}; function-test batches are MJS jobs only '
                             '(user 2026-12-01 22:11); report it')
        times = fp.confine_times(a.times or binary.parent / 'functest-times.json')
        if times is None:
            raise ValueError('times must be inside build/')
        fail_on, env = None, {}
        if a.san:
            import san_test
            env, fail_on = san_test.environment(), san_test.SANITIZER_REPORT
        os.environ.update(env)
        mem = 0 if a.san else int(a.mem_gb * (1 << 30))
        if not local_reason:
            # Build before discovery: a missing/stale binary must not become a
            # local test run, nor be rebuilt once per submitted batch.
            binary = mjs_binary.ensure_binary(binary, rev, san=a.san, timeout=deadline, priority=a.priority)
            names = mjs_binary.prepared_names(binary, rev, san=a.san)
        else:
            with fp.Supervisor() as sup:
                names, why = fp.discover(sup, binary, a.list_timeout, mem)
            if names is None:
                raise ValueError(str(why))
        if a.only:
            if len(a.only) != len(set(a.only)) or not set(a.only) <= set(names):
                raise ValueError('--only names must be unique registered functions')
            names = [n for n in names if n in a.only]
        quick = None
        if a.quick:
            listed = len(names)
            names, skipped, why = fp.quick_names(names, fp.load_times(times), a.since, a.slow_over)
            quick = (listed, skipped, why)
        caps = caps_for(names, load_farm_estimates(a.cap_times), a.timeout, a.cap_factor, a.deadline) if a.cap_times else {}
        if local_reason:
            print('functest_mjs: local backend: ' + local_reason, flush=True)
            with fp.Supervisor() as sup:
                code, line = fp.run(sup, names, binary, a.jobs, a.timeout, mem, a.verbose, times,
                                    quick=quick, fail_on=fail_on, caps=caps)
            print(line or 'pc-functest: interrupted', flush=True)
            return code
        if not names:
            print('pc-functest MJS: NO VERDICT (empty selection)', flush=True)
            return 2
        if any(not NAME_RE.fullmatch(n) for n in names) or len(names) != len(set(names)):
            raise ValueError('invalid or duplicate function names')
        portable = not (a.non_portable or (not a.san and a.mem_gb > 5))
        # Reserve 1 GiB for Python/runtime overhead. Split portable work into
        # more batches when each job fits fewer children than a house job.
        portable_cpus = a.jobs if a.san else (min(a.jobs, max(1, int(5 / a.mem_gb))) if a.mem_gb else 1)
        batch_limit = a.max_jobs * max(1, a.jobs // portable_cpus) if portable else a.max_jobs
        # Keep longest-first packing: a dominant function bounds its own batch.
        estimates = {n: fp.load_times(times).get(n, 1) for n in names}
        batches = plan(names, estimates, 1, min(batch_limit, len(names)))
        payloads = []
        for batch in batches:
            spec = dict(names=batch, san=a.san, timeout=a.timeout, mem_gb=a.mem_gb,
                        verbose=a.verbose, caps={n: caps[n] for n in batch if n in caps})
            if a.san:
                spec.update(mem_gb=0, asan_options=env['ASAN_OPTIONS'], ubsan_options=env['UBSAN_OPTIONS'])
            payloads.append(base64.urlsafe_b64encode(json.dumps(spec).encode()).decode())
        command = ['.venv/bin/python', 'tools/pc/functest_farm.py', '--mjs-worker', '{}']
        # only a portable batch uploads the binary: house batches read the staged copy at home (m7-shrinkbin1 r2)
        staged = mjs_binary.stage_binary(binary, rev, san=a.san, shrink=portable and not a.send_raw)
        if a.san and portable:
            print('functest_mjs: portable sanitizer batches use the build runtime image', flush=True)
        token = secrets.token_hex(8)
        remaining = payloads
        summaries = []
        groups = []
        for attempt in range(2):
            budget = int(deadline.run)
            if budget < 1:
                raise ValueError('deadline exhausted before retry')
            limit = max(1, budget // 2) if attempt == 0 else budget
            key = f'mml-ft-{rev}-{token}-a{attempt}'
            # Even an unconfirmed submit may have queued a job. A waiter error
            # cannot prove that MJS no longer needs the submitter's input.
            staged_in_use = True
            if not (portable and attempt == 0):
                remaining = mjs_binary.house_payloads(staged, remaining, rev=rev)
            mjs_binary.submitting(staged, remaining, key=key)
            if portable and attempt == 0:
                group = mjs_binary.submit_portable(rev, staged, remaining, cpus=portable_cpus, timeout=limit, key=key, priority=a.priority)
            else:
                group = mjs_suite.submit_map(rev, command, remaining, cpus=a.jobs, timeout=limit,
                            memory='12G' if attempt == 0 else '24G', key=key, name='functest', priority=a.priority)
            mjs_binary.submitting(staged, remaining, key=key, group=group)
            groups.append(group)
            print('functest_mjs: group ' + group, flush=True)
            result = mjs_suite.wait_group(group, deadline)
            if not mjs_binary.terminal_group(result):
                raise ValueError('group still needs staged input: ' + group)
            staged_in_use = False
            for directory in mjs_binary.house_directories(remaining):
                mjs_binary.remove_copy(directory)
            retry = []
            if sorted(j.get('item','') for j in result['jobs']) != sorted(remaining):
                raise ValueError('group item coverage differs from submitted batches')
            for job in result['jobs']:
                log = subprocess.check_output(['mjs', 'logs', job['id']], text=True, timeout=60)
                records = re.findall(r'^mjs-ft-batch: (.+)$', log, re.M)
                if attempt == 0 and mjs_suite.retryable(job):
                    retry.append(job['item'])
                    print(f"functest_mjs: retry {job['id']}: {job.get('reason') or job.get('exit')}", flush=True)
                    continue
                if len(records) == 1:
                    failed_record = json.loads(records[0])
                    expected_names = json.loads(base64.urlsafe_b64decode(job['item']))['names']
                    if (job['state'] == 'failed' and job['exit'] == 1 and failed_record.get('code') == 1
                            and failed_record.get('names') == expected_names
                            and re.fullmatch(r'pc-functest: FAIL \(.*\)(?:; failed: .+)?', failed_record.get('summary') or '')):
                        # the stripped binary's frames get file:line from the debug file kept home (m7-shrinkbin1)
                        print(mjs_binary.symbolize(log[-12000:], staged.parent))
                        print(f"pc-functest MJS: FAIL (group {group}; job {job['id']}; rev {rev})", flush=True)
                        return 1
                if job['state'] != 'done' or job['exit'] != 0 or len(records) != 1:
                    print(mjs_binary.symbolize(log[-12000:], staged.parent))
                    raise ValueError('batch failed or no unique strict verdict: ' + job['id'])
                record = json.loads(records[0])
                expected = json.loads(base64.urlsafe_b64decode(job['item']))['names']
                if record['code'] != 0 or record['names'] != expected or batch_pass_checks(record['summary'], expected) is None:
                    raise ValueError('invalid batch verdict: ' + job['id'])
                summaries.append(record)
            if not retry:
                break
            remaining = retry
        got = [n for r in summaries for n in r['names']]
        if sorted(got) != sorted(names):
            raise ValueError('missing or duplicate batch coverage')
        checks = sum(batch_pass_checks(r['summary'], r['names']) for r in summaries)
        print(f"pc-functest MJS{' QUICK' if quick else ''}: PASS ({checks} checks, {len(names)} function(s); groups {','.join(groups)}; rev {rev})")
        return 0
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print('functest_mjs: NO VERDICT: ' + str(error), file=sys.stderr)
        return 2
    finally:
        if staged is not None:
            if staged_in_use:
                print('functest_mjs: retained input until group is terminal: ' + str(staged), flush=True)
            else:
                mjs_binary.remove_copy(staged.parent)


if __name__ == "__main__":
    sys.exit(main())
