#!/usr/bin/env python3
"""The 2.0 player start on the Windows PC: settings and memory cards beside 1.0 ones, and paths outside ASCII (m7-win20a, m7-testbuild20a,
m7-oldpaths20a).

  .venv/bin/python tools/pc/win/player20_run.py --dir 'C:\\MML1\\mml-<task>' [--exe pc_game.exe] [--old 1.0.1.zip] [--no-disc] [--rerun]
  .venv/bin/python tools/pc/win/player20_run.py --dir 'C:\\MML1\\mml-<task>' --package NEW.zip --from 1.0.x.zip OLDER-2.0.zip
      --linux NEW.tar.gz [--cue MML.cue] [--case NAME]... [--route-frames N] [--fault NAME]... [--rerun]

One native Windows MJS step (player20.ps1) that starts the game headless with synthetic cards in a folder of its own. Build with
`make win WIN_DIR=...` first. --old: the 1.0.1 Windows release archive; its program then runs in one folder with the new one.
--no-disc: only the part that needs no disc image: how the paths in 1.0.1 settings are read, with made-up files (every start ends at the
missing disc, before a card is made).

--package (m7-winpack20a, package20.py): the published archives as a player has them, unpacked by Windows itself, each case in a folder and
profile of its own: the upgrades from the two --from archives, names and places of folders, two copies at once, and two recorded
routes (the longest, and the farthest) against the Linux program of the same set (--linux; its own MJS job, started beside the Windows one). Default: every case, in one
Windows job. --cue: the disc's second format too (the .bin lies beside it). --fault: plant it; exit 0 then means that exactly its checks
turned red.
Exit 0 pass, 1 a failed check, 2 a setup error.
"""
import argparse
import json
import re
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

import package20
import run_remote as rr

sys.path.append(str(rr.ROOT / 'tools/pc'))
import mcd_ref  # noqa: E402
import version20  # noqa: E402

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


RUNS = Path('/mjs/runs/mml-package20')
PS = r'powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File bin\package20.ps1 -Plan plan\plan.json -Out build\package20.zip'


def linux_job(plan_file, archive, out, rerun, screen=False):
    """Start the Linux side of the plan in a job of its own at HEAD; a function that waits for it and leaves its result archive in OUT.
    SCREEN: with a hidden screen, which only the image of the --gpu jobs has."""
    rev = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=rr.ROOT, text=True).strip()
    digest = package20.file_sha(plan_file)[:16] + package20.file_sha(archive)[:16]
    label = 'new' if screen else 'linux'
    key = f'mml-package20-{label}-{rev[:12]}-{digest}' + (f'-{time.time_ns()}' if rerun else '')
    shared = RUNS / key                 # a job of the game-data route takes no --input: its files lie in a folder that its command names
    shared.mkdir(parents=True, exist_ok=True)
    for source, name in ((plan_file, 'plan.json'), (archive, archive.name)):
        if not (shared / name).exists():
            shutil.copyfile(source, shared / (name + '.part'))
            (shared / (name + '.part')).rename(shared / name)
    command = (f'python3 tools/pc/win/package20.py linux {shared}/plan.json --zips {shared} --disc disks/us/MEGAMAN_LEGENDS.chd '
               f'--out {shared}/linux.zip')
    done = subprocess.run([sys.executable, str(rr.ROOT / 'tools/mjs/run.py'), rev, *(['--gpu'] if screen else ['--game-data']), '-d', '-c', '2', '-m', '4G', '-t', '15m' if screen else '2h', '-n',
                           f'mml-package20-{label}', '--key', key, '--', 'bash', '-ec', command], cwd=rr.ROOT, capture_output=True, text=True)
    job = (done.stdout.split() or [''])[-1]
    if done.returncode or not re.fullmatch(r'\d{6}-\d{6}-[0-9a-f]{6}', job):
        raise package20.SetupError(f'the Linux job was not submitted: {(done.stderr or done.stdout).strip()[-500:]}')
    print(f'MJS ID: {job} (package20 {label})', flush=True)

    def collect():
        subprocess.run([sys.executable, str(rr.win.WAKE), job], stdout=subprocess.DEVNULL)
        state = json.loads(subprocess.check_output(['mjs', 'status', job, '--json'], text=True))['state']
        if state != 'done':
            raise package20.SetupError(f'the Linux job {job} is {state}')
        shutil.copyfile(shared / 'linux.zip', out)
        for name in ('plan.json', archive.name):        # the result stays: a second call finds the finished job by its key
            (shared / name).unlink(missing_ok=True)
    return collect


def packages(args, wdir):
    """--package: plan, both sides, verdict."""
    cases = [c for c in package20.CASES if c in (args.case or package20.CASES)]
    versions = {'new': args.package}
    if len(args.older) != 2 and {'up10', 'up20', 'two'} & set(cases):
        raise package20.SetupError('--from takes the 1.0 archive and the older 2.0 archive, in that order')
    versions.update(zip(('old10', 'old20'), args.older))
    routes = [c for c in cases if c in ('route', 'far')]
    if (routes or 'new' in cases) and not args.linux:
        raise package20.SetupError('the routes and the case new need --linux, the Linux archive of the same set')
    folder = rr.ROOT / 'build/win/package20' / args.package.stem / ('-'.join(args.fault) or 'full')       # two packages may be checked at once
    folder.mkdir(parents=True, exist_ok=True)
    linux = {}          # {'linux' | 'new': (the plan, what waits for its job)}: the routes, and the first starts on a hidden screen
    for name, part in (('linux', routes), ('new', [c for c in cases if c == 'new'])):
        if part:
            text = package20.plan({'new': (args.linux, package20.program(args.linux))}, False, part, route_frames=args.route_frames,
                                  faults=[f for f in args.fault if f.startswith('new-')] if name == 'new' else ())
            (folder / name).mkdir(exist_ok=True)
            package20.write_changed(folder / name / 'plan.json', text)
            linux[name] = text, linux_job(folder / name / 'plan.json', args.linux, folder / f'{name}.zip', args.rerun, screen=name == 'new')
    text = package20.plan({k: (v, package20.program(v)) for k, v in versions.items()}, True, cases, cue=bool(args.cue), route_frames=args.route_frames, faults=args.fault,
                          work=len(wdir))
    package20.write_changed(folder / 'plan.json', text)
    inputs = {'bin/package20.ps1': HERE / 'package20.ps1', 'plan/plan.json': folder / 'plan.json', f'disks/{package20.DISC}': rr.DISC}
    inputs.update({f'zip/{v.name}': v for v in versions.values()})
    if args.cue:
        inputs.update({'disks/MML.cue': args.cue, 'disks/MML.bin': args.cue.with_suffix('.bin')})
    rc, log = rr.win.step('package20', wdir, [PS], home_only=True, rerun=args.rerun, inputs=inputs, outputs={'build/package20.zip': folder / 'windows.zip'},
                          memory='4G', limit='3h')
    print('\n'.join(log))
    if rc:
        raise package20.SetupError('the Windows side did not finish its plan')
    side = dict.fromkeys(('linux', 'new'))
    for name, (its, collect) in linux.items():
        collect()
        side[name] = package20.Result(folder / f'{name}.zip', its)
    rows = package20.judge(cases, package20.Result(folder / 'windows.zip', text), side['linux'], cue=bool(args.cue), route_frames=args.route_frames, new=side['new'])
    return package20.verdict(rows, args.fault)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dir', required=True)
    ap.add_argument('--exe', type=Path, default=rr.BUILD / 'pc_game.exe')
    ap.add_argument('--old', type=Path, help='the 1.0.1 Windows release archive')
    ap.add_argument('--no-disc', action='store_true', help='only the checks that need no disc image')
    ap.add_argument('--rerun', action='store_true', help='submit a fresh Windows job')
    ap.add_argument('--package', type=Path, help='the new Windows release archive: check the published packages')
    ap.add_argument('--from', dest='older', type=Path, nargs='+', default=[], help='with --package: the 1.0 and the older 2.0 Windows archives')
    ap.add_argument('--linux', type=Path, help='with --package: the Linux archive of the same set')
    ap.add_argument('--cue', type=Path, help='with --package: the disc as .cue with its .bin')
    ap.add_argument('--case', action='append', choices=package20.CASES, help='with --package: only this case')
    ap.add_argument('--route-frames', type=int, default=package20.ROUTE, help='with --package: stop the two routes here (a planted fault shows early)')
    ap.add_argument('--fault', action='append', default=[], choices=sorted(package20.FAULTS), help='with --package: plant this fault')
    args = ap.parse_args(argv)
    if not args.package and (args.older or args.linux or args.cue or args.case or args.fault or args.route_frames != package20.ROUTE):
        ap.error('--from, --linux, --cue, --case, --route-frames and --fault belong to --package')
    if args.package:
        if args.old or args.no_disc:
            ap.error('--package has its own older archives (--from) and needs the disc')
        try:
            return packages(args, rr.target(args))
        except (OSError, ValueError, KeyError, subprocess.SubprocessError, zipfile.BadZipFile, package20.SetupError, rr.win.SetupError) as exc:
            print(f'player20_run: {exc}', file=sys.stderr)
            return 2
    if args.no_disc and args.old:
        ap.error('--old needs the disc image')
    cards = rr.ROOT / 'build/win/player20'
    try:
        wdir = rr.target(args)
        cards.mkdir(parents=True, exist_ok=True)
        inputs = {'bin/pc_game.exe': args.exe, 'bin/player20.ps1': HERE / 'player20.ps1'}
        if not args.no_disc:
            inputs[f'disks/{rr.DISC.name}'] = rr.DISC
        for name, passes in (('legacy.mcd', PASSES), ('other.mcd', PASSES * 2)):
            path, data = cards / name, card(passes)
            if not path.is_file() or path.read_bytes() != data:       # the job key holds the file times: rewrite only a change
                path.write_bytes(data)
            inputs[f'cards/{name}'] = path
        old = ' -NoDisc' if args.no_disc else ''
        if args.old:
            with zipfile.ZipFile(args.old) as z:
                name, = [n for n in z.namelist() if n.endswith('/Mega Man Legends.exe')]
                path, data = cards / 'old10.exe', z.read(name)
            if not path.is_file() or path.read_bytes() != data:
                path.write_bytes(data)
            inputs['bin/old10.exe'] = path
            old = r' -Old10 bin\old10.exe'
        version = version20.load()[0]
        identity = f'set MML_EXPECTED_BUILD={version20.prefix(version)} {version}'
        rc, log = rr.win.step('player20', wdir, [*rr.DUMMY, identity, r'powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File bin\player20.ps1' + old],
                              home_only=not args.no_disc, rerun=args.rerun, inputs=inputs, memory='2G', limit='15m')
    except (OSError, ValueError, zipfile.BadZipFile, rr.win.SetupError) as exc:
        print(f'player20_run: {exc}', file=sys.stderr)
        return 2
    print('\n'.join(log))
    return int(bool(rc) or not any(line.startswith('player20: PASS') for line in log))


if __name__ == '__main__':
    sys.exit(main())
