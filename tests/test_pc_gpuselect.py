"""The sink switch (src/pc/gpu/gpu_select.c) and the Renderer option (src/pc/features/renderer_opt.c): tests/pc_gpuselect.c, one
case per run, on synthetic input (no game data, no window).

`make pc-vk-select-test` builds the runtime with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU
one); it sets MML_VK_TEST=1, and then a renderer that does not start is a failure. In an ordinary build the Vulkan cases are
skipped and the ones that need none run: the default mode is the software GPU's own calls, and the Vulkan mode is refused."""
import os
import re
from pathlib import Path
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "build/pc/libpcrt.a"
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"

pytestmark = pytest.mark.skipif(not LIB.exists() and not WITH_VULKAN, reason="the built PC runtime library is required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-select-test")


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("gpuselect") / "pc_gpuselect"
    p = build(out)
    assert p.returncode == 0, p.stderr
    return out


def build(out, sources=()):
    return subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                           "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu",
                           "tests/pc_gpuselect.c", *map(str, sources), str(LIB), "-lm", "-o", str(out)], cwd=ROOT, capture_output=True, text=True)


def run(program, *case, check=True, **extra):
    env = {k: v for k, v in os.environ.items() if k != "MML_VK_DEVICE"}
    env.update(extra)
    p = subprocess.run([str(program), *case], env=env, capture_output=True, text=True, timeout=1500)
    if check:
        assert p.returncode == 0 and f"gpuselect: PASS {case[0]}" in p.stdout, p.stdout + p.stderr
    return p


# the random streams of the `streams` case: SHARDS runs of STREAMS seeds each
SHARDS, STREAMS = 12, 100

# The mutation: the one line of gpu_soft.c that carries a textured polygon's own texture page into the draw mode works only while
# the software GPU draws, so in Vulkan mode the page is not carried (the fault of the m7-vksink20a r1 review).
CARRY_LINE = "g.draw_mode = (g.draw_mode & ~TPAGE_ATTR_MASK) | (tpage & TPAGE_ATTR_MASK);"


@pytest.fixture(scope="module")
def mutant(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("gpuselect-mutant")
    text = (ROOT / "src/pc/gpu/gpu_soft.c").read_text()
    assert text.count(CARRY_LINE) == 1
    (tmp / "gpu_soft.c").write_text(text.replace(CARRY_LINE, "if (!draw_off) { " + CARRY_LINE + " }"))
    p = build(tmp / "pc_gpuselect_mutant", [tmp / "gpu_soft.c"])        # its objects come before the library's
    assert p.returncode == 0, p.stderr
    return tmp / "pc_gpuselect_mutant"


def vulkan_lines(p):
    return [ln for ln in p.stderr.splitlines() if ln.startswith("pc_game: Vulkan")]


@pytest.mark.parametrize("case", ["soft", "args"])
def test_the_default_is_the_software_gpu_itself(program, case):
    p = run(program, case)
    assert "ulkan" not in p.stderr and "gpu_select:" not in p.stderr, p.stderr     # nothing started, no report at exit


@pytest.mark.skipif(WITH_VULKAN, reason="the ordinary build's answer")
def test_a_build_without_vulkan_refuses_the_mode(program):
    p = run(program, "no-vulkan")
    assert "gpu_select:" not in p.stderr, p.stderr


@vulkan
def test_the_scene_on_the_vulkan_gpu_equals_the_software_gpu(program):
    p = run(program, "vulkan")
    assert vulkan_lines(p) == [] and "pc_game: renderer=vulkan (" in p.stderr, p.stderr
    assert "gpu_select: renderer=vulkan (" in p.stderr and "dithered polygons=1, textured under a texture window=1, lines=1" in p.stderr, p.stderr
    assert "copies=2, reads=1" in p.stderr and "class 40h line, flat (lines: V6): commands=1" in p.stderr, p.stderr


@vulkan
def test_a_change_of_mode_between_frames_keeps_the_picture(program):
    p = run(program, "switch")
    assert vulkan_lines(p) == [], p.stderr
    assert "gpu_select: shadow: inside the tolerance" in p.stdout, p.stdout


@vulkan
def test_shadow_mode_names_the_first_difference_by_class(program):
    p = run(program, "shadow")
    assert "pc_game: renderer=original, shadowed by vulkan (" in p.stderr, p.stderr
    first = [ln for ln in p.stderr.splitlines() if "first difference" in ln]
    assert len(first) == 1 and "in frame 3: 20h (triangle, flat): 1 of " in first[0] and "first at (119, 109)" in first[0], p.stderr
    assert "vulkan=0x7C1F" in first[0], first[0]
    out = p.stdout.splitlines()
    assert out.count("gpu_select: shadow: inside the tolerance") == 1 and "gpu_select: shadow: outside the tolerance: 20h" in out, p.stdout
    row = [ln for ln in out if ln.startswith("gpu_select: class 20h triangle, flat:")][-1]
    assert " differing=1 " in row and row.endswith(" OUTSIDE"), row
    # the report at exit: the carried pixel of the frame that was not compared
    assert "carried in from frames not compared: 1 pixels" in p.stderr, p.stderr


@vulkan
def test_a_failure_while_drawing_goes_on_with_the_software_gpu(program):
    p = run(program, "fallback")
    assert vulkan_lines(p) == ["pc_game: Vulkan stopped: the device was lost (test); using the original renderer"], p.stderr
    assert "gpu_select: renderer=original frames=" in p.stderr and "fallbacks=1" in p.stderr, p.stderr


@vulkan
def test_the_state_crosses_a_change_of_mode(program):
    p = run(program, "carry")
    assert vulkan_lines(p) == ["pc_game: Vulkan stopped: the device was lost (test); using the original renderer"] * 2, p.stderr


@vulkan
@pytest.mark.parametrize("shard", range(SHARDS))
def test_random_streams_cut_at_any_word_equal_the_original_run(program, shard):
    p = run(program, "streams", str(shard * STREAMS), str(STREAMS))
    assert f"{STREAMS} streams, each changed by choice and by a forced failure: 0 differences" in p.stdout, p.stdout
    cut = [ln for ln in p.stdout.splitlines() if ln.startswith("gpuselect: second cut:")][0]
    n = [int(v) for v in re.findall(r" (\d+)", cut)]
    assert sum(n[:4]) == STREAMS and min(n) > 0, cut      # every kind of cut, an upload half sent and a read half done occurred


@vulkan
def test_the_mutant_that_does_not_carry_the_texture_page_fails_both(mutant):
    p = run(mutant, "carry", check=False)
    assert p.returncode == 1 and "gpuselect: FAIL line" in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr
    p = run(mutant, "streams", "0", str(STREAMS), check=False)
    assert p.returncode == 1 and "gpuselect: FAIL stream" in p.stdout and "first difference after op" in p.stdout, p.stdout + p.stderr
    assert "PASS" not in p.stdout, p.stdout


@vulkan
def test_no_driver_falls_back_with_one_line_and_greys_the_row(program, tmp_path):
    none = str(tmp_path / "no-driver.json")
    p = run(program, "cannot", VK_ICD_FILENAMES=none, VK_DRIVER_FILES=none)
    lines = vulkan_lines(p)
    assert len(lines) == 1 and lines[0].startswith("pc_game: Vulkan cannot start: ") and lines[0].endswith("; using the original renderer"), p.stderr
    assert "gpuselect: greyed: This system has no supported graphics device" in p.stdout, p.stdout
    assert "gpu_select:" not in p.stderr, p.stderr
