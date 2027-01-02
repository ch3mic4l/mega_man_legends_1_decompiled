"""The sharp button pictures themselves: their place in the cell, their colours and how far letter and ground are apart."""
import colorsys
import os
from pathlib import Path
import struct
import subprocess
import zlib

import numpy as np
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
    """relative luminance (WCAG 2) of an array of colours"""
    v = np.asarray(p, float)[..., :3]
    return np.where(v <= 10, v / 3294.6, ((v / 255 + 0.055) / 1.055) ** 2.4) @ (0.2126, 0.7152, 0.0722)


def contrast(p, q):
    a, b = luma(p), luma(q)
    return (np.maximum(a, b) + 0.05) / (np.minimum(a, b) + 0.05)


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
# Where each shape has ink and where not, in the game's pixels from the middle of the cell.
FORM = {
    "circle": ([(0, -2.7), (2.7, 0), (0, 2.7), (-2.7, 0)], [(0, 0), (2.9, 2.9), (-2.9, -2.9), (2.9, -2.9)]),
    "triangle": ([(0, -2.9), (0, 1.9), (-2.6, 1.7), (2.6, 1.7)], [(0, 0), (-2.5, -2.5), (2.5, -2.5)]),
    "cross": ([(0, 0), (2.1, 2.1), (-2.1, -2.1), (2.1, -2.1), (-2.1, 2.1)], [(0, -2.5), (2.5, 0), (0, 2.5), (-2.5, 0)]),
    "square": ([(2.2, 0), (0, -2.2), (2.4, 2.4), (-2.4, -2.4), (2.4, -2.4)], [(0, 0), (3.4, 0), (0, -3.4)]),
}


def colour(p):
    return np.ptp(np.asarray(p, int)[..., :3], axis=-1)


def hue(p):
    return colorsys.rgb_to_hsv(*(int(v) / 255 for v in p[:3]))[0] * 360


def turned(a, b):
    return abs((a - b + 180) % 360 - 180)


def faults(got, scale):
    """Every way a picture is not what the eye needs; [] is a good set."""
    bad, pictures = [], {n: np.array(px, np.uint8).reshape(h, w, 4) for n, (w, h, px) in got.items()}
    for name, px in pictures.items():
        h, w = px.shape[:2]
        whole = px[..., 3] == 255
        if px[[0, 0, -1, -1], [0, -1, 0, -1], 3].any() or whole.mean() < 0.6:
            bad.append(f"{name}: no rounded picture that fills its cell")
            continue
        # The rim: the outermost whole pixel of the middle row. The ground: in the middle column between the rim and the letter's top.
        rim, ground = px[h // 2, np.flatnonzero(whole[h // 2])[0]], px[int(1.6 * scale), w // 2]
        y, x = np.mgrid[:h, :w] + 0.5
        inside = whole & (np.hypot(x - w / 2, y - h / 2) < 4.6 * scale if name in GROUND or name in SHAPE else
                          (np.minimum(x, w - x) > 1.15 * scale) & (np.minimum(y, h - y) > 1.3 * scale)
                          & (np.minimum(x, w - x) + np.minimum(y, h - y) > 3.6 * scale))      # the rim's round corners are no ink
        marks = px[inside]
        if name in SHAPE:
            ink = marks[colour(marks).argmax()]
            if luma(rim) < 0.5 or luma(ground) > 0.05 or colour(ink) < 90:
                bad.append(f"{name}: not a dark button in a light ring with a coloured shape")
                continue
            if turned(hue(ink), SHAPE[name]) > 15:
                bad.append(f"{name}: hue {hue(ink):.0f}")
        else:
            ink = marks[contrast(marks, ground).argmax()]
            if luma(rim) > 0.08:
                bad.append(f"{name}: no dark rim")
            if name in GROUND and (turned(hue(ground), GROUND[name]) > 15 or colour(ground) < 90):
                bad.append(f"{name}: ground of hue {hue(ground):.0f}")
            if name not in GROUND and luma(ground) < 0.8:
                bad.append(f"{name}: no light cap")
        apart = contrast(ink, ground)
        if apart < 4:
            bad.append(f"{name}: letter and ground only {apart:.1f} apart")
            continue
        inked = inside & (contrast(px, ground) > apart ** 0.5)      # nearer to the ink than to the ground
        rows = np.flatnonzero(inked.any(axis=1))
        tall = (rows[-1] - rows[0] + 1) / scale
        if tall < 5 and name not in ("+", "-", "<", ">"):
            bad.append(f"{name}: only {tall:.1f} game pixels tall")
        if name in SHAPE:
            for wanted, points in zip((True, False), FORM[name]):
                if any(inked[int((6 + dy) * scale), int((6 + dx) * scale)] != wanted for dx, dy in points):
                    bad.append(f"{name}: not its shape")
        elif name not in GROUND:
            # a free line between the letters and the rim above and below
            free = (contrast(px, ground) < 1.6)[:, abs(x[0] - w / 2) < w / 2 - 3 * scale].all(axis=1)
            at = slice(int(0.6 * scale), int(2.6 * scale))
            if not free[at].any() or not free[::-1][at].any():
                bad.append(f"{name}: the letters touch the rim")
    names = list(pictures)
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            p, q = pictures[a], pictures[b]
            if p.shape == q.shape:
                differ = int(((contrast(p, q) > 2) | (abs(p[..., :3].astype(int) - q[..., :3]).max(axis=-1) > 60)).sum())
                if differ < 2 * scale * scale:
                    bad.append(f"{a} and {b} look alike ({differ} pixels)")
    return bad


@pytest.mark.parametrize("scale", [2, 4, 8])
def test_each_picture_can_be_read(program, scale):
    got = pictures(program, scale)
    assert len(got) == len(NAMES)
    assert faults(got, scale) == []


PLANTS = {
    "A is red": ("letter == 'A' ? green : letter == 'B' ? red", "letter == 'A' ? red : letter == 'B' ? green", "A: ground"),
    "a letter in the ground's colour": ("letter = white;", "letter = fill, (void)white;", "A: letter and ground"),
    "no rim": ("#define RIM 0.7f", "#define RIM 0.0f", "no dark rim"),
    "a thin small letter": ("7.0f - 2.0f * bold, face", "3.0f - 2.0f * bold, face", "game pixels tall"),
    "the hanging letters in the rim": ("    t->y = fminf(top, CELL", "    t->y = fmaxf(top, CELL", "touch the rim"),
    "every shape a triangle": ("shape(glyph->original, cx", "shape(1, cx", "circle: not its shape"),
    "circle and square changed": ("shape(glyph->original, cx", "shape(glyph->original ^ (glyph->original % 3 ? 0 : 3), cx", "square: not its shape"),
    "a cap's letters in its ground's colour": ("fill = light, letter = dark;", "fill = light, letter = light;", "LB: letter and ground"),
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


# --- the Options screen's own pictures (its heading, the Button pictures row, the Key bindings page) ---

SCREEN = ROOT / "src/pc/features/options/options_screen.c"


def option_icons(folder, text):
    copy = folder / "features/options/options_screen.c"         # found before the tree's own
    copy.parent.mkdir(parents=True)
    copy.write_text(text)
    p = subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-Wno-unused", "-DVERSION_PC", "-funsigned-char",
                        "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-iquote", str(folder), "-iquote", "src/pc/features/options",
                        "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "tests/pc_option_icons.c", "src/pc/features/glyph_art.c",
                        "src/pc/features/overlay/overlay_font.c", "-lm", "-o", str(folder / "icons")], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return subprocess.run([folder / "icons"], capture_output=True, text=True)


def test_the_options_screen_has_the_sharp_pictures(tmp_path):
    p = option_icons(tmp_path, SCREEN.read_text())
    assert (p.returncode, p.stdout) == (0, "pc-option-icons: PASS\n"), p.stderr


@pytest.mark.parametrize("line, fault, seen", [
    ("        sharp_icons(&made, order, version);\n", "", "shapes.w == 384"),                                   # the coarse cells, as before
    ("    if (pc_glyph_shown(0) == NULL) return;\n", "", None),                                           # off: no picture to draw, the program falls
    (" || pictures != pc_glyph_changes()", "", "shapes.w == 384"),                                              # the option went on and nobody looked
    ("pc_glyph_shown(CODE_L2 - CODE_CIRCLE)", "pc_glyph_shown(CODE_R2 - CODE_CIRCLE)", "memcmp(p->rgba, want"),
    ("sharp_icon(shapes, 4, i, pc_glyph_shown(button))", "sharp_icon(shapes, 4, i, pc_glyph_shown(i))", "ground(&i->shapes, 0) == 'Y'"),
    (".original = button}", ".original = i}", "pixels_of(&i->own[k]"),
], ids=["cells", "off", "no look", "L2", "order", "own"])
def test_planted_fault_of_the_options_screen(tmp_path, line, fault, seen):
    text = SCREEN.read_text()
    assert text.count(line) == 1
    p = option_icons(tmp_path, text.replace(line, fault))
    assert p.returncode != 0 and (seen is None or f"{seen}" in p.stderr), (p.returncode, p.stderr)
