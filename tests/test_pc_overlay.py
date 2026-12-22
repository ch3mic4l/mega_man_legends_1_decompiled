"""The 2.0 overlay layer (src/pc/features/overlay/, src/pc/sdl/overlay_sdl.c; docs/pc-port.md, "Overlay layer").

The picture test draws the developer test card with the real presenter on SDL's dummy driver, at two window sizes in each fit mode, and
checks the window's pixels against positions worked out here. The game test runs the real boot with the card on and off. Needs `make pc`;
the game test needs the disc. MML_OVERLAY_SHOTS=DIR keeps the pictures of the synthetic test (no game data in them).
"""
import math
import os
from pathlib import Path
import re
import shlex
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/pc"
SDL = BUILD / "sdl3/install"
DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
FITS = {"4:3": 0, "integer": 1, "stretch": 2}     # PcUserFit
SIZES = [(640, 480), (1000, 600)]
BACK = (40, 80, 120)                              # pc_overlay.c's flat game picture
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


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("overlay") / "overlay"
    wraps = ["SDL_CreateTexture", "SDL_DestroyTexture", "SDL_RenderTexture", "SDL_SetRenderLogicalPresentation", "SDL_RenderPresent",
             "pc_overlay_item_draw"]
    build(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-no-pie", "-ffunction-sections",
           "-fdata-sections", "-Wl,--gc-sections", "-Iinclude", "-Isrc/pc/sdl", "-Isrc/pc/runtime", f"-I{SDL}/include",
           "tests/pc_overlay.c", "build/pc/libpcsdl.a", "build/pc/obj/src/pc/game/user_config.o", "build/pc/obj/src/pc/game/user_paths.o",
           "build/pc/libpcrt.a", *[f"-Wl,--wrap={w}" for w in wraps], *shlex.split(sdl_libs()), "-lm", "-o", str(out)])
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


def run_card(program, tmp_path, fit, size):
    out = Path(os.environ["MML_OVERLAY_SHOTS"]) / f"{fit.replace(':', '')}-{size[0]}x{size[1]}" if "MML_OVERLAY_SHOTS" in os.environ else tmp_path
    out.mkdir(parents=True, exist_ok=True)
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
    # window: added / 2 over the mean share the channels let through of the picture inside, a frame of one game pixel, each edge shaded from corner to corner
    ix, iy, iw, ih = items["window"]
    line = px(1 / 240)
    through = sum((255 - t) / 510 for t in (0x20, 0x20, 0x80)) / 3
    inside = tuple(a / 2 + b * through for b, a in zip(BACK, (0x40, 0x60, 0xC0)))
    assert near(card.at(ix + iw / 2, iy + ih * 0.9), inside) and near(card.at(ix + line, iy + line), inside)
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
    assert n == 8 and counts["card"]["creates"] == n and counts["card"]["textures"] == n + 1
    # an unchanged card is blended again, not drawn again; clearing it frees its textures
    assert counts["card-again"]["items"] == counts["card-again"]["creates"] == 0 and counts["card-again"]["textures"] == n + 1
    assert counts["cleared"]["destroys"] == n and counts["cleared"]["textures"] == 1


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


def link_probe(tmp_path, code, wraps):
    if not (BUILD / "pc_game").is_file() or not DISC.is_file():
        pytest.skip("make pc and the disc first")
    commands = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", "build/pc/pc_game"], cwd=ROOT,
                              capture_output=True, text=True, timeout=60)
    assert commands.returncode == 0, commands.stderr
    lines = commands.stdout.splitlines()
    front = "build/pc/obj/src/pc/game/frontend.o"
    source, obj, game = tmp_path / "probe.c", tmp_path / "probe.o", tmp_path / "probe"
    source.write_text(code)
    cc = shlex.split(next(line for line in lines if f"-o {front}" in line))
    cc[cc.index("src/pc/game/frontend.c")] = str(source)
    cc[cc.index("-o") + 1] = str(obj)
    cc[cc.index("-MF") + 1] = str(tmp_path / "probe.d")
    build([*cc, "-Isrc/pc/game", f"-I{SDL}/include"])
    pkg = "$(PKG_CONFIG_PATH=build/pc/sdl3/install/lib/pkgconfig pkg-config --static --libs sdl3)"
    assert pkg in lines[-1]
    link = shlex.split(lines[-1].replace(pkg, sdl_libs()))
    link[link.index("-o") + 1] = str(game)
    link.insert(link.index(front), str(obj))
    build([*link, *[f"-Wl,--wrap={name}" for name in wraps]])
    return game


def test_the_card_changes_no_game_state(tmp_path):
    game = link_probe(tmp_path, PROBE, ["pc_video_present", "pc_overlay_item_draw", "pc_overlay_test_card"])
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
    if (p % 100 == 0 || (Card_screen_work.active && *label != '-'))
        printf("timer %u %u.%u stage=%u card=%u.%d.%d.%d cursor=%d font=%d %s\n", p, Game_work[0], Game_work[1], Game_work[0x50],
               Card_screen_work.active, Card_screen_work.state, Card_screen_work.sub, Card_screen_work.step,
               Moji_work[2].b71, layer && layer->font->from_game, label);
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
    return link_probe(tmp_path, TIMER_PROBE, ["pc_frontend_wanted", "pc_frontend_start", "pc_pad_sdl_init",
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
        assert any(re.search(r"font=1 \d+:\d\d:\d\d$", line) for line in samples) == (value == "on"), samples[-5:]
        traces.append([line for line in lines if line.startswith("pc_game: state ")])
    assert traces[0] and traces[0] == traces[1]
