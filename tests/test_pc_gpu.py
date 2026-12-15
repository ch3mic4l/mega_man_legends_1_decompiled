"""The PC libgpu layer (src/pc/gpu, src/pc/psyq, src/pc/gputest) without SDL3 and without a matching build: the test
program is compiled and linked straight from the sources with the host gcc, as tests/test_pc_runtime.py does, and run;
plus the PS1 side of include/psyq/libgpu.h, as preprocessed text (no PS1 compiler is needed to see the macro bodies)."""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
SOURCES = [PC / "runtime" / "ps1ram.c", PC / "runtime" / "finalizer.c", PC / "gpu" / "gpu_classic.c", PC / "gpu" / "gpu_front.c", PC / "gpu" / "flicker.c", PC / "gpu" / "gpu_soft.c",
           PC / "psyq" / "libgpu.c", PC / "gputest" / "gputest.c",
           PC / "runtime" / "cpu_time.c", ROOT / "tests" / "pc_clock_off.c"]
pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")
needs_gnu_ld = pytest.mark.skipif(sys.platform == "darwin" or sys.platform.startswith("win"),
                                  reason="links with GNU ld -T arena.ld (Linux host; make mac builds pc_gputest instead)")


def compile_and_link(tmp_path, extra=()):
    flags = ["-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing",
             "-fno-pie", "-fcommon", f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}", *extra]
    objs = []
    for i, src in enumerate(SOURCES):
        obj = tmp_path / f"{i}.o"
        subprocess.run(["gcc", *flags, "-c", str(src), "-o", str(obj)], check=True)
        objs.append(str(obj))
    exe = tmp_path / "gputest"
    subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), *objs, "-T", str(PC / "runtime" / "arena.ld"), *extra, "-lm"],
                   check=True)
    return exe


@needs_gnu_ld
def test_the_gpu_test_program_passes(tmp_path):
    r = subprocess.run([str(compile_and_link(tmp_path))], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    assert re.fullmatch(r"pc-gputest: PASS \(\d+ checks; arena \d+ bytes\)\n", r.stdout), r.stdout


@needs_gnu_ld
def test_the_gpu_test_program_also_passes_under_sanitizers(tmp_path):
    if subprocess.run(["gcc", "-fsanitize=address,undefined", "-x", "c", "-", "-o", str(tmp_path / "probe")],
                      input="int main(void){return 0;}", capture_output=True, text=True).returncode != 0:
        pytest.skip("no sanitizer runtime")
    exe = compile_and_link(tmp_path, ["-fsanitize=address,undefined", "-fno-sanitize=alignment"])
    # leaks are not what this tests, and LeakSanitizer cannot run under ptrace restrictions; a user's options stay
    asan = os.environ.get("ASAN_OPTIONS", "")
    env = {**os.environ, "ASAN_OPTIONS": f"{asan}:detect_leaks=0" if asan else "detect_leaks=0"}
    r = subprocess.run([str(exe)], capture_output=True, text=True, env=env)
    assert r.returncode == 0, r.stdout + r.stderr


def preprocessed_macros(*defs):
    """The libgpu.h macro bodies as the preprocessor keeps them (`gcc -E -dD`), {name: body}."""
    r = subprocess.run(["gcc", "-E", "-dD", "-P", *defs, f"-I{ROOT / 'include'}", "-x", "c", str(ROOT / "include/psyq/libgpu.h")],
                       capture_output=True, text=True, check=True)
    return {m[1].replace(" ", ""): m[2].strip() for m in re.finditer(r"^#define (\w+(?:\([^)]*\))?) ?(.*)$", r.stdout, re.M)}


def test_the_ps1_link_macros_are_the_classic_expansions():
    m = preprocessed_macros("-DVERSION_US")
    assert m["getaddr(p)"] == "((u32)(((P_TAG *)(p))->addr))"
    assert m["setaddr(p,_addr)"] == "(((P_TAG *)(p))->addr = (u32)(_addr))"
    assert m["addPrim(ot,p)"] == "(setaddr(p, getaddr(ot)), setaddr(ot, p))"          # LOGO's, parenthesized
    assert m["addPrims(ot,p0,p1)"] == "(setaddr(p1, getaddr(ot)), setaddr(ot, p0))"
    assert m["catPrim(p0,p1)"] == "setaddr(p0, p1)"
    assert m["nextPrim(p)"] == "((void *)(getaddr(p) | PS1_KSEG0_BASE))"
    assert m["termPrim(p)"] == "setaddr(p, PSX_OT_END)" and m["PSX_OT_END"] == "0xFFFFFF"
    assert m["PS1_KSEG0_BASE"] == "0x80000000"
    assert "g_arena" not in " ".join(m.values()) and "PS1_ARENA_OFF" not in " ".join(m.values())


def test_the_pc_link_macros_are_arena_offsets():
    m = preprocessed_macros("-DVERSION_PC")
    assert m["nextPrim(p)"] == "((void *)(g_arena + getaddr(p)))"
    assert m["addPrim(ot,p)"] == "(setaddr(p, getaddr(ot)), setaddr(ot, PS1_ARENA_OFF(p)))"
    assert m["catPrim(p0,p1)"] == "setaddr(p0, PS1_ARENA_OFF(p1))"
    assert "KSEG0" not in m["nextPrim(p)"]


def test_the_header_is_the_only_place_for_the_ot_masks():
    text = (ROOT / "include/psyq/libgpu.h").read_text()
    assert "0x80000000" not in re.sub(r"/\*.*?\*/", "", text, flags=re.S)       # the KSEG0 OR is memmap.h's constant
