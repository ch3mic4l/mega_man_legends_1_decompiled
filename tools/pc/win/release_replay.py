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

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from game_run import card20_name

ROOT = remote.ROOT
THIS = Path(__file__).resolve()
LINUX = ROOT / 'build/pc/pc_game'
SIDE = 'MML_RELEASE_REPLAY_SIDE'
FOLDER = 'MML_RELEASE_REPLAY_DIR'


def prepare(a):
    folder = remote.target(a)
    if folder.lower() == remote.DEFAULT_DIR.lower():
        raise ValueError('release replay requires its own task directory')
    disc = 'disks/' + remote.DISC.name
    rc, lines = remote.win.step('replay-setup', folder, [
        r'if not exist build\pc\cards mkdir build\pc\cards',
        fr'certutil -hashfile {disc.replace("/", chr(92))} SHA256',
    ], home_only=True, rerun=a.rerun, inputs={disc: remote.DISC, 'bin/pc_game.exe': a.exe})
    with remote.DISC.open('rb') as src:
        digest = hashlib.file_digest(src, 'sha256').hexdigest()
    if rc or digest not in [line.strip().lower() for line in lines]:
        raise ValueError('staged Windows disc SHA-256 differs from the Linux input')
    return folder


def from_zip(path, scratch=None):
    """The release zip's program, `Mega Man Legends.exe` (m7-winproof1; named so since m7-rel10name1): the archive must pass dist.py's
    gate (allow-list and build-path refusal); the member is written once, as pc_game.exe (the name the Windows steps stage as
    bin/pc_game.exe), to a scratch folder named by its SHA-256 (a rerun reuses the file, so MJS sees the same input)."""
    import zipfile
    import dist
    dist.check_archive(path)
    with zipfile.ZipFile(path) as z:
        names = [n for n in z.namelist() if n.endswith('/' + dist.RELEASE_EXE['windows'])]
        if len(names) != 1:
            raise ValueError(f"{path.name}: no single {dist.RELEASE_EXE['windows']} member")
        data = z.read(names[0])
    digest = hashlib.sha256(data).hexdigest()
    scratch = Path(scratch or os.environ.get('MML_TMPDIR', Path.home() / '.cache/mml-tmp')) / 'winreplay-exe' / digest[:16]
    exe = scratch / 'pc_game.exe'
    if not exe.is_file() or hashlib.sha256(exe.read_bytes()).hexdigest() != digest:
        scratch.mkdir(parents=True, exist_ok=True)
        exe.write_bytes(data)
    if hashlib.sha256(exe.read_bytes()).hexdigest() != digest:
        raise ValueError(f'{exe}: SHA-256 differs from the zip member')
    print(f'release-replay: exe {names[0]} from {path.name} sha256 {digest}', flush=True)
    return exe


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
        if option == '--ramhash':
            outputs[target] = local
        elif option == '--card1' and '--card1-scratch' not in args:
            outputs[card20_name(target)] = Path(card20_name(local))     # the player's card is saved beside the given one
    if '--save-card' in args:
        name = args[args.index('--save-card') + 1]
        outputs['build/pc/cards/' + name] = ROOT / 'build/pc/cards' / name
    # All cmd.exe arguments come from the checked manifest or the confined directory above.
    if any(not re.fullmatch(r'[A-Za-z0-9_.,:/\\+-]+', arg) for arg in args):
        raise ValueError('unsupported character in Windows replay argument')
    command = fr'bin\pc_game.exe --data-root {folder} ' + ' '.join(args)
    status, lines = remote.win.step('replay', folder, [*remote.DUMMY, 'set MML_PC_MISSING=abort', command],
                                    home_only=True, rerun=os.environ.get('MML_REPLAY_RERUN') == '1', inputs=inputs, outputs=outputs, memory='2G', limit='30m')
    for line in lines:
        print(line)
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
            marker = path.with_suffix('.side')
            if not path.is_file() or not marker.is_file() or marker.read_text() != side:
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


def selected(entries, names):
    wanted = set(names.split(','))
    unknown = wanted.difference(e['id'] for e in entries)
    if unknown:
        raise ValueError(f'unknown milestone(s): {sorted(unknown)}')
    # Manifest validation requires producers to precede their consumers.
    for entry in reversed(entries):
        if entry['id'] in wanted and entry.get('start', 'new_game') != 'new_game':
            wanted.add(entry['start'])
    return [e for e in entries if e['id'] in wanted]


def main():
    sys.path.insert(0, str(ROOT / 'tools/pc'))
    if '--press-file' in sys.argv[1:] and SIDE in os.environ:
        return play(sys.argv[1:])
    ap = argparse.ArgumentParser(description=__doc__)
    mode = ap.add_subparsers(dest='side', required=True)
    for side in ('linux', 'windows'):
        sub = mode.add_parser(side)
        sub.add_argument('--jobs', type=int, choices=range(1, 9), default=4)
        select = sub.add_mutually_exclusive_group()
        select.add_argument('--only', help='comma-separated milestone IDs (also replay their card producers)')
        select.add_argument('--limit', type=int, help='first N manifest entries, including their producers')
        # m7-winproof1: as release_check.py (m7-cdcharge5), the stage set-up charge and its charged manifest are the default
        sub.add_argument('--no-stage-setup-charge', dest='stage_setup_charge', action='store_false',
                         help='the pre-2026-12-01 timing and the uncharged manifest, for comparisons with older runs')
        if side == 'windows':
            sub.add_argument('--rerun', action='store_true', help='submit fresh Windows jobs')
            sub.add_argument('--dir', required=True)
            sub.add_argument('--zip', type=Path, help="the release zip whose pc_game.exe to replay (m7-winproof1; "
                             "default the developer build/win/pc_game.exe)")
    sub = mode.add_parser('compare')
    sub.add_argument('linux', type=Path)
    sub.add_argument('windows', type=Path)
    a = ap.parse_args()
    if a.side == 'compare':
        return compare(a.linux, a.windows)
    import release_check as release
    if release.dirty():
        raise ValueError('commit tracked changes before replay')
    doc, _ = release.load(charged=a.stage_setup_charge)
    if a.limit is not None:
        if not 1 <= a.limit <= len(doc['milestones']):
            raise ValueError('limit outside manifest')
        doc['milestones'] = doc['milestones'][:a.limit]
    if a.only is not None:
        doc['milestones'] = selected(doc['milestones'], a.only)
    if a.side == 'windows':
        os.environ['MML_REPLAY_RERUN'] = '1' if a.rerun else '0'
        a.exe = from_zip(a.zip) if a.zip else remote.BUILD / 'pc_game.exe'
        os.environ[FOLDER] = prepare(a)
        # The Windows Jev link is a stub. Linux checks the manifest facts. Windows still
        # checks presses, windows, bounds, card seals and independently builds its card chain.
        for e in doc['milestones']:
            e['checks'] = []
    os.environ[SIDE] = a.side
    a.program, a.chd, a.cue = THIS, remote.DISC, None
    # MJS owns the native process tree and its 30m running-time limit. Queue and
    # artifact transfer time must not kill the local waiter before MJS reaps it.
    a.cd_timing, a.timeout = 'cpu', float('inf') if a.side == 'windows' else 1800
    print(f'release-replay: {a.side} {release.revision()} ({len(doc["milestones"])} milestones)', flush=True)
    return release.run_local(doc, a)


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ValueError, OSError, remote.win.SetupError, subprocess.SubprocessError) as exc:
        sys.exit(f'release-replay: {exc}')
