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


def test_isolated_paths_are_distinguished_without_assigning_mixed_or_dry_causes():
    assert a.classify([-80,-30,-100], [-81,-33,-100]) == 'c (wet output)'
    assert a.classify([-80,-90,-20], [-80,-90,-23]) == 'd (CD output)'
    for n,r in [([-20,-30,-100],[-20,-33,-100]), ([-20,-90,-100],[-23,-90,-100])]:
        assert a.classify(n,r) == 'e (unexplained)'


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
