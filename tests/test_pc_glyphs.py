"""Hardware-free GP0 / input integration. Run after make pc with the US extract."""
import os
from pathlib import Path
import shlex
import struct
import subprocess
import zlib

import pytest

from tools.glyph_census import ROOT, pixels as unpack_page, walk_archive
from tools.pc.key_names import fixture, sheets


def png(cells):
    """Sixteen columns at 8x and a native-size strip of pad and key caps."""
    palette = (b"\x17\x20\x35", b"\xff\xf8\xe3", b"\x98\xa9\xbc", b"\x08\x0c\x18")     # as the page's colour sets: 1 bright, 3 dark
    data = bytearray()
    width = 16 * 16 * 8
    height = (len(cells) + 15) // 16 * 16
    for y in range(height):
        line = bytearray(b"\0")
        for x in range(16 * 16):
            u, v = x % 16 - 2, y % 16 - 2
            index = y // 16 * 16 + x // 16
            shade = cells[index][v * 12 + u] if index < len(cells) and 0 <= u < 12 and 0 <= v < 12 else 0
            line.extend(palette[shade] * 8)
        data.extend(line * 8)
    for y in range(32):
        data.extend(b"\0")
        for x in range(width):
            index, u = divmod(x - (width - 48 * 12) // 2, 12)
            data.extend(palette[cells[index][(y - 10) * 12 + u] if 0 <= index < 48 and 10 <= y < 22 else 0])

    def chunk(tag, value):
        return struct.pack(">I", len(value)) + tag + value + struct.pack(">I", zlib.crc32(tag + value))

    header = struct.pack(">IIBBBBB", width, height * 8 + 32, 8, 2, 0, 0, 0)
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
                    "-DNON_MATCHING", "-ffunction-sections", "-Wl,--gc-sections", "-Wl,--wrap=pc_pad_sdl_device", "-Wl,--wrap=vkback_pictures",
                    "-Iinclude", "-Isrc/pc",
                    "-Isrc/pc/runtime", "-Isrc/pc/sdl", "-Isrc/pc/gpu", f"-I{install}/include",
                    "tests/pc_glyphs.c", "src/pc/gpu/gpu_soft.c", "src/pc/gpu/gpu_select.c", "src/pc/gpu/gpu_classic.c",
                    "src/pc/gpu/vk/vk_backend.c", "src/pc/gpu/vk/framelist.c", "src/pc/features/glyphs.c", "src/pc/features/glyph_art.c",
                    "src/pc/features/key_names.c", "src/pc/features/overlay/overlay_font.c",
                    "src/pc/features/options/option_table.c", "src/pc/features/options/options_menu.c",
                    "src/pc/features/overlay/overlay.c", "src/pc/features/smooth_edges.c",
                    "src/pc/features/input/glyph_input.c", "src/pc/features/input/input.c",
                    "src/pc/sdl/pad_sdl.c", "-o", exe, *shlex.split(libs), "-lm"], check=True)
    fonts = b"".join(walk_archive((folder / name).read_bytes())[0].payload for name in ("KAIFONT.BIN", "FONT.BIN"))
    game = (ROOT / "disc/ROCK_NEO.EXE").read_bytes()
    tables = b"".join(game[a - 0x8000F800:a - 0x8000F800 + n] for a, n in (
        (0x8008AE7C, 132), (0x80097F30, 32), (0x80097F6C, 6), (0x80097F78, 16)))
    result = subprocess.run([exe], input=fonts + tables + fixture(game, tables[:132]), capture_output=True)
    if result.returncode:
        print(result.stderr.decode())
    assert result.returncode == 0, result.stderr
    if os.environ.get("KEY_ROWS"):
        sheets(Path(os.environ["KEY_ROWS"]))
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
    assert len(art) == 152 * 72
    pixels = [n for b in art for n in (b & 15, b >> 4)]
    cells = [pixels[i:i + 144] for i in range(0, len(pixels), 144)]
    assert all(set(cell) == {0, 1, 2, 3} for cell in cells)
    assert cells[8:12] == [cells[i] for i in (2, 3, 0, 1)]
    for layout in (list(range(8)) + [18, 19], list(range(8, 16)) + [20, 21], [16, 17]):
        indexes = layout + [22, 23, 32, 33, 34, 35]
        assert len({bytes(cells[i]) for i in indexes}) == len(indexes)
    assert len({bytes(cell) for cell in cells[24:148]}) == 124
    # The cap and the disc are bright, the letter dark and clear of their edge; the two letters of a pair do not touch.
    for index, cell in enumerate(cells):
        face = index < 4 or 8 <= index < 12
        for y in range(2, 10):
            assert all(cell[y * 12 + x] != 3 for x in ((0, 1, 2, 9, 10, 11) if face else (0, 11))), index
        assert face or not any(cell[:12] + cell[132:]), index
        assert cell.count(1) > cell.count(2) and cell.count(3) >= 2, index
    for index in (*range(4, 8), 13, 15, *range(16, 20), 22, 23):
        assert all(cells[index][y * 12 + x] == 1 for y in range(2, 10) for x in (5, 6)), index
    arrow = {(x, y) for y in range(2, 6) for x in range(7 - y, 5 + y)} | {(x, y) for y in range(6, 10) for x in (5, 6)}
    for cell in cells[32:36]:
        assert {(x, y) for y in range(12) for x in range(12) if cell[y * 12 + x] == 3} == arrow
        arrow = {(11 - y, x) for x, y in arrow}

    # Independent silhouettes for B, A, LB, ZL and W. The shape
    # layout's eight moved originals are checked against live VRAM in C.
    for index, (x, rows) in {
        0: (3, ("111110", "111111", "110011", "111110", "111111", "110011", "111111", "111110")),
        8: (3, ("011110", "111111", "110011", "110011", "111111", "111111", "110011", "110011")),
        4: (1, ("1000001110", "1000001001", "1000001001", "1000001110", "1000001001", "1000001001", "1000001001", "1111001110")),
        13: (1, ("1111001000", "0001001000", "0001001000", "0010001000", "0100001000", "1000001000", "1000001000", "1111001111")),
        30: (4, ("11011", "11011", "11011", "11011", "11111", "11111", "11111", "11011")),
    }.items():
        for y, row in enumerate(rows, 2):
            assert [cells[index][y * 12 + x + k] == 3 for k in range(len(row))] == [c == "1" for c in row], (index, y)
    if output:
        Path(output).write_bytes(png(cells))
