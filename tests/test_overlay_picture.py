"""The overlay's quick way for one clear or opaque texel changes no pixel (src/pc/features/overlay/overlay.c, draw_picture): every pixel
against the plain average, in tests/pc_overlay_picture.c. No game data and no build needed; make pc-vk-passtime judges the time."""
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/pc/features/overlay/overlay.c"


def run(tmp_path, source=None):
    overlay = SOURCE
    if source is not None:
        overlay = tmp_path / "overlay.c"
        overlay.write_text(source)
    program = tmp_path / "picture"
    p = subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-Iinclude",
                        "-Isrc/pc/runtime", "-Isrc/pc", "-Isrc/pc/features/overlay", "tests/pc_overlay_picture.c", str(overlay), "-lm",
                        "-o", str(program)], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return subprocess.run([program], capture_output=True, text=True, timeout=300)


def test_every_pixel_is_the_average(tmp_path):
    p = run(tmp_path)
    assert p.returncode == 0 and p.stdout.endswith("pc-overlay-picture: PASS\n"), p.stdout + p.stderr
    words = p.stdout.split()
    assert words[0::2][:3] == ["clear", "whole", "between"] and min(map(int, words[1:6:2])) > 100_000, p.stdout   # each kind was there


# what a wrong quick way looks like; each must be found by the program's own comparison
FAULTS = {
    "a faint texel taken as clear": ("p[3] == 0)", "p[3] < 3)"),
    "a faded colour drawn whole": ("p[3] == 255 && color.a == 255", "p[3] == 255"),
    "a half clear texel drawn whole": ("p != NULL && p[3] == 255 && color.a", "p != NULL && color.a"),
    "neighbours that differ": ("|| memcmp(p, first, 4) != 0", ""),
    "one level too low": ("color.g + 255u) / 510u", "color.g) / 510u"),
    "the colour left out": ("2u * p[2] * color.b", "2u * p[2] * 255u"),
    "opaque a little less": ("rgba[3] = 255;\n            } else {", "rgba[3] = 254;\n            } else {"),
    "the texel beside": ("const float x0 = (float)x * sx;", "const float x0 = (float)x * sx + 1.0f;"),
}


@pytest.mark.parametrize("name", FAULTS)
def test_a_wrong_quick_way_is_found(tmp_path, name):
    good, bad = FAULTS[name]
    text = SOURCE.read_text()
    assert text.count(good) == 1
    p = run(tmp_path, text.replace(good, bad))
    assert p.returncode == 1 and ", the average " in p.stdout and "PASS" not in p.stdout, p.stdout + p.stderr
