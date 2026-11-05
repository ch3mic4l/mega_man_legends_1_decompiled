"""Tests for tools/extern_absolute.py, the maspsx wrapper of a file's `absolute_externs:` (config/compilers.yaml,
D1 amendment 2026-11-04): the listed symbols' `.extern` size becomes 0, so the patched maspsx addresses them
absolutely; every other line is unchanged. Made-up assembly in cc1's format (no game data, docs/legal.md)."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import configure  # noqa: E402
import extern_absolute  # noqa: E402

SRC = """\
\t.text
\t.extern\tsmall_w, 4
\t.extern\tsmall_rec, 2
\t.extern\tsmall_rec2, 2
\t.globl\tf
f:
\tlw\t$2,small_w
\tsb\t$0,small_rec
\tsb\t$0,small_rec2
"""


def test_rewrite_zeroes_only_the_listed_symbols():
    out = extern_absolute.rewrite(SRC, ["small_rec"])
    assert "\t.extern\tsmall_rec, 0\n" in out
    assert "\t.extern\tsmall_w, 4\n" in out and "\t.extern\tsmall_rec2, 2\n" in out   # a longer name is not a prefix match
    assert out.replace("small_rec, 0", "small_rec, 2") == SRC


def test_rewrite_leaves_text_without_the_symbol_alone():
    assert extern_absolute.rewrite(SRC, ["other"]) == SRC
    assert extern_absolute.rewrite("\tsb\t$0,small_rec\n", ["small_rec"]) == "\tsb\t$0,small_rec\n"


def run_maspsx(argv_prefix, src):
    maspsx = [sys.executable, str(ROOT / configure.MASPSX), "--aspsx-version=2.79", "-G32"]
    return subprocess.run([*argv_prefix, *maspsx], input=src, text=True, capture_output=True, check=True).stdout


@pytest.mark.skipif(not (ROOT / configure.MASPSX).is_file(), reason="maspsx submodule not checked out")
def test_through_maspsx_the_listed_symbol_stays_absolute():
    plain = run_maspsx([], SRC)
    wrapped = run_maspsx([sys.executable, str(ROOT / configure.EXTERN_ABSOLUTE), "--symbol", "small_rec", "--"], SRC)
    if "%gp_rel(small_rec)" not in plain:
        pytest.skip("maspsx not patched (make setup)")
    assert "%gp_rel(small_rec)" not in wrapped
    assert "%gp_rel(small_w)" in wrapped and "%gp_rel(small_rec2)" in wrapped


def test_wrapper_needs_the_separator_and_a_command():
    with pytest.raises(SystemExit, match="missing `--`"):
        extern_absolute.main(["--symbol", "x"])
    with pytest.raises(SystemExit, match="no command"):
        extern_absolute.main(["--symbol", "x", "--"])
