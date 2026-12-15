"""Exercise the actual SDL pacing code with a synthetic clock and display cost."""
import os
from pathlib import Path
import shlex
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
SDL = ROOT / "build/pc/sdl3/install"


pytestmark = [pytest.mark.skipif(not (SDL / "lib/libSDL3.a").exists(), reason="built SDL3 required"),
              pytest.mark.skipif(sys.platform == "darwin",
                                 reason="GNU ld --wrap fixture is Linux-only; Darwin coverage in tests/test_pc_sdl_macos.py")]


@pytest.fixture(scope="module")
def pacing_program(tmp_path_factory):
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(
        ["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    program = tmp_path_factory.mktemp("pc-pacing") / "pacing"
    subprocess.run(["gcc", "-std=gnu17", "-DVERSION_PC", "-funsigned-char", "-no-pie",
                    "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                    "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime",
                    "tests/pc_pacing.c", "src/pc/sdl/video.c", "build/pc/libpcsdl.a", "build/pc/libpcrt.a",
                    "-Wl,--wrap=SDL_GetTicksNS", "-Wl,--wrap=SDL_DelayNS", "-Wl,--wrap=SDL_RenderPresent",
                    *flags, "-lm", "-o", str(program)], cwd=ROOT, env=env, check=True, capture_output=True)
    return program


@pytest.mark.parametrize("args", [(), ("--renderer-stall",)], ids=["absolute-schedule", "renderer-stall"])
def test_pacing(pacing_program, args):
    p = subprocess.run([str(pacing_program), *args], cwd=ROOT, capture_output=True, text=True, timeout=30)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-pacing: PASS" in p.stdout
