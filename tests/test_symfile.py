"""tools/symfile.py: splat symbol files as the tools read them (made-up names and addresses, files in tmp_path)."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import symfile  # noqa: E402

TEXT = """\
// Zz test symbols. Format: name = 0x8XXXXXXX; // type:func size:0x..
Zz_made_up = 0x80100008; // type:func size:0x18
Zz_data = 0x80100100; // size:0x4
Zz_wide    =   0X80100200 ;type:func
Zz_note = 0x80100300; // positional, not a type:funcs match
// Zz_commented = 0x80100400; // type:func
"""


def test_parse_reads_address_and_the_func_attribute():
    assert symfile.parse(TEXT) == {"Zz_made_up": (0x80100008, True), "Zz_data": (0x80100100, False),
                                   "Zz_wide": (0x80100200, True), "Zz_note": (0x80100300, False)}


def test_load_merges_files_in_order_and_skips_a_missing_one(tmp_path):
    (tmp_path / "a.txt").write_text("Zz_a = 0x80100000; // type:func\nZz_b = 0x80100004;\n")
    (tmp_path / "b.txt").write_text("Zz_b = 0x80100008; // type:func\n")
    syms = symfile.load([tmp_path / "a.txt", tmp_path / "missing.txt", tmp_path / "b.txt"])
    assert syms == {"Zz_a": (0x80100000, True), "Zz_b": (0x80100008, True)}
    assert symfile.functions(syms) == {"Zz_a": 0x80100000, "Zz_b": 0x80100008}


def test_for_unit_of_an_unknown_link_unit_is_empty():
    assert symfile.for_unit("no_such_unit") == {}


def test_for_unit_reads_the_real_unit_files():
    """main's splat yaml lists the Psy-Q file and the game file: both a Psy-Q name and a game name are functions."""
    syms = symfile.functions(symfile.for_unit("main"))
    assert syms.get("__SN_ENTRY_POINT") == 0x80068000


def test_data_names_are_the_entries_without_type_func(tmp_path):
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.main.txt").write_text("Zz_data = 0x80090000;\nZz_fn = 0x80010400; // type:func\n")
    (cfg / "symbols.us.logo.txt").write_text("Zz_logo_data = 0x80050000; // size:0x4\n")
    (cfg / "symbols.us.ovl.st05.txt").write_text("Zz_ovl = 0x80120000;\n")
    (cfg / "symbols.us.main.psyq.txt").write_text("Zz_lib = 0x80091000;\n")
    assert symfile.data_names(tmp_path) == {"Zz_data", "Zz_logo_data", "Zz_ovl"}


def test_jump_tables_are_scoped_to_the_units_visible_symbol_files(tmp_path):
    """`type:jtbl` of the unit's own files and of the files it links against (main's, for an overlay), not of an unrelated unit."""
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.main.txt").write_text("Zz_main_tbl = 0x80090000; // type:jtbl\nZz_same = 0x80090100;\n")
    (cfg / "symbols.us.logo.txt").write_text("Zz_logo_tbl = 0x80050000; // type:jtbl\nZz_same = 0x80050100; // type:jtbl\n")
    (cfg / "symbols.us.ovl.st03.txt").write_text("Zz_st03_tbl = 0x80120000; // type:jtbl size:0x10\n")
    (cfg / "symbols.us.ovl.st04.txt").write_text("Zz_st04_tbl = 0x80120000; // type:jtbl\nZz_same = 0x80120100; // type:jtbl\n")
    assert symfile.jump_tables(tmp_path, "main") == {"Zz_main_tbl"}
    assert symfile.jump_tables(tmp_path, "logo") == {"Zz_logo_tbl", "Zz_same"}
    assert symfile.jump_tables(tmp_path, "st03") == {"Zz_main_tbl", "Zz_st03_tbl"}
    assert "Zz_same" not in symfile.jump_tables(tmp_path, "st03") and "Zz_st03_tbl" not in symfile.jump_tables(tmp_path, "st04")
    assert symfile.jump_tables(tmp_path, "no_such_unit") == set()
