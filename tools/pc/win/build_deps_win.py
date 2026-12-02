#!/usr/bin/env python3
"""Cross-build the Windows build's two C dependencies with MinGW-w64 (docs/pc-windows.md): libchdr (static, bundled codecs) and SDL3
(static), from the same pinned sources the Linux build uses (tools/libchdr, bin/sdl3-src).

    .venv/bin/python tools/pc/win/build_deps_win.py chdr --mingw PREFIX --build build/win/chdr [-j N]
    .venv/bin/python tools/pc/win/build_deps_win.py sdl3 --mingw PREFIX --build build/win/sdl3 [-j N]

PREFIX is the toolchain's `usr` directory (tools/pc/win/mingw_install.sh's PREFIX/usr). CMake cross-compiles (CMAKE_SYSTEM_NAME=Windows);
the options are tools/pc/build_libchdr.py's and tools/pc/build_sdl3.py's. Exit 0 built; else CMake's exit code.
"""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import build_sdl3  # noqa: E402
import jobs  # noqa: E402

TRIPLE = "x86_64-w64-mingw32"


def cross(prefix):
    b = Path(prefix).resolve() / "bin"
    return [f"-DCMAKE_SYSTEM_NAME=Windows", f"-DCMAKE_SYSTEM_PROCESSOR=x86_64", f"-DCMAKE_C_COMPILER={b}/{TRIPLE}-gcc",
            f"-DCMAKE_CXX_COMPILER={b}/{TRIPLE}-g++", f"-DCMAKE_RC_COMPILER={b}/{TRIPLE}-windres", f"-DCMAKE_AR={b}/{TRIPLE}-ar",
            f"-DCMAKE_RANLIB={b}/{TRIPLE}-ranlib", f"-DCMAKE_FIND_ROOT_PATH={Path(prefix).resolve() / TRIPLE}",
            "-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER", "-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY",
            "-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY"]


def run(cmd):
    print("+", " ".join(cmd), flush=True)
    return subprocess.run(["nice", "-n", "19", *cmd], cwd=ROOT).returncode


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("what", choices=["chdr", "sdl3"])
    ap.add_argument("--mingw", required=True, help="the toolchain's usr directory")
    ap.add_argument("--build", required=True)
    ap.add_argument("-j", type=int, default=jobs.PC_JOBS)
    args = ap.parse_args(argv)
    j = str(min(max(args.j, 1), jobs.PC_JOBS))
    if args.what == "chdr":
        configure = ["cmake", "-S", "tools/libchdr", "-B", args.build, "-G", "Ninja", "--fresh", "-DCMAKE_BUILD_TYPE=Release",
                     *cross(args.mingw), "-DBUILD_SHARED_LIBS=OFF", "-DWITH_SYSTEM_ZLIB=OFF", "-DWITH_SYSTEM_ZSTD=OFF",
                     "-DCHDR_WANT_RAW_DATA_SECTOR=ON", "-DCHDR_WANT_SUBCODE=ON", "-DCHDR_VERIFY_BLOCK_CRC=ON", "-DBUILD_FUZZER=OFF",
                     "-DBUILD_LTO=OFF"]
        steps = [configure, ["cmake", "--build", args.build, "--target", "chdr-static", "--parallel", j]]
    else:
        install = Path(args.build) / "install"
        opts = {k: v for k, v in build_sdl3.CMAKE_OPTIONS.items() if k != "CMAKE_IGNORE_PREFIX_PATH"}
        opts["CMAKE_INSTALL_PREFIX"] = str(install.resolve() if install.is_absolute() else (ROOT / install))
        configure = ["cmake", "-S", "bin/sdl3-src", "-B", args.build, "-G", "Ninja", "--fresh", *cross(args.mingw),
                     *[f"-D{k}={v}" for k, v in opts.items()]]
        steps = [configure, ["cmake", "--build", args.build, "--parallel", j], ["cmake", "--install", args.build]]
    for cmd in steps:
        rc = run(cmd)
        if rc:
            print(f"build_deps_win: {args.what}: {' '.join(cmd[:2])} failed (exit {rc})", file=sys.stderr)
            return rc
    if args.what == "sdl3":
        for rel in ("lib/libSDL3.a", "include/SDL3/SDL.h", "lib/pkgconfig/sdl3.pc"):
            (ROOT / args.build / "install" / rel).touch()
    return 0


if __name__ == "__main__":
    sys.exit(main())
