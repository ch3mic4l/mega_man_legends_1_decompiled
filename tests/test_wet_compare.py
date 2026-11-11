"""tools/pc/wet_compare.py (D9 S20, R4's comparison) on synthetic WAVs: no recording."""
import importlib.util
import math
import random
import re
import struct
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("wet_compare", ROOT / "tools/pc/wet_compare.py")
wc = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(wc)
RATE = wc.RATE


def signal(seconds, seed):
    """A burst train with a decaying tail: noise bursts every 0.25 s, so the envelope has one best alignment."""
    rng = random.Random(seed)
    out = []
    for i in range(round(seconds * RATE)):
        t = i / RATE
        level = 8000 * math.exp(-8 * (t % 0.25)) * (1 + (int(t / 0.25) * 7919 % 5) / 5)
        out.append(level * rng.uniform(-1, 1))
    return out


def write(path, left, right=None, rate=RATE):
    right = left if right is None else right
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(b"".join(struct.pack("<hh", max(-32768, min(32767, round(a))), max(-32768, min(32767, round(b))))
                               for a, b in zip(left, right)))


def setup(tmp_path, redux_fn):
    sig = signal(1.5, 1)
    native = [0.0] * RATE + sig + [0.0] * RATE           # the window at 1.0..2.5 s
    redux = [0.0] * round(0.37 * RATE) + redux_fn(sig) + [0.0] * RATE
    write(tmp_path / "n.wav", native)
    write(tmp_path / "r.wav", redux)
    return ["--native", str(tmp_path / "n.wav"), "--redux", str(tmp_path / "r.wav"), "--start", "1.0", "--end", "2.5"]


def test_same_audio_at_another_moment_passes(tmp_path, capsys):
    assert wc.main(setup(tmp_path, lambda s: s)) == 0
    assert "Redux 0.370 s" in capsys.readouterr().out


def test_a_level_error_fails(tmp_path):
    assert wc.main(setup(tmp_path, lambda s: [x * 10 ** (1.5 / 20) for x in s])) == 1


def test_a_missing_treble_fails_the_bands(tmp_path, capsys):
    def lowpass(s):
        out, y = [], 0.0
        for x in s:
            y += 0.08 * (x - y)
            out.append(y)
        return out
    assert wc.main(setup(tmp_path, lowpass)) == 1
    assert "outside: " in capsys.readouterr().out


def test_skip_and_setup_errors(tmp_path):
    args = setup(tmp_path, lambda s: s)
    assert wc.main(["--native", str(tmp_path / "n.wav"), "--redux", str(tmp_path / "x.wav"), "--start", "0", "--end", "1"]) == 0
    assert wc.main(["--native", str(tmp_path / "n.wav"), "--redux", str(tmp_path / "x.wav"), "--start", "0", "--end", "1",
                    "--require"]) == 1
    write(tmp_path / "r.wav", [0.0] * RATE, rate=48000)
    assert wc.main(args) == 2


def test_opposite_phase_channels_pass(tmp_path, capsys):
    """(x, -x) in both: the bands are taken per channel, so the opposite phases do not cancel (a mono sum gave infinite bands)."""
    sig = signal(1.5, 1)
    neg = [-x for x in sig]
    write(tmp_path / "n.wav", [0.0] * RATE + sig + [0.0] * RATE, [0.0] * RATE + neg + [0.0] * RATE)
    write(tmp_path / "r.wav", [0.0] * round(0.37 * RATE) + sig + [0.0] * RATE, [0.0] * round(0.37 * RATE) + neg + [0.0] * RATE)
    assert wc.main(["--native", str(tmp_path / "n.wav"), "--redux", str(tmp_path / "r.wav"), "--start", "1.0", "--end", "2.5"]) == 0
    out = capsys.readouterr().out
    assert "bands 100 Hz..10 kHz, L: 21/21" in out and "bands 100 Hz..10 kHz, R: 21/21" in out


def tail_args(tmp_path, amplitude):
    """The native window runs 0.5 s past the burst train into a noise tail of this amplitude; Redux is silent there."""
    sig = signal(1.5, 1)
    rng = random.Random(2)
    tail = [amplitude * rng.uniform(-1, 1) for _ in range(RATE // 2)]
    write(tmp_path / "n.wav", [0.0] * RATE + sig + tail + [0.0] * RATE)
    write(tmp_path / "r.wav", [0.0] * round(0.37 * RATE) + sig + [0.0] * RATE)
    return ["--native", str(tmp_path / "n.wav"), "--redux", str(tmp_path / "r.wav"), "--start", "1.0", "--end", "3.0"]


def test_a_native_tail_above_the_floor_into_reference_silence_fails(tmp_path, capsys):
    # uniform noise of amplitude 100: RMS 100/sqrt(3)/32768, about -55 dBFS, 5 dB above the -60 dBFS floor
    assert wc.main(tail_args(tmp_path, 100)) == 1
    out = capsys.readouterr().out
    assert "Redux 0.370 s" in out
    assert "40 windows judged, 30 within +-1 dB" in out          # 2 x 15 burst windows pass, the 2 x 5 tail windows fail
    m = re.search(r"10 with native above the floor against Redux below it \(fail\), native (-[\d.]+)\.\.(-[\d.]+) dBFS", out)
    assert m and -56 < float(m[1]) <= float(m[2]) < -54
    assert "bands 100 Hz..10 kHz, L: 21/21" in out               # the long-term bands alone would let it through


def test_a_native_tail_just_above_the_floor_into_reference_silence_fails(tmp_path, capsys):
    # amplitude 60: RMS 60/sqrt(3)/32768, about -59.5 dBFS, 0.5 dB above the floor. Clamping both levels to the floor (r2)
    # judged it +0.5 dB and passed; native above the floor against a reference below it fails whatever the difference.
    assert wc.main(tail_args(tmp_path, 60)) == 1
    out = capsys.readouterr().out
    assert "40 windows judged, 30 within +-1 dB" in out
    m = re.search(r"10 with native above the floor against Redux below it \(fail\), native (-[\d.]+)\.\.(-[\d.]+) dBFS", out)
    assert m and -60 < float(m[1]) <= float(m[2]) < -59
    assert "bands 100 Hz..10 kHz, L: 21/21" in out and "bands 100 Hz..10 kHz, R: 21/21" in out
    assert out.rstrip().endswith("wet-compare: FAIL (native 1..3 s)")


def test_a_native_tail_below_the_floor_is_not_judged(tmp_path, capsys):
    # amplitude 10: about -75 dBFS, both below the floor
    assert wc.main(tail_args(tmp_path, 10)) == 0
    out = capsys.readouterr().out
    assert "10 with both below the floor" in out and "native above the floor" not in out
