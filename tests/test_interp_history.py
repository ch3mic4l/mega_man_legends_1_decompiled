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


def test_probe_rejects_incomplete_or_inconsistent_traces():
    import pytest
    from tools.pc.interp_probe import samples, summarize

    state = "S pass=1 rand_calls=0"
    assert samples(state, 1) == [state]
    for bad in ("", state + "\n" + state, "S pass=2 rand_calls=0", "S pass=1"):
        with pytest.raises(ValueError):
            samples(bad, 1)
    row = "N2 1 3 1 1 2 1 0 0 2 1 1 0 803 0=1"
    assert summarize(row, 3, 1)
    for bad in ("", row + "\n" + row, row.replace("N2 1", "N2 2"), row[:-4],
                row.replace("0=1", "99=1"), row.replace("0=1", "0=1 0=0"),
                row.replace("0 803", "nan 803"), row.replace("0 803", "1 803"),
                row.replace("0 803", "0 0"), row.replace("0 0 2", "1 0 2"),
                row.replace("0 0 2", "0 1 2"), row.replace("1 1 0 803", "1 0 0 803"),
                row.replace("3 1 1", "3 1 0"), row.replace("3 1 1", "4 1 1")):
        with pytest.raises(ValueError):
            summarize(bad, 3, 1)
