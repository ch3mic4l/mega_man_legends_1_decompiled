"""tools/pc/untested_functional.py: FUNCTIONAL functions and the functional test that covers each (synthetic trees, no game data)."""
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import untested_functional as uf  # noqa: E402

progress = uf.progress
FLAGS = ["-undef", "-nostdinc", f"-I{ROOT / 'include'}", "-DVERSION_US"]
needs_cpp = pytest.mark.skipif(shutil.which(progress.configure.CPP) is None, reason="needs the build cpp (configure.CPP)")


def write(root, name, text):
    p = Path(root) / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    return p


def rec(unit, name, body="", helper=False, static=False, size=100):
    return {"unit": unit, "name": name, "size": None if helper else size, "helper": helper, "static": static, "body": body}


def unit(name, records, extra_defs=None):
    defs = {r["name"]: r["body"] for r in records}
    defs.update(extra_defs or {})
    return {"unit": name, "records": records, "defs": defs}


def classes(recs):
    return {(r["unit"], r["name"]): (r["class"], r["evidence"]) for r in recs}


# --- tested --------------------------------------------------------------------------------------

def test_tested_by_registry_overlay_main_and_dbl():
    units = [unit("st0a", [rec("st0a", "func_8010F1F0")]), unit("main", [rec("main", "func_80012345"), rec("main", "func_80054321")])]
    got = classes(uf.classify(units, {"st0a_func_8010F1F0", "func_80012345", "main_func_80054321_dbl"}, {}))
    assert got[("st0a", "func_8010F1F0")] == ("tested", "registry st0a_func_8010F1F0")
    assert got[("main", "func_80012345")] == ("tested", "registry func_80012345")
    assert got[("main", "func_80054321")] == ("tested", "registry main_func_80054321_dbl")


def test_registry_prefers_the_longest_unit():
    # st1 and st1a: `st1a_func_x` is st1a's function
    assert uf.registry_targets({"st1a_func_x"}, ["st1", "st1a"]) == {("main", "st1a_func_x"): "st1a_func_x",
                                                                     ("st1a", "func_x"): "st1a_func_x"}


def test_tested_by_fixture_reference_and_real():
    units = [unit("st03", [rec("st03", "func_8010B2CC")]), unit("main", [rec("main", "func_800175FC")])]
    fixtures = {"src/pc/functest/a.c": {"st03__func_8010B2CC"}, "src/pc/functest/b.c": {"__real_func_800175FC"}}
    got = classes(uf.classify(units, set(), fixtures, replaced={"func_800175FC"}))
    assert got[("st03", "func_8010B2CC")] == ("tested", "src/pc/functest/a.c")
    assert got[("main", "func_800175FC")] == ("tested", "src/pc/functest/b.c (__real_)")


def test_a_replaced_symbol_is_not_tested_by_a_plain_reference():
    units = [unit("main", [rec("main", "func_800175FC"), rec("main", "func_80020000")])]
    fixtures = {"src/pc/functest/a.c": {"func_800175FC", "alias_80020000"}}
    got = classes(uf.classify(units, set(), fixtures, replaced={"func_800175FC", "func_80020000"},
                              real_alias={"func_80020000": "alias_80020000"}))
    assert got[("main", "func_800175FC")] == ("untested", "")   # the reference reaches the wrapper
    assert got[("main", "func_80020000")] == ("tested", "src/pc/functest/a.c")   # FUNCTEST_REAL_ALIAS


# --- family --------------------------------------------------------------------------------------

def test_the_same_c_as_a_tested_member_is_no_credit():
    # review m7-untested1 P1: st00 func_80110070's fixture calls only st00__func_80110070, never st13's copy
    a = "{ func_80110000(D_800A0000); func_80110000(1); }"
    b = "{\n    func_80102000(D_800B0000);\n    func_80102000(1);\n}"
    units = [unit("st00", [rec("st00", "func_80110070", a)]), unit("st13", [rec("st13", "func_80102C7C", b)])]
    fams = [[("st00", "func_80110070"), ("st13", "func_80102C7C")]]
    fixtures = {"src/pc/functest/st00_func_80110070.c": {"st00__func_80110070": ""}}
    got = classes(uf.classify(units, {"st00_func_80110070"}, fixtures, fams))
    assert got[("st00", "func_80110070")] == ("tested", "registry st00_func_80110070")
    assert got[("st13", "func_80102C7C")] == ("untested", "family st00 func_80110070 is tested, but no fixture calls this member")


def test_family_with_other_c_stays_untested():
    units = [unit("st00", [rec("st00", "func_80102410", "{ return 1; }")]), unit("st1a", [rec("st1a", "func_801074DC", "{ return 2; }")])]
    fams = [[("st00", "func_80102410"), ("st1a", "func_801074DC")]]
    got = classes(uf.classify(units, {"st00_func_80102410"}, {}, fams))
    assert got[("st1a", "func_801074DC")] == ("untested", "family st00 func_80102410 is tested, but no fixture calls this member")


def test_family_member_called_directly_is_tested():
    units = [unit("st00", [rec("st00", "func_80106974")]), unit("st09", [rec("st09", "func_80109FA0")])]
    fams = [[("st00", "func_80106974"), ("st09", "func_80109FA0")]]
    fixtures = {"src/pc/functest/x.c": {"st09__func_80109FA0": "", "st00__func_80106974": "copies"}}
    got = classes(uf.classify(units, set(), fixtures, fams))
    assert got[("st09", "func_80109FA0")] == ("tested", "src/pc/functest/x.c")      # a body call wins over the table
    assert got[("st00", "func_80106974")] == ("family", "src/pc/functest/x.c (table copies)")


def test_family_member_through_an_exercised_family_table():
    units = [unit("st00", [rec("st00", "func_80106974")]), unit("st09", [rec("st09", "func_80109FA0")]),
             unit("st0a", [rec("st0a", "func_8010A000")])]
    fams = [[("st00", "func_80106974"), ("st09", "func_80109FA0"), ("st0a", "func_8010A000")]]
    fixtures = {"src/pc/functest/x.c": {"st09__func_80109FA0": "copies", "__real_st00__func_80106974": "copies"}}
    got = classes(uf.classify(units, set(), fixtures, fams, replaced={"st00__func_80106974"}))
    assert got[("st09", "func_80109FA0")] == ("family", "src/pc/functest/x.c (table copies)")
    assert got[("st00", "func_80106974")] == ("family", "src/pc/functest/x.c (table copies) (__real_)")
    # a member the table does not hold is not covered by its siblings
    assert got[("st0a", "func_8010A000")] == ("untested", "family st00 func_80106974 is family, but no fixture calls this member")


def test_a_table_entry_of_a_non_family_function_is_a_dispatch_call():
    units = [unit("st03", [rec("st03", "func_8010B2CC")])]
    got = classes(uf.classify(units, set(), {"src/pc/functest/a.c": {"st03__func_8010B2CC": "states"}}))
    assert got[("st03", "func_8010B2CC")] == ("tested", "src/pc/functest/a.c (table states)")


def test_a_family_member_covers_its_static_helper():
    units = [unit("st09", [rec("st09", "func_80109FA0", "{ Help(); }"), rec("st09", "Help", "{ }", helper=True, static=True)])]
    fams = [[("st00", "func_80106974"), ("st09", "func_80109FA0")]]
    got = classes(uf.classify(units, set(), {"src/pc/functest/x.c": {"st09__func_80109FA0": "copies"}}, fams))
    assert got[("st09", "Help")] == ("caller", "called by func_80109FA0")


def test_family_with_no_tested_member_stays_untested():
    units = [unit("st00", [rec("st00", "func_80106974", "{ }")]), unit("st09", [rec("st09", "func_80109FA0", "{ }")])]
    got = classes(uf.classify(units, set(), {}, [[("st00", "func_80106974"), ("st09", "func_80109FA0")]]))
    assert set(got.values()) == {("untested", "")}


# --- caller --------------------------------------------------------------------------------------

def test_static_helper_called_by_a_tested_function_through_another_helper():
    units = [unit("main", [rec("main", "Map_part_collide", "{ Bdc8_after(); }"),
                           rec("main", "Bdc8_after", "{ Bdc8_clear(); }", helper=True, static=True),
                           rec("main", "Bdc8_clear", "{ }", helper=True, static=True)])]
    got = classes(uf.classify(units, {"Map_part_collide"}, {}))
    assert got[("main", "Bdc8_after")] == ("caller", "called by Map_part_collide")
    assert got[("main", "Bdc8_clear")] == ("caller", "called by Bdc8_after")


def test_static_helper_without_a_tested_caller():
    units = [unit("st17", [rec("st17", "St17_init_row_table", "{ St17_part(); }"),
                           rec("st17", "St17_part", "{ }", helper=True, static=True),
                           rec("st17", "St17_dead", "{ }", helper=True, static=True)])]
    got = classes(uf.classify(units, set(), {}))
    assert got[("st17", "St17_part")] == ("untested", "called by St17_init_row_table (untested)")
    assert got[("st17", "St17_dead")] == ("untested", "not called")


def test_a_non_static_helper_or_an_original_is_never_caller():
    units = [unit("main", [rec("main", "func_80010000", "{ Shared(); func_80010100(); }"),
                           rec("main", "Shared", "{ }", helper=True, static=False),
                           rec("main", "func_80010100", "{ }", static=True)])]
    got = classes(uf.classify(units, {"func_80010000"}, {}))
    assert got[("main", "Shared")][0] == "untested"         # another file may call it
    assert got[("main", "func_80010100")][0] == "untested"  # an asm symbol of its own: needs its own test


def test_a_helper_called_by_a_tested_matching_function():
    # Stg_fx_matrix: the caller is a C definition of the unit, not a FUNCTIONAL record
    units = [unit("main", [rec("main", "Stg_fx_matrix", "{ }", helper=True, static=True)],
                  extra_defs={"Stage_fade_step": "{ Stg_fx_matrix(); }"})]
    got = classes(uf.classify(units, {"Stage_fade_step"}, {}))
    assert got[("main", "Stg_fx_matrix")] == ("caller", "called by Stage_fade_step")


# --- static linkage ------------------------------------------------------------------------------

def tu_unit(name, tu, records, extra_defs=None):
    u = unit(name, records, extra_defs)
    u["tu"] = tu
    u["static_defs"] = {r["name"] for r in records if r["static"]}
    return u


def test_two_tus_with_the_same_static_name():
    # a.c and b.c each define static Local; only a's caller is tested: a's Local is `caller`, b's stays untested
    a = tu_unit("main", "src/a.c", [rec("main", "func_80010000", "{ Local(); }"), rec("main", "Local", "{ }", helper=True, static=True)])
    b = tu_unit("main", "src/b.c", [rec("main", "func_80020000", "{ Local(); }"), rec("main", "Local", "{ }", helper=True, static=True)])
    recs = uf.classify([a, b], set(), {"src/pc/functest/t.c": {"func_80010000"}})
    got = {(r["name"], r["evidence"]): r["class"] for r in recs}
    assert got[("func_80010000", "src/pc/functest/t.c")] == "tested"
    assert got[("Local", "called by func_80010000")] == "caller"
    assert got[("Local", "called by func_80020000 (untested)")] == "untested"


def test_a_tested_external_name_does_not_cover_a_static_of_another_tu():
    # a.c exports Shared (tested); b.c has its own static Shared and the static Inner it calls: neither is reached
    a = tu_unit("main", "src/a.c", [rec("main", "Shared", "{ }", helper=True)])
    b = tu_unit("main", "src/b.c", [rec("main", "Shared", "{ Inner(); }", helper=True, static=True),
                                    rec("main", "Inner", "{ }", helper=True, static=True)])
    recs = uf.classify([a, b], set(), {"src/pc/functest/t.c": {"Shared"}})
    got = [(r["name"], r["static"], r["class"]) for r in recs]
    assert got == [("Shared", False, "tested"), ("Shared", True, "untested"), ("Inner", True, "untested")]


def test_a_fixture_name_spelled_like_a_production_static_tests_nothing():
    # a fixture-local `Local` or a registry entry `Local` cannot reach a static of a production TU (internal linkage)
    a = tu_unit("main", "src/a.c", [rec("main", "Local", "{ }", helper=True, static=True),
                                    rec("main", "func_80010100", "{ }", static=True)])
    b = tu_unit("main", "src/b.c", [rec("main", "Local", "{ }", helper=True, static=True)])
    recs = uf.classify([a, b], {"Local", "func_80010100"}, {"src/pc/functest/t.c": {"Local", "func_80010100"}})
    assert {r["class"] for r in recs} == {"untested"}


# --- the fixtures --------------------------------------------------------------------------------

needs_gcc = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc (the functest build's cpp)")

MAIN_C = '''\
static const Test tests[] = {
    { "a", functest_a },
    { "b", functest_b },
};
'''


def fixtures(tmp_path, files, main=MAIN_C):
    """load_fixtures on a synthetic src/pc/functest/ (the host cpp, the fixture directory on the include path only)."""
    write(tmp_path, "src/pc/functest/main.c", main)
    for name, text in files.items():
        write(tmp_path, f"src/pc/functest/{name}", text)
    got = uf.load_fixtures(tmp_path, jobs=2, flags=["-undef", "-nostdinc", f"-I{uf.FUNCTEST_DIR}"])
    got = {path: {n: v for n, v in refs.items() if "func_" in n} for path, refs in got.items()}   # (locals are references too: harmless)
    return {path: refs for path, refs in got.items() if refs}


@needs_gcc
def test_an_unused_macro_a_disabled_call_and_an_unreachable_helper_test_nothing(tmp_path):
    got = fixtures(tmp_path, {"a.c": (
        '#define UNUSED st03__func_macro\n'
        'extern void st03__func_proto(void);\n'
        'static void helper(void) { st03__func_helper(); }\n'
        'static void (*const unused_table[])(void) = { st03__func_table };\n'
        'void functest_unregistered(void) { st03__func_unregistered(); }\n'
        'int functest_a(void) {\n'
        '#if 0\n'
        '    st03__func_disabled();\n'
        '#endif\n'
        '    /* st03__func_comment() */ (void)"st03__func_string";\n'
        '    return sizeof(st03__func_sizeof) + __builtin_types_compatible_p(__typeof__(st03__func_typeof), int);\n'
        '}\n')})
    assert got == {}


@needs_gcc
def test_a_used_macro_a_reached_helper_and_a_dispatch_table_are_calls(tmp_path):
    got = fixtures(tmp_path, {"a.c": (
        '#define CALL() st03__func_macro()\n'
        'typedef struct { const char *n; void (*fn)(void); } Case;\n'
        'static const Case cases[] = { { "x", .fn = st03__func_case1 }, { .n = "y", .fn = __real_st09__func_case2 } };\n'
        'static void helper(int i) { cases[i].fn(); st03__func_helper(); }\n'
        'int functest_a(void) { CALL(); for (int i = 0; i < 2; i++) helper(i); return 0; }\n')})
    assert got == {"src/pc/functest/a.c": {"st03__func_macro": "", "st03__func_helper": "",
                                           "st03__func_case1": "cases", "__real_st09__func_case2": "cases"}}


@needs_gcc
def test_a_call_into_another_fixture_is_followed_there(tmp_path):
    # cardfix.c: an exported helper other fixtures call; its own uncalled export tests nothing
    got = fixtures(tmp_path, {
        "cardfix.c": 'void Card_fix(void) { func_8005ACA8(); }\nvoid Card_unused(void) { func_80054E54(); }\n',
        "b.c": 'void Card_fix(void);\nint functest_b(void) { Card_fix(); return 0; }\n',
        "wraps.c": 'int functest_a(void) { func_80099999(); return 0; }\n'})
    assert got == {"src/pc/functest/cardfix.c": {"func_8005ACA8": ""}}


@needs_gcc
def test_a_fixture_local_definition_is_not_a_reference(tmp_path):
    # a fixture's own `Local` (spelled like a production static) is walked into, never reported as a reference
    got = fixtures(tmp_path, {"a.c": 'static void Local(void) { func_80012345(); }\nint functest_a(void) { Local(); return 0; }\n'})
    assert got == {"src/pc/functest/a.c": {"func_80012345": ""}}


@needs_gcc
def test_an_address_only_initialiser_calls_nothing(tmp_path):
    got = fixtures(tmp_path, {"a.c": 'int functest_a(void) { void (*p)(void) = func_80012345; (void)p; return 0; }\n'})
    assert got == {}


@needs_gcc
def test_a_helper_named_but_not_called_runs_nothing(tmp_path):
    got = fixtures(tmp_path, {"a.c": ('static void helper(void) { func_80012345(); }\n'
                                      'int functest_a(void) { (void)helper; return 0; }\n')})
    assert got == {}


@needs_gcc
def test_a_table_named_but_not_called_runs_nothing(tmp_path):
    got = fixtures(tmp_path, {"a.c": ('static void (*const table[])(void) = { func_80012345 };\n'
                                      'int functest_a(void) { (void)table; return 0; }\n')})
    assert got == {}


@needs_gcc
def test_a_partly_used_table_credits_only_the_called_entry(tmp_path):
    got = fixtures(tmp_path, {"a.c": ('static void (*const table[])(void) = { func_80012345, func_80012346 };\n'
                                      'int functest_a(void) { table[0](); return 0; }\n')})
    assert got == {"src/pc/functest/a.c": {"func_80012345": "table"}}


@needs_gcc
def test_a_designated_or_variably_indexed_table_entry(tmp_path):
    got = fixtures(tmp_path, {"a.c": (
        'static void (*const t1[])(void) = { [2] = func_80012345, [0] = func_80012346 };\n'
        'static void (*const t2[])(void) = { func_80012347, func_80012348 };\n'
        'int functest_a(int i) { t1[2](); t2[i](); return 0; }\n')})
    assert got == {"src/pc/functest/a.c": {"func_80012345": "t1"}}


T2 = 'static void (*const table[])(void) = { func_80012345, func_80012346 };\n'
BOTH = {"func_80012345", "func_80012346"}


@needs_gcc
@pytest.mark.parametrize("body", [
    'int i = 0; table[i]();',                                     # the r3 probe: a fixed variable proves nothing
    'for (int i = 0; i < 2; i++) { if (i) break; table[i](); }',  # control flow in the loop body
    'for (int i = 0; i < 2; i++) { table[i](); i++; }',           # the body writes the variable
    'for (int i = 0; i < n; i++) table[i]();',                    # a bound that is no literal
    'for (int i = 0; i < 2; i += 2) table[i]();',                 # a step other than one
    'helper2(0); helper2(1);',                                    # the helper writes its parameter
    'helper3(0); helper3(1);',                                    # the helper's call is conditional
    'for (int i = 0; i < (unsigned char)257; i++) table[i]();',   # the r4 probe: a cast bound (257 truncates to 1)
    '\n#define N (1 + 1)\nfor (int i = 0; i < N; i++) table[i]();',  # a #define'd bound that is no bare literal
    'for (int i = 0; i <= 2; i++) table[i]();',                   # off by one: index 2 selects no entry
    'for (char i = 0; i < 2; i++) table[i]();',                   # a char counter
    'for (int i = 0; i < 2; i++) { int *q = &i; *q = 0; table[i](); }',   # the counter written through its address
    'char a, i; for (i = 0; i < 2; i++) table[i]();',             # a char counter in a declarator list
    'unsigned i; { char i; for (i = 0; i < 2; i++) table[i](); }',  # an inner char declaration shadows it
    'char i; { unsigned i; (void)i; } for (i = 0; i < 2; i++) table[i]();',  # the unsigned one is out of scope
    # r5 review: the nearest lexical binding decides, an unrecognised one credits nothing
    'typedef _Bool Bit; unsigned i; { Bit i; for (i = 0; i < 2; i++) table[i](); }',  # a typedef'd inner declaration
    'unsigned i; for (_Bool i = 0; i < 1; i++) { for (i = 0; i < 2; i++) table[i](); }',  # an enclosing for header binds it
    'int i; { for (char i = 0; i < 1; i++) for (i = 0; i < 2; i++) table[i](); }',  # a char for header shadows an int
    'typedef unsigned U; U i; for (i = 0; i < 2; i++) table[i]();',  # a typedef of unsigned is not read through
    'int a, i2; short i; for (i = 0; i < 2; i++) table[i]();',    # a list naming i2, then a short counter
    'helper4(0);',                                                # the counter is the helper's parameter
    'for (gi = 0; gi < 2; gi++) table[gi]();',                    # the counter is a global
    'register int i; for (i = 0; i < 2; i++) table[i]();',        # a register counter
    'volatile unsigned i; for (i = 0; i < 2; i++) table[i]();',   # a volatile counter
    '{ unsigned i; (void)i; } char i; for (i = 0; i < 2; i++) table[i]();',  # declared after a closed unsigned block
    'typedef _Bool Bit; unsigned i; { Bit (i); for (i = 0; i < 2; i++) table[i](); }',  # a parenthesised declarator
])
def test_an_unproven_index_credits_no_entry(tmp_path, body):
    got = fixtures(tmp_path, {"a.c": (
        T2 + 'static int n = 2;\nstatic unsigned gi;\n'
        'static void helper2(int i) { i = i * 0; table[i](); }\n'
        'static void helper3(int i) { if (n) return; table[i](); }\n'
        'static void helper4(unsigned i) { for (i = 0; i < 2; i++) table[i](); }\n'
        f'int functest_a(void) {{ {body} return 0; }}\n')})
    assert got == {}


@needs_gcc
def test_an_enumerator_in_the_loop_body_shadows_the_counter(tmp_path):
    got = fixtures(tmp_path, {"a.c": (                           # the r6 review's probe: the call runs table[0]
        'typedef void Fn(void);\n'
        'extern Fn func_80012345, func_80012346;\n'
        'static Fn *const table[] = { func_80012346, func_80012346, func_80012345 };\n'
        'int functest_a(void) {\n'
        '    for (unsigned i = 2; i < 3; i++) { enum { i }; table[i](); }\n'
        '    return 0;\n'
        '}\n')})
    assert "func_80012345" not in got.get("src/pc/functest/a.c", {})


T3 = ('typedef _Bool Bit;\nstatic int n;\nstatic struct { int i; } s;\n'
      'typedef void Cb(int *q);\ntypedef void Cb2(Bit *r);\ntypedef void (*Fp)(int x), B4;\n'   # parameters named q, r, x
      'typedef int (B3);\ntypedef int F5(int), B5;\nstatic int q[4], r, x;\n'
      'static void (*const table[])(void) = { func_80012346, func_80012345, func_80012346 };\n')


@needs_gcc
@pytest.mark.parametrize("body", [                               # r6 review: anything that may rebind the counter in the body
    '{ enum { a, i }; table[i](); }',                             # an enumerator in a list
    '{ { int i = 2; (void)i; } table[i](); }',                    # a nested block's declaration before the call
    '{ { int i; table[i](); } }',                                 # ... and round it
    '{ struct { int i; } s2; (void)s2; table[i](); }',            # a struct member list naming it
    '{ i: table[i](); }',                                         # a label
    '{ { typedef int i; } table[i](); }',                         # a typedef
    'for (int i = 0; i < 1; i++) table[i]();',                    # a nested for header declaration wrapping the call
    'for (int i; 0;) table[i]();',                                # ... that writes nothing
    '{ int j, i; (void)j; table[i](); }',                         # a declarator list
    '{ void g(int i); table[i](); }',                             # a nested function declarator's parameter
    '{ (void)sizeof(enum { i }); table[i](); }',                  # an enumerator inside an unevaluated operand
    '{ __typeof__(n) i; table[i](); }',                           # a typeof declaration
    '{ Bit (i); table[i](); }',                                   # a parenthesised declarator of a file-scope typedef
    '{ typedef int B2; B2 (i); table[i](); }',                    # ... of a typedef in the body
    '{ ({ int i; table[i](); }); }',                              # a statement expression
    '{ goto i; i: table[i](); }',                                 # a goto
    '{ unsigned k = i, i; (void)k; table[i](); }',               # a declarator after a plain initialiser
    '{ Bit b = i, (i); (void)b; table[i](); }',                   # ... parenthesised
    '{ int k[i]; (void)k; table[i](); }',                         # a declarator naming it (an array size: no credit either)
    '{ B3 (i); table[i](); }',                                    # a typedef name declared in parentheses
    '{ B4 (i); table[i](); }',                                    # ... after a function pointer type's parameter list
    '{ B5 (i); table[i](); }',                                    # ... after a function type's parameter list
])
def test_a_rebound_counter_credits_no_entry(tmp_path, body):
    got = fixtures(tmp_path, {"a.c": T3 + f'int functest_a(void) {{ for (unsigned i = 1; i < 2; i++) {body} return 0; }}\n'})
    assert "func_80012345" not in got.get("src/pc/functest/a.c", {})


@needs_gcc
@pytest.mark.parametrize("body", [
    'table[i]();',                                                # the control: the loop credits entry 1
    '{ s.i = 0; table[i](); }',                                   # a member named like the counter
    '{ if (i) n = (int)i + (n ? i : 0); table[i](); }',           # a condition, a cast, a conditional
    '{ n = sizeof(n) + i; table[i](); }',                         # an unevaluated operand that does not name it
    '{ while (i < n) n--; do n++; while (n < (int)i); table[i](); }',
    '{ for (n = 0; n < (int)i; n++) ; return_(i); table[i](); }',
    '{ unsigned k = i, m = i + 1; (void)k; (void)m; table[i](); }',  # initialisers of declarators named otherwise
    '{ Bit b = i; const int *p = &q[i]; (void)b; (void)p; table[i](); }',
    '{ q[i] = 1; r = (int)i; x = (int)i; table[i](); }',          # names a typedef's parameter list declares
    '{ n = sizeof n + (int)i; table[i](); }',                     # an unparenthesised sizeof
])
def test_a_counter_used_in_plain_expressions_credits_its_entry(tmp_path, body):
    got = fixtures(tmp_path, {"a.c": T3 + 'static void return_(unsigned k) { (void)k; }\n'
                              f'int functest_a(void) {{ for (unsigned i = 1; i < 2; i++) {body} return 0; }}\n'})
    assert got == {"src/pc/functest/a.c": {"func_80012345": "table"}}


@needs_gcc
@pytest.mark.parametrize("body, called", [
    ('for (int i = 0; i < 2; i++) table[i]();', {"func_80012345", "func_80012346"}),
    ('int i; for (i = 0; i <= 1; ++i) { table[i](); }', {"func_80012345", "func_80012346"}),
    ('unsigned a, i; for (i = 0; i < 2; i++) table[i]();', {"func_80012345", "func_80012346"}),
    ('unsigned e[2] = {0, 1}, n = 0, i; for (i = 0; i < 2; i++) table[i]();', {"func_80012345", "func_80012346"}),
    ('unsigned i; { char i; (void)i; } for (i = 0; i < 2; i++) table[i]();', {"func_80012345", "func_80012346"}),
    ('for (int i = 1; i != 2; i += 1) table[i]();', {"func_80012346"}),
    ('for (int i = 0; i < 1; i++) table[i]();', {"func_80012345"}),
    ('helper(1);', {"func_80012346"}),
    ('for (int i = 0; i < 2; i++) outer(i);', {"func_80012345", "func_80012346"}),
])
def test_a_literal_or_a_proven_loop_credits_the_entries_it_selects(tmp_path, body, called):
    got = fixtures(tmp_path, {"a.c": (
        T2 + 'static void helper(int i) { table[i](); }\n'
        'static void outer(int j) { helper(j); }\n'
        f'int functest_a(void) {{ {body} return 0; }}\n')})
    assert got == {"src/pc/functest/a.c": dict.fromkeys(called, "table")}


@needs_gcc
@pytest.mark.parametrize("body, called", [
    ('for (int j = 0; j < 3; j++) for (int i = 0; i < 2; i++) table[i]();', BOTH),           # a nested, unbraced chain
    ('for (int i = 0; i < 2; i++) { int k = 0; if (n) k = 1; for (k = 0; k < n; k++) ; table[i](); }', BOTH),
    ('for (int i = 0; i < sizeof(table) / sizeof(table[0]); i++) table[i]();', BOTH),
    ('for (int i = 0; i < sizeof table / sizeof table[0]; i++) table[i]();', BOTH),
    ('for (int i = 0; i < sizeof one / sizeof one[0]; i++) table[i]();', {"func_80012345"}),  # another array's count
    ('struct { int i; } s; for (int i = 0; i < 2; i++) { s.i = 5; table[i](); }', BOTH),     # a member named like v
    ('for (int i = 0; i < 2; i++) { while (n) break; table[i](); }', BOTH),                  # an inner loop's own break
])
def test_a_loop_proves_its_straight_line_statements(tmp_path, body, called):
    got = fixtures(tmp_path, {"a.c": (T2 + 'static int n = 2;\nstatic const int one[] = { 7 };\n'
                                      f'int functest_a(void) {{ {body} return 0; }}\n')})
    assert got == {"src/pc/functest/a.c": dict.fromkeys(called, "table")}


@needs_gcc
def test_a_local_table_counted_by_sizeof(tmp_path):
    got = fixtures(tmp_path, {"a.c": (
        'int functest_a(void) {\n'
        '    void (*const t[])(void) = { func_80012345, func_80012346 };\n'
        '    for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) t[i]();\n'
        '    return 0;\n'
        '}\n')})
    assert got == {"src/pc/functest/a.c": dict.fromkeys(BOTH, "")}   # a local table is a store: via ""


@needs_gcc
@pytest.mark.parametrize("body", [
    'for (int i = 0; i < 2; i++) { if (n) table[i](); }',                 # a guarded call
    'for (int i = 0; i < 2; i++) { table[i](); break; }',                 # the body leaves the loop
    'for (int i = 0; i < 2; i++) { table[i](); return 0; }',
    'for (int i = 0; i < 2; i++) { for (int j = 0; j < n; j++) table[i](); }',   # inside an unproven inner loop
    'for (int i = 0; i < 2; i++) { int *p = &i; (void)p; table[i](); }',  # the variable's address escapes
    'for (int i = 0; i < sizeof d / sizeof d[0]; i++) table[i]();',       # a designated array has no proven count
])
def test_a_loop_that_proves_nothing_credits_no_entry(tmp_path, body):
    got = fixtures(tmp_path, {"a.c": (T2 + 'static int n = 2;\n'
                                      'static const int d[] = { [1] = 4, [0] = 3 };\n'
                                      f'int functest_a(void) {{ {body} return 0; }}\n')})
    assert got == {}


@needs_gcc
def test_pointer_flows_into_called_parameters_locals_globals_and_fields(tmp_path):
    got = fixtures(tmp_path, {"a.c": (
        'typedef void Fn(int);\n'
        'typedef struct { const char *n; Fn *run; Fn *other; } Row;\n'
        'static Fn *hook;\n'
        'static void run(const char *name, Fn *fn) { (void)name; fn(1); }\n'
        'static void each(const Row *r) { r->run(2); }\n'
        'static const Row row = { "r", .run = func_8001000A, .other = func_8001000B };\n'
        'static void never(Fn *fn) { (void)fn; }\n'
        'int functest_a(int f) {\n'
        '    Fn *p;\n'
        '    run("x", func_80010001);\n'
        '    run("y", f ? func_80010002 : (Fn *)func_80010003);\n'
        '    p = &func_80010004; (*p)(3);\n'
        '    hook = func_80010005; hook(4);\n'
        '    never(func_80010006);\n'
        '    each(&row);\n'
        '    return 0;\n'
        '}\n')})
    assert got == {"src/pc/functest/a.c": {"func_80010001": "", "func_80010002": "", "func_80010003": "", "func_80010004": "",
                                           "func_80010005": "", "func_8001000A": "row"}}


@needs_gcc
@pytest.mark.parametrize("text", [
    # the r3 probe: an overwritten local
    'int functest_a(void) { void (*p)(void) = func_80012345; p = func_80012346; p(); return 0; }\n',
    # an overwritten global: an initialiser and a store
    'static void (*g)(void) = func_80012345;\nint functest_a(void) { g = func_80012346; g(); return 0; }\n',
    # an overwritten global: stores in two functions (one never reached)
    ('static void (*g)(void);\nvoid other(void) { g = func_80012345; }\n'
     'int functest_a(void) { g = func_80012346; g(); return 0; }\n'),
    # a compound or stepping store leaves the value unknown
    'int functest_a(void) { void (**p)(void) = 0; void (*t[2])(void) = { func_80012345, func_80012346 }; p = t; p++; (*p)(); return 0; }\n',
    # a parameter the body stores to
    'static void run(void (*fn)(void)) { fn = func_80012346; fn(); }\nint functest_a(void) { run(func_80012345); return 0; }\n',
    # a store at an unproven index
    ('int functest_a(int i) { void (*t[2])(void); t[0] = func_80012345; t[i] = func_80012346; t[0](); return 0; }\n'),
])
def test_a_pointer_with_more_than_one_source_credits_nothing(tmp_path, text):
    assert fixtures(tmp_path, {"a.c": text}) == {}


FN2 = 'typedef void Fn(void);\n'


@needs_gcc
@pytest.mark.parametrize("text", [
    # the r4 probes: a parenthesised store, to a local and to a global
    FN2 + 'int functest_a(void) { Fn *p = func_80012345; (p) = func_80012346; p(); return 0; }\n',
    FN2 + 'static Fn *g = func_80012345;\nint functest_a(void) { (g) = func_80012346; g(); return 0; }\n',
    # a store through the address
    FN2 + 'int functest_a(void) { Fn *p = func_80012345; *(&p) = func_80012346; p(); return 0; }\n',
    # a compound store, even of zero
    FN2 + ('int functest_a(void) { Fn *const t[2] = { func_80012345, func_80012346 }; Fn *const *p = t; p += 0; p[0](); '
           'return 0; }\n'),
    # a library call given the address
    FN2 + ('void *memcpy(void *, const void *, unsigned long);\n'
           'int functest_a(void) { Fn *p = func_80012345; Fn *q = func_80012346; memcpy(&p, &q, sizeof p); p(); return 0; }\n'),
    # a helper that may change the pointer
    FN2 + ('static void set(Fn **pp) { *pp = func_80012346; }\n'
           'int functest_a(void) { Fn *p = func_80012345; set(&p); p(); return 0; }\n'),
    # a helper given a writable table
    FN2 + ('static Fn *t[2] = { func_80012345, func_80012346 };\nstatic void fill(Fn **x) { x[0] = func_80012346; }\n'
           'int functest_a(void) { fill(t); t[0](); return 0; }\n'),
    # a table read through a cast
    FN2 + ('static Fn *const t[2] = { func_80012345, func_80012346 };\n'
           'int functest_a(void) { Fn **q = (Fn **)t; q[0](); return 0; }\n'),
    # a writable table aliased by a copy of its address
    FN2 + ('int functest_a(void) { Fn *t[2] = { func_80012345, func_80012346 }; Fn **q = t; q[0] = func_80012346; '
           't[0](); return 0; }\n'),
    # a guarded or parenthesised step
    FN2 + ('static int n;\nint functest_a(void) { Fn *const t[2] = { func_80012345, func_80012346 }; Fn *const *p = t; '
           'if (n) ++p; p[0](); return 0; }\n'),
    FN2 + ('int functest_a(void) { Fn *const t[2] = { func_80012345, func_80012346 }; Fn *const *p = t; (p)++; p[0](); '
           'return 0; }\n'),
    # a global whose address a file-scope initialiser takes, written through that alias
    FN2 + ('static Fn *g = func_80012345;\nstatic Fn **pp = &g;\nstatic void other(void) { *pp = func_80012346; }\n'
           'int functest_a(void) { g(); return 0; }\n'),
    # a pointer passed by address to a helper
    FN2 + ('static Fn *g = func_80012345;\nstatic void keep(Fn **x) { (void)x; }\n'
           'int functest_a(void) { keep(&g); g(); return 0; }\n'),
])
def test_an_unrecognised_write_or_alias_credits_nothing(tmp_path, text):
    assert fixtures(tmp_path, {"a.c": text}) == {}


@needs_gcc
def test_a_const_object_keeps_its_credit_when_passed_or_aliased(tmp_path):
    got = fixtures(tmp_path, {"a.c": FN2 + (
        'static Fn *const t[2] = { func_80012345, func_80012346 };\nstatic void look(Fn *const *x) { (void)x; }\n'
        'int functest_a(void) { Fn *const *q = t; (void)q; look(t); t[1](); return 0; }\n')})
    assert got == {"src/pc/functest/a.c": {"func_80012346": "t"}}


@needs_gcc
def test_a_member_or_element_store_credits_only_the_member_or_element_read(tmp_path):
    got = fixtures(tmp_path, {"a.c": (
        'typedef void Fn(void);\n'
        'typedef struct { Fn *run; Fn *other; } Row;\n'
        'int functest_a(void) {\n'
        '    Row row; Fn *t[2];\n'
        '    row.run = func_80012345; row.other = func_80012346; row.run();\n'   # the r3 probe (b)
        '    t[0] = func_80012347; t[1] = func_80012348; t[1]();\n'
        '    return 0;\n'
        '}\n')})
    assert got == {"src/pc/functest/a.c": {"func_80012345": "", "func_80012348": ""}}


ROW = 'typedef void Fn(void);\ntypedef struct { Fn *run; Fn *other; } Row;\ntypedef struct { Row in; Fn *t[2]; } Outer;\n'


@needs_gcc
@pytest.mark.parametrize("text", [
    # the r3 probe (a): a positional initialiser does not say which member holds which function
    'static const Row row = { func_80012345, func_80012346 };\nint functest_a(void) { row.run(); return 0; }\n',
    'static const Row rows[] = { { func_80012345, func_80012346 } };\nint functest_a(void) { rows[0].run(); return 0; }\n',
    'int functest_a(void) { Row row = { func_80012345, func_80012346 }; row.run(); return 0; }\n',
    # a member read into a pointer first
    'static const Row row = { func_80012345, func_80012346 };\nint functest_a(void) { Fn *p = row.run; p(); return 0; }\n',
    # a designated element of another member
    'static const Row row = { .other = func_80012345 };\nint functest_a(void) { row.run(); return 0; }\n',
    # a member of a member, or an element of a member: no credit
    ('static const Outer o = { .in = { .run = func_80012345 } };\nint functest_a(void) { o.in.run(); return 0; }\n'),
    ('static const Outer o = { .t = { func_80012345, func_80012346 } };\nint functest_a(void) { o.t[0](); return 0; }\n'),
    # a function name is no struct
    'int functest_a(void) { ((Row *)func_80012345)->run(); return 0; }\n',
])
def test_a_member_read_without_its_designated_source_credits_nothing(tmp_path, text):
    assert fixtures(tmp_path, {"a.c": ROW + text}) == {}


@needs_gcc
def test_a_designated_member_credits_its_own_function(tmp_path):
    got = fixtures(tmp_path, {"a.c": ROW + (
        'static const Row rows[] = { { .other = func_80012346, .run = func_80012345 } };\n'
        'static const Row row = { .run = func_80012347, .other = func_80012348 };\n'
        'int functest_a(void) { Fn *p = row.other; rows[0].run(); p(); return 0; }\n')})
    assert got == {"src/pc/functest/a.c": {"func_80012345": "rows", "func_80012348": "row"}}


@needs_gcc
def test_an_entry_point_is_its_unique_external_definition(tmp_path):
    # b.c's static functest_a is not the registered entry (internal linkage): nothing calls it, so func_80012345 is untested
    got = fixtures(tmp_path, {
        "a.c": 'int functest_a(void) { return 0; }\n',
        "b.c": 'static int functest_a(void) { func_80012345(); return 0; }\nint functest_b(void) { return 0; }\n'})
    assert got == {}


@needs_gcc
def test_an_ambiguous_entry_point_reaches_nothing(tmp_path):
    got = fixtures(tmp_path, {
        "a.c": 'int functest_a(void) { func_80012345(); return 0; }\n',
        "b.c": 'int functest_a(void) { func_80012346(); return 0; }\n'})
    assert got == {}


@needs_gcc
def test_a_static_is_reached_only_by_calls_in_its_own_unit(tmp_path):
    got = fixtures(tmp_path, {
        "a.c": ('static void helper(void) { func_80012345(); }\nstatic void func_80012346(void) { }\n'
                'int functest_a(void) { return 0; }\n'),
        "b.c": 'void helper(void);\nvoid func_80012346(void);\nint functest_b(void) { helper(); func_80012346(); return 0; }\n'})
    # b.c's calls name external symbols: neither a.c's static helper (so not func_80012345) nor a.c's static func_80012346
    assert got == {"src/pc/functest/b.c": {"func_80012346": ""}}


def test_file_scope_kinds():
    defs = uf.file_scope('typedef struct { int a; } T;\nstatic int x = 1, y;\nextern void p(void);\n'
                         'static const T tab[] = { { f } };\nint g(int a) { return a; }\nstruct S { int b; };\n')
    assert defs == {"x": (True, [("object", " 1, y")]), "tab": (True, [("object", " { { f } }")]),
                    "g": (False, [("function", " return a; ")])}


FT_FLAGS = ["-undef", "-nostdinc", f"-I{uf.FUNCTEST_DIR}"]


@needs_gcc
def test_runner_registrations_come_from_the_active_tests_initialiser(tmp_path):
    write(tmp_path, "src/pc/functest/main.c", (
        'typedef struct { const char *name; int (*run)(void); } Test;\n'
        '/* { "commented", functest_commented }, */\n'
        'static const char *other[] = { "x" };\n'
        'static const Test tests[] = {\n'
        '    { "st0a_func_8010F1F0", functest_st0a_8010F1F0 },\n'
        '#if 0\n'
        '    { "disabled", functest_disabled },\n'
        '#endif\n'
        '    {"func_1",functest_1},\n'
        '};\n'))
    assert uf.runner_registrations(tmp_path, FT_FLAGS) == {"st0a_func_8010F1F0": "functest_st0a_8010F1F0", "func_1": "functest_1"}


@needs_gcc
def test_a_runner_with_no_tests_initialiser_is_an_error(tmp_path):
    write(tmp_path, "src/pc/functest/main.c", '#if 0\nstatic const Test tests[] = { { "a", functest_a } };\n#endif\n')
    with pytest.raises(progress.ScanError):
        uf.runner_registrations(tmp_path, FT_FLAGS)


DISABLED_C = 'static const Test tests[] = {\n    { "a", functest_a },\n#if 0\n    { "c", functest_c },\n#endif\n};\n'
ACTIVE_C = 'static const Test tests[] = {\n    { "a", functest_a },\n    { "c", functest_c },\n};\n'
ENTRY_C_FIXTURE = {"c.c": 'int functest_c(void) { func_80012345(); return 0; }\n'}


@needs_gcc
def test_a_row_under_if_0_is_no_entry_point(tmp_path):
    assert fixtures(tmp_path, ENTRY_C_FIXTURE, main=DISABLED_C) == {}


@needs_gcc
def test_an_active_row_is_an_entry_point(tmp_path):
    assert fixtures(tmp_path, ENTRY_C_FIXTURE, main=ACTIVE_C) == {"src/pc/functest/c.c": {"func_80012345": ""}}


# --- the unit scan (the real cpp) ----------------------------------------------------------------

UNIT_C = '''\
#include "include_asm.h"

static inline int Shared_inline(int x) { return x + 1; }

void func_8010C000(void) { }

#ifdef NON_MATCHING
static void Part_clear(int *p) { *p = 0; }
void func_8010C100(int *p) { Part_clear(p); }
void St14_spawn_crossing_fx(void) { }
void St14_stop_at_crossing_fx_tail(void) { }
#else
INCLUDE_ASM("asm/us/st14/nonmatchings/game", func_8010C100);
INCLUDE_ASM("asm/us/st14/nonmatchings/game", St14_spawn_crossing_fx);
INCLUDE_ASM("asm/us/st14/nonmatchings/game", St14_stop_at_crossing_fx_tail);
#endif

#ifdef NON_MATCHING
static void Dead_part(void) { }
void func_8010C200(void) { (void)Shared_inline(1); }
#else
INCLUDE_ASM("asm/us/st14/nonmatchings/game", func_8010C200);
#endif
'''


@needs_cpp
def test_scan_unit_and_classify(tmp_path, monkeypatch):
    write(tmp_path, "src/st14/game.c", UNIT_C)
    syms = {"func_8010C000": 8, "func_8010C100": 40, "func_8010C200": 24, "St14_spawn_crossing_fx": 116, "St14_stop_at_crossing_fx_tail": 64}
    monkeypatch.setattr(progress, "object_functions", lambda path: syms)
    u = uf.scan_unit(tmp_path, {"name": "st14/game", "source": "src/st14/game.c", "target": "game.o"}, [*FLAGS, f"-I{tmp_path}"])
    by_name = {r["name"]: r for r in u["records"]}
    # MATCHING func_8010C000 and the shared static inline are not FUNCTIONAL; the $sp helpers are never listed
    assert sorted(by_name) == ["Dead_part", "Part_clear", "func_8010C100", "func_8010C200"]
    assert by_name["func_8010C100"]["size"] == 40 and not by_name["func_8010C100"]["helper"]
    assert by_name["Part_clear"]["helper"] and by_name["Part_clear"]["static"] and by_name["Part_clear"]["size"] is None
    fixtures = {"src/pc/functest/St14_part.c": {"st14__func_8010C100"}}
    got = classes(uf.classify([u], set(), fixtures))
    assert got == {("st14", "func_8010C100"): ("tested", "src/pc/functest/St14_part.c"),
                   ("st14", "Part_clear"): ("caller", "called by func_8010C100"),
                   ("st14", "func_8010C200"): ("untested", ""),
                   ("st14", "Dead_part"): ("untested", "not called")}
    assert uf.def_line(tmp_path, ["src/st14/game.c"], "func_8010C100", "src/st14/game.c") == "src/st14/game.c:9"
    assert uf.def_line(tmp_path, ["src/st14/game.c"], "Absent", "src/st14/game.c") == "src/st14/game.c"


def test_sp_helpers_are_the_three():
    assert uf.SP_HELPERS == {("st14", "St14_spawn_crossing_fx"), ("st14", "St14_stop_at_crossing_fx_tail"), ("st13", "func_8010D9F8")}


def test_counts_and_table():
    recs = [dict(rec("main", "f"), **{"where": "src/main/a.c:3", "class": "untested", "evidence": ""}),
            dict(rec("main", "g", helper=True), **{"where": "src/main/a.c:9", "class": "caller", "evidence": "called by f"})]
    assert uf.counts(recs) == {"tested": 0, "family": 0, "caller": 1, "untested": 1}
    lines = uf.table(recs).split("\n")
    assert lines[0].split() == ["unit", "file:line", "name", "size", "class", "evidence"]
    assert lines[2].split() == ["main", "src/main/a.c:9", "g", "-", "caller", "called", "by", "f"]


# --- reachability: no credit for a call in statically dead code ------------------------------------------------------------------

DEAD_T = FN2 + 'static Fn *const t[2] = { func_80012345, func_80012345 };\nstatic int x;\n'


@needs_gcc
@pytest.mark.parametrize("body", [
    # the r7 review's four cases
    'if (0) { for (int i = 0; i < 2; i++) t[i](); } return 0;',
    'if (0) func_80012345(); return 0;',
    'return 0; for (int i = 0; i < 2; i++) t[i]();',
    '0 && (func_80012345(), 1); return 0;',
    # a constant condition the tool evaluates
    'while (0) func_80012345(); return 0;',
    'for (; 0;) func_80012345(); return 0;',
    'if (1) ; else func_80012345(); return 0;',
    'if (2 - 2) func_80012345(); return 0;',
    'if (!1) { x = 1; } else if (0) func_80012345(); return 0;',
    '1 || func_80012345(); return 0;',
    '(1 - 1) && func_80012345(); return 0;',
    '0 ? func_80012345() : (void)0; return 0;',
    '1 ? (void)0 : func_80012345(); return 0;',
    'x = 1 ? 0 : (func_80012345(), 1); return 0;',
    # after an unconditional jump, in the same block, up to a label a live goto names
    'goto out; func_80012345(); out: return 0;',
    'return 0; out: func_80012345();',
    'return 0; goto out; out: func_80012345();',
    'for (int i = 0; i < 2; i++) { break; func_80012345(); } return 0;',
    'for (int i = 0; i < 2; i++) { continue; func_80012345(); } return 0;',
    'if (x) { return 1; func_80012345(); } return 0;',
    'exit(1); func_80012345(); return 0;',
    'abort(); { func_80012345(); } return 0;',
    'while (1) { x++; } func_80012345(); return 0;',
    'for (;;) ; func_80012345(); return 0;',
    'do { x++; } while (1); func_80012345(); return 0;',
    # a constant the tool cannot evaluate: no credit in either arm, nor after it
    'if (sizeof(int) == 4) func_80012345(); return 0;',
    'if (sizeof(int) == 4) ; else func_80012345(); return 0;',
    'if ((int)1) func_80012345(); return 0;',
    "if ('a') func_80012345(); return 0;",
    'if (1u) func_80012345(); return 0;',
    'if (1 / 0) ; else func_80012345(); return 0;',
    'if (sizeof(int) == 4) return 0; func_80012345(); return 0;',
    'switch (0) { case 0: func_80012345(); } return 0;',
    'switch (1) { case 0: break; } func_80012345(); return 0;',
    # an unevaluated operand (regression guards: already uncredited at r7)
    'return (int)sizeof(func_80012345());',
    'return (int)sizeof func_80012345();',
    'return (int)_Alignof(func_80012345());',
    '__typeof__(func_80012345()) *p = 0; (void)p; return 0;',
])
def test_a_call_in_dead_code_credits_nothing(tmp_path, body):
    assert fixtures(tmp_path, {"a.c": DEAD_T + f'int functest_a(void) {{ {body} }}\n'}) == {}


@needs_gcc
@pytest.mark.parametrize("text", [
    # an enumerator is a constant the tool does not evaluate: no credit in either arm
    DEAD_T + 'enum { K = 0 };\nint functest_a(void) { if (K) func_80012345(); return 0; }\n',
    DEAD_T + 'enum E { K = 1 };\nint functest_a(void) { if (K) ; else func_80012345(); return 0; }\n',
    # a no-return function the fixture declares
    DEAD_T + '_Noreturn void die(void);\nint functest_a(void) { die(); func_80012345(); return 0; }\n',
    DEAD_T + '__attribute__((noreturn)) void die(void);\nint functest_a(void) { die(); func_80012345(); return 0; }\n',
    # a dead call to a helper that calls the candidate: no helper edge
    DEAD_T + 'static void helper(void) { func_80012345(); }\nint functest_a(void) { if (0) helper(); return 0; }\n',
    DEAD_T + 'static void helper(void) { t[1](); }\nint functest_a(void) { return 0; helper(); }\n',
    # a dead call site gives the helper's parameter no argument
    DEAD_T + ('static void run(Fn *f) { f(); }\n'
              'int functest_a(void) { if (0) run(func_80012345); return 0; }\n'),
    # a dead store sources nothing (regression guard: already uncredited at r7, the pointer has two sources)
    DEAD_T + 'int functest_a(void) { Fn *p = 0; if (0) p = func_80012345; if (p) p(); return 0; }\n',
])
def test_a_dead_helper_edge_or_noreturn_call_credits_nothing(tmp_path, text):
    assert fixtures(tmp_path, {"a.c": text}) == {}


@needs_gcc
@pytest.mark.parametrize("body", [
    # a runtime condition leaves both arms executable
    'if (x) func_80012345(); return 0;',
    'if (x) ; else func_80012345(); return 0;',
    'x && (func_80012345(), 1); return 0;',
    'x ? (void)0 : func_80012345(); return 0;',
    'while (x) { func_80012345(); x--; } return 0;',
    'switch (x) { case 1: func_80012345(); } return 0;',
    # a return or a jump inside an inner block: the outer path still runs
    'if (x) return 1; func_80012345(); return 0;',
    'if (x) { return 1; } else { x = 2; } func_80012345(); return 0;',
    'for (int i = 0; i < 2; i++) { if (x) break; } func_80012345(); return 0;',
    'while (1) { if (x) break; } func_80012345(); return 0;',
    # a label a live goto targets
    'goto out; x = 1; out: func_80012345(); return 0;',
    'if (x) goto out; return 0; out: func_80012345(); return 1;',
    'again: if (x) { func_80012345(); return 0; } x = 1; goto again;',
    # a live arm of a constant
    'if (1) func_80012345(); return 0;',
    'if (0) ; else func_80012345(); return 0;',
    '1 && (func_80012345(), 1); return 0;',
    '0 || (func_80012345(), 1); return 0;',
    '1 ? func_80012345() : (void)0; return 0;',
    'do func_80012345(); while (0); return 0;',
    'for (;;) { func_80012345(); }',
    'switch (x) { case 0: return 1; default: func_80012345(); } return 0;',
])
def test_a_call_on_a_live_path_keeps_its_credit(tmp_path, body):
    assert fixtures(tmp_path, {"a.c": DEAD_T + f'int functest_a(void) {{ {body} }}\n'}) == {
        "src/pc/functest/a.c": {"func_80012345": ""}}


# --- r9: a comma in a `?:` middle operand, a no-return call in any evaluated position ----------------------------------------

@needs_gcc
@pytest.mark.parametrize("body", [
    # the r8 review's four cases
    '0 ? 0, func_80012345() : 0; return 0;',
    '(abort()); func_80012345(); return 0;',
    '(void)abort(); func_80012345(); return 0;',
    'abort(), func_80012345(); return 0;',
    # the r8 review's extras: more commas, an assignment in the middle operand
    '0 ? 0, 0, func_80012345() : 0; return 0;',
    '0 ? x = 1, func_80012345() : 0; return 0;',
    # a nested `?:` before the comma: the outer colon is found past the inner one
    '0 ? x ? 1 : 2, func_80012345() : 0; return 0;',
    # nested parens and a cast around the no-return call
    '((void)(abort())); func_80012345(); return 0;',
    # inside an assignment's right operand
    'x = (abort(), 0); func_80012345(); return 0;',
    # an `||` left operand, a `?:` condition: the right side never runs
    'abort() || func_80012345(); return 0;',
    'abort() ? func_80012345() : (void)0; return 0;',
    # an argument: the call never happens, nor what follows it
    't[0](abort()); func_80012345(); return 0;',
    # unsequenced beside a no-return argument: when unsure, no credit
    'func_80012345(x, abort()); return 0;',
    # a controlling expression: the body and what follows never run
    'if ((abort(), x)) func_80012345(); return 0;',
    'while ((void)abort(), x) func_80012345(); return 0;',
    'for (abort(); x;) func_80012345(); return 0;',
    'switch (abort(), x) { default: func_80012345(); } return 0;',
    'do x++; while ((abort(), x)); func_80012345(); return 0;',
])
def test_a_call_after_a_no_return_expression_credits_nothing(tmp_path, body):
    assert fixtures(tmp_path, {"a.c": DEAD_T + f'int functest_a(void) {{ {body} }}\n'}) == {}


@needs_gcc
@pytest.mark.parametrize("text", [
    # a helper edge after the terminating expression
    DEAD_T + ('static void helper(void) { func_80012345(); }\n'
              'int functest_a(void) { (void)abort(); helper(); return 0; }\n'),
    DEAD_T + 'static void helper(void) { func_80012345(); }\nint functest_a(void) { abort(), helper(); return 0; }\n',
    # a no-return function the fixture declares, not a bare statement
    DEAD_T + '_Noreturn void die(void);\nint functest_a(void) { die(), func_80012345(); return 0; }\n',
    DEAD_T + '_Noreturn void die(void);\nint functest_a(void) { (void)die(); func_80012345(); return 0; }\n',
])
def test_a_helper_edge_after_a_no_return_expression_credits_nothing(tmp_path, text):
    assert fixtures(tmp_path, {"a.c": text}) == {}


@needs_gcc
@pytest.mark.parametrize("body", [
    # a reachable comma expression, and a comma in a live `?:` middle operand
    'x = 1, func_80012345(); return 0;',
    '1 ? 0, func_80012345() : 0; return 0;',
    'x ? 0, func_80012345() : 0; return 0;',
    # a no-return call on one runtime path only: the other path completes
    'x && (abort(), 1); func_80012345(); return 0;',
    'x || (abort(), 0); func_80012345(); return 0;',
    'x ? abort() : (void)0; func_80012345(); return 0;',
    # sequenced before the no-return call
    'func_80012345(), abort();',
    # a block-scope prototype names the function but calls nothing
    'void abort(void); func_80012345(); return 0;',
])
def test_a_call_beside_a_no_return_call_on_a_live_path_keeps_its_credit(tmp_path, body):
    assert fixtures(tmp_path, {"a.c": DEAD_T + f'int functest_a(void) {{ {body} }}\n'}) == {
        "src/pc/functest/a.c": {"func_80012345": ""}}


# --- r10: the no-return callee through any designator form ------------------------------------------------------------------

@needs_gcc
@pytest.mark.parametrize("body", [
    # the r9 review's fixtures: grouping parentheses round a no-return designator
    '(abort)(); func_80012345(); return 0;',
    '((abort))(); func_80012345(); return 0;',
    'sink((abort)()); func_80012345(); return 0;',
    # a unary `*` or `&` applied to the designator
    '(*abort)(); func_80012345(); return 0;',
    '(&abort)(); func_80012345(); return 0;',
    '(**abort)(); func_80012345(); return 0;',
    '((*(&abort)))(); func_80012345(); return 0;',
    # in other evaluated positions r9 handles
    '(void)(abort)(); func_80012345(); return 0;',
    '(abort)(), func_80012345(); return 0;',
    'if (((abort))(), x) func_80012345(); return 0;',
    # any other callee expression naming a no-return function: may not complete, no credit
    '(x ? abort : exit)(); func_80012345(); return 0;',
    '((Fn *)abort)(); func_80012345(); return 0;',
])
def test_a_call_after_a_grouped_no_return_callee_credits_nothing(tmp_path, body):
    text = DEAD_T + 'extern void sink(int);\n' + f'int functest_a(void) {{ {body} }}\n'
    assert fixtures(tmp_path, {"a.c": text}) == {}


@needs_gcc
@pytest.mark.parametrize("text", [
    DEAD_T + 'static void helper(void) { func_80012345(); }\nint functest_a(void) { ((abort))(); helper(); return 0; }\n',
    DEAD_T + '_Noreturn void die(void);\nint functest_a(void) { (die)(); func_80012345(); return 0; }\n',
])
def test_a_helper_edge_after_a_grouped_no_return_callee_credits_nothing(tmp_path, text):
    assert fixtures(tmp_path, {"a.c": text}) == {}


@needs_gcc
@pytest.mark.parametrize("body", [
    # a parenthesised ordinary callee is an ordinary call
    '(func_80012345)(); return 0;',
    '(*func_80012345)(); return 0;',
    '(sink)(0); func_80012345(); return 0;',
    # a parenthesised block-scope declarator names the function but calls nothing
    'void (abort)(void); func_80012345(); return 0;',
])
def test_a_grouped_ordinary_callee_keeps_its_credit(tmp_path, body):
    text = DEAD_T + 'extern void sink(int);\n' + f'int functest_a(void) {{ {body} }}\n'
    assert fixtures(tmp_path, {"a.c": text}) == {"src/pc/functest/a.c": {"func_80012345": ""}}


@needs_gcc
def test_a_live_loop_still_proves_its_entries(tmp_path):
    got = fixtures(tmp_path, {"a.c": DEAD_T + 'int functest_a(void) { if (x) return 1; for (int i = 0; i < 2; i++) t[i](); return 0; }\n'})
    assert got == {"src/pc/functest/a.c": {"func_80012345": "t"}}


# --- dual entries: PS1_ENTRY_ALIAS ([M42]) ---------------------------------------------------------------------------------------

@needs_cpp
def test_an_entry_alias_is_never_a_functional_row(tmp_path, monkeypatch):
    """The alias has no C body in either build, so it is neither a FUNCTIONAL function nor a helper: its owner (here FUNCTIONAL)
    is the row, and the alias's own symbol in the expected object adds none."""
    write(tmp_path, "src/stxx/game.c", '#include "include_asm.h"\n#include "entryalias.h"\nvoid f_tail(void);\n'
          '#ifdef NON_MATCHING\nvoid f_host(void) { }\n#else\nINCLUDE_ASM("asm/us/stxx/nonmatchings/game", f_host);\n#endif\n'
          "void f_plain(void) { }\nPS1_ENTRY_ALIAS(f_tail, f_host, 8, 12, STOP);\n")
    monkeypatch.setattr(progress, "object_functions", lambda path: {"f_host": 20, "f_tail": 12, "f_plain": 8})
    u = uf.scan_unit(tmp_path, {"name": "stxx/game", "source": "src/stxx/game.c", "target": "game.o"}, [*FLAGS, f"-I{tmp_path}"])
    assert [(r["name"], r["size"], r["helper"]) for r in u["records"]] == [("f_host", 20, False)]
    assert "f_tail" not in u["defs"]


# --- the source-only check (--check, make hygiene; m7-ftcovlint1) ------------------------------------------------------------

FT_FLAGS = ["-undef", "-nostdinc", f"-I{uf.FUNCTEST_DIR}"]

CHECK_UNIT_C = '''\
#include "include_asm.h"

void func_8010C000(void) { }

#ifdef NON_MATCHING
static void Part_clear(int *p) { *p = 0; }
void func_8010C100(int *p) { Part_clear(p); }
void func_8010C200(void) { }
void func_8010C300(void) { }
#else
INCLUDE_ASM("asm/us/st03/nonmatchings/game", func_8010C100);
INCLUDE_ASM("asm/us/st03/nonmatchings/game", func_8010C200);
INCLUDE_ASM("asm/us/st03/nonmatchings/game", func_8010C300);
#endif
'''

CHECK_MAIN_C = '''\
static const Test tests[] = {
    { "st03_func_8010C100", functest_st03_func_8010C100 },
    { "b", functest_b },
};
'''


def check_tree(tmp_path, files, unit_c=CHECK_UNIT_C, replaced=frozenset()):
    """`uf.check` on a synthetic tree: one game unit src/ovl/st03/game.c, the runner and the fixtures `files`."""
    write(tmp_path, "src/ovl/st03/game.c", unit_c)
    write(tmp_path, "src/ovl/st03/plain.c", "void func_8010D000(void) { }\n")   # no NON_MATCHING: not scanned
    write(tmp_path, "src/pc/functest/main.c", CHECK_MAIN_C)
    for name, text in files.items():
        write(tmp_path, f"src/pc/functest/{name}", text)
    recs, walked, total = uf.check(tmp_path, jobs=2, unit_flags=[*FLAGS, f"-I{tmp_path}"], flags=FT_FLAGS,
                                   replaced=(set(replaced), {}))
    return {r["name"]: (r["class"], r["evidence"]) for r in recs}, walked, total


def test_source_units_reads_the_tree_without_a_build(tmp_path):
    write(tmp_path, "src/main/game.c", "#ifdef NON_MATCHING\n#endif\n")
    write(tmp_path, "src/ovl/st03/a.c", "void f(void) { }\n")
    write(tmp_path, "src/pc/game/x.c", "#ifdef NON_MATCHING\n#endif\n")
    units, links = uf.source_units(tmp_path)
    assert units == [{"name": "main/game", "source": "src/main/game.c", "target": None}]
    assert links == ["main", "st03"]


@needs_cpp
def test_scan_unit_without_an_object_reads_the_source(tmp_path):
    write(tmp_path, "src/ovl/st03/game.c", CHECK_UNIT_C)
    u = uf.scan_unit(tmp_path, {"name": "st03/game", "source": "src/ovl/st03/game.c", "target": None}, [*FLAGS, f"-I{tmp_path}"])
    got = {r["name"]: (r["size"], r["helper"], r["static"]) for r in u["records"]}
    assert got == {"Part_clear": (None, True, True), "func_8010C100": (None, False, False),
                   "func_8010C200": (None, False, False), "func_8010C300": (None, False, False)}


ENTRY_B = 'int functest_b(void) { return 0; }\n'


@needs_cpp
@needs_gcc
def test_check_fails_on_a_functional_function_with_no_test(tmp_path):
    got, _, _ = check_tree(tmp_path, {"st03_a.c": 'int functest_st03_func_8010C100(void) { return 0; }\n', "b.c": ENTRY_B})
    assert got["func_8010C100"] == ("tested", "registry st03_func_8010C100")
    assert got["Part_clear"] == ("caller", "called by func_8010C100")
    assert got["func_8010C200"] == ("untested", "") and got["func_8010C300"] == ("untested", "")


@needs_cpp
@needs_gcc
def test_check_credits_a_sibling_test_by_its_real_call(tmp_path):
    # func_8010C200: called by another test's entry; func_8010C300: by a helper of a third fixture reached from that entry
    got, walked, total = check_tree(tmp_path, {
        "st03_a.c": 'int functest_st03_func_8010C100(void) { return 0; }\n',
        "b.c": 'void st03__func_8010C200(void);\nvoid shared_helper(void);\n'
               'int functest_b(void) { st03__func_8010C200(); shared_helper(); return 0; }\n',
        "c.c": 'void st03__func_8010C300(void);\nvoid shared_helper(void) { st03__func_8010C300(); }\n',
        "unrelated.c": 'int unrelated_x;\nvoid unrelated(void) { unrelated_x = 1; }\n'})
    assert got["func_8010C200"] == ("tested", "src/pc/functest/b.c")
    assert got["func_8010C300"] == ("tested", "src/pc/functest/c.c")
    assert (walked, total) == (2, 4)                   # b.c and c.c: the others name no wanted symbol


@needs_cpp
@needs_gcc
def test_check_counts_no_call_to_a_name_only(tmp_path):
    # a prototype, an unregistered entry and a call under `if (0)` credit nothing
    got, _, _ = check_tree(tmp_path, {
        "st03_a.c": 'int functest_st03_func_8010C100(void) { return 0; }\n',
        "b.c": 'void st03__func_8010C200(void);\nvoid st03__func_8010C300(void);\n'
               'int functest_unregistered(void) { st03__func_8010C300(); return 0; }\n'
               'int functest_b(void) { if (0) st03__func_8010C200(); return 0; }\n'})
    assert got["func_8010C200"] == ("untested", "") and got["func_8010C300"] == ("untested", "")


@needs_cpp
@needs_gcc
def test_check_a_stub_that_shadows_the_real_body_is_no_coverage(tmp_path):
    # Map_draw_queued_tiles.c's case: a fixture defines the function itself (a stub, or a double the test build swaps in);
    # another fixture's plain call reaches that definition, not the game's body
    files = {"st03_a.c": 'int functest_st03_func_8010C100(void) { return 0; }\n',
             "b.c": 'void st03__func_8010C200(void);\nint functest_b(void) { st03__func_8010C200(); return 0; }\n',
             "stub.c": 'void st03__func_8010C200(void) { }\n'}
    got, walked, _ = check_tree(tmp_path, files)
    assert got["func_8010C200"] == ("untested", "") and walked == 2       # the stub's file joins the walk: the call resolves to it
    # a double the build swaps in counts only through __real_, and only where that call is reached
    files["stub.c"] = ('void __real_st03__func_8010C200(void);\nstatic int pass;\n'
                       'void st03__func_8010C200(void) { if (pass) __real_st03__func_8010C200(); }\n')
    got, _, _ = check_tree(tmp_path, files, replaced={"st03__func_8010C200"})
    assert got["func_8010C200"] == ("tested", "src/pc/functest/stub.c (__real_)")
    files["stub.c"] = ('void __real_st03__func_8010C200(void);\n'
                       'void st03__func_8010C200(void) { return; __real_st03__func_8010C200(); }\n')
    got, _, _ = check_tree(tmp_path, files, replaced={"st03__func_8010C200"})
    assert got["func_8010C200"] == ("untested", "")
    # the forwarding double alone (only the game code under test calls it, which the walk never follows): no credit
    files["stub.c"] = ('void __real_st03__func_8010C200(void);\nstatic int pass;\n'
                       'void st03__func_8010C200(void) { if (pass) __real_st03__func_8010C200(); }\n')
    files["b.c"] = ENTRY_B
    got, _, _ = check_tree(tmp_path, files, replaced={"st03__func_8010C200"})
    assert got["func_8010C200"] == ("untested", "")


@needs_cpp
@needs_gcc
def test_check_sees_a_store_in_a_fixture_it_does_not_walk(tmp_path):
    # a pointer with one source in the walked fixture, but a second store in another: no credit, as in the full walk
    files = {"st03_a.c": 'int functest_st03_func_8010C100(void) { return 0; }\n',
             "b.c": 'typedef void Fn(void);\nvoid st03__func_8010C200(void);\nextern Fn *hook;\n'
                    'int functest_b(void) { hook = st03__func_8010C200; hook(); return 0; }\n',
             "c.c": 'typedef void Fn(void);\nFn *hook;\nstatic void other(void) { }\nvoid set_other(void) { hook = other; }\n'}
    got, _, _ = check_tree(tmp_path, files)
    assert got["func_8010C200"] == ("untested", "")
    files["c.c"] = 'typedef void Fn(void);\nFn *hook;\n'
    got, _, _ = check_tree(tmp_path, files)
    assert got["func_8010C200"] == ("tested", "src/pc/functest/b.c")
    # an `&` of it anywhere withdraws the credit too
    files["c.c"] = 'typedef void Fn(void);\nFn *hook;\nvoid sink(Fn **);\nvoid leak(void) { sink(&hook); }\n'
    got, _, _ = check_tree(tmp_path, files)
    assert got["func_8010C200"] == ("untested", "")


@needs_gcc
@pytest.mark.parametrize("files", [
    {"a.c": 'void st03__func_x(void);\nvoid helper(void);\nint functest_a(void) { st03__func_x(); helper(); return 0; }\n',
     "h.c": 'void st03__func_y(void);\nvoid helper(void) { st03__func_y(); }\n'},
    {"a.c": DEAD_T + 'int functest_a(void) { for (int i = 0; i < 2; i++) t[i](); return 0; }\n',
     "b.c": 'void func_80012345(void) { }\n'},
    {"a.c": 'typedef void Fn(void);\nvoid st03__func_x(void);\nextern Fn *hook;\nint functest_a(void) { hook(); return 0; }\n',
     "b.c": 'typedef void Fn(void);\nvoid st03__func_x(void);\nFn *hook = st03__func_x;\nint functest_b(void) { return 0; }\n'},
])
def test_check_fixtures_agrees_with_the_full_walk(tmp_path, files):
    full = fixtures(tmp_path, files)
    want = {n for refs in full.values() for n in refs} | {"st03__func_x", "st03__func_y", "func_80012345"}
    regs = uf.runner_registrations(tmp_path, FT_FLAGS)
    got, _, _ = uf.check_fixtures(tmp_path, regs, want, jobs=2, flags=FT_FLAGS)
    assert {p: r for p, r in got.items() if r} == full


# --- m7-homeshrink1: --check in a code-only checkout (no LOGO split) ---------------------------------------------------

def _no_link_scripts(monkeypatch, tmp_path):
    """Every unit's splat link script absent (as LOGO's is in a code-only checkout) and configure's own compiler_sources read from
    the tracked splat yamls, so progress.unit_cpp_flags (the home path) can be compared without a build."""
    cfg = progress.configure
    real = cfg.splat_outputs
    monkeypatch.setattr(cfg, "splat_outputs", lambda base, opts: (lambda o: (o[0], tmp_path / "absent.ld", o[2]))(real(base, opts)))
    units = cfg.load_units("us")
    monkeypatch.setattr(cfg, "compiler_sources", lambda c, version="us": frozenset(
        f for u in units.values() if u["compiler"] == c for f in cfg.splat_c_sources(u["splat"])))
    return cfg


def test_code_only_flags_equal_the_home_flags_for_every_override(monkeypatch, tmp_path):
    cfg = _no_link_scripts(monkeypatch, tmp_path)
    compilers = cfg.load_yaml("config/compilers.yaml")
    units = cfg.load_units("us")
    seen = 0
    for link, u in units.items():
        files = list((compilers["units"].get(u["compiler"]) or {}).get("files") or {})
        for src in files[:3] + [f"src/{link}/none_such.c"]:
            got = uf.unit_cpp_flags(f"{link}/x", src, code_only=True)
            assert got == progress.unit_cpp_flags(f"{link}/x", src), (link, src)
            seen += 1
    assert seen >= len(units)
    # LOGO's own override file reads with no LOGO link script at all
    assert uf.unit_cpp_flags("logo/main_80011A64", "src/logo/main_80011A64.c", code_only=True) is not None


def test_code_only_flags_still_refuse_a_stray_override(monkeypatch, tmp_path):
    cfg = _no_link_scripts(monkeypatch, tmp_path)
    monkeypatch.setattr(cfg, "splat_c_sources", lambda _y: set())
    with pytest.raises(progress.ScanError, match="not a C source its splat yaml names"):
        uf.unit_cpp_flags("logo/main", "src/logo/main.c", code_only=True)


def test_home_checkout_uses_the_home_flags(monkeypatch):
    monkeypatch.setattr(progress, "unit_cpp_flags", lambda *a, **k: ["HOME"])
    assert uf.unit_cpp_flags("logo/main", "src/logo/main.c", code_only=False) == ["HOME"]
