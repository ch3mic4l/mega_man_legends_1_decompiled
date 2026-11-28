#!/usr/bin/env python3
"""Scratch-only R4 EON history recorder; production objects are never replaced.

--build DIR compiles a private libsnd_seq object and links DIR/pc_game.
Enable its observational stderr trace with MML_R4_EON_TRACE=1.
--redux LOG --native LOG prints the pre-phrase and phrase stores and keys.
No DSP, game data, or register-write behavior is changed.
"""
import argparse
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

HELPER = r'''
#include <stdio.h>
#include <stdlib.h>
#include "clock.h"
#include "sound_clock.h"
static int hist_enabled(void) { return getenv("MML_R4_EON_TRACE") != NULL; }
static void hist_prefix(const char *kind) {
    fprintf(stderr, "hist-%s: sample=%llu vblank=%u tick=%u ", kind,
        (unsigned long long)pc_sound_frames(), pc_clock_vblanks(), pc_snd_seq_now());
}
void __real_pc_spu_reverb_reg_write(u32 reg, u16 value);
void __wrap_pc_spu_reverb_reg_write(u32 reg, u16 value) {
    if (hist_enabled() && (reg == PC_SPU_REG_EON_LO || reg == PC_SPU_REG_EON_HI)) {
        hist_prefix("store"); fprintf(stderr, "reg=%x old=%u value=%u\n", reg,
            pc_spu_reverb_reg_read(reg), value);
    }
    __real_pc_spu_reverb_reg_write(reg, value);
}
void __real_pc_spu_key_on(u32 mask);
void __wrap_pc_spu_key_on(u32 mask) {
    if (hist_enabled() && mask) {
        hist_prefix("kon"); fprintf(stderr, "mask=%u eon=%u\n", mask, pc_spu_reverb_get().on_mask);
        for (int v=0; v<24; ++v) if (mask & (1u<<v)) {
            PcSpuVoice p; pc_spu_voice_regs(v, &p);
            hist_prefix("key"); fprintf(stderr, "voice=%d start=%u pitch=%u adsr1=%u adsr2=%u vl=%u vr=%u\n",
                v, p.start, p.pitch, p.adsr1, p.adsr2, p.vol_l, p.vol_r);
        }
    }
    __real_pc_spu_key_on(mask);
}
'''


def instrument(source):
    anchors = {
        '#define ACCESS_MAX': HELPER + '\n#define ACCESS_MAX',
        '    seq_off = seq_on = 0;': '''    if (hist_enabled()) {
        hist_prefix("flush"); fprintf(stderr, "off=%u on=%u rvb=%u old=%u\\n", o, n, seq_rvb, pc_spu_reverb_get().on_mask);
    }
    seq_off = seq_on = 0;''',
        '        seq_key_on(1u << v, (tone.mode & 4) != 0);': '''        if (hist_enabled()) {
            hist_prefix("note"); fprintf(stderr, "voice=%d access=%d sequence=%d channel=%d program=%u tone=%d key=%d velocity=%d mode=%u pos=%u wait=%llu\\n",
                v, a, s, ch, t->channel[ch].program, i, key, velocity, tone.mode, t->reader.pos, (unsigned long long)t->wait);
        }
        seq_key_on(1u << v, (tone.mode & 4) != 0);''',
    }
    for old, new in anchors.items():
        if source.count(old) != 1:
            raise ValueError('instrumentation anchor changed: ' + old)
        source = source.replace(old, new)
    return source


def build(folder):
    from redux_libsnd import checked_destination
    if Path.cwd().resolve() != ROOT:
        raise ValueError('run from the repository root')
    folder = checked_destination(folder/'pc_game', '--build program').parent
    dry = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-n', 'build/pc/pc_game'], text=True)
    if dry.strip() != 'ninja: no work to do.':
        raise ValueError('native build is stale; run make pc first')
    folder.mkdir(parents=True, exist_ok=True)
    commands = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands', 'build/pc/pc_game'], text=True).splitlines()
    unit = 'src/pc/psyq/libsnd_seq.c'
    compile_cmd = shlex.split(next(c for c in commands if ' -c ' + unit + ' ' in c))
    with tempfile.TemporaryDirectory(prefix='eon-history-') as tmp:
        src, obj = Path(tmp)/'seq.c', Path(tmp)/'seq.o'
        src.write_text(instrument((ROOT/unit).read_text()))
        repl = {unit: str(src), 'build/pc/obj/src/pc/psyq/libsnd_seq.o': str(obj),
                'build/pc/obj/src/pc/psyq/libsnd_seq.o.d': str(Path(tmp)/'seq.d')}
        subprocess.run([repl.get(x,x) for x in compile_cmd] + ['-Isrc/pc/psyq'], check=True)
        prefix, suffix = commands[-1].split('$(PKG_CONFIG_PATH=', 1)
        _, tail = suffix.split(')', 1)
        env = dict(os.environ, PKG_CONFIG_PATH='build/pc/sdl3/install/lib/pkgconfig')
        libs = shlex.split(subprocess.check_output(['pkg-config', '--static', '--libs', 'sdl3'], env=env, text=True))
        args = shlex.split(prefix) + libs + shlex.split(tail)
        args[args.index('build/pc/pc_game')] = str(folder/'pc_game')
        args[args.index('-Wl,--start-group'):args.index('-Wl,--start-group')] = [str(obj), '-Wl,--wrap=pc_spu_key_on', '-Wl,--wrap=pc_spu_reverb_reg_write']
        subprocess.run(args, check=True)
    print('eon-history: built', folder/'pc_game')


def native_records(text):
    result = []
    for line in text.splitlines():
        if 'hist-' not in line:
            continue
        m = re.search(r'hist-(\w+): (.*)$', line)
        if not m:
            raise ValueError('malformed history record')
        fields = {}
        for token in m[2].split():
            name, value = token.split('=')
            fields[name] = int(value, 16 if name == 'reg' else 10)
        if not {'sample', 'vblank', 'tick'} <= fields.keys():
            raise ValueError('missing native clock')
        result.append((m[1], fields))
    if not result:
        raise ValueError('no native records')
    return result


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', type=Path)
    ap.add_argument('--redux', type=Path)
    ap.add_argument('--native', type=Path)
    ap.add_argument('--native-vblanks', type=int, nargs=2, default=(13130, 13455), metavar=('START', 'END'))
    ap.add_argument('--reference-samples', type=int, nargs=2, default=(60000, 300000), metavar=('START', 'END'))
    args = ap.parse_args()
    if not args.build and not (args.redux and args.native):
        ap.error('supply --build or both --redux and --native')
    if args.build:
        build(args.build)
    else:
        from r4_kon_gap import parse
        reference = args.redux.read_text()
        stores, _ = parse(reference)
        records = native_records(args.native.read_text())
        for kind, fields in records:
            if args.native_vblanks[0] <= fields['vblank'] <= args.native_vblanks[1] and (kind != 'flush' or fields['on']):
                print(kind, fields)
        print('REFERENCE (clock is capture-relative, not a native sample):')
        for s in stores:
            if args.reference_samples[0] <= s.sample <= args.reference_samples[1] and s.reg in (0xd88, 0xd98):
                print(s)
        for line in reference.splitlines():
            m = re.match(r'spu-key: sample=(\d+) ', line)
            if m and args.reference_samples[0] <= int(m[1]) <= args.reference_samples[1]:
                print(line)


if __name__ == '__main__':
    main()
