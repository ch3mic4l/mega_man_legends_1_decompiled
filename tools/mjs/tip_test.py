#!/usr/bin/env python3
"""Servbot command job: keyed MJS submission and scheduler-backed verdicts.

The checker consults MJS even if the launch/wait process died. Relaunching the
same revision, steps and attempt reattaches to the original jobs. A split
half that failed or was lost without a verdict gets one same-key retry.

Routing (m7-gatecode1fix1; review of m7-gatecode1 r1, finding 2). When REV is the clean committed HEAD and a code-only
snapshot matches it (tools/mjs/codesnap.py), the steps run as ONE gate plan (tools/mjs/gateplan.py) of up to four parts:

  home      `--game-data`: `make check` (whole: archives, LOGO, disc verify), the runtime programs measured as reading disc data (HOME_RUNTIME) and pc-san-test's disc part
            (tools/mjs/sanparts.py disc: the disc-image check programs and the game on the disc and the CHD);
  code      `--code-only` (MJS may place it off the home hosts): the code build, `make pc-check`, `make hygiene` (its
            untested_functional.py --check reads LOGO's C files from the tracked splat yaml there; m7-homeshrink1), `make pc` and every runtime
            program of `make pc-test` measured code-only, pc_cardtest, and pc-san-test's code part (sanparts.py code:
            controls, programs, GTE replay);
  functest  pc_functest's function batches through tools/pc/functest_farm.py run HERE, on the submitting host, as the
            MJS client it is (its build job, then portable plain batches, or image batches with --san); no job submits
            children. pc-test-quick passes --quick.

The verdict is gateplan.evaluate over that plan: PASS only when every part passed at REV. Otherwise (REV is not the clean
HEAD, or no snapshot) one home job runs every step as before, with the in-job function-test backend, and a `mjstest: route:`
line says why. Launch exit: 0 PASS, 1 FAIL, 2 no verdict (running, or no retained record). Check exit (Servbot contract):
0 PASS, 1 FAIL / final NO VERDICT / permanent check error (summary line first), 2 still running, 3 transient `mjs` client error.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shlex
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import submit as mjs_submit  # noqa: E402
import gateplan  # noqa: E402
import tip_policy
from submit import PRIORITY

JOB = r'\d{6}-\d{6}-[0-9a-f]{6}'
ALLOWED = {'check', 'pc-check', 'pc-test', 'pc-test-quick', 'pc-san-test', 'hygiene'}
PY = '.venv/bin/python'

# The runtime programs of `make pc-test` (Makefile PC_RUNTIME_TESTS, one list), each with its command. HOME_RUNTIME: those
# measured as reading disc data on the code-only route (code-only probe MJS 261209-102502-17d548; docs/mjs.md "Gate routing");
# every other one runs in the code half.
RUNTIME = [('pc_selftest', 'build/pc/pc_selftest'), ('pc_gputest', 'build/pc/pc_gputest'),
           ('pc_gpusoft', 'build/pc/pc_gpusoft'), ('pc_gtetest', 'build/pc/pc_gtetest'), ('pc_cdtest', 'build/pc/pc_cdtest'),
           ('pc_xatest', 'build/pc/pc_xatest'),
           ('pc_xaplay --dummy', 'build/pc/pc_xaplay --dummy $(cat build/pc/xatest-work/play.args)'),
           ('pc_padtest', 'build/pc/pc_padtest'), ('pc_padinput', 'build/pc/pc_padinput'),
           ('pc_datatest', 'build/pc/pc_datatest'), ('pc_libgtetest', 'build/pc/pc_libgtetest'),
           ('pc_threadtest', 'build/pc/pc_threadtest'),
           ('pc_sndtest', f'{PY} tools/mml_temp.py run pc build/pc/pc_sndtest'), ('pc_sputest', 'build/pc/pc_sputest'),
           ('pc_videotest', 'build/pc/pc_videotest'),
           ('pc_launcher_demo', f'{PY} tools/mml_temp.py run --timeout 30 pc build/pc/pc_launcher_demo --test')]
HOME_RUNTIME = frozenset()
TAIL = ' 2>&1 | tail -n 30'
MAKE_PC = ('make pc', 'nice make pc' + TAIL)
MAKE_PC_SAN = ('make pc-san', 'nice make pc-san' + TAIL)
# sizes per part (-c, -m, -t): jobs are killed at -t (measured: docs/mjs.md "Gate routing", tip-test table)
HOME_SIZE, HOME_SAN_SIZE = ('4', '8G', '45m'), ('8', '16G', '2h')
CODE_SIZE, CODE_SAN_SIZE = ('4', '12G', '45m'), ('8', '16G', '90m')
# the host function batches: tools/pc/functest_farm.py as `make pc-test-farm` and san_test.py --functest-mjs call it
FUNCTEST = {'pc-test': ['tools/pc/functest_farm.py'], 'pc-test-quick': ['tools/pc/functest_farm.py', '--quick'],
            'pc-san-test': ['tools/pc/functest_farm.py', '--san', '--binary', 'build/pc-san/pc_functest', '-j', '16',
                            '--timeout', '1800', '--deadline', '14400']}


def steps(value):
    values = value.split(',')
    if not values or any(v not in ALLOWED for v in values):
        raise ValueError('steps must be comma-separated local make targets: ' + ','.join(sorted(ALLOWED)))
    return values


def key(rev, targets, attempt=0):
    return 'mml-tip-' + rev + '-' + hashlib.sha256(','.join(targets).encode()).hexdigest()[:12] + '-a' + str(attempt)


def routed(targets):
    """(home checks, code checks, host parts [(half, target)]) of the split route; a check name occurs once."""
    import gate
    home, code, host = [], [], []

    def add(part, item):
        if item not in part:
            part.append(item)
    for t in targets:
        if t == 'check':
            add(home, ('make check', gate.MAKE_CHECK))
        elif t == 'hygiene':
            add(code, ('make hygiene', 'make hygiene' + TAIL))     # m7-homeshrink1: code-only since untested_functional's fix
        elif t == 'pc-check':
            add(code, ('make pc-check', 'make pc-check' + TAIL))
        elif t in ('pc-test', 'pc-test-quick'):
            add(code, MAKE_PC)
            for name, cmd in RUNTIME:
                if name in HOME_RUNTIME:
                    add(home, MAKE_PC)
                    add(home, (name, cmd))
                else:
                    add(code, (name, cmd))
            add(code, ('pc_cardtest', 'build/pc/pc_cardtest'))
            host.append(('functest', t))
        elif t == 'pc-san-test':
            add(code, MAKE_PC_SAN)
            add(code, ('pc-san part code', f'{PY} tools/mjs/sanparts.py code'))
            add(home, MAKE_PC_SAN)
            add(home, ('pc-san part disc', f'{PY} tools/mjs/sanparts.py disc'))
            host.append(('functest-san', t))
    if [t for t in targets if t in ('pc-test', 'pc-test-quick')][1:]:
        raise ValueError('pc-test and pc-test-quick together: choose one')
    return home, ([gate.CODE_BUILD, *code] if code else []), host


def route(rev, head, dirty, resolve=None, entry=None):
    """(snapshot, None) for the split route, or (None, `mjstest: route: home (...)` line). HEAD: the worktree's HEAD (None
    when unreadable); DIRTY: uncommitted tracked or untracked files; RESOLVE(rev) -> snapshot or None (codesnap.resolve);
    ENTRY(rev) -> REV's tools/mjs/code_entry.py text or None (gate.entry_refusal: the code half runs REV's own entry)."""
    if head != rev or dirty:
        return None, 'mjstest: route: home (the revision is not the clean committed HEAD: host function batches need it)'
    import codesnap
    try:
        found = (resolve or (lambda r: codesnap.resolve(r, ROOT)))(rev)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        return None, f'mjstest: route: home (code-only snapshot unusable: {e})'
    if found is None:
        return None, 'mjstest: route: home (no code-only snapshot for this revision or its split digest)'
    import gate
    refused = gate.entry_refusal(rev, found[2], entry)
    if refused:
        return None, f'mjstest: route: home ({refused})'
    return found, None


def plan(rev, targets, attempt, found, priority=PRIORITY, rerun=False):
    """(plan record, [(half, checks, run.py argv)], route line) of the split route on snapshot FOUND. RERUN: every job half's
    submission carries MJS F75 `--rerun-failed` (m7-rerunfail1fix1); its key, the plan id and the record stay the same."""
    import gate
    home, code, host = routed(targets)
    parts = ([('home', home, None)] if home else []) + ([('code', code, None)] if code else []) \
        + [(h, [f'pc-functest ({t})'], t) for h, t in host]
    why = f'mjstest: route: split (code half on the {found[2]} snapshot {found[0]})'
    pid = gateplan.plan_id('tip-test', 'tip-test', rev, [(h, gate.script(c) if t is None else ' '.join(FUNCTEST[t]))
                                                         for h, c, t in parts])
    base, san = key(rev, targets, attempt), 'pc-san-test' in targets
    out, halves = [], []
    for h, checks, t in parts:
        if t is not None:
            halves.append((h, None, checks, True))
            continue
        body = gate.script(checks, gateplan.header(pid, 'tip-test', 'tip-test', rev, h))
        c, m, tl = (HOME_SAN_SIZE if san else HOME_SIZE) if h == 'home' else (CODE_SAN_SIZE if san else CODE_SIZE)
        k = f'{base}-{h}-{gate.plan_digest(body)}'
        argv = [PY, 'tools/mjs/run.py', rev, '--tip-submit', '--code-only' if h == 'code' else '--game-data', '-d',
                *tip_policy.priority_args(priority), '-c', c, '-m', m, '-t', tl, '-n', f'mml-tip-{h}', '--key', k, *RERUN[rerun],
                '--', 'bash', '-c', body]
        out.append((h, checks, argv))
        halves.append((h, k, [n for n, _c in checks], False))
    return gateplan.new('tip-test', 'tip-test', rev, why, halves, pid), out, why


# MJS F75 (m7-rerunfail1fix1): with --key, a submit whose key's newest job ended failed, cancelled or lost queues a fresh job
# under the same key; a done, queued or running job's id comes back as before. Every tip_test submit is keyed, so run.py's
# "needs --key" guard always holds; the host function batches key each run afresh and need no flag.
RERUN = {False: (), True: ('--rerun-failed',)}


class TransientError(ValueError):
    """Temporary scheduler/client failure (e.g. mjs CLI failed or timed out); check retries next pass."""


def status(job):
    try:
        p = subprocess.run(['mjs', 'status', job, '--json'], text=True, capture_output=True, timeout=60)
    except (OSError, subprocess.SubprocessError) as error:
        raise TransientError(f'MJS status failed: {error}') from error
    if p.returncode:
        raise TransientError('MJS status unavailable: ' + p.stderr.strip())
    try:
        record = json.loads(p.stdout)
    except ValueError as error:
        raise TransientError(f'MJS status unreadable: {error}') from error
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


WORDS = {0: 'PASS', 1: 'FAIL', 2: 'NO VERDICT'}
_GATEPLAN_MJS_FETCH = gateplan.mjs_fetch


def _plan_fetch(job):
    """Check-mode plan fetch: raises TransientError on mjs CLI failure/timeout, ValueError on missing record."""
    record = status(job)
    if record.get('state') in {'queued', 'running', 'starting'} or record.get('active'):
        return record, ''
    return record, _plan_log(job)


def _plan_log(job):
    try:
        p = subprocess.run(['mjs', 'logs', job], text=True, capture_output=True, timeout=120)
    except (OSError, subprocess.SubprocessError) as error:
        raise TransientError(f'MJS logs failed: {error}') from error
    if p.returncode:
        raise TransientError('MJS logs unavailable: ' + p.stderr.strip())
    return p.stdout


def plan_verdict(rev, path, fetch=None):
    rec = gateplan.load(path)
    if rec.get('rev') != rev:
        raise ValueError(f'plan {path} is for {rec.get("rev")}, not {rev}')
    rc, lines = gateplan.evaluate(rec, fetch or gateplan.mjs_fetch)
    print('\n'.join(lines), flush=True)
    word = 'RUNNING' if rc == 2 and any('no verdict yet' in x for x in lines) else WORDS[rc]
    print(f'mjstest {rev}: {word} (plan {rec["plan"]})', flush=True)
    return rc


def _plan_in_progress(rec, exit_file=None):
    """True when an incomplete plan still has active submission or host-batch collection in progress."""
    if rec.get('complete'):
        return False
    if exit_file and Path(exit_file).exists():
        return False
    halves = rec.get('halves') or []
    names = [h.get('half') for h in halves]
    if not halves or len(set(names)) != len(names) or any(n not in gateplan.HALVES for n in names):
        return False
    if 'single' in names and len(names) != 1:
        return False
    jobs = [h.get('job') for h in halves if not h.get('host') and h.get('job') is not None]
    if len(set(jobs)) != len(jobs):
        return False
    return (any(h.get('job') is None for h in halves if not h.get('host'))
            or any(not isinstance(h.get('result'), dict) for h in halves if h.get('host')))


def check_plan(rev, path, fetch=None, exit_file=None):
    rec = gateplan.load(path)
    if rec.get('rev') != rev:
        raise ValueError(f'plan {path} is for {rec.get("rev")}, not {rev}')
    if fetch is None:
        fetch = _plan_fetch if gateplan.mjs_fetch is _GATEPLAN_MJS_FETCH else gateplan.mjs_fetch
    rc, lines = gateplan.evaluate(rec, fetch)
    running = rc == 2 and (any('no verdict yet' in x for x in lines) or _plan_in_progress(rec, exit_file))
    word = 'RUNNING' if running else WORDS[rc]
    print(f'mjstest {rev}: {word} (plan {rec["plan"]})', flush=True)
    print('\n'.join(lines), flush=True)
    return 2 if running else (1 if rc == 2 else rc)


def check(rev, targets, out_file, attempt=0, exit_file=None):
    # Never trust the waiter's exit file for MJS jobs: a dead waiter says nothing about MJS.
    # For an incomplete plan (complete=False), an existing exit_file means launch exited before finishing submission/host batches.
    if not out_file:
        raise ValueError('no --out-file given')
    out = Path(out_file).read_text()
    plans = re.findall(r'^mjstest: ' + re.escape(rev) + r' plan (\S+)$', out, re.M)
    if plans:
        return check_plan(rev, plans[-1], exit_file=exit_file)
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


def host_functest(target, run=subprocess.run, *, priority=PRIORITY, cap=None):
    """Run the function batches of TARGET here (the submitting host): (exit, last `pc-functest` line)."""
    args = [sys.executable, *FUNCTEST[target], *tip_policy.priority_args(priority)]
    if cap is not None:
        args.extend(['--queue-wait-cap', str(cap)])
    p = run(args, cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = p.stdout or ''
    print(text[-6000:], end='', flush=True)
    lines = [x for x in text.splitlines() if x.startswith(('pc-functest', 'functest_mjs: NO VERDICT'))]
    return p.returncode, (lines[-1] if lines else 'no pc-functest line')


def worktree_state():
    """(HEAD or None, dirty) of this worktree; an unreadable tree is (None, True): the home route."""
    try:
        head = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True, stderr=subprocess.DEVNULL).strip()
        dirty = bool(subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal'], cwd=ROOT,
                                             text=True, stderr=subprocess.DEVNULL).strip())
    except (OSError, subprocess.CalledProcessError):
        return None, True
    return head, dirty


def launch(rev, targets, wait=15000, attempt=0, state=None, resolve=None, entry=None, rerun=False, **policy):
    """STATE: (HEAD, dirty) of the worktree (default worktree_state()); the split route when route() allows it, else the
    one home job (launch_single, unchanged). RESOLVE, ENTRY: as route(). RERUN: `--rerun-failed` on every keyed submit."""
    head, dirty = state or worktree_state()
    found, why = route(rev, head, dirty, resolve, entry)
    if found is None:
        print(why, flush=True)
        if rerun:
            return launch_single(rev, targets, wait, attempt, rerun=True, **policy)
        return launch_single(rev, targets, wait, attempt, **policy)
    if rerun:
        return launch_split(rev, targets, wait, attempt, found, rerun=True, **policy)
    return launch_split(rev, targets, wait, attempt, found, **policy)


def submit_half(half, argv):
    p = mjs_submit.submit(argv, half['key'], cwd=ROOT)
    print(p.stdout, end='', flush=True)
    ids = re.findall(r'^(' + JOB + r')$', p.stdout, re.M)
    if p.returncode or len(ids) != 1:
        raise ValueError(f"submission of the {half['half']} part failed or no unique MJS ID; the plan stays incomplete "
                         "(no verdict); relaunch safely with identical arguments")
    half['job'] = ids[0]


def retry_reason(rec, half):
    """Only a terminal, authenticated WAIT from evaluate's own judge is retryable."""
    job = half['job']
    record = status(job)
    if record.get('active') or record.get('state') not in ('failed', 'lost'):
        return None
    if record.get('id') != job or not gateplan.key_matches(record.get('key'), half['key']):
        raise ValueError(f'MJS record does not match {half["half"]} half {job}')
    # A log read error must never look like an empty pre-entry timeout log.
    state, reason = gateplan.judge_job(rec, half, record, _plan_log(job))
    return reason if state == 'WAIT' else None


def launch_split(rev, targets, wait, attempt, found, functest=None, rerun=False, **policy):
    """FUNCTEST(target) -> (exit, line): the host function batches (default host_functest). RERUN: as plan(); the saved plan
    names the id each submission prints, so a replaced failed job's new id."""
    rec, argvs, why = plan(rev, targets, attempt, found, policy.get('priority', PRIORITY), rerun)
    print(why, flush=True)
    path = gateplan.save(rec, gateplan.path_for(rec, ROOT))
    print(f'mjstest: {rev} plan {path}', flush=True)
    jobs = []
    for h, _checks, argv in argvs:
        half = next(x for x in rec['halves'] if x['half'] == h)
        submit_half(half, argv)
        gateplan.save(rec, path)
        # Attach first: a fresh checkout has no previous plan file. Inspect
        # only at attachment, never retry a failure observed after waiting.
        reason = None if rerun else retry_reason(rec, half)
        if reason:
            print(f'mjstest: {reason}; requeueing under the same key', flush=True)
            argv.insert(argv.index('--'), '--rerun-failed')
            submit_half(half, argv)
            gateplan.save(rec, path)
        jobs.append(half['job'])
        print(f"mjstest: {rev} {h} job {half['job']}", flush=True)
    for half in rec['halves']:
        if half.get('host'):
            target = half['checks'][0].split('(', 1)[1].rstrip(')')
            code, line = functest(target) if functest else host_functest(target, **policy)
            half['result'] = {'exit': code, 'line': line}
            gateplan.save(rec, path)
    rec['complete'] = True
    gateplan.save(rec, path)
    for job in jobs:
        wait_tip(job, wait, policy.get('cap'))
    for job in jobs:
        print(logs(job), flush=True)
    return plan_verdict(rev, path)


def wait_tip(job, wait, cap):
    """The retained checker remains authoritative if the launcher loses its waiter."""
    budget = tip_policy.Budget(wait, cap)
    try:
        seconds = min(30, wait, budget.queue)
        p = subprocess.run(['mjs', 'wait', job, '--timeout', str(seconds)], timeout=seconds + 30, check=False)
        if p.returncode == 124:
            budget.wait(job, status, initial=True)
    except tip_policy.BudgetExceeded:
        subprocess.run(['mjs', 'cancel', '--wait', '--timeout', '60', job], timeout=90, check=True)
        raise
    except subprocess.TimeoutExpired:
        print('mjstest: wait deadline expired; checker/relaunch consults MJS', flush=True)
    except ValueError as error:
        print(f'mjstest: {error}; checker/relaunch consults MJS', flush=True)


def launch_single(rev, targets, wait=15000, attempt=0, priority=PRIORITY, cap=None, rerun=False):
    # The build/runtime job reads the disc. Make's function tests select the
    # explicit in-job backend; this job never submits scheduler children.
    # RERUN: `--rerun-failed` under the same key (m7-rerunfail1fix1); check() follows the newest `job` line.
    command = '; '.join('nice make ' + t for t in targets)
    args = [sys.executable, str(ROOT / 'tools/mjs/run.py'), rev,
            '--tip-submit', '--game-data', '-d', '-c', '8', '-m', '12G', '-t', '14400',
            *tip_policy.priority_args(priority), '-n', 'mml-tip', '--key', key(rev, targets, attempt), *RERUN[rerun],
            '--', 'bash', '-ec', command]
    # MJS de-duplicates by key: a timed-out submit is reissued once with identical arguments (submit.py).
    p = mjs_submit.submit(args, key(rev, targets, attempt), cwd=ROOT)
    print(p.stdout, end='', flush=True)
    ids = re.findall(r'^(' + JOB + r')$', p.stdout, re.M)
    if p.returncode or len(ids) != 1:
        raise ValueError('submission failed or no unique MJS ID; relaunch safely with identical arguments')
    job = ids[0]
    print(f'mjstest: {rev} job {job}', flush=True)
    wait_tip(job, wait, cap)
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
    ap.add_argument('--rerun-failed', action='store_true',
                    help='launch: pass MJS F75 --rerun-failed on every keyed submit (same keys and plan id): a job whose key '
                         'ended failed, cancelled or lost is queued afresh, a done, queued or running one is reused; check: no effect')
    tip_policy.options(ap, tip=True)
    a = ap.parse_args(argv)
    try:
        targets = steps(a.steps)
        try:
            rev = subprocess.check_output(['git', 'rev-parse', '--verify', a.rev + '^{commit}'], cwd=ROOT, text=True).strip()
        except subprocess.CalledProcessError as error:
            raise ValueError(f'unknown revision: {a.rev}') from error
        if a.attempt < 0:
            raise ValueError('--attempt must be nonnegative')
        if a.wait < 1:
            raise ValueError('--wait must be positive')
        return check(rev, targets, a.out_file, a.attempt, a.exit_file) if a.mode == 'check' else launch(
            rev, targets, a.wait, a.attempt, cap=a.queue_wait_cap, **({'rerun': True} if a.rerun_failed else {}))
    except TransientError as error:
        print(f'mjstest: NO VERDICT: {error}', flush=True)
        return 3 if a.mode == 'check' else 2
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f'mjstest: NO VERDICT: {error}', flush=True)
        return 1 if a.mode == 'check' else 2


if __name__ == '__main__':
    sys.exit(main())
