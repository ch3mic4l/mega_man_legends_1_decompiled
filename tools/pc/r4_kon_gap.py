#!/usr/bin/env python3
"""R4a diagnostic: print KON -> following EON/SPUCNT store clocks.

Capture with MML_REDUX_SPU_STORES=1 and r4_play.py's parts/voices/wet taps,
using Redux patches 0001..0005. No breakpoint/interpreter is required.
  r4_kon_gap.py LOG WET [--start 5]
WET is the existing six-u32 per-frame register tap. Latches are inferred from
that first-frame register observation (the independently verified r4_send model),
not a direct read of Redux's private voice flag. All files remain under build/.
"""
import argparse
import math
from dataclasses import dataclass
from pathlib import Path
import re
import struct
import subprocess

STORE = re.compile(r'^spu-store: cycle=(\d+) sample=(\d+) phase=(\d+) pc=0x([0-9a-f]+) reg=0x([0-9a-f]+) old=(\d+) value=(\d+)$')
KEY = re.compile(r'^spu-key: sample=(\d+) voice=(\d+) ')
PERIOD = 768


@dataclass(frozen=True)
class Store:
    cycle: int
    sample: int
    phase: int
    pc: int
    reg: int
    old: int
    value: int


def parse(text):
    stores, keys = [], []
    epoch = None
    for line in text.splitlines():
        if line.startswith('spu-store:'):
            m = STORE.fullmatch(line)
            if not m:
                raise ValueError('malformed store record')
            fields = [int(x, 16 if i in (3, 4) else 10) for i, x in enumerate(m.groups())]
            s = Store(*fields)
            if not 0 <= s.phase < PERIOD or s.reg not in (0xd88, 0xd8a, 0xd98, 0xd9a, 0xdaa):
                raise ValueError('invalid store phase/register')
            this_epoch = s.cycle - s.sample * PERIOD - s.phase
            if epoch is not None and (epoch != this_epoch or s.cycle < stores[-1].cycle):
                raise ValueError('inconsistent store clock')
            epoch = this_epoch
            stores.append(s)
        elif (m := KEY.match(line)):
            keys.append(tuple(map(int, m.groups())))
    complete = re.findall(r'^spu-wav: complete frames=(\d+) rate=44100 cycle=(\d+) cd_frames=\d+ cd_used=\d+ cd_max_depth=\d+$', text, re.M)
    if not stores or not keys or len(complete) != 1:
        raise ValueError('missing stores, keys or one completed capture')
    frames, end = map(int, complete[0])
    if frames != (end - epoch) // PERIOD or stores[-1].cycle > end:
        raise ValueError('completion disagrees with store clock')
    begins = re.findall(r'^spu-wav: begin cycle=(\d+) rate=44100$', text, re.M)
    if len(begins) != 1 or int(begins[0]) != epoch:
        raise ValueError('store clock differs from capture epoch')
    if len(set(keys)) != len(keys) or keys != sorted(keys, key=lambda k: k[0]):
        raise ValueError('duplicate or out-of-order keys')
    return stores, keys


def measure(stores, keys, wet, start=5):
    if not math.isfinite(start) or start < 0:
        raise ValueError('start must be finite and nonnegative')
    if len(wet) % 24:
        raise ValueError('partial wet frame')
    rows = []
    for sample, voice in keys:
        if sample < start * 44100:
            continue
        if not 0 <= voice < 24 or sample * 24 + 24 > len(wet):
            raise ValueError('key outside wet capture')
        reg, bit = (0xd88, voice) if voice < 16 else (0xd8a, voice - 16)
        matches = [i for i, s in enumerate(stores) if s.sample == sample and s.reg == reg and s.value & (1 << bit)]
        if len(matches) != 1:
            raise ValueError('key must have one matching KON store')
        index = matches[0]
        following = []
        for s in stores[index + 1:]:
            if s.reg in (0xd88, 0xd8a) and s.value:
                break
            following.append(s)
        eon = next((s for s in following if s.reg == (0xd98 if voice < 16 else 0xd9a)), None)
        cnt = next((s for s in following if s.reg == 0xdaa), None)
        if eon is None and index != len(stores) - 1:
            raise ValueError('missing following EON')
        kon = stores[index]
        regs = struct.unpack_from('<6I', wet, sample * 24)
        if eon is not None:
            expected = eon.value if eon.sample == kon.sample else eon.old
            observed = regs[0 if voice < 16 else 1]
            if (expected ^ observed) & (1 << bit):
                raise ValueError('first-frame EON disagrees with store boundary')
        latch = bool((regs[0] | regs[1] << 16) & (1 << voice) and regs[2] & 0x80)
        rows.append((voice, kon, eon, cnt, regs[0] | regs[1] << 16, regs[2], latch))
    if not rows:
        raise ValueError('no selected key-ons')
    return rows


def table(rows):
    lines = ['| Voice | KON cycle; sample+phase/768 | EON cycle; sample+phase/768 | EON gap cycles / samples | Following SPUCNT cycle; sample+phase/768 (value) | First-frame EON / SPUCNT; latched send |',
             '|---|---|---|---|---|---|']
    for v, k, e, c, mask, control, latch in rows:
        pos = lambda s: f'{s.cycle}; {s.sample}+{s.phase}/768'
        eon_pos = pos(e) if e else 'none before capture ends'
        gap = f'{e.cycle-k.cycle} / {e.sample-k.sample}' if e else 'n/a'
        cnt = f'{pos(c)} ({c.value:04x})' if c else 'none in tick'
        lines.append(f'| {v} | {pos(k)} | {eon_pos} | {gap} | {cnt} | {mask:06x} / {control:04x}; {int(latch)} |')
    return '\n'.join(lines)


def build_diagnostic(mode, folder, log, wet):
    """Build a scratch mixer override; c transplants measured reference phases.

    This is a diagnostic upper bound on timing information, not a native CPU
    timing model. It retains native EON values and note allocation/history.
    """
    import native_sound_probe as probe
    text = log.read_text()
    stores, keys = parse(text)
    data = wet.read_bytes()
    frames = int(re.search(r'^spu-wav: complete frames=(\d+)', text, re.M)[1])
    if len(data) != frames * 24:
        raise ValueError('wet length differs from completed capture')
    rows = measure(stores, keys, data)
    phrase = [row for row in rows if row[1].sample < 12 * 44100]
    if len(phrase) != 38 or any(row[2] is None or row[2].cycle - row[1].cycle != 121 for row in phrase):
        raise ValueError('diagnostic needs the measured 38-note, 121-cycle phrase')
    identities = {}
    for m in re.finditer(r'spu-key: sample=(\d+) voice=(\d+) start=(\d+) pitch=(\d+) adsr1=(\d+) adsr2=(\d+) vl=(\d+) vr=(\d+)', text):
        vals = tuple(map(int, m.groups()))
        identities[vals[:2]] = vals[2:]
    records = []
    for v, k, e, *_ in phrase:
        fields = identities[k.sample, v]
        records.append('{' + ','.join(map(str, (k.sample-phrase[0][1].sample, *fields, int(e.sample != k.sample)))) + '}')
    helper = r"""
static u32 gap_override, gap_bits;
static uint64_t gap_anchor;
static const struct { int sample; u32 start; int pitch, a1, a2, vl, vr, cross; } gap_notes[] = {
RECORDS
};
static unsigned gap_seen[sizeof(gap_notes)/sizeof(gap_notes[0])];
static int gap_registered;
static void gap_complete(void) {
    unsigned matches = 0;
    for (unsigned n=0; n<sizeof(gap_seen)/sizeof(gap_seen[0]); ++n) {
        if (gap_seen[n] != 1) { fprintf(stderr, "gap-complete: missing/duplicate note %u\n", n); _Exit(2); }
        matches++;
    }
    fprintf(stderr, "gap-complete: matches=%u\n", matches);
}
static void gap_key(u32 mask) {
    PcSpuReverb rvb = pc_spu_reverb_get();
    if (MODE == 2 && !gap_registered) { atexit(gap_complete); gap_registered = 1; }
    for (int v=0; v<PC_SPU_VOICES; ++v) if (mask & (1u<<v)) {
        PcSpuVoice p;
        int immediate = MODE == 1;
        pc_spu_voice_regs(v, &p);
        if (MODE == 2) {
            gap_override &= ~(1u<<v);
            gap_bits &= ~(1u<<v);
            if (!gap_anchor && probe_sample > 220ull*44100 && p.start == 286192 && p.pitch == 2048 && p.vol_l == 2497 && p.vol_r == 0)
                gap_anchor = probe_sample;
            if (gap_anchor && probe_sample-gap_anchor < 250000) {
                int found = 0;
                for (unsigned n=0; n<sizeof(gap_notes)/sizeof(gap_notes[0]); ++n) {
                    long d = (long)(probe_sample-gap_anchor)-gap_notes[n].sample;
                    if (d > -600 && d < 600 && p.start == gap_notes[n].start && p.pitch == gap_notes[n].pitch &&
                        p.adsr1 == gap_notes[n].a1 && p.adsr2 == gap_notes[n].a2 && p.vol_l == gap_notes[n].vl && p.vol_r == gap_notes[n].vr) {
                        immediate = gap_notes[n].cross; found++; gap_seen[n]++;
                    }
                }
                if (found != 1) { fprintf(stderr, "gap-key: unmatched note sample=%llu voice=%d matches=%d\n", (unsigned long long)probe_sample,v,found); exit(2); }
                fprintf(stderr, "gap-key: sample=%llu voice=%d store=%d\n", (unsigned long long)probe_sample,v,immediate);
            }
        }
        if (immediate) {
            gap_override |= 1u<<v;
            gap_bits = (gap_bits & ~(1u<<v)) | ((rvb.enable ? rvb.on_mask : 0) & (1u<<v));
        }
    }
}
""".replace('RECORDS', ',\n'.join(records)).replace('MODE', str({'a': 0, 'b': 1, 'c': 2}[mode]))
    original = probe.instrument

    def instrument(*args, **kwargs):
        source = original(*args, **kwargs)
        anchor = 'void __real_pc_spu_key_on(u32 mask);'
        if source.count(anchor) != 1:
            raise ValueError('native diagnostic instrumentation anchor changed')
        source = source.replace(anchor, helper + '\n' + anchor)
        anchor = '    __real_pc_spu_key_on(mask);'
        if source.count(anchor) != 1:
            raise ValueError('native diagnostic instrumentation anchor changed')
        source = source.replace(anchor, '    gap_key(mask);\n' + anchor)
        anchor = 'u32 eon = pc_spu_voice_latch_sends();'
        if source.count(anchor) != 1:
            raise ValueError('native diagnostic instrumentation anchor changed')
        return source.replace(anchor, anchor + '\n    eon = (eon & ~gap_override) | gap_bits;')

    folder = probe.checked_destination(folder / 'pc_game', '--out').parent
    folder.mkdir(parents=True, exist_ok=True)
    probe.instrument = instrument
    try:
        probe.build(folder / 'pc_game', folder / 'native.parts', 220*44100, 240*44100,
                    folder / 'native.voices', folder / 'native.wet')
    except probe.SetupError as e:
        raise ValueError(str(e)) from e
    finally:
        probe.instrument = original


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('log', type=Path)
    ap.add_argument('wet', type=Path)
    ap.add_argument('--start', type=float, default=5)
    ap.add_argument('--build', choices=('a', 'b', 'c'), help='scratch-only native mixer diagnostic')
    ap.add_argument('--out', type=Path, help='build/ directory for diagnostic executable and taps')
    args = ap.parse_args()
    try:
        if args.build:
            if args.out is None:
                raise ValueError('--build needs --out')
            build_diagnostic(args.build, args.out, args.log, args.wet)
            return 0
        text = args.log.read_text()
        stores, keys = parse(text)
        data = args.wet.read_bytes()
        frames = int(re.search(r'^spu-wav: complete frames=(\d+)', text, re.M)[1])
        if len(data) != frames * 24:
            raise ValueError('wet length differs from completed capture')
        rows = measure(stores, keys, data, args.start)
        print(table(rows))
        print(f'r4-kon-gap: PASS ({len(rows)} keys; 768-cycle sample clock)')
    except (ValueError, OSError, subprocess.CalledProcessError) as e:
        print(f'r4-kon-gap: FAIL ({e})')
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
