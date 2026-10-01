"""tools/ld_rebase.py: splat linker scripts moved to another build tree."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import ld_rebase  # noqa: E402

SNIPPET = """\
SECTIONS
{
    _gp = 0x80097864;
    .main 0x80010000 : AT(main_ROM_START) SUBALIGN(4)
    {
        FILL(0x00000000);
        build/us/main/asm/us/main/data/a.rodata.s.o(.rodata);
        build/us/main/src/main/game.c.o(.text);
        . = ALIGN(., 16);
            build/us/main/src/main/game.c.o(.data);
    }
}
"""


def test_every_object_path_moves_and_nothing_else_changes():
    out = ld_rebase.rebase(SNIPPET, "build/us", "build/us-alt")
    assert out.splitlines() == [l.replace("build/us/", "build/us-alt/") for l in SNIPPET.splitlines()]
    assert "build/us/" not in out
    assert "            build/us-alt/main/src/main/game.c.o(.data);" in out  # indentation kept


def test_the_trailing_slash_of_a_directory_does_not_matter():
    assert ld_rebase.rebase(SNIPPET, "build/us/", "build/x/") == ld_rebase.rebase(SNIPPET, "build/us", "build/x")


def test_the_same_directory_is_the_identity():
    assert ld_rebase.rebase(SNIPPET, "build/us", "build/us") == SNIPPET


def test_an_object_outside_the_old_tree_fails_naming_the_line():
    with pytest.raises(ValueError, match=r"line 3: object outside build/us/: other/x\.o"):
        ld_rebase.rebase("{\n    FILL(0);\n    other/x.o(.text);\n}\n", "build/us", "build/y")


def test_a_sibling_directory_sharing_the_prefix_is_outside():
    with pytest.raises(ValueError, match="outside"):
        ld_rebase.rebase("    build/usx/a.o(.text);\n", "build/us", "build/y")


@pytest.mark.parametrize("line", [
    "    /* built from build/us/main/x.c.o */",             # a comment naming the old tree
    "    INPUT(build/us/main/extra.o)",                      # a directive instead of a section line
    "    build/us/main/x.o(.text) build/us/main/y.o(.data);",  # two objects on one line
    "    *(.text) /* x.o(.text) */",                         # looks like an object
])
def test_a_line_it_cannot_map_fails_loudly(line):
    with pytest.raises(ValueError, match="cannot map"):
        ld_rebase.rebase(f"{{\n{line}\n}}\n", "build/us", "build/y")


def test_the_cli_writes_the_rebased_script(tmp_path):
    src = tmp_path / "in.ld"
    src.write_text(SNIPPET)
    out = tmp_path / "sub" / "out.ld"
    cmd = [sys.executable, str(ROOT / "tools" / "ld_rebase.py"), "--from", "build/us", "--to", "build/alt"]
    done = subprocess.run([*cmd, "-o", str(out), str(src)], capture_output=True, text=True)
    assert done.returncode == 0, done.stderr
    assert out.read_text() == ld_rebase.rebase(SNIPPET, "build/us", "build/alt")
    assert src.read_text() == SNIPPET


def test_the_cli_exits_1_naming_script_and_line_and_writes_nothing(tmp_path):
    src = tmp_path / "bad.ld"
    src.write_text("    other/x.o(.text);\n")
    out = tmp_path / "out.ld"
    done = subprocess.run([sys.executable, str(ROOT / "tools" / "ld_rebase.py"), "--from", "build/us", "--to", "build/alt",
                           "-o", str(out), str(src)], capture_output=True, text=True)
    assert done.returncode == 1 and "bad.ld" in done.stderr and "line 1" in done.stderr
    assert not out.exists()


def test_every_real_splat_script_maps():
    scripts = sorted((ROOT / "build/us").glob("*.ld")) + sorted((ROOT / "build/us/ovl").glob("*.ld"))
    scripts = [s for s in scripts if not s.name.endswith((".undefined.ld", ".symbols.ld"))]
    if not scripts:
        pytest.skip("no splat output (run `make`)")
    for script in scripts:
        text = script.read_text()
        out = ld_rebase.rebase(text, "build/us", "build/us-alt")
        assert "build/us/" not in out, script.name
        assert out.count("build/us-alt/") == text.count("build/us/"), script.name
