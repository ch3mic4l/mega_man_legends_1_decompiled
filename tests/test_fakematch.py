"""tools/fakematch.py: the FAKEMATCH marker (user ruling 2026-11-16)."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fakematch  # noqa: E402

TOOL = ROOT / "tools" / "fakematch.py"
MARK = "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"
EDITED_MARK = MARK.replace("(D7)", "(D7, edited body)")


def test_a_marker_names_the_definition_below_it():
    text = "s32 x;\n" + MARK + "void f(StgRec *a)\n{\n}\nvoid g(void) {}\n"
    assert fakematch.markers(text) == [(2, "f", ["D7"], "a pointer held across a call (refused 2026-11-02)")]
    assert fakematch.marked(text) == {"f": ["D7"]}


def test_several_classes_and_their_rules():
    text = "/* FAKEMATCH(D7, reload-block): two devices (refused 2026-11-03) */\nvoid f(void) {}\n"
    assert fakematch.marked(text) == {"f": ["D7", "reload-block"]}
    assert fakematch.accepted_rules(["D7", "reload-block"]) == {"D7", "D1"}
    assert fakematch.accepted_rules(["D14", "D16"]) == set()


def test_edited_body_is_a_modifier_and_needs_an_allowed_class():
    body = "void f(void) {}\n"
    text = EDITED_MARK + body
    assert fakematch.edited_marker(text, "f")
    assert fakematch.marked(text) == {"f": ["D7"]}
    assert not fakematch.marker_problems(text)
    for args in ("edited body", "D14, edited body", "D7, edited body, edited body"):
        text = f"/* FAKEMATCH({args}): device */\n" + body
        assert fakematch.marker_problems(text)
        assert not fakematch.edited_marker(text, "f")


def test_a_marker_above_a_prototype_or_nothing_names_no_function():
    assert fakematch.markers(MARK + "void f(void);\nvoid g(void) {}\n")[0][1] is None
    assert fakematch.markers(MARK + "#ifdef NON_MATCHING\nvoid g(void) {}\n#endif\n")[0][1] is None


@pytest.mark.parametrize("cls", sorted(fakematch.EXCLUDED))
def test_an_excluded_class_is_a_problem(cls):
    probs = fakematch.marker_problems(f"/* FAKEMATCH({cls}): x (refused 2026-11-04) */\nvoid f(void) {{}}\n")
    assert len(probs) == 1 and "excluded" in probs[0][1]


def test_unknown_class_missing_text_and_loose_comments_are_problems():
    assert "unknown" in fakematch.marker_problems("/* FAKEMATCH(style): x */\nvoid f(void) {}\n")[0][1]
    assert "no text" in fakematch.marker_problems("/* FAKEMATCH(D7): */\nvoid f(void) {}\n")[0][1]
    assert "not directly above" in fakematch.marker_problems(MARK + "s32 x;\n")[0][1]
    assert "marker form" in fakematch.marker_problems("void f(void) { /* FAKEMATCH D7 */ }\n")[0][1]
    assert fakematch.marker_problems(MARK + "void f(void) {}\n") == []


def test_registry_rows_by_unit():
    names = fakematch.registry_names('} tests[] = {\n    {"st05_func_A", functest_st05_func_A},\n    {"main_B", t},\n    {"C", t},\n')
    assert names == {"st05_func_A", "main_B", "C"}
    assert fakematch.has_row(names, "src/ovl/st05/text.c", "func_A")
    assert not fakematch.has_row(names, "src/ovl/st06/text.c", "func_A")
    assert fakematch.has_row(names, "src/main/game.c", "B") and fakematch.has_row(names, "src/logo/logo.c", "C")


def git(cwd, *args):
    subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True)


def test_check_range_needs_a_fakematch_function_to_keep_its_functest(tmp_path):
    (tmp_path / "src/ovl/st05").mkdir(parents=True)
    (tmp_path / "src/pc/functest").mkdir(parents=True)
    reg = tmp_path / "src/pc/functest/main.c"
    src = tmp_path / "src/ovl/st05/text.c"
    reg.write_text('} tests[] = {\n    {"st05_func_A", functest_st05_func_A},\n    {"st05_func_B", functest_st05_func_B},\n')
    src.write_text('#ifdef NON_MATCHING\nvoid func_A(void) {}\n#else\nINCLUDE_ASM("x", func_A);\n#endif\nvoid func_B(void) {}\n')
    git(tmp_path, "init", "-q")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "base", "--allow-empty")
    git(tmp_path, "add", ".")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "base")
    src.write_text(MARK + "void func_A(void) {}\nvoid func_B(void) {}\n")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "promote")
    run = lambda: subprocess.run([sys.executable, str(TOOL), "--check", "--range", "HEAD~1", "src"], cwd=tmp_path,
                                 capture_output=True, text=True)
    r = run()
    assert r.returncode == 0, r.stdout + r.stderr
    reg.write_text('} tests[] = {\n    {"st05_func_B", functest_st05_func_B},\n')     # the promotion drops func_A's row
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "drop", "--amend")
    r = run()
    assert r.returncode == 1 and "func_A: FAKEMATCH function lost its functest" in r.stdout


def _repo(tmp_path, reg_rows, src_text):
    (tmp_path / "src/ovl/st05").mkdir(parents=True)
    (tmp_path / "src/pc/functest").mkdir(parents=True)
    reg = tmp_path / "src/pc/functest/main.c"
    src = tmp_path / "src/ovl/st05/text.c"
    reg.write_text("} tests[] = {\n" + "".join(f'    {{"{r}", functest_{r}}},\n' for r in reg_rows))
    src.write_text(src_text)
    git(tmp_path, "init", "-q")
    git(tmp_path, "add", ".")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "base")
    return reg, src


def _check(tmp_path, *extra):
    return subprocess.run([sys.executable, str(TOOL), "--check", *extra, "src"], cwd=tmp_path, capture_output=True, text=True)


def test_check_range_flags_a_later_registry_only_removal(tmp_path):
    reg, _ = _repo(tmp_path, ["st05_func_A", "st05_func_B"], MARK + "void func_A(void) {}\nvoid func_B(void) {}\n")
    reg.write_text('} tests[] = {\n    {"st05_func_B", functest_st05_func_B},\n')   # only the registry changes
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "drop")
    r = _check(tmp_path, "--range", "HEAD~1")
    assert r.returncode == 1 and "func_A: FAKEMATCH function lost its functest" in r.stdout, r.stdout + r.stderr


def test_check_range_flags_a_promotion_with_no_registered_test(tmp_path):
    _, src = _repo(tmp_path, ["st05_func_B"],
                   '#ifdef NON_MATCHING\nvoid func_A(void) {}\n#else\nINCLUDE_ASM("x", func_A);\n#endif\nvoid func_B(void) {}\n')
    src.write_text(MARK + "void func_A(void) {}\nvoid func_B(void) {}\n")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "promote")
    r = _check(tmp_path, "--range", "HEAD~1")
    assert r.returncode == 1 and "func_A: FAKEMATCH function has no functest registry row" in r.stdout, r.stdout + r.stderr


def test_check_without_range_reads_the_registry(tmp_path):
    reg, _ = _repo(tmp_path, ["st05_func_A"], MARK + "void func_A(void) {}\n")
    assert _check(tmp_path).returncode == 0
    reg.write_text("} tests[] = {\n")
    r = _check(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH function has no functest registry row" in r.stdout, r.stdout + r.stderr


def test_the_tree_markers_are_valid():
    r = subprocess.run([sys.executable, str(TOOL), "--check"], cwd=ROOT, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout


# The UB-class forms under a marker (m7-fakematchlint1): devicelint's own D14/D16 walk, reads included.
REC = ("typedef struct StgRec {\n    u8 unk0[0x40];\n    s32 f40;\n    s16 f44;\n    s16 f46;\n    s32 f48;\n    u8 f4C;\n    u8 f4D;\n    u16 f4E;\n"
       "} StgRec;\n")


def _ub_repo(tmp_path, body):
    return _repo(tmp_path, ["st05_func_8010F9F4"], REC + MARK + "void func_8010F9F4(StgRec *rec) {\n" + body + "}\n")


def test_check_flags_a_cast_word_read_over_two_s16_fields(tmp_path):
    # the fakematch3 P1 shape: st00 func_8010F9F4's speed test reads f44/f46 as one word
    _ub_repo(tmp_path, "    if (*(s32 *)((u8 *)rec + 0x44) != 0 || rec->f48 != 0) {\n        rec->f40 = 1;\n    }\n")
    r = _check(tmp_path)
    assert r.returncode == 1, r.stdout + r.stderr
    assert "func_8010F9F4: FAKEMATCH function holds an excluded UB-class form (cast-read" in r.stdout
    assert "`f44`, `f46`" in r.stdout and f"text.c:{REC.count(chr(10)) + 3}:" in r.stdout
    assert _check(tmp_path, "--range", "HEAD").returncode == 1


def test_check_flags_a_cast_member_store_and_read(tmp_path):
    _ub_repo(tmp_path, "    *(u16 *)&rec->f4C = 0;\n    rec->f40 = *(s32 *)&rec->f44;\n")
    r = _check(tmp_path)
    assert r.returncode == 1 and "(D16:" in r.stdout and "(cast-read:" in r.stdout, r.stdout + r.stderr


def test_check_passes_a_clean_marked_function(tmp_path):
    # field reads, a whole-field word read, a cast of a value (not of an address) and a cast over a wide enough field are clean
    _ub_repo(tmp_path, "    rec->f40 = rec->f44 + *(s32 *)&rec->f48 + (s32)rec->f46;\n    rec->f4E = *(u16 *)&rec->f4E;\n")
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


def test_check_without_range_flags_a_registry_only_removal(tmp_path):
    reg, _ = _repo(tmp_path, ["st05_func_A", "st05_func_B"], MARK + "void func_A(void) {}\nvoid func_B(void) {}\n")
    assert _check(tmp_path).returncode == 0
    reg.write_text('} tests[] = {\n    {"st05_func_B", functest_st05_func_B},\n')   # only the registry changes
    r = _check(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH function has no functest registry row" in r.stdout, r.stdout + r.stderr
    assert "func_B" not in r.stdout


def test_check_without_range_flags_a_promotion_with_no_registered_test(tmp_path):
    _, src = _repo(tmp_path, ["st05_func_B"],
                   '#ifdef NON_MATCHING\nvoid func_A(void) {}\n#else\nINCLUDE_ASM("x", func_A);\n#endif\nvoid func_B(void) {}\n')
    assert _check(tmp_path).returncode == 0
    src.write_text(MARK + "void func_A(void) {}\nvoid func_B(void) {}\n")
    r = _check(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH function has no functest registry row" in r.stdout, r.stdout + r.stderr


def test_check_flags_a_d14_word_read_at_0x15c(tmp_path):
    _repo(tmp_path, ["st05_func_A"], MARK + "void func_A(StgRec *rec) {\n    rec->f40 = *(u32 *)((u8 *)rec + 0x15C);\n}\n")
    r = _check(tmp_path)
    assert r.returncode == 1 and "(D14:" in r.stdout and "a cast word read over the u16 pair" in r.stdout, r.stdout + r.stderr


def test_check_range_reads_the_layouts_of_the_head_revision(tmp_path):
    # fakematchlint1 r1 review P2: the record lives in a header; range mode must judge an old --head by that revision's header,
    # whatever the working tree's header says now.
    (tmp_path / "include").mkdir()
    hdr = tmp_path / "include/rec.h"
    narrow = "typedef struct StgRec {\n    s32 f40;\n    s16 f44;\n    s16 f46;\n    s32 f48;\n} StgRec;\n"
    wide = "typedef struct StgRec {\n    s32 f40;\n    s32 f44;\n    s32 f48;\n} StgRec;\n"
    hdr.write_text(narrow)
    body = lambda b: '#include "rec.h"\n' + MARK + "void func_8010F9F4(StgRec *rec) {\n" + b + "}\n"
    _, src = _repo(tmp_path, ["st05_func_8010F9F4"], body("    rec->f40 = *(s32 *)&rec->f44;\n"))   # a narrow-field cast read
    bad = subprocess.run(["git", "rev-parse", "HEAD"], cwd=tmp_path, capture_output=True, text=True).stdout.strip()
    hdr.write_text(wide)                                             # the working tree widens f44: the cast would look whole-field
    r = _check(tmp_path, "--range", bad, "--head", bad)
    assert r.returncode == 1 and "(cast-read:" in r.stdout, r.stdout + r.stderr
    # a historical whole-field read (s32 f44 at that revision), judged against a working tree that narrows f44 again
    src.write_text(body("    rec->f40 = *(s32 *)&rec->f44;\n"))
    git(tmp_path, "add", ".")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "widen")
    good = subprocess.run(["git", "rev-parse", "HEAD"], cwd=tmp_path, capture_output=True, text=True).stdout.strip()
    hdr.write_text(narrow)
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "narrow again")
    r = _check(tmp_path, "--range", bad, "--head", good)
    assert r.returncode == 0, r.stdout + r.stderr
    assert _check(tmp_path, "--range", bad, "--head", bad).returncode == 1   # still flagged at the old narrow revision
    assert _check(tmp_path).returncode == 1                                   # hygiene mode: the working tree's narrow header


# The body check (m7-retrolint1, retro 2026-11-17 proposal 1): the promoted body is the FUNCTIONAL body it replaced.
FIX = ROOT / "tests" / "fixtures" / "fakematch"
WRAP = '#ifdef NON_MATCHING\n/* FUNCTIONAL: a held pointer. */\n{body}#else\nINCLUDE_ASM("x", {name});\n#endif\n'
FUNC_A = "void func_A(StgRec *rec) {\n    u8 sel = rec->f4C;\n    s32 var_s0, n;\n    var_s0 = sel + 1;\n    rec->f4D = var_s0;\n}\n"


def _commit(tmp_path, msg):
    git(tmp_path, "add", ".")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", msg)


def _promote(tmp_path, before, after, unit="st05", name="func_A", path=None):
    """A repo whose file holds `before` (committed), then `after` (committed): the result of --check --range HEAD~1."""
    (tmp_path / "src/pc/functest").mkdir(parents=True, exist_ok=True)
    (tmp_path / "src/pc/functest/main.c").write_text(f'}} tests[] = {{\n    {{"{unit}_{name}", t}},\n')
    src = tmp_path / (path or f"src/ovl/{unit}/text.c")
    src.parent.mkdir(parents=True, exist_ok=True)
    src.write_text(before)
    if not (tmp_path / ".git").exists():
        git(tmp_path, "init", "-q")
    _commit(tmp_path, "functional")
    src.write_text(after)
    _commit(tmp_path, "promote")
    return _check(tmp_path, "--range", "HEAD~1")


def test_body_check_passes_a_promotion_that_only_drops_the_wrapper_and_rewords_comments(tmp_path):
    after = MARK + FUNC_A.replace("u8 sel", "u8 sel /* the selector */")
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), after)
    assert r.returncode == 0, r.stdout + r.stderr


def test_body_check_flags_a_changed_declaration_type(tmp_path):
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("u8 sel", "s32 sel"))
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs" in r.stdout and "u8 sel" in r.stdout, r.stdout


def test_body_check_accepts_an_edit_declared_at_promotion_and_checks_later_changes(tmp_path):
    body = FUNC_A.replace("u8 sel", "s32 sel")
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), EDITED_MARK + body)
    assert r.returncode == 0, r.stdout + r.stderr
    src = tmp_path / "src/ovl/st05/text.c"
    src.write_text(EDITED_MARK + body.replace("sel + 1", "sel + 2"))
    _commit(tmp_path, "change promoted body")
    r = _range(tmp_path)
    assert r.returncode == 1 and "differs from the body promoted" in r.stdout


def _overlay_cpp_config(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/units.us.yaml").write_text("overlays: {compiler: overlays}\n")
    (tmp_path / "config/compilers.yaml").write_text(
        "default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
        "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n"
    )


@pytest.mark.parametrize("replacement, header_edit, status, diagnostic", [
    ("PS1_P_LOW(int, x)", False, 0, "PS1_P -> PS1_P_LOW (identical PS1 preprocessed tokens)"),
    ("PS1_P_OTHER(int, x)", False, 1, "differs from the body promoted"),
    ("PS1_P_LOW(int, x + 1)", False, 1, "differs from the body promoted"),
    ("PS1_P(int, /* comment */ x)", False, 0, None),
    ("same_expression(int, x)", False, 1, "differs from the body promoted"),
    ("PS1_P_LOW(int, x)", True, 1, "differs from the body promoted"),
])
def test_post_promotion_pc_macro_swap(tmp_path, replacement, header_edit, status, diagnostic):
    original = "PS1_P(int, x)"
    body = f"int *func_A(int x) {{ return {original}; }}\n"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "pointer.h"\n'
    # An overlay override selects the header's PS1 definitions. The default flags alone cannot prove a swap.
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/pointer.h"
    header.write_text(
        "#ifdef VERSION_PC\n"
        "#define PS1_P(T, x) pc_ptr(x)\n"
        "#define PS1_P_LOW(T, x) pc_ptr_low(x)\n"
        "#define PS1_P_OTHER(T, x) pc_ptr_other(x)\n"
        "#elif defined(VERSION_US)\n"
        "#define PS1_P(T, x) ((T *)(x))\n"
        "#define PS1_P_LOW(T, x) ((T *)(x))\n"
        "#define PS1_P_OTHER(T, x) ((T *)((x) + 4))\n"
        "#endif\n"
        "#define same_expression(T, x) ((T *)(x))\n"
    )
    r = _promote(tmp_path, include + WRAP.format(body=body, name="func_A"), include + EDITED_MARK + body)
    assert r.returncode == 0
    if header_edit:
        header.write_text(header.read_text().replace("#define PS1_P(T, x) ((T *)(x))",
                                                     "#define PS1_P(T, x) ((T *)((x) + 1))"))
        _commit(tmp_path, "edit header only")
    src.write_text(include + EDITED_MARK + body.replace(original, replacement))
    _commit(tmp_path, "edit promoted definition")
    r = _range(tmp_path)
    assert r.returncode == status, r.stdout + r.stderr
    if diagnostic:
        assert diagnostic in r.stdout
    else:
        assert "PC macro swap" not in r.stdout


@pytest.mark.parametrize("old_decl, new_decl, old_use, new_use, old_prefix, new_prefix, status", [
    ("s8 pad386[0x1]", "s8 f386", "pad386[0]", "f386", "", "", 0),
    ("s8 pad386[1]", "s8 pad386[1]", "pad386[0]", "f386", "", "", 1),
    ("s8 pad386[1]", "s8 f386", "pad386[0]", "f386 + 1", "", "", 1),
    ("s8 pad386", "s8 f386[1]", "pad386", "f386[0]", "", "", 1),
    ("s8 pad386[1]", "s16 f386", "pad386[0]", "f386", "", "", 1),
    ("s8 pad386[1]", "s8 f386", "pad386[0]", "f386", "s8 lead; ", "s32 lead; ", 1),
    ("s8 pad386[2]", "s8 f386", "pad386[0]", "f386", "", "", 1),
    ("s8 pad386", "s8 f386", "pad386", "f386", "", "", 0),
    ("s8 pad386", "s16 countdown", "pad386", "countdown", "", "", 1),
    ("s8 pad386[1]", "s8 f386", "pad386[1]", "f386", "", "", 1),
])
def test_post_promotion_shared_member_rename(tmp_path, old_decl, new_decl, old_use, new_use,
                                             old_prefix, new_prefix, status):
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "rec.h"\n'
    declaration = "typedef signed char s8;\ntypedef short s16;\ntypedef int s32;\n"
    declaration += "#define FIELDS \\\n    {prefix}{field};\ntypedef struct Rec {{ FIELDS }} Rec;\n"
    body = "int func_A(Rec *actor) { return actor->%s; }\n"
    header.write_text(declaration.format(prefix=(old_prefix + "\\\n    " if old_prefix else ""), field=old_decl))
    before = body % old_use
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text(declaration.format(prefix=(new_prefix + "\\\n    " if new_prefix else ""), field=new_decl))
    src.write_text(include + MARK + body % new_use)
    _commit(tmp_path, "follow shared member rename")
    r = _range(tmp_path)
    assert r.returncode == status, r.stdout + r.stderr
    if status:
        assert "differs from the body promoted" in r.stdout
        assert "shared-header rename at" not in r.stdout
    else:
        assert f"{old_use} -> f386 (include/rec.h)" in r.stdout


# The rename-only proof (user rulings 8/9, 2026-11-19; m7-renamefm1fix6): the header diff gives the map M (identifier pairs only);
# the old whole preprocessed unit with M applied to every token must be the new one, M's new names fresh in the old unit and its
# old names gone from the new one, every renamed name a member, tag or typedef name.
# One header line per record (`Name { members }`, `|` between records; a line before a newline is copied as is). PROOF subjects
# carry no [sym], so a pass must come from the shared-header proof; SYM cases keep the naming-pass rule as it was before renamefm1.
WRAP_REC = "typedef struct Wrap { int sub; } Wrap;\n"
PROOF, SYM = "Name the fields", "[sym] Name the fields"


@pytest.mark.parametrize("case, old_h, new_h, old_use, new_use, subject, status", [
    ("proof_leaf_rename", "Rec { int f10; }", "Rec { int count; }", "actor->f10", "actor->count", PROOF, 0),
    ("proof_pad_index_to_field", "Rec { char pad386[1]; }", "Rec { char f386; }", "actor->pad386[0]", "actor->f386",
     PROOF, 0),
    ("proof_indexed_leaf_rename", "Sub { int f10; }|Rec { Sub sub[4]; }", "Sub { int count; }|Rec { Sub sub[4]; }",
     "actor->sub[i].f10", "actor->sub[i].count", PROOF, 0),
    ("proof_two_renames_one_access", "Sub { int f10; }|Rec { Sub *f0; }", "Sub { int count; }|Rec { Sub *sub; }",
     "actor->f0[i].f10", "actor->sub[i].count", PROOF, 0),
    ("proof_two_renames_by_value", "Sub { int f10; }|Rec { Sub f0; }", "Sub { int count; }|Rec { Sub sub; }",
     "actor->f0.f10", "actor->sub.count", PROOF, 0),
    ("proof_embedded_by_value_rename", "Sub { int f10; }|Rec { Sub sub; }", "Sub { int count; }|Rec { Sub sub; }",
     "actor->sub.f10", "actor->sub.count", PROOF, 0),
    ("proof_in_anonymous_struct", "Rec { int lead; struct { int f10; short h; }; }",
     "Rec { int lead; struct { int count; short h; }; }", "actor->f10", "actor->count", PROOF, 0),
    ("proof_in_anonymous_union", "Rec { union { int f10; short h; }; int tail; }",
     "Rec { union { int count; short h; }; int tail; }", "actor->f10", "actor->count", PROOF, 0),
    ("proof_through_deref_paren", "Rec { int f10; }", "Rec { int count; }", "(*actor).f10", "(*actor).count", PROOF, 0),
    ("proof_through_call_chain", "Rec { int f10; }", "Rec { int count; }", "get()->f10", "get()->count", PROOF, 0),
    ("sym_default_name_through_index", "Sub { int f10; }|Rec { Sub sub[4]; }", "Sub { int count; }|Rec { Sub sub[4]; }",
     "actor->sub[i].f10", "actor->sub[i].count", SYM, 0),       # renamefm1 review P2
    ("refused_member_inserted", "Rec { int f10; }", "Rec { int lead; int count; }", "actor->f10", "actor->count", PROOF, 1),
    ("refused_member_inserted_before_index", "Sub { int f10; }|Rec { Sub sub[4]; }",
     "Sub { int count; }|Rec { int lead; Sub sub[4]; }", "actor->sub[i].f10", "actor->sub[i].count", PROOF, 1),  # fix P2
    ("refused_member_inserted_sym", "Rec { int f10; }", "Rec { int lead; int count; }", "actor->f10", "actor->count", SYM, 1),
    ("refused_member_inserted_before_index_sym", "Sub { int f10; }|Rec { Sub sub[4]; }",
     "Sub { int count; }|Rec { int lead; Sub sub[4]; }", "actor->sub[i].f10", "actor->sub[i].count", SYM, 1),  # fix6 P3
    ("refused_stride_change", "Sub { int f10; }|Rec { Sub sub[4]; }", "Sub { int count; int tail; }|Rec { Sub sub[4]; }",
     "actor->sub[i].f10", "actor->sub[i].count", PROOF, 1),
    ("refused_width_change", "Rec { int f10; }", "Rec { short count; }", "actor->f10", "actor->count", PROOF, 1),
    ("refused_flattened_name_collision", WRAP_REC + "Sub { int f10; }|Rec { Wrap wrap; Sub sub; }",
     WRAP_REC + "Sub { int count; }|Rec { Wrap wrap; int lead; Sub sub; }", "actor->sub.f10", "actor->sub.count",
     PROOF, 1),                                                  # fix2 P1
    ("refused_two_renames_intermediate_moved", "Sub { int f10; }|Rec { Sub *f0; }",
     "Sub { int count; }|Rec { int lead; Sub *sub; }", "actor->f0[i].f10", "actor->sub[i].count", PROOF, 1),
    ("refused_union_tail_edit", "typedef union U { int word; char bytes[5]; } U;\nSub { char f10; }|Rec { char pad[5]; Sub sub; }",
     "typedef union U { int word; char bytes[5]; } U;\nSub { char count; }|Rec { U pad; Sub sub; }", "actor->sub.f10",
     "actor->sub.count", PROOF, 1),                              # fix3 P1
    ("refused_anonymous_struct_insert", WRAP_REC + "Sub { int f10; }|Rec { Wrap extra; struct { Wrap wrap; Sub sub; }; }",
     WRAP_REC + "Sub { int count; }|Rec { Wrap extra; struct { Wrap wrap; int lead; Sub sub; }; }", "actor->sub.f10",
     "actor->sub.count", PROOF, 1),                              # fix3 P2
    ("refused_union_member_appended", "Rec { union { int f10; short h; }; int tail; }",
     "Rec { union { int count; short h; int more[2]; }; int tail; }", "actor->f10", "actor->count", PROOF, 1),
    ("refused_body_token_change", "Rec { int f10; }", "Rec { int count; }", "actor->f10", "actor->count + 1", PROOF, 1),
    ("refused_inconsistent_map", "Rec { int f10; }|Two { int f10; }", "Rec { int count; }|Two { int total; }",
     "actor->f10", "actor->count", PROOF, 1),                    # f10 became count and total
    ("refused_new_name_declared_in_another_record", "typedef struct Wrap { int count; } Wrap;\nRec { int f10; }",
     "typedef struct Wrap { int count; } Wrap;\nRec { int count; }", "actor->f10", "actor->count", PROOF, 1),  # fresh names
    ("refused_old_name_kept_elsewhere", "typedef struct Wrap { int f10; } Wrap;\nRec { int f10; }",
     "typedef struct Wrap { int f10; } Wrap;\nRec { int count; }", "actor->f10", "actor->count", PROOF, 1),
    ("refused_rename_not_in_header", "Rec { int f10; int count; }", "Rec { int f10; int count; }", "actor->f10",
     "actor->count", PROOF, 1),
])
def test_rename_only_proof_case_table(tmp_path, case, old_h, new_h, old_use, new_use, subject, status):
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "rec.h"\n'

    def declaration(records):
        head, _, rest = records.rpartition("\n")
        lines = [f"typedef struct {r.split(' ', 1)[0]} {r.split(' ', 1)[1]} {r.split(' ', 1)[0]};" for r in rest.split("|")]
        return (head + "\n" if head else "") + "\n".join(lines) + "\nextern Rec *get(void);\n"

    body = "int func_A(Rec *actor, int i) { return %s; }\n"
    header.write_text(declaration(old_h))
    before = body % old_use
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text(declaration(new_h))
    src.write_text(include + MARK + body % new_use)
    _commit(tmp_path, subject)
    r = _range(tmp_path)
    assert r.returncode == status, case + "\n" + r.stdout + r.stderr
    if case.startswith("proof_"):
        assert "shared-header rename at" in r.stdout, r.stdout
    elif case.startswith("refused_"):
        assert "shared-header rename at" not in r.stdout, r.stdout
    if status:
        assert "differs from the body promoted" in r.stdout, r.stdout
        if case != "refused_body_token_change":
            assert "split the rename into its own commit" in r.stdout, r.stdout
        if subject == SYM:      # fix6 P3: the [sym] exception does not cover a shared member
            assert "the [sym] default-name exception does not cover the member, tag or typedef name(s) f10" in r.stdout, r.stdout



def _rename_probe(tmp_path, old_h, new_h, old_body, new_body, head="", subject=PROOF):
    """A promoted func_A (`head` + body below include/rec.h), then one commit with the header and the body changed: --check --range HEAD~1."""
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "rec.h"\n' + head
    header.write_text(old_h)
    r = _promote(tmp_path, include + WRAP.format(body=old_body, name="func_A"), include + MARK + old_body)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text(new_h)
    src.write_text(include + MARK + new_body)
    _commit(tmp_path, subject)
    return _range(tmp_path)


SHARED = "typedef struct Shared { int %s; } Shared;\n"
LOCAL = "int func_A(Shared *s) {\n    struct { int left; int right; } local = {1, 2};\n    return local.%s;\n}\n"
SELECT = "#define SELECT_A 1\ntypedef struct Shared {\n#if defined(%s)\n    int lead;\n#endif\n    int %s;\n} Shared;\n"
VERSION = "typedef struct Shared {\n#ifdef %s\n    int lead;\n#endif\n    int %s;\n} Shared;\n"
USE = "int func_A(Shared *s) { return s->%s; }\n"
PICK = "#ifdef VERSION_PC\n#define SELECT(x) (x)\n#else\n#define SELECT(x) 0\n#endif\n" + SHARED
PICK_USE = "int func_A(Shared *s) { return s->%s + SELECT(%s); }\n"
CALLBACK = "typedef int Callback(int {0}, int n);\nextern int {0}(int);\n"


# m7-renamefm1fix5 r1 review, its three probes as written there, then the variants this design adds. Each refusal names its reason.
@pytest.mark.parametrize("case, old_h, new_h, old_body, new_body, reason", [
    # P1: an unrelated header rename (Shared.left -> right) does not authorize a switch between two existing members of a local.
    ("fix5_p1_member_switch", SHARED % "left", SHARED % "right", LOCAL % "left", LOCAL % "right",
     "left -> right: right is already a name in the old unit"),
    # P1, its second probe: a tag rename (struct left -> struct right) does not authorize renaming an ordinary local variable.
    ("fix5_p1_tag_rename_local", "struct left { int v; };\n", "struct right { int v; };\n",
     "int func_A(int x) {\n    int left = x;\n    return left;\n}\n", "int func_A(int x) {\n    int right = x;\n    return right;\n}\n",
     "`left` -> `right` in include/rec.h: a tag name, not a struct or union member declarator"),
    # P2: a conditional switch (SELECT_A -> SELECT_B, SELECT_A still defined) with a real member rename: `int lead;` drops out.
    ("fix5_p2_conditional_switch", SELECT % ("SELECT_A", "left"), SELECT % ("SELECT_B", "right"), USE % "left", USE % "right",
     "`SELECT_A` -> `SELECT_B` in include/rec.h: a #if directive"),
    # P2 variant: a consistent macro-name map whose old name is defined outside the headers (cpp's -DVERSION_US): the
    # substitution is consistent, but the preprocessed units differ (`int lead;` drops out), so step 4 refuses.
    ("conditional_switch_command_line", VERSION % ("VERSION_US", "left"), VERSION % ("VERSION_JP", "right"), USE % "left",
     USE % "right", "`VERSION_US` -> `VERSION_JP` in include/rec.h: a #ifdef directive"),
    # P3: one name in two independent records: renamed in one and kept in the other is a partial rename; renamed to two
    # names, an inconsistent map. Both are refusals by design (rename the name everywhere, or split the commits).
    ("fix5_p3_independent_record_kept", SHARED % "f10" + "typedef struct Wrap { int f10; } Wrap;\n",
     SHARED % "count" + "typedef struct Wrap { int f10; } Wrap;\n", USE % "f10", USE % "count",
     "f10 -> count, but f10 is kept in a header (a partial rename)"),
    ("fix5_p3_independent_record_renamed", SHARED % "f10" + "typedef struct Wrap { int f10; } Wrap;\n",
     SHARED % "count" + "typedef struct Wrap { int total; } Wrap;\n", USE % "f10", USE % "count",
     "f10 -> total and f10 -> count (an inconsistent rename)"),
    # A name renamed in the header but still used unrenamed in the unit (a local of the old name): no bijection.
    ("old_name_left_in_unit", SHARED % "f10", SHARED % "count", "int func_A(Shared *s) {\n    int f10 = 1;\n    return s->f10 + f10;\n}\n",
     "int func_A(Shared *s) {\n    int f10 = 1;\n    return s->count + f10;\n}\n", "f10 -> count: f10 is still a name in the new unit"),
    # fix6 P1: a header rename (Rec.left -> right) does not cover a body edit inside an argument PS1 erases (SELECT(x) is 0 on
    # PS1, (x) on PC): the units match on PS1, but the body is not the header map applied. The second probe used to crash
    # (KeyError) on a changed name the map does not hold.
    ("fix6_p1_erased_arg_mapped_name", PICK % "left", PICK % "right", PICK_USE % ("left", "left"), PICK_USE % ("right", "other"),
     "the body is not the header rename applied: `+ SELECT ( right ) ; }` -> `+ SELECT ( other ) ; }`"),
    ("fix6_p1_erased_arg_unmapped_name", PICK % "left", PICK % "right", PICK_USE % ("left", "foo"), PICK_USE % ("right", "bar"),
     "the body is not the header rename applied: `+ SELECT ( foo ) ; }` -> `+ SELECT ( bar ) ; }`"),
    # fix7: any other body edit outside the header map is refused by the same rule, before the unit comparison.
    ("fix7_body_edit_outside_map", SHARED % "left", SHARED % "right", "int func_A(Shared *s, int n, int m) { return s->left + n; }\n",
     "int func_A(Shared *s, int n, int m) { return s->right + m; }\n",
     "the body is not the header rename applied: `-> right + n ; }` -> `-> right + m ; }`"),
    # fix6 P2: a function type's parameter name is no typedef name, so the link symbol of its spelling stays ordinary.
    ("fix6_p2_typedef_param_link_symbol", CALLBACK.format("left"), CALLBACK.format("right"), "int func_A(int n) { return left(n); }\n",
     "int func_A(int n) { return right(n); }\n",
     "`left` -> `right` in include/rec.h: a typedef name, not a struct or union member declarator"),
    # fix6 P2: a real typedef name declared again as a local is ordinary there: the typedef does not cover the variable.
    ("fix6_p2_typedef_shadowed_by_local", "typedef int Val;\n", "typedef int Lvl;\n",
     "int func_A(int x) {\n    int Val = x;\n    return Val;\n}\n", "int func_A(int x) {\n    int Lvl = x;\n    return Lvl;\n}\n",
     "`Val` -> `Lvl` in include/rec.h: a typedef name, not a struct or union member declarator"),
    # fix7 review P1: a parenthesized extern of a typedef's spelling (block scope, it shadows the typedef) and its call.
    ("fix7_p1_parenthesized_extern", "typedef int Val;\n", "typedef int Lvl;\n",
     "int func_A(int x) {\n    extern int (Val)(int);\n    return (Val)(x);\n}\n",
     "int func_A(int x) {\n    extern int (Lvl)(int);\n    return (Lvl)(x);\n}\n",
     "`Val` -> `Lvl` in include/rec.h: a typedef name, not a struct or union member declarator"),
    # fix8: the proof takes struct or union member renames only; one row per refused kind of header name.
    ("fix8_typedef_rename", "typedef int Value;\n" + SHARED % "f10", "typedef int Level;\n" + SHARED % "f10",
     "Value func_A(Shared *s) { return (Value)s->f10; }\n", "Level func_A(Shared *s) { return (Level)s->f10; }\n",
     "`Value` -> `Level` in include/rec.h: a typedef name, not a struct or union member declarator"),
    ("fix8_extern_object", "extern int left;\n", "extern int right;\n", "int func_A(int x) { return left + x; }\n",
     "int func_A(int x) { return right + x; }\n", "`left` -> `right` in include/rec.h: an ordinary name, not a struct or union"),
    ("fix8_function_prototype", "int left(int v);\n", "int right(int v);\n", "int func_A(int x) { return left(x); }\n",
     "int func_A(int x) { return right(x); }\n", "`left` -> `right` in include/rec.h: an ordinary name, not a struct or union"),
    ("fix8_enum_constant", "enum { left };\n", "enum { right };\n", "int func_A(int x) { return left + x; }\n",
     "int func_A(int x) { return right + x; }\n", "`left` -> `right` in include/rec.h: an ordinary name, not a struct or union"),
    ("fix8_macro_name", "#define LEFT_ON 1\n" + SELECT % ("LEFT_ON", "left"), "#define RIGHT_ON 1\n" + SELECT % ("RIGHT_ON", "right"),
     USE % "left", USE % "right", "`LEFT_ON` -> `RIGHT_ON` in include/rec.h: a macro name"),
    ("fix8_macro_parameter", "#define GET(r, m) ((r)->m)\n" + SHARED % "left", "#define GET(r, n) ((r)->n)\n" + SHARED % "right",
     USE % "left", USE % "right", "`m` -> `n` in include/rec.h: a macro parameter"),
    ("fix8_parenthesized_member", "typedef struct Shared { int (left); } Shared;\n", "typedef struct Shared { int (right); } Shared;\n",
     USE % "left", USE % "right", "`left` -> `right` in include/rec.h: a parenthesized name, not a struct or union member"),
    ("fix8_function_pointer_member", "typedef struct Shared { int (*left)(int); } Shared;\n",
     "typedef struct Shared { int (*right)(int); } Shared;\n", "int func_A(Shared *s) { return s->left(1); }\n",
     "int func_A(Shared *s) { return s->right(1); }\n", "`left` -> `right` in include/rec.h: a parenthesized name"),
    # A member spelling in a #define's text passes the header check, but where it lands in the unit is checked too.
    ("fix8_macro_text_lands_outside_a_record", SHARED % "left" + "#define NAME left\nextern int NAME;\n",
     SHARED % "right" + "#define NAME right\nextern int NAME;\n", USE % "left", USE % "right",
     "left -> right: left is not only a struct or union member in the old unit (an ordinary name at include/rec.h:"),
    # The body may change a renamed name only as a member access, in the source and in the expanded tokens alike.
    ("fix8_body_macro_argument", "#define GET(r, m) ((r)->m)\n" + SHARED % "left", "#define GET(r, m) ((r)->m)\n" + SHARED % "right",
     "int func_A(Shared *s) { return GET(s, left); }\n", "int func_A(Shared *s) { return GET(s, right); }\n",
     "the old body uses left other than as a member access"),
    ("fix8_body_macro_expansion", SHARED % "left" + "#define OTHER(s) ((s)->left)\n",
     SHARED % "right" + "#define OTHER(s) ((s)->right)\n",
     "int func_A(Shared *s) { return s->left + OTHER(s); }\n", "int func_A(Shared *s) { return s->right + OTHER(s); }\n",
     "the old body has 1 use(s) of left and its preprocessed body 2 (a member name produced or dropped by macro expansion)"),
    # A pad entry used without its zero index (`*s->pad`, the array decayed) is no ruling-8 collapse.
    ("pad_used_without_zero_index", "typedef struct Shared { char pad[1]; } Shared;\n", "typedef struct Shared { char f0; } Shared;\n",
     "int func_A(Shared *s) { return s->pad[0] + *s->pad; }\n", "int func_A(Shared *s) { return s->f0 + *s->f0; }\n",
     "pad is a renamed pad but not `x[1]` declared or `x[0]` used"),
])
def test_rename_only_proof_refusals(tmp_path, case, old_h, new_h, old_body, new_body, reason):
    r = _rename_probe(tmp_path, old_h, new_h, old_body, new_body)
    assert r.returncode == 1, case + "\n" + r.stdout + r.stderr
    assert "differs from the body promoted" in r.stdout and "shared-header rename at" not in r.stdout, r.stdout
    assert reason in r.stdout and "split the rename into its own commit" in r.stdout, case + "\n" + r.stdout


def test_rename_only_proof_controls(tmp_path):
    for sub in ("p1", "p2", "define"):
        (tmp_path / sub).mkdir()
    # The same shapes renamed consistently and freshly are proven: P1 without the colliding local member, P2 with the
    # conditional untouched, and a member declared in a #define's text (the StgRec layout macros).
    r = _rename_probe(tmp_path / "p1", SHARED % "left", SHARED % "right", USE % "left", USE % "right")
    assert r.returncode == 0 and "left -> right (include/rec.h)" in r.stdout, r.stdout + r.stderr
    r = _rename_probe(tmp_path / "p2", SELECT % ("SELECT_A", "left"), SELECT % ("SELECT_A", "right"), USE % "left", USE % "right")
    assert r.returncode == 0 and "left -> right (include/rec.h)" in r.stdout, r.stdout + r.stderr
    fields = "#define FIELDS \\\n    int lead; \\\n    int %s;\ntypedef struct Shared { FIELDS } Shared;\n"
    r = _rename_probe(tmp_path / "define", fields % "left", fields % "right", USE % "left", USE % "right")
    assert r.returncode == 0 and "left -> right (include/rec.h)" in r.stdout, r.stdout + r.stderr


def test_rename_only_proof_sym_macro_member(tmp_path):
    # fix7 review P2: under [sym], a member reached through a macro argument (GET(r, f10)) with an unrelated parameter of the
    # same spelling elsewhere in the unit: the moved member (an inserted `lead`) and the plain rename are both refused.
    head = "#define GET(r, m) ((r)->m)\nint helper(int f10) { return f10; }\n"
    body = "int func_A(Rec *r) { return GET(r, %s); }\n"
    for sub, new_h in (("moved", "typedef struct Rec { int lead; int count; } Rec;\n"),
                       ("renamed", "typedef struct Rec { int count; } Rec;\n")):
        (tmp_path / sub).mkdir()
        r = _rename_probe(tmp_path / sub, "typedef struct Rec { int f10; } Rec;\n", new_h, body % "f10", body % "count",
                          head=head, subject=SYM)
        assert r.returncode == 1 and "shared-header rename at" not in r.stdout, sub + "\n" + r.stdout + r.stderr
        assert "the [sym] default-name exception does not cover the member, tag or typedef name(s) f10" in r.stdout, r.stdout
    # The proof's own reason for the plain rename: the helper's parameter keeps the spelling f10 (the macro-argument form alone
    # is fix8_body_macro_argument).
    assert "f10 -> count: f10 is still a name in the new unit" in r.stdout, r.stdout


def test_rename_only_proof_real_stgrec_pad386(tmp_path):
    # Ruling 8's own case on the real header: StgRec `s8 pad386[0x1]` (declared in the STG_REC_370 macro) -> `s8 f386`,
    # the body's `actor->pad386[0]` -> `actor->f386`.
    _overlay_cpp_config(tmp_path)
    shutil.copytree(ROOT / "include", tmp_path / "include")
    header = tmp_path / "include/ovl/stgrec.h"
    text = header.read_text()
    assert text.count("s8 pad386[0x1];") == 1
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "ovl/stgrec.h"\n'
    body = "int func_A(StgRec *actor) { return actor->%s; }\n"
    before = body % "pad386[0]"
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text(text.replace("s8 pad386[0x1];", "s8 f386;"))
    src.write_text(include + MARK + body % "f386")
    _commit(tmp_path, "Name the 0x386 countdown")
    r = _range(tmp_path)
    assert r.returncode == 0 and "pad386[0] -> f386 (include/ovl/stgrec.h)" in r.stdout, r.stdout + r.stderr

def test_rename_split_into_its_own_commit_is_proven(tmp_path):
    # The refusal's advice works: the member insert in one commit (with its body unchanged), the rename alone in the next.
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "rec.h"\n'
    body = "int func_A(Rec *actor) { return actor->%s; }\n"
    header.write_text("typedef struct Rec { int f10; } Rec;\n")
    before = body % "f10"
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text("typedef struct Rec { int lead; int f10; } Rec;\n")
    _commit(tmp_path, "Add the lead field")
    header.write_text("typedef struct Rec { int lead; int count; } Rec;\n")
    src.write_text(include + MARK + body % "count")
    _commit(tmp_path, "Name the count field")
    r = _range(tmp_path)
    assert r.returncode == 0 and "f10 -> count (include/rec.h)" in r.stdout, r.stdout + r.stderr


def test_rename_proof_covers_the_c_file_outside_function_bodies(tmp_path):
    # A record of the .c file itself counts like a header: an inserted member there gets no proof.
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    (tmp_path / "include/rec.h").write_text("typedef struct Rec { int f10; } Rec;\n")
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "rec.h"\n'
    local = "typedef struct Loc { %s } Loc;\n"
    body = "int func_A(Rec *actor, Loc *loc) { return actor->%s + loc->v; }\n"
    before = body % "f10"
    head = include + local % "int v;"
    r = _promote(tmp_path, head + WRAP.format(body=before, name="func_A"), head + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    (tmp_path / "include/rec.h").write_text("typedef struct Rec { int count; } Rec;\n")
    src.write_text(include + local % "int lead; int v;" + MARK + body % "count")
    _commit(tmp_path, "Name the count field")
    r = _range(tmp_path)
    assert r.returncode == 1 and "split the rename into its own commit" in r.stdout, r.stdout + r.stderr


def test_post_promotion_shared_type_rename_is_refused(tmp_path):
    # m7-renamefm1fix8: the proof takes member renames only; a typedef rename is refused (it was accepted before).
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/value.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "value.h"\n'
    body = "%s func_A(int x) { return (%s)x; }\n"
    header.write_text("typedef int Value;\n")
    before = body % ("Value", "Value")
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text("typedef int Level;\n")
    src.write_text(include + MARK + body % ("Level", "Level"))
    _commit(tmp_path, "follow shared type rename")
    r = _range(tmp_path)
    assert r.returncode == 1, r.stdout + r.stderr
    assert "`Value` -> `Level` in include/value.h: a typedef name, not a struct or union member declarator" in r.stdout


def test_shared_symbol_rename_is_not_a_member_or_type_rename(tmp_path):
    # The rename-only proof takes member, tag and typedef names only: a renamed extern (a link symbol) is a [sym] matter.
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/value.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "value.h"\n'
    body = "int func_A(int x) { return %s(x); }\n"
    header.write_text("extern int read_value(int x);\n")
    before = body % "read_value"
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text("extern int read_level(int x);\n")
    src.write_text(include + MARK + body % "read_level")
    _commit(tmp_path, "follow shared symbol rename")
    r = _range(tmp_path)
    assert r.returncode == 1, r.stdout + r.stderr
    assert "`read_value` -> `read_level` in include/value.h: an ordinary name, not a struct or union member" in r.stdout, r.stdout


def test_shared_header_rename_must_be_in_the_reviewed_range(tmp_path):
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/value.h"
    src = tmp_path / "src/ovl/st05/text.c"
    include = '#include "value.h"\n'
    before = "int func_A(Rec *r) { return r->value; }\n"
    header.write_text("typedef struct Rec { int value; } Rec;\n")
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text("typedef struct Rec { int count; } Rec;\n")
    _commit(tmp_path, "rename header member")
    src.write_text(include + MARK + before.replace("value", "count"))
    _commit(tmp_path, "update use")
    r = _check(tmp_path, "--range", "HEAD~2")
    assert r.returncode == 0 and "value -> count (include/value.h)" in r.stdout, r.stdout + r.stderr
    r = _range(tmp_path)
    assert r.returncode == 1 and "differs from the body promoted" in r.stdout, r.stdout + r.stderr


def test_body_check_rejects_a_retroactive_edited_body_marker(tmp_path):
    body = FUNC_A.replace("u8 sel", "s32 sel")
    _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + body)
    src = tmp_path / "src/ovl/st05/text.c"
    src.write_text(EDITED_MARK + body)
    _commit(tmp_path, "add modifier after promotion")
    r = _range(tmp_path)
    assert r.returncode == 1 and "differs from the FUNCTIONAL body" in r.stdout


def test_body_check_flags_a_dropped_local_and_a_changed_statement(tmp_path):
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("s32 var_s0, n;", "s32 var_s0;"))
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout
    r = _promote(tmp_path / "b", WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("sel + 1", "sel + 2"))
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout


def test_body_check_flags_a_promotion_from_include_asm(tmp_path):
    r = _promote(tmp_path, 'INCLUDE_ASM("x", func_A);\n', MARK + FUNC_A)
    assert r.returncode == 1 and "promoted from INCLUDE_ASM" in r.stdout, r.stdout


def _range(tmp_path):
    return _check(tmp_path, "--range", "HEAD~1")


def test_body_check_allows_a_later_consistent_rename_of_default_names_only_in_sym_commits(tmp_path):
    before = WRAP.format(body=FUNC_A, name="func_A")
    _promote(tmp_path, before, MARK + FUNC_A)
    src = tmp_path / "src/ovl/st05/text.c"
    src.write_text(MARK + FUNC_A.replace("var_s0", "count"))     # a [sym] naming pass of a local
    _commit(tmp_path, "[sym] names")
    assert _range(tmp_path).returncode == 0, _range(tmp_path).stdout
    # fix6 P3: a member (`rec->f4D`) is a shared-header name; the [sym] exception does not cover it (it needs the whole-unit proof)
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("f4D", "level"))
    _commit(tmp_path, "[sym] member names")
    r = _range(tmp_path)
    assert r.returncode == 1 and "does not cover the member, tag or typedef name(s) f4D" in r.stdout, r.stdout
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("sel", "mode"))
    _commit(tmp_path, "[sym] more names")          # `sel` was no default name: a change, not a naming pass
    r = _range(tmp_path)
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout
    # the same default-name rename outside a [sym] commit is a change too
    r = _promote(tmp_path / "b", before, MARK + FUNC_A)
    src = tmp_path / "b/src/ovl/st05/text.c"
    src.write_text(MARK + FUNC_A.replace("var_s0", "count"))
    _commit(tmp_path / "b", "[st05] tidy")
    r = _range(tmp_path / "b")
    assert r.returncode == 1 and "body differs" in r.stdout and "count" in r.stdout, r.stdout


CALLS = ("void func_80102222(void) {}\nvoid func_80103333(void) {}\n")
FUNC_C = "void func_A(void) {\n    func_80102222();\n}\n"


def test_body_check_flags_a_call_target_swapped_at_promotion(tmp_path):
    # review #2: a one-to-one token substitution at the promotion is no rename: the promotion is compared exactly
    r = _promote(tmp_path, CALLS + WRAP.format(body=FUNC_C, name="func_A"),
                 CALLS + MARK + FUNC_C.replace("func_80102222", "func_80103333"))
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs" in r.stdout and "func_80102222" in r.stdout, r.stdout
    # and in a later [sym] commit: a default name is no name a naming pass gives
    _promote(tmp_path / "b", CALLS + WRAP.format(body=FUNC_C, name="func_A"), CALLS + MARK + FUNC_C)
    (tmp_path / "b/src/ovl/st05/text.c").write_text(CALLS + MARK + FUNC_C.replace("func_80102222", "func_80103333"))
    _commit(tmp_path / "b", "[sym] names")
    r = _range(tmp_path / "b")
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout


def test_body_check_flags_a_rename_and_a_body_change_in_one_promotion(tmp_path):
    # review #3: the predecessor is found by its place, not by body equality
    body = "s32 func_80101234(void) {\n    return 1;\n}\n"
    before = "void func_B(void) {}\n" + WRAP.format(body=body, name="func_80101234") + "void func_C(void) {}\n"
    after = "void func_B(void) {}\n" + MARK + body.replace("func_80101234", "Stg_thing").replace("1", "2") + "void func_C(void) {}\n"
    r = _promote(tmp_path, before, after, name="Stg_thing")
    assert r.returncode == 1 and "Stg_thing: FAKEMATCH body differs" in r.stdout and "return 1" in r.stdout, r.stdout
    # the same rename with the body unchanged is the promotion the rule asks for
    r = _promote(tmp_path / "b", before, after.replace("return 2", "return 1"), name="Stg_thing")
    assert r.returncode == 0, r.stdout + r.stderr


def test_body_check_follows_a_renamed_function_and_a_moved_file(tmp_path):
    _promote(tmp_path, WRAP.format(body=FUNC_A.replace("func_A", "func_80101234"), name="func_80101234"),
             MARK + FUNC_A.replace("func_A", "func_80101234"), name="Stg_thing")
    (tmp_path / "src/ovl/st05/text.c").unlink()
    (tmp_path / "src/ovl/st05/text_80101234.c").write_text(MARK + FUNC_A.replace("func_A", "Stg_thing"))
    _commit(tmp_path, "[sym] split and name")
    assert _range(tmp_path).returncode == 0, _range(tmp_path).stdout
    (tmp_path / "src/ovl/st05/text_80101234.c").write_text(MARK + FUNC_A.replace("func_A", "Stg_thing").replace("u8", "s16"))
    _commit(tmp_path, "[st05] edit")
    r = _range(tmp_path)
    assert r.returncode == 1 and "Stg_thing: FAKEMATCH body differs" in r.stdout, r.stdout


def test_body_check_runs_in_range_mode_only(tmp_path):
    # Hygiene mode skips the historical body check.
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("u8 sel", "s32 sel"))
    assert r.returncode == 1
    h = _check(tmp_path)
    assert h.returncode == 0 and "body check: range mode only" in h.stderr, h.stdout + h.stderr
    assert not hasattr(fakematch, "ACK_PATH")


@pytest.mark.parametrize("case, unit, func, shows", [
    ("fakematch1_st13", "st13", "func_80109BEC", "u8 sel"),            # m7-fakematch1 r1 review #2: `u8 sel` -> `s32 sel`
    ("fakematch6_st0c", "st0c", "Stg_entry_setup", "s32 entry , rec"),  # m7-fakematch6 r1 review #1: `entry` dropped
])
def test_body_check_catches_the_reviews_real_cases(tmp_path, case, unit, func, shows):
    functional = (FIX / f"{case}_functional.c").read_text()
    promoted = (FIX / f"{case}_promoted.c").read_text()
    r = _promote(tmp_path, functional, promoted, unit=unit, name=func)
    assert r.returncode == 1 and f"{func}: FAKEMATCH body differs" in r.stdout and shows in r.stdout, r.stdout
    # the promotion the rule asks for: the FUNCTIONAL definition as it was, the wrapper gone, the marker above it
    marker = next(line for line in promoted.splitlines() if "FAKEMATCH(" in line)
    body = functional.split("#ifdef NON_MATCHING\n", 1)[1].split("#else\n", 1)[0]
    body = body[body.index("void "):]          # the FUNCTIONAL comment above it goes (comments may change)
    r = _promote(tmp_path / "ok", functional, marker + "\n" + body, unit=unit, name=func)
    assert r.returncode == 0, r.stdout + r.stderr


def test_tokens_drop_comments_and_keep_lines():
    toks = fakematch.tokens("/* a\n b */ s32 x; // c\n#define Y 1\nu8 z;\n")
    assert [t for _, t, _ in toks] == ["s32", "x", ";", "#define Y 1", "u8", "z", ";"]
    assert toks[-1][2] == 4


def test_tokens_keep_literals_and_directive_literals():
    # review #4: comment delimiters inside literals are literal text; a directive keeps its quoted whitespace
    a = [t for _, t, _ in fakematch.tokens('char *f(void) {\n    return "http://a";\n}\n')]
    b = [t for _, t, _ in fakematch.tokens('char *f(void) {\n    return "http://b";\n}\n')]
    assert a != b and '"http://a"' in a
    assert "'/'" in [t for _, t, _ in fakematch.tokens("c = '/'; e = 1; /* x */\n")]
    assert '"/*"' in [t for _, t, _ in fakematch.tokens('d = "/*"; e = 1; /* x */\n')]
    one = fakematch.tokens('#define S "a  b"\n')
    two = fakematch.tokens('#define S "a b"\n')
    assert one != two and one[0][1] == '#define S "a  b"'
    assert fakematch.tokens("#  define  Y /* c */ 1 \\\n  + 2\nint z;\n") == [
        ("pp", "#define Y 1 + 2", 1), ("id", "int", 3), ("id", "z", 3), ("op", ";", 3)]


def test_body_check_flags_a_changed_string_literal(tmp_path):
    body = 'char *func_A(void) {\n    return "http://a";\n}\n'
    r = _promote(tmp_path, WRAP.format(body=body, name="func_A"), MARK + body.replace("http://a", "http://b"))
    assert r.returncode == 1 and "http://a" in r.stdout, r.stdout


# m7-retrolint1fix2 (the m7-retrolint1fix r1 review's findings).
def test_body_check_compares_the_promotion_at_its_commit(tmp_path):
    # review #1: a changed promotion stays a finding after a later commit restores the FUNCTIONAL body
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("u8 sel", "s32 sel"))
    assert r.returncode == 1
    (tmp_path / "src/ovl/st05/text.c").write_text(MARK + FUNC_A)
    _commit(tmp_path, "[st05] restore")
    r = _range(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs from the FUNCTIONAL body" in r.stdout and "s32 sel" in r.stdout, r.stdout
    # a later drift after a clean promotion is named as such
    _promote(tmp_path / "b", WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A)
    (tmp_path / "b/src/ovl/st05/text.c").write_text(MARK + FUNC_A.replace("sel + 1", "sel + 2"))
    _commit(tmp_path / "b", "[st05] edit")
    r = _range(tmp_path / "b")
    assert r.returncode == 1 and "differs from the body promoted in" in r.stdout, r.stdout


def test_body_check_catches_the_st13_case_restored_later(tmp_path):
    # simulates a changed promotion with the st13 func_80109BEC fixtures (`u8 sel` -> `s32 sel` at promotion, restored later);
    # the real e43515519 promoted `u8 sel` unchanged, 1cc0d5ab0 changed it later and 1cca7a5f8 restored it
    functional = (FIX / "fakematch1_st13_functional.c").read_text()
    promoted = (FIX / "fakematch1_st13_promoted.c").read_text()
    _promote(tmp_path, functional, promoted, unit="st13", name="func_80109BEC")
    src = tmp_path / "src/ovl/st13/text.c"
    restored = promoted.replace("s32 sel", "u8 sel", 1)
    assert restored != promoted
    src.write_text(restored)
    _commit(tmp_path, "[st13] restore the type")
    r = _range(tmp_path)
    assert r.returncode == 1 and "func_80109BEC: FAKEMATCH body differs" in r.stdout and "u8 sel" in r.stdout, r.stdout


EXTERNS = "extern void func_80102222(void);\nextern void StageOther(void);\n"


def test_body_check_flags_a_sym_call_moved_to_another_existing_symbol(tmp_path):
    # review #2's probe: two distinct externs; a later [sym] commit changes only the call from one to the other
    _promote(tmp_path, EXTERNS + WRAP.format(body=FUNC_C, name="func_A"), EXTERNS + MARK + FUNC_C)
    src = tmp_path / "src/ovl/st05/text.c"
    src.write_text(EXTERNS + MARK + FUNC_C.replace("func_80102222", "StageOther"))
    _commit(tmp_path, "[sym] names")
    r = _range(tmp_path)
    assert r.returncode == 1 and "body differs" in r.stdout and "func_80102222" in r.stdout, r.stdout
    # the callee declared in a header (outside the unit) is the same case
    _promote(tmp_path / "h", EXTERNS + WRAP.format(body=FUNC_C, name="func_A"), EXTERNS + MARK + FUNC_C)
    (tmp_path / "h/include").mkdir()
    (tmp_path / "h/include/stage.h").write_text("void Stage_run(void);\n")
    _commit(tmp_path / "h", "[st05] header")
    (tmp_path / "h/src/ovl/st05/text.c").write_text(EXTERNS + MARK + FUNC_C.replace("func_80102222", "Stage_run"))
    _commit(tmp_path / "h", "[sym] names")
    assert _range(tmp_path / "h").returncode == 1
    # the rename the [sym] commit records (the old extern gone, the new one in) is a naming pass
    _promote(tmp_path / "b", EXTERNS + WRAP.format(body=FUNC_C, name="func_A"), EXTERNS + MARK + FUNC_C)
    (tmp_path / "b/src/ovl/st05/text.c").write_text((EXTERNS + MARK + FUNC_C).replace("func_80102222", "Stage_init"))
    _commit(tmp_path / "b", "[sym] names")
    r = _range(tmp_path / "b")
    assert r.returncode == 0, r.stdout + r.stderr


def test_tokens_keep_a_splice_without_a_space(tmp_path):
    # review #3: `#define M\` + `(x) 0` is a function-like macro, `#define M \` + `(x) 0` an object-like one
    fn = fakematch.tokens("#define M\\\n(x) 0\nint z;\n")
    obj = fakematch.tokens("#define M \\\n(x) 0\nint z;\n")
    assert fn[0] == ("pp", "#define M(x) 0", 1) and obj[0] == ("pp", "#define M (x) 0", 1)
    assert fn[1:] == obj[1:] == [("id", "int", 3), ("id", "z", 3), ("op", ";", 3)]
