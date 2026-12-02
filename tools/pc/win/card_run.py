#!/usr/bin/env python3
"""Native card tests and release card-attack save/Continue parity (no forged state).

Configure with --repo-root /MML1/mml-wincard1, build both platforms, then:
  .venv/bin/python tools/pc/win/card_run.py --dir 'C:\\MML1\\mml-wincard1' --tests
  .venv/bin/python tools/pc/win/card_run.py --dir 'C:\\MML1\\mml-wincard1' --route
All remote writes stay inside --dir. The address is read from local config only.
Images and logs stay in ignored build/wincard1; nothing is downloaded as source.
"""
import argparse
import hashlib
import os
import shlex
import subprocess
from pathlib import Path
import run_remote as rr


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dir', required=True)
    ap.add_argument('--tests', action='store_true')
    ap.add_argument('--route', action='store_true')
    args = ap.parse_args()
    if not args.tests and not args.route:
        ap.error('choose --tests or --route')
    dest, wdir = rr.target(args)
    remote = wdir.replace('\\', '/')
    out = rr.ROOT / 'build/wincard1'
    out.mkdir(exist_ok=True)

    def run(command, log):
        print('$ ssh <configured-Windows-PC> ' + shlex.quote(command), flush=True)
        rc, lines = rr.ssh(dest, command)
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

    run(f'if not exist {wdir}\\bin mkdir {wdir}\\bin & if not exist {wdir}\\build mkdir {wdir}\\build', 'setup.log')
    if args.tests:
        rr.scp(dest, [rr.BUILD / 'pc_cardtest.exe'], remote + '/bin/')
        lines = run(f'cd /d {wdir} && bin\\pc_cardtest.exe', 'cardtest.log')
        if not any(line.startswith('pc-cardtest: PASS') for line in lines):
            raise RuntimeError('native pc-cardtest PASS missing')
    if not args.route:
        return 0
    run(f'if not exist {wdir}\\config mkdir {wdir}\\config & if not exist {wdir}\\disks mkdir {wdir}\\disks', 'route-setup.log')
    rr.scp(dest, [rr.BUILD / 'pc_game.exe'], remote + '/bin/')
    presses = ['pc_play_attack.press', 'pc_play_attack_card.press']
    rr.scp(dest, [rr.ROOT / 'config' / p for p in presses], remote + '/config/')
    rc, lines = rr.ssh(dest, f'if exist {wdir}\\disks\\MEGAMAN_LEGENDS.chd for %F in ({wdir}\\disks\\MEGAMAN_LEGENDS.chd) do @echo %~zF')
    if rc or not lines or lines[-1].strip() != str(rr.DISC.stat().st_size):
        rr.scp(dest, [rr.DISC], remote + '/disks/')
    name = 'wincard1-parity.mcd'
    local_card = rr.ROOT / 'build/pc/cards' / name
    if local_card.exists():
        raise RuntimeError(f'remove task-owned previous run {local_card} before rerunning')
    common = ['--play', '--headless', '--no-card2', '--no-audio', '--cd-timing', 'cpu', '--trace-state']
    save = ['--frames', '87284', '--press-file', 'config/pc_play_attack.press', '--save-at', 'pass:87281', '0', '--save-card', name]
    cont = ['--frames', '6000', '--press-file', 'config/pc_play_attack_card.press', '--card1', 'build/pc/cards/' + name]
    prefix = f'cd /d {wdir} && set SDL_VIDEO_DRIVER=dummy&& set SDL_AUDIO_DRIVER=dummy&& bin\\pc_game.exe '
    run(prefix + shlex.join(common + ['--chd', 'disks/MEGAMAN_LEGENDS.chd'] + save).replace("'", '"'), 'win-save.log')
    def fetch_card(suffix):
        p = out / ('windows-' + suffix + '.mcd')
        if not rr.fetch(dest, remote + '/build/pc/cards/' + name, p):
            raise RuntimeError('card fetch failed')
        return p.read_bytes()
    win = fetch_card('save')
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
    run(prefix + shlex.join(common + ['--chd', 'disks/MEGAMAN_LEGENDS.chd'] + cont).replace("'", '"'), 'win-continue.log')
    linux(cont, 'linux-continue.log')
    if fetch_card('continued') != win or local_card.read_bytes() != lin:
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
    raise SystemExit(main())
