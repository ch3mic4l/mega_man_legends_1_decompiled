"""tools/pc/wet_compare.py (D9 S20, R4's comparison) on synthetic WAVs: no recording."""
import importlib.util
import math
import random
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
