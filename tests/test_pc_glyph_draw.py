"""The sharp button pictures in the renderer's drawing (tests/pc_glyph_draw.c), on synthetic input: `make pc-vk-glyph-test`, on the card."""
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import gpu_run  # noqa: E402
import vk_sdk  # noqa: E402

LIB = ROOT / "build/pc/libpcrt.a"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"
pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-glyph-test")


def build(out, sources=(), first=()):
    sdk = vk_sdk.sdk_dir(vk_sdk.lock_entries(ROOT / "tools/tools.lock"), env=os.environ, root=ROOT)
    return subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", *(["-Wno-unused-parameter"] if sources else []), "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char",
                           "-fno-strict-aliasing", "-fwrapv", "-no-pie", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-isystem",
                           f"{sdk}/include", "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gpu/vk", *(f"-I{d}" for d in first), "-Ibuild/pc/vk",
                           "tests/pc_glyph_draw.c", *map(str, sources), str(LIB), "-lm", "-o", str(out)], cwd=ROOT, capture_output=True, text=True)


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("glyphdraw") / "pc_glyph_draw"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def run(program, scale, *plant):
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    if env.get(gpu_run.CARD, "").startswith("NVIDIA "):     # as test_pc_gpuselect.py: the driver stays loaded
        env["LD_PRELOAD"] = ("libGLX_nvidia.so.0 " + env.get("LD_PRELOAD", "")).rstrip()
    p = subprocess.run([str(program), str(scale), *plant], env=env, capture_output=True, text=True, timeout=300)
    gpu_run.check_drawing(p.stderr, f"glyph_draw {scale}")
    return p


@pytest.mark.parametrize("scale", [1, 2, 3, 4, 8])
def test_each_picture_stands_in_its_cell_s_place_and_nowhere_else(program, scale):
    p = run(program, scale)
    assert p.returncode == 0 and f"glyph_draw: PASS scale {scale}:" in p.stdout, p.stdout + p.stderr


@pytest.mark.parametrize("plant, where", [("a box the model does not know", "random"), ("a stranger that is one", "strangers")])
def test_the_random_twin_sees_a_planted_difference(program, plant, where):
    p = run(program, 2, plant)
    assert p.returncode == 1 and f"glyph_draw: FAIL {where}" in p.stdout, p.stdout + p.stderr


# One fault of gpu_vk.c each: (the text, what replaces it, the step that must see it).
MUTANTS = {
    "one pixel to the right": ("c.imageOffset.x = (s32)(p->u * g.scale);", "c.imageOffset.x = (s32)(p->u * g.scale) - (p->u != 0);", "places"),
    "the neighbour's picture": ("sharp.paint(i, g.scale,", "sharp.paint(i < 7 ? i ^ 1u : i, g.scale,", "places"),
    "a part of a cell counts": ("|| rh != 12 ||", "||", "nearly"),
    "any colour set": ("\n        || (clut & 63u) < 60u || (clut >> 6 & 511u) < 508u", "\n        || clut > 65535u", "nearly"),
    "a see-through cell counts": ("|| (command & 2u) != 0 ||", "||", "nearly"),
    "any page, depth and mirror": ("(g.draw_mode & 0x319Fu) != 0x1Fu", "0", "nearly"),
    "a texture window ignored": ("|| g.tex_window != 0", "", "nearly"),
    "the picture below not brought up to date": (" || (t->flags & FLAG_PICTURE) == FLAG_PICTURE, folded", ", folded", "random"),
    "the old pictures after a new list": ("return sharp.painted[i] || sharp_paint(i);", "{ static u8 once[32]; if (!once[i]) once[i] = (u8)sharp_paint(i); return 1; }", "changed"),
}


@pytest.mark.parametrize("name", MUTANTS)
def test_planted_fault(tmp_path, name):
    old, new, where = MUTANTS[name]
    text = (ROOT / "src/pc/gpu/vk/gpu_vk.c").read_text()
    assert text.count(old) == 1, old
    (tmp_path / "gpu_vk.c").write_text(text.replace(old, new))
    p = build(tmp_path / "mutant", [tmp_path / "gpu_vk.c"])
    assert p.returncode == 0, p.stderr
    p = run(tmp_path / "mutant", 2)
    assert p.returncode == 1 and f"glyph_draw: FAIL {where}" in p.stdout, p.stdout + p.stderr


def test_planted_fault_of_the_shader(tmp_path):
    """The picture shows only where the cell has a letter: what the game's key names looked like at 4x until 1 January 2027."""
    old = "if (t == 0u && !picture)"
    text = (ROOT / "src/pc/gpu/vk/shaders/prim.frag").read_text()
    assert text.count(old) == 1
    (tmp_path / "prim.frag").write_text(text.replace(old, "if (t == 0u)"))
    sdk = vk_sdk.sdk_dir(vk_sdk.lock_entries(ROOT / "tools/tools.lock"), env=os.environ, root=ROOT)
    p = subprocess.run([str(vk_sdk.compiler(sdk)), "-V", "--quiet", "--vn", "prim_frag_spv", "-o", str(tmp_path / "prim_frag.spv.h"),
                        str(tmp_path / "prim.frag")], capture_output=True, text=True)
    assert p.returncode == 0, p.stdout + p.stderr
    p = build(tmp_path / "mutant", [ROOT / "src/pc/gpu/vk/gpu_vk.c"], [tmp_path])
    assert p.returncode == 0, p.stderr
    p = run(tmp_path / "mutant", 2)
    assert p.returncode == 1 and "glyph_draw: FAIL places" in p.stdout, p.stdout + p.stderr
