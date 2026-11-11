#!/usr/bin/env python3
"""Attribute R4a's globally aligned failing RMS windows from dry/wet/CD sidecars.

Sidecar: eight little-endian s32 per stereo frame: L dry,wet,CD,main-gain,
R dry,wet,CD,main-gain. Parts are before final saturation and main gain, with
wet/CD input gains already applied. Every frame must reconstruct the WAV exactly.
Uses wet_compare's alignment, floor and RMS rule; never changes its acceptance.
Counterfactual wet/dry swaps retain integer saturation and each receiving main gain.
A successful wet swap locates the wet output path, not a defect in its core.
Both swaps passing is ambiguous; dry-only passes are b/a candidates, neither is e.
"""
import argparse
from array import array
from collections import defaultdict, deque
import hashlib
import math
from pathlib import Path
import re
import sys
import wave

import wet_compare as wc

RATE = wc.RATE
KEY = re.compile(r'(?:native|spu)-key: sample=(\d+) voice=(\d+) start=(\d+) pitch=(\d+) '
                 r'adsr1=(\d+) adsr2=(\d+) vl=(\d+) vr=(\d+)')


def pcm(path, start=0, frames=None):
    with wave.open(str(path), 'rb') as wav:
        if wav.getparams()[:3] != (2, 2, RATE):
            raise ValueError(f'{path}: need stereo s16/44100')
        wav.setpos(start)
        count = wav.getnframes() - start if frames is None else frames
        data = array('h', wav.readframes(count))
    if sys.byteorder != 'little':
        data.byteswap()
    if len(data) != count * 2:
        raise ValueError(f'{path}: truncated WAV interval')
    return data[0::2], data[1::2]


def parts(path):
    data = array('i')
    if data.itemsize != 4:
        raise ValueError('host s32 array unavailable')
    data.frombytes(path.read_bytes())
    if sys.byteorder != 'little':
        data.byteswap()
    if len(data) % 8:
        raise ValueError(f'{path}: truncated component frame')
    return data


def clamp(x):
    return max(-32768, min(32767, x))


def reconstruct(data, audio):
    if len(data) != len(audio[0]) * 8:
        raise ValueError('component and WAV frame counts differ')
    for i in range(len(audio[0])):
        for c in range(2):
            j = i * 8 + c * 4
            value = clamp(clamp(sum(data[j:j+3])) * data[j+3] // 32768)
            if value != audio[c][i]:
                raise ValueError(f'component reconstruction differs at frame {i}, channel {c}')


def component(data, start, count, channel, part):
    # Scale each component in isolation for comparable levels. Saturation only belongs
    # to reconstruction above: these diagnostics are deliberately not additive dB.
    j = start * 8 + channel * 4 + part
    return [data[k] * data[k-part+3] / 32768 for k in range(j, j + count * 8, 8)]


def level(values):
    return wc.db(wc.rms(values))


def swap_delta(receiver, donor, rstart, dstart, count, channel, wet, reference):
    """Swap wet into receiver, or dry+CD into donor, then apply the real mixer."""
    audio = []
    for i in range(count):
        n = (rstart+i)*8 + channel*4
        r = (dstart+i)*8 + channel*4
        if wet:
            total, gain = receiver[n] + donor[r+1] + receiver[n+2], receiver[n+3]
        else:
            total, gain = donor[r] + receiver[n+1] + donor[r+2], donor[r+3]
        audio.append(clamp(clamp(total) * gain // 32768))
    value = level(audio)
    # Both-quiet is a successful diagnostic replacement, as in the global floor rule.
    delta = max(value, -60) - max(reference, -60)
    passed = max(value, reference) < -60 or (reference >= -60 and abs(delta) <= 1)
    return delta, passed


def classify(wet_pass, dry_pass):
    if wet_pass:
        return 'c (both)' if dry_pass else 'c (wet output)'
    return 'b/a candidate' if dry_pass else 'e (unexplained)'


def key_pairs(native_text, redux_text, start, reference, frames=10*RATE):
    queues = defaultdict(deque)
    for m in KEY.finditer(redux_text):
        row = tuple(map(int, m.groups()))
        if reference <= row[0] < reference + frames:
            queues[row[2:]].append(row)
    paired, missing = [], []
    for m in KEY.finditer(native_text):
        n = tuple(map(int, m.groups()))
        if not start <= n[0] < start + frames:
            continue
        if not queues[n[2:]]:
            missing.append(n)
            continue
        r = queues[n[2:]].popleft()
        paired.append((n, r, (n[0] - start) - (r[0] - reference)))
    return paired, missing, sum(len(q) for q in queues.values())


def number(value):
    return f'{value:+.2f}' if math.isfinite(value) else ('-inf' if value < 0 else '+inf')


def analyze(args):
    start, end, origin = (round(x * RATE) for x in (args.start, args.end, args.native_origin))
    if not 0 <= origin <= start < end:
        raise ValueError('need 0 <= native-origin <= start < end')
    nd, rd = parts(args.native_parts), parts(args.redux_parts)
    na = pcm(args.native_wav, origin, len(nd) // 8)
    ra = pcm(args.redux_wav)
    reconstruct(nd, na)
    reconstruct(rd, ra)
    ns = start - origin
    nat = tuple(x[ns:ns+end-start] for x in na)
    if len(nat[0]) != end-start:
        raise ValueError('native parts do not cover analysis interval')
    off, corr = wc.align(wc.envelope(*nat), wc.envelope(*ra))
    rs = off * wc.ENV
    if rs + end-start > len(ra[0]):
        raise ValueError('aligned interval exceeds Redux parts')
    pairs, missing, extra = key_pairs(args.native_log.read_text(errors='replace'),
                                       args.redux_log.read_text(errors='replace'), start, rs, end-start)
    groups = {}
    for n, r, delta in pairs:
        groups.setdefault((n[0], r[0], delta), []).append((n[1], r[1]))
    group_rows = sorted(groups)
    print(f'Reconstruction: native {len(nd)//8} frames, Redux {len(rd)//8} frames: exact.')
    print(f'Alignment: native {args.start:.3f}s = Redux {rs/RATE:.3f}s; correlation {corr:.6f}.')
    print(f'Keys: {len(pairs)} paired by full note identity (start, pitch, ADSRs, L/R volume); '
          f'{len(missing)} native unmatched, {extra} Redux unmatched. N={args.jitter} samples.')
    print('Offsets use the global RMS anchor; positive means native later. This is a timing diagnostic, not causation.')
    print('\n| Key group | Native sample (s) | Redux sample (s) | Offset samples (ms) | Native/Redux voices |')
    print('|---|---|---|---|---|')
    for i, key in enumerate(group_rows, 1):
        n, r, delta = key
        voices = ', '.join(f'{a}/{b}' for a, b in groups[key])
        print(f'| K{i} | {n} ({n/RATE:.6f}) | {r} ({r/RATE:.6f}) | {delta:+d} ({delta/RATE*1000:+.3f}) | {voices} |')
    print('\nComponent deltas are native minus Redux dB after main gain; inactive means both below −60 dBFS. '
          'Swaps reconstruct with both saturations and receiving gain; Δ is against Redux (−60 dB floor). '
          'The key column lists the latest paired group at the end of the window (not an attribution).')
    print('\n| Native / Redux window (s) | Ch | Mix Δ dB | Class | Dry Δ dB | Wet Δ dB | Wet-swap Δ dB | Dry-swap Δ dB | CD peak | Key |')
    print('|---|---|---:|---|---:|---:|---:|---:|---:|---|')
    counts = defaultdict(int)
    judged = passed = quiet = 0
    for k in range((end-start) // wc.WIN):
        npos, rpos = ns + k*wc.WIN, rs + k*wc.WIN
        for c in range(2):
            nlev = level(na[c][npos:npos+wc.WIN]); rlev = level(ra[c][rpos:rpos+wc.WIN])
            if max(nlev, rlev) < -60:
                quiet += 1
                continue
            judged += 1
            delta = max(nlev, -60) - rlev
            if rlev >= -60 and abs(delta) <= 1:
                passed += 1
                continue
            nv = [component(nd, npos, wc.WIN, c, p) for p in range(3)]
            rv = [component(rd, rpos, wc.WIN, c, p) for p in range(3)]
            nl, rl = [level(v) for v in nv], [level(v) for v in rv]
            wet_delta, wet_pass = swap_delta(nd, rd, npos, rpos, wc.WIN, c, True, rlev)
            dry_delta, dry_pass = swap_delta(nd, rd, npos, rpos, wc.WIN, c, False, rlev)
            category = classify(wet_pass, dry_pass)
            counts[category] += 1
            diffs = ['inactive' if max(a,b)<-60 else number(a-b) for a,b in zip(nl,rl)]
            cd_peak = max(abs(x) for v in (nv[2],rv[2]) for x in v)
            keys = [f'K{i}' for i,(n,r,d) in enumerate(group_rows,1) if n < start+(k+1)*wc.WIN]
            key = keys[-1] if keys else '—'
            t, rt = (start+k*wc.WIN)/RATE, rpos/RATE
            print(f'| {t:.1f}–{t+.1:.1f} / {rt:.2f}–{rt+.1:.2f} | {"LR"[c]} | {number(delta)} | {category} | '
                  f'{diffs[0]} | {diffs[1]} | {number(wet_delta)} | {number(dry_delta)} | {cd_peak:g} | {key} |')
    print(f'\nRMS: {passed}/{judged} within ±1 dB; {quiet} quiet; failing classes: {dict(counts)}.')
    print('Keys beyond N: ' + ', '.join(f'K{i} ({d:+d})' for i,(_,_,d) in enumerate(group_rows,1) if abs(d)>args.jitter))
    for label, path in [('native WAV',args.native_wav), ('Redux WAV',args.redux_wav),
                        ('native parts',args.native_parts), ('Redux parts',args.redux_parts)]:
        with path.open("rb") as source:
            digest = hashlib.file_digest(source, "sha256").hexdigest()
        print(f'{label}: `{path}` sha256 `{digest}`')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    for flag in ('native-wav','redux-wav','native-parts','redux-parts','native-log','redux-log'):
        ap.add_argument('--'+flag, type=Path, required=True)
    ap.add_argument('--native-origin', type=float, default=227)
    ap.add_argument('--start', type=float, default=228)
    ap.add_argument('--end', type=float, default=238)
    ap.add_argument('--jitter', type=int, default=441, help='diagnostic threshold, default 10ms')
    args = ap.parse_args(argv)
    try:
        if not all(math.isfinite(x) for x in (args.start,args.end,args.native_origin)) or args.jitter < 0:
            raise ValueError('invalid interval or jitter threshold')
        analyze(args)
    except (OSError, ValueError, wave.Error, EOFError) as e:
        print(f'r4-attrib: setup error: {e}', file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
