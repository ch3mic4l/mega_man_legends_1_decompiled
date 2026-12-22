"""Submit a native Windows batch step, stage its files, and collect its outputs."""
import contextlib
import fcntl
import hashlib
import json
import os
from pathlib import Path, PureWindowsPath
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import uuid

ROOT = Path(__file__).resolve().parents[3]
WAKE = Path.home() / 'mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py'
SHARE = Path('/mjs/jobs')
sys.path.append(str(ROOT / 'tools/mjs'))
sys.path.append(str(ROOT / 'tools'))
import filenames  # noqa: E402
import mjs_priority  # noqa: E402  (the one MML default priority, m7-mjsdefprio1)
# MJS returns the old job for a repeated --key for 14 days (mega_job_scheduler
# KEY_DAYS); a script folder idle for longer than that plus a day is pruned.
SCRIPT_KEEP_S = 15 * 86400


class SetupError(RuntimeError):
    pass


def folder(value):
    if not re.fullmatch(r'C:\\MML1\\mml(?:-[A-Za-z0-9_-]+)?', value, re.I):
        raise SetupError(r'use a task folder such as C:\MML1\mml-example')
    return value


def relative(name):
    path = PureWindowsPath(name)
    if not path.parts or path.anchor or '..' in path.parts or not re.fullmatch(r'[A-Za-z0-9_./\\-]+', name):
        raise SetupError(f'invalid task-relative path {name!r}')
    return str(path)


def remove_staged(job, names):
    # Anchor each lookup so a replaced directory cannot redirect an unlink.
    flags = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW
    job_fd = os.open(SHARE / job, flags)
    try:
        try:
            work_fd = os.open('work', flags, dir_fd=job_fd)
        except FileNotFoundError:
            return  # A setup failure can precede input staging.
    finally:
        os.close(job_fd)
    try:
        for name in names:
            try:
                os.unlink(name, dir_fd=work_fd)
            except FileNotFoundError:
                pass  # Another collector of this job may have finished first.
    finally:
        os.close(work_fd)


def prune_scripts(scratch, keep, now=None):
    """Remove the per-digest script folders under SCRATCH not touched for KEEP seconds.

    Each submit rewrites its folder's win-step.cmd, which refreshes the folder's
    mtime, so a folder still inside the MJS key window (or of a job just
    queued) is kept. Only digest-named folders are touched."""
    now = time.time() if now is None else now
    removed = []
    for entry in scratch.iterdir():
        if not re.fullmatch(r'[0-9a-f]{64}', entry.name):
            continue
        try:
            if entry.is_symlink() or not entry.is_dir() or now - entry.stat().st_mtime <= keep:
                continue
        except FileNotFoundError:
            continue  # Removed by a pruner that did not take script_lock.
        shutil.rmtree(entry, ignore_errors=True)
        removed.append(entry.name)
    return removed


@contextlib.contextmanager
def script_lock(scratch):
    """Hold the lock that serializes the prune and the script publication of every step() under SCRATCH.

    Without it one caller could delete a folder another is publishing into
    (or about to submit from), or stat a folder another pruner just removed."""
    with open(scratch / '.lock', 'a') as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(f, fcntl.LOCK_UN)


def step(label, wdir, lines, *, inputs=None, outputs=None, desktop=False, memory='1G', limit='10m', rerun=False,
         home_only=False):
    """Run one game (or sequential tests). Mark disc users, including already-staged discs, home_only.

    INPUTS/OUTPUTS map task-relative names to local paths. Binary-only tests do not need home data.
    """
    folder(wdir)
    inputs, outputs = inputs or {}, outputs or {}
    scratch = Path(os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp')) / 'winmjs1'
    scratch.mkdir(parents=True, exist_ok=True)
    submit = ['mjs', 'run', '-d', '--os', 'windows', '-c', '1', '-m', memory, '-t', limit,
              '-n', 'mml-win-' + label]
    metadata = []
    if home_only:
        submit.append('--home-only')
    if desktop:
        submit.append('--desktop')
    batch = ['@echo off', 'setlocal DisableDelayedExpansion', 'set "stage=%CD%"',
             f'if not exist "{wdir}" mkdir "{wdir}"', f'cd /d "{wdir}" || exit /b 2',
             'if not exist build mkdir build']
    staged = {}
    for name, source in inputs.items():
        source = Path(source)
        base = relative(source.name)
        dest = relative(name)
        if (base != source.name or PureWindowsPath(base).name != base
                or re.fullmatch(r'win-step\.cmd|result-\d+', base, re.I)):
            raise SetupError(f'reserved or invalid Windows input basename {source.name!r}')
        if not source.is_file() or (base.lower() in staged and staged[base.lower()] != source):
            raise SetupError(f'missing or conflicting Windows input {source}')
        if base.lower() not in staged:
            submit.extend(['--input', str(source.absolute())])
            staged[base.lower()] = source
            stat = source.stat()
            metadata.append((str(source.absolute()), stat.st_size, stat.st_mtime_ns))
        parent = PureWindowsPath(dest).parent
        batch += [f'if not exist "{parent}" mkdir "{parent}"',
                  f'copy /b /y "%stage%\\{base}" "{dest}" >nul || exit /b 2']
    for name in outputs:
        dest = relative(name)
        if name not in inputs:
            batch += [f'if exist "{dest}" del /q "{dest}"', f'if exist "{dest}" exit /b 2']
    print('\n'.join(lines), flush=True)
    batch += [*lines, 'set "result=%errorlevel%"', 'if not "%result%"=="0" set "result=1"']
    for index, name in enumerate(outputs):
        batch.append(f'copy /b /y "{relative(name)}" "%stage%\\result-{index}" >nul || exit /b 1')
    batch.append('exit /b %result%')
    content = ('\r\n'.join(batch) + '\r\n').encode('ascii')
    nonce = uuid.uuid4().hex if rerun else None
    digest = hashlib.sha256(content + json.dumps([wdir, metadata, desktop, memory, limit, nonce, home_only]).encode()).hexdigest()
    key = f'mml-win-{label}-{digest}'
    # MJS compares absolute input paths on a repeated key. Publish a complete
    # script at a stable path, including when two callers submit concurrently.
    # The lock is held from the prune until MJS has taken the script, so no
    # pruner can remove the folder in between.
    script_dir = scratch / digest
    script = script_dir / 'win-step.cmd'
    submit += ['--key', key]
    # MML's default priority (m7-mjsdefprio1); outside the key's digest. Added before the script's --input so the script
    # stays the last option before `--` (tests/test_run_remote.py reads it there).
    submit = mjs_priority.with_default(submit)
    submit += ['--input', str(script), '--', 'win-step.cmd']
    try:
        filenames.check_inputs(submit)
    except (OSError, ValueError) as error:
        raise SetupError(f'{error}; nothing submitted') from error
    with script_lock(scratch):
        prune_scripts(scratch, SCRIPT_KEEP_S)
        script_dir.mkdir(exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=script_dir, delete=False) as f:
            f.write(content)
        os.replace(f.name, script)
        print('$ ' + shlex.join(submit), flush=True)
        asked = time.time()
        submitted = subprocess.run(submit, capture_output=True, text=True)
    job = submitted.stdout.strip()
    if submitted.returncode or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{3,63}', job):
        raise SetupError(f'MJS submit failed: {submitted.stderr.strip()} {job}')
    print(f'MJS ID: {job} ({label})', flush=True)
    waiter = subprocess.run([sys.executable, str(WAKE), job], stdout=subprocess.DEVNULL)
    status = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True))
    log = subprocess.check_output(['mjs', 'logs', job], text=True, errors='replace').splitlines()
    state = status['state']
    if not rerun and status.get('submitted') is not None and status['submitted'] < asked:
        # The same key within MJS's window returned a job submitted before this call.
        print(f'reused MJS job {job} (pass --rerun for a fresh run)', file=sys.stderr, flush=True)
    if state not in ('done', 'failed', 'lost', 'cancelled', 'timeout'):
        raise SetupError(f"MJS {job}: {state}: {status['reason']} (exit {status['exit']})")
    work = SHARE / job / 'work'
    if work.is_symlink() or work.parent.is_symlink():
        raise SetupError(f'unexpected symbolic link in job work path {work}')
    try:
        if state != 'done':
            print('\n'.join(log[-12:]), file=sys.stderr)
            if state != 'failed' or status['exit'] == 2:
                raise SetupError(f"MJS {job}: {state}: {status['reason']} (exit {status['exit']})")
            return 1, log
        if waiter.returncode:
            raise SetupError(f'MJS waiter failed for {job} (exit {waiter.returncode})')
        for index, local in enumerate(outputs.values()):
            shutil.copyfile(work / f'result-{index}', local)
        return 0, log
    finally:
        remove_staged(job, ['win-step.cmd', *(source.name for source in staged.values())])
