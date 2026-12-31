#!/usr/bin/env python3
"""Build Windows programs and run native tests and parity checks through MJS."""
import argparse
import os
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

import mjs_win as win
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import original

ROOT = win.ROOT
BUILD = ROOT / 'build/win'
DISC = ROOT / 'disks/us/MEGAMAN_LEGENDS.chd'
LOCAL_CONFIG = ROOT / 'config/local/win.local.yaml'
DEFAULT_DIR = r'C:\MML1\mml'
TESTS = ['pc_selftest', 'pc_threadtest', 'pc_gtetest', 'pc_datatest', 'pc_sputest', 'pc_backtracetest',
         'pc_gputest', 'pc_gpusoft', 'pc_cdtest', 'pc_xatest', 'pc_padtest', 'pc_libgtetest', 'pc_sndtest',
         'pc_padinput', 'pc_videotest', 'pc_xaplay', 'pc_winpathstest', 'pc_cardtest']
DUMMY = ['set SDL_VIDEO_DRIVER=dummy', 'set SDL_AUDIO_DRIVER=dummy']


def target(args):
    name = args.dir
    if not name and LOCAL_CONFIG.exists():
        m = re.search(r'^\s*dir\s*:\s*(\S+)\s*$', LOCAL_CONFIG.read_text(), re.M)
        name = m.group(1).strip('"\'') if m else None
    return win.folder(name or DEFAULT_DIR)


def run_tests(wdir, rerun=False):
    commands = [r'if not exist build\pc mkdir build\pc', r'if not exist build\pc exit /b 2',
                f'set MML_TMPDIR={wdir}\\build', 'set SDL_VIDEO_DRIVER=', 'set SDL_AUDIO_DRIVER=', 'set failed=0']
    for name in TESTS:
        invocation = fr'bin\{name}.exe'
        if name == 'pc_xaplay':
            invocation = fr'for /f "usebackq delims=" %%A in ("build\pc\xatest-work\play.args") do @{invocation} --dummy %%A'
        commands += [invocation, 'if errorlevel 1 set failed=1']
    commands.append('exit /b %failed%')
    rc, lines = win.step('tests', wdir, commands, rerun=rerun, inputs={f'bin/{n}.exe': BUILD / (n + '.exe') for n in TESTS})
    for line in lines:
        print(line)
    tags = ['pc-winpaths' if n == 'pc_winpathstest' else n.replace('_', '-') for n in TESTS]
    return rc or int(any(not any(line.startswith(tag + ': PASS') for line in lines) for tag in tags))


# --app: a console's conditions (docs/pc-windows.md, "An app's own folder"). Each row is one start of pc_cardtest.exe through
# pc_applaunch.exe: the launcher's options, the arguments, the exit code and the lines it must print (the beginning of each).
# Exit 77: the program ends itself in the middle of a card write; 126: the launcher ends it from outside, after a completed save.
APP_REL = r'Users\UserMgr1\AppData\Local\Packages\65352fd1-a045-48d3-b8bd-562b08a2fd09_40k8s2x10tb0g\LocalState'
APP_HOST_CHECKS = 196  # how many checks of the card's files the suite makes in an app; a suite that makes fewer left some out


def app_steps():
    def start(mode, code=0, says=None, options=''):
        return options, f'--app-start {mode} Q:\\{APP_REL}', code, (f'app-start: {mode}: ok',) if says is None else says
    steps = [('--children', f'--app-suite Q:\\{APP_REL}', 0, ('pc-cardtest: PASS', 'win-cardhost: ')),
             start('write'), start('read'), start('two-names'), start('in-use')]
    for n in range(4):
        steps += [start(f'cut{n}', 77, ('pc-applaunch: exit code 77 ',)), start('read')]
    steps += [start('cut4', 77, ('pc-applaunch: exit code 77 ',)), start('empty')]
    for ms in (700, 1300, 2100, 3700):
        steps += [start('settings-loop', 126, ('app-start: settings-loop: ok', 'pc-applaunch: ended from outside after a completed save'),
                        f'--kill {ms}'), start('settings-check')]
    return steps


def app_commands(wdir):
    launch = r'bin\pc_applaunch.exe'
    commands = ['if exist app rmdir /s /q app', 'if exist app exit /b 2', f'mkdir app\\{APP_REL}',
                f'icacls app\\{APP_REL} /grant *S-1-15-2-1:(OI)(CI)M /q', 'if errorlevel 1 exit /b 2',
                'icacls bin /grant *S-1-15-2-1:(OI)(CI)RX /q', 'if errorlevel 1 exit /b 2',
                f'set MML_APP_REAL={wdir}\\app\\{APP_REL}', 'set failed=0']
    for i, (options, args, code, _) in enumerate(app_steps()):
        if 'in-use' in args:  # another start holds the card meanwhile; its own exit code goes into a file, whole or not at all
            commands += [f'start /b "" cmd /d /v:on /c "{launch} bin\\pc_cardtest.exe app {args.replace("in-use", "hold")}'
                         r' & echo !errorlevel!>app\hold.new& ren app\hold.new hold.txt"', 'ping -n 5 127.0.0.1 >nul']
        commands += [f'echo app-step {i}', ' '.join(f'{launch} {options} bin\\pc_cardtest.exe app {args}'.split()),
                     'set "code=%errorlevel%"', f'echo app-exit {i} %code%', f'if not "%code%"=="{code}" set failed=1']
        if 'in-use' in args:  # the holder has to end by itself, and well
            commands += [r'for /l %%i in (1,1,60) do if not exist app\hold.txt ping -n 2 127.0.0.1 >nul', 'set hold=missing',
                         r'if exist app\hold.txt set /p hold=<app\hold.txt', 'echo app-exit hold %hold%', 'if not "%hold%"=="0" set failed=1']
    return commands + ['echo app-steps done', 'exit /b %failed%']


def app_verdict(rc, lines):
    """The steps of --app that did not say what they must, from the job's own lines; an absent step, line or exit code is one of them."""
    steps = app_steps()
    lines = [line.rstrip() for line in lines]
    parts, order, dup, now, before = {}, [], [], None, []
    for line in lines:
        m = re.fullmatch(r'app-step (\d+)', line)
        if m:
            now = int(m.group(1))
            order.append(now)
            if now in parts:
                dup.append(now)
            else:
                parts[now] = []
        else:
            (before if now is None else parts[now]).append(line)
    bad = []
    if dup:
        bad.append(f'duplicate step(s) {", ".join(str(n) for n in sorted(set(dup)))}')
    if order != list(range(len(steps))):
        bad.append('step order')
    for i, (_, args, code, says) in enumerate(steps):
        part = parts.get(i, [])
        good = [s for s in part if s.startswith('app-exit ') and s.split()[1] != 'hold'] == [f'app-exit {i} {code}']
        good = good and not any('FAIL' in s for s in part) and all(any(s.startswith(want) for s in part) for want in says)
        if '--app-suite' in args:
            counts = [re.match(r'win-cardhost: (\d+) checks, (\d+) failures', s) for s in part]
            counts = [(int(m[1]), int(m[2])) for m in counts if m]
            good = good and len(counts) == 1 and counts[0][0] >= APP_HOST_CHECKS and counts[0][1] == 0
        if not good:
            bad.append(f'step {i} ({args.split()[1] if "--app-start" in args else "the suite"})')
    # the holder: its card is open before the other start, and it ends well after that
    user = next(i for i, step in enumerate(steps) if 'in-use' in step[1])
    earlier = before + [s for i in range(user) for s in parts.get(i, [])]
    if sum(s.startswith('app-start: hold: ok') for s in earlier) != 1 or [s for s in lines if s.startswith('app-exit hold')] != ['app-exit hold 0'] \
            or 'app-exit hold 0' not in parts.get(user, []):
        bad.append('the held card')
    if 'app-steps done' not in lines:
        bad.append('the end')
    for what in bad:
        print(f'run_remote: app: {what} is wrong or missing')
    print(f'run_remote: app: {"FAIL" if rc or bad else "PASS"} ({len(steps)} starts)')
    return int(bool(rc or bad))


def run_app(wdir, rerun=False):
    rc, lines = win.step('app', wdir, app_commands(wdir), rerun=rerun,
                         inputs={f'bin/{n}.exe': BUILD / (n + '.exe') for n in ('pc_applaunch', 'pc_cardtest')})
    for line in lines:
        print(line)
    return app_verdict(rc, lines)


# --paths starts the program without HOME, as a player does. Windows then takes the person's folders from these, so the step brings its own:
# without them the program works in the real player folder of whoever is signed in (m7-fin20win: it left a config-2.0.ini there).
PERSON = r'person\AppData\Roaming'


def player_home(wdir, variant):
    """The commands that give a start its own player folder, and the settings file the program has to name there."""
    if variant != 'portable':
        return [f'set HOME={wdir}/home'], f'{wdir}/home/.config/mml-pc/config-2.0.ini'
    return ['set HOME=', f'set USERPROFILE={wdir}\\person', f'set APPDATA={wdir}\\{PERSON}', f'set LOCALAPPDATA={wdir}\\person\\AppData\\Local',
            f'if not exist {PERSON} mkdir {PERSON}', f'if not exist {PERSON} exit /b 2'], f'{wdir}/{PERSON}/mml-pc/config-2.0.ini'


def at_home(log, config):
    """The program said once which settings file it uses, and it is CONFIG."""
    said = [line.split(': ', 2)[2].strip() for line in log if line.startswith('pc_game: player config: ')]
    good = [x.replace('\\', '/').lower() for x in said] == [config.replace('\\', '/').lower()]
    if not good:
        print(f'run_remote: the player folder is not the step\'s own: {said or "the program named none"}, not {config}')
    return good


def parity(wdir, mode, frames, dump, rerun=False):
    opts = original.checked(['--play', *original.options(renderer='original'), '--headless', '--no-card1', '--no-card2', '--no-audio', '--frames', str(frames)])
    with tempfile.TemporaryDirectory(dir=ROOT / 'build') as tmp:
        tmp = Path(tmp)
        linux_hash, linux_frame = tmp / 'linux.hash', tmp / 'linux.frame'
        linux = [str(ROOT / 'build/pc/pc_game'), *opts, '--chd', str(DISC), '--ramhash', str(linux_hash)]
        if mode == 'release':
            linux += ['--dump-frame', str(dump), str(linux_frame)]
        if subprocess.run(linux, cwd=ROOT, env=dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy'),
                          stdin=subprocess.DEVNULL, timeout=1800).returncode or not linux_hash.is_file():
            return 1
        for variant in (['portable', 'explicit'] if mode == 'paths' else [mode]):
            location = {'release': 'release', 'portable': 'portable'}.get(variant, 'bin')
            data = {'release': 'release/disks/us', 'portable': 'portable/disks/us',
                    'explicit': 'portable/disks/us'}.get(variant, 'disks')
            exe = BUILD / ('release/pc_game.exe' if variant == 'release' else 'pc_game.exe')
            inputs = {f'{location}/pc_game.exe': exe, f'{data}/{DISC.name}': DISC}
            home, config = player_home(wdir, variant)
            lines = [*DUMMY, 'set XDG_CONFIG_HOME=', 'set XDG_DATA_HOME=', *home]
            if mode == 'paths':
                inputs['bin/pc_winpathstest.exe'] = BUILD / 'pc_winpathstest.exe'
                lines += [r'if not exist portable\build mkdir portable\build', r'bin\pc_winpathstest.exe', 'if errorlevel 1 exit /b 1']
            args = list(opts)
            if variant == 'game':
                args += ['--data-root', wdir, '--chd', f'{data}/{DISC.name}']
            if variant == 'explicit':
                args += ['--data-root', wdir + r'\portable']
            root = 'portable/' if mode == 'paths' else ('release/' if mode == 'release' else '')
            hashname = f'build/{variant}.hash'
            outputs = {root + hashname: tmp / 'windows.hash'}
            args += ['--ramhash', hashname]
            if variant == 'release':
                lines += [r'if not exist release\build mkdir release\build']
                args += ['--dump-frame', str(dump), 'build/release.frame']
                outputs['release/build/release.frame'] = tmp / 'windows.frame'
            lines.append(fr'{location}\pc_game.exe ' + ' '.join(args))
            rc, log = win.step(variant, wdir, lines, home_only=True, rerun=rerun, inputs=inputs, outputs=outputs, memory='2G', limit='30m')
            if rc or (mode == 'paths' and not any(s.startswith('pc-winpaths: PASS') for s in log)):
                return 1
            if not at_home(log, config):
                return 1
            for local in outputs.values():
                reference = linux_hash if local.suffix == '.hash' else linux_frame
                same = reference.is_file() and reference.stat().st_size and reference.read_bytes() == local.read_bytes()
                print(f'run_remote: {variant} {local.suffix[1:]} vs Linux: {"IDENTICAL" if same else "DIFFER"} (--frames {frames})')
                if not same:
                    return 1
    return 0


# the program's name in the release zip (tools/pc/dist.py RELEASE_EXE, m7-rel10name1)
RELEASE_EXE = 'Mega Man Legends.exe'
ZIP_NAME = re.compile(r'mml-pc-[0-9A-Za-z._-]+-windows-x86_64\.zip')


def zip_proof(wdir, archive, linux, frames, rerun=False):
    """The Windows release proof (docs/release-audit-1.0.md "Release procedure" step 5b; m7-relproc1 F4): one native Windows MJS
    step that unpacks the release zip with Expand-Archive as a player would, puts the disc beside its program (`Mega Man Legends.exe`,
    m7-rel10name1), runs the README's
    headless command (`frames 2 reached`) and a FRAMES-pass --ramhash from the unpacked folder; the hash must equal the one the Linux
    pc_game LINUX (the unpacked release archive's, or the developer build) writes for the same options."""
    archive = Path(archive)
    if not ZIP_NAME.fullmatch(archive.name) or not archive.is_file():
        raise ValueError(f'{archive}: not a release zip (mml-pc-<version>-windows-x86_64.zip)')
    top = archive.name[:-len('.zip')]
    exe = RELEASE_EXE
    with zipfile.ZipFile(archive) as z:
        if f'{top}/{exe}' not in z.namelist():
            raise ValueError(f'{archive}: no {top}/{exe}')
    linux = Path(linux).resolve()
    # the root whose build/ the Linux program confines --ramhash to: the checkout for the developer pc_game, else its own folder
    root = ROOT if linux == (ROOT / 'build/pc/pc_game').resolve() else linux.parent
    opts = original.checked(['--play', *original.options(renderer='original'), '--headless', '--no-card1', '--no-card2', '--no-audio', '--frames', str(frames)])
    (root / 'build').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root / 'build') as tmp:
        tmp = Path(tmp)
        linux_hash = tmp / 'linux.hash'
        cmd = [str(linux), *opts, '--chd', str(DISC), '--ramhash', str(linux_hash)]
        if subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy'),
                          stdin=subprocess.DEVNULL, timeout=1800).returncode or not linux_hash.is_file():
            print(f'run_remote: zip: the Linux reference {linux} failed')
            return 1
        unpacked = 'zipproof\\' + top
        lines = [*DUMMY, 'set XDG_CONFIG_HOME=', 'set XDG_DATA_HOME=', f'set HOME={wdir}/home-zip',
                 'if exist zipproof rmdir /s /q zipproof', 'if exist zipproof exit /b 2',
                 'powershell -NoProfile -NonInteractive -Command "Expand-Archive -LiteralPath '
                 f"'zip\\{archive.name}' -DestinationPath 'zipproof'\"", 'if errorlevel 1 exit /b 1',
                 fr'if not exist "{unpacked}\{exe}" exit /b 1',
                 fr'mkdir {unpacked}\disks\us', fr'mkdir {unpacked}\build',
                 fr'copy /b /y disc\{DISC.name} {unpacked}\disks\us\{DISC.name} >nul || exit /b 2',
                 fr'cd /d {unpacked}',
                 fr'".\{exe}" --play --headless --frames 2 --card1-scratch', 'if errorlevel 1 exit /b 1',
                 fr'".\{exe}" ' + ' '.join(opts) + ' --ramhash build/zip.hash', 'if errorlevel 1 exit /b 1',
                 f'cd /d "{wdir}"']
        outputs = {f'zipproof/{top}/build/zip.hash': tmp / 'windows.hash'}
        rc, log = win.step('zip', wdir, lines, home_only=True, rerun=rerun, inputs={f'zip/{archive.name}': archive, f'disc/{DISC.name}': DISC},
                           outputs=outputs, memory='2G', limit='30m')
        if rc:
            return 1
        readme = 'pc_game: frames 2 reached' in log
        print(f'run_remote: zip README headless command: {"frames 2 reached" if readme else "no frames 2 reached line"}')
        same = linux_hash.read_bytes() == (tmp / 'windows.hash').read_bytes() and linux_hash.stat().st_size > 0
        print(f'run_remote: zip hash vs Linux: {"IDENTICAL" if same else "DIFFER"} (--frames {frames})')
        return 0 if readme and same else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    build = ap.add_mutually_exclusive_group()
    build.add_argument('--no-build', action='store_true')
    build.add_argument('--farm', action='store_true', help='retired build option')
    ap.add_argument('--app', action='store_true', help="the memory card suite, settings and cards as an app on a console has them "
                    "(app container, closed folders above, a drive of its own); nothing is installed")
    for mode in ('tests', 'game', 'paths', 'release'):
        ap.add_argument('--' + mode, action='store_true')
    ap.add_argument('--frames', type=int, help='passes of the RAM-hash comparisons (default 3000; 300 with --zip)')
    ap.add_argument('--zip', type=Path, help='the release proof of a Windows release zip (docs/release-audit-1.0.md step 5b): '
                    'Expand-Archive, the README headless command and a RAM hash compared with --linux; builds nothing')
    ap.add_argument('--linux', type=Path, help='with --zip: the Linux pc_game to compare with (the unpacked release archive\'s; '
                    'default build/pc/pc_game)')
    ap.add_argument('--dump', type=int, default=300)
    ap.add_argument('--dir')
    ap.add_argument('--rerun', action='store_true', help='submit fresh Windows jobs')
    args = ap.parse_args(argv)
    if args.farm:
        ap.error('farm builds are retired; build with MinGW and use --no-build')
    try:
        wdir = target(args)
        if args.zip:
            if args.app or args.tests or args.game or args.paths or args.release:
                ap.error('--zip runs alone')
            failed = zip_proof(wdir, args.zip, args.linux or ROOT / 'build/pc/pc_game', args.frames or 300, args.rerun)
            print('run_remote: ' + ('failed' if failed else 'all passed'))
            return int(bool(failed))
        if args.linux:
            ap.error('--linux needs --zip')
        if not args.no_build:
            subprocess.run(['nice', 'ninja', '-f', str(BUILD / 'build.ninja'), '-j16'], cwd=ROOT, check=True)
        modes = [mode for mode in ('game', 'paths', 'release') if getattr(args, mode)]
        failed = run_tests(wdir, args.rerun) if args.tests or not (modes or args.app) else 0
        if args.app:
            failed |= run_app(wdir, args.rerun)
        for mode in modes:
            failed |= parity(wdir, mode, args.frames or 3000, args.dump, args.rerun)
        print('run_remote: ' + ('failed' if failed else 'all passed'))
        return int(bool(failed))
    except (OSError, ValueError, win.SetupError, subprocess.SubprocessError) as exc:
        print(f'run_remote: {exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
