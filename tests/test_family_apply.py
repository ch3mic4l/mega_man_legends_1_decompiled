"""tools/family_apply.py: the pieces that write a family's copies (definition extraction with its comment, positional symbol renaming, declaration
lines, the whole copy plan on a scratch tree). Nothing here needs game data."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import family_apply as fa  # noqa: E402

SRC_C = '''#include "common.h"
extern s32 D_80100000;

/* Adds one.
 * Second line. */
s32 func_80100010(s32 a) {
    return D_80100000 + a + func_80100100(a);
}

void func_80100200(void) {
}
'''


def test_find_definition_takes_the_comment_above():
    a, b = fa.find_definition(SRC_C, "func_80100010")
    text = SRC_C[a:b]
    assert text.startswith("/* Adds one.") and text.endswith("}\n") and "func_80100200" not in text


def test_find_definition_without_comment_and_missing():
    a, b = fa.find_definition(SRC_C, "func_80100200")
    assert SRC_C[a:b] == "void func_80100200(void) {\n}\n"
    assert fa.find_definition(SRC_C, "func_8010FFFF") is None


def test_rename_text_is_whole_word_and_simultaneous():
    m = {"D_80100000": "D_80200000", "D_80200000": "D_80100000", "func_80100010": "func_80200010"}
    assert fa.rename_text("D_80100000 D_80200000 D_801000000 func_80100010(x)", m) == "D_80200000 D_80100000 D_801000000 func_80200010(x)"


def test_position_map():
    assert fa.position_map(["a", "b", "a"], ["x", "y", "x"]) == {"a": "x", "b": "y"}


def test_decl_lines_variable_prototype_and_declarator_list():
    t = ("extern s16 D_800B51C4[], D_800B51C6[], D_800B51C8[];\nextern u8 D_80100000;\ns32 *func_80030058(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);\n"
         "void func_80100010(void) {\n}\n")
    assert fa.decl_lines(t, "D_800B51C8") == ["extern s16 D_800B51C8[];"]
    assert fa.decl_lines(t, "D_800B51C4") == ["extern s16 D_800B51C4[];"]
    assert fa.decl_lines(t, "D_80100000") == ["extern u8 D_80100000;"]
    assert fa.decl_lines(t, "func_80030058") == ["s32 *func_80030058(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);"]
    assert fa.decl_lines(t, "func_80100010") == []


def make_tree(tmp_path):
    for u, extra in (("st90", "extern s32 D_80100000;\n"), ("st91", "")):
        d = tmp_path / "src/ovl" / u
        d.mkdir(parents=True)
    (tmp_path / "include").mkdir()
    (tmp_path / "include/common.h").write_text("typedef int s32;\n")
    (tmp_path / "src/ovl/st90/text.c").write_text(SRC_C)
    (tmp_path / "src/ovl/st91/text.c").write_text('#include "common.h"\nextern s32 D_80200008;\n\nINCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n')
    src = {"unit": "st90", "name": "func_80100010", "file": "text", "syms": ["D_80100000", "func_80100100"]}
    tgt = {"unit": "st91", "name": "func_80200010", "file": "text", "syms": ["D_80200008", "func_80200100"]}
    return src, tgt


def test_plan_copy_renames_by_position_and_adds_declarations(tmp_path):
    src, tgt = make_tree(tmp_path)
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert "D_80200008 + a + func_80200100(a)" in p["body"] and "s32 func_80200010(s32 a) {" in p["body"]
    assert "The same function as st90's func_80100010" in p["body"]
    assert p["add"] == []                                   # D_80200008 is declared; func_80200100 has no declaration line in the source: warned
    assert any(w.startswith("NODECL func_80200100") or w.startswith("NODECL func_80100100") for w in p["warns"])
    fa.write_copy(p)
    out = (tmp_path / "src/ovl/st91/text.c").read_text()
    assert "INCLUDE_ASM" not in out and "s32 func_80200010(s32 a) {" in out and out.startswith('#include "common.h"')


def test_plan_copy_reports_a_type_disagreement(tmp_path):
    src, tgt = make_tree(tmp_path)
    (tmp_path / "src/ovl/st91/text.c").write_text(
        '#include "common.h"\nextern u8 D_80200008;\n\nINCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert any(w.startswith("TYPE D_80200008") for w in p["warns"])


def test_type_blocks_struct_with_comment_and_layout_line_and_one_line_typedef():
    t = ("typedef void SlotFn(int *);\n/* The tail. */\ntypedef struct {\n    int a;\n} Box;\nPS1_LAYOUT(Box, 4);\nint x;\n")
    b = fa.type_blocks(t)
    assert set(b) == {"SlotFn", "Box"}
    assert b["Box"].startswith("/* The tail. */") and b["Box"].endswith("PS1_LAYOUT(Box, 4);\n")


def test_plan_copy_copies_a_type_the_source_file_defines(tmp_path):
    src, tgt = make_tree(tmp_path)
    s = tmp_path / "src/ovl/st90/text.c"
    s.write_text(s.read_text().replace("s32 func_80100010(s32 a) {", "s32 func_80100010(s32 a) {\n    Box *b;").replace("/* Adds one.", "typedef struct {\n    int a;\n} Box;\n/* Adds one."))
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert [n for n, _ in p["types"]] == ["Box"]


def test_macro_blocks_with_continuation_lines():
    t = "#include \"x.h\"\n/* Reach. */\n#define FX(r) \\\n    ((Fx *)(r))\n#define ONE 1\nint y;\n"
    b = fa.macro_blocks(t)
    assert set(b) == {"FX", "ONE"} and b["FX"].startswith("/* Reach. */") and b["FX"].endswith("((Fx *)(r))\n")


def test_current_name_follows_a_renamed_symbol(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.main.txt").write_text("Camera_move_start = 0x80039FAC; // type:func\n")
    (tmp_path / "config/symbols.us.ovl.st90.txt").write_text("Stg_thing = 0x80100010; // type:func\n")
    assert fa.current_name("st90", "func_80039FAC", tmp_path) == "Camera_move_start"
    assert fa.current_name("st90", "func_80100010", tmp_path) == "Stg_thing"
    assert fa.current_name("st90", "func_80100020", tmp_path) == "func_80100020"
    assert fa.current_name("st90", "Other_name", tmp_path) == "Other_name"
