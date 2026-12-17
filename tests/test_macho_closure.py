"""tools/pc/closure.py on Darwin/Mach-O: synthetic objects compiled with Apple clang and archived with BSD/macOS ar, a Mach-O
symbol/relocation reader (atom-split sections), Darwin host libc names from the SDK TAPI stubs, and --metadata without PS1 ELFs."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import closure  # noqa: E402

pytestmark = pytest.mark.skipif(sys.platform != "darwin" or shutil.which("clang") is None or shutil.which("ar") is None,
                                reason="needs macOS, Apple clang and ar")

CFLAGS = ["-O1", "-fno-builtin", "-fno-stack-protector", "-fcommon", "-ffunction-sections", "-fdata-sections", "-c"]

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
ST01 = """
extern void st01__func_80100020(void);
extern int c_one(void);
extern int D_80001000, D_80100800;
int st01__func_80100010(void) { st01__func_80100020(); return c_one() + D_80001000 + D_80100800; }
void st01__func_80100030(void) { st01__func_80100010(); }
"""
ST02 = "void st02__func_80100010(void) {}\nvoid st02__func_80100040(void);\n"
SHL02 = "int shl_02__unused;\n"

GAME = {"c_one": (0x80010000, 100), "asm_two": (0x80010100, 40), "c_three": (0x80010200, 20), "c_four": (0x80010300, 12),
        "asm_five": (0x80010400, 300)}
LIBRARY = {"lib_x": (0x80068000, 60), "lib_y": (0x80068100, 8), "hle_call": (0x80068200, 16), "memcpy": (0x80068300, 30),
           "lib_z": (0x80068400, 4)}
TIERS = {"c_one": "matching", "asm_two": "asm", "c_three": "functional", "c_four": "matching", "asm_five": "asm"}
OVL_FUNCS = {
    "st01": closure.OvlIn(0x80100000, 0x14, {"func_80100010": (0x80100010, 16), "func_80100020": (0x80100020, 8),
                                              "func_80100030": (0x80100030, 12)},
                          {"func_80100010": "matching", "func_80100020": "asm", "func_80100030": "functional"}),
    "st02": closure.OvlIn(0x80100000, 0x15, {"func_80100010": (0x80100010, 4), "func_80100040": (0x80100040, 60)},
                          {"func_80100010": "matching", "func_80100040": "asm"}),
    "shl_02": closure.OvlIn(0x800D8800, 0x100, {"func_800D8800": (0x800D8800, 36)}, {"func_800D8800": "asm"}),
}


def compile_obj(tmp, name, source):
    tmp.mkdir(parents=True, exist_ok=True)
    src = tmp / f"{name}.c"
    src.write_text(source)
    out = tmp / "obj" / f"{name}.o"
    out.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["clang", *CFLAGS, str(src), "-o", str(out)], check=True)
    return out


def make_archive(tmp, objs, name="libgame.a"):
    arch = tmp / name
    arch.unlink(missing_ok=True)
    subprocess.run(["ar", "rcs", str(arch), *map(str, objs)], check=True)
    return arch


@pytest.fixture(scope="module")
def built(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("macho_closure")
    objs = {name: compile_obj(tmp, name, src) for name, src in
            (("main_a", MAIN_A), ("main_b", MAIN_B), ("st01", ST01), ("st02", ST02), ("shl_02", SHL02))}
    return tmp, make_archive(tmp, [objs["main_a"], objs["main_b"]], "main.a"), objs


def inputs(**over):
    funcs = {**GAME, **LIBRARY}
    kw = dict(rt_defs={"hle_call", "pc_missing_func"}, funcs=funcs, addrs={**{n: a for n, (a, _) in funcs.items()}, "entry_marker": 0x80010000},
              tiers=TIERS, hle={"hle_call"}, libc={"memcpy"}, data_names={"D_80001000"}, entry="entry_marker")
    kw.update(over)
    return kw


def run_analyse(arch, segs, **over):
    raw = closure.read_archive(arch.read_bytes())
    assert len(raw) == len(segs)
    members = [(n, s, closure.parse_object(n, d)) for (n, d), s in zip(raw, segs)]
    kw = inputs(**over)
    return closure.analyse(members, kw.pop("rt_defs"), kw.pop("funcs"), kw.pop("addrs"), kw.pop("tiers"), kw.pop("hle"), kw.pop("libc"),
                           kw.pop("data_names"), **kw)


def test_bsd_archive_keeps_repeated_and_long_member_names(built, tmp_path):
    _tmp, arch, _objs = built
    assert [n for n, _ in closure.read_archive(arch.read_bytes())] == ["main_a.o", "main_b.o"]
    long_obj = compile_obj(tmp_path, "a_member_with_a_very_long_name_indeed", "int x;")
    arch2 = make_archive(tmp_path, [long_obj, built[2]["st01"]], "long.a")
    assert [n for n, _ in closure.read_archive(arch2.read_bytes())] == ["a_member_with_a_very_long_name_indeed.o", "st01.o"]
    with pytest.raises(closure.SetupError):
        closure.read_archive(b"not an archive")


def test_macho_object_parse_gives_defs_undefs_and_relocations(built):
    _tmp, arch, _objs = built
    raw = closure.read_archive(arch.read_bytes())
    objs = dict(zip(["a", "b"], [closure.parse_object(n, d) for n, d in raw]))
    assert set(objs["a"].defs) >= {"c_one", "dead_helper"} and "live_helper" not in objs["a"].defs
    assert {"asm_two", "lib_x", "memcpy", "nowhere", "D_80001000", "lib_y"} <= objs["a"].undefs
    assert "c_one" in objs["b"].undefs and set(objs["b"].defs) == {"c_three", "c_four"}
    assert any(sym == "c_one" for relocs in objs["b"].relocs.values() for _t, sym in relocs)
    with pytest.raises(closure.SetupError):
        closure.parse_object("bad.o", b"not an object at all")


def test_macho_main_closure_classifies_and_ignores_dead_functions(built):
    _tmp, arch, _objs = built
    c = run_analyse(arch, ["main", "main"])
    assert c.errors == []
    assert [g.name for g in c.stubs_asm] == ["asm_two", "asm_five"]
    assert c.referenced == {"asm_two"}
    assert [(n, a, s) for n, a, s in c.stubs_lib] == [("lib_x", 0x80068000, 60), ("lib_y", 0x80068100, 8)]
    assert c.externals["runtime"] == ["hle_call"] and c.externals["libc"] == ["memcpy"] and c.externals["data"] == ["D_80001000"]
    assert c.externals["lib-nohle"] == ["lib_x", "lib_y"]
    assert "nowhere" not in sum(map(list, c.externals.values()), [])      # atomic split keeps dead_helper unreachable
    assert c.kind == {"c_one": "c", "asm_two": "stub", "c_three": "c", "c_four": "c", "asm_five": "stub"}
    assert c.entry == {"symbol": "entry_marker", "function": "c_one", "addr": 0x80010000, "kind": "c", "tier": "matching"}
    assert c.library["hle"] == ["hle_call"] and c.library["libc"] == ["memcpy"] and c.library["nohle"] == ["lib_x", "lib_y", "lib_z"]
    assert c.walk["roots"] == 3 and c.walk["members"] == 2 and c.walk["main_members"] == 2


def test_macho_overlay_closure_matches_the_prefixed_objects(built):
    tmp, _main_arch, objs = built
    arch = make_archive(tmp, [objs[n] for n in ("main_a", "main_b", "st01", "st02", "shl_02")], "all.a")
    c = run_analyse(arch, ["main", "main", "st01", "st02", "shl_02"], overlays=dict(OVL_FUNCS), ovl_data_names={"D_80100800"})
    assert c.errors == []
    assert c.ovl["st01"].referenced == {"st01__func_80100020"}
    assert c.externals["data"] == ["D_80001000", "D_80100800"]
    assert c.kind["asm_two"] == "stub" and c.ovl["st01"].kind["func_80100030"] == "c"
    assert [(oid, g.name) for oid, g in c.stubs_ovl] == [("shl_02", "func_800D8800"), ("st01", "func_80100020"),
                                                         ("st02", "func_80100040")]
    stubs = closure.render_stubs(c)
    assert "st01__func_80100020" in stubs and "st01:func_80100020" in stubs
    assert "0x80100030u, st01__func_80100030" in closure.render_r4_ovl(c)
    assert c.walk["overlay_roots"] == 3 and c.walk["overlays"] == 3


def test_darwin_host_libc_names_come_from_the_sdk_tapi_stubs():
    names = closure.host_libc_names()
    assert {"memcpy", "__stack_chk_fail", "printf", "sin", "malloc", "ccos", "catan", "open", "rand"} <= names
    assert "memcpy" not in {n for n in names if n.startswith("_memcpy")}
    assert closure.parse_tbd_exports("exports:\n  - symbols: [ _foo, '_bar$INODE64', ___baz ]\n    weak-symbols: [ _weak ]\n"
                                     "reexports:\n  - symbols: [ _mcount ]\n") == {"foo", "__baz", "weak", "mcount"}


def metadata_doc():
    all_funcs = {**GAME, **LIBRARY}
    symbols = [[n, a, s, "STB_GLOBAL", "STT_FUNC", "defined"] for n, (a, s) in sorted(all_funcs.items())]
    symbols += [["entry_marker", GAME["c_one"][0], 0, "STB_GLOBAL", "STT_NOTYPE", "defined"],
                ["D_80001000", 0x80001000, 4, "STB_GLOBAL", "STT_OBJECT", "defined"]]
    overlays = {}
    for oid, o in OVL_FUNCS.items():
        syms = [[n, a, s, "STB_GLOBAL", "STT_FUNC", "defined"] for n, (a, s) in sorted(o.funcs.items())]
        data = {}
        if oid == "st01":
            syms.append(["D_80100800", 0x80100800, 4, "STB_GLOBAL", "STT_OBJECT", "defined"])
            data["D_80100800"] = 0x80100800
        overlays[oid] = {
            "window": o.window, "size": 0x1000, "tag": o.tag, "symbols": syms,
            "functions": [[n, a, s] for n, (a, s) in sorted(o.funcs.items())],
            "data_symbols": data, "data_skipped": {}, "r4_entries": [],
        }
    units = [
        {"name": "main/main_a", "category": "main", "source": "src/main/main_a.c"},
        {"name": "main/main_b", "category": "main", "source": "src/main/main_b.c"},
        {"name": "st01/text", "category": "ovl-stage", "source": "src/ovl/st01/text.c"},
        {"name": "st02/text", "category": "ovl-stage", "source": "src/ovl/st02/text.c"},
        {"name": "shl_02/text", "category": "ovl-stage", "source": "src/ovl/shl_02/text.c"},
    ]
    tiers = {"main": dict(TIERS), **{oid: dict(o.tiers) for oid, o in OVL_FUNCS.items()}}
    return {"schema": "mml-pc-ps1-metadata", "schema_version": 1, "ps1_version": "us",
            "main": {"symbols": symbols, "functions": [[n, a, s] for n, (a, s) in sorted(all_funcs.items())],
                     "data_symbols": {"D_80001000": 0x80001000}, "data_skipped": {}, "bss": None},
            "overlays": overlays, "aliases": [], "units": units, "tiers": tiers}


def test_closure_metadata_end_to_end_with_macho_archives(tmp_path, monkeypatch, capsys):
    root = tmp_path / "pcroot"
    (root / "config").mkdir(parents=True)
    (root / "config/ps1_metadata.us.json").write_text(json.dumps(metadata_doc()))
    for rel in ("src/main/main_a.c", "src/main/main_b.c", "src/ovl/st01/text.c", "src/ovl/st02/text.c", "src/ovl/shl_02/text.c"):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_text("int x;\n")
    stage = tmp_path / "stage"
    (root / "build/pc").mkdir(parents=True)
    main_objs = [compile_obj(stage, n, src) for n, src in (("main_a", MAIN_A), ("main_b", MAIN_B))]
    make_archive(root / "build" / "pc", main_objs, "libgame.a")
    rt = compile_obj(stage, "rt", "void hle_call(void) {}\n")
    make_archive(root / "build" / "pc", [rt], "libpcrt.a")
    (root / "build/pc/ovl").mkdir(parents=True)
    for oid, src in (("st01", ST01), ("st02", ST02), ("shl_02", SHL02)):
        shutil.copy(compile_obj(stage, oid, src), root / f"build/pc/ovl/{oid}.o")
    assert not (root / "build/us").exists() and not (root / "objdiff.json").exists()
    monkeypatch.setattr(closure, "ROOT", root)
    monkeypatch.setattr(closure.redux_fncov, "hle_names", lambda *a: set())
    assert closure.main(["--metadata", "config/ps1_metadata.us.json", "--entry", "entry_marker"]) == 0, capsys.readouterr().err
    out = capsys.readouterr().out
    assert "5 game functions (3 C, 2 stubs), 2 library stubs, R4 table 6 entries" in out
    assert "3 overlays: 6 functions (3 C, 3 stubs)" in out
    cdir = root / "build/pc/closure"
    doc = json.loads((cdir / "closure.json").read_text())
    assert doc["functions"]["c_one"] == [0x80010000, 100, "matching", "c"]
    assert doc["overlays"]["st01"]["tag"] == 0x14 and doc["overlays"]["shl_02"]["window"] == 0x800D8800
    assert doc["externals"]["libc"] == ["memcpy"] and doc["externals"]["runtime"] == ["hle_call"]
    assert "st01__func_80100020" in (cdir / "stubs.c").read_text()
    assert "0x80100030u, st01__func_80100030" in (cdir / "r4_ovl.c").read_text()
