#!/usr/bin/env python3
"""Build a diagnostic pc_game from scratch copies; production sources/objects stay untouched.

The generated mix.c records pre-main dry/wet/CD sums and the effective main gain,
channel-major (L dry,wet,CD,gain; R dry,wet,CD,gain), little-endian signed i32.
Only samples [--start, --end) are recorded. Keys print their exact rendered-frame
index and programmed note identity on stderr. Use game_run.py --program OUTPUT.
Requires an up-to-date native build. This is instrumentation, not a DSP variant.
"""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/pc'))
from redux_libsnd import checked_destination, SetupError  # noqa: E402

PROBE = r'''
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static uint64_t probe_sample;
static FILE *probe_file;
static void probe_close(void) {
    if (probe_file && fclose(probe_file)) { perror("sound-probe close"); exit(2); }
    fprintf(stderr, "sound-probe: complete samples=%llu\n", (unsigned long long)probe_sample);
}
static void probe_frame(const s32 *dry_cd, const s32 *wet, const int16_t *cd) {
    if (probe_sample == PROBE_START) {
        probe_file = fopen(PROBE_PATH, "wb");
        if (!probe_file) { perror("sound-probe open"); exit(2); }
        atexit(probe_close);
    }
    if (probe_sample >= PROBE_START && probe_sample < PROBE_END) {
        for (int c = 0; c < 2; c++) {
            s32 cd_part = scale(cd[c], mix.cd_vol[c]);
            s32 values[4] = {dry_cd[c] - cd_part, wet[c], cd_part, mix.main[c].level};
            for (int k = 0; k < 4; k++) for (int b = 0; b < 4; b++) {
                if (fputc(((uint32_t)values[k] >> (8*b)) & 255, probe_file) == EOF) {
                    perror("sound-probe write"); exit(2);
                }
            }
        }
    }
    probe_sample++;
}
void __real_pc_spu_key_on(u32 mask);
void __wrap_pc_spu_key_on(u32 mask) {
    if (probe_sample >= PROBE_START && probe_sample < PROBE_END) {
        for (int v = 0; v < PC_SPU_VOICES; v++) if (mask & (1u << v)) {
            PcSpuVoice p;
            pc_spu_voice_regs(v, &p);
            fprintf(stderr, "native-key: sample=%llu voice=%d start=%u pitch=%u adsr1=%u adsr2=%u vl=%u vr=%u\n",
                    (unsigned long long)probe_sample, v, p.start, p.pitch, p.adsr1, p.adsr2, p.vol_l, p.vol_r);
        }
    }
    __real_pc_spu_key_on(mask);
}
'''


def instrument(source, start, end, parts, voices=None):
    """Text anchors fail closed if production code changes; retain every DSP statement."""
    def replace(old, new):
        nonlocal source
        if source.count(old) != 1:
            raise SetupError(f'native mix instrumentation anchor changed: {old[:50]}')
        source = source.replace(old, new)
    marker = 'static void render_frame(int16_t *out) {'
    config = f'#define PROBE_START {start}ull\n#define PROBE_END {end}ull\n'
    # Path is encoded as a C string, not interpolated into a shell command.
    import json
    config += '#define PROBE_PATH ' + json.dumps(str(parts)) + '\n'
    replace(marker, config + PROBE + '\n' + marker)
    replace('    s32 rev_in[2] = { 0, 0 };', '    s32 rev_in[2] = { 0, 0 };\n    s32 dry_cd[2], probe_wet[2] = {0, 0};')
    replace('    if (pc_spu_reverb_active()) {', '    dry_cd[0] = sum[0]; dry_cd[1] = sum[1];\n    if (pc_spu_reverb_active()) {')
    replace('        sum[0] += wet[0];', '        probe_wet[0] = wet[0]; probe_wet[1] = wet[1];\n        sum[0] += wet[0];')
    replace('        out[c] = (int16_t)scale(clamp16(sum[c]), mix.main[c].level);\n    }',
            '        out[c] = (int16_t)scale(clamp16(sum[c]), mix.main[c].level);\n    }\n    probe_frame(dry_cd, probe_wet, cd);')
    if voices is not None:
        config = '#define PROBE_VOICES ' + json.dumps(str(voices)) + '\n'
        helper = r"""
static FILE *probe_voices;
static s32 probe_voice[PC_SPU_VOICES][4];
static void probe_voice_frame(void) {
    if (probe_sample < PROBE_START || probe_sample >= PROBE_END) return;
    if (!probe_voices) {
        probe_voices = fopen(PROBE_VOICES, "wb");
        if (!probe_voices) { perror("voice-probe open"); exit(2); }
    }
    for (int v = 0; v < PC_SPU_VOICES; v++)
        for (int k = 0; k < 4; k++) for (int b = 0; b < 4; b++)
            if (fputc(((uint32_t)probe_voice[v][k] >> (8*b)) & 255, probe_voices) == EOF) {
                perror("voice-probe write"); exit(2);
            }
}
void __real_pc_spu_key_off(u32 mask);
void __wrap_pc_spu_key_off(u32 mask) {
    if (probe_sample >= PROBE_START && probe_sample < PROBE_END)
        for (int v = 0; v < PC_SPU_VOICES; v++) if (mask & (1u << v))
            fprintf(stderr, "native-off: sample=%llu voice=%d\n", (unsigned long long)probe_sample, v);
    __real_pc_spu_key_off(mask);
}
"""
        replace('static void probe_close(void) {', config + 'static FILE *probe_voices;\nstatic void probe_close(void) {\n'
                '    if (probe_voices && fclose(probe_voices)) { perror("voice-probe close"); exit(2); }')
        # Declaration belongs ahead of close; the helper shares it.
        helper = helper.replace('static FILE *probe_voices;\n', '')
        replace('static void render_frame(int16_t *out) {', helper + '\nstatic void render_frame(int16_t *out) {')
        replace('        s32 env = pc_spu_voice_step(v, o);',
                '        s32 env = pc_spu_voice_step(v, o);\n        probe_voice[v][0] = env; probe_voice[v][1] = o[0];')
        replace('            sum[c] += part;', '            probe_voice[v][2+c] = part;\n            sum[c] += part;')
        replace('    probe_frame(dry_cd, probe_wet, cd);', '    probe_voice_frame();\n    probe_frame(dry_cd, probe_wet, cd);')
    return source


def build(out, parts, start, end, voices=None):
    out, parts = checked_destination(out, '--out'), checked_destination(parts, '--parts')
    if voices is not None:
        voices = checked_destination(voices, '--voices')
        voices.parent.mkdir(parents=True, exist_ok=True)
    if out == parts or voices in (out, parts):
        raise SetupError('program, parts and voices destinations must differ')
    out.parent.mkdir(parents=True, exist_ok=True)
    parts.parent.mkdir(parents=True, exist_ok=True)
    dry_run = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-n',
                                       'build/pc/pc_game'], cwd=ROOT, text=True)
    if dry_run.strip() != 'ninja: no work to do.':
        raise SetupError('native build is stale; run make pc before probing')
    commands = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands',
                                        'build/pc/pc_game'], cwd=ROOT, text=True).splitlines()
    compile_cmd = next(shlex.split(c) for c in commands if ' -c src/pc/spu/mix.c ' in c)
    link_cmd = commands[-1]
    if ' -o build/pc/pc_game ' not in link_cmd:
        raise SetupError('native link command changed')
    with tempfile.TemporaryDirectory(prefix='native-sound-probe-') as scratch:
        folder = Path(scratch)
        src, obj = folder / 'mix.c', folder / 'mix.o'
        src.write_text(instrument((ROOT / 'src/pc/spu/mix.c').read_text(), start, end, parts, voices))
        replacements = {'src/pc/spu/mix.c': str(src), 'build/pc/obj/src/pc/spu/mix.o': str(obj),
                        'build/pc/obj/src/pc/spu/mix.o.d': str(folder / 'mix.d')}
        subprocess.run([replacements.get(x, x) for x in compile_cmd], cwd=ROOT, check=True)
        # Expand the build's sole pkg-config substitution without invoking a shell.
        prefix, suffix = link_cmd.split('$(PKG_CONFIG_PATH=', 1)
        _, tail = suffix.split(')', 1)
        env = dict(os.environ, PKG_CONFIG_PATH='build/pc/sdl3/install/lib/pkgconfig')
        libs = shlex.split(subprocess.check_output(['pkg-config', '--static', '--libs', 'sdl3'], cwd=ROOT, env=env, text=True))
        args = shlex.split(prefix) + libs + shlex.split(tail)
        args[args.index('build/pc/pc_game')] = str(out)
        args[args.index('-Wl,--start-group'):args.index('-Wl,--start-group')] = [str(obj), '-Wl,--wrap=pc_spu_key_on']
        if voices is not None:
            args.append('-Wl,--wrap=pc_spu_key_off')
        subprocess.run(args, cwd=ROOT, check=True)
    print(f'native-sound-probe: built {out}; samples {start}..{end}; parts {parts}')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', type=Path, default=ROOT / 'build/pc/r4cmp2/pc_game_probe')
    ap.add_argument('--parts', type=Path, default=ROOT / 'build/pc/r4cmp2/native.parts')
    ap.add_argument('--voices', type=Path, help='optional 24 x (env, raw, dry L, dry R) s32 per frame; key-off log')
    ap.add_argument('--start', type=int, default=227 * 44100)
    ap.add_argument('--end', type=int, default=239 * 44100)
    args = ap.parse_args()
    try:
        if not 0 <= args.start < args.end:
            raise SetupError('need 0 <= start < end')
        build(args.out, args.parts, args.start, args.end, args.voices)
    except (SetupError, OSError, subprocess.CalledProcessError, ValueError, StopIteration) as e:
        print(f'native-sound-probe: setup error: {e}', file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
