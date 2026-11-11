"""Known component reconstruction and conservative attribution, without game data."""
import importlib.util
from array import array
from pathlib import Path
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
spec = importlib.util.spec_from_file_location('r4_attrib', ROOT / 'tools/pc/r4_attrib.py')
a = importlib.util.module_from_spec(spec)
spec.loader.exec_module(a)


def test_reconstruction_preserves_saturation_and_signed_floor():
    data = array('i', [60000, -100, 1, 16384, -5, 0, 0, 16384])
    a.reconstruct(data, ([16383], [-3]))
    data[4] += 1
    with pytest.raises(ValueError, match='frame 0, channel 1'):
        a.reconstruct(data, ([16383], [-3]))
    with pytest.raises(ValueError, match='counts differ'):
        a.reconstruct(data, ([], []))


@pytest.mark.parametrize('wet,dry,expected', [
    (True, False, 'c (wet output)'), (True, True, 'c (both)'),
    (False, True, 'b/a candidate'), (False, False, 'e (unexplained)'),
])
def test_classify_swaps(wet, dry, expected):
    assert a.classify(wet, dry) == expected


def test_swap_preserves_saturation_signed_gain_and_floor():
    native = [60000, -100, 1, 16384, -5, 0, 0, 16384]
    redux = [1000, -20000, 0, -16384, 0, 0, 0, 16384]
    ref = a.level([16383])
    assert a.swap_delta(native, redux, 0, 0, 1, 0, True, ref) == (0, True)
    expected = a.level([-450]) - ref
    delta, passed = a.swap_delta(native, redux, 0, 0, 1, 0, False, ref)
    assert delta == pytest.approx(expected) and not passed
    assert a.swap_delta(native, redux, 0, 0, 1, 1, True, -100)[1]


def test_keys_match_full_identity_and_repeated_notes_without_requiring_same_voice():
    def key(prefix, sample, voice, pitch=4096):
        return (f'{prefix}-key: sample={sample} voice={voice} start=123 pitch={pitch} '
                'adsr1=11 adsr2=22 vl=33 vr=44\n')
    native = key('native',1000,5)+key('native',2000,3)+key('native',3000,4,8192)
    redux = key('spu',200,3)+key('spu',1250,5)
    pairs,missing,extra = a.key_pairs(native,redux,1000,200)
    assert [p[2] for p in pairs] == [0,-50]
    assert [p[1][1] for p in pairs] == [3,5]
    assert len(missing) == 1 and extra == 0
