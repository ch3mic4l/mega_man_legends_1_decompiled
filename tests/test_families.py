"""Tests for tools/families.py on synthetic fixtures: C sources and asm text written here, dupes.Func pieces built by hand. No game bytes (docs/legal.md)."""
import sys

import pytest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import dupes  # noqa: E402
import families  # noqa: E402

SRC = '''#include "common.h"
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/title_screen", func_80100010);

void func_80100020(void) {}

#ifdef NON_MATCHING
void func_80100030(void) {}
#else
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/title_screen", func_80100030);
#endif

void func_80100040(StgRec *arg0) {
    arg0->f00 = 1;
}
'''

ASM = '''nonmatching {name}, 0x{size:X}

glabel {name}
    /* 0 {addr:08X} 00000000 */  addiu      $sp, $sp, -0x18
    /* 4 {addr:08X} 00000000 */  lui        $v1, %hi({d})
    /* 8 {addr:08X} 00000000 */  lw         $v1, %lo({d})($v1)
    /* C {addr:08X} 00000000 */  jal        {c}
    /* 10 {addr:08X} 00000000 */  lui        $a0, %hi({d})
endlabel {name}
'''


def func(unit, start, size, h, certain=True, reasons=()):
    return dupes.Func(unit, "stage", start, start + size, h, h, frozenset(reasons))


def test_scan_source_states():
    got = families.scan_source(SRC)
    assert got["func_80100010"] == ("ASM", "asm/us/ovl/st01/nonmatchings/title_screen")
    assert got["func_80100030"][0] == "FUNCTIONAL"
    assert got["func_80100020"] == ("MATCHING", None)
    assert got["func_80100040"] == ("MATCHING", None)
    assert "func_80100030" in got and got["func_80100030"][0] != "MATCHING"


def test_symbol_sequence_and_shape():
    asm = ASM.format(name="func_80100010", size=0x20, addr=0x80100010, d="D_80120364", c="Pool_take_class40_actor")
    assert families.symbol_sequence(asm) == ["D_80120364", "D_80120364", "Pool_take_class40_actor", "D_80120364"]
    assert families.shape(["a", "a", "f", "a"]) == (0, 0, 1, 0)
    assert families.shape(["x", "y", "f", "x"]) != families.shape(["a", "a", "f", "a"])
    assert families.asm_size(asm, "func_80100010") == 0x20
    assert families.asm_size(asm, "func_80100099") is None


def test_function_asm_falls_back_to_the_full_disassembly(tmp_path):
    full = tmp_path / "expected/split/st01/asm"
    full.mkdir(parents=True)
    (full / "text.s").write_text("glabel func_80100020\n    /* 0 80100020 00000000 */  jal        func_8001\nendlabel func_80100020\n")
    assert "jal" in families.function_asm(tmp_path, "st01", "func_80100020")
    assert families.function_asm(tmp_path, "st01", "func_80100021") is None
    own = tmp_path / "asm/us/ovl/st01/nonmatchings/title_screen"
    own.mkdir(parents=True)
    (own / "func_80100020.s").write_text("OWN")
    assert families.function_asm(tmp_path, "st01", "func_80100020") == "OWN"


def test_function_asm_reads_the_full_disassembly_of_a_descriptively_named_file(tmp_path):
    """After `tools/rename.py file text stage_core` the C function's only asm is in `stage_core.s`, not `text*.s`."""
    full = tmp_path / "expected/split/st01/asm"
    full.mkdir(parents=True)
    (full / "stage_core.s").write_text("glabel Zz_row\n    /* 0 80100020 00000000 */  jal        func_8001\nendlabel Zz_row\n")
    (full / "text_80100200.s").write_text("glabel func_80100200\n    /* 0 80100200 00000000 */  nop\nendlabel func_80100200\n")
    assert "jal" in families.function_asm(tmp_path, "st01", "Zz_row")
    assert "nop" in families.function_asm(tmp_path, "st01", "func_80100200")
    assert families.function_asm(tmp_path, "st01", "Zz_missing") is None


def test_a_named_matching_member_in_a_renamed_file_stays_in_its_family(tmp_path):
    _setup(tmp_path)
    (tmp_path / "src/ovl/st03/area_spawns_and_forest_scenes.c").rename(tmp_path / "src/ovl/st03/stage_core.c")
    (tmp_path / "src/ovl/st03/stage_core.c").write_text("void Zz_row(void) {\n}\n")
    e = tmp_path / "expected/split/st03/asm"
    (e / "text.s").rename(e / "stage_core.s")
    (e / "stage_core.s").write_text((e / "stage_core.s").read_text().replace("func_80100010", "Zz_row"))
    funcs = [func(u, 0x80100010, 0x20, "h1") for u in ("st01", "st02", "st03")]
    fams = families.build_families(funcs, families.scan_sources(tmp_path), tmp_path, names={("st03", 0x80100010): "Zz_row"})
    by_unit = {m["unit"]: m for m in fams[0]["members"]}
    assert len(fams[0]["members"]) == 3 and by_unit["st03"]["state"] == "MATCHING" and by_unit["st03"]["file"] == "stage_core"
    assert families.classify(fams[0])["cls"] == "apply"


def _setup(tmp_path):
    for unit, d in (("st01", "D_80120364"), ("st02", "D_80115ADC"), ("st03", "D_80120364")):
        (tmp_path / f"src/ovl/{unit}").mkdir(parents=True)
    (tmp_path / "src/ovl/st01/title_screen.c").write_text(
        'INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/title_screen", func_80100010);\n')
    (tmp_path / "src/ovl/st02/opening_flight_scene.c").write_text(
        'INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/opening_flight_scene", func_80100010);\n')
    (tmp_path / "src/ovl/st03/area_spawns_and_forest_scenes.c").write_text("void func_80100010(void) {\n}\n")
    for unit, d in (("st01", "D_80120364"), ("st02", "D_80115ADC")):
        p = tmp_path / f"asm/us/ovl/{unit}/nonmatchings/text"
        p.mkdir(parents=True)
        (p / "func_80100010.s").write_text(ASM.format(name="func_80100010", size=0x20, addr=0x80100010, d=d, c="Pool_take_class40_actor"))
    e = tmp_path / "expected/split/st03/asm"
    e.mkdir(parents=True)
    (e / "text.s").write_text("glabel func_80100010\n" + ASM.format(name="x", size=0, addr=0x80100010, d="D_80120364", c="Pool_take_class40_actor").split("glabel x\n")[1].replace("endlabel x", "endlabel func_80100010"))


def test_build_families_classifies_apply_and_renames(tmp_path):
    _setup(tmp_path)
    funcs = [func(u, 0x80100010, 0x20, "h1") for u in ("st01", "st02", "st03")] + [func("st01", 0x80100200, 0x20, "h2")]
    fams = families.build_families(funcs, families.scan_sources(tmp_path), tmp_path)
    assert len(fams) == 1                        # h2 has one member only
    fam = families.classify(fams[0])
    assert fam["cls"] == "apply" and len(fam["targets"]) == 2
    assert fam["shape_ok"] and not fam["verbatim"]       # st02's data symbol is another name
    assert families.classify(fams[0], exclude=("st01", "st02"))["cls"] == "done"
    text = families.summary(fams)
    assert "with a MATCHING member (apply): 1 families, 2 copies, 64 bytes" in text


def test_uncertain_and_wrong_size_pieces_are_dropped(tmp_path):
    _setup(tmp_path)
    funcs = [func("st01", 0x80100010, 0x20, "h1"), func("st02", 0x80100010, 0x20, "h1"),
             func("st03", 0x80100010, 0x20, "h1", reasons=("promoted_only",))]
    assert len(families.build_families(funcs, families.scan_sources(tmp_path), tmp_path)[0]["members"]) == 2
    funcs = [func("st01", 0x80100010, 0x20, "h1"), func("st02", 0x80100010, 0x20, "h1"),
             func("st03", 0x80100010, 0x20, "h1", reasons=("indirect_dispatch",))]
    assert len(families.build_families(funcs, families.scan_sources(tmp_path), tmp_path)[0]["members"]) == 3
    funcs = [func("st01", 0x80100010, 0x24, "h1"), func("st02", 0x80100010, 0x20, "h1")]       # st01's piece is 4 bytes longer than its asm header
    assert families.build_families(funcs, families.scan_sources(tmp_path), tmp_path) == []
    trivial = [func("st01", 0x80100010, 0x10, "h3"), func("st02", 0x80100010, 0x10, "h3")]      # 4 words: trivial, never a family
    assert families.build_families(trivial, families.scan_sources(tmp_path), tmp_path) == []


def test_bucket_boundaries():
    """The limits are exclusive: a count falls in the first row whose limit it is below (labels 1, 2, 3, 4-5, 6-9, 10+)."""
    got = {n: families.bucket(n, families.COPY_BUCKETS) for n in (1, 2, 3, 4, 5, 6, 9, 10, 11, 40)}
    assert got == {1: "1", 2: "2", 3: "3", 4: "4-5", 5: "4-5", 6: "6-9", 9: "6-9", 10: "10+", 11: "10+", 40: "10+"}
    sizes = {n: families.bucket(n, families.SIZE_BUCKETS) for n in (20, 127, 128, 255, 256, 599, 600, 999, 1000, 4000)}
    assert sizes == {20: "<128", 127: "<128", 128: "128-255", 255: "128-255", 256: "256-599", 599: "256-599", 600: "600-999",
                     999: "600-999", 1000: "1000+", 4000: "1000+"}


def _rows(text, section):
    """{row label: first cell (the <128 B column)} of one table of the summary."""
    part = text.split(section)[1].split("\n\n")[0]
    return {ln.split()[0]: ln.split()[1] for ln in part.splitlines() if ln[:1].isdigit()}


def test_summary_rows_by_copy_count():
    """A family with n targets is counted in the row of n; an apply family with one target has a row of its own."""
    def fam(n, with_c):
        ms = [{"unit": f"st{i:02x}", "name": "func_80100010", "state": "ASM", "file": "text", "size": 100, "syms": ["a"], "jtbl": False} for i in range(n)]
        if with_c:
            ms.append({"unit": "st63", "name": "func_80100010", "state": "MATCHING", "file": "text", "size": 100, "syms": ["a"], "jtbl": False})
        return {"size": 100, "members": ms}
    for n, label in ((2, "2"), (3, "3"), (4, "4-5"), (5, "4-5"), (6, "6-9"), (9, "6-9"), (10, "10+")):
        rows = _rows(families.summary([fam(n, False)]), "all ASM (match one, apply the rest)")
        assert rows[label] == f"1/{n}/{n * 100}", (n, rows)
        assert [k for k, v in rows.items() if v != "0/0/0"] == [label], (n, rows)
    rows = _rows(families.summary([fam(1, True)]), "with a MATCHING member (apply)")
    assert rows["1"] == "1/1/100" and [k for k, v in rows.items() if v != "0/0/0"] == ["1"]
    assert "1" not in _rows(families.summary([fam(3, False)]), "all ASM (match one, apply the rest)")   # no empty one-copy row there


def test_named_functions_are_read_as_members(tmp_path):
    """A function with a name of its own (docs/naming.md) is a C definition, an INCLUDE_ASM or a header like `func_<ADDR>` was."""
    src = ('INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/title_screen", Zz_named_asm);\n'
           "void Zz_named_c(StgRec *arg0) {\n    arg0->f00 = 1;\n}\n"
           "void func_80100050(void) {}\n"
           "static void helper(int x)\n{\n    if (x) {\n    }\n}\n")
    got = families.scan_source(src)
    assert got["Zz_named_asm"] == ("ASM", "asm/us/ovl/st01/nonmatchings/title_screen")
    assert got["Zz_named_c"] == ("MATCHING", None) and got["func_80100050"] == ("MATCHING", None) and got["helper"] == ("MATCHING", None)
    assert "if" not in got
    assert families.asm_size(ASM.format(name="Zz_named_asm", size=0x20, addr=0x80100010, d="D_1", c="c"), "Zz_named_asm") == 0x20


def test_unit_names_reads_the_symbols_files(tmp_path):
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.ovl.st03.txt").write_text("Zz_row = 0x80100010; // type:func\nD_80100100 = 0x80100100;\n")
    (cfg / "symbols.us.main.txt").write_text("Zz_main = 0x80010400; // type:func size:0x10\n")
    (cfg / "symbols.us.main.psyq.txt").write_text("Zz_lib = 0x80068100; // type:func\n")
    (cfg / "symbols.us.main.extern.txt").write_text("Zz_overlay = 0x80100010; // type:func\n")
    assert families.unit_names(tmp_path) == {("st03", 0x80100010): "Zz_row", ("main", 0x80010400): "Zz_main"}


def test_a_family_whose_members_are_named_in_their_symbols_files(tmp_path):
    """The members of a named family are found under their names: C in st03, ASM in st01 and st02 (those stay func_)."""
    _setup(tmp_path)
    (tmp_path / "src/ovl/st03/area_spawns_and_forest_scenes.c").write_text("void Zz_row(void) {\n}\n")
    (tmp_path / "asm/us/ovl/st03").mkdir(parents=True, exist_ok=True)
    e = tmp_path / "expected/split/st03/asm/area_spawns_and_forest_scenes.s"
    e.write_text(e.read_text().replace("func_80100010", "Zz_row"))
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.ovl.st03.txt").write_text("Zz_row = 0x80100010; // type:func\n")
    funcs = [func(u, 0x80100010, 0x20, "h1") for u in ("st01", "st02", "st03")]
    sources = families.scan_sources(tmp_path)
    assert families.build_families(funcs, sources, tmp_path)[0]["members"][-1]["state"] == "UNKNOWN"      # without the names: a piece no source names
    fams = families.build_families(funcs, sources, tmp_path, names=families.unit_names(tmp_path))
    by_unit = {m["unit"]: m for m in fams[0]["members"]}
    assert by_unit["st03"]["name"] == "Zz_row" and by_unit["st03"]["state"] == "MATCHING"
    assert by_unit["st01"]["name"] == "func_80100010" and by_unit["st01"]["state"] == "ASM"
    assert families.classify(fams[0])["cls"] == "apply" and len(fams[0]["targets"]) == 2


# extent mode (m7-sceneal1): members from the full disassembly's function extents


def _extent_asm(name, start, size):
    """A full-disassembly file of one function: its header and the first instruction line (the address the extent starts at)."""
    return (f"nonmatching {name}, 0x{size:X}\n\nglabel {name}\n    /* {start & 0xFFFF:X} {start:08X} 00000000 */  nop\nendlabel {name}\n")


def test_symbol_extents_read_the_headers_of_the_full_disassembly(tmp_path):
    d = tmp_path / "expected/split/st01/asm"
    d.mkdir(parents=True)
    (d / "text.s").write_text(_extent_asm("func_80100010", 0x80100010, 0x18) + _extent_asm("Named_one", 0x80100028, 0x8))
    (d / "text_b.s").write_text(_extent_asm("Alias_of_it", 0x80100010, 0x18))   # a second name at a known start: the first wins
    assert families.symbol_extents(tmp_path, "st01") == [("func_80100010", 0x80100010, 0x18), ("Named_one", 0x80100028, 0x8)]
    assert families.symbol_extents(tmp_path, "st02") == []


def _words(*ws):
    return b"".join(w.to_bytes(4, "little") for w in ws)


def test_extent_functions_find_a_copy_the_piece_mode_would_cut(tmp_path):
    """Two units hold the same 6-word function (synthetic words: addiu sp; jal X; nop; addiu sp; jr ra; nop), its jal targets differing:
    one family. A trivial 2-word body stays out unless keep_trivial."""
    body = lambda target: _words(0x27BDFFE8, 0x0C000000 | target, 0, 0x27BD0018, 0x03E00008, 0)
    empty = _words(0x03E00008, 0)
    blobs = [dupes.Blob("st01", "stage", 0x80100000, body(0x40000) + empty, [(0x80100000, 0x80100020)]),
             dupes.Blob("st02", "stage", 0x80100000, _words(0, 0) + body(0x40100) + empty, [(0x80100000, 0x80100028)])]
    extents = {"st01": [("func_80100000", 0x80100000, 0x18), ("Empty_a", 0x80100018, 8)],
               "st02": [("Copy_b", 0x80100008, 0x18), ("Empty_b", 0x80100020, 8), ("Past_end", 0x80100028, 8)]}
    funcs, names = families.extent_functions(blobs, tmp_path, extents_of=lambda root, unit: extents[unit])
    assert names == {("st01", 0x80100000): "func_80100000", ("st01", 0x80100018): "Empty_a",
                     ("st02", 0x80100008): "Copy_b", ("st02", 0x80100020): "Empty_b"}       # Past_end lies outside the payload
    assert all(f.certain for f in funcs)
    by = {(f.unit, f.start): f for f in funcs}
    assert by["st01", 0x80100000].exact_hash == by["st02", 0x80100008].exact_hash
    sources = {("st01", "func_80100000"): {"state": "MATCHING", "file": "src/ovl/st01/title_screen.c", "asmdir": None},
               ("st02", "Copy_b"): {"state": "ASM", "file": "src/ovl/st02/opening_flight_scene.c", "asmdir": None},
               ("st01", "Empty_a"): {"state": "MATCHING", "file": "src/ovl/st01/title_screen.c", "asmdir": None},
               ("st02", "Empty_b"): {"state": "ASM", "file": "src/ovl/st02/opening_flight_scene.c", "asmdir": None}}
    asm_of = lambda root, unit, name, asmdir: "    jal        func_80031498\n"
    fams = families.build_families(funcs, sources, tmp_path, asm_of=asm_of, names=names)
    assert [sorted(m["name"] for m in f["members"]) for f in fams] == [["Copy_b", "func_80100000"]]
    assert families.classify(fams[0])["cls"] == "apply"
    fams = families.build_families(funcs, sources, tmp_path, asm_of=asm_of, names=names, keep_trivial=True)
    assert sorted(sorted(m["name"] for m in f["members"]) for f in fams) == [["Copy_b", "func_80100000"], ["Empty_a", "Empty_b"]]


REAL_UNITS = {"st00", "st0f", "st13", "st17", "st19", "st1a"}


def _real_extent_families():
    root = Path(__file__).resolve().parents[1]
    if not all((root / "expected/split" / u / "asm").is_dir() for u in REAL_UNITS):
        pytest.skip("needs `make expected` (the full disassembly)")
    try:
        blobs, _ = dupes.gather_blobs("us")
    except (OSError, FileNotFoundError) as e:
        pytest.skip(f"needs the extracted game files: {e}")
    blobs = [b for b in blobs if b.unit in REAL_UNITS]
    funcs, names = families.extent_functions(blobs, root)
    return families.build_families(funcs, families.scan_sources(root), root, names=names | families.unit_names(root))


def _family_of(fams, unit, name):
    return next((f for f in fams if any(m["unit"] == unit and m["name"] == name for m in f["members"])), None)


def test_extent_mode_finds_the_two_known_copies_of_m7_stgprop1():
    """m7-stgprop1's two cases the piece mode drops: st13 Stg_sprite_fx_init is a copy of the Stg_sprite_fx_init family, and the object-table
    installers st19 / st1a Stg_install_object_tables (func_8010055C / func_801006F8 until m7-stgapply59 r1) are copies of
    St17_install_scratchpad_tables and st0f's installer."""
    fams = _real_extent_families()
    sprite = _family_of(fams, "st13", "Stg_sprite_fx_init")  # func_80104654 until m7-extfam1 r1 gave it the family name
    assert sprite is not None and {"st00", "st13"} <= {m["unit"] for m in sprite["members"] if m["name"] == "Stg_sprite_fx_init"}
    assert sprite["size"] == 0x290
    installer = _family_of(fams, "st19", "Stg_install_object_tables")  # func_8010055C until m7-stgapply59 r1
    assert installer is not None and installer is _family_of(fams, "st1a", "Stg_install_object_tables")
    assert ("st17", "St17_install_scratchpad_tables") in {(m["unit"], m["name"]) for m in installer["members"]}
    assert "st0f" in {m["unit"] for m in installer["members"]}
    assert installer["size"] == 0x70
