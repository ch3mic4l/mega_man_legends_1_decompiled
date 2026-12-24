#!/usr/bin/env python3
"""Job side of `tools/mjs/run.py --built KIND` (m7-buildonce20a; docs/mjs.md, "One build for the trial jobs of a revision").

    built_entry.py pack NAME FIELDS_JSON              the builder job: build the recipe from nothing, write built/NAME/
    built_entry.py use NAME KIND REV -- CMD ...       a trial job: check the stored build, unpack it, then run CMD

Runs inside the game entry's checkout (cwd). Both modes first move the checkout to the one path TREE, since the PC programs
hold their checkout's absolute path (PC_REPO_ROOT), and give every source file one old time, so ninja sees the unpacked
outputs as newer than their sources and still rebuilds whatever CMD changes (`NINJA` below). CMD keeps its own make lines: they find nothing
to do after a good copy and build everything after a refused one. Standard library only: it runs before anything is built.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

FORMAT = 1
TREE = Path('/var/tmp/mml-built')          # container-local; the checkout becomes TREE/repo, the caches TREE/cache
OLD = 1_000_000_000                        # 2001-09-09: older than every output
NAME = re.compile(r'build-(ps1|pc|vk|san)-[0-9a-f]{64}')
LINKS = ('.venv', 'bin', 'disks', 'extract')   # the entry's links to verified inputs: never packed
PACK = 'tree.tar.zst'
NEED_KB = 8 << 20


class Refused(Exception):
    """This stored build must not be used."""


def say(text):
    print('built: ' + text, flush=True)


def name_of(fields):
    """The content name of a build: every input that decides it, hashed."""
    text = json.dumps(fields, sort_keys=True, separators=(',', ':'))
    return f'build-{fields["kind"]}-{hashlib.sha256(text.encode()).hexdigest()}'


def sha256(path):
    with open(path, 'rb') as handle:
        return hashlib.file_digest(handle, 'sha256').hexdigest()


def check(folder, name, kind=None, rev=None):
    """The manifest of the build in FOLDER, or Refused: NAME is the hash of its fields, KIND and REV are its own, and the
    pack has the recorded size and hash. The host asks before it submits, the job again before it unpacks."""
    folder = Path(folder)
    if not NAME.fullmatch(name):
        raise Refused(f'not a build name: {name!r}')
    try:
        manifest = json.loads((folder / 'manifest.json').read_text())
        fields, want, size = manifest['fields'], manifest['sha256'], manifest['size']
        found = name_of(fields)
    except (OSError, ValueError, KeyError, TypeError) as error:
        raise Refused(f'no readable manifest ({type(error).__name__}: {error})') from None
    if fields.get('format') != FORMAT:
        raise Refused(f'format {fields.get("format")!r}, not {FORMAT}')
    if found != name:
        raise Refused(f'the manifest describes {found}')
    if kind is not None and fields['kind'] != kind:
        raise Refused(f'kind {fields["kind"]}, not {kind}')
    if rev is not None and fields.get('rev') != rev:
        raise Refused(f'revision {fields.get("rev")}, not {rev}')
    try:
        real = (folder / PACK).stat().st_size
        digest = sha256(folder / PACK) if real == size else None
    except OSError as error:
        raise Refused(f'no readable pack ({error})') from None
    if real != size:
        raise Refused(f'the pack has {real} bytes, not {size}')
    if digest != want:
        raise Refused(f'the pack hashes to {digest[:16]}, not {str(want)[:16]}')
    return manifest


def run(argv, **kw):
    subprocess.run(argv, check=True, **kw)


def move(old, new):
    try:
        old.rename(new)
    except OSError:                        # another file system
        # Not `cp -a`: a folder of the share has an access list, which the local disk refuses (cp then fails).
        try:
            run(['cp', '-dR', '--preserve=timestamps', str(old), str(new)])
        except subprocess.CalledProcessError as error:
            raise SystemExit(f'MJS GAP: built: cannot copy {old} to {new} (exit {error.returncode}); nothing run') from None
        shutil.rmtree(old)


def settle(tree):
    """Move the checkout (cwd) and its extract copy into TREE and make their files old. False (nothing moved) when TREE cannot
    be had: it exists already (another job on a shared /var/tmp) or its disk is too small."""
    here = Path.cwd()
    try:
        tree.mkdir()
    except OSError as error:
        say(f'no {tree} ({error.strerror})')
        return False
    room = shutil.disk_usage(tree).free >> 10
    if room < NEED_KB:
        say(f'{tree} has {room} KB free, {NEED_KB} needed')
        tree.rmdir()
        return False
    repo, extract = tree / 'repo', here / 'extract'
    if extract.is_symlink():               # the job's own copy, which stays beside the checkout (functest_mjs.prepare_checkout)
        move(Path(os.readlink(extract)), tree / 'extract')
        extract.unlink()
        extract.symlink_to(tree / 'extract')
    move(here, repo)
    os.chdir(repo)
    (tree / 'cache').mkdir()
    os.environ.update(PWD=str(repo), XDG_CACHE_HOME=str(tree / 'cache'))
    # disks and bin are links to shared inputs, whose times stay.
    # A submodule's .git is a file, and an input of the PC build (libchdr): it gets the old time too.
    for root in ('.', 'extract/'):
        if Path(root).is_dir():
            run(['find', root, '-name', '.git', '-type', 'd', '-prune', '-o', '-exec', 'touch', '-h', '-d', f'@{OLD}', '{}', '+'])
    return True


# Ninja goes by file times and by the inputs it knows. A source that CMD puts in with an old time (cp -p, tar, mv) looks older
# than the unpacked outputs, and a changed build tool, Makefile or config may be no input at all, while a build from nothing
# would see both. So in a trial job `ninja` is this script: a changed file under SOURCES gets a new time, once, whatever its time
# is; any other changed tracked file, or a new file among the sources, ends the build loudly.
SOURCES = ('src/', 'include/', 'docs/', 'tests/')
# `make` writes this file anew each time and the PC build's closure step reads it: the same bytes keep the stored time, until
# the file was once another one (an output may then be made from that).
GENERATED = 'objdiff.json'
NINJA = """#!/bin/bash
set -eo pipefail
cd {repo}
list={tree}/changed.$$
fail() {{ echo "MJS GAP: built: $1" >&2; rm -f "$list"; exit 2; }}
git diff --name-only -z --no-renames --ignore-submodules {rev} -- >"$list" || fail 'git cannot compare the sources; nothing built'
while IFS= read -r -d '' file; do
    case $file in {sources}) ;; *) fail "$file differs from the stored revision and is no source; submit without --built";; esac
    if [[ -e $file && ! $file -nt {tree}/unpacked ]]; then touch -- "$file"; fi
done <"$list"
git ls-files --others --exclude-standard -- src include >"$list" || fail 'git cannot list the sources; nothing built'
if [[ -s $list ]]; then fail "$(head -n 1 "$list") is a new source; submit without --built"; fi
rm -f "$list"
if cmp -s {generated} {tree}/generated; then touch -r {tree}/generated {generated}; else rm -f {tree}/generated; fi
cd "$OLDPWD"
exec {ninja} "$@"
"""


def watch_sources(tree, rev):
    """Put the `ninja` above first in PATH. Raises when the checkout is not exactly REV."""
    if subprocess.run(['git', 'diff', '--quiet', '--ignore-submodules', rev, '--']).returncode:
        raise SystemExit('MJS GAP: built: the checkout differs from its revision; nothing run')
    ninja = shutil.which('ninja')
    (tree / 'path').mkdir()
    if Path(GENERATED).is_file():
        shutil.copy2(GENERATED, tree / 'generated')
    (tree / 'path/ninja').write_text(NINJA.format(generated=GENERATED, repo=tree / 'repo', tree=tree, rev=rev, ninja=ninja,
                                                sources='|'.join(d + '*' for d in SOURCES)))
    (tree / 'path/ninja').chmod(0o755)
    if not os.access(tree / 'path/ninja', os.X_OK):      # a noexec disk: PATH would skip it and find the real ninja
        raise SystemExit(f'MJS GAP: built: no program can run in {tree}; nothing run')
    (tree / 'unpacked').touch()
    os.environ['PATH'] = f'{tree}/path:{os.environ["PATH"]}'


def outputs(tree):
    """Every file the build added, relative to TREE: git's untracked and ignored files, and the caches."""
    raw = subprocess.run(['git', 'ls-files', '--others', '-z'], check=True, capture_output=True).stdout
    names = [os.fsdecode(n) for n in raw.split(b'\0') if n]
    names = [n for n in names if n.rstrip('/') not in LINKS and '__pycache__' not in n.split('/')]
    found = ['repo/' + n for n in names]
    for base, dirs, files in os.walk(tree / 'cache'):
        links = [d for d in dirs if (Path(base) / d).is_symlink()]
        found += [str((Path(base) / f).relative_to(tree)) for f in files + links]
    return found


def pack(name, text):
    tree = TREE
    fields = json.loads(text)
    if name_of(fields) != name or fields.get('format') != FORMAT:
        raise SystemExit(f'built: the fields do not make {name}')
    out = Path.cwd() if 'GAME_WORK' not in os.environ else Path(os.environ['GAME_WORK'])
    out = out / 'built' / name
    if not settle(tree):
        raise SystemExit('MJS GAP: built: no place for the build tree')
    head = subprocess.run(['git', 'rev-parse', 'HEAD'], check=True, capture_output=True, text=True).stdout.strip()
    if head != fields['rev']:
        raise SystemExit(f'built: the checkout is {head}, not {fields["rev"]}')
    t0 = time.monotonic()
    for step in fields['recipe']:
        say('$ ' + step)
        code = subprocess.run(['bash', '-o', 'pipefail', '-ec', f'( {step} ) >"$TMPDIR/built.log" 2>&1 || '
                               '{ rc=$?; tail -n 60 "$TMPDIR/built.log"; exit $rc; }']).returncode
        if code:
            raise SystemExit(f'built: the build failed (exit {code}): {step}')
    seconds = round(time.monotonic() - t0)
    names = outputs(tree)
    if not names:
        raise SystemExit('built: the build made no files')
    if subprocess.run(['git', 'diff', '--quiet', '--ignore-submodules', 'HEAD']).returncode:
        raise SystemExit('built: the build changed a tracked file')
    if out.exists():                       # MJS may run a job a second time
        shutil.rmtree(out)
    out.mkdir(parents=True)
    # pax keeps the nanoseconds ninja's deps log compares
    run(['bash', '-o', 'pipefail', '-c', 'tar -C "$1" --format=posix --no-recursion --null -T - -cf - | zstd -q -1 -T0 -o "$2"',
         'pack', str(tree), str(out / PACK)], input='\0'.join(names).encode('utf-8', 'surrogateescape'))
    manifest = dict(fields=fields, sha256=sha256(out / PACK), size=(out / PACK).stat().st_size, files=len(names),
                    job=os.environ.get('MJS_JOB_ID', '?'), seconds=seconds)
    (out / 'manifest.json.part').write_text(json.dumps(manifest, indent=1, sort_keys=True) + '\n')
    (out / 'manifest.json.part').rename(out / 'manifest.json')
    for path in (out, out.parent):
        path.chmod(0o755)
    say(f'packed {name}: {len(names)} files, {manifest["size"] >> 20} MB, built in {seconds} s')
    return 0


def use(name, kind, rev, command):
    """Unpack the stored build when it is good, then become CMD. A refused copy costs time only: CMD builds from nothing."""
    tree, folder = TREE, Path(os.environ.get('GAME_WORK') or os.getcwd()) / name
    t0 = time.monotonic()
    head = subprocess.run(['git', 'rev-parse', 'HEAD'], check=True, capture_output=True, text=True).stdout.strip()
    try:
        if head != rev:
            raise Refused(f'the checkout is {head}, not {rev}')
        manifest = check(folder, name, kind, rev)
        if not settle(tree):
            raise Refused('no place for the build tree')
    except Refused as error:
        say(f'REFUSED {name}: {error}; this job builds from nothing')
    else:
        # A pack that hashes right and does not unpack leaves a half tree: end here, never run CMD on it.
        done = subprocess.run(['bash', '-o', 'pipefail', '-c', 'zstd -q -dc "$1" | tar -C "$2" -xpf -', 'use',
                               str(folder / PACK), str(tree)])
        if done.returncode:
            print(f'MJS GAP: built: {name} did not unpack (exit {done.returncode}); nothing run', file=sys.stderr)
            return 2
        watch_sources(tree, rev)
        os.environ['MML_BUILT'] = name
        say(f'using {name} rev={rev} kind={kind} made by job {manifest["job"]} in {manifest["seconds"]} s '
            f'sha256={manifest["sha256"]} (ready after {time.monotonic() - t0:.0f} s)')
    sys.stdout.flush()
    os.execvp(command[0], command)


def main(argv):
    if argv[:1] == ['pack'] and len(argv) == 3:
        return pack(*argv[1:])
    if argv[:1] == ['use'] and len(argv) > 5 and argv[4] == '--':
        return use(*argv[1:4], argv[5:])
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
