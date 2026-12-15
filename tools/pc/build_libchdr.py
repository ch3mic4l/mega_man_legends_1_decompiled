#!/usr/bin/env python3
"""Build the pinned libchdr and its bundled codecs with the host compiler; no system libraries or downloads."""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

import jobs

ROOT = Path(__file__).resolve().parents[2]
ARCHIVES = ("libchdr-static.a", "deps/lzma-25.01/libchdr-lzma.a",
            "deps/miniz-3.1.1/libminiz.a", "deps/zstd-1.5.7/libzstd.a")
SAN_EXEMPT = "tools/pc/libchdr_san.cmake"   # the sanitizer tree's per-file exemption, included into libchdr's project()


def host_platform():
    """`darwin` on macOS, else `linux` (which keeps libchdr's Linux compiler choice)."""
    return "darwin" if sys.platform == "darwin" else "linux"


def host_c_compiler(platform=None, env=None):
    """The C compiler for libchdr: `gcc` on Linux as before; on macOS $CC if set, else Apple's clang, else cc."""
    platform = platform or host_platform()
    if platform != "darwin":
        return "gcc"
    env = os.environ if env is None else env
    cc = env.get("CC", "").strip()
    if cc:
        return cc
    for candidate in ("clang", "cc"):
        if shutil.which(candidate):
            return candidate
    return "cc"


def configure_command(source, build, sanitize=False, platform=None, env=None):
    """The cmake configure command for the pinned libchdr tree (flags and options shared by every host)."""
    # the sanitizer tree: no recover (a UBSan report stops the program, as for our own code: configure_pc.SAN_LINK_FLAGS), and
    # SAN_EXEMPT's one per-file exemption (docs/pc-port.md, "Sanitizers": a known upstream finding, exempted, not patched)
    flags = "-fPIC" + (" -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer" if sanitize else "")
    extra = [f"-DCMAKE_PROJECT_chdr_INCLUDE={ROOT / SAN_EXEMPT}"] if sanitize else []
    return ["cmake", "-S", str(source), "-B", str(build), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
            f"-DCMAKE_C_COMPILER={host_c_compiler(platform=platform, env=env)}", f"-DCMAKE_C_FLAGS={flags}",
            "-DBUILD_SHARED_LIBS=OFF", "-DWITH_SYSTEM_ZLIB=OFF", "-DWITH_SYSTEM_ZSTD=OFF",
            "-DCHDR_WANT_RAW_DATA_SECTOR=ON", "-DCHDR_WANT_SUBCODE=ON", "-DCHDR_VERIFY_BLOCK_CRC=ON",
            "-DBUILD_FUZZER=OFF", "-DBUILD_LTO=OFF", *extra]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", default="build/pc/chdr")
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("-j", type=int, default=jobs.PC_JOBS)
    args = parser.parse_args(argv)
    source = ROOT / "tools/libchdr"
    if not (source / "CMakeLists.txt").is_file():
        parser.error("missing tools/libchdr: git submodule update --init tools/libchdr")
    commands = [
        configure_command(source, args.build, sanitize=args.sanitize),
        ["cmake", "--build", args.build, "--target", "chdr-static", "--parallel", str(min(max(args.j, 1), jobs.PC_JOBS))],
    ]
    for command in commands:
        subprocess.run(["nice", "-n", "19", *command], cwd=ROOT, check=True)


if __name__ == "__main__":
    main()
