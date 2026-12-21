#!/usr/bin/env python3
"""Revision-loaded MJS entry, with verified code outputs and no disc resources."""
import os
from pathlib import Path
import re
import subprocess
import sys
import time


def bootstrap(rev, folder, digest, command):
    # Executed directly by the image's Python. The committed entry is not baked
    # into the image, so changing it does not require a new image deployment.
    loader = (
        'import os,pathlib,subprocess,sys; '
        'p=pathlib.Path(os.environ["TMPDIR"])/"code_entry.py"; '
        'p.write_bytes(subprocess.check_output(["git","--git-dir=/mjs/repos/mml.git",'
        '"show",sys.argv[1]+":tools/mjs/code_entry.py"])); '
        'os.execv(sys.executable,[sys.executable,str(p),*sys.argv[1:]])'
    )
    return ['python3', '-c', loader, rev, str(folder), digest, *command]


def run(args, cwd=None):
    subprocess.run(list(map(str, args)), cwd=cwd, check=True)


def submodules(root, prefix=''):
    if not (root / '.gitmodules').exists():
        return
    config = subprocess.run(['git', 'config', '-f', '.gitmodules', '--get-regexp',
                             r'^submodule\..*\.path$'], cwd=root, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    # A dependency may retain an empty .gitmodules after removing its last
    # submodule. Git reports no matching keys with exit 1, not an error.
    if config.returncode == 1:
        return
    config.check_returncode()
    lines = config.stdout.splitlines()
    for line in lines:
        key, path = line.split(None, 1)
        full = prefix + path
        mirror = '/mjs/repos/mml-submodules/' + full + '.git'
        run(['git', 'config', '--global', '--add', 'safe.directory', mirror])
        run(['git', 'config', key.removesuffix('.path') + '.url', 'file://' + mirror], root)
        run(['git', '-c', 'protocol.file.allow=always', 'submodule', 'update', '--init', '--checkout', '--', path], root)
        submodules(root / path, full + '/')


def tools_dir(environ, log=print):
    """m7-dualpath1fix1: the verified bin to link, or None after one `MJS GAP: ...` line (the caller exits 2, never a PASS).
    The name is the staged copy's (MML_TOOLS_BIN) or the published one (MML_TOOLS_BIN_SUM, run.py's pin); the folder is its
    first candidate that verifies (game_data.resolve: the home share, or its farm mirror, then the staged copy). No name, a
    bad name or no verified candidate is the GAP: there is no unverified default any more."""
    import game_data
    name = environ.get('MML_TOOLS_BIN') or environ.get('MML_TOOLS_BIN_SUM', '')
    if not re.fullmatch('tools-bin-[0-9a-f]{64}', name):
        log('MJS GAP: no verified tools-bin: wrong or missing input name (MML_TOOLS_BIN_SUM)')
        return None
    try:
        return game_data.resolve(name, environ.get('MJS_INPUTS') or os.getcwd(), game_data.MASTERS, log=log)
    except (LookupError, ValueError) as error:
        log(str(error) if str(error).startswith('MJS GAP') else f'MJS GAP: {error}')
        return None


def main(argv):
    if len(argv) < 4 or not re.fullmatch('[0-9a-f]{40}', argv[0]):
        raise ValueError('code-entry: SHA SNAPSHOT DIGEST CMD required')
    rev, folder, digest, *command = argv
    # the revision's own snapshot, or a split snapshot (m7-gatecode1) whose digest install() recomputes from this checkout
    split = re.fullmatch('/mjs/runs/mml-codesnap/split-[0-9a-f]{64}', folder) is not None
    if (folder != '/mjs/runs/mml-codesnap/' + rev and not split) or not re.fullmatch('[0-9a-f]{64}', digest):
        raise ValueError('code-entry: invalid pinned snapshot')
    if os.geteuid() == 0:
        scratch = Path(os.environ.get('MJS_SCRATCH', ''))
        if not str(scratch).startswith('/tmp/mjs-scratch.'):
            raise ValueError('code-entry: missing scheduler scratch')
        run(['chown', '-R', '1000:1000', scratch])
        os.execvp('setpriv', ['setpriv', '--reuid=1000', '--regid=1000', '--clear-groups', '--',
                             sys.executable, __file__, *argv])
    cpus = min(16, int(os.environ['MJS_CPUS']))
    if cpus < 1:
        raise ValueError('code-entry: invalid MJS_CPUS')
    scratch = Path(os.environ['TMPDIR'])
    owned = Path(os.environ['MJS_SCRATCH'])
    if not scratch.is_absolute() or not str(owned).startswith('/tmp/mjs-scratch.') or not scratch.is_relative_to(owned):
        raise ValueError('code-entry: TMPDIR must be container-local')
    root = scratch / 'repo'
    temporary = scratch / 't'
    temporary.mkdir(exist_ok=True)
    os.environ.update(TMPDIR=str(temporary), MML_TMPDIR=str(temporary), XDG_CACHE_HOME=str(scratch / 'cache'),
                      MAKEFLAGS=f'JOBS={cpus} PC_JOBS={cpus}', OMP_NUM_THREADS=str(cpus), PYTHON_CPU_COUNT=str(cpus),
                      MML_SPLAT_JOBS=str(cpus), MML_ARC_JOBS=str(cpus), MML_CODE_ONLY=rev)
    start = time.monotonic()
    run(['git', 'config', '--global', 'user.name', 'MML MJS job'])
    run(['git', 'config', '--global', 'user.email', 'mjs@localhost'])
    run(['git', 'config', '--global', '--add', 'safe.directory', '/mjs/repos/mml.git'])
    run(['git', 'clone', '--no-checkout', 'file:///mjs/repos/mml.git', root])
    run(['git', 'fetch', 'origin', rev], root)
    run(['git', 'checkout', '--detach', rev], root)
    checkout = time.monotonic()
    submodules(root)
    modules = time.monotonic()
    (root / '.venv').symlink_to('/opt/venv')
    sys.path.insert(0, str(root / 'tools/mjs'))
    tools = tools_dir(os.environ, log=lambda line: print(line, flush=True))
    if tools is None:
        return 2
    (root / 'bin').symlink_to(tools)
    # These two verified tool links are not source changes. There is no disks link.
    with (root / '.git/info/exclude').open('a') as exclude:
        exclude.write('\n/.venv\n/bin\n')
    linked = time.monotonic()
    # prepare packages Git objects and tool layers. Only the consumer
    # (portable_code_entry.py) needs to verify and install the pinned snapshot.
    preparing = command[:3] == ['.venv/bin/python', 'tools/mjs/portable_code.py', 'prepare']
    if not preparing:
        import codesnap
        codesnap.install(folder, root, rev, digest, split=split)
        run(['bash', 'tools/maspsx-patch.sh', 'apply'], root)
        run(['.venv/bin/python', 'configure.py', '--code-only'], root)
    print(f'code-entry: checkout={checkout-start:.1f}s submodules={modules-checkout:.1f}s '
          f'tools={linked-modules:.1f}s graph={"skipped" if preparing else f"{time.monotonic()-linked:.1f}s"}', flush=True)
    print(f'code-entry: rev={rev} snapshot={"split" if split else "revision"} cpus={cpus} node={os.environ.get("MJS_NODE")} '
          f'disks={(root / "disks").exists()} extract={(root / "extract").exists()} '
          f'bootstrap={time.monotonic()-start:.1f}s', flush=True)
    start = time.monotonic()
    result = subprocess.run(['nice', '-n', '19', *command], cwd=root)
    print(f'code-entry: exit={result.returncode} wall={time.monotonic()-start:.1f}s rev={rev}', flush=True)
    return result.returncode


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
