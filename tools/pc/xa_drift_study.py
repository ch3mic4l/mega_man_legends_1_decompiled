#!/usr/bin/env python3
"""S22 cadence compensation, statistics only; run with the pinned repository venv.

Method fixed before acceptance: identify all stereo-zero gaps from the original
Redux principal onset through 42 s; require single-frame gaps on one 2352-frame
packet lattice after subtracting previous gaps. Delete only those frames, then
choose ONE integer waveform anchor on native 145..153 s, within +/-294 samples
of the old anchor. Judge the same 366 native 100 ms windows and R4 bands, with no
gain fit, resampling, per-window shift, or change to command/start evidence.
This is specific to the sustained S22 stream, not a general silence remover.
No emulator implementation is imported or reproduced.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re

import numpy as np

from xa_level_study import RATE, ORIGIN, WIN, cd, levels
import wet_compare
import xa_ref

PACKET = 2352
OLD_ANCHOR = round(138.810 * RATE)
REF_START = 198505
GAP_END = 42 * RATE


def packet_gaps(signal, start, end, max_gap=1):
    """Fail closed unless every stereo-zero run lies on the same packet lattice."""
    if not 0 <= start < end <= len(signal):
        raise ValueError('gap inspection interval outside capture')
    zeros = np.flatnonzero(np.all(signal[start:end] == 0, axis=1)) + start
    if len(zeros) < 2:
        raise ValueError('insufficient packet-gap evidence')
    runs = np.split(zeros, np.flatnonzero(np.diff(zeros) > 1) + 1)
    starts = np.array([x[0] for x in runs])
    sizes = np.array([len(x) for x in runs])
    if len(runs) < 2 or np.any(sizes > max_gap):
        raise ValueError('unexpected zero-run length')
    prior = np.r_[0, np.cumsum(sizes)[:-1]]
    phase = (starts - prior) % PACKET
    if np.any(phase != phase[0]) or np.any(np.diff(starts - prior) < PACKET):
        raise ValueError('zeros do not form a packet-boundary lattice')
    return zeros, {'runs': len(runs), 'frames': len(zeros), 'phase': int(phase[0]),
        'first': int(starts[0]), 'last': int(starts[-1]),
        'length_histogram': {str(k): int(np.sum(sizes == k)) for k in np.unique(sizes)},
        'elapsed_ppm': float((len(zeros) - sizes[0]) / (starts[-1] - starts[0]) * 1e6)}


def remove_gaps(signal, gaps):
    keep = np.ones(len(signal), dtype=bool)
    keep[gaps] = False
    return signal[keep]


def anchor(native, reference, start=145, seconds=8, bounds=(-294, 294), stride=4):
    """One normalized stereo waveform correlation; amplitude is never fitted."""
    k = (start - 135) * RATE
    pos = start * RATE - OLD_ANCHOR
    a = native[k:k + seconds * RATE:stride].astype(float)
    if len(a) != len(range(0, seconds * RATE, stride)):
        raise ValueError('short native calibration interval')
    best = (-2., None)
    for lag in range(bounds[0], bounds[1] + 1):
        b = reference[pos + lag:pos + lag + seconds * RATE:stride].astype(float)
        if b.shape != a.shape:
            raise ValueError('short reference calibration interval')
        norm = np.sqrt(np.sum(a * a) * np.sum(b * b))
        if norm == 0:
            raise ValueError('silent calibration interval')
        corr = float(np.sum(a * b) / norm)
        if corr > best[0]:
            best = corr, lag
    if best[1] in bounds or best[0] < .99:
        raise ValueError('ambiguous or low-correlation waveform anchor')
    return {'lag': best[1], 'correlation': best[0]}


def band_power(signal):
    """Same periodic Hann Welch/half overlap/bins as wet_compare, vectorized."""
    size = wet_compare.NFFT
    windows = np.lib.stride_tricks.sliding_window_view(signal, size, axis=0)[::size // 2]
    hann = .5 - .5 * np.cos(2 * np.pi * np.arange(size) / size)
    power = np.mean(np.abs(np.fft.rfft(windows * hann, axis=-1)) ** 2, axis=0)
    freq = np.arange(size // 2 + 1) * RATE / size
    return np.array([np.sum(power[:, (freq >= c * 2 ** (-1 / 6)) &
                                     (freq < c * 2 ** (1 / 6))], axis=1)
                     for c in wet_compare.CENTRES])


def judge(native, reference):
    if native.shape != reference.shape or len(native) % WIN:
        raise ValueError('unaligned judgement arrays')
    a, b = (levels(x.reshape(-1, WIN, 2)) for x in (native, reference))
    active = (a >= -60) | (b >= -60)
    delta = a - b
    band_delta = 10 * np.log10(band_power(native) / band_power(reference))
    if not np.all(active) or not np.all(np.isfinite(delta)) or not np.all(np.isfinite(band_delta)):
        raise ValueError('S22 requires active finite windows and bands')
    return {'judged': active.sum(axis=0).tolist(),
        'failed': (active & (np.abs(delta) > 1)).sum(axis=0).tolist(),
        'minimum': delta.min(axis=0).tolist(), 'maximum': delta.max(axis=0).tolist(),
        'mean': delta.mean(axis=0).tolist(), 'stddev': delta.std(axis=0).tolist(),
        'bands_failed': (np.abs(band_delta) > 3).sum(axis=0).tolist(),
        'bands': [{'hz': hz, 'delta_db': d.tolist()}
                  for hz, d in zip(wet_compare.CENTRES, band_delta)]}, a, b, delta


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--previous', type=Path, default=Path('build/pc/sndxa2'))
    ap.add_argument('--current', type=Path, default=Path('build/pc/sndxa3'))
    ap.add_argument('--out', type=Path, default=Path('build/pc/sndxa4'))
    args = ap.parse_args(argv)
    try:
        destination = xa_ref.check_output(args.out / 'drift.json', '.json')
        windows_path = xa_ref.check_output(args.out / 'windows.tsv', '.tsv')
        gaps_path = xa_ref.check_output(args.out / 'gaps.tsv', '.tsv')
        previous = json.loads((args.previous / 'analysis.json').read_text())
        study = json.loads((args.current / 'study.json').read_text())
        paths = [args.current / 'native.parts', args.previous / 'redux.parts',
                 args.current / 'redux.parts', args.previous / 'redux.log']
        hashes = {str(p): digest(p) for p in paths}
        if hashes[str(paths[1])] != previous['hashes']['redux.parts']:
            raise ValueError('original reference identity changed')
        for p in (paths[0], paths[2]):
            # sndxa3 stored checkout-relative keys; accept only this exact path.
            if hashes[str(p)] != study['hashes'][str(p)]:
                raise ValueError('sndxa3 capture identity changed')
        n, r = cd(paths[0]), cd(paths[1])
        ns = OLD_ANCHOR + REF_START - ORIGIN
        length = (len(n) - ns) // WIN * WIN
        native = n[ns:ns + length]
        original = r[REF_START:REF_START + length]
        old_delta = levels(native.reshape(-1, WIN, 2)) - levels(original.reshape(-1, WIN, 2))
        if not np.allclose(old_delta, np.array(previous['windows'])[:, (3, 6)], rtol=0, atol=1e-10):
            raise ValueError('original window results changed')
        gaps, cadence = packet_gaps(r, REF_START, GAP_END)
        corrected = remove_gaps(r, gaps)
        calibration = anchor(n, corrected)
        rs = REF_START + calibration['lag']
        aligned = corrected[rs:rs + length]
        result, nl, rl, delta = judge(native, aligned)
        # A deliberately wrong native gain must remain visible after compensation.
        wrong_level = levels((native.astype(float) * .8).reshape(-1, WIN, 2))
        gain_control = int(np.sum(np.abs(wrong_level - rl) > 1))
        if gain_control != delta.size:
            raise ValueError('gain-defect negative control escaped')
        checks = [dict(native_second=sec, **anchor(n, corrected, sec, 1, stride=3))
                  for sec in range(144, 180)]
        log = paths[3].read_text()
        begin_marker = re.search(r'spu-wav: begin cycle=(\d+)', log)
        end_marker = re.search(r'spu-wav: complete frames=(\d+) rate=44100 cycle=(\d+)', log)
        if begin_marker is None or end_marker is None:
            raise ValueError('missing reference capture clock markers')
        begin = int(begin_marker[1])
        frames, end = end_marker.groups()
        if (int(end) - begin) // 768 != int(frames) or int(frames) != len(r):
            raise ValueError('reference capture clock/count mismatch')
        _, interpreter = packet_gaps(cd(paths[2]), 199265, GAP_END, max_gap=8)
        # Number of missing samples over the same endpoints used in sndxa3's drift.
        endpoints = [(sec * RATE - OLD_ANCHOR + calibration['lag']) for sec in (144.5, 179.5)]
        counts = [int(np.searchsorted(gaps - np.arange(len(gaps)), p)) for p in endpoints]
        cadence['midpoint_gap_change'] = counts[1] - counts[0]
        cadence['midpoint_ppm'] = (counts[1] - counts[0]) / (35 * RATE) * 1e6
        accepted = not any(result['failed']) and not any(result['bands_failed'])
        summary = {'method': __doc__, 'numpy': np.__version__, 'hashes': hashes,
            'cadence': cadence, 'interpreter_cadence_control': interpreter,
            'capture_clock': {'begin_cycle': begin, 'end_cycle': int(end),
                              'frames': int(frames), 'cycles_per_frame': 768},
            'global_anchor': calibration, 'residual_lags': checks,
            'native_start_sample': ORIGIN + ns, 'corrected_reference_start': rs,
            'windows_per_channel': length // WIN, 'level': result,
            'original_failed': (np.abs(old_delta) > 1).sum(axis=0).tolist(),
            'gain_0_8_control_failed': gain_control, 'level_verdict': 'PASS' if accepted else 'FAIL',
            'start_scope': 'unchanged: drive path only; scene-to-command scheduling untested (+/-1 vblank)'}
        rows = ['native_start_s\tredux_original_start_sample\tchannel\tnative_dbfs\tredux_dbfs\tdelta_db']
        for i in range(length // WIN):
            pos = rs + i * WIN
            original_pos = pos + int(np.searchsorted(gaps - np.arange(len(gaps)), pos, side='right'))
            for c in (0, 1):
                rows.append(f'{(ORIGIN + ns + i * WIN) / RATE:.9f}\t{original_pos}\t{"LR"[c]}'
                            f'\t{nl[i,c]:.9f}\t{rl[i,c]:.9f}\t{delta[i,c]:.9f}')
        gap_rows = ['reference_sample\tpacket_boundary_phase'] + [f'{g}\t{int((g-i)%PACKET)}' for i, g in enumerate(gaps)]
        for path, value, suffix in ((destination, json.dumps(summary, indent=2), '.json'),
                                    (windows_path, '\n'.join(rows), '.tsv'),
                                    (gaps_path, '\n'.join(gap_rows), '.tsv')):
            with xa_ref.open_output(path, suffix) as stream:
                stream.write((value + '\n').encode())
        print(f'xa-drift-study: level {summary["level_verdict"]}; '
              f'RMS {int(sum(result["judged"]))-sum(result["failed"])}/{sum(result["judged"])}; '
              f'bands {42-sum(result["bands_failed"])}/42; {len(gaps)} packet gaps; '
              f'one anchor {calibration["lag"]:+d}; {destination}')
        return 0 if accepted else 1
    except (OSError, ValueError, KeyError, IndexError, xa_ref.XaError) as exc:
        print(f'xa-drift-study: setup error: {exc}')
        return 2


if __name__ == '__main__':
    raise SystemExit(main())
