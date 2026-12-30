#!/usr/bin/env python3
"""Native card tests and release card-attack save/Continue parity (no forged state).

Configure with --repo-root /MML1/mml-wincard1, build both platforms, then:
  .venv/bin/python tools/pc/win/card_run.py --dir 'C:\\MML1\\mml-wincard1' --tests
  .venv/bin/python tools/pc/win/card_run.py --dir 'C:\\MML1\\mml-wincard1' --route
All remote writes stay inside --dir. MJS selects the Windows PC.
Images and logs stay in ignored build/wincard1; nothing is downloaded as source.
"""
import argparse
import hashlib
import os
import shlex
import subprocess
from pathlib import Path
import sys

import run_remote as rr
import original

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from game_run import card20_name

SAVE_END = 8192 + 0x1F00    # the one save is the card's first data block; its last 256 bytes hold 2.0's own record (card20.h)


def without_record(card):
    return card[:SAVE_END] + card[2 * 8192:]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dir', required=True)
    ap.add_argument('--tests', action='store_true')
    ap.add_argument('--route', action='store_true')
    ap.add_argument('--rerun', action='store_true', help='submit fresh Windows jobs')
    args = ap.parse_args()
    if not args.tests and not args.route:
        ap.error('choose --tests or --route')
    wdir = rr.target(args)
    out = rr.ROOT / 'build/wincard1'
    out.mkdir(exist_ok=True)

    def run(command, log, *, inputs=None, outputs=None, home_only=False):
        print(command, flush=True)
        rc, lines = rr.win.step(log.split('.')[0], wdir, [command], home_only=home_only, rerun=args.rerun, inputs=inputs, outputs=outputs, memory='2G', limit='30m')
        (out / log).write_text('\n'.join(lines) + '\n')
        for line in lines:
            if any(s in line for s in ('PASS', 'FAIL', 'win-cardhost:', 'saved ', 'error:')):
                print(line[:500], flush=True)
        for line in [ln for ln in lines if 'stage visit' in ln][-2:]:
            print(line[:500], flush=True)
        print('exit', rc, flush=True)
        if rc:
            raise RuntimeError(f'remote exit {rc}; {out / log}')
        return lines

    if args.tests:
        lines = run(r'bin\pc_cardtest.exe', 'cardtest.log', inputs={'bin/pc_cardtest.exe': rr.BUILD / 'pc_cardtest.exe'})
        if not any(line.startswith('pc-cardtest: PASS') for line in lines):
            raise RuntimeError('native pc-cardtest PASS missing')
    if not args.route:
        return 0
    name = 'wincard1-parity.mcd'
    local_card = rr.ROOT / 'build/pc/cards' / name
    if local_card.exists():
        raise RuntimeError(f'remove task-owned previous run {local_card} before rerunning')
    common = original.checked(['--play', *original.options(renderer='original', cd_timing=True), '--headless', '--no-card2', '--no-audio', '--cd-timing', 'cpu', '--trace-state'])
    save = ['--frames', '87284', '--press-file', 'config/pc_play_attack.press', '--save-at', 'pass:87281', '0', '--save-card', name]
    cont = ['--frames', '6000', '--press-file', 'config/pc_play_attack_card.press', '--card1', 'build/pc/cards/' + name]
    # the program lies in bin/ and would take that for its data root (pc_main.c); --save-card's build/pc/cards/ is the task folder's
    prefix = f'cd /d {wdir} && set SDL_VIDEO_DRIVER=dummy&& set SDL_AUDIO_DRIVER=dummy&& bin\\pc_game.exe --data-root {wdir} '
    card = 'build/pc/cards/' + name
    inputs = {'bin/pc_game.exe': rr.BUILD / 'pc_game.exe', 'disks/' + rr.DISC.name: rr.DISC,
              'config/pc_play_attack.press': rr.ROOT / 'config/pc_play_attack.press'}
    win_card = out / 'windows-save.mcd'
    run(prefix + ' '.join(common + ['--chd', 'disks/MEGAMAN_LEGENDS.chd'] + save), 'win-save.log',
        home_only=True, inputs=inputs, outputs={card: win_card})
    win = win_card.read_bytes()
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    def linux(opts, log):
        cmd = [str(rr.ROOT / 'build/pc/pc_game'), *common, '--chd', str(rr.DISC), *opts]
        print('$ ' + shlex.join(cmd), flush=True)
        with (out / log).open('w') as f:
            p = subprocess.run(cmd, cwd=rr.ROOT, env=env, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT, timeout=1800)
        print('exit', p.returncode, flush=True)
        if p.returncode:
            raise RuntimeError(f'Linux exit {p.returncode}; {out / log}')
    linux(save, 'linux-save.log')
    lin = local_card.read_bytes()
    for label, data in [('Windows', win), ('Linux', lin)]:
        print(f'{label} save: {len(data)} bytes SHA256 {hashlib.sha256(data).hexdigest()}', flush=True)
    if win != lin or len(win) != 131072:
        raise RuntimeError('saved images differ')
    # Continue plays, and could change, the 2.0 card beside the one it is given: that is the file to look at
    card20, local_card20 = card20_name(card), Path(card20_name(local_card))
    if local_card20.exists():
        raise RuntimeError(f'remove task-owned previous run {local_card20} before rerunning')
    continued = out / 'windows-continued.mcd'
    run(prefix + ' '.join(common + ['--chd', 'disks/MEGAMAN_LEGENDS.chd'] + cont), 'win-continue.log',
        home_only=True, inputs={card: win_card, 'config/pc_play_attack_card.press': rr.ROOT / 'config/pc_play_attack_card.press'},
        outputs={card20: continued})
    linux(cont, 'linux-continue.log')
    if not local_card20.is_file():
        raise RuntimeError(f'Linux Continue wrote no 2.0 card {local_card20}')
    played = [continued.read_bytes(), local_card20.read_bytes()]
    if played[0] != played[1]:
        raise RuntimeError('2.0 cards differ after Continue')
    if len(played[0]) != 131072 or without_record(played[0]) != without_record(win) or local_card.read_bytes() != lin:
        raise RuntimeError('Continue unexpectedly changed image')
    # Assert the game's loaded stage/area from the ordinary trace, on both hosts.
    for platform in ['win', 'linux']:
        text = (out / f'{platform}-continue.log').read_text()
        reached = [ln for ln in text.splitlines() if 'stage visit' in ln and 'stage=5' in ln]
        if not reached:
            raise RuntimeError(f'{platform} Continue did not reach saved stage 5')
        print(platform + ' Continue: ' + reached[0], flush=True)
    print('wincard1: PASS (New Game/save/exit/Continue, byte-identical card, unchanged on Continue)', flush=True)
    return 0


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (OSError, rr.win.SetupError, subprocess.SubprocessError) as error:
        print(f'card_run: {error}')
        raise SystemExit(2)
    except RuntimeError as error:
        print(f'card_run: {error}')
        raise SystemExit(1)
