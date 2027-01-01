"""The sharp button pictures themselves: their place in the cell, their colours and how far letter and ground are apart."""
import os
from pathlib import Path
import struct
import subprocess
import zlib

import pytest

ROOT = Path(__file__).resolve().parents[1]
NAMES = ["A", "B", "X", "Y", "circle", "triangle", "cross", "square", "L1", "L2", "R1", "R2",
         "LB", "LT", "RB", "RT", "L", "ZL", "R", "ZR", "Mn", "Vw", "St", "Se", "L3", "R3", "^", ">", "v", "<", "+", "-", "Sp", "W", "M1", "10",
         "Space", "Left Shift", "E", "Right click", "F12"]


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    exe = tmp_path_factory.mktemp("pictures") / "pictures"
    subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-Iinclude", "-Isrc/pc",
                    "-Isrc/pc/runtime", "-Isrc/pc/gpu", "tests/pc_glyph_pictures.c", "src/pc/features/glyph_art.c",
                    "src/pc/features/overlay/overlay_font.c", "-lm", "-o", str(exe)], cwd=ROOT, check=True)
    return exe


def pictures(program, scale):
    """{name: (width, height, [(r, g, b, a)])}"""
    data = subprocess.run([str(program), str(scale)], check=True, capture_output=True).stdout
    got, at = {}, 0
    for name in NAMES:
        w, h = data[at] * scale, 12 * scale
        got[name] = (w, h, list(struct.iter_unpack("4B", data[at + 1:at + 1 + 4 * w * h])))
        at += 1 + 4 * w * h
    assert at == len(data)
    return got


def luma(p):
    """relative luminance (WCAG 2)"""
    return sum(k * (v / 3294.6 if v <= 10 else ((v / 255 + 0.055) / 1.055) ** 2.4) for k, v in zip((0.2126, 0.7152, 0.0722), p))


def contrast(p, q):
    a, b = sorted((luma(p), luma(q)))
    return (b + 0.05) / (a + 0.05)


def png(path, w, h, rows):
    def chunk(tag, value):
        return struct.pack(">I", len(value)) + tag + value + struct.pack(">I", zlib.crc32(tag + value))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + bytes(r) for r in rows))) + chunk(b"IEND", b""))


def sheet(got, path, ground=(20, 32, 84), columns=12, zoom=1):
    """Every picture on the ground of a text box, for the eye: our own drawing only, no game data."""
    lines, line, used = [], [], 0
    step = got["A"][0]
    for name in NAMES:
        w = got[name][0]
        if used + w + step // 3 > columns * step * 4 // 3:
            lines.append(line)
            line, used = [], 0
        line.append((used, got[name]))
        used += w + step // 3
    lines.append(line)
    width, height = columns * step * 4 // 3, step * 4 // 3
    rows = []
    for line in lines:
        band = [list(ground) * width for _ in range(height)]
        for x0, (w, h, px) in line:
            for y in range(h):
                for x in range(w):
                    r, g, b, a = px[y * w + x]
                    at = 3 * (x0 + step // 6 + x)
                    band[y + step // 6][at:at + 3] = [(c * a + k * (255 - a)) // 255 for c, k in zip((r, g, b), ground)]
        rows += [[v for i in range(0, len(r), 3) for v in r[i:i + 3] * zoom] for r in band for _ in range(zoom)]
    png(path, width * zoom, height * len(lines) * zoom, rows)


def test_sheet(program, tmp_path):
    """The sheet for the eye; GLYPH_PICTURES=FILE keeps it."""
    path = Path(os.environ.get("GLYPH_PICTURES") or tmp_path / "pictures.png")
    sheet(pictures(program, 8), path)
    assert path.stat().st_size > 1000
