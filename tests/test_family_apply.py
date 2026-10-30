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
    t = ("extern s16 D_800B51C4[], D_800B51C6[], D_800B51C8[];\nextern u8 D_80100000;\ns32 *Offset_rotate_y(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);\n"
         "void func_80100010(void) {\n}\n")
    assert fa.decl_lines(t, "D_800B51C8") == ["extern s16 D_800B51C8[];"]
    assert fa.decl_lines(t, "D_800B51C4") == ["extern s16 D_800B51C4[];"]
    assert fa.decl_lines(t, "D_80100000") == ["extern u8 D_80100000;"]
    assert fa.decl_lines(t, "Offset_rotate_y") == ["s32 *Offset_rotate_y(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);"]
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


def test_plan_copy_renames_and_declares_what_a_copied_macro_uses(tmp_path):
    """review P2 1 (m7-families1): a `#define VALUE D_80100000` copied with the body is renamed like the body, and the symbol is declared in the copy."""
    src, tgt = make_tree(tmp_path)
    s = tmp_path / "src/ovl/st90/text.c"
    s.write_text(s.read_text().replace("s32 func_80100010(s32 a) {", "#define VALUE D_80100000\ns32 func_80100010(s32 a) {").replace(
        "return D_80100000 + a", "return VALUE + a"))
    t = tmp_path / "src/ovl/st91/text.c"
    t.write_text('#include "common.h"\n\nINCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert [n for n, _ in p["macros"]] == ["VALUE"] and "#define VALUE D_80200008" in p["macros"][0][1]
    assert "extern s32 D_80200008;" in p["add"]
    fa.write_copy(p)
    out = t.read_text()
    assert "#define VALUE D_80100000" not in out and "extern s32 D_80200008;" in out and out.index("extern s32 D_80200008;") < out.index("return VALUE")


def test_plan_copy_copies_a_macro_used_only_inside_another_copied_macro(tmp_path):
    """review P2 2 (m7-families2): `#define INNER D_80100000`, `#define OUTER INNER`, a body using OUTER only: both come along, INNER's symbol is renamed and declared."""
    src, tgt = make_tree(tmp_path)
    s = tmp_path / "src/ovl/st90/text.c"
    s.write_text(s.read_text().replace("s32 func_80100010(s32 a) {", "#define INNER D_80100000\n#define OUTER INNER\ns32 func_80100010(s32 a) {").replace(
        "return D_80100000 + a", "return OUTER + a"))
    t = tmp_path / "src/ovl/st91/text.c"
    t.write_text('#include "common.h"\n\nINCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert sorted(n for n, _ in p["macros"]) == ["INNER", "OUTER"]
    assert "#define INNER D_80200008" in "".join(b for _, b in p["macros"]) and "#define OUTER INNER" in "".join(b for _, b in p["macros"])
    assert "extern s32 D_80200008;" in p["add"] and not [w for w in p["warns"] if "D_80" in w]
    fa.write_copy(p)
    out = t.read_text()
    assert "D_80100000" not in out and out.index("extern s32 D_80200008;") < out.index("return OUTER")


def test_plan_copy_moves_a_declaration_below_the_copy_instead_of_duplicating_it(tmp_path):
    """review P2 4 (m7-families1): the copy's file already declares the symbol further down: one declaration, moved above the copy."""
    src, tgt = make_tree(tmp_path)
    t = tmp_path / "src/ovl/st91/text.c"
    t.write_text('#include "common.h"\n\nINCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n\nextern s32 D_80200008;\nvoid other(void) {\n}\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert p["add"] == ["extern s32 D_80200008;"] and p["remove"] == ["extern s32 D_80200008;"]
    fa.write_copy(p)
    out = t.read_text()
    assert out.count("extern s32 D_80200008;") == 1 and out.index("extern s32 D_80200008;") < out.index("func_80200010(s32 a)")


def test_plan_copy_reports_a_type_disagreement_with_a_declaration_below_the_copy(tmp_path):
    src, tgt = make_tree(tmp_path)
    t = tmp_path / "src/ovl/st91/text.c"
    t.write_text('#include "common.h"\n\nINCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n\nextern u8 D_80200008;\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert any(w.startswith("TYPE D_80200008") for w in p["warns"]) and p["remove"] == []


def test_type_blocks_one_line_struct_typedef_ends_on_its_line():
    # a one-line `typedef struct { ... } T;` once ran on to the next `\n} Name;`, through the prototype and the next function (m7-families13)
    t = ("/* A box. */\ntypedef struct { s16 w0, w1; } StgBox; /* PS1-layout, 4 bytes */\nPS1_LAYOUT(StgBox, 4);\n\n"
         "s16 func_80100200(StgBox *a);\n\n/* The next. */\ns16 func_80100200(StgBox *a) {\n    return a->w0;\n}\n\n"
         "typedef struct {\n    int a;\n} Next;\n")
    b = fa.type_blocks(t)
    assert set(b) == {"StgBox", "Next"}
    assert b["StgBox"] == "/* A box. */\ntypedef struct { s16 w0, w1; } StgBox; /* PS1-layout, 4 bytes */\nPS1_LAYOUT(StgBox, 4);\n"
    assert b["Next"] == "typedef struct {\n    int a;\n} Next;\n"


def test_type_blocks_block_struct_keeps_nested_braces_and_preprocessor_lines():
    t = "typedef struct {\n    struct {\n        int x;\n    } in;\n#if 1\n    int y;\n#endif\n\n    int z;\n} Outer;\nint f(void) {\n}\n} Late;\n"
    assert fa.type_blocks(t) == {"Outer": t[:t.index("int f")]}


def test_plan_copy_copies_only_the_typedef_when_a_prototype_and_a_function_follow_it(tmp_path):
    src, tgt = make_tree(tmp_path)
    s = tmp_path / "src/ovl/st90/text.c"
    s.write_text(s.read_text().replace("/* Adds one.", "typedef struct { int a; } Box;\ns32 func_80100300(Box *b);\n\ns32 func_80100300(Box *b) {\n    return 0;\n}\n\n/* Adds one.")
                 .replace("s32 func_80100010(s32 a) {", "s32 func_80100010(s32 a) {\n    Box *b;"))
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert [n for n, _ in p["types"]] == ["Box"]
    assert p["types"][0][1] == "typedef struct { int a; } Box;\n"
    assert "func_80100300" not in "".join(b for _, b in p["types"])
    assert p["body"].count("{\n") == 1                      # the copy is the source function alone


def test_plan_copy_warns_when_the_copys_file_defines_a_used_type_below_the_copy(tmp_path):
    src, tgt = make_tree(tmp_path)
    s = tmp_path / "src/ovl/st90/text.c"
    s.write_text(s.read_text().replace("/* Adds one.", "typedef struct {\n    int a;\n} Box;\n/* Adds one.").replace("s32 func_80100010(s32 a) {", "s32 func_80100010(s32 a) {\n    Box *b;"))
    d = tmp_path / "src/ovl/st91/text.c"
    d.write_text(d.read_text() + "typedef struct {\n    short a;\n} Box;\n")
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert [n for n, _ in p["types"]] == ["Box"]
    assert any(w.startswith("TYPE Box: the unit defines it below the copy") for w in p["warns"])


def test_plan_copy_replaces_a_whole_functional_block(tmp_path):
    src, tgt = make_tree(tmp_path)
    tgt["state"] = "FUNCTIONAL"
    (tmp_path / "src/ovl/st91/text.c").write_text(
        '#include "common.h"\nextern s32 D_80200008;\n\n#ifdef NON_MATCHING\n/* FUNCTIONAL: old. */\nvoid func_80200010(void) {\n}\n#else\n'
        'INCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n#endif\n\nvoid after(void) {\n}\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert p["warns"] == [] or all(w.startswith("NODECL") for w in p["warns"])
    fa.write_copy(p)
    out = (tmp_path / "src/ovl/st91/text.c").read_text()
    assert "NON_MATCHING" not in out and "#endif" not in out and "INCLUDE_ASM" not in out and "FUNCTIONAL" not in out
    assert "s32 func_80200010(s32 a) {" in out and out.rstrip().endswith("void after(void) {\n}")


def test_plan_copy_warns_when_a_functional_block_defines_another_function(tmp_path):
    src, tgt = make_tree(tmp_path)
    tgt["state"] = "FUNCTIONAL"
    (tmp_path / "src/ovl/st91/text.c").write_text(
        '#include "common.h"\n\n#ifdef NON_MATCHING\nstatic s32 helper(s32 x) {\n    return x;\n}\nvoid func_80200010(void) {\n}\n#else\n'
        'INCLUDE_ASM("asm/us/ovl/st91/nonmatchings/text", func_80200010);\n#endif\n')
    p = fa.plan_copy(src, tgt, "st90", root=tmp_path)
    assert any(w.startswith("BLOCK helper") for w in p["warns"])
