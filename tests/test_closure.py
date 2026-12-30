"""tools/pc/closure.py (the closure, the stubs, the R4 table, the report), tools/pc/game_run.py and the C side
(src/pc/runtime/{r4,missing}.c) on synthetic objects built with the host gcc: no game data, no matching build."""
import json
import os
import shutil
import signal
import stat
import subprocess
import sys
import textwrap
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import closure  # noqa: E402
import game_run  # noqa: E402
import ready_clock  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which("gcc") is None or shutil.which("ar") is None, reason="needs the host gcc and ar")

CFLAGS = ["-m64", "-O1", "-fno-builtin", "-fno-stack-protector", "-fno-pie", "-fcommon", "-ffunction-sections", "-fdata-sections", "-c"]

# main member A: c_one is a game function (a root); it calls an asm game function, a library function with no HLE, one with an HLE, a
# libc function, uses a main data symbol and a helper that reaches another library call. `dead_helper` is no game function and nobody
# calls it: its reference to `nowhere` must not be an error (the section is never reached).
MAIN_A = """
void asm_two(void);
void lib_x(void);
void hle_call(void);
void *memcpy(void *, const void *, unsigned long);
extern int D_80001000;
static void live_helper(void) { extern void lib_y(void); lib_y(); }
int c_one(void) { char a[9], b[9]; asm_two(); lib_x(); hle_call(); memcpy(a, b, 9); live_helper(); return D_80001000; }
void dead_helper(void) { extern void nowhere(void); nowhere(); }
"""
MAIN_B = """
extern int c_one(void);
int c_three(void) { return c_one() + 1; }
int c_four(void) { return c_three(); }
"""
OVL = "void func_80100010(void) {}\nint ovl_only;\n"


def compile_obj(tmp, name, source):
    src = tmp / f"{name}.c"
    src.write_text(source)
    out = tmp / "obj" / name
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["gcc", *CFLAGS, str(src), "-o", str(out)], check=True)
    return out


def make_archive(tmp, objs, name="libgame.a"):
    arch = tmp / name
    arch.unlink(missing_ok=True)
    subprocess.run(["ar", "rcs", str(arch), *map(str, objs)], check=True)
    return arch


def members_from(arch, segs):
    raw = closure.read_archive(arch.read_bytes())
    assert len(raw) == len(segs)
    return [(n, s, closure.parse_object(n, d, with_relocs=(s == "main"))) for (n, d), s in zip(raw, segs)]


GAME = {"c_one": (0x80010000, 100), "asm_two": (0x80010100, 40), "c_three": (0x80010200, 20), "c_four": (0x80010300, 12),
        "asm_five": (0x80010400, 300)}
LIBRARY = {"lib_x": (0x80068000, 60), "lib_y": (0x80068100, 8), "hle_call": (0x80068200, 16), "memcpy": (0x80068300, 30),
           "lib_z": (0x80068400, 4)}
TIERS = {"c_one": "matching", "asm_two": "asm", "c_three": "functional", "c_four": "matching", "asm_five": "asm"}


def inputs(**over):
    funcs = {**GAME, **LIBRARY}
    kw = dict(rt_defs={"hle_call", "pc_missing_func"}, funcs=funcs, addrs={**{n: a for n, (a, _) in funcs.items()}, "entry_marker": 0x80010000},
              tiers=TIERS, hle={"hle_call"}, libc={"memcpy"}, data_names={"D_80001000"}, entry="entry_marker")
    kw.update(over)
    return kw


@pytest.fixture(scope="module")
def built(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("closure")
    a, b = compile_obj(tmp, "main_a", MAIN_A), compile_obj(tmp, "main_b", MAIN_B)
    (tmp / "o1").mkdir()
    (tmp / "o2").mkdir()
    o1, o2 = tmp / "o1" / "text.o", tmp / "o2" / "text.o"      # two members with the same name, as the overlays' objects
    subprocess.run(["gcc", *CFLAGS, "-x", "c", "-", "-o", str(o1)], input=OVL, text=True, check=True)
    subprocess.run(["gcc", *CFLAGS, "-x", "c", "-", "-o", str(o2)], input="int other;\n", text=True, check=True)
    arch = make_archive(tmp, [a, b, o1, o2])
    return tmp, arch


def run_analyse(built, **over):
    tmp, arch = built
    members = members_from(arch, ["main", "main", "st01", "st02"])
    kw = inputs(**over)
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), **kw)


# The overlays as ovl_link.py leaves them: one object each, every symbol the overlay defines prefixed `<id>__`. st01 and st02 share the window
# 0x80100000 (and the name func_80100010: two different bodies), shl_02 is a window of its own. st01's C functions call its still-asm
# function by the prefixed name, a main function, a main data symbol and an overlay data symbol.
ST01 = """
extern void st01__func_80100020(void);
extern int c_one(void);
extern int D_80001000, D_80100800;
int st01__func_80100010(void) { st01__func_80100020(); return c_one() + D_80001000 + D_80100800; }
void st01__func_80100030(void) { st01__func_80100010(); }
"""
ST02 = "void st02__func_80100010(void) {}\nvoid st02__func_80100040(void);\n"
SHL02 = "int shl_02__unused;\n"
OVL_FUNCS = {
    "st01": closure.OvlIn(0x80100000, 0x14, {"func_80100010": (0x80100010, 16), "func_80100020": (0x80100020, 8), "func_80100030": (0x80100030, 12)},
                          {"func_80100010": "matching", "func_80100020": "asm", "func_80100030": "functional"}),
    "st02": closure.OvlIn(0x80100000, 0x15, {"func_80100010": (0x80100010, 4), "func_80100040": (0x80100040, 60)},
                          {"func_80100010": "matching", "func_80100040": "asm"}),
    "shl_02": closure.OvlIn(0x800D8800, 0x100, {"func_800D8800": (0x800D8800, 36)}, {"func_800D8800": "asm"}),
}


@pytest.fixture(scope="module")
def ovl_built(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("closure_ovl")
    a, b = compile_obj(tmp, "main_a", MAIN_A), compile_obj(tmp, "main_b", MAIN_B)
    objs = {oid: compile_obj(tmp, oid, src) for oid, src in (("st01", ST01), ("st02", ST02), ("shl_02", SHL02))}
    return tmp, make_archive(tmp, [a, b, *objs.values()]), objs


def run_ovl(ovl_built, overlays=None, **over):
    """analyse() with main_a/main_b as `main` and the three overlay objects as their own segments."""
    _tmp, arch, _objs = ovl_built
    raw = closure.read_archive(arch.read_bytes())
    segs = ["main", "main", "st01", "st02", "shl_02"]
    members = [(n, s, closure.parse_object(n, d)) for (n, d), s in zip(raw, segs)]
    kw = inputs(**over)
    ov = dict(OVL_FUNCS) if overlays is None else overlays
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), overlays=ov, ovl_data_names={"D_80100800"}, **kw)


# --- the archive ----------------------------------------------------------------------------------------------------------------

def test_archive_keeps_members_with_the_same_name_and_resolves_long_names(built, tmp_path):
    tmp, arch = built
    names = [n for n, _ in closure.read_archive(arch.read_bytes())]
    assert names == ["main_a", "main_b", "text.o", "text.o"]
    long = compile_obj(tmp_path, "a_member_with_a_very_long_name_indeed", "int x;")
    arch2 = make_archive(tmp_path, [long, tmp / "o1" / "text.o"], "l.a")
    assert [n for n, _ in closure.read_archive(arch2.read_bytes())] == ["a_member_with_a_very_long_name_indeed", "text.o"]


def test_not_an_archive_is_a_setup_error():
    with pytest.raises(closure.SetupError):
        closure.read_archive(b"not an archive")


def test_object_parse_gives_defs_undefs_and_relocs(built):
    tmp, arch = built
    objs = dict(zip(["a", "b"], [closure.parse_object(n, d) for n, d in closure.read_archive(arch.read_bytes())[:2]]))
    assert set(objs["a"].defs) >= {"c_one", "dead_helper"} and "live_helper" not in objs["a"].defs      # a static is local
    assert {"asm_two", "lib_x", "memcpy", "nowhere", "D_80001000"} <= objs["a"].undefs
    assert "c_one" in objs["b"].undefs and set(objs["b"].defs) == {"c_three", "c_four"}
    assert any(sym == "c_one" for rel in objs["b"].relocs.values() for _t, sym in rel)


# --- classification, roots, stubs ----------------------------------------------------------------------------------------------

def test_every_class_of_undefined_symbol(built):
    c = run_analyse(built)
    assert c.errors == []
    assert [g.name for g in c.stubs_asm] == ["asm_two", "asm_five"]          # asm_five: no C refers to it, the table needs it
    assert c.referenced == {"asm_two"}
    assert [(n, a, s) for n, a, s in c.stubs_lib] == [("lib_x", 0x80068000, 60), ("lib_y", 0x80068100, 8)]     # lib_y: through a helper
    assert c.externals["runtime"] == ["hle_call"] and c.externals["libc"] == ["memcpy"] and c.externals["data"] == ["D_80001000"]
    assert c.externals["lib-nohle"] == ["lib_x", "lib_y"] and "nowhere" not in sum(map(list, c.externals.values()), [])      # the dead helper's reference
    assert c.kind == {"c_one": "c", "asm_two": "stub", "c_three": "c", "c_four": "c", "asm_five": "stub"}


def test_library_classes_cover_every_library_function(built):
    c = run_analyse(built)
    assert c.library["hle"] == ["hle_call"] and c.library["libc"] == ["memcpy"] and c.library["nohle"] == ["lib_x", "lib_y", "lib_z"]


def test_the_walk_starts_at_every_c_game_function_and_the_entry(built):
    c = run_analyse(built)
    assert c.walk["roots"] == 3 and c.walk["members"] == 2 and c.walk["main_members"] == 2
    assert c.entry == {"symbol": "entry_marker", "function": "c_one", "addr": 0x80010000, "kind": "c", "tier": "matching"}


def test_an_extra_root_reaches_what_only_a_non_game_function_references(built):
    c = run_analyse(built, extra_roots=["dead_helper"])
    assert any("nowhere" in e and "defined nowhere" in e for e in c.errors)


def test_r4_table_is_sorted_by_address_and_holds_game_functions_and_hle_library_functions(built):
    c = run_analyse(built)
    assert c.r4 == [(0x80010000, "c_one"), (0x80010100, "asm_two"), (0x80010200, "c_three"), (0x80010300, "c_four"),
                    (0x80010400, "asm_five"), (0x80068200, "hle_call")]
    assert [a for a, _ in c.r4] == sorted(a for a, _ in c.r4)
    assert c.r4_lib == [(0x80068000, "lib_x"), (0x80068100, "lib_y"), (0x80068300, "memcpy"), (0x80068400, "lib_z")]


# --- the error path ----------------------------------------------------------------------------------------------------------

def test_a_reference_to_an_overlay_symbol_is_an_error(built, tmp_path):
    src = "extern void func_80100010(void); void ref(void) { func_80100010(); }"
    ref = compile_obj(tmp_path, "main_c", src)
    tmp, _arch = built
    arch = make_archive(tmp_path, [ref, tmp / "o1" / "text.o"], "x.a")
    members = members_from(arch, ["main", "st01"])
    kw = inputs(tiers={}, funcs={})
    c = closure.analyse(members, kw["rt_defs"], {}, {"entry_marker": 0}, {}, set(), set(), set(), extra_roots=["ref"], entry="entry_marker")
    text = "\n".join(c.errors)
    assert "func_80100010: referenced by main_c" in text and "defined only by overlay st01" in text


def test_an_address_in_an_overlay_window_that_nothing_defines_is_named_as_such(built, tmp_path):
    ref = compile_obj(tmp_path, "main_d", "extern void func_80123456(void); extern int D_80201000; void ref(void) { func_80123456(); }")
    arch = make_archive(tmp_path, [ref], "y.a")
    c = closure.analyse(members_from(arch, ["main"]), set(), {}, {"m": 0}, {}, set(), set(), set(), extra_roots=["ref"], entry="m")
    assert any("func_80123456" in e and "overlay window" in e for e in c.errors)


def test_an_unknown_name_and_a_data_symbol_that_is_not_main_s_are_errors(built):
    c = run_analyse(built, data_names=set())          # D_80001000 is now unknown
    assert any(e.startswith("D_80001000: referenced by main_a") and "defined nowhere" in e for e in c.errors)


def test_a_c_function_the_archive_does_not_define_and_an_asm_one_it_does_are_errors(built):
    c = run_analyse(built, tiers={**TIERS, "asm_five": "matching", "c_four": "asm"})
    text = "\n".join(c.errors)
    assert "asm_five: C (matching) in the source but libgame.a does not define it" in text
    assert "c_four: INCLUDE_ASM in the source but libgame.a defines it" in text


def test_a_name_both_libgame_and_libpcrt_define_is_an_error(built):
    c = run_analyse(built, rt_defs={"hle_call", "c_three"})
    assert any(e.startswith("c_three: defined by both libgame.a and libpcrt.a") for e in c.errors)


def test_a_stub_game_function_that_libpcrt_defines_is_an_error_in_any_archive_order(built, tmp_path):
    rt = {"hle_call", "asm_two"}                       # asm_two is asm in the game sources: it would get a strong stub next to the runtime's
    c = run_analyse(built, rt_defs=rt)
    assert any(e.startswith("asm_two: a game function") and "libpcrt.a" in e for e in c.errors)
    assert not any("asm_five" in e for e in c.errors)
    tmp, _ = built                                     # the same with the members in the other order: the result does not depend on it
    swapped = make_archive(tmp_path, [tmp / "obj" / "main_b", tmp / "obj" / "main_a", tmp / "o1" / "text.o", tmp / "o2" / "text.o"])
    members = members_from(swapped, ["main", "main", "st01", "st02"])
    kw = inputs(rt_defs=rt)
    c2 = closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                         kw.pop("data_names"), **kw)
    assert c2.errors == c.errors
    assert not run_analyse(built).errors               # and without the collision all is well


def test_two_game_functions_at_one_address_are_an_error_naming_both(built):
    funcs = {**GAME, "asm_five": (GAME["c_one"][0], 300), **LIBRARY}
    c = run_analyse(built, funcs=funcs, addrs={**{n: a for n, (a, _) in funcs.items()}, "entry_marker": 0x80010000})
    assert any("asm_five" in e and "c_one" in e and "both game functions at 0x80010000" in e for e in c.errors), c.errors
    two_asm = {**GAME, "asm_five": GAME["asm_two"]}
    c = run_analyse(built, funcs={**two_asm, **LIBRARY})
    assert any("asm_five" in e and "asm_two" in e and "0x80010100" in e for e in c.errors)
    assert not run_analyse(built).errors


def test_the_hle_rule_and_the_archive_must_agree(built):
    c = run_analyse(built, rt_defs=set())             # hle_call: the rule says it is defined, libpcrt.a does not
    assert any("hle_call" in e and "libpcrt.a does not" in e for e in c.errors)


def test_the_entry_must_be_a_game_function(built):
    assert any("entry nope: not a symbol" in e for e in run_analyse(built, entry="nope").errors)
    assert any("is not the address of a game function" in e
               for e in run_analyse(built, addrs={**inputs()["addrs"], "entry_marker": 0x80010001}).errors)


def test_toolchain_symbols_are_a_class_of_their_own(tmp_path):
    ref = compile_obj(tmp_path, "main_e", "extern void __asan_report_load4(void *); void ref(char *p) { __asan_report_load4(p); }")
    arch = make_archive(tmp_path, [ref], "z.a")
    c = closure.analyse(members_from(arch, ["main"]), set(), {"ref": (0x80010000, 4)}, {"ref": 0x80010000, "m": 0x80010000}, {"ref": "matching"},
                        set(), set(), set(), entry="m")
    assert c.errors == [] and c.externals["toolchain"] == ["__asan_report_load4"]


# --- the outputs ---------------------------------------------------------------------------------------------------------------

def test_write_if_changed_leaves_an_unchanged_file_alone(tmp_path):
    p = tmp_path / "d" / "f.c"
    assert closure.write_if_changed(p, "a\n") is True
    m = p.stat().st_mtime_ns
    os.utime(p, ns=(m - 10**9, m - 10**9))
    old = p.stat().st_mtime_ns
    assert closure.write_if_changed(p, "a\n") is False and p.stat().st_mtime_ns == old
    assert closure.write_if_changed(p, "b\n") is True and p.read_text() == "b\n"


def test_outputs_are_deterministic_and_carry_no_timestamps(built):
    a, b = run_analyse(built), run_analyse(built)
    for render in (closure.render_stubs, closure.render_r4):
        assert render(a) == render(b)
    inp = {"libgame_members": 4}
    assert closure.render_json(a, inp) == closure.render_json(b, inp)
    doc = json.loads(closure.render_json(a, inp))
    assert doc["schema"] == 1 and doc["game"] == {"functions": 5, "asm": 2, "functional": 1, "matching": 2, "c": 3, "stubs": 2,
                                                  "stubs_referenced_by_c": 1}
    assert doc["functions"]["asm_two"] == [0x80010100, 40, "asm", "stub"] and doc["stubs_asm"][1]["referenced_by_c"] is False
    assert [s["name"] for s in doc["stubs_lib"]] == ["lib_x", "lib_y"]


def test_stubs_c_has_one_stub_per_symbol_in_index_order(built):
    text = closure.render_stubs(run_analyse(built))
    assert 'PC_MISSING_STUB unsigned long asm_two(void) { return pc_missing_func(0); }' in text
    assert 'PC_MISSING_STUB unsigned long asm_five(void) { return pc_missing_func(1); }' in text
    assert 'PC_MISSING_STUB unsigned long lib_y(void) { return pc_missing_lib(1); }' in text
    assert '{"asm_five", 0x80010400u, 300u},' in text and "const u32 pc_missing_func_count = 2;" in text


def test_an_empty_stub_list_still_compiles(tmp_path):
    c = closure.Closure()
    stubs, r4 = tmp_path / "stubs.c", tmp_path / "r4_main.c"
    stubs.write_text(closure.render_stubs(c))
    r4.write_text(closure.render_r4(c))
    for f in (stubs, r4):
        r = subprocess.run(["gcc", "-DVERSION_PC", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-Isrc/pc/runtime", "-c", str(f), "-o",
                            str(tmp_path / (f.stem + ".o"))], cwd=ROOT, capture_output=True, text=True)
        assert r.returncode == 0, r.stderr


# --- the overlays ----------------------------------------------------------------------------------------------------------------

def test_an_r4_entry_alias_is_a_second_entry_of_the_function_inside_it(ovl_built, monkeypatch):
    monkeypatch.setattr(closure, "R4_ENTRY_ALIASES", {"st01": {0x80100014: "func_80100010"}})
    c = run_ovl(ovl_built)
    assert c.errors == []
    assert c.ovl["st01"].r4 == [(0x80100010, "st01__func_80100010"), (0x80100014, "st01__func_80100010"), (0x80100020, "st01__func_80100020"),
                                (0x80100030, "st01__func_80100030")]
    assert c.ovl["st02"].r4 == [(0x80100010, "st02__func_80100010"), (0x80100040, "st02__func_80100040")]      # another overlay: untouched
    text = closure.render_r4_ovl(c)
    assert "{0x80100014u, st01__func_80100010}," in text and '"st01:func_80100010",\n    "st01:func_80100010",' in text
    # an alias that is a function's own start, past its end or names no function of the overlay is an error and adds nothing
    for addr, name in ((0x80100010, "func_80100010"), (0x80100020, "func_80100010"), (0x80100014, "func_nope")):
        monkeypatch.setattr(closure, "R4_ENTRY_ALIASES", {"st01": {addr: name}})
        c = run_ovl(ovl_built)
        assert any("R4 entry alias" in e for e in c.errors)
        assert len(c.ovl["st01"].r4) == 3


def test_an_overlays_own_entries_are_added_like_the_hook_table(ovl_built):
    """`OvlIn.entries` (what `overlay_inputs` reads from the dual-entry allowlist, tools/dualentry.py `r4_entries`) gives the same
    second entry as the R4_ENTRY_ALIASES hook, which is empty by default; a bad one is the same error."""
    assert closure.R4_ENTRY_ALIASES == {}
    st01 = OVL_FUNCS["st01"]
    with_entry = {**OVL_FUNCS, "st01": closure.OvlIn(st01.window, st01.tag, st01.funcs, st01.tiers, {0x80100014: "func_80100010"})}
    c = run_ovl(ovl_built, with_entry)
    assert c.errors == []
    assert (0x80100014, "st01__func_80100010") in c.ovl["st01"].r4 and len(c.ovl["st01"].r4) == 4
    assert "{0x80100014u, st01__func_80100010}," in closure.render_r4_ovl(c)
    bad = {**OVL_FUNCS, "st01": closure.OvlIn(st01.window, st01.tag, st01.funcs, st01.tiers, {0x80100020: "func_80100010"})}
    assert any("R4 entry alias" in e for e in run_ovl(ovl_built, bad).errors)


def test_the_st03_table_word_comes_from_the_dual_entry_allowlist():
    """The real tree, when built: st03's D404 word (docs/dualentry-survey.md DE1) is an entry of Stg_face_near_obj_step while the
    site is pending, read from config/dualentry.us.yaml and the ELF, not from a table in closure.py."""
    elf = ROOT / "build/us/ovl/st03.elf"
    if not elf.is_file() or "PS1_ENTRY_ALIAS" in (ROOT / "src/ovl/st03/forest_dialog_lead.c").read_text():
        pytest.skip("no build, or DE1 is live")
    assert closure.dualentry.r4_entries(ROOT, "us", "st03", elf) == {0x8010D404: "Stg_face_near_obj_step"}


def test_every_overlay_function_is_in_its_own_table_c_or_stub_under_the_prefixed_name(ovl_built):
    c = run_ovl(ovl_built)
    assert c.errors == []
    st01, st02, shl = c.ovl["st01"], c.ovl["st02"], c.ovl["shl_02"]
    assert st01.r4 == [(0x80100010, "st01__func_80100010"), (0x80100020, "st01__func_80100020"), (0x80100030, "st01__func_80100030")]
    assert st01.kind == {"func_80100010": "c", "func_80100020": "stub", "func_80100030": "c"}
    # the same name and address in st02 is another function: no clash, its own table
    assert st02.r4 == [(0x80100010, "st02__func_80100010"), (0x80100040, "st02__func_80100040")] and st02.kind["func_80100040"] == "stub"
    assert shl.r4 == [(0x800D8800, "shl_02__func_800D8800")] and shl.kind == {"func_800D8800": "stub"}
    assert [(o, g.name, g.addr, g.size) for o, g in c.stubs_ovl] == [
        ("shl_02", "func_800D8800", 0x800D8800, 36), ("st01", "func_80100020", 0x80100020, 8), ("st02", "func_80100040", 0x80100040, 60)]
    assert st01.referenced == {"st01__func_80100020"}        # the asm function a C one of the overlay calls
    # main's side is unchanged by the overlays
    assert [n for _a, n in c.r4 if n in ("c_one", "asm_five")] == ["c_one", "asm_five"] and len(c.game) == 5


def test_the_overlay_walk_adds_its_c_functions_as_roots_and_what_they_reach(ovl_built):
    c = run_ovl(ovl_built)
    assert c.walk["overlays"] == 3 and c.walk["overlay_roots"] == 3          # st01's two C functions and st02's one
    assert "lib_x" in c.externals["lib-nohle"] and c.externals["data"] == ["D_80001000", "D_80100800"]     # main's data and the overlay's


def test_an_overlay_data_symbol_is_not_main_s_data_for_main_code(ovl_built, tmp_path):
    ref = compile_obj(tmp_path, "m", "extern int D_80100800; int ref(void) { return D_80100800; }")
    tmp, _arch, objs = ovl_built
    arch = make_archive(tmp_path, [ref, objs["st01"]], "d.a")
    members = [(n, s, closure.parse_object(n, d)) for (n, d), s in zip(closure.read_archive(arch.read_bytes()), ["main", "st01"])]
    kw = inputs(tiers={}, funcs={})
    c = closure.analyse(members, kw["rt_defs"], {}, {"entry_marker": 0}, {}, set(), set(), set(), extra_roots=["ref"], entry="entry_marker",
                        overlays={"st01": OVL_FUNCS["st01"]}, ovl_data_names={"D_80100800"})
    assert any(e.startswith("D_80100800: referenced by m") and "overlay window" in e for e in c.errors)


def test_a_direct_reference_from_main_or_another_overlay_to_an_overlay_function_is_an_error(ovl_built, tmp_path):
    tmp, _arch, objs = ovl_built
    for who, src, seg in (("main", "extern void st01__func_80100020(void); void ref(void) { st01__func_80100020(); }", "main"),
                          ("st02", "extern void st01__func_80100020(void); void st02__func_80100010(void) { st01__func_80100020(); }\n"
                                   "void st02__func_80100040(void);", "st02")):
        ref = compile_obj(tmp_path, f"ref_{who}", src)
        parts = [(ref, seg), (objs["st01"], "st01")]
        if seg == "main":
            parts.append((compile_obj(tmp_path, "st02x", ST02), "st02"))
        arch = make_archive(tmp_path, [p for p, _ in parts], f"{who}.a")
        members = [(n, s, closure.parse_object(n, d)) for (n, d), s in zip(closure.read_archive(arch.read_bytes()), [s for _, s in parts])]
        kw = inputs(tiers={}, funcs={})
        c = closure.analyse(members, kw["rt_defs"], {}, {"entry_marker": 0}, {}, set(), set(), {"D_80001000"}, extra_roots=["ref"] if who == "main" else [],
                            entry="entry_marker", overlays={k: v for k, v in OVL_FUNCS.items() if k in ("st01", "st02")}, ovl_data_names={"D_80100800"})
        assert any("st01__func_80100020" in e and "only the overlay itself reaches its functions by name" in e for e in c.errors), (who, c.errors)


def test_overlay_inconsistencies_are_errors_naming_the_overlay(ovl_built):
    f = dict(OVL_FUNCS["st01"].funcs)
    tiers = dict(OVL_FUNCS["st01"].tiers)
    # a C function the object does not define, an asm one it does, a function no C unit knows, the tag clash and a zero tag
    bad = closure.OvlIn(0x80100000, 0x14, f, {**tiers, "func_80100020": "matching", "func_80100010": "asm"})
    text = "\n".join(run_ovl(ovl_built, overlays={"st01": bad}).errors)
    assert "st01:func_80100020: C (matching) in the source but the overlay object does not define it" in text
    assert "st01:func_80100010: INCLUDE_ASM in the source but the overlay object defines it" in text
    unknown = closure.OvlIn(0x80100000, 0x14, {**f, "func_80100099": (0x80100099, 4)}, tiers)
    assert "st01:func_80100099: a function of the overlay's ELF that no C unit of st01" in "\n".join(run_ovl(ovl_built, overlays={"st01": unknown}).errors)
    clash = {**OVL_FUNCS, "st02": closure.OvlIn(0x80100000, 0x14, OVL_FUNCS["st02"].funcs, OVL_FUNCS["st02"].tiers)}
    assert "overlays st01 and st02 are both linked at 0x80100000 with the id 0x00000014" in "\n".join(run_ovl(ovl_built, overlays=clash).errors)
    zero = {**OVL_FUNCS, "shl_02": closure.OvlIn(0x800D8800, 0, OVL_FUNCS["shl_02"].funcs, OVL_FUNCS["shl_02"].tiers)}
    assert "overlay shl_02: its id (the first word of its chunk) is 0" in "\n".join(run_ovl(ovl_built, overlays=zero).errors)
    twice = closure.OvlIn(0x80100000, 0x14, {**f, "func_80100024": (0x80100020, 4)}, {**tiers, "func_80100024": "asm"})
    assert "are both game functions at 0x80100020" in "\n".join(run_ovl(ovl_built, overlays={"st01": twice}).errors)
    # an overlay with no object in the input
    assert "overlay st09: 0 objects in the input, one expected" in "\n".join(
        run_ovl(ovl_built, overlays={**OVL_FUNCS, "st09": OVL_FUNCS["st02"]}).errors)


def test_an_overlay_object_defining_an_unprefixed_name_is_an_error(built):
    # the legacy archive's st01 object defines func_80100010 without the prefix
    tmp, arch = built
    members = members_from(arch, ["main", "main", "st01", "st02"])
    kw = inputs()
    ov = {"st01": closure.OvlIn(0x80100000, 0x14, {"func_80100010": (0x80100010, 4)}, {"func_80100010": "asm"}),
          "st02": closure.OvlIn(0x80100000, 0x15, {}, {})}
    c = closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                        kw.pop("data_names"), overlays=ov, **kw)
    assert any("overlay st01: the object defines func_80100010, which does not carry the prefix st01__" in e for e in c.errors)


def test_overlay_stubs_and_tables_are_rendered_with_the_prefixed_symbols(ovl_built):
    c = run_ovl(ovl_built)
    stubs = closure.render_stubs(c)
    assert '{"asm_two", 0x80010100u, 40u}' in stubs and '{"st01:func_80100020", 0x80100020u, 8u}' in stubs
    assert '{"st02:func_80100040", 0x80100040u, 60u}' in stubs and '{"shl_02:func_800D8800", 0x800D8800u, 36u}' in stubs
    assert "unsigned long st01__func_80100020(void) { return pc_missing_func(2); }" in stubs.replace("PC_MISSING_STUB ", "") or \
        "st01__func_80100020(void)" in stubs
    # main's stubs first, in the stubs' index order, then the overlays' by id
    names = [ln.split('"')[1] for ln in stubs.splitlines() if ln.startswith("    {\"") and "u}," in ln][:5]
    assert names == ["asm_two", "asm_five", "shl_02:func_800D8800", "st01:func_80100020", "st02:func_80100040"]
    r4 = closure.render_r4_ovl(c)
    assert "{0x80100010u, st01__func_80100010}" in r4 and "{0x80100010u, st02__func_80100010}" in r4 and '"st01:func_80100020"' in r4
    assert "static const Ps1OvlTable window_80100000[2]" in r4 and '{"st01", 0x00000014u, &st01_table}' in r4 and '{"st02", 0x00000015u, &st02_table}' in r4
    assert "0x800D8800u, 0x80100000u, window_800D8800, 1u}" in r4 and "0x80100000u, 0x80200000u, window_80100000, 2u}" in r4
    assert "const Ps1OvlSet pc_r4_ovl = {windows, 2u};" in r4
    empty = closure.render_r4_ovl(run_analyse(("x", None)) if False else closure.Closure())
    assert "const Ps1OvlSet pc_r4_ovl = {windows, 0u};" in empty


def test_the_json_has_the_overlay_tables_and_stays_deterministic(ovl_built):
    c = run_ovl(ovl_built)
    text = closure.render_json(c, {})
    assert text == closure.render_json(run_ovl(ovl_built), {})
    doc = json.loads(text)
    assert doc["r4"]["overlay_entries"] == 6
    st01 = doc["overlays"]["st01"]
    assert (st01["window"], st01["tag"], st01["functions"], st01["asm"], st01["functional"], st01["matching"], st01["c"], st01["stubs"]) == (
        0x80100000, 0x14, 3, 1, 1, 1, 2, 1)
    assert st01["fns"]["func_80100020"] == [0x80100020, 8, "asm", "stub"] and st01["fns"]["func_80100010"][3] == "c"
    assert doc["overlays"]["st02"]["fns"]["func_80100010"][0] == 0x80100010


def test_the_report_counts_overlay_functions_per_rung_as_c_and_stubs(ovl_built):
    c = run_ovl(ovl_built)
    doc = json.loads(closure.render_json(c, {}))
    fncov = {"rungs": [{"name": "title", "what": "the title", "asm_names": ["asm_two", "func_80100020"],
                        "c_names": ["c_one", "func_80100010", "func_80100030"], "library": [],
                        "by_seg": {"st01": {"asm": 1, "c": 2}}}]}
    row = closure.rung_rows(doc, fncov)[0]
    assert row["entered"] == 2 and row["overlay"] == 3 and set(row["overlays"]) == {"st01"}
    o = row["overlays"]["st01"]
    assert o["entered"] == 3 and o["c"] == 2 and o["stubs"] == ["func_80100020"] and o["stub_bytes"] == 8
    text = closure.format_report(doc, fncov)
    assert "6 game functions of 3 overlays: 3 C (1 functional), 3 stubs" in text and "overlay st01: 3 entered: C 2, stub 1 (8 bytes asm)" in text
    assert closure.stop_line("pc_missing_func: st01:func_80100020 (0x80100020, 8 bytes asm)\n", doc, fncov).endswith("first entered in the title rung")


# --- the C side: r4.c, missing.c and the generated files, in one program ----------------------------------------------------

DRIVER = r"""
#include "missing.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const Ps1FnTable pc_r4_main;
extern const Ps1OvlSet pc_r4_ovl;
void st01__func_80100010(void) {}
void st01__func_80100030(void) {}
void st02__func_80100010(void) {}
int c_one(void) { return 1; }
int c_three(void) { return 3; }
int c_four(void) { return 4; }
void hle_call(void) {}
u32 pc_kernel_current_thread(void) { return 0xFF000000u; }

static jmp_buf jb;
static char msg[400];
static void hook(const char *m) { snprintf(msg, sizeof msg, "%s", m); longjmp(jb, 1); }

static int fatal_of_fn(u32 addr) {
    Ps1FatalHook old = ps1_set_fatal_hook(hook);
    int fatal = 0;
    msg[0] = 0;
    if (setjmp(jb) == 0) { void (*volatile f)(void) = pc_ps1_fn(addr); (void)f; } else { fatal = 1; }
    ps1_set_fatal_hook(old);
    return fatal;
}
static int fatal_of_addr(void (*fn)(void)) {
    Ps1FatalHook old = ps1_set_fatal_hook(hook);
    int fatal = 0;
    msg[0] = 0;
    if (setjmp(jb) == 0) { volatile u32 a = pc_ps1_fn_addr(fn); (void)a; } else { fatal = 1; }
    ps1_set_fatal_hook(old);
    return fatal;
}
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s (msg: %s)\n", __LINE__, #c, msg); return 1; } } while (0)

int main(int argc, char **argv) {
    unsigned long (*stub)(void);
    if (argc > 1 && !strcmp(argv[1], "libstub")) {
        extern unsigned long lib_x(void);
        printf("returned %lu\n", lib_x());
        return 0;
    }
    if (argc > 3 && !strcmp(argv[1], "ovlstub")) {   /* enter an overlay's stub: ovlstub ADDR ID */
        pc_r4_install(&pc_r4_main);
        pc_r4_install_overlays(&pc_r4_ovl);
        *PS1_P(u32, 0x80100000u) = (u32)strtoul(argv[3], 0, 16);
        stub = (unsigned long (*)(void))pc_ps1_fn((u32)strtoul(argv[2], 0, 16));
        printf("returned %lu\n", stub());
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "stub")) {      /* enter a stub: the mode comes from the environment */
        pc_r4_install(&pc_r4_main);
        stub = (unsigned long (*)(void))pc_ps1_fn(argc > 2 ? (u32)strtoul(argv[2], 0, 16) : 0);
        printf("returned %lu\n", stub());
        return 0;
    }
    CHECK(fatal_of_fn(0x80010000u));                                            /* no table: the old abort, whatever the address */
    CHECK(strstr(msg, "R4: no native function registered for PS1 address 0x80010000"));
    pc_r4_install(&pc_r4_main);
    CHECK(pc_ps1_fn(0x80010000u) == (void (*)(void))c_one);
    CHECK(pc_ps1_fn(0x80010200u) == (void (*)(void))c_three && pc_ps1_fn(0x80010300u) == (void (*)(void))c_four);
    CHECK(pc_ps1_fn(0x80068200u) == (void (*)(void))hle_call);                 /* an HLE'd library function */
    CHECK(pc_ps1_fn(0x80010100u) != NULL && pc_ps1_fn(0x80010400u) != NULL);       /* the stubs are legitimate callables */
    CHECK(pc_ps1_fn(0x80010100u) != pc_ps1_fn(0x80010400u));
    CHECK(pc_ps1_fn_addr((void (*)(void))c_one) == 0x80010000u && pc_ps1_fn_addr((void (*)(void))c_four) == 0x80010300u);
    CHECK(pc_ps1_fn_addr(pc_ps1_fn(0x80010100u)) == 0x80010100u);               /* the way back works for a stub too */
    CHECK(pc_ps1_fn_addr(pc_ps1_fn(0x80068200u)) == 0x80068200u);
    CHECK(fatal_of_addr((void (*)(void))main) && strstr(msg, "is not in the table"));
    CHECK(fatal_of_fn(0x80010004u) && strstr(msg, "not a function entry") && strstr(msg, "c_one below") && strstr(msg, "asm_two above"));
    CHECK(fatal_of_fn(0x80000010u) && strstr(msg, "nearest: - below, c_one above"));
    CHECK(fatal_of_fn(0x80068300u) && strstr(msg, "memcpy") && strstr(msg, "no HLE"));         /* a library function without an HLE */
    CHECK(fatal_of_fn(0x80100010u) && strstr(msg, "overlay window") && strstr(msg, "no overlay tables are installed"));
    CHECK(fatal_of_fn(0x801D8000u) && strstr(msg, "overlay window"));
    CHECK(pc_r4_name(0x80100010u) == NULL);
    pc_r4_install_overlays(&pc_r4_ovl);
    {
        u32 *w1 = PS1_P(u32, 0x80100000u), *w2 = PS1_P(u32, 0x800D8800u);
        *w1 = 0;
        CHECK(fatal_of_fn(0x80100010u) && strstr(msg, "window 0x80100000") && strstr(msg, "nothing loaded"));
        *w1 = 0x99;                                                              /* an id no overlay has */
        CHECK(fatal_of_fn(0x80100010u) && strstr(msg, "holds the id 0x00000099") && strstr(msg, "no overlay table has that id") &&
              strstr(msg, "2 overlay(s)"));
        *w1 = 0x14;                                                              /* st01 */
        CHECK(pc_ps1_fn(0x80100010u) == (void (*)(void))st01__func_80100010);
        CHECK(pc_ps1_fn(0x80100030u) == (void (*)(void))st01__func_80100030);
        CHECK(pc_ps1_fn(0x80100020u) != NULL && pc_ps1_fn(0x80100020u) != pc_ps1_fn(0x80100010u));     /* the stub of the asm one */
        CHECK(fatal_of_fn(0x80100040u) && strstr(msg, "not a function entry of overlay st01") && strstr(msg, "id 0x00000014") &&
              strstr(msg, "st01:func_80100030 below, - above"));
        CHECK(fatal_of_fn(0x80100014u) && strstr(msg, "st01:func_80100010 below, st01:func_80100020 above"));
        CHECK(strcmp(pc_r4_name(0x80100020u), "st01:func_80100020") == 0 && pc_r4_name(0x80100040u) == NULL);
        *w1 = 0x15;                                                              /* st02: the same address, another body */
        CHECK(pc_ps1_fn(0x80100010u) == (void (*)(void))st02__func_80100010 && pc_ps1_fn(0x80100010u) != (void (*)(void))st01__func_80100010);
        CHECK(pc_ps1_fn(0x80100040u) != NULL && fatal_of_fn(0x80100030u) && strstr(msg, "overlay st02"));
        CHECK(strcmp(pc_r4_name(0x80100040u), "st02:func_80100040") == 0);
        CHECK(fatal_of_fn(0x800D8800u) && strstr(msg, "window 0x800D8800") && strstr(msg, "nothing loaded"));   /* SHL: its own window */
        *w2 = 0x100;
        CHECK(pc_ps1_fn(0x800D8800u) != NULL && pc_ps1_fn_addr(pc_ps1_fn(0x800D8800u)) == 0x800D8800u);
        CHECK(fatal_of_fn(0x801D8000u) && strstr(msg, "overlay st02") && strstr(msg, "window 0x80100000"));   /* a window runs to the next base */
        *w2 = 0;
        *w1 = 0;
        /* the way back needs no loaded id: a function pointer names its overlay */
        CHECK(pc_ps1_fn_addr((void (*)(void))st01__func_80100010) == 0x80100010u && pc_ps1_fn_addr((void (*)(void))st02__func_80100010) == 0x80100010u);
        CHECK(pc_ps1_fn_addr((void (*)(void))st01__func_80100030) == 0x80100030u && pc_ps1_fn_addr((void (*)(void))c_one) == 0x80010000u);
        {
            u32 off = 0;
            const char *n = pc_r4_host_name((const char *)st01__func_80100030 + 3, &off);
            CHECK(n != NULL && off < 0x4000);
        }
    }
    pc_r4_install_overlays(NULL);
    CHECK(fatal_of_fn(0x80100010u) && strstr(msg, "no overlay tables are installed"));
    CHECK(strcmp(pc_r4_name(0x80010400u), "asm_five") == 0 && strcmp(pc_r4_name(0x80068400u), "lib_z") == 0 && pc_r4_name(0x80010001u) == NULL);
    {
        u32 off = 0;
        const char *n = pc_r4_host_name((const char *)c_three + 5, &off);
        CHECK(n != NULL && off < 0x4000);
    }
    pc_r4_install(NULL);
    CHECK(fatal_of_fn(0x80010000u) && strstr(msg, "no native function registered"));
    CHECK(fatal_of_addr((void (*)(void))c_one) && strstr(msg, "no function table installed"));
    printf("driver ok\n");
    return 0;
}
"""


@pytest.fixture(scope="module")
def cprog(built, ovl_built, tmp_path_factory):
    """The driver, r4.c, missing.c, ps1ram.c and the generated stubs.c / r4_main.c / r4_ovl.c linked into one program."""
    tmp = tmp_path_factory.mktemp("cprog")
    c = run_ovl(ovl_built)
    (tmp / "stubs.c").write_text(closure.render_stubs(c))
    (tmp / "r4_main.c").write_text(closure.render_r4(c))
    (tmp / "r4_ovl.c").write_text(closure.render_r4_ovl(c))
    (tmp / "driver.c").write_text(DRIVER)
    rt = ROOT / "src" / "pc" / "runtime"
    exe = tmp / "prog"
    cmd = ["gcc", "-m64", "-O2", "-g", "-no-pie", "-fcommon", "-DVERSION_PC", "-Wall", "-Wextra", "-Werror", "-fno-builtin", "-foptimize-sibling-calls",
           "-I" + str(ROOT / "include"), "-I" + str(rt), "-o", str(exe), str(tmp / "driver.c"), str(tmp / "stubs.c"), str(tmp / "r4_main.c"),
           str(tmp / "r4_ovl.c"), str(rt / "r4.c"), str(rt / "missing.c"), str(rt / "finalizer.c"), str(rt / "ps1ram.c"), "-T", str(rt / "arena.ld"), "-lm"]
    # the generated r4_main.c declares c_one etc. as void(void); the driver defines them with other types: a separate translation unit
    r = subprocess.run(cmd, capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return exe


def run_prog(exe, *args, env=None):
    def nocore():
        import resource
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    e = {**os.environ, **(env or {})}
    e.pop("MML_PC_MISSING", None) if env is None or "MML_PC_MISSING" not in env else None
    return subprocess.run([str(exe), *args], capture_output=True, text=True, env=e, preexec_fn=nocore, timeout=60)


def test_r4_lookup_in_both_directions_and_every_miss(cprog):
    r = run_prog(cprog)
    assert r.returncode == 0 and "driver ok" in r.stdout, r.stdout + r.stderr


def test_a_game_stub_aborts_with_the_stop_line(cprog):
    r = run_prog(cprog, "stub", "80010100")
    assert r.returncode == -signal.SIGABRT
    assert r.stderr.splitlines()[0] == "pc_missing_func: asm_two (0x80010100, 40 bytes asm)"
    assert "  thread: 0xFF000000 (the scheduler/main thread)" in r.stderr and "  from:" in r.stderr


def test_an_overlay_stub_aborts_with_the_overlay_named_in_the_stop_line(cprog):
    r = run_prog(cprog, "ovlstub", "80100020", "14")
    assert r.returncode == -signal.SIGABRT
    assert r.stderr.splitlines()[0] == "pc_missing_func: st01:func_80100020 (0x80100020, 8 bytes asm)"
    r = run_prog(cprog, "ovlstub", "80100040", "15")           # st02's own stub at its own address
    assert r.stderr.splitlines()[0] == "pc_missing_func: st02:func_80100040 (0x80100040, 60 bytes asm)"
    r = run_prog(cprog, "ovlstub", "80100020", "15")           # st02 is loaded: st01's function is not there
    assert r.returncode == -signal.SIGABRT and "not a function entry of overlay st02" in r.stderr


def test_the_survey_mode_returns_zero_once_per_function(cprog):
    r = run_prog(cprog, "stub", "80010100", env={"MML_PC_MISSING": "log"})
    assert r.returncode == 0 and r.stdout == "returned 0\n"
    assert r.stderr == "pc_missing_func: asm_two (0x80010100, 40 bytes asm)\n"


def test_a_library_stub_always_aborts_even_in_survey_mode(cprog):
    """lib_x has no HLE, so it is not in the R4 table: the driver's `libstub` mode calls the generated stub directly."""
    for mode in ("abort", "log"):
        r = run_prog(cprog, "libstub", env={"MML_PC_MISSING": mode})
        assert r.returncode == -signal.SIGABRT, (mode, r.stdout, r.stderr)
        assert r.stderr.splitlines()[0] == "pc_missing_lib: lib_x (0x80068000, a Psy-Q library function with no HLE)"
        assert "returned" not in r.stdout


def test_a_bad_survey_value_is_loud(cprog):
    r = run_prog(cprog, "stub", "80010100", env={"MML_PC_MISSING": "maybe"})
    assert r.returncode == -signal.SIGABRT and "MML_PC_MISSING=maybe: the values are abort" in r.stderr


# --- the closure end to end on a scratch tree ---------------------------------------------------------------------------------

def tiny_elf(tmp, funcs=None, name="main.elf", extra=()):
    """A 64-bit ELF with the function symbols and one data symbol of GAME/LIBRARY (or `funcs`) at their addresses (the closure reads names,
    addresses and sizes only), and the asm lines `extra`."""
    asm = [".text"]
    for fname, (addr, size) in (funcs or {**GAME, **LIBRARY}).items():
        asm += [f".globl {fname}", f".type {fname},@function", f".size {fname},{size}", f"{fname} = {addr}"]
    if funcs is None:
        asm += [".globl entry_marker", f"entry_marker = {GAME['c_one'][0]}", ".globl D_80001000", ".type D_80001000,@object", ".size D_80001000,4",
                "D_80001000 = 0x80001000"]
    else:
        asm += [".globl D_80100800", ".type D_80100800,@object", ".size D_80100800,4", "D_80100800 = 0x80100800"]
    asm += list(extra)
    s = tmp / (name + ".s")
    s.write_text("\n".join(asm) + "\n")
    elf = tmp / name
    subprocess.run(["gcc", "-m64", "-nostdlib", "-static", "-Wl,--no-warn-rwx-segments", "-Wl,-e,0", "-o", str(elf), str(s)], check=True,
                   capture_output=True)
    return elf


def cli_tree(tmp_path, monkeypatch, st01_src=ST01, st01_elf_extra=()):
    """The tree `closure.main` reads, under tmp_path (main_a/main_b, the three overlays; st01's source and extra asm lines of its ELF may be
    given); returns the per-unit tiers the patched `source_tiers` serves."""
    for rel in ("src/main/main_a.c", "src/main/main_b.c", "src/ovl/st01/title_screen.c", "src/ovl/st02/opening_flight_scene.c", "src/ovl/shl_02/aimed_shot.c"):
        (tmp_path / rel).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / rel).write_text("int x;\n")
    # libgame.a holds main's objects, named `<stem>.o`; each overlay is its own prefixed object under build/pc/ovl/
    objs = []
    for name, src in (("main_a", MAIN_A), ("main_b", MAIN_B)):
        p = tmp_path / "stage" / f"{name}.o"
        p.parent.mkdir(exist_ok=True)
        subprocess.run(["gcc", *CFLAGS, "-x", "c", "-", "-o", str(p)], input=src, text=True, check=True)
        objs.append(p)
    (tmp_path / "build/pc/ovl").mkdir(parents=True)
    (tmp_path / "build/us/ovl").mkdir(parents=True)
    make_archive(tmp_path / "build/pc", objs)
    make_archive(tmp_path / "build/pc", [compile_obj(tmp_path / "stage", "rt", "void hle_call(void) {}")], "libpcrt.a")
    for oid, src in (("st01", st01_src), ("st02", ST02), ("shl_02", SHL02)):
        o = OVL_FUNCS[oid]
        subprocess.run(["gcc", *CFLAGS, "-x", "c", "-", "-o", str(tmp_path / f"build/pc/ovl/{oid}.o")], input=src, text=True, check=True)
        shutil.copy(tiny_elf(tmp_path, o.funcs, f"{oid}.elf", st01_elf_extra if oid == "st01" else ()), tmp_path / f"build/us/ovl/{oid}.elf")
        (tmp_path / f"build/us/ovl/{oid}.bin").write_bytes(o.tag.to_bytes(4, "little") + b"\0" * 12)
    shutil.copy(tiny_elf(tmp_path), tmp_path / "build/us/main.elf")
    (tmp_path / "objdiff.json").write_text("{}")
    (tmp_path / "config").mkdir()
    (tmp_path / "config/overlays.us.yaml").write_text("units:\n" + "".join(
        f"  - id: {oid}\n    vram: '0x{o.window:08x}'\n" for oid, o in OVL_FUNCS.items()))
    monkeypatch.setattr(closure, "ROOT", tmp_path)
    monkeypatch.setattr(closure.redux_fncov.configure, "ROOT", tmp_path)
    tiers = {"main": dict(TIERS), **{oid: dict(o.tiers) for oid, o in OVL_FUNCS.items()}}
    monkeypatch.setattr(closure.redux_fncov, "source_tiers", lambda unit, root=None: dict(tiers[unit]))
    monkeypatch.setattr(closure.redux_fncov, "hle_names", lambda *a: {"hle_call"})
    monkeypatch.setattr(closure, "host_libc_names", lambda: {"memcpy"})
    return tiers


def test_the_command_line_end_to_end_writes_once_and_fails_on_an_error(ovl_built, tmp_path, monkeypatch, capsys):
    tiers = cli_tree(tmp_path, monkeypatch)
    assert closure.main(["--entry", "entry_marker"]) == 0
    out = capsys.readouterr().out
    assert "5 game functions (3 C, 2 stubs), 2 library stubs, R4 table 6 entries" in out and "4 of 4 files rewritten" in out
    assert "3 overlays: 6 functions (3 C, 3 stubs)" in out
    names = ("stubs.c", "r4_main.c", "r4_ovl.c", "closure.json")
    files = {f: (tmp_path / "build/pc/closure" / f).stat().st_mtime_ns for f in names}
    assert closure.main(["--entry", "entry_marker"]) == 0
    assert "0 of 4 files rewritten" in capsys.readouterr().out
    assert {f: (tmp_path / "build/pc/closure" / f).stat().st_mtime_ns for f in files} == files        # restat: nothing touched
    doc = json.loads((tmp_path / "build/pc/closure/closure.json").read_text())
    assert doc["overlays"]["st01"]["tag"] == 0x14 and doc["overlays"]["shl_02"]["window"] == 0x800D8800      # tag from the payload, window from the config
    # an error in an overlay: nothing is written, exit 1, the list on stderr
    tiers["st01"] = {**tiers["st01"], "func_80100020": "matching"}
    stubs = (tmp_path / "build/pc/closure/stubs.c").read_text()
    assert closure.main(["--entry", "entry_marker"]) == 1
    assert "st01:func_80100020: C (matching) in the source but the overlay object does not define it" in capsys.readouterr().err
    assert (tmp_path / "build/pc/closure/stubs.c").read_text() == stubs
    tiers["st01"] = dict(OVL_FUNCS["st01"].tiers)
    # an error: nothing is written, exit 1, the list on stderr
    tiers["main"] = {**TIERS, "c_four": "asm"}
    assert closure.main(["--entry", "entry_marker"]) == 1
    err = capsys.readouterr().err
    assert "closure: 1 error(s):" in err and "c_four: INCLUDE_ASM in the source but libgame.a defines it" in err
    assert (tmp_path / "build/pc/closure/stubs.c").read_text() == stubs
    tiers["main"] = dict(TIERS)
    # a payload that is missing, and a stale archive, are setup errors
    (tmp_path / "build/us/ovl/st02.bin").unlink()
    assert closure.main(["--entry", "entry_marker"]) == 2 and "st02.bin not found" in capsys.readouterr().err
    (tmp_path / "src/main/main_c.c").write_text("int y;\n")
    assert closure.main(["--entry", "entry_marker"]) == 2 and "stale archive" in capsys.readouterr().err


# st01's C reads a renamed global of the overlay's data: splat's absolute NOTYPE symbol (0x80100900) of a name that is not `D_<ADDR>`
# (m7-closurenamed2: namepass42's St03_paired_companions, read by st03 C, failed `make pc`)
ST01_NAMED = ST01.replace("extern int D_80001000", "extern int St01_named_datum, D_80001000").replace(
    "{ st01__func_80100010(); }", "{ St01_named_datum = st01__func_80100010(); }")
NAMED_ABS = [".globl St01_named_datum", "St01_named_datum = 0x80100900"]


def test_a_renamed_absolute_overlay_datum_is_data_when_a_symbols_file_names_it(ovl_built, tmp_path, monkeypatch, capsys):
    assert "St01_named_datum = st01__func_80100010()" in ST01_NAMED
    cli_tree(tmp_path, monkeypatch, ST01_NAMED, NAMED_ABS)
    (tmp_path / "config/symbols.us.ovl.st01.txt").write_text("St01_named_datum = 0x80100900; // size:0x4\n")
    assert closure.main(["--entry", "entry_marker"]) == 0, capsys.readouterr().err


def test_a_renamed_absolute_overlay_datum_no_symbols_file_names_is_defined_nowhere(ovl_built, tmp_path, monkeypatch, capsys):
    cli_tree(tmp_path, monkeypatch, ST01_NAMED, NAMED_ABS)
    assert closure.main(["--entry", "entry_marker"]) == 1
    assert "St01_named_datum: referenced by overlay st01" in (err := capsys.readouterr().err) and "defined nowhere" in err, err


# --- the report ------------------------------------------------------------------------------------------------------------------

FNCOV = {"rungs": [
    {"name": "boot", "what": "the boot", "asm_names": ["asm_two"], "c_names": ["c_one"], "library": ["hle_call", "lib_x", "memcpy", "mystery"]},
    {"name": "title", "what": "the title", "asm_names": ["asm_two", "asm_five", "func_80100010"], "c_names": ["c_one", "c_three"],
     "library": ["hle_call", "lib_x", "lib_y", "memcpy", "mystery"]}]}


def test_the_report_counts_per_rung_and_names_the_library_work(built):
    c = run_analyse(built)
    doc = json.loads(closure.render_json(c, {}))
    rows = {r["name"]: r for r in closure.rung_rows(doc, FNCOV)}
    assert rows["boot"]["entered"] == 2 and rows["boot"]["c"] == 1 and rows["boot"]["stubs"] == ["asm_two"] and rows["boot"]["overlay"] == 0
    assert rows["title"]["entered"] == 4 and rows["title"]["overlay"] == 1 and rows["title"]["stubs"] == ["asm_five", "asm_two"]      # by size
    assert rows["title"]["stub_bytes"] == 340 and rows["title"]["functional"] == 1
    assert rows["boot"]["hle"] == ["hle_call"] and rows["boot"]["libc"] == ["memcpy"] and rows["boot"]["nohle"] == ["lib_x"]
    assert rows["title"]["nohle"] == ["lib_x", "lib_y"] and rows["boot"]["unknown_lib"] == ["mystery"]
    text = closure.format_report(doc, FNCOV, "pc_missing_lib: lib_x (0x80068000, a Psy-Q library function with no HLE)\n", limit=1)
    assert "rung boot: the boot" in text and "stub 1 (40 bytes asm)" in text and "without HLE: lib_x" in text
    assert "stubs by size (largest 1 of 2; --names for all):" in text and "asm_five:300" in text and "asm_two:40" not in text.split("rung title")[1]
    assert text.splitlines()[-1].startswith("the last run stopped at pc_missing_lib: lib_x (0x80068000") and "first entered in the boot rung" in text.splitlines()[-1]


def test_the_stop_line_of_a_log(built):
    doc = json.loads(closure.render_json(run_analyse(built), {}))
    assert "has no stop line" in closure.stop_line("hello\n", doc, FNCOV)
    assert closure.stop_line("pc_missing_func: asm_five (0x80010400, 300 bytes asm)\n  thread: 0\n", doc, FNCOV).endswith("first entered in the title rung")
    assert closure.stop_line("pc_missing_func: other (0x1, 1 bytes asm)\n", doc, FNCOV).endswith("was not entered in the coverage run")
    assert closure.stop_line("ps1: pc_ps1_fn: R4: x\n", doc, FNCOV) == "the last run stopped at ps1: pc_ps1_fn: R4: x"
    assert closure.stop_line("pc_missing_func: a (0x1, 1 bytes asm)\npc_missing_func: asm_two (0x1, 1 bytes asm)\n", doc, FNCOV).startswith(
        "the last run stopped at pc_missing_func: asm_two")


def test_report_cli_reads_the_json_files(built, tmp_path, monkeypatch, capsys):
    doc = closure.render_json(run_analyse(built), {})
    (tmp_path / "c.json").write_text(doc)
    (tmp_path / "f.json").write_text(json.dumps(FNCOV))
    (tmp_path / "run.log").write_text("pc_missing_func: asm_two (0x80010100, 40 bytes asm)\n")
    monkeypatch.setattr(closure, "ROOT", tmp_path)
    assert closure.main(["--report", "--closure", "c.json", "--fncov", "f.json", "--log", str(tmp_path / "run.log"), "--names"]) == 0
    out = capsys.readouterr().out
    assert out.startswith("closure: 5 game functions of main: 3 C (1 functional), 2 stubs (1 referenced by C code); 2 library stubs")
    assert out.splitlines()[-1].startswith("the last run stopped at pc_missing_func: asm_two")
    assert closure.main(["--report", "--closure", "nope.json", "--fncov", "f.json"]) == 2
    assert "closure.json" in capsys.readouterr().err
    (tmp_path / "bad.json").write_text("{")
    assert closure.main(["--report", "--closure", "bad.json", "--fncov", "f.json"]) == 2


# --- game_run.py ------------------------------------------------------------------------------------------------------------------

def script(tmp_path, body):
    p = tmp_path / "prog.sh"
    p.write_text("#!/bin/sh\n" + textwrap.dedent(body))
    p.chmod(p.stat().st_mode | stat.S_IXUSR)
    return p


@pytest.mark.parametrize("mode", ["slow", "stuck", "talking", "endless", "error"])
def test_game_run_pass_watchdog(tmp_path, mode):
    # The actual wrapper and its child process group. A supplied cue bypasses
    # disc discovery for this stand-in. The game flushes one line per pass.
    body = """
        test "$MML_PC_PROGRESS" = 1 || exit 4
        echo 'pc_game: progress 7000'
    """
    if mode == "slow":
        body += """
            for pass in 8000 9000 9900 11500; do
                sleep 0.35
                echo "pc_game: progress $pass"
            done
            echo 'pc_game: frames 11500 reached'
        """
    elif mode == "talking":
        body += """
            printf '%070000d\n' 0
            for n in 1 2 3 4 5 6 7 8; do
                echo "pc_game: progress 7000"
                echo "pc_game: progress 600$n"
                echo "noise pass=900$n"
                echo "pc_game: progress 900$n?"
                sleep 0.25
            done
        """
    elif mode == "endless":
        body += """
            n=7000
            while test "$n" -lt 7045; do
                sleep 0.15
                n=$((n + 1))
                echo "pc_game: progress $n"
            done
        """
    elif mode == "error":
        body += "exit 7\n"
    else:
        body += "sleep 2\nexit 0\n"  # a delayed watchdog would accept the exit
    log = ROOT / "build" / f"watchdog-{os.getpid()}.log"
    try:
        p = subprocess.run([sys.executable, "tools/pc/game_run.py", "--program", script(tmp_path, body),
                            "--log", log, "--timeout", "1", "--frames", "11500", "--", "--cue", "unused"],
                           cwd=ROOT, capture_output=True, text=True, timeout=12)
        print(mode, p.returncode, p.stdout.splitlines()[:1])
        assert p.returncode == (0 if mode == "slow" else 1), (p.stdout, p.stderr)
        if mode == "slow":
            assert "frames 11500 reached" in p.stdout
        elif mode == "endless":
            assert "wall limit 5 s at pass 7" in p.stdout
        elif mode == "error":
            assert "exit status 7" in p.stdout
        else:
            assert "no pass advance within 1 s: hang at pass 7000" in p.stdout
    finally:
        log.unlink(missing_ok=True)


@pytest.mark.parametrize("limit", [0, -1, float("inf"), float("nan")])
def test_game_run_rejects_invalid_timeout(tmp_path, limit):
    with pytest.raises(game_run.SetupError, match="finite and positive"):
        game_run.run("unused", limit, tmp_path / "log", [])


def test_game_run_classifies_the_ways_a_run_can_end(tmp_path):
    abort_line = 'echo "pc_missing_func: Debug_install_crash_handler (0x80012938, 80 bytes asm)" >&2\nkill -ABRT $$\n'
    ok, msg = game_run.run(script(tmp_path, abort_line), 120, tmp_path / "log", [])
    assert ok and msg == "pc-game: stopped at pc_missing_func: Debug_install_crash_handler (0x80012938, 80 bytes asm)"
    ok, msg = game_run.run(script(tmp_path, 'echo "pc_missing_lib: __main (0x80067FF8, x)" >&2\nkill -ABRT $$\n'), 120, tmp_path / "log", [])
    assert ok and "pc_missing_lib: __main" in msg
    ok, msg = game_run.run(script(tmp_path, "exit 0\n"), 120, tmp_path / "log", [])
    assert ok and msg == "pc-game: exited with status 0"
    ok, msg = game_run.run(script(tmp_path, 'echo "pc_game: frames 600 reached"\nexit 0\n'), 120, tmp_path / "log", [])
    assert ok and msg == "pc-game: exited with status 0 (pc_game: frames 600 reached)"          # the frame bound ended it
    ok, msg = game_run.run(script(tmp_path, 'echo "ps1: pc_ps1_fn: R4: no native function" >&2\nkill -ABRT $$\n'), 120, tmp_path / "log", [])
    assert not ok and "killed by SIGABRT; last message: ps1: pc_ps1_fn: R4" in msg           # an abort that is not a stop line
    ok, msg = game_run.run(script(tmp_path, "kill -SEGV $$\n"), 120, tmp_path / "log", [])
    assert not ok and "killed by SIGSEGV; no stop line" in msg
    ok, msg = game_run.run(script(tmp_path, "exit 3\n"), 120, tmp_path / "log", [])
    assert not ok and msg == "pc-game: FAIL (exit status 3)"
    ok, msg = game_run.run(script(tmp_path, "exec sleep 600\n"), 0.5, tmp_path / "log", [])
    assert not ok and "hang" in msg


def test_a_survey_line_followed_by_another_abort_is_not_a_stop(tmp_path):
    stub = 'pc_missing_func: earlier (0x80012938, 80 bytes asm)\n'
    for tail, why in (('ps1: pc_ps1_fn: R4: no native function\n', "not the stub's"),
                      ("Assertion `x' failed.\n", "not the stub's"),
                      ('pc_missing_func: later (0x80012A00, 8 bytes asm)\n  thread: 0x0\n', "2 stop lines")):
        ok, msg = game_run.run(script(tmp_path, f"cat >&2 <<'EOT'\n{stub}{tail}EOT\nkill -ABRT $$\n"), 120, tmp_path / "log", [])
        assert not ok and why in msg, (tail, msg)
    ok, msg = game_run.classify(-signal.SIGABRT, "pc_missing_func: earlier (...)\nps1: actual fatal error\n")
    assert not ok and "ps1: actual fatal error" in msg
    ok, msg = game_run.classify(-signal.SIGABRT, "pc_missing_func: f (0x80012938, 8 bytes asm)\n  thread: 0x0\n  from: g+0x4 (x)\n  from: 0x1234\n")
    assert ok and msg == "pc-game: stopped at pc_missing_func: f (0x80012938, 8 bytes asm)"
    ok, msg = game_run.classify(-signal.SIGABRT, "some game output\npc_missing_lib: __main (0x80067FF8, x)\n  thread: 0x0\n")
    assert ok


def test_game_run_forces_the_aborting_mode(tmp_path, monkeypatch):
    monkeypatch.setenv("MML_PC_MISSING", "log")
    ok, msg = game_run.run(script(tmp_path, 'echo "$MML_PC_MISSING"\nexit 0\n'), 120, tmp_path / "log", [])
    assert ok and (tmp_path / "log").read_text() == "abort\n"


def alive(pid):
    try:
        os.kill(pid, 0)
        state = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0]
    except (ProcessLookupError, FileNotFoundError):
        return False
    return state != "Z"


@pytest.mark.parametrize("error", [ProcessLookupError, FileNotFoundError])
def test_alive_handles_a_process_reaped_after_kill_zero(monkeypatch, error):
    monkeypatch.setattr(os, "kill", lambda pid, sig: None)

    def reaped(path):
        raise error("process reaped")

    monkeypatch.setattr(Path, "read_text", reaped)
    assert not alive(12345)


@pytest.mark.parametrize("state,expected", [("S", True), ("Z", False)])
def test_alive_distinguishes_running_and_zombie_processes(monkeypatch, state, expected):
    monkeypatch.setattr(os, "kill", lambda pid, sig: None)
    monkeypatch.setattr(Path, "read_text", lambda path: f"12345 (name with ) spaces) {state} 1")
    assert alive(12345) is expected


def wait_dead(pid, secs=60):
    end = time.monotonic() + secs
    while alive(pid) and time.monotonic() < end:
        time.sleep(0.05)
    return not alive(pid)


def test_a_timeout_kills_a_descendant_that_ignores_term_after_the_leader_exited(tmp_path, monkeypatch):
    # the leader dies of SIGTERM at once; its descendant ignores SIGTERM (armed before it says ready) and would live on 600 s,
    # far longer than wait_dead waits: a descendant that ends by itself in that time would hide a stop of the leader only
    ready = tmp_path / "ready"
    ready_clock.install(monkeypatch, game_run, ready_clock.published(ready, 2))
    ok, msg = game_run.run(script(tmp_path, READY_HOLDOUT), 0.5, tmp_path / "log", [str(ready)], grace=0.3)
    pid = int(ready.read_text().split()[1])
    try:
        assert not ok and "hang" in msg
        assert wait_dead(pid)
    finally:
        if alive(pid):
            os.kill(pid, signal.SIGKILL)


def test_a_descendant_left_behind_by_a_normal_exit_is_killed_too(tmp_path):
    pidfile = tmp_path / "pid"
    body = "(trap '' TERM; exec sleep 600) &\necho $! > \"$1\"\nexit 0\n"
    ok, msg = game_run.run(script(tmp_path, body), 120, tmp_path / "log", [str(pidfile)], grace=0.3)
    pid = int(pidfile.read_text())
    try:
        assert ok and msg == "pc-game: exited with status 0"
        assert wait_dead(pid)
    finally:
        if alive(pid):
            os.kill(pid, signal.SIGKILL)


# readiness handshake: the program (the leader of its own session, so its pid is the child's process-group id) records that pid in "$1.leader"
# by rename as its first act, so the test can kill the group even when readiness never comes; the descendant (TERM ignored, set before the
# file appears) writes "<leader pid> <descendant pid>" to "$1" by rename, so that file exists only once the runner's guard is installed
# (the guard comes before the program starts) and the descendant is armed
LEADER = 'echo $$ > "$1.leader.tmp"; mv "$1.leader.tmp" "$1.leader"\n'
READY_HOLDOUT = LEADER + """
(trap '' TERM; echo "$$ $(exec sh -c 'echo $PPID')" > "$1.tmp"; mv "$1.tmp" "$1"; exec sleep 600) &
wait
"""
# the same, but readiness is never published: the descendant only records its own pid in "$1.desc" (by rename, after its TERM trap is
# installed; `$$` inside the subshell would be the leader's pid, so the real one is read the way READY_HOLDOUT does)
NEVER_READY_HOLDOUT = LEADER + """
(trap '' TERM; echo "$(exec sh -c 'echo $PPID')" > "$1.desc.tmp"; mv "$1.desc.tmp" "$1.desc"; exec sleep 600) &
wait
"""


def wait_for_file(path, proc, secs=ready_clock.GUARD):
    end = time.monotonic() + secs
    while not path.exists() and proc.poll() is None and time.monotonic() < end:
        time.sleep(0.05)
    return path.exists()


def start_runner(prog, ready, rel_log):
    # the runner is a process of its own, in its own session: a signal to it never reaches pytest
    return subprocess.Popen([sys.executable, str(ROOT / "tools" / "pc" / "game_run.py"), "--program", str(prog), "--timeout", "600",
                             "--log", rel_log, "--", str(ready)],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, start_new_session=True)


def stop_runner(runner, ready, log):
    """Cleanup on every path: SIGTERM the runner (bounded, so its own cleanup runs), SIGKILL the child's group recorded in
    `<ready>.leader`, then SIGKILL and reap the runner."""
    if runner.poll() is None:
        runner.terminate()
        try:
            runner.wait(10)
        except subprocess.TimeoutExpired:
            pass
    leader = Path(f"{ready}.leader")
    if leader.exists():
        try:
            os.killpg(int(leader.read_text()), signal.SIGKILL)
        except ProcessLookupError:
            pass
    if runner.poll() is None:
        runner.kill()
    runner.communicate()
    log.unlink(missing_ok=True)


# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); both parameter cases write build/pc/test_game_run_interrupt.log, so the cases share
# one xdist_group and run on one worker, one after another, as they did serially.
@pytest.mark.xdist_group("closure_interrupt_log")
@pytest.mark.parametrize("sig", [signal.SIGTERM, signal.SIGINT])
def test_an_interrupted_runner_stops_the_whole_group_and_exits_128_plus_n(tmp_path, sig):
    ready = tmp_path / "ready"
    prog = script(tmp_path, READY_HOLDOUT)
    rel_log = "build/pc/test_game_run_interrupt.log"
    log = ROOT / rel_log
    log.parent.mkdir(parents=True, exist_ok=True)
    runner = start_runner(prog, ready, rel_log)
    try:
        assert wait_for_file(ready, runner), "the runner never got the program and its descendant going"
        pids = [int(x) for x in ready.read_text().split()]
        assert len(pids) == 2 and all(alive(pid) for pid in pids)
        os.kill(runner.pid, sig)
        out, err = runner.communicate(timeout=ready_clock.GUARD)
        assert runner.returncode == 128 + sig, (runner.returncode, out, err)
        assert f"interrupted by {signal.Signals(sig).name}" in err
        assert all(wait_dead(pid) for pid in pids)
    finally:
        stop_runner(runner, ready, log)


def test_the_cleanup_kills_the_child_group_when_readiness_never_comes(tmp_path):
    ready = tmp_path / "ready"
    desc = Path(f"{ready}.desc")
    leader = Path(f"{ready}.leader")
    prog = script(tmp_path, NEVER_READY_HOLDOUT)
    rel_log = "build/pc/test_game_run_noready.log"
    log = ROOT / rel_log
    log.parent.mkdir(parents=True, exist_ok=True)
    runner = start_runner(prog, ready, rel_log)
    pids = []
    try:
        # the child group exists and its descendant is armed, but readiness is never published: the wait fails
        assert wait_for_file(desc, runner) and wait_for_file(leader, runner)
        pids = [int(leader.read_text()), int(desc.read_text())]
        assert pids[0] != pids[1], "the descendant must be a process of its own"
        assert all(alive(pid) for pid in pids)
        assert not wait_for_file(ready, runner, secs=0.5)
    finally:
        stop_runner(runner, ready, log)
        try:
            assert pids and all(wait_dead(pid) for pid in pids), "the leader or its descendant survived the cleanup"
        finally:
            for pid in pids:
                if alive(pid):
                    os.kill(pid, signal.SIGKILL)


def test_run_restores_the_signal_handlers(tmp_path):
    before = {s: signal.getsignal(s) for s in game_run.smoke.TERMINATING}
    ok, _ = game_run.run(script(tmp_path, "exit 0\n"), 120, tmp_path / "log", [])
    assert ok and {s: signal.getsignal(s) for s in game_run.smoke.TERMINATING} == before


def test_main_turns_an_interruption_into_128_plus_n(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(game_run.Path, "is_file", lambda self: True)

    def interrupted(*a, **k):
        raise game_run.smoke.Terminated(signal.SIGTERM)
    monkeypatch.setattr(game_run, "run", interrupted)
    assert game_run.main(["--program", "build/pc/pc_game", "--log", "build/pc/test_game_run_main.log"]) == 143
    assert "interrupted by SIGTERM" in capsys.readouterr().err


def test_game_run_passes_arguments_and_keeps_the_output(tmp_path):
    ok, msg = game_run.run(script(tmp_path, 'echo "$1 $2"\nexit 0\n'), 120, tmp_path / "log", ["--frames", "10"])
    assert ok and (tmp_path / "log").read_text() == "--frames 10\n"


def test_game_run_refuses_a_log_outside_build_and_a_missing_program(capsys):
    assert game_run.main(["--program", "build/pc/no_such_program"]) == 2
    assert "not found" in capsys.readouterr().err
    prog = ROOT / "build" / "pc" / "pc_game"
    if prog.is_file():
        assert game_run.main(["--log", "/tmp/x.log"]) == 2
        assert "under build/" in capsys.readouterr().err


def test_game_run_passes_a_frame_bound_unless_told_otherwise():
    assert game_run.DEFAULT_FRAMES == 600
    assert game_run.frames_args(600, []) == ["--frames", "600"]
    assert game_run.frames_args(25, ["--cue", "x"]) == ["--frames", "25"]
    assert game_run.frames_args(0, []) == []                                   # --frames 0: no bound
    assert game_run.frames_args(600, ["--frames", "7"]) == []                  # the program's own argument wins


# --- a Psy-Q library function whose name the host libm exports with another signature (ccos) ----------------------------------

# the integer cosine of libgte; include/psyq/libgte.h maps the game's `ccos` to psyq_ccos under VERSION_PC. The caller is a game function.
CCOS_CALLER = """
int psyq_ccos(int);
int c_cos(int a) { return (psyq_ccos(a) << 7) >> 12; }
"""
CCOS_FUNCS = {"c_cos": (0x80010500, 40), "ccos": (0x8007A230, 0xC4)}


def ccos_inputs(**over):
    funcs = {**GAME, **LIBRARY, **CCOS_FUNCS}
    kw = dict(rt_defs={"hle_call", "pc_missing_func"}, funcs=funcs, addrs={**{n: a for n, (a, _) in funcs.items()}, "entry_marker": 0x80010000},
              tiers={**TIERS, "c_cos": "functional"}, hle={"hle_call"}, libc={"memcpy", "ccos"}, data_names={"D_80001000"}, entry="entry_marker")
    kw.update(over)
    return kw


def ccos_analyse(tmp, source, **over):
    objs = [compile_obj(tmp, "main_a", MAIN_A), compile_obj(tmp, "main_b", MAIN_B), compile_obj(tmp, "ccos_caller", source)]
    members = members_from(make_archive(tmp, objs, "ccos.a"), ["main", "main", "main"])
    kw = ccos_inputs(**over)
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), **kw)


def test_the_native_name_of_a_host_colliding_library_function_gets_a_missing_lib_stub(tmp_path):
    c = ccos_analyse(tmp_path, CCOS_CALLER)           # the host really exports `ccos` (libc has it), as libm does
    assert c.errors == []
    assert ("psyq_ccos", 0x8007A230, 0xC4) in c.stubs_lib and not any(n == "ccos" for n, _a, _s in c.stubs_lib)
    assert "psyq_ccos" in c.externals["lib-nohle"] and "psyq_ccos" not in c.externals.get("libc", [])      # not classed as a host function
    assert "ccos" in c.library["nohle"] and "ccos" not in c.library["libc"]                               # the library function has no HLE
    assert (0x8007A230, "ccos") in c.r4_lib                                                                # its PS1 identity is kept
    text = closure.render_stubs(c)
    assert 'unsigned long psyq_ccos(void) { return pc_missing_lib(' in text and '{"psyq_ccos", 0x8007A230u, 196u}' in text


def test_the_native_name_defined_by_the_runtime_is_the_hle(tmp_path):
    c = ccos_analyse(tmp_path, CCOS_CALLER, rt_defs={"hle_call", "pc_missing_func", "psyq_ccos"})
    assert c.errors == [] and not any(n == "psyq_ccos" for n, _a, _s in c.stubs_lib)
    assert "psyq_ccos" in c.externals["runtime"] and "ccos" in c.library["hle"]
    assert (0x8007A230, "psyq_ccos") in c.r4                                                             # the R4 entry is the native function


def test_a_direct_reference_to_the_colliding_name_is_an_error(tmp_path):
    c = ccos_analyse(tmp_path, CCOS_CALLER.replace("psyq_ccos", "ccos"))      # without the header's mapping: the host libm's would be linked
    assert any(e.startswith("ccos: referenced by") and "native name psyq_ccos" in e for e in c.errors), c.errors


def test_an_integer_ccos_call_reaches_the_missing_lib_handler_not_libm(tmp_path):
    """Linked with -lm, as the game is: the call must stop at pc_missing_lib (later the integer HLE), not run libm's complex cosine."""
    c = ccos_analyse(tmp_path, CCOS_CALLER)
    (tmp_path / "stubs.c").write_text(closure.render_stubs(c))
    (tmp_path / "driver.c").write_text(
        '#include <stdio.h>\nint c_cos(int);\nunsigned pc_kernel_current_thread(void) { return 0xFF000000u; }\nint main(void) { printf("returned %d\\n", c_cos(0x400)); return 0; }\n')
    rt = ROOT / "src" / "pc" / "runtime"
    exe = tmp_path / "prog"
    cmd = ["gcc", "-m64", "-O2", "-no-pie", "-fcommon", "-DVERSION_PC", "-I" + str(ROOT / "include"), "-I" + str(rt), "-o", str(exe),
           str(tmp_path / "driver.c"), str(tmp_path / "ccos_caller.c"), str(tmp_path / "stubs.c"), str(rt / "missing.c"), str(rt / "finalizer.c"), str(rt / "r4.c"),
           str(rt / "ps1ram.c"), "-T", str(rt / "arena.ld"), "-lm"]
    # the stubs of the other classes (asm_two ...) are not reached by this driver; they are defined by stubs.c as well
    r = subprocess.run(cmd, capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    r = run_prog(exe)
    assert r.returncode == -signal.SIGABRT and r.stderr.splitlines()[0].startswith("pc_missing_lib: psyq_ccos (0x8007A230"), r.stdout + r.stderr
    assert "returned" not in r.stdout


# the BIOS random generator: the host's libc exports `rand` too (another generator), so include/psyq/libc.h maps the game's `rand` to
# psyq_rand under VERSION_PC (docs/pc-port/bios-random-generator.md, "BIOS random generator")
RAND_CALLER = """
int psyq_rand(void);
int c_roll(void) { return psyq_rand() % 6; }
"""
RAND_FUNCS = {"c_roll": (0x80010500, 40), "rand": (0x8007FE50, 16)}


def rand_analyse(tmp, source, **over):
    funcs = {**GAME, **LIBRARY, **RAND_FUNCS}
    kw = dict(rt_defs={"hle_call", "pc_missing_func"}, funcs=funcs, addrs={**{n: a for n, (a, _) in funcs.items()}, "entry_marker": 0x80010000},
              tiers={**TIERS, "c_roll": "functional"}, hle={"hle_call"}, libc={"memcpy", "rand"}, data_names={"D_80001000"}, entry="entry_marker")
    kw.update(over)
    objs = [compile_obj(tmp, "main_a", MAIN_A), compile_obj(tmp, "main_b", MAIN_B), compile_obj(tmp, "rand_caller", source)]
    members = members_from(make_archive(tmp, objs, "rand.a"), ["main", "main", "main"])
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), **kw)


def test_catan_is_a_native_alias():
    assert closure.NATIVE_ALIASES["psyq_catan"] == "catan"      # libm exports a complex catan: the game calls psyq_catan (include/psyq/libgte.h)


def test_rand_is_a_native_alias_and_its_definition_is_the_hle(tmp_path):
    assert closure.NATIVE_ALIASES["psyq_rand"] == "rand"
    c = rand_analyse(tmp_path, RAND_CALLER, rt_defs={"hle_call", "pc_missing_func", "psyq_rand"})
    assert c.errors == [] and "psyq_rand" in c.externals["runtime"] and "rand" in c.library["hle"]
    assert (0x8007FE50, "psyq_rand") in c.r4 and "rand" not in c.library["libc"]                          # the R4 entry is the native function


def test_a_direct_rand_reference_is_an_error_because_the_host_generator_would_be_linked(tmp_path):
    c = rand_analyse(tmp_path, RAND_CALLER.replace("psyq_rand", "rand"))
    assert any(e.startswith("rand: referenced by") and "native name psyq_rand" in e for e in c.errors), c.errors


# the BIOS file calls on the memory card: open/read/write/close are host libc names, so include/psyq/libcard.h maps the game's calls to
# psyq_open ... under VERSION_PC and libcard.c defines those (docs/pc-card.md, "Memory card", "T3: operation model and HLE")
CARD_CALLER = """
int psyq_open(const char *, unsigned);
int psyq_read(int, void *, int);
int psyq_write(int, void *, int);
int psyq_close(int);
int c_save(void) { char b[8]; int fd = psyq_open("bu00:X", 2); psyq_write(fd, b, 8); psyq_read(fd, b, 8); return psyq_close(fd); }
"""
CARD_FUNCS = {"c_save": (0x80010600, 96), "open": (0x8007FD00, 16), "read": (0x8007FD10, 16), "write": (0x8007FD20, 16), "close": (0x8007FD30, 16)}
CARD_NAMES = ("open", "read", "write", "close")


def card_analyse(tmp, source, **over):
    funcs = {**GAME, **LIBRARY, **CARD_FUNCS}
    kw = dict(rt_defs={"hle_call", "pc_missing_func"}, funcs=funcs, addrs={**{n: a for n, (a, _) in funcs.items()}, "entry_marker": 0x80010000},
              tiers={**TIERS, "c_save": "functional"}, hle={"hle_call"}, libc={"memcpy", *CARD_NAMES}, data_names={"D_80001000"}, entry="entry_marker")
    kw.update(over)
    objs = [compile_obj(tmp, "main_a", MAIN_A), compile_obj(tmp, "main_b", MAIN_B), compile_obj(tmp, "card_caller", source)]
    members = members_from(make_archive(tmp, objs, "card.a"), ["main", "main", "main"])
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), **kw)


def test_the_four_file_calls_are_native_aliases_and_libcard_defines_them_as_the_hle(tmp_path):
    for n in CARD_NAMES:
        assert closure.NATIVE_ALIASES["psyq_" + n] == n
    c = card_analyse(tmp_path, CARD_CALLER, rt_defs={"hle_call", "pc_missing_func", *("psyq_" + n for n in CARD_NAMES)})
    assert c.errors == [], c.errors
    assert all("psyq_" + n in c.externals["runtime"] and n in c.library["hle"] and n not in c.library["libc"] for n in CARD_NAMES)
    assert all((CARD_FUNCS[n][0], "psyq_" + n) in c.r4 for n in CARD_NAMES)


def test_a_direct_open_read_write_close_reference_is_an_error_because_the_host_function_would_be_linked(tmp_path):
    for n in CARD_NAMES:
        c = card_analyse(tmp_path, CARD_CALLER.replace("psyq_" + n, n))
        assert any(e.startswith(n + ": referenced by") and f"native name psyq_{n}" in e for e in c.errors), (n, c.errors)


def test_the_built_closure_has_the_card_calls_as_hle_definitions_of_libcard():
    """On a built tree: open/read/write/close (and the other card calls) are HLE-defined, never host libc, and psyq_open ... are libpcrt's
    definitions from src/pc/psyq/libcard.c (skipped without `make pc`'s build/pc/closure/closure.json)."""
    path = ROOT / "build" / "pc" / "closure" / "closure.json"
    if not path.is_file():
        pytest.skip("no build/pc/closure/closure.json (make pc first)")
    data = json.loads(path.read_text())
    lib = data["library"]
    names = ("open", "read", "write", "close", "InitCARD", "StartCARD", "_bu_init", "_card_info", "_card_load", "_card_write", "_card_clear",
             "_new_card", "format", "firstfile", "nextfile")
    assert all(n in lib["hle"] and n not in lib["libc"] and n not in lib["nohle"] for n in names)
    assert not any(e["name"] in names for e in data["stubs_lib"])


def test_game_run_dump_options(tmp_path):
    # --dump N ... becomes the program's own --dump-frame N build/pc/frames/vblank<N>.png, each once, in order
    assert game_run.dump_args([300, 600, 300]) == ["--dump-frame", "300", "build/pc/frames/vblank300.png",
                                                  "--dump-frame", "600", "build/pc/frames/vblank600.png"]
    assert game_run.dump_args([]) == []
    with pytest.raises(game_run.SetupError):
        game_run.dump_args([0])
    # a run the program ended before a dump is its exit status 1 with the line the program prints
    out = "pc_game: dumped vblank 100 (320x240) to /x/a.png\npc_game: frames 50 reached\npc_game: --dump-frame 900: the run ended at vblank 120\n"
    ok, msg = game_run.classify(1, out)
    assert not ok and msg == "pc-game: FAIL (--dump-frame 900: the run ended at vblank 120)"
    ok, msg = game_run.classify(1, "something else\n")
    assert not ok and msg == "pc-game: FAIL (exit status 1)"
    # the summary names what was taken and what was not
    extra = ["--dump-frame", "100", "a.png", "--dump-frame", "900", "b.png", "--frames", "50"]
    assert game_run.dump_summary(out, extra) == "pc-game: dumps: written 100; not reached 900"
    assert game_run.dump_summary("pc_game: dumped vblank 100 (1x1) to x\n", extra[:3]) == "pc-game: dumps: written 100"
    assert game_run.dump_summary(out, ["--frames", "50"]) is None
    # the arguments reach the program, in main(): --dump and --dump-frame together
    ok, msg = game_run.run(script(tmp_path, 'echo "$@"\nexit 0\n'), 120, tmp_path / "log", extra)
    assert ok and (tmp_path / "log").read_text().split() == extra


def run_main_capturing(monkeypatch, tmp_path, argv):
    """game_run.main(argv) with the program run replaced: returns the extra arguments the program would have got. `game_run.ROOT` is a
    synthetic tree under `tmp_path`, so the log and `build/pc/frames/` are that test's own: nothing under the real `build/` is read,
    created or written. `game_run.exe_sha1` is replaced by a dummy (`disc_args` captured the real `ROOT` at import time), and reading the
    real `config/disc.us.yaml` fails the test."""
    root = tmp_path / "root"
    (root / "build/pc").mkdir(parents=True, exist_ok=True)
    (root / "build/pc/pc_game").write_text("")
    cue = tmp_path / "x.cue"
    cue.write_text("")
    got = {}

    def fake_run(program, timeout, log, extra, **k):
        got["extra"] = list(extra)
        Path(log).write_text("")
        return True, "pc-game: exited with status 0"
    real_disc = ROOT / "config/disc.us.yaml"
    real_read_text = Path.read_text

    def guarded_read_text(self, *a, **k):
        assert Path(self).resolve() != real_disc.resolve(), "the mocked test read the real config/disc.us.yaml"
        return real_read_text(self, *a, **k)
    monkeypatch.setattr(Path, "read_text", guarded_read_text)
    monkeypatch.setattr(game_run, "ROOT", root)
    monkeypatch.setattr(game_run, "exe_sha1", lambda *a, **k: "0" * 40)
    monkeypatch.setattr(game_run, "run", fake_run)
    assert game_run.main(["--cue", str(cue), "--log", "build/pc/test_game_run_frames.log", *argv]) == 0
    assert (root / "build/pc/test_game_run_frames.log").is_file()
    return got["extra"]


def test_resolve_frames_default_bound_unless_a_dump_is_asked_for():
    assert game_run.resolve_frames(None, False, []) == (600, [])
    assert game_run.resolve_frames(None, True, []) == (0, ["--exit-after-dumps"])
    assert game_run.resolve_frames(250, True, []) == (250, [])            # an own bound is kept
    assert game_run.resolve_frames(0, False, []) == (0, [])
    for own in ("--frames", "--exit-after-dumps", "--window", "--ramhash"):
        assert game_run.resolve_frames(None, True, [own, "x"]) == (600, [])   # the program's own option decides


def test_a_late_dump_lifts_the_frame_bound_and_ends_the_run_after_the_last_dump(monkeypatch, tmp_path):
    extra = run_main_capturing(monkeypatch, tmp_path, ["--dump", "8700", "300"])
    assert extra[:6] == ["--dump-frame", "8700", "build/pc/frames/vblank8700.png", "--dump-frame", "300", "build/pc/frames/vblank300.png"]
    assert "--exit-after-dumps" in extra and "600" not in extra and "--frames" not in extra     # --frames 0 adds nothing
    extra = run_main_capturing(monkeypatch, tmp_path, [])                    # no dump: the default bound
    assert extra[-2:] == ["--frames", "600"] and "--exit-after-dumps" not in extra
    extra = run_main_capturing(monkeypatch, tmp_path, ["--dump", "100", "--frames", "50"])   # explicit bound kept (the program reports a miss)
    assert extra[-2:] == ["--frames", "50"] and "--exit-after-dumps" not in extra
    extra = run_main_capturing(monkeypatch, tmp_path, ["--dump-frame", "7", "build/pc/frames/x.png"])
    assert "--exit-after-dumps" in extra and "600" not in extra
    extra = run_main_capturing(monkeypatch, tmp_path, ["--", "--dump-at", "pass:9", "build/pc/frames/m.png"])
    assert "--exit-after-dumps" in extra and "600" not in extra


PC_GAME_EXE = ROOT / "build" / "pc" / "pc_game"
needs_real_game = pytest.mark.skipif(not (PC_GAME_EXE.is_file() and (ROOT / game_run.DEFAULT_CUE).is_file()),
                                     reason="needs build/pc/pc_game and the disc image (make pc-game, make extract)")


@needs_real_game
def test_a_rerun_of_the_same_dump_replaces_its_own_earlier_png_but_not_a_linked_one(monkeypatch, capsys):
    """The real program, in a directory of its own: `build/pc/frames/` (a manual `--dump`'s results) is never touched. The directory is made
    here (an existing entry of that name is refused, never reused), `game_run.DUMP_DIR` points at it, the hard link and the log are in it,
    and only it is removed afterwards."""
    import shutil
    rel = f"build/pc/test_game_run_dump-{os.getpid()}"
    work = ROOT / rel
    work.parent.mkdir(parents=True, exist_ok=True)
    work.mkdir()                                                    # FileExistsError, a symlink included: refused
    try:
        monkeypatch.setattr(game_run, "DUMP_DIR", rel)
        out, link, log = work / "vblank7.png", work / "link.png", f"{rel}/run.log"
        assert game_run.main(["--dump", "7", "--log", log]) == 0
        first = out.stat().st_ino
        assert game_run.main(["--dump", "7", "--log", log]) == 0      # an existing plain file is replaced
        assert out.is_file() and out.stat().st_nlink == 1 and out.stat().st_ino != first
        capsys.readouterr()
        os.link(out, link)                                            # a hard-linked file is refused, untouched
        before = out.read_bytes()
        assert game_run.main(["--dump", "7", "--log", log]) == 2
        cap = capsys.readouterr()
        assert "single link" in cap.out and "dumps: written" not in cap.out
        assert out.read_bytes() == before and out.stat().st_nlink == 2
    finally:
        shutil.rmtree(work)


# --- the binutils reader (`--binutils`, `--libc mingw`, `--rename`; m7-wincfg1) ----------------------------------------------------

def binutils_members(ovl_built, tools=""):
    """run_ovl's members, read through binutils from the object files."""
    tmp, _arch, objs = ovl_built
    named = [("main_a", tmp / "obj" / "main_a"), ("main_b", tmp / "obj" / "main_b")] + [(oid, objs[oid]) for oid in ("st01", "st02", "shl_02")]
    segs = ["main", "main", "st01", "st02", "shl_02"]
    return [(n, s, o) for (n, _), s, o in zip(named, segs, closure.parse_objects_binutils(named, tools))]


def analyse_members(members):
    kw = inputs()
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), overlays=dict(OVL_FUNCS), ovl_data_names={"D_80100800"}, **kw)


def outputs(c):
    return closure.render_stubs(c), closure.render_r4(c), closure.render_r4_ovl(c), closure.render_json(c, {})


@pytest.mark.skipif(shutil.which("nm") is None or shutil.which("objdump") is None, reason="needs the host nm and objdump")
def test_the_binutils_reader_gives_the_elf_reader_s_closure(ovl_built):
    elf, bin_ = run_ovl(ovl_built), analyse_members(binutils_members(ovl_built))
    assert not elf.errors and not bin_.errors
    assert outputs(bin_) == outputs(elf)


@pytest.mark.skipif(shutil.which("ld") is None or shutil.which("objdump") is None, reason="needs the host ld and objdump")
def test_a_local_label_of_several_sources_reaches_every_section_it_names(tmp_path):
    """`ld -r` keeps each source's `.LC0` (an overlay object): the listing cannot tell them apart, so a reference reaches all of them; the
    ELF reader, which reads symbol indices, reaches its own only."""
    a = compile_obj(tmp_path, "a.o", "double fa(double x) { return x * 1.2345; }\n")
    b = compile_obj(tmp_path, "b.o", "float fb(float x) { return x * 2.5f; }\n")
    merged = tmp_path / "ab.o"
    subprocess.run(["ld", "-r", "--discard-none", "-o", str(merged), str(a), str(b)], check=True)
    (obj,) = closure.parse_objects_binutils([("ab.o", merged)], "")
    elf = closure.parse_object("ab.o", merged.read_bytes())
    reached = {t for t, _ in obj.relocs[obj.defs["fa"]] if t}
    own = {elf.sections[t] for t, _ in elf.relocs[elf.defs["fa"]] if t is not None}
    assert own and own <= reached


def test_rename_back_undoes_the_build_s_renames():
    o = closure.Obj("x.o", {"PsyQ_Enter": ".text$a", "keep": None}, {"PsyQ_Exit"}, {}, {".text$a": [(None, "PsyQ_Exit"), (".rdata", None)]})
    rt = {"PsyQ_Enter", "other"}
    closure.rename_back([("x.o", "main", o)], rt, ["Enter=PsyQ_Enter", "Exit=PsyQ_Exit"])
    assert set(o.defs) == {"Enter", "keep"} and o.undefs == {"Exit"} and rt == {"Enter", "other"}
    assert o.relocs[".text$a"] == [(None, "Exit"), (".rdata", None)]
    with pytest.raises(closure.SetupError, match="OLD=NEW"):
        closure.rename_back([], set(), ["nothing"])


MINGW = Path(os.environ.get("MML_MINGW", ROOT / "bin" / "mingw-w64")) / "usr" / "bin" / "x86_64-w64-mingw32-"


@pytest.mark.skipif(not Path(str(MINGW) + "gcc").is_file(), reason="needs MinGW-w64 (tools/pc/win/mingw_install.sh)")
def test_coff_objects_give_the_elf_closure(ovl_built, tmp_path):
    """The same sources compiled for Windows (COFF) and read through MinGW's binutils: the same stubs and tables as the host's ELF objects;
    MinGW's C library has the libc name."""
    _tmp, _arch, _objs = ovl_built
    named = []
    for name, src in (("main_a", MAIN_A), ("main_b", MAIN_B), ("st01", ST01), ("st02", ST02), ("shl_02", SHL02)):
        (tmp_path / f"{name}.c").write_text(src)
        out = tmp_path / f"{name}.obj"
        flags = [f for f in CFLAGS if f not in ("-fno-pie", "-fcommon")] + ["-fcommon", "-mcmodel=small"]
        subprocess.run([str(MINGW) + "gcc", *flags, str(tmp_path / f"{name}.c"), "-o", str(out)], check=True)
        named.append((name, out))
    segs = ["main", "main", "st01", "st02", "shl_02"]
    members = [(n, s, o) for (n, _), s, o in zip(named, segs, closure.parse_objects_binutils(named, str(MINGW)))]
    coff, elf = analyse_members(members), run_ovl(ovl_built)
    assert not coff.errors
    assert outputs(coff)[:3] == outputs(elf)[:3]
    assert "memcpy" in closure.mingw_libc_names(str(MINGW))
