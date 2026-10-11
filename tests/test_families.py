"""Tests for tools/families.py on synthetic fixtures: C sources and asm text written here, dupes.Func pieces built by hand. No game bytes (docs/legal.md)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import dupes  # noqa: E402
import families  # noqa: E402

SRC = '''#include "common.h"
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100010);

void func_80100020(void) {}

#ifdef NON_MATCHING
void func_80100030(void) {}
#else
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100030);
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
    assert got["func_80100010"] == ("ASM", "asm/us/ovl/st01/nonmatchings/text")
    assert got["func_80100030"][0] == "FUNCTIONAL"
    assert got["func_80100020"] == ("MATCHING", None)
    assert got["func_80100040"] == ("MATCHING", None)
    assert "func_80100030" in got and got["func_80100030"][0] != "MATCHING"


def test_symbol_sequence_and_shape():
    asm = ASM.format(name="func_80100010", size=0x20, addr=0x80100010, d="D_80120364", c="func_80031498")
    assert families.symbol_sequence(asm) == ["D_80120364", "D_80120364", "func_80031498", "D_80120364"]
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
    own = tmp_path / "asm/us/ovl/st01/nonmatchings/text"
    own.mkdir(parents=True)
    (own / "func_80100020.s").write_text("OWN")
    assert families.function_asm(tmp_path, "st01", "func_80100020") == "OWN"


def _setup(tmp_path):
    for unit, d in (("st01", "D_80120364"), ("st02", "D_80115ADC"), ("st03", "D_80120364")):
        (tmp_path / f"src/ovl/{unit}").mkdir(parents=True)
    (tmp_path / "src/ovl/st01/text.c").write_text(
        'INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100010);\n')
    (tmp_path / "src/ovl/st02/text.c").write_text(
        'INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100010);\n')
    (tmp_path / "src/ovl/st03/text.c").write_text("void func_80100010(void) {\n}\n")
    for unit, d in (("st01", "D_80120364"), ("st02", "D_80115ADC")):
        p = tmp_path / f"asm/us/ovl/{unit}/nonmatchings/text"
        p.mkdir(parents=True)
        (p / "func_80100010.s").write_text(ASM.format(name="func_80100010", size=0x20, addr=0x80100010, d=d, c="func_80031498"))
    e = tmp_path / "expected/split/st03/asm"
    e.mkdir(parents=True)
    (e / "text.s").write_text("glabel func_80100010\n" + ASM.format(name="x", size=0, addr=0x80100010, d="D_80120364", c="func_80031498").split("glabel x\n")[1].replace("endlabel x", "endlabel func_80100010"))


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
