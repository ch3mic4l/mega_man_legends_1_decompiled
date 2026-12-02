#!/usr/bin/env python3
"""Publish REV and pinned submodules offline, then submit to MJS (see docs/mjs.md)."""
import fcntl
import hashlib
from pathlib import Path
import subprocess
import sys
import uuid

import portable
import verdicts

ROOT = Path(__file__).resolve().parents[2]
SHARE = Path('/mjs/repos')


def git(*args, cwd=ROOT):
    return subprocess.check_output(['git', *map(str, args)], cwd=cwd, text=True).strip()


def image_tag():
    digest = hashlib.sha256()
    for name in ('tools/mjs/Containerfile', 'requirements.txt', 'tools/mjs/entry.sh'):
        digest.update(name.encode() + b'\0' + (ROOT / name).read_bytes())
    return 'localhost/mml-job:' + digest.hexdigest()[:16]


def publish(source, target, sha, ref):
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists():
        subprocess.run(['git', 'init', '--bare', str(target)], check=True, stdout=subprocess.DEVNULL)
    # Some pinned nested submodules are shallow; retain their explicit boundaries.
    subprocess.run(['git', '--git-dir', str(target), 'config', 'receive.shallowUpdate', 'true'], check=True)
    # Push only this submission's private ref, never a developer branch.
    subprocess.run(['git', '-C', str(source), 'push', str(target), f'{sha}:{ref}'], check=True)


def submodules(source, rev, prefix, ref):
    for line in git('ls-tree', '-r', rev, cwd=source).splitlines():
        metadata, path = line.split('\t', 1)
        mode, kind, sha = metadata.split()
        if mode != '160000':
            continue
        full = prefix / path
        checkout = source / path
        if not (checkout / '.git').exists():
            raise ValueError(f'initialize pinned submodule first: {full}')
        git('cat-file', '-e', sha + '^{commit}', cwd=checkout)
        publish(checkout, SHARE / 'mml-submodules' / (str(full) + '.git'), sha, ref)
        submodules(checkout, sha, full, ref)


def main(argv):
    mode = 'map' if argv[:1] == ['--map'] else 'run'
    if mode == 'map':
        argv = argv[1:]
    if argv == ['--image-tag']:
        print(image_tag())
        return 0
    if '--' not in argv or argv.index('--') < 1 or not argv[argv.index('--') + 1:]:
        print('usage: run.py [--map] REV [mjs options] -- CMD ... | --image-tag', file=sys.stderr)
        return 2
    split = argv.index('--')
    rev, options, command = argv[0], argv[1:split], argv[split + 1:]
    kind = None
    if '--kind' in options:
        index = options.index('--kind')
        if index + 1 == len(options):
            raise ValueError('--kind requires a value')
        kind = options[index + 1]
        options = options[:index] + options[index + 2:]
    dry_run = '--dry-run' in options
    options = [v for v in options if v != '--dry-run']
    wants_portable = any(v == '--portable' or v.startswith('--portable=') or v == '--when' or v.startswith('--when=') for v in options)
    if any(v == '--input' or v.startswith('--input=') for v in options):
        raise ValueError('raw --input refused: use an audited --kind source bundle')
    if wants_portable or kind:
        expected = portable.command(kind)
        if mode != 'run' or command != expected:
            raise ValueError('portable kind requires its fixed command (no map, arguments or replay): ' + ' '.join(expected))
        if wants_portable:
            options = portable.options(options)
    sha = git('rev-parse', '--verify', rev + '^{commit}')
    if dry_run:
        print('mjs-dry-run: rev=' + sha + ' mode=' + mode + ' kind=' + str(kind)
              + (' source-only git archive; standard cc; no shared inputs' if wants_portable
                 else ' NONPORTABLE /opt/mml/entry.sh; /mjs/repos; disks; make extract'))
        return 0
    if wants_portable:
        staged, digest = portable.bundle(ROOT, sha, kind)
        args = ['mjs', 'run', '--image', image_tag(), *options, '--input', str(staged), '--',
                'sh', staged.name + '/entry.sh', staged.name, digest, kind]
        print(f'mjs-submit: rev={sha} kind={kind} bundle={digest} input={staged}', flush=True)
        return subprocess.run(args, cwd=ROOT).returncode
    ref = 'refs/mjs/' + uuid.uuid4().hex
    # Keep the entry and dependency pins tied to this helper's image build inputs.
    for name in ('requirements.txt',):
        blob = subprocess.check_output(['git', 'show', f'{sha}:{name}'], cwd=ROOT)
        if blob != (ROOT / name).read_bytes():
            raise ValueError(f'{name} differs at REV; use the helper/image with matching dependency pins')
    SHARE.mkdir(parents=True, exist_ok=True)
    # Concurrent helpers share mirror configuration and initial creation.
    # Release before MJS submission/wait so jobs remain independent.
    with (SHARE / '.mml-submit.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        submodules(ROOT, sha, Path(), ref)
        publish(ROOT, SHARE / 'mml.git', sha, ref)
    # The reviewer verdict files config/lint_accepted.yaml names (local .team/ files), content-addressed and
    # write-once (verdicts.py); the job checks each by hash. A failed publication leaves the rule failing in the job.
    env = []
    try:
        manifest, missing = verdicts.publish_rev(sha, ROOT)
        for review in missing:
            print('mjs-submit: verdict file missing locally, not published: ' + review, file=sys.stderr)
        if manifest:
            env = ['-e', f'MML_VERDICTS={manifest}']
    except (OSError, ValueError, verdicts.VerdictError) as error:
        print(f'mjs-submit: verdict files not published: {error}', file=sys.stderr)
    # Explicit entry is needed because MJS starts its own shell wrapper.
    args = ['mjs', mode, '--image', image_tag(), *env, *options, '--', '/opt/mml/entry.sh', sha, *command]
    print('mjs-submit: rev=' + sha + ' ref=' + ref + ' image=' + image_tag(), flush=True)
    return subprocess.run(args, cwd=ROOT).returncode


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f'mjs-submit: {error}', file=sys.stderr)
        sys.exit(2)
