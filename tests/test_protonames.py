"""tools/protonames.py: prototype parameter names from the definitions (a made-up tree in tmp_path, not the repository)."""
import io
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import protonames  # noqa: E402

ROW_HEAD = "# Names\n\n| Address | Name | Kind | Source |\n|---|---|---|---|\n"


def make_tree(tmp_path, files, rows=""):
    for rel, text in files.items():
        p = tmp_path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(text) if isinstance(text, bytes) else p.write_text(text)
    (tmp_path / "docs" / "naming").mkdir(parents=True, exist_ok=True)
    (tmp_path / "docs" / "naming" / "main.md").write_text(ROW_HEAD + rows)
    subprocess.run(["git", "init", "-q", str(tmp_path)], check=True)
    return tmp_path


def run(root, *args):
    out = io.StringIO()
    rc = protonames.main(["--root", str(root), *args], out=out)
    return rc, out.getvalue()


def outcomes(root):
    plan = protonames.analyse(root)
    return plan, {(r[0], r[2]): (r[3], r[4]) for r in plan.results}


def written(root, rel, *args):
    rc, out = run(root, "--write", *args)
    return rc, out, (root / rel).read_text()


# ---------------------------------------------------------------------------------------------------- copying

def test_copies_names_from_the_definition_in_place(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0, u8 *arg1);\nvoid Foo(s32 count, u8 *buf) { }\n"})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert text.splitlines()[0] == "void Foo(s32 count, u8 *buf);"


def test_multi_line_prototype_keeps_its_lines(tmp_path):
    src = "void Foo(s32 arg0,\n         u8 *arg1,\n         s16 arg2);\nint x;\nvoid Foo(s32 a, u8 *b, s16 c) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert text.splitlines()[:3] == ["void Foo(s32 a,", "         u8 *b,", "         s16 c);"]
    assert len(text.splitlines()) == len(src.splitlines())


def test_block_scope_prototype_is_covered(tmp_path):
    src = ("void Bar(u8 *h) {\n    void Foo(u8 *arg0, s32 arg1);\n    Foo(h, 1);\n}\n"
           "void Foo(u8 *rec, s32 n) { }\n")
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert "    void Foo(u8 *rec, s32 n);" in text


def test_only_argn_parameters_are_replaced_and_argc_is_not_one(tmp_path):
    src = "void Foo(s16 *box, s32 arg1);\nvoid Foo(s16 *p, s32 n) { }\nvoid Baz(s32 argc);\nvoid Baz(s32 k) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert "void Foo(s16 *box, s32 n);" in text and "void Baz(s32 argc);" in text


def test_comments_and_strings_are_not_prototypes(tmp_path):
    src = '/* void Foo(s32 arg0); */\nconst char *s = "void Foo(s32 arg0);";\nvoid Foo(s32 n) { }\n'
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0 and text == src, out


def test_type_aliases_are_one_type(tmp_path):
    src = "void Foo(sint32 arg0, unsigned int arg1, int arg2);\nvoid Foo(s32 a, u32 b, s32 c) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert "void Foo(sint32 a, unsigned int b, int c);" in text


def test_definition_that_uses_argn_too_leaves_it(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 arg0) { }\n"})
    plan, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "kept"
    assert not plan.edits.get("src/main/a.c")


# ---------------------------------------------------------------------------------------------------- selection (identity)

def test_overlay_definition_is_not_seen_by_another_overlay(tmp_path):
    root = make_tree(tmp_path, {
        "src/ovl/st05/a.c": "void Foo(s32 arg0);\n",
        "src/ovl/st06/a.c": "void Foo(s32 count) { }\n"})
    plan, res = outcomes(root)
    assert res[("src/ovl/st05/a.c", "Foo")][0] == "dropped"


def test_overlay_sees_main_definition(tmp_path):
    root = make_tree(tmp_path, {
        "src/ovl/st05/a.c": "void Foo(s32 arg0);\n",
        "src/main/m.c": "void Foo(s32 count) { }\n"})
    rc, out, text = written(root, "src/ovl/st05/a.c")
    assert "void Foo(s32 count);" in text


def test_overlay_prefers_its_own_definition_over_main(tmp_path):
    root = make_tree(tmp_path, {
        "src/ovl/st05/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 own) { }\n",
        "src/main/m.c": "void Foo(s32 count) { }\n"})
    rc, out, text = written(root, "src/ovl/st05/a.c")
    assert "void Foo(s32 own);" in text


def test_main_does_not_see_an_overlay_definition(tmp_path):
    root = make_tree(tmp_path, {
        "src/main/a.c": "void Foo(s32 arg0);\n",
        "src/ovl/st05/a.c": "void Foo(s32 count) { }\n"})
    plan, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "dropped"


def test_overlay_own_header_resolves_in_its_overlay(tmp_path):
    root = make_tree(tmp_path, {
        "include/ovl/st05_decls.h": "void Foo(s32 arg0);\n",
        "src/ovl/st05/a.c": "void Foo(s32 own) { }\n",
        "src/ovl/st06/a.c": "void Foo(s32 other) { }\n"})
    rc, out, text = written(root, "include/ovl/st05_decls.h")
    assert "void Foo(s32 own);" in text


def test_shared_header_uses_overlays_only_when_they_agree(tmp_path):
    files = {"include/ovl/stgrec.h": "void Foo(s32 arg0);\n",
             "src/ovl/st05/a.c": "void Foo(s32 rec) { }\n",
             "src/ovl/st06/a.c": "void Foo(s32 rec) { }\n"}
    root = make_tree(tmp_path, files)
    _, res = outcomes(root)
    assert res[("include/ovl/stgrec.h", "Foo")] == ("copied", "arg0->rec")
    (root / "src/ovl/st06/a.c").write_text("void Foo(s32 other) { }\n")
    _, res = outcomes(root)
    assert res[("include/ovl/stgrec.h", "Foo")][0] == "refused"


def test_pc_unit_prefix_resolves_in_that_overlay(tmp_path):
    root = make_tree(tmp_path, {
        "src/pc/functest/st09_x.c": "void st09__Foo(u8 *arg0);\n",
        "src/ovl/st09/a.c": "void Foo(u8 *rec) { }\n",
        "src/ovl/st0e/a.c": "void Foo(u8 *other) { }\n",
        "src/main/m.c": "void Foo(u8 *mainname) { }\n"})
    rc, out, text = written(root, "src/pc/functest/st09_x.c")
    assert "void st09__Foo(u8 *rec);" in text


def test_two_arm_pair_takes_the_arm_whose_types_match(tmp_path):
    src = ("void Foo(u8 *arg0, s32 arg1);\n#ifdef NON_MATCHING\nvoid Foo(StgRec *rec, s32 n) { }\n#else\n"
           "void Foo(u8 *h, s32 k) { }\n#endif\n")
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert text.splitlines()[0] == "void Foo(u8 *h, s32 k);", out


def test_two_arms_with_equal_types_and_other_names_are_refused(tmp_path):
    src = "void Foo(u8 *arg0);\n#ifdef NON_MATCHING\nvoid Foo(u8 *rec) { }\n#else\nvoid Foo(u8 *h) { }\n#endif\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    plan, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"
    assert not plan.edits.get("src/main/a.c")


def test_version_pc_definition_counts_only_without_another(tmp_path):
    src = "void Foo(u8 *arg0);\n#ifdef VERSION_PC\nvoid Foo(u8 *pcname) { }\n#else\nvoid Foo(u8 *ps1) { }\n#endif\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")] == ("copied", "arg0->ps1")
    root2 = make_tree(tmp_path / "b", {"src/main/a.c": "void Foo(u8 *arg0);\n#ifdef VERSION_PC\nvoid Foo(u8 *pcname) { }\n#endif\n"})
    _, res = outcomes(root2)
    assert res[("src/main/a.c", "Foo")] == ("copied", "arg0->pcname")


def test_parameter_type_mismatch_is_reported_and_skipped(tmp_path):
    src = "void Foo(s32 arg0);\nvoid Foo(u8 *p) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert "MISMATCH src/main/a.c:1 Foo" in out and text == src


def test_return_type_mismatch_is_reported_and_skipped(tmp_path):
    src = "s32 Foo(s32 arg0);\nvoid Foo(s32 p) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "mismatch"


def test_parameter_count_mismatch_is_reported(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 p, s32 q) { }\n"})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "mismatch"


# ---------------------------------------------------------------------------------------------------- naming rows and drops

def test_naming_row_names_when_there_is_no_definition(tmp_path):
    rows = "| `main 0x80010000` | `Foo` (was `func_80010000`) | func | Behaviour. Parameters `obj` and `count`. |\n"
    root = make_tree(tmp_path, {"src/main/a.c": "INCLUDE_ASM(\"x\", Foo);\nvoid Foo(u8 *arg0, s32 arg1);\n"}, rows)
    rc, out, text = written(root, "src/main/a.c")
    assert "void Foo(u8 *obj, s32 count);" in text, out


def test_naming_row_with_another_count_is_not_used(tmp_path):
    rows = "| `main 0x80010000` | `Foo` | func | Parameter `obj`, local `look`. |\n"
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(u8 *arg0, s32 arg1);\n"}, rows)
    rc, out, text = written(root, "src/main/a.c")
    assert "void Foo(u8 *, s32);" in text


def test_naming_row_of_another_unit_is_not_used(tmp_path):
    rows = "| `st06 0x80100000` | `Foo` | func | Parameter `obj`. |\n"
    root = make_tree(tmp_path, {"src/ovl/st05/a.c": "void Foo(u8 *arg0);\n"}, rows)
    _, res = outcomes(root)
    assert res[("src/ovl/st05/a.c", "Foo")][0] == "dropped"


def test_naming_rows_that_disagree_are_refused(tmp_path):
    rows = "| `main 0x80010000` | `Foo` | func | Parameter `obj`. |\n| `main 0x80010000` | `Foo` | func | Parameter `rec`. |\n"
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(u8 *arg0);\n"}, rows)
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"


def test_drop_forms(tmp_path):
    src = "void Foo(s32 arg0, u8 *arg1, void (*arg2)(s32), u8 arg3[4]);\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert text == "void Foo(s32, u8 *, void (*)(s32), u8[4]);\n"


# ---------------------------------------------------------------------------------------------------- refusals and skips

def test_macro_name_is_refused(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n",
                                "include/m.h": "#define count 3\n"})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"


def test_global_used_later_is_refused_but_unused_global_is_not(tmp_path):
    src = "extern s32 total;\nvoid Foo(s32 arg0);\nvoid Bar(void) { total = 1; }\nvoid Foo(s32 total) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"
    root2 = make_tree(tmp_path / "b", {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 total) { }\n",
                                       "src/main/b.c": "s32 total;\n"})
    _, res = outcomes(root2)
    assert res[("src/main/a.c", "Foo")][0] == "copied"


def test_block_scope_name_used_by_the_enclosing_function_is_refused(tmp_path):
    src = "void Bar(u8 *rec) {\n    void Foo(u8 *arg0);\n    Foo(rec);\n}\nvoid Foo(u8 *rec) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"


def test_duplicate_parameter_name_is_refused(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s16 *box, s32 arg1);\nvoid Foo(s16 *p, s32 box) { }\n"})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"


@pytest.mark.parametrize("src", [
    "#define DECL(n) void n(s32 arg0);\nvoid Foo(s32 count) { }\n",
    "#ifdef VERSION_PC\nvoid Foo(s32 arg0);\n#endif\nvoid Foo(s32 count) { }\n",
    "#ifndef VERSION_PC\nint y;\n#else\nvoid Foo(s32 arg0);\n#endif\nvoid Foo(s32 count) { }\n",
    "#if defined(VERSION_PC) && 1\nint y;\n#else\nvoid Foo(s32 arg0);\n#endif\nvoid Foo(s32 count) { }\n",
    "void Bar(void) {\n    PC_HOOK(x, ({ void Foo(s32 arg0); 0; }));\n}\nvoid Foo(s32 count) { }\n",
])
def test_macro_and_version_pc_text_is_skipped(tmp_path, src):
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert text == src
    assert "SKIPPED" in out or "PC_HOOK" in src


@pytest.mark.parametrize("head", ["#ifndef VERSION_PC", "#if !defined(VERSION_PC)"])
def test_ps1_arm_of_ifndef_version_pc_is_edited(tmp_path, head):
    src = head + "\nvoid Foo(s32 arg0);\n#endif\nvoid Foo(s32 count) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert text.splitlines()[1] == "void Foo(s32 count);"


def test_global_used_only_inside_the_own_definition_is_not_refused(tmp_path):
    src = "extern s32 total;\nvoid Foo(s32 arg0);\nvoid Foo(s32 total) { total = 2; }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "copied"


@pytest.mark.parametrize("later", [
    "void Baz(u8 *total);\n",                                   # a parameter name of a later prototype (prototype scope)
    "void Baz(S *s) { s->total = 1; s[0].total = 2; }\n",         # member names
    "void Baz(s32 total) { total = 1; }\n",                      # another function's own parameter
    "void Baz(void) { s32 total = 1; total++; }\n",              # another function's own local
    "typedef struct { s32 total; u8 *p, total2[2]; } S2;\n",       # a member of a file-scope struct (the functest `rec` case)
    "struct T { u8 *total; u32 f : 3; };\n",                      # a pointer member, a bit field
    "void Baz(void) { struct { s32 total; } t; t.total = 1; }\n",  # a member of a struct in a body
])
def test_names_that_do_not_refer_to_the_global_are_not_uses(tmp_path, later):
    src = "extern s32 total;\nvoid Foo(s32 arg0);\n" + later + "void Foo(s32 total) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "copied"


def test_array_size_in_a_struct_is_a_use(tmp_path):
    src = "extern s32 total;\nvoid Foo(s32 arg0);\nstruct T { u8 buf[total]; };\nvoid Foo(s32 total) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"


def test_deref_assignment_is_a_use_not_a_local(tmp_path):
    src = "extern s32 *total;\nvoid Foo(s32 arg0);\nvoid Baz(void) { *total = 1; }\nvoid Foo(s32 total) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "refused"


def test_static_global_counts_only_in_its_own_file(tmp_path):
    files = {"src/main/a.c": "void Foo(s32 arg0);\nvoid Baz(void) { rec = 0; }\nvoid Foo(s32 rec) { }\n",
             "src/main/b.c": "static s32 rec;\n"}
    _, res = outcomes(make_tree(tmp_path, files))
    assert res[("src/main/a.c", "Foo")][0] == "copied"
    files["src/main/a.c"] = "static s32 rec;\n" + files["src/main/a.c"]
    _, res = outcomes(make_tree(tmp_path / "b", files))
    assert res[("src/main/a.c", "Foo")][0] == "refused"


def test_test_program_global_counts_only_in_its_program(tmp_path):
    files = {"src/main/a.c": "void Foo(s32 arg0);\nvoid Baz(void) { rec = 0; }\nvoid Foo(s32 rec) { }\n",
             "src/pc/cardtest/m.c": "Rec rec[4];\n"}
    _, res = outcomes(make_tree(tmp_path, files))
    assert res[("src/main/a.c", "Foo")][0] == "copied"
    files["src/pc/cardtest/n.c"] = files.pop("src/main/a.c")
    _, res = outcomes(make_tree(tmp_path / "b", files))
    assert res[("src/pc/cardtest/n.c", "Foo")][0] == "refused"


def test_function_typedef_and_pointer_are_not_prototypes(tmp_path):
    src = "typedef s32 Fn(u32 *arg0);\nextern void (*D_80001)(s32 arg0);\nstruct S { void (*fn)(s32 arg0); };\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0 and text == src, out


# ---------------------------------------------------------------------------------------------------- fail closed

def test_unreadable_file_is_a_gap_and_nothing_is_written(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n", "src/main/b.c": b"\xff\xfe"})
    rc, out = run(root, "--write")
    assert rc == 1 and "GAP src/main/b.c" in out
    assert "arg0" in (root / "src/main/a.c").read_text()


def test_unbalanced_braces_are_a_gap(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0) {\n"})
    rc, out = run(root)
    assert rc == 1 and "GAP src/main/a.c" in out


def test_unbalanced_conditional_is_a_gap(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "#ifdef X\nint y;\n"})
    rc, out = run(root)
    assert rc == 1 and "GAP src/main/a.c" in out


def test_conditional_arms_that_each_open_a_body_read_the_first_arm(tmp_path):
    # src/pc/selftest/selftest.c: `#ifdef _WIN32 int main(int argc, ...) { ... #else int main(void) { #endif ... }`
    src = ("void Foo(s32 arg0);\n#ifdef _WIN32\nint main(int argc, char **argv) {\n    if (argc) { return 1; }\n"
           "#else\nvoid Bar(s32 arg0);\nint main(void) {\n#endif\n    return 0;\n}\nvoid Foo(s32 count) { }\n")
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0, out
    assert not any(l.startswith("GAP ") for l in out.splitlines()), out
    assert text.splitlines()[0] == "void Foo(s32 count);"
    assert "void Bar(s32 arg0);" in text                      # the blanked arm is never edited ...
    plan = protonames.analyse(root)
    assert any("conditional arm" in s[2] for s in plan.files["src/main/a.c"].skipped)   # ... and is counted as skipped


def test_conditional_arms_with_different_braces_read_the_first_arm(tmp_path):
    src = ("void Foo(s32 arg0);\n#ifdef X\nint main(void) {\n#else\nvoid Bar(s32 arg0);\n#endif\n    return 0;\n}\n"
           "void Foo(s32 count) { }\n")
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out, text = written(root, "src/main/a.c")
    assert rc == 0 and not any(l.startswith("GAP ") for l in out.splitlines()), out
    assert text.splitlines()[0] == "void Foo(s32 count);"
    assert "void Bar(s32 arg0);" in text
    plan = protonames.analyse(root)
    assert any("conditional arm" in s[2] for s in plan.files["src/main/a.c"].skipped)


def test_conditional_arms_with_equal_braces_are_both_read(tmp_path):
    src = ("#ifdef X\nvoid Foo(s32 arg0);\n#else\nvoid Foo(s32 arg0, s32 arg1);\n#endif\n"
           "void Foo(s32 count) { }\nvoid Foo2(s32 a, s32 b) { }\n")
    root = make_tree(tmp_path, {"src/main/a.c": src})
    _, res = outcomes(root)
    assert res[("src/main/a.c", "Foo")][0] == "mismatch"      # the #else prototype was read (two parameters vs one)


def test_unparsed_declaration_is_a_gap(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "extern void Foo(s32 arg0), Bar(s32 arg1);\n"})
    rc, out = run(root)
    assert rc == 1 and "GAP src/main/a.c:1" in out


def test_missing_naming_rows_are_a_gap(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\n"})
    (root / "docs" / "naming" / "main.md").unlink()
    (root / "docs" / "naming").rmdir()
    rc, out = run(root)
    assert rc == 1 and "GAP docs/naming/" in out


def test_git_failure_is_a_gap(tmp_path):
    (tmp_path / "src").mkdir()
    rc, out = run(tmp_path)
    assert rc == 1 and "GAP git ls-files failed" in out


def test_dry_run_writes_nothing(tmp_path):
    src = "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n"
    root = make_tree(tmp_path, {"src/main/a.c": src})
    rc, out = run(root, "--dry-run")
    assert rc == 0 and (root / "src/main/a.c").read_text() == src
    assert "protonames: src/main/a.c: copied 1" in out and "1 files would change" in out


# ---------------------------------------------------------------------------------------------------- commits

def git(root, *args):
    return subprocess.run(["git", "-C", str(root), "-c", "user.name=t", "-c", "user.email=t@t", *args],
                          capture_output=True, text=True, check=True)


def committed_tree(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n",
                                "src/ovl/st05/a.c": "void Bar(s32 arg0);\nvoid Bar(s32 n) { }\n"})
    git(root, "config", "user.name", "t")
    git(root, "config", "user.email", "t@t")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "base")
    return root


def test_commit_makes_one_commit_per_unit(tmp_path):
    root = committed_tree(tmp_path)
    rc, out = run(root, "--commit")
    assert rc == 0, out
    log = git(root, "log", "--format=%s").stdout.splitlines()
    assert log[0].startswith("[st05] protonames:") and log[1].startswith("[main] protonames:") and len(log) == 3
    assert git(root, "status", "--porcelain").stdout == ""


def test_commit_refuses_uncommitted_changes(tmp_path):
    root = committed_tree(tmp_path)
    (root / "src/main/a.c").write_text("void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n/* local */\n")
    rc, out = run(root, "--commit")
    assert rc == 1 and "uncommitted" in out
    assert len(git(root, "log", "--format=%s").stdout.splitlines()) == 1


def test_failed_commit_restores_the_unit_and_stops(tmp_path):
    root = committed_tree(tmp_path)
    hook = root / ".git" / "hooks" / "pre-commit"
    hook.write_text("#!/bin/sh\nexit 1\n")
    hook.chmod(0o755)
    rc, out = run(root, "--commit")
    assert rc == 1 and "failed" in out
    assert git(root, "status", "--porcelain").stdout == ""
    assert "arg0" in (root / "src/main/a.c").read_text()


def test_unit_filter_limits_the_run(tmp_path):
    root = committed_tree(tmp_path)
    rc, out = run(root, "--write", "--unit", "st05")
    assert rc == 0
    assert "arg0" in (root / "src/main/a.c").read_text() and "arg0" not in (root / "src/ovl/st05/a.c").read_text()


# ---------------------------------------------------------------------------------------------------- m7-protonames1fix1

def test_commit_refuses_an_unrelated_staged_file_and_commits_nothing(tmp_path):
    root = committed_tree(tmp_path)
    (root / "docs" / "other.md").write_text("unrelated\n")
    git(root, "add", "docs/other.md")
    rc, out = run(root, "--commit")
    assert rc == 1 and "refused: the tree has uncommitted changes" in out and "docs/other.md" in out
    assert len(git(root, "log", "--format=%s").stdout.splitlines()) == 1
    assert git(root, "diff", "--cached", "--name-only").stdout.splitlines() == ["docs/other.md"]
    assert "arg0" in (root / "src/main/a.c").read_text() and "arg0" in (root / "src/ovl/st05/a.c").read_text()


def test_commit_refuses_an_untracked_file(tmp_path):
    root = committed_tree(tmp_path)
    (root / "notes.txt").write_text("scratch\n")
    rc, out = run(root, "--commit")
    assert rc == 1 and "notes.txt" in out
    assert len(git(root, "log", "--format=%s").stdout.splitlines()) == 1
    assert "arg0" in (root / "src/main/a.c").read_text()


def test_unit_commit_holds_only_its_own_files(tmp_path):
    root = committed_tree(tmp_path)
    rc, out = run(root, "--commit")
    assert rc == 0, out
    for rev, path in (("HEAD", "src/ovl/st05/a.c"), ("HEAD~1", "src/main/a.c")):
        assert git(root, "show", "--name-only", "--format=", rev).stdout.split() == [path]


def test_missing_tracked_definition_file_is_a_gap_and_nothing_is_written(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\n", "src/main/b.c": "void Foo(s32 count) { }\n"})
    git(root, "add", "-A")
    (root / "src/main/b.c").unlink()
    rc, out = run(root, "--write")
    assert rc == 1 and "GAP src/main/b.c: listed by git ls-files but missing from the working tree" in out
    assert "nothing written" in out and (root / "src/main/a.c").read_text() == "void Foo(s32 arg0);\n"
    plan, res = outcomes(root)
    assert plan.gaps and not any(plan.edits.values())


def test_tracked_path_that_is_not_a_regular_file_is_a_gap(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n"})
    (root / "src/main/c.c").symlink_to("nowhere.c")
    git(root, "add", "-A")
    rc, out = run(root, "--write")
    assert rc == 1 and "GAP src/main/c.c: listed by git ls-files but not a regular file" in out
    assert "arg0" in (root / "src/main/a.c").read_text()
    plan, res = outcomes(root)
    assert plan.gaps and not any(plan.edits.values()) and not plan.results


def test_tracked_file_that_is_not_utf8_is_a_gap_and_no_edit_is_planned(tmp_path):
    root = make_tree(tmp_path, {"src/main/a.c": "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n"})
    (root / "src/main/d.c").write_bytes(b"\xff\xfe not utf-8\n")
    git(root, "add", "-A")
    rc, out = run(root, "--write")
    assert rc == 1 and "GAP src/main/d.c: cannot read as UTF-8 text (UnicodeDecodeError)" in out
    plan, res = outcomes(root)
    assert plan.gaps and not any(plan.edits.values()) and not plan.results
    assert (root / "src/main/a.c").read_text() == "void Foo(s32 arg0);\nvoid Foo(s32 count) { }\n"


def failing_git(monkeypatch, verb):
    real = protonames.run_git

    def fake(root, *args):
        if args[0] == verb:
            return subprocess.CompletedProcess(["git", *args], 128, "", f"fatal: {verb} failed (test)\n")
        return real(root, *args)
    monkeypatch.setattr(protonames, "run_git", fake)


def test_failed_git_status_refuses_and_writes_nothing(tmp_path, monkeypatch):
    root = committed_tree(tmp_path)
    failing_git(monkeypatch, "status")
    rc, out = run(root, "--commit")
    assert rc == 1 and "status failed (test)" in out
    assert "arg0" in (root / "src/main/a.c").read_text() and "arg0" in (root / "src/ovl/st05/a.c").read_text()


def test_failed_git_add_stops_and_restores(tmp_path, monkeypatch):
    root = committed_tree(tmp_path)
    failing_git(monkeypatch, "add")
    rc, out = run(root, "--commit")
    assert rc == 1 and "commit of unit main failed" in out and "add failed (test)" in out
    assert len(git(root, "log", "--format=%s").stdout.splitlines()) == 1
    assert git(root, "status", "--porcelain").stdout == ""


@pytest.mark.parametrize("verb", ["reset", "checkout"])
def test_failed_restore_is_a_gap(tmp_path, monkeypatch, verb):
    root = committed_tree(tmp_path)
    hook = root / ".git" / "hooks" / "pre-commit"
    hook.write_text("#!/bin/sh\nexit 1\n")
    hook.chmod(0o755)
    failing_git(monkeypatch, verb)
    rc, out = run(root, "--commit")
    assert rc == 1 and f"GAP unit main: restoring its files from HEAD failed" in out and f"{verb} failed (test)" in out
    assert "were restored" not in out
