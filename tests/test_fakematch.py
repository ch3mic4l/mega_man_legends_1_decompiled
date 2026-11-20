"""tools/fakematch.py: the FAKEMATCH marker (user ruling 2026-11-16)."""
import re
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


def test_ps1_varargs_is_scoped_to_the_debug_formatter():
    mark = "/* FAKEMATCH(ps1-varargs, edited body): PS1 variadic start (user 2026-11-19) */\n"
    assert fakematch.marker_problems(mark + "void func_8001FE38(char *format) {}\n") == []
    probs = fakematch.marker_problems(mark + "void func_80020000(char *format) {}\n")
    assert len(probs) == 1 and "covers only func_8001FE38" in probs[0][1]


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
    (tmp_path / "config").mkdir()
    (tmp_path / "config/units.us.yaml").write_text("overlays: {compiler: overlays}\n")
    # An overlay override selects the header's PS1 definitions. The default flags alone cannot prove a swap.
    (tmp_path / "config/compilers.yaml").write_text(
        "default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
        "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n"
    )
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
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("f4D", "level"))     # a [sym] naming pass
    _commit(tmp_path, "[sym] names")
    assert _range(tmp_path).returncode == 0, _range(tmp_path).stdout
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("f4D", "level").replace("sel", "mode"))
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


# ps1-split (user 2026-11-19, R1/R2; m7-ps1split1): an access-width UB form or an unset local through a named split macro.
SPLIT_MARK = "/* FAKEMATCH(ps1-split, edited body): the word read through PS1_GET_HALF_PAIR_WORD (R1, user 2026-11-19) */\n"
SPLIT_HDR = ("/* ps1-split macros: T_GET_WORD, T_UNSET (test) */\n"
             "#ifdef VERSION_PC\n#define T_GET_WORD(lo, hi) ((u32)(lo) | (u32)(hi) << 16)\n#define T_UNSET(v, x) ((v) = (x))\n"
             "#else\n#define T_GET_WORD(lo, hi) (*(u32 *)&(lo))\n#define T_UNSET(v, x) ((void)0)\n#endif\n")


def _split_repo(tmp_path, body, header=SPLIT_HDR, mark=SPLIT_MARK):
    reg, src = _repo(tmp_path, ["st05_func_8010F9F4"], REC + mark + "void func_8010F9F4(StgRec *rec) {\n" + body + "}\n")
    (tmp_path / "include").mkdir()
    (tmp_path / "include/split.h").write_text(header)
    return reg, src


def test_ps1_split_is_an_allowed_class_and_an_excluded_form_points_to_it():
    assert "ps1-split" in fakematch.ALLOWED and fakematch.accepted_rules(["ps1-split"]) == set()
    assert fakematch.marker_problems(SPLIT_MARK + "void f(void) {}\n") == []
    probs = fakematch.marker_problems("/* FAKEMATCH(cast-read): x (refused 2026-11-03) */\nvoid f(void) {}\n")
    assert len(probs) == 1 and "FAKEMATCH(ps1-split)" in probs[0][1]
    for r3 in ("scalar-extern", "bound-overrun", "overlap", "narrow-param", "unprototyped-args", "incompatible-call"):
        probs = fakematch.marker_problems(f"/* FAKEMATCH({r3}): x (refused) */\nvoid f(void) {{}}\n")
        assert len(probs) == 1 and "excluded" in probs[0][1] and "ps1-split" not in probs[0][1]   # R3: still refused


def test_split_macro_registry(tmp_path):
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "a.h").write_text(SPLIT_HDR + "/* ps1-split macros: T_ONCE */\n#define T_ONCE(x) (*(u32 *)&(x))\n")
    fakematch.split_macros.cache_clear()
    assert set(fakematch.split_macros(str(inc))) == {"T_GET_WORD", "T_UNSET"}
    probs = fakematch.split_macro_problems(str(inc))
    assert len(probs) == 1 and "T_ONCE" in probs[0] and "not defined twice" in probs[0]


def test_the_tree_split_macros():
    macros = fakematch.split_macros(str(ROOT / "include"))
    assert {"PS1_GET_HALF_PAIR_WORD", "PS1_GET_BYTE_QUAD_WORD", "PS1_RESIDUE"} <= set(macros)
    assert fakematch.split_macro_problems(str(ROOT / "include")) == []


def test_split_acceptance_a_hand_cast_is_rejected_and_the_macro_form_accepted(tmp_path):
    # retro proposal 2's acceptance: the same word read, by hand (exit 1, the diagnostic) and through the macro (exit 0)
    _split_repo(tmp_path, "    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n")
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr
    (tmp_path / "src/ovl/st05/text.c").write_text(REC + SPLIT_MARK + "void func_8010F9F4(StgRec *rec) {\n"
                                                  "    rec->f40 = *(s32 *)&rec->f44 + T_GET_WORD(rec->f44, rec->f46);\n}\n")
    r = _check(tmp_path)
    assert r.returncode == 1, r.stdout + r.stderr
    assert ("func_8010F9F4: FAKEMATCH(ps1-split) holds a hand cast, an access through a pointer cast (`*(T *)&x`, `*(T *)(p + K)`, `*(T *)p`): "
            "the cast belongs in a split macro's PS1 branch: `*(s32 *)&`") in r.stdout
    assert "FAKEMATCH function holds an excluded UB-class form (cast-read" in r.stdout


@pytest.mark.parametrize("body, shows", [
    ("    rec->f40 = *(u32 *)((u8 *)rec + 0x48) + T_GET_WORD(rec->f44, rec->f46);\n", "an access through a pointer cast"),
    ("    u8 *p = (u8 *)rec + 0x44;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + *(s32 *)(p + 4);\n", "an access through a pointer cast"),
    ("    f((s32 *)&rec->f44);\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "a scalar pointer cast of an address"),
    ("    s32 v;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n    if (v) {\n        rec->f48 = 1;\n    }\n",
     "reads the local `v`, which is never set"),
    ("    rec->f40 = rec->f44;\n", "calls no ps1-split macro"),
    ("    u8 *p = &rec->f4C;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n    rec->f48 = *(u32 *)p;\n",
     "an access through a pointer cast"),                                   # r2 review 2
    ("    s16 v;\n    rec->f40 = T_GET_WORD(v, rec->f46);\n", "reads the local `v`, which is never set"),   # r2 review 3
    ("    SVECTOR p;\n\n    p.vx = 1;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "reads `p.vy`, which is never set"),
    # a read-modify-write reads the unset member: it neither sets it nor hides the later macro read (fix2 review 3)
    ("    SVECTOR p;\n\n    p.vx = 1;\n    p.vy += 1;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "reads `p.vy`, which is never set"),
    ("    SVECTOR p;\n\n    p.vx = 1;\n    p.vy++;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n", "reads `p.vy`, which is never set"),
    # an octal subscript names the same element as its decimal spelling (fix2 review 4)
    ("    s16 w[4];\n\n    w[3] = 1;\n    rec->f40 = T_GET_WORD(w[3], w[02]);\n", "reads `w[2]`, which is never set"),
    ("    s16 w[4];\n\n    w[2] = 1;\n    rec->f40 = T_GET_WORD(w[2], w[03]);\n", "reads `w[3]`, which is never set"),
    # a read-modify-write is the only read of an unset member, with no later read of it (fix3 review 1)
    ("    SVECTOR p;\n\n    p.vy++;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "reads `p.vy`, which is never set"),
    ("    SVECTOR p;\n\n    ++p.vy;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "reads `p.vy`, which is never set"),
    ("    SVECTOR p;\n\n    p.vy += 1;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "reads `p.vy`, which is never set"),
    # rule: a compound assignment or an increment of a whole scalar local is a read
    ("    s32 v;\n\n    v |= 1;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "reads the local `v`, which is never set"),
    ("    s32 v;\n\n    v--;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "reads the local `v`, which is never set"),
    # rule: the plain store must come before the read (text order; `x = x + 1` reads first)
    ("    SVECTOR p;\n\n    rec->f40 = T_GET_WORD(p.vx, rec->f46);\n    p.vx = 1;\n", "reads `p.vx`, which is never set"),
    ("    s32 v;\n\n    v = v + 1;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n", "reads the local `v`, which is never set"),
    ("    SVECTOR p;\n\n    p.vx = p.vx + 1;\n    rec->f40 = T_GET_WORD(p.vx, rec->f46);\n", "reads `p.vx`, which is never set"),
    # rule: what the scan cannot classify is a finding (an element through a variable index)
    ("    s16 w[4];\n    s32 i = 2;\n\n    w[i] = 1;\n    rec->f40 = T_GET_WORD(w[2], rec->f46);\n", "which the split rule cannot classify"),
])
def test_split_body_findings(tmp_path, body, shows):
    _split_repo(tmp_path, body)
    r = _check(tmp_path)
    assert r.returncode == 1 and shows in r.stdout, r.stdout + r.stderr


def test_split_unset_local_through_the_macro_passes(tmp_path):
    _split_repo(tmp_path, "    s32 v;\n\n    T_UNSET(v, 0);\n    if (v) {\n        rec->f48 = 1;\n    }\n"
                          "    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n")
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


def test_split_residue_initializer_on_the_member_passes(tmp_path):
    _split_repo(tmp_path, "    SVECTOR p;\n\n    p.vx = 1;\n    T_UNSET(p.vy, 0);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n")
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


@pytest.mark.parametrize("body", [
    # the controls of fix2 reviews 3 and 4: the member set before the read-modify-write, an element set under one spelling
    # and read (or initialized) under the other
    "    SVECTOR p;\n\n    p.vx = 1;\n    p.vy = 0;\n    p.vy += 1;\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n",
    "    s16 w[4];\n\n    w[03] = 1;\n    w[2] = 1;\n    rec->f40 = T_GET_WORD(w[3], w[2]);\n",
    "    s16 w[4];\n\n    w[3] = 1;\n    T_UNSET(w[02], 0);\n    rec->f40 = T_GET_WORD(w[03], w[2]);\n",
    # the controls of fix3 review 1: the member set by a plain store before its read-modify-write, with no later read
    "    SVECTOR p;\n\n    p.vy = 0;\n    p.vy++;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n",
    "    SVECTOR p;\n\n    p.vy = 0;\n    ++p.vy;\n    p.vy += 1;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n",
    # a scalar set before its increment, a whole local set before its member read, an address taken before the read
    "    s32 v;\n\n    v = 0;\n    v++;\n    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + v;\n",
    "    SVECTOR p;\n\n    p = h();\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n",
    "    SVECTOR p;\n\n    g(&p);\n    rec->f40 = T_GET_WORD(p.vx, p.vy);\n",
])
def test_split_set_members_pass(tmp_path, body):
    _split_repo(tmp_path, body)
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


def test_split_allows_byte_access_and_typed_views(tmp_path):
    # a byte read through a u8 cast, a typed sub-record pointer and a whole-record view are not split findings
    _split_repo(tmp_path, "    StgRec *v = (StgRec *)((u8 *)rec + 0x40);\n    u8 *b = (u8 *)&rec->f44;\n"
                          "    rec->f40 = T_GET_WORD(rec->f44, rec->f46) + *(u8 *)(b + 1) + v->f40;\n    g((SVECTOR *)&rec->f44);\n")
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


def test_split_cast_checks_only_ps1_split_bodies(tmp_path):
    # a D7 marker keeps the old reading: a cast of a value at a whole field is not a split finding
    _split_repo(tmp_path, "    rec->f40 = *(s32 *)&rec->f48;\n", mark=MARK)
    assert _check(tmp_path).returncode == 0


def test_split_registry_problem_fails_the_check(tmp_path):
    _split_repo(tmp_path, "    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n",
                header=SPLIT_HDR + "/* ps1-split macros: T_ONCE */\n#define T_ONCE(x) (x)\n")
    r = _check(tmp_path)
    assert r.returncode == 1 and "T_ONCE: registered as a ps1-split macro but not defined twice" in r.stdout, r.stdout


@pytest.mark.parametrize("header, bad", [
    # identical arms under an unrelated #ifdef: no PC-safe expansion is ever selected (r2 review 4); the alias is refused too
    ("/* ps1-split macros: T_SAME, T_TO_SAME (test) */\n#ifdef OTHER\n#define T_SAME(x) (*(u32 *)&(x))\n#else\n"
     "#define T_SAME(x) (*(u32 *)&(x))\n#endif\n#define T_TO_SAME(x) T_SAME(x)\n",
     {"T_SAME": "identical arms", "T_TO_SAME": "expands to the registered macro T_SAME"}),
    # two aliases pointing at one another
    ("/* ps1-split macros: T_A, T_B (test) */\n#define T_A(x) T_B(x)\n#define T_B(x) T_A(x)\n",
     {"T_A": "expands to the registered macro T_B", "T_B": "expands to the registered macro T_A"}),
    # a split with a PC branch only
    ("/* ps1-split macros: T_PC (test) */\n#ifdef VERSION_PC\n#define T_PC(x) (x)\n#endif\n", {"T_PC": "no PS1 definition"}),
    # arms that differ only in formatting: the same tokens, the same width cast (fix2 review 1)
    ("/* ps1-split macros: T_FMT (test) */\n#ifdef VERSION_PC\n#define T_FMT(x) ( *(u32 *)&(x) )\n#else\n"
     "#define T_FMT(x) (*(u32 *)&(x))\n#endif\n", {"T_FMT": "identical arms"}),
    # arms that differ only in a parameter's name: the same cast for every argument (fix3 review 3)
    ("/* ps1-split macros: T_CAST (test) */\n#ifdef VERSION_PC\n#define T_CAST(v) (*(u32 *)&(v))\n#else\n"
     "#define T_CAST(x) (*(u32 *)&(x))\n#endif\n", {"T_CAST": "identical arms"}),
    # a macro that calls itself beside a valid split (fix2 review 2: a self-edge)
    ("/* ps1-split macros: T_SELF (test) */\n#define T_SELF(x) (T_SELF(x) + T_GET_WORD(x, x))\n",
     {"T_SELF": "expands to the registered macro T_SELF"}),
    # two macros with differing arms that call each other on PC only (fix2 review 2)
    ("/* ps1-split macros: T_P, T_Q (test) */\n#ifdef VERSION_PC\n#define T_P(x) (T_Q(x) + 1)\n#define T_Q(x) (T_P(x) + 2)\n"
     "#else\n#define T_P(x) (*(u32 *)&(x))\n#define T_Q(x) (*(u16 *)&(x))\n#endif\n",
     {"T_P": "PC arm expands to the registered macro T_Q", "T_Q": "PC arm expands to the registered macro T_P"}),
    # a PC-only cycle through an object-like bridge (fix3 review 2)
    ("/* ps1-split macros: T_A, T_B (test) */\n#ifdef VERSION_PC\n#define BRIDGE T_B\n#define T_A(x) (BRIDGE(x) + 1)\n"
     "#define T_B(x) (T_A(x) + 2)\n#else\n#define T_A(x) (x)\n#define T_B(x) (x)\n#endif\n",
     {"T_A": "PC arm expands to the registered macro T_B", "T_B": "PC arm expands to the registered macro T_A"}),
    # rule: no aliases, even of a valid split with differing arms
    ("/* ps1-split macros: T_ALIAS (test) */\n#define T_ALIAS(lo, hi) T_GET_WORD(lo, hi)\n",
     {"T_ALIAS": "expands to the registered macro T_GET_WORD"}),
    # rule: a PC arm that calls another registered macro is refused even when the arms differ
    ("/* ps1-split macros: T_CHAIN (test) */\n#ifdef VERSION_PC\n#define T_CHAIN(x) (T_GET_WORD(x, x) + 1)\n#else\n"
     "#define T_CHAIN(x) (*(u32 *)&(x))\n#endif\n", {"T_CHAIN": "PC arm expands to the registered macro T_GET_WORD"}),
    # rule: a registered object-like name is not a split macro
    ("/* ps1-split macros: T_OBJ (test) */\n#ifdef VERSION_PC\n#define T_OBJ 1\n#else\n#define T_OBJ 2\n#endif\n",
     {"T_OBJ": "no function-like definition"}),
    # rule: the arms take different parameter lists
    ("/* ps1-split macros: T_ARITY (test) */\n#ifdef VERSION_PC\n#define T_ARITY(x, y) (x)\n#else\n"
     "#define T_ARITY(x) (*(u32 *)&(x))\n#endif\n", {"T_ARITY": "a different parameter list"}),
])
def test_split_registry_resolves_the_active_definitions(tmp_path, header, bad):
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "a.h").write_text(SPLIT_HDR + header)
    fakematch.split_macros.cache_clear()
    assert set(fakematch.split_macros(str(inc))) == {"T_GET_WORD", "T_UNSET"}
    probs = fakematch.split_macro_problems(str(inc))
    assert len(probs) == len(bad), probs
    for name, why in bad.items():
        assert any(f": {name}: " in p and why in p for p in probs), (name, probs)


@pytest.mark.parametrize("pc, ps1", [
    # literals stay verbatim: the space inside a string is part of it (fix3 review 4)
    ('sizeof("a b")', 'sizeof("a  b")'),
    # a prefixed literal is one token: with an empty L, `L "abc"` is an ordinary string, `L"abc"` a wide one (fix3 review 4)
    ('sizeof(L"abc")', 'sizeof(L "abc")'),
])
def test_split_registry_keeps_literal_differences(tmp_path, pc, ps1):
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "a.h").write_text("/* ps1-split macros: T_LIT (test) */\n#define L\n#ifdef VERSION_PC\n"
                             f"#define T_LIT(x) ((x) + {pc})\n#else\n#define T_LIT(x) ((x) + {ps1})\n#endif\n")
    fakematch.split_macros.cache_clear()
    assert fakematch.split_macro_problems(str(inc)) == []
    assert set(fakematch.split_macros(str(inc))) == {"T_LIT"}


def test_pp_tokens_keep_literals_and_prefixes():
    assert fakematch.pp_tokens('L"a b" L "c" u8\'x\' a+++b') == ['L"a b"', 'L', '"c"', "u8'x'", "a", "++", "+", "b"]


def test_split_initializers_need_a_plain_store_to_the_first_argument(tmp_path):
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "a.h").write_text("/* ps1-split macros: T_INIT, T_ADD, T_CMP (test) */\n#ifdef VERSION_PC\n#define T_INIT(v) ((v) = 0)\n"
                             "#define T_ADD(v) ((v) += 1)\n#define T_CMP(v) ((v) == 0)\n#else\n#define T_INIT(v) ((void)0)\n"
                             "#define T_ADD(v) ((void)1)\n#define T_CMP(v) ((void)2)\n#endif\n")
    fakematch.split_macros.cache_clear()
    fakematch.split_initializers.cache_clear()
    assert fakematch.split_macro_problems(str(inc)) == []
    assert fakematch.split_initializers(str(inc)) == frozenset({"T_INIT"})


def test_split_registry_reads_a_wrapped_comment_and_the_defining_header(tmp_path):
    inc = tmp_path / "include"
    inc.mkdir()
    (inc / "a.h").write_text("/* intro\n * ps1-split macros: T_ONE,\n * T_TWO, T_THREE (b.h) (test) */\n"
                             "#ifdef VERSION_PC\n#define T_ONE(x) (x)\n#define T_TWO(x) (x)\n#else\n"
                             "#define T_ONE(x) (*(u32 *)&(x))\n#define T_TWO(x) (*(u16 *)&(x))\n#endif\n")
    (inc / "b.h").write_text("/* ps1-split macros: T_THREE (test) */\n#ifdef VERSION_PC\n#define T_THREE(v) ((v) = 0)\n"
                             "#else\n#define T_THREE(v) ((void)0)\n#endif\n")
    fakematch.split_macros.cache_clear()
    assert fakematch.split_macros(str(inc)) == {"T_ONE": "include/a.h", "T_TWO": "include/a.h", "T_THREE": "include/b.h"}
    assert fakematch.split_macro_problems(str(inc)) == []


def test_every_shipped_split_macro_registers():
    # every PS1_* macro of ps1ops.h's split block is registered and valid (r2 review 5: PS1_AND_WORD_LO_U16 was dropped)
    text = (ROOT / "include/ps1ops.h").read_text()
    block = text[text.index("/* The ps1-split macros"):]
    block = block[:block.index("#endif")]
    shipped = set(re.findall(r"#define (PS1_[A-Z0-9_]+)\(", block))
    fakematch.split_macros.cache_clear()
    macros = fakematch.split_macros(str(ROOT / "include"))
    assert shipped and shipped <= set(macros), shipped - set(macros)
    assert "PS1_RESIDUE" in macros and macros["PS1_RESIDUE"] == "include/ps1ptr.h"


def test_split_body_using_only_the_low_half_and_macro_passes(tmp_path):
    _split_repo(tmp_path, "    PS1_AND_WORD_LO_U16(rec->f40, 0xFF00);\n", header=(ROOT / "include/ps1ops.h").read_text())
    (tmp_path / "include/ps1ptr.h").write_text("/* ps1-split macros: PS1_RESIDUE (test) */\n#ifdef VERSION_PC\n"
                                               "#define PS1_RESIDUE(lv) ((lv) = 0)\n#else\n#define PS1_RESIDUE(lv) ((void)0)\n#endif\n")
    r = _check(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


def test_scoped_split_macro_only_in_its_ruled_function():
    # m7-ps1split2fix Q3 (user 2026-11-20 09:35): PL_BASE_FROM_F09 is registered for st05 func_80101420 alone
    body = "void {name}(StgRec *rec) {{\n    func_80042314(PL_BASE_FROM_F09((PL_WORK *)D_800B51B0, mode));\n}}\n"
    assert fakematch.scoped_split_problems(texts={"src/ovl/st05/text.c": body.format(name="func_80101420")}) == []
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st02/text.c": body.format(name="func_80101420"),
                                                  "src/ovl/st05/text.c": body.format(name="func_80101330")})
    assert len(hits) == 2 and all("allows only in src/ovl/st05/text.c:func_80101420" in h for h in hits), hits
    assert "PL_BASE_FROM_F09" in fakematch.split_macros("include/")


def test_scoped_split_macro_through_a_wrapper_macro():
    # m7-ps1split2fix r1 review finding 3: a wrapper's replacement list carries the scoped name into any function
    direct = "void other(void) {\n    PL_BASE_FROM_F09(0, 0);\n}\n"
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st06/text.c": direct})
    assert len(hits) == 1 and "other: uses PL_BASE_FROM_F09" in hits[0], hits
    wrapped = "#define OTHER(p, q) PL_BASE_FROM_F09(p, q)\nvoid other(void) {\n    OTHER(0, 0);\n}\n"
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st06/text.c": wrapped})
    assert len(hits) == 1 and "src/ovl/st06/text.c:1: macro OTHER's replacement list uses PL_BASE_FROM_F09" in hits[0], hits
    # the same in the ruled file, an object-like wrapper continued over two lines, and a wrapper in a header: still findings
    cont = "#define OTHER \\\n    PL_BASE_FROM_F09\n"
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st05/text.c": wrapped.replace("other", "func_80101420"),
                                                  "src/ovl/st06/text.c": cont, "include/plwork2.h": cont})
    assert len(hits) == 3 and all("replacement list uses PL_BASE_FROM_F09" in h for h in hits), hits
    # a static inline function in a header is a function like any other
    hits = fakematch.scoped_split_problems(texts={"include/y.h": "static inline u8 *g(PL_WORK *p) { return PL_BASE_FROM_F09(p, 0); }\n"})
    assert len(hits) == 1 and "g: uses PL_BASE_FROM_F09" in hits[0], hits
    # the defining directives: allowed in the registered header only; a mention in a comment is no use
    home = (ROOT / "include/plwork.h").read_text()
    assert fakematch.scoped_split_problems(texts={"include/plwork.h": home}) == []
    hits = fakematch.scoped_split_problems(texts={"include/other.h": "#define PL_BASE_FROM_F09(a, b) (a)\n",
                                                  "src/ovl/st06/text.c": "/* #define W PL_BASE_FROM_F09(1, 2) */\n"})
    assert len(hits) == 1 and "defines PL_BASE_FROM_F09 outside its registered header include/plwork.h" in hits[0], hits
