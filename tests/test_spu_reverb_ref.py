"""tools/pc/spu_reverb_ref.py: the committed vector table is its output, and a change to the reference reaches the table."""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("spu_reverb_ref", ROOT / "tools/pc/spu_reverb_ref.py")
ref = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ref)


def test_header_is_the_references_output():
    assert (ROOT / "src/pc/sputest/reverb_vectors.h").read_text() == ref.emit()


def test_a_wrong_fir_tap_changes_the_vectors(monkeypatch):
    good = ref.run(ref.CASES[1])
    wrong = list(ref.FIR)
    wrong[19] = 0x3000
    monkeypatch.setattr(ref, "FIR", wrong)
    assert ref.run(ref.CASES[1]) != good


def test_silence_in_is_silence_out():
    unit = ref.Unit(2, 0x7FFF, 0x7FFF)
    assert all(unit.frame(0, 0) == (0, 0) for _ in range(2000))
    assert not any(unit.mem.values())
