"""tools/pc/functest_names.py: the names pc_functest links by are live functions of the unit they name (m7-renamelint1)."""
import io
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import functest_names  # noqa: E402

CONFIGURE = '''FUNCTEST_DOUBLES = [
    ("src/main/game_a.c", "Main_live", "real"),
    ("src/main/game_a.c", "func_80010020"),
]
FUNCTEST_REAL_ALIAS = {"Main_live": "ft_real_Main_live"}
FUNCTEST_FIXED_WRAPS = ["VSync", "func_80010010"]
FUNCTEST_GEN_WRAPS = ["st05__St05_live",
                      "__real_Main_live", "__real_st05__func_80100040", "func_80010030"]
FUNCTEST_HIT_WRAPS = []
FUNCTEST_FX_WRAPS = []
FUNCTEST_OVL_DOUBLES = [("st05", ["St05_live",
                                  "func_80100040"]), ("shl_0d", ["Shl_live"])]
'''

FILES = {
    "tools/pc/configure_pc.py": CONFIGURE,
    "src/main/game_a.c": ('INCLUDE_ASM("asm/us/main/nonmatchings/game_a", func_80010010);\n'
                          "void Main_live(void) {\n}\n"
                          "#ifdef NON_MATCHING\ns32 func_80010020(a, b)\n    u8 *a;\n    s32 b;\n{\n    return 0;\n}\n#else\n"
                          'INCLUDE_ASM("asm/us/main/nonmatchings/game_a", func_80010020);\n#endif\n'
                          "void func_80010030(void)   /* a comment between the list and the body */ {\n}\n"),
    "src/pc/psyq/libetc.c": "int VSync(int mode) { return mode; }\n",
    "src/ovl/st05/title_intro_raid_scenes.c": "void St05_live(void) {}\nvoid func_80100040(void) {}\n",
    "src/ovl/shl_0d/segmented_beam.c": "void Shl_live(void) {}\n",
    "src/pc/functest/functest.h": "void functest_Main_live(void);\nvoid functest_st05_St05_live(void);\nvoid functest_func_80010030(void);\n",
    "src/pc/functest/Main_live.c": "void functest_Main_live(void) { Main_live(); }\n",
    "src/pc/functest/st05_St05_live.c": "void st05__St05_live(void);\nvoid functest_st05_St05_live(void) { st05__St05_live(); }\n",
    "src/pc/functest/func_80010030.c": "#define WALK_TEST functest_func_80010030\n#include \"walk.inc\"\n",
    "src/pc/functest/walk.inc": "void WALK_TEST(void) {\n}\n",
    "src/pc/functest/fntwins.c": "void functest_fntwins(void) {}\n",
    "config/functest_descriptive.txt": "# registered tests named for no single function\nfntwins  # two twins\n",
    "src/pc/functest/wraps.c": "void st05__func_801000F0(void) {}\nvoid __wrap_st05__func_80100040(void) { __real_st05__func_80100040(); }\n",
    "src/pc/functest/main.c": ('static const struct { const char *n; void (*f)(void); } T[] = {\n'
                               '    {"Main_live", functest_Main_live},\n'
                               '    {"st05_St05_live", functest_st05_St05_live},\n'
                               '    {"func_80010030", functest_func_80010030},\n'
                               '    {"fntwins",\n     functest_fntwins},\n};\n'),
    "config/symbols.us.ovl.st05.txt": "St05_live = 0x80100000; // type:func\n",
}


@pytest.fixture
def tree(tmp_path):
    for rel, text in FILES.items():
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    return tmp_path


def run(root, verbose=False):
    out = io.StringIO()
    rc = functest_names.run(root, verbose, out)
    return rc, out.getvalue()


def edit(root, rel, old, new):
    p = Path(root) / rel
    text = p.read_text()
    assert old in text, (rel, old)
    p.write_text(text.replace(old, new, 1))


def test_a_tree_whose_names_are_all_live_passes(tree):
    """Both arms count (a K&R FUNCTIONAL definition, an INCLUDE_ASM line), so do `__real_` wraps, library names in src/pc, an overlay
    stand-in the tests define and a test body named through a macro."""
    rc, out = run(tree)
    assert rc == 0, out
    assert out.strip() == "functest_names: 0 stale name(s)", out


@pytest.mark.parametrize("old,new,where", [
    ('"St05_live",\n', '"St05_old",\n', "tools/pc/configure_pc.py:11: FUNCTEST_OVL_DOUBLES (st05) `St05_old`"),
    ('"func_80100040"])', '"func_80100041"])', "tools/pc/configure_pc.py:12: FUNCTEST_OVL_DOUBLES (st05) `func_80100041`"),
    ('"Shl_live"', '"St05_live"', "tools/pc/configure_pc.py:12: FUNCTEST_OVL_DOUBLES (shl_0d) `St05_live`"),
    ('"Main_live", "real"', '"Main_old", "real"', "tools/pc/configure_pc.py:2: FUNCTEST_DOUBLES `Main_old`: no C body in src/main/game_a.c"),
    ('"src/main/game_a.c", "func_80010020"', '"src/main/game_b.c", "func_80010020"', "tools/pc/configure_pc.py:3: FUNCTEST_DOUBLES `src/main/game_b.c`: no such file"),
    ('["VSync"', '["VSync_old"', "tools/pc/configure_pc.py:6: FUNCTEST_FIXED_WRAPS `VSync_old`"),
    ('["st05__St05_live"', '["st05__St05_old"', "tools/pc/configure_pc.py:7: FUNCTEST_GEN_WRAPS `st05__St05_old`: no function `St05_old` in src/ovl/st05/"),
    ('"__real_Main_live"', '"__real_Main_old"', "tools/pc/configure_pc.py:8: FUNCTEST_GEN_WRAPS `__real_Main_old`"),
    ('{"Main_live": ', '{"Main_old": ', "tools/pc/configure_pc.py:5: FUNCTEST_REAL_ALIAS `Main_old`"),
])
def test_a_stale_name_in_configure_pc_fails_with_its_line(tree, old, new, where):
    edit(tree, "tools/pc/configure_pc.py", old, new)
    rc, out = run(tree)
    assert rc == 1 and where in out, out
    assert "functest_names: 1 stale name(s)" in out, out


def test_a_commented_out_definition_does_not_count(tree):
    edit(tree, "src/ovl/st05/title_intro_raid_scenes.c", "void St05_live(void) {}\n", "/* void St05_live(void) {} */\n")
    edit(tree, "src/pc/functest/st05_St05_live.c", "void st05__St05_live(void);\n", "")
    rc, out = run(tree)
    assert rc == 1, out
    assert "FUNCTEST_OVL_DOUBLES (st05) `St05_live`" in out and "FUNCTEST_GEN_WRAPS `st05__St05_live`" in out, out
    assert "src/pc/functest/st05_St05_live.c:1: `st05__St05_live`" in out, out


def test_a_stale_overlay_name_in_a_test_source_fails(tree):
    edit(tree, "src/pc/functest/st05_St05_live.c", "{ st05__St05_live(); }", "{ st05__St05_gone(); }")
    rc, out = run(tree)
    assert rc == 1 and "src/pc/functest/st05_St05_live.c:2: `st05__St05_gone`: no function `St05_gone` in src/ovl/st05/" in out, out


def test_a_registered_test_whose_body_is_gone_fails(tree):
    edit(tree, "src/pc/functest/main.c", "functest_Main_live},", "functest_Main_old},")
    rc, out = run(tree)
    assert rc == 1 and "src/pc/functest/main.c:2: registered `Main_live` calls `functest_Main_old`" in out, out


def test_an_address_named_test_of_a_renamed_function_is_a_note_only(tree):
    """functest_select resolves `st05_func_80100000` through the symbol list (St05_live = 0x80100000): listed with --verbose, not failed."""
    edit(tree, "src/pc/functest/main.c", '{"st05_St05_live",', '{"st05_func_80100000",')
    rc, out = run(tree, verbose=True)
    assert rc == 0, out
    assert "note: src/pc/functest/main.c:3: test `st05_func_80100000` keeps the address name of `St05_live`" in out, out


def test_main_exits_2_without_the_root(tmp_path):
    assert functest_names.main(["--root", str(tmp_path / "missing")]) == 2


# m7-lintharden1 (renamelint1 review #2-#4)

@pytest.mark.parametrize("old,new,where", [
    ('"func_80010020"),', '"func_80010010"),', "tools/pc/configure_pc.py:3: FUNCTEST_DOUBLES `func_80010010`: no C body in src/main/game_a.c (only an INCLUDE_ASM"),
    ('"func_80100040"])', '"func_80100050"])', "FUNCTEST_OVL_DOUBLES (st05) `func_80100050`: no C body of `func_80100050` in src/ovl/st05/ (only an INCLUDE_ASM line)"),
    ('{"Main_live": ', '{"func_80010010": ', "tools/pc/configure_pc.py:5: FUNCTEST_REAL_ALIAS `func_80010010`: no such C body"),
])
def test_a_double_or_alias_input_needs_a_c_body_not_include_asm(tree, old, new, where):
    """An INCLUDE_ASM name is fine in a wrap list (FUNCTEST_FIXED_WRAPS `func_80010010` above) but not as a double or alias input."""
    edit(tree, "src/ovl/st05/title_intro_raid_scenes.c", "void func_80100040(void) {}\n",
         'void func_80100040(void) {}\nINCLUDE_ASM("asm/us/st05/nonmatchings/title_intro_raid_scenes", func_80100050);\n')
    edit(tree, "tools/pc/configure_pc.py", old, new)
    rc, out = run(tree)
    assert rc == 1 and where in out, out
    assert "functest_names: 1 stale name(s)" in out, out


def test_a_stale_label_with_a_valid_callback_fails(tree):
    """The label names no live function though its callback is defined: the selector by the new name would miss it."""
    edit(tree, "src/pc/functest/main.c", '{"st05_St05_live",', '{"st05_Old",')
    rc, out = run(tree)
    assert rc == 1 and "src/pc/functest/main.c:3: test `st05_Old` names no live function" in out, out


def test_an_address_alias_whose_new_name_is_not_defined_fails(tree):
    edit(tree, "src/pc/functest/main.c", '{"st05_St05_live",', '{"st05_func_80100000",')
    edit(tree, "src/ovl/st05/title_intro_raid_scenes.c", "void St05_live(void) {}\n", "")
    edit(tree, "tools/pc/configure_pc.py", '"St05_live",\n', '"func_80100040",\n')
    edit(tree, "tools/pc/configure_pc.py", '["st05__St05_live",', '[')
    edit(tree, "src/pc/functest/st05_St05_live.c", "{ st05__St05_live(); }", "{ }")
    edit(tree, "src/pc/functest/st05_St05_live.c", "void st05__St05_live(void);\n", "")
    rc, out = run(tree)
    assert rc == 1 and "test `st05_func_80100000`: its address resolves to `St05_live`, which src/ovl/st05/ does not define" in out, out


def test_a_descriptive_list_entry_must_be_registered_and_not_a_live_name(tree):
    edit(tree, "config/functest_descriptive.txt", "fntwins  # two twins\n", "fntwins  # two twins\ngone\nMain_live\n")
    rc, out = run(tree)
    assert rc == 1, out
    assert "config/functest_descriptive.txt:3: `gone` is not a registered test" in out, out
    assert "config/functest_descriptive.txt:4: `Main_live` is listed as descriptive but names a live function" in out, out


def test_an_unlisted_descriptive_test_fails(tree):
    edit(tree, "config/functest_descriptive.txt", "fntwins  # two twins\n", "")
    rc, out = run(tree)
    assert rc == 1 and "src/pc/functest/main.c:5: test `fntwins` names no live function" in out, out


def test_a_callback_declared_and_called_but_never_defined_fails(tree):
    """A prototype in functest.h and a call from another test is no body: the link would fail."""
    edit(tree, "src/pc/functest/functest.h", "void functest_Main_live(void);\n", "void functest_Main_live(void);\nvoid functest_ghost(void);\n")
    edit(tree, "src/pc/functest/Main_live.c", "{ Main_live(); }", "{ Main_live(); functest_ghost(); }")
    edit(tree, "src/pc/functest/main.c", "functest_Main_live},", "functest_ghost},")
    rc, out = run(tree)
    assert rc == 1 and "src/pc/functest/main.c:2: registered `Main_live` calls `functest_ghost`, which no C file" in out, out


def test_a_multi_line_registry_row_naming_a_missing_callback_fails_at_its_line(tree):
    edit(tree, "src/pc/functest/main.c", "     functest_fntwins},", "     functest_fntwins_gone},")
    rc, out = run(tree)
    assert rc == 1 and "src/pc/functest/main.c:6: registered `fntwins` calls `functest_fntwins_gone`" in out, out


def test_a_template_name_bound_in_another_unit_does_not_define_this_one(tree):
    """`#define WALK_TEST functest_X` binds the template body only in the unit that includes it."""
    edit(tree, "src/pc/functest/func_80010030.c", '#include "walk.inc"\n', "")
    rc, out = run(tree)
    assert rc == 1 and "registered `func_80010030` calls `functest_func_80010030`, which no C file" in out, out


def test_a_dual_entry_alias_is_a_function_of_its_file_with_a_c_body(tree):
    """[M42]: PS1_ENTRY_ALIAS(alias, ...) replaces the alias's INCLUDE_ASM and stub; the PC build defines it (include/entryalias.h), so
    a test that links it by name, and a double of it, stay live. A commented-out line does not count."""
    edit(tree, "src/ovl/st05/title_intro_raid_scenes.c", "void func_80100040(void) {}\n",
         "void func_80100040(void);\nPS1_ENTRY_ALIAS(func_80100040, St05_live, 8, 12, STOP);\n")
    assert run(tree) == (0, "functest_names: 0 stale name(s)\n")
    edit(tree, "src/ovl/st05/title_intro_raid_scenes.c", "PS1_ENTRY_ALIAS(func_80100040, St05_live, 8, 12, STOP);",
         "/* PS1_ENTRY_ALIAS(func_80100040, St05_live, 8, 12, STOP); */")
    rc, out = run(tree)
    assert rc == 1 and "func_80100040" in out, out
