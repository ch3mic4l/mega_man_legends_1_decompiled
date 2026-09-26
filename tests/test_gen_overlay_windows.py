"""Tests for tools/gen_overlay_windows.py -- keeps tools/trace/overlay_windows.lua (the generated,
checked-in snapshot Lua reads at runtime) honest against config/overlays.us.yaml."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import gen_overlay_windows as gow  # noqa: E402


def test_compute_bases_matches_overlays_yaml():
    bases = gow.compute_bases()
    assert bases == {"stage": "0x80100000", "shl": "0x800d8800", "support": "0x801d8000"}


def test_compute_bases_raises_on_a_kind_with_more_than_one_vram(tmp_path):
    path = tmp_path / "overlays.yaml"
    path.write_text(
        "units:\n"
        "- {kind: stage, vram: '0x80100000'}\n"
        "- {kind: stage, vram: '0x80200000'}\n"
    )
    try:
        gow.compute_bases(path)
        assert False, "expected ValueError for a kind with two distinct vram bases"
    except ValueError as e:
        assert "stage" in str(e)


def test_generated_lua_file_matches_a_fresh_regen():
    fresh = gow.render(gow.compute_bases())
    checked_in = gow.OUTPUT_PATH.read_text()
    assert checked_in == fresh, "tools/trace/overlay_windows.lua is stale -- rerun tools/gen_overlay_windows.py"
