"""F79 immutable game inputs. Only the producer reads the home masters."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
STORE = Path('/mjs/runs/mml-gamedata')
MASTERS = Path('/mjs/data/mml')
PREFIXES = ('disc', 'extract', 'tools-bin', 'expected')
DISC = ('us/MEGAMAN_LEGENDS.chd', 'us/MML.bin', 'us/MML.cue')
EXTRACT_INPUTS = ('config/disc.us.yaml', 'tools/disc/verify.py', 'tools/mkpsxiso')


def recipe(rev, root=ROOT, masters=MASTERS):
    # sync_data.sh publishes immutable masters. A replacement (even of the same size)
    # invalidates the cheap client index. Only the worker hashes the actual bytes.
    pins = subprocess.check_output(['git', 'ls-tree', '-r', rev, '--', *EXTRACT_INPUTS], cwd=root)
    stamp = []
    for path in [*(masters / 'disks' / name for name in DISC), masters / 'bin/dumpsxiso']:
        s = path.stat()
        stamp.append((s.st_ino, s.st_size, s.st_mtime_ns, s.st_ctime_ns))
    return hashlib.sha256(pins + json.dumps(stamp).encode()).hexdigest()


def files(folder):
    # Use directory-entry type information instead of several remote stats per file.
    with os.scandir(folder) as entries:
        for entry in entries:
            path = Path(entry.path)
            if entry.is_dir(follow_symlinks=False):
                yield from files(path)
            elif entry.is_file(follow_symlinks=False):
                yield path
            else:
                raise ValueError('game input must contain plain files only')


def manifest(folder):
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError('game input must be a plain directory')
    def row(path):
        with path.open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest()
        return f'{digest}  {path.relative_to(folder).as_posix()}\n'

    with ThreadPoolExecutor(12) as pool:
        rows = list(pool.map(row, (p for p in sorted(files(folder)) if p != folder / 'SHA256SUMS')))
    if not rows:
        raise ValueError('empty game input')
    return ''.join(rows).encode()


def verify(folder, name):
    if folder.is_symlink() or folder.name != name or not re.fullmatch('(disc|extract|tools-bin|expected)-[0-9a-f]{64}', name):
        raise ValueError('invalid game input name')
    data = manifest(folder)
    if data != (folder / 'SHA256SUMS').read_bytes() or hashlib.sha256(data).hexdigest() != name.rsplit('-', 1)[1]:
        raise ValueError(f'game input manifest mismatch: {name}')


def publish(source, prefix, store):
    data = manifest(source)
    name = prefix + '-' + hashlib.sha256(data).hexdigest()
    target = store / name
    if target.exists():
        verify(target, name)
    else:
        with tempfile.TemporaryDirectory(dir=store) as temp:
            staged = Path(temp) / name
            paths = [p for p in files(source) if p != source / 'SHA256SUMS']
            for parent in sorted({p.parent for p in paths}):
                (staged / parent.relative_to(source)).mkdir(parents=True, exist_ok=True)

            def copy(path):
                dest = staged / path.relative_to(source)
                shutil.copyfile(path, dest)
                dest.chmod(0o555 if prefix == 'tools-bin' and path.stat().st_mode & 0o111 else 0o444)

            with ThreadPoolExecutor(12) as pool:
                list(pool.map(copy, paths))
            sums = staged / 'SHA256SUMS'
            sums.write_bytes(data)
            sums.chmod(0o444)
            verify(staged, name)
            try:
                staged.rename(target)
            except OSError:
                if not target.is_dir():
                    raise
                verify(target, name)
    with ThreadPoolExecutor(12) as pool:
        print(name, sum(pool.map(lambda p: p.stat().st_size, files(target))), 'bytes', flush=True)
    return name


def stage_tools(source, dest):
    """Flatten MinGW compiler and header aliases in private local scratch."""
    if source.is_symlink():
        raise ValueError('invalid tools root')
    root = source.resolve(strict=True)

    def copy_tree(folder, output, ancestors):
        output.mkdir()
        with os.scandir(folder) as entries:
            for entry in entries:
                path = Path(entry.path)
                target = output / entry.name
                if entry.is_symlink():
                    path = path.resolve(strict=True)
                    if not path.is_relative_to(root) or path in ancestors:
                        raise ValueError('invalid tools alias')
                if entry.is_dir():
                    yield from copy_tree(path, target, ancestors | {path})
                elif entry.is_file():
                    yield path, target
                else:
                    raise ValueError('invalid tool file')

    with ThreadPoolExecutor(12) as pool:
        list(pool.map(lambda pair: shutil.copy(*pair), copy_tree(root, dest, {root})))


def produce(key, store=STORE):
    # A killed publisher releases its lock. Entry publishers also use tmp*
    # here, so only reclaim directories holding a game payload.
    import fcntl
    with (store / '.producer.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        for stage in store.glob('tmp*'):
            if stage.is_symlink() or not stage.is_dir():
                continue
            children = list(stage.iterdir())
            if len(children) == 1 and re.fullmatch(
                    r'(disc|extract|tools-bin|expected)-[0-9a-f]{64}', children[0].name):
                for folder, _, _ in os.walk(stage):
                    Path(folder).chmod(0o700)
                shutil.rmtree(stage)
        publish_inputs(key, store)


def publish_inputs(key, store):
    # The share also has the generated arc and ovl caches. Check that its disc
    # files match this revision's fresh, verified make extract before publishing.
    if manifest(MASTERS / 'extract/us/disc') != manifest(ROOT / 'extract/us/disc'):
        raise ValueError('refresh the shared extract from this disc recipe')
    if sorted('us/' + p.name for p in (MASTERS / 'disks/us').iterdir()) != sorted(DISC):
        raise ValueError('unexpected US disc files')
    if sorted(p.name for p in (MASTERS / 'disks').iterdir()) != ['us'] or sorted(
            p.name for p in (MASTERS / 'extract').iterdir()) != ['us']:
        raise ValueError('only US masters may be published')
    with tempfile.TemporaryDirectory() as temp:
        tools = Path(temp) / 'bin'
        stage_tools(MASTERS / 'bin', tools)
        names = [publish(src, prefix, store) for prefix, src in zip(
            PREFIXES, (MASTERS / 'disks', MASTERS / 'extract', tools, MASTERS / 'expected'))]
    with tempfile.NamedTemporaryFile('w', dir=store, delete=False) as out:
        json.dump(names, out)
        os.fchmod(out.fileno(), 0o644)
    os.replace(out.name, store / key)


def inputs(key, store=STORE):
    record = store / key
    if not record.is_file():
        return None
    names = json.loads(record.read_text())
    if not isinstance(names, list) or len(names) != len(PREFIXES):
        raise ValueError('bad game input index')
    for prefix, name in zip(PREFIXES, names):
        if not re.fullmatch(prefix + '-[0-9a-f]{64}', name) or not (store / name / 'SHA256SUMS').is_file():
            raise ValueError('incomplete game input index')
    return [store / name for name in names]


def prepare(rev, priority=None, check_first=False):
    sha = subprocess.check_output(['git', 'rev-parse', '--verify', rev + '^{commit}'], cwd=ROOT, text=True).strip()
    key = recipe(sha)
    STORE.mkdir(exist_ok=True)
    ready = inputs(key)
    if ready:
        print('game inputs ready:', *(p.name for p in ready))
        return 0
    extra = [] if priority is None else ['--priority', str(priority)]
    command = ['.venv/bin/python', 'tools/mjs/game_data.py', '--produce', key]
    size = ['-c', '2', '-m', '4G', '-t', '2h']
    job_key = 'mml-game-' + key
    if check_first:
        # Bootstrap before the generic entry has its inputs.
        command = ['bash', '-ec', 'make check && exec "$@"', 'publish', *command]
        size = ['-c', '4', '-m', '8G', '-t', '2h']
        job_key += '-check-' + sha[:12]
    return subprocess.call([sys.executable, 'tools/mjs/run.py', sha, '--home-only', '-d',
                            '--home-reason', 'publisher verifies extracted disc files against home masters',
                            *size, *extra, '-n', 'mml-game-inputs',
                            '--key', job_key, '--', *command], cwd=ROOT)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument('--prepare', metavar='REV')
    group.add_argument('--produce', metavar='KEY')
    parser.add_argument('--priority', type=int)
    parser.add_argument('--check-first', action='store_true', help='bootstrap with make check before publishing')
    args = parser.parse_args()
    if args.prepare:
        sys.exit(prepare(args.prepare, args.priority, args.check_first))
    if not re.fullmatch('[0-9a-f]{64}', args.produce):
        parser.error('invalid recipe key')
    produce(args.produce)
