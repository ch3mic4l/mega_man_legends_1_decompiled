"""Diagnostic integrity: exact voice sums and signed, unfitted correlation."""
from array import array
import importlib.util
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools/pc'))
spec = importlib.util.spec_from_file_location('r4_dry', ROOT/'tools/pc/r4_dry.py')
dry = importlib.util.module_from_spec(spec)
spec.loader.exec_module(dry)


def test_voice_sum_rejects_missing_or_misplaced_contribution():
    voices = array('i', [0]*192)
    voices[3], voices[7], voices[99], voices[103] = 10, -5, -10, 5
    parts = array('i', [0]*16)
    parts[4], parts[12] = 5, -5
    dry.dry_sum(voices, parts, 0, 2)
    assert list(dry.trace(voices, 0, 2, 0, 3)) == [10, -10]
    voices[103] = 0
    with pytest.raises(ValueError, match='voice dry sum differs'):
        dry.dry_sum(voices, parts, 0, 2)


def test_same_energy_opposite_phase_is_not_envelope_or_gain():
    assert dry.correlation([10,-10,10], [-10,10,-10]) == -1
    assert dry.correlation([0,0], [2,3]) == 0
    # Equal per-note energy can yield different summed energy through interference.
    n = [[1,-1], [-1,1]]
    r = [[1,-1], [1,-1]]
    assert sum(x*x for v in n for x in v) == sum(x*x for v in r for x in v)
    assert sum(sum(x)**2 for x in zip(*n)) == 0
    assert sum(sum(x)**2 for x in zip(*r)) == 8


def test_truncated_voice_frame_is_rejected(tmp_path):
    path = tmp_path/'voices'
    path.write_bytes(bytes(384))
    assert len(dry.read_voices(path,1)) == 96
    with pytest.raises(ValueError, match='384 bytes'):
        dry.read_voices(path,2)


def test_kon_alignment_uses_measured_signed_offset_without_fit():
    values = array('i', [0] * (8 * dry.STRIDE))
    for i, value in enumerate([5, 7, 11, 13, 17, 19, 23, 29]):
        values[i*dry.STRIDE+3] = value
    assert list(dry.kon_aligned(values,3,3,0,3,2)) == [7,11,13]
    assert list(dry.kon_aligned(values,3,3,0,3,-1)) == [17,19,23]
    assert dry.correlation([7,11,13],dry.kon_aligned(values,3,3,0,3,2)) == 1
    with pytest.raises(ValueError,match='outside voice sidecar'):
        dry.kon_aligned(values,0,3,0,3,1)


def test_filter_rejects_omitted_contributors_even_when_they_cancel():
    values = array('i', [0] * (2 * dry.STRIDE))
    values[3], values[7] = 11, -11
    with pytest.raises(ValueError, match=r'native:.*\[0, 1\]'):
        dry.check_contributors(values,0,2,set(),'native')
    with pytest.raises(ValueError, match=r'Redux:.*\[1\]'):
        dry.check_contributors(values,0,2,{0},'Redux')
    dry.check_contributors(values,0,2,{0,1},'native')
    dry.check_contributors(values,1,1,set(),'native')
