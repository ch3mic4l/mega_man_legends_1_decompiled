"""tools/fakematch.py: the FAKEMATCH marker (user ruling 2026-11-16)."""
import re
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


def test_narrow_latch_accepts_only_its_narrow_copy_device():
    text = "/* FAKEMATCH(narrow-latch): register-only 0/1 skip (user 2026-11-29 RB1) */\nvoid walk(void) {}\n"
    assert not fakematch.marker_problems(text)
    assert fakematch.marked(text) == {"walk": ["narrow-latch"]}
    assert fakematch.accepted_rules(["narrow-latch"]) == {"D20"}


def test_register_only_height_copy_accepts_marker_and_retains_other_device_checks():
    text = "/* FAKEMATCH(narrow-latch, frame-pad): s16 copy of a signed halfword (2026-11-29 P-Q1) */\nvoid place(void) {}\n"
    assert not fakematch.marker_problems(text)
    assert fakematch.marked(text) == {"place": ["narrow-latch", "frame-pad"]}
    assert fakematch.accepted_rules(["narrow-latch", "frame-pad"]) == fakematch.accepted_rules(["frame-pad"]) | {"D20"}


def test_param_copy_is_allowed_and_accepts_no_devicelint_rule():
    text = ("/* FAKEMATCH(param-copy, edited body): parameter copies set the save order (user 2026-12-03 OF5-Q1 (b)) */\n"
            "void spray(void *pos, u32 count) {}\n")
    assert not fakematch.marker_problems(text)
    assert fakematch.marked(text) == {"spray": ["param-copy"]}
    assert fakematch.edited_marker(text, "spray")
    assert fakematch.accepted_rules(["param-copy"]) == set()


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
    assert fakematch.marker_problems(mark + "void Debug_text_append(char *format) {}\n") == []
    probs = fakematch.marker_problems(mark + "void func_80020000(char *format) {}\n")
    assert len(probs) == 1 and "covers only Debug_text_append" in probs[0][1]


def test_unknown_class_missing_text_and_loose_comments_are_problems():
    assert "unknown" in fakematch.marker_problems("/* FAKEMATCH(style): x */\nvoid f(void) {}\n")[0][1]
    assert "no text" in fakematch.marker_problems("/* FAKEMATCH(D7): */\nvoid f(void) {}\n")[0][1]
    assert "not directly above" in fakematch.marker_problems(MARK + "s32 x;\n")[0][1]
    assert "marker form" in fakematch.marker_problems("void f(void) { /* FAKEMATCH D7 */ }\n")[0][1]
    assert fakematch.marker_problems(MARK + "void f(void) {}\n") == []


def test_registry_rows_by_unit():
    names = fakematch.registry_names('} tests[] = {\n    {"st05_func_A", functest_st05_func_A},\n    {"main_B", t},\n    {"C", t},\n')
    assert names == {"st05_func_A", "main_B", "C"}
    assert fakematch.has_row(names, "src/ovl/st05/title_intro_raid_scenes.c", "func_A")
    assert not fakematch.has_row(names, "src/ovl/st06/area_spawns_and_city_hall_scenes.c", "func_A")
    assert fakematch.has_row(names, "src/main/game.c", "B") and fakematch.has_row(names, "src/logo/logo.c", "C")


def test_ps1exact_shared_registry_rows():
    for unit, func, row in [
        ("st09", "Stg_spawn_pass_class21", "stg_spawn_pass"),
        ("st1a", "Stg_colour_fade_step_alt", "st1a_Stg_colour_fade_step"),
    ]:
        path = f"src/ovl/{unit}/text.c"
        assert fakematch.ps1exact_has_row({row}, path, func)
        assert not fakematch.ps1exact_has_row(set(), path, func)
        assert not fakematch.ps1exact_has_row({row}, "src/ovl/st05/title_intro_raid_scenes.c", func)
        assert not fakematch.ps1exact_has_row({row}, path, func + "_other")
        assert not fakematch.has_row({row}, path, func)


def test_logo_registry_prefix_is_unit_specific():
    assert fakematch.has_row({"logo_Fade"}, "src/logo/logo.c", "Fade")
    assert not fakematch.has_row({"logo_Fade"}, "src/main/game.c", "Fade")
    assert not fakematch.has_row({"main_Fade"}, "src/logo/logo.c", "Fade")


def git(cwd, *args):
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True)


def test_check_range_needs_a_fakematch_function_to_keep_its_functest(tmp_path):
    (tmp_path / "src/ovl/st05").mkdir(parents=True)
    (tmp_path / "src/pc/functest").mkdir(parents=True)
    reg = tmp_path / "src/pc/functest/main.c"
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    assert f"range acceptance config (working tree): {tmp_path}/config/lint_accepted.yaml" in r.stderr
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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


@pytest.mark.parametrize("edit, linked, count, builds", [
    ("PS1_RESIDUE(x); return x + y;", b"same code", 1, True),
    ("PS1_RESIDUE(x); PS1_RESIDUE(y); return x + y;", b"same code", 2, True),
    pytest.param("PS1_RESIDUE(sv.pad); return x + y;", b"same code", 1, True, id="sv-pad"),
    pytest.param("PS1_RESIDUE((sv).pad); return x + y;", b"same code", 1, True, id="grouped-lvalue"),
    pytest.param("PS1_RESIDUE(*(u8 *)(p + 4)); return x + y;", b"same code", 1, True, id="pointer-cast-grouping"),
    pytest.param("PS1_RESIDUE(a[x++]); return x + y;", b"same code", 0, False, id="side-effect-increment"),
    pytest.param("PS1_RESIDUE(a[--x]); return x + y;", b"same code", 0, False, id="side-effect-decrement"),
    pytest.param("PS1_RESIDUE(a[x = y]); return x + y;", b"same code", 0, False, id="side-effect-assignment"),
    pytest.param("PS1_RESIDUE(a[x <<= y]); return x + y;", b"same code", 0, False, id="side-effect-compound-assignment"),
    pytest.param("PS1_RESIDUE(a[slot()]); return x + y;", b"same code", 0, False, id="side-effect-call"),
    pytest.param("PS1_RESIDUE(*tbl[0]()); return x + y;", b"same code", 0, False, id="side-effect-indexed-call"),
    pytest.param("PS1_RESIDUE(*(*fp)()); return x + y;", b"same code", 0, False, id="side-effect-parenthesized-call"),
    ("PS1_RESIDUE(x); return x + y;", b"changed code", 0, True),
    ("PS1_RESIDUE(x); return x + y;", None, 0, True),
    ("OTHER(x); return x + y;", b"same code", 0, False),
    ("PS1_RESIDUE(x); x++; return x + y;", b"same code", 0, False),
    ("PS1_RESIDUE(1); return x + y;", b"same code", 0, False),
    ("PS1_RESIDUE(x); return x;", b"same code", 0, False),
    ("PS1_RESIDUE(x);", b"same code", 0, False),
])
def test_post_promotion_pc_residue_insertion(tmp_path, monkeypatch, edit, linked, count, builds):
    path = "src/ovl/st05/title_intro_raid_scenes.c"
    src = tmp_path / path
    include = '#include "residue.h"\n'
    body = ("int func_A(int x, int y) { struct { int pad; } sv; int a[2]; "
            "typedef unsigned char u8; u8 *p; int *(*tbl[1])(void), *(*fp)(void); "
            "extern int slot(void); return x + y; }\n")
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    (tmp_path / "include/residue.h").write_text(
        "#ifdef VERSION_PC\n#define PS1_RESIDUE(lv) ((lv) = 0)\n"
        "#else\n#define PS1_RESIDUE(lv) ((void)0)\n#endif\n"
        "#define OTHER(lv) PS1_RESIDUE(lv)\n"
    )
    r = _promote(tmp_path, include + WRAP.format(body=body, name="func_A"), include + MARK + body)
    assert r.returncode == 0, r.stdout + r.stderr
    parent = git(tmp_path, "rev-parse", "HEAD").stdout.strip()
    src.write_text(include + MARK + body.replace("return x + y;", edit))
    _commit(tmp_path, "edit promoted definition")
    commit = git(tmp_path, "rev-parse", "HEAD").stdout.strip()
    links = {parent: b"same code", commit: linked}
    calls = []

    def linked_bytes(rev, scope, name):
        assert (scope, name) == ("ovl/st05", "func_A")
        calls.append(rev)
        return links[rev]

    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(fakematch, "linked_function_bytes", linked_bytes)
    notices = []
    findings = fakematch.body_findings(path, "func_A", src.read_text(), commit, notices=notices, base=parent)
    if count:
        assert not findings
        assert notices == [f"func_A: PS1_RESIDUE insertion at {commit[:12]}: {count} statement(s) (identical linked PS1 bytes)"]
    else:
        assert len(findings) == 1 and "differs from the body promoted" in findings[0]
    assert calls == ([parent, commit] if builds else [])


def test_linked_residue_proof_cleans_managed_scratch(tmp_path, monkeypatch):
    monkeypatch.setattr(Path, "home", lambda: tmp_path)
    root = tmp_path / ".cache/mml-tmp/fakematch"
    workdirs = []

    def fail_extract(cmd, **kwargs):
        assert cmd[:3] == ["tar", "-x", "-C"]
        workdir = Path(cmd[3])
        assert workdir.parent == root and workdir.is_dir()
        workdirs.append(workdir)
        raise subprocess.CalledProcessError(1, cmd)

    monkeypatch.setattr(subprocess, "check_output", lambda *args, **kwargs: b"synthetic archive")
    monkeypatch.setattr(subprocess, "run", fail_extract)
    assert fakematch.linked_function_bytes.__wrapped__("HEAD", "ovl/st19", "test_function") is None
    assert len(workdirs) == 1 and not workdirs[0].exists()


def test_residue_insertions_preserve_an_existing_call_and_its_statement():
    def body(text):
        return [(kind, token) for kind, token, _ in fakematch.tokens(text)]

    before = body("void f(int x, int y) { PS1_RESIDUE(y); use(x); }")
    assert fakematch.residue_insertions(before, body(
        "void f(int x, int y) { PS1_RESIDUE(x); PS1_RESIDUE(y); use(x); }"
    )) == 1
    assert fakematch.residue_insertions(before, body(
        "void f(int x, int y) { PS1_RESIDUE(x); PS1_RESIDUE(x); use(x); }"
    )) == 0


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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    # m7-renameproof1 item 4a (NP17F-Q1 option 1): one old name renamed per record. `actor` is a `Rec *` parameter, so its accesses
    # resolve to Rec's own map (these three were refusals while the proof had one map for every header).
    ("proof_per_record_two_new_names", "Rec { int f10; }|Two { int f10; }", "Rec { int count; }|Two { int total; }",
     "actor->f10", "actor->count", PROOF, 0),                    # f10 became count in Rec and total in Two
    ("proof_per_record_new_name_in_another_record", "typedef struct Wrap { int count; } Wrap;\nRec { int f10; }",
     "typedef struct Wrap { int count; } Wrap;\nRec { int count; }", "actor->f10", "actor->count", PROOF, 0),
    ("proof_per_record_old_name_kept_elsewhere", "typedef struct Wrap { int f10; } Wrap;\nRec { int f10; }",
     "typedef struct Wrap { int f10; } Wrap;\nRec { int count; }", "actor->f10", "actor->count", PROOF, 0),
    # The same edit through an access the proof cannot type (get()'s result) is refused when another record holds both names
    # and keeps them apart: the access could name Wrap's other member.
    ("refused_per_record_unresolved_ambiguous", "typedef struct Wrap { int f10; int count; } Wrap;\nRec { int f10; }",
     "typedef struct Wrap { int f10; int count; } Wrap;\nRec { int count; }", "get()->f10", "get()->count", PROOF, 1),
    # ... and through a typed variable of that other record, refused as its own map keeps f10.
    ("refused_per_record_resolved_other_record", "typedef struct Wrap { int f10; int count; } Wrap;\nRec { int f10; }",
     "typedef struct Wrap { int f10; int count; } Wrap;\nRec { int count; }", "((Wrap *)actor)->f10", "((Wrap *)actor)->count",
     PROOF, 1),
    ("refused_rename_not_in_header", "Rec { int f10; int count; }", "Rec { int f10; int count; }", "actor->f10",
     "actor->count", PROOF, 1),
])
def test_rename_only_proof_case_table(tmp_path, case, old_h, new_h, old_use, new_use, subject, status):
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    # P3 (one name in two independent records, renamed in one and kept or renamed otherwise in the other) is proved per record
    # since m7-renameproof1: test_per_record_rename_proof. Its refusal keeps the global proof's reason as the finding text.
    ("fix5_p3_unresolved_access_both_records", SHARED % "f10" + "typedef struct Wrap { int f10; int count; } Wrap;\n",
     SHARED % "count" + "typedef struct Wrap { int f10; int count; } Wrap;\n", "int func_A(void *s) { return ((Shared *)s)->f10 + "
     "(*(Wrap **)s)->f10; }\n", "int func_A(void *s) { return ((Shared *)s)->count + (*(Wrap **)s)->count; }\n",
     "f10 -> count, but f10 is kept in a header (a partial rename)"),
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
    # master's [sym] 8c28b5294 made this rename in the real header (and added its offset assert): rebuild the pad form before it, without
    # that assert line (a plain use of the name, which the proof rightly refuses as a non-declarator rename).
    named = header.read_text()
    assert_line = "STATIC_ASSERT(STG_OFF(StgRec, f386) == 0x386, stgrec_off_f386);\n"
    assert named.count("s8 f386;        /*") == 1 and named.count(assert_line) == 1
    named = named.replace(assert_line, "")
    text = named.replace("s8 f386;        /*", "s8 pad386[0x1]; /*")
    header.write_text(text)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    include = '#include "ovl/stgrec.h"\n'
    body = "int func_A(StgRec *actor) { return actor->%s; }\n"
    before = body % "pad386[0]"
    r = _promote(tmp_path, include + WRAP.format(body=before, name="func_A"), include + MARK + before)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text(named)
    src.write_text(include + MARK + body % "f386")
    _commit(tmp_path, "Name the 0x386 countdown")
    r = _range(tmp_path)
    assert r.returncode == 0 and "pad386[0] -> f386 (include/ovl/stgrec.h)" in r.stdout, r.stdout + r.stderr

def test_rename_split_into_its_own_commit_is_proven(tmp_path):
    # The refusal's advice works: the member insert in one commit (with its body unchanged), the rename alone in the next.
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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


@pytest.mark.parametrize("case", [
    "member", "scalar", "member_and_variable", "member_and_body", "variable", "block_record",
    "pc_collision", "access_twice", "inactive_access",
])
def test_file_scope_member_rename(tmp_path, case):
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    header.write_text("#ifdef VERSION_PC\nstruct Other { int left; };\n#endif\n" if case == "pc_collision" else "/* empty */\n")
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"

    def revision(new):
        field = "right" if new and case != "variable" else "left"
        param = "count" if new and case in {"variable", "member_and_variable"} else "n"
        decl = f"struct Rec {{ int {field}; }};\n"
        if case == "scalar" and not new:
            decl = f"struct Rec {{ int {field}[1]; }};\n"
            field += "[0]"
        head = '#include "rec.h"\n'
        if case == "block_record":
            body = f"int func_A(int {param}) {{ {decl}struct Rec r; return r.{field}; }}\n"
        else:
            head += decl
            op = "-" if new and case == "member_and_body" else "+"
            body = f"int func_A(struct Rec *r, int {param}) {{ return r->{field} {op} {param}; }}\n"
        if case == "access_twice":
            head += "#define TWICE(x) ((x)+(x))\n"
            head += f"int other(struct Rec *r) {{ return TWICE(r->{field}); }}\n"
        if case == "inactive_access":
            head += f"#if 0\nint other(struct Rec *r) {{ return r->{field}; }}\n#endif\n"
        return head, body

    head, body = revision(False)
    promoted = _promote(tmp_path, head + WRAP.format(body=body, name="func_A"), head + MARK + body)
    assert promoted.returncode == 0, promoted.stdout + promoted.stderr
    head, body = revision(True)
    src.write_text(head + MARK + body)
    _commit(tmp_path, "Name the local record member")
    result = _range(tmp_path)
    accepted = case in {"member", "scalar"}
    assert result.returncode == (0 if accepted else 1), result.stdout + result.stderr
    assert ("unit-local rename at" if accepted else "differs from the body promoted") in result.stdout
    if case == "variable":
        assert "no identifier is renamed in a header the unit includes; split the rename" in result.stdout
    if case == "member_and_variable":
        finding, = (line for line in result.stdout.splitlines() if "differs from the body promoted" in line)
        assert finding.endswith("no identifier is renamed in a header the unit includes; split the rename into its own commit")
        assert any("unit-local rename" in line and
                   "`n` -> `count` in src/ovl/st05/title_intro_raid_scenes.c is outside a file-scope member declaration or access" in line
                   for line in result.stdout.splitlines())
    if case == "pc_collision":
        assert "left is still a name in the new unit" in result.stdout and "(PC preprocessor)" in result.stdout
    if case == "access_twice":
        assert "does not land as its own single access" in result.stdout
    if case == "inactive_access":
        assert "source access never reaches either preprocessor view" in result.stdout


def test_post_promotion_shared_type_rename_is_refused(tmp_path):
    # m7-renamefm1fix8: the proof takes member renames only; a typedef rename is refused (it was accepted before).
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/value.h"
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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


@pytest.mark.parametrize("condition, replacement, ps1, pc, suffix, status", [
    ("VERSION_PC", "SET_TAG(x, 8u);", "(x) = (n)", "pc_tag(x, n)", "return x;", 0),
    ("VERSION_PC", "SET_TAG(x, 8u);", "(x) = (n)", "pc_tag(x, (n) + 1u)", "return x;", 1),
    ("VERSION_PC", "SET_TAG(x, 9u);", "(x) = (n)", "pc_tag(x, n)", "return x;", 1),
    ("VERSION_PC", "SET_TAG(x, 8u);", "(x) = (n)", "pc_tag(x, n)", "return x + 1;", 1),
    ("OTHER_BUILD", "SET_TAG(x, 8u);", "(x) = (n)", "pc_tag(x, n)", "return x;", 1),
    ("VERSION_PC", "SET_TAG(x, 8u);", "pc_tag(x, n)", "pc_tag(x, n)", "return x;", 1),
    ("VERSION_PC", "SET_TAG(x, 8u); x++;", "(x) = (n)", "pc_tag(x, n)", "return x;", 1),
    ("VERSION_PC", "SET_TAG(x, 8u);", "(x) = (n)", "(x) = (n)", "return x;", 1),
])
def test_post_promotion_inline_pc_branch_to_macro(tmp_path, condition, replacement, ps1, pc, suffix, status):
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    (tmp_path / "include/tag.h").write_text(
        f"#ifdef VERSION_PC\n#define SET_TAG(x, n) {pc}\n#else\n"
        f"#define SET_TAG(x, n) {ps1}\n#endif\n")
    include = '#include "tag.h"\n'
    body = (f"int func_A(int x) {{\n#ifdef {condition}\n"
            "pc_tag(x, 8u);\n#else\n(x) = (8u);\n#endif\nreturn x;\n}\n")
    _promote(tmp_path, include + WRAP.format(body=body, name="func_A"), include + EDITED_MARK + body)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(include + EDITED_MARK + f"int func_A(int x) {{ {replacement} {suffix} }}\n")
    _commit(tmp_path, "replace inline PC branch with split macro")
    r = _range(tmp_path)
    assert r.returncode == status, r.stdout + r.stderr
    if status == 0:
        assert "inline VERSION_PC -> SET_TAG" in r.stdout


def test_body_check_rejects_a_retroactive_edited_body_marker(tmp_path):
    body = FUNC_A.replace("u8 sel", "s32 sel")
    _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + body)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(MARK + FUNC_A.replace("var_s0", "count"))     # a [sym] naming pass of a local
    _commit(tmp_path, "[sym] names")
    assert _range(tmp_path).returncode == 0, _range(tmp_path).stdout
    # fix6 P3: a member (`rec->f4D`) is a shared-header name; the [sym] exception does not cover it (it needs the whole-unit proof)
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("f4D", "level"))
    _commit(tmp_path, "[sym] member names")
    r = _range(tmp_path)
    assert r.returncode == 1 and "does not cover the member, tag or typedef name(s) f4D" in r.stdout, r.stdout
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("rec->f4C", "rec->f4E"))
    _commit(tmp_path, "[sym] more names")          # a member given another default member name: a change, not a naming pass
    r = _range(tmp_path)
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout
    # the same default-name rename outside a [sym] commit is a change too
    r = _promote(tmp_path / "b", before, MARK + FUNC_A)
    src = tmp_path / "b/src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(MARK + FUNC_A.replace("var_s0", "count"))
    _commit(tmp_path / "b", "[st05] tidy")
    r = _range(tmp_path / "b")
    assert r.returncode == 1 and "body differs" in r.stdout and "count" in r.stdout, r.stdout


# FMLOC-Q1 (a), user 2026-12-07 23:2x: a [sym] naming pass may rename a FAKEMATCH body's NON-default locals and parameters
# (consistent, one-to-one, declared at the same token positions in both revisions, no shadowing, no default name).
LOC_FILE = ("extern s32 Stage_pos;\nextern s32 Stage_other;\n#define LIMIT 4\ntypedef int Count;\nvoid Stg_call(s32 x);\n"
            "void func_B(s32 x);\n")
FUNC_L = ("void func_A(StgRec *rec, s32 mode) {\n    u8 sel = rec->state;\n    s32 n, k;\n\n    n = sel + mode;\n    k = n + 1;\n"
          "    if (k) {\n        s32 i = k * 2;\n        rec->state = i;\n    }\n    rec->level = k + Stage_pos;\n    func_B(k);\n}\n")


def _loc_repo(tmp_path, new_body, subject="[sym] names", marker=MARK, context=True, head=LOC_FILE, base=FUNC_L):
    # m7-fmloc1fix1: `context` gives the repo the build configuration both preprocessors need, so an accepted rename is proved on
    # the PS1 and PC preprocessed definitions (without it the unit does not preprocess and the rename is refused: fail closed)
    if context:
        _overlay_cpp_config(tmp_path)
        (tmp_path / "include").mkdir(exist_ok=True)     # cpp_tree archives include/: it must hold a tracked file
        (tmp_path / "include/loc.h").write_text("/* the fmloc tests' include directory */\n")
    _promote(tmp_path, head + WRAP.format(body=base, name="func_A"), head + MARK + base)
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").write_text(head + marker + new_body)
    _commit(tmp_path, subject)
    return _range(tmp_path)


def _swap(text, a, b):
    return re.sub(rf"\b({a}|{b})\b", lambda m: b if m[1] == a else a, text)


@pytest.mark.parametrize("case, new_body", [
    ("local", re.sub(r"\bsel\b", "level_byte", FUNC_L)),
    ("parameter", re.sub(r"\bmode\b", "phase", FUNC_L)),
    ("block local", re.sub(r"\bi\b", "doubled", FUNC_L)),
    ("two locals swapped", _swap(FUNC_L, "n", "k")),
    ("several at once", re.sub(r"\bn\b", "sum", re.sub(r"\bsel\b", "level_byte", re.sub(r"\bmode\b", "phase", FUNC_L)))),
])
def test_fmloc_sym_rename_of_a_local_or_parameter_is_accepted(tmp_path, case, new_body):
    assert new_body != FUNC_L
    r = _loc_repo(tmp_path, new_body)
    assert r.returncode == 0, case + "\n" + r.stdout + r.stderr


def test_fmloc_marker_naming_the_new_local_is_accepted(tmp_path):
    # the marker text is not compared to the body: after the rename, a marker that names the new local passes (the choice: accept,
    # a stale old name is not reported); the marker is edited in its own commit (a commit editing marker and body together stays a
    # finding of the marker-body rule)
    body = re.sub(r"\bsel\b", "level_byte", FUNC_L)
    assert _loc_repo(tmp_path, body).returncode == 0
    marker = MARK.replace("a pointer held across a call", "`level_byte` held across a call")
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").write_text(LOC_FILE + marker + body)
    _commit(tmp_path, "[sym] marker names the local")
    r = _range(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


@pytest.mark.parametrize("case, new_body", [
    ("shadows a global", re.sub(r"\bsel\b", "Stage_other", FUNC_L)),
    ("shadows a macro", re.sub(r"\bsel\b", "LIMIT", FUNC_L)),
    ("shadows a type", re.sub(r"\bsel\b", "Count", FUNC_L)),
    ("shadows a function", re.sub(r"\bsel\b", "Stg_call", FUNC_L)),
    ("collides with another local", re.sub(r"\bsel\b", "n", FUNC_L)),
    ("collides with a used global", re.sub(r"\bsel\b", "Stage_pos", FUNC_L)),
    ("global without proof", FUNC_L.replace("Stage_pos", "Stage_sel")),
    ("field", FUNC_L.replace("rec->state", "rec->mode_byte")),
    ("type", FUNC_L.replace("StgRec", "StgRecord")),
    ("callee without proof", FUNC_L.replace("func_B", "Stg_call")),
    ("inconsistent", FUNC_L.replace("n = sel + mode", "n = level_byte + mode")),
    ("rename with a token change", re.sub(r"\bsel\b", "level_byte", FUNC_L).replace("n + 1", "n + 2")),
    ("into a default name", re.sub(r"\bsel\b", "temp_v0", FUNC_L)),
    ("into a keyword", re.sub(r"\bsel\b", "int", FUNC_L)),
])
def test_fmloc_sym_rename_negatives_stay_findings(tmp_path, case, new_body):
    assert new_body != FUNC_L
    r = _loc_repo(tmp_path, new_body)
    assert r.returncode == 1 and "body differs" in r.stdout, case + "\n" + r.stdout + r.stderr


# m7-fmloc1fix1 (review P2 of m7-fmloc1): a reference a macro expansion brings in must follow the local map too. `READ_N()` reads
# `n`; after a swap of `n` and `k` the raw bodies are consistent, but the unchanged macro now reads the other local.
MACRO_HEAD = LOC_FILE + "#define READ_N() n\n"
MACRO_FUNC = FUNC_L.replace("rec->level = k + Stage_pos;", "rec->level = READ_N() + Stage_pos;")


def test_fmloc_swap_captured_by_a_macro_is_a_finding(tmp_path):
    assert MACRO_FUNC != FUNC_L
    r = _loc_repo(tmp_path, _swap(MACRO_FUNC, "n", "k"), head=MACRO_HEAD, base=MACRO_FUNC)
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout + r.stderr


def test_fmloc_rename_a_macro_does_not_reach_is_accepted_beside_it(tmp_path):
    # the control: the same unit, a local the macro does not name, renamed; both preprocessed views follow the map
    r = _loc_repo(tmp_path, re.sub(r"\bsel\b", "level_byte", MACRO_FUNC), head=MACRO_HEAD, base=MACRO_FUNC)
    assert r.returncode == 0, r.stdout + r.stderr


@pytest.mark.parametrize("case, context, head", [
    ("no build configuration", False, LOC_FILE),
    ("PS1 view does not preprocess", True, LOC_FILE + "#ifndef VERSION_PC\n#error PS1 view fails\n#endif\n"),
    ("PC view does not preprocess", True, LOC_FILE + "#ifdef VERSION_PC\n#error PC view fails\n#endif\n"),
])
def test_fmloc_rename_without_a_preprocessed_definition_is_a_finding(tmp_path, case, context, head):
    # fail closed: a unit either preprocessor cannot read admits no local rename (the raw bodies alone never do)
    r = _loc_repo(tmp_path, _swap(FUNC_L, "n", "k"), context=context, head=head)
    assert r.returncode == 1 and "body differs" in r.stdout, case + "\n" + r.stdout + r.stderr


# m7-lintrename1 (class (b), st0b Stg_turn_z_variant_update at 58539e3f9028): a default-named parameter renamed to a name that is a
# member elsewhere in the unit (libgpu's RECT `h`) gets the non-default local's proof as a second chance: its own preprocessed
# definition and the token-for-token map. A macro in the body that reads the member `h` still refuses it.
RECT_HEAD = LOC_FILE + "typedef struct RECT { s16 x, y, w, h; } RECT;\n"
FUNC_D = FUNC_L.replace("StgRec *rec", "StgRec *arg0").replace("rec->", "arg0->")
H_HEAD = RECT_HEAD + "#define H_OF(p) (((RECT *)(p))->h)\n"
FUNC_DH = FUNC_D.replace("k = n + 1;", "k = n + H_OF(arg0);")


def test_default_param_renamed_to_a_unit_member_spelling_is_accepted(tmp_path):
    assert "arg0" in FUNC_D and "rec" not in FUNC_D.replace("StgRec", "")
    r = _loc_repo(tmp_path, re.sub(r"\barg0\b", "h", FUNC_D), head=RECT_HEAD, base=FUNC_D)
    assert r.returncode == 0, r.stdout + r.stderr


@pytest.mark.parametrize("case, head, base, new_body", [
    ("a macro in the body reads the member", H_HEAD, FUNC_DH, re.sub(r"\barg0\b", "h", FUNC_DH)),
    ("the body accesses the member", RECT_HEAD, FUNC_D.replace("arg0->level", "((RECT *)arg0)->h"),
     re.sub(r"\barg0\b", "h", FUNC_D.replace("arg0->level", "((RECT *)arg0)->h"))),
    ("renamed with a token change", RECT_HEAD, FUNC_D, re.sub(r"\barg0\b", "h", FUNC_D).replace("n + 1", "n + 2")),
    ("not a declared parameter", RECT_HEAD, FUNC_D, FUNC_D.replace("Stage_pos", "h")),
])
def test_default_param_renamed_to_a_unit_member_spelling_negatives(tmp_path, case, head, base, new_body):
    r = _loc_repo(tmp_path, new_body, head=head, base=base)
    assert r.returncode == 1 and "body differs" in r.stdout, case + "\n" + r.stdout + r.stderr


def test_default_param_rename_in_a_unit_that_does_not_preprocess_keeps_the_old_verdict(tmp_path):
    # the second chance needs both preprocessed definitions; without them the default-name exception judges as before (no member
    # `h` can be seen, so the rename is admitted): the change adds no refusal where none was
    r = _loc_repo(tmp_path, re.sub(r"\barg0\b", "h", FUNC_D), head=RECT_HEAD, base=FUNC_D, context=False)
    assert r.returncode == 0, r.stdout + r.stderr


def test_fmloc_preprocessed_map_kept():
    def toks(text):
        return [(k, t) for k, t in fakematch.flat_tokens(text) if k != "eol"]
    swap = {"n": "k", "k": "n"}
    assert fakematch.preprocessed_map_kept(swap, toks("x = n + k;"), toks("x = k + n;"))
    assert not fakematch.preprocessed_map_kept(swap, toks("x = n + k;"), toks("x = n + n;"))     # a macro's `n` kept
    assert not fakematch.preprocessed_map_kept({"sel": "lvl"}, toks("x = lvl;"), toks("x = lvl;"))  # new name already read
    assert not fakematch.preprocessed_map_kept(swap, toks("x = n;"), toks("x = k + 1;"))
    assert not fakematch.preprocessed_map_kept(swap, None, toks("x;"))


def test_fmloc_assembler_include_is_no_c_scope(tmp_path):
    # m7-fmloc1: include/gte_macros.inc's `.macro mvmva sf, mx, v, cv, lm` lexes like a file-scope `v`; only C headers are scope
    (tmp_path / "include").mkdir(parents=True)
    (tmp_path / "include/macros.inc").write_text(".macro mvmva sf, mx, sel, cv, lm\n.endm\n")
    r = _loc_repo(tmp_path, re.sub(r"\bsel\b", "level_byte", FUNC_L))
    assert r.returncode == 0, r.stdout + r.stderr


def test_fmloc_local_rename_outside_a_sym_commit_is_a_change(tmp_path):
    r = _loc_repo(tmp_path, re.sub(r"\bsel\b", "level_byte", FUNC_L), subject="[st05] tidy")
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout


def test_fmloc_local_declarations_reader():
    text = ("void f(u8 *rec, s32 flags, void (*cb)(int, int)) {\n    u32 id[8];\n    struct { s16 x, y; } sxy[3];\n"
            "    POLY_FT4 *p;\n    s32 shift, depth = 1, *q;\n    unsigned int u;\n    extern s32 Glob;\n    s32 (*fp)(void);\n"
            "    s32 after;\n    shift = 2;\n    if (flags) {\n        s32 i = PS1_GET(rec + 2) & 0x3F;\n        u32 sn = (T[i] * 2) >> 12;\n"
            "        i = sn;\n    }\n}\n")
    defn = fakematch.definitions(text)["f"][0][0]
    got = fakematch.local_declarations(defn)
    # the function-pointer parameter and local, the block extern and everything after the unparsed declaration are not attributed
    assert set(got) == {"rec", "flags", "id", "sxy", "p", "shift", "depth", "q", "u", "i", "sn"}, got
    assert all(defn[k][1] == name for name, at in got.items() for k in at)
    assert "x" not in got and "Glob" not in got and "cb" not in got and "fp" not in got and "after" not in got


CALLS = ("void func_80102222(void) {}\nvoid func_80103333(void) {}\n")
FUNC_C = "void func_A(void) {\n    func_80102222();\n}\n"


def test_body_check_flags_a_call_target_swapped_at_promotion(tmp_path):
    # review #2: a one-to-one token substitution at the promotion is no rename: the promotion is compared exactly
    r = _promote(tmp_path, CALLS + WRAP.format(body=FUNC_C, name="func_A"),
                 CALLS + MARK + FUNC_C.replace("func_80102222", "func_80103333"))
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs" in r.stdout and "func_80102222" in r.stdout, r.stdout
    # and in a later [sym] commit: a default name is no name a naming pass gives
    _promote(tmp_path / "b", CALLS + WRAP.format(body=FUNC_C, name="func_A"), CALLS + MARK + FUNC_C)
    (tmp_path / "b/src/ovl/st05/title_intro_raid_scenes.c").write_text(CALLS + MARK + FUNC_C.replace("func_80102222", "func_80103333"))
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
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").unlink()
    (tmp_path / "src/ovl/st05/text_80101234.c").write_text(MARK + FUNC_A.replace("func_A", "Stg_thing"))
    _write(tmp_path, {}, {"st05": [("Stg_thing", 0x80101234)]})     # m7-fmscope1fix2 #1: the own rename's scoped row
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


def _bad_promotion(tmp_path):
    """A repo whose promotion changed a declaration (a body-check finding), committed before the range under test."""
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("u8 sel", "s32 sel"))
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs" in r.stdout, r.stdout + r.stderr


def test_range_body_check_skips_bodies_the_range_leaves_alone(tmp_path):
    # m7-fmrange1: a range with no C change (docs, tools) reports nothing about an old body; --all-bodies keeps the old walk.
    _bad_promotion(tmp_path)
    (tmp_path / "docs").mkdir()
    (tmp_path / "docs/notes.md").write_text("a note\n")
    (tmp_path / "tools").mkdir()
    (tmp_path / "tools/other.py").write_text("print(1)\n")
    _commit(tmp_path, "[docs] notes and a tool")
    r = _range(tmp_path)
    assert r.returncode == 0 and "body differs" not in r.stdout, r.stdout + r.stderr
    assert "body check: 0 of 1 FAKEMATCH function(s) judged (the ones the range adds or changes)" in r.stderr, r.stderr
    assert "rule file" not in r.stdout
    a = _check(tmp_path, "--range", "HEAD~1", "--all-bodies")
    assert a.returncode == 1 and "func_A: FAKEMATCH body differs" in a.stdout, a.stdout + a.stderr
    assert "body check: 1 of 1 FAKEMATCH function(s) judged (every marked function (--all-bodies))" in a.stderr, a.stderr


def test_range_body_check_skips_a_sibling_edit_in_the_same_file(tmp_path):
    # An edit to another function of the same file leaves the marked body alone: still not judged.
    _bad_promotion(tmp_path)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(src.read_text() + "void func_B(void) { }\n")
    _commit(tmp_path, "add func_B")
    r = _range(tmp_path)
    assert r.returncode == 0 and "body check: 0 of 1" in r.stderr, r.stdout + r.stderr


def test_range_body_check_still_judges_a_body_the_range_changes(tmp_path):
    # A clean promotion, then a range that edits the marked body: the walk runs and reports it.
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A)
    assert r.returncode == 0, r.stdout + r.stderr
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(MARK + FUNC_A.replace("sel + 1", "sel + 2"))
    _commit(tmp_path, "edit the body")
    r = _range(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs" in r.stdout, r.stdout + r.stderr
    assert "body check: 1 of 1" in r.stderr, r.stderr


def test_range_body_check_judges_a_marker_only_change(tmp_path):
    # The body unchanged but its marker edited (here: `edited body` added after the fact): judged, and the walk refuses it.
    _bad_promotion(tmp_path)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(src.read_text().replace(MARK, EDITED_MARK))
    _commit(tmp_path, "add the modifier")
    r = _range(tmp_path)
    assert "body check: 1 of 1" in r.stderr and r.returncode == 1, r.stdout + r.stderr


def test_range_names_a_changed_rule_file_without_a_finding(tmp_path):
    _bad_promotion(tmp_path)
    (tmp_path / "config").mkdir()
    (tmp_path / "config/lint_accepted.yaml").write_text("accepted: []\n")
    _commit(tmp_path, "[tools] accepted list")
    r = _range(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr
    assert ("fakematch: note: the range changes rule file(s) config/lint_accepted.yaml; unchanged FAKEMATCH bodies are not "
            "re-judged in range mode") in r.stdout, r.stdout


def test_whole_tree_check_is_unchanged_by_the_range_scope(tmp_path):
    # make hygiene's call: no body check, no scope line, the same result before and after a docs-only commit; --all-bodies needs
    # a range.
    _bad_promotion(tmp_path)
    before = _check(tmp_path)
    (tmp_path / "notes.md").write_text("x\n")
    _commit(tmp_path, "[docs] x")
    after = _check(tmp_path)
    assert before.returncode == after.returncode == 0 and before.stdout == after.stdout, before.stdout + after.stdout
    assert "body check: range mode only" in after.stderr and "FAKEMATCH function(s) judged" not in after.stderr
    assert _check(tmp_path, "--all-bodies").returncode == 2


@pytest.mark.parametrize("case, unit, func, shows", [
    ("fakematch1_st13", "st13", "func_80109BEC", "u8 sel"),           # m7-fakematch1 r1 review #2: `u8 sel` -> `s32 sel`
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
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").write_text(MARK + FUNC_A)
    _commit(tmp_path, "[st05] restore")
    r = _range(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH body differs from the FUNCTIONAL body" in r.stdout and "s32 sel" in r.stdout, r.stdout
    # a later drift after a clean promotion is named as such
    _promote(tmp_path / "b", WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A)
    (tmp_path / "b/src/ovl/st05/title_intro_raid_scenes.c").write_text(MARK + FUNC_A.replace("sel + 1", "sel + 2"))
    _commit(tmp_path / "b", "[st05] edit")
    r = _range(tmp_path / "b")
    assert r.returncode == 1 and "differs from the body promoted in" in r.stdout, r.stdout


def test_body_check_catches_the_st13_case_restored_later(tmp_path):
    # simulates a changed promotion with the st13 Stg_near_mode2_pick fixtures (`u8 sel` -> `s32 sel` at promotion, restored later);
    # the real e43515519 promoted `u8 sel` unchanged, 1cc0d5ab0 changed it later and 1cca7a5f8 restored it
    functional = (FIX / "fakematch1_st13_functional.c").read_text()
    promoted = (FIX / "fakematch1_st13_promoted.c").read_text()
    _promote(tmp_path, functional, promoted, unit="st13", name="func_80109BEC")
    src = tmp_path / "src/ovl/st13/stage_entry_and_ruins_foes.c"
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
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(EXTERNS + MARK + FUNC_C.replace("func_80102222", "StageOther"))
    _commit(tmp_path, "[sym] names")
    r = _range(tmp_path)
    assert r.returncode == 1 and "body differs" in r.stdout and "func_80102222" in r.stdout, r.stdout
    # the callee declared in a header (outside the unit) is the same case
    _promote(tmp_path / "h", EXTERNS + WRAP.format(body=FUNC_C, name="func_A"), EXTERNS + MARK + FUNC_C)
    (tmp_path / "h/include").mkdir()
    (tmp_path / "h/include/stage.h").write_text("void Stage_run(void);\n")
    _commit(tmp_path / "h", "[st05] header")
    (tmp_path / "h/src/ovl/st05/title_intro_raid_scenes.c").write_text(EXTERNS + MARK + FUNC_C.replace("func_80102222", "Stage_run"))
    _commit(tmp_path / "h", "[sym] names")
    assert _range(tmp_path / "h").returncode == 1
    # the rename the [sym] commit records (the old extern gone, the new one in, the new name's symbol row at the old address:
    # m7-fmscope1fix #2) is a naming pass
    _promote(tmp_path / "b", EXTERNS + WRAP.format(body=FUNC_C, name="func_A"), EXTERNS + MARK + FUNC_C)
    (tmp_path / "b/src/ovl/st05/title_intro_raid_scenes.c").write_text((EXTERNS + MARK + FUNC_C).replace("func_80102222", "Stage_init"))
    _write(tmp_path / "b", {}, {"st05": [("Stage_init", 0x80102222)]})
    _commit(tmp_path / "b", "[sym] names")
    r = _range(tmp_path / "b")
    assert r.returncode == 0, r.stdout + r.stderr


def test_preprocessed_row_reuses_tokens_with_the_same_location():
    row = "int x;"
    parsed = fakematch._preprocessed_row(row, "a.h", 2)
    assert parsed is fakematch._preprocessed_row(row, "a.h", 2)
    for path, line in (("a.h", 3), ("b.h", 2)):
        assert fakematch._preprocessed_row(row, path, line)[0][1] == ("id", "x", path, line)
    assert fakematch._preprocessed_row("#define ID(x) x", "a.h", 2) == ((), ("ID", (("x",), ("x",))))
    assert fakematch._preprocessed_row("#undef ID", "a.h", 2) == ((), None)


def test_declaration_search_reuses_immutable_revision_and_visible_scope(monkeypatch):
    calls = []
    monkeypatch.setattr(fakematch, "git_lines", lambda *args: calls.append(args) or [])
    commit = "b" * 40
    for path in ("src/ovl/st01/a.c", "src/ovl/st01/b.c", "src/ovl/st02/a.c"):
        assert not fakematch.declared_at(commit, path, "", "candidate")
    assert len(calls) == 2
    assert calls[0][-3:] == ("src/main", "src/ovl/st01", "include")
    assert calls[1][-3:] == ("src/main", "src/ovl/st02", "include")
    for _ in range(2):
        assert not fakematch.declared_at("HEAD", "misc.c", "", "candidate")
    assert len(calls) == 4 and calls[-1][-4:] == (*fakematch.SOURCE_DIRS, "include")


def test_splice_preserves_physical_lines_through_lf_and_crlf():
    assert fakematch._splice("a\\\n\\\r\nb\r\nc\\") == ("ab\r\nc\\", [1, 3, 3, 3, 4, 4, 4])
    assert fakematch._splice("") == ("", [1])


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
    for r3 in ("scalar-extern", "bound-overrun", "overlap", "narrow-param", "unprototyped-args"):
        probs = fakematch.marker_problems(f"/* FAKEMATCH({r3}): x (refused) */\nvoid f(void) {{}}\n")
        assert len(probs) == 1 and "excluded" in probs[0][1] and "ps1-split" not in probs[0][1]   # R3: still refused
    # incompatible-call (R3) is open for main Map_trigger_lookup's one call (user 2026-12-04 MC-Q2) and st02
    # Stg_init_sequence_actor_cd's one call (user 2026-12-12 PROMO-F138-Q1 (a)) alone: any other function is a finding
    probs = fakematch.marker_problems("/* FAKEMATCH(incompatible-call): x (refused) */\nvoid f(void) {}\n")
    assert len(probs) == 1 and "covers only Map_trigger_lookup, Stg_init_sequence_actor_cd, not f" in probs[0][1], probs


def test_incompatible_call_is_one_call_of_map_trigger_lookup():
    # MC-Q2 (user 2026-12-04): FAKEMATCH(incompatible-call) on Map_trigger_lookup, with exactly one PS1_CALL_STALE_ARG in its body
    mark = "/* FAKEMATCH(incompatible-call, edited body): one-argument box test (MC-Q2 2026-12-04) */\n"
    call = "    if (PS1_CALL_STALE_ARG(BoxTestFn1, BoxTestFn, Map_box_tests[0], box, SCRATCHPAD(0xC0)) == 0) { return 0; }\n"
    body = "s32 Map_trigger_lookup(u8 *rec, u32 vec, Stg_hit *out) {{\n    s16 box[6];\n{calls}    return 1;\n}}\n"
    assert fakematch.marker_problems(mark + body.format(calls=call)) == []
    for calls, got in (("", 0), (call + call, 2)):
        probs = fakematch.marker_problems(mark + body.format(calls=calls))
        assert len(probs) == 1 and f"covers 1 use of PS1_CALL_STALE_ARG in Map_trigger_lookup, the body has {got}" in probs[0][1], probs
    assert "incompatible-call" in fakematch.ALLOWED and "incompatible-call" not in fakematch.EXCLUDED
    assert fakematch.accepted_rules(["incompatible-call"]) == set()


def test_incompatible_call_is_one_extra_arg_call_of_stg_init_sequence_actor_cd():
    # PROMO-F138-Q1 (a) (user 2026-12-12): FAKEMATCH(incompatible-call) on st02 Stg_init_sequence_actor_cd, with exactly one
    # PS1_CALL_EXTRA_ARG in its body; PS1_CALL_STALE_ARG does not count there, and the macro stays out of every other function
    mark = "/* FAKEMATCH(incompatible-call, edited body): a2 = 0 added (PROMO-F138-Q1 2026-12-12) */\n"
    call = ("    PS1_CALL_EXTRA_ARG(RegisterFn3, PS1_FN_ADDR(Table_lookup_entry_stage), (u8 *)h, NULL, 0, "
            "PC_HOOK(stage_entry_register, h));\n")
    stale = "    PS1_CALL_STALE_ARG(BoxTestFn1, BoxTestFn, Map_box_tests[0], box, SCRATCHPAD(0xC0));\n"
    body = "void Stg_init_sequence_actor_cd(StgRec *h) {{\n{calls}    h->f08 += 1;\n}}\n"
    assert fakematch.marker_problems(mark + body.format(calls=call)) == []
    for calls, got in (("", 0), (call + call, 2), (stale, 0)):
        probs = fakematch.marker_problems(mark + body.format(calls=calls))
        assert len(probs) == 1 and (f"covers 1 use of PS1_CALL_EXTRA_ARG in Stg_init_sequence_actor_cd, the body has {got}"
                                    in probs[0][1]), probs
    # the class on Map_trigger_lookup still counts PS1_CALL_STALE_ARG alone
    mlt = "s32 Map_trigger_lookup(u8 *rec) {{\n{calls}    return 1;\n}}\n"
    probs = fakematch.marker_problems(mark + mlt.format(calls=call))
    assert len(probs) == 1 and "covers 1 use of PS1_CALL_STALE_ARG in Map_trigger_lookup, the body has 0" in probs[0][1], probs
    path = "src/ovl/st02/opening_flight_scene.c"
    assert fakematch.scoped_split_problems(texts={path: body.format(calls=call)}) == []
    other = "void St02_init_flight_motion_object(StgRec *h) {{\n{calls}}}\n"
    hits = fakematch.scoped_split_problems(texts={path: other.format(calls=call),
                                                  "src/ovl/st03/area_spawns_and_forest_scenes.c": body.format(calls=call)})
    assert len(hits) == 2 and all("uses PS1_CALL_EXTRA_ARG, which the ruling allows only in" in h for h in hits), hits
    assert "PS1_CALL_EXTRA_ARG" in set(fakematch.split_macros("include/"))


def test_column_view_is_scoped_to_moji_build_window_prims():
    # F091-Q1 (b) (user 2026-12-08): row views of one table at its own relocation targets, main Moji_build_window_prims alone
    mark = ("/* FAKEMATCH(column-view, edited body): gradient columns 1 and 2 through Moji_window_gradients_col1 and Moji_window_gradients_col2 declared u8 [][4] "
            "(F091-Q1 (b), user 2026-12-08) */\n")
    assert fakematch.marker_problems(mark + "void Moji_build_window_prims(MojiSlot *slot, s32 colour) {}\n") == []
    assert fakematch.marked(mark + "void Moji_build_window_prims(MojiSlot *slot, s32 colour) {}\n") == {
        "Moji_build_window_prims": ["column-view"]}
    probs = fakematch.marker_problems(mark + "void Moji_draw_window_background(MojiSlot *r) {}\n")
    assert len(probs) == 1 and "covers only Moji_build_window_prims, not Moji_draw_window_background" in probs[0][1], probs
    assert "column-view" in fakematch.ALLOWED and "column-view" not in fakematch.EXCLUDED
    assert fakematch.accepted_rules(["column-view"]) == set()


def test_split_sign_extend_is_scoped_to_st05_gate():
    path = "src/ovl/st05/trial_opening.c"
    code = ("/* FAKEMATCH(split-sign-extend): separate shifts and the signed X sample keep the original scheduling */\n"
            "u8 St05_test_gate_crossed(StgRec *trial) {\n    return 0;\n}\n")
    assert fakematch.marked(code) == {"St05_test_gate_crossed": ["split-sign-extend"]}
    assert fakematch.marker_problems(code, path) == []
    assert fakematch.accepted_rules(["split-sign-extend"]) == set()
    for other in ("src/ovl/st06/text_8012B314.c", "src/ovl/st05/title_intro_raid_scenes.c", "src/main/game.c", None):
        probs = fakematch.marker_problems(code, other)
        assert len(probs) == 1 and f"covers St05_test_gate_crossed only in {path}" in probs[0][1], probs
    probs = fakematch.marker_problems(code.replace("St05_test_gate_crossed", "Other"), path)
    assert len(probs) == 1 and "covers only St05_test_gate_crossed, not Other" in probs[0][1], probs


SELF_ASSIGN_FILES = ("src/ovl/st0a/woods_boss.c", "src/ovl/st0c/turning_and_leashed_actors.c", "src/ovl/st10/npcs_and_shooters.c",
                     "src/ovl/st11/npcs_and_shooters.c")
# The same function name in a file the ruling does not name: another overlay, main, a sibling file of an authorized overlay.
SELF_ASSIGN_ELSEWHERE = ("src/ovl/st02/text_80108794.c", "src/ovl/st0b/text_80105868.c", "src/main/game_80020000.c",
                         "src/ovl/st0a/woods_scenes_and_hopper.c")


def test_self_assign_is_scoped_to_stg_launch_from_third_point():
    # RULES-Q1 (a) (user 2026-12-13): the rotation copied onto itself after the last call, the four overlay copies only:
    # the exact (file, function) pairs (m7-selfassign1fix1), so the same name in another overlay or in main is refused.
    mark = ("/* FAKEMATCH(self-assign): the rotation copied onto itself after the last call keeps the record in s0 (RULES-Q1 (a), "
            "user 2026-12-13) */\n")
    body = "void Stg_launch_from_third_point(StgRec *rec) {\n    ((StgMove *)rec)->rot = ((StgMove *)rec)->rot;\n}\n"
    for path in SELF_ASSIGN_FILES:
        assert fakematch.marker_problems(mark + body, path) == [], path
        assert fakematch.marker_problems(mark + body, "./" + path) == [], path
        assert fakematch.marker_problems(mark + body, str(Path(fakematch.__file__).resolve().parents[1] / path)) == [], path
    assert fakematch.marked(mark + body) == {"Stg_launch_from_third_point": ["self-assign"]}
    for path in SELF_ASSIGN_ELSEWHERE + (None,):
        probs = fakematch.marker_problems(mark + body, path)
        assert len(probs) == 1 and "covers Stg_launch_from_third_point only in src/ovl/st0a/woods_boss.c" in probs[0][1], probs
        assert (path or "a file the check does not name") in probs[0][1], probs
    for other in ("Stg_launch_from_second_point", "func_80108794"):
        probs = fakematch.marker_problems(mark + body.replace("Stg_launch_from_third_point", other), SELF_ASSIGN_FILES[0])
        assert len(probs) == 1 and f"covers only Stg_launch_from_third_point, not {other}" in probs[0][1], probs
    assert "self-assign" in fakematch.ALLOWED and "self-assign" not in fakematch.EXCLUDED
    assert fakematch.accepted_rules(["self-assign"]) == {"D2"}


def test_mapcoll_split_macros_are_scoped():
    # MC-Q1/MC-Q2 (user 2026-12-04): PS1_COPY_OVERLAP in the five map probes, PS1_CALL_STALE_ARG in Map_trigger_lookup alone;
    # F069-Q1 (a) (user 2026-12-07): PS1_COPY_OVERLAP also in Map_ground_height (a sixth probe), not in other functions of the file
    path = "src/main/collide_moji_hud.c"
    cp = "s32 {name}(u8 *pos) {{\n    PS1_COPY_OVERLAP((Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)), (Bytes8 *)pos);\n    return 0;\n}}\n"
    for name in ("Map_probe_move_blocked", "Map_probe_floor", "Map_probe_ceiling", "Map_wall_probe", "Map_probe_trigger_part",
                 "Map_ground_height"):
        assert fakematch.scoped_split_problems(texts={path: cp.format(name=name)}) == [], name
    hits = fakematch.scoped_split_problems(texts={path: cp.format(name="Map_collide_move"),
                                                  "src/main/game_80010000.c": cp.format(name="Map_probe_floor")})
    assert len(hits) == 2 and all("uses PS1_COPY_OVERLAP, which the ruling allows only in" in h for h in hits), hits
    # F066-Q1 (a) (user 2026-12-05): Effect_scale_start's two child-position copies, in its own file only
    fx = "void {name}(u8 *rec) {{\n    PS1_COPY_OVERLAP((Bytes8 *)(rec + 0x38), (Bytes8 *)rec);\n}}\n"
    assert fakematch.scoped_split_problems(texts={"src/main/effect_scale_radial.c": fx.format(name="Effect_scale_start")}) == []
    hits = fakematch.scoped_split_problems(texts={"src/main/effect_scale_radial.c": fx.format(name="Effect_scale_spray_init"),
                                                  path: fx.format(name="Effect_scale_start")})
    assert len(hits) == 2 and all("uses PS1_COPY_OVERLAP, which the ruling allows only in" in h for h in hits), hits
    st = "s32 {name}(s16 *box) {{\n    return PS1_CALL_STALE_ARG(BoxTestFn1, BoxTestFn, Map_box_tests[0], box, SCRATCHPAD(0xC0));\n}}\n"
    assert fakematch.scoped_split_problems(texts={path: st.format(name="Map_trigger_lookup")}) == []
    hits = fakematch.scoped_split_problems(texts={path: st.format(name="Map_collide_move")})
    assert len(hits) == 1 and "Map_collide_move: uses PS1_CALL_STALE_ARG" in hits[0], hits
    assert {"PS1_COPY_OVERLAP", "PS1_CALL_STALE_ARG"} <= set(fakematch.split_macros("include/"))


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
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").write_text(REC + SPLIT_MARK + "void func_8010F9F4(StgRec *rec) {\n"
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


@pytest.mark.parametrize("output", [
    "    RotMatrixYXZ(&gate->rot, (MATRIX *)((u8 *)rec + 0x18));\n",
    "    MATRIX *mat = (MATRIX *)((u8 *)rec + 0x18);\n    mat->m[0][0] = 0x1000;\n    RotMatrixYXZ(&gate->rot, mat);\n",
])
def test_split_rotation_output_uses_the_typed_matrix(tmp_path, output):
    body = (output +
            "    rec->f40 = T_GET_WORD(rec->f44, rec->f46);\n")
    _, src = _split_repo(tmp_path, body.replace("(MATRIX *)((u8 *)rec + 0x18)", "&rec->view.m"))
    _commit(tmp_path, "typed matrix")
    src.write_text(src.read_text().replace("&rec->view.m", "(MATRIX *)((u8 *)rec + 0x18)"))
    _commit(tmp_path, "raw output argument")
    command = [sys.executable, str(ROOT / "tools/devicelint.py"), "--range", "HEAD~1", "HEAD"]
    result = subprocess.run(command, cwd=tmp_path, capture_output=True, text=True)
    assert result.returncode == 1 and "pointer cast over a byte offset" in result.stdout, result.stdout

    src.write_text(src.read_text().replace("(MATRIX *)((u8 *)rec + 0x18)", "&rec->view.m"))
    _commit(tmp_path, "use typed output")
    result = subprocess.run(command, cwd=tmp_path, capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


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
    # m7-ps1split2fix Q3 (user 2026-11-20 09:35): PL_BASE_FROM_F09 is registered for st05 St05_finish_title_player_handoff alone
    body = "void {name}(StgRec *rec) {{\n    func_80042314(PL_BASE_FROM_F09((PL_WORK *)D_800B51B0, mode));\n}}\n"
    assert fakematch.scoped_split_problems(texts={"src/ovl/st05/title_intro_raid_scenes.c": body.format(name="St05_finish_title_player_handoff")}) == []
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st02/opening_flight_scene.c": body.format(name="St05_finish_title_player_handoff"),
                                                  "src/ovl/st05/title_intro_raid_scenes.c": body.format(name="func_80101330")})
    assert len(hits) == 2 and all("allows only in src/ovl/st05/title_intro_raid_scenes.c:St05_finish_title_player_handoff" in h for h in hits), hits
    # The retired identifier does not retain the grant after the rename.
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st05/title_intro_raid_scenes.c": body.format(name="func_80101420")})
    assert len(hits) == 1 and "func_80101420: uses PL_BASE_FROM_F09" in hits[0], hits
    assert "PL_BASE_FROM_F09" in fakematch.split_macros("include/")


def test_scoped_split_macro_through_a_wrapper_macro():
    # m7-ps1split2fix r1 review finding 3: a wrapper's replacement list carries the scoped name into any function
    direct = "void other(void) {\n    PL_BASE_FROM_F09(0, 0);\n}\n"
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st06/area_spawns_and_city_hall_scenes.c": direct})
    assert len(hits) == 1 and "other: uses PL_BASE_FROM_F09" in hits[0], hits
    wrapped = "#define OTHER(p, q) PL_BASE_FROM_F09(p, q)\nvoid other(void) {\n    OTHER(0, 0);\n}\n"
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st06/area_spawns_and_city_hall_scenes.c": wrapped})
    assert len(hits) == 1 and "src/ovl/st06/area_spawns_and_city_hall_scenes.c:1: macro OTHER's replacement list uses PL_BASE_FROM_F09" in hits[0], hits
    # the same in the ruled file, an object-like wrapper continued over two lines, and a wrapper in a header: still findings
    cont = "#define OTHER \\\n    PL_BASE_FROM_F09\n"
    hits = fakematch.scoped_split_problems(texts={"src/ovl/st05/title_intro_raid_scenes.c": wrapped.replace("other", "St05_finish_title_player_handoff"),
                                                  "src/ovl/st06/area_spawns_and_city_hall_scenes.c": cont, "include/plwork2.h": cont})
    assert len(hits) == 3 and all("replacement list uses PL_BASE_FROM_F09" in h for h in hits), hits
    # a static inline function in a header is a function like any other
    hits = fakematch.scoped_split_problems(texts={"include/y.h": "static inline u8 *g(PL_WORK *p) { return PL_BASE_FROM_F09(p, 0); }\n"})
    assert len(hits) == 1 and "g: uses PL_BASE_FROM_F09" in hits[0], hits
    # the defining directives: allowed in the registered header only; a mention in a comment is no use
    home = (ROOT / "include/plwork.h").read_text()
    assert fakematch.scoped_split_problems(texts={"include/plwork.h": home}) == []
    hits = fakematch.scoped_split_problems(texts={"include/other.h": "#define PL_BASE_FROM_F09(a, b) (a)\n",
                                                  "src/ovl/st06/area_spawns_and_city_hall_scenes.c": "/* #define W PL_BASE_FROM_F09(1, 2) */\n"})
    assert len(hits) == 1 and "defines PL_BASE_FROM_F09 outside its registered header include/plwork.h" in hits[0], hits


# Ruling 18 (user 2026-11-21 02:20, #18): a [sym] re-rename of an already-named global, proven by config/symbols' address.
NAMED = "extern s32 Stage_pos;\n"
FUNC_N = "void func_A(void) {\n    Stage_pos = 1;\n}\n"


def _symbols(tmp_path, rows):
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / "config/symbols.us.ovl.st05.txt").write_text("".join(f"{n} = 0x{a:08X};\n" for n, a in rows))


def test_sym_rerename_of_a_named_global_with_the_same_symbol_address_is_accepted(tmp_path):
    _symbols(tmp_path, [("Stage_pos", 0x801DC268)])
    assert _promote(tmp_path, NAMED + WRAP.format(body=FUNC_N, name="func_A"), NAMED + MARK + FUNC_N).returncode == 0
    _symbols(tmp_path, [("Stage_sel", 0x801DC268)])
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").write_text((NAMED + MARK + FUNC_N).replace("Stage_pos", "Stage_sel"))
    _commit(tmp_path, "[sym] re-rename")
    r = _range(tmp_path)
    assert r.returncode == 0, r.stdout + r.stderr


@pytest.mark.parametrize("case", ["no_symbol_row", "other_address", "old_row_kept", "not_sym"])
def test_sym_rerename_without_the_symbol_proof_is_refused(tmp_path, case):
    _symbols(tmp_path, [] if case == "no_symbol_row" else [("Stage_pos", 0x801DC268)])
    _promote(tmp_path, NAMED + WRAP.format(body=FUNC_N, name="func_A"), NAMED + MARK + FUNC_N)
    after = {"no_symbol_row": [], "other_address": [("Stage_sel", 0x801DC26C)],
             "old_row_kept": [("Stage_pos", 0x801DC268), ("Stage_sel", 0x801DC268)],
             "not_sym": [("Stage_sel", 0x801DC268)]}[case]
    _symbols(tmp_path, after)
    (tmp_path / "src/ovl/st05/title_intro_raid_scenes.c").write_text((NAMED + MARK + FUNC_N).replace("Stage_pos", "Stage_sel"))
    _commit(tmp_path, "[st05] tidy" if case == "not_sym" else "[sym] re-rename")
    r = _range(tmp_path)
    assert r.returncode == 1 and "body differs" in r.stdout and "Stage_pos" in r.stdout, r.stdout


# m7-fmscope1: history and name lookups are keyed by the unit's scope (overlay, main, logo). Stage overlays share load addresses,
# so another overlay's function at the same address (or a name it already has) neither proves nor breaks a check.
HIT_DECL = "s8 {callee}(void *rec);\n"
HIT_BODY = "void func_8010EB74(void *rec) {\n    s8 verdict;\n    verdict = {callee}(rec);\n    if (verdict != 0) {\n        return;\n    }\n}\n"


def _hit(callee, decl=None):
    return HIT_DECL.format(callee=decl or callee), HIT_BODY.replace("{callee}", callee)


def _scoped_repo(tmp_path, files, rows, symbols=None):
    """A repo whose `files` {path: text} are committed as 'functional', registry rows `rows`, symbol files {overlay: [(n, a)]}."""
    (tmp_path / "src/pc/functest").mkdir(parents=True, exist_ok=True)
    (tmp_path / "src/pc/functest/main.c").write_text("} tests[] = {\n" + "".join(f'    {{"{r}", t}},\n' for r in rows))
    _write(tmp_path, files, symbols)
    git(tmp_path, "init", "-q")
    _commit(tmp_path, "functional")


def _write(tmp_path, files, symbols=None):
    for path, text in files.items():
        (tmp_path / path).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / path).write_text(text)
    for ovl, syms in (symbols or {}).items():
        (tmp_path / "config").mkdir(exist_ok=True)
        (tmp_path / f"config/symbols.us.ovl.{ovl}.txt").write_text("".join(f"{n} = 0x{a:08X}; // type:func\n" for n, a in syms))


def _callee_case(tmp_path, new_decl, new_body, symbols):
    """st1a's FAKEMATCH func_8010EB74 calls func_8010FB10; st09 already has a Stg_enemy_hit_step (another address) and st02 its own
    func_8010FB10 (the same address). A later [sym] commit renames st1a's callee: the result of --check --range over the history."""
    st1a, st09, st02 = "src/ovl/st1a/main_gate_scenes.c", "src/ovl/st09/stage_entry_and_linked_chaser.c", "src/ovl/st02/opening_flight_scene.c"
    decl, body = _hit("func_8010FB10")
    others = {st09: "s8 Stg_enemy_hit_step(void *rec) {\n    return 0;\n}\n",
              st02: "s8 func_8010FB10(void *rec) {\n    return 1;\n}\n"}
    syms = {"st09": [("Stg_enemy_hit_step", 0x8010F8E8)]}
    _scoped_repo(tmp_path, {st1a: decl + WRAP.format(body=body, name="func_8010EB74"), **others}, ["st1a_func_8010EB74"], syms)
    _write(tmp_path, {st1a: decl + MARK + body})
    _commit(tmp_path, "[st1a] promote")
    assert _range(tmp_path).returncode == 0, _range(tmp_path).stdout
    _write(tmp_path, {st1a: new_decl + MARK + new_body}, {**syms, "st1a": symbols})
    _commit(tmp_path, "[sym] st1a func_8010FB10 -> Stg_enemy_hit_step")
    return _check(tmp_path, "--range", "HEAD~2")


def test_scoped_same_address_callee_rename_is_accepted(tmp_path):
    # lane3 m7-stgfn2 review P3: st09's own Stg_enemy_hit_step and st02's func_8010FB10 are other symbols, not this overlay's
    decl, body = _hit("Stg_enemy_hit_step")
    r = _callee_case(tmp_path, decl, body, [("Stg_enemy_hit_step", 0x8010FB10)])
    assert r.returncode == 0, r.stdout + r.stderr


@pytest.mark.parametrize("case", ["moved_address", "old_declaration_kept"])
def test_scoped_callee_rename_negatives(tmp_path, case):
    decl, body = _hit("Stg_enemy_hit_step")
    symbols = [("Stg_enemy_hit_step", 0x8010FB10)]
    if case == "moved_address":
        symbols = [("Stg_enemy_hit_step", 0x80110000)]      # the call now goes to another address of st1a: no rename
    else:
        decl = HIT_DECL.format(callee="func_8010FB10") + decl   # the old forward declaration stays: the symbol was not renamed
    r = _callee_case(tmp_path, decl, body, symbols)
    assert r.returncode == 1 and "func_8010EB74: FAKEMATCH body differs" in r.stdout and "func_8010FB10" in r.stdout, r.stdout


TWIN = "void func_80101420(void *rec) {\n    func_80042314(rec);\n}\n"
TWIN_DECL = "void func_80042314(void *rec);\n"


def _twins(tmp_path):
    """st02 and st05 each with a FAKEMATCH func_80101420 (the same address in two overlays), promoted in one commit."""
    files = {f"src/ovl/{o}/text.c": TWIN_DECL + WRAP.format(body=TWIN, name="func_80101420") for o in ("st02", "st05")}
    _scoped_repo(tmp_path, files, ["st02_func_80101420", "st05_func_80101420", "st05_Title_finish_player_handoff"])
    _write(tmp_path, {p: TWIN_DECL + MARK + TWIN for p in files})
    _commit(tmp_path, "[stage] promote")


def test_scoped_rename_in_one_overlay_checks_against_its_own_history(tmp_path):
    # lane1 m7-stgsingle6: the st05 rename was refused because st02 still had func_80101420
    _twins(tmp_path)
    st05 = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": st05}, {"st05": [("Title_finish_player_handoff", 0x80101420)]})
    _commit(tmp_path, "[sym] st05 func_80101420 -> Title_finish_player_handoff")
    r = _check(tmp_path, "--range", "HEAD~2")
    assert r.returncode == 0, r.stdout + r.stderr
    # an edit of st02's twin is st02's finding alone; st05's renamed twin stays clean (the two histories never mix)
    _write(tmp_path, {"src/ovl/st02/opening_flight_scene.c": TWIN_DECL + MARK + TWIN.replace("(rec);\n}", "(0);\n}")})
    _commit(tmp_path, "[st02] edit")
    r = _check(tmp_path, "--range", "HEAD~3")
    found = [ln for ln in r.stdout.splitlines() if "FAKEMATCH body differs" in ln]
    assert r.returncode == 1 and len(found) == 1 and found[0].startswith("src/ovl/st02/opening_flight_scene.c: func_80101420:"), r.stdout


def test_scoped_rename_is_not_proven_by_another_overlays_symbols(tmp_path):
    # the new name's symbol row in st02 says nothing about st05; with the address in st05's own file the rename stands
    _twins(tmp_path)
    st05 = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": st05}, {"st02": [("Title_finish_player_handoff", 0x80101500)],
                                                       "st05": [("Title_finish_player_handoff", 0x80101420)]})
    _commit(tmp_path, "[sym] st05 rename")
    assert _check(tmp_path, "--range", "HEAD~2").returncode == 0
    assert fakematch.symbol_address("func_80101420", {}) == {0x80101420}
    assert fakematch.scope_of("src/ovl/st05/title_intro_raid_scenes.c") == "ovl/st05" and fakematch.scope_of("src/main/game.c") == "main"


def test_scoped_callee_rename_into_another_unit_address_is_refused(tmp_path):
    # the twin's callee renamed to a name st05 itself has at another address: a call moved, not a rename
    _twins(tmp_path)
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL.replace("func_80042314", "Stg_step") + MARK +
                      TWIN.replace("func_80042314", "Stg_step")}, {"st05": [("Stg_step", 0x80042318)]})
    _commit(tmp_path, "[sym] st05 callee")
    r = _check(tmp_path, "--range", "HEAD~2")
    assert r.returncode == 1 and "src/ovl/st05/title_intro_raid_scenes.c: func_80101420: FAKEMATCH body differs" in r.stdout, r.stdout


def test_scoped_own_name_given_and_given_back_in_sym_commits(tmp_path):
    # st17 func_80108040: named in one [sym] commit, the default name restored in a later one; the body is the promoted one
    _twins(tmp_path)
    named = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": named}, {"st05": [("Title_finish_player_handoff", 0x80101420)]})
    _commit(tmp_path, "[sym] st05 name")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN}, {"st05": []})
    _commit(tmp_path, "[sym] st05 name back")
    r = _check(tmp_path, "--range", "HEAD~3")
    assert r.returncode == 0, r.stdout + r.stderr
    # a body edit after the round trip is still a finding
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN.replace("(rec);\n}", "(0);\n}")})
    _commit(tmp_path, "[st05] edit")
    r = _check(tmp_path, "--range", "HEAD~4")
    assert r.returncode == 1 and "src/ovl/st05/title_intro_raid_scenes.c: func_80101420: FAKEMATCH body differs" in r.stdout, r.stdout


def _named_then_reverted(tmp_path, row=0x80101420, docs=True):
    """st05's FAKEMATCH func_80101420 named in a [sym] commit (its symbol row at `row`, a docs row too), then `git revert --no-commit`
    of it: the caller edits the tree and commits the revert (lane3's 4cfb0e79ac / e4b8f58934 / 6f07728cb5 shape)."""
    _twins(tmp_path)
    named = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": named, **({"docs/naming.md": "| `st05 0x80101420` | Title_finish_player_handoff |\n"} if docs else {})},
           {"st05": [("Title_finish_player_handoff", row)]})
    _commit(tmp_path, "[sym] st05 func_80101420 -> Title_finish_player_handoff")
    git(tmp_path, "revert", "--no-commit", "HEAD")
    sha = subprocess.run(["git", "rev-parse", "HEAD"], cwd=tmp_path, capture_output=True, text=True).stdout.strip()
    return f'Revert "[sym] st05 func_80101420 -> Title_finish_player_handoff"\n\nThis reverts commit {sha}.\n'


def _commit_msg(tmp_path, msg):
    git(tmp_path, "add", "-A", ".")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", msg)


@pytest.mark.parametrize("case", ["exact inverse", "body edit", "extra file", "row kept", "no reverts line", "plain subject",
                                  "refused rename"])
def test_scoped_revert_of_a_sym_rename_is_refused(tmp_path, case):
    # m7-linttool1fix2 (orchestrator 2026-11-22 11:50): no general revert relaxation. A `Revert "[sym] ..."` commit gets the [sym]
    # prefix refusal, the exact inverse of an accepted rename included; lane3's three real reverts are accepted only as the exact
    # listed findings of config/lint_accepted.yaml (tests/test_lint_accepted.py). The linttool1 negatives stay refusals.
    msg = _named_then_reverted(tmp_path, row=0x80101500 if case == "refused rename" else 0x80101420)
    if case == "body edit":
        _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN.replace("(rec);\n}", "(0);\n}")})
    elif case == "extra file":
        _write(tmp_path, {"src/ovl/st02/extra.c": "int x;\n"})
    elif case == "row kept":
        _write(tmp_path, {}, {"st05": [("Title_finish_player_handoff", 0x80101420)]})
    elif case == "no reverts line":
        msg = msg.split("\n")[0]
    elif case == "plain subject":
        msg = msg.replace('Revert "[sym] st05 func_80101420 -> Title_finish_player_handoff"', "[st05] undo the name")
    _commit_msg(tmp_path, msg)
    r = _check(tmp_path, "--range", "HEAD~3")
    assert r.returncode == 1 and "func_80101420: FAKEMATCH" in r.stdout, r.stdout + r.stderr


# m7-fmscope1fix: the review of m7-fmscope1 (#1 own-name transitions, #2 callee rows, #3 overlay headers for main and LOGO).
def test_scoped_own_rename_to_another_address_is_refused(tmp_path):
    # #1: st05's FAKEMATCH func_80101420 named in a [sym] commit whose own symbol row puts the new name at another address
    _twins(tmp_path)
    st05 = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": st05}, {"st05": [("Title_finish_player_handoff", 0x80101500)]})
    _commit(tmp_path, "[sym] st05 func_80101420 -> Title_finish_player_handoff")
    r = _check(tmp_path, "--range", "HEAD~2")
    assert r.returncode == 1 and "st05/title_intro_raid_scenes.c: Title_finish_player_handoff: FAKEMATCH body differs" in r.stdout, r.stdout


def test_scoped_own_name_given_back_to_another_default_is_refused(tmp_path):
    # #1: the return to a default spelling must spell the old name's own row (0x80101420), not another address
    _twins(tmp_path)
    named = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": named}, {"st05": [("Title_finish_player_handoff", 0x80101420)]})
    _commit(tmp_path, "[sym] st05 name")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN.replace("func_80101420", "func_80101500")}, {"st05": []})
    _commit(tmp_path, "[sym] st05 name back")
    r = _check(tmp_path, "--range", "HEAD~3")
    assert r.returncode == 1 and "src/ovl/st05/title_intro_raid_scenes.c: func_80101500: FAKEMATCH body differs" in r.stdout, r.stdout


def test_scoped_st05_replay_rests_on_declaration_scoping(tmp_path, monkeypatch):
    # #1: the st05 replay (lane1 m7-stgsingle6) is proved by sym_renames itself, and only because st02's twin is out of scope
    _twins(tmp_path)
    st05 = TWIN_DECL + MARK + TWIN.replace("func_80101420", "Title_finish_player_handoff")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": st05}, {"st05": [("Title_finish_player_handoff", 0x80101420)]})
    _commit(tmp_path, "[sym] st05 func_80101420 -> Title_finish_player_handoff")
    assert _check(tmp_path, "--range", "HEAD~2").returncode == 0
    monkeypatch.chdir(tmp_path)
    path, old_text, new_text = "src/ovl/st05/title_intro_raid_scenes.c", TWIN_DECL + MARK + TWIN, st05
    old_def = fakematch.pick_definition(fakematch.definitions(old_text), "func_80101420")[0]
    new_def = fakematch.pick_definition(fakematch.definitions(new_text), "Title_finish_player_handoff")[0]
    args = ("[sym] x", old_def, new_def, old_text, new_text, path, path, "HEAD~1", "HEAD",
            ("func_80101420", "Title_finish_player_handoff"))
    assert fakematch.sym_renames(*args) == {"func_80101420": "Title_finish_player_handoff"}
    fakematch.symbol_addresses.cache_clear()
    monkeypatch.setattr(fakematch, "scope_of", lambda p: None)      # declaration scoping off: st02's func_80101420 counts
    assert fakematch.sym_renames(*args) == {}
    fakematch.symbol_addresses.cache_clear()


def test_scoped_callee_rename_without_a_scoped_row_is_refused(tmp_path):
    # #2: the prototype and the call switch to Stg_enemy_hit_step, which st1a has no symbol row for (only st09 has one)
    decl, body = _hit("Stg_enemy_hit_step")
    r = _callee_case(tmp_path, decl, body, [])
    assert r.returncode == 1 and "func_8010EB74: FAKEMATCH body differs" in r.stdout and "func_8010FB10" in r.stdout, r.stdout


@pytest.mark.parametrize("unit", ["main", "logo"])
def test_overlay_only_declaration_leaves_a_main_or_logo_rename_unchanged(tmp_path, unit):
    # #3: include/ovl/st06_decls.h (included by st06 only) declares Stg_area_handler_run; main and LOGO never see it
    path = f"src/{unit}/game.c"
    body = "void func_80012000(void) {\n    func_80012340();\n}\n"
    decl = "void func_80012340(void);\n"
    files = {path: decl + WRAP.format(body=body, name="func_80012000"),
             "include/ovl/st06_decls.h": "void Stg_area_handler_run(void);\n",
             "src/ovl/st06/area_spawns_and_city_hall_scenes.c": '#include "st06_decls.h"\nvoid Stg_area_handler_run(void) {\n}\n'}
    _scoped_repo(tmp_path, files, ["func_80012000"])
    _write(tmp_path, {path: decl + MARK + body})
    _commit(tmp_path, f"[{unit}] promote")
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / f"config/symbols.us.{unit}.txt").write_text("Stg_area_handler_run = 0x80012340; // type:func\n")
    _write(tmp_path, {path: (decl + MARK + body).replace("func_80012340", "Stg_area_handler_run")})
    _commit(tmp_path, f"[sym] {unit} func_80012340 -> Stg_area_handler_run")
    r = _check(tmp_path, "--range", "HEAD~2")
    assert r.returncode == 0, r.stdout + r.stderr


# m7-fmscope1fix2: the review of m7-fmscope1fix (#1 own-name transitions need scoped rows, #2 a round trip keeps its refusals).
TITLE = "Title_finish_player_handoff"


def _own_rename(tmp_path, steps):
    """st05's twin (promoted by _twins) renamed in [sym] commits: `steps` is [(name, st05 symbol rows)], one commit each; returns
    the --check --range result over the history and the short shas of the rename commits."""
    _twins(tmp_path)
    shas = []
    for name, rows in steps:
        _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN.replace("func_80101420", name)}, {"st05": rows})
        _commit(tmp_path, f"[sym] st05 -> {name}")
        shas.append(subprocess.run(["git", "rev-parse", "--short=12", "HEAD"], cwd=tmp_path, capture_output=True,
                                   text=True, check=True).stdout.strip())
    return _check(tmp_path, "--range", f"HEAD~{len(steps) + 1}"), shas


def _refusals(r):
    return [ln for ln in r.stdout.splitlines() if "FAKEMATCH own rename" in ln]


def test_scoped_own_rename_without_a_destination_row_is_refused(tmp_path):
    # (a) func_80101420 -> Title_finish_player_handoff with no st05 row for the new name
    r, shas = _own_rename(tmp_path, [(TITLE, [])])
    assert r.returncode == 1 and len(_refusals(r)) == 1 and shas[0] in _refusals(r)[0], r.stdout


@pytest.mark.parametrize("case", ["both_rows_missing", "old_row_kept"])
def test_scoped_own_named_to_named_without_the_symbol_proof_is_refused(tmp_path, case):
    # (b) both rows missing; (c) the former name's row still present beside the new one
    after = [] if case == "both_rows_missing" else [(TITLE, 0x80101420), ("Title_player_handoff", 0x80101420)]
    first = [] if case == "both_rows_missing" else [(TITLE, 0x80101420)]
    r, shas = _own_rename(tmp_path, [(TITLE, first), ("Title_player_handoff", after)])
    found = _refusals(r)
    assert r.returncode == 1 and any(shas[1] in ln and "Title_player_handoff" in ln for ln in found), r.stdout
    if case == "old_row_kept":
        assert not any(shas[0] in ln for ln in found), r.stdout      # the first, proved, transition is no finding


def test_scoped_own_return_to_a_default_with_a_conflicting_row_is_refused(tmp_path):
    # (d) back to func_80101500 while a destination row says 0x80101420: the spelling, not the row, is the address
    r, shas = _own_rename(tmp_path, [(TITLE, [(TITLE, 0x80101420)]), ("func_80101500", [("func_80101500", 0x80101420)])])
    found = _refusals(r)
    assert r.returncode == 1 and len(found) == 1 and shas[1] in found[0] and "func_80101500" in found[0], r.stdout


def test_scoped_refused_round_trip_keeps_both_refusals(tmp_path):
    # (e) A -> B refused (B's row at another address), then B -> A refused (no row of B to give back): two findings
    r, shas = _own_rename(tmp_path, [(TITLE, [(TITLE, 0x80101500)]), ("func_80101420", [])])
    found = _refusals(r)
    assert r.returncode == 1 and len(found) == 2, r.stdout
    assert shas[0] in found[0] and f"func_80101420 -> {TITLE}" in found[0], r.stdout
    assert shas[1] in found[1] and f"{TITLE} -> func_80101420" in found[1], r.stdout
    assert "body differs" not in r.stdout, r.stdout      # the body ends as promoted: the refusals alone are the verdict


def test_scoped_proved_round_trip_with_a_given_back_local_rename_is_accepted(tmp_path):
    # #2's limit: the own pair is proved both ways; the first commit's other edit (a non-default local renamed) is refused, the
    # second gives it back, so the final comparison (the promoted body) is the verdict, as st19 func_801141F4's history on master
    _twins(tmp_path)
    named = TWIN_DECL + MARK + TWIN.replace("func_80101420", TITLE).replace("rec", "obj")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": named}, {"st05": [(TITLE, 0x80101420)]})
    _commit(tmp_path, "[sym] st05 name")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN}, {"st05": []})
    _commit(tmp_path, "[sym] st05 name back")
    r = _check(tmp_path, "--range", "HEAD~3")
    assert r.returncode == 0 and not _refusals(r), r.stdout + r.stderr


# m7-checkhard4 #1 (swfix m7-fmscope1fix2 review P2): the rows before a rename are read at its actual parent, not at the
# simplified path history's parent, which skips a symbol-table-only commit between the promotion and the rename.
def test_scoped_own_rename_reads_rows_at_the_actual_parent_past_a_config_only_commit(tmp_path):
    _twins(tmp_path)
    _write(tmp_path, {}, {"st05": [(TITLE, 0x80101420)]})       # the destination row lands first, in a config-only commit
    _commit(tmp_path, "[sym] st05 symbol row")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN.replace("func_80101420", TITLE)})
    _commit(tmp_path, f"[sym] st05 func_80101420 -> {TITLE}")
    sha = subprocess.run(["git", "rev-parse", "--short=12", "HEAD"], cwd=tmp_path, capture_output=True, text=True,
                         check=True).stdout.strip()
    r = _check(tmp_path, "--range", "HEAD~3")
    found = _refusals(r)
    assert r.returncode == 1 and len(found) == 1 and sha in found[0] and f"func_80101420 -> {TITLE}" in found[0], r.stdout


def test_scoped_own_rename_with_its_row_in_the_same_commit_after_a_config_only_commit(tmp_path):
    # the control: an unrelated config-only commit in between, the destination row in the rename commit itself, is accepted
    _twins(tmp_path)
    _write(tmp_path, {}, {"st05": [("Stg_other", 0x80101500)]})
    _commit(tmp_path, "[sym] st05 other row")
    _write(tmp_path, {"src/ovl/st05/title_intro_raid_scenes.c": TWIN_DECL + MARK + TWIN.replace("func_80101420", TITLE)},
           {"st05": [("Stg_other", 0x80101500), (TITLE, 0x80101420)]})
    _commit(tmp_path, f"[sym] st05 func_80101420 -> {TITLE}")
    r = _check(tmp_path, "--range", "HEAD~3")
    assert r.returncode == 0 and not _refusals(r), r.stdout + r.stderr


# m7-checkhard4 #2 (lane1 m7-stgsingle8 review P3): a callee named and given back (A -> B, then B -> A, each at the same scoped
# address; st05 func_80115E98 in 133c2ea758 / d811d2acea) is a default-name rename pair and leaves no finding.
ST05 = "src/ovl/st05/title_intro_raid_scenes.c"


def _callee_steps(tmp_path, steps):
    """st05's twin (promoted by _twins) whose callee func_80042314 is renamed in commits `steps` = [(subject, callee, st05 rows)];
    returns the --check --range result over the history and the short shas of the steps."""
    _twins(tmp_path)
    shas = []
    for subject, callee, rows in steps:
        _write(tmp_path, {ST05: (TWIN_DECL + MARK + TWIN).replace("func_80042314", callee)}, {"st05": rows})
        _commit(tmp_path, subject)
        shas.append(subprocess.run(["git", "rev-parse", "--short=12", "HEAD"], cwd=tmp_path, capture_output=True,
                                   text=True, check=True).stdout.strip())
    return _check(tmp_path, "--range", f"HEAD~{len(steps) + 1}"), shas


def test_callee_rename_pair_returning_to_the_default_spelling_is_accepted(tmp_path):
    r, _ = _callee_steps(tmp_path, [("[sym] st05 name the callee", "Stg_step", [("Stg_step", 0x80042314)]),
                                    ("[sym] st05 restore the callee's address name", "func_80042314", [])])
    assert r.returncode == 0, r.stdout + r.stderr


def test_callee_give_back_to_another_address_is_refused(tmp_path):
    # the second step spells another address than the row it gives back: no pair, the body differs
    r, _ = _callee_steps(tmp_path, [("[sym] st05 name the callee", "Stg_step", [("Stg_step", 0x80042314)]),
                                    ("[sym] st05 restore", "func_80042318", [])])
    assert r.returncode == 1 and "func_80101420: FAKEMATCH body differs" in r.stdout, r.stdout


def test_callee_give_back_keeping_the_named_row_is_refused(tmp_path):
    r, _ = _callee_steps(tmp_path, [("[sym] st05 name the callee", "Stg_step", [("Stg_step", 0x80042314)]),
                                    ("[sym] st05 restore", "func_80042314", [("Stg_step", 0x80042314)])])
    assert r.returncode == 1 and "func_80101420: FAKEMATCH body differs" in r.stdout, r.stdout


def test_callee_pair_with_a_refused_first_step_keeps_its_finding(tmp_path):
    # the first step is no [sym] commit (refused), the second is a proved give-back: the pair is incomplete, a finding remains
    r, shas = _callee_steps(tmp_path, [("[st05] name the callee", "Stg_step", [("Stg_step", 0x80042314)]),
                                       ("[sym] st05 restore", "func_80042314", [])])
    found = [ln for ln in r.stdout.splitlines() if "FAKEMATCH give-back" in ln]
    assert r.returncode == 1 and len(found) == 1 and shas[1] in found[0], r.stdout
    assert "Stg_step -> func_80042314" in found[0], r.stdout


def test_callee_pair_with_both_steps_refused_keeps_its_findings(tmp_path):
    # m7-checkhard4fix #2: two non-[sym] commits rename the callee and give it back; the body returns to the promoted one, but each
    # refused rename-shaped step stays a finding
    r, shas = _callee_steps(tmp_path, [("[st05] name the callee", "Stg_step", [("Stg_step", 0x80042314)]),
                                       ("[st05] restore", "func_80042314", [])])
    found = [ln for ln in r.stdout.splitlines() if "FAKEMATCH callee or global rename" in ln]
    assert r.returncode == 1 and len(found) == 2, r.stdout
    assert shas[0] in found[0] and "func_80042314 -> Stg_step" in found[0], r.stdout
    assert shas[1] in found[1] and "Stg_step -> func_80042314" in found[1], r.stdout


def test_callee_give_back_without_an_earlier_step_is_a_finding(tmp_path):
    # a callee promoted under a name, then given back to its default spelling: no pair in the history, a finding
    files = {ST05: TWIN_DECL.replace("func_80042314", "Stg_step")
             + WRAP.format(body=TWIN.replace("func_80042314", "Stg_step"), name="func_80101420")}
    _scoped_repo(tmp_path, files, ["st05_func_80101420"], {"st05": [("Stg_step", 0x80042314)]})
    _write(tmp_path, {ST05: (TWIN_DECL + MARK + TWIN).replace("func_80042314", "Stg_step")})
    _commit(tmp_path, "[st05] promote")
    _write(tmp_path, {ST05: TWIN_DECL + MARK + TWIN}, {"st05": []})
    _commit(tmp_path, "[sym] st05 restore")
    r = _check(tmp_path, "--range", "HEAD~2")
    assert r.returncode == 1 and "FAKEMATCH give-back Stg_step -> func_80042314" in r.stdout, r.stdout


# m7-checkhard5 #2: a global in a parenthesised product (`return (x * D_80042314);`) renamed by two refused non-[sym] steps and given
# back: each step stays a finding (the `(` is no declaration boundary, so the global is no local)
PRODUCT = "s32 func_80101420(s32 x) {\n    return (x * D_80042314);\n}\n"
PRODUCT_DECL = "extern s32 D_80042314;\n"


def test_global_in_a_parenthesised_product_renamed_and_back_keeps_its_findings(tmp_path):
    files = {f"src/ovl/{o}/text.c": PRODUCT_DECL + WRAP.format(body=PRODUCT, name="func_80101420") for o in ("st02", "st05")}
    _scoped_repo(tmp_path, files, ["st02_func_80101420", "st05_func_80101420"])
    _write(tmp_path, {p: PRODUCT_DECL + MARK + PRODUCT for p in files})
    _commit(tmp_path, "[stage] promote")
    shas = []
    for subject, glob in (("[st05] name the global", "Stage_value"), ("[st05] restore", "D_80042314")):
        _write(tmp_path, {ST05: (PRODUCT_DECL + MARK + PRODUCT).replace("D_80042314", glob)})
        _commit(tmp_path, subject)
        shas.append(subprocess.run(["git", "rev-parse", "--short=12", "HEAD"], cwd=tmp_path, capture_output=True, text=True,
                                   check=True).stdout.strip())
    r = _check(tmp_path, "--range", "HEAD~3")
    found = [ln for ln in r.stdout.splitlines() if "FAKEMATCH callee or global rename" in ln]
    assert r.returncode == 1 and len(found) == 2, r.stdout + r.stderr
    assert shas[0] in found[0] and "D_80042314 -> Stage_value" in found[0], r.stdout
    assert shas[1] in found[1] and "Stage_value -> D_80042314" in found[1], r.stdout


@pytest.mark.parametrize("body", [
    "extern s32 *D_80042314; return *D_80042314;",
    "for (; x * D_80042314;) { x--; } return x;",
    "s32 D_80042314; return D_80042314;",  # ambiguous shadow: a local guess proves no global exception
])
def test_chkharden1_global_evidence_survives_local_guesses_and_round_trip(tmp_path, body):
    source = "s32 func_80101420(s32 x) {\n    " + body + "\n}\n"
    decl = "extern s32 *D_80042314;\n" if body.startswith("extern") else PRODUCT_DECL
    files = {ST05: decl + WRAP.format(body=source, name="func_80101420")}
    _scoped_repo(tmp_path, files, ["st05_func_80101420"])
    _write(tmp_path, {ST05: decl + MARK + source})
    _commit(tmp_path, "[st05] promote")
    shas = []
    for glob in ("Stage_value", "D_80042314"):
        _write(tmp_path, {ST05: (decl + MARK + source).replace("D_80042314", glob)})
        _commit(tmp_path, "[st05] change global")
        shas.append(subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=tmp_path, text=True).strip()[:12])
    r = _check(tmp_path, "--range", "HEAD~3")
    found = [line for line in r.stdout.splitlines() if "FAKEMATCH callee or global rename" in line]
    assert r.returncode == 1 and len(found) == 2, r.stdout + r.stderr
    assert all(sha in line for sha, line in zip(shas, found)), r.stdout


@pytest.mark.parametrize("mutation", [None, "short-copy", "read-destination", "missing-width-guard"])
def test_bytes8_view_initializer_checks_the_actual_copy_contract(tmp_path, mutation):
    inc = tmp_path / "include"
    inc.mkdir()
    header = (ROOT / "include/ps1ops.h").read_text()
    if mutation == "short-copy":
        header = header.replace("i_ < 8; i_++", "i_ < 7; i_++")
    elif mutation == "read-destination":
        header = header.replace("((u8 *)dst)[i_] =", "((u8 *)dst)[i_] +=")
    elif mutation == "missing-width-guard":
        header = header.replace("sizeof(dst) != 8 || sizeof(src) != 8", "sizeof(src) != 8")
    (inc / "ps1ops.h").write_text(header)
    fakematch.split_initializers.cache_clear()
    accepted = fakematch.split_initializers(str(inc))
    assert ("PS1_COPY_BYTES8_VIEW" in accepted) == (mutation is None)


def test_history_keeps_promotion_anchor_when_multiline_marker_and_body_change(tmp_path):
    multiline = EDITED_MARK.replace(" */", "\n * measured at promotion */")
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), multiline + FUNC_A)
    assert r.returncode == 1 and "marker must be on one line" in r.stdout, r.stdout + r.stderr
    promoted = git(tmp_path, "rev-parse", "HEAD").stdout.strip()
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(EDITED_MARK + FUNC_A.replace("u8 sel", "u32 sel"))
    _commit(tmp_path, "rewrite marker and widen local after promotion")
    r = _range(tmp_path)
    assert r.returncode == 1, r.stdout + r.stderr
    assert "body differs from the body promoted in " + promoted[:12] in r.stdout


# m7-renameproof1: the rename-only proof's gaps found by m7-namepass17 (decomp 1cdf902600, 58f331cf4d, 515e45fada) and namepass17fix1
# (NP17F-Q1): members declared in #define region macros, offset asserts and their labels, per-record maps, header-only split steps.
CHECKED = ("#ifdef VERSION_PC\n#define OFF(T, f) ((long)__builtin_offsetof(T, f))\n#define CHECK(c, name) _Static_assert(c, #name)\n"
           "#else\n#define OFF(T, f) ((long)&((T *)0)->f)\n#define CHECK(c, name) typedef char check_##name[(c) ? 1 : -1]\n#endif\n")
REGION = "#define FIELDS \\\n    int lead; \\\n    {decl}\ntypedef struct Shared {{ FIELDS }} Shared;\n"


@pytest.mark.parametrize("case, old_h, new_h, old_body, new_body, reason", [
    # A member declared in a region macro (the STG_REC_* family) renamed: proven (item 1).
    ("region_rename", REGION.format(decl="int left;"), REGION.format(decl="int right;"), USE % "left", USE % "right", None),
    # The same macro region with a type change: refused (not an identifier replacement).
    ("region_type_change", REGION.format(decl="int left;"), REGION.format(decl="short right;"), USE % "left", USE % "right",
     "`int` -> `short` in include/rec.h (not an identifier replacement)"),
    # A declarator list split in the same commit as the rename: refused as before.
    ("region_split_in_rename_commit", REGION.format(decl="int left, mid;"), REGION.format(decl="int right; int mid;"),
     USE % "left", USE % "right", "`,` -> `;` in include/rec.h (not an identifier replacement)"),
    # A plain object-like macro renamed stays a refusal: no member rename.
    ("object_macro_rename", "#define LEFT_ON 1\n" + SHARED % "left", "#define RIGHT_ON 1\n" + SHARED % "right", USE % "left",
     USE % "right", "`LEFT_ON` -> `RIGHT_ON` in include/rec.h: a macro name"),
    # An offset assert on the renamed member, its designator and its label renamed with it: proven.
    ("offset_assert_and_label", CHECKED + SHARED % "left" + "CHECK(OFF(Shared, left) == 0, shared_off_left);\n",
     CHECKED + SHARED % "right" + "CHECK(OFF(Shared, right) == 0, shared_off_right);\n", USE % "left", USE % "right", None),
    # The label changed otherwise than by the designator's rename: refused.
    ("offset_label_other_change", CHECKED + SHARED % "left" + "CHECK(OFF(Shared, left) == 0, shared_off_left);\n",
     CHECKED + SHARED % "right" + "CHECK(OFF(Shared, right) == 0, shared_off_other);\n", USE % "left", USE % "right",
     "`shared_off_left` -> `shared_off_other` in include/rec.h: an ordinary name"),
    # A label macro that uses the argument as a token (it declares the name): refused.
    ("offset_label_used_as_token",
     CHECKED.replace("typedef char check_##name[(c) ? 1 : -1]", "extern int name[(c) ? 1 : -1]") + SHARED % "left"
     + "CHECK(OFF(Shared, left) == 0, shared_off_left);\n",
     CHECKED.replace("typedef char check_##name[(c) ? 1 : -1]", "extern int name[(c) ? 1 : -1]") + SHARED % "right"
     + "CHECK(OFF(Shared, right) == 0, shared_off_right);\n", USE % "left", USE % "right",
     "CHECK uses its argument `name` as a token, not only through # or ##"),
])
def test_rename_proof_regions_and_offset_asserts(tmp_path, case, old_h, new_h, old_body, new_body, reason):
    r = _rename_probe(tmp_path, old_h, new_h, old_body, new_body)
    if reason is None:
        assert r.returncode == 0 and "shared-header rename at" in r.stdout, case + "\n" + r.stdout + r.stderr
    else:
        assert r.returncode == 1 and "shared-header rename at" not in r.stdout, case + "\n" + r.stdout + r.stderr
        assert reason in r.stdout, case + "\n" + r.stdout


def test_per_record_rename_proof(tmp_path):
    # fix5 P3's two shapes, now proven per record: `s` is a `Shared *` parameter, so s->f10 is Shared's member.
    two = "typedef struct Wrap { int f10; } Wrap;\n"
    for sub, new_wrap in (("kept", two), ("renamed", "typedef struct Wrap { int total; } Wrap;\n")):
        (tmp_path / sub).mkdir()
        r = _rename_probe(tmp_path / sub, SHARED % "f10" + two, SHARED % "count" + new_wrap, USE % "f10", USE % "count")
        assert r.returncode == 0 and "shared-header rename at" in r.stdout and "f10 -> count" in r.stdout, sub + r.stdout + r.stderr


SPAWN_OLD = """typedef struct { signed char f00; unsigned char kind; unsigned char f02; unsigned char f0C; } Row;
typedef struct { unsigned char f00; unsigned char f02; unsigned char f0C; short f56; } Obj;
extern void *take(void);
"""
SPAWN_NEW = """typedef struct { signed char flag; unsigned char kind; unsigned char obj_kind; unsigned char pos_x; } Row;
typedef struct { unsigned char flag; unsigned char kind; unsigned char f0C; short heading; } Obj;
extern void *take(void);
"""
SPAWN_BODY = """int func_A(unsigned int table) {
    Row *row = (Row *)table;
    Obj *obj = (Obj *)take();
    obj->%s = row->%s;
    obj->%s = row->%s;
    obj->%s = row->%s;
    obj->%s = row->kind << 4;
    return row->kind;
}
"""


def test_per_record_rename_proof_spawn_rows(tmp_path):
    # The stgrowspawn shape (NP17F-Q1): f02 -> obj_kind in Row but f02 -> kind in Obj, where Row keeps its own `kind`; f0C renamed
    # in Row and kept in Obj; f00 -> flag in both; f56 -> heading. Every access goes through a typed local.
    old = SPAWN_BODY % ("f00", "f00", "f02", "f02", "f0C", "f0C", "f56")
    new = SPAWN_BODY % ("flag", "flag", "kind", "obj_kind", "f0C", "pos_x", "heading")
    (tmp_path / "ok").mkdir()
    r = _rename_probe(tmp_path / "ok", SPAWN_OLD, SPAWN_NEW, old, new)
    assert r.returncode == 0 and "shared-header rename at" in r.stdout, r.stdout + r.stderr
    # Swapping which record's name the body uses (obj->obj_kind does not exist; obj->kind = row->kind reads the kept member) fails.
    bad = SPAWN_BODY % ("flag", "flag", "kind", "kind", "f0C", "pos_x", "heading")
    (tmp_path / "bad").mkdir()
    r = _rename_probe(tmp_path / "bad", SPAWN_OLD, SPAWN_NEW, old, bad)
    assert r.returncode == 1 and "shared-header rename at" not in r.stdout, r.stdout + r.stderr
    assert "per-record rename proof refused" in r.stdout + r.stderr or "differs from the body promoted" in r.stdout, r.stdout


SPLIT_START = "typedef struct Shared { int f00, f04; short f08; } Shared;\n"


def _split_then_rename(tmp_path, split_h, start_h=SPLIT_START):
    """Promote func_A on `start_h`, then a header-only commit to `split_h`, then the rename commit: --check --range HEAD~2."""
    _overlay_cpp_config(tmp_path)
    (tmp_path / "include").mkdir()
    header = tmp_path / "include/rec.h"
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    include = '#include "rec.h"\n'
    header.write_text(start_h)
    body = USE % "f04"
    r = _promote(tmp_path, include + WRAP.format(body=body, name="func_A"), include + MARK + body)
    assert r.returncode == 0, r.stdout + r.stderr
    header.write_text(split_h)
    _commit(tmp_path, "[sym] one declarator per line")
    header.write_text(split_h.replace("f04", "count"))
    src.write_text(include + MARK + USE % "count")
    _commit(tmp_path, PROOF)
    return _check(tmp_path, "--range", "HEAD~2")


def test_header_only_split_is_its_own_step(tmp_path):
    # Item 4b: a header-only commit that splits a declarator list, then the rename: the rename is proven from its own parent (the
    # split commit), the renamed record being the same before and after the split but for the split list.
    (tmp_path / "ok").mkdir()
    r = _split_then_rename(tmp_path / "ok", "typedef struct Shared { int f00; int f04; short f08; } Shared;\n")
    assert r.returncode == 0 and "proved from its parent" in r.stdout, r.stdout + r.stderr
    # A header-only commit that changes a type while it splits is no layout-neutral step: the rename stays unproven.
    (tmp_path / "type").mkdir()
    r = _split_then_rename(tmp_path / "type", "typedef struct Shared { int f00; short f04; short f08; } Shared;\n")
    assert r.returncode == 1 and "shared-header rename at" not in r.stdout, r.stdout + r.stderr
    # ... and one that adds a member (an offset change).
    (tmp_path / "offset").mkdir()
    r = _split_then_rename(tmp_path / "offset", "typedef struct Shared { int f00; int pad; int f04; short f08; } Shared;\n")
    assert r.returncode == 1 and "shared-header rename at" not in r.stdout, r.stdout + r.stderr



SPLIT_TWO = "typedef struct Shared { %s } Shared;\ntypedef struct Other { %s } Other;\n"


@pytest.mark.parametrize("start_h, split_h, proves", [
    # m7-renameproof1fix1 (r2 review P2): a split that also turns the struct into a union (f04 moves from offset 4 to 0) fails:
    # the records are compared with their kind, not as bare bodies.
    (SPLIT_START, "typedef union Shared { int f00; int f04; short f08; } Shared;\n", False),
    # ... and one that exchanges the layouts of two distinct named records (the same multiset of bodies; Shared's f04 moved).
    (SPLIT_TWO % ("int f00, f04; short f08;", "short f08; int f00, f04;"),
     SPLIT_TWO % ("short f08; int f00; int f04;", "int f00; int f04; short f08;"), False),
    # ... and one that moves a layout to another tag (the body's record is now a different one).
    (SPLIT_START, "typedef struct Other { int f00; int f04; short f08; } Shared;\n", False),
    # The same two records each split in place (each keeps its own layout) still prove.
    (SPLIT_TWO % ("int f00, f04; short f08;", "short f08; int f00, f04;"),
     SPLIT_TWO % ("int f00; int f04; short f08;", "short f08; int f00; int f04;"), True),
], ids=["struct-to-union", "exchanged-layouts", "tag-change", "two-records-split"])
def test_header_only_split_keeps_record_identity(tmp_path, start_h, split_h, proves):
    r = _split_then_rename(tmp_path, split_h, start_h)
    if proves:
        assert r.returncode == 0 and "proved from its parent" in r.stdout, r.stdout + r.stderr
    else:
        assert r.returncode == 1 and "shared-header rename at" not in r.stdout, r.stdout + r.stderr

@pytest.mark.parametrize("old, new, same", [
    ("struct S { u8 a, b, c; };", "struct S { u8 a; u8 b; u8 c; };", True),
    ("struct S { u16 a[2], b : 3; };", "struct S { u16 a[2]; u16 b : 3; };", True),
    ("#define R \\\n u8 a, b;\n", "#define R \\\n u8 a; \\\n u8 b;\n", True),
    ("struct S { u8 *a, b; };", "struct S { u8 *a; u8 *b; };", False),       # the star belongs to the declarator
    ("struct S { u8 a, b; };", "struct S { u8 a; s8 b; };", False),          # a type change
    ("struct S { u8 a, b; };", "struct S { u8 b; u8 a; };", False),          # an order (offset) change
    ("int x = 1, y = 2;", "int x = 1; int y = 2;", False),                   # initializers are not split
])
def test_one_declarator_each(old, new, same):
    import fakematch

    norm = lambda t: fakematch.one_declarator_each(fakematch.flat_tokens(t))
    assert (norm(old) == norm(new)) == same


def test_per_record_rename_name_hygiene(tmp_path):
    # The per-record proof (Wrap keeps f10, so the one-map proof refuses) still refuses a new name that is a file-scope ordinary
    # name of the old unit (an extern `count`), but not a block-scope local of that spelling in another function.
    two = "typedef struct Wrap { int f10; } Wrap;\n"
    for sub, extra, ok in (("extern", "extern int count;\n", False),
                           ("local", "static int other(void) {\n    int count = 2;\n    return count;\n}\n", True)):
        (tmp_path / sub).mkdir()
        r = _rename_probe(tmp_path / sub, SHARED % "f10" + two, SHARED % "count" + two, USE % "f10", USE % "count", head=extra)
        if ok:
            assert r.returncode == 0 and "shared-header rename at" in r.stdout, sub + r.stdout + r.stderr
        else:
            assert r.returncode == 1 and "shared-header rename at" not in r.stdout, sub + r.stdout + r.stderr
            assert "count is an ordinary name in the old unit" in r.stdout + r.stderr or "partial rename" in r.stdout, r.stdout


@pytest.mark.parametrize('marker_edit,body_edit,expected', [
    (True, True, True), (True, False, False), (False, True, False), (False, False, False),
])
def test_retro_marker_body_commit_distinguishes_new_promotion(marker_edit, body_edit, expected):
    # fnlstage10 P048: u16 -> u32 together with a marker rewrite.
    body = 'void func_A(void) { u16 mask; mask = read_mask(); consume(mask); }\n'
    after_body = body.replace('u16 mask', 'u32 mask') if body_edit else body
    mark = EDITED_MARK.replace('pointer held across a call', 'mask width changed') if marker_edit else EDITED_MARK
    before, after = EDITED_MARK + body, mark + after_body
    assert list(fakematch.marker_body_edits(before, after)) == (['func_A'] if expected else [])
    # A new promotion with marker and edited body is normal, including a retained
    # marker inside the old FUNCTIONAL wrapper.
    assert not list(fakematch.marker_body_edits(WRAP.format(body=body, name='func_A'), after))
    assert not list(fakematch.marker_body_edits(WRAP.format(body=before, name='func_A'), after))


def test_unchanged_marker_needs_no_matching_build_parse(monkeypatch):
    import devicelint
    monkeypatch.setattr(devicelint, "matching_text", lambda text: pytest.fail("parsed unchanged marker"))
    assert not list(fakematch.marker_body_edits(MARK + FUNC_A, MARK + FUNC_A.replace("u8 sel", "u16 sel")))


def test_retro_marker_body_history_survives_restoration_and_is_range_scoped(tmp_path):
    body = FUNC_A
    r = _promote(tmp_path, WRAP.format(body=body, name='func_A'), EDITED_MARK + body)
    assert r.returncode == 0, r.stdout + r.stderr
    promotion = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    src = tmp_path / 'src/ovl/st05/title_intro_raid_scenes.c'
    changed = EDITED_MARK.replace('pointer', 'early pointer') + body.replace('u8 sel', 'u32 sel')
    src.write_text(changed)
    _commit(tmp_path, 'change marker and body after promotion')
    bad = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    src.write_text(EDITED_MARK + body)
    _commit(tmp_path, 'restore both')
    r = _check(tmp_path, '--range', promotion)
    assert r.returncode == 1 and 'marker and body edited together after promotion in ' + bad[:12] in r.stdout, r.stdout + r.stderr
    assert 'body differs from the body promoted' not in r.stdout
    # A later unrelated commit does not inherit the earlier range's findings.
    base = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    (tmp_path / 'note').write_text('unrelated')
    _commit(tmp_path, 'unrelated')
    r = _check(tmp_path, '--range', base)
    assert r.returncode == 0 and 'marker and body edited together' not in r.stdout, r.stdout + r.stderr


@pytest.mark.parametrize('resolution', [False, True])
def test_marker_body_history_distinguishes_imported_events_from_merge_resolution(tmp_path, monkeypatch, resolution):
    before = EDITED_MARK + FUNC_A
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name='func_A'), before)
    assert r.returncode == 0, r.stdout + r.stderr
    base = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    git(tmp_path, 'checkout', '-qb', 'side')
    src = tmp_path / 'src/ovl/st05/title_intro_raid_scenes.c'
    src.write_text(before.replace('pointer', 'side pointer').replace('u8 sel', 'u32 sel'))
    _commit(tmp_path, 'side marker and body event')
    side = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    git(tmp_path, 'checkout', '-q', '-b', 'lane', base)
    (tmp_path / 'note').write_text('lane edit')
    _commit(tmp_path, 'lane edit')
    lane = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    git(tmp_path, 'merge', '--no-ff', '--no-commit', 'side')
    if resolution:
        src.write_text(before.replace('pointer', 'resolution pointer').replace('u8 sel', 's32 sel'))
    _commit(tmp_path, 'merge side')
    merge = git(tmp_path, 'rev-parse', 'HEAD').stdout.strip()
    monkeypatch.chdir(tmp_path)
    # Directly exercise the event detector; separate lineage checks can still
    # reject an inherited body edit, but it is not an event of this lane.
    compared = []
    compare = fakematch.marker_body_edits

    def record(before, after):
        compared.append((before, after))
        return compare(before, after)

    monkeypatch.setattr(fakematch, 'marker_body_edits', record)
    findings = list(fakematch.marker_body_history(lane, merge))
    assert len(compared) == (2 if resolution else 0)
    if resolution:
        assert len(findings) == 1 and merge[:12] in findings[0]
    else:
        assert findings == []
    # The side branch's own range still owns its event.
    assert len(list(fakematch.marker_body_history(base, side))) == 1


# --- dual entries: PS1_ENTRY_ALIAS ([M42]) ---------------------------------------------------------------------------------------

def test_an_entry_alias_line_is_no_definition_and_no_marker_problem():
    """The macro line after a marked host changes nothing: the marker still names the host only, and a plain comment above the
    line is not read as a loose FAKEMATCH comment."""
    text = MARK + "void f_host(void) {}\n\n/* the second entry: the last 12 bytes of f_host */\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n"
    assert fakematch.marked(text) == {"f_host": ["D7"]}
    assert fakematch.marker_problems(text) == []
    # a marker put above the line itself names no function: the alias has no body to carry a device
    above = "void f_host(void) {}\n" + MARK + "PS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n"
    assert fakematch.marked(above) == {}
    assert any("definition" in m for _, m in fakematch.marker_problems(above))


def test_definition_chunks_reuse_siblings_and_preserve_parser_context():
    first = "void a(void) {\n}\n"
    sibling = "#ifdef NON_MATCHING\nvoid b(void) {\n}\n"
    # Apparent boundaries in a comment, a directive and an open function.
    tails = ["/*\n}\n*/\n", "#define CLOSE " + "\\\n" + "}\n",
             "void nested(void) { if (1) {\n}\n}\n", "int incomplete(\n}\n"]
    for tail in tails:
        text = first + sibling + tail + "void c(void) {\n}\n#endif\n"
        whole, _, _ = fakematch._definition_chunk(text, ())
        assert fakematch.definitions(text) == whole
        assert fakematch.definitions(text)["b"][0][2]
    old = fakematch.definitions(first + sibling)
    new = fakematch.definitions(first.replace("a(", "renamed(") + sibling)
    assert new["b"][0][0] is old["b"][0][0]


def test_history_reads_follow_moving_head(tmp_path, monkeypatch):
    _, src = _repo(tmp_path, [], "int func_A(void) { return 1; }\n")
    monkeypatch.chdir(tmp_path)
    path = str(src.relative_to(tmp_path))
    first = next(iter(fakematch.file_graph("HEAD", path)))
    assert fakematch.git_show("HEAD", path) == src.read_text()
    src.write_text("int func_A(void) { return 2; }\n")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "edit")
    assert next(iter(fakematch.file_graph("HEAD", path))) != first
    assert fakematch.git_show("HEAD", path) == src.read_text()


@pytest.mark.parametrize("head_arg", ["HEAD", "short"])
def test_range_reuses_registry_read_for_pinned_head(tmp_path, monkeypatch, head_arg):
    reg, _ = _repo(tmp_path, [], "int func_A(void) { return 1; }\n")
    monkeypatch.chdir(tmp_path)
    head = git(tmp_path, "rev-parse", "HEAD").stdout.strip()
    arg = head[:10] if head_arg == "short" else head_arg
    registry_path = reg.relative_to(tmp_path).as_posix()
    reads = []
    run = subprocess.run

    def count_reads(command, *args, **kwargs):
        if command[:2] == ["git", "show"] and command[2].endswith(":" + registry_path):
            reads.append(command[2])
        return run(command, *args, **kwargs)

    # Start cold even if another test's synthetic repository has the same commit.
    monkeypatch.setattr(fakematch, "git_show", fakematch.cache_committed(4096)(fakematch.git_show.__wrapped__))
    monkeypatch.setattr(subprocess, "run", count_reads)
    assert fakematch.main(["--check", "--range", head, "--head", arg]) == 0
    assert reads == [f"{head}:{registry_path}"]


def test_range_rejects_invalid_head(tmp_path, monkeypatch, capsys):
    _repo(tmp_path, [], "int func_A(void) { return 1; }\n")
    monkeypatch.chdir(tmp_path)
    assert fakematch.main(["--check", "--range", "HEAD", "--head", "missing-head"]) == 2
    assert "invalid range head: missing-head" in capsys.readouterr().err


def test_predecessor_keys_both_texts_and_name():
    before = "void a(void) {}\nvoid b(void) {}\n"
    after = "void x(void) {}\nvoid b(void) {}\n"
    lookup = fakematch.predecessor
    lookup.cache_clear()
    assert lookup("x", after, before)[0] == "a"
    assert lookup("x", after, before)[0] == "a"
    assert lookup.cache_info().hits == 1
    assert lookup("b", after, before)[0] == "b"
    assert lookup("x", after, before.replace("a(", "c("))[0] == "c"
    assert lookup("x", before, before) is None


# FAKEMATCH(symbol-view): user ruling FP7-Q1 (b), 2026-12-02 (m7-fp7symview1). One word that has its own symbol, reached through the
# typed view of the neighbouring real symbol whose object holds it; the marker names both symbols. The fixtures carry
# include/common.h's typedef chains (the check reads size and sign from the declarations, never from a type's name) and the
# comment at the view's declaration that cites where its layout is attested (m7-fp7symview1fix1).
SV_TYPES = ("typedef signed char sint8;\ntypedef unsigned char uint8;\ntypedef signed short sint16;\ntypedef unsigned short uint16;\n"
            "typedef signed int sint32;\ntypedef unsigned int uint32;\ntypedef sint8 s8;\ntypedef uint8 u8;\ntypedef sint16 s16;\n"
            "typedef uint16 u16;\ntypedef sint32 s32;\ntypedef uint32 u32;\n")
SV_CITE = ("/* The rank rows, 0x10 bytes each. Rank_clear attests the layout: it clears a row's score and four halfwords and leaves the\n"
           " * row's last word, the round counter the file's other functions reach as D_80100030. */\n")
SV_DECLS = (SV_TYPES + SV_CITE + "typedef struct { u32 score; u16 f4[4]; s32 round; } RankRow;\n"
            "extern RankRow D_80100024[];\nextern s32 D_80100030;\n")
SV_MARK = "/* FAKEMATCH(symbol-view): D_80100030 reached as D_80100024[0].round (ruling FP7-Q1 2026-12-02) */\n"
SV_BODY = "void func_A(void) {\n    if ((u32)D_80100024[0].round < 3) ++D_80100024[0].round;\n}\n"
# the unit's other functions: the one the comment cites uses the view's other members, another keeps the word's own symbol
SV_OTHER = ("void Rank_clear(s32 row) {\n    D_80100024[row].score = 0;\n    D_80100024[row].f4[0] = 0;\n}\n"
            "s32 func_B(void) {\n    return D_80100030;\n}\n")
SV_TEXT = SV_DECLS + SV_OTHER + SV_MARK + SV_BODY
# an array neighbour: the layout is cited to a function of the unit's link that another file defines (a `type:func` symbol row)
SV_ARRAY = (SV_TYPES + "/* The camera angles, the halfwords of the vector Cam_build fills: [0] the pitch, [1] the yaw (D_80100012). */\n"
            "extern s16 D_80100010[], D_80100012[];\n"
            "/* FAKEMATCH(symbol-view): D_80100012 read as D_80100010[1] (ruling FP7-Q1 2026-12-02) */\n"
            "s32 func_A(void) {\n    return D_80100010[1];\n}\n")
SV_CAM = {"Cam_build"}


def _sv(text, rows=None, funcs=(), include_dir=None):
    table = {n: {a} for n, a in (rows or {}).items()}
    return [msg for _, _, msg in fakematch.symbol_view_problems(text, lambda n: fakematch.symbol_address(n, table), include_dir,
                                                                lambda n: n in funcs)]


def test_symbol_view_is_an_allowed_class_that_accepts_no_devicelint_rule():
    assert not fakematch.marker_problems(SV_TEXT)
    assert fakematch.marked(SV_TEXT) == {"func_A": ["symbol-view"]}
    # D8 passes the admitted form; D8's own forms (a byte pointer from a member, a mid-record extern) stay findings under the marker
    assert fakematch.accepted_rules(["symbol-view"]) == set()
    assert fakematch.accepted_rules(["symbol-view", "D7"]) == {"D7"}
    assert _sv(SV_TEXT) == []


def test_symbol_view_through_an_array_neighbour_and_through_symbol_rows():
    assert _sv(SV_ARRAY, funcs=SV_CAM) == []
    named = SV_ARRAY.replace("D_80100010", "Cam_angles").replace("D_80100012", "Cam_yaw")
    assert _sv(named, {"Cam_angles": 0x80100010, "Cam_yaw": 0x80100012}, SV_CAM) == []
    # a name with no symbol row and no address spelling is no real symbol
    assert "`Cam_yaw` has no single known address" in _sv(named, {"Cam_angles": 0x80100010}, SV_CAM)[0]
    # an array member of the neighbour's record: the constant index is part of the typed access
    member = SV_TEXT.replace("extern s32 D_80100030", "extern u16 D_8010002A").replace("D_80100030", "D_8010002A").replace(
        "D_80100024[0].round", "D_80100024[0].f4[1]")
    assert _sv(member) == []


@pytest.mark.parametrize("case, swaps, shows", [
    # (i) FM8-R R1 stays refused: the view symbol is an asm alias (a second declaration of one symbol bound by an asm label) ...
    ("view_asm_alias", [("extern RankRow D_80100024[];", 'extern RankRow D_80100024[];\nextern RankRow Rank_v[] __asm__("D_80100024");'),
                        ("D_80100024[0].round", "Rank_v[0].round")], "`Rank_v` is bound by an asm label"),
    # ... or the neighbour's own declaration carries a label, or the word has a labelled second declaration
    ("view_labelled", [("extern RankRow D_80100024[];", 'extern RankRow D_80100024[] __asm__("D_80100020");')],
     "`D_80100024` is bound by an asm label"),
    ("word_asm_alias", [("extern s32 D_80100030;", 'extern s32 D_80100030;\nextern s32 Round_w __asm__("D_80100030");')],
     "`D_80100030` is bound by an asm label"),
    # (iv) the marker names both symbols
    ("one_symbol", [("D_80100030 reached as D_80100024[0].round (", "the round counter through the rank row D_80100024[0].round (")],
     "the marker must name both symbols"),
    ("same_symbol_twice", [("D_80100030 reached as", "D_80100024 reached as")], "the marker must name both symbols"),
    # (iv) none of the marker's own names is a macro: the compiler would read the replacement behind the plain spelling (a cast
    # to another record behind the view's symbol, another word, another member)
    ("macro_over_the_view_symbol", [("extern s32 D_80100030;", "extern s32 D_80100030;\n#define D_80100024 ((OtherRow *)D_80100024)")],
     "defines a macro named `D_80100024`"),
    ("macro_over_the_word_symbol", [("extern s32 D_80100030;", "extern s32 D_80100030;\n#define D_80100030 D_80100034")],
     "defines a macro named `D_80100030`"),
    ("macro_over_a_member_of_the_access", [("extern s32 D_80100030;", "extern s32 D_80100030;\n#define round score")],
     "defines a macro named `round`"),
    ("macro_over_both_symbols", [("extern s32 D_80100030;", "extern s32 D_80100030;\n#define D_80100024 Rows\n#define D_80100030 Word")],
     "defines a macro named `D_80100030`, `D_80100024`"),
    # (ii) a typed access that lands on the word with the word's own type
    ("other_member", [("reached as D_80100024[0].round", "reached as D_80100024[0].score")], "must land on the word"),
    ("other_row", [("D_80100024[0].round", "D_80100024[1].round")], "is a s32 at 0x80100040, not the s32 `D_80100030` at 0x80100030"),
    ("other_type", [("extern s32 D_80100030;", "extern s16 D_80100030;")], "not the s16 `D_80100030`"),
    ("pad_member", [("s32 round;", "s32 pad0C;"), ("].round", "].pad0C")], "the lint cannot read"),
    ("unknown_record", [("extern RankRow D_80100024[];", "extern OtherRow D_80100024[];")], "the lint cannot read"),
    # (ii) the word's own type is its sign too, however it is spelled (review m7-fp7symview1 r1 #1): plain C `unsigned int` on
    # either side against the other side's s32 ...
    ("word_unsigned_int", [("extern s32 D_80100030;", "extern unsigned int D_80100030;")],
     "is a s32 at 0x80100030, not the unsigned int `D_80100030` at 0x80100030: the view must land on the word with the word's own "
     "type (signed 32-bit against unsigned 32-bit"),
    ("member_unsigned_int", [("s32 round;", "unsigned int round;")],
     "is a unsigned int at 0x80100030, not the s32 `D_80100030` at 0x80100030: the view must land on the word with the word's own "
     "type (unsigned 32-bit against signed 32-bit"),
    ("word_unsigned_long", [("extern s32 D_80100030;", "extern unsigned long D_80100030;")], "signed 32-bit against unsigned 32-bit"),
    ("member_bare_unsigned", [("s32 round;", "unsigned round;")], "the lint cannot read"),
    # ... and the same mismatch through a typedef, on either side and through two names
    ("word_unsigned_typedef", [("extern s32 D_80100030;", "typedef unsigned int Round;\nextern Round D_80100030;")],
     "not the Round `D_80100030` at 0x80100030: the view must land on the word with the word's own type (signed 32-bit against "
     "unsigned 32-bit"),
    ("member_unsigned_typedef", [("typedef uint32 u32;\n", "typedef uint32 u32;\ntypedef unsigned int Count;\n"), ("s32 round;", "Count round;")],
     "is a Count at 0x80100030, not the s32 `D_80100030` at 0x80100030: the view must land on the word with the word's own type "
     "(unsigned 32-bit against signed 32-bit"),
    ("word_unsigned_typedef_chain", [("extern s32 D_80100030;", "typedef u32 Raw;\ntypedef Raw Round;\nextern Round D_80100030;")],
     "signed 32-bit against unsigned 32-bit"),
    ("member_unsigned_typedef_chain", [("typedef uint32 u32;\n", "typedef uint32 u32;\ntypedef u32 Raw;\ntypedef Raw Count;\n"),
                                       ("s32 round;", "Count round;")], "unsigned 32-bit against signed 32-bit"),
    # what the declarations do not resolve is refused, never read from a name: a name with no typedef, a macro, two typedefs of
    # one name that disagree, `long long`
    ("word_unknown_name", [("extern s32 D_80100030;", "extern sint32_t D_80100030;")], "cannot resolve the integer type of `D_80100030`"),
    ("word_macro_name", [("extern s32 D_80100030;", "#define Round unsigned int\nextern Round D_80100030;")], "cannot resolve the integer type"),
    ("word_macro_over_typedef", [("extern s32 D_80100030;", "#define s32 unsigned int\nextern s32 D_80100030;")], "cannot resolve the integer type"),
    # (a macro over a typedef on the way down the chain, or over a word of the declaration itself: the lint does not order a
    # `#define` against the declarations, a name that may be a macro is one)
    ("word_macro_over_a_typedef_on_the_way", [("extern s32 D_80100030;", "#define sint32 unsigned int\nextern s32 D_80100030;")],
     "cannot resolve the integer type"),
    ("macro_over_a_declaration_word", [("extern s32 D_80100030;", "#define extern extern unsigned\nextern s32 D_80100030;")],
     "cannot resolve the integer type"),
    ("word_typedef_twice", [("extern s32 D_80100030;", "typedef unsigned int Round;\ntypedef signed int Round;\nextern Round D_80100030;")],
     "cannot resolve the integer type"),
    ("word_long_long", [("extern s32 D_80100030;", "extern long long D_80100030;")], "cannot resolve the integer type"),
    ("word_pointer", [("extern s32 D_80100030;", "extern s32 *D_80100030;")], "cannot resolve the integer type"),
    ("member_unknown_name", [("s32 round;", "sint32_t round;")], "the lint cannot read"),
    # (ii) the layout is attested at the view's declaration (review m7-fp7symview1 r1 #2): no comment ...
    ("no_citation", [(SV_CITE, "")], "`D_80100024`'s layout is not attested: a comment directly above `D_80100024`'s declaration"),
    # ... a comment that names no function, only the two symbols, only the marked function, or a name that is no function
    ("citation_without_a_function", [(SV_CITE, "/* The rank rows, 0x10 bytes each; the last word is the round counter D_80100030. */\n")],
     "layout is not attested"),
    ("citation_of_the_marked_function", [("Rank_clear attests", "func_A attests")], "naming a function of the unit other than func_A"),
    ("citation_of_no_function", [("Rank_clear attests", "Rank_table attests")], "layout is not attested"),
    # ... or a comment that is not at the declaration: another declaration stands between them
    ("citation_elsewhere", [("typedef struct { u32 score;", "extern u8 D_80100000;\ntypedef struct { u32 score;")], "layout is not attested"),
    # (iii) only through the view inside the function
    ("mixed", [("++D_80100024[0].round;", "++D_80100030;")], "the function also names `D_80100030`"),
    ("view_unused", [("    if ((u32)D_80100024[0].round < 3) ++D_80100024[0].round;", "    func_B();")],
     "the function never uses `D_80100024[0].round`"),
])
def test_symbol_view_refusals(case, swaps, shows):
    text = SV_TEXT
    for old, new in swaps:
        assert old in text, case
        text = text.replace(old, new)
    found = _sv(text)
    assert len(found) == 1 and shows in found[0], (case, found)


def test_symbol_view_reads_size_and_sign_from_the_declarations_and_their_typedef_chains():
    # include/common.h's chains (`s32` -> `sint32` -> `signed int`) reach devicelint's tables as plain `int` for both signs, so the
    # word and the view's member are compared by what their declarations resolve to, down to the C keywords
    unsigned = _sv(SV_TEXT.replace("extern s32 D_80100030;", "extern u32 D_80100030;"))
    assert len(unsigned) == 1 and "not the u32 `D_80100030`" in unsigned[0], unsigned
    # one type under two spellings is the word's own type: a typedef of the scalar on either side, the C keywords themselves
    assert _sv(SV_TEXT.replace("extern s32 D_80100030;", "typedef s32 Round;\nextern Round D_80100030;")) == []
    assert _sv(SV_TEXT.replace("typedef uint32 u32;\n", "typedef uint32 u32;\ntypedef s32 Round;\n").replace("s32 round;", "Round round;")) == []
    assert _sv(SV_TEXT.replace("extern s32 D_80100030;", "extern signed int D_80100030;")) == []
    assert _sv(SV_TEXT.replace("extern s32 D_80100030;", "extern int D_80100030;")) == []
    assert _sv(SV_TEXT.replace("extern s32 D_80100030;", "extern volatile long D_80100030;")) == []
    # (a bare `signed` member is a spelling the layout walk does not size: refused, not guessed)
    bare_signed = _sv(SV_TEXT.replace("s32 round;", "signed round;"))
    assert len(bare_signed) == 1 and "the lint cannot read `D_80100024[0].round`" in bare_signed[0], bare_signed
    assert _sv(SV_ARRAY, funcs=SV_CAM) == []
    mixed = _sv(SV_ARRAY.replace("extern s16 D_80100010[], D_80100012[];", "extern s16 D_80100010[];\nextern u16 D_80100012[];"), funcs=SV_CAM)
    assert len(mixed) == 1 and "signed 16-bit against unsigned 16-bit" in mixed[0], mixed
    both = _sv(SV_ARRAY.replace("extern s16 D_80100010[], D_80100012[];", "extern unsigned short D_80100010[], D_80100012[];"), funcs=SV_CAM)
    assert both == []
    # nothing is read from a type's name: without the typedefs in reach the same text is refused
    bare = _sv(SV_TEXT.replace(SV_TYPES, ""))
    assert len(bare) == 1 and "cannot resolve the integer type of `D_80100030` or of `D_80100024[0].round`" in bare[0], bare


def test_symbol_view_plain_char_is_not_resolved():
    # plain `char` has the sign of a compiler flag (-funsigned-char in the PS1 build), not of its declaration
    text = SV_ARRAY.replace("D_80100012", "D_80100011")
    swap = lambda decl: _sv(text.replace("extern s16 D_80100010[], D_80100011[];", decl), funcs=SV_CAM)
    plain = swap("extern char D_80100010[], D_80100011[];")
    assert len(plain) == 1 and "plain `char`, whose sign is a compiler flag" in plain[0], plain
    assert swap("extern signed char D_80100010[], D_80100011[];") == []
    assert swap("extern u8 D_80100010[], D_80100011[];") == []
    differ = swap("extern signed char D_80100010[];\nextern unsigned char D_80100011[];")
    assert len(differ) == 1 and "signed 8-bit against unsigned 8-bit" in differ[0], differ
    assert len(swap("extern char D_80100010[];\nextern unsigned char D_80100011[];")) == 1


def test_symbol_view_follows_the_headers_typedefs_and_refuses_two_that_disagree(tmp_path):
    def headers(name, **files):                 # one include/ per case: the lint caches a directory's declarations
        inc = tmp_path / name / "include"
        (inc / "psyq").mkdir(parents=True)
        for stem, body in {"common": SV_TYPES, **files}.items():
            (inc / f"{stem}.h").write_text(body)
        return str(inc)
    text = SV_TEXT.replace(SV_TYPES, "")
    assert _sv(text, include_dir=headers("chains")) == []
    # the word declared in a header only: its declaration there is read
    header = _sv(text.replace("extern s32 D_80100030;\n", ""), include_dir=headers("word", round="extern unsigned int D_80100030;\n"))
    assert len(header) == 1 and "not the unsigned int `D_80100030`" in header[0], header
    # a second header that defines s32 differently: the lint does not follow a file's includes, so the name is not resolved ...
    two = headers("two", port="typedef unsigned int s32;\n")
    found = _sv(text, include_dir=two)
    assert len(found) == 1 and "cannot resolve the integer type" in found[0], found
    # ... unless the file defines it itself (the file's own declarations win)
    assert _sv("typedef signed int s32;\n" + text, include_dir=two) == []
    # the view and its record declared in a header only: this file has no declaration to carry the citation
    rank = "typedef struct { u32 score; u16 f4[4]; s32 round; } RankRow;\nextern RankRow D_80100024[];\n"
    assert rank in text
    remote = _sv(text.replace(rank, "").replace(SV_CITE, ""), include_dir=headers("view", rank=SV_CITE + rank))
    assert len(remote) == 1 and "`D_80100024`'s layout is not attested" in remote[0], remote


def test_symbol_view_a_macro_of_any_header_that_shadows_a_type_of_either_chain_is_refused(tmp_path):
    # review m7-fp7symview1fix1 r1: the compiler reads a macro's replacement, not the typedef of the same name, wherever the
    # `#define` stands. The lint does not follow a file's includes: the macro names of every file under include/ count for every
    # C file, and a chain that holds one at any step is not resolved
    def headers(name, **files):                 # one include/ per case: the lint caches a directory's declarations
        inc = tmp_path / name / "include"
        (inc / "psyq").mkdir(parents=True)
        for stem, body in {"common": SV_TYPES, **files}.items():
            (inc / f"{stem}.h").write_text(body)
        return inc
    text = SV_TEXT.replace(SV_TYPES, "")
    unresolved = lambda found: len(found) == 1 and "cannot resolve the integer type" in found[0]
    # the reviewer's case: common.h has `typedef signed int Round;`, then `#define Round unsigned int`, and the word is a Round,
    # for the compiler an unsigned word against the signed member. Without the macro the same typedef is the word's own type
    rounds = SV_TYPES + "typedef signed int Round;\n"
    word = text.replace("extern s32 D_80100030;", "extern Round D_80100030;")
    assert _sv(word, include_dir=str(headers("word_typedef", common=rounds))) == []
    found = _sv(word, include_dir=str(headers("word", common=rounds + "#define Round unsigned int\n")))
    assert unresolved(found), found
    # the macro in another header than the typedef, and on the member's side
    found = _sv(word, include_dir=str(headers("word_apart", common=rounds, port="#define Round unsigned int\n")))
    assert unresolved(found), found
    member = text.replace("s32 round;", "Round round;")
    assert _sv(member, include_dir=str(headers("member_typedef", common=rounds))) == []
    found = _sv(member, include_dir=str(headers("member", common=rounds, port="#define Round unsigned int\n")))
    assert unresolved(found), found
    # a typedef on the way down the chain (s32 -> sint32 -> signed int), the keywords at its end, a word of the declaration that
    # is no part of the type as the lint reads it, the view's record type
    for name, macro in (("on_the_way", "#define sint32 unsigned int\n"), ("keyword", "#define signed unsigned\n"),
                        ("declaration_word", "#define extern extern unsigned\n"), ("typedef_word", "#define typedef typedef unsigned\n"),
                        ("record", "#define RankRow OtherRow\n")):
        found = _sv(text, include_dir=str(headers(name, port=macro)))
        assert unresolved(found), (name, found)
    # however the `#define` is written (a name that may be a macro is one: an inactive group and a later `#undef` count too),
    # and in a file of include/ that is no `.h`
    for name, macro in (("function_like", "#define sint32(x) unsigned int\n"), ("spaced", "  #  define  sint32 unsigned int\n"),
                        ("spliced", "#define \\\nsint32 unsigned int\n"), ("commented", "#/* a */define/* b */sint32 unsigned int\n"),
                        ("digraph", "%:define sint32 unsigned int\n"), ("inactive", "#ifdef VERSION_PC\n#define sint32 unsigned int\n#endif\n"),
                        ("undefined", "#define sint32 unsigned int\n#undef sint32\n")):
        found = _sv(text, include_dir=str(headers(name, port=macro)))
        assert unresolved(found), (name, found)
    inc = headers("not_a_header")
    (inc / "psyq" / "types.inc").write_text("#define sint32 unsigned int\n")
    assert unresolved(_sv(text, include_dir=str(inc)))
    # a macro that is in neither chain changes nothing: other names, and a `#define` that is inside a comment
    unrelated = ("#define ROUND_MAX 3\n#define Rank_row(n) ((n) * 0x10)\n#define s32_MAX 0x7FFFFFFF\n#define Sint32 long\n"
                 "/* #define s32 unsigned int\n#define sint32 unsigned int\n*/\n// #define signed unsigned \\\n#define int unsigned\n")
    array = SV_ARRAY.replace(SV_TYPES, "")
    assert _sv(text, include_dir=str(headers("unrelated", port=unrelated))) == []
    assert _sv(array, funcs=SV_CAM, include_dir=str(headers("unrelated_array", port=unrelated))) == []
    # and the project's own headers define no macro that the chains of the two production markers hold (s32 and s16, down to
    # their keywords): the fixtures resolve against the real include/ as they do against their own typedefs
    assert _sv(text, include_dir=str(ROOT / "include")) == []
    assert _sv(array, funcs=SV_CAM, include_dir=str(ROOT / "include")) == []


def test_symbol_view_a_macro_over_one_of_the_markers_own_names_is_refused(tmp_path):
    # the type chains are not all a macro can change: one named like the word's symbol, the view's symbol or a member of the
    # access puts its replacement behind the plain spelling the marker and the function show. A macro of any file under include/
    # counts, as for the types
    def headers(name, port):                    # one include/ per case: the lint caches a directory's declarations
        inc = tmp_path / name / "include"
        (inc / "psyq").mkdir(parents=True)
        (inc / "common.h").write_text(SV_TYPES)
        (inc / "port.h").write_text(port)
        return str(inc)
    text, array = SV_TEXT.replace(SV_TYPES, ""), SV_ARRAY.replace(SV_TYPES, "")
    for name, macro, shows in (
            ("view", "#define D_80100024 ((OtherRow *)D_80100024)\n", "the file or a file under include/ defines a macro named `D_80100024`"),
            ("word", "#define D_80100030 D_80100034\n", "defines a macro named `D_80100030`"),
            ("member", "#define round score\n", "defines a macro named `round`"),
            ("function_like", "#define round(x) ((x) + 1)\n", "defines a macro named `round`"),
            ("inactive", "#ifdef VERSION_PC\n#  define D_80100024 Rank_rows\n#endif\n", "defines a macro named `D_80100024`")):
        found = _sv(text, include_dir=headers(name, macro))
        assert len(found) == 1 and shows in found[0], (name, found)
    # an array neighbour has no member: its two symbols are the marker's names
    for name, macro, shows in (("array_view", "#define D_80100010 ((u16 *)D_80100010)\n", "defines a macro named `D_80100010`"),
                               ("array_word", "#define D_80100012 D_80100014\n", "defines a macro named `D_80100012`")):
        found = _sv(array, funcs=SV_CAM, include_dir=headers(name, macro))
        assert len(found) == 1 and shows in found[0], (name, found)
    # a member of the access that is an array: its name counts, its constant index is no name (`0x1` holds no `x1`)
    member = text.replace("extern s32 D_80100030", "extern u16 D_8010002A").replace("D_80100030", "D_8010002A").replace(
        "D_80100024[0].round", "D_80100024[0].f4[0x1]")
    assert _sv(member, include_dir=headers("index", "#define x1 2\n")) == []
    found = _sv(member, include_dir=headers("array_member", "#define f4 score\n"))
    assert len(found) == 1 and "defines a macro named `f4`" in found[0], found
    # other names change nothing: a longer name that holds one of them, another member of the record, another symbol
    other = "#define D_80100024_ROWS 4\n#define ROUND 3\n#define round_max 3\n#define score points\n#define D_80100034 D_80100038\n"
    assert _sv(text, include_dir=headers("other", other)) == []
    assert _sv(array, funcs=SV_CAM, include_dir=headers("other_array", other)) == []


# review m7-fp7symview1fix2 r1: `#define Round unsigned int` as a header may write it. The first three are the review's own;
# the project's two preprocessors take every one as that directive (the test below asks both) ...
SV_DEFINE_SPELLINGS = (
    ("form_feed_before_the_hash", "\f#define Round unsigned int\n"),
    ("vertical_tab_after_the_hash", "#\vdefine Round unsigned int\n"),
    ("form_feed_after_define", "#define\fRound unsigned int\n"),
    ("vertical_tab_before_the_hash", "\v#define Round unsigned int\n"),
    ("form_feed_after_the_hash", "#\fdefine Round unsigned int\n"),
    ("vertical_tab_after_define", "#define\vRound unsigned int\n"),
    ("every_white_space_at_once", " \f\t\v%:\v \f\tdefine\t\f \vRound unsigned int\n"),
    ("white_space_between_comments", "/* a */\f/* b */#\v/* c */define/* d */\f/* e */Round unsigned int\n"),
    ("nul", "\0#\0define\0Round unsigned int\n"),
    ("lone_cr_line_ends", "typedef int Pad;\r#define Round unsigned int\rtypedef int Pad2;\r"),
    ("cr_lf_line_ends", "typedef int Pad;\r\n\f#define\vRound unsigned int\r\n"),
    ("splice_with_white_space_before_the_line_end", "#define \\ \t\nRound unsigned int\n"),
    ("splice_before_a_lone_cr", "#def\\\rine Round unsigned int\r"),
    ("byte_order_mark", "\ufeff#define Round unsigned int\n"),
    # a literal that its line does not close runs to the end of that line: the `/*` after it opens no comment over the directive
    ("lone_apostrophe_before_a_comment_opener", "#if 0\ndon't /*\n#endif\n#define Round unsigned int\n/* */\n"),
    ("lone_double_quote_before_a_comment_opener", "#if 0\nsay \"no /*\n#endif\n#define Round unsigned int\n/* */\n"),
)
# ... and none of these, which hold the same words
SV_NO_DEFINE_SPELLINGS = (
    ("not_first_on_its_line", "typedef int Pad; \f#define Round unsigned int\n"),
    ("form_feed_in_a_comment", "/*\n\f#define Round unsigned int\n*/\n"),
    ("line_comment_spliced_with_white_space", "// a comment \\ \n#define Round unsigned int\n"),
    ("line_comment_spliced_before_a_lone_cr", "// a comment \\\r#define Round unsigned int\r"),
)


def test_symbol_view_reads_a_define_with_every_white_space_the_preprocessor_takes(tmp_path):
    # `_sv_macro_names` had a directive pattern of its own that knew spaces and tabs only: a form feed or a vertical tab before
    # `#`, after it or after `define` hid a header's macro from both refusals. It reads through the file's one directive reader
    # now (`macro_directives`), which takes a file's lines and white space as the preprocessor does
    def headers(name, port):                    # one include/ per case: the lint caches a directory's declarations
        inc = tmp_path / name / "include"
        (inc / "psyq").mkdir(parents=True)
        (inc / "common.h").write_text(SV_TYPES + "typedef signed int Round;\n")
        (inc / "port.h").write_bytes(port.encode("utf-8"))
        return str(inc)

    def compiled(name, spelling):               # the type of `extern Round Probe;` after the spelling, by both preprocessors
        path = tmp_path / f"{name}.c"
        path.write_bytes((spelling + "extern Round Probe;\n").encode("utf-8"))
        seen = set()
        for mode, flags in (("ps1", []), ("pc", ["-std=gnu17"])):
            r = subprocess.run([*fakematch._cpp_cmd(str(tmp_path), mode), *flags, "-P", "-E", str(path)], capture_output=True,
                               stdin=subprocess.DEVNULL)
            assert r.returncode == 0, (name, mode, r.stderr)
            seen.update(re.findall(rb"extern ([A-Za-z ]+) Probe ?;", b" ".join(r.stdout.split())))
        return seen

    text = SV_TEXT.replace(SV_TYPES, "")
    word = text.replace("extern s32 D_80100030;", "extern Round D_80100030;")
    assert _sv(word, include_dir=headers("typedef_alone", "")) == []
    for name, spelling in SV_DEFINE_SPELLINGS:
        assert compiled(name, spelling) == {b"unsigned int"}, name
        assert fakematch._sv_macro_names(spelling) == {"Round"}, name
        # the review's case: common.h's `typedef signed int Round;`, the word a Round, the macro in another header
        found = _sv(word, include_dir=headers(name, spelling))
        assert len(found) == 1 and "cannot resolve the integer type" in found[0], (name, found)
        # the same reader guards the marker's own names
        own = spelling.replace("Round unsigned int", "D_80100024 ((OtherRow *)D_80100024)")
        found = _sv(text, include_dir=headers(name + "_own", own))
        assert len(found) == 1 and "defines a macro named `D_80100024`" in found[0], (name, found)
    for name, spelling in SV_NO_DEFINE_SPELLINGS:
        assert compiled(name, spelling) == {b"Round"}, name
        assert fakematch._sv_macro_names(spelling) == set(), name
        assert _sv(word, include_dir=headers(name, spelling)) == [], name
    # in the C file itself (the lint does not order a `#define` against the declarations), and a name that goes on with a byte
    # above ASCII (a header is read as Latin-1): its ASCII part counts
    direct = SV_TYPES + "typedef signed int Round;\n" + word
    assert _sv(direct) == []
    found = _sv(direct.replace("extern Round D_80100030;", "extern Round D_80100030;\n\f#\vdefine\fRound unsigned int"))
    assert len(found) == 1 and "cannot resolve the integer type" in found[0], found
    assert fakematch._sv_macro_names("#define Round\xe9 unsigned int\n") == {"Round", "Round\xe9"}
    # the directive reader itself: the same directives, on the lines the preprocessor counts
    read = fakematch.macro_directives
    assert read("\ufeff\f#\vdefine\fA 1\r\n#define \\ \r\nB 2\r\n\0#\0undef\0A\r\n") == [(1, "define", "A", ["1"]), (2, "define", "B", ["2"]),
                                                                                    (4, "undef", "A", [])]
    assert read("int a;\r#define A 1\r// c \\\r#define B 2\r#define C \\\rA\r") == [(2, "define", "A", ["1"]), (5, "define", "C", ["A"])]


def test_symbol_view_the_citation_stands_at_the_views_declaration_or_at_its_record_type():
    # the comment above the view's own declaration instead of above the record's definition
    moved = SV_TEXT.replace(SV_CITE, "").replace("extern RankRow D_80100024[];", SV_CITE + "extern RankRow D_80100024[];")
    assert _sv(moved) == []
    # a function of the unit's link that this file does not define counts by its `type:func` symbol row, or by a default name
    assert len(_sv(SV_ARRAY)) == 1 and "`D_80100010`'s layout is not attested" in _sv(SV_ARRAY)[0]
    assert _sv(SV_ARRAY.replace("Cam_build", "func_80012340")) == []
    assert len(_sv(SV_ARRAY.replace("Cam_build", "D_80012340"))) == 1
    # two comments stacked above the declaration are one block; a comment after the declaration is not above it
    stacked = SV_TEXT.replace(SV_CITE, SV_CITE + "/* PS1 layout. */\n")
    assert _sv(stacked) == []
    after = SV_TEXT.replace(SV_CITE, "").replace("extern s32 D_80100030;\n", "extern s32 D_80100030;\n" + SV_CITE)
    assert len(_sv(after)) == 1 and "layout is not attested" in _sv(after)[0]
    # nor is the comment that ends the line of the declaration before: it is that declaration's
    trailing = SV_TEXT.replace(SV_CITE, "extern u8 D_80100000; /* Rank_clear clears it */\n")
    assert len(_sv(trailing)) == 1 and "layout is not attested" in _sv(trailing)[0]


def test_symbol_view_a_second_name_of_the_words_own_address_is_an_alias():
    text = SV_TEXT.replace("extern RankRow D_80100024[];", "extern s32 Round_alias[];").replace("D_80100024[0].round", "Round_alias[0]")
    found = _sv(text, {"Round_alias": 0x80100030})
    assert len(found) == 1 and "does not start before `D_80100030`" in found[0], found


def test_symbol_view_beside_its_own_symbol_is_map_draw_tiles_alone():
    # (iii)'s one exception (the ruling's F027): the yaw read by its own symbol and, once, as the angle record's second halfword
    decls = SV_ARRAY[:SV_ARRAY.index("/* FAKEMATCH")]
    mark = "/* FAKEMATCH(symbol-view): D_80100012 read as D_80100010[1] beside its own symbol (ruling FP7-Q1 2026-12-02) */\n"
    body = "s32 Map_draw_tiles(void) {\n    s32 yaw = D_80100012[0];\n    return yaw + D_80100010[1];\n}\n"
    assert _sv(decls + mark + body, funcs=SV_CAM) == []
    # without the words in the marker the mix is the plain (iii) finding, and the message names the exception
    plain = _sv(decls + mark.replace(" beside its own symbol", "") + body, funcs=SV_CAM)
    assert len(plain) == 1 and "the function also names `D_80100012`" in plain[0] and "beside its own symbol" in plain[0], plain
    # the words on a function that reads the word only through the view
    unused = _sv(decls + mark + body.replace("D_80100012[0]", "D_80100010[1]"), funcs=SV_CAM)
    assert len(unused) == 1 and "but the function never names `D_80100012`" in unused[0], unused
    # any other function: the exception is not a second form of the class
    other = _sv(decls + mark + body.replace("Map_draw_tiles", "func_A"), funcs=SV_CAM)
    assert len(other) == 1 and "is ruled for Map_draw_tiles only" in other[0], other
    # and it lifts nothing else: the view must still land on the word, and its layout must still be attested
    off = _sv(decls + mark.replace("D_80100010[1]", "D_80100010[2]") + body.replace("D_80100010[1]", "D_80100010[2]"), funcs=SV_CAM)
    assert len(off) == 1 and "must land on the word" in off[0], off
    bare = _sv(decls + mark + body)
    assert len(bare) == 1 and "layout is not attested" in bare[0], bare


def test_symbol_view_never_stands_with_an_excluded_form(tmp_path):
    # an excluded class beside it in the marker, and an excluded UB form in the marked body
    both = SV_TEXT.replace("FAKEMATCH(symbol-view)", "FAKEMATCH(symbol-view, overlap)")
    assert any("FAKEMATCH(overlap): an excluded class" in msg for _, msg in fakematch.marker_problems(both))
    body = SV_BODY.replace("void func_A(void) {\n", "void func_A(StgRec *rec) {\n    if (*(s32 *)((u8 *)rec + 0x44) != 0) rec->f40 = 1;\n")
    _repo(tmp_path, ["st05_func_A"], REC + SV_DECLS + SV_OTHER + SV_MARK + body)
    r = _check(tmp_path)
    assert r.returncode == 1 and "func_A: FAKEMATCH function holds an excluded UB-class form (cast-read" in r.stdout, r.stdout + r.stderr
    assert "FAKEMATCH(symbol-view)" not in r.stdout          # the class's own conditions hold: only the excluded form is flagged


def test_check_holds_a_symbol_view_marker_to_its_conditions(tmp_path):
    _, src = _repo(tmp_path, ["st05_func_A"], SV_TEXT)
    assert _check(tmp_path).returncode == 0 and _check(tmp_path, "--range", "HEAD").returncode == 0
    line = SV_TEXT[:SV_TEXT.index("/* FAKEMATCH")].count("\n") + 1
    commit = lambda what: git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", what)
    for what, text, shows in (
            ("alias", SV_TEXT.replace("extern RankRow D_80100024[];", 'extern RankRow D_80100024[] __asm__("D_80100020");'),
             "`D_80100024` is bound by an asm label"),
            ("sign", SV_TEXT.replace("extern s32 D_80100030;", "extern unsigned int D_80100030;"),
             "`D_80100024[0].round` is a s32 at 0x80100030, not the unsigned int `D_80100030` at 0x80100030"),
            ("citation", SV_TEXT.replace(SV_CITE, "/* The rank rows. */\n/* 0x10 bytes each. */\n"), "`D_80100024`'s layout is not attested")):
        src.write_text(text)
        commit(what)
        for extra in ((), ("--range", "HEAD~1")):
            r = _check(tmp_path, *extra)
            assert r.returncode == 1 and f"text.c:{line}: func_A: FAKEMATCH(symbol-view): {shows}" in r.stdout, (what, r.stdout + r.stderr)


def test_check_refuses_a_symbol_view_whose_chain_a_header_macro_shadows(tmp_path):
    # the macro names come from include/ in both modes: the working tree's, and with --range the head revision's
    (tmp_path / "include").mkdir()
    port = tmp_path / "include/port.h"
    port.write_text("#define ROUND_MAX 3\n")
    _repo(tmp_path, ["st05_func_A"], SV_TEXT)
    assert _check(tmp_path).returncode == 0 and _check(tmp_path, "--range", "HEAD").returncode == 0
    port.write_text("#define ROUND_MAX 3\n#define sint32 unsigned int\n")
    git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", "macro")
    for extra in ((), ("--range", "HEAD~1")):
        r = _check(tmp_path, *extra)
        assert r.returncode == 1 and "func_A: FAKEMATCH(symbol-view): the lint cannot resolve the integer type" in r.stdout, r.stdout + r.stderr


def test_check_reads_a_symbol_views_cited_function_from_the_scopes_symbol_rows(tmp_path):
    # the cited function is defined by another file of the unit's link: its `type:func` row in the scope's symbol file counts, in
    # the working tree and at the range's head; a data row, or a function row of another overlay, does not
    text = SV_TEXT.replace("Rank_clear", "Rank_wipe", 1)
    assert "Rank_wipe attests" in text and "void Rank_clear(" in text
    (tmp_path / "config").mkdir()
    rows = tmp_path / "config/symbols.us.ovl.st05.txt"
    rows.write_text("Rank_wipe = 0x80101000; // type:func\n")
    _repo(tmp_path, ["st05_func_A"], text)
    assert _check(tmp_path).returncode == 0 and _check(tmp_path, "--range", "HEAD").returncode == 0
    commit = lambda what: git(tmp_path, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", what)
    for what, old, new in (("data", "symbols.us.ovl.st05.txt", "Rank_wipe = 0x80101000; // size:0x4\n"),
                           ("other overlay", "symbols.us.ovl.st06.txt", "Rank_wipe = 0x80101000; // type:func\n")):
        rows.unlink()
        rows = tmp_path / "config" / old
        rows.write_text(new)
        git(tmp_path, "add", "-A", "config")
        commit(what)
        for extra in ((), ("--range", "HEAD~1")):
            r = _check(tmp_path, *extra)
            assert r.returncode == 1 and "func_A: FAKEMATCH(symbol-view): `D_80100024`'s layout is not attested" in r.stdout, (what, r.stdout + r.stderr)
