"""Pure interpolation decisions, with no renderer or game linked."""
from pathlib import Path
import subprocess


def test_interp_eligible(tmp_path):
    root = Path(__file__).resolve().parents[1]
    interp = root / "src/pc/features/interp"
    program = tmp_path / "eligible"
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-I", interp,
                    interp / "eligible.c", root / "tests/interp_eligible.c", "-o", program], check=True)
    result = subprocess.run([program], capture_output=True, check=True)
    assert not result.stdout and not result.stderr


def test_camera_budget_constants():
    import re
    import pytest

    header = (Path(__file__).resolve().parents[1] / "src/pc/features/interp/eligible.h").read_text()

    def check(text):
        for name, value in [("EYE", 1393), ("TURN", 1488), ("OBJECT", 1024)]:
            assert re.findall(rf"PC_INTERP_{name}_LIMIT\s*=\s*(\d+)\s*[,}}]", text) == [str(value)], name

    check(header)
    for value in (1393, 1488, 1024):
        with pytest.raises(AssertionError) as error:
            check(header.replace(str(value), str(value - 1)))
        print("refused limit", value - 1, str(error.value).splitlines()[0])
