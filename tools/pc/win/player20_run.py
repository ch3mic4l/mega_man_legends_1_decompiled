#!/usr/bin/env python3
"""The 2.0 player start on the Windows PC: memory cards beside a synthetic 1.0 card, and paths outside ASCII (m7-win20a).

  .venv/bin/python tools/pc/win/player20_run.py --dir 'C:\\MML1\\mml-<task>' [--exe pc_game.exe] [--rerun]

One native Windows MJS step (player20.ps1) that starts the game headless with synthetic cards in a folder of its own. Build with
`make win WIN_DIR=...` first. Exit 0 pass, 1 a failed check, 2 a setup error.
"""
import argparse
import sys
from pathlib import Path

import run_remote as rr

sys.path.append(str(rr.ROOT / 'tools/pc'))
import mcd_ref  # noqa: E402

HERE = Path(__file__).resolve().parent
SAVE = 'BASLUS-00603-DASH00'
PASSES = 2700           # the saved play counter: 90 s at 30 passes per second


def card(passes):
    """A formatted card with one synthetic save (a byte pattern, no game data) in block 1."""
    c = mcd_ref.Card()
    c.fresh()
    code, first = c.create(SAVE, 1)
    assert (code, first) == ('OK', 1)
    data = bytearray((i * 7 + 3) & 0xFF for i in range(0x1F00))
    data[0x180:0x184] = passes.to_bytes(4, 'little')
    assert c.write(first, 0, bytes(data)) == 'OK'
    return bytes(c.img)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dir', required=True)
    ap.add_argument('--exe', type=Path, default=rr.BUILD / 'pc_game.exe')
    ap.add_argument('--rerun', action='store_true', help='submit a fresh Windows job')
    args = ap.parse_args(argv)
    cards = rr.ROOT / 'build/win/player20'
    try:
        wdir = rr.target(args)
        cards.mkdir(parents=True, exist_ok=True)
        inputs = {'bin/pc_game.exe': args.exe, f'disks/{rr.DISC.name}': rr.DISC, 'bin/player20.ps1': HERE / 'player20.ps1'}
        for name, passes in (('legacy.mcd', PASSES), ('other.mcd', PASSES * 2)):
            path, data = cards / name, card(passes)
            if not path.is_file() or path.read_bytes() != data:       # the job key holds the file times: rewrite only a change
                path.write_bytes(data)
            inputs[f'cards/{name}'] = path
        rc, log = rr.win.step('player20', wdir, [*rr.DUMMY, r'powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File bin\player20.ps1'],
                              home_only=True, rerun=args.rerun, inputs=inputs, memory='2G', limit='15m')
    except (OSError, ValueError, rr.win.SetupError) as exc:
        print(f'player20_run: {exc}', file=sys.stderr)
        return 2
    print('\n'.join(log))
    return int(bool(rc) or not any(line.startswith('player20: PASS') for line in log))


if __name__ == '__main__':
    sys.exit(main())
