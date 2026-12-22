#!/usr/bin/env python3
"""The option "Fix flicker" against the original drawing (docs/design-2.0/flicker.md, F4). Builds pc_game and links tools/pc/wrap_probe.c into a
private copy, which draws every word the game sends a second time with the fix and compares the two VRAMs after each pass.

    .venv/bin/python tools/pc/wrap_compare.py long [--base REV] [--jobs N]    the three long captures of flicker.md
    .venv/bin/python tools/pc/wrap_compare.py arm off|on FOLDER [--part K/N | --only ID,ID]  every replay of the release check, one half
    .venv/bin/python tools/pc/wrap_compare.py ram REPLAY FOLDER               is it the option that changes a replay's RAM? the words that differ
    .venv/bin/python tools/pc/wrap_compare.py judge OFF ON                    the two halves' folders compared (parts: subfolders)
    .venv/bin/python tools/pc/wrap_compare.py sheet REPLAY FIRST:LAST FILE    a picture sheet: two passes in a row, option off and on

long: off, on and (--base) at REV: the RAM and the VRAM hashed after every pass; the capture's `wrap` counts with the option on; the pixels
that differ. arm: the same with one hash per replay, and the release check's facts; the halves need nothing of each other, so they run at the
same time, and so do the parts of one (whole chains of replays that continue from each other's cards, shared out by length); --only compares
the named ones and plays what they start from without a comparison. A primitive that paints a pixel only with the fix is listed (NEW), and so is a changed pixel no wrapped
primitive touched (OTHER; PIXEL and COPY lines say what painted it). A changed pixel whose texture is the changed picture itself counts as `read`. `sheet` takes the pass of the span with the most changed pixels. Needs the
disc; heavy: an MJS job. The RAM hash leaves out 64 words the game fills from an unset local, another value in every run (`ram` shows them). --base needs a clean tree and puts it back. Exit 1 when a check fails."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/pc')]
from pc import release_check as release  # noqa: E402
import flicker_report  # noqa: E402

WORK = ROOT / 'build/pc/wrap'
PROBE = ROOT / 'build/pc/wrap_probe'
DISC = 'disks/us/MEGAMAN_LEGENDS.chd'
ON = ['--option', 'graphics.fix_flicker=on']
LONG = {'newgame': ('config/pc_frame_newgame.press', 6000), 'kattelox': ('config/pc_play_kattelox.press', 26660),
        'husband': ('config/pc_play_husband.press', 47715)}


def link(target=PROBE, *flags):
    release.build()
    lines = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands', 'build/pc/pc_game'], cwd=ROOT, text=True)
    command = lines.splitlines()[-1]
    if command.count('-o build/pc/pc_game ') != 1:
        raise ValueError('unexpected pc_game link rule')
    subprocess.run(['gcc', '-std=gnu17', '-O2', '-Wall', '-Wextra', '-Werror', '-DVERSION_PC', '-funsigned-char', '-fno-strict-aliasing', *flags,
                    '-Iinclude', '-Isrc/pc/runtime', '-Isrc/pc/gpu', '-c', 'tools/pc/wrap_probe.c', '-o', 'build/pc/wrap_probe.o'], cwd=ROOT, check=True)
    target = target.relative_to(ROOT)
    subprocess.run(command.replace('-o build/pc/pc_game ', f'-o {target} build/pc/wrap_probe.o -Wl,--wrap=pc_hook_frame '), shell=True,
                   cwd=ROOT, check=True)


def play(name, out, *more, program=PROBE, frames=None, **env):
    press, passes = LONG[name]
    cmd = ['nice', str(program), '--chd', DISC, '--no-card1', '--no-audio', '--press-file', press, '--frames', str(frames or passes), *more]
    p = subprocess.run(cmd, cwd=ROOT, env={**os.environ, 'WRAP_OUT': str(out), **env}, capture_output=True, text=True)
    if p.returncode:
        raise ValueError(f'{name}: exit {p.returncode}: {p.stderr[-400:]}')
    return out


def rows(path, kind):
    """The report's lines of one kind: a dict each."""
    found = []
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith(kind + ' '):
                found.append(dict(w.split('=', 1) for w in line.split()[1:] if '=' in w) | {'text': line.strip()})
    return found


def end(path):
    got = rows(path, 'END')
    if len(got) != 1:
        raise ValueError(f'{path}: the run did not end')
    return got[0]


class Checks:
    bad = 0

    def __call__(self, ok, text):
        self.bad += not ok
        print(f'wrap_compare: {"PASS" if ok else "FAIL"} {text}', flush=True)


def report(check, name, path):
    """One shadowed run: what the two drawings differ in."""
    total, = rows(path, 'SUM')
    check(int(total['sent']) > 0, f'{name}: both GPUs were sent {total["sent"]} primitives')
    check(total['other'] == '0', f'{name}: {total["passes"]} passes, {total["differ"]} differ; changed pixels: torn {total["torn"]}, moved whole '
                                 f'{total["whole"]}, read from a changed picture {total["read"]}, no wrapped primitive {total["other"]}')
    check(total['new'] == '0', f'{name}: primitives that paint a pixel only with the fix: {total["new"]}')
    for row in rows(path, 'OTHER')[:20] + rows(path, 'PIXEL')[:20] + rows(path, 'COPY')[:20] + rows(path, 'NEW'):
        print('  ' + row['text'])
    return Counter({k: int(v) for k, v in total.items() if k in ('passes', 'differ', 'torn', 'whole', 'read', 'other', 'new')})


def kinds(paths):
    total = {}
    for path in paths:
        for row in rows(path, 'KIND'):
            _, code, family, *_ = row['text'].split()
            total.setdefault((code, family), Counter()).update({k: int(v) for k, v in row.items() if k != 'text'})
    print('kind family sent refused torn whole px_was px_now fresh')
    for (code, family), c in sorted(total.items()):
        print(code, family, *(c[k] for k in 'sent refused torn whole px_was px_now fresh'.split()))
    return total


def same(check, what, a, b, keys):
    """Two runs with WRAP_HASH: equal after every pass."""
    left, right = rows(a, 'HASH'), rows(b, 'HASH')
    first = next((x['pass'] for x, y in zip(left, right) if any(x[k] != y[k] for k in keys)), None)
    check(first is None and len(left) == len(right) > 0,
          f'{what}: {" and ".join(keys)} after each of {len(left)} passes' + (f'; first difference at pass {first} ({len(right)})' if first else ''))


def long(a, check):
    link()
    with ThreadPoolExecutor(max_workers=a.jobs) as pool:
        jobs = {}
        for name in LONG:
            jobs[name, 'compare'] = pool.submit(play, name, WORK / f'{name}.compare', WRAP_SHADOW='on')
            jobs[name, 'same'] = pool.submit(play, name, WORK / f'{name}.same', *ON, WRAP_SHADOW='on', WRAP_HASH='1')
            jobs[name, 'off'] = pool.submit(play, name, WORK / f'{name}.off', WRAP_SHADOW='none', WRAP_HASH='1')
            jobs[name, 'wraps'] = pool.submit(play, name, WORK / f'{name}.wraps', '--flicker-log', f'build/pc/wrap/{name}-off.tsv', WRAP_SHADOW='none')
            jobs[name, 'capture'] = pool.submit(play, name, WORK / f'{name}.capture', *ON, '--flicker-log', f'build/pc/wrap/{name}.tsv',
                                                WRAP_SHADOW='none')
        files = {key: job.result() for key, job in jobs.items()}
    for name in LONG:
        seen = report(check, name, files[name, 'compare'])
        control, = rows(files[name, 'same'], 'SUM')
        check(control['differ'] == '0' and control['game_wraps'] == '0' and int(control['sent']) > 0, f'{name}, option on: the game draws what the second GPU draws')
        same(check, f'{name}, option on as off', files[name, 'off'], files[name, 'same'], ['ram'])
        shadowed, off, on = (end(files[name, kind]) for kind in ('compare', 'off', 'same'))
        check(shadowed['vram'] == off['vram'] and shadowed['second'] == on['vram'] != off['vram'], f'{name}: the pictures of the option off and on are '
              'those compared, after every pass')
        log = flicker_report.read_log(WORK / f'{name}-off.tsv')
        marked = {p['pass'] for p in log.passes if p['wrap_prims']}
        changed = {int(r['pass']) for r in rows(files[name, 'compare'], 'DIFF')}
        alone = sorted(n for n in changed if n not in marked and n - 1 not in marked)
        check(bool(marked) and seen['differ'] > 0 and not alone, f'{name}, capture with the option off: {sum(p["wrap_prims"] for p in log.passes)} wrapped primitives '
              f'in {len(marked)} passes; {len(changed)} passes differ, {len(alone)} of them with none in it or in the pass before: {alone[:10]}')
        log = flicker_report.read_log(WORK / f'{name}.tsv')
        wraps, px = sum(p['wrap_prims'] for p in log.passes), sum(p['flicker_px']['wrap'] for p in log.passes)
        check(wraps == px == 0 and len(log.passes) >= LONG[name][1] - 1, f'{name}, capture with the option on: {len(log.passes)} passes, {wraps} '
                                                                          f'wrapped primitives, {px} wrap pixels')
    kinds([files[name, 'compare'] for name in LONG])
    if a.base:
        if subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=no'], cwd=ROOT, text=True).strip():
            raise ValueError('--base needs a clean tree')
        try:
            subprocess.run(['git', 'restore', f'--source={a.base}', '--staged', '--worktree', 'src', 'include', 'config', 'tools/pc/configure_pc.py'],
                           cwd=ROOT, check=True)
            old = ROOT / 'build/pc/wrap_probe_base'
            link(old, '-DWRAP_HASH_ONLY')
            with ThreadPoolExecutor(max_workers=a.jobs) as pool:
                base = dict(zip(LONG, pool.map(lambda name: play(name, WORK / f'{name}.base', program=old, WRAP_HASH='1'), LONG)))
        finally:
            subprocess.run(['git', 'restore', '--source=HEAD', '--staged', '--worktree', 'src', 'include', 'config', 'tools/pc/configure_pc.py'],
                           cwd=ROOT, check=True)
        for name in LONG:
            same(check, f'{name}, option off as at {a.base[:10]}', base[name], files[name, 'off'], ['ram', 'vram'])


def part(entries, number, parts):
    """The entries of one part: a chain of replays stays together, and the longest chains are given out first."""
    chain, frames = {}, Counter()
    for e in entries:           # a card comes before the replays that start from it
        chain[e['id']] = chain.get(e.get('start'), e['id'])
        frames[chain[e['id']]] += e['frames']
    load, home = [0] * parts, {}
    for first, n in frames.most_common():
        home[first] = load.index(min(load))
        load[home[first]] += n
    return [e for e in entries if home[chain[e['id']]] == number - 1]


def named(entries, ids):
    """The entries of these ids and those they start from."""
    by = {e['id']: e for e in entries}
    want = set()
    for name in ids:
        while name in by and name not in want:
            want.add(name)
            name = by[name].get('start')
        if name not in by and name in ids:
            raise ValueError(f'--only: no replay {name}')
    return [e for e in entries if e['id'] in want]


def arm(a, check):
    """One half of `all`: the whole release check with the probe as its program, the reports into the folder."""
    if not a.no_link:
        link()
    program, shadow = PROBE, 'on'
    if a.arm == 'on':
        program, shadow = ROOT / 'build/pc/wrap_probe_on', 'none'
        program.write_text(f'#!/bin/sh\nexec {PROBE} "$@" {" ".join(ON)}\n')
        program.chmod(0o755)
    shadow = a.shadow or shadow
    folder = Path(a.folder).absolute()
    folder.mkdir(parents=True)          # a new one: reports of another run must not be counted
    number, parts = map(int, a.part.split('/'))
    if not 1 <= number <= parts:
        raise ValueError(f'--part {a.part}')
    config = ROOT / release.CONFIG
    if parts > 1 or a.only:
        doc = release.yaml.safe_load(config.read_text())
        total = len(doc['milestones'])
        doc['milestones'] = named(doc['milestones'], a.only.split(',')) if a.only else part(doc['milestones'], number, parts)
        print(f'wrap_compare: part {a.only or a.part}: {len(doc["milestones"])} of {total} replays', flush=True)
        config = WORK / f'part-{os.getpid()}.yaml'
        config.write_text(release.yaml.safe_dump(doc, sort_keys=False))
    env = {**os.environ, 'WRAP_OUT': str(folder / '%.txt'), 'WRAP_SHADOW': shadow}
    if a.only:
        env['WRAP_ONLY'] = a.only
    # each replay's line as it ends: a job stopped at its time limit still says what was played
    p = subprocess.Popen([sys.executable, 'tools/pc/release_check.py', '--config', str(config), '--no-build', '--program', str(program), '--jobs', str(a.jobs),
                        '--timeout', str(a.timeout)], cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        print(line, end='', flush=True)
    check(p.wait() == 0, f'the release check, option {a.arm}')


def reports(folder):
    """replay -> its report"""
    found = {}
    for path in Path(folder).rglob('*.txt'):
        with open(path, encoding='utf-8') as f:
            name = re.search(r'--press-file \S*/(\S+)\.press', f.readline())[1]
        if name in found:
            raise ValueError(f'{folder}: two reports of {name}')
        found[name] = path
    return found


def ram(a, check):
    """Is it the option that changes the RAM of a replay, or is the replay not the same twice? Four runs, and where the first two differ."""
    runs = {'off': ('off', 'none'), 'again': ('off', 'none'), 'shadowed': ('off', 'on'), 'on': ('on', 'none')}
    folder = Path(a.folder).absolute()

    def go(round_, env):
        """One arm at a time links the probe; the plays run side by side."""
        jobs = [(name, subprocess.Popen([sys.executable, __file__, 'arm', half, str(folder / round_ / name), '--only', a.replay, '--shadow', shadow,
                                         '--jobs', '1', '--no-link'], cwd=ROOT, env={**os.environ, **env}, stdout=subprocess.PIPE, text=True))
                for name, (half, shadow) in runs.items()]
        for name, p in jobs:
            out = p.communicate()[0]
            if p.returncode:
                raise ValueError(f'{round_} {name}: exit {p.returncode}: {out[-600:]}')
        return {name: reports(folder / round_ / name)[a.replay] for name in runs}
    link()
    files = go('hash', {'WRAP_HASH': '1'})
    first = {}
    for name in ('again', 'shadowed', 'on'):
        same(check, f'{a.replay}, {name} as off', files['off'], files[name], ['ram'])
        pairs = zip(rows(files['off'], 'HASH'), rows(files[name], 'HASH'))
        first[name] = next((int(x['pass']) for x, y in pairs if (x['ram'], x['pads']) != (y['ram'], y['pads'])), None)
        print(f'  {name}: first difference with the words the hash leaves out (wrap_probe.c, take_pads): pass {first[name]}')
    if any(first.values()):
        at = min(n for n in first.values() if n)
        files = go('dump', {'WRAP_RAM': str(at)})
        images = {name: Path(f'{path}.ram').read_bytes() for name, path in files.items()}
        for name in ('again', 'shadowed', 'on'):
            words = [n for n in range(0, len(images['off']), 4) if images['off'][n:n + 4] != images[name][n:n + 4]]
            print(f'  pass {at}, {name}: {len(words)} words differ from off: '
                  + ', '.join(f'{0x80000000 + n:08x} {images["off"][n:n + 4][::-1].hex()}/{images[name][n:n + 4][::-1].hex()}' for n in words[:16]))


def judge(a, check):
    off, on = reports(a.off), reports(a.on)
    ends = {name: tuple(end(path)[k] for k in ('passes', 'ram')) for name, path in off.items()}
    differ = sorted(name for name in off if name not in on or ends[name] != tuple(end(on[name])[k] for k in ('passes', 'ram')))
    check(off and not differ and off.keys() == on.keys(), f'{len(off)} replays: the RAM after every pass is the same with the option on; not: {differ}')
    empty = sorted(name for name, path in off.items() if rows(path, 'SUM')[0]['sent'] == '0')
    check(not empty, f'something was drawn in every replay; not: {empty}')
    other = sorted(name for name, path in off.items() if name in on and end(path)['second'] != end(on[name])['vram'])
    check(not other, f'the pictures with the option on are the compared ones; not: {other}')
    total, touched = Counter(), 0
    for name, path in sorted(off.items()):
        one, = rows(path, 'SUM')
        total.update({k: int(v) for k, v in one.items() if k in ('passes', 'differ', 'torn', 'whole', 'read', 'other', 'new')})
        touched += one['differ'] != '0'
        for row in rows(path, 'OTHER')[:5] + rows(path, 'NEW'):
            print(f'  {name}: {row["text"]}')
    check(total['other'] == 0, f'{len(off)} replays, {touched} with a difference: {dict(total)}')
    check(total['new'] == 0, f'primitives that paint a pixel only with the fix: {total["new"]}')
    kinds(off.values())


# the sheet's letters, 5 x 7
LETTERS = {' ': [0] * 7, 'O': [14, 17, 17, 17, 17, 17, 14], 'N': [17, 25, 21, 19, 17, 17, 17], 'F': [31, 16, 30, 16, 16, 16, 16],
           'P': [30, 17, 17, 30, 16, 16, 16], 'A': [14, 17, 17, 31, 17, 17, 17], 'S': [15, 16, 16, 14, 1, 1, 30],
           '0': [14, 17, 19, 21, 25, 17, 14], '1': [4, 12, 4, 4, 4, 4, 14], '2': [14, 17, 1, 2, 4, 8, 31], '3': [31, 2, 4, 2, 1, 17, 14],
           '4': [2, 6, 10, 18, 31, 2, 2], '5': [31, 16, 30, 1, 1, 17, 14], '6': [6, 8, 16, 30, 17, 17, 14], '7': [31, 1, 2, 4, 8, 8, 8],
           '8': [14, 17, 17, 14, 17, 17, 14], '9': [14, 17, 17, 15, 1, 2, 12]}


def write_sheet(path, pictures):
    """pictures: rows of (label, 320 x 240 halfwords); each twice its size, its label above."""
    lines, gap = [], bytes([32] * 3 * 16)
    for row in pictures:
        for y in range(24):
            line = b''
            for label, _ in row:
                bits = [LETTERS[c][(y - 5) // 2] if 5 <= y < 19 else 0 for c in label]
                dots = [b >> (4 - k) & 1 if k < 5 else 0 for b in bits for k in range(6)]
                line += b''.join((b'\xff' if d else b'\x20') * 6 for d in dots).ljust(640 * 3, b'\x20') + gap
            lines.append(line)
        for y in range(480):
            line = b''
            for _, raw in row:
                for px in struct.unpack_from('<320H', raw, y // 2 * 640):
                    line += bytes((c << 3 | c >> 2) for c in (px & 31, px >> 5 & 31, px >> 10 & 31)) * 2
                line += gap
            lines.append(line)

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    head = struct.pack('>IIBBBBB', len(lines[0]) // 3, len(lines), 8, 2, 0, 0, 0)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(b''.join(b'\0' + x for x in lines), 9)) + chunk(b'IEND', b''))


def sheet(a, check):
    link()
    first, last = map(int, a.span.split(':'))
    found = rows(play(a.replay, WORK / 'span', frames=last + 1, WRAP_SHADOW='on'), 'DIFF')
    found = [r for r in found if first <= int(r['pass']) < last]
    if not found:
        raise ValueError(f'{a.replay}: no pass of {a.span} differs')
    worst = max(found, key=lambda r: int(r['torn']))
    pair = int(worst['pass']), int(worst['pass']) + 1
    print(f'wrap_compare: {a.replay}: pass {pair[0]} has the most changed pixels: {worst["torn"]} (both buffers)')
    shots = ','.join(map(str, pair))
    pictures = []
    for label, more in (('OFF', []), ('ON', ON)):
        out = play(a.replay, WORK / f'shot-{label}', *more, frames=pair[1] + 1, WRAP_SHADOW='none', WRAP_SHOTS=shots)
        pictures.append([(f'{label}  PASS {n}', Path(f'{out}.{n}.raw').read_bytes()) for n in pair])
    changed = [n for n, (_, off), (_, on) in zip(pair, *pictures) if off != on]     # only the pass drawn into the lower buffer is torn
    check(all(len(raw) == 320 * 240 * 2 for row in pictures for _, raw in row) and bool(changed), f'pictures: {a.file}; the option changes {changed}')
    write_sheet(Path(a.file), pictures)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='mode', required=True)
    p = sub.add_parser('long')
    p.add_argument('--base', metavar='REV', help='also: the pictures and the RAM with the option off are those of REV')
    p.add_argument('--jobs', type=int, default=8)
    p = sub.add_parser('arm')
    p.add_argument('arm', choices=('off', 'on'))
    p.add_argument('folder', help='a new one')
    p.add_argument('--part', default='1/1', metavar='K/N')
    p.add_argument('--only', metavar='ID,ID', help='these replays, not a part')
    p.add_argument('--shadow', choices=('on', 'none'), help='with or without the second GPU (default: on for off, none for on)')
    p.add_argument('--timeout', type=int, default=7200, metavar='SECONDS', help='for one replay (long-play with the option off needs more)')
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--no-link', action='store_true', help='the probe is built already')
    p = sub.add_parser('ram')
    p.add_argument('replay')
    p.add_argument('folder', help='a new one; it will hold RAM images: game data')
    p = sub.add_parser('judge')
    p.add_argument('off')
    p.add_argument('on')
    p = sub.add_parser('sheet')
    p.add_argument('replay', choices=LONG)
    p.add_argument('span', metavar='FIRST:LAST')
    p.add_argument('file')
    a = ap.parse_args(argv)
    WORK.mkdir(parents=True, exist_ok=True)
    check = Checks()
    try:
        {'long': long, 'arm': arm, 'ram': ram, 'judge': judge, 'sheet': sheet}[a.mode](a, check)
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print(f'wrap_compare: {exc}', file=sys.stderr)
        return 2
    print(f'wrap_compare: {a.mode}: {"FAIL" if check.bad else "PASS"}')
    return 1 if check.bad else 0


if __name__ == '__main__':
    sys.exit(main())
