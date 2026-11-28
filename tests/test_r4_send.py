"""tools/pc/r4_send.py: the two reverb-send models, the capture's final-mix rebuild and the native replays (m7-r4ref1,
m7-r4latch1fix: the production mixer path)."""
from pathlib import Path
import struct
import sys

import numpy as np
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
import r4_send as rs


def test_keys_parse_and_reject_bad_voices():
    log = 'x\nspu-key: sample=760 voice=0 start=1 pitch=4096\nspu-key: sample=9 voice=23 a\n'
    assert rs.keys(log) == [(760, 0), (9, 23)]
    with pytest.raises(ValueError, match='out of range'):
        rs.keys('spu-key: sample=1 voice=24 a\n')


def test_latched_mask_holds_the_bit_from_key_on_live_follows_the_register():
    eon = np.array([0b01, 0b11, 0b11, 0b10, 0b11], dtype=np.int64)
    live, latched = rs.masks(eon, [(2, 1), (4, 0)])
    assert live[:, 0].tolist() == [1, 1, 1, 0, 1] and live[:, 1].tolist() == [0, 1, 1, 1, 1]
    # voice 0 sounds from sample 0 (the register's bit there) until its key-on at 4; voice 1 latches at its key-on at 2
    assert latched[:, 0].tolist() == [1, 1, 1, 1, 1]
    assert latched[:, 1].tolist() == [0, 0, 1, 1, 1]
    with pytest.raises(ValueError, match='beyond'):
        rs.masks(eon, [(5, 0)])


def test_send_sums_selected_voices_and_clips_once():
    products = np.zeros((1, rs.VOICES, 2), dtype=np.int64)
    products[0, 0] = (30000, -20000)
    products[0, 5] = (4000, -15000)
    mask = np.zeros((1, rs.VOICES), dtype=np.int64)
    mask[0, [0, 5]] = 1
    assert rs.send(products, mask).tolist() == [[32767, -32768]]
    mask[0, 5] = 0
    assert rs.send(products, mask).tolist() == [[30000, -20000]]


def test_final_mix_clips_before_the_main_gain_and_floors():
    parts = np.array([[30000, 5000, 0, 0x8000, -1, 0, 0, 0x4000]], dtype=np.int64)
    wet = np.array([[5000, -2]], dtype=np.int64)
    # L: clip(35000) = 32767, times 1.0; R: (-1 - 2) * 0.5 floored = -2
    assert rs.final_mix(parts, wet).tolist() == [[32767, -2]]


def test_preset_for_mbase():
    assert rs.preset_for(0xFC18) == 2
    with pytest.raises(ValueError):
        rs.preset_for(0x1234)
    with pytest.raises(ValueError):
        rs.preset_for((0x80000 - 0x18040) // 8)          # Chaos Echo and Delay share a size


def capture(folder, frames, key_list, eon, products, recorded_wet, area):
    regs = np.zeros((frames, rs.WET_STRIDE), dtype='<u4')
    regs[:, 0] = eon & 0xFFFF
    regs[:, 1] = eon >> 16
    regs[:, 2], regs[:, 3], regs[:, 4], regs[:, 5] = 0xC081, 0xFC18, 0x4080, 0x4080
    regs.tofile(folder / 'redux.wet')
    (folder / 'redux.wet.state').write_bytes(struct.pack('<I', 0) + area)
    voices = np.zeros((frames, rs.VOICES, 4), dtype='<i4')
    voices[:, :, 2:4] = products
    voices.tofile(folder / 'redux.voices')
    parts = np.zeros((frames, 8), dtype=np.int64)
    parts[:, 1], parts[:, 5] = recorded_wet[:, 0], recorded_wet[:, 1]
    parts[:, 3] = parts[:, 7] = 0x8000
    parts.astype('<i4').tofile(folder / 'redux.parts')
    pcm = rs.final_mix(parts, recorded_wet)
    (folder / 'redux.wav').write_bytes(b'RIFF' + bytes(32) + b'data' + struct.pack('<I', pcm.nbytes) + pcm.tobytes())
    (folder / 'redux.log').write_text(''.join(f'spu-key: sample={s} voice={v} x\n' for s, v in key_list))


@pytest.mark.skipif(not (ROOT / 'build/pc/build.ninja').exists(), reason='needs make pc (the DSP compile flags)')
def test_replay_reproduces_the_latched_model_and_refuses_the_live_one(tmp_path, capsys):
    frames = 3000
    # voice 0 keyed at 0 with EON clear; the game sets its bit at 10 without a new key-on: latched sends nothing
    eon = np.zeros(frames, dtype=np.int64)
    eon[10:] = 1
    products = np.zeros((frames, rs.VOICES, 2), dtype=np.int64)
    products[:, 0] = ((np.arange(frames) * 37) % 4001 - 2000)[:, None]
    area = bytes(rs.AREA_BYTES)
    live, latched = rs.masks(eon, [(0, 0)])
    assert not latched.any() and live[10:, 0].all()
    # zero send into a zero area is a zero wet: the latched model's recorded wet
    capture(tmp_path, frames, [(0, 0)], eon, products, np.zeros((frames, 2), dtype=np.int64), area)
    out = tmp_path / 'live.wav'
    assert rs.analyze(tmp_path, out) == 0
    text = capsys.readouterr().out
    assert f'{frames}/{frames} wet frames = Redux recorded' in text and 'PASS' in text
    # the production latch (src/pc/spu/voice.c) gives the model's masks and so the recorded wet
    assert f"native key-on latch (src/pc/spu/voice.c) called directly: {frames}/{frames} frames' send masks" in text
    assert f'native latch masks summed by send(), pc_spu_reverb_frame: {frames}/{frames} wet frames' in text
    # the pass: pc_spu_render itself with the products injected
    assert f'production mixer path (pc_spu_render, products injected, src/pc/spu/mix.c): {frames}/{frames} wet frames' in text
    live_pcm = np.frombuffer(out.read_bytes()[44:], '<i2')
    assert live_pcm.any()                                 # the live send reaches the reverb
    # the same recording read with the key-on after the EON write: the latched replay now sends, so it is no longer exact
    capture(tmp_path, frames, [(0, 0), (20, 0)], eon, products, np.zeros((frames, 2), dtype=np.int64), area)
    out.unlink()
    assert rs.analyze(tmp_path, out) == 1
    assert 'FAIL' in capsys.readouterr().out and not out.exists()


@pytest.mark.skipif(not (ROOT / 'build/pc/build.ninja').exists(), reason='needs make pc (the production SPU compile flags)')
def test_native_latch_follows_the_model_over_mixed_keys(tmp_path):
    frames = 64
    rng = np.random.default_rng(5)
    eon = rng.integers(0, 1 << rs.VOICES, size=frames, dtype=np.int64)
    key_list = [(int(s), int(v)) for s, v in zip(rng.integers(0, frames, 40), rng.integers(0, rs.VOICES, 40))]
    key_list.sort()
    _, latched = rs.masks(eon, key_list)
    exe = tmp_path / 'latch'
    rs.build_latch(exe)
    native = rs.native_latched(exe, tmp_path, eon, key_list, frames)
    assert np.array_equal(native, latched)
    # and the live register is not what it sends
    live, _ = rs.masks(eon, key_list)
    assert not np.array_equal(native, live)


@pytest.mark.skipif(not (ROOT / 'build/pc/build.ninja').exists(), reason='needs make pc (the production SPU compile flags)')
def test_mixer_path_routes_the_latched_send_into_the_reverb(tmp_path):
    """pc_spu_render with injected products gives the latched model's reverb replay, frame for frame, and not the live one's."""
    frames = 4000
    rng = np.random.default_rng(11)
    eon = np.repeat(rng.integers(0, 1 << rs.VOICES, size=frames // 100, dtype=np.int64), 100)
    key_list = sorted((int(s), int(v)) for s, v in zip(rng.integers(0, frames, 60), rng.integers(0, rs.VOICES, 60)))
    products = rng.integers(-3000, 3000, size=(frames, rs.VOICES, 2), dtype=np.int64)
    products[:, 7] = 20000                                # with voice 9 the sum clips: the mixer clips once, as send() does
    products[:, 9] = 20000
    live, latched = rs.masks(eon, key_list)
    (tmp_path / 'area').write_bytes(rng.integers(0, 256, rs.AREA_BYTES, dtype=np.uint8).tobytes())
    replay, mixer = tmp_path / 'replay', tmp_path / 'mixer'
    rs.build_replay(replay)
    rs.build_mixer(mixer)
    args = (2, 0xFC18, 0x4080, 0x4080)
    expected = {}
    for name, mask in (('latched', latched), ('live', live)):
        rs.send(products, mask).tofile(tmp_path / f'{name}.in')
        import subprocess
        subprocess.run([str(replay), str(tmp_path / 'area'), str(tmp_path / f'{name}.in'), str(tmp_path / f'{name}.out')]
                       + [str(a) for a in args], check=True)
        expected[name] = np.fromfile(tmp_path / f'{name}.out', '<i4').reshape(-1, 2).astype(np.int64)
    got = rs.mixer_wet(mixer, tmp_path, tmp_path / 'area', eon, key_list, products, *args)
    assert got.any() and np.array_equal(got, expected['latched'])
    assert not np.array_equal(got, expected['live'])
