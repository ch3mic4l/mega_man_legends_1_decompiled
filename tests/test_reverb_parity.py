"""Synthetic trace format/error controls; no game or reference DSP data."""
import io
from pathlib import Path
import struct
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools/pc'))
import reverb_parity as probe


def record(cursor=258144, left=0, right=0, cell=0):
    return struct.pack('<Iii', cursor, left, right) + struct.pack('<h', cell) + bytes(7998)


def traces(tmp_path, native, redux):
    a, b = tmp_path/'native', tmp_path/'redux'
    a.write_bytes(native)
    b.write_bytes(redux)
    return a, b


def test_first_state_and_output_boundaries_are_distinct(tmp_path):
    a, b = traces(tmp_path, record()*3, record()+record(cell=-1)+record(left=1))
    result = probe.compare(a, b, 3, io.BytesIO(bytes(24)))
    assert result['first_state_difference'] == dict(
        frame=1, native=(258144,0,0), redux=(258144,0,0),
        cells=[dict(index=0,native=0,redux=-1)])
    assert result['first_wet_difference'] == 2


def test_cursor_mismatch_is_not_lost(tmp_path):
    a, b = traces(tmp_path, record(), record(cursor=258145))
    result = probe.compare(a, b, 1)
    assert result['first_state_difference']['frame'] == 0
    assert result['first_state_difference']['cells'] == []
    assert result['first_wet_difference'] is None


def test_equal_trace_and_existing_native_replay(tmp_path):
    a, b = traces(tmp_path, record(left=-7), record(left=-7))
    result = probe.compare(a, b, 1, io.BytesIO(struct.pack('<ii',-7,0)))
    assert result['first_state_difference'] is None
    assert result['native_sha256'] == result['redux_sha256']


@pytest.mark.parametrize('native,redux,frames,replay', [
    (record()[:-1],record(),1,None),
    (record(),record()[:-1],1,None),
    (record()+b'x',record(),1,None),
    (record(),record()+b'x',1,None),
    (record(),record(),1,b''),
    (record(),record(),1,struct.pack('<ii',1,0)),
    (record(),record(),1,bytes(9)),
])
def test_malformed_evidence_is_rejected(tmp_path,native,redux,frames,replay):
    a, b = traces(tmp_path,native,redux)
    with pytest.raises(ValueError):
        probe.compare(a,b,frames,None if replay is None else io.BytesIO(replay))


def test_fir_difference_can_precede_ram_or_wet_difference(tmp_path):
    zero = bytes(probe.HISTORY_STRIDE)
    sample = bytearray(zero)
    struct.pack_into('<i', sample, 78*4, -17)
    a, b = traces(tmp_path, zero*2, zero+sample)
    result = probe.compare_history(a, b, 2)
    assert result['first_history_difference'] == dict(
        frame=1, cells=[dict(index=78,native=0,redux=-17)])
    assert result['native_history_sha256'] != result['redux_history_sha256']


@pytest.mark.parametrize('native,redux', [
    (b'', bytes(probe.HISTORY_STRIDE)),
    (bytes(probe.HISTORY_STRIDE), b''),
    (bytes(probe.HISTORY_STRIDE+1), bytes(probe.HISTORY_STRIDE)),
    (bytes(probe.HISTORY_STRIDE), bytes(probe.HISTORY_STRIDE+1)),
])
def test_malformed_fir_evidence_is_rejected(tmp_path,native,redux):
    a, b = traces(tmp_path,native,redux)
    with pytest.raises(ValueError):
        probe.compare_history(a,b,1)


def test_equal_fir_state_includes_phase_and_counter(tmp_path):
    row = struct.pack('<120i', *([0]*118 + [1, 1]))
    a, b = traces(tmp_path,row,row)
    result = probe.compare_history(a,b,1)
    assert result['first_history_difference'] is None
    assert result['native_history_sha256'] == result['redux_history_sha256']


def test_public_formula_boundary_uses_common_zero_state(tmp_path):
    (tmp_path/'native.trace').write_bytes(record())
    (tmp_path/'redux.trace').write_bytes(record())
    for name in ('native', 'redux'):
        (tmp_path/(name+'.history')).write_bytes(bytes(probe.HISTORY_STRIDE))
    result = probe.stage_boundary(tmp_path, 0)
    assert result['filtered_input'] == result['input_gain'] == 0
    for name in ('SAME', 'DIFF', 'APF1', 'APF2'):
        assert result[name]['observed']['native'] == result[name]['observed']['redux'] == 0
    assert result['COMB']['sum'] == result['output_volume']['native'] == 0


@pytest.mark.parametrize('violation,match', [
    ('prior RAM', 'common preceding state'),
    ('prior FIR', 'common preceding FIR history'),
    ('input FIR', 'common input FIR history'),
    ('phase', 'common valid phase/counter'),
    ('counter', 'common valid phase/counter'),
    ('invalid phase', 'common valid phase/counter'),
    ('public prediction', 'boundary reconstruction differs'),
])
def test_stage_attribution_rejects_unproved_boundary(tmp_path, violation, match):
    for name in ('native', 'redux'):
        (tmp_path/(name+'.trace')).write_bytes(record()*2)
        (tmp_path/(name+'.history')).write_bytes(bytes(probe.HISTORY_STRIDE*2))
    if violation == 'prior RAM':
        (tmp_path/'redux.trace').write_bytes(record(cell=1)+record())
    elif violation == 'prior FIR':
        history = bytearray(probe.HISTORY_STRIDE*2)
        struct.pack_into('<i', history, 78*4, 1)
        (tmp_path/'redux.history').write_bytes(history)
    elif violation == 'input FIR':
        history = bytearray(probe.HISTORY_STRIDE*2)
        struct.pack_into('<i', history, probe.HISTORY_STRIDE, 1)
        (tmp_path/'redux.history').write_bytes(history)
    elif violation in ('phase', 'counter', 'invalid phase'):
        history = bytearray(probe.HISTORY_STRIDE*2)
        offset = 119 if violation == 'counter' else 118
        struct.pack_into('<i', history, probe.HISTORY_STRIDE+offset*4, 2 if violation == 'invalid phase' else 1)
        (tmp_path/'redux.history').write_bytes(history)
        if violation == 'invalid phase':
            (tmp_path/'native.history').write_bytes(history)
    else:
        (tmp_path/'native.trace').write_bytes(record()+record(cell=1))
    with pytest.raises(ValueError, match=match):
        probe.stage_boundary(tmp_path, 1)


@pytest.fixture
def seed(tmp_path):
    import json
    import reverb_input
    import spu_reverb_ref
    regs = [int(x, 16) for x in spu_reverb_ref.EXAMPLES[2][2].split()]
    values = [0x3f060, 0x3ffff, 0x4080, 0x4080, 0, 0, 0, 0]+regs
    (tmp_path/'unit').write_bytes(struct.pack('<40i', *values)+bytes(8))
    (tmp_path/'ram').write_bytes(bytes(524288))
    (tmp_path/'input').write_bytes(struct.pack('<2i', -123, 456))
    for name, size in reverb_input.OBJECTS.items():
        (tmp_path/name).write_bytes(bytes(size))
    (tmp_path/'h44L').write_bytes(struct.pack('<39i', *([-123]*39)))
    (tmp_path/'altLeftTick').write_bytes(b'\x01')
    (tmp_path/'callCount').write_bytes(struct.pack('<I', 17))
    (tmp_path/'before.history').write_bytes(b''.join(
        (tmp_path/name).read_bytes() for name in reverb_input.OBJECTS))
    (tmp_path/'result.json').write_text(json.dumps(dict(begin=17, frames=1)))
    return tmp_path


def test_observed_seed_configuration_and_fir_validation(seed):
    assert probe.load_seed(seed) == dict(cursor=0x3ffff, phase=1, count=17)


@pytest.mark.parametrize('offset,value', [(0,0), (4,0x3f05f), (4,0x40000),
                                         (8,0), (12,0), (32,0)])
def test_unsupported_seed_configuration_rejected(seed, offset, value):
    raw = bytearray((seed/'unit').read_bytes())
    struct.pack_into('<i', raw, offset, value)
    (seed/'unit').write_bytes(raw)
    with pytest.raises(ValueError, match='configuration/phase'):
        probe.load_seed(seed)


def test_inconsistent_seed_phase_rejected(seed):
    (seed/'altLeftTick').write_bytes(b'\x00')
    raw = bytearray((seed/'before.history').read_bytes())
    raw[472] = 0
    (seed/'before.history').write_bytes(raw)
    with pytest.raises(ValueError, match='prior phase/counter'):
        probe.load_seed(seed)


def test_seed_fir_outside_native_range_rejected(seed):
    raw = struct.pack('<39i', *([32768]*39))
    (seed/'h44L').write_bytes(raw)
    before = (seed/'before.history').read_bytes()
    (seed/'before.history').write_bytes(raw+before[156:])
    with pytest.raises(ValueError, match='outside s16'):
        probe.load_seed(seed)


@pytest.mark.parametrize('metadata', ['{}', '{', '{"begin":true,"frames":1}',
                                     '{"begin":17,"frames":0}'])
def test_invalid_seed_metadata_rejected(seed, metadata):
    (seed/'result.json').write_text(metadata)
    with pytest.raises((ValueError, KeyError)):
        probe.load_seed(seed)
