#!/usr/bin/env python3
"""Skip cutscene in the two shops (src/pc/features/skip/skip_scenes.c, pc_skip_shops): random Start, OK and list presses, the option off against on.
The definition: the option changes nothing in a shop, so both runs have the same game memory after every pass, and no prompt came up.
A run that tried no Start over "Thanks!" and "You don't have enough money!" in a shop proves nothing and fails. Needs the disc and `make pc`."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from pc import probe_link, skip_compare  # noqa: E402

PROGRAM = ROOT / 'build/pc/skip_shop_probe'
WRAPS = ('pc_hook_frame', 'pc_input_ok_held', 'pc_input_ok_bits', 'pc_skip_start')
ROUTE = 'seg_clozer_yass_entry'         # only to stand in the city with a card's story behind it: a short one
SHOPS = ('04:09', '10:1d')
TRIED = ('starts', 'afterbuy', 'afterdear')


def verdict(off, on):
    """'' or what is wrong with one pair of runs, each (rows, counts)."""
    (a, told_off), (b, told_on) = off, on
    if not a or not b:
        return 'a trace is empty'
    if told_on['prompts'] != 0 or told_off['prompts'] != 0:
        first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
        return f'the prompt came up {told_on["prompts"]} times; ' + ('no pass differs' if first is None else f'the first pass that differs is {first}: {a[first]} and {b[first]}')
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return f'pass {i} differs: {x} and {y}'
    return '' if len(a) == len(b) else f'{len(a)} and {len(b)} passes'


def untried(counts):
    """What no run of a shop has tried; `counts`: the counts of its runs with the option off."""
    return [name for name in TRIED if sum(c[name] for c in counts) == 0]


def run(cmd, shop, seed, arm, passes, timeout):
    log = ROOT / f'build/pc/skip-shop-{os.getpid()}-{shop.replace(":", "")}-{seed}-{arm}.trace'
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', MML_PC_MISSING='abort', SHOP_TRIAL=f'{arm}:{shop}:{seed}:{passes}', SHOP_TRACE=str(log))
    p = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True, errors='replace', timeout=timeout)
    rows = re.findall(r'^SHOP (.*)$', p.stdout, re.M)
    if p.returncode != 0 or len(rows) != 1:
        raise RuntimeError(f'{shop} seed {seed} arm {arm}: exit {p.returncode}: ' + ' / '.join((p.stdout + p.stderr).splitlines()[-12:]))
    trace = log.read_text().splitlines()
    log.unlink()
    counts = {k: int(v) for k, v in (f.split('=') for f in rows[0].split())}
    if len(trace) != passes or counts['passes'] != passes:
        raise RuntimeError(f'{shop} seed {seed} arm {arm}: {len(trace)} of {passes} passes')
    return trace, counts


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--seeds', type=int, default=4)
    ap.add_argument('--passes', type=int, default=6000)
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--timeout', type=float, default=1200)
    a = ap.parse_args(argv)
    if a.seeds < 1 or a.passes < 1:
        ap.error('--seeds and --passes: at least 1')
    probe_link.link('tools/pc/skip_shop_probe.c', PROGRAM, WRAPS, ['-std=gnu17', '-O2', '-Wall', '-Wextra', '-Werror', '-DVERSION_PC', '-funsigned-char',
                                                                  '-Iinclude', '-Isrc/pc/runtime'])
    entries, _, _, commands = skip_compare.prepare([ROUTE], a.jobs, a.timeout, PROGRAM)
    cmd = skip_compare.playable(commands[ROUTE])
    cmd[cmd.index('--frames') + 1] = str(entries[ROUTE]['frames'] + 20 * a.passes)
    cmd.append('--skip-cutscene')
    todo = [(shop, seed, arm) for shop in SHOPS for seed in range(1, a.seeds + 1) for arm in (0, 1)]
    with ThreadPoolExecutor(max_workers=a.jobs) as pool:
        done = dict(zip(todo, pool.map(lambda t: run(cmd, *t, a.passes, a.timeout), todo)))
    bad = 0
    for shop in SHOPS:
        for seed in range(1, a.seeds + 1):
            off, on = done[shop, seed, 0], done[shop, seed, 1]
            why = verdict(off, on)
            bad += why != ''
            print(f'skip_shop: {"FINDING" if why else "PASS"} {shop} seed {seed}: {why or f"{len(off[0])} passes equal"}; off {off[1]}; '
                  f'off chain {hashlib.sha256(chr(10).join(off[0]).encode()).hexdigest()[:16]}', flush=True)
        missing = untried([done[shop, seed, 0][1] for seed in range(1, a.seeds + 1)])
        if missing:
            bad += 1
            print(f'skip_shop: FINDING {shop}: never tried: {" ".join(missing)}', flush=True)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
