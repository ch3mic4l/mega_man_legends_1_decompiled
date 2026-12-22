"""The desktop icon (m7-rel10icon2): white MML1 on a cyan rounded square with transparent corners, drawn by
pc_desktop_icon_pixels (src/pc/sdl/app_identity.c). The Windows exe's icon file (tools/pc/win/app_ico.c, built here
with the host gcc exactly as configure_win.py's host_cc rule builds it) is decoded image by image; the PNG icons
pc_desktop_entry writes for `make install-desktop` are decoded too. The window icon (white MML on blue) is the
launcher demo's test_icon."""
import shutil
import struct
import subprocess
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
CYAN = (0x00, 0xE5, 0xFF)
ICON_SIZES = (16, 32, 48, 256)
HOST_CC = ["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DPC_APP_ICON_PIXELS_ONLY"]
APP_ID = "org.mml1.MegaManLegends20"


def ico_images(data):
    """{size: rows of (r, g, b, a)} from a .ico of uncompressed 32-bit BMP images (rows bottom up, B G R A)."""
    reserved, kind, count = struct.unpack_from("<HHH", data, 0)
    assert (reserved, kind) == (0, 1)
    images = {}
    for i in range(count):
        w, h, _, _, planes, bits, length, offset = struct.unpack_from("<BBBBHHII", data, 6 + 16 * i)
        size = w or 256
        assert (w, h) == (size & 0xFF, size & 0xFF) and (planes, bits) == (1, 32)
        header = struct.unpack_from("<IiiHHI", data, offset)
        assert header == (40, size, 2 * size, 1, 32, 0)
        pixels = data[offset + 40:offset + 40 + size * size * 4]
        rows = [[(pixels[(y * size + x) * 4 + 2], pixels[(y * size + x) * 4 + 1], pixels[(y * size + x) * 4],
                  pixels[(y * size + x) * 4 + 3]) for x in range(size)] for y in range(size)]
        mask = data[offset + 40 + size * size * 4:offset + length]
        assert len(mask) == (size + 31) // 32 * 4 * size and not any(mask)     # transparency is the alpha channel
        images[size] = rows[::-1]
    return images


def png_rgba(data):
    """Rows of (r, g, b, a) from an 8-bit RGBA, non-interlaced PNG (all five filter types)."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos, idat, header = 8, b"", None
    while pos < len(data):
        length, kind = struct.unpack_from(">I4s", data, pos)
        body = data[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat += body
        pos += 12 + length
    width, height, depth, colour, _, _, interlace = header
    assert (depth, colour, interlace) == (8, 6, 0)
    raw, stride, out, prev = zlib.decompress(idat), width * 4, [], bytearray(width * 4)
    for y in range(height):
        kind, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 4] if i >= 4 else 0
            b = prev[i]
            c = prev[i - 4] if i >= 4 else 0
            if kind == 1:
                line[i] = (line[i] + a) & 0xFF
            elif kind == 2:
                line[i] = (line[i] + b) & 0xFF
            elif kind == 3:
                line[i] = (line[i] + (a + b) // 2) & 0xFF
            elif kind == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 0xFF
        out.append([tuple(line[x * 4:x * 4 + 4]) for x in range(width)])
        prev = line
    return out


def check_desktop_icon(rows, size):
    """Cyan rounded square, corners transparent (from 32 pixels; a 16-pixel corner is partly covered), the edge middles opaque
    cyan, mostly-white text centred over ~78% of the width."""
    assert len(rows) == size and all(len(r) == size for r in rows)
    for x, y in ((0, 0), (size - 1, 0), (0, size - 1), (size - 1, size - 1)):
        assert rows[y][x][3] == 0 if size >= 32 else rows[y][x][3] < 255, (size, x, y)
    for x, y in ((size // 2, 0), (0, size // 2), (size // 2, size - 1), (size - 1, size // 2)):
        assert rows[y][x] == (*CYAN, 255), (size, x, y)
    for row in rows:
        for r, g, b, a in row:
            assert b == 255 and g >= 0xE5 and (a == 255 or (r, g) == CYAN[:2])     # cyan, white or a blend; clear only cyan
    text = [(x, y) for y, row in enumerate(rows) for x, p in enumerate(row) if p[0] >= 128 and p[3] == 255]
    assert text
    if size >= 48:
        xs, ys = [x for x, _ in text], [y for _, y in text]
        assert abs(min(xs) - (size - 1 - max(xs))) <= 1 and abs(min(ys) - (size - 1 - max(ys))) <= 1
        assert 0.74 <= (max(xs) - min(xs) + 1) / size <= 0.82
        assert 2.9 <= (max(xs) - min(xs) + 1) / (max(ys) - min(ys) + 1) <= 3.6


@pytest.fixture(scope="module")
def ico(tmp_path_factory):
    if not shutil.which("gcc"):
        pytest.skip("no host gcc")
    folder = tmp_path_factory.mktemp("app_ico")
    tool = folder / "app_ico"
    subprocess.run([*HOST_CC, "-o", str(tool), str(ROOT / "tools/pc/win/app_ico.c"), str(ROOT / "src/pc/sdl/app_identity.c")],
                   check=True, timeout=120)
    out = folder / "pc_game.ico"
    subprocess.run([str(tool), str(out)], check=True, timeout=60)
    again = folder / "again.ico"
    subprocess.run([str(tool), str(again)], check=True, timeout=60)
    assert again.read_bytes() == out.read_bytes()     # the same bytes every build
    return out.read_bytes()


def test_exe_icon_holds_the_desktop_icon_at_four_sizes(ico):
    images = ico_images(ico)
    assert tuple(images) == ICON_SIZES
    for size, rows in images.items():
        check_desktop_icon(rows, size)


def test_exe_icon_256_is_bold_mml1(ico):
    rows = ico_images(ico)[256]
    text = {(x, y) for y, row in enumerate(rows) for x, p in enumerate(row) if p[0] >= 128}
    xs = sorted({x for x, _ in text})
    runs, start = [], xs[0]      # the lit column runs: M, M, L, 1, each separated by a clear gap
    for a, b in zip(xs, xs[1:]):
        if b != a + 1:
            runs.append((start, a))
            start = b
    runs.append((start, xs[-1]))
    assert len(runs) == 4
    widths = [b - a + 1 for a, b in runs]
    assert widths[0] == widths[1] > widths[2] > widths[3]    # M, M wider than L wider than 1
    assert min(widths) >= 20
    stem = [x for x in range(runs[2][0], runs[2][1] + 1) if (x, 128) in text]      # the L's stem across the middle row
    assert len(stem) >= 14      # bold: a quarter of the letters' height


@pytest.mark.parametrize("size", (48, 128, 256))
def test_desktop_entry_pngs_are_the_desktop_icon(size):
    png = ROOT / f"build/pc/desktop/icons/hicolor/{size}x{size}/apps/{APP_ID}.png"
    if not png.is_file():
        pytest.skip("build the desktop entry first (make pc)")
    check_desktop_icon(png_rgba(png.read_bytes()), size)
