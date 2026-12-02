"""Submit a native Windows batch step, stage its files, and collect its outputs."""
import json
import os
from pathlib import Path, PureWindowsPath
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[3]
WAKE = Path.home() / 'mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py'
SHARE = Path('/mjs/jobs')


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


def step(label, wdir, lines, *, inputs=None, outputs=None, desktop=False, memory='1G', limit='10m'):
    """Run one game (or sequential tests). INPUTS/OUTPUTS map task-relative names to local paths."""
    folder(wdir)
    inputs, outputs = inputs or {}, outputs or {}
    scratch = Path(os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp')) / 'winmjs1'
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as tmp:
        script = Path(tmp) / 'win-step.cmd'
        key = 'mml-win-' + label + '-' + uuid.uuid4().hex
        submit = ['mjs', 'run', '-d', '--os', 'windows', '-c', '1', '-m', memory, '-t', limit,
                  '--key', key, '-n', 'mml-win-' + label]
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
            if not source.is_file() or (base.lower() in staged and staged[base.lower()] != source):
                raise SetupError(f'missing or conflicting Windows input {source}')
            if base.lower() not in staged:
                submit.extend(['--input', str(source.absolute())])
                staged[base.lower()] = source
            parent = PureWindowsPath(dest).parent
            batch += [f'if not exist "{parent}" mkdir "{parent}"',
                      f'copy /b /y "%stage%\\{base}" "{dest}" >nul || exit /b 2']
        for name in outputs:
            dest = relative(name)
            if name not in inputs:
                batch += [f'if exist "{dest}" del /q "{dest}"', f'if exist "{dest}" exit /b 2']
        print('\n'.join(lines), flush=True)
        batch += [*lines, 'set "result=%errorlevel%"']
        for index, name in enumerate(outputs):
            batch.append(f'copy /b /y "{relative(name)}" "%stage%\\result-{index}" >nul || exit /b 1')
        batch.append('exit /b %result%')
        script.write_bytes(('\r\n'.join(batch) + '\r\n').encode('ascii'))
        submit += ['--input', str(script), '--', 'win-step.cmd']
        print('$ ' + shlex.join(submit), flush=True)
        submitted = subprocess.run(submit, capture_output=True, text=True)
        job = submitted.stdout.strip()
        if submitted.returncode or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{3,63}', job):
            raise SetupError(f'MJS submit failed: {submitted.stderr.strip()} {job}')
        print(f'MJS ID: {job} ({label})', flush=True)
        waiter = subprocess.run([sys.executable, str(WAKE), job], stdout=subprocess.DEVNULL)
        status = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True))
        log = subprocess.check_output(['mjs', 'logs', job], text=True, errors='replace').splitlines()
        if status['state'] != 'done':
            print('\n'.join(log[-12:]), file=sys.stderr)
            if status['state'] == 'failed' and status['exit'] == 1:
                return 1, log
            raise SetupError(f"MJS {job}: {status['state']}: {status['reason']} (exit {status['exit']})")
        if waiter.returncode:
            raise SetupError(f'MJS waiter failed for {job} (exit {waiter.returncode})')
        for index, local in enumerate(outputs.values()):
            shutil.copyfile(SHARE / job / 'work' / f'result-{index}', local)
        return 0, log
