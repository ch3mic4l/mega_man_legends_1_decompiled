"""tools/mergedeps.py: combines cpp and gas depfiles into one for ninja."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import mergedeps  # noqa: E402


def test_merge_unions_prerequisites_in_first_seen_order():
    cpp = "out.o: src/a.c \\\n include/x.h include/y.h\n"
    gas = "out.o: asm/f.s include/macro.inc include/x.h\n"
    assert mergedeps.merge([cpp, gas]) == "out.o: src/a.c include/x.h include/y.h asm/f.s include/macro.inc\n"


def test_merge_rejects_different_targets():
    try:
        mergedeps.merge(["a.o: x\n", "b.o: y\n"])
    except ValueError as e:
        assert "differ" in str(e)
    else:
        raise AssertionError("expected ValueError")


def test_merge_keeps_escaped_spaces_and_handles_empty_prereqs():
    assert mergedeps.merge(["o: my\\ dir/a.h\n", "o:\n"]) == "o: my\\ dir/a.h\n"


def test_main_writes_output_and_removes_inputs(tmp_path):
    a, b, out = tmp_path / "a.d", tmp_path / "b.d", tmp_path / "o.d"
    a.write_text("o: x.h\n")
    b.write_text("o: y.s\n")
    assert mergedeps.main(["mergedeps", str(out), str(a), str(b)]) == 0
    assert out.read_text() == "o: x.h y.s\n" and not a.exists() and not b.exists()
