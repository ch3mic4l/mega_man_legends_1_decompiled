"""Synthetic controls for the S22 clock compensation and unchanged tolerances."""
import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc'))
import xa_drift_study as study
import wet_compare


def test_remove_only_packet_boundary_gaps():
    content = np.arange(1, 8 * study.PACKET + 1).repeat(2).reshape(-1, 2)
    signal = np.insert(content, [study.PACKET, 4 * study.PACKET, 6 * study.PACKET], 0, axis=0)
    gaps, result = study.packet_gaps(signal, 0, len(signal))
    assert result['frames'] == 3
    assert result['phase'] == 0
    assert np.array_equal(study.remove_gaps(signal, gaps), content)
    # A natural zero elsewhere must invalidate this specialized compensation.
    signal[17] = 0
    with pytest.raises(ValueError, match='packet-boundary lattice'):
        study.packet_gaps(signal, 0, len(signal))


def test_reject_long_silence_and_short_evidence():
    signal = np.ones((study.PACKET * 3, 2))
    signal[100:102] = 0
    signal[2454] = 0
    with pytest.raises(ValueError, match='zero-run length'):
        study.packet_gaps(signal, 0, len(signal))
    with pytest.raises(ValueError, match='insufficient'):
        study.packet_gaps(np.ones((100, 2)), 0, 100)


def test_retain_real_level_defect():
    signal = np.random.default_rng(27).integers(-8000, 8000, (4 * study.WIN, 2))
    equal, *_ = study.judge(signal, signal)
    assert equal['failed'] == [0, 0] and equal['bands_failed'] == [0, 0]
    defect, *_ = study.judge(signal.astype(float) * .8, signal)
    assert defect['failed'] == [4, 4]
    assert np.allclose(defect['mean'], 20 * np.log10(.8), rtol=0, atol=1e-10)


def test_vectorized_bands_equal_original_r4_method():
    signal = np.random.default_rng(43).integers(-4000, 4000, (16384, 2))
    expected = np.array([wet_compare.bands(wet_compare.spectrum(signal[:, c])) for c in (0, 1)]).T
    assert np.allclose(study.band_power(signal), expected, rtol=1e-10, atol=0)
