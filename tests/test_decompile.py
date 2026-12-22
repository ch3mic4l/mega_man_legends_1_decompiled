"""tools/decompile.py and tools/m2ctx.py: the INCLUDE_ASM line (finding it, refusing, replacing it), m2c's
declaration lines made into C, the context cleanup, and the whole tool on a synthetic project (a made-up
function in the shape of splat's output). Tests on the real game's asm skip when `asm/`, `objdiff.json` or the
expected objects are absent."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import decompile  # noqa: E402
import m2ctx  # noqa: E402

AS = "mipsel-linux-gnu-as"
CPP = __import__("configure").CPP
needs_tools = pytest.mark.skipif(shutil.which(AS) is None or shutil.which(CPP) is None,
                                 reason="needs the mipsel binutils and cpp")
needs_m2c = pytest.mark.skipif(not (Path(sys.executable).parent / "m2c").is_file() and shutil.which("m2c") is None,
                               reason="needs m2c (.venv)")

FOLDER = "asm/us/main/nonmatchings/game"


# --- the INCLUDE_ASM line ------------------------------------------------------------------------------

def line(func, folder=FOLDER):
    return f'INCLUDE_ASM("{folder}", {func});'


def test_find_include_asm_plain():
    text = "\n".join(["#include \"common.h\"", "", line("func_A"), "", line("func_B"), ""])
    assert decompile.find_include_asm(text, "func_B") == [(4, FOLDER, False)]
    assert decompile.find_include_asm(text, "func_C") == []


def test_find_include_asm_is_exact_about_the_name():
    text = line("func_A1") + "\n" + line("func_A") + "\n"
    assert decompile.find_include_asm(text, "func_A") == [(1, FOLDER, False)]


def test_find_include_asm_ignores_other_shapes():
    text = "\n".join(["// " + line("func_A"), "/* " + line("func_A") + " */", "x = 1; " + line("func_A"),
                      "INCLUDE_RODATA(\"a\", func_A);"])
    assert decompile.find_include_asm(text, "func_A") == []


def test_find_include_asm_ignores_multiline_comments_and_strings():
    text = f"/*\n{line('func_A')}\n*/\nvoid func_A(void) {{}}\n"
    assert decompile.find_include_asm(text, "func_A") == []
    with pytest.raises(decompile.DecompError, match="already C"):
        decompile.locate(text, "func_A", "src/x.c")
    text = f"/*\n{line('func_A')}\n*/\n{line('func_A')}\n// {line('func_A')}\n"      # a real call beside them
    assert decompile.find_include_asm(text, "func_A") == [(3, FOLDER, False)]
    text = f'const char *s = "\\\n{line("func_A")}";\n'                                  # inside a string
    assert decompile.find_include_asm(text, "func_A") == []
    text = f"//  comment \\\n{line('func_A')}\n"                                          # `//` continued
    assert decompile.find_include_asm(text, "func_A") == []


def test_find_include_asm_refuses_a_comment_running_onto_the_next_line():
    text = f"{line('func_A')} /* note\nmore */\n"
    with pytest.raises(decompile.DecompError, match="comment"):
        decompile.find_include_asm(text, "func_A")


@pytest.mark.parametrize("head", [
    "/* function note\n */ ",                 # a comment from an earlier line ends before the macro
    "/* a\nb */   ",
    "/* closed */ ",                           # a comment that opens and closes before the macro
])
def test_find_include_asm_refuses_anything_before_the_macro_on_its_line(head):
    text = f"{head}{line('func_A')}\nint survivor = 7;\n/* next note */\n"
    with pytest.raises(decompile.DecompError, match="precedes"):
        decompile.find_include_asm(text, "func_A")
    with pytest.raises(decompile.DecompError, match="precedes"):
        decompile.locate(text, "func_A", "src/x.c")
    assert decompile.find_include_asm(f"int x; {line('func_A')}\n", "func_A") == []      # live code before: no match


def test_locate_refusal_leaves_the_source_unchanged(tmp_path):
    text = f"/* function note\n */ {line('func_A')}\nint survivor = 7;\n/* next note */\n"
    src = tmp_path / "x.c"
    src.write_text(text)
    with pytest.raises(decompile.DecompError):
        decompile.locate(src.read_text(), "func_A", str(src))
    assert src.read_text() == text


def test_find_include_asm_directive_in_a_comment_is_not_a_directive():
    text = f"/*\n#ifdef NON_MATCHING\n*/\n{line('func_A')}\n#if 0 // NON_MATCHING\n#endif\n"
    assert decompile.find_include_asm(text, "func_A") == [(3, FOLDER, False)]


def test_find_include_asm_tolerates_spacing_and_a_trailing_comment():
    text = f'  INCLUDE_ASM( "{FOLDER}" ,func_A ) ;  // note\n'
    assert decompile.find_include_asm(text, "func_A") == [(0, FOLDER, False)]


@pytest.mark.parametrize("prefix, suffix", [
    ("#ifdef NON_MATCHING\nvoid func_A(void) {}\n#else", "#endif"),      # the FUNCTIONAL shape
    ("#ifdef NON_MATCHING", "#endif"),
    ("#ifndef NON_MATCHING", "#endif"),
    ("#if defined(NON_MATCHING) && 1", "#endif"),
    ("#ifdef X\n#ifdef NON_MATCHING\n#else\n#ifdef Y", "#endif\n#endif\n#endif\n#endif"),
    ("#if defined(VERSION_US) && \\\n    !defined(NON_MATCHING)", "#endif"),                   # continued directive
    ("#if defined(VERSION_US) && \\\r\n    !defined(NON_MATCHING)", "#endif"),
    ("#if VERSION_US", "#elif defined(NON_MATCHING)\nint x;\n#endif"),                       # a later branch
    ("#ifdef VERSION_US", "#else NON_MATCHING\n#endif"),                                     # the #else itself
    ("#if 1", "#elif NON_MATCHING\n#endif"),
])
def test_find_include_asm_flags_a_non_matching_block(prefix, suffix):
    text = f"{prefix}\n{line('func_A')}\n{suffix}\n"
    found = decompile.find_include_asm(text, "func_A")
    assert len(found) == 1 and found[0][2] is True


def test_find_include_asm_other_conditionals_are_not_non_matching():
    text = f"#ifdef VERSION_US\n{line('func_A')}\n#endif\n#ifdef NON_MATCHING\nint x;\n#endif\n{line('func_B')}\n"
    assert decompile.find_include_asm(text, "func_A")[0][2] is False
    assert decompile.find_include_asm(text, "func_B")[0][2] is False        # the block closed before it


def test_locate_returns_the_line_and_folder():
    text = "\n".join(["a", line("func_A"), "b"])
    assert decompile.locate(text, "func_A", "src/x.c") == (1, FOLDER)


def test_locate_refuses_when_not_there_twice_or_non_matching():
    with pytest.raises(decompile.DecompError, match="already C"):
        decompile.locate("void func_A(void) {}\n", "func_A", "src/x.c")
    with pytest.raises(decompile.DecompError, match=r"2 times .*lines 1, 3"):
        decompile.locate(line("func_A") + "\nx\n" + line("func_A") + "\n", "func_A", "src/x.c")
    with pytest.raises(decompile.DecompError, match="NON_MATCHING"):
        decompile.locate(f"#ifdef NON_MATCHING\n{line('func_A')}\n#endif\n", "func_A", "src/x.c")


def test_replace_line_touches_only_that_line():
    text = "a\r\n" + line("func_A") + "\n\n\nz   \n"
    out = decompile.replace_line(text, 1, ["void func_A(void) {", "}"])
    assert out == "a\r\nvoid func_A(void) {\n}\n\n\nz   \n"
    assert decompile.replace_line("x\n", 0, ["y"]) == "y\n"


def test_replace_line_uses_the_line_ending_of_the_replaced_line():
    text = "a\r\n" + line("func_A") + "\r\n\r\nz\r\n"
    assert decompile.replace_line(text, 1, ["x", "", "y"]) == "a\r\nx\r\n\r\ny\r\n\r\nz\r\n"
    text = "a\r\n" + line("func_A")                                    # last line, no final newline
    assert decompile.replace_line(text, 1, ["x", "y"]) == "a\r\nx\r\ny"


def test_replace_line_does_not_touch_a_neighbour_with_the_same_text():
    text = "\n".join([line("func_A"), line("func_B"), line("func_A")])
    assert decompile.replace_line(text, 1, ["C"]).split("\n") == [line("func_A"), "C", line("func_A")]


# --- m2c's declarations ---------------------------------------------------------------------------------

@pytest.mark.parametrize("raw, fixed", [
    ("? Thread_request_reopen();                                  /* extern */", "void Thread_request_reopen();"),
    ("? Thread_request_reopen(? *);                               /* extern */", "void Thread_request_reopen();"),
    ("? func_80013F60(void *);                            /* extern */", "void func_80013F60(void *);"),
    ("s32 Card_screen_step(?);                               /* extern */", "s32 Card_screen_step();"),
    ("void DrawOTag(void *, s32);                         /* extern */", "void DrawOTag(void *, s32);"),
    ("? * f(s32);                                         /* extern */", "void * f(s32);"),
    ("extern s16 Fade_timer;", "extern s16 Fade_timer;"),
    ("extern ? Fade_timer;", "extern s32 Fade_timer;"),
    ("extern ? * D_80059BCC;", "extern void * D_80059BCC;"),
    ("extern ? func_800155A4;", "void func_800155A4();"),
    ("extern u8 D_80059BCC[];", "extern u8 D_80059BCC[];"),
    ("extern ? D_80059BCC[4];", "extern s32 D_80059BCC[4];"),
])
def test_fix_declaration(raw, fixed):
    assert decompile.fix_declaration(raw) == fixed


def test_fix_declaration_takes_a_function_the_symbol_files_name_for_one():
    """An address-taken symbol of unknown type is a function if its name is `func_*` or the unit's symbol files say
    `type:func` (`funcs`), else data."""
    funcs = {"Zz_made_up"}
    assert decompile.fix_declaration("extern ? Zz_made_up;", funcs) == "void Zz_made_up();"
    assert decompile.fix_declaration("extern ? Zz_made_up;") == "extern s32 Zz_made_up;"
    assert decompile.fix_declaration("extern ? Zz_data;", funcs) == "extern s32 Zz_data;"
    assert decompile.fix_declaration("extern ? func_80000000;", funcs) == "void func_80000000();"
    assert decompile.fix_declaration("extern ? Zz_made_up[4];", funcs) == "void Zz_made_up();"   # as `func_*` always did
    assert decompile.new_declarations([["extern ? Zz_made_up;"], ["extern ? Zz_data;"]], set(), funcs) == [
        "void Zz_made_up();", "extern s32 Zz_data;"]


def test_fix_declaration_leaves_other_lines_alone():
    assert decompile.fix_declaration("typedef int foo;") == "typedef int foo;"


def test_new_declarations_skips_what_the_context_has_and_repeats():
    decls = [["extern s16 D_1;"], ["extern s16 D_2;"], ["void f(void *);"], ["extern s16 D_2;"],
             ["? g();  /* extern */"], ["extern u8 D_3[4];"], ["extern u8 D_3[];"]]
    assert decompile.new_declarations(decls, {"D_1", "f"}) == ["extern s16 D_2;", "void g();", "extern u8 D_3[4];"]


def test_new_declarations_keeps_multiline_structs_whole():
    s1 = ["struct _m2c_stack_a {", "    s32 x;", "    s32 y;", "};                                  /* size = 0x8 */"]
    s2 = ["struct _m2c_stack_b {", "    s32 x;", "};                                  /* size = 0x4 */"]
    out = decompile.new_declarations([s1, ["extern s32 D_1;"], s2, ["extern s32 D_1;"]], {"x", "y", "int"})
    assert out == [*s1, "", "extern s32 D_1;", "", *s2]


def test_split_output_keeps_inferred_structs_whole():
    out = ("struct _m2c_stack_a {\n    s32 x;\n};                                  /* size = 0x4 */\n\n"
           "struct _m2c_stack_b {\n    s32 x;\n};                                  /* size = 0x4 */\n\n"
           "extern s32 D_1;\n? g();                                            /* extern */\n\n"
           "void f(void) {\n    g();\n}\n")
    groups, body = decompile.split_output(out)
    assert [len(g) for g in groups] == [3, 3, 1, 1]
    assert groups[0][1] == groups[1][1] == "    s32 x;"
    lines = decompile.new_declarations(groups, set())
    assert lines.count("    s32 x;") == 2 and lines.count("};                                  /* size = 0x4 */") == 2
    assert body == ["void f(void) {", "    g();", "}"]


def test_declared_identifier():
    di = decompile.declared_identifier
    assert di("extern s32 D_1;") == "D_1"
    assert di("extern u8 D_1[4];") == "D_1"
    assert di("extern u8 D_1[]; /* c */") == "D_1"
    assert di("void * f(s32 a, s32 b);") == "f"
    assert di("s32 t = 4;") == "t"
    assert di("extern s32 a, b;") is None
    assert di("struct S s = { 1, 2 };") == "s"
    assert di("struct S {") is None and di("struct S { s32 x; };") is None
    assert di("struct S;") is None and di("typedef s32 T;") is None
    assert di("void (*fp)(s32);") is None


def test_context_identifiers():
    ctx = ("typedef int s32;\nstruct S {\n    s32 x;\n};\nextern s32 D_1;\ns32 f(s32 a,\n      s32 b);\n"
           "s32 tbl[] = { 1, 2 };\nextern s32 a, b;\n")
    assert decompile.context_identifiers(ctx) == {"D_1", "f", "tbl"}


def test_generated_comment_cannot_end_a_comment_early():
    hint = decompile.SMALL_DATA_HINT.format(g=32)
    assert hint.count("*/") == 1 and hint.endswith("*/")


def test_gp_symbols():
    asm = "lw $v0, %gp_rel(D_80097864)($gp)\nlui $at, %hi(D_800D9BD0)\nsw $v0, %gp_rel(D_1)($gp)"
    assert decompile.gp_symbols(asm) == {"D_80097864", "D_1"}


def test_mark_absolute_data_flags_only_non_gp_data_in_a_gp_unit():
    decls = ["extern s32 D_1;", "extern s32 D_2;", "void func_3();", "void f(void *);"]
    out = decompile.mark_absolute_data(decls, {"D_1"}, 32)
    assert out[0] == "extern s32 D_1;"
    assert out[1].startswith("extern s32 D_2; /* not $gp") and "32" in out[1]
    assert out[2:] == decls[2:]
    assert decompile.mark_absolute_data(decls, set(), 0) == decls          # -G0 units: nothing is gp-relative


def test_m2c_macros_and_unknown_types():
    assert decompile.m2c_macros(["  M2C_BREAK(1);", "x = M2C_MEMCPY_ALIGNED(a);", "M2C_BREAK(2);"]) == \
        ["M2C_BREAK", "M2C_MEMCPY_ALIGNED"]
    assert decompile.m2c_macros(["x = 1;"]) == []
    assert decompile.unknown_types(["    *(? **)0x1F800068 = &D_1;"])
    assert decompile.unknown_types(["    ? temp;"])
    assert not decompile.unknown_types(["    x = a ? b : c;", "    if (x ? 1 : 2) {}"])


def test_split_output():
    out = "void g();\nextern s32 D_1;\n\nvoid f(void) {\n    g();\n}\n"
    decls, body = decompile.split_output(out)
    assert decls == [["void g();"], ["extern s32 D_1;"]]
    assert body == ["void f(void) {", "    g();", "}"]
    decls, body = decompile.split_output("s32 f(void *arg0) {\n    return 1;\n}\n")
    assert decls == [] and body[0] == "s32 f(void *arg0) {"
    with pytest.raises(decompile.DecompError, match="could not find"):
        decompile.split_output("void g();\n")


def test_block_for():
    assert decompile.block_for(["d1", "d2"], ["b"]) == ["d1", "d2", "", "b"]
    assert decompile.block_for([], ["b"]) == ["b"]


def test_data_dir():
    assert decompile.data_dir("asm/us/main/nonmatchings/game") == Path("asm/us/main/data")
    assert decompile.data_dir("asm/us/ovl/st05/nonmatchings/title_intro_raid_scenes") == Path("asm/us/ovl/st05/data")
    with pytest.raises(decompile.DecompError, match="nonmatchings"):
        decompile.data_dir("asm/us/main/game")


def test_asm_inputs_pick_the_files_that_define_a_symbol_the_function_uses(tmp_path):
    (tmp_path / FOLDER).mkdir(parents=True)
    fdir = tmp_path / FOLDER
    # func_A: an overlay-style table (data .s), a shared rodata blob (INCLUDE_RODATA file) and a unit rodata file
    (fdir / "func_A.s").write_text("lw $v0, %lo(jtbl_100)($at)\nla $a0, D_300\nla $a1, D_400\n")
    (fdir / "D_300.s").write_text("dlabel D_300\n.word 1\n")
    (fdir / "D_500.s").write_text("dlabel D_500\n")
    data = tmp_path / "asm/us/main/data"
    data.mkdir()
    (data / "psyq.rodata.s").write_text("dlabel D_400\ndlabel jtbl_999\n")
    (data / "data.data.s").write_text("dlabel jtbl_100\n.word .L1\ndlabel D_400\n")
    (data / "other.data.s").write_text("dlabel jtbl_200\n")
    files = decompile.asm_inputs(tmp_path, FOLDER, "func_A")
    assert [f.name for f in files] == ["func_A.s", "D_300.s", "psyq.rodata.s", "data.data.s"]
    # a function that already defines its own table (migrated rodata) needs nothing else
    (fdir / "func_B.s").write_text(".section .rodata\ndlabel jtbl_100\n.section .text\nlw $v0, %lo(jtbl_100)($at)\n")
    assert [f.name for f in decompile.asm_inputs(tmp_path, FOLDER, "func_B")] == ["func_B.s"]
    (fdir / "func_D.s").write_text("nop\n")
    assert [f.name for f in decompile.asm_inputs(tmp_path, FOLDER, "func_D")] == ["func_D.s"]
    with pytest.raises(decompile.DecompError, match="is missing"):
        decompile.asm_inputs(tmp_path, FOLDER, "func_C")


def test_foreign_jtbls_are_the_tables_the_function_does_not_define(tmp_path):
    (tmp_path / FOLDER).mkdir(parents=True)
    fdir = tmp_path / FOLDER
    (fdir / "func_A.s").write_text("lw $v0, %lo(jtbl_100)($at)\nlw $v1, %lo(jtbl_200)($at)\nla $a0, D_300\n")
    assert decompile.foreign_jtbls(tmp_path, FOLDER, "func_A") == ["jtbl_100", "jtbl_200"]
    (fdir / "func_B.s").write_text("dlabel jtbl_100\nlw $v0, %lo(jtbl_100)($at)\nlw $v1, %lo(jtbl_200)($at)\n")
    assert decompile.foreign_jtbls(tmp_path, FOLDER, "func_B") == ["jtbl_200"]


# --- raw-word jump tables (overlay `data` files) -------------------------------------------------------------

SWITCH_S = """\
nonmatching func_80001200, 0x3C

glabel func_80001200
    /* 0 80001200 00000000 */  sltiu      $v0, $a0, 0x3
    /* 4 80001204 00000000 */  beqz       $v0, .L80001234
    /* 8 80001208 00000000 */   sll       $v0, $a0, 2
    /* C 8000120C 00000000 */  lui        $at, %hi(jtbl_80100030)
    /* 10 80001210 00000000 */  addu       $at, $at, $v0
    /* 14 80001214 00000000 */  lw         $v0, %lo(jtbl_80100030)($at)
    /* 18 80001218 00000000 */  nop
    /* 1C 8000121C 00000000 */  jr         $v0
    /* 20 80001220 00000000 */   nop
    /* 24 80001224 00000000 */  j          .L80001234
    /* 28 80001228 00000000 */   sw        $zero, 0x0($a1)
    /* 2C 8000122C 00000000 */  addiu      $v0, $zero, 0x1
    /* 30 80001230 00000000 */  sw         $v0, 0x4($a1)
.L80001234:
    /* 34 80001234 00000000 */  jr         $ra
    /* 38 80001238 00000000 */   nop
endlabel func_80001200
"""

# splat's overlay data file before the table was recognised: raw addresses, no `.L` label at the case targets
SWITCH_DATA = """\
.section .data, "wa"

nonmatching D_80100000

dlabel D_80100000
    /* 0 80100000 00000000 */ .word 0x00000003

nonmatching jtbl_80100030

dlabel jtbl_80100030
    /* 30 80100030 00000000 */ .word 0x80001224
    /* 34 80100034 00000000 */ .word 0x8000122C
    /* 38 80100038 00000000 */ .word 0x80001234

nonmatching D_80100040

dlabel D_80100040
    /* 40 80100040 00000000 */ .word 0x80001224
"""


def test_relabel_jump_tables_names_the_case_targets_of_raw_word_tables():
    fn, (data,) = decompile.relabel_jump_tables(SWITCH_S, [SWITCH_DATA])
    # the table the function uses: every word that is the address of one of its instructions becomes `.L<ADDR>`
    assert "/* 30 80100030 00000000 */ .word .L80001224\n" in data
    assert ".word .L8000122C\n" in data and ".word .L80001234\n" in data
    # another block of the file is not a table of this function: left alone, even with an instruction's address
    assert "/* 40 80100040 00000000 */ .word 0x80001224" in data
    assert "/* 0 80100000 00000000 */ .word 0x00000003" in data
    # a label before each case target that had none; the existing one is not doubled
    assert fn.count(".L80001224:") == 1 and fn.count(".L8000122C:") == 1 and fn.count(".L80001234:") == 1
    assert fn.index(".L80001224:") < fn.index("/* 24 80001224") and fn.index(".L8000122C:") < fn.index("/* 2C 8000122C")
    # an address outside the function stays a raw word
    outside = SWITCH_DATA.replace("0x80001234", "0x80009999")
    assert ".word 0x80009999" in decompile.relabel_jump_tables(SWITCH_S, [outside])[1][0]
    # nothing left to do (a table already in the form): the texts come back unchanged; no table: unchanged too
    assert decompile.relabel_jump_tables(fn, [data]) == (fn, [data])
    plain = "glabel f\n    /* 0 80001000 00000000 */  nop\n"
    assert decompile.relabel_jump_tables(plain, [SWITCH_DATA]) == (plain, [SWITCH_DATA])


def test_patched_inputs_only_copies_what_changed(tmp_path):
    fn, data = tmp_path / "func_80001200.s", tmp_path / "data.data.s"
    fn.write_text(SWITCH_S)
    data.write_text(SWITCH_DATA)
    scratch = tmp_path / "scratch"
    scratch.mkdir()
    out = decompile.patched_inputs([fn, data], scratch)
    assert [p.parent for p in out] == [scratch] * 2 and fn.read_text() == SWITCH_S
    assert ".word .L80001224" in out[1].read_text() and data.read_text() == SWITCH_DATA
    plain = tmp_path / "plain.s"
    plain.write_text("glabel f\n")
    assert decompile.patched_inputs([plain], scratch) == [plain]


def test_a_descriptively_named_overlay_jump_table_in_a_data_s_is_still_found(tmp_path):
    """A table renamed from `jtbl_<ADDR>` (the symbols file lists it as data): found by the structure of its block, not by its spelling.
    The data `.s` is selected, the table is reported foreign and its raw targets become `.L` labels."""
    folder = "asm/us/ovl/st05/nonmatchings/title_intro_raid_scenes"
    fdir = tmp_path / folder
    fdir.mkdir(parents=True)
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.ovl.st05.txt").write_text("Named_cases = 0x80100030;\nPlain_data = 0x80100040;\n")
    (fdir / "func_80001200.s").write_text(SWITCH_S.replace("jtbl_80100030", "Named_cases"))
    data = tmp_path / "asm/us/ovl/st05/data"
    data.mkdir(parents=True)
    (data / "text.data.s").write_text(SWITCH_DATA.replace("jtbl_80100030", "Named_cases"))
    (data / "unrelated.data.s").write_text("dlabel Unrelated\n.word 0x80001224\n")
    assert [f.name for f in decompile.asm_inputs(tmp_path, folder, "func_80001200")] == ["func_80001200.s", "text.data.s"]
    assert decompile.foreign_jtbls(tmp_path, folder, "func_80001200") == ["Named_cases"]
    fn = (fdir / "func_80001200.s").read_text()
    new_fn, (new_data,) = decompile.relabel_jump_tables(fn, [(data / "text.data.s").read_text()])
    assert "/* 30 80100030 00000000 */ .word .L80001224\n" in new_data and ".word .L8000122C\n" in new_data
    assert "/* 40 80100040 00000000 */ .word 0x80001224" in new_data                       # not the function's table: untouched
    assert new_fn.count(".L8000122C:") == 1
    # a data symbol that is no table (words that are not the function's instruction addresses) is not taken
    (fdir / "func_80001300.s").write_text("/* 0 80001300 00000000 */  lw $v0, %lo(Plain_data)($at)\n")
    (data / "text.data.s").write_text("dlabel Plain_data\n.word 0x80009999\n.word 0x00000003\n")
    assert [f.name for f in decompile.asm_inputs(tmp_path, folder, "func_80001300")] == ["func_80001300.s"]
    assert decompile.foreign_jtbls(tmp_path, folder, "func_80001300") == []


@needs_tools
@needs_m2c
def test_decompile_takes_a_switch_whose_table_is_raw_words(project, capsys):
    """m2c alone dies on this with "jtbl list must not be empty"."""
    (project / FOLDER / "func_80001200.s").write_text(SWITCH_S)
    (project / "asm/us/main/data").mkdir()
    (project / "asm/us/main/data/data.data.s").write_text(SWITCH_DATA)
    with (project / "src/main/game.c").open("a") as f:
        f.write(f"\n{line('func_80001200')}\n")
    src = project / "expected2.s"
    src.write_text(".set noreorder\n.text\n"
                   ".globl func_80001000\n.type func_80001000,@function\nfunc_80001000:\nnop\n.size func_80001000,.-func_80001000\n"
                   ".globl func_80001200\n.type func_80001200,@function\nfunc_80001200:\nnop\n.size func_80001200,.-func_80001200\n")
    subprocess.run([AS, "-march=r3000", "-o", str(project / "expected/us/main/game.c.o"), str(src)], check=True)
    assert decompile.main(["func_80001200"], root=project) == 0
    out = capsys.readouterr().out
    assert "switch (" in out and "case 0:" in out and "case 1:" in out
    assert ".L80001224:" not in (project / FOLDER / "func_80001200.s").read_text()     # the files on disk are untouched
    assert (project / "asm/us/main/data/data.data.s").read_text() == SWITCH_DATA


def named_project(project, func_s, data_s, symbols):
    """`project` with a switch function, its data `.s` and a symbols file naming the table (a table renamed from `jtbl_<ADDR>`)."""
    (project / FOLDER / "func_80001200.s").write_text(func_s)
    (project / "asm/us/main/data").mkdir(exist_ok=True)
    (project / "asm/us/main/data/data.data.s").write_text(data_s)
    (project / "config").mkdir(exist_ok=True)
    (project / "config/symbols.us.main.txt").write_text(symbols)
    with (project / "src/main/game.c").open("a") as f:
        f.write(f"\n{line('func_80001200')}\n")
    src = project / "expected2.s"
    src.write_text(".set noreorder\n.text\n"
                   ".globl func_80001000\n.type func_80001000,@function\nfunc_80001000:\nnop\n.size func_80001000,.-func_80001000\n"
                   ".globl func_80001200\n.type func_80001200,@function\nfunc_80001200:\nnop\n.size func_80001200,.-func_80001200\n")
    subprocess.run([AS, "-march=r3000", "-o", str(project / "expected/us/main/game.c.o"), str(src)], check=True)


@needs_tools
@needs_m2c
def test_decompile_takes_a_switch_whose_raw_word_table_was_named(project, capsys):
    """m2c reads a table only under a `jtbl`/`jpt_`/`lbl_`/`jumptable_` name: the descriptive one gets a `jtbl_<ADDR>` alias in the scratch inputs
    (definition and every operand); the repository files keep the name. Without the alias m2c dies with "Unable to determine jump table"."""
    named_project(project, SWITCH_S.replace("jtbl_80100030", "Named_cases"), SWITCH_DATA.replace("jtbl_80100030", "Named_cases"),
                  "Named_cases = 0x80100030;\n")
    # the alias itself: definition and operands consistent, address-based, the named symbol gone from the copies
    fn, (data,) = decompile.relabel_jump_tables(SWITCH_S.replace("jtbl_80100030", "Named_cases"), [SWITCH_DATA.replace("jtbl_80100030", "Named_cases")])
    assert "Named_cases" not in fn + data and fn.count("jtbl_80100030") == 2 and "dlabel jtbl_80100030" in data and "nonmatching jtbl_80100030" in data
    assert decompile.main(["func_80001200"], root=project) == 0
    out = capsys.readouterr().out
    assert "switch (" in out and "case 0:" in out and "case 1:" in out
    assert "Named_cases" in (project / FOLDER / "func_80001200.s").read_text() and "jtbl_80100030" not in (project / FOLDER / "func_80001200.s").read_text()
    assert "Named_cases" in (project / "asm/us/main/data/data.data.s").read_text()


# an invented ordinary data block that holds an address inside the function, which the function only loads and returns
KNOWN_CODES_S = """\
nonmatching func_80001200, 0x10

glabel func_80001200
    /* 0 80001200 00000000 */  lui        $v0, %hi(Known_codes)
    /* 4 80001204 00000000 */  lw         $v0, %lo(Known_codes)($v0)
    /* 8 80001208 00000000 */  jr         $ra
    /* C 8000120C 00000000 */   nop
endlabel func_80001200
"""

KNOWN_CODES_DATA = """\
.section .data, "wa"

nonmatching Known_codes

dlabel Known_codes
    /* 0 80100000 00000000 */ .word 0x80001208
"""


def test_ordinary_data_holding_an_address_of_the_function_is_no_jump_table(tmp_path):
    """The structure of the block (one in-function address) is not evidence: nothing feeds a `jr` from it."""
    folder = "asm/us/main/nonmatchings/game"
    (tmp_path / folder).mkdir(parents=True)
    (tmp_path / "asm/us/main/data").mkdir(parents=True)
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.main.txt").write_text("Known_codes = 0x80100000;\n")
    (tmp_path / folder / "func_80001200.s").write_text(KNOWN_CODES_S)
    (tmp_path / "asm/us/main/data/data.data.s").write_text(KNOWN_CODES_DATA)
    assert decompile.table_names(KNOWN_CODES_S, [KNOWN_CODES_DATA]) == set()
    assert decompile.foreign_jtbls(tmp_path, folder, "func_80001200") == []
    assert decompile.relabel_jump_tables(KNOWN_CODES_S, [KNOWN_CODES_DATA]) == (KNOWN_CODES_S, [KNOWN_CODES_DATA])
    # a symbols-file `type:jtbl` is explicit provenance: then it is one
    assert decompile.table_names(KNOWN_CODES_S, [KNOWN_CODES_DATA], {"Known_codes"}) == {"Known_codes"}
    (tmp_path / "config/symbols.us.main.txt").write_text("Known_codes = 0x80100000; // type:jtbl\n")
    assert decompile.foreign_jtbls(tmp_path, folder, "func_80001200") == ["Known_codes"]
    # evidence needs the shape: a loaded word that is overwritten before the `jr`, or an index that was never scaled, is no switch
    over = KNOWN_CODES_S.replace("jr         $ra", "jr         $v1")
    assert decompile.switch_tables(over) == set()
    assert decompile.switch_tables(SWITCH_S.replace("jtbl_80100030", "Named_cases")) == {"Named_cases"}
    assert decompile.switch_tables(SWITCH_S.replace("addu       $at, $at, $v0\n", "").replace("jtbl_80100030", "Named_cases")) == set()
    assert decompile.switch_tables(SWITCH_S.replace("lw         $v0, %lo(jtbl_80100030)($at)", "lw         $v1, %lo(jtbl_80100030)($at)")) == set()


@needs_tools
@needs_m2c
def test_decompile_keeps_ordinary_data_numeric(project, capsys):
    """Before: the data was taken for a table and its word became `.L80001208` (an unknown pointer type with an invalid C identifier in m2c's
    output). Now the data stays a numeric `s32` global that the function returns."""
    named_project(project, KNOWN_CODES_S, KNOWN_CODES_DATA, "Known_codes = 0x80100000;\n")
    assert decompile.main(["func_80001200"], root=project) == 0
    cap = capsys.readouterr()
    assert ".L8" not in cap.out and "switch" not in cap.out
    assert "s32 func_80001200(void) {\n    return Known_codes;\n}" in cap.out and "extern s32 Known_codes;" in cap.out



# --- a table block ends with zero alignment padding (splat emits it) ----------------------------------------

PADDED_DATA = SWITCH_DATA.replace("    /* 38 80100038 00000000 */ .word 0x80001234\n",
                                  "    /* 38 80100038 00000000 */ .word 0x80001234\n    /* 3C 8010003C 00000000 */ .word 0x00000000\n")
NAMED_PADDED_S = SWITCH_S.replace("jtbl_80100030", "Named_cases")
NAMED_PADDED_DATA = PADDED_DATA.replace("jtbl_80100030", "Named_cases")


def test_a_padded_descriptively_named_table_is_classified_aliased_and_listed(tmp_path):
    assert "0x00000000" in NAMED_PADDED_DATA
    # classification: trailing zero words after the case entries are part of the block; the evidence (the `jr` shape) is still needed
    assert decompile.table_names(NAMED_PADDED_S, [NAMED_PADDED_DATA]) == {"Named_cases"}
    for pad in ("0x0", "0", "0x00000000\n    .word 0x00000000"):
        data = NAMED_PADDED_DATA.replace(".word 0x00000000\n", f".word {pad}\n", 1)
        assert decompile.table_names(NAMED_PADDED_S, [data]) == {"Named_cases"}, pad
    # padding is not a case entry: nothing but padding, padding before an entry, or a non-target word after the entries is no table
    only_pad = NAMED_PADDED_DATA.replace("0x80001224", "0x00000000").replace("0x8000122C", "0x00000000").replace("0x80001234", "0x00000000")
    assert decompile.table_names(NAMED_PADDED_S, [only_pad]) == set()
    before = NAMED_PADDED_DATA.replace("0x80001224", "0x00000000", 1)
    assert decompile.table_names(NAMED_PADDED_S, [before]) == set()
    other = NAMED_PADDED_DATA.replace(".word 0x00000000\n", ".word 0x00000003\n", 1)
    assert decompile.table_names(NAMED_PADDED_S, [other]) == set()
    # no switch / `type:jtbl` evidence: padded ordinary data holding an address of the function is still data
    assert decompile.table_names(KNOWN_CODES_S, [KNOWN_CODES_DATA + "    .word 0x00000000\n"]) == set()
    assert decompile.table_names(KNOWN_CODES_S, [KNOWN_CODES_DATA + "    .word 0x00000000\n"], {"Known_codes"}) == {"Known_codes"}
    # aliasing: definition and operands consistent, the padding word kept
    fn, (data,) = decompile.relabel_jump_tables(NAMED_PADDED_S, [NAMED_PADDED_DATA])
    assert "Named_cases" not in fn + data and fn.count("jtbl_80100030") == 2 and "dlabel jtbl_80100030" in data
    assert ".word 0x00000000" in data and ".word .L80001234" in data
    # the unpadded table is unchanged
    assert decompile.table_names(SWITCH_S.replace("jtbl_80100030", "Named_cases"), [SWITCH_DATA.replace("jtbl_80100030", "Named_cases")]) == {"Named_cases"}


@needs_tools
@needs_m2c
def test_decompile_takes_a_padded_named_switch_table(project, capsys):
    """m2c produced "Unable to determine jump table" (rc 1) for a descriptive name with a trailing padding word, with and without `type:jtbl`."""
    named_project(project, NAMED_PADDED_S, NAMED_PADDED_DATA, "Named_cases = 0x80100030;\n")
    assert decompile.main(["func_80001200"], root=project) == 0
    out = capsys.readouterr().out
    assert "switch (" in out and "case 0:" in out and "case 1:" in out
    assert "Named_cases" in (project / "asm/us/main/data/data.data.s").read_text()


@needs_tools
@needs_m2c
def test_decompile_takes_a_padded_switch_table_listed_as_type_jtbl(project, capsys):
    """The `type:jtbl` route: a switch the `jr` shape does not recognise (the index scaled by `sllv`, not `sll`) is a table once the symbols file says so."""
    odd = NAMED_PADDED_S.replace("sll       $v0, $a0, 2", "sllv      $v0, $a0, $a2")
    assert decompile.switch_tables(odd) == set()
    assert decompile.table_names(odd, [NAMED_PADDED_DATA]) == set()
    assert decompile.table_names(odd, [NAMED_PADDED_DATA], {"Named_cases"}) == {"Named_cases"}
    named_project(project, odd, NAMED_PADDED_DATA, "Named_cases = 0x80100030; // type:jtbl\n")
    assert decompile.main(["func_80001200"], root=project) == 0
    out = capsys.readouterr().out
    assert "switch (" in out and "case 0:" in out


def test_link_of_a_nonmatchings_folder():
    assert decompile.link_of("asm/us/main/nonmatchings/game") == "main"
    assert decompile.link_of("asm/us/ovl/st03/nonmatchings/area_spawns_and_forest_scenes") == "st03"
    assert decompile.link_of("asm/us/logo/nonmatchings/logo") == "logo"


def test_type_jtbl_of_another_unit_is_no_provenance_here(tmp_path):
    """A LOGO or overlay `type:jtbl` entry of the same name as an ordinary main datum must not turn the datum into a table."""
    folder = "asm/us/main/nonmatchings/game"
    (tmp_path / folder).mkdir(parents=True)
    (tmp_path / "asm/us/main/data").mkdir(parents=True)
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.main.txt").write_text("Known_codes = 0x80100000;\n")
    (tmp_path / "config/symbols.us.logo.txt").write_text("Known_codes = 0x80200000; // type:jtbl\n")
    (tmp_path / "config/symbols.us.ovl.st03.txt").write_text("Known_codes = 0x80300000; // type:jtbl\n")
    (tmp_path / folder / "func_80001200.s").write_text(KNOWN_CODES_S)
    (tmp_path / "asm/us/main/data/data.data.s").write_text(KNOWN_CODES_DATA)
    assert decompile.foreign_jtbls(tmp_path, folder, "func_80001200") == []
    assert decompile.relabel_jump_tables(KNOWN_CODES_S, [KNOWN_CODES_DATA]) == (KNOWN_CODES_S, [KNOWN_CODES_DATA])
    # main's own entry is provenance in main, and an overlay sees main's too
    (tmp_path / "config/symbols.us.main.txt").write_text("Known_codes = 0x80100000; // type:jtbl\n")
    assert decompile.foreign_jtbls(tmp_path, folder, "func_80001200") == ["Known_codes"]


# --- m2ctx: the context ----------------------------------------------------------------------------------

def test_strip_function_bodies_keeps_types_and_initialisers():
    text = ("typedef struct { int a; int b; } S;\n"
            "struct T { int x; };\n"
            "int table[] = { 1, 2, 3 };\n"
            "int f(int a) { if (a) { return \"}\"[0]; } return '}'; }\n"
            "static int g(void) {\n    return 1;\n}\n"
            "int h(int);\n"
            "enum E { A, B };\n")
    out = m2ctx.strip_function_bodies(text)
    assert out == ("typedef struct { int a; int b; } S;\n"
                   "struct T { int x; };\n"
                   "int table[] = { 1, 2, 3 };\n"
                   "int f(int a);\n"
                   "static int g(void);\n"
                   "int h(int);\n"
                   "enum E { A, B };\n")


def test_strip_function_bodies_keeps_compound_literals():
    text = ("struct S s = (struct S){1};\n"
            "struct S t = { (struct S){1}, 2 };\n"
            "int *p = (int[]){ 1, 2 };\n"
            "int f(int a) { return ((struct S){1}).x; }\n"
            "int (*fp)(int) = (int (*)(int)){0};\n"
            "int g(int a[sizeof(int) == 4 ? 1 : 2]) { return 0; }\n")
    assert m2ctx.strip_function_bodies(text) == (
        "struct S s = (struct S){1};\n"
        "struct S t = { (struct S){1}, 2 };\n"
        "int *p = (int[]){ 1, 2 };\n"
        "int f(int a);\n"
        "int (*fp)(int) = (int (*)(int)){0};\n"
        "int g(int a[sizeof(int) == 4 ? 1 : 2]);\n")


def test_clean_drops_hash_lines_bodies_and_stray_semicolons():
    text = ('# 1 "x.c"\n#pragma foo\ntypedef int s32;\n\n;\n;\n\n\nvoid f(void) { s32 x; }\n;\nextern s32 D_1;\n'
            '#   3 "y.h"\n')
    assert m2ctx.clean(text) == "typedef int s32;\n\nvoid f(void);\nextern s32 D_1;\n"


def test_clean_output_parses_with_pycparser():
    parser = pytest.importorskip("m2c_pycparser.c_parser")          # m2c's own pycparser, the one that reads it
    text = m2ctx.clean("typedef int s32;\nstruct S { s32 a; };\ns32 f(struct S *p) { return p->a; }\n;\n"
                       "extern s32 D_1;\n")
    parser.CParser().parse(text)


def test_unit_name_from_objdiff_or_the_path(tmp_path):
    (tmp_path / "objdiff.json").write_text(json.dumps({"units": [
        {"name": "main/game", "metadata": {"source_path": "src/main/game.c"}}]}))
    assert m2ctx.unit_name_for(tmp_path, tmp_path / "src/main/game.c") == "main/game"
    assert m2ctx.unit_name_for(tmp_path, tmp_path / "src/main/new.c") == "main/new"
    assert m2ctx.unit_name_for(tmp_path, tmp_path / "src/ovl/st05/title_intro_raid_scenes.c") == "st05/title_intro_raid_scenes"
    assert m2ctx.unit_name_for(tmp_path, tmp_path / "src/logo/main.c") == "logo/main"
    with pytest.raises(m2ctx.CtxError, match="not a unit source"):
        m2ctx.unit_name_for(tmp_path, tmp_path / "tools/x.c")


# --- the whole tool on a synthetic project ------------------------------------------------------------------

FUNC_S = """\
nonmatching func_80001000, 0x28

glabel func_80001000
    /* 0 80001000 00000000 */  lw         $v0, %gp_rel(D_80002000)($gp)
    /* 4 80001004 00000000 */  nop
    /* 8 80001008 00000000 */  beqz       $v0, .L80001018
    /* C 8000100C 00000000 */   nop
    /* 10 80001010 00000000 */  jal        func_80003000
    /* 14 80001014 00000000 */   nop
.L80001018:
    /* 18 80001018 00000000 */  lui        $at, %hi(D_80004000)
    /* 1C 8000101C 00000000 */  sw         $zero, %lo(D_80004000)($at)
    /* 20 80001020 00000000 */  jr         $ra
    /* 24 80001024 00000000 */   nop
endlabel func_80001000
"""

C_SOURCE = f"""\
#include "common.h"

extern s32 D_80002000;
#if 0
extern s32 D_80004000;
void func_80003000(void);
#endif
/*
void func_80003000();
extern s32 D_80004000;
*/
void other(void) {{ extern s32 D_80004000; }}

{line('func_80001000')}

{line('func_80001100')}
"""


@pytest.fixture
def project(tmp_path):
    """A project root with a `main/game` unit holding one INCLUDE_ASM'd function and one more line."""
    if shutil.which(AS) is None or shutil.which(CPP) is None:
        pytest.skip("needs the mipsel binutils and cpp")
    (tmp_path / "include").symlink_to(ROOT / "include")
    (tmp_path / "src/main").mkdir(parents=True)
    (tmp_path / "src/main/game.c").write_text(C_SOURCE)
    (tmp_path / FOLDER).mkdir(parents=True)
    (tmp_path / FOLDER / "func_80001000.s").write_text(FUNC_S)
    src = tmp_path / "expected.s"
    src.write_text(".set noreorder\n.text\n.globl func_80001000\n.type func_80001000,@function\n"
                   "func_80001000:\nnop\n.size func_80001000,.-func_80001000\n")
    (tmp_path / "expected/us/main").mkdir(parents=True)
    subprocess.run([AS, "-march=r3000", "-o", str(tmp_path / "expected/us/main/game.c.o"), str(src)], check=True)
    (tmp_path / "objdiff.json").write_text(json.dumps({"units": [{
        "name": "main/game", "base_path": "build/us/main/game.c.o", "target_path": "expected/us/main/game.c.o",
        "metadata": {"source_path": "src/main/game.c"}}]}))
    return tmp_path


def test_m2ctx_context_of_a_project(project):
    path, name = m2ctx.build_context(project, project / "src/main/game.c")
    assert name == "main/game"
    assert path == project / "build/us/ctx/main/game.ctx.c"
    text = path.read_text()
    assert "typedef sint32 s32;" in text and "extern s32 D_80002000;" in text
    assert "INCLUDE_ASM" not in text and "\n#" not in text and "asm" not in text.replace("typedef", "")


def test_m2ctx_main(project, capsys):
    assert m2ctx.main([str(project / "src/main/game.c"), "--stdout"], root=project) == 0
    out = capsys.readouterr().out
    assert "extern s32 D_80002000;" in out
    assert m2ctx.main([str(project / "nope.c")], root=project) == 2


@needs_tools
@needs_m2c
def test_decompile_prints_and_does_not_write_by_default(project, capsys):
    before = (project / "src/main/game.c").read_text()
    assert decompile.main(["func_80001000"], root=project) == 0
    out = capsys.readouterr().out
    assert "void func_80001000(void) {" in out and "func_80003000();" in out
    assert (project / "src/main/game.c").read_text() == before


@needs_tools
@needs_m2c
def test_decompile_write_replaces_only_that_line_and_adds_declarations(project, capsys):
    before = (project / "src/main/game.c").read_text()
    assert decompile.main(["func_80001000", "--write"], root=project) == 0
    err = capsys.readouterr().err
    after = (project / "src/main/game.c").read_text()
    assert line("func_80001000") not in after
    assert line("func_80001100") in after                        # the neighbour is untouched
    assert after.count("extern s32 D_80002000;") == 1            # already in the file: not repeated
    assert "\nvoid func_80003000();\n" in after                  # only inactive, commented text had it
    assert "\nextern s32 D_80004000; /* not $gp" in after        # %hi/%lo access in a -G unit; inactive, commented
                                                                 # and function-local declarations are no reason to skip
    assert "void func_80001000(void) {" in after
    assert after.startswith(before.split(line("func_80001000"))[0])
    assert after.endswith("\n\n" + line("func_80001100") + "\n")
    assert "\r" not in after
    assert "wrote src/main/game.c" in err
    # a second run has nothing to replace
    assert decompile.main(["func_80001000", "--write"], root=project) == 2
    assert "already C" in capsys.readouterr().err


@needs_tools
@needs_m2c
def test_decompile_write_keeps_crlf_line_endings(project):
    c = project / "src/main/game.c"
    before = c.read_bytes().replace(b"\n", b"\r\n")
    c.write_bytes(before)
    assert decompile.main(["func_80001000", "--write"], root=project) == 0
    after = c.read_bytes()
    assert b"\n" not in after.replace(b"\r\n", b"")                # every newline is CRLF, generated lines too
    assert b"void func_80001000(void) {" in after
    head = before.split(line("func_80001000").encode())[0]
    tail = before.split(line("func_80001000").encode())[1]
    assert after.startswith(head) and after.endswith(tail)        # untouched bytes are identical


@needs_tools
@needs_m2c
def test_decompile_refuses_a_call_in_a_comment_or_a_later_non_matching_branch(project, capsys):
    c = project / "src/main/game.c"
    for text, msg in [
        (f'#include "common.h"\n/*\n{line("func_80001000")}\n*/\nvoid func_80001000(void) {{}}\n', "already C"),
        (f'#include "common.h"\n#if VERSION_US\n{line("func_80001000")}\n#elif defined(NON_MATCHING)\n#endif\n',
         "NON_MATCHING"),
    ]:
        c.write_text(text)
        assert decompile.main(["func_80001000", "--write"], root=project) == 2
        assert msg in capsys.readouterr().err
        assert c.read_text() == text


@needs_tools
@needs_m2c
def test_decompile_refuses_without_writing(project, capsys):
    c = project / "src/main/game.c"
    c.write_text(f"#include \"common.h\"\n#ifdef NON_MATCHING\nvoid func_80001000(void) {{}}\n#else\n"
                 f"{line('func_80001000')}\n#endif\n")
    before = c.read_text()
    assert decompile.main(["func_80001000", "--write"], root=project) == 2
    assert "NON_MATCHING" in capsys.readouterr().err
    assert decompile.main(["func_80009999"], root=project) == 2                  # no unit has it
    assert "no unit has" in capsys.readouterr().err
    assert c.read_text() == before


@needs_tools
@needs_m2c
def test_decompile_passes_options_to_m2c(project, capsys):
    assert decompile.main(["func_80001000", "--no-andor", "--comment-style", "none"], root=project) == 0
    assert "void func_80001000" in capsys.readouterr().out


# --- the real game's asm (skips without it) -------------------------------------------------------------------

real = pytest.mark.skipif(
    not (ROOT / "asm/us/logo/nonmatchings/main/func_800110EC.s").is_file()
    or not (ROOT / "objdiff.json").is_file()
    or not (ROOT / "expected/us/logo/src/logo/main.c.o").is_file(),
    reason="needs the split asm and `make expected` (game data is not in the repo)")


@real
@needs_m2c
def test_real_logo_function_decompiles(capsys):
    # any LOGO function still plain INCLUDE_ASM (named ones get converted over time; FUNCTIONAL ones exit 2)
    import re
    names = re.findall(r"^INCLUDE_ASM\(\"[^\"]+\", (\w+)\);", (ROOT / "src/logo/main.c").read_text(), re.M)
    name = next((n for n in names if decompile.main([n]) == 0), None)
    if name is None:
        pytest.skip("no LOGO function is plain INCLUDE_ASM any more")
    assert f" {name}(" in capsys.readouterr().out


@real
@needs_m2c
def test_real_main_context_parses_and_a_switch_comes_out_as_one(capsys):
    parser = pytest.importorskip("m2c_pycparser.c_parser")
    path, _ = m2ctx.build_context(ROOT, ROOT / "src/main/game.c")
    parser.CParser().parse(path.read_text())
    folder = "asm/us/main/nonmatchings/game"
    # splat writes a function's .s only while the C file still has its INCLUDE_ASM, so take the first function
    # that still has a jump table
    tabled = [f for f in sorted((ROOT / folder).glob("func_*.s")) if "\ndlabel jtbl_" in f.read_text()]
    if not tabled:
        pytest.skip("no main asm with a jump table")
    func = tabled[0].stem
    # main migrates rodata into the function files: the jump table is in the function's own .s
    files = decompile.asm_inputs(ROOT, folder, func)
    assert [f.name for f in files] == [f"{func}.s"]
    assert decompile.foreign_jtbls(ROOT, folder, func) == []
    assert "switch (" in decompile.run_m2c(ROOT, func, files, path, [])


def test_real_main_shared_rodata_comes_from_the_standalone_rodata_file():
    folder = "asm/us/main/nonmatchings/game"
    function = ROOT / folder / "Debug_draw_crash_screen.s"
    if not function.is_file():
        pytest.skip("no main asm (splat writes a function's .s only while it is INCLUDE_ASM'd)")
    files = decompile.asm_inputs(ROOT, folder, "Debug_draw_crash_screen")
    assert files == [function, ROOT / "asm/us/main/data/exception_names.rodata.s"]


def test_asm_inputs_do_not_mistake_a_named_function_s_for_rodata(tmp_path):
    """A function with a name (docs/naming.md) has `<Name>.s` in the folder: its `glabel` line says it is a function, not an INCLUDE_RODATA blob."""
    (tmp_path / FOLDER).mkdir(parents=True)
    fdir = tmp_path / FOLDER
    (fdir / "func_A.s").write_text("la $a0, D_300\n")
    (fdir / "Zz_named.s").write_text("glabel Zz_named\n.section .rodata\ndlabel D_300\n.word 1\n")      # migrated rodata inside a named function
    (fdir / "D_300.s").write_text("dlabel D_300\n.word 1\n")
    assert decompile.is_function_s(fdir / "Zz_named.s") and decompile.is_function_s(fdir / "func_A.s")
    assert not decompile.is_function_s(fdir / "D_300.s")
    (tmp_path / "asm/us/main/data").mkdir(parents=True)
    assert [f.name for f in decompile.asm_inputs(tmp_path, FOLDER, "func_A")] == ["func_A.s", "D_300.s"]      # not Zz_named.s


def test_asm_inputs_find_the_blob_of_a_named_data_symbol(tmp_path):
    """A global with a name (docs/naming.md): its `%hi/%lo` operand is found through the symbols file, and the `INCLUDE_RODATA` blob named after it is picked."""
    fdir = tmp_path / FOLDER
    fdir.mkdir(parents=True)
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.main.txt").write_text("Zz_func = 0x80010400; // type:func\nLoading_message = 0x80010800;\nOther_data = 0x80010900;\n")
    (fdir / "Zz_func.s").write_text("glabel Zz_func\n/* 0 80010400 00000000 */  lui $a0, %hi(Loading_message)\n"
                                    "/* 4 80010404 00000000 */  addiu $a0, $a0, %lo(Loading_message)\n/* 8 80010408 00000000 */  jal Zz_func\n")
    (fdir / "Loading_message.s").write_text("dlabel Loading_message\n.asciz \"hi\"\n")
    (fdir / "Other_data.s").write_text("dlabel Other_data\n.word 1\n")                  # not used by the function
    (fdir / "Zz_other.s").write_text("glabel Zz_other\n")                               # a function's file, never a blob
    got = [f.name for f in decompile.asm_inputs(tmp_path, FOLDER, "Zz_func")]
    assert got == ["Zz_func.s", "Loading_message.s"]
    (tmp_path / "config/symbols.us.main.txt").write_text("Zz_func = 0x80010400; // type:func\n")      # not listed as data: no way to know it is one
    assert [f.name for f in decompile.asm_inputs(tmp_path, FOLDER, "Zz_func")] == ["Zz_func.s"]
