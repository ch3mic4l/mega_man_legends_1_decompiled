"""tools/fakematch.py: the FAKEMATCH marker (user ruling 2026-11-16)."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fakematch  # noqa: E402

TOOL = ROOT / "tools" / "fakematch.py"
MARK = "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"


def test_a_marker_names_the_definition_below_it():
    text = "s32 x;\n" + MARK + "void f(StgRec *a)\n{\n}\nvoid g(void) {}\n"
    assert fakematch.markers(text) == [(2, "f", ["D7"], "a pointer held across a call (refused 2026-11-02)")]
    assert fakematch.marked(text) == {"f": ["D7"]}


def test_several_classes_and_their_rules():
    text = "/* FAKEMATCH(D7, reload-block): two devices (refused 2026-11-03) */\nvoid f(void) {}\n"
    assert fakematch.marked(text) == {"f": ["D7", "reload-block"]}
    assert fakematch.accepted_rules(["D7", "reload-block"]) == {"D7", "D1"}
    assert fakematch.accepted_rules(["D14", "D16"]) == set()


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


def test_body_check_flags_a_dropped_local_and_a_changed_statement(tmp_path):
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("s32 var_s0, n;", "s32 var_s0;"))
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout
    r = _promote(tmp_path / "b", WRAP.format(body=FUNC_A, name="func_A"), MARK + FUNC_A.replace("sel + 1", "sel + 2"))
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout


def test_body_check_flags_a_promotion_from_include_asm(tmp_path):
    r = _promote(tmp_path, 'INCLUDE_ASM("x", func_A);\n', MARK + FUNC_A)
    assert r.returncode == 1 and "promoted from INCLUDE_ASM" in r.stdout, r.stdout


def test_body_check_allows_a_later_consistent_rename_of_default_names_only(tmp_path):
    before = WRAP.format(body=FUNC_A, name="func_A")
    _promote(tmp_path, before, MARK + FUNC_A)
    src = tmp_path / "src/ovl/st05/text.c"
    src.write_text(MARK + FUNC_A.replace("var_s0", "count").replace("f4D", "level"))     # a [sym] naming pass
    _commit(tmp_path, "[sym] names")
    assert _check(tmp_path).returncode == 0, _check(tmp_path).stdout
    src.write_text(MARK + FUNC_A.replace("sel", "mode"))      # `sel` was no default name: a change, not a naming pass
    r = _check(tmp_path)
    assert r.returncode == 1 and "body differs" in r.stdout, r.stdout


def test_body_check_follows_a_renamed_function_and_a_moved_file(tmp_path):
    _promote(tmp_path, WRAP.format(body=FUNC_A.replace("func_A", "func_80101234"), name="func_80101234"),
             MARK + FUNC_A.replace("func_A", "func_80101234"), name="Stg_thing")
    (tmp_path / "src/ovl/st05/text.c").unlink()
    (tmp_path / "src/ovl/st05/text_80101234.c").write_text(MARK + FUNC_A.replace("func_A", "Stg_thing"))
    _commit(tmp_path, "[sym] split and name")
    assert _check(tmp_path).returncode == 0, _check(tmp_path).stdout
    (tmp_path / "src/ovl/st05/text_80101234.c").write_text(MARK + FUNC_A.replace("func_A", "Stg_thing").replace("u8", "s16"))
    r = _check(tmp_path)
    assert r.returncode == 1 and "Stg_thing: FAKEMATCH body differs" in r.stdout and "named Stg_thing" not in r.stdout, r.stdout


def test_body_check_honours_an_acknowledged_exact_body(tmp_path):
    after = MARK + FUNC_A.replace("u8 sel", "s32 sel")
    r = _promote(tmp_path, WRAP.format(body=FUNC_A, name="func_A"), after)
    assert r.returncode == 1
    toks = fakematch.pick_definition(fakematch.definitions(after), "func_A")[0]
    (tmp_path / "config").mkdir()
    (tmp_path / fakematch.ACK_PATH).write_text(f"# why\nsrc/ovl/st05/text.c func_A {fakematch.body_hash(toks)} accepted (test)\n")
    assert _check(tmp_path).returncode == 0
    (tmp_path / "src/ovl/st05/text.c").write_text(after.replace("+ 1", "+ 3"))     # any later change is checked again
    assert _check(tmp_path).returncode == 1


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
