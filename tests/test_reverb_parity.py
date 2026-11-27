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
    else:
        (tmp_path/'native.trace').write_bytes(record()+record(cell=1))
    with pytest.raises(ValueError, match=match):
        probe.stage_boundary(tmp_path, 1)
