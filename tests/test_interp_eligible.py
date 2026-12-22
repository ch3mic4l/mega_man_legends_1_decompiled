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
