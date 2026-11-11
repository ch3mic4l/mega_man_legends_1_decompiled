#!/usr/bin/env python3
"""S22 follow-up: command timing and CD-only level diagnostics; no gain fit.

.venv/bin/python tools/pc/xa_level_study.py  # pinned NumPy; writes only statistics under build/
Inputs: sndxa2 original sidecars/analysis, sndxa3 marked captures, and independent
xa_ref/pc_xacheck source-rate PCM (commands in docs/sound-d9-xa.md). Disc bytes,
PCM and resampled arrays stay in ignored build/; results contain no audio samples.
The independent zigzag TABLE is from xa_zigzag_ref, not an emulator implementation.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re

import numpy as np

from xa_zigzag_ref import TABLE
import xa_ref

RATE = 44100
ORIGIN = 135 * RATE
WIN = 4410


def cd(path):
    a = np.fromfile(path, dtype='<i4').reshape(-1, 8).astype(np.int64)
    return np.column_stack([np.clip(a[:, c + 2], -32768, 32767) * a[:, c + 3] // 32768
                            for c in (0, 4)])


def onset(a, start, threshold=256):
    return int(np.flatnonzero(np.max(np.abs(a[start:]), axis=1) >= threshold)[0]) + start


def levels(a):
    return 10 * np.log10(np.mean(a.astype(float) ** 2, axis=1) / 32768 ** 2)


def zigzag(raw):
    """Vectorized independent reference: six source frames in, seven phases out."""
    blocks = len(raw) // 6
    base = np.arange(blocks) * 6 + 6
    out = np.empty((blocks * 7, 2), dtype=np.int64)
    for phase in range(7):
        total = np.zeros((blocks, 2), dtype=np.int64)
        for i, row in enumerate(TABLE, 1):
            ix = base - i
            total += (raw[np.maximum(ix, 0)] * row[phase] // 32768) * (ix >= 0)[:, None]
        out[phase::7] = np.clip(total, -32768, 32767)
    # Observed CdMix 127,0,127,0, fixed CD and effective main 32766 each.
    return ((out * 127 // 128) * 32766 // 32768) * 32766 // 32768


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--previous', type=Path, default=Path('build/pc/sndxa2'))
    ap.add_argument('--current', type=Path, default=Path('build/pc/sndxa3'))
    ap.add_argument('--cue', type=Path, default=Path('build/us/MML.cue'))
    args = ap.parse_args()
    old, now = args.previous, args.current
    destination = xa_ref.check_output(now / 'study.json', '.json')
    windows_path = xa_ref.check_output(now / 'failed-windows.tsv', '.tsv')
    n, r, ri = cd(now / 'native.parts'), cd(old / 'redux.parts'), cd(now / 'redux.parts')
    summary = {}
    nt = (now / 'native.log').read_text()
    rt = (now / 'redux.log').read_text()
    tick, rendered = map(int, re.search(r'native-xa: issue tick=(\d+) sample=(\d+) '
                                      r'implicit_setloc_ticks=0 lba=91731 ', nt).groups())
    origin_tick = int(re.search(r'audio: \d+ frames over \d+ ticks from tick (\d+)', nt)[1])
    begin = int(re.search(r'spu-wav: begin cycle=(\d+)', rt)[1])
    commands = re.findall(r'r4-xa: command=0x1b cycle=(\d+) frame=\d+ pc=0x[0-9a-f]+', rt)
    assert len(commands) == 1, 'ambiguous ReadS marker'
    nc, rc = (tick - origin_tick) * 49 / 10, (int(commands[0]) - begin) / 768
    assert int(nc) == rendered
    summary['start'] = {'native_tick': tick, 'native_origin_tick': origin_tick,
                        'native_command_sample': nc, 'redux_begin_cycle': begin,
                        'redux_command_cycle': int(commands[0]), 'redux_command_sample': rc,
                        'thresholds': []}
    for threshold in (64, 128, 256, 512, 1024):
        no, ro = onset(n, 5 * RATE, threshold) + ORIGIN, onset(ri, 3 * RATE, threshold)
        summary['start']['thresholds'].append({'threshold': threshold, 'native_onset': no,
            'redux_onset': ro, 'native_latency': no - nc, 'redux_latency': ro - rc,
            'native_minus_redux': (no - nc) - (ro - rc)})
    # Acceptance remains the original global 10 ms envelope anchor, no local shifts.
    rs = 198505
    ns = round(138.810 * RATE) + rs - ORIGIN
    length = min(len(n) - ns, len(r) - rs) // WIN * WIN
    a, b = n[ns:ns + length].reshape(-1, WIN, 2), r[rs:rs + length].reshape(-1, WIN, 2)
    delta = levels(a) - levels(b)
    previous = json.loads((old / 'analysis.json').read_text())
    assert np.allclose(delta, np.array(previous['windows'])[:, (3, 6)], rtol=0, atol=1e-10)
    failed = np.abs(delta) > 1
    summary['level'] = {'windows_per_channel': len(a), 'failed': failed.sum(axis=0).tolist(),
        'minimum': delta.min(axis=0).tolist(), 'maximum': delta.max(axis=0).tolist(),
        'mean': delta.mean(axis=0).tolist(), 'stddev': delta.std(axis=0).tolist(), 'bins': []}
    times = (ORIGIN + ns) / RATE + np.arange(len(a)) / 10
    for start in range(0, len(a), 50):
        d = delta[start:start + 50]
        summary['level']['bins'].append({'native_start': float(times[start]), 'windows': len(d),
            'failed': (np.abs(d) > 1).sum(axis=0).tolist(), 'mean': d.mean(axis=0).tolist(),
            'minimum': d.min(axis=0).tolist()})
    # A ramp diagnostic, not another acceptance judgement.
    ramp = levels(b[:, -441:]) - levels(b[:, :441])
    summary['level']['ramp_correlation'] = [float(np.corrcoef(ramp[:, c], delta[:, c])[0, 1]) for c in (0, 1)]
    summary['level']['failed_rising_ramps'] = [int(np.sum(failed[:, c] & (ramp[:, c] > 0))) for c in (0, 1)]
    # Detect drift observationally. These diagnostic per-second lags never change acceptance.
    lags = []
    for sec in range(144, 180):
        k = (sec - 135) * RATE
        ref = sec * RATE - round(138.810 * RATE)
        aa = n[k:k + RATE:3].astype(float)
        best = (-1, None)
        for lag in range(40, 241):
            bb = r[ref + lag:ref + lag + RATE:3].astype(float)
            corr = float(np.sum(aa * bb) / np.sqrt(np.sum(aa * aa) * np.sum(bb * bb)))
            if corr > best[0]:
                best = corr, lag
        lags.append({'native_second': sec, 'redux_lag_samples': best[1], 'correlation': best[0]})
    summary['lags'] = lags
    # Follow observed drift only to test the failure mechanism, never for acceptance.
    drift_delta = []
    for i, time in enumerate(times):
        lag = round(float(np.interp(time + .05, [x['native_second'] + .5 for x in lags],
                                    [x['redux_lag_samples'] for x in lags])))
        bb = r[rs + i * WIN + lag:rs + (i + 1) * WIN + lag].reshape(1, WIN, 2)
        drift_delta.append((levels(a[i:i + 1]) - levels(bb))[0])
    drift_delta = np.array(drift_delta)
    summary['level']['drift_following_diagnostic'] = {
        'failed': (np.abs(drift_delta) > 1).sum(axis=0).tolist(),
        'mean': drift_delta.mean(axis=0).tolist(),
        'minimum': drift_delta.min(axis=0).tolist(), 'maximum': drift_delta.max(axis=0).tolist(),
        'stddev': drift_delta.std(axis=0).tolist()}
    aa = n[10 * RATE:18 * RATE:4].astype(float)
    ref = 145 * RATE - round(138.810 * RATE)
    best = (-1, None)
    for lag in range(-294, 295):
        bb = r[ref + lag:ref + lag + 8 * RATE:4].astype(float)
        corr = float(np.sum(aa * bb) / np.sqrt(np.sum(aa * aa) * np.sum(bb * bb)))
        if corr > best[0]:
            best = corr, lag
    global_shift = best[1]  # single sustained waveform anchor, diagnostic only
    summary['level']['single_shift_samples'] = global_shift
    shifted = r[rs + global_shift:rs + global_shift + length].reshape(-1, WIN, 2)
    summary['level']['single_shift_failed'] = (np.abs(levels(a) - levels(shifted)) > 1).sum(axis=0).tolist()
    raw_bytes = (now / 'reference.pcm').read_bytes()
    assert raw_bytes == (now / 'decoded/f01c03.pcm').read_bytes(), 'ADPCM decoder mismatch'
    raw = np.frombuffer(raw_bytes, dtype='<i2').reshape(-1, 2).astype(np.int64)
    model = zigzag(raw)
    shift = onset(n, 5 * RATE) - onset(model, 0)
    overlap = min(len(n) - shift, len(model))
    assert np.array_equal(n[shift:shift + overlap], model[:overlap]), 'native resampler/gain mismatch'
    summary['model'] = {'decoded_sha256': hashlib.sha256(raw_bytes).hexdigest(),
        'source_frames': len(raw), 'native_origin_sample': shift + ORIGIN,
        'exact_stereo_frames': overlap, 'source_rate': 37800, 'output_rate': RATE}
    summary['sector_phase_bins'] = []
    phase = ((ORIGIN + ns + np.arange(len(a)) * WIN - shift - ORIGIN) % 2352) * 8 // 2352
    for p in range(8):
        mask = phase == p
        summary['sector_phase_bins'].append({'eighth': p, 'windows': int(mask.sum()),
            'failed': failed[mask].sum(axis=0).tolist(), 'mean': delta[mask].mean(axis=0).tolist()})
    image = xa_ref.Image(args.cue)
    filters, formats, sectors = [0] * 4, set(), 0
    try:
        for lba in range(91731, 97731):
            sector = image.read(lba)
            if not xa_ref.is_xa_audio(sector) or xa_ref.subheader(sector)[:2] != (1, 3):
                continue
            sectors += 1
            formats.add(xa_ref.subheader(sector)[3])
            for g in range(18):
                for unit in range(8):
                    filters[(sector[24 + 128 * g + 4 + unit] >> 4) & 3] += 1
    finally:
        image.close()
    summary['adpcm'] = {'sectors': sectors, 'coding_bytes': sorted(formats), 'unit_filters': filters}
    summary['table_response_db'] = {}
    for f in (0, 100, 1000, 5000, 10000, 16000):
        response = np.array(TABLE).T @ np.exp(-2j * np.pi * f * np.arange(1, 30) / 37800) / 32768
        summary['table_response_db'][str(f)] = float(10 * np.log10(np.mean(np.abs(response) ** 2)))
    summary['hashes'] = {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in
        (now / 'native.wav', now / 'native.parts', now / 'redux.wav', now / 'redux.parts',
         now / 'redux-control.wav', now / 'redux-control.parts')}
    rows = ['native_start_s\tredux_start_s\tchannel\tdelta_db\tramp_db\tsector_phase_sample']
    for i, c in zip(*np.where(failed)):
        rows.append(f'{times[i]:.9f}\t{rs / RATE + i / 10:.9f}\t{"LR"[c]}\t{delta[i,c]:.9f}'
                    f'\t{ramp[i,c]:.9f}\t{(ns + i * WIN - shift) % 2352}')
    with xa_ref.open_output(windows_path, '.tsv') as stream:
        stream.write(('\n'.join(rows) + '\n').encode())
    with xa_ref.open_output(destination, '.json') as stream:
        stream.write((json.dumps(summary, indent=2) + '\n').encode())
    print(f'xa-level-study: PASS inputs/model; original level FAIL {int(failed.sum())}/{failed.size}; '
          f'start {summary["start"]["thresholds"][2]["native_minus_redux"]:+.6f} samples; {destination}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
