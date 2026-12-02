#!/usr/bin/env python3
"""Replay release routes with RAM hashes on Linux or a staged Windows PC."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

import run_remote as remote

ROOT = remote.ROOT
THIS = Path(__file__).resolve()
LINUX = ROOT / 'build/pc/pc_game'
SIDE = 'MML_RELEASE_REPLAY_SIDE'
FOLDER = 'MML_RELEASE_REPLAY_DIR'


def checked_ssh(dest, command):
    status, lines = remote.ssh(dest, command)
    if status:
        raise ValueError(f'Windows command exit {status}: {lines[-3:]}')
    return lines


def prepare(a):
    dest, folder = remote.target(a)
    if not re.fullmatch(r'C:\\MML1\\mml-[a-zA-Z0-9_-]+', folder):
        raise ValueError('use a task directory under C:\\MML1')
    disc = folder + r'\disks\MEGAMAN_LEGENDS.chd'
    # The operator stages the private disc once. Check contents before uploading the program.
    lines = checked_ssh(dest, f'certutil -hashfile {disc} SHA256')
    with remote.DISC.open('rb') as src:
        digest = hashlib.file_digest(src, 'sha256').hexdigest()
    if digest not in [line.strip().lower() for line in lines]:
        raise ValueError('staged Windows disc SHA-256 differs from the Linux input')
    for sub in (r'bin', r'build\pc\cards'):
        checked_ssh(dest, fr'if not exist {folder}\{sub} mkdir {folder}\{sub}')
    remote.scp(dest, [remote.BUILD / 'pc_game.exe'], folder.replace('\\', '/') + '/bin/')
    return folder


def play(args):
    """release_check.run_one starts this executable with its normal pc_game arguments."""
    press = Path(args[args.index('--press-file') + 1])
    side = os.environ[SIDE]
    press.with_suffix('.side').write_text(side)
    output = press.with_suffix('.hash')
    # Default hash selection exits just after title. run_one requires the real frame/save endpoint.
    args = [*args, '--checkpoints', '1023', '--ramhash', str(output)]
    if side == 'linux':
        os.execv(LINUX, [str(LINUX), *args])

    folder = os.environ[FOLDER]
    dest, _ = remote.target(argparse.Namespace(dir=folder))
    prefix = folder.replace('\\', '/')
    token = press.parent.name + '-' + press.stem
    if not re.fullmatch('[A-Za-z0-9_-]+', token):
        raise ValueError('invalid replay name')
    inputs = {}
    outputs = {}
    args[args.index('--chd') + 1] = 'disks/MEGAMAN_LEGENDS.chd'
    for option, ext in (('--press-file', '.press'), ('--card1', '.card1.mcd'),
                        ('--card2', '.card2.mcd'), ('--save-card-from', '.seed.mcd'),
                        ('--ramhash', '.hash')):
        if option not in args:
            continue
        i = args.index(option) + 1
        local = Path(args[i])
        target = 'build/' + token + ext
        args[i] = target
        if option != '--ramhash':
            inputs[target] = local
        if option == '--ramhash' or option == '--card1' and '--card1-scratch' not in args:
            outputs[target] = local
    if '--save-card' in args:
        name = args[args.index('--save-card') + 1]
        outputs['build/pc/cards/' + name] = ROOT / 'build/pc/cards' / name
    # All cmd.exe arguments come from the checked manifest or the confined directory above.
    if any(not re.fullmatch(r'[A-Za-z0-9_.,:/\\+-]+', arg) for arg in args):
        raise ValueError('unsupported character in Windows replay argument')
    for target, local in inputs.items():
        remote.scp(dest, [local], prefix + '/' + target)
    cmd = (fr'cd /d {folder} && set SDL_VIDEO_DRIVER=dummy&& set SDL_AUDIO_DRIVER=dummy&& '
           fr'set MML_PC_MISSING=abort&& bin\pc_game.exe --data-root {folder} ' + ' '.join(args))
    status, lines = remote.ssh(dest, cmd)
    for line in lines:
        print(line)
    for target, local in outputs.items():
        if not remote.fetch(dest, prefix + '/' + target, local):
            print(f'missing Windows output {target}', file=sys.stderr)
            return 1
    return status


def compare(linux, windows):
    import release_check as release
    manifest, _ = release.load()
    docs = [json.loads(p.read_text()) for p in (linux, windows)]
    if (docs[0]['revision'] != docs[1]['revision'] or docs[0]['revision'] != release.revision()
            or any(d['dirty'] != [] for d in docs)):
        raise ValueError('comparison requires two clean runs of the checked-out revision')
    results = [{r['id']: r for r in d['results']} for d in docs]
    counts = dict(PASS=0, DIFFER=0, NOT_RUN=0)
    print('| Milestone | Result | Checkpoint or reason |')
    print('|---|---|---|')
    for e in manifest['milestones']:
        name = e['id']
        rows = [d.get(name) for d in results]
        status, detail = 'NOT_RUN', ''
        paths = [p.parent / (name + '.hash') for p in (linux, windows)]
        for side, row, path in zip(('linux', 'windows'), rows, paths):
            if not row or not row['pass']:
                detail = f'{side}: ' + (row['detail'] if row else 'outside selection')
                break
            if not path.is_file() or path.with_suffix('.side').read_text() != side:
                detail = f'{side}: missing or wrong capture'
                break
        else:
            raw = [p.read_bytes() for p in paths]
            checkpoints = [json.loads(b)['checkpoints'] for b in raw]
            if not all(checkpoints):
                detail = 'empty capture'
            elif raw[0] == raw[1]:
                status, detail = 'PASS', f'{len(checkpoints[0])} checkpoints'
            else:
                status, detail = 'DIFFER', 'file encoding or metadata'
                from itertools import zip_longest
                for n, (a, b) in enumerate(zip_longest(*checkpoints)):
                    if a != b:
                        frames = [str(c['frame']) if c else 'absent' for c in (a, b)]
                        detail = f'checkpoint {n}, Linux/Windows vblank ' + '/'.join(frames)
                        break
        counts[status] += 1
        print(f'| {name} | {status} | {detail} |')
    print('release-replay:', ', '.join(f'{n} {key}' for key, n in counts.items()))
    return int(bool(counts['DIFFER'] or counts['NOT_RUN']))


def main():
    sys.path.insert(0, str(ROOT / 'tools/pc'))
    if '--press-file' in sys.argv[1:] and SIDE in os.environ:
        return play(sys.argv[1:])
    ap = argparse.ArgumentParser(description=__doc__)
    mode = ap.add_subparsers(dest='side', required=True)
    for side in ('linux', 'windows'):
        sub = mode.add_parser(side)
        sub.add_argument('--jobs', type=int, choices=range(1, 9), default=4)
        sub.add_argument('--limit', type=int, help='first N manifest entries, including their producers')
        if side == 'windows':
            sub.add_argument('--dir', required=True)
    sub = mode.add_parser('compare')
    sub.add_argument('linux', type=Path)
    sub.add_argument('windows', type=Path)
    a = ap.parse_args()
    if a.side == 'compare':
        return compare(a.linux, a.windows)
    import release_check as release
    if release.dirty():
        raise ValueError('commit tracked changes before replay')
    doc, _ = release.load()
    if a.limit is not None:
        if not 1 <= a.limit <= len(doc['milestones']):
            raise ValueError('limit outside manifest')
        doc['milestones'] = doc['milestones'][:a.limit]
    if a.side == 'windows':
        os.environ[FOLDER] = prepare(a)
        # The Windows Jev link is a stub. Linux checks the manifest facts. Windows still
        # checks presses, windows, bounds, card seals and independently builds its card chain.
        for e in doc['milestones']:
            e['checks'] = []
    os.environ[SIDE] = a.side
    a.program, a.chd, a.cue = THIS, remote.DISC, None
    a.cd_timing, a.timeout = 'cpu', 1800
    print(f'release-replay: {a.side} {release.revision()} ({len(doc["milestones"])} milestones)', flush=True)
    return release.run_local(doc, a)


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        sys.exit(f'release-replay: {exc}')
