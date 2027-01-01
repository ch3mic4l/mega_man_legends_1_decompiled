"""The sharp button pictures themselves: their place in the cell, their colours and how far letter and ground are apart."""
import colorsys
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


def compile_pictures(exe, art="src/pc/features/glyph_art.c"):
    subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-Iinclude", "-Isrc/pc",
                    "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/features", "tests/pc_glyph_pictures.c", str(art),
                    "src/pc/features/overlay/overlay_font.c", "-lm", "-o", str(exe)], cwd=ROOT, check=True)
    return exe


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    return compile_pictures(tmp_path_factory.mktemp("pictures") / "pictures")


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


# What a player knows the buttons by, written down here and not read from the art: the hue (degrees) of each round button's ground, and of each shape.
GROUND = {"A": 120, "B": 0, "X": 220, "Y": 45}
SHAPE = {"circle": 0, "triangle": 155, "cross": 215, "square": 320}


def hue(p):
    h, _, _ = colorsys.rgb_to_hsv(*(v / 255 for v in p[:3]))
    return h * 360


def turned(a, b):
    return abs((a - b + 180) % 360 - 180)


def faults(got, scale):
    """Every way a picture is not what the eye needs; [] is a good set."""
    bad = []
    for name, (w, h, px) in got.items():
        whole = [p for p in px if p[3] == 255]
        if any(px[i][3] for i in (0, w - 1, w * (h - 1), w * h - 1)) or len(whole) < 0.6 * w * h:
            bad.append(f"{name}: no rounded picture that fills its cell")
            continue
        # the outermost whole pixel of the middle row and column against a dark and a light box: the rim parts it from one, the ground from the other
        centre = h // 2
        row = [x for x in range(w) if px[centre * w + x][3] == 255]
        rim = px[centre * w + row[0]]
        ground = px[centre * w + int(row[0] + 1.3 * scale)]
        if name in SHAPE:
            marks = [p for p in whole if max(p[:3]) - min(p[:3]) > 90]
            if luma(rim) < 0.7 or luma(ground) > 0.05 or not marks:
                bad.append(f"{name}: not a dark button in a light ring with a coloured shape")
                continue
            ink = max(marks, key=lambda p: max(p[:3]) - min(p[:3]))
            if turned(hue(ink), SHAPE[name]) > 15:
                bad.append(f"{name}: hue {hue(ink):.0f}")
        else:
            if luma(rim) > 0.02:
                bad.append(f"{name}: no dark rim")
            if name in GROUND and turned(hue(ground), GROUND[name]) > 15:
                bad.append(f"{name}: ground of hue {hue(ground):.0f}")
            if name not in GROUND and luma(ground) < 0.8:
                bad.append(f"{name}: no light cap")
            ink = max(whole, key=lambda p: contrast(p, ground))
        if contrast(ink, ground) < 4:
            bad.append(f"{name}: letter and ground only {contrast(ink, ground):.1f} apart")
        # the letter: what is nearer to the ink than to the ground, two game pixels in from the sides (the rim has the letters' colour)
        near = [(x, y) for y in range(h) for x in range(w)
                if px[y * w + x][3] == 255 and contrast(px[y * w + x], ground) > contrast(ink, ground) ** 0.5]
        inset = 1.15 * scale
        letter = [(x, y) for x, y in near if inset <= x < w - inset and (name not in GROUND or (x + 0.5 - w / 2) ** 2 + (y + 0.5 - h / 2) ** 2 < (4.6 * scale) ** 2)
                  and (name in SHAPE or inset <= y < h - inset)]
        if not letter:
            bad.append(f"{name}: empty")
            continue
        tall = (max(y for _, y in letter) - min(y for _, y in letter) + 1) / scale
        if tall < 5 and name not in "+-<>":
            bad.append(f"{name}: only {tall:.1f} game pixels tall")
        # a free line between the letter and the rim above and below
        for edge in (range(w), range(w * (h - 1), w * h)):
            step = w if edge.start == 0 else -w
            free = any(all(contrast(px[i + k * step], ground) < 1.6 for i in edge if abs(i % w - w / 2) < w / 2 - 3 * scale)
                       for k in range(int(0.6 * scale), int(2.6 * scale)))
            if name not in GROUND and name not in SHAPE and not free:
                bad.append(f"{name}: the letters touch the rim")
    names = list(got)
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            if got[a][:2] == got[b][:2]:
                differ = sum(contrast(p, q) > 2 or turned(hue(p), hue(q)) > 30 and max(p[:3]) - min(p[:3]) > 60 for p, q in zip(got[a][2], got[b][2]))
                if differ < 2 * scale * scale:
                    bad.append(f"{a} and {b} look alike ({differ} pixels)")
    return bad


@pytest.mark.parametrize("scale", [2, 4, 8])
def test_each_picture_can_be_read(program, scale):
    got = pictures(program, scale)
    assert len(got) == len(NAMES)
    assert faults(got, scale) == []


PLANTS = {
    "A is red": ("letter == 'A' ? green", "letter == 'A' ? red", "A: ground"),
    "a letter in the ground's colour": ("letter = white;", "letter = fill;", "apart"),
    "no rim": ("#define RIM 0.7f", "#define RIM 0.0f", "no dark rim"),
    "a thin small letter": ("7.0f - 2.0f * bold, face", "3.0f - 2.0f * bold, face", "game pixels tall"),
    "the hanging letters in the rim": ("    t->y = fminf(top, CELL", "    t->y = fmaxf(top, CELL", "touch the rim"),
    "the shapes one further": ("shape(glyph->original, cx", "shape(1, cx", "look alike"),
    "R for L": ('"L1", "L2", "R1", "R2"}, dir', '"L1", "L2", "L1", "R2"}, dir', "look alike"),
}


@pytest.mark.parametrize("name", PLANTS)
def test_planted_fault(tmp_path, name):
    old, new, said = PLANTS[name]
    art = (ROOT / "src/pc/features/glyph_art.c").read_text()
    assert art.count(old) == 1
    (tmp_path / "glyph_art.c").write_text(art.replace(old, new))
    found = faults(pictures(compile_pictures(tmp_path / "pictures", tmp_path / "glyph_art.c"), 4), 4)
    assert any(said in f for f in found), found
