"""F4 replay comparison. Run after make pc-vk-game with the Vulkan driver selected.
Use the existing RAM probe and read pictures from the selected GPU, including at exit.
Identical inputs must give identical RAM on every pass (wrap_probe's 64 unset words
are reported separately). Compare the tearing across adjacent passes on each GPU.
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

import wrap_compare as wrap
import walkgen

# The two named captures, all wrap intervals of the table in flicker.md.
SCENES = {
    'newgame': (6000, [(5209, 5255), (5709, 5795)]),
    'kattelox': (17300, [(13809, 13851), (14043, 14265), (14315, 14417), (14560, 14732),
                         (15619, 15657), (15759, 15950), (16287, 16317), (16593, 16728),
                         (16775, 16875), (17235, 17288)]),
}
ARMS = [('original', 'off'), ('original', 'on'), ('vulkan', 'off'), ('vulkan', 'on')]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def link():
    # As wrap_compare.link, retaining the already built Vulkan configuration.
    rule = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands',
                                    'build/pc/pc_game'], text=True).splitlines()[-1]
    target = '-o build/pc/pc_game '
    require(rule.count(target) == 1, 'unexpected pc_game link rule')
    subprocess.run(['gcc', '-std=gnu17', '-O2', '-DVERSION_PC', '-funsigned-char', '-fno-strict-aliasing',
                    '-DWRAP_HASH_ONLY', '-Dgpu_soft_install=gpu_select_install', '-Dgpu_soft_vram=gpu_select_vram',
                    '-Iinclude', '-Isrc/pc/runtime', '-Isrc/pc/gpu', '-c', 'tools/pc/wrap_probe.c',
                    '-o', 'build/pc/wrap_probe.o'], check=True)
    subprocess.run(rule.replace(target, '-o build/pc/wrap_probe build/pc/wrap_probe.o -Wl,--wrap=pc_hook_frame '),
                   shell=True, check=True)


def read_hashes(out, frames):
    rows = wrap.rows(out, 'HASH')
    require(int(wrap.end(out)['passes']) == len(rows) == frames + 1, f'{out}: incomplete passes')
    for i, row in enumerate(rows, 1):
        require(int(row['pass']) == i and all(re.fullmatch('[0-9a-f]{16}', row[k]) for k in ('ram', 'pads', 'vram')),
                f'{out}: malformed pass {i}')
    return rows


def play(scene, arm, frames, shots, press):
    renderer, option = arm
    out = wrap.WORK / f'{scene}-{renderer}-{option}'
    for n in shots:
        Path(f"{out}.{n}.raw").unlink(missing_ok=True)
    out.unlink(missing_ok=True)
    p = subprocess.run([str(wrap.PROBE), '--chd', wrap.DISC, '--no-card1', '--no-audio', '--press-file', str(press),
                        '--frames', str(frames), '--renderer', renderer, '--option', 'graphics.fix_flicker=' + option],
                       env={**os.environ, 'WRAP_OUT': str(out), 'WRAP_HASH': '1', 'WRAP_SHOTS': ','.join(map(str, shots))},
                       capture_output=True, text=True)
    require(p.returncode == 0 and f'pc_game: frames {frames} reached' in p.stdout, f'{out}: {p.stdout[-200:]} {p.stderr[-600:]}')
    if renderer == 'vulkan':
        require(re.search(r'gpu_select: renderer=vulkan .* commands=[1-9]\d* fallbacks=0$', p.stderr, re.M),
                f'{out}: Vulkan missing or fallback {p.stderr[-900:]}')
    rows = read_hashes(out, frames)
    pictures = {}
    for n in shots:
        raw = Path(f'{out}.{n}.raw').read_bytes()
        require(len(raw) == 320 * 240 * 2, f'{out}: incomplete picture {n}')
        pictures[n] = raw
    print(scene, arm, 'passes', len(rows), wrap.end(out)['text'], flush=True)
    return rows, pictures


def delta(a, b):
    return sum(x != y for x, y in zip(memoryview(a).cast('H'), memoryview(b).cast('H'), strict=True))


def compare(scene, runs, intervals):
    ref = runs[ARMS[0]][0]
    for arm in ARMS[1:]:
        rows = runs[arm][0]
        for i, (a, b) in enumerate(zip(ref, rows, strict=True), 1):
            require(a['ram'] == b['ram'], f'{scene} {arm} RAM differs first at pass {i}')
        print(scene, arm, 'RAM equal, passes with different unset words', sum(a['pads'] != b['pads'] for a, b in zip(ref, rows)))
    for renderer in ('original', 'vulkan'):
        off, on = (runs[renderer, option][1] for option in ('off', 'on'))
        for lo, hi in intervals:
            changed = [(delta(off[i], on[i]), i) for i in range(lo, hi + 1)]
            count, n = max(changed)
            other = n + 1 if n < hi else n - 1
            before, after = (delta(p[n], p[other]) for p in (off, on))
            print(scene, renderer, lo, hi, 'peak', n, count, 'adjacent', other, before, '->', after, flush=True)
            require(count > 0 and off[other] == on[other] and after < before,
                    f'{scene} {renderer} {lo}: missing alternate-buffer tear or no improvement')
            if renderer == 'vulkan' and lo == intervals[0][0]:
                pair = sorted((n, other))
    if intervals:
        return [[(f'{label}  PASS {n}', runs['vulkan', label.lower()][1][n]) for label in ('OFF', 'ON')] for n in pair]
    return []


def main():
    link()
    wrap.WORK.mkdir(exist_ok=True)
    sheet = []
    press = {name: Path(wrap.LONG[name][0]) for name in SCENES}
    walk_ends = {}
    for seed, start in ((3, 1300), (2, 3980)):
        # Same takeovers as test_fix_flicker_screen, after control reaches the player.
        stop = start + 9000
        name = f"walk-{seed}"
        walk_ends[name] = stop
        prefix = [line for line in press["kattelox"].read_text().splitlines()
                  if line.startswith("pass:") and int(line.split()[0][5:]) < start]
        require(prefix, "missing play prefix")
        press[name] = wrap.WORK / f"{name}.press"
        press[name].write_text("\n".join(prefix + [f"pass:{p} {b},{h}" for p, b, h in walkgen.walk(seed, start, stop)]) + "\n")
    for scene in press:
        frames, intervals = SCENES[scene] if scene in SCENES else (walk_ends[scene], [])
        shots = [n for lo, hi in intervals for n in range(lo, hi + 1)]
        with ThreadPoolExecutor(max_workers=4) as pool:
            jobs = {arm: pool.submit(play, scene, arm, frames, shots, press[scene]) for arm in ARMS}
            runs = {arm: job.result() for arm, job in jobs.items()}
        sheet.extend(compare(scene, runs, intervals))
        del runs, jobs
    wrap.write_sheet(Path(sys.argv[1]), sheet)


if __name__ == '__main__':
    main()
