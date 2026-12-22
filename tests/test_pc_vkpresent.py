"""The Vulkan presenter (src/pc/gpu/vk/present.c, src/pc/sdl/video_vk.c) through the game's window code on SDL's offscreen driver.

`make pc-vk-present-test` builds with MML_VK=1 and runs every case on a Vulkan driver (VK_SWDRIVER=1: the pinned CPU one); it sets
MML_VK_TEST=1, and then a presenter that does not start is a failure. In an ordinary build the Vulkan cases are skipped and the
two that need none run: the switch off, and the switch on in a build without Vulkan. No display, no game data."""
import os
from pathlib import Path
import shlex
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
SDL = ROOT / "build/pc/sdl3/install"
NEEDED = [SDL / "lib/libSDL3.a", ROOT / "build/pc/libpcsdl.a", ROOT / "build/pc/libpcrt.a"]
WITH_VULKAN = os.environ.get("MML_VK_TEST") == "1"

pytestmark = pytest.mark.skipif(not all(p.exists() for p in NEEDED) and not WITH_VULKAN, reason="built PC libraries required")
vulkan = pytest.mark.skipif(not WITH_VULKAN, reason="run by make pc-vk-present-test")


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    out = tmp_path_factory.mktemp("vkpresent") / "vkpresent"
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-no-pie",
                        "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime",
                        *(["-DWITH_VULKAN"] if WITH_VULKAN else []), "tests/pc_vkpresent.c", "build/pc/libpcsdl.a", "build/pc/libpcrt.a", *flags, "-lm", "-o", str(out)],
                       cwd=ROOT, env=env, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return out


def run(program, case, **extra):
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE")}
    env.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software", **extra)
    p = subprocess.run([str(program), case], env=env, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0 and "vkpresent: PASS" in p.stdout, p.stdout + p.stderr
    return p


@vulkan
@pytest.mark.parametrize("case", ["picture", "resize"])
def test_picture_and_window(program, case):
    p = run(program, case, MML_VK_PRESENT="1")
    assert "renderer=vulkan (" in p.stderr
    assert "cannot start" not in p.stderr and "stopped" not in p.stderr and "started again" not in p.stderr, p.stderr


@vulkan
@pytest.mark.parametrize("case, reason", [("device-lost", "the device was lost"), ("surface-lost", "the window's surface was lost")])
def test_a_loss_is_opened_again(program, case, reason):
    p = run(program, case, MML_VK_PRESENT="1")
    assert p.stderr.count("started again on") == 2 and p.stderr.count(reason) == 2 and "stopped" not in p.stderr, p.stderr


@vulkan
@pytest.mark.parametrize("case, restarts", [("lost-twice", 1), ("lost-for-good", 0)])
def test_a_lasting_loss_goes_on_with_sdl(program, case, restarts):
    p = run(program, case, MML_VK_PRESENT="1")
    assert p.stderr.count("started again on") == restarts, p.stderr
    assert p.stderr.count("pc_game: Vulkan stopped: ") == 1 and "using the standard renderer" in p.stderr, p.stderr


@vulkan
def test_no_driver_falls_back_with_one_line(program, tmp_path):
    none = str(tmp_path / "no-driver.json")
    p = run(program, "sdl", MML_VK_PRESENT="1", VK_ICD_FILENAMES=none, VK_DRIVER_FILES=none)
    lines = [ln for ln in p.stderr.splitlines() if ln.startswith("pc_game: Vulkan")]
    assert len(lines) == 1 and lines[0].startswith("pc_game: Vulkan cannot start: ") and lines[0].endswith("; using the standard renderer")
    assert "renderer=software" in p.stderr


@pytest.mark.parametrize("switch", [{}, {"MML_VK_PRESENT": "0"}, {"MML_VK_PRESENT": ""}], ids=["unset", "0", "empty"])
def test_switch_off_is_the_sdl_renderer(program, switch):
    p = run(program, "sdl", **switch)
    assert "ulkan" not in p.stderr and "renderer=software" in p.stderr, p.stderr


@pytest.mark.skipif(WITH_VULKAN, reason="the ordinary build's answer")
def test_switch_on_in_a_build_without_vulkan(program):
    p = run(program, "sdl", MML_VK_PRESENT="1")
    lines = [ln for ln in p.stderr.splitlines() if ln.startswith("pc_game: Vulkan")]
    assert len(lines) == 1 and lines[0].startswith("pc_game: Vulkan cannot start: "), p.stderr
    assert "renderer=software" in p.stderr
