/* The Vulkan renderer's scale in play (docs/design-2.0/scale-play.md) on synthetic input: the sink switch (gpu_select.h) draws
 * our own frames, the game's window code (video.h) shows them on SDL's offscreen video driver, and the window's pixels as shown
 * are read back. One case per run: tests/test_pc_scaleplay.py (`make pc-vk-scaleplay-test`). No game data.
 *
 *   shown N        the window at scale N, every fit and filter and six window sizes: each pixel against the scaled VRAM image
 *                  read back another way (gpu_vk_read_display); at N = 1 also byte for byte what the picture from memory gives
 *   overlay        the overlay's test card over a flat picture: the same bytes at scale 1, 4 and 8 and from memory, and SDL's
 *                  own drawing of the card within the blend's rounding
 *   edge           a change of scale between two frames: the next picture shown is the old one, each pixel enlarged
 *   change A B     seeds A..A+B-1: a run that changes its scale after a random frame against one that had the scale from the
 *                  start: VRAM word for word after every frame, the scaled image equal once both pages are drawn again
 *   alloc MODE     a failed memory allocation planted at each allocation in turn (MODE once: that one; from: it and all later)
 *   limit          a device without room above scale 3: the largest scale that fits is used
 *   opening N A B  seeds A..A+B-1: film pictures from memory, then the game's own at scale N, the first ones drawn before one of them
 *                  is shown, with the renderer's move to the window's device at three moments and with no window at all: every picture
 *                  the same pixel for pixel, and finer than the original size (at N = 1 nothing is: the case must fail there)
 *   waiting        a picture asked for while triangles still wait to be drawn and the image was last sampled: they are in it
 *   lost           the presenter's device lost once, then for good: the renderer keeps its VRAM and its scale
 *   order OPS N    a play written as letters (case_order), at scale N: the renderer's or the presenter's submit fails, the presenter
 *                  closes, starts again, is resized, the switch falls back, in the order given: no call on a device that is gone, no
 *                  device closed with an image on it, and VRAM as the original renderer draws it after every frame
 *   orders A B     seeds A..A+B-1: the same with random letters
 *   between N      60 FPS at scale N: 1 to 3 in-between pictures a frame, each different, asked of the window in random order: the
 *                  window shows exactly the one asked for, the game's own picture stays as it is and comes back, and a step that is
 *                  not there is the game's own picture, in six window sizes and in full screen; then a device without room for them, at each allocation of a set
 *   between-text   60 FPS with the text layers of FSR 1 on: an in-between picture is shown whole, never under the layers of the game's own
 *   rules          the switch's answers: range, the shadow mode, the scale kept for a later start */
#include "video.h"
#include "overlay_sdl.h"
#include "../src/pc/features/options/option_table.h"
#include "../src/pc/gpu/display.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/vk/gpu_vk.h"
#include "../src/pc/gpu/vk/present.h"
#include "../src/pc/gpu/vk/vk_backend.h"
#include "../src/pc/gpu/vk/vk_device.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c, ...) \
    do { \
        if (!(c)) { \
            printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #c); \
            printf(__VA_ARGS__); \
            putchar('\n'); \
            exit(1); \
        } \
    } while (0)

#define PIXELS (1024u * 512u)
#define XY(x, y) ((((u32)(y) & 0xFFFFu) << 16) | ((u32)(x) & 0xFFFFu))
#define CMD(code, rgb) (((u32)(code) << 24) | ((u32)(rgb) & 0xFFFFFFu))
#define UV(u, v, upper) ((u32)(u) | ((u32)(v) << 8) | ((u32)(upper) << 16))
#define GP0(...) do { const u32 w_[] = {__VA_ARGS__}; (void)gpu_select_gp0(w_, (u32)(sizeof(w_) / sizeof(w_[0]))); } while (0)
#define MAX_SCALE 8u
#define LW 320u
#define LH 240u

static char err[512];
static u32 rnd_state = 1;

static u32 rnd(void) {
    rnd_state ^= rnd_state << 13;
    rnd_state ^= rnd_state >> 17;
    rnd_state ^= rnd_state << 5;
    return rnd_state;
}

static u32 below(u32 n) {
    return (rnd() >> 8) % n;
}

/* ---- our own frames ----------------------------------------------------------------------------------------------- */

static u32 vertex(void) {
    return XY((s32)below(380) - 30, (s32)below(300) - 30);
}

/* one primitive; `exact`: only the kinds the software GPU and the Vulkan GPU draw to the same word (fills, flat rectangles) */
static void prim(u32 page_y, int exact) {
    u32 c = rnd(), a = vertex(), b = vertex(), d = vertex(), e = vertex();

    switch (below(exact ? 3u : 12u)) {
    case 0: GP0(CMD(0x60, c), a, XY(below(100) + 1, below(80) + 1)); break;
    case 1: GP0(CMD(0x62, c), a, XY(below(100) + 1, below(80) + 1)); break;
    case 2: GP0(CMD(0x02, c), XY(below(300), page_y + below(200)), XY(below(60) + 1, below(40) + 1)); break;
    case 3: GP0(CMD(0x20, c), a, b, d); break;
    case 4: GP0(CMD(0x22, c), a, b, d); break;
    case 5: GP0(CMD(0x28, c), a, b, d, e); break;
    case 6: GP0(CMD(0x30, c), a, rnd() & 0xFFFFFFu, b, rnd() & 0xFFFFFFu, d); break;
    case 7: GP0(CMD(0x38, c), a, rnd() & 0xFFFFFFu, b, rnd() & 0xFFFFFFu, d, rnd() & 0xFFFFFFu, e); break;
    case 8: GP0(CMD(0x32, c), a, rnd() & 0xFFFFFFu, b, rnd() & 0xFFFFFFu, d); break;
    case 9: GP0(CMD(0x40, c), a, b); break;
    case 10: GP0(CMD(0x64, 0x808080), a, UV(below(32), below(32), 0), XY(below(32) + 1, below(32) + 1)); break;
    default: GP0(CMD(0x24, 0x808080), a, UV(below(64), below(64), 0), b, UV(below(64), below(64), 0x010A), d, UV(below(64), below(64), 0)); break;
    }
}

/* the same words in every run: two runs that are compared word for word start from the same VRAM */
static void texture(void) {
    static u32 words[3 + 64 * 64 / 2];
    const u32 kept = rnd_state;
    u32 i;

    rnd_state = 0x7E57AB1Eu;
    words[0] = 0xA0000000u;
    words[1] = XY(640, 0);
    words[2] = XY(64, 64);
    for (i = 0; i < 64u * 64u / 2u; i++) {
        words[3 + i] = (rnd() & 0x7FFF7FFFu) | 0x00010001u;
    }
    (void)gpu_select_gp0(words, 3 + 64 * 64 / 2);
    rnd_state = kept;
}

static void start_display(void) {
    gpu_select_gp1(0x08000001u);    /* 320 x 240, 15-bit */
    gpu_select_gp1(0x03000000u);    /* display on */
}

/* frame k: page k & 1 cleared, `count` primitives of `seed` drawn into it, not yet on display */
static void draw_page(u32 k, u32 seed, u32 count, int exact) {
    const u32 py = (k & 1u) * LH;
    u32 i;

    rnd_state = seed * 2654435761u + k * 40503u + 1u;
    GP0(0xE1000000u | 0x050Au, 0xE2000000u, 0xE3000000u | (py << 10), 0xE4000000u | ((py + LH - 1u) << 10) | (LW - 1u),
        0xE5000000u | (py << 11), 0xE6000000u);
    GP0(CMD(0x02, rnd()), XY(0, py), XY(LW, LH));
    for (i = 0; i < count; i++) {
        prim(py, exact);
    }
}

/* page k & 1 on display (GP1(05h) ends the frame) */
static void flip(u32 k) {
    gpu_select_gp1(0x05000000u | (((k & 1u) * LH) << 10));
}

static void frame(u32 k, u32 seed, u32 count, int exact) {
    draw_page(k, seed, count, exact);
    flip(k);
}

/* The exit report loses the device when a case switches back to software.
 * Keep one copy per name across renderer shutdowns, including allocation trials. */
static int start_mode(GpuSelectMode mode, char *why, size_t size) {
    struct Device {
        struct Device *next;
        char name[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE];
    };
    static struct Device *seen;
    struct Device *d;
    const char *name;
    int result = gpu_select_set_mode(mode, 1, why, size);

    if (result != 0 || gpu_select_mode() != mode || (mode != GPU_SELECT_VULKAN && mode != GPU_SELECT_SHADOW)) {
        return result;
    }
    name = vkback_device();
    /* A repeated v after injected device loss can keep the selected mode
     * without a live backend. Treat it as a failed start, never as evidence. */
    if (!name || !*name) {
        snprintf(why, size, "no live Vulkan device");
        return -1;
    }
    for (d = seen; d; d = d->next) {
        if (strcmp(d->name, name) == 0) {
            return result;
        }
    }
    d = malloc(sizeof(*d));
    CHECK(d, "remembering the Vulkan device");
    snprintf(d->name, sizeof(d->name), "%s", name);
    d->next = seen;
    seen = d;
    fprintf(stderr, "scaleplay: renderer=vulkan (%s)\n", name);
    return result;
}

static void to_mode(GpuSelectMode mode) {
    char why[256] = "";

    CHECK(start_mode(mode, why, sizeof(why)) == 0 && gpu_select_mode() == mode, "mode %d refused: %s", (int)mode, why);
}

static void to_scale(u32 scale) {
    char why[256] = "";

    CHECK(gpu_select_set_scale(scale, why, sizeof(why)) == 0, "scale %u refused: %s", scale, why);
    CHECK(gpu_select_scale() == scale, "scale %u asked, %u in force", scale, gpu_select_scale());
}

static void fresh(void) {
    gpu_select_reset();
    start_display();
    texture();
}

/* ---- the window -------------------------------------------------------------------------------------------------------- */

static PcVideo *open_window(int fit, int filter) {
    PcUserConfig c;
    PcVideo *v;

    memset(&c, 0, sizeof(c));
    strcpy(c.renderer, "auto");
    c.fit = fit;
    c.filter = filter;
    pc_video_prefer_vulkan(1);
    pc_video_keep_shown(1);
    v = pc_video_open_player(1, 0, &c, 0, err, sizeof(err));
    CHECK(v != NULL, "%s", err);
    return v;
}

static SDL_Window *window(void) {
    int n = 0;
    SDL_Window **list = SDL_GetWindows(&n), *w;

    CHECK(list != NULL && n == 1, "%d windows", n);
    w = list[0];
    SDL_free(list);
    return w;
}

static void resize(int w, int h) {
    CHECK(SDL_SetWindowSize(window(), w, h), "%s", SDL_GetError());
    SDL_SyncWindow(window());
}

static u8 native_rgb[PC_DISPLAY_RGB_MAX];
static PcDisplayArea area;

/* the game's picture to the window as the frontend hands it over (frontend.c): from memory, or with `direct` also as the area */
static void show(PcVideo *v, int direct) {
    pc_display_area(&area);
    CHECK(area.w == LW && area.h == LH && !area.depth24 && !area.blank, "area %ux%u", area.w, area.h);
    CHECK(pc_display_rgb(gpu_select_vram(), &area, native_rgb, sizeof(native_rgb)) == LW * LH * 3, "the picture");
    if (direct) {
        const PcVideoArea at = {area.x, area.y, 0};

        pc_video_set_area(v, &at);
    }
    CHECK(pc_video_present(v, native_rgb, LW, LH, err, sizeof(err)) == 0, "%s", err);
}

/* the display area of the scaled VRAM image as RGB, by the renderer's own read (not the presenter's way); the caller frees it */
static u8 *scaled_rgb(u32 scale) {
    const u32 w = LW * scale, h = LH * scale;
    u16 *words = malloc((size_t)w * h * sizeof(u16));
    u8 *rgb = malloc((size_t)w * h * 3);
    size_t i;

    CHECK(words != NULL && rgb != NULL, "memory");
    CHECK(gpu_vk_read_display(area.x * scale, area.y * scale, w, h, words), "the scaled image could not be read");
    for (i = 0; i < (size_t)w * h; i++) {
        u32 c;

        for (c = 0; c < 3; c++) {
            const u32 five = (words[i] >> (5 * c)) & 31u;

            rgb[i * 3 + c] = (u8)((five << 3) | (five >> 2));
        }
    }
    free(words);
    return rgb;
}

/* The Vulkan GPU's VRAM itself, read now, is `want`. Not gpu_select_vram(): the switch keeps the copy it last read while no
 * command has come since, and neither a change of scale nor a move to another device is a command, so that copy cannot show
 * what either lost. */
static int vk_vram_is(const u16 *want) {
    static u16 got[PIXELS];

    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && gpu_vk_read_vram(0, 0, 1024, 512, got), "the Vulkan GPU's VRAM could not be read");
    return memcmp(got, want, sizeof(got)) == 0;
}

static u32 n_pixels;    /* window pixels compared, for the report */

/* Every pixel of the window as shown against the picture src[w * h * 3], placed as a picture of LW x LH by the fit's rule.
 * Nearest: the sample whose centre the pixel's centre falls in (on an edge between two samples, either). Linear: the two by
 * two weighting, within 3 of 255 (a GPU weighs in 1/256 steps). Outside the picture: black. */
static void check_window(PcVideo *v, const u8 *src, u32 w, u32 h, int fit, int filter, const char *what) {
    static const VkPresentFit fits[3] = {VKPRESENT_FIT_ASPECT, VKPRESENT_FIT_INTEGER, VKPRESENT_FIT_STRETCH};
    VkPresentRect r;
    u32 sw = 0, sh = 0;
    const u8 *shown = pc_video_shown(v, &sw, &sh);
    int ww, wh, x, y, c;

    SDL_GetWindowSizeInPixels(window(), &ww, &wh);
    CHECK(shown != NULL && sw == (u32)ww && sh == (u32)wh, "%s: shown %ux%u in a %dx%d window", what, sw, sh, ww, wh);
    vkpresent_fit_rect(fits[fit], LW, LH, sw, sh, &r);
    for (y = 0; y < wh; y++) {
        for (x = 0; x < ww; x++) {
            const u8 *got = shown + ((size_t)y * sw + (size_t)x) * 4;
            const int in = x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
            const int64_t nx = (int64_t)(2 * (x - r.x) + 1) * w, ny = (int64_t)(2 * (y - r.y) + 1) * h;

            if (!in) {
                CHECK(got[0] == 0 && got[1] == 0 && got[2] == 0, "%s: %d,%d beside the picture is %d,%d,%d", what, x, y, got[0], got[1], got[2]);
            } else if (filter == PC_USER_FILTER_NEAREST) {
                const int tx = (int)(nx / (2 * r.w)), ty = (int)(ny / (2 * r.h));
                const int ex = nx % (2 * r.w) == 0 && tx > 0, ey = ny % (2 * r.h) == 0 && ty > 0;
                int i, j, hit = 0;

                for (j = 0; j <= ey; j++) {
                    for (i = 0; i <= ex; i++) {
                        hit |= memcmp(got, src + ((size_t)(ty - j) * w + (size_t)(tx - i)) * 3, 3) == 0;
                    }
                }
                CHECK(hit, "%s: %d,%d is %d,%d,%d, the picture's sample %d,%d is %d,%d,%d", what, x, y, got[0], got[1], got[2], tx, ty,
                      src[((size_t)ty * w + (size_t)tx) * 3], src[((size_t)ty * w + (size_t)tx) * 3 + 1], src[((size_t)ty * w + (size_t)tx) * 3 + 2]);
            } else {
                const double fx = (double)nx / (2.0 * r.w) - 0.5, fy = (double)ny / (2.0 * r.h) - 0.5;
                const int x0 = (int)floor(fx), y0 = (int)floor(fy);

                for (c = 0; c < 3; c++) {
                    double sum = 0;
                    int i, j;

                    for (j = 0; j < 2; j++) {
                        for (i = 0; i < 2; i++) {
                            const int xx = SDL_clamp(x0 + i, 0, (int)w - 1), yy = SDL_clamp(y0 + j, 0, (int)h - 1);

                            sum += src[((size_t)yy * w + (size_t)xx) * 3 + (size_t)c] * (i ? fx - x0 : 1 - (fx - x0)) * (j ? fy - y0 : 1 - (fy - y0));
                        }
                    }
                    CHECK(fabs(got[c] - sum) <= 3.0, "%s: %d,%d channel %d is %d, not %.2f", what, x, y, c, got[c], sum);
                }
            }
            n_pixels++;
        }
    }
}

/* the picture just shown came from the graphics device at `scale` and is the scaled image */
static void check_direct(PcVideo *v, u32 scale, int fit, int filter, const char *what) {
    u8 *want;

    CHECK(pc_video_direct(v) == scale, "%s: direct %u, scale %u", what, pc_video_direct(v), scale);
    want = scaled_rgb(scale);
    check_window(v, want, LW * scale, LH * scale, fit, filter, what);
    free(want);
}

static u8 *copy_shown(PcVideo *v, u32 *w, u32 *h) {
    const u8 *shown = pc_video_shown(v, w, h);
    u8 *copy;

    CHECK(shown != NULL, "nothing shown");
    copy = malloc((size_t)*w * *h * 4);
    CHECK(copy != NULL, "memory");
    memcpy(copy, shown, (size_t)*w * *h * 4);
    return copy;
}

/* A letter F over a diagonal edge. The third bar blends, the first two
 * set a mask that refuses a later colour. The world-only and whole-picture
 * references run with tracking disabled through the same presenter. */
static void case_letters(void) {
    static u16 before[PIXELS];
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(1);
    pc_option_start();
    PcVideo *v = open_window(PC_USER_FIT_STRETCH, PC_USER_FILTER_NEAREST);
    for (u32 n = 2; n <= 4; n += 2) {
        u32 py = n == 2 ? 0 : 256;
        resize(LW * n, LH * n);
        for (int order = 0; order < 15; ++order) {
            u8 *ref = NULL;
            int lift = !order || (order >= 6 && order <= 11) || order >= 13;
            int peak = 0;
            CHECK(!pc_option_set(PC_OPT_UPSCALER, order != 1), "FSR order %d", order);
            for (int split = lift ? -1 : 0; split <= 1; ++split) {
                u32 w, h;
                gpu_select_layers(split == 1);
                GP0(0xE100050Au, 0xE2000000u, 0xE3000000u | (py << 10), 0xE4000000u | ((py + LH - 1u) << 10) | (LW - 1u),
                    0xE5000000u | (py << 11), 0xE6000000u);
                GP0(CMD(2, 0x202020), XY(0, py), XY(LW, LH));
                if (order == 7) GP0(CMD(0x60, 0x608090), XY(0,0), XY(LW,LH));
                gpu_vk_projected(1);
                GP0(CMD(0x20, 0xe03080), XY(0,0), XY(220,0), XY(0,220));
                if (split >= 0 && order >= 13) {
                    /* Saturate in either direction, then reverse by 24. */
                    GP0(0xE100050Au | ((order == 13 ? 1u : 2u) << 5));
                    GP0(CMD(0x62, 0xffffff), XY(85,85), XY(60,60));
                    GP0(0xE100050Au | ((order == 13 ? 2u : 1u) << 5));
                    GP0(CMD(0x62, 0xc0c0c0), XY(85,85), XY(60,60));
                }
                if (split >= 0 && order >= 6 && order <= 11 && order != 7) {
                    /* Subtractive fade, half panel, add, quarter-add,
                     * and two stacked half panels. */
                    u32 mode = order == 6 ? 2 : order == 9 ? 1 : order == 10 ? 3 : 0;
                    GP0(0xE100050Au | (mode << 5));
                    if (order == 6) GP0(CMD(0x62, 0x181818), XY(0,0), XY(LW,LH));
                    else GP0(CMD(0x62, 0x404040), XY(85,85), XY(60,60));
                    if (order == 11) GP0(CMD(0x62, 0x404040), XY(85,85), XY(60,60));
                }
                if (split >= 0 && (order < 6 || order == 7 || order == 8 || order == 12)) {
                    GP0(0xE6000001u);
                    GP0(CMD(0x60, 0xffffff), XY(100,100), XY(2,20));
                    GP0(CMD(0x60, 0xffffff), XY(102,100), XY(12,2));
                    GP0(0xE6000002u);
                    GP0(CMD(0x60, 0x00ff00), XY(100,100), XY(2,20));
                    if (order < 6) GP0(CMD(0x62, 0x4080ff), XY(100,108), XY(10,2));
                    if (order == 2) {
                        gpu_vk_projected(1);
                        GP0(CMD(0x20, 0xff0000), XY(95,92), XY(115,100), XY(96,130));
                    }
                    if (order == 12) {
                        gpu_vk_projected(1);
                        GP0(CMD(0x50, 0xff0000), XY(94,92), 0x00ff00, XY(119,131));
                    }
                    if (order == 3) GP0(0xA0000000u, XY(112,100+py), XY(2,1), 0x001f001fu);
                    if (order == 4) GP0(CMD(0x20, 0xff0000), XY(10,10), XY(20,10), XY(10,20));
                    if (order == 5) GP0(0x80000000u, XY(1,py), XY(110,100+py), XY(1,1));
                }
                gpu_select_gp1(0x05000000u | (py << 10));
                show(v, 1);
                u8 *out = copy_shown(v, &w, &h);
                CHECK(w == n*LW && h == n*LH && pc_video_direct(v) == 1, "direct %ux%u scale %u", w,h,n);
                if (split < 1) {
                    if (split < 0 || !lift) ref = out;
                    else free(out);
                    memcpy(before, gpu_select_vram(), sizeof(before));
                    continue;
                }
                CHECK(!memcmp(before, gpu_select_vram(), sizeof(before)), "VRAM order %d", order);
                for (u32 i = 0; i < w*h; ++i) {
                    u32 x = (i%w)/n, y = (i/w)/n;
                    int bar = x >= 100 && y >= 100 && ((x < 102 && y < 120) ||
                              (x < 114 && y < 102) || (x < 110 && y >= 108 && y < 110));
                    int stroke = bar && (x < 102 || y < 102);
                    int panel = ((order >= 8 && order <= 11) || order >= 13) && x >= 85 && x < 145 && y >= 85 && y < 145;
                    int opaque = lift && (order == 0 || order == 7 || order == 8) && stroke;
                    const u8 *expected = opaque ? native_rgb + 3*(y*LW+x) : ref + 4*i;
                    if (!opaque && (panel || order == 6 || (!order && bar))) {
                        for (int c = 0; c < 3; ++c) {
                            double b = expected[c], step = 255.0 / 31;
                            double want = order == 13 ? 7*step : order == 14 ? 24*step :
                                          order == 6 ? b - 3*step :
                                          order == 9 ? b + 8*step :
                                          order == 10 ? b + 2*step :
                                          order == 11 ? b/4 + 6*step :
                                          b/2 + (!order ? (c == 0 ? 31 : c == 1 ? 16 : 8) : 8)*step/2;
                            int delta = abs((int)round(SDL_clamp(want, 0.0, 255.0)) - out[4*i+c]);
                            if (delta > peak) peak = delta;
                            CHECK(delta <= (order == 11 ? 9 : !order || order == 8 ? 7 : 2),
                                  "%ux order %d pixel %u,%u channel %d got %u want %.2f", n,order,i%w,i/w,c,out[4*i+c],want);
                        }
                        continue;
                    }
                    CHECK(!memcmp(expected, out+4*i, opaque ? 3 : 4),
                          "%ux order %d pixel %u,%u got %u,%u,%u want %u,%u,%u", n,order,i%w,i/w,
                          out[4*i],out[4*i+1],out[4*i+2],expected[0],expected[1],expected[2]);
                }
                printf("%ux order %d max blend delta %d\n", n, order, peak);
                free(out);
                free(ref);
            }
        }
    }
    pc_video_close(v);
}

/* ---- shown --------------------------------------------------------------------------------------------------------------- */

static void case_shown(u32 scale) {
    static const int sizes[][2] = {{320, 240}, {640, 480}, {641, 481}, {1000, 333}, {300, 700}, {1280, 960}};
    static const int fits[3] = {PC_USER_FIT_4_3, PC_USER_FIT_INTEGER, PC_USER_FIT_STRETCH};
    u32 fit, filter, i, n = 0, same = 0;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(scale);
    for (fit = 0; fit < 3; fit++) {
        for (filter = 0; filter < 2; filter++) {
            const int f = filter ? PC_USER_FILTER_LINEAR : PC_USER_FILTER_NEAREST;
            PcVideo *v = open_window(fits[fit], f);
            char what[96];

            for (i = 0; i < SDL_arraysize(sizes); i++) {
                snprintf(what, sizeof(what), "scale %u fit %u filter %u window %dx%d", scale, fit, filter, sizes[i][0], sizes[i][1]);
                resize(sizes[i][0], sizes[i][1]);
                frame(n, 1000 + n, 24, 0);
                show(v, 1);
                CHECK(vkpresent_test_current() != NULL && SDL_GetRenderer(window()) == NULL, "%s: not on Vulkan", what);
                check_direct(v, scale, (int)fit, f, what);
                n++;
                if (scale == 1) {       /* the same picture from memory, as before this change: the same bytes in the window */
                    u32 w1, h1, w2 = 0, h2 = 0;
                    u8 *direct = copy_shown(v, &w1, &h1);
                    const u8 *memory;

                    show(v, 0);
                    CHECK(pc_video_direct(v) == 0, "%s: a picture from memory counted as direct", what);
                    memory = pc_video_shown(v, &w2, &h2);
                    CHECK(memory != NULL && w1 == w2 && h1 == h2 && memcmp(direct, memory, (size_t)w1 * h1 * 4) == 0,
                          "%s: the window differs from the picture from memory", what);
                    free(direct);
                    same++;
                }
            }
            pc_video_close(v);
            CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && gpu_select_scale() == scale, "the renderer after the window closed");
        }
    }
    printf("shown: scale %u, %u pictures, %u window pixels compared, %u equal to the picture from memory\n", scale, n, n_pixels, same);
}

/* ---- overlay --------------------------------------------------------------------------------------------------------- */

static u16 font_vram[PIXELS];
static u8 font_advances[0x84];
static const u16 font_cluts[1] = {(u16)(508 << 6 | 960 >> 4)};
static const u8 font_window[6] = {0x40, 0x60, 0xC0, 0x20, 0x20, 0x80};
static const u8 font_edges[16] = {200, 100, 200, 100, 50, 150, 50, 150, 200, 200, 50, 50, 100, 100, 150, 150};
static const PcOverlayGameFont game_font = {font_vram, font_advances, font_cluts, font_window, font_edges};
static PcOverlayFont font;
static PcOverlay card;

/* what SDL's own renderer and its overlay code (overlay_sdl.c: the window without Vulkan) make of the picture and the card */
static SDL_Surface *with_sdl(int ww, int wh, SDL_RendererLogicalPresentation fit, PcOverlayRect *placed) {
    SDL_Surface *s = SDL_CreateSurface(ww, wh, SDL_PIXELFORMAT_RGBA32), *out;
    SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, (int)LW, (int)LH);
    PcOverlaySdl o;

    CHECK(t != NULL, "%s", SDL_GetError());
    memset(&o, 0, sizeof(o));
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    SDL_SetRenderLogicalPresentation(r, (int)LW, (int)LH, fit);
    SDL_UpdateTexture(t, NULL, native_rgb, (int)LW * 3);
    {       /* where SDL puts the picture, rounded as its overlay code rounds it (overlay_sdl.c) */
        SDL_FRect area;

        CHECK(SDL_GetRenderLogicalPresentationRect(r, &area), "%s", SDL_GetError());
        placed->x = (int)lroundf(area.x);
        placed->y = (int)lroundf(area.y);
        placed->w = (int)lroundf(area.x + area.w) - placed->x;
        placed->h = (int)lroundf(area.y + area.h) - placed->y;
    }
    SDL_RenderClear(r);
    SDL_RenderTexture(r, t, NULL, NULL);
    pc_overlay_sdl_draw(&o, r, &card);
    SDL_RenderPresent(r);
    out = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    CHECK(out != NULL, "%s", SDL_GetError());
    pc_overlay_sdl_free(&o);
    SDL_DestroyTexture(t);
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(s);
    return out;
}

static void case_overlay(void) {
    static const int sizes[][2] = {{640, 480}, {1280, 960}, {1000, 333}, {300, 700}};
    static const int fits[3] = {PC_USER_FIT_4_3, PC_USER_FIT_INTEGER, PC_USER_FIT_STRETCH};
    static const SDL_RendererLogicalPresentation sdl_fit[3] = {
        SDL_LOGICAL_PRESENTATION_LETTERBOX, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE, SDL_LOGICAL_PRESENTATION_STRETCH};
    static const u32 scales[] = {1, 4, 8};
    static const VkPresentFit vk_fit[3] = {VKPRESENT_FIT_ASPECT, VKPRESENT_FIT_INTEGER, VKPRESENT_FIT_STRETCH};
    u32 fit, i, k, n = 0, inked = 0, worst = 0, worst_in = 0, moved = 0, compared = 0, loose = 0, unpaired = 0, bad = 0;

    pc_overlay_font_read(&font, &game_font);
    pc_overlay_test_card(&card, &font);
    CHECK(card.count > 0, "an empty test card");
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    for (fit = 0; fit < 3; fit++) {
        PcVideo *v = open_window(fits[fit], PC_USER_FILTER_NEAREST);

        for (i = 0; i < SDL_arraysize(sizes); i++) {
            u32 w0 = 0, h0 = 0, w = 0, h = 0;
            u8 *plain, *memory;
            SDL_Surface *sdl;
            size_t at;

            resize(sizes[i][0], sizes[i][1]);
            to_scale(1);
            frame(0, 7, 0, 1);              /* a flat picture: the same at every scale, so only the overlay could differ */
            pc_video_set_overlay(v, NULL);
            show(v, 0);
            plain = copy_shown(v, &w0, &h0);
            pc_video_set_overlay(v, &card);
            show(v, 0);
            memory = copy_shown(v, &w0, &h0);
            for (at = 0; at < (size_t)w0 * h0 * 4; at++) {
                inked += plain[at] != memory[at];
            }
            /* SDL's drawing of the same window. Where the picture is centred on a half pixel SDL's overlay code places it one
             * pixel further on than the Vulkan presenter (which has its own rule, vkpresent_fit_rect): the two are then compared
             * with that step between them, the ring around the picture apart (its outermost pixels and the ones just outside:
             * SDL's software drawing of a half-covered line is its own), and a pixel of ours without a partner must be black.
             * The step is never more than one pixel, the size is the same, and every pixel left out is counted. */
            {
                PcOverlayRect theirs, inside[PC_OVERLAY_MAX_ITEMS];
                VkPresentRect ours;
                int dx, dy, x, y, n_inside = 0, item;
                u32 over = 0;

                vkpresent_fit_rect(vk_fit[fit], LW, LH, w0, h0, &ours);
                /* The inside of a message window is the one place with two rules. SDL's software drawing does the game's own
                 * sum on the 5-bit values (pc_overlay_inside_mix: the half of an odd sum is cut off); a graphics device blends
                 * the 8-bit values (the presenter here, as SDL's own renderers on a graphics device: overlay_sdl.c,
                 * fill_inside), which keeps that half: half a 5-bit step, 4 of 255, and one for the rounding. So 5 there, 3
                 * everywhere else, and the pixels judged by the wider limit are counted. */
                for (item = 0; item < card.count; item++) {
                    const PcOverlayRect shown = {ours.x, ours.y, ours.w, ours.h};
                    PcOverlayInside in;
                    PcOverlayRect r;

                    pc_overlay_item_rect(&card.item[item], &shown, &r);
                    if (pc_overlay_item_inside(&card.item[item].look, shown.h, r.w, r.h, &in)) {
                        inside[n_inside++] = (PcOverlayRect){r.x + in.area.x, r.y + in.area.y, in.area.w, in.area.h};
                    }
                }
                sdl = with_sdl((int)w0, (int)h0, sdl_fit[fit], &theirs);
                dx = theirs.x - ours.x;
                dy = theirs.y - ours.y;
                CHECK(theirs.w == ours.w && theirs.h == ours.h && abs(dx) <= 1 && abs(dy) <= 1,
                      "fit %u window %dx%d: SDL places the picture at %d,%d %dx%d, the presenter at %d,%d %dx%d", fit, sizes[i][0], sizes[i][1],
                      theirs.x, theirs.y, theirs.w, theirs.h, ours.x, ours.y, ours.w, ours.h);
                moved += dx != 0 || dy != 0;
                for (y = 0; y < (int)h0; y++) {
                    for (x = 0; x < (int)w0; x++) {
                        const u8 *mine = memory + ((size_t)y * w0 + (size_t)x) * 4, *sdls;
                        const int sx = x + dx, sy = y + dy;
                        const int ring = (dx != 0 || dy != 0) && x >= ours.x - 1 && x <= ours.x + ours.w && y >= ours.y - 1 && y <= ours.y + ours.h
                                         && !(x > ours.x && x < ours.x + ours.w - 1 && y > ours.y && y < ours.y + ours.h - 1);
                        u32 c, d = 0, limit = 3;

                        for (item = 0; item < n_inside; item++) {
                            if (x >= inside[item].x && y >= inside[item].y && x < inside[item].x + inside[item].w && y < inside[item].y + inside[item].h) {
                                limit = 5;
                            }
                        }
                        if (ring) {
                            unpaired++;
                            continue;
                        }
                        if (sx < 0 || sy < 0 || sx >= (int)w0 || sy >= (int)h0) {
                            CHECK(mine[0] == 0 && mine[1] == 0 && mine[2] == 0, "fit %u window %dx%d: %d,%d has no partner in SDL's drawing and is %d,%d,%d",
                                  fit, sizes[i][0], sizes[i][1], x, y, mine[0], mine[1], mine[2]);
                            unpaired++;
                            continue;
                        }
                        sdls = (const u8 *)sdl->pixels + (size_t)sy * (size_t)sdl->pitch + (size_t)sx * 4;
                        for (c = 0; c < 3; c++) {
                            const u32 e = (u32)abs(mine[c] - sdls[c]);

                            d = e > d ? e : d;
                        }
                        if (d > limit && over++ == 0) {
                            printf("overlay: fit %u window %dx%d (SDL at %d,%d, the presenter at %d,%d, %dx%d): %d,%d is %d,%d,%d, SDL draws %d,%d,%d\n", fit,
                                   sizes[i][0], sizes[i][1], theirs.x, theirs.y, ours.x, ours.y, ours.w, ours.h, x, y, mine[0], mine[1], mine[2], sdls[0],
                                   sdls[1], sdls[2]);
                        }
                        if (limit == 3) {
                            worst = d > worst ? d : worst;
                        } else {
                            worst_in = d > worst_in ? d : worst_in;
                            loose++;
                        }
                        compared++;
                    }
                }
                if (over != 0) {
                    printf("overlay: fit %u window %dx%d: %u pixels differ from SDL's drawing by more than 3 of 255 (5 inside a message window)\n", fit, sizes[i][0], sizes[i][1], over);
                }
                bad += over;
            }
            SDL_DestroySurface(sdl);
            for (k = 0; k < SDL_arraysize(scales); k++) {
                const u8 *shown;

                to_scale(scales[k]);
                frame(0, 7, 0, 1);
                show(v, 1);
                CHECK(pc_video_direct(v) == scales[k], "direct %u at scale %u", pc_video_direct(v), scales[k]);
                shown = pc_video_shown(v, &w, &h);
                CHECK(shown != NULL && w == w0 && h == h0 && memcmp(shown, memory, (size_t)w * h * 4) == 0,
                      "fit %u window %dx%d: the overlay at scale %u differs from the one over a picture from memory", fit, sizes[i][0],
                      sizes[i][1], scales[k]);
                n++;
            }
            free(plain);
            free(memory);
        }
        pc_video_set_overlay(v, NULL);
        pc_video_close(v);
    }
    CHECK(inked > 1000, "the card changed %u bytes only", inked);
    CHECK(worst <= 3 && worst_in <= 5 && bad == 0, "the card differs from SDL's drawing of it by up to %u of 255 (%u inside a message window), in %u pixels",
          worst, worst_in, bad);
    printf("overlay: %u windows equal to the byte, the card changed %u bytes, largest difference from SDL's drawing %u of 255, "
           "%u inside a message window (%u pixels compared, %u of them inside a message window, %u left out, "
           "%u windows where SDL is a pixel further on)\n", n, inked, worst, worst_in, compared, loose, unpaired, moved);
}

/* ---- edge ---------------------------------------------------------------------------------------------------------------- */

static void case_edge(void) {
    static const u32 steps[][2] = {{2, 4}, {4, 1}, {1, 3}, {3, 8}, {8, 2}};
    PcVideo *v;
    u32 i;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize(1280, 960);
    for (i = 0; i < SDL_arraysize(steps); i++) {
        static u16 before[PIXELS];
        char what[64];

        snprintf(what, sizeof(what), "scale %u to %u", steps[i][0], steps[i][1]);
        to_scale(steps[i][0]);
        frame(i, 50 + i, 24, 0);
        memcpy(before, gpu_select_vram(), sizeof(before));
        show(v, 1);     /* the first one moves the renderer onto the window's device */
        CHECK(vk_vram_is(before), "%s: the picture's way to the window lost VRAM", what);
        check_direct(v, steps[i][0], 1, PC_USER_FILTER_NEAREST, what);
        to_scale(steps[i][1]);                              /* the frame edge */
        CHECK(vk_vram_is(before) && memcmp(before, gpu_select_vram(), sizeof(before)) == 0, "%s: VRAM changed", what);
        show(v, 1);                                         /* the next picture: no new drawing yet */
        CHECK(pc_video_direct(v) == steps[i][1], "%s: direct %u", what, pc_video_direct(v));
        check_window(v, native_rgb, LW, LH, 1, PC_USER_FILTER_NEAREST, what);   /* each original pixel, enlarged */
        check_direct(v, steps[i][1], 1, PC_USER_FILTER_NEAREST, what);
        frame(i + 1, 60 + i, 24, 0);
        show(v, 1);
        check_direct(v, steps[i][1], 1, PC_USER_FILTER_NEAREST, what);
    }
    pc_video_close(v);
    printf("edge: %u changes, %u window pixels compared\n", (u32)SDL_arraysize(steps), n_pixels);
}

/* ---- opening ------------------------------------------------------------------------------------------------------------- */

/* The opening film ends and the game draws its first own pictures while the film's last one is still in the window (vblanks 430 to
 * 433 from power-on). The renderer's move to the window's device carries VRAM as original pixels, so a move that comes after that
 * drawing leaves enlarged original pixels in the first pictures. */

#define FILMS 4u
#define OWN 5u

/* when the renderer comes to the window's device */
enum { WITH_THE_FIRST_FILM, WITH_THE_LAST_FILM, BEFORE_THE_FILM, NEVER, MOMENTS };
static const char *const moments[MOMENTS] = {"with the first film picture", "with the last film picture", "with a game picture before the film",
                                             "never (no window)"};

/* a film picture: 320 x 240 words sent to page f & 1 */
static void film(u32 f, u32 seed) {
    static u32 words[3 + LW * LH / 2];
    u32 i;

    rnd_state = seed * 69069u + f * 7u + 5u;
    words[0] = 0xA0000000u;
    words[1] = XY(0, (f & 1u) * LH);
    words[2] = XY(LW, LH);
    for (i = 0; i < LW * LH / 2; i++) {
        words[3 + i] = rnd() & 0x7FFF7FFFu;
    }
    (void)gpu_select_gp0(words, 3 + LW * LH / 2);
    flip(f);
}

/* the window as shown, which has exactly the picture's size in samples, without its fourth byte */
static u8 *window_rgb(PcVideo *v, u32 scale) {
    u32 w = 0, h = 0, i;
    const u8 *shown = pc_video_shown(v, &w, &h);
    u8 *rgb;

    CHECK(shown != NULL && w == LW * scale && h == LH * scale, "shown %ux%u at scale %u", w, h, scale);
    CHECK(pc_video_direct(v) == scale, "direct %u at scale %u", pc_video_direct(v), scale);
    rgb = malloc((size_t)w * h * 3);
    CHECK(rgb != NULL, "memory");
    for (i = 0; i < w * h; i++) {
        memcpy(rgb + (size_t)i * 3, shown + (size_t)i * 4, 3);
    }
    return rgb;
}

/* one play; `ahead` of the game's pictures are drawn before the first of them is shown */
static void play_opening(u32 scale, u32 seed, u32 ahead, int moment, u8 *own[OWN]) {
    PcVideo *v = NULL;
    u32 f, k, drawn = 0;
    char what[96];

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(scale);
    if (moment != NEVER) {
        v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
        resize((int)(LW * scale), (int)(LH * scale));
    }
    if (moment == BEFORE_THE_FILM) {
        show(v, 1);
    }
    for (f = 0; f < FILMS; f++) {
        film(f, seed);
        if (moment == WITH_THE_FIRST_FILM || moment == BEFORE_THE_FILM || (moment == WITH_THE_LAST_FILM && f == FILMS - 1)) {
            show(v, 0);
            snprintf(what, sizeof(what), "scale %u seed %u film picture %u", scale, seed, f);
            check_window(v, native_rgb, LW, LH, PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST, what);
        }
    }
    for (k = 0; k < OWN; k++) {
        while (drawn < OWN && drawn < k + ahead) {
            draw_page(drawn++, seed, 24, 0);
        }
        flip(k);
        if (v != NULL) {
            show(v, 1);
            own[k] = window_rgb(v, scale);
        } else {
            pc_display_area(&area);
            own[k] = scaled_rgb(scale);
        }
    }
    if (v != NULL) {
        pc_video_close(v);
    }
    to_mode(GPU_SELECT_SOFT);
}

/* original pixels of the picture whose scale x scale samples are not all the same */
static u32 finer(const u8 *rgb, u32 scale) {
    const u32 w = LW * scale;
    u32 x, y, i, n = 0;

    for (y = 0; y < LH; y++) {
        for (x = 0; x < LW; x++) {
            const u8 *first = rgb + ((size_t)y * scale * w + (size_t)x * scale) * 3;

            for (i = 1; i < scale * scale && memcmp(first, first + ((size_t)(i / scale) * w + i % scale) * 3, 3) == 0; i++) {
            }
            n += i < scale * scale;
        }
    }
    return n;
}

static void case_opening(u32 scale, u32 first, u32 count) {
    u32 seed, k, m, compared = 0, least = 0xFFFFFFFFu;

    for (seed = first; seed < first + count; seed++) {
        const u32 ahead = 1 + seed % 2;     /* the page not on display, or both pages */
        u8 *own[MOMENTS][OWN];

        for (m = 0; m < MOMENTS; m++) {
            play_opening(scale, seed, ahead, (int)m, own[m]);
        }
        for (k = 0; k < OWN; k++) {
            const u32 detail = finer(own[NEVER][k], scale);

            /* a picture without detail would be the same however it was carried */
            CHECK(detail > 0, "scale %u seed %u picture %u has nothing finer than an original pixel", scale, seed, k);
            least = detail < least ? detail : least;
            for (m = 1; m < MOMENTS; m++) {
                u32 i, differ = 0, at = 0;

                for (i = 0; i < LW * scale * LH * scale; i++) {
                    if (memcmp(own[0][k] + (size_t)i * 3, own[m][k] + (size_t)i * 3, 3) != 0) {
                        at = differ++ == 0 ? i : at;
                    }
                }
                CHECK(differ == 0, "scale %u seed %u, the game's picture %u (%u drawn ahead): %u pixels differ, first %u,%u, between a move %s and %s",
                      scale, seed, k, ahead, differ, at % (LW * scale), at / (LW * scale), moments[0], moments[m]);
                compared++;
            }
        }
        for (m = 0; m < MOMENTS; m++) {
            for (k = 0; k < OWN; k++) {
                free(own[m][k]);
            }
        }
    }
    printf("opening: scale %u, %u seeds, %u pairs of pictures equal, at least %u original pixels with finer detail in each\n", scale, count,
           compared, least);
}

/* ---- waiting ------------------------------------------------------------------------------------------------------------- */

/* Straight to the Vulkan GPU and the presenter: the switch reads VRAM for every picture, which draws what waits; nothing here does. */
static void case_waiting(void) {
    static const u32 red[] = {CMD(0x20, 0x0000F8), XY(10, 10), XY(200, 10), XY(10, 200)};
    PcVideo *v;
    const PcVideoArea at = {0, 0, 0};
    const u8 *shown;
    u32 w = 0, h = 0, i;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(2);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize(640, 480);
    frame(0, 7, 24, 0);
    show(v, 1);
    for (i = 0; i < 2; i++) {       /* the first picture leaves the image as the presenter samples it; then the triangle waits */
        if (i == 1) {
            CHECK(gpu_vk_gp0(red, 4) == 1, "the triangle was not executed");
        }
        pc_video_set_area(v, &at);
        CHECK(pc_video_present(v, native_rgb, LW, LH, err, sizeof(err)) == 0, "%s", err);
    }
    shown = pc_video_shown(v, &w, &h);
    CHECK(shown != NULL && w == 640 && h == 480 && pc_video_direct(v) == 2, "shown %ux%u direct %u", w, h, pc_video_direct(v));
    shown += (size_t)(2 * 40 * 640 + 2 * 40) * 4;
    CHECK(shown[0] > 200 && shown[1] < 8 && shown[2] < 8, "the waiting triangle is not in the window: %d,%d,%d", shown[0], shown[1], shown[2]);
    pc_video_close(v);
    puts("waiting: the triangle is in the window");
}

/* ---- change -------------------------------------------------------------------------------------------------------------- */

#define FRAMES 8u

static u16 *whole_image(u32 scale) {
    u16 *words = malloc((size_t)PIXELS * scale * scale * sizeof(u16));

    CHECK(words != NULL, "memory");
    CHECK(gpu_vk_read_display(0, 0, 1024u * scale, 512u * scale, words), "the scaled image could not be read");
    return words;
}

static void case_change(u32 first, u32 count) {
    static u16 words[FRAMES][PIXELS];
    u32 seed, k, total_edge = 0, total_next = 0;

    for (seed = first; seed < first + count; seed++) {
        u16 *images[FRAMES];
        u32 a, b, at;

        rnd_state = seed * 7919u + 3u;
        a = 1 + below(4);
        b = 1 + (a - 1 + 1 + below(3)) % 4;
        if (seed % 10 == 9) {
            b = 8;                      /* the largest size now and then */
        }
        at = 1 + below(4);              /* the scale changes after this many frames */
        memset(images, 0, sizeof(images));
        fresh();
        to_mode(GPU_SELECT_VULKAN);
        to_scale(b);                    /* the run that has the scale from the start */
        for (k = 0; k < FRAMES; k++) {
            frame(k, seed, 16, 0);
            memcpy(words[k], gpu_select_vram(), sizeof(words[k]));
            if (k + 1 >= at && k < at + 3) {
                images[k] = whole_image(b);
            }
        }
        to_mode(GPU_SELECT_SOFT);
        fresh();
        to_mode(GPU_SELECT_VULKAN);
        to_scale(a);
        for (k = 0; k < FRAMES; k++) {
            if (k == at) {
                to_scale(b);
            }
            if (k + 1 == at) {          /* the frame before the edge: what the change leaves in the scaled image */
                u16 *got;
                size_t i, differ = 0;

                frame(k, seed, 16, 0);
                CHECK(memcmp(words[k], gpu_select_vram(), sizeof(words[k])) == 0, "seed %u (%u to %u after %u): VRAM differs after frame %u", seed, a, b, at, k);
                to_scale(b);
                CHECK(vk_vram_is(words[k]) && memcmp(words[k], gpu_select_vram(), sizeof(words[k])) == 0, "seed %u (%u to %u after %u): the change lost VRAM",
                      seed, a, b, at);
                got = whole_image(b);
                for (i = 0; i < (size_t)PIXELS * b * b; i++) {
                    differ += got[i] != images[k][i];
                    CHECK(got[i] == words[k][(i / (1024u * b) / b) * 1024u + (i % (1024u * b)) / b], "seed %u: sample %zu is not its word", seed, i);
                }
                total_edge += (u32)differ;
                free(got);
                continue;
            }
            frame(k, seed, 16, 0);
            if (memcmp(words[k], gpu_select_vram(), sizeof(words[k])) != 0) {
                size_t i = 0;

                while (words[k][i] == gpu_select_vram()[i]) {
                    i++;
                }
                CHECK(0, "seed %u (%u to %u after %u): VRAM differs after frame %u, first at %zu,%zu: %04X, not %04X", seed, a, b, at, k,
                      i % 1024, i / 1024, gpu_select_vram()[i], words[k][i]);
            }
            if (images[k] != NULL) {    /* frames at, at + 1, at + 2 */
                u16 *got = whole_image(b);
                size_t i, differ = 0;

                for (i = 0; i < (size_t)PIXELS * b * b; i++) {
                    differ += got[i] != images[k][i];
                }
                if (k == at) {
                    total_next += (u32)differ;      /* the page not drawn again yet still holds enlarged pixels */
                } else {
                    CHECK(differ == 0, "seed %u (%u to %u after %u): %zu samples of the scaled image still differ after frame %u", seed, a, b,
                          at, differ, k);
                }
                free(got);
            }
        }
        for (k = 0; k < FRAMES; k++) {
            free(images[k]);
        }
        to_mode(GPU_SELECT_SOFT);
        printf("change: seed %u scale %u to %u after frame %u: VRAM equal after each of %u frames\n", seed, a, b, at, FRAMES);
    }
    printf("change: %u seeds; samples differing from the run with the scale from the start: %u at the change, %u one frame later, 0 from the second\n",
           count, total_edge, total_next);
}

/* ---- planted allocation failures -------------------------------------------------------------------------------------- */

static PFN_vkAllocateMemory real_allocate;
static u32 alloc_calls, alloc_refused, alloc_at = 0xFFFFFFFFu, alloc_from = 0xFFFFFFFFu;
static VkDeviceSize alloc_above, largest_given, smallest_refused;

static VKAPI_ATTR VkResult VKAPI_CALL planted_allocate(VkDevice device, const VkMemoryAllocateInfo *info, const VkAllocationCallbacks *cb,
                                                       VkDeviceMemory *memory) {
    const u32 n = alloc_calls++;

    if (n == alloc_at || n >= alloc_from || (alloc_above != 0 && info->allocationSize > alloc_above)) {
        alloc_refused++;
        if (smallest_refused == 0 || info->allocationSize < smallest_refused) {
            smallest_refused = info->allocationSize;
        }
        return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    }
    if (info->allocationSize > largest_given) {
        largest_given = info->allocationSize;
    }
    return real_allocate(device, info, cb, memory);
}

static void plant(void) {
    if (vkAllocateMemory != planted_allocate) {
        real_allocate = vkAllocateMemory;
        vkAllocateMemory = planted_allocate;
    }
}

/* The picture just shown is right for whatever now shows it: the scaled image when it came from the graphics device, else the
 * original size. Returns the scale it was shown at (0: from memory). */
static u32 check_any(PcVideo *v, const char *what) {
    const u32 direct = pc_video_direct(v);

    if (vkpresent_test_current() == NULL) {
        return 0;                       /* SDL's renderer shows it: no pixels to read here (tests/test_pc_video.py has that path) */
    }
    if (direct != 0) {
        CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && direct == gpu_select_scale(), "%s: direct %u, scale %u", what, direct, gpu_select_scale());
        check_direct(v, direct, 1, PC_USER_FILTER_NEAREST, what);
    } else {
        check_window(v, native_rgb, LW, LH, 1, PC_USER_FILTER_NEAREST, what);
    }
    return direct;
}

static u16 seq_words[PIXELS];

/* A short play: start, scale 3, a frame, a window, scale 4, a frame with the overlay, scale 2, the window closed, a frame.
 * Nothing in it may fail whatever memory the device refuses; what it ends with is put in `line`. */
static void sequence(const char *what, char *line, size_t line_size) {
    char why[256] = "";
    GpuSelectStats st;
    PcVideo *v;
    u32 shown[3], scales[3];
    int started;

    fresh();
    started = start_mode(GPU_SELECT_VULKAN, why, sizeof(why)) == 0;
    CHECK(started || gpu_select_mode() == GPU_SELECT_SOFT, "%s: a refused start left mode %d", what, (int)gpu_select_mode());
    (void)gpu_select_set_scale(3, why, sizeof(why));
    scales[0] = gpu_select_scale();
    frame(0, 77, 12, 1);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize(640, 480);
    show(v, gpu_select_mode() == GPU_SELECT_VULKAN);
    shown[0] = check_any(v, what);
    (void)gpu_select_set_scale(4, why, sizeof(why));
    frame(1, 77, 12, 1);
    show(v, gpu_select_mode() == GPU_SELECT_VULKAN);
    shown[1] = check_any(v, what);
    scales[1] = gpu_select_scale();
    pc_video_set_overlay(v, &card);
    show(v, gpu_select_mode() == GPU_SELECT_VULKAN);
    pc_video_set_overlay(v, NULL);
    (void)gpu_select_set_scale(2, why, sizeof(why));
    show(v, gpu_select_mode() == GPU_SELECT_VULKAN);
    shown[2] = check_any(v, what);
    scales[2] = gpu_select_scale();
    pc_video_close(v);
    frame(2, 77, 12, 1);
    memcpy(seq_words, gpu_select_vram(), sizeof(seq_words));
    gpu_select_stats(&st);
    CHECK(scales[0] <= 3 && scales[1] <= 4 && scales[2] <= 2, "%s: scales %u %u %u", what, scales[0], scales[1], scales[2]);
    snprintf(line, line_size, "%s, ends in mode %s, scales %u %u %u, shown at %u %u %u, %u fallback(s)", started ? "started" : "start refused",
             gpu_select_mode() == GPU_SELECT_VULKAN ? "vulkan" : "original", scales[0], scales[1], scales[2], shown[0], shown[1], shown[2],
             st.fallbacks);
    to_mode(GPU_SELECT_SOFT);
}

static void case_alloc(const char *mode) {
    static u16 clean[PIXELS];
    const int from = strcmp(mode, "from") == 0;
    char line[256];
    u32 total, i, lower = 0, original = 0;

    CHECK(from || strcmp(mode, "once") == 0, "alloc takes once or from");
    pc_overlay_font_read(&font, &game_font);
    pc_overlay_test_card(&card, &font);
    vkdev_test_after_load(plant);
    sequence("no failure", line, sizeof(line));
    total = alloc_calls;
    CHECK(alloc_refused == 0 && total >= 8, "%u allocations, %u refused", total, alloc_refused);
    CHECK(strcmp(line, "started, ends in mode vulkan, scales 3 4 2, shown at 3 4 2, 0 fallback(s)") == 0, "without a failure: %s", line);
    memcpy(clean, seq_words, sizeof(clean));
    printf("alloc: %u allocations in the play without a failure: %s\n", total, line);
    for (i = 0; i < total; i++) {
        char what[48];

        snprintf(what, sizeof(what), "allocation %u %s", i, from ? "and all later" : "only");
        alloc_calls = alloc_refused = 0;
        alloc_at = from ? 0xFFFFFFFFu : i;
        alloc_from = from ? i : 0xFFFFFFFFu;
        sequence(what, line, sizeof(line));
        CHECK(alloc_refused >= 1, "%s: the planted failure was never reached (%u calls)", what, alloc_calls);
        CHECK(memcmp(clean, seq_words, sizeof(clean)) == 0, "%s: VRAM differs from the play without a failure", what);
        /* one refusal costs a scale or the window's direct picture at most: a renderer that started is still the renderer */
        CHECK(from || strstr(line, "start refused") != NULL || strstr(line, "mode vulkan") != NULL, "%s: one refused allocation cost the renderer: %s",
              what, line);
        lower += strstr(line, "scales 3 4 2") == NULL && strstr(line, "mode vulkan") != NULL;
        original += strstr(line, "mode original") != NULL;
        printf("alloc: %s refused (%u refusals): %s\n", what, alloc_refused, line);
    }
    printf("alloc %s: %u of %u planted failures survived; %u ended at a lower scale, %u on the original renderer\n", mode, total, total, lower, original);
}

static void case_limit(void) {
    char why[256] = "";

    vkdev_test_after_load(plant);
    alloc_above = (VkDeviceSize)1024 * 3 * 512 * 3 * 4 + (1u << 20);   /* room for an image of scale 3 and its rounding, no more */
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    CHECK(gpu_select_set_scale(8, why, sizeof(why)) == 0, "scale 8 on a small device: %s", why);
    CHECK(gpu_select_scale() == 3, "scale %u in force", gpu_select_scale());
    CHECK(alloc_refused >= 5 && smallest_refused > alloc_above && largest_given <= alloc_above, "refused %u, smallest %llu, largest given %llu",
          alloc_refused, (unsigned long long)smallest_refused, (unsigned long long)largest_given);
    frame(0, 5, 24, 0);
    {
        PcVideo *v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);

        resize(960, 720);
        show(v, 1);
        check_direct(v, 3, 1, PC_USER_FILTER_NEAREST, "scale 8 asked on a device with room for 3");
        pc_video_close(v);
    }
    printf("limit: scale 8 asked, scale %u in force; %u allocations refused, the smallest of %llu bytes; the largest given %llu bytes (limit %llu)\n",
           gpu_select_scale(), alloc_refused, (unsigned long long)smallest_refused, (unsigned long long)largest_given, (unsigned long long)alloc_above);
}

/* ---- lost ------------------------------------------------------------------------------------------------------------- */

static void case_lost(void) {
    static u16 before[PIXELS];
    PcVideo *v;
    u32 i;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(2);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize(640, 480);
    frame(0, 31, 24, 0);
    memcpy(before, gpu_select_vram(), sizeof(before));
    show(v, 1);
    CHECK(vk_vram_is(before), "the move to the window's device lost VRAM");
    check_direct(v, 2, 1, PC_USER_FILTER_NEAREST, "before the loss");
    vkpresent_test_faults(VKPRESENT_FAULT_DEVICE_LOST);
    show(v, 1);                                 /* lost and opened again: the renderer left the old device and came to the new one */
    CHECK(vkpresent_test_current() != NULL, "not started again");
    show(v, 1);
    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && gpu_select_scale() == 2, "mode %d scale %u after one loss", (int)gpu_select_mode(), gpu_select_scale());
    CHECK(vk_vram_is(before) && memcmp(before, gpu_select_vram(), sizeof(before)) == 0, "VRAM changed by the loss");
    check_direct(v, 2, 1, PC_USER_FILTER_NEAREST, "after one loss");
    for (i = 0; i < 2; i++) {                   /* lost again at once: SDL's renderer goes on */
        vkpresent_test_faults(VKPRESENT_FAULT_DEVICE_LOST | VKPRESENT_FAULT_OPEN);
        show(v, 1);
    }
    CHECK(vkpresent_test_current() == NULL && SDL_GetRenderer(window()) != NULL, "still on Vulkan");
    CHECK(pc_video_direct(v) == 0, "direct %u without the presenter", pc_video_direct(v));
    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && gpu_select_scale() == 2, "mode %d scale %u after the presenter went", (int)gpu_select_mode(),
          gpu_select_scale());
    CHECK(vk_vram_is(before) && memcmp(before, gpu_select_vram(), sizeof(before)) == 0, "VRAM changed when the presenter went");
    frame(1, 31, 24, 0);
    show(v, 1);
    to_scale(4);
    frame(2, 31, 24, 0);
    show(v, 1);
    pc_video_close(v);
    puts("lost: the renderer kept its VRAM and its scale through a presenter opened again and one given up");
}

/* ---- order ------------------------------------------------------------------------------------------------------------- */

/* The devices that are open, kept here from the driver's own calls: what the program believes about them is not asked. */
typedef struct {
    VkDevice device;
    VkQueue queue;
    int window;         /* made with an extension: the presenter's */
    int lost;
    u32 hits;           /* planted losses that met it */
    int images;         /* made on it and not destroyed */
} Seen;

enum { LOSS_NONE, LOSS_ONCE, LOSS_DEVICE, LOSS_WAIT };

static Seen seen[16];
static int loss;                /* the planted loss: the submit after `loss_in` more fails, alone or with everything after it on its
                                 * device, or (LOSS_WAIT) is taken and the wait for it fails */
static u32 loss_in, n_loss, n_opened, n_closed, n_closed_failed, n_wrong;

static PFN_vkCreateDevice real_create_device;
static PFN_vkDestroyDevice real_destroy_device;
static PFN_vkGetDeviceQueue real_get_queue;
static PFN_vkDeviceWaitIdle real_wait_idle;
static PFN_vkQueueSubmit real_submit;
static PFN_vkWaitForFences real_wait_fences;
static PFN_vkCreateImage real_create_image;
static PFN_vkDestroyImage real_destroy_image;

/* A wrong call is said and counted, and then made: the sanitizer and the validation layer see it too. */
static Seen *seen_device(VkDevice device, const char *call) {
    size_t i;

    for (i = 0; i < SDL_arraysize(seen); i++) {
        if (device != VK_NULL_HANDLE && seen[i].device == device) {
            return &seen[i];
        }
    }
    printf("FAIL %s on a device that is closed\n", call);
    n_wrong++;
    return NULL;
}

static VKAPI_ATTR VkResult VKAPI_CALL seen_create_device(VkPhysicalDevice physical, const VkDeviceCreateInfo *info, const VkAllocationCallbacks *cb,
                                                         VkDevice *device) {
    const VkResult r = real_create_device(physical, info, cb, device);
    size_t i;

    if (r != VK_SUCCESS) {
        return r;
    }
    for (i = 0; i < SDL_arraysize(seen) && seen[i].device != VK_NULL_HANDLE; i++) {
    }
    CHECK(i < SDL_arraysize(seen), "too many devices open");
    memset(&seen[i], 0, sizeof(seen[i]));
    seen[i].device = *device;
    seen[i].window = info->enabledExtensionCount != 0;
    n_opened++;
    return r;
}

static VKAPI_ATTR void VKAPI_CALL seen_destroy_device(VkDevice device, const VkAllocationCallbacks *cb) {
    Seen *d = seen_device(device, "vkDestroyDevice");

    if (d != NULL) {
        if (d->images != 0) {
            printf("FAIL a device is closed with %d images on it\n", d->images);
            n_wrong++;
        }
        n_closed_failed += d->window && d->hits != 0 && gpu_vk_error() != NULL;
        n_closed++;
        memset(d, 0, sizeof(*d));
    }
    real_destroy_device(device, cb);
}

static VKAPI_ATTR void VKAPI_CALL seen_get_queue(VkDevice device, u32 family, u32 index, VkQueue *queue) {
    Seen *d = seen_device(device, "vkGetDeviceQueue");

    real_get_queue(device, family, index, queue);
    if (d != NULL) {
        d->queue = *queue;
    }
}

static VKAPI_ATTR VkResult VKAPI_CALL seen_wait_idle(VkDevice device) {
    const Seen *d = seen_device(device, "vkDeviceWaitIdle");
    const VkResult r = real_wait_idle(device);

    return d != NULL && d->lost ? VK_ERROR_DEVICE_LOST : r;
}

static VKAPI_ATTR VkResult VKAPI_CALL seen_submit(VkQueue queue, u32 count, const VkSubmitInfo *info, VkFence fence) {
    Seen *d = NULL;
    size_t i;

    for (i = 0; i < SDL_arraysize(seen); i++) {
        if (seen[i].device != VK_NULL_HANDLE && seen[i].queue == queue) {
            d = &seen[i];
        }
    }
    if (d == NULL) {
        puts("FAIL vkQueueSubmit on a device that is closed");
        n_wrong++;
        return real_submit(queue, count, info, fence);
    }
    if (d->lost) {
        return VK_ERROR_DEVICE_LOST;
    }
    if (loss != LOSS_NONE && loss_in-- == 0) {
        const int kind = loss;

        loss = LOSS_NONE;
        n_loss++;
        d->hits++;
        d->lost = kind != LOSS_ONCE;
        if (kind != LOSS_WAIT) {
            return VK_ERROR_DEVICE_LOST;
        }
    }
    return real_submit(queue, count, info, fence);
}

static VKAPI_ATTR VkResult VKAPI_CALL seen_wait_fences(VkDevice device, u32 count, const VkFence *fences, VkBool32 all, uint64_t timeout) {
    const Seen *d = seen_device(device, "vkWaitForFences");

    return d != NULL && d->lost ? VK_ERROR_DEVICE_LOST : real_wait_fences(device, count, fences, all, timeout);
}

static VKAPI_ATTR VkResult VKAPI_CALL seen_create_image(VkDevice device, const VkImageCreateInfo *info, const VkAllocationCallbacks *cb, VkImage *image) {
    Seen *d = seen_device(device, "vkCreateImage");
    const VkResult r = real_create_image(device, info, cb, image);

    if (d != NULL && r == VK_SUCCESS) {
        d->images++;
    }
    return r;
}

static VKAPI_ATTR void VKAPI_CALL seen_destroy_image(VkDevice device, VkImage image, const VkAllocationCallbacks *cb) {
    Seen *d = seen_device(device, "vkDestroyImage");

    if (d != NULL && image != VK_NULL_HANDLE) {
        d->images--;
    }
    real_destroy_image(device, image, cb);
}

static void plant_seen(void) {
#define PLANT(name, real, mine) \
    if (name != mine) { \
        real = name; \
        name = mine; \
    }
    PLANT(vkCreateDevice, real_create_device, seen_create_device)
    PLANT(vkDestroyDevice, real_destroy_device, seen_destroy_device)
    PLANT(vkGetDeviceQueue, real_get_queue, seen_get_queue)
    PLANT(vkDeviceWaitIdle, real_wait_idle, seen_wait_idle)
    PLANT(vkQueueSubmit, real_submit, seen_submit)
    PLANT(vkWaitForFences, real_wait_fences, seen_wait_fences)
    PLANT(vkCreateImage, real_create_image, seen_create_image)
    PLANT(vkDestroyImage, real_destroy_image, seen_destroy_image)
#undef PLANT
    plant();
}

#define ORDER_FRAMES 12u

static int any_lost(void) {
    size_t i;

    for (i = 0; i < SDL_arraysize(seen); i++) {
        if (seen[i].device != VK_NULL_HANDLE && seen[i].lost) {
            return 1;
        }
    }
    return 0;
}

/* The letters of `ops`, each with a digit behind it where it takes one (0 without):
 *   f    the next frame drawn; VRAM is read and must be the original renderer's
 *   s    the picture shown, as the frontend does it: VRAM read first, then the window, whose pixels are compared
 *   zN   scale N        rN   window size N       c o  the window closed, opened      p    another fit and filter (a new presenter)
 *   v w  the Vulkan renderer chosen, the original one chosen
 *   xN dN tN   a loss after N more submits, whosever they are: that submit alone, its device, its device noticed at the wait
 *   aN   the memory allocation after N more refused
 *   P O  the presenter's next submit fails; its next start fails
 * No letter asks the switch whether the renderer failed, but f, s, z and w, which do so in the game too: a failure met in s is
 * still unknown to the switch when the next letter runs. */
static void case_order(const char *ops, u32 scale) {
    static const int sizes[][2] = {{640, 480}, {320, 240}, {300, 700}, {641, 481}};
    static u16 words[ORDER_FRAMES + 1][PIXELS];
    const char *at;
    PcVideo *v = NULL;
    u32 k = 0, n = 0, pictures = 0, fallbacks = 0, hits_before = n_loss, opened_before = n_opened, failed_before = n_closed_failed;
    int fit = PC_USER_FIT_INTEGER, filter = PC_USER_FILTER_NEAREST;
    char why[256] = "", what[160];

    fresh();                                    /* the original renderer's run: the expected side */
    memcpy(words[0], gpu_select_vram(), sizeof(words[0]));
    for (at = ops; *at != '\0'; at++) {
        if (*at == 'f') {
            CHECK(n < ORDER_FRAMES, "too many frames in %s", ops);
            frame(n, 4000, 10, 1);
            n++;
            memcpy(words[n], gpu_select_vram(), sizeof(words[n]));
        }
    }
    vkdev_test_after_load(plant_seen);
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(scale);
    for (at = ops; *at != '\0'; at++) {
        const char op = *at;
        const int vulkan = gpu_select_mode() == GPU_SELECT_VULKAN;
        u32 arg = 0;

        snprintf(what, sizeof(what), "%s scale %u, letter %d (%c)", ops, scale, (int)(at - ops) + 1, op);
        if (at[1] >= '0' && at[1] <= '9') {
            arg = (u32)(*++at - '0');
        }
        switch (op) {
        case 'f':
            frame(k++, 4000, 10, 1);
            CHECK(memcmp(words[k], gpu_select_vram(), sizeof(words[k])) == 0, "%s: VRAM is not the original renderer's", what);
            break;
        case 's':
            CHECK(memcmp(words[k], gpu_select_vram(), sizeof(words[k])) == 0, "%s: VRAM is not the original renderer's", what);
            if (v != NULL) {
                show(v, gpu_select_mode() == GPU_SELECT_VULKAN);
                if (loss == LOSS_NONE && !any_lost() && gpu_vk_error() == NULL && vkpresent_test_current() != NULL) {
                    u32 w, h;

                    if (pc_video_shown(v, &w, &h) == NULL) {
                        break;                  /* lost with its presenter, which has started again: the next one is shown */
                    }
                    if (pc_video_direct(v) != 0) {
                        check_direct(v, gpu_select_scale(), fit, filter, what);
                    } else {
                        check_window(v, native_rgb, LW, LH, fit, filter, what);
                    }
                    pictures++;
                }
            }
            break;
        case 'z': (void)gpu_select_set_scale(arg, why, sizeof(why)); break;
        case 'r':
            CHECK(arg < SDL_arraysize(sizes), "%s: size %u", what, arg);
            if (v != NULL) {
                resize(sizes[arg][0], sizes[arg][1]);
            }
            break;
        case 'c':
            pc_video_close(v);
            v = NULL;
            break;
        case 'o':
            if (v == NULL) {
                v = open_window(fit, filter);
            }
            break;
        case 'p':
            fit = (fit + 1) % 3;
            filter = filter == PC_USER_FILTER_NEAREST ? PC_USER_FILTER_LINEAR : PC_USER_FILTER_NEAREST;
            if (v != NULL) {
                pc_video_set_picture(v, (PcUserFit)fit, (PcUserFilter)filter);
            }
            break;
        case 'v': (void)start_mode(GPU_SELECT_VULKAN, why, sizeof(why)); break;
        case 'w': to_mode(GPU_SELECT_SOFT); break;
        case 'x': case 'd': case 't':
            loss = op == 'x' ? LOSS_ONCE : op == 'd' ? LOSS_DEVICE : LOSS_WAIT;
            loss_in = arg;
            break;
        case 'a': alloc_at = alloc_calls + arg; break;
        case 'P': vkpresent_test_faults(VKPRESENT_FAULT_DEVICE_LOST); break;
        case 'O': vkpresent_test_faults(VKPRESENT_FAULT_OPEN); break;
        default: CHECK(0, "%s: no such letter", what);
        }
        fallbacks += vulkan && op != 'w' && gpu_select_mode() == GPU_SELECT_SOFT;
    }
    loss = LOSS_NONE;
    alloc_at = 0xFFFFFFFFu;
    vkpresent_test_faults(0);
    if (v != NULL) {
        pc_video_close(v);
    }
    CHECK(memcmp(words[k], gpu_select_vram(), sizeof(words[k])) == 0, "%s: VRAM is not the original renderer's at the end", ops);
    to_mode(GPU_SELECT_SOFT);
    CHECK(n_wrong == 0, "%s scale %u: %u wrong calls", ops, scale, n_wrong);
    CHECK(n_opened == n_closed, "%s scale %u: %u devices opened, %u closed", ops, scale, n_opened, n_closed);
    printf("order: %s scale %u: %u frames as the original renderer's, %u windows compared, %u losses, %u fallbacks, %u window devices closed "
           "after the renderer failed there, %u devices\n", ops, scale, k, pictures, n_loss - hits_before, fallbacks,
           n_closed_failed - failed_before, n_opened - opened_before);
}

static void case_orders(u32 first, u32 count) {
    static const char letters[] = "ffffsssssszzrrcooppvvwxxxdddttaPO";
    u32 seed;

    for (seed = first; seed < first + count; seed++) {
        char ops[96] = "fos";
        size_t at = 3;
        u32 frames = 1, left, scale;

        rnd_state = seed * 7919u + 11u;
        scale = 1 + below(4);
        for (left = 12 + below(20); left != 0; left--) {        /* the whole play first: frame() has its own random numbers */
            const char op = letters[below((u32)sizeof(letters) - 1)];

            if (op == 'f' && ++frames > ORDER_FRAMES) {
                continue;
            }
            ops[at++] = op;
            if (op == 'z') {
                ops[at++] = (char)('1' + below(4));
            } else if (op == 'r') {
                ops[at++] = (char)('0' + below(4));
            } else if (op == 'x' || op == 'd' || op == 't' || op == 'a') {
                ops[at++] = (char)('0' + below(6));
            }
        }
        ops[at] = '\0';
        case_order(ops, scale);
    }
    printf("orders: %u seeds, %u losses, %u window devices closed after the renderer failed there\n", count, n_loss, n_closed_failed);
}

/* ---- memory the program reads back ------------------------------------------------------------------------------------- */

/* The CPU driver has one memory type, which is everything at once. This stand-in shows it as the list NVIDIA's driver gives
 * (device memory, uncached, cached; the specification asks for the last two in that order), so a buffer in the wrong one is seen. `cached` 0: a device without the last. */
enum { DEVICE_MEMORY, UNCACHED, CACHED, LISTED };
#define MAPPED (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
static const VkMemoryPropertyFlags listed[LISTED] = {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, MAPPED, MAPPED | VK_MEMORY_PROPERTY_HOST_CACHED_BIT};
static int cached;
static PFN_vkGetPhysicalDeviceMemoryProperties real_properties;
static PFN_vkGetBufferMemoryRequirements real_buffer_needs;
static PFN_vkGetImageMemoryRequirements real_image_needs;
static PFN_vkCreateBuffer real_create_buffer;
static PFN_vkBindBufferMemory real_bind;
static struct { VkBuffer buffer; VkBufferUsageFlags usage; } made[64];
static struct { VkDeviceMemory memory; u32 type; } given[256];
static u32 n_made, n_given, n_read[LISTED], n_sent[LISTED];

static VKAPI_ATTR void VKAPI_CALL listed_properties(VkPhysicalDevice d, VkPhysicalDeviceMemoryProperties *out) {
    u32 i;

    real_properties(d, out);
    CHECK(out->memoryTypeCount == 1 && (out->memoryTypes[0].propertyFlags & (listed[DEVICE_MEMORY] | listed[CACHED])) == (listed[DEVICE_MEMORY] | listed[CACHED]),
          "this case needs the CPU driver and its one memory type");
    out->memoryTypeCount = cached ? LISTED : CACHED;
    for (i = 0; i < out->memoryTypeCount; i++) {
        out->memoryTypes[i].propertyFlags = listed[i];
        out->memoryTypes[i].heapIndex = 0;
    }
}

static VKAPI_ATTR void VKAPI_CALL listed_buffer_needs(VkDevice d, VkBuffer b, VkMemoryRequirements *out) {
    real_buffer_needs(d, b, out);
    out->memoryTypeBits = cached ? 7 : 3;
}

static VKAPI_ATTR void VKAPI_CALL listed_image_needs(VkDevice d, VkImage i, VkMemoryRequirements *out) {
    real_image_needs(d, i, out);
    out->memoryTypeBits = cached ? 7 : 3;
}

static VKAPI_ATTR VkResult VKAPI_CALL listed_allocate(VkDevice d, const VkMemoryAllocateInfo *info, const VkAllocationCallbacks *cb, VkDeviceMemory *memory) {
    VkMemoryAllocateInfo real = *info;
    VkResult r;

    real.memoryTypeIndex = 0;
    r = real_allocate(d, &real, cb, memory);
    CHECK(r == VK_SUCCESS && n_given < 256, "allocation %u: %d", n_given, (int)r);
    given[n_given].memory = *memory;
    given[n_given++].type = info->memoryTypeIndex;
    return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL listed_create_buffer(VkDevice d, const VkBufferCreateInfo *info, const VkAllocationCallbacks *cb, VkBuffer *buffer) {
    VkResult r = real_create_buffer(d, info, cb, buffer);

    CHECK(r == VK_SUCCESS && n_made < 64, "buffer %u: %d", n_made, (int)r);
    made[n_made].buffer = *buffer;
    made[n_made++].usage = info->usage;
    return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL listed_bind(VkDevice d, VkBuffer buffer, VkDeviceMemory memory, VkDeviceSize at) {
    u32 b = n_made, m = n_given;        /* the newest first: a handle is used again after its object is gone */

    while (b > 0 && made[b - 1].buffer != buffer) b--;
    while (m > 0 && given[m - 1].memory != memory) m--;
    CHECK(b > 0 && m > 0, "a buffer or memory nobody made");
    if (made[b - 1].usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) {
        n_read[given[m - 1].type]++;
    } else {
        n_sent[given[m - 1].type]++;
    }
    return real_bind(d, buffer, memory, at);
}

#define PUT(name, with, keep) if (name != with) { keep = name; name = with; }
static void plant_listed(void) {
    PUT(vkGetPhysicalDeviceMemoryProperties, listed_properties, real_properties)
    PUT(vkGetBufferMemoryRequirements, listed_buffer_needs, real_buffer_needs)
    PUT(vkGetImageMemoryRequirements, listed_image_needs, real_image_needs)
    PUT(vkAllocateMemory, listed_allocate, real_allocate)
    PUT(vkCreateBuffer, listed_create_buffer, real_create_buffer)
    PUT(vkBindBufferMemory, listed_bind, real_bind)
}

/* What the program reads back (the renderer's VRAM, the window's picture for the tests) lies in cached memory where the device has
 * it, and the pictures are right with either list. */
static void case_memory(void) {
    char line[256];

    pc_overlay_font_read(&font, &game_font);
    pc_overlay_test_card(&card, &font);
    vkdev_test_after_load(plant_listed);
    for (cached = 1; cached >= 0; cached--) {
        n_made = n_given = 0;
        memset(n_read, 0, sizeof(n_read));
        memset(n_sent, 0, sizeof(n_sent));
        sequence(cached ? "cached memory" : "no cached memory", line, sizeof(line));
        CHECK(strcmp(line, "started, ends in mode vulkan, scales 3 4 2, shown at 3 4 2, 0 fallback(s)") == 0, "%s", line);
        printf("memory: %s: read back from uncached %u, cached %u; sent from uncached %u, cached %u\n", cached ? "with a cached type" : "without one",
               n_read[UNCACHED], n_read[CACHED], n_sent[UNCACHED], n_sent[CACHED]);
        CHECK(n_read[DEVICE_MEMORY] == 0 && n_sent[DEVICE_MEMORY] == 0, "a mapped buffer in device memory");
        CHECK(n_read[cached ? UNCACHED : CACHED] == 0 && n_read[cached ? CACHED : UNCACHED] >= 2, "a buffer that is read back lies in the wrong memory");
        CHECK(n_sent[CACHED] == 0 && n_sent[UNCACHED] >= 1, "a buffer that is only written has moved");
    }
}

/* ---- the in-between pictures of 60 FPS -------------------------------------------------------------------------------- */

static u32 seeds_wanted, seeds_shift;

static u32 seeds(void) {
    return seeds_wanted;
}

static void moved(u32 *words, const u32 record[4], GpuVkCorner *exact) {
    (void)record, (void)exact;
    words[1] = (words[1] & 0xFFFF0000u) | ((words[1] + seeds_shift) & 0x7FFu);
}

/* the area's part of a picture of the whole VRAM at `scale` (RGBA, one word a pixel), in the window's 5 bits a channel */
static u8 *part_of(const u32 *whole, u32 scale) {
    const u32 w = LW * scale, h = LH * scale;
    u8 *rgb = malloc((size_t)w * h * 3);
    u32 x, y, c;

    CHECK(rgb != NULL, "memory");
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            const u8 *p = (const u8 *)&whole[(size_t)(area.y * scale + y) * 1024u * scale + area.x * scale + x];

            for (c = 0; c < 3; c++) {
                const u32 five = p[c] >> 3;

                rgb[((size_t)y * w + x) * 3 + c] = (u8)((five << 3) | (five >> 2));
            }
        }
    }
    return rgb;
}

static void ask(PcVideo *v, u32 step, u32 want, const u32 *whole, u32 scale, const char *what) {
    const PcVideoArea at = {area.x, area.y, step};
    u8 *rgb = part_of(whole, scale);

    pc_video_set_area(v, &at);
    CHECK(pc_video_present(v, native_rgb, LW, LH, err, sizeof(err)) == 0, "%s", err);
    CHECK(pc_video_direct(v) == scale && pc_video_between(v) == want, "%s: step %u asked, %u shown", what, step, pc_video_between(v));
    check_window(v, rgb, LW * scale, LH * scale, 1, PC_USER_FILTER_NEAREST, what);
    free(rgb);
}

static void case_between(u32 scale) {
    static const int sizes[][2] = {{640, 480}, {641, 481}, {1000, 333}, {300, 700}, {320, 240}, {1280, 960}};
    const size_t bytes = (size_t)PIXELS * scale * scale * sizeof(u32);
    u32 *own = malloc(bytes), *after = malloc(bytes), *step[3] = {malloc(bytes), malloc(bytes), malloc(bytes)};
    PcVideo *v;
    char what[96];
    u32 k, i, shown = 0, refused = 0, asked = 0, full = 0;

    CHECK(own && after && step[0] && step[1] && step[2], "memory");
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(scale);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize(640, 480);
    gpu_select_motion_lists();
    gpu_select_between_ahead(seeds);
    seeds_wanted = 0;
    frame(0, 7, 24, 0);
    show(v, 1);
    for (k = 1; k <= 18; k++) {
        const u32 n = 1 + k % 3, asks = 3 * n;

        seeds_wanted = n;
        gpu_select_gp1(0x05000000u | (((k - 1) & 1u) * LH << 10));      /* the flip: the copies are made here */
        draw_page(k, 7, 24, 0);
        area.y = (u16)((k & 1u) * LH);                                    /* the page drawn, which the display does not show yet */
        CHECK(gpu_vk_picture_pixels(own, 0), "frame %u: the picture could not be read", k);
        for (i = 0; i < n; i++) {
            seeds_shift = 5 + 9 * i;
            CHECK(!gpu_select_between_step(i + 1), "frame %u: step %u before it was drawn", k, i + 1);
            CHECK(gpu_select_between_walk(moved) && gpu_vk_between_pixels(step[i]), "frame %u: step %u was not drawn", k, i + 1);
            CHECK(memcmp(step[i], own, bytes) != 0 && (i == 0 || memcmp(step[i], step[i - 1], bytes) != 0), "frame %u: step %u is another's picture", k, i + 1);
        }
        CHECK(!gpu_select_between_walk(moved), "frame %u: more pictures than copies", k);
        CHECK(gpu_vk_picture_pixels(after, 0) && memcmp(own, after, bytes) == 0, "frame %u: the game's picture changed", k);
        rnd_state = 77u + k;
        for (i = 0; i < asks; i++) {
            const u32 s = below(n + 2);     /* 0: the game's own; n + 1: none of that number */

            if (i == 1) {       /* between two pictures of one frame: another size; every sixth frame full screen, and back in the next */
                const int want_full = k % 6 == 5;

                if (want_full != pc_video_fullscreen(v)) {
                    CHECK(pc_video_set_fullscreen(v, want_full, err, sizeof(err)) == 0 && SDL_SyncWindow(window()), "%s", err);
                }
                CHECK(pc_video_fullscreen(v) == want_full, "full screen is %d", !want_full);
                full += (u32)want_full;
                if (!want_full) resize(sizes[k % 6][0], sizes[k % 6][1]);
            }
            asked++;

            snprintf(what, sizeof(what), "between: scale %u frame %u ask %u", scale, k, i);
            ask(v, s, s <= n ? s : 0, s >= 1 && s <= n ? step[s - 1] : own, scale, what);
            shown += s >= 1 && s <= n;
        }
    }
    /* no room: one more allocation is granted each time, until all of a flip's are */
    if (pc_video_fullscreen(v)) CHECK(pc_video_set_fullscreen(v, 0, err, sizeof(err)) == 0 && SDL_SyncWindow(window()), "%s", err);
    resize(640, 480);
    plant();
    for (i = 0;; i++) {
        const u32 to = scale == 1 ? 2 : 1;

        to_scale(to);           /* new images: every set is gone, and with it the memory of the refusal */
        to_scale(scale);
        seeds_wanted = 3;
        frame(k, 7, 24, 0);     /* a list of its own from here on */
        alloc_refused = 0;
        to_scale(to);
        to_scale(scale);
        alloc_from = alloc_calls + i;
        gpu_select_gp1(0x05000000u | ((k & 1u) * LH << 10));
        alloc_from = 0xFFFFFFFFu;
        k++;
        draw_page(k, 7, 24, 0);
        area.y = (u16)((k & 1u) * LH);
        CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && !gpu_vk_error(), "allocation %u refused: the renderer is lost", i);
        if (alloc_refused == 0) break;
        refused++;
        CHECK(!gpu_select_between_room() && !gpu_select_between_walk(moved) && !gpu_select_between_step(1), "allocation %u refused: a picture all the same", i);
        CHECK(gpu_vk_picture_pixels(own, 0), "the picture could not be read");
        ask(v, 1, 0, own, scale, "between: no room");
    }
    CHECK(gpu_select_between_room() && gpu_select_between_walk(moved) && gpu_select_between_step(1), "no picture though every allocation was granted");
    CHECK(refused >= 6, "%u allocations refused", refused);
    gpu_select_between_ahead(NULL);
    CHECK(!gpu_select_between_step(1), "a step after the end");
    gpu_select_framelist(0, 0);
    pc_video_close(v);
    printf("between: scale %u, %u pictures asked for, %u of them in between, %u times full screen, %u window pixels compared, %u allocations refused\n",
           scale, asked, shown, full, n_pixels, refused);
    free(own), free(after), free(step[0]), free(step[1]), free(step[2]);
}

/* ---- rules ------------------------------------------------------------------------------------------------------------ */

static void case_rules(void) {
    char why[256] = "";

    fresh();
    CHECK(gpu_select_scale() == 1, "scale %u at the start", gpu_select_scale());
    CHECK(gpu_select_set_scale(0, why, sizeof(why)) == -1 && strstr(why, "1..8") != NULL, "scale 0: %s", why);
    CHECK(gpu_select_set_scale(9, why, sizeof(why)) == -1 && strstr(why, "1..8") != NULL, "scale 9: %s", why);
    CHECK(gpu_select_set_scale(4, why, sizeof(why)) == 0 && gpu_select_scale() == 1, "the original renderer has scale %u", gpu_select_scale());
    to_mode(GPU_SELECT_VULKAN);
    CHECK(gpu_select_scale() == 4, "the scale asked before the start: %u in force", gpu_select_scale());
    to_scale(2);
    to_mode(GPU_SELECT_SOFT);
    CHECK(gpu_select_scale() == 1, "scale %u on the original renderer", gpu_select_scale());
    to_mode(GPU_SELECT_VULKAN);
    CHECK(gpu_select_scale() == 2, "scale %u at the second start", gpu_select_scale());
    to_scale(1);
    to_mode(GPU_SELECT_SHADOW);
    CHECK(gpu_select_set_scale(2, why, sizeof(why)) == -1 && strstr(why, "its scale stays 1") != NULL, "shadow and scale 2: %s", why);
    CHECK(gpu_select_scale() == 1 && gpu_select_mode() == GPU_SELECT_SHADOW, "the shadow mode's scale");
    CHECK(gpu_select_set_scale(1, why, sizeof(why)) == 0, "shadow and scale 1: %s", why);
    frame(0, 3, 12, 1);
    to_mode(GPU_SELECT_SOFT);
    puts("rules: range, the original renderer, the scale kept for the start, the shadow mode");
}

/* the page as the window shows it: step 0 or 1, with the renderer's text layers or without them */
static u8 *text_shown(PcVideo *v, u32 step, int layers, u32 *size) {
    const PcVideoArea at = {area.x, area.y, step};
    u32 w, h;

    if (!layers) gpu_select_layers(0);
    pc_video_set_area(v, &at);
    CHECK(pc_video_present(v, native_rgb, LW, LH, err, sizeof(err)) == 0, "%s", err);
    CHECK(pc_video_between(v) == step, "step %u asked, %u shown", step, pc_video_between(v));
    u8 *out = copy_shown(v, &w, &h);
    *size = w * h * 4;
    return out;
}

static void case_between_text(void) {
    const u32 page = 256;       /* a page of the game's: the renderer keeps text layers for y 0 and 256 only */
    u32 size[4];

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(1);
    pc_option_start();
    CHECK(!pc_option_set(PC_OPT_UPSCALER, 1), "FSR 1");
    PcVideo *v = open_window(PC_USER_FIT_STRETCH, PC_USER_FILTER_NEAREST);
    resize(LW * 2, LH * 2);
    gpu_select_motion_lists();
    gpu_select_between_ahead(seeds);
    seeds_wanted = 0;
    frame(0, 7, 24, 0);
    show(v, 1);     /* the first picture shown brings the renderer to the window's device: a copy made before it is gone */
    seeds_wanted = 1;
    seeds_shift = 40;
    gpu_select_gp1(0x05000000u);
    gpu_select_layers(1);
    GP0(0xE100050Au, 0xE2000000u, 0xE3000000u | (page << 10), 0xE4000000u | ((page + LH - 1u) << 10) | (LW - 1u), 0xE5000000u | (page << 11), 0xE6000000u);
    GP0(CMD(2, 0x202020), XY(0, page), XY(LW, LH));
    gpu_vk_projected(1);
    GP0(CMD(0x20, 0xe03080), XY(20,10), XY(220,10), XY(20,220));
    GP0(CMD(0x60, 0xffffff), XY(100,100), XY(2,20));
    GP0(CMD(0x60, 0xffffff), XY(102,100), XY(12,2));
    CHECK(gpu_select_between_walk(moved) && gpu_select_between_step(1), "no picture in between");
    area.y = page;
    u8 *whole = text_shown(v, 1, 1, &size[0]), *own = text_shown(v, 0, 1, &size[1]);
    u8 *plain = text_shown(v, 1, 0, &size[2]), *own_plain = text_shown(v, 0, 0, &size[3]);
    CHECK(size[0] == size[1] && size[1] == size[2] && size[2] == size[3], "windows of other sizes");
    CHECK(memcmp(own, own_plain, size[0]) != 0, "the game's own picture has no text layer: nothing was tested");
    CHECK(memcmp(plain, own_plain, size[0]) != 0, "the picture in between is the game's own: nothing was tested");
    CHECK(memcmp(whole, plain, size[0]) == 0, "the text layers of the game's own picture lie over the one in between");
    gpu_select_between_ahead(NULL);
    gpu_select_framelist(0, 0);
    pc_video_close(v);
    free(whole), free(own), free(plain), free(own_plain);
}

int main(int argc, char **argv) {
    const char *name = argc >= 2 ? argv[1] : "";

    setvbuf(stdout, NULL, _IOLBF, 0);       /* what was said before a crash is read too */

    if (strcmp(name, "letters") == 0) case_letters();
    else if (strcmp(name, "shown") == 0 && argc == 3) case_shown((u32)atoi(argv[2]));
    else if (strcmp(name, "overlay") == 0) case_overlay();
    else if (strcmp(name, "edge") == 0) case_edge();
    else if (strcmp(name, "change") == 0 && argc == 4) case_change((u32)atoi(argv[2]), (u32)atoi(argv[3]));
    else if (strcmp(name, "alloc") == 0 && argc == 3) case_alloc(argv[2]);
    else if (strcmp(name, "limit") == 0) case_limit();
    else if (strcmp(name, "opening") == 0 && argc == 5) case_opening((u32)atoi(argv[2]), (u32)atoi(argv[3]), (u32)atoi(argv[4]));
    else if (strcmp(name, "waiting") == 0) case_waiting();
    else if (strcmp(name, "lost") == 0) case_lost();
    else if (strcmp(name, "order") == 0 && argc == 4) case_order(argv[2], (u32)atoi(argv[3]));
    else if (strcmp(name, "orders") == 0 && argc == 4) case_orders((u32)atoi(argv[2]), (u32)atoi(argv[3]));
    else if (strcmp(name, "between") == 0 && argc == 3) case_between((u32)atoi(argv[2]));
    else if (strcmp(name, "between-text") == 0) case_between_text();
    else if (strcmp(name, "rules") == 0) case_rules();
    else if (strcmp(name, "memory") == 0) case_memory();
    else CHECK(0, "no case \"%s\"", name);
    puts("scaleplay: PASS");
    return 0;
}
