#!/usr/bin/env python3
"""D9 S20: the wet audio, pc_game's WAV against recording R4 (Redux's audio output), with the tolerances ruled 2026-11-10
(docs/sound-d9-reverb.md, "Wet audio: what R4's comparison runs").

  wet_compare.py --redux WAV [--redux-json PATH] --native WAV
    (--jingle-trace LOG | --jingle-key-sample SAMPLE | --start SEC --end SEC)
    [--no-cadence-scale] [--floor DB] [--realign-ms MS] [--require]

S20 uses ten seconds starting at the first jingle key-on sample in the native WAV. For a diagnostic window, use
--start SEC --end SEC instead. The native window is found in the Redux recording by the best normalized correlation
of the 10 ms RMS envelopes. S20 stretches the reference time from that anchor by the native/Redux vblank period ratio
(R-Q5). --no-cadence-scale compares the original reference, as does the fixed-window diagnostic. Then, per channel:
- RMS per 100 ms window within +-1 dB, under an absolute floor (--floor, -60 dBFS). A window where both levels are below
  the floor is counted, not judged. A window with the native level at or above the floor and the reference below it fails,
  whatever the difference (a native tail where Redux has stopped; -59.8 dBFS against digital silence fails). A window with
  the reference at or above the floor is judged within +-1 dB, a native level below the floor counting as the floor;
- the long-term spectrum (Welch, Hann, 8,192 points, half overlap) of each channel on its own (a mono sum would cancel
  opposite-phase content) within +-3 dB in each third-octave band from 100 Hz to 10 kHz (the 21 IEC nominal centres, band
  edges at centre * 2^(+-1/6)); a band with no power in both inputs counts as equal, in one only as a failure.
No level normalisation: R4 must be recorded at unity gain (Redux's volume and the monitored sink at 100 %); the mean level
difference is printed so a gain error shows as one constant offset.

--realign-ms is a recording diagnostic: each 100 ms RMS window gets one common stereo lag, in 10 ms steps within the
requested radius of the global alignment, chosen by envelope correlation over up to 1 s of surrounding native audio.
Constant envelopes retain the global lag. Both channels use the same lag, with no per-window stretch or gain correction.
The long-term bands still use the globally aligned segment, without splicing locally shifted windows. The local
RMS result is printed separately; the final verdict and exit code always use the global RMS and bands. Local alignment can
select different content and cannot recover dropped samples, so its result is not S20 acceptance.

Both WAVs: 16-bit PCM, stereo, 44,100 Hz (record R4 with `pw-record --rate 44100 --channels 2 --format s16`).
--redux-json checks that libsnd.json records terminal readback and binds the selected Redux WAV by SHA-256.
Absent files or rejected provenance are a SKIP (exit 0), with --require a FAIL (exit 1).
Last line `wet-compare: PASS|FAIL|SKIP (...)`; exit 0 pass/skip, 1 fail,
2 a setup error (other format, window outside the file). Figures only; the recordings stay under build/.
"""
import argparse
import cmath
import hashlib
import json
import math
import re
import struct
import sys
import wave
from pathlib import Path

import numpy as np

RATE = 44100
ENV = 441                # 10 ms
WIN = 4410               # 100 ms
RMS_DB = 1.0
BAND_DB = 3.0
NFFT = 8192
CENTRES = (100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000,
           10000)
# Native and measured Redux vblank CPU cycles (docs/pc-port/boot-rung-ram-comparison.md:249,
# docs/sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1, R-Q5, 2026-11-29).
NATIVE_VBLANK_CYCLES, REDUX_VBLANK_CYCLES = 564_480, 564_398


class Setup(Exception):
    pass


def jingle_key_sample(lines):
    """Find the opening game-over SEP notes and confirm their queued KON."""
    play = re.compile(r"pc_game: snd call vblank=(\d+) tick=\d+ in=0 SsSepPlay 0 0 1 1$")
    scene = re.compile(r"pc_game: main state 9 step 3 at pass=\d+ cd=\d+ since=\d+ vblank=(\d+) "
                       r"stage=0 window=0x00000013$")
    note = re.compile(r"hist-note: sample=\d+ vblank=\d+ tick=(\d+) voice=(\d+) access=0 sequence=0 "
                      r"channel=(\d+) program=(\d+) tone=(\d+) key=(\d+) velocity=(\d+) ")
    kon = re.compile(r"hist-kon: sample=(\d+) vblank=\d+ tick=(\d+) mask=(\d+) ")
    opening = [(1, 1, 0, 36, 127), (1, 1, 1, 48, 127), (2, 2, 0, 55, 64)]
    play_vblank = None
    started = False
    note_tick = None
    notes = []
    voices = set()
    for line in lines:
        if match := play.match(line.rstrip()):
            if started:
                raise Setup("game-over SEP restarted before its opening KON")
            play_vblank = match[1]
        if match := scene.match(line.rstrip()):
            started = started or match[1] == play_vblank
        if not started:
            continue
        if match := note.match(line):
            tick, voice, *fields = map(int, match.groups())
            if (note_tick is not None and tick != note_tick) or not 0 <= voice < 24 or voice in voices:
                raise Setup("invalid game-over SEP opening note group")
            note_tick = tick
            notes.append(tuple(fields))
            voices.add(voice)
        if (match := kon.match(line)) and note_tick is not None:
            sample, tick, mask = map(int, match.groups())
            if tick == note_tick and notes == opening and mask == sum(1 << voice for voice in voices):
                return sample
            raise Setup("game-over SEP opening notes do not match their KON")
    raise Setup("game-over SEP opening KON missing from the native trace")


def read_wav(path, stream=None):
    """(left, right) as lists of ints."""
    with wave.open(str(path) if stream is None else stream) as w:
        if (w.getnchannels(), w.getsampwidth(), w.getframerate()) != (2, 2, RATE):
            raise Setup(f"{path}: {w.getnchannels()} ch, {8 * w.getsampwidth()} bit, {w.getframerate()} Hz; needs 2 ch, "
                        f"16 bit, {RATE} Hz")
        data = w.readframes(w.getnframes())
    s = struct.unpack(f"<{len(data) // 2}h", data)
    return list(s[0::2]), list(s[1::2])


def scale_reference(redux, anchor, start, stop):
    """Resample [start, stop) output frames relative to the selected raw Redux anchor."""
    source, phase = np.divmod(np.arange(start, stop, dtype=np.int64) * REDUX_VBLANK_CYCLES,
                              NATIVE_VBLANK_CYCLES)
    source += anchor
    fraction = phase / NATIVE_VBLANK_CYCLES
    # 32-tap Hann-windowed sinc. Extend the endpoints and preserve DC gain at each phase.
    radius = 16
    first = max(0, int(source[0]) - radius + 1)
    last = min(len(redux[0]), int(source[-1]) + radius + 1)
    pcm = np.array([channel[first:last] for channel in redux])
    output = np.zeros((2, len(source)))
    gain = np.zeros(len(source))
    for tap in range(1 - radius, radius + 1):
        distance = tap - fraction
        weight = np.sinc(distance) * (0.5 + 0.5 * np.cos(np.pi * distance / radius))
        index = np.clip(source + tap - first, 0, last - first - 1)
        output += pcm[:, index] * weight
        gain += weight
    left, right = (output / gain).tolist()
    return left, right


def envelope(left, right):
    n = min(len(left), len(right)) // ENV
    return [math.sqrt(sum(left[i] ** 2 + right[i] ** 2 for i in range(k * ENV, (k + 1) * ENV)) / (2 * ENV)) for k in range(n)]


def align(native_env, redux_env):
    """(best offset in envelope frames, its normalized correlation)."""
    n = len(native_env)
    mean = sum(native_env) / n
    a = [x - mean for x in native_env]
    na = math.sqrt(sum(x * x for x in a)) or 1.0
    best = (0, -2.0)
    for off in range(len(redux_env) - n + 1):
        seg = redux_env[off:off + n]
        m = sum(seg) / n
        b = [x - m for x in seg]
        nb = math.sqrt(sum(x * x for x in b)) or 1.0
        r = sum(x * y for x, y in zip(a, b)) / (na * nb)
        if r > best[1]:
            best = (off, r)
    return best


def local_lags(native_env, redux_env, off, frames, radius):
    """(lag in ENV bins, correlation) per complete WIN. Prefer the global lag on ties or constant context."""
    out = []
    for k in range(frames // WIN):
        centre = k * (WIN // ENV)
        lo, hi = max(0, centre - 45), min(len(native_env), centre + 55)
        context = native_env[lo:hi]
        mean = sum(context) / len(context)
        a = [x - mean for x in context]
        norm = math.sqrt(sum(x * x for x in a))
        best = (0, 0.0 if norm == 0 else -2.0)
        if norm:
            for lag in sorted(range(-radius, radius + 1), key=lambda x: (abs(x), x)):
                pos = off + lo + lag
                window = (off + centre + lag) * ENV
                if pos < 0 or pos + len(context) > len(redux_env) or window < 0 or window + WIN > len(redux_env) * ENV:
                    continue
                b = redux_env[pos:pos + len(context)]
                bm = sum(b) / len(b)
                b = [x - bm for x in b]
                bn = math.sqrt(sum(x * x for x in b))
                r = sum(x * y for x, y in zip(a, b)) / (norm * bn) if bn else 0.0
                if r > best[1] + 1e-12:
                    best = (lag, r)
        out.append(best)
    return out


def db(x):
    return 20 * math.log10(x) if x > 0 else -math.inf


def rms(xs):
    return math.sqrt(sum(x * x for x in xs) / len(xs)) / 32768.0


def fft(x):
    n = len(x)
    j = 0
    a = list(x)
    for i in range(1, n):
        bit = n >> 1
        while j & bit:
            j ^= bit
            bit >>= 1
        j |= bit
        if i < j:
            a[i], a[j] = a[j], a[i]
    size = 2
    while size <= n:
        w = cmath.exp(-2j * math.pi / size)
        for start in range(0, n, size):
            t = 1
            for k in range(size // 2):
                u, v = a[start + k], a[start + k + size // 2] * t
                a[start + k], a[start + k + size // 2] = u + v, u - v
                t *= w
        size *= 2
    return a


def spectrum(samples):
    """Welch power per bin (0..NFFT/2) of one channel."""
    hann = [0.5 - 0.5 * math.cos(2 * math.pi * i / NFFT) for i in range(NFFT)]
    acc = [0.0] * (NFFT // 2 + 1)
    frames = 0
    for start in range(0, len(samples) - NFFT + 1, NFFT // 2):
        f = fft([samples[start + i] * hann[i] for i in range(NFFT)])
        for k in range(NFFT // 2 + 1):
            acc[k] += abs(f[k]) ** 2
        frames += 1
    if frames == 0:
        raise Setup(f"the window is shorter than {NFFT} samples")
    return [x / frames for x in acc]


def bands(power):
    out = []
    for c in CENTRES:
        lo, hi = c * 2 ** (-1 / 6), c * 2 ** (1 / 6)
        p = sum(power[k] for k in range(len(power)) if lo <= k * RATE / NFFT < hi)
        out.append(p)
    return out


def compare_rms(nat, redux, rs, floor, lags=()):
    """(inside, judged, detail line) for global or locally shifted RMS windows."""
    diffs, judged, inside, quiet, tails = [], 0, 0, 0, []
    for ch in (0, 1):
        for k in range(0, len(nat[ch]) - WIN + 1, WIN):
            pos = rs + k + (lags[k // WIN][0] * ENV if lags else 0)
            a, b = db(rms(nat[ch][k:k + WIN])), db(rms(redux[ch][pos:pos + WIN]))
            if a < floor and b < floor:
                quiet += 1
                continue
            judged += 1
            if b < floor:                           # native at or above the floor, reference below it: a fail, no tolerance
                tails.append(a)
                continue
            d = max(a, floor) - b                   # a native level below the floor counts as the floor
            diffs.append(d)
            inside += abs(d) <= RMS_DB
    if judged:
        line = f"RMS per 100 ms (native - Redux, floor {floor:g} dBFS): {judged} windows judged, {inside} within +-{RMS_DB:g} dB"
        if diffs:
            line += f", {min(diffs):+.2f}..{max(diffs):+.2f} dB, mean {sum(diffs) / len(diffs):+.2f} dB"
        line += f"; {quiet} with both below the floor"
        if tails:
            line += (f"; {len(tails)} with native above the floor against Redux below it (fail), native "
                     f"{min(tails):.2f}..{max(tails):.2f} dBFS")
    else:
        line = f"RMS per 100 ms: no window above {floor:g} dBFS in either"
    return inside, judged, line


def compare(redux, native, start, end, floor, realign_ms=0, *, cadence_scale=False):
    """(global_ok, lines), including optional local RMS diagnostics."""
    if not all(math.isfinite(x) for x in (start, end, floor, realign_ms)) or not 0 <= realign_ms <= 1000:
        raise Setup("start, end and floor must be finite; --realign-ms must be finite and in 0..1000")
    s, e = round(start * RATE), round(end * RATE)
    if not 0 <= s < e <= len(native[0]):
        raise Setup(f"window {start}..{end} s outside the native WAV ({len(native[0]) / RATE:.2f} s)")
    nat = (native[0][s:e], native[1][s:e])
    ne, re = envelope(*nat), envelope(*redux)
    if not ne or len(re) < len(ne):
        raise Setup("Redux WAV is shorter than the native window, or the window is shorter than 10 ms")
    off, r = align(ne, re)
    rs = off * ENV
    frames = e - s
    lines = [f"aligned: native {start:.3f} s = Redux {rs / RATE:.3f} s (envelope correlation {r:.3f})"]
    available = len(redux[0]) - rs
    radius = math.floor(realign_ms / 10)
    if cadence_scale:
        available = (available - 1) * NATIVE_VBLANK_CYCLES // REDUX_VBLANK_CYCLES + 1
    if frames > available:
        raise Setup("the aligned window runs past the Redux WAV")
    if cadence_scale:
        lines.append(f"Redux reference cadence: stretched {NATIVE_VBLANK_CYCLES}/{REDUX_VBLANK_CYCLES} from the anchor")
        lead = min(radius, off) * ENV
        redux = scale_reference(redux, rs, -lead, min(frames + radius * ENV, available))
        rs, off = lead, lead // ENV
        if realign_ms:
            re = envelope(*redux)
    rdx = (redux[0][rs:rs + frames], redux[1][rs:rs + frames])
    lags = local_lags(ne, re, off, frames, radius) if realign_ms else []
    if lags:
        lines.append(f"local alignment diagnostic: radius {realign_ms:g} ms, grid 10 ms, context up to 1 s; "
                     f"lags {min(x[0] for x in lags) * 10:+d}..{max(x[0] for x in lags) * 10:+d} ms, "
                     f"correlation {min(x[1] for x in lags):.3f}..{max(x[1] for x in lags):.3f}; "
                     "same lag for L/R; bands retain global alignment; not S20 acceptance")
        lines.append(f"local alignment quality: {sum(abs(lag) == radius for lag, _ in lags) if radius else 0}/{len(lags)} "
                     f"at search boundary; {sum(r < 0.8 for _, r in lags)}/{len(lags)} contexts below correlation 0.8 "
                     "(includes quiet contexts)")
    inside, judged, line = compare_rms(nat, redux, rs, floor)
    lines.append(line)
    ok = judged > 0 and inside == judged
    if realign_ms:
        local_inside, local_judged, local_line = compare_rms(nat, redux, rs, floor, lags)
        lines.append("local " + local_line)
        lines.append(f"local alignment result: {local_inside}/{local_judged} within ±{RMS_DB:g} dB "
                     f"(±{realign_ms:g} ms; diagnostic, not S20 acceptance)")
    for ch, name in ((0, "L"), (1, "R")):
        pn, pr = bands(spectrum(nat[ch])), bands(spectrum(rdx[ch]))
        bd = [0.0 if a == 0 and b == 0 else 10 * math.log10(a / b) if a > 0 and b > 0 else math.copysign(math.inf, a - b)
              for a, b in zip(pn, pr)]
        bad = [f"{c} Hz {d:+.1f}" for c, d in zip(CENTRES, bd) if not abs(d) <= BAND_DB]
        lines.append(f"third-octave bands 100 Hz..10 kHz, {name}: {len(CENTRES) - len(bad)}/{len(CENTRES)} within "
                     f"+-{BAND_DB:g} dB, {min(bd):+.2f}..{max(bd):+.2f} dB" + (f"; outside: {', '.join(bad)}" if bad else ""))
        ok &= not bad
    return ok, lines


def redux_reference_problem(path, wav):
    """Check the provenance against the open WAV that will be compared."""
    try:
        doc = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return "absent Redux JSON"
    except (OSError, ValueError):
        return "unreadable or invalid Redux JSON"
    reference = doc.get("s20_reference") if isinstance(doc, dict) else None
    if not isinstance(reference, dict):
        return "absent S20 reference record in Redux JSON"
    if reference.get("terminal_readback") is not True:
        return "S20 reference terminal_readback is not true"
    if reference.get("wav_sha256") != hashlib.file_digest(wav, "sha256").hexdigest():
        return "S20 reference wav_sha256 does not match the Redux WAV"
    wav.seek(0)
    return None


def unavailable(reason, require):
    word = "FAIL" if require else "SKIP"
    print(f"wet-compare: {word} ({reason})")
    return 1 if require else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--redux", type=Path, required=True)
    ap.add_argument("--redux-json", type=Path, help="verify the S20 reference and WAV SHA-256 in this libsnd.json")
    ap.add_argument("--native", type=Path, required=True)
    window = ap.add_mutually_exclusive_group(required=True)
    window.add_argument("--jingle-key-sample", type=int, help="first jingle key-on in the native WAV, a zero-based sample index")
    window.add_argument("--jingle-trace", type=Path, help="select the first game-over jingle key-on from the native sound trace")
    window.add_argument("--start", type=float, help="diagnostic native window start, seconds")
    ap.add_argument("--end", type=float, help="diagnostic native window end, seconds (requires --start)")
    ap.add_argument("--floor", type=float, default=-60.0, help="absolute floor, dBFS: windows with both below it are not judged; native at or above it against Redux below it fails")
    ap.add_argument("--require", action="store_true", help="absent files or rejected provenance fail instead of skipping")
    ap.add_argument("--no-cadence-scale", action="store_true", help="compare the S20 window with the unscaled Redux WAV")
    ap.add_argument("--realign-ms", type=float, default=0, help="diagnostic local RMS alignment radius, 0..1000 ms; 10 ms grid, 1 s context; bands stay globally aligned")
    a = ap.parse_args(argv)
    if (a.start is None) != (a.end is None):
        ap.error("--start and --end must be used together")
    if a.jingle_key_sample is not None and a.jingle_key_sample < 0:
        ap.error("--jingle-key-sample must be nonnegative")
    missing = [str(p) for p in (a.redux, a.native) if not p.is_file()]
    if missing:
        return unavailable(f"absent: {', '.join(missing)}; R4 is the user's recording, docs/sound-d9-plan.md", a.require)
    try:
        redux = None
        if a.redux_json is not None:
            with a.redux.open("rb") as wav:
                problem = redux_reference_problem(a.redux_json, wav)
                if problem:
                    return unavailable(problem, a.require)
                redux = read_wav(a.redux, wav)
        native = read_wav(a.native)
        start, end = a.start, a.end
        key_sample = a.jingle_key_sample
        if a.jingle_trace is not None:
            with a.jingle_trace.open() as trace:
                key_sample = jingle_key_sample(trace)
        if key_sample is not None:
            stop_sample = key_sample + 10 * RATE
            if stop_sample > len(native[0]):
                raise Setup(f"jingle window [{key_sample}, {stop_sample}) is outside the native WAV "
                            f"({len(native[0])} samples)")
            start, end = key_sample / RATE, stop_sample / RATE
            print(f"jingle window: native samples [{key_sample}, {stop_sample}) ({start:.9f}..{end:.9f} s)")
        if redux is None:
            redux = read_wav(a.redux)
        ok, lines = compare(redux, native, start, end, a.floor, a.realign_ms,
                            cadence_scale=key_sample is not None and not a.no_cadence_scale)
    except (Setup, OSError, wave.Error) as e:
        print(f"wet-compare: setup error: {e}")
        return 2
    for line in lines:
        print(line)
    print(f"wet-compare: {'PASS' if ok else 'FAIL'} (native {start:g}..{end:g} s)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
