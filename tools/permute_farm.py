#!/usr/bin/env python3
"""Permute one committed function on MJS; collect retained results by job ID.

Historical filename retained. The submitting host always prepares the committed
revision in MJS before submitting a search with audited portable inputs.
"""
import argparse
import hashlib
import json
import math
import os
import re
import secrets
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import functest_farm as ff  # noqa: E402  (FarmError and the size rules)
import permute as pm  # noqa: E402

REMOTE = ff.REMOTE
SSH_DEFAULT = os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30")
FILES = ("base.c", "compile.sh", "settings.toml", "target.o")
MAXBYTES = 4 << 20
NOT_WRITTEN = ("settings.toml", "run.txt")      # read for the function's name and the job's id, never put in the permuter folder
RUN_RE = re.compile(r"^pf-[0-9a-f]{16}$")
FUNC_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]{0,63}$")


def parse_time(text):
    return pm.parse_time(text)


def write_results_safely(got, dest, label=None):
    """`write_results`, but a local failure (full disk, unwritable folder, --out naming a file) is a FarmError: callers keep the remote results on it."""
    try:
        return write_results(got, dest, label)
    except OSError as e:
        raise ff.FarmError(f"cannot write the results to {dest}: {e}") from e


def write_results(got, dest, label=None):
    """The result files of `got` into `dest` (not settings.toml, run.txt). With `label` (a collected job) nothing already there is overwritten with other bytes: an output
    folder that differs is written as output-S-N.LABEL/, permuter.log and job.txt as permuter.LABEL.log and job.LABEL.txt. Returns the paths written."""
    dest, written = Path(dest), []
    clash = {}
    for name, data in got.items():
        if name in NOT_WRITTEN:
            continue
        top = name.split("/")[0]
        if label and top.startswith("output-") and top not in clash:
            old = dest / top / "source.c"
            clash[top] = old.exists() and old.read_bytes() != got.get(top + "/source.c")
        if label and clash.get(top):
            name = f"{top}.{label}/{name.split('/', 1)[1]}"
        elif label and name in ("permuter.log", "job.txt"):
            stem, ext = name.split(".")
            if (dest / name).exists() and (dest / name).read_bytes() != data:
                name = f"{stem}.{label}.{ext}"
        p = dest / name
        if p.exists() and p.read_bytes() == data:
            continue
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        written.append(p)
    return written


def best_of(got):
    best = None
    for name in got:
        m = re.fullmatch(r"output-([0-9]+)-([0-9]+)/source\.c", name)
        if m:
            key = (int(m.group(1)), int(m.group(2)))
            if best is None or key < best[0]:
                best = (key, name.rsplit("/", 1)[0])
    return best


sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite as mjs_suite  # noqa: E402
import submit as mjs_submit  # noqa: E402
from tip_test import status as mjs_status  # noqa: E402
import portable_permuter as portable_pm  # noqa: E402
import codesnap  # noqa: E402
import host as mjs_host  # noqa: E402
MJS_RUNS = Path('/mjs/runs/mml-permute')
MJS_JOBS = Path('/mjs/jobs')
MJS_JOB_RE = re.compile(mjs_suite.JOB)


def mjs_run_path(value):
    p = Path(value)
    if p.parent != MJS_RUNS or not RUN_RE.fullmatch(p.name) or p.is_symlink():
        raise ValueError('invalid MJS permuter run path')
    return p


SEED_RE = re.compile(r'[0-9a-f]{64}')


def seed_bytes(path):
    """A prepared permuter seed (a self-contained base.c, e.g. from a permsweep batch): a regular text file under MAXBYTES."""
    p = Path(path)
    if p.is_symlink() or not p.is_file():
        raise ValueError(f'seed {p}: not a regular file')
    data = p.read_bytes()
    if not data or len(data) > MAXBYTES or b'\0' in data:
        raise ValueError(f'seed {p}: empty, binary or over {MAXBYTES} bytes')
    return data


def stage_seed(run, data):
    """Retain the seed bytes and their provenance for either preparation path."""
    folder = run / 'seed'
    folder.mkdir(mode=0o755)
    (folder / 'base.c').write_bytes(data)
    (folder / 'base.c').chmod(0o644)
    folder.chmod(0o755)
    return hashlib.sha256(data).hexdigest()


def worker_seed(run, spec):
    """The staged seed's bytes, checked against the request's sha256; None for a job without a seed."""
    want = spec.get('seed_sha256')
    if want is None:
        return None
    if not SEED_RE.fullmatch(str(want)):
        raise ValueError('invalid seed hash in request')
    if (run / 'seed').is_symlink() or (run / 'seed' / 'base.c').is_symlink():
        raise ValueError('symlink seed')
    data = seed_bytes(run / 'seed' / 'base.c')
    if hashlib.sha256(data).hexdigest() != want:
        raise ValueError('seed hash mismatch')
    return data


def caller_missing(root, spec):
    """Only absent build inputs select the house fallback; bad preflight stays an error."""
    root = Path(root)
    code_only = bool(os.environ.get('MML_CODE_ONLY'))
    if code_only:
        codesnap.require_checkout(root)
    names = ('build/' + spec['version'], 'build.ninja', 'objdiff.json')
    for name in names if code_only else ('extract', *names):
        if not (root / name).exists():
            return name + ' missing'
    units = pm.diff.load_units(root)
    if spec['unit']:
        selected = [u for u in units if u['name'] == spec['unit']]
        if not selected:
            return None  # prepare() reports the unknown unit; never hide it as missing infrastructure.
        unit = selected[0]
    else:
        if not any((root / u['target']).is_file() for u in units):
            return 'expected unit objects missing'
        unit = pm.diff.resolve(root, spec['func'])
    elf = pm.diff.linked_elf_path(root, unit)
    if not (root / unit['target']).is_file() or elf is None or not Path(elf).is_file():
        return 'expected/linked objects missing for ' + unit['name']
    if not all(p.is_file() for p in pm.expected_paths(root, unit['name'])[:2]):
        return 'expected assembly missing for ' + unit['name']
    return None


def prepare_start(run, spec, root):
    """The same unit preparation, seed compilation and linked gates on both paths."""
    seed = worker_seed(run, spec)
    pm.build_missing(root, spec['func'], spec['unit'], spec['version'])
    if os.environ.get('MML_CODE_ONLY'):
        # Snapshots omit ninja's log: existing objects can still be dirty.
        # Refresh the comparison before the importer and stale-input gate.
        unit = pm.diff.resolve(root, spec['func'], spec['unit'])
        elf = pm.diff.linked_elf_path(root, unit)
        targets = [unit['target']]
        if elf is not None:
            targets.append(Path(elf).relative_to(root).as_posix())
        subprocess.run(['ninja', f'-j{pm.build_jobs()}', *targets], cwd=root, check=True)
    unit, directory = pm.prepare(root, spec['func'], spec['unit'], spec['version'], type_passes=bool(spec.get('type_passes')))
    if seed is not None:
        (directory / 'base.c').write_bytes(seed)
        # Never fingerprint the importer's object after replacing its source.
        (directory / 'base.o').unlink(missing_ok=True)
        subprocess.run(['bash', str(directory / 'compile.sh'), str(directory / 'base.c'),
                        '-o', str(directory / 'base.o')], cwd=root, check=True)
        if not (directory / 'base.o').is_file() or (directory / 'base.o').is_symlink():
            raise ValueError('seed compiler did not produce a regular base.o')
        print(f"permute: start is the prepared seed sha256 {spec['seed_sha256']}", flush=True)
    start = pm.check_start(root, unit, spec['func'], directory)
    print('permute: ' + start, flush=True)
    return unit, directory, start


def prepare_portable(run, spec, root, unit, directory, start):
    score = re.search(r'imported start score (\d+)', start)
    if not score:
        raise ValueError('linked preparation did not report its imported score')
    prepared_spec = dict(spec, unit=unit['name'], base_score=int(score[1]))
    _, stages = pm.unit_stages(unit['name'], unit['source'], spec['version'])
    outer = portable_pm.build(root, directory, stages, prepared_spec,
                              (directory.parent.parent / 'target-src.s').read_text(), pm.PRELUDE)
    stage = run / 'prepared.tmp'
    stage.mkdir()
    for name, body in outer.items():
        (stage / name).write_bytes(body)
    mjs_suite.readable_tree(stage)
    stage.rename(run / 'prepared')


def mjs_permute_worker(value, root=ROOT):
    import shutil
    run = mjs_run_path(value)
    spec = json.loads((run / 'request.json').read_text())
    seed = worker_seed(run, spec)
    actual = subprocess.check_output(['git','rev-parse','HEAD'], cwd=root, text=True).strip()
    if actual != spec['rev']:
        raise ValueError('worker revision mismatch')
    unit, directory, start = prepare_start(run, spec, root)
    if spec.get('portable'):
        prepare_portable(run, spec, root, unit, directory, start)
        print('mjs-permute: one-function bundle prepared; no search in the preparation job', flush=True)
        return 0
    rc = pm.run_permuter(root, directory, ['-j', os.environ.get('MJS_CPUS','1'), '--stop-on-zero'], spec['seconds'])
    if rc not in (0, -signal.SIGINT):
        raise ValueError('permuter/guard failed: ' + str(rc))
    # Publish only permitted regular package/result files, atomically as one folder.
    stage = run / 'result.tmp'
    stage.mkdir()
    for source in directory.rglob('*'):
        rel = source.relative_to(directory)
        if source.is_symlink() or not source.is_file():
            continue
        if len(rel.parts) == 1 and source.name in FILES:
            pass
        elif len(rel.parts) == 2 and re.fullmatch(r'output-\d+-\d+', rel.parts[0]) and rel.name in ('source.c','score.txt','diff.txt'):
            pass
        else:
            continue
        dest = stage / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, dest)
    seed_note = f" seed={spec['seed_sha256']}" if seed is not None else ''
    (stage / 'job.txt').write_text(f"node={os.environ.get('MJS_NODE','?')} cpus={os.environ.get('MJS_CPUS','1')} rc={rc} rev={spec['rev']}{seed_note}\n")
    (stage / 'result.json').write_text(json.dumps(dict(rev=spec['rev'],func=spec['func'],unit=unit['name'],rc=0,
                                                       seed_sha256=spec.get('seed_sha256'))))
    mjs_suite.readable_tree(stage)
    stage.rename(run / 'result')
    print('mjs-permute: result ' + str(run / 'result'), flush=True)
    return 0


def mjs_job_run(record):
    if not str(record.get('key','')).startswith('mml-pm-'):
        raise ValueError('job is not an MML MJS permuter job')
    argv = record.get('argv') or []
    try:
        value = argv[argv.index('--mjs-worker')+1]
    except (ValueError, IndexError):
        raise ValueError('job has no retained run directory') from None
    return mjs_run_path(value)


def wait_job(job, seconds):
    """One bounded wait. Timeout never cancels or resubmits an active job."""
    try:
        subprocess.run(['mjs', 'wait', job, '--timeout', str(int(seconds))], timeout=seconds + 30, check=False)
    except subprocess.TimeoutExpired:
        raise ValueError('wait ended; job retained for --collect: ' + job) from None
    record = mjs_status(job)
    if record.get('active') or record.get('state') in ('queued', 'starting', 'running'):
        raise ValueError('wait ended; job retained for --collect: ' + job)
    print(subprocess.check_output(['mjs', 'logs', job], text=True, timeout=60)[-6000:], flush=True)
    return record


def portable_resume(run, spec, dest, root, detach=False):
    """Resume a completed house preparation, or reattach its single search ID.

    --collect of the preparation ID resumes the requested work. An exclusive
    submit marker prevents parallel collectors or an uncertain reply from
    launching a second search. The input receipt is retained through completion.
    """
    mjs_host.require_caller('tools/permute.sh')
    receipt = run / 'portable.json'
    if receipt.exists():
        if receipt.is_symlink():
            raise ValueError('symlink portable receipt')
        job = json.loads(receipt.read_text())['job']
    else:
        try:
            with (run / 'portable.submitting').open('x') as marker:
                marker.write(f'mml-pm-{spec["rev"]}-{spec["token"]}-search\n')
        except FileExistsError:
            raise ValueError('portable submit already attempted; reconcile retained search key before collecting') from None
        job, staged_name = portable_pm.submit(root, run / 'prepared', spec)
        receipt.write_text(json.dumps(dict(job=job)) + '\n')
        # Sweep reattachment matches both the key and an argv element. The
        # portable argv names its own input folder, never the house run share.
        key = f'mml-pm-{spec["rev"]}-{spec["token"]}-search'
        print(f'permute_farm: submitting attempt 1 as key {key} in {staged_name}', flush=True)
        print(f'permute_farm: job {job} submitted', flush=True)
    if not MJS_JOB_RE.fullmatch(job):
        raise ValueError('invalid portable receipt job')
    if detach:
        print(f'permute_farm: search retained; resume with --collect {job}', flush=True)
        return 0
    wait_job(job, spec['seconds'] + 120 + spec.get('queue_wait', 21600))
    return mjs_collect(job, dest, root)


def portable_result(record, job):
    argv = record.get('argv') or []
    if len(argv) < 5 or argv[-1] != 'permuter':
        raise ValueError('job has no portable permuter entry')
    name, digest = argv[-3:-1]
    if not re.fullmatch(r'permuter-[0-9a-f]{64}-[A-Za-z0-9_-]+', name) or argv[-4] != name + '/entry.sh':
        raise ValueError('invalid portable input identity')
    work = MJS_JOBS / job / 'work'
    for path in (MJS_JOBS / job, work, work / name, work / 'permuter-work', work / 'permuter-work/result'):
        if path.is_symlink():
            raise ValueError('symlink portable result path')
    manifest, _ = portable_pm.entry.verify(work / name, digest)
    spec = manifest['request']
    if record.get('key') != f'mml-pm-{spec["rev"]}-{spec["token"]}-search':
        raise ValueError('portable key/request mismatch')
    return spec, work / 'permuter-work/result'


def mjs_collect(job, dest=None, root=ROOT, detach=False):
    if not MJS_JOB_RE.fullmatch(job):
        raise ValueError('expected an MJS job ID')
    record = mjs_status(job)
    portable = (record.get('argv') or [])[-1:] == ['permuter']
    run = None if portable else mjs_job_run(record)
    if record.get('active') or record.get('state') in ('queued','starting','running'):
        print(f'{job} {run} score none partial', flush=True)
        return 2
    if record.get('state') != 'done' or record.get('exit') != 0:
        raise ValueError(f"{job}: {record.get('state')} exit {record.get('exit')} ({record.get('reason')})")
    if portable:
        spec, result = portable_result(record, job)
    else:
        spec = json.loads((run / 'request.json').read_text())
        if record.get('key') != f"mml-pm-{spec['rev']}-{run.name[3:]}":
            raise ValueError('scheduler key/request mismatch')
        if spec.get('portable'):
            return portable_resume(run, spec, dest, root, detach)
        result = run / 'result'
    if result.is_symlink():
        raise ValueError('symlink result directory')
    proof = json.loads((result / 'result.json').read_text())
    if (proof.get('rev') != spec['rev'] or proof.get('func') != spec['func'] or proof.get('rc') != 0
            or proof.get('seed_sha256') != spec.get('seed_sha256')):
        raise ValueError('result provenance mismatch')
    got = {}
    for source in result.rglob('*'):
        rel = source.relative_to(result)
        if source.is_symlink():
            raise ValueError('symlink in retained result')
        if not source.is_file():
            continue
        name = str(rel)
        if name in FILES + ('job.txt',) or re.fullmatch(r'output-\d+-\d+/(?:source\.c|score\.txt|diff\.txt)', name):
            if source.stat().st_size > MAXBYTES:
                raise ValueError('oversized retained result')
            got[name] = source.read_bytes()
    if not all(name in got for name in FILES):
        raise ValueError('incomplete package in result')
    dest = Path(dest) if dest else root / 'build' / spec['version'] / 'permute' / spec['func'] / ('mjs-' + job)
    write_results_safely(got, dest, label=job)
    best = best_of(got)
    # A portable preparation can finish long before the search is even
    # submitted. Only successful final collection may release the run.
    if 'sweep' in spec and re.fullmatch(r'[0-9a-f]{16}', spec.get('token', '')):
        folder = mjs_run_path(MJS_RUNS / ('pf-' + spec['token']))
        try:
            request = json.loads((folder / 'request.json').read_text())
            if all(request[k] == spec[k] for k in ('rev', 'token', 'func', 'sweep', 'portable')):
                with (folder / 'harvest.json').open('x') as receipt:
                    json.dump(dict(job=job, rev=spec['rev'], token=spec['token'], func=spec['func']), receipt)
        except FileExistsError:
            pass
        except (OSError, ValueError) as exc:
            print(f'permute: harvest receipt skipped: {exc}', file=sys.stderr)
    print(f"{job} {dest} score {best[0][0] if best else 'none'}", flush=True)
    if best:
        print(f"permute: best result: {dest / best[1]}/source.c (permuter score {best[0][0]}); then `ninja && tools/diff.py {spec['func']}`", flush=True)
    else:
        print(f'permute: no output written: nothing scored better than the start. Results go to {dest}/output-<score>-<n>/', flush=True)
    return 0


def mjs_parse(argv):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('func', nargs='?')
    ap.add_argument('--unit')
    ap.add_argument('--version', choices=['us'], default='us')
    ap.add_argument('--time', default='10m')
    ap.add_argument('--cores', type=int, default=8)
    ap.add_argument('--mem', default='12G', help='house preparation/build memory (or --non-portable search)')
    ap.add_argument('--search-mem', default='2G', help='portable search memory, at most 6G; independent of preparation')
    ap.add_argument('--non-portable', action='store_true', help='old house-only build/search path for comparison or unsupported closure')
    ap.add_argument('--detach', action='store_true', help='submit/resume once, print the retained ID and return; use --collect to continue')
    ap.add_argument('--deadline', type=float)
    ap.add_argument('--queue-wait', type=float, default=21600)
    ap.add_argument('--retries', type=int, choices=(0,1), default=1, help='one timeout/lost/137 retry within --deadline; 0 disables it')
    ap.add_argument('--out')
    ap.add_argument('--workdir')
    ap.add_argument('--seed', help='a prepared permuter start (self-contained base.c) used instead of the imported one; staged in the run folder, sha256-checked')
    ap.add_argument('--type-passes', action='store_true', help='keep the permuter passes that rewrite declared callee/extern types (off by default: m7-permtune1)')
    ap.add_argument('--collect', nargs='+')
    ap.add_argument('--mjs-worker', help=argparse.SUPPRESS)
    # Compatibility with the sweep's old argv; these never select a farm host.
    ap.add_argument('--where', choices=['any'], default='any', help=argparse.SUPPRESS)
    ap.add_argument('--remote', default=REMOTE, help=argparse.SUPPRESS)
    ap.add_argument('--ssh', default=SSH_DEFAULT, help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    try:
        a.seconds = int(parse_time(a.time))
    except (ValueError, OverflowError) as error:
        ap.error(str(error))
    if not 1 <= a.seconds <= 21600 or not 1 <= a.cores <= 16:
        ap.error('--time 1s..6h and --cores 1..16')
    if not ff.SIZE_RE.fullmatch(a.mem) or not 1 <= ff.mem_bytes(a.mem) <= 24 * (1 << 30):
        ap.error('--mem must be a size up to 24G')
    if not re.fullmatch(r'[1-9][0-9]*[KMG]', a.search_mem) or not 1 <= ff.mem_bytes(a.search_mem) <= 6 * (1 << 30):
        ap.error('--search-mem must be a size up to 6G')
    a.deadline = a.deadline or a.seconds + 1800
    if not math.isfinite(a.deadline) or not 0 < a.deadline <= 86400 or not math.isfinite(a.queue_wait) or not 0 < a.queue_wait <= 86400:
        ap.error('deadline/queue wait must be finite, positive and at most 1 day each')
    if not a.mjs_worker and not a.collect and (not a.func or not FUNC_RE.fullmatch(a.func)):
        ap.error('FUNC required, or --collect JOB')
    return a


def main(argv=None, root=ROOT):
    a = mjs_parse(argv)
    job = None
    try:
        if a.mjs_worker:
            return mjs_permute_worker(a.mjs_worker, root)
        mjs_host.require_caller('tools/permute.sh')
        if a.collect:
            if a.detach:
                return max(mjs_collect(j, a.out, root, detach=True) for j in a.collect)
            return max(mjs_collect(j, a.out, root) for j in a.collect)
        seed = seed_bytes(a.seed) if a.seed else None
        rev = mjs_suite.committed(root)
        if not mjs_suite.reachable():
            print('permute_farm: MJS unavailable; permuter runs are MJS jobs only '
                  '(user 2026-12-01 22:11); report it', file=sys.stderr)
            return 2
        dest = a.out or (str(Path(a.workdir) / 'results') if a.workdir else None)
        if dest:
            Path(dest).mkdir(parents=True, exist_ok=True)
        end = time.monotonic() + a.deadline
        for attempt in range(a.retries + 1):
            remaining = int(end - time.monotonic())
            if remaining < 1:
                raise ValueError('permuter deadline exhausted before retry')
            # Leave a retry budget, but give the first build at least search+600s.
            budget = min(remaining, max(a.seconds+600, remaining//2)) if attempt < a.retries else remaining
            token = secrets.token_hex(8)
            run = MJS_RUNS / ('pf-' + token)
            mjs_suite.shared_run(run)
            request = dict(rev=rev,func=a.func,unit=a.unit,version=a.version,seconds=a.seconds,sweep=bool(a.workdir),
                           portable=not a.non_portable,token=token,cores=a.cores,search_mem=a.search_mem,queue_wait=a.queue_wait)
            if a.type_passes:
                request['type_passes'] = True
            if seed is not None:
                request['seed_sha256'] = stage_seed(run, seed)
            (run / 'request.json').write_text(json.dumps(request))
            (run / 'request.json').chmod(0o644)
            key = f'mml-pm-{rev}-{token}'
            print(f"permute: {a.func} ({a.unit or 'auto'}): permuter directory {dest or run}", flush=True)
            # A fully built host tree is still only a submitting host. Unit
            # compilation, linked preflight, fingerprints and bundling run in
            # the pinned preparation job, which never invokes the scheduler.
            print(f'permute_farm: submitting attempt {attempt+1} as key {key} in {run}', flush=True)
            logo = codesnap.needs_home(a.func, a.unit, root)
            code_only = not logo and codesnap.code_only_available(rev, root)
            print('mjs-permute: code-only snapshot preparation' if code_only else
                  'mjs-permute: game-data preparation (LOGO pictures or snapshot missing)', flush=True)
            route = '--code-only' if code_only else '--game-data'
            args = [sys.executable,str(root / 'tools/mjs/run.py'),rev,route,'-d','-c',str(a.cores),
                    '-m',a.mem if attempt == 0 else '24G','-t',str(budget),
                    '-n','mml-permute','--key',key,'--','.venv/bin/python','tools/permute_farm.py','--mjs-worker',str(run)]
            reply = mjs_submit.submit(args, key)  # a timeout retries once with the same key (tools/mjs/submit.py)
            print(reply.stdout, end='', flush=True)
            ids = re.findall(r'^(' + mjs_suite.JOB + r')$', reply.stdout, re.M)
            if reply.returncode or len(ids) != 1:
                raise ValueError('submit unconfirmed; retain key/run directory for sweep reattachment')
            job = ids[0]
            print(f'permute_farm: job {job} submitted', flush=True)
            if a.detach:
                print(f'permute_farm: retained; resume with --collect {job} --detach (preparation) or --collect {job}', flush=True)
                return 0
            record = wait_job(job, remaining + a.queue_wait)
            if attempt < a.retries and mjs_suite.retryable(record):
                print(f"permute_farm: retry {job}: {record.get('reason') or record.get('exit')}",flush=True)
                continue
            return mjs_collect(job, dest, root)
    except KeyboardInterrupt:
        if job:
            # Retain scheduler identity and artifacts for the sweep/--collect.
            print(f'permute_farm: interrupted; job {job} run folder kept for --collect; not cancelled; exit 2', flush=True)
        return 2
    except (OSError, ValueError, ff.FarmError, pm.PermuteError, subprocess.SubprocessError) as error:
        print('permute_farm: MJS error: ' + str(error), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
