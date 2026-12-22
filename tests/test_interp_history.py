"""Two draw passes, transform changes and exhaustion of each table."""
from pathlib import Path
import subprocess


def test_history(tmp_path):
    root = Path(__file__).resolve().parents[1]
    binary = tmp_path / "history"
    subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC",
                    "-funsigned-char", "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime",
                    "tests/pc_interp_history.c", "src/pc/features/precise/record.c",
                    "src/pc/features/interp/history.c", "src/pc/features/interp/eligible.c",
                    "src/pc/features/interp/resolve.c", "-lm", "-o", binary], cwd=root, check=True)
    subprocess.run([binary], check=True, timeout=20)
