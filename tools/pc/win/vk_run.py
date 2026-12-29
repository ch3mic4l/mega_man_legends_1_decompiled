#!/usr/bin/env python3
"""The Vulkan presenter on the Windows PC (m7-winvk20a; docs/pc-windows.md, "The Vulkan presenter").

  .venv/bin/python tools/pc/win/vk_run.py --dir 'C:\\MML1\\mml-<task>' --failures [--build DIR] [--rerun]
  .venv/bin/python tools/pc/win/vk_run.py --dir 'C:\\MML1\\mml-<task>' --window [--seconds 5] [--build DIR] [--rerun]

Build first: `make pc-vk-sdk`, then `MML_VK=1 make win WIN_DIR=...` and, for --failures, `ninja -f build/win/build.ninja vktest`.
--failures: every failure of the Vulkan start (tests/vk_failures.txt) with a stand-in loader, no screen needed (vk_failures.ps1).
--window: the game on the PC's own screen, once without and once with the presenter (vk_run.ps1): it opens windows on the logged-on desktop
for about ten minutes. Its pictures and logs land in build/win/vkrun/ (game pictures: never committed or published).
--build: a folder with a build job's programs instead of build/win. Exit 0 pass, 1 a failed check, 2 a setup error.
"""
import argparse
import re
import shutil
import sys
import zipfile
from pathlib import Path

import run_remote as rr
import original

HERE = Path(__file__).resolve().parent
OUT = rr.ROOT / 'build/win/vkrun'
# The title leaves for the demo 543 passes (18 s) after vk_run.ps1 sees it, and its two pictures and two F11 come before that
MAX_SECONDS = 5
POWERSHELL = r'powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File '
# a program built without MML_VK=1 would "pass" the failure runs' fallback and waste the window run
VK_MARK = b'no usable Vulkan device (%u found'


def with_vulkan(path):
    if not path.is_file():
        raise ValueError(f'{path} is missing (build with MML_VK=1 make win)')
    if VK_MARK not in path.read_bytes():
        raise ValueError(f'{path} is built without Vulkan (MML_VK=1 make win)')
    return path


def passed(log, tag):
    """Exactly one verdict line, the last one the script prints, and it says PASS."""
    verdicts = [line for line in log if re.match(rf'{tag}: (PASS|FAIL) \(', line)]
    return len(verdicts) == 1 and verdicts[0].startswith(f'{tag}: PASS (') and not any(re.match(rf'{tag}: .*: FAIL', line) for line in log)


def failures(wdir, build, rerun):
    inputs = {'bin/pc_vkpresenttest.exe': with_vulkan(build / 'pc_vkpresenttest.exe'), 'bin/vk_failures.ps1': HERE / 'vk_failures.ps1',
              'vk/vk_failures.txt': rr.ROOT / 'tests/vk_failures.txt'}
    inputs.update({f'vk/{name}.dll': build / f'vktest/{name}.dll' for name in ('fakevk', 'fakevk_noentry')})
    rc, log = rr.win.step('vkfail', wdir, [POWERSHELL + r'bin\vk_failures.ps1'], inputs=inputs, limit='45m', rerun=rerun)
    print('\n'.join(log))
    return int(bool(rc) or not passed(log, 'vkfail'))


def window(wdir, build, seconds, rerun):
    inputs = {'bin/pc_game.exe': with_vulkan(build / 'pc_game.exe'), 'bin/vk_run.ps1': HERE / 'vk_run.ps1', f'disks/{rr.DISC.name}': rr.DISC}
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    # 1.0's options: the script presses START through the opening scenes; after openskip20a the first opening (00/01) skips on one Start,
    # while later scenes still show Skip cutscenes' prompt when it is on.
    # Both of the script's runs DRAW with the original renderer (it names none; MML_VK_PRESENT only shows the picture through Vulkan),
    # so Fix flicker is that renderer's, off, as before m7-padcross20a (which named On here by mistake).
    # The step's files come back only from a job that ended with 0, and the pictures matter most when a check failed: the script's own
    # exit code goes into the log, and the verdict is read from its last line.
    lines = [POWERSHELL + rf'bin\vk_run.ps1 -Seconds {seconds} -Options "{" ".join(original.checked(original.options(renderer="original")))}"', 'echo vkrun-exit: %errorlevel%', 'ver >nul']
    rc, log = rr.win.step('vkrun', wdir, lines, home_only=True, desktop=True, inputs=inputs, outputs={'build/vkrun.zip': OUT / 'vkrun.zip'},
                          memory='2G', limit='30m', rerun=rerun)
    print('\n'.join(log))
    if rc:
        return 1
    with zipfile.ZipFile(OUT / 'vkrun.zip') as z:
        z.extractall(OUT)
    (OUT / 'vkrun.zip').unlink()
    print(f'vk_run: pictures and logs in {OUT}')
    return int(not passed(log, 'vkrun') or 'vkrun-exit: 0' not in log)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dir', required=True)
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument('--failures', action='store_true')
    mode.add_argument('--window', action='store_true')
    ap.add_argument('--seconds', type=int, default=5, help='how long each picture stands (default 5, 1 to 5: the title itself stands only 18 s)')
    ap.add_argument('--build', type=Path, help='folder of the built programs (default build/win)')
    ap.add_argument('--rerun', action='store_true', help='submit a fresh Windows job')
    args = ap.parse_args(argv)
    if not 1 <= args.seconds <= MAX_SECONDS:
        ap.error(f'--seconds must be 1 to {MAX_SECONDS}')
    try:
        wdir = rr.target(args)
        build = args.build or rr.BUILD
        failed = failures(wdir, build, args.rerun) if args.failures else window(wdir, build, args.seconds, args.rerun)
    except (OSError, ValueError, zipfile.BadZipFile, rr.win.SetupError) as exc:
        print(f'vk_run: {exc}', file=sys.stderr)
        return 2
    print('vk_run: ' + ('failed' if failed else 'all passed'))
    return failed


if __name__ == '__main__':
    sys.exit(main())
