"""Verify startup retry order and exhaustion against SDL's headless dummy backend."""
import os
from pathlib import Path
import shlex
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
SDL = ROOT / "build/pc/sdl3/install"

pytestmark = pytest.mark.skipif(sys.platform == "darwin",
                                reason="GNU ld --wrap fixture is Linux-only; Darwin coverage in tests/test_pc_sdl_macos.py")


@pytest.fixture(scope="module")
def fallback_program(tmp_path_factory):
    if not (SDL / "lib/libSDL3.a").exists():
        pytest.skip("built SDL3 required")
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(
        ["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    program = tmp_path_factory.mktemp("video-fallback") / "fallback"
    subprocess.run(["gcc", "-std=gnu17", "-DVERSION_PC", "-funsigned-char", "-no-pie",
                    "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                    "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime",
                    "tests/pc_video_fallback.c", "src/pc/sdl/video.c", "build/pc/libpcsdl.a", "build/pc/libpcrt.a",
                    "-Wl,--wrap=SDL_CreateWindowAndRenderer", *flags, "-lm", "-o", str(program)],
                   cwd=ROOT, env=env, check=True, capture_output=True)
    return program


@pytest.mark.parametrize("failures", range(5))
def test_backend_fallback(fallback_program, failures):
    p = subprocess.run([str(fallback_program), str(failures)], capture_output=True, text=True, timeout=20)
    assert p.stdout.count("buffered-probe-marker") == 1
    assert p.returncode == 0, p.stdout + p.stderr
    assert f"video-fallback: PASS ({failures} failures" in p.stdout
    if failures < 3:
        assert f"startup={('default', 'EGL', 'software/EGL')[failures]}" in p.stderr
    if failures == 4:
        assert "startup=EGL" in p.stderr
