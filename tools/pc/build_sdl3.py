#!/usr/bin/env python3
"""Build SDL3 for the PC port: static, 64-bit, from the pinned source under bin/sdl3-src (`make tools` fetches it from
tools/tools.lock) into build/pc/sdl3/ (docs/pc-port.md, "SDL3").

    .venv/bin/python tools/pc/build_sdl3.py [--src bin/sdl3-src] [--build build/pc/sdl3] [-j N]

CMake + Ninja, Release, the static library only (no shared library, tests or examples), installed into
`<build>/install` (headers, `lib/libSDL3.a`, `lib/pkgconfig/sdl3.pc`). It uses what the system has installed (the amd64
development packages; no apt, no sudo): SDL3's own configure step detects the video and audio backends, and the
last lines of this script's output name the ones that were enabled. Nothing from outside the system's prefixes is
used: Homebrew's prefix is ignored, so a linuxbrew library cannot leak into the build.

The build runs at `nice -n 19` with at most 16 jobs (`-j`, default 16; tools/pc/jobs.py): the cap was 3 while the machine had 31 GiB of RAM
(a big parallel build froze it), 12 from 62 GiB (2026-10-09) and is 16 since the 16-core CPU (2026-10-22).
It is never part of `make`, `make check`, `make tools` or tools/ci_local.sh: `make pc` runs it through the ninja file
tools/pc/configure_pc.py writes.

`MML_SDL3_HEADLESS=1` in the environment: a headless SDL3 (`SDL_UNIX_CONSOLE_BUILD=ON`, no X11/Wayland video drivers),
for a system without their development packages; only tools/pc/pc_farm_build.py's farm job sets it.

Exit 0; 2 when the source is missing, or CMake is not installed; else CMake's own status.
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)

# the CMake cache entries (SDL 3.4): what is built and what is not
CMAKE_OPTIONS = {
    "CMAKE_BUILD_TYPE": "Release",
    "SDL_SHARED": "OFF",
    "SDL_STATIC": "ON",
    "SDL_TESTS": "OFF",
    "SDL_EXAMPLES": "OFF",
    "SDL_INSTALL_TESTS": "OFF",
    "SDL_TEST_LIBRARY": "OFF",
    "SDL_INSTALL_DOCS": "OFF",
    # optional features whose development packages are not installed (no apt step): explicit OFF, not auto-detected
    "SDL_X11_XTEST": "OFF",
    "SDL_PIPEWIRE": "OFF",
    # nothing outside the distribution's prefixes (linuxbrew puts libraries and wayland-scanner on the search path)
    "CMAKE_IGNORE_PREFIX_PATH": "/home/linuxbrew/.linuxbrew",
}
MAX_JOBS = jobs.PC_JOBS
# the backend lines SDL3's configure step prints (and the summary of what was enabled)
BACKEND_HINTS = ("Video drivers", "Audio drivers", "Joystick drivers", "Camera drivers", "SDL_X11", "SDL_WAYLAND",
                 "SDL_ALSA", "SDL_PULSEAUDIO", "SDL_PIPEWIRE", "SDL_KMSDRM", "SDL_VULKAN", "SDL_OPENGL", "SDL_UNIX_CONSOLE")


HEADLESS_ENV = "MML_SDL3_HEADLESS"


def configure_command(src, build, install, headless=False):
    """The cmake command that configures `src` into `build` (an install prefix of `install`).

    `--fresh` (CMake 3.24+) drops the old CMakeCache.txt, so every rebuild re-detects the backends on the system as it
    is now: a cache from before an OS upgrade had kept dev packages the upgrade removed (libdecor, ibus; 2026-11-01).
    `headless`: `SDL_UNIX_CONSOLE_BUILD=ON`, SDL3's own switch for a system without X11/Wayland development packages
    (the farm image, tools/pc/pc_farm_build.py): no desktop video drivers, the dummy and offscreen ones remain (the
    tests run on those)."""
    opts = dict(CMAKE_OPTIONS, CMAKE_INSTALL_PREFIX=str(install))
    if headless:
        opts["SDL_UNIX_CONSOLE_BUILD"] = "ON"
    return ["cmake", "-S", str(src), "-B", str(build), "-G", "Ninja", "--fresh",
            *[f"-D{k}={v}" for k, v in opts.items()]]


def build_command(build, jobs):
    return ["nice", "-n", "19", "cmake", "--build", str(build), "--parallel", str(min(max(jobs, 1), MAX_JOBS))]


def install_command(build):
    return ["cmake", "--install", str(build)]


def run(cmd, log=None):
    print("+", " ".join(cmd), flush=True)
    return subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, LC_ALL="C"), stdout=log, stderr=subprocess.STDOUT if log else None).returncode


def main(argv=None):
    ap = argparse.ArgumentParser(description="Build SDL3 (static, 64-bit) for the PC port.")
    ap.add_argument("--src", default="bin/sdl3-src", help="the SDL3 source tree (default bin/sdl3-src)")
    ap.add_argument("--build", default="build/pc/sdl3", help="the build directory (default build/pc/sdl3)")
    ap.add_argument("-j", "--jobs", type=int, default=MAX_JOBS, help=f"parallel jobs (default and maximum {MAX_JOBS})")
    args = ap.parse_args(argv)
    src, build = (ROOT / args.src), (ROOT / args.build)
    if not (src / "CMakeLists.txt").is_file():
        print(f"build_sdl3: {args.src}/CMakeLists.txt not found: run `make tools` (it fetches the pinned SDL3 source)",
              file=sys.stderr)
        return 2
    if shutil.which("cmake") is None or shutil.which("ninja") is None:
        print("build_sdl3: cmake and ninja are required", file=sys.stderr)
        return 2
    install = build / "install"
    build.mkdir(parents=True, exist_ok=True)
    log = build / "configure.log"
    with open(log, "w") as f:
        rc = run(configure_command(src, build, install, headless=os.environ.get(HEADLESS_ENV) == "1"), f)
    if rc != 0:
        print(log.read_text(), file=sys.stderr)
        print(f"build_sdl3: cmake configure failed (exit {rc}), log {log}", file=sys.stderr)
        return rc
    for line in log.read_text().splitlines():
        if any(h in line for h in BACKEND_HINTS):
            print(line)
    for cmd in (build_command(build, args.jobs), install_command(build)):
        rc = run(cmd)
        if rc != 0:
            print(f"build_sdl3: {cmd[0] if cmd[0] != 'nice' else 'cmake'} failed (exit {rc})", file=sys.stderr)
            return rc
    # `cmake --install` keeps the source headers' old mtimes, and the ninja edge (tools/pc/configure_pc.py) would then
    # see its outputs as older than its inputs forever: stamp what it declares as outputs
    for rel in ("lib/libSDL3.a", "include/SDL3/SDL.h", "lib/pkgconfig/sdl3.pc"):
        (install / rel).touch()
    print(f"build_sdl3: installed {install.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
