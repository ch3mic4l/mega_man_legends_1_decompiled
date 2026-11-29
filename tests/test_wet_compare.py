"""tools/pc/wet_compare.py (D9 S20, R4's comparison) on synthetic WAVs: no recording."""
import hashlib
import importlib.util
import json
import math
import random
import re
import struct
import wave
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("wet_compare", ROOT / "tools/pc/wet_compare.py")
wc = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(wc)
RATE = wc.RATE


def test_s20_acceptance_constants():
    assert (wc.RATE, wc.ENV, wc.WIN) == (44100, 441, 4410)
    assert (wc.RMS_DB, wc.BAND_DB, wc.NFFT) == (1.0, 3.0, 8192)
    assert wc.CENTRES == (100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000, 1250, 1600,
                          2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000)


@pytest.mark.parametrize("cadence_scale", [False, True])
def test_s20_cadence_aligns_tick_events(monkeypatch, cadence_scale):
    anchor = 2 * wc.ENV
    ticks = (10, 100, 450, 550)
    redux_events = [round(tick * 564398 / 768) for tick in ticks]
    native_events = [tick * 735 for tick in ticks]
    redux = [0] * (anchor + 10 * RATE)
    native = [0] * (10 * RATE)
    for event in redux_events:
        redux[anchor + event] = 10000
    for event in native_events:
        native[event] = 10000

    # Hold the envelope anchor fixed and inspect the samples the comparison scores.
    monkeypatch.setattr(wc, "align", lambda *_: (anchor // wc.ENV, 1.0))
    scored_reference = []
    compare_rms = wc.compare_rms

    def record_rms(nat, reference, start, floor, lags=()):
        scored_reference.append(tuple(channel[start:start + len(nat[0])] for channel in reference))
        return compare_rms(nat, reference, start, floor, lags)

    redux_stereo = (redux, [-x for x in redux])
    monkeypatch.setattr(wc, "compare_rms", record_rms)
    wc.compare(redux_stereo, (native, native), 0, 10, -60, cadence_scale=cadence_scale)
    [(left, right)] = scored_reference

    for expected, drift in zip(native_events, (1, 11, 48, 59)):
        peak = max(range(expected - drift - 2, expected + 3), key=left.__getitem__)
        if cadence_scale:
            assert abs(peak - expected) <= 1
        else:
            assert peak == expected - drift
        assert left[peak] > 6000
        assert right[peak] == -left[peak]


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


@pytest.mark.parametrize("require", [False, True])
@pytest.mark.parametrize(("case", "reason"), [
    ("match", None),
    ("mismatch", "S20 reference wav_sha256 does not match the Redux WAV"),
    ("absent-digest", "S20 reference wav_sha256 does not match the Redux WAV"),
    ("readback-false", "S20 reference terminal_readback is not true"),
    ("readback-integer", "S20 reference terminal_readback is not true"),
    ("absent-record", "absent S20 reference record in Redux JSON"),
    ("absent-json", "absent Redux JSON"),
    ("invalid-json", "unreadable or invalid Redux JSON"),
])
def test_redux_reference_provenance(tmp_path, capsys, require, case, reason):
    args = setup(tmp_path, lambda s: s)
    wav = tmp_path / "r.wav"
    record = tmp_path / "libsnd.json"
    reference = {"terminal_readback": True, "wav_sha256": hashlib.sha256(wav.read_bytes()).hexdigest()}
    if case == "mismatch":
        write(wav, [0, 1])
    if case == "absent-digest":
        del reference["wav_sha256"]
    if case == "readback-false":
        reference["terminal_readback"] = False
    if case == "readback-integer":
        reference["terminal_readback"] = 1
    if case != "absent-json":
        doc = {} if case == "absent-record" else {"s20_reference": reference}
        record.write_text("{" if case == "invalid-json" else json.dumps(doc))

    rc = wc.main([*args, "--redux-json", str(record), *(["--require"] if require else [])])
    lines = capsys.readouterr().out.splitlines()
    if reason is None:
        assert rc == 0 and lines[-1] == "wet-compare: PASS (native 1..2.5 s)"
    else:
        verdict = "FAIL" if require else "SKIP"
        assert rc == int(require)
        assert lines == [f"wet-compare: {verdict} ({reason})"]


@pytest.mark.parametrize("opt_out", [False, True])
def test_jingle_window_start_duration_and_cadence(tmp_path, monkeypatch, capsys, opt_out):
    key = 1723  # Deliberately off the 10 ms and vblank grids.
    wav = tmp_path / "r.wav"
    native_wav = tmp_path / "n.wav"
    record = tmp_path / "libsnd.json"
    write(wav, [1000, 2000])
    native_wav.touch()
    original = wav.read_bytes()
    record.write_text(json.dumps({"s20_reference": {
        "terminal_readback": True, "wav_sha256": hashlib.sha256(original).hexdigest(),
    }}))
    args = ["--native", str(native_wav), "--redux", str(wav), "--redux-json", str(record),
            "--jingle-key-sample", str(key), "--require"]
    samples = range(key + 10 * RATE)
    read_wav = wc.read_wav
    monkeypatch.setattr(wc, "read_wav", lambda path, stream=None:
                        (samples, samples) if path == native_wav else read_wav(path, stream))

    def check_window(redux, native, start, end, floor, realign_ms, *, cadence_scale):
        assert round(start * RATE) == key
        assert round(end * RATE) == key + 10 * RATE
        assert floor == -60
        assert realign_ms == 0
        assert cadence_scale is not opt_out
        assert redux == ([1000, 2000], [1000, 2000])
        return True, []

    monkeypatch.setattr(wc, "compare", check_window)
    assert wc.main(args + (["--no-cadence-scale"] if opt_out else [])) == 0
    assert wav.read_bytes() == original
    assert "native samples [1723, 442723)" in capsys.readouterr().out


def test_jingle_window_requires_the_full_tail(tmp_path, capsys):
    args = setup(tmp_path, lambda s: s)[:-4] + ["--jingle-key-sample", "1723"]
    assert wc.main(args) == 2
    assert "jingle window [1723, 442723) is outside the native WAV" in capsys.readouterr().out


JINGLE_TRACE = """\
pc_game: snd call vblank=10 tick=10 in=0 SsSepPlay 0 0 1 1
hist-kon: sample=10 vblank=11 tick=10 mask=7 eon=0
pc_game: snd call vblank=12 tick=12 in=0 SsSepPlay 0 0 1 1
pc_game: main state 9 step 3 at pass=6 cd=1 since=2 vblank=12 stage=0 window=0x00000013
hist-kon: sample=988 vblank=13 tick=12 mask=7 eon=0
hist-note: sample=988 vblank=13 tick=13 voice=3 access=0 sequence=0 channel=1 program=1 tone=0 key=36 velocity=127 mode=4
hist-note: sample=988 vblank=13 tick=13 voice=4 access=0 sequence=0 channel=1 program=1 tone=1 key=48 velocity=127 mode=4
hist-note: sample=988 vblank=13 tick=13 voice=5 access=0 sequence=0 channel=2 program=2 tone=0 key=55 velocity=64 mode=4
hist-kon: sample=1723 vblank=14 tick=13 mask=56 eon=0
hist-kon: sample=2458 vblank=15 tick=14 mask=24 eon=0
"""


def test_jingle_trace_selects_the_first_game_over_key_group(tmp_path, monkeypatch, capsys):
    trace = tmp_path / "trace.log"
    trace.write_text(JINGLE_TRACE)
    paths = [tmp_path / name for name in ("n.wav", "r.wav")]
    for path in paths:
        path.touch()
    samples = range(1723 + 10 * RATE)
    monkeypatch.setattr(wc, "read_wav", lambda path: (samples, samples))
    monkeypatch.setattr(wc, "compare", lambda *args, **kwargs: (kwargs["cadence_scale"], []))
    assert wc.main(["--native", str(paths[0]), "--redux", str(paths[1]), "--jingle-trace", str(trace)]) == 0
    assert "native samples [1723, 442723)" in capsys.readouterr().out


@pytest.mark.parametrize("trace", [
    JINGLE_TRACE.replace("step 3", "step 2"),
    JINGLE_TRACE.replace("tick=13 mask=56", "tick=13 mask=7"),
    JINGLE_TRACE.replace("key=55", "key=54"),
    JINGLE_TRACE.split("hist-kon: sample=1723")[0],
])
def test_jingle_trace_rejects_unconfirmed_opening(trace):
    with pytest.raises(wc.Setup, match="game-over SEP opening"):
        wc.jingle_key_sample(trace.splitlines())


def test_jingle_trace_rejects_restart_before_opening_kon():
    restart = "pc_game: snd call vblank=13 tick=13 in=0 SsSepPlay 0 0 1 1"
    trace = JINGLE_TRACE.replace("hist-kon: sample=988", f"{restart}\nhist-kon: sample=988")
    with pytest.raises(wc.Setup, match="game-over SEP restarted before its opening KON"):
        wc.jingle_key_sample(trace.splitlines())


def test_jingle_trace_rejects_duplicate_opening_voice():
    # Keep the three opening notes and match the KON mask to the distinct voices 3 and 5.
    trace = JINGLE_TRACE.replace("voice=4", "voice=3").replace("tick=13 mask=56", "tick=13 mask=40")
    with pytest.raises(wc.Setup, match="invalid game-over SEP opening note group"):
        wc.jingle_key_sample(trace.splitlines())


def test_jingle_trace_rejects_mixed_opening_note_ticks():
    trace = JINGLE_TRACE.replace("tick=13 voice=5", "tick=14 voice=5")
    with pytest.raises(wc.Setup, match="^invalid game-over SEP opening note group$"):
        wc.jingle_key_sample(trace.splitlines())


@pytest.mark.parametrize("window_args", [
    ["--jingle-key-sample", "-1"],
    ["--jingle-key-sample", "0", "--start", "0", "--end", "10"],
    ["--jingle-key-sample", "0", "--end", "10"],
    ["--jingle-key-sample", "0", "--jingle-trace", "trace"],
    ["--start", "0"],
])
def test_invalid_window_options_are_rejected(window_args):
    with pytest.raises(SystemExit) as exc:
        wc.main(["--native", "n.wav", "--redux", "r.wav", *window_args])
    assert exc.value.code == 2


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


def timing_step_args(tmp_path):
    # Two separate phrases: the recording delays the second by 100 ms. Neither one global lag nor a gain change fixes it.
    a, b, quiet = signal(1, 7), signal(1, 8), [0] * RATE
    native = a + quiet + b + quiet
    redux = a + quiet + [0] * (RATE // 10) + b + quiet[:9 * RATE // 10]
    write(tmp_path / "n.wav", native, [-x for x in native])
    write(tmp_path / "r.wav", redux, [-x for x in redux])
    return ["--native", str(tmp_path / "n.wav"), "--redux", str(tmp_path / "r.wav"), "--start", "0", "--end", "4"]


def test_local_alignment_recovers_a_timing_step_without_changing_bands(tmp_path, capsys):
    args = timing_step_args(tmp_path)
    assert wc.main(args) == 1
    original = capsys.readouterr().out
    assert wc.main(args + ["--realign-ms", "200"]) == 1
    out = capsys.readouterr().out
    assert "local alignment result: 40/40 within ±1 dB (±200 ms; diagnostic, not S20 acceptance)" in out.splitlines()
    assert "lags +0..+100 ms" in out and "not S20 acceptance" in out
    assert [s for s in out.splitlines() if s.startswith("RMS per")] == [
        s for s in original.splitlines() if s.startswith("RMS per")]
    assert [s for s in out.splitlines() if s.startswith("third-octave")] == [
        s for s in original.splitlines() if s.startswith("third-octave")]
    assert out.splitlines()[-1] == original.splitlines()[-1] == "wet-compare: FAIL (native 0..4 s)"


def test_a_realigned_global_failure_never_prints_pass(tmp_path, capsys):
    assert wc.main(timing_step_args(tmp_path) + ["--realign-ms", "200"]) == 1
    lines = capsys.readouterr().out.splitlines()
    # Even when every locally aligned RMS window passes, callers must see the global failure.
    assert "local alignment result: 40/40 within ±1 dB (±200 ms; diagnostic, not S20 acceptance)" in lines
    assert not any("wet-compare: PASS" in line for line in lines)
    assert lines[-1] == "wet-compare: FAIL (native 0..4 s)"


def test_local_alignment_preserves_a_gain_failure(tmp_path, capsys):
    args = setup(tmp_path, lambda s: [x * 10 ** (4 / 20) for x in s])
    assert wc.main(args + ["--realign-ms", "200"]) == 1
    out = capsys.readouterr().out
    assert "mean -4.00 dB" in out
    assert "local alignment result: 0/30 within ±1 dB (±200 ms; diagnostic, not S20 acceptance)" in out.splitlines()
    assert out.splitlines()[-1] == "wet-compare: FAIL (native 1..2.5 s)"


def test_local_alignment_limits_edges_ties_and_negative_lags():
    rng = random.Random(17)
    env = [rng.uniform(1, 10) for _ in range(100)]
    lags = wc.local_lags(env, [0] * 20 + env + [0] * 20, 30, len(env) * wc.ENV, 20)
    assert all(lag == -10 and r == pytest.approx(1) for lag, r in lags)
    assert wc.local_lags([0] * 100, [0] * 100, 0, 100 * wc.ENV, 20) == [(0, 0)] * 10
    # At file edges an out-of-file context must never win through Python's negative slicing.
    assert all(lag == 0 for lag, _ in wc.local_lags(env, env, 0, 100 * wc.ENV, 20))


def test_an_exponential_tail_cannot_choose_a_gain_by_shifting():
    # Every lag of a pure exponential has correlation 1, despite a different RMS. Floating roundoff must not pick a lag.
    env = [math.exp(-i / 20) for i in range(100)]
    ref = [math.exp(-(i - 20) / 20) for i in range(140)]
    assert all(lag == 0 for lag, _ in wc.local_lags(env, ref, 20, 100 * wc.ENV, 20))


@pytest.mark.parametrize("radius", [-1, 1001, float("nan"), float("inf")])
def test_invalid_local_radius_is_a_setup_error(radius):
    with pytest.raises(wc.Setup, match="realign-ms"):
        wc.compare(([0] * RATE,) * 2, ([0] * RATE,) * 2, 0, 1, -60, radius)


def test_short_reference_is_a_setup_error():
    with pytest.raises(wc.Setup, match="shorter"):
        wc.compare(([0] * (RATE // 2),) * 2, ([0] * RATE,) * 2, 0, 1, -60, 200)


def test_local_alignment_does_not_hide_a_native_tail(tmp_path, capsys):
    assert wc.main(tail_args(tmp_path, 100) + ["--realign-ms", "200"]) == 1
    out = capsys.readouterr().out
    assert "native above the floor against Redux below it (fail)" in out
    assert "local alignment result: 30/40 within ±1 dB (±200 ms; diagnostic, not S20 acceptance)" in out.splitlines()
    assert out.splitlines()[-1] == "wet-compare: FAIL (native 1..3 s)"
