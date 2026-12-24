"""Host side of `tools/mjs/run.py --built KIND` (m7-buildonce20a; docs/mjs.md, "One build for the trial jobs of a revision").

The trial jobs of one revision share one build of the game. A build lies in STORE under the hash of everything that decides
it (`fields`): one keyed MJS job makes a missing one, every submitter that needs it waits for that job (MJS returns the same
job for the key), and it enters the store by one rename, after its hash was checked. Only for trials: a proof that a build
works (a gate, make check, a merge or tip test) builds from nothing, and `refuse_proof` stops one that asks.
"""
import contextlib
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import uuid

import built_entry
import mjs_priority

STORE = Path('/mjs/runs/mml-builds')
JOBS = Path('/mjs/jobs')
MAX_BYTES = 40 << 30
GRACE = 3600            # a build looked up this recently may belong to a job MJS does not list yet
SIZE = ('-c', '4', '-m', '8G', '-t', '45m')
WAIT = 3 * 3600
TRIES = 5
# What each kind builds from nothing: the lines the trial jobs start with. The PS1 build comes first in all of them.
RECIPES = {
    'ps1': ('make',),
    'pc': ('make', 'make pc'),
    'vk': ('make', 'make pc-vk-sdk', 'make pc-vk-game'),
    'san': ('make', 'make pc-san'),
}
# Commands that prove a build. The Makefile's check target refuses a stored build too, for a script that calls it.
PROOF = re.compile(r'\bmake\b[^;&|\n]*\s(?:check|mergetests\S*|dist\S*|pc-test|pc-test-quick|pc-san-test)(?![\w-])'
                   r'|gate: plan|mjs_checks|mergetests\.py|commitgate|tip_test\.py|ci_local\.sh')
# The job script as it was when this process started: a submit can wait an hour, and the checkout may move on meanwhile.
SCRIPT = Path(built_entry.__file__).read_bytes()


class Gap(Exception):
    """No stored build this time: the trial job builds from nothing."""


def refuse_proof(command):
    """ValueError when COMMAND holds a step that must build from nothing."""
    hit = PROOF.search(' '.join(command))
    if hit:
        raise ValueError(f'--built is for trial jobs only: {hit[0].strip()!r} proves a build and must make its own '
                         '(use plain `make` in a trial, or drop --built)')


def flags(options):
    """The `-e NAME=VALUE` settings among the MJS OPTIONS, sorted: each is part of the key and is given to the builder."""
    found, i = [], 0
    while i < len(options):
        word = options[i]
        if word in ('-e', '--env'):
            if i + 1 == len(options):
                raise ValueError(f'{word} without a value')
            found.append(options[i + 1])
            i += 2
            continue
        if word.startswith('--env=') or (word.startswith('-e') and not word.startswith('--')):
            found.append(word[6:] if word.startswith('--env=') else word[2:])
        elif word.startswith('--e'):
            raise ValueError(f'write --env in full, not {word}')
        i += 1
    if len({f.partition('=')[0] for f in found}) != len(found):
        raise ValueError('one -e NAME twice')
    return sorted(found)


def script_hash():
    return hashlib.sha256(SCRIPT).hexdigest()


def fields(kind, sha, options, image, inputs, entry):
    """Every input that decides the build. INPUTS: the names of the verified disc, extract, tools (the PS1 compilers) and
    expected folders; IMAGE holds the PC compiler; ENTRY names the game entry; the revision pins sources and submodules."""
    return dict(format=built_entry.FORMAT, kind=kind, rev=sha, recipe=list(RECIPES[kind]), flags=flags(options), image=image,
                inputs=[p.name for p in inputs], entry=entry, script=script_hash(), tree=str(built_entry.TREE))


@contextlib.contextmanager
def lock():
    STORE.mkdir(mode=0o755, exist_ok=True)
    with open(STORE / '.lock', 'w') as handle:
        fcntl.flock(handle, fcntl.LOCK_EX)
        for left in [*STORE.glob('.part-*'), *STORE.glob('.gone-*')]:   # of a submitter that was killed: only a lock holder has one
            shutil.rmtree(left, ignore_errors=True)
        yield


def note(text):
    print('built: ' + text, file=sys.stderr, flush=True)


def lookup(name):
    """The good stored build NAME, marked as used now, or None. A damaged one is removed, so that it is made anew."""
    folder = STORE / name
    with lock():
        if not folder.is_dir():
            return None
        try:
            built_entry.check(folder, name)
        except built_entry.Refused as error:
            note(f'REFUSED {name} in the store: {error}; removed, made anew')
            drop(folder)
            return None
        os.utime(folder)
        return folder


def drop(folder):
    gone = STORE / f'.gone-{uuid.uuid4().hex}'
    folder.rename(gone)
    shutil.rmtree(gone, ignore_errors=True)


def live_text():
    """The commands of the jobs MJS still holds; a queued job's inputs are copied only when it starts."""
    try:
        jobs = json.loads(subprocess.check_output(['mjs', 'ls', '--json'], timeout=60))
        return '\n'.join(' '.join(job['argv']) for job in jobs)
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, TypeError) as error:
        raise Gap(f'the list of live jobs is not readable ({type(error).__name__}: {error})') from None


def make_room(size):
    """Remove the longest unused builds until SIZE more bytes fit, never one a live job names or one used in the last hour."""
    for left in STORE.glob('.*-*'):        # an interrupted copy or removal
        if time.time() - left.stat().st_mtime > GRACE:
            shutil.rmtree(left, ignore_errors=True)
    kept = {f: sum(p.stat().st_size for p in f.iterdir()) for f in STORE.iterdir() if built_entry.NAME.fullmatch(f.name)}
    total = sum(kept.values())
    if total + size <= MAX_BYTES:
        return
    live = live_text()
    for folder in sorted(kept, key=lambda f: f.stat().st_mtime):
        if folder.name in live or time.time() - folder.stat().st_mtime < GRACE:
            continue
        note(f'store full: removed {folder.name}')
        drop(folder)
        total -= kept[folder]
        if total + size <= MAX_BYTES:
            return
    raise Gap(f'the store is full ({total >> 30} GB in use by live jobs)')


def publish(made, name):
    """Copy the builder's folder MADE into the store: a private copy, its hash checked there, then one rename."""
    with lock():
        folder = STORE / name
        if folder.is_dir():                # another submitter of the same build was first
            return
        make_room((made / built_entry.PACK).stat().st_size)
        part = STORE / f'.part-{uuid.uuid4().hex}'
        part.mkdir(mode=0o755)
        try:
            for item in ('manifest.json', built_entry.PACK):
                shutil.copyfile(made / item, part / item)
            built_entry.check(part, name)
            part.rename(folder)
        finally:
            shutil.rmtree(part, ignore_errors=True)


def state(job):
    """(state, exit) of an ended MJS job."""
    try:
        record = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], timeout=60))
        return record['state'], record['exit']
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, TypeError) as error:
        raise Gap(f'no status of the build job {job} ({type(error).__name__}: {error})') from None


def make(name, what, submit, priority):
    """Have MJS make the build NAME (or join the job that already does) and publish it. SUBMIT(options, command) -> job id."""
    text = json.dumps(what, sort_keys=True, separators=(',', ':'))
    for attempt in range(TRIES):
        # MJS gives back the one job of a key, ended or not: a job that was lost, or whose files are gone, needs the next key.
        options = ['-d', *SIZE, '--priority', priority, *[v for f in what['flags'] for v in ('-e', f)], '-n',
                   f'mml-built-{what["kind"]}-{what["rev"][:12]}', '--key', f'mml-{name}-{attempt}']
        job = submit(options, job_command('pack', name, text))
        note(f'{name} is not in the store: waiting for the build job {job}')
        waited = subprocess.run(['mjs', 'wait', job, '--timeout', str(WAIT)], stdout=sys.stderr).returncode
        if waited == 124:
            raise Gap(f'the build job {job} has not ended after {WAIT} s')
        ended, code = state(job)
        if ended == 'failed' and code not in (None, 0):
            raise Gap(f'the build job {job} failed (exit {code}): mjs logs {job}')
        if ended == 'done':
            made = JOBS / job / 'work/built' / name
            try:
                built_entry.check(made, name)
                publish(made, name)
                return
            except (OSError, built_entry.Refused) as error:
                note(f'the files of build job {job} are not usable ({error})')
        else:
            note(f'the build job {job} ended {ended}')
    raise Gap(f'{TRIES} build jobs gave no build')


def job_command(mode, *args):
    """The job's argv. The script travels as a `--input` folder of its own content name (`stage_script`), so a revision older
    than this tool works too; the word after the script text is what game/entry.sh gives the builder its output folder for."""
    run = f'exec python3 "$GAME_WORK/built-script-{script_hash()}/built_entry.py" "$@"'
    return ['bash', '-c', run, 'built-' + mode, mode, *args]


def stage_script():
    folder = STORE / f'built-script-{script_hash()}'
    with lock():
        if not folder.is_dir():
            part = STORE / f'.part-{uuid.uuid4().hex}'
            part.mkdir(mode=0o755)
            (part / 'built_entry.py').write_bytes(SCRIPT)
            part.rename(folder)
    if (folder / 'built_entry.py').read_bytes() != SCRIPT:
        raise Gap(f'{folder} does not hold this script')
    return folder


def prepare(kind, sha, options, image, inputs, entry, submit):
    """(MJS inputs, build name) for a trial job of SHA; makes the build first when the store has none. Raises Gap."""
    what = fields(kind, sha, options, image, inputs, entry)
    name = built_entry.name_of(what)
    try:
        script = stage_script()
        folder = lookup(name)
        if folder is None:
            make(name, what, lambda opts, command: submit([*opts, '--input', str(script)], command),
                 mjs_priority.value(options) or str(mjs_priority.DEFAULT))
            folder = lookup(name)
        if folder is None:
            raise Gap(f'{name} left the store before it was used')
    except OSError as error:
        raise Gap(f'{type(error).__name__}: {error}') from None
    return ['--input', str(script), '--input', str(folder)], name
