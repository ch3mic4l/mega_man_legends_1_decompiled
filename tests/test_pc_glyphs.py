"""Hardware-free GP0 / input integration. Run after make pc with the US extract."""
import os
from pathlib import Path
import shlex
import struct
import subprocess
import zlib

import pytest

from tools.glyph_census import ROOT, pixels as unpack_page, walk_archive


def png(cells):
    """Eight columns, nearest-neighbour at 9x. Only pc_glyph_art output goes here."""
    palette = (b"\x17\x20\x35", b"\x52\x61\x7a", b"\x98\xa9\xbc", b"\xff\xf8\xe3")
    data = bytearray()
    for y in range(5 * 16):
        line = bytearray(b"\0")
        for x in range(8 * 16):
            u, v = x % 16 - 2, y % 16 - 2
            cell = cells[y // 16 * 8 + x // 16]
            shade = cell[v * 12 + u] if 0 <= u < 12 and 0 <= v < 12 else 0
            line.extend(palette[shade] * 9)
        data.extend(line * 9)

    def chunk(tag, value):
        return struct.pack(">I", len(value)) + tag + value + struct.pack(">I", zlib.crc32(tag + value))

    header = struct.pack(">IIBBBBB", 8 * 16 * 9, 5 * 16 * 9, 8, 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(data)) + chunk(b"IEND", b"")


def test_glyphs(tmp_path):
    install = Path("build/pc/sdl3/install")
    folder = ROOT / "disc/CDDATA/DAT"
    output = os.environ.get("GLYPH_SHEET")
    if not output and (not (install / "lib/pkgconfig/sdl3.pc").exists() or not (folder / "KAIFONT.BIN").exists()):
        pytest.skip("needs make pc and the US extract")
    env = dict(os.environ, PKG_CONFIG_PATH=str(install / "lib/pkgconfig"))
    libs = subprocess.check_output(["pkg-config", "--static", "--libs", "sdl3"], env=env, text=True)
    exe = tmp_path / "glyphs"
    subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC",
                    "-DNON_MATCHING", "-ffunction-sections", "-Wl,--gc-sections", "-Wl,--wrap=pc_pad_sdl_device",
                    "-Iinclude", "-Isrc/pc",
                    "-Isrc/pc/runtime", "-Isrc/pc/sdl", "-Isrc/pc/gpu", f"-I{install}/include",
                    "tests/pc_glyphs.c", "src/pc/gpu/gpu_soft.c", "src/pc/features/glyphs.c",
                    "src/pc/features/input/glyph_input.c", "src/pc/features/input/input.c",
                    "src/pc/sdl/pad_sdl.c", "-o", exe, *shlex.split(libs)], check=True)
    fonts = b"".join(walk_archive((folder / name).read_bytes())[0].payload for name in ("KAIFONT.BIN", "FONT.BIN"))
    result = subprocess.run([exe], input=fonts, capture_output=True)
    assert result.returncode == 0, result.stderr
    # Independent baseline: untile the input directly into a cleared 1024x512 GPU.
    ram = bytearray(1024 * 512 * 2)
    page = unpack_page(fonts[:32768], 64, 256, 8)
    for y in range(256):
        offset = ((256 + y) * 1024 + 960) * 2
        ram[offset:offset + 128] = page[y * 128:(y + 1) * 128]
    h = 2166136261
    for byte in ram:
        h = ((h ^ byte) * 16777619) & 0xffffffff
    print(result.stderr.decode())
    assert f"off={h:08x} restored={h:08x} changed=ff".encode() in result.stderr
    art = result.stdout
    assert len(art) == 40 * 72
    pixels = [n for b in art for n in (b & 15, b >> 4)]
    cells = [pixels[i:i + 144] for i in range(0, len(pixels), 144)]
    assert all(set(cell) == {0, 1, 2, 3} for cell in cells)
    assert cells[8:12] == [cells[i] for i in (2, 3, 0, 1)]

    # Independent silhouettes for B, A, LB, ZL, St and Sp. The shape
    # layout's eight moved originals are checked against live VRAM in C.
    for index, rows in {
        0: ("1110", "1001", "1110", "1001", "1001", "1110"),
        8: ("0110", "1001", "1001", "1111", "1001", "1001"),
        4: ("100001110", "100001001", "100001110", "100001001", "100001001", "111101110"),
        13: ("111101000", "000101000", "001001000", "010001000", "100001000", "111101111"),
        16: ("011100000", "100000100", "011001110", "000100100", "000100100", "111000110"),
        36: ("011100000", "100001110", "011001001", "000101001", "000101110", "111001000"),
    }.items():
        x = 4 if index in (0, 8) else 1
        for y, row in enumerate(rows, 3):
            assert [cells[index][y * 12 + x + j] == 3 for j in range(len(row))] == [c == "1" for c in row]
    if output:
        Path(output).write_bytes(png(cells))
