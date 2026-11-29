"""Derived group timings only, with no captured logs, RAM, or audio."""
from pathlib import Path

import pytest


@pytest.fixture
def fitter(monkeypatch):
    monkeypatch.syspath_prepend(str(Path(__file__).resolve().parents[1] / "tools/pc"))
    import r4_subtick_fit

    return r4_subtick_fit


def test_r4a_group_holdout(fitter, capsys):
    # KON cycles from vblank, Redux completed sample, full calls, volume calls.
    groups = [
        (22785, 30, 3, 0),
        (32419, 42, 2, 13),
        (20592, 27, 1, 0),
        (32129, 42, 1, 14),
        (32088, 42, 1, 14),
        (32504, 42, 3, 12),
        (22457, 30, 3, 0),
        (22334, 29, 3, 0),
        (32175, 42, 3, 12),
        (32280, 42, 3, 12),
        (32217, 42, 3, 12),
        (32301, 42, 3, 12),
        (22314, 29, 3, 0),
        (22355, 29, 3, 0),
        (22272, 29, 3, 0),
    ]
    fits = [fitter.FitGroup(*group, entry=14723) for group in groups]
    totals = list(fitter.models(fits, [198, 43, 43, 43, 43, 43], 1014, 827))
    assert totals == [
        "One constant: 357/38 jingle; 770/44 overall",
        "Entry plus full attributes: 364/38 jingle; 777/44 overall",
        "Entry plus full and volume attributes: 7/38 jingle; 420/44 overall",
    ]
    rows = capsys.readouterr().out
    assert "32,088 cycles from vblank | 15 / 9.39 | 198 / 17.50" in rows
    assert "14,723 + 14,410 + 1,014 × new notes | 13 / 9.58 | 198 / 17.66" in rows
    assert "827 × volume-only slots | 1 / 0.18 | 198 / 9.55" in rows


def test_half_sample_rounds_up_with_held_out_group(fitter):
    groups = [fitter.FitGroup(384, 1, 1, 0, 0),
              fitter.FitGroup(384, 1, 1, 0, 0),
              fitter.FitGroup(2000, 1, 2, 0, 0)]
    assert fitter.fit(groups, 0, 0) == fitter.Errors(384, 1, 2)
