"""The Mach-O arena and generated data symbols (issue #3) on this host, Apple clang/Mach-O only: real small clang
programs linked against tools/pc/arena_macho.S, src/pc/runtime/ps1ram.c and gen_syms.py --format macho. Synthetic
fixtures only (no game data, docs/legal.md)."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gen_syms  # noqa: E402
import macho_arena  # noqa: E402

pytestmark = pytest.mark.skipif(sys.platform != "darwin", reason="Mach-O arena/symbol tests on macOS (Apple clang/ld)")
CLANG = shutil.which("clang")
RUNTIME = ROOT / "src" / "pc" / "runtime"
ARENA_ASM = ROOT / "tools" / "pc" / "arena_macho.S"
CFLAGS = ["-std=gnu17", "-O2", "-g", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-fno-strict-aliasing",
          "-fwrapv", "-fcommon", "-fdata-sections", "-ffunction-sections", "-Iinclude", "-I" + str(RUNTIME)]


def run(cmd, **kw):
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, **kw)
    assert r.returncode == 0, f"{' '.join(cmd)}\n{r.stdout}\n{r.stderr}"
    return r


def compile_c(src, obj, *extra):
    run([CLANG, *CFLAGS, *extra, "-c", str(src), "-o", str(obj)])
    return obj


def compile_asm(src, obj):
    run([CLANG, "-c", str(src), "-o", str(obj)])
    return obj


def asm_elf(tmp_path, name, text):
    """A synthetic ELF symbol table object (Apple clang cross-assembles ELF for gen_syms' ELF reader)."""
    src = tmp_path / (name + ".s")
    src.write_text(text)
    obj = tmp_path / name
    run([CLANG, "-target", "x86_64-unknown-linux-gnu", "-c", str(src), "-o", str(obj)])
    return obj


def abs_sym(name, value, kind="object"):
    typ = {"object": "@object", "func": "@function"}.get(kind)
    lines = [f".globl {name}"]
    if typ:
        lines.append(f".type {name}, {typ}")
    lines.append(f"{name} = 0x{value:X}")
    return "\n".join(lines) + "\n"


ARENA_DRIVER = r"""
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>

PRIM_BUF(prim_a, 256);
PRIM_BUF(prim_b, 12);

int main(void) {
    printf("%d %lx %lx %lx %d %d\n", (uint8_t *)g_arena == ps1ram, (unsigned long)(g_arena_end - g_arena),
           (unsigned long)(prim_a - g_arena), (unsigned long)(prim_b - g_arena),
           (int)((unsigned long)ps1ram % 4096), (int)((unsigned long)prim_a % 4));
    return 0;
}
"""

NO_PRIM_DRIVER = r"""
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>

int main(void) {
    printf("%d %lx\n", (uint8_t *)g_arena == ps1ram, (unsigned long)(g_arena_end - g_arena));
    return 0;
}
"""


def link_arena(tmp_path, driver_text, extra_objs=(), name="prog", provider=None):
    src = tmp_path / "driver.c"
    src.write_text(driver_text)
    dobj = compile_c(src, tmp_path / "driver.o")
    ps = compile_c(RUNTIME / "ps1ram.c", tmp_path / "ps1ram.o", "-Wall", "-Wextra", "-Werror")
    fin = compile_c(RUNTIME / "finalizer.c", tmp_path / "finalizer.o", "-Wall", "-Wextra", "-Werror")
    prov = provider if provider is not None else compile_asm(ARENA_ASM, tmp_path / "arena_macho.o")
    exe = tmp_path / name
    run([CLANG, "-o", str(exe), str(prov), str(dobj), *[str(o) for o in extra_objs], str(ps), str(fin)])
    return exe


def test_the_macho_arena_is_guard_then_ps1ram_then_primbufs(tmp_path):
    exe = link_arena(tmp_path, ARENA_DRIVER)
    r = run([str(exe)])
    same, size, a, b, align_ram, align_prim = r.stdout.split()
    assert same == "1" and align_ram == "0" and align_prim == "0"
    assert int(size, 16) == 0x200000 + 256 + 12
    a, b = int(a, 16), int(b, 16)
    assert min(a, b) == 0x200000 and abs(a - b) in (12, 256)
    assert exe.stat().st_size < 100_000                  # .zerofill sections: no 2 MiB on disk
    assert macho_arena.check_file(exe) == []
    sections, symbols = macho_arena._read_macho(exe)
    arena = sections["__ARENA"]
    guard_addr, guard_size = arena["__ps1guard"]
    ram_addr, ram_size = arena["__ps1ram"]
    prim_addr, prim_size = arena["__psxprim"]
    assert guard_size == 0x1000 and ram_size == 0x200000
    assert ram_addr == guard_addr + guard_size
    assert prim_addr == ram_addr + ram_size and prim_size == 256 + 12
    assert symbols["_ps1ram"] == ram_addr and symbols["_g_arena"] == ram_addr
    scratch_addr, scratch_size = sections["__DATA"]["__ps1scratch"]
    assert scratch_size == 0x2000
    assert scratch_addr + scratch_size <= guard_addr       # .bss/scratchpad before the guard, never at ps1ram


def test_a_program_without_any_prim_buf_still_gets_the_arena(tmp_path):
    exe = link_arena(tmp_path, NO_PRIM_DRIVER, name="noprim")
    r = run([str(exe)])
    assert r.stdout.split() == ["1", "200000"]
    assert macho_arena.check_file(exe) == []
    sections, _ = macho_arena._read_macho(exe)
    assert sections["__ARENA"]["__psxprim"][1] == 0


def test_the_provider_must_be_linked_first_and_the_checker_catches_a_violation(tmp_path):
    prim = tmp_path / "prim.c"
    prim.write_text('#include "ps1ptr.h"\nPRIM_BUF(early_prim, 64);\n')
    pobj = compile_c(prim, tmp_path / "prim.o")
    src = tmp_path / "drv.c"
    src.write_text(NO_PRIM_DRIVER)
    dobj = compile_c(src, tmp_path / "drv.o")
    ps = compile_c(RUNTIME / "ps1ram.c", tmp_path / "ps1ram.o")
    fin = compile_c(RUNTIME / "finalizer.c", tmp_path / "finalizer.o")
    prov = compile_asm(ARENA_ASM, tmp_path / "arena_macho.o")
    exe = tmp_path / "bad_order"
    run([CLANG, "-o", str(exe), str(pobj), str(prov), str(dobj), str(ps), str(fin)])
    probs = macho_arena.check_file(exe)
    assert any("__psxprim" in p for p in probs)
    assert macho_arena.main([str(exe)]) == 1


def test_macho_arena_check_refuses_more_than_16_mib(tmp_path):
    huge = tmp_path / "huge.c"
    huge.write_text('#include "ps1ptr.h"\nPRIM_BUF(prim_huge, 0x1000000);\n')
    hobj = compile_c(huge, tmp_path / "huge.o")
    exe = link_arena(tmp_path, NO_PRIM_DRIVER, extra_objs=[hobj], name="huge")
    probs = macho_arena.check_file(exe)
    assert any("larger than 16 MiB" in p for p in probs)


SYMS_DRIVER = r"""
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
extern unsigned char D_800C3560[], Game_stage[], D_1F800048[], D_800C4C48[];
extern unsigned char Scene_like[], Scene_work[], St01_pool_20_handler_rows[];
extern unsigned char pc_main_bss_start[], pc_main_bss_end[], prim_t[];
static uintptr_t a(const void *p) { return (uintptr_t)p; }
int main(void) {
    int ok = a(D_800C3560) == a(ps1ram + 0xC3560)
          && a(Game_stage) == a(ps1ram + 0xC1B60)
          && a(D_1F800048) == a(g_scratch + 0x48)
          && a(Scene_like) == a(D_800C3560)
          && a(Scene_work) == a(D_800C4C48)
          && a(St01_pool_20_handler_rows) == a(ps1ram + 0x120000)
          && a(pc_main_bss_start) == a(ps1ram + 0x98158)
          && a(pc_main_bss_end) == a(ps1ram + 0xC5688)
          && a(g_arena) == a(ps1ram)
          && a(prim_t) == a(ps1ram + 0x200000)
          && (uintptr_t)(g_arena_end - g_arena) == 0x200000 + 256;
    printf("%d %lx\n", ok, (unsigned long)(g_arena_end - g_arena));
    return !ok;
}
"""


def test_generated_macho_symbols_place_main_scratchpad_overlay_aliases_and_bss(tmp_path):
    main_elf = asm_elf(tmp_path, "main_elf.o", "".join([
        abs_sym("D_800C3560", 0x800C3560), abs_sym("Game_stage", 0x800C1B60),
        abs_sym("D_1F800048", 0x1F800048), abs_sym("D_800C4C48", 0x800C4C48),
        abs_sym("D_80098158", 0x80098158), abs_sym("D_800C5688", 0x800C5688),
        abs_sym("func_80013418", 0x80013418, "func"), abs_sym("jtbl_80011C90", 0x80011C90),
    ]))
    ovl_elf = asm_elf(tmp_path, "st01_elf.o", abs_sym("St01_pool_20_handler_rows", 0x80120000))
    aliases = tmp_path / "aliases.txt"
    aliases.write_text("Scene_like = D_800C3560;\nScene_work = D_800C4C48;\n")
    cdefs = tmp_path / "cdefs.c"
    cdefs.write_text('#include "ps1ptr.h"\nPRIM_BUF(prim_t, 256);\nunsigned char D_800C4C48[16];\n')
    cdefs_o = compile_c(cdefs, tmp_path / "cdefs.o")
    syms_s = tmp_path / "syms.s"
    assert gen_syms.main(["--elf", str(main_elf), "--overlay-elf", str(ovl_elf), "--aliases", str(aliases),
                          "--format", "macho", "--nm", "nm", "--out", str(syms_s), str(cdefs_o)]) == 0
    text = syms_s.read_text()
    for want in ("_D_800C3560 = _ps1ram + 0xC3560", "_D_1F800048 = _g_scratch + 0x48",
                 "_Scene_like = _ps1ram + 0xC3560", "_Scene_work = _D_800C4C48",
                 "_St01_pool_20_handler_rows = _ps1ram + 0x120000",
                 "_pc_main_bss_start = _ps1ram + 0x98158", "_pc_main_bss_end = _ps1ram + 0xC5688"):
        assert want in text.splitlines(), want
    assert "_D_800C4C48 =" not in text                 # the C definition wins: dropped from the generated symbols
    syms_o = compile_asm(syms_s, tmp_path / "syms.o")
    src = tmp_path / "syms_driver.c"
    src.write_text(SYMS_DRIVER)
    dobj = compile_c(src, tmp_path / "syms_driver.o")
    ps = compile_c(RUNTIME / "ps1ram.c", tmp_path / "syms_ps1ram.o")
    fin = compile_c(RUNTIME / "finalizer.c", tmp_path / "syms_finalizer.o")
    exe = tmp_path / "syms_prog"
    run([CLANG, "-Wl,-dead_strip", "-o", str(exe), str(syms_o), str(dobj), str(cdefs_o), str(ps), str(fin)])
    r = run([str(exe)])
    assert r.stdout.split() == ["1", "200100"]
    assert macho_arena.check_file(exe) == []
    assert exe.stat().st_size < 100_000


def test_universal_arena_layout_is_checked_in_both_slices(tmp_path):
    """A lipo'd universal executable carries the Mach-O arena layout in both arm64 and x86_64 slices; the checker
    validates every slice and still passes a valid universal image."""
    text = NO_PRIM_DRIVER
    src = tmp_path / "driver.c"
    src.write_text(text)
    thin = {}
    for arch in ("arm64", "x86_64"):
        objs = []
        for name, rel, extra in (("arena", ARENA_ASM, []), ("driver", src, []),
                                  ("ps1ram", RUNTIME / "ps1ram.c", []),
                                  ("finalizer", RUNTIME / "finalizer.c", [])):
            obj = tmp_path / f"{name}_{arch}.o"
            cmd = [CLANG, "-arch", arch, "-c", *CFLAGS, *extra, str(rel), "-o", str(obj)]
            r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
            if r.returncode != 0:
                pytest.skip(f"clang cannot compile an {arch} Mach-O object: {r.stderr.strip()}")
            objs.append(obj)
        exe = tmp_path / f"prog_{arch}"
        r = subprocess.run([CLANG, "-arch", arch, "-o", str(exe), *[str(o) for o in objs]],
                           cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0:
            pytest.skip(f"clang cannot link an {arch} Mach-O executable: {r.stderr.strip()}")
        assert macho_arena.check_file(exe) == []
        thin[arch] = exe
    universal = tmp_path / "prog_universal"
    r = subprocess.run(["lipo", "-create", str(thin["arm64"]), str(thin["x86_64"]), "-output", str(universal)],
                       cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        pytest.skip("lipo cannot create a universal fixture")
    assert macho_arena.check_file(universal) == []
    assert macho_arena.main([str(universal)]) == 0
