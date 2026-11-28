#!/usr/bin/env python3
"""D9 S20, R4a: the reverb send of a Redux capture, replayed through this project's DSP (m7-r4ref1).

  r4_send.py FOLDER [--out WAV]

FOLDER holds an r4wet1-style Redux capture (`r4_play.py --headless --unlimited --spu-wav redux.wav --spu-parts redux.parts
--spu-voices redux.voices --spu-wet redux.wet --log redux.log`). The tool builds the reverb input two ways from the per-voice
post-volume products (`redux.voices`, fields 2 and 3):
- **latched**: a voice sends while the EON bit it had at its own key-on sample (the `spu-key:` lines) holds, until its next
  key-on; voices already sounding at sample 0 take the register's bit there. This is what Redux does (its key-on start
  latches the voice's reverb flag with SPUCNT bit 7);
- **live**: a voice sends while the EON register (the `redux.wet` tap, per frame) has its bit: psx-spx's EON register,
  "0=To Mixer, 1=To Mixer and to Reverb", with no latch (the native mixer's reading before m7-r4latch1);
- **native**: the production key-on latch (`src/pc/spu/voice.c`, [R] since m7-r4latch1, user ruling 2026-11-27) driven with
  the tapped EON and the key-ons per frame, its `pc_spu_voice_send_mask` read back; it must equal the latched model (a
  control: it calls the latch directly and sums in Python);
- **mixer**: the production mixer path itself (m7-r4latch1fix): `pc_spu_render` per frame with the products injected through
  `pc_spu_mix_inject`, so `render_frame`'s latch call, voice selection, reverb-input sum and clip and `pc_spu_reverb_frame` are
  the game's code. This is the pass: its wet must equal every recorded frame.
Each input is clipped once to signed 16 bits and replayed through `src/pc/spu/reverb.c` (never Redux code) from Redux's own
declared start: the work area of checkpoint 0 (`redux.wet.state`, sample 0) at mBASE, the buffer address at mBASE, zero FIR
histories, the first frame a left one, the preset whose size gives mBASE. The latched replay must reproduce every recorded
wet frame (`redux.parts`, L and R wet) exactly, so must the production mixer path's wet and the native latch control's masks and wet, and the final mix rebuilt from the recorded parts must reproduce `redux.wav`
exactly (clip(dry + wet + CD), times the main gain, floored by 8000h, clipped); otherwise exit 1. Then the live replay's wet
goes into the same rebuild, written to --out (default FOLDER/redux-live.wav), for `wet_compare.py --redux`.

Figures only; every file stays under build/. Exit 0 both checks exact and the WAV written, 1 a check not exact, 2 a setup error.
Needs numpy (requirements.txt) and an up-to-date `build/pc/build.ninja` (`make pc`) for the DSP's compile flags.
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/pc'))

VOICES = 24
AREA_BYTES = 0x1F40
STATE_STRIDE = 4 + AREA_BYTES
WET_STRIDE = 6                  # u32: EON low, EON high, SPUCNT, mBASE, vLOUT, vROUT
PARTS_STRIDE = 8                # s32: L dry, wet, CD, main gain, then R
KEY = re.compile(r'^spu-key: sample=(\d+) voice=(\d+) ')

# Only this project's psx-spx DSP: the registers of a preset, mBASE, SPUCNT and the output volumes through the port's
# register writes, the work area copied in, then one pc_spu_reverb_frame per input frame.
REPLAY = r'''
#include "reverb.c"
#include <stdio.h>
#include <stdlib.h>
static void need(int ok) { if (!ok) { fprintf(stderr, "r4-send replay: invalid input\n"); exit(2); } }
int main(int argc, char **argv) {
    static unsigned char ram[PC_SPU_RAM_SIZE];
    u16 regs[R_COUNT], mbase;
    FILE *area, *input, *out;
    int32_t in[2], wet[2];
    size_t n;
    int i;
    need(argc == 8);
    need(pc_spu_reverb_preset((u32)strtoul(argv[4], NULL, 10), regs, &mbase) == 0);
    need(mbase == (u16)strtoul(argv[5], NULL, 10));
    area = fopen(argv[1], "rb"); input = fopen(argv[2], "rb"); out = fopen(argv[3], "wb");
    need(area && input && out);
    need(fread(ram + (u32)mbase * ADDR_UNIT, 1, PC_SPU_RAM_SIZE - (u32)mbase * ADDR_UNIT, area) ==
         PC_SPU_RAM_SIZE - (u32)mbase * ADDR_UNIT);
    need(pc_spu_write(0, ram, sizeof(ram)) == 0);
    pc_spu_reverb_reset();
    for (i = 0; i < R_COUNT; i++) pc_spu_reverb_reg_write(PC_SPU_REG_REVERB + 2u * (u32)i, regs[i]);
    pc_spu_reverb_reg_write(PC_SPU_REG_MBASE, mbase);
    pc_spu_reverb_reg_write(PC_SPU_REG_VLOUT, (u16)strtoul(argv[6], NULL, 10));
    pc_spu_reverb_reg_write(PC_SPU_REG_VROUT, (u16)strtoul(argv[7], NULL, 10));
    pc_spu_reverb_reg_write(PC_SPU_REG_SPUCNT, 0x80);
    while ((n = fread(in, 1, sizeof(in), input))) {
        need(n == sizeof(in));
        pc_spu_reverb_frame(in[0], in[1], wet);
        need(fwrite(wet, 4, 2, out) == 2);
    }
    need(!ferror(input) && !fclose(area) && !fclose(input) && !fclose(out));
    return 0;
}
'''

# The native key-on latch itself (src/pc/spu/voice.c, the production code, m7-r4latch1): per frame the EON register as the tap
# saw it, then that frame's key-ons; the mask the mixer would feed to the unit (pc_spu_voice_send_mask). At frame 0 every voice
# is keyed once first, so the voices already sounding take the register's bit there (the model's start).
LATCH = r'''
#include "spu.h"
#include <stdio.h>
#include <stdlib.h>
static void need(int ok) { if (!ok) { fprintf(stderr, "r4-send latch: invalid input\n"); exit(2); } }
int main(int argc, char **argv) {
    FILE *input, *out;
    u32 rec[2], mask;
    size_t n;
    long frame = 0;
    need(argc == 3);
    input = fopen(argv[1], "rb"); out = fopen(argv[2], "wb");
    need(input && out);
    pc_spu_reset();
    pc_spu_reverb_reg_write(PC_SPU_REG_SPUCNT, 0x80);
    while ((n = fread(rec, 1, sizeof(rec), input))) {
        need(n == sizeof(rec));
        pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO, (u16)rec[0]);
        pc_spu_reverb_reg_write(PC_SPU_REG_EON_HI, (u16)(rec[0] >> 16));
        if (frame++ == 0) pc_spu_key_on((1u << PC_SPU_VOICES) - 1u);
        if (rec[1] != 0) pc_spu_key_on(rec[1]);
        mask = pc_spu_voice_latch_sends();
        need(fwrite(&mask, 4, 1, out) == 1);
    }
    need(!ferror(input) && !fclose(input) && !fclose(out));
    return 0;
}
'''
# The production mixer path (m7-r4latch1fix): pc_spu_render itself, one frame at a time, with Redux's per-voice post-volume
# products injected in place of the voices' own (pc_spu_mix_inject, src/pc/spu/mix.c). Per frame the EON register as the tap saw
# it, then that frame's key-ons, then the render: render_frame's own latch call (pc_spu_voice_latch_sends), voice selection,
# reverb-input sum and clip feed pc_spu_reverb_frame, and the hook hands back its wet output. The reverb unit starts as REPLAY's.
MIXER = r'''
#include "spu.h"
#include <stdio.h>
#include <stdlib.h>
static void need(int ok) { if (!ok) { fprintf(stderr, "r4-send mixer: invalid input\n"); exit(2); } }
int main(int argc, char **argv) {
    static unsigned char ram[PC_SPU_RAM_SIZE];
    static PcSpuMixInject inject;
    u16 regs[32], mbase;
    u32 rec[2];
    FILE *area, *input, *out;
    int16_t pcm[2];
    long frame = 0;
    size_t n;
    int i;
    need(argc == 8);
    need(pc_spu_reverb_preset((u32)strtoul(argv[4], NULL, 10), regs, &mbase) == 0);
    need(mbase == (u16)strtoul(argv[5], NULL, 10));
    area = fopen(argv[1], "rb"); input = fopen(argv[2], "rb"); out = fopen(argv[3], "wb");
    need(area && input && out);
    pc_spu_reset();
    need(fread(ram + (u32)mbase * 8u, 1, PC_SPU_RAM_SIZE - (u32)mbase * 8u, area) == PC_SPU_RAM_SIZE - (u32)mbase * 8u);
    need(pc_spu_write(0, ram, sizeof(ram)) == 0);
    pc_spu_reverb_reset();
    for (i = 0; i < 32; i++) pc_spu_reverb_reg_write(PC_SPU_REG_REVERB + 2u * (u32)i, regs[i]);
    pc_spu_reverb_reg_write(PC_SPU_REG_MBASE, mbase);
    pc_spu_reverb_reg_write(PC_SPU_REG_VLOUT, (u16)strtoul(argv[6], NULL, 10));
    pc_spu_reverb_reg_write(PC_SPU_REG_VROUT, (u16)strtoul(argv[7], NULL, 10));
    pc_spu_reverb_reg_write(PC_SPU_REG_SPUCNT, 0x80);
    pc_spu_mix_inject(&inject);
    while ((n = fread(rec, 1, sizeof(rec), input))) {
        need(n == sizeof(rec));
        need(fread(inject.parts, sizeof(inject.parts), 1, input) == 1);
        pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO, (u16)rec[0]);
        pc_spu_reverb_reg_write(PC_SPU_REG_EON_HI, (u16)(rec[0] >> 16));
        if (frame++ == 0) pc_spu_key_on((1u << PC_SPU_VOICES) - 1u);
        if (rec[1] != 0) pc_spu_key_on(rec[1]);
        pc_spu_render(pcm, 1);
        need(fwrite(inject.wet, 4, 2, out) == 2);
    }
    pc_spu_mix_inject(NULL);
    need(!ferror(input) && !fclose(area) && !fclose(input) && !fclose(out));
    return 0;
}
'''
SPU_SOURCES = ['src/pc/spu/' + name for name in ('adpcm.c', 'adsr.c', 'mix.c', 'reverb.c', 'spu_ram.c', 'voice.c')]


def compile_command(obj):
    """The native build's compile flags for one of its objects (up to -MMD)."""
    import shlex
    commands = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t', 'commands', obj], cwd=ROOT, text=True)
    command = shlex.split(commands.splitlines()[-1])
    return command[:command.index('-MMD')]


def build_latch(output):
    """A scratch executable of the production SPU sources driving pc_spu_key_on and reading pc_spu_voice_send_mask."""
    command = compile_command('build/pc/obj/src/pc/spu/voice.o')
    with tempfile.TemporaryDirectory(prefix='r4-send-latch-') as scratch:
        source = Path(scratch) / 'latch.c'
        source.write_text(LATCH)
        subprocess.run(command + ['-no-pie', '-Isrc/pc/spu', str(source)] + SPU_SOURCES + ['-o', str(output)], cwd=ROOT,
                       check=True)


def native_latched(exe, scratch, eon, key_list, frames):
    """Per-frame send bits from the production latch (frames x VOICES, 0/1)."""
    import numpy as np
    rec = np.zeros((frames, 2), dtype='<u4')
    rec[:, 0] = eon
    for sample, voice in key_list:
        rec[sample, 1] |= 1 << voice
    rec.tofile(scratch / 'latch.in')
    subprocess.run([str(exe), str(scratch / 'latch.in'), str(scratch / 'latch.out')], check=True)
    mask = np.fromfile(scratch / 'latch.out', '<u4').astype(np.int64)
    return (mask[:, None] >> np.arange(VOICES)) & 1


def build_mixer(output):
    """A scratch executable of the production SPU sources rendering through pc_spu_render with the injection hook."""
    command = compile_command('build/pc/obj/src/pc/spu/mix.o')
    with tempfile.TemporaryDirectory(prefix='r4-send-mixer-') as scratch:
        source = Path(scratch) / 'mixer.c'
        source.write_text(MIXER)
        subprocess.run(command + ['-no-pie', '-Isrc/pc/spu', str(source)] + SPU_SOURCES + ['-o', str(output)], cwd=ROOT,
                       check=True)


def mixer_wet(exe, scratch, area, eon, key_list, products, preset, mbase, vl, vr):
    """Per-frame wet (L, R) of the production mixer path, Redux's products injected (frames x 2)."""
    import numpy as np
    frames = len(eon)
    rec = np.zeros((frames, 2 + VOICES * 2), dtype='<u4')
    rec[:, 0] = eon
    for sample, voice in key_list:
        rec[sample, 1] |= 1 << voice
    rec[:, 2:] = products.reshape(frames, VOICES * 2).astype('<i4').view('<u4')
    rec.tofile(scratch / 'mixer.in')
    del rec
    subprocess.run([str(exe), str(area), str(scratch / 'mixer.in'), str(scratch / 'mixer.out'), str(preset), str(mbase),
                    str(vl), str(vr)], check=True)
    return np.fromfile(scratch / 'mixer.out', '<i4').reshape(-1, 2).astype(np.int64)


def build_replay(output):
    """The native build's DSP compile flags for a scratch replay executable (as r4_wet.py does)."""
    command = compile_command('build/pc/obj/src/pc/spu/reverb.o')
    with tempfile.TemporaryDirectory(prefix='r4-send-replay-') as scratch:
        source = Path(scratch) / 'replay.c'
        source.write_text(REPLAY)
        subprocess.run(command + ['-no-pie', str(source), 'src/pc/spu/spu_ram.c', '-o', str(output)], cwd=ROOT, check=True)


def keys(log_text):
    """(sample, voice) of every key-on line, in order."""
    out = []
    for line in log_text.splitlines():
        m = KEY.match(line)
        if m:
            voice = int(m.group(2))
            if voice >= VOICES:
                raise ValueError(f'key-on voice {voice} out of range')
            out.append((int(m.group(1)), voice))
    return out


def masks(eon, key_list):
    """Per-frame send bits, live (the register) and latched (the register's bit at the voice's own key-on, held)."""
    import numpy as np
    live = ((eon[:, None] >> np.arange(VOICES)) & 1).astype(np.int64)
    latched = np.empty_like(live)
    starts = {}
    for sample, voice in key_list:
        if sample >= len(live):
            raise ValueError(f'key-on sample {sample} beyond the capture')
        starts.setdefault(sample, []).append(voice)
    held = live[0].copy()
    for i in range(len(live)):
        for voice in starts.get(i, ()):
            held[voice] = live[i, voice]
        latched[i] = held
    return live, latched


def send(products, mask):
    """The reverb input: the selected voices' products summed, clipped once to signed 16 bits (L, R per frame)."""
    import numpy as np
    return np.clip((products * mask[:, :, None]).sum(axis=1), -32768, 32767).astype('<i4')


def final_mix(parts, wet):
    """Patch 0004's capture mix: clip(dry + wet + CD) to s16, times the main gain, floored by 8000h, clipped (L, R)."""
    import numpy as np
    out = []
    for c in range(2):
        total = np.clip(parts[:, 4 * c] + wet[:, c] + parts[:, 4 * c + 2], -32768, 32767) * parts[:, 4 * c + 3]
        out.append(np.clip(np.floor_divide(total, 32768), -32768, 32767))
    return np.stack(out, axis=1).astype('<i2')


def preset_for(mbase):
    """The preset type whose work-area size gives this mBASE (psx-spx "SPU Reverb Examples", as reverb.c holds them)."""
    sizes = {1: 0x26C0, 2: 0x1F40, 3: 0x4840, 4: 0x6FE0, 5: 0xADE0, 6: 0xF6C0, 7: 0x18040, 8: 0x18040, 9: 0x3C00}
    found = [t for t, size in sizes.items() if (0x80000 - size) // 8 == mbase]
    if len(found) != 1:
        raise ValueError(f'mBASE {mbase:#x} names no single preset')
    return found[0]


def analyze(folder, out):
    import numpy as np
    wet_regs = np.fromfile(folder / 'redux.wet', '<u4')
    if len(wet_regs) % WET_STRIDE:
        raise ValueError('truncated redux.wet')
    wet_regs = wet_regs.reshape(-1, WET_STRIDE).astype(np.int64)
    frames = len(wet_regs)
    parts = np.fromfile(folder / 'redux.parts', '<i4').astype(np.int64)
    voices = np.memmap(folder / 'redux.voices', '<i4', mode='r')
    if len(parts) != frames * PARTS_STRIDE or len(voices) != frames * VOICES * 4:
        raise ValueError('parts/voices frame count differs from redux.wet')
    parts = parts.reshape(-1, PARTS_STRIDE)
    voices = voices.reshape(-1, VOICES, 4)
    for col, what in ((2, 'SPUCNT bit 7'), (3, 'mBASE'), (4, 'vLOUT'), (5, 'vROUT')):
        values = wet_regs[:, col] & 0x80 if col == 2 else wet_regs[:, col]
        if len(set(values.tolist())) != 1 or (col == 2 and not values[0]):
            raise ValueError(f'{what} changes or is off during the capture: the declared start needs it constant')
    mbase, vl, vr = (int(wet_regs[0, k]) for k in (3, 4, 5))
    state = (folder / 'redux.wet.state').read_bytes()
    if len(state) < STATE_STRIDE or int.from_bytes(state[:4], 'little') != 0:
        raise ValueError('redux.wet.state has no checkpoint at sample 0')
    if 0x80000 - mbase * 8 != AREA_BYTES:
        raise ValueError(f'mBASE {mbase:#x}: the checkpoint holds {AREA_BYTES:#x} bytes, the area is {0x80000 - mbase * 8:#x}')
    preset = preset_for(mbase)
    raw = (folder / 'redux.wav').read_bytes()
    data = raw.index(b'data') + 8
    pcm = np.frombuffer(raw[data:], '<i2').reshape(-1, 2)
    if len(pcm) != frames:
        raise ValueError('redux.wav frame count differs from redux.wet')
    recorded = np.stack([parts[:, 1], parts[:, 5]], axis=1)
    rebuilt = np.array_equal(final_mix(parts, recorded), pcm)
    print(f'r4-send: {frames} frames, preset {preset}, mBASE {mbase:#06x}, vLOUT/vROUT {vl:#06x}/{vr:#06x}; '
          f'final mix rebuilt from the parts = redux.wav: {"exact" if rebuilt else "NOT exact"}')
    eon = wet_regs[:, 0] | (wet_regs[:, 1] << 16)
    key_list = keys((folder / 'redux.log').read_text(errors='replace'))
    live, latched = masks(eon, key_list)
    products = np.asarray(voices[:, :, 2:4], dtype=np.int64)
    audible = (products != 0).any(axis=2)
    differ = (live != latched) & audible
    print(f'r4-send: {len(key_list)} key-ons; voice-frames sending under one model only: {int(differ.sum())} '
          f'(live only {int((differ & (live == 1)).sum())}, latched only {int((differ & (latched == 1)).sum())}), '
          f'voices {sorted(set(np.nonzero(differ)[1].tolist()))}')
    results = {}
    with tempfile.TemporaryDirectory(prefix='r4-send-', dir=ROOT / 'build') as scratch:
        scratch = Path(scratch)
        exe = scratch / 'replay'
        build_replay(exe)
        latch_exe = scratch / 'latch'
        build_latch(latch_exe)
        native = native_latched(latch_exe, scratch, eon, key_list, frames)
        native_bad = np.nonzero((native != latched).any(axis=1))[0]
        print(f'r4-send: control (helper only, not the pass): native key-on latch (src/pc/spu/voice.c) called directly: '
              f'{frames - len(native_bad)}/{frames} frames\' send masks = the latched model'
              + (f', first at frame {native_bad[0]}' if len(native_bad) else ''))
        (scratch / 'area').write_bytes(state[4:STATE_STRIDE])
        mixer_exe = scratch / 'mixer'
        build_mixer(mixer_exe)
        mixed = mixer_wet(mixer_exe, scratch, scratch / 'area', eon, key_list, products, preset, mbase, vl, vr)
        for name, mask in (('native', native), ('latched', latched), ('live', live)):
            send(products, mask).tofile(scratch / f'{name}.in')
            subprocess.run([str(exe), str(scratch / 'area'), str(scratch / f'{name}.in'), str(scratch / f'{name}.out'),
                            str(preset), str(mbase), str(vl), str(vr)], check=True)
            results[name] = np.fromfile(scratch / f'{name}.out', '<i4').reshape(-1, 2).astype(np.int64)
    bad = np.nonzero((results['latched'] != recorded).any(axis=1))[0]
    first = f', first at frame {bad[0]}: replay {results["latched"][bad[0]].tolist()} recorded {recorded[bad[0]].tolist()}' \
        if len(bad) else ''
    print(f'r4-send: latched send, native DSP from Redux checkpoint 0: {frames - len(bad)}/{frames} wet frames '
          f'= Redux recorded{first}')
    native_wet_bad = int((results['native'] != recorded).any(axis=1).sum())
    print(f'r4-send: control (helper only, not the pass): native latch masks summed by send(), pc_spu_reverb_frame: '
          f'{frames - native_wet_bad}/{frames} wet frames = Redux recorded')
    mixer_bad = np.nonzero((mixed != recorded).any(axis=1))[0]
    first = f', first at frame {mixer_bad[0]}: mixer {mixed[mixer_bad[0]].tolist()} recorded {recorded[mixer_bad[0]].tolist()}' \
        if len(mixer_bad) else ''
    print(f'r4-send: production mixer path (pc_spu_render, products injected, src/pc/spu/mix.c): '
          f'{frames - len(mixer_bad)}/{frames} wet frames = Redux recorded{first}')
    live_bad = int((results['live'] != recorded).any(axis=1).sum())
    print(f'r4-send: live send: {live_bad} wet frames differ from Redux recorded')
    if bad.size or native_bad.size or native_wet_bad or mixer_bad.size or not rebuilt:
        print('r4-send: FAIL (the latched model, the production mixer path, the native latch control or the final-mix rebuild '
              'is not exact; no WAV written)')
        return 1
    tmp = out.with_name(out.name + '.tmp')
    tmp.write_bytes(raw[:data] + final_mix(parts, results['live']).tobytes())
    tmp.replace(out)
    print(f'r4-send: PASS (latched model and production mixer path exact; live-send reference written to {out.relative_to(ROOT) if out.is_relative_to(ROOT) else out})')
    return 0


if __name__ == '__main__':
    import argparse
    from redux_libsnd import under_build, checked_destination, SetupError
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--out', type=Path)
    args = parser.parse_args()
    try:
        folder = under_build(ROOT / args.folder if not args.folder.is_absolute() else args.folder, 'capture folder')
        out = args.out or folder / 'redux-live.wav'
        out = checked_destination(ROOT / out if not out.is_absolute() else out, 'live-send WAV')
        raise SystemExit(analyze(Path(folder), Path(out)))
    except (OSError, ValueError, subprocess.CalledProcessError, SetupError) as error:
        print(f'r4-send: {error}', file=sys.stderr)
        raise SystemExit(2)
