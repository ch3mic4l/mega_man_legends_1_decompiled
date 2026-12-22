"""tools/progress.py: reading C files for tiers, the function universe, the CSV row."""
import csv
import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import progress  # noqa: E402
import ninja_state  # noqa: E402

AS = "mipsel-linux-gnu-as"
needs_as = pytest.mark.skipif(shutil.which(AS) is None, reason="needs the mipsel binutils")


def write(tmp_path, name, text):
    p = tmp_path / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    return p


# --- the real preprocessor ---------------------------------------------------------------------

HACK = "-DMASPSX_INCLUDE_ASM_HACK"
FLAGS = ["-undef", "-nostdinc", f"-I{ROOT / 'include'}", "-DVERSION_US"]
needs_cpp = pytest.mark.skipif(shutil.which(progress.configure.CPP) is None,
                               reason="needs the build cpp (configure.CPP)")
pytestmark = needs_cpp


def classify(tmp_path, text, flags=FLAGS, name="game.c"):
    p = write(tmp_path, name, '#include "include_asm.h"\n' + text)
    return progress.classify_source(p.name, [*flags, f"-I{tmp_path}"], tmp_path)


# --- tiers -----------------------------------------------------------------------------------------

C_SAMPLE = '''\
#include "common.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_asm);

/* INCLUDE_ASM("asm/us/main/nonmatchings/game", func_commented); */
void func_plain(int a) {
    if (a) { return; }
    puts("} INCLUDE_ASM(\\"x\\", func_in_string);");
}

#ifdef NON_MATCHING
void func_functional(void *p) {
    *(int *)p = 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_functional);
#endif

#ifndef NON_MATCHING
static int func_static(int x, int (*cb)(int)) { return cb(x); }
#else
static int func_static(int x, int (*cb)(int)) { return 0; }
#endif

struct S { int a; int b; };
typedef struct { int c; } T;
int table[] = { 1, 2, 3 };
extern void func_extern(void);
int (*fp)(void) = 0;

#if 0
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_dead);
#elif VERSION_US
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_us);
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_other);
#endif
'''


@pytest.mark.parametrize("flags", [FLAGS, [*FLAGS, HACK]], ids=["plain", "asm-hack"])
def test_classify_source_tiers(tmp_path, flags):
    write(tmp_path, "common.h", "typedef int s32;\n")
    assert classify(tmp_path, C_SAMPLE, flags) == {
        "func_asm": "asm",
        "func_plain": "matching",
        "func_functional": "functional",
        "func_static": "matching",
        "func_us": "asm",
    }


def test_an_old_style_definition_is_seen(tmp_path):
    text = ("typedef int s32;\ntypedef short s16;\n"
            "s32 kr_one(obj, pl, arg)\nchar *obj;\nchar *pl;\ns16 arg;\n{\n    s32 x;\n    x = 1;\n    return x;\n}\n"
            "void after(void) {}\n"
            "#ifdef NON_MATCHING\nint kr_two(a)\nint a;\n{ return a; }\n#else\nINCLUDE_ASM(\"d\", kr_two);\n#endif\n")
    assert classify(tmp_path, text) == {"kr_one": "matching", "after": "matching", "kr_two": "functional"}


def test_old_style_looking_prototypes_and_calls_are_no_definitions(tmp_path):
    text = ("typedef int s32;\ns32 proto(a, b);\ns32 other(s32 a);\nextern s32 proto2(a);\n"
            "int attr(a) __attribute__((unused));\n"
            "int var = 3;\nvoid real(void) { proto(1, 2); }\n")
    assert classify(tmp_path, text) == {"real": "matching"}


@pytest.mark.parametrize("trailer", ['__asm__("label")', '__asm("label")', "__attribute__((unused))", "__attribute((unused))"])
def test_a_prototype_with_a_gnu_trailer_does_not_take_the_next_definition(tmp_path, trailer):
    text = f"int alias(int) {trailer};\nvoid real(void) {{}}\n"
    assert classify(tmp_path, text) == {"real": "matching"}


@pytest.mark.parametrize("spec", ["static inline", "inline static", "static __inline__", "__inline static",
                                  "static __inline", "static inline __attribute__((unused))"])
def test_a_static_inline_helper_is_no_function(tmp_path, spec):
    text = f"{spec} int helper(int a) {{ return a + 1; }}\nvoid real(void) {{ helper(1); }}\n"
    assert classify(tmp_path, text) == {"real": "matching"}


def test_a_static_inline_helper_leaves_its_neighbours_and_old_style_definitions_alone(tmp_path):
    text = ("static inline int h(int a) { if (a) { return 1; } return 0; }\n"
            "int kr(a)\nint a;\n{ return a; }\n"
            "static inline int h2(a)\nint a;\n{ return a; }\n"
            "static int plain_static(void) { return 0; }\n"
            "int inline_in_name(void) { return 0; }\n")
    assert classify(tmp_path, text) == {"kr": "matching", "plain_static": "matching", "inline_in_name": "matching"}


def test_a_static_in_a_parameter_or_attribute_is_not_the_functions_storage_class(tmp_path):
    text = ("inline int real(int a[static 1]) { return a[0]; }\n"
            "static int sized(int a[static inline_n]) { return a[0]; }\n")
    assert classify(tmp_path, text) == {"real": "matching", "sized": "matching"}


def test_specifiers_drop_strings_and_gnu_groups():
    header = 'inline __attribute__((section("static"))) int f(int a[static 1])'
    assert "static" not in progress.specifiers(header, header.index("f("))


def test_include_asm_inside_a_non_matching_block(tmp_path):
    # the asm only exists in the PC build: the matching build has no such function at all
    assert classify(tmp_path, '#ifdef NON_MATCHING\nINCLUDE_ASM("d", f);\n#endif\n') == {}
    # C in the matching build that the NON_MATCHING build swaps for asm is inconsistent
    with pytest.raises(progress.ScanError, match="not in the NON_MATCHING build"):
        classify(tmp_path, '#ifdef NON_MATCHING\nINCLUDE_ASM("d", f);\n#else\nvoid f(void) {}\n#endif\n')


def test_a_function_defined_twice_is_an_error(tmp_path):
    with pytest.raises(progress.ScanError, match="defined twice"):
        classify(tmp_path, 'INCLUDE_ASM("d", f);\nvoid f(void) {}\n')
    with pytest.raises(progress.ScanError, match="defined twice"):
        classify(tmp_path, 'INCLUDE_ASM("d", f);\nINCLUDE_ASM("d", f);\n')


def test_the_preprocessors_own_errors_are_errors(tmp_path):
    with pytest.raises(progress.ScanError, match="unterminated"):
        classify(tmp_path, "#ifdef A\nvoid f(void) {}\n")
    with pytest.raises(progress.ScanError, match="#endif"):
        classify(tmp_path, "#endif\n")
    with pytest.raises(progress.ScanError, match="cannot find|No such file|nope"):
        classify(tmp_path, '#include "nope.inc.c"\n')


# what the old hand-written condition reader got wrong (reviewer, r1): the real cpp does not

def test_a_define_that_changes_a_condition_is_honoured(tmp_path):
    text = '#define USE_ASM 1\n#if USE_ASM\nINCLUDE_ASM("d", f);\n#else\nvoid f(void) {}\n#endif\n'
    assert classify(tmp_path, text) == {"f": "asm"}


def test_an_undef_of_non_matching_is_honoured(tmp_path):
    text = ('#undef NON_MATCHING\n#ifdef NON_MATCHING\nvoid f(void) {}\n#else\nINCLUDE_ASM("d", f);\n#endif\n')
    assert classify(tmp_path, text) == {"f": "asm"}


def test_octal_literals_in_conditions_are_octal(tmp_path):
    text = '#if 010 == 8\nINCLUDE_ASM("d", f);\n#else\nvoid f(void) {}\n#endif\n'
    assert classify(tmp_path, text) == {"f": "asm"}


def test_macros_from_headers_and_arithmetic_conditions_are_evaluated(tmp_path):
    write(tmp_path, "cfg.h", "#define LEVEL 3\n")
    text = '#include "cfg.h"\n#if LEVEL > 2 && (LEVEL & 1)\nvoid f(void) {}\n#else\nINCLUDE_ASM("d", f);\n#endif\n'
    assert classify(tmp_path, text) == {"f": "matching"}


def test_a_function_generated_by_a_macro_is_seen(tmp_path):
    assert classify(tmp_path, "#define DEF(n) void n(void) {}\nDEF(f)\n") == {"f": "matching"}


@pytest.mark.parametrize("flags", [FLAGS, [*FLAGS, HACK]], ids=["plain", "asm-hack"])
def test_a_definition_in_a_header_is_not_the_units(tmp_path, flags):
    write(tmp_path, "inl.h", "static inline int helper(void) { return 1; }\n")
    assert classify(tmp_path, '#include "inl.h"\nINCLUDE_ASM("d", f);\n', flags) == {"f": "asm"}


def test_included_c_fragments_are_followed(tmp_path):
    write(tmp_path, "common/shared.inc.c", 'INCLUDE_ASM("d", shared_asm);\nvoid shared_c(void) {}\n')
    got = classify(tmp_path, '#include "shared.inc.c"\nvoid own(void) {}\n', [*FLAGS, f"-I{tmp_path / 'common'}"])
    assert got == {"shared_asm": "asm", "shared_c": "matching", "own": "matching"}


def test_the_hack_wrapper_must_carry_the_marker(tmp_path):
    text = "void __maspsx_include_asm_hack_f() { __asm__(\"nop\"); }\n"
    with pytest.raises(progress.ScanError, match="no include-asm marker"):
        classify(tmp_path, text)


def test_unit_cpp_flags_are_the_builds(tmp_path):
    assert progress.unit_cpp_flags("main/game", "src/main/game.c") == [*progress.configure.unit_compiler(
        progress.configure.load_yaml("config/compilers.yaml"), "main")["cpp"]["flags"], HACK]
    assert HACK not in progress.unit_cpp_flags("logo/main", "src/logo/main.c")
    assert HACK not in progress.unit_cpp_flags("st05/title_intro_raid_scenes", "src/ovl/st05/title_intro_raid_scenes.c")
    with pytest.raises(progress.ScanError, match="no link unit"):
        progress.unit_cpp_flags("nope/x", "src/nope/x.c")


def test_a_file_with_its_own_g0_has_no_include_asm_hack():
    """main's per-file overrides (config/compilers.yaml `files:`): cd_loader.c and game_states.c (D1 amendment 2026-10-02) compile at
    -G0, so no hack define; any other main file has it."""
    assert HACK not in progress.unit_cpp_flags("main/cd_loader", "src/main/cd_loader.c")
    assert HACK not in progress.unit_cpp_flags("main/game_states", "src/main/game_states.c")
    assert HACK in progress.unit_cpp_flags("main/game", "src/main/game.c")


# --- the universe and the totals -----------------------------------------------------------------

OBJ_ASM = """\
    .text
    .globl f_a
    .type f_a, @function
f_a:
    nop
    nop
    .size f_a, . - f_a
    .globl f_b
    .type f_b, @function
f_b:
    nop
    .size f_b, . - f_b
    .globl f_b.NON_MATCHING
    .type f_b.NON_MATCHING, @object
f_b.NON_MATCHING:
    .size f_b.NON_MATCHING, 4
    .globl label_only
label_only:
    nop
"""


def assemble(tmp_path, name, text):
    s = write(tmp_path, f"{name}.s", text)
    o = tmp_path / f"{name}.o"
    subprocess.run([AS, "-march=r3000", "-o", str(o), str(s)], check=True)
    return o


@needs_as
def test_object_functions_are_the_sized_function_symbols(tmp_path):
    assert progress.object_functions(assemble(tmp_path, "t", OBJ_ASM)) == {"f_a": 8, "f_b": 4}


CPP = ["-undef", "-nostdinc", f"-I{ROOT / 'include'}"]


def project(tmp_path, c_text, category="main"):
    """A scratch project: one unit whose expected object has f_a (8 bytes) and f_b (4 bytes)."""
    assemble(tmp_path, "expected", OBJ_ASM)
    (tmp_path / "src").mkdir(exist_ok=True)
    if not (tmp_path / "include").exists():
        (tmp_path / "include").symlink_to(ROOT / "include")  # the unit's own flags say -Iinclude
    write(tmp_path, "src/game.c", '#include "include_asm.h"\n' + c_text)
    unit = {"name": "main/game", "category": category, "source": "src/game.c", "target": "expected.o"}
    (tmp_path / "objdiff.json").write_text(json.dumps({"units": [{
        "name": unit["name"], "target_path": unit["target"], "base_path": "build.o",
        "metadata": {"source_path": unit["source"], "progress_categories": [category]}}]}))
    return unit


@needs_as
def test_measure_unit_pairs_tiers_with_sizes(tmp_path):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\nvoid f_b(void) {}\n')
    assert progress.measure_unit(tmp_path, unit, cpp_flags=CPP) == {"f_a": ("asm", 8), "f_b": ("matching", 4)}


@needs_as
def test_a_function_missing_from_the_source_is_an_error(tmp_path):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\n')
    with pytest.raises(progress.ScanError, match="f_b"):
        progress.measure_unit(tmp_path, unit, cpp_flags=CPP)


@needs_as
def test_a_function_not_in_the_original_is_a_warning(tmp_path):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\nINCLUDE_ASM("d", f_b);\nstatic int helper(void) { return 0; }\n')
    warned = []
    got = progress.measure_unit(tmp_path, unit, warned.append, CPP)
    assert set(got) == {"f_a", "f_b"} and len(warned) == 1 and "helper" in warned[0]


@needs_as
def test_a_static_inline_helper_is_not_warned_about(tmp_path):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\nINCLUDE_ASM("d", f_b);\nstatic inline int helper(void) { return 0; }\n')
    warned = []
    assert set(progress.measure_unit(tmp_path, unit, warned.append, CPP)) == {"f_a", "f_b"} and warned == []


@needs_as
def test_an_inline_function_with_a_static_parameter_is_still_a_function(tmp_path):
    src = 'INCLUDE_ASM("d", f_b);\ninline int f_a(int a[static 1]) { return a[0]; }\n'
    got = progress.measure_unit(tmp_path, project(tmp_path, src), [].append, CPP)
    assert set(got) == {"f_a", "f_b"}


@needs_as
def test_an_unknown_inline_function_with_a_static_parameter_still_warns(tmp_path):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\nINCLUDE_ASM("d", f_b);\ninline int helper(int a[static 1]) { return a[0]; }\n')
    warned = []
    assert set(progress.measure_unit(tmp_path, unit, warned.append, CPP)) == {"f_a", "f_b"} and len(warned) == 1 and "helper" in warned[0]


def test_totals_add_functions_and_bytes_per_category_and_tier():
    units = [({"category": "main"}, {"a": ("asm", 8), "b": ("matching", 4)}),
             ({"category": "logo"}, {"c": ("functional", 16), "d": ("asm", 4)})]
    t = progress.totals(units)
    assert t["main"]["asm"] == [1, 8] and t["main"]["matching"] == [1, 4]
    assert t["logo"]["functional"] == [1, 16] and t["logo"]["asm"] == [1, 4]
    assert t["total"] == {"asm": [2, 12], "functional": [1, 16], "matching": [1, 4], "fakematch": [0, 0], "ps1exact": [0, 0],
                          "handasm": [0, 0]}
    assert t["ovl-sup"] == {"asm": [0, 0], "functional": [0, 0], "matching": [0, 0], "fakematch": [0, 0], "ps1exact": [0, 0],
                            "handasm": [0, 0]}
    table = progress.format_table(t)
    assert "total" in table.splitlines()[-1] and "25.00" in table


def test_units_of_objdiff_json_need_a_known_category(tmp_path):
    (tmp_path / "objdiff.json").write_text(json.dumps({"units": [{
        "name": "x", "target_path": "t.o", "base_path": "b.o",
        "metadata": {"source_path": "x.c", "progress_categories": ["sdk"]}}]}))
    with pytest.raises(SystemExit, match="unknown progress category"):
        progress.load_units(tmp_path)


# --- the CSV ---------------------------------------------------------------------------------------

def zero_totals():
    return progress.totals([])


def test_csv_header_and_row_agree_and_cover_every_category_and_tier():
    header = progress.csv_header()
    row = progress.csv_row(zero_totals(), "2026-09-28", "abc1234")
    assert list(row) == header and len(header) == 2 + 6 * 2 * 6     # three old tiers, then fakematch, ps1exact, handasm
    assert "ovl-sup_bytes_functional" in header and "total_funcs_matching" in header
    # the fakematch columns come after every old column (old rows keep their meaning)
    assert header[:2 + 6 * 2 * 3] == progress.old_csv_header()
    assert header[2 + 6 * 2 * 3:2 + 6 * 2 * 3 + 2] == ["total_funcs_fakematch", "total_bytes_fakematch"]


def test_fakematch_is_credited_in_the_percentage_and_counted_apart():
    units = [({"category": "main"}, {"a": ("asm", 8), "b": ("matching", 4), "c": ("fakematch", 4), "d": ("functional", 4)})]
    t = progress.totals(units)
    assert t["main"]["fakematch"] == [1, 4] and t["main"]["matching"] == [1, 4]
    line = [ln for ln in progress.format_table(t).splitlines() if ln.startswith("main")][0]
    assert " 50.00" in line                      # (1 matching + 1 fakematch) of 4 functions, (4 + 4) of 20 bytes is 40.00
    assert "40.00" in line


def test_an_old_header_gets_the_new_columns_and_its_rows_read_as_zero(tmp_path):
    path = tmp_path / "progress.csv"
    old = progress.old_csv_header()
    old_row = ",".join(["2026-09-28", "a"] + ["0"] * (len(old) - 2))
    path.write_text(",".join(old) + "\n" + old_row + "\n")
    t = zero_totals()
    assert progress.append_row(path, progress.csv_row(t, "2026-09-29", "b")) is False    # same numbers: fakematch reads 0
    lines = path.read_text().splitlines()
    assert lines[0].split(",") == progress.csv_header() and lines[1] == old_row          # header migrated, old row untouched
    t["total"]["fakematch"] = [2, 16]
    assert progress.append_row(path, progress.csv_row(t, "2026-09-30", "c")) is True
    _, rows = progress.read_rows(path)
    assert rows[0]["total_funcs_fakematch"] == "0" and rows[1]["total_funcs_fakematch"] == "2"
    assert path.read_text().splitlines()[1] == old_row


def test_append_row_creates_the_file_and_skips_an_unchanged_state(tmp_path):
    path = tmp_path / "progress.csv"
    t = zero_totals()
    assert progress.append_row(path, progress.csv_row(t, "2026-09-28", "a")) is True
    assert progress.append_row(path, progress.csv_row(t, "2026-09-29", "b")) is False
    t["main"]["matching"] = [1, 8]
    t["total"]["matching"] = [1, 8]
    assert progress.append_row(path, progress.csv_row(t, "2026-09-30", "c")) is True
    rows = list(csv.DictReader(open(path)))
    assert [r["date"] for r in rows] == ["2026-09-28", "2026-09-30"]
    assert rows[1]["main_funcs_matching"] == "1" and rows[1]["main_bytes_matching"] == "8"
    assert path.read_text().count("date,commit") == 1


def test_append_row_refuses_a_file_with_other_columns(tmp_path):
    path = tmp_path / "progress.csv"
    path.write_text("date,commit,something\n")
    with pytest.raises(SystemExit, match="header differs"):
        progress.append_row(path, progress.csv_row(zero_totals(), "2026-09-28", "a"))
    assert path.read_text() == "date,commit,something\n"


@needs_as
def test_main_prints_and_only_writes_with_the_flag(tmp_path, capsys):
    project(tmp_path, 'INCLUDE_ASM("d", f_a);\nvoid f_b(void) {}\n')
    csv_path = tmp_path / "out" / "progress.csv"
    csv_path.parent.mkdir()
    base = ["--project", str(tmp_path), "--csv", str(csv_path), "--date", "2026-09-28"]
    assert progress.main(base) == 0
    out = capsys.readouterr().out
    assert "main" in out and not csv_path.exists()
    assert progress.main([*base, "--write"]) == 0
    rows = list(csv.DictReader(open(csv_path)))
    assert len(rows) == 1 and rows[0]["date"] == "2026-09-28"
    assert rows[0]["main_funcs_asm"] == "1" and rows[0]["main_funcs_matching"] == "1"
    assert rows[0]["main_bytes_asm"] == "8" and rows[0]["main_bytes_matching"] == "4"
    assert rows[0]["total_funcs_asm"] == "1" and rows[0]["logo_funcs_asm"] == "0"
    assert progress.main([*base, "--write"]) == 0
    assert "nothing appended" in capsys.readouterr().out
    assert len(list(csv.DictReader(open(csv_path)))) == 1


@needs_as
def test_main_reports_a_missing_expected_object(tmp_path, capsys):
    project(tmp_path, "")
    (tmp_path / "expected.o").unlink()
    assert progress.main(["--project", str(tmp_path)]) == 1
    assert "make expected" in capsys.readouterr().err


# --- the environment skip: only a stale object of the unit itself ------------------------------------------

UNRELATED_STALE = {"expected", "expected/us/other.c.o"}


@needs_as
@pytest.mark.parametrize("c_text, message", [
    ('#include "nope.inc.c"\n', "cannot find|No such file|nope"),                                     # preprocessing
    ("#ifdef A\nvoid f_a(void) {}\n", "unterminated"),
    ('INCLUDE_ASM("d", f_a);\nvoid f_a(void) {}\nvoid f_b(void) {}\n', "defined twice"),              # classification
    ('INCLUDE_ASM("d", f_b);\n#ifdef NON_MATCHING\nINCLUDE_ASM("d", f_a);\n#else\nvoid f_a(void) {}\n#endif\n', "not in the NON_MATCHING build"),
])
def test_a_source_defect_fails_with_every_target_out_of_date(tmp_path, monkeypatch, c_text, message):
    unit = project(tmp_path, c_text)
    monkeypatch.setattr(ninja_state, "out_of_date", lambda target: True)
    with pytest.raises(progress.ScanError, match=message):
        ninja_state.measure_or_skip(tmp_path, unit, cpp_flags=CPP)


@needs_as
def test_a_missing_function_fails_when_only_another_target_is_out_of_date(tmp_path, monkeypatch):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\n')
    asked = []
    monkeypatch.setattr(ninja_state, "out_of_date", lambda target: asked.append(target) or target in UNRELATED_STALE)
    with pytest.raises(progress.MissingFunctionsError, match="f_b"):
        ninja_state.measure_or_skip(tmp_path, unit, cpp_flags=CPP)
    assert asked == [unit["target"]]                                                                    # never the aggregate `expected`


@needs_as
def test_a_missing_function_is_skipped_when_its_own_object_is_out_of_date(tmp_path, monkeypatch):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\n')
    monkeypatch.setattr(ninja_state, "out_of_date", lambda target: target == unit["target"])
    with pytest.raises(pytest.skip.Exception, match="make expected"):
        ninja_state.measure_or_skip(tmp_path, unit, cpp_flags=CPP)


@needs_as
def test_a_healthy_unit_is_measured_whatever_is_out_of_date(tmp_path, monkeypatch):
    unit = project(tmp_path, 'INCLUDE_ASM("d", f_a);\nvoid f_b(void) {}\n')
    monkeypatch.setattr(ninja_state, "out_of_date", lambda target: True)
    assert ninja_state.measure_or_skip(tmp_path, unit, cpp_flags=CPP) == {"f_a": ("asm", 8), "f_b": ("matching", 4)}


# --- objdiff cross-check -----------------------------------------------------------------------------

@needs_as
def test_a_marked_function_is_fakematch_in_main_only(tmp_path, capsys):
    project(tmp_path, 'INCLUDE_ASM("d", f_a);\n/* FAKEMATCH(D7): a pointer across a call (refused 2026-11-02) */\nvoid f_b(void) {}\n')
    unit = progress.load_units(tmp_path)[0]
    assert progress.measure_unit(tmp_path, unit)["f_b"][0] == "matching"
    assert progress.measure_unit(tmp_path, unit, fakematch_tier=True)["f_b"][0] == "fakematch"
    assert progress.main(["--project", str(tmp_path)]) == 0
    assert "fakematch" in capsys.readouterr().out


def test_check_objdiff_counts_fakematch_as_matched():
    per_unit = [({"name": "u1", "category": "main"}, {"a": ("fakematch", 4), "b": ("matching", 4)})]
    good = {"units": [{"name": "u1", "measures": {"total_functions": 2, "matched_functions": 2}}]}
    assert progress.check_objdiff(per_unit, good) == []


def test_check_objdiff_compares_function_counts_per_unit():
    per_unit = [({"name": "u1", "category": "main"}, {"a": ("asm", 4), "b": ("matching", 4)}),
                ({"name": "u2", "category": "main"}, {"c": ("asm", 4)})]
    good = {"units": [{"name": "u1", "measures": {"total_functions": 2, "matched_functions": 1}},
                      {"name": "u2", "measures": {"total_functions": 1}}]}
    assert progress.check_objdiff(per_unit, good) == []
    bad = {"units": [{"name": "u1", "measures": {"total_functions": 3, "matched_functions": 0}}]}
    problems = progress.check_objdiff(per_unit, bad)
    assert len(problems) == 3
    assert any("3 functions" in p for p in problems) and any("matched 0" in p for p in problems)
    assert any("u2: missing" in p for p in problems)


# --- the real tree ---------------------------------------------------------------------------------

def test_every_function_of_the_built_tree_is_in_a_tier():
    if not (ROOT / "objdiff.json").exists():
        return  # generated by `make`
    units = progress.load_units(ROOT)
    if not all((ROOT / u["target"]).exists() for u in units):
        return  # `make expected` not run
    per_unit = [(u, ninja_state.measure_or_skip(ROOT, u)) for u in units]
    t = progress.totals(per_unit)
    assert {u["category"] for u in units} == set(progress.CATEGORIES)
    assert t["total"]["asm"][0] + t["total"]["functional"][0] + t["total"]["matching"][0] > 10000
    assert sum(t[c][k][0] for c in progress.CATEGORIES for k in progress.TIERS) == sum(
        t["total"][k][0] for k in progress.TIERS)


def test_the_committed_csv_has_this_scripts_header():
    # the current header, or one of the earlier ones it extends (before the ps1exact columns, 2026-12-15, or the handasm
    # columns, 2026-12-16; not the pre-fakematch one): the next `--write` upgrades it in place
    path = ROOT / "docs" / "progress.csv"
    header = path.read_text().splitlines()[0].split(",")
    assert header == progress.csv_header() or header in progress.old_csv_headers()[1:]


def test_an_old_style_definition_with_a_function_pointer_parameter_is_seen(tmp_path):
    # an identifier list with the parameter declarations after it (the one definition shape the original's code needs for a narrowed argument)
    text = ("typedef int s32;\n"
            "s32 f_knr(a, cb, n)\ns32 *a;\nvoid (*cb)(s32);\nshort n;\n{\n    return n;\n}\n"
            "s32 f_before(s32 x) { return x; }\n"
            "s32 f_proto(s32);\n"
            "s32 f_attr(s32) __attribute__((unused));\n"
            "s32 f_after(s32 x) { return x; }\n")
    assert classify(tmp_path, text) == {"f_knr": "matching", "f_before": "matching", "f_after": "matching"}


def test_a_header_shaped_string_is_not_an_old_style_header(tmp_path):
    # `fake(x) trailing` inside a string literal (a _Static_assert message) must not start a K&R header
    text = ('_Static_assert(1, "fake(x) trailing");\n'
            'void actual(void) {}\n'
            'void f_char(void) { char c = \'(\'; }\n'
            'int g = sizeof(int) + 1; /* not a header */\n'
            'void after(void) {}\n')
    assert classify(tmp_path, text) == {"actual": "matching", "f_char": "matching", "after": "matching"}


# --- dual entries: PS1_ENTRY_ALIAS ([M42], include/entryalias.h) ---------------------------------------

ALIAS_HEAD = '#include "entryalias.h"\n'


def test_an_entry_alias_counts_with_its_owner(tmp_path):
    """form (i): the alias has no tier of its own; it is neither C nor INCLUDE_ASM'd, and takes its owner's tier."""
    text = ALIAS_HEAD + "void f_host(void) {}\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n"
    assert classify(tmp_path, text) == {"f_host": "matching", "f_tail": "matching"}
    aliases = {}
    p = write(tmp_path, "g2.c", '#include "include_asm.h"\n' + text)
    progress.classify_source(p.name, [*FLAGS, f"-I{tmp_path}"], tmp_path, aliases)
    assert aliases == {"f_tail": "f_host"}


def test_an_entry_alias_with_forward_counts_with_its_target(tmp_path):
    """form (ii): the alias counts with FORWARD's target, not with the owner whose nop prefix holds its first word."""
    text = (ALIAS_HEAD + "void f_idle(void) {}\n"
            "#ifdef NON_MATCHING\nvoid f_body(void) {}\n#else\nINCLUDE_ASM(\"d\", f_body);\n#endif\n"
            "PS1_ENTRY_ALIAS(f_face, f_idle, 28, 192, FORWARD(f_body));\n")
    assert classify(tmp_path, text) == {"f_idle": "matching", "f_body": "functional", "f_face": "functional"}


def test_an_entry_alias_in_a_g_unit_is_read_too(tmp_path):
    text = ALIAS_HEAD + "void f_host(void) {}\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n"
    assert classify(tmp_path, text, [*FLAGS, HACK]) == {"f_host": "matching", "f_tail": "matching"}


@pytest.mark.parametrize("text, message", [
    ("PS1_ENTRY_ALIAS(f_tail, f_gone, 8, 12, STOP);\n", "names f_gone, which this file does not define"),
    ("void f_host(void) {}\nvoid f_tail(void) {}\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n", "also defined in C or INCLUDE_ASM'd"),
    ("void f_host(void) {}\nINCLUDE_ASM(\"d\", f_tail);\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n",
     "also defined in C or INCLUDE_ASM'd"),
    ("void f_host(void) {}\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n",
     "appears twice"),
    ("void f_host(void) {}\n#ifndef NON_MATCHING\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n#endif\n",
     "differs between the matching and the NON_MATCHING build"),
])
def test_a_broken_entry_alias_is_an_error(tmp_path, text, message):
    with pytest.raises(progress.ScanError, match=message):
        classify(tmp_path, ALIAS_HEAD + text)


@needs_as
def test_measure_unit_counts_an_alias_with_its_owner_and_its_own_size(tmp_path):
    """The expected object has f_a (8 B) and f_b (4 B): with f_b an alias into f_a nothing is "neither defined in C nor INCLUDE_ASM'd",
    f_b keeps its own symbol's size, and under the fakematch tier it follows its owner's marker."""
    text = ALIAS_HEAD + "void f_a(void) {}\nPS1_ENTRY_ALIAS(f_b, f_a, 4, 4, STOP);\n"
    unit = project(tmp_path, text)
    assert progress.measure_unit(tmp_path, unit, cpp_flags=CPP) == {"f_a": ("matching", 8), "f_b": ("matching", 4)}
    marked = ALIAS_HEAD + "/* FAKEMATCH(D7): a pointer across a call (refused 2026-11-02) */\nvoid f_a(void) {}\nPS1_ENTRY_ALIAS(f_b, f_a, 4, 4, STOP);\n"
    unit = project(tmp_path, marked)
    assert progress.measure_unit(tmp_path, unit, cpp_flags=CPP, fakematch_tier=True) == {"f_a": ("fakematch", 8), "f_b": ("fakematch", 4)}
    without = project(tmp_path, "void f_a(void) {}\n")
    with pytest.raises(progress.MissingFunctionsError, match="neither defined in C nor INCLUDE_ASM'd, e.g. f_b"):
        progress.measure_unit(tmp_path, without, cpp_flags=CPP)
