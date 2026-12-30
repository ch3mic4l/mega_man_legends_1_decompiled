"""The 2.0 overlay layer (src/pc/features/overlay/, src/pc/sdl/overlay_sdl.c; docs/pc-port/video.md, "Overlay layer").

The picture test draws the developer test card with the real presenter on SDL's dummy driver, at two window sizes in each fit mode, and
checks the window's pixels against positions worked out here. The window tests check a message window's inside: the game's operation over
five backgrounds, and a window of the running game against ours over the same picture. The game test runs the real boot with the card on
and off. Needs `make pc`; the two that run the game need the disc. MML_OVERLAY_SHOTS=DIR keeps the pictures (those of the running game's
window are game data: keep DIR out of the repository). MML_VK_TEST=1 makes a missing Vulkan driver a failure instead of a skip.
"""
from concurrent.futures import ThreadPoolExecutor
import math
import os
from pathlib import Path
import random
import re
import shlex
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/pc"
SDL = BUILD / "sdl3/install"
DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
EDGES = (200, 100, 200, 100, 50, 150, 50, 150, 200, 200, 50, 50, 100, 100, 150, 150)
FITS = {"4:3": 0, "integer": 1, "stretch": 2}     # PcUserFit
SIZES = [(640, 480), (1000, 600)]
BACK = (40, 80, 120)                              # pc_overlay.c's flat game picture
WINDOW = (0x40, 0x60, 0xC0, 0x20, 0x20, 0x80)     # pc_overlay.c's window colours: added, taken
# the text codes of the title's letters, read off a picture of the game's page (not taken from overlay_font.c)
CODES = {"O": 35, "v": 70, "e": 52, "r": 66, "l": 59, "a": 48, "y": 73, "0": 0, "1": 1, "2": 2, "3": 3, ":": 19}
DUMMY = {**os.environ, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software"}

pytestmark = pytest.mark.skipif(not (SDL / "lib/libSDL3.a").exists(), reason="built SDL3 required (make pc)")


def sdl_libs():
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL / "lib/pkgconfig"))
    return subprocess.check_output(["pkg-config", "--static", "--libs", "sdl3"], env=env, text=True).strip()


def build(command):
    p = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0, p.stdout + p.stderr


def build_program(source, out, wraps):
    build(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-no-pie", "-ffunction-sections",
           "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", f"-I{SDL}/include",
           source, "build/pc/libpcsdl.a", "build/pc/obj/src/pc/game/user_config.o", "build/pc/obj/src/pc/game/user_paths.o",
           "build/pc/libpcrt.a", *[f"-Wl,--wrap={w}" for w in wraps], *shlex.split(sdl_libs()), "-lm", "-o", str(out)])
    return out


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    return build_program("tests/pc_overlay.c", tmp_path_factory.mktemp("overlay") / "overlay",
                         ["SDL_CreateTexture", "SDL_DestroyTexture", "SDL_RenderTexture", "SDL_SetRenderLogicalPresentation", "SDL_RenderPresent",
                          "pc_overlay_item_draw"])


@pytest.fixture(scope="module")
def window_program(tmp_path_factory):
    return build_program("tests/pc_overlay_window.c", tmp_path_factory.mktemp("window") / "window",
                         ["SDL_RenderReadPixels", "SDL_RenderFillRect", "SDL_RenderPresent"])


def shots(tmp_path, name):
    out = Path(os.environ["MML_OVERLAY_SHOTS"]) / name if "MML_OVERLAY_SHOTS" in os.environ else tmp_path
    out.mkdir(parents=True, exist_ok=True)
    return out


class Picture:
    def __init__(self, path):
        data = path.read_bytes()
        head = re.match(rb"P6\n(\d+) (\d+)\n255\n", data)
        self.w, self.h = int(head[1]), int(head[2])
        self.data = data[head.end():]
        assert len(self.data) == self.w * self.h * 3

    def at(self, x, y):
        i = (int(y) * self.w + int(x)) * 3
        return tuple(self.data[i:i + 3])


def shown(fit, w, h):
    """Where the 320x240 picture lies in a w x h window: x, y, w, h."""
    if fit == "stretch":
        return 0, 0, w, h
    scale = min(w / 320, h / 240)
    if fit == "integer":
        scale = math.floor(scale)
    pw, ph = round(320 * scale), round(240 * scale)
    return (w - pw) // 2, (h - ph) // 2, pw, ph


def near(got, want, by=2):
    return all(abs(g - w) <= by for g, w in zip(got, want))


def blend(color, alpha):
    return tuple(c * alpha / 255 + b * (1 - alpha / 255) for c, b in zip(color, BACK))


def wide(v):
    return v << 3 | v >> 2                       # a 5-bit colour as the picture has it


def game_inside(back, colours):
    """What the game's two flat quads make of a pixel: B - taken, not below 0, then half of that plus `added`, on 5 bits."""
    return tuple(wide((max((b >> 3) - (t >> 3), 0) + (a >> 3)) >> 1) for b, a, t in zip(back, colours[:3], colours[3:]))


def run_card(program, tmp_path, fit, size):
    out = shots(tmp_path, f"{fit.replace(':', '')}-{size[0]}x{size[1]}")
    p = subprocess.run([str(program), str(out), str(FITS[fit]), *map(str, size)], cwd=ROOT, env=DUMMY, capture_output=True, text=True, timeout=60)
    assert p.returncode == 0 and "pc-overlay: PASS" in p.stdout, p.stdout + p.stderr
    assert "overlay is incomplete" not in p.stderr
    counts = {line.split()[0]: {k: int(v) for k, v in (f.split("=") for f in line.split()[1:])}
              for line in p.stdout.splitlines() if "=" in line and "SDL" not in line}
    return out, counts


@pytest.mark.parametrize("size", SIZES, ids=lambda s: f"{s[0]}x{s[1]}")
@pytest.mark.parametrize("fit", FITS)
def test_card_picture(program, tmp_path, fit, size):
    out, counts = run_card(program, tmp_path, fit, size)
    off, card = Picture(out / "off.ppm"), Picture(out / "card.ppm")
    assert (card.w, card.h) == size
    x0, y0, w, h = shown(fit, *size)
    right, bottom = x0 + w, y0 + h
    # the picture itself: where this test thinks it is
    assert off.at(x0, y0) == off.at(right - 1, bottom - 1) == BACK
    assert x0 == 0 or off.at(x0 - 1, y0) == off.at(right, y0) == (0, 0, 0)
    assert y0 == 0 or off.at(x0, y0 - 1) == off.at(x0, bottom) == (0, 0, 0)

    def px(f):
        return math.floor(f * h + 0.5)

    unit = px(0.1) // 12                         # one of the font's pixels in the title; whole at these sizes
    assert unit * 12 == px(0.1)
    title = "Overlay 0:12:34"
    pens = [0]
    for c in title[:-1]:
        pens.append(pens[-1] + (4 if c == " " else 9))
    m = px(0.05)
    items = {
        "text": (x0 + m, y0 + m, (pens[-1] + max(counts["four"]["step"], counts["four"]["ink"])) * unit, 12 * unit),
        "picture": (right - m - px(0.1), y0 + m, px(0.1), px(0.1)),
        "window": (x0 + m, bottom - m - px(0.2), px(0.55), px(0.2)),
        "ring": (right - m - px(0.2), bottom - m - px(0.2), px(0.2), px(0.2)),
        "panel": (x0 + (w - px(0.2)) // 2, y0 + (h - px(0.2)) // 2, px(0.2), px(0.2)),
    }
    # nothing outside the items changes, and every item's box is reached on all four sides (one pixel of smoothing allowed)
    seen = {name: [10 ** 9, 10 ** 9, -1, -1] for name in items}
    for y in range(card.h):
        row = slice(y * card.w * 3, (y + 1) * card.w * 3)
        if off.data[row] == card.data[row]:
            continue
        for x in range(card.w):
            if off.at(x, y) != card.at(x, y):
                name = next((n for n, (ix, iy, iw, ih) in items.items() if ix <= x < ix + iw and iy <= y < iy + ih), None)
                assert name, f"pixel {x},{y} changed outside every item"
                s = seen[name]
                s[:] = min(s[0], x), min(s[1], y), max(s[2], x), max(s[3], y)
    for name, (ix, iy, iw, ih) in items.items():
        s = seen[name]
        slack = 1 if name != "text" else 4 * unit    # the page's letters leave the lowest rows free
        assert s[0] - ix <= slack and s[1] - iy <= slack and ix + iw - 1 - s[2] <= slack and iy + ih - 1 - s[3] <= slack, (name, s, items[name])

    # text: every pixel of the made-up page's letters, which show their own text code (pc_overlay.c, test_font)
    ix, iy, _, _ = items["text"]
    for c, pen in zip(title, pens):
        if c in " 4":
            continue
        for ty in range(12):
            for tx in range(9):
                want = BACK if tx == 8 or ty >= 10 else (255, 255, 255) if CODES[c] >> tx & 1 else (255, 0, 0)
                for dx, dy in ((0, 0), (unit - 1, unit - 1)):
                    assert card.at(ix + (pen + tx) * unit + dx, iy + ty * unit + dy) == want, (c, tx, ty)
    # the letter the page lacks: our own, in the page's first colour, its foot on the line of the others
    inked = [(tx, ty) for ty in range(12) for tx in range(12) if card.at(ix + (pens[-1] + tx) * unit, iy + ty * unit) == (255, 255, 255)]
    assert len(inked) >= 15 and len({x for x, _ in inked}) >= 5 and len({y for _, y in inked}) >= 7, inked
    # picture: a 2x2 checker, enlarged without smoothing
    ix, iy, iw, ih = items["picture"]
    for fx, fy, want in [(.25, .25, (255, 0, 0)), (.75, .25, (0, 0, 255)), (.25, .75, (0, 0, 255)), (.75, .75, (255, 0, 0))]:
        assert card.at(ix + fx * iw, iy + fy * ih) == want
    # window: the game's own mix with the picture inside, a frame of one game pixel, each edge shaded from corner to corner
    ix, iy, iw, ih = items["window"]
    line = px(1 / 240)
    inside = game_inside(BACK, WINDOW)
    assert card.at(ix + iw / 2, iy + ih * 0.9) == card.at(ix + line, iy + line) == card.at(ix + iw - line - 1, iy + ih - line - 1) == inside
    for x, y, grey in [(0, 0, 200), (iw - 1, 0, 100), (iw / 2, line - 1, 150), (0, ih - 1, 50), (iw - 1, ih - 1, 150), (iw / 2, ih - line, 100),
                       (0, ih / 2, 125), (line - 1, ih / 2, 125), (iw - 1, ih / 2, 125)]:
        assert near(card.at(ix + x, iy + y), (grey,) * 3, 3), (x, y, card.at(ix + x, iy + y))
    # box: three-quarters opaque, its corner rounded away
    ix, iy, iw, ih = items["panel"]
    assert near(card.at(ix + iw / 2, iy + ih * 0.9), blend((0, 32, 96), 192))
    assert card.at(ix, iy) == card.at(ix + iw - 1, iy + ih - 1) == BACK
    assert card.at(ix + iw / 2, iy + ih / 2) == (255, 255, 255)     # the dot on it
    # ring: gold clockwise from the top for three quarters, the rest the dim ring below it, the hole empty
    ix, iy, iw, ih = items["ring"]
    for turn, want in [(0.02, (255, 192, 0)), (0.25, (255, 192, 0)), (0.5, (255, 192, 0)), (0.73, (255, 192, 0)),
                       (0.77, blend((128, 128, 128), 128)), (0.98, blend((128, 128, 128), 128))]:
        r = (0.1 - 0.015) * h
        got = card.at(ix + iw / 2 + r * math.sin(turn * math.tau), iy + ih / 2 - r * math.cos(turn * math.tau))
        assert near(got, want), (turn, got)
    assert card.at(ix + iw / 2, iy + ih / 2) == BACK

    # an empty list, and a card taken away again, leave the plain picture; the unchanged card is the same picture again
    assert (out / "off.ppm").read_bytes() == (out / "empty.ppm").read_bytes() == (out / "cleared.ppm").read_bytes()
    assert (out / "card.ppm").read_bytes() == (out / "again.ppm").read_bytes()


def test_an_empty_layer_does_no_work(program, tmp_path):
    _, counts = run_card(program, tmp_path, "4:3", SIZES[0])
    idle = {"creates": 0, "destroys": 0, "textures": 1, "fits": 0, "items": 0}
    for step in ("none", "empty", "empty-after"):
        assert {k: counts[step][k] for k in idle} == idle, (step, counts[step])
        assert counts[step]["allocs"] == counts["none"]["allocs"], counts
    n = counts["card"]["items"]
    # the software renderer has no subtracting blend: the window's inside is one more texture, mixed anew for each picture
    assert n == 8 and counts["card"]["creates"] == n + 1 and counts["card"]["textures"] == n + 2
    # an unchanged card is blended again, not drawn again; clearing it frees its textures
    assert counts["card-again"]["items"] == counts["card-again"]["creates"] == 0 and counts["card-again"]["textures"] == n + 2
    assert counts["cleared"]["destroys"] == n + 1 and counts["cleared"]["textures"] == 1


def test_layers_lie_in_their_order_and_a_full_picture_loses_the_lowest(tmp_path):
    """The slots of overlay.h: the checks are in tests/pc_overlay_layers.c."""
    program = build_program("tests/pc_overlay_layers.c", tmp_path / "layers",
                            ["SDL_RenderTexture", "SDL_SetRenderLogicalPresentation", "SDL_RenderPresent", "pc_overlay_font_read"])
    p = subprocess.run([program], env=DUMMY, capture_output=True, text=True, timeout=120)
    assert p.returncode == 0 and p.stdout.splitlines() == ["pairs 10", "pc-overlay-layers: PASS"], p.stdout + p.stderr
    before, after = p.stderr.split("now too much\n")
    assert before.startswith("pc_game: video=") and before.count("\n") == 1        # the window's own line, and nothing about a full picture
    assert after == ("pc_game: the overlay is full (64 elements, 1024 letters): the end of the play timer and anything below it is left out\n")
    # once, though six pictures were too full


def ppm(path, w, h, data):
    path.write_bytes(b"P6\n%d %d\n255\n" % (w, h) + bytes(data))


def run_window(program, renderer, picture, out, scale, rect, colours, edges=EDGES):
    """Our window over the picture, through the real presenter; `rect` as the program takes it, the frame included."""
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT")}
    env.update(SDL_RENDER_DRIVER=renderer, SDL_VIDEO_DRIVER="dummy" if renderer == "software" else "offscreen")
    p = subprocess.run([str(program), str(picture), str(out), str(scale), *map(str, rect), bytes(colours).hex(), bytes(edges).hex()], cwd=ROOT,
                       env=env, capture_output=True, text=True, timeout=120)
    if f"renderer={renderer} " not in p.stderr and renderer != "software" and os.environ.get("MML_VK_TEST") != "1":
        pytest.skip(f"no {renderer} renderer here: {p.stderr[-200:]}")
    assert p.returncode == 0 and f"renderer={renderer} " in p.stderr and "overlay is incomplete" not in p.stderr, p.stdout + p.stderr
    if rect[2]:
        # the software renderer mixes what it reads back; a renderer with the blend modes draws two flat quads and reads nothing
        assert ("reads=1 fills=0" if renderer == "software" else "reads=0 fills=2") in p.stdout, p.stdout
    return Picture(out)


# Vulkan stands for the renderers with blend modes. They mix in 8 bits, where the game drops the last bit of each half: up to 4 of 255 more, and
# 1 or 2 from the rounding. One of the game's 5-bit steps is 8 or 9.
@pytest.mark.parametrize("renderer, by", [("software", 0), ("vulkan", 6)])
def test_window_inside_is_the_games(window_program, tmp_path, renderer, by):
    out = shots(tmp_path, f"backgrounds-{renderer}")
    flat = {"dark": (2, 1, 3), "bright": (31, 30, 29), "red": (28, 5, 4), "green": (6, 27, 9), "blue": (3, 8, 30)}
    # five bands of 64 columns; the lowest 32 rows hold every level of each channel in turn
    rows = [[tuple(map(wide, list(flat.values())[x // 64])) for x in range(320)] for _ in range(208)]
    rows += [[tuple(wide(x // 10) if c == y % 3 else wide(y - 208) for c in range(3)) for x in range(320)] for y in range(208, 240)]
    ppm(out / "back.ppm", 320, 240, [c for row in rows for p in row for c in p])
    for scale in (1, 3):
        for name, colours in {"test": WINDOW, "all": (255, 255, 255, 255, 255, 255), "none": (0,) * 6, "odd": (0x3F, 0x68, 0x98, 0x07, 0x48, 0x30)}.items():
            got = run_window(window_program, renderer, out / "back.ppm", out / f"window-{name}-{scale}x.ppm", scale, (4, 4, 312, 232), colours)
            assert (got.w, got.h) == (320 * scale, 240 * scale)
            worst = {}
            for y in range(240):
                for x in range(320):
                    inside = 5 <= x < 315 and 5 <= y < 235
                    if not inside and 4 <= x < 316 and 4 <= y < 236:
                        continue         # the frame
                    want = game_inside(rows[y][x], colours) if inside else rows[y][x]
                    part = "outside" if not inside else "levels" if y >= 208 else list(flat)[x // 64]
                    off = max(abs(a - b) for a, b in zip(got.at(x * scale + scale // 2, y * scale + scale // 2), want))
                    worst[part] = max(worst.get(part, 0), off)
            print(renderer, scale, name, worst)
            assert worst.pop("outside") == 0 and len(worst) == 6 and max(worst.values()) <= by, (name, worst)


WINDOW_PROBE = r'''
#include "gpu_soft.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The running game's own message windows. A window is two flat half-transparent quads over the same area, the first in mode 2 (take away), the
 * second in mode 0 (average), then the four shaded quads of its frame. Writes the 320 x 240 screen as it was before the first quad and after
 * the frame, once for each place where a window was drawn 20 times (while it opens it has another size each time; two windows can be up).
 * The screen starts at the drawing offset the quads had; the drawing area is no guide, it is the window's text alone by the next command. */
extern const unsigned char Moji_window_colours[], Moji_window_gradients[];
static u16 before[1024 * 512];
static u32 first[5], offset, step, made, quads, whole;
static const unsigned char *colours; /* the window's colour entry: 6 bytes, `added` and `taken` */
static struct { u32 key[5], hits; } place[64];

static void save(const char *what, const u16 *vram) {
    const u32 x0 = offset & 0x7FF, y0 = offset >> 11 & 0x7FF; /* GP0(E5h): 11 bits each */
    u32 x, y, i;
    char path[4096];
    FILE *f;

    snprintf(path, sizeof(path), "%s/%s-%u.ppm", getenv("WINDOW_SHOTS"), what, made);
    if ((f = fopen(path, "wb")) == NULL) {
        exit(3);
    }
    fprintf(f, "P6\n320 240\n255\n");
    for (y = y0; y < y0 + 240; y++) {
        for (x = x0; x < x0 + 320; x++) {
            for (i = 0; i < 3; i++) {
                u32 v = vram[(y & 511) * 1024 + (x & 1023)] >> 5 * i & 31;

                fputc((int)(v << 3 | v >> 2), f);
            }
        }
    }
    fclose(f);
}

static u32 rgb(const unsigned char *c) {
    return c[0] | (u32)c[1] << 8 | (u32)c[2] << 16;
}

static void on_tap(int kind, const u32 *words, u32 count, void *user) {
    GpuSoftEnv env;
    u32 mode, i;

    (void)user;
    /* the settings (E1h..E6h) and the empty second word of the game's draw-mode packets lie between the quads */
    if (kind != GPU_SOFT_TAP_GP0_CMD || words[0] >> 24 >= 0xE1 || words[0] == 0) {
        return;
    }
    gpu_soft_env(&env);
    mode = env.e[0] >> 5 & 3;
    if (step == 6) { /* the command after the frame: the whole window is drawn */
        step = 0;
        whole++;
        for (i = 0; i < 63 && place[i].hits != 0 && memcmp(place[i].key, first, sizeof(first)) != 0; i++) {
        }
        memcpy(place[i].key, first, sizeof(first));
        if (++place[i].hits == 20 && made < 12) {
            save("before", before);
            save("after", gpu_soft_vram());
            printf("WINDOW %u rect %d %d %d %d colours", made++, (s16)first[1], (s16)(first[1] >> 16), (s16)first[4], (s16)(first[4] >> 16));
            for (i = 0; i < 6; i++) {
                printf(" %u", colours[i]);
            }
            printf(" edges");
            for (i = 0; i < 16; i++) {
                printf(" %u", Moji_window_gradients[i]);
            }
            printf("\n");
        }
    }
    if (step == 0 && count == 5 && words[0] >> 24 == 0x2A && mode == 2) {
        for (i = 0; i < 2 && (words[0] & 0xFFFFFF) != rgb(Moji_window_colours + 6 * i + 3); i++) {
        }
        if (i < 2) {
            quads++;
            colours = Moji_window_colours + 6 * i;
            memcpy(before, gpu_soft_vram(), sizeof(before));
            memcpy(first, words, sizeof(first));
            offset = env.e[4];
            step = 1;
        }
    } else if (step == 1) {
        step = count == 5 && words[0] == (0x2A000000 | rgb(colours)) && mode == 0 && memcmp(words + 1, first + 1, 16) == 0 ? 2 : 0;
    } else if (step >= 2) {
        step = words[0] >> 24 == 0x38 ? step + 1 : 0;
    }
}

static void end(void) {
    printf("QUADS first %u whole windows %u saved %u\n", quads, whole, made);
}

void __real_gpu_soft_install(void);
void __wrap_gpu_soft_install(void) {
    __real_gpu_soft_install();
    gpu_soft_set_tap(on_tap, NULL);
    atexit(end);
}
'''


def test_a_window_of_the_game_and_ours(window_program, tmp_path):
    """A replay (New Game into the first ruin, with its message windows): each of the game's windows against ours over the same picture."""
    game = build_game(tmp_path, WINDOW_PROBE, ["gpu_soft_install"])
    out = shots(tmp_path, "game-window")
    press, frames = os.environ.get("MML_OVERLAY_ROUTE", "config/pc_play_area2.press:2400").split(":")
    # without a window the game has no GPU at all; --perf-log gives it the software one, unpaced (docs/playing.md, "Performance")
    log = BUILD / "overlay-window-perf.csv"
    p = subprocess.run([str(game), "--chd", str(DISC), "--no-card1", "--no-card2", "--no-audio", "--perf-log", str(log), "--press-file", press,
                        "--frames", frames], cwd=ROOT, env={**DUMMY, "WINDOW_SHOTS": str(out)}, capture_output=True, text=True, timeout=900)
    log.unlink(missing_ok=True)
    assert p.returncode == 0, (p.returncode, p.stdout[-500:], p.stderr[-500:])
    seen = [line.split() for line in p.stdout.splitlines() if line.startswith("WINDOW ")]
    quads = [line for line in p.stdout.splitlines() if line.startswith("QUADS ")]
    assert quads, "the probe was never installed"
    assert seen, quads
    compared = 0
    for f in seen:
        n, (x0, y0, x1, y1), colours, edges = f[1], map(int, f[3:7]), list(map(int, f[8:14])), list(map(int, f[15:31]))
        before, after = Picture(out / f"before-{n}.ppm"), Picture(out / f"after-{n}.ppm")
        rect = (x0 - 1, y0 - 1, x1 - x0 + 2, y1 - y0 + 2)
        for renderer in ("software", "vulkan"):
            try:
                ours = run_window(window_program, renderer, out / f"before-{n}.ppm", out / f"ours-{renderer}-{n}.ppm", 1, rect, colours, edges)
            except pytest.skip.Exception as why:
                print(why)
                continue
            assert (ours.w, ours.h) == (after.w, after.h)
            worst = backs = 0
            seen_backs = set()
            for y in range(max(y0, 0), min(y1, after.h)):
                for x in range(max(x0, 0), min(x1, after.w)):
                    seen_backs.add(before.at(x, y))
                    worst = max(worst, *(abs(a - b) for a, b in zip(ours.at(x, y), after.at(x, y))))
            backs = len(seen_backs)
            print(f"window {n} {rect} {renderer}: {(x1 - x0) * (y1 - y0)} pixels inside over {backs} colours, worst difference {worst} of 255")
            assert worst <= (0 if renderer == "software" else 6)
            compared += renderer == "software" and backs >= 20
    assert compared, "no window over a real picture"


PROBE = r'''
#include "display.h"
#include "gpu_soft.h"
#include "png.h"
#include "video.h"
#include <stdio.h>
#include <stdlib.h>

extern u8 ps1ram[];
extern const u8 Moji_digit_glyphs[]; /* the game's own text codes of 0 to 9 */
static u32 items;
static const PcOverlayFont *card_font;
void __real_pc_overlay_test_card(PcOverlay *o, const PcOverlayFont *font);
void __wrap_pc_overlay_test_card(PcOverlay *o, const PcOverlayFont *font) {
    card_font = font;
    __real_pc_overlay_test_card(o, font);
}
void __real_pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba);
void __wrap_pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba) {
    items++;
    __real_pc_overlay_item_draw(look, shown_h, w, h, rgba);
}
/* every present is the real one; the running CRC covers the VRAM of all of them */
int __real_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u32 count, vram, pictures;
    int r = __real_pc_video_present(v, rgb, w, h, err, n);
    vram = pc_png_crc32(vram, (const u8 *)gpu_soft_vram(), 1024 * 512 * 2);
    pictures = pc_png_crc32(pictures, rgb, (size_t)w * h * 3);
    if (++count == 700) {
        int i, digits = 0;

        for (i = 0; i < 10; i++) {
            digits += pc_overlay_text_code((char)('0' + i)) == Moji_digit_glyphs[i];
        }
        printf("font from_game=%d digits=%d\n", card_font != NULL && card_font->from_game, digits);
        printf("items %u\nstate vram=%08x ram=%08x pictures=%08x\n", items, vram, pc_png_crc32(0, ps1ram, 0x200000), pictures);
        fflush(stdout);
        _Exit(0);
    }
    return r;
}
'''


def compile_probe(source, tmp_path):
    """The C file SOURCE compiled as the built pc_game's frontend.c is: (the object, frontend.o, the build's command lines)."""
    commands = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_game"], cwd=ROOT,
                              capture_output=True, text=True, timeout=60)
    assert commands.returncode == 0, commands.stderr
    lines = commands.stdout.splitlines()
    front = "build/pc/obj/src/pc/game/frontend.o"
    obj = tmp_path / "probe.o"
    cc = shlex.split(next(line for line in lines if f"-o {front}" in line))
    cc[cc.index("src/pc/game/frontend.c")] = str(source)
    cc[cc.index("-o") + 1] = str(obj)
    at = cc.index("-MF")        # without ninja's -MMD -MF: beside them gcc adds nothing to DEPENDENCIES_OUTPUT, the list `make pc-vk-compile` reads
    del cc[at:at + 2]
    cc.remove("-MMD")
    build([*cc, "-Isrc/pc/game", f"-I{SDL}/include"])
    return obj, front, lines


def build_game(tmp_path, probe, wraps):
    """pc_game linked once more with `probe` and its wrapped functions; skips without `make pc` or the disc."""
    if not (BUILD / "pc_game").is_file() or not DISC.is_file():
        pytest.skip("make pc and the disc first")
    source, game = tmp_path / "probe.c", tmp_path / "probe"
    source.write_text(probe)
    obj, front, lines = compile_probe(source, tmp_path)
    pkg = "$(PKG_CONFIG_PATH=build/pc/sdl3/install/lib/pkgconfig pkg-config --static --libs sdl3)"
    assert pkg in lines[-1]
    link = shlex.split(lines[-1].replace(pkg, sdl_libs()))
    link[link.index("-o") + 1] = str(game)
    link.insert(link.index(front), str(obj))
    build([*link, *[f"-Wl,--wrap={w}" for w in wraps]])
    return game


def test_the_card_changes_no_game_state(tmp_path):
    game = build_game(tmp_path, PROBE, ["pc_video_present", "pc_overlay_item_draw", "pc_overlay_test_card"])
    # both at once: each is paced to 60 pictures a second
    runs = [subprocess.Popen([str(game), "--chd", str(DISC), "--window", "--no-card1", "--no-audio", *card], cwd=ROOT, env=DUMMY,
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True) for card in ([], ["--overlay-test-card"])]
    results = []
    for p in runs:
        out, err = p.communicate(timeout=200)
        assert p.returncode == 0, (p.returncode, out[-500:], err[-500:])
        results.append([next(line for line in out.splitlines() if line.startswith(kind)) for kind in ("font ", "items ", "state ")])
    (_, off_items, off_state), (font, on_items, on_state) = results
    print(off_state, "|", on_items)
    assert off_items == "items 0" and int(on_items.split()[1]) >= 8
    assert off_state == on_state
    # the card shows the letters the game itself loaded, and our text codes for the digits are the game's
    assert font == "font from_game=1 digits=10"


def test_the_card_needs_the_window():
    if not (BUILD / "pc_game").is_file():
        pytest.skip("make pc first")
    p = subprocess.run([str(BUILD / "pc_game"), "--overlay-test-card"], cwd=ROOT, capture_output=True, text=True, timeout=30)
    assert p.returncode == 2 and "--overlay-test-card needs --window" in p.stderr


def test_timer_display(tmp_path):
    binary = tmp_path / "timer"
    build(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char",
           "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime", "tests/pc_timer_display.c",
           "src/pc/features/timer_display.c", "src/pc/features/play_timer.c", "src/pc/card/mcd.c",
           "src/pc/features/overlay/overlay.c", "-lm", "-o", str(binary)])
    subprocess.run([binary], check=True)


# Keep the scripted pad and virtual clock. Open the actual window in the frontend
# and present sampled passes without waiting for wall time between samples.
TIMER_PROBE = r'''
#include "frontend.h"
#include "hooks.h"
#include "png.h"
#include "video.h"
#include "cardwork.h"
#include "mojislot.h"
#include <SDL3/SDL.h>
#include <string.h>
#include <stdlib.h>
extern ScreenWork Card_screen_work;
extern MojiSlot Moji_work[];
extern u8 Game_work[];
static const PcOverlay *layer;
static int start_passes;        /* the tops in a row that found the game in START's own steps */

void __real_pc_hook_frame(void);
void __wrap_pc_hook_frame(void) {
    start_passes = Game_work[0] == 4 && Game_work[1] == 2 ? start_passes + 1 : 0;
    __real_pc_hook_frame();
}

int __wrap_pc_frontend_wanted(const PcFrontendOptions *o) { (void)o; return 1; }
PcFrontend *__real_pc_frontend_start(const PcFrontendOptions *, const char *, const PcOutName *, int, char *, size_t);
PcFrontend *__wrap_pc_frontend_start(const PcFrontendOptions *o, const char *root, const PcOutName *a, int count, char *err, size_t n) {
    PcFrontendOptions copy = *o;
    copy.window = 1;
    return __real_pc_frontend_start(&copy, root, a, count, err, n);
}
int __wrap_pc_pad_sdl_init(void) { return 0; }
void __real_pc_video_set_overlay(PcVideo *, const PcOverlay *);
void __wrap_pc_video_set_overlay(PcVideo *v, const PcOverlay *o) {
    layer = o;
    __real_pc_video_set_overlay(v, o);
}
int __real_pc_video_present(PcVideo *, const u8 *, u32, u32, char *, size_t);
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u32 last;
    u32 p = pc_hooks_frames_completed();
    const char *samples = getenv("MML_TIMER_PASSES");
    const char *label = layer && layer->count == 2 ? layer->item[1].look.text : "-";
    if (last == p) return 0;
    last = p;
    if (getenv("MML_TIMER_ALL")) {
        int clock = 0, others = 0;
        for (int i = 0; layer && i < layer->count; i++) {
            const char *text = layer->item[i].look.text, *time = strstr(text, " time ");
            if (time && layer->item[i].look.font && layer->item[i].look.font->from_game && strspn(time + 6, "0123456789:") >= 8) clock++;
            else others++;
        }
        printf("pass %u %d %d %d %d %d %d\n", p, Game_work[0], Game_work[1], start_passes, Card_screen_work.active, clock, others);
    }
    if (p % 100 == 0 || (Card_screen_work.active && *label != '-'))
        printf("timer %u %u.%u stage=%u card=%u.%d.%d.%d cursor=%d font=%d %s\n", p, Game_work[0], Game_work[1], Game_work[0x50],
               Card_screen_work.active, Card_screen_work.state, Card_screen_work.sub, Card_screen_work.step,
               Moji_work[2].b71, layer && layer->count > 1 && layer->item[1].look.font && layer->item[1].look.font->from_game, label);
    if (samples) {
        char token[32];
        snprintf(token, sizeof(token), ",%u,", p);
        if (strstr(samples, token)) return __real_pc_video_present(v, rgb, w, h, err, n);
    }
    return 0;
}
bool __real_SDL_RenderPresent(SDL_Renderer *);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    const char *dir = getenv("MML_TIMER_SHOTS");
    if (dir) {
        char path[4096];
        snprintf(path, sizeof(path), "%s/%05u.png", dir, pc_hooks_frames_completed());
        SDL_Surface *raw = SDL_RenderReadPixels(r, NULL);
        SDL_Surface *rgb = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGB24) : NULL;
        FILE *f = fopen(path, "wb");
        if (!rgb || rgb->pitch != rgb->w * 3 || !f || pc_png_write_rgb(f, rgb->pixels, rgb->w, rgb->h) || fclose(f)) abort();
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(raw);
    }
    return __real_SDL_RenderPresent(r);
}
'''


def link_timer_probe(tmp_path):
    return build_game(tmp_path, TIMER_PROBE, ["pc_hook_frame", "pc_frontend_wanted", "pc_frontend_start", "pc_pad_sdl_init",
                                             "pc_video_set_overlay", "pc_video_present", "SDL_RenderPresent"])


def test_new_game_timer(tmp_path):
    game = link_timer_probe(tmp_path)
    traces = []
    for value in ("off", "on"):
        run = subprocess.run([game, "--chd", DISC, "--no-audio", "--no-card1", "--frames", "5200", "--trace-state",
                              "--option", f"game.play_timer={value}", "--press", "cd:9+400", "START,6",
                              "--press", "cd:9+700", "CROSS,6"], cwd=ROOT, text=True, capture_output=True, timeout=240,
                             env={**DUMMY, "MML_TIMER_PASSES": ",4500,5000,"})
        assert run.returncode == 0, run.stderr
        lines = run.stdout.splitlines()
        samples = [line for line in lines if line.startswith("timer ")]
        assert samples and samples[0].endswith(" -")
        assert not any(re.search(r"\d+:\d\d:\d\d", line) for line in samples), samples[-5:]       # play shows none
        traces.append([line for line in lines if line.startswith("pc_game: state ")])
    assert traces[0] and traces[0] == traces[1]


def random_start(seed):
    """New Game, START's Options, then START and the menu's buttons at random moments (config/pc_r5_bgm.press's way in)."""
    rng = random.Random(seed)
    lines, at = ["cd:9+400 START", "cd:9+920 START", "cd:12+140 START"], 5200
    for wait, button in [(100, "START"), *[(20, "DOWN")] * 4, (70, "CROSS"), (70, "R2"), (60, "TRIANGLE"), (60, "START"), (80, None)]:
        if button:
            lines.append(f"pass:{at} {button},4")       # first two of the Options pages
        at += wait
    while at < 11500:
        lines.append(f"pass:{at} {rng.choice(['START', 'START', 'START', 'TRIANGLE', 'L1', 'R1', 'UP', 'DOWN', 'CROSS', 'SQUARE'])},4")
        at += rng.choice([5, 9, 30, 60, 120, 200])
    return "\n".join(lines) + "\n"


def wrong_clock(rows):
    """The passes with a clock of ours: since menu-tidy (the user, 2026-12-29) no menu has one, START and the lists of saves neither, and no
    route here reaches the ending, whose line is the only one left (tests/pc_timer_display.c; tests/menu_tidy_game.py in the real ending).
    A row: pass, main state, step, tops in a row in START's steps, card screen, clocks, other things drawn."""
    return [r for r in rows if r[5]]


def test_the_judge_of_the_clock_sees_each_fault():
    good = [(1, 3, 1, 0, 0, 0, 0), (2, 4, 2, 2, 0, 0, 0), (3, 4, 2, 3, 0, 0, 1), (4, 4, 2, 9, 0, 0, 14), (5, 6, 0, 0, 1, 0, 1)]
    assert wrong_clock(good) == []
    for bad in [(1, 3, 1, 0, 0, 1, 1), (2, 4, 2, 2, 0, 1, 1), (4, 4, 3, 0, 0, 1, 1), (4, 4, 2, 9, 0, 1, 14), (4, 4, 2, 9, 0, 2, 14), (5, 6, 0, 0, 1, 1, 1)]:
        assert wrong_clock([*good, bad]) == [bad]       # in play, as START opens, in START (the old place), in Options, in a list of saves


def test_no_clock_in_start_nor_anywhere_else(tmp_path):
    """Random START presses from fixed seeds with the option on, every pass judged: START is open often and long, and nothing of ours tells the time."""
    game = link_timer_probe(tmp_path)

    def played(seed):
        script = tmp_path / f"{seed}.press"
        script.write_text(random_start(seed))
        run = subprocess.run([game, "--chd", DISC, "--no-audio", "--no-card1", "--frames", "11800", "--option", "game.play_timer=on",
                              "--press-file", script], cwd=ROOT, text=True, capture_output=True, timeout=900, env={**DUMMY, "MML_TIMER_ALL": "1"})
        assert run.returncode == 0, run.stderr[-800:]
        return [tuple(map(int, line.split()[1:])) for line in run.stdout.splitlines() if line.startswith("pass ")]

    with ThreadPoolExecutor(min(4, len(os.sched_getaffinity(0)))) as pool:
        for seed, rows in zip((1, 2, 3, 4), pool.map(played, (1, 2, 3, 4))):
            opened = sum(a[3] == 0 and b[3] == 1 for a, b in zip(rows, rows[1:]))
            shown = sum(r[3] >= 3 for r in rows)
            print(f"seed {seed}: {len(rows)} passes, START opened {opened} times and on show in {shown}, a clock on {sum(r[5] for r in rows)}, play {sum(r[1] == 3 for r in rows)}")
            assert sum(r[3] >= 3 and r[6] > 5 for r in rows) > 60, f"seed {seed} was not in Options"
            assert len(rows) > 10000 and opened >= 3 and shown > 300 and sum(r[1] == 3 for r in rows) > 1500, seed
            assert wrong_clock(rows) == [], (seed, wrong_clock(rows)[:8])
