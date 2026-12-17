"""tools/pc/ovl_link.py on Darwin/Mach-O: synthetic overlay objects compiled with Apple clang, merged with Apple ld -r and
renamed through the Mach-O symbol/string tables (no GNU objcopy), checked with llvm-nm and by actually linking a program."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import ovl_link  # noqa: E402

pytestmark = pytest.mark.skipif(sys.platform != "darwin" or shutil.which("clang") is None or shutil.which("ld") is None,
                                reason="needs macOS, Apple clang and Apple ld")

CFLAGS = ["-O1", "-fcommon", "-c"]

TEXT = """
extern void func_80100200(void);
extern void main_fn(void);
extern int D_80001000, D_80100C88;
int ovl_common;
static int local_var;
__attribute__((noinline)) static void local_helper(void) { local_var++; }
void func_80100010(void) { func_80100200(); main_fn(); local_helper(); }
int func_80100030(void) { func_80100010(); return D_80001000 + D_80100C88 + ovl_common; }
"""
MORE = "void func_80100100(void) {}\n"
OWN = {"func_80100010", "func_80100030", "func_80100100", "func_80100200"}


def tool(name):
    path = shutil.which(name)
    if path:
        return path
    r = subprocess.run(["xcrun", "-f", name], capture_output=True, text=True)
    if r.returncode == 0 and r.stdout.strip():
        return r.stdout.strip()
    pytest.skip(f"{name} not available")


def build(tmp, name, source):
    src = tmp / f"{name}.c"
    src.write_text(source)
    out = tmp / f"{name}.o"
    subprocess.run([tool("clang"), *CFLAGS, str(src), "-o", str(out)], check=True)
    return out


def nm(path):
    """{C-level name: class letter} from llvm-nm's System V listing (Mach-O adds one leading underscore)."""
    out = subprocess.run([tool("llvm-nm"), "-f", "sysv", str(path)], capture_output=True, text=True, check=True).stdout
    syms = {}
    for line in out.splitlines():
        f = line.split("|")
        if len(f) != 7:
            continue
        raw, letter = f[0].strip(), f[2].strip()
        if raw and len(letter) == 1:
            syms[raw[1:] if raw.startswith("_") else raw] = letter
    return syms


@pytest.fixture
def fake_elf(tmp_path, monkeypatch):
    elf = tmp_path / "st01.elf"
    elf.write_bytes(b"")
    monkeypatch.setattr(ovl_link, "own_functions", lambda p: set(OWN))
    return elf


def test_macho_merge_prefixes_definitions_and_own_function_references(tmp_path, fake_elf):
    objs = [build(tmp_path, "text", TEXT), build(tmp_path, "more", MORE)]
    out = tmp_path / "build" / "o" / "st01.o"
    assert ovl_link.link("st01", fake_elf, out, objs, root=tmp_path) == (4, 1)
    assert ovl_link.macho_symbols(out.read_bytes())[0] == {"st01__func_80100010", "st01__func_80100030", "st01__func_80100100",
                                                           "st01__ovl_common"}
    syms = nm(out)
    assert syms["st01__func_80100010"] == "T" and syms["st01__func_80100030"] == "T" and syms["st01__func_80100100"] == "T"
    assert syms["st01__ovl_common"] == "C"
    assert syms["st01__func_80100200"] == "U"
    for kept in ("main_fn", "D_80001000", "D_80100C88"):
        assert syms[kept] == "U"
    assert not [n for n in syms if n.startswith("func_") or n == "ovl_common"]
    assert syms["local_helper"] == "t" and syms["local_var"] == "b"


def test_macho_output_is_deterministic(tmp_path, fake_elf):
    obj = build(tmp_path, "text", TEXT)
    a, b = tmp_path / "build" / "a.o", tmp_path / "build" / "b.o"
    ovl_link.link("st01", fake_elf, a, [obj], root=tmp_path)
    ovl_link.link("st01", fake_elf, b, [obj], root=tmp_path)
    assert a.read_bytes() == b.read_bytes()


def test_macho_prefixed_objects_link_with_main_and_run(tmp_path, fake_elf):
    objs = [build(tmp_path, "text", TEXT), build(tmp_path, "more", MORE)]
    out = tmp_path / "build" / "st01.o"
    ovl_link.link("st01", fake_elf, out, objs, root=tmp_path)
    driver = tmp_path / "driver.c"
    driver.write_text("""
extern int st01__func_80100030(void);
void main_fn(void) {}
int D_80001000 = 1, D_80100C88 = 2;
void st01__func_80100200(void) {}
int main(void) { return st01__func_80100030() == 3 ? 0 : 1; }
""")
    dobj = tmp_path / "driver.o"
    subprocess.run([tool("clang"), *CFLAGS, str(driver), "-o", str(dobj)], check=True)
    exe = tmp_path / "prog"
    subprocess.run([tool("clang"), str(dobj), str(out), "-o", str(exe)], check=True)
    assert subprocess.run([str(exe)]).returncode == 0


def test_macho_refuses_bad_ids_prefixed_names_and_collisions(tmp_path, monkeypatch, capsys):
    assert ovl_link.prefix_map("shl_02", {"f"}, set(), set()) == {"f": "shl_02__f"}
    for bad in ("st1", "stage01", "ST01", ""):
        with pytest.raises(ovl_link.LinkError, match="not an overlay id"):
            ovl_link.prefix_map(bad, {"f"}, set(), set())
    with pytest.raises(ovl_link.LinkError, match="already carries the prefix"):
        ovl_link.prefix_map("st01", {"st01__f"}, set(), set())
    with pytest.raises(ovl_link.LinkError, match="already carries the prefix"):
        ovl_link.prefix_map("st01", {"f"}, {"st01__f"}, set())
    elf = tmp_path / "st01.elf"
    elf.write_bytes(b"")
    monkeypatch.setattr(ovl_link, "own_functions", lambda p: set())
    bad = build(tmp_path, "bad", "void st01__func(void) {}\n")
    out = tmp_path / "build" / "bad.o"
    assert ovl_link.main(["--id", "st01", "--elf", str(elf), "--out", str(out), "--root", str(tmp_path), str(bad)]) == 1
    assert "already carries the prefix" in capsys.readouterr().err
    assert not out.exists()
    good = build(tmp_path, "good", "void ok(void) {}\n")
    assert ovl_link.main(["--id", "stage1", "--elf", str(elf), "--out", str(out), "--root", str(tmp_path), str(good)]) == 1
    assert "not an overlay id" in capsys.readouterr().err
    assert not out.exists()


def test_macho_ovl_link_metadata_uses_snapshot_function_names(tmp_path):
    """Overlay prefixing on Darwin can read its own function names from a PS1 metadata snapshot: no overlay ELF file."""
    import json
    meta = tmp_path / "ps1_metadata.us.json"
    funcs = [("func_80100010", 0x80100010, 16), ("func_80100030", 0x80100030, 12),
             ("func_80100100", 0x80100100, 4), ("func_80100200", 0x80100200, 4)]
    meta.write_text(json.dumps({
        "schema": "mml-pc-ps1-metadata", "schema_version": 1, "ps1_version": "us",
        "main": {"symbols": [], "functions": [], "data_symbols": {}, "data_skipped": {}, "bss": None},
        "overlays": {"st01": {
            "window": 0x80100000, "size": 0x1000, "tag": 0x14,
            "symbols": [[n, a, s, "STB_GLOBAL", "STT_FUNC", "defined"] for n, a, s in funcs],
            "functions": [[n, a, s] for n, a, s in funcs],
            "data_symbols": {}, "data_skipped": {}, "r4_entries": [],
        }},
        "aliases": [], "units": [], "tiers": {},
    }))
    objs = [build(tmp_path, "text", TEXT), build(tmp_path, "more", MORE)]
    out = tmp_path / "build" / "meta" / "st01.o"
    assert ovl_link.main(["--id", "st01", "--metadata", str(meta), "--out", str(out), "--root", str(tmp_path),
                          *map(str, objs)]) == 0
    assert not (tmp_path / "st01.elf").exists()
    assert ovl_link.macho_symbols(out.read_bytes())[0] == {"st01__func_80100010", "st01__func_80100030", "st01__func_80100100",
                                                           "st01__ovl_common"}
    syms = nm(out)
    assert syms["st01__func_80100200"] == "U"                        # undefined own function prefixed from the snapshot
    for kept in ("main_fn", "D_80001000", "D_80100C88"):
        assert syms[kept] == "U"
    assert not [n for n in syms if n.startswith("func_") or n == "ovl_common"]
