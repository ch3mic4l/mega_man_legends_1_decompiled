"""F79 immutable game inputs. Only the producer publishes from the home masters; a job reads a verified copy of each input
from the home share or the farm's copy (resolve: m7-dualpath1, docs/mjs.md "Data paths")."""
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
    # Stamp the disc files and dumpsxiso only. Refreshing expected/ or other
    # bin/ files requires manual re-preparation (docs/mjs.md, Private game inputs).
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


# m7-dualpath1 (user 2026-12-13: "There is a copy of the disc on the farm ... update the jobs to check both paths for the
# disc and tools"). A job finds each input in a list of candidate folders, home first, then the farm's: the share folder
# /mjs/data/mml/<item> (a house host's NFS share; on the private farm host MJS's mirror of it at the same path, farm_data /
# farm_game_data), then the content-addressed copy MJS staged into the job folder from its farm cache. The first that
# exists AND verifies against the published name's digest is used; none = `MJS GAP: no verified <item> at <paths>`, exit 2.
ITEMS = {'disc': 'disks', 'extract': 'extract', 'tools-bin': 'bin', 'expected': 'expected'}


def tree_files(folder):
    """(path inside FOLDER, real file) of every file, following links that stay inside FOLDER as stage_tools copies them
    (the share's bin holds MinGW aliases; its published tools-bin copy is flattened). A link out of the tree, a link loop
    or a special file raises ValueError."""
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError('game input must be a plain directory')
    root = folder.resolve(strict=True)

    def walk(real, out, ancestors):
        with os.scandir(real) as entries:
            for entry in entries:
                path, target = Path(entry.path), out / entry.name
                if entry.is_symlink():
                    path = path.resolve(strict=True)
                    if not path.is_relative_to(root) or path in ancestors:
                        raise ValueError('game input link leaves the tree or loops')
                if path.is_dir():
                    yield from walk(path, target, ancestors | {path})
                elif path.is_file():
                    yield target, path
                else:
                    raise ValueError('game input must contain plain files only')

    yield from walk(root, folder, {root})


def tree_manifest(folder):
    """manifest() of FOLDER as if its in-tree links were copied (stage_tools): the same bytes for a link-free tree."""
    rows = sorted((p, real) for p, real in tree_files(folder) if p != folder / 'SHA256SUMS')

    def row(pair):
        with pair[1].open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest()
        return f'{digest}  {pair[0].relative_to(folder).as_posix()}\n'

    with ThreadPoolExecutor(12) as pool:
        data = ''.join(pool.map(row, rows)).encode()
    if not data:
        raise ValueError('empty game input')
    return data


def candidates(name, work, home=MASTERS):
    """The folders a job may take NAME (`<prefix>-<sha256>`) from, in order: home share (or its farm mirror), staged copy."""
    prefix = name.rsplit('-', 1)[0]
    return [Path(home) / ITEMS[prefix], Path(work) / name]


def check(path, name):
    """None when PATH holds exactly the input NAME names, else why not. The staged copy keeps its SHA256SUMS (verify); a
    share folder has none, so its tree manifest's digest must equal NAME's."""
    try:
        if path.name == name:
            verify(path, name)
        elif hashlib.sha256(tree_manifest(path)).hexdigest() != name.rsplit('-', 1)[1]:
            return 'digest differs'
    except (OSError, ValueError) as error:
        return str(error)
    return None


def resolve(name, work, home=MASTERS, log=None):
    """The first candidate folder of NAME that exists and verifies; LookupError with the MJS GAP line when none does."""
    if not re.fullmatch('(disc|extract|tools-bin|expected)-[0-9a-f]{64}', name):
        raise ValueError('invalid game input name')
    tried = []
    for where, path in zip(('home', 'farm copy'), candidates(name, work, home)):
        if not path.exists() and not path.is_symlink():
            tried.append(f'{path} (missing)')
            continue
        why = check(path, name)
        if why is None:
            if log:
                log(f'game-entry: verified {name} at {path} ({where})')
            return path
        tried.append(f'{path} ({why})')
    raise LookupError(f"MJS GAP: no verified {name.rsplit('-', 1)[0]} at {', '.join(tried)}")


def resolve_main(names, work, home=MASTERS):
    """`--resolve`: one resolved folder per NAME on stdout, in order; exit 2 with the MJS GAP line on stderr (never a PASS)."""
    found = []
    for name in names:
        try:
            found.append(resolve(name, work, home, log=lambda line: print(line, file=sys.stderr, flush=True)))
        except (LookupError, ValueError) as error:
            print(error if str(error).startswith('MJS GAP') else f'MJS GAP: {error}', file=sys.stderr, flush=True)
            return 2
    for path in found:
        print(path)
    return 0


# m7-dualpath1fix1: the trusted names of the jobs that have no published index to name their inputs: the home route (an
# explicit --home-only job, a missing index, the publisher itself: the bootstrap case) and the code-only entry's tools. A
# committed pin, read from the SUBMITTING helper's tree (so older revisions are covered too), never from the share; the
# entry verifies the share against it (resolve) and a share that differs is an MJS GAP, never consumed. Refreshing the
# share is a deliberate step: `game_data.py --names` prints the share's names (a host caller reading the share, like
# sync_data.sh --check), then a reviewed commit of tools/mjs/game_pins.json (docs/mjs.md, "Data paths").
PINS = Path(__file__).resolve().with_name('game_pins.json')


def pinned(path=PINS):
    """The four pinned input names, in PREFIXES order; ValueError when the pin file is malformed."""
    names = json.loads(Path(path).read_text())
    if not isinstance(names, list) or len(names) != len(PREFIXES) or not all(
            isinstance(n, str) and re.fullmatch(p + '-[0-9a-f]{64}', n) for p, n in zip(PREFIXES, names)):
        raise ValueError(f'bad game input pin file {path}')
    return names


def share_names(home=MASTERS):
    """The name the publisher would give each share folder (tree digest, in-tree links followed as stage_tools copies)."""
    return [prefix + '-' + hashlib.sha256(tree_manifest(Path(home) / ITEMS[prefix])).hexdigest() for prefix in PREFIXES]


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
    group.add_argument('--resolve', metavar='NAME', nargs='+', help='in a job: print the verified folder of each input')
    group.add_argument('--names', action='store_true', help='print the share folders\' names (a pin refresh, docs/mjs.md)')
    parser.add_argument('--work', default='.', help='--resolve: the job folder holding staged inputs')
    parser.add_argument('--home', default=str(MASTERS), help='--resolve: the share folder (default /mjs/data/mml)')
    parser.add_argument('--priority', type=int)
    parser.add_argument('--check-first', action='store_true', help='bootstrap with make check before publishing')
    args = parser.parse_args()
    if args.prepare:
        sys.exit(prepare(args.prepare, args.priority, args.check_first))
    if args.resolve:
        sys.exit(resolve_main(args.resolve, args.work, args.home))
    if args.names:
        print(json.dumps(share_names(args.home)))
        sys.exit(0)
    if not re.fullmatch('[0-9a-f]{64}', args.produce):
        parser.error('invalid recipe key')
    produce(args.produce)
