"""FSR 1 over the finished picture (src/pc/features/fsr1/, src/pc/sdl/fsr1_sdl.c): the filter against AMD's own shader, and what the window
shows with the option off, on, resized, in full screen and refused. No game data; the window tests need the built SDL3 (`make pc`).
"""
import os
from pathlib import Path
import shlex
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fsr1_reference import CASES, COMMIT, picture  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
SDL = ROOT / "build/pc/sdl3/install"
REFERENCE = ROOT / "tests/data/fsr1_reference.txt"
W, H = 32, 24


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    if not (SDL / "lib/libSDL3.a").exists():
        pytest.skip("built SDL3 required (make pc)")
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    flags = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    out = tmp_path_factory.mktemp("fsr1") / "pc_fsr1"
    p = subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char",
                        "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                        "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", "tests/pc_fsr1.c", "src/pc/sdl/video.c", "src/pc/sdl/fsr1_sdl.c",
                        "src/pc/sdl/video_vk.c", "src/pc/gpu/vk/present.c",
                        "src/pc/sdl/overlay_sdl.c", "src/pc/features/overlay/overlay.c", "src/pc/features/overlay/overlay_font.c",
                        "src/pc/sdl/pad_sdl.c", "src/pc/sdl/app_identity.c", "src/pc/features/fsr1/fsr1.c",
                        "src/pc/features/options/option_table.c", "src/pc/features/input/input.c", "-Wl,--wrap=SDL_RenderPresent,--wrap=SDL_CreateTexture",
                        *flags, "-lm", "-o", out], cwd=ROOT, env=env, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return out


@pytest.fixture
def window(program, tmp_path):
    """window(scale, fit, filter, steps...): the pictures of the `show NAME` steps, and the lines of the `reason` steps."""
    write(tmp_path / "in.ppm", W, H, picture(W, H))

    def go(scale, fit, scale_filter, *steps, picture_step=("picture", "in.ppm")):
        env = dict(os.environ, SDL_RENDER_DRIVER="software", ASAN_OPTIONS="detect_leaks=0")
        p = subprocess.run([program, "window", str(scale), fit, scale_filter, *map(str, (*picture_step, *steps))], cwd=tmp_path, env=env,
                           capture_output=True, text=True, timeout=120)
        assert p.returncode == 0, p.stdout + p.stderr
        go.err = p.stderr
        shown = [str(steps[i + 1]) for i, step in enumerate(steps) if step == "show"]
        return [read(tmp_path / name) for name in shown], p.stdout.splitlines()

    go.path = tmp_path
    return go


@pytest.fixture
def enlarge(program, tmp_path):
    def go(w, h, rgb, out_w, out_h):
        write(tmp_path / "small.ppm", w, h, rgb)
        subprocess.run([program, "filter", "small.ppm", str(out_w), str(out_h), "large.ppm"], cwd=tmp_path, check=True, timeout=120)
        got = read(tmp_path / "large.ppm")
        assert got[:2] == (out_w, out_h)
        return got[2]
    return go


def write(path, w, h, rgb):
    path.write_bytes(b"P6 %d %d 255\n" % (w, h) + rgb)


def read(path):
    head, rgb = path.read_bytes().split(b"\n", 1)
    w, h = map(int, head.split()[1:3])
    assert len(rgb) == w * h * 3
    return w, h, rgb


def nearest(w, h, rgb, out_w, out_h):
    return b"".join(rgb[at:at + 3] for y in range(out_h) for x in range(out_w)
                    for at in [((2 * y + 1) * h // (2 * out_h) * w + (2 * x + 1) * w // (2 * out_w)) * 3])


def placed(inner_w, inner_h, inner, out_w, out_h):
    """The picture in the middle of a black window."""
    left, top = (out_w - inner_w) // 2, (out_h - inner_h) // 2
    out = bytearray(out_w * out_h * 3)
    for y in range(inner_h):
        at = ((top + y) * out_w + left) * 3
        out[at:at + inner_w * 3] = inner[y * inner_w * 3:(y + 1) * inner_w * 3]
    return out_w, out_h, bytes(out)


def references():
    lines = REFERENCE.read_text().splitlines()
    assert COMMIT in lines[0]
    at, cases = 1, {}
    while at < len(lines):
        case = tuple(map(int, lines[at].split()))
        cases[case] = bytes.fromhex("".join(lines[at + 1:at + 1 + case[3]]))
        at += 1 + case[3]
    return cases


@pytest.mark.parametrize("case", CASES)
def test_the_filter_gives_what_the_original_shader_gives(enlarge, case):
    want = references()[case]
    got = enlarge(*case[:2], picture(*case[:2]), *case[2:])
    assert len(got) == len(want)
    # the port adds up in another order: one step of 255 where a value sits on the rounding edge
    off = [abs(a - b) for a, b in zip(got, want)]
    assert max(off) <= 1 and sum(off) <= len(off) // 100, (max(off), sum(off))


def test_a_flat_picture_stays_flat(enlarge):
    for colour in ((0, 0, 0), (255, 255, 255), (12, 200, 99)):
        got = enlarge(8, 6, bytes(colour) * 48, 37, 29)
        assert max(abs(a - b) for a, b in zip(got, bytes(colour) * (37 * 29))) <= 1


def test_off_shows_the_plain_picture(window):
    steps = ("show", "a", "upscaler", "fsr1", "show", "b", "upscaler", "off", "show", "c")
    (first, on, off), _ = window(1, "4:3", "nearest", *steps)
    assert first == placed(320, 240, nearest(W, H, picture(W, H), 320, 240), 320, 240)
    assert on != first and off == first


@pytest.mark.parametrize("fit,size,inner", [
    ("4:3", (320, 240), (320, 240)), ("4:3", (501, 240), (320, 240)), ("4:3", (320, 301), (320, 240)),
    ("integer", (333, 250), (320, 240)), ("stretch", (401, 233), (401, 233)),
])
@pytest.mark.parametrize("scale_filter", ["nearest", "linear"])
def test_on_shows_the_filter_s_pixels_one_to_one(window, enlarge, fit, size, inner, scale_filter):
    (shown,), _ = window(1, fit, scale_filter, "upscaler", "fsr1", "size", *size, "show", "a")
    assert shown == placed(*inner, enlarge(W, H, picture(W, H), *inner), *size)


def test_resize_full_screen_and_a_new_picture(window, enlarge):
    other = bytes(255 - b for b in picture(20, 15))
    write(window.path / "other.ppm", 20, 15, other)
    shown, _ = window(1, "4:3", "nearest", "upscaler", "fsr1", "show", "a", "size", 640, 480, "show", "b", "show", "c", "fullscreen", 1, "show", "d",
                      "fullscreen", 0, "show", "e", "picture", "other.ppm", "show", "f", "size", 20, 15, "show", "g")
    a, b, c, d, e, f, g = shown
    assert a == (320, 240, enlarge(W, H, picture(W, H), 320, 240))
    assert b == c == e == (640, 480, enlarge(W, H, picture(W, H), 640, 480))
    assert d[0] > 640 and d[0] * 3 == d[1] * 4 and d == (*d[:2], enlarge(W, H, picture(W, H), *d[:2]))
    assert f == (640, 480, enlarge(20, 15, other, 640, 480))
    assert g == (20, 15, other)  # nothing to enlarge: the plain picture


def test_refused_at_a_size_it_says_why_and_tries_again_at_another(window, enlarge):
    (plain, back), said = window(1, "4:3", "nearest", "upscaler", "fsr1", "size", 384, 288, "fail", 1, "reason", "show", "a", "reason",
                                 "size", 480, 360, "fail", 0, "show", "b", "reason")
    assert plain == (384, 288, nearest(W, H, picture(W, H), 384, 288))
    assert back == (480, 360, enlarge(W, H, picture(W, H), 480, 360))
    assert said == ["1 -", "0 Not possible at this window size", "1 -"]
    assert window.err.count("FSR 1 is off at 384x288: injected: too large") == 1
