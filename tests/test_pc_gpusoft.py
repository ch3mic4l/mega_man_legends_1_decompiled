"""The software GPU (src/pc/gpu/gpu_soft.c) and its test program (src/pc/gpusoft) without SDL3 and without a matching
build: compiled and linked straight from the sources with the host gcc, as tests/test_pc_gpu.py does, and run; plus
the source-level rules the lint and the review rely on."""
import os
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
SOURCES = [PC / "runtime" / "ps1ram.c", PC / "gpu" / "gpu_classic.c", PC / "gpu" / "gpu_soft.c", PC / "gpu" / "gpucap.c",
           PC / "psyq" / "libgpu.c", PC / "gpusoft" / "gpusoft.c",
           PC / "gpusoft" / "scenes.c", PC / "gpusoft" / "sweeps.c", PC / "gpusoft" / "playscenes.c"]
needs_gcc = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")


def compile_and_link(tmp_path, extra=()):
    flags = ["-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing",
             "-fno-pie", "-fcommon", f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}", *extra]
    objs = []
    for i, src in enumerate(SOURCES):
        obj = tmp_path / f"{i}.o"
        subprocess.run(["gcc", *flags, "-c", str(src), "-o", str(obj)], check=True)
        objs.append(str(obj))
    exe = tmp_path / "gpusoft"
    subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), *objs, "-T", str(PC / "runtime" / "arena.ld"), *extra],
                   check=True)
    return exe


@needs_gcc
def test_the_software_gpu_test_program_passes(tmp_path):
    r = subprocess.run([str(compile_and_link(tmp_path))], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    assert re.fullmatch(r"pc-gpusoft: scene VRAM hash 0x[0-9a-f]{8} \(FNV-1a 32, 1 MiB, little-endian words\)\n"
                        r"pc-gpusoft: exit-test-1 scene VRAM hash 0x[0-9a-f]{8} \(synthetic 4-bit TIM, POLY_FT4, ps1ram and "
                        r"PRIM_BUF alike\)\n"
                        r"pc-gpusoft: PASS \(\d+ checks\)\n", r.stdout), r.stdout


@needs_gcc
def test_the_scene_checksum_is_deterministic(tmp_path):
    exe = compile_and_link(tmp_path)
    lines = [subprocess.run([str(exe)], capture_output=True, text=True).stdout.splitlines()[:2] for _ in range(2)]
    assert lines[0] == lines[1]            # both hash lines: the part-1 scene and the exit-test-1 scene


# the second build fills every uninitialised automatic variable with a pattern, so a struct member a path forgot to set
# (pctex r1: `Shade.textured` in `exec_line`) is nonzero and the sanitizers see what it does
@needs_gcc
@pytest.mark.parametrize("init", [[], ["-ftrivial-auto-var-init=pattern"]], ids=["plain", "pattern-init"])
def test_the_software_gpu_test_program_also_passes_under_sanitizers(tmp_path, init):
    if subprocess.run(["gcc", "-fsanitize=address,undefined", "-x", "c", "-", "-o", str(tmp_path / "probe")],
                      input="int main(void){return 0;}", capture_output=True, text=True).returncode != 0:
        pytest.skip("no sanitizer runtime")
    exe = compile_and_link(tmp_path, ["-fsanitize=address,undefined", "-fno-sanitize=alignment", *init])
    asan = os.environ.get("ASAN_OPTIONS", "")
    env = {**os.environ, "ASAN_OPTIONS": f"{asan}:detect_leaks=0" if asan else "detect_leaks=0"}
    r = subprocess.run([str(exe)], capture_output=True, text=True, env=env)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "runtime error" not in r.stderr
    # export mode runs every sweep scene (sweeps.c): a source buffer smaller than its upload (pcredux r1: 40,960 halfwords read
    # from a 4,096-halfword array) is a bug only the sanitizers see. The scenes go under build/, never tracked.
    out = ROOT / "build" / "pc" / "vram-sanitized" / ("pattern" if init else "plain")
    shutil.rmtree(out, ignore_errors=True)
    out.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(exe), "--export-scenes", str(out)], capture_output=True, text=True, env=env)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "runtime error" not in r.stderr and "AddressSanitizer" not in r.stderr
    assert (out / "scenes.bin").is_file()
    shutil.rmtree(out, ignore_errors=True)


def strip_comments(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def test_no_ps1_address_or_ot_mask_literals_in_the_gpu_sources():
    for f in [PC / "gpu" / "gpu_soft.c", PC / "gpu" / "gpu_soft.h", PC / "gpusoft" / "gpusoft.c", PC / "psyq" / "libgpu.c",
              PC / "gpusoft" / "scenes.c", PC / "gpusoft" / "sweeps.c", PC / "gpusoft" / "words.h", PC / "gpusoft" / "scenes.h"]:
        text = strip_comments(f.read_text())
        assert not re.search(r"0x(80[0-9A-Fa-f]{6}|1[Ff]8[0-9A-Fa-f]{5})(?![0-9A-Fa-f])", text), f
        assert not re.search(r"0x(FFFFFF|FF000000)(?![0-9A-Fa-f])", text, re.I), f

