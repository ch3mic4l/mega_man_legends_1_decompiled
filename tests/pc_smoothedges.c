/* "Smooth edges" (docs/design-2.0/smooth-edges.md) on synthetic input: our own frames through the sink switch, the game's window
 * code and the Vulkan presenter on SDL's offscreen video driver, and the window's pixels as shown read back. The frames, the
 * window and its checks are tests/pc_scaleplay.c's, included here. One case per run: tests/test_pc_smoothedges.py
 * (`make pc-vk-smoothedges-test`). No game data.
 *
 * THE DEFINITION: with the option on at scale N the window shows, for each pixel of the picture at N, the mean in linear light of
 * the 2 x 2 samples of the picture drawn at 2N; every flat picture, every picture from memory and every scale above 4 shows what
 * it shows with the option off; the game's VRAM is the same.
 *
 *   flat N          60 random frames of fills, rectangles, sprites and sprite quads: the window equals the original picture enlarged
 *   shrink N        random frames of every primitive against the mean worked out here from the renderer's own read of the image at 2N
 *   memory          a 24-bit picture and one from memory: the same bytes in the window with the option on and off
 *   limit           the option's factor, its reason and its lines at the scales 1 to 8, and the picture above 4
 *   room            a device with room for the picture at N and not at 2N
 *   fsr N           with FSR 1 on as well: the window is what FSR 1 makes of the shrunk picture handed to it from memory
 *   both FIRST COUNT  random changes of scale, option, FSR 1 and window size: the first picture after each is that same one
 *   alloc MODE      a failed memory allocation planted at each allocation in turn (MODE once: that one; from: it and all later)
 *   filters DIR FILE...   the same frames at scale 4 in a window of 1920 x 1440: neither filter, the option, FSR 1, both (for the sheet)
 *   scenes DIR N K FILE...   captured frames of the game (tools/pc/smooth_edges.py makes and judges them): each replayed at scale N,
 *                   drawn K times larger, shown in a window of N times its size, which is written to DIR/NAME-N-K.ppm; with K = 0 the
 *                   flat mask instead, DIR/NAME-mask.pgm (scene_mask), the half-texel ties, DIR/NAME-ties.pgm (tie_mask), and the
 *                   original renderer's picture, DIR/NAME-soft.ppm. Compiled with -DBEFORE it runs on the code before the option
 *   ties            mark_ties on quads whose ties are worked out by hand
 *   cost N K PASSES FILE...   the milliseconds a captured frame takes, drawn and shown (tools/pc/smooth_edges.py cost)
 *   random A B      orders A..A+B-1: the option, the scale, the renderer and the window's size changed at random between frames */
#define main scaleplay_main
#include "pc_scaleplay.c"
#undef main

#ifndef BEFORE
#include "../src/pc/features/options/option_table.h"
#include "../src/pc/features/smooth_edges.h"
#endif

#ifndef BEFORE
#define ORDERS_STEPS 24u

/* the renderer drawing at n x k, shown at n: what the option asks for */
static void to_picture(u32 n, u32 k) {
    char why[256] = "";

    CHECK(gpu_select_set_picture(n, k, why, sizeof(why)) == 0, "scale %u drawn %u times larger refused: %s", n, k, why);
    CHECK(gpu_select_scale() == n && gpu_select_shrink() == k, "asked %u x %u, in force %u x %u", n, k, gpu_select_scale(), gpu_select_shrink());
}

static double light(double c) {
    return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

static double curve(double l) {
    return l <= 0.0031308 ? l * 12.92 : 1.055 * pow(l, 1.0 / 2.4) - 0.055;
}

/* The definition worked out in double precision from the renderer's own read of the larger image. `same` counts the blocks of
 * four equal samples, whose value is theirs. The caller frees the result (3 doubles a pixel). */
static double *shrunk(u32 n, u32 *same) {
    const u32 w = LW * n, h = LH * n;
    u8 *big = scaled_rgb(n * 2);
    double *out = malloc((size_t)w * h * 3 * sizeof(double));
    u32 x, y, c;

    CHECK(out != NULL, "memory");
    *same = 0;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            u32 equal = 0;

            for (c = 0; c < 3; c++) {
                const u8 *a = big + ((size_t)(2 * y) * 2 * w + 2 * x) * 3 + c, *b = a + (size_t)2 * w * 3;
                const u32 v[4] = {a[0], a[3], b[0], b[3]};

                equal += v[0] == v[1] && v[0] == v[2] && v[0] == v[3];
                out[((size_t)y * w + x) * 3 + c] =
                    255.0 * curve((light(v[0] / 255.0) + light(v[1] / 255.0) + light(v[2] / 255.0) + light(v[3] / 255.0)) / 4.0);
            }
            *same += equal == 3;
        }
    }
    free(big);
    return out;
}

/* The window, which has the picture's size at n, against the definition: within one of 255 for the device's arithmetic, exact
 * where the four samples are equal. Returns the pixels that are a mix of unequal samples. */
static u32 check_shrunk(PcVideo *v, u32 n, const char *what) {
    u32 same, sw = 0, sh = 0, mixed = 0;
    double *want = shrunk(n, &same);
    const u8 *shown = pc_video_shown(v, &sw, &sh);
    size_t i;
    u32 c;

    CHECK(pc_video_direct(v) == n, "%s: direct %u, scale %u", what, pc_video_direct(v), n);
    CHECK(shown != NULL && sw == LW * n && sh == LH * n, "%s: shown %ux%u", what, sw, sh);
    for (i = 0; i < (size_t)sw * sh; i++) {
        int whole = 1;

        for (c = 0; c < 3; c++) {
            const double w = want[i * 3 + c], off = fabs(shown[i * 4 + c] - w);

            whole = whole && fabs(w - floor(w + 0.5)) < 1e-6;
            CHECK(off <= 1.0, "%s: %u,%u channel %u is %u, the mean is %.2f", what, (u32)(i % sw), (u32)(i / sw), c, shown[i * 4 + c], w);
        }
        mixed += !whole;
    }
    CHECK(mixed + same <= sw * sh, "%s: %u mixed and %u equal of %u", what, mixed, same, sw * sh);
    free(want);
    n_pixels += sw * sh;
    return mixed;
}

/* ---- flat -------------------------------------------------------------------------------------------------------------- */

/* page k & 1 with only what the renderer draws as whole original pixels: the menus', the texts' and the HUD's primitives */
static void flat_frame(u32 k, u32 seed) {
    const u32 py = (k & 1u) * LH;
    u32 i;

    rnd_state = seed * 2654435761u + k * 40503u + 1u;
    GP0(0xE1000000u | 0x050Au, 0xE2000000u, 0xE3000000u | (py << 10), 0xE4000000u | ((py + LH - 1u) << 10) | (LW - 1u),
        0xE5000000u | (py << 11), 0xE6000000u);
    GP0(CMD(0x02, rnd()), XY(0, py), XY(LW, LH));
    for (i = 0; i < 40; i++) {
        const u32 c = rnd(), x = below(340), y = below(260), w = below(60) + 1, h = below(60) + 1, u = below(4), v = below(4);

        switch (below(6)) {
        case 0: GP0(CMD(0x60, c), XY(x, y), XY(w, h)); break;
        case 1: GP0(CMD(0x62, c), XY(x, y), XY(w, h)); break;
        case 2: GP0(CMD(0x02, c), XY(below(300), py + below(200)), XY(w, below(40) + 1)); break;
        case 3: GP0(CMD(0x64, c), XY(x, y), UV(u, v, 0), XY(w, h)); break;
        case 4: GP0(CMD(0x28, c), XY(x, y), XY(x + w, y), XY(x, y + h), XY(x + w, y + h)); break;
        default: GP0(CMD(0x2C, c), XY(x, y), UV(u, v, 0), XY(x + w, y), UV(u + w, v, 0x010A), XY(x, y + h), UV(u, v + h, 0), XY(x + w, y + h), UV(u + w, v + h, 0)); break;
        }
    }
    gpu_select_gp1(0x05000000u | (py << 10));
}

static void case_flat(u32 n) {
    PcVideo *v;
    u32 k;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize((int)(LW * n), (int)(LH * n));
    to_picture(n, 2);
    for (k = 0; k < 60; k++) {
        char what[64];

        snprintf(what, sizeof(what), "flat frame %u at scale %u", k, n);
        flat_frame(k, 900 + n);
        show(v, 1);
        CHECK(pc_video_direct(v) == n, "%s: direct %u", what, pc_video_direct(v));
        check_window(v, native_rgb, LW, LH, 1, PC_USER_FILTER_NEAREST, what);
    }
    pc_video_close(v);
    printf("flat: scale %u, %u frames, %u window pixels equal to the original picture enlarged\n", n, k, n_pixels);
}

/* ---- shrink ------------------------------------------------------------------------------------------------------------ */

static void case_shrink(u32 n) {
    static const int sizes[][2] = {{641, 481}, {1000, 333}, {300, 700}};
    static const int fits[3] = {PC_USER_FIT_4_3, PC_USER_FIT_INTEGER, PC_USER_FIT_STRETCH};
    u32 fit, filter, i, k = 0, mixed = 0, pictures = 0;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_picture(n, 2);
    for (fit = 0; fit < 3; fit++) {
        for (filter = 0; filter < 2; filter++) {
            const int f = filter ? PC_USER_FILTER_LINEAR : PC_USER_FILTER_NEAREST;
            PcVideo *v = open_window(fits[fit], f);
            u8 *rgb = malloc((size_t)LW * n * LH * n * 3), *shown;
            char what[96];
            u32 w, h, p;

            CHECK(rgb != NULL, "memory");
            snprintf(what, sizeof(what), "scale %u fit %u filter %u", n, fit, filter);
            resize((int)(LW * n), (int)(LH * n));
            show(v, 1);     /* the first picture moves the renderer to the window's device, which leaves enlarged original pixels */
            frame(k, 300 + k, 40, 0);
            show(v, 1);
            mixed += check_shrunk(v, n, what);
            shown = copy_shown(v, &w, &h);
            for (p = 0; p < w * h; p++) {
                memcpy(rgb + (size_t)p * 3, shown + (size_t)p * 4, 3);
            }
            for (i = 0; i < SDL_arraysize(sizes); i++) {        /* the same picture in other windows: placed and filtered as any other */
                resize(sizes[i][0], sizes[i][1]);
                show(v, 1);
                check_window(v, rgb, w, h, (int)fit, f, what);
                pictures++;
            }
            free(shown);
            free(rgb);
            pc_video_close(v);
            k++;
        }
    }
    CHECK(mixed > 2000, "only %u pixels were a mix of unequal samples", mixed);
    printf("shrink: scale %u, %u pictures and %u more windows, %u pixels compared, %u of them a mix of unequal samples\n", n, k, pictures, n_pixels, mixed);
}

/* ---- memory ------------------------------------------------------------------------------------------------------------ */

static void case_from_memory(void) {
    static u8 deep[LW * LH * 3];
    PcVideo *v;
    u32 n, i, same = 0;

    fresh();
    to_mode(GPU_SELECT_VULKAN);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    rnd_state = 77;
    for (i = 0; i < sizeof(deep); i++) {
        deep[i] = (u8)(rnd() >> 11);            /* all 8 bits of a channel: a 24-bit display's picture */
    }
    for (n = 1; n <= 4; n++) {
        u32 k, w = 0, h = 0, w1 = 0, h1 = 0;
        u8 *off[2] = {NULL, NULL};

        resize((int)(LW * n), (int)(LH * n));
        for (k = 1; k <= 2; k++) {
            u8 *got;

            to_picture(n, k);
            frame(n, n, 24, 0);
            show(v, 1);                         /* a picture of the scene before it: what a movie follows */
            CHECK(pc_video_present(v, deep, LW, LH, err, sizeof(err)) == 0 && pc_video_direct(v) == 0, "%s", err);
            check_window(v, deep, LW, LH, 1, PC_USER_FILTER_NEAREST, "24-bit");
            got = copy_shown(v, &w, &h);
            if (k == 1) {
                off[0] = got;
            } else {
                CHECK(memcmp(off[0], got, (size_t)w * h * 4) == 0, "the 24-bit picture differs with the option at scale %u", n);
                free(got);
            }
            show(v, 0);
            check_window(v, native_rgb, LW, LH, 1, PC_USER_FILTER_NEAREST, "from memory");
            got = copy_shown(v, &w1, &h1);
            if (k == 1) {
                off[1] = got;
            } else {
                CHECK(memcmp(off[1], got, (size_t)w1 * h1 * 4) == 0, "the picture from memory differs with the option at scale %u", n);
                free(got);
                same += 2;
            }
        }
        free(off[0]);
        free(off[1]);
    }
    pc_video_close(v);
    printf("memory: %u pictures the same with the option on and off, %u window pixels compared\n", same, n_pixels);
}

/* ---- limit ------------------------------------------------------------------------------------------------------------- */

static void case_limit4(void) {
    char *argv[] = {"pc_game", "--smooth-edges", "--other", NULL};
    char why[256] = "";
    PcVideo *v;
    int argc = 3, n;

    CHECK(pc_smooth_edges_option() == 0 && pc_smooth_edges_factor(1) == 1, "on without being asked for");
    pc_smooth_edges_args(&argc, argv);
    CHECK(argc == 2 && strcmp(argv[1], "--other") == 0 && argv[2] == NULL && pc_smooth_edges_option() == 1, "the switch");
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    for (n = 1; n <= 8; n++) {
        const u32 k = pc_smooth_edges_factor(n);
        const char *reason = pc_smooth_edges_reason(n);

        CHECK(k == (n <= 4 ? 2u : 1u), "factor %u at scale %d", k, n);
        CHECK((reason == NULL) == (n <= 4), "reason \"%s\" at scale %d", reason ? reason : "", n);
        printf("limit: scale %d factor %u: %s\n", n, k, reason ? reason : "-");
        to_picture((u32)n, k);
        fflush(stdout);
        pc_smooth_edges_tell(n, gpu_select_shrink(), "");
        {
            GpuVkStats st;

            gpu_vk_stats(&st);
            printf("memory: scale %d drawn %u times larger: the renderer holds %zu bytes\n", n, k, st.allocation_bytes);
        }
        if (n > 4) {                    /* the picture without the option */
            char what[32];

            snprintf(what, sizeof(what), "scale %d", n);
            resize((int)LW * n, (int)LH * n);
            frame((u32)n, 40, 24, 0);
            show(v, 1);
            check_direct(v, (u32)n, 1, PC_USER_FILTER_NEAREST, what);
        }
    }
    CHECK(gpu_select_set_picture(5, 2, why, sizeof(why)) == -1 && strstr(why, "beyond 8") != NULL, "5 x 2: \"%s\"", why);
    CHECK(gpu_select_set_picture(1, 0, why, sizeof(why)) == -1, "a factor of 0 was taken");
    pc_video_close(v);
    printf("limit: %u window pixels compared above scale 4\n", n_pixels);
}

/* ---- FSR 1 on the shrunk picture ------------------------------------------------------------------------------------------ */

static void upscaler(int on) {
    CHECK(pc_option_set(PC_OPT_UPSCALER, on) == 0 && pc_option(PC_OPT_UPSCALER) == on, "the row Upscaler refused %d", on);
}

/* The picture at its own size, as three bytes a pixel: no filter of the window touches it there, FSR 1 on or off, and with the
 * option on it is the mean worked out in this program. The caller frees it. */
static u8 *own_size(PcVideo *v, u32 n, u32 shrink, const char *what) {
    u32 w, h, p;
    u8 *shown;

    resize((int)(LW * n), (int)(LH * n));
    show(v, 1);
    if (shrink == 2) {
        (void)check_shrunk(v, n, what);
    } else {
        check_direct(v, n, 2, PC_USER_FILTER_NEAREST, what);
    }
    shown = copy_shown(v, &w, &h);
    CHECK(w == LW * n && h == LH * n, "%s: %ux%u", what, w, h);
    for (p = 0; p < w * h; p++) {
        memmove(shown + (size_t)p * 3, shown + (size_t)p * 4, 3);
    }
    return shown;
}

/* `got`, a window the renderer's own picture was shown in, against the window of `rgb` (the picture at n) given from memory: the
 * presenter then has nothing to shrink, and what FSR 1 makes of such a picture is compared with AMD's in test_pc_vkpresent.py */
static void check_twin(PcVideo *v, const u8 *got, u32 w, u32 h, const u8 *rgb, u32 n, const char *what) {
    const u8 *twin;
    u32 tw = 0, th = 0, p;

    resize((int)w, (int)h);
    CHECK(pc_video_present(v, rgb, LW * n, LH * n, err, sizeof(err)) == 0 && pc_video_direct(v) == 0, "%s: %s", what, err);
    twin = pc_video_shown(v, &tw, &th);
    CHECK(twin != NULL && tw == w && th == h, "%s: the twin is %ux%u, not %ux%u", what, tw, th, w, h);
    for (p = 0; p < w * h; p++) {
        CHECK(memcmp(got + (size_t)p * 4, twin + (size_t)p * 4, 3) == 0, "%s: %u,%u of %ux%u is %u,%u,%u; the picture given from memory shows %u,%u,%u", what,
              p % w, p / w, w, h, got[p * 4], got[p * 4 + 1], got[p * 4 + 2], twin[p * 4], twin[p * 4 + 1], twin[p * 4 + 2]);
    }
    n_pixels += w * h;
}

static void case_fsr(u32 n) {
    const u32 pw = LW * n, ph = LH * n;
    const u32 sizes[][3] = {{pw * 5 / 3, ph * 5 / 3, 1}, {pw + 1, ph + 1, 1}, {pw * 9 / 4, ph + 7, 1}, {pw * 2, ph, 0}, {pw, ph * 2, 0}, {pw * 3 / 4, ph * 2, 0}};
    u32 filter, i, larger = 0, passed_on = 0;

    pc_option_start();
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    to_picture(n, 2);
    for (filter = 0; filter < 2; filter++) {
        PcVideo *v = open_window(PC_USER_FIT_STRETCH, filter ? PC_USER_FILTER_LINEAR : PC_USER_FILTER_NEAREST);
        u8 *rgb;
        char what[96];

        show(v, 1);
        frame(filter, 400 + n, 40, 0);
        snprintf(what, sizeof(what), "FSR 1 scale %u filter %u", n, filter);
        upscaler(1);
        rgb = own_size(v, n, 2, what);
        for (i = 0; i < SDL_arraysize(sizes); i++) {
            u32 w, h, w0, h0;
            u8 *on, *off;

            resize((int)sizes[i][0], (int)sizes[i][1]);
            upscaler(0);
            show(v, 1);
            CHECK(pc_video_direct(v) == n, "%s: direct %u", what, pc_video_direct(v));
            off = copy_shown(v, &w0, &h0);
            upscaler(1);
            show(v, 1);
            CHECK(pc_video_direct(v) == n, "%s: direct %u", what, pc_video_direct(v));
            on = copy_shown(v, &w, &h);
            CHECK(w == w0 && h == h0 && w == sizes[i][0] && h == sizes[i][1], "%s: %ux%u and %ux%u", what, w, h, w0, h0);
            check_twin(v, on, w, h, rgb, n, what);
            CHECK((memcmp(on, off, (size_t)w * h * 4) != 0) == (int)sizes[i][2], "%s: FSR 1 %s a window of %ux%u", what,
                  sizes[i][2] ? "left alone" : "changed", w, h);
            larger += sizes[i][2];
            passed_on += !sizes[i][2];
            free(on);
            free(off);
        }
        free(rgb);
        upscaler(0);
        pc_video_close(v);
    }
    printf("fsr: scale %u, %u windows of FSR 1 on the shrunk picture and %u it leaves to the filter, %u pixels compared\n", n, larger, passed_on, n_pixels);
}

/* ---- room -------------------------------------------------------------------------------------------------------------- */

static void case_room(void) {
    char why[256] = "";
    PcVideo *v;

    vkdev_test_after_load(plant);
    alloc_above = (VkDeviceSize)1024 * 3 * 512 * 3 * 4 + (1u << 20);    /* an image of scale 3, not one of 4 */
    fresh();
    to_mode(GPU_SELECT_VULKAN);
    CHECK(gpu_select_set_picture(2, 2, why, sizeof(why)) == 0, "2 x 2 on a small device: %s", why);
    CHECK(gpu_select_scale() == 2 && gpu_select_shrink() == 1, "in force: scale %u shrunk by %u", gpu_select_scale(), gpu_select_shrink());
    CHECK(alloc_refused >= 1 && smallest_refused > alloc_above && largest_given <= alloc_above, "refused %u", alloc_refused);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    resize(640, 480);
    frame(0, 5, 24, 0);
    show(v, 1);
    check_direct(v, 2, 1, PC_USER_FILTER_NEAREST, "2 x 2 asked on a device with room for 3");
    CHECK(gpu_select_set_picture(1, 2, why, sizeof(why)) == 0 && gpu_select_scale() == 1 && gpu_select_shrink() == 2, "1 x 2 fits: %s", why);
    resize(320, 240);
    frame(1, 5, 40, 0);
    show(v, 1);
    (void)check_shrunk(v, 1, "1 x 2 on the same device");
    pc_video_close(v);
    puts("room: 2 x 2 asked, scale 2 shown without the option; 1 x 2 fits and is shown with it");
}

/* ---- alloc ------------------------------------------------------------------------------------------------------------- */

static u32 check_shown(PcVideo *v, const char *what) {
    const u32 n = gpu_select_scale();

    if (vkpresent_test_current() != NULL && pc_video_direct(v) != 0 && gpu_select_shrink() == 2) {
        resize((int)(LW * n), (int)(LH * n));
        show(v, 1);
        if (vkpresent_test_current() != NULL && pc_video_direct(v) != 0 && gpu_select_shrink() == 2) {
            (void)check_shrunk(v, n, what);
            return n;
        }
    }
    return check_any(v, what);
}

/* a short play with the option: 1 x 2 before the window, then 2 x 2, off, 3 x 1, 1 x 2 again, the window closed */
static void smooth_sequence(const char *what, int once, char *line, size_t line_size) {
    static const u32 steps[][2] = {{1, 2}, {2, 2}, {2, 1}, {3, 1}, {1, 2}};
    char why[256] = "", list[128] = "";
    GpuSelectStats st;
    PcVideo *v = NULL;
    u32 i;

    fresh();
    (void)gpu_select_set_mode(GPU_SELECT_VULKAN, 1, why, sizeof(why));
    for (i = 0; i < SDL_arraysize(steps); i++) {
        size_t at = strlen(list);

        (void)gpu_select_set_picture(steps[i][0], steps[i][1], why, sizeof(why));
        frame(i, 77, 12, 1);
        if (v == NULL) {
            v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
            resize(640, 480);
        }
        show(v, gpu_select_mode() == GPU_SELECT_VULKAN);
        (void)check_shown(v, what);
        CHECK(gpu_select_scale() <= steps[i][0] && gpu_select_shrink() <= steps[i][1], "%s: step %u: %u x %u", what, i, gpu_select_scale(), gpu_select_shrink());
        /* one refusal costs the larger picture and not the player's scale, or one scale where there is no larger picture */
        CHECK(!once || gpu_select_mode() != GPU_SELECT_VULKAN || gpu_select_scale() + (steps[i][1] == 1 && steps[i][0] > 1) >= steps[i][0],
              "%s: step %u: one refusal took scale %u to %u", what, i, steps[i][0], gpu_select_scale());
        snprintf(list + at, sizeof(list) - at, " %ux%u", gpu_select_scale(), gpu_select_shrink());
    }
    pc_video_close(v);
    frame(i, 77, 12, 1);
    memcpy(seq_words, gpu_select_vram(), sizeof(seq_words));
    gpu_select_stats(&st);
    snprintf(line, line_size, "ends in mode %s, pictures%s, %u fallback(s)", gpu_select_mode() == GPU_SELECT_VULKAN ? "vulkan" : "original", list, st.fallbacks);
    to_mode(GPU_SELECT_SOFT);
}

static void case_smooth_alloc(const char *mode) {
    static u16 clean[PIXELS];
    const int from = strcmp(mode, "from") == 0;
    char line[256];
    u32 total, i, without = 0;

    CHECK(from || strcmp(mode, "once") == 0, "alloc takes once or from");
    vkdev_test_after_load(plant);
    smooth_sequence("no failure", 1, line, sizeof(line));
    total = alloc_calls;
    CHECK(alloc_refused == 0 && total >= 10, "%u allocations, %u refused", total, alloc_refused);
    CHECK(strcmp(line, "ends in mode vulkan, pictures 1x2 2x2 2x1 3x1 1x2, 0 fallback(s)") == 0, "without a failure: %s", line);
    memcpy(clean, seq_words, sizeof(clean));
    printf("alloc: %u allocations in the play without a failure\n", total);
    for (i = 0; i < total; i++) {
        char what[48];

        snprintf(what, sizeof(what), "allocation %u %s", i, from ? "and all later" : "only");
        alloc_calls = alloc_refused = 0;
        alloc_at = from ? 0xFFFFFFFFu : i;
        alloc_from = from ? i : 0xFFFFFFFFu;
        smooth_sequence(what, !from, line, sizeof(line));
        CHECK(alloc_refused >= 1, "%s: the planted failure was never reached (%u calls)", what, alloc_calls);
        CHECK(memcmp(clean, seq_words, sizeof(clean)) == 0, "%s: VRAM differs from the play without a failure", what);
        without += strstr(line, "1x2 2x2 2x1 3x1 1x2") == NULL && strstr(line, "mode vulkan") != NULL;
        printf("alloc: %s refused (%u refusals): %s\n", what, alloc_refused, line);
    }
    CHECK(from || without >= 1, "no refusal cost only the larger picture");
    printf("alloc %s: %u of %u planted failures survived; %u kept the renderer with a smaller picture\n", mode, total, total, without);
}

/* ---- random ------------------------------------------------------------------------------------------------------------ */

/* What is alive on the graphics device, counted at the entry points themselves and not by the code that is judged. */
#define COUNTED(X) X(Memory, vkAllocateMemory, vkFreeMemory, VkMemoryAllocateInfo, VkDeviceMemory) \
    X(Image, vkCreateImage, vkDestroyImage, VkImageCreateInfo, VkImage) \
    X(View, vkCreateImageView, vkDestroyImageView, VkImageViewCreateInfo, VkImageView) \
    X(Framebuffer, vkCreateFramebuffer, vkDestroyFramebuffer, VkFramebufferCreateInfo, VkFramebuffer) \
    X(Pipeline, vkCreatePipelineLayout, vkDestroyPipelineLayout, VkPipelineLayoutCreateInfo, VkPipelineLayout) \
    X(Shader, vkCreateShaderModule, vkDestroyShaderModule, VkShaderModuleCreateInfo, VkShaderModule)

#define DEFINE(name, make, drop, Info, Handle) \
    static PFN_##make real_make_##name; \
    static PFN_##drop real_drop_##name; \
    static s32 live_##name; \
    static VKAPI_ATTR VkResult VKAPI_CALL make_##name(VkDevice d, const Info *i, const VkAllocationCallbacks *cb, Handle *h) { \
        const VkResult r = real_make_##name(d, i, cb, h); \
        live_##name += r == VK_SUCCESS; \
        return r; \
    } \
    static VKAPI_ATTR void VKAPI_CALL drop_##name(VkDevice d, Handle h, const VkAllocationCallbacks *cb) { \
        live_##name -= h != VK_NULL_HANDLE; \
        real_drop_##name(d, h, cb); \
    }
COUNTED(DEFINE)

static void count_live(void) {
#define HOOK(name, make, drop, Info, Handle) \
    if (make != make_##name) { real_make_##name = make; make = make_##name; } \
    if (drop != drop_##name) { real_drop_##name = drop; drop = drop_##name; }
    COUNTED(HOOK)
}

static void live_line(char *out, size_t size) {
    snprintf(out, size, "memory %d image %d view %d framebuffer %d layout %d shader %d", live_Memory, live_Image, live_View, live_Framebuffer,
             live_Pipeline, live_Shader);
}

static void case_random(u32 first, u32 count) {
    static const int sizes[][2] = {{320, 240}, {640, 480}, {641, 481}, {1000, 333}, {960, 720}};
    static u16 words[ORDERS_STEPS][PIXELS];
    char at_first[160] = "", now[160];
    u32 order, k, steps = 0, on = 0, soft = 0, halves = 0;

    vkdev_test_after_load(count_live);
    for (order = first; order < first + count; order++) {
        u32 n = 1, smooth = 0, state = order * 7919u + 11u, mixed = 0;
        int vulkan = 1, si = 0;
        PcVideo *v;

        fresh();
        for (k = 0; k < ORDERS_STEPS; k++) {        /* the game's VRAM with nothing changed on the way: the renderer at scale 1 */
            if (k == 0) {
                to_mode(GPU_SELECT_VULKAN);
                to_picture(1, 1);
            }
            frame(k, 5000 + order, 14, 1);
            memcpy(words[k], gpu_select_vram(), sizeof(words[k]));
            frame(k, 6000 + order, 20, 0);          /* as below: its fills reach beside the page, where nothing clears them */
            frame(k, 5000 + order, 14, 1);
        }
        to_mode(GPU_SELECT_SOFT);
        fresh();
        to_mode(GPU_SELECT_VULKAN);
        v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
        for (k = 0; k < ORDERS_STEPS; k++) {
            char what[128];
            u32 r;
            int half = 0;

            rnd_state = state;
            r = below(5);
            if (k == 3) smooth = 1, vulkan = 1;
            else if (r == 0) smooth ^= 1;
            else if (r == 1) n = 1 + below(5);
            else if (r == 2) vulkan = !vulkan;
            else if (r == 3) si = (int)below(SDL_arraysize(sizes));
            else if (smooth && n <= 4) n *= 2, smooth = 0, half = 1;     /* both at once, the images' size staying */
            else if (!smooth && n % 2 == 0) n /= 2, smooth = 1, half = 1;
            state = rnd();
            snprintf(what, sizeof(what), "order %u step %u: scale %u option %u %s window %d", order, k, n, smooth, vulkan ? "vulkan" : "original", si);
            if ((gpu_select_mode() == GPU_SELECT_VULKAN) != vulkan) {
                to_mode(vulkan ? GPU_SELECT_VULKAN : GPU_SELECT_SOFT);
            }
            {
                const u32 shrink = smooth && n <= 4 ? 2 : 1;
                char why[256] = "";

                CHECK(gpu_select_set_picture(n, shrink, why, sizeof(why)) == 0, "%s: %s", what, why);
                CHECK(!vulkan || (gpu_select_scale() == n && gpu_select_shrink() == shrink), "%s: %u x %u in force", what, gpu_select_scale(), gpu_select_shrink());
                resize(sizes[si][0], sizes[si][1]);
                show(v, vulkan);                    /* the picture before new drawing: the change alone */
                frame(k, 5000 + order, 14, 1);
                show(v, vulkan);
                CHECK(memcmp(words[k], gpu_select_vram(), sizeof(words[k])) == 0, "%s: VRAM differs", what);
                if (!vulkan) {
                    CHECK(pc_video_direct(v) == 0, "%s: direct", what);
                    check_window(v, native_rgb, LW, LH, 1, PC_USER_FILTER_NEAREST, what);
                    soft++;
                } else if (shrink == 1) {
                    check_direct(v, n, 1, PC_USER_FILTER_NEAREST, what);
                } else {                            /* flat frames: the original picture, whatever the window's size */
                    CHECK(pc_video_direct(v) == n, "%s: direct %u", what, pc_video_direct(v));
                    check_window(v, native_rgb, LW, LH, 1, PC_USER_FILTER_NEAREST, what);
                    on++;
                }
                frame(k, 6000 + order, 20, 0);      /* and one with edges, drawn over it, then put back */
                if (vulkan && shrink == 2) {
                    u32 more;

                    resize((int)(LW * n), (int)(LH * n));
                    show(v, 1);
                    more = check_shrunk(v, n, what);
                    CHECK(more > 0, "%s: a frame with edges and no pixel is a mix", what);
                    mixed += more;
                }
                frame(k, 5000 + order, 14, 1);
                halves += vulkan && half;
                steps++;
            }
        }
        /* the same state as at the end of the first order: the same number of things alive */
        to_mode(GPU_SELECT_VULKAN);
        to_picture(1, 1);
        resize(320, 240);
        frame(0, 1, 4, 1);
        show(v, 1);
        live_line(now, sizeof(now));
        if (order == first) {
            snprintf(at_first, sizeof(at_first), "%s", now);
        }
        CHECK(strcmp(at_first, now) == 0, "order %u leaks: %s, after the first order %s", order, now, at_first);
        pc_video_close(v);
        to_mode(GPU_SELECT_SOFT);
        printf("random: order %u, %u steps, %u mixed pixels, alive %s\n", order, ORDERS_STEPS, mixed, now);
    }
    CHECK(on >= count && (count < 5 || (soft >= count && halves >= 1)), "the option on in %u steps, the original renderer in %u, %u changes at the same image size",
          on, soft, halves);
    printf("random: %u orders, %u steps, %u with the option on, %u on the original renderer, %u changes at the same image size\n", count, steps, on, soft, halves);
}

/* the live objects of one fixed state: scale 1, nothing on, a picture from memory shown and then the renderer's own */
static void at_rest(PcVideo *v, char *line, size_t size) {
    upscaler(0);
    to_picture(1, 1);
    resize(320, 240);
    frame(0, 1, 4, 1);
    show(v, 0);
    show(v, 1);
    live_line(line, size);
}

static void case_both(u32 first, u32 count) {
    static const int sizes[][2] = {{640, 480}, {641, 487}, {1000, 333}, {1100, 900}, {1501, 1130}, {300, 700}};
    u32 order, k, together = 0;

    pc_option_start();
    vkdev_test_after_load(count_live);
    for (order = first; order < first + count; order++) {
        u32 n = 1, smooth = 0, fsr = 0, state = order * 6151u + 5u;
        int si = 0;
        char before[160], after[160];
        PcVideo *v;

        fresh();
        to_mode(GPU_SELECT_VULKAN);
        v = open_window(PC_USER_FIT_STRETCH, order % 2 ? PC_USER_FILTER_LINEAR : PC_USER_FILTER_NEAREST);
        at_rest(v, before, sizeof(before));
        for (k = 0; k < 16; k++) {
            char what[128];
            u32 w, h, change, old_n = n;
            u8 *got, *rgb;

            rnd_state = state;
            change = k == 0 ? 7 : 1 + below(15);        /* one bit or more: several changes on one frame */
            if (change & 1) smooth ^= 1;
            if (change & 2) fsr ^= 1;
            if (change & 4) while (n == old_n) n = 1 + below(5);
            if (change & 8) si = (int)below(SDL_arraysize(sizes));
            state = rnd();
            snprintf(what, sizeof(what), "both %u step %u: scale %u option %u FSR 1 %u window %d", order, k, n, smooth, fsr, si);
            to_picture(n, smooth && n <= 4 ? 2 : 1);
            upscaler((int)fsr);
            resize(sizes[si][0], sizes[si][1]);
            frame(k, 7000 + order, 24, 0);
            show(v, 1);                                 /* the first picture after the change, before anything else is shown */
            CHECK(pc_video_direct(v) == n, "%s: direct %u", what, pc_video_direct(v));
            got = copy_shown(v, &w, &h);
            rgb = own_size(v, n, gpu_select_shrink(), what);
            check_twin(v, got, w, h, rgb, n, what);
            together += gpu_select_shrink() == 2 && fsr && w > LW * n && h > LH * n;
            free(got);
            free(rgb);
        }
        at_rest(v, after, sizeof(after));
        CHECK(strcmp(before, after) == 0, "both %u leaks: %s, before the changes %s", order, after, before);
        pc_video_close(v);
        to_mode(GPU_SELECT_SOFT);
        printf("both: order %u, %u steps, alive %s\n", order, k, after);
    }
    CHECK(together >= count, "both filters at work in %u steps only", together);
    printf("both: %u orders, both filters at work in %u steps, %u pixels compared\n", count, together, n_pixels);
}

#endif /* BEFORE */

/* ---- scenes ------------------------------------------------------------------------------------------------------------- */

/* what a replay does with the polygons that are not flat pictures: draw them, or put one of two colours where they are; or draw
 * everything and put one of two colours on the half-texel ties of each stretched flat picture (mark_ties) */
enum { AS_DRAWN, PAINT_A, PAINT_B, TIES_A, TIES_B };

/* A flat picture among the polygons, decided here from the command alone: one colour, four corners on two columns and two lines. */
static int flat_quad(const u32 *w, u32 count) {
    const u32 c = w[0] >> 24, step = c & 4u ? 2u : 1u;
    s32 x[4], y[4];
    u32 i;

    if (!(c & 8u) || (c & 16u) || count < 1 + 4 * step) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        x[i] = (s16)(w[1 + i * step] & 0xFFFFu);
        y[i] = (s16)(w[1 + i * step] >> 16);
    }
    return (x[0] == x[2] && x[1] == x[3] && y[0] == y[1] && y[2] == y[3] && x[0] != x[1] && y[0] != y[2])
           || (x[0] == x[1] && x[2] == x[3] && y[0] == y[2] && y[1] == y[3] && x[0] != x[2] && y[0] != y[1]);
}

/* A textured flat_quad that is drawn larger or smaller than its texture has pixels where u or v lies exactly half way between two
 * texels. Which one is shown there is the driver's choice at the original size and the higher one above it (renderer-scale.md), so
 * such a pixel may differ by one texel between the two. Puts one dot of `colour` on each, just drawn over; returns their number.
 * Worked out from the command alone, in whole numbers, and for each of the quad's two triangles from its own three corners, as the
 * hardware draws it: corners 0, 1, 2 and corners 3, 2, 1, whose shared edge gives both the same texel. */
static u32 mark_ties(const u32 *w, u32 count, u32 colour) {
    s32 x[4], y[4], uv[4][2], x1, y1, area;
    u32 i, k, n = 0;

    if (!(w[0] >> 24 & 4u) || !flat_quad(w, count)) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        x[i] = (s16)(w[1 + i * 2] & 0xFFFFu);
        y[i] = (s16)(w[1 + i * 2] >> 16);
        uv[i][0] = (s32)(w[2 + i * 2] & 0xFFu);
        uv[i][1] = (s32)(w[2 + i * 2] >> 8 & 0xFFu);
    }
    k = x[0] == x[1] ? 2u : 1u;     /* the corner beside corner 0; the one above or below it is 3 - k */
    area = (x[3] - x[0]) * (y[3] - y[0]);
    for (y1 = SDL_min(y[0], y[3]); y1 < SDL_max(y[0], y[3]); y1++) {
        for (x1 = SDL_min(x[0], x[3]); x1 < SDL_max(x[0], x[3]); x1++) {
            const s32 across = (x1 - x[0]) * (y[3] - y[0]), down = (y1 - y[0]) * (x[3] - x[0]);     /* of `area`, from corner 0 */
            const int second = SDL_abs(across) + SDL_abs(down) > SDL_abs(area);    /* past the edge from corner 1 to corner 2 */
            int tie = 0;

            for (i = 0; i < 2; i++) {
                const s32 part = second ? (uv[3 - k][i] - uv[3][i]) * (area - across) + (uv[k][i] - uv[3][i]) * (area - down)
                                     : (uv[k][i] - uv[0][i]) * across + (uv[3 - k][i] - uv[0][i]) * down;

                tie |= part % area != 0 && 2 * part % area == 0;
            }
            if (tie) {
                GP0(CMD(0x68, colour), XY(x1, y1));
                n++;
            }
        }
    }
    return n;
}

static u32 drawing_mode;    /* the last E1h, a textured polygon's page put into it as the hardware does */

/* the polygon as one opaque colour over its whole outline; the page a textured one sets stays set for what follows */
static void paint(const u32 *w, u32 count, u32 colour) {
    const u32 c = w[0] >> 24, tex = (c >> 2) & 1u, gouraud = (c >> 4) & 1u, corners = c & 8u ? 4u : 3u, step = 1u + tex + gouraud;
    u32 out[5], i;

    CHECK(count >= 1 + corners * step - gouraud, "a polygon %02X of %u words", c, count);
    out[0] = CMD(c & 8u ? 0x28 : 0x20, colour);
    for (i = 0; i < corners; i++) {
        out[1 + i] = w[1 + i * step];
    }
    (void)gpu_select_gp0(out, 1 + corners);
    if (tex) {
        drawing_mode = (drawing_mode & ~0x9FFu) | ((w[2 + step] >> 16) & 0x9FFu);
        (void)gpu_select_gp0(&drawing_mode, 1);
    }
}

/* one GPUSCN02 file of one scene (the layout: src/pc/gpusoft/playscenes.c) through the sink switch */
static void play_scene(const char *path, int how) {
    FILE *f = fopen(path, "rb");
    u8 *data;
    u32 *words, count, at, scene_polys = 0;
    size_t size, pos;
    long n;

    CHECK(f != NULL && fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 24 && fseek(f, 0, SEEK_SET) == 0, "%s cannot be read", path);
    size = (size_t)n;
    data = malloc(size);
    CHECK(data != NULL && fread(data, 1, size, f) == size, "%s cannot be read", path);
    fclose(f);
#define LE32(p) ((u32)(p)[0] | (u32)(p)[1] << 8 | (u32)(p)[2] << 16 | (u32)(p)[3] << 24)
    CHECK(memcmp(data, "GPUSCN02", 8) == 0 && LE32(data + 8) == 1, "%s is not one captured scene", path);
    pos = 14 + ((size_t)data[12] | (size_t)data[13] << 8) + 4;
    CHECK(pos + 4 <= size, "%s is cut short", path);
    count = LE32(data + pos);
    pos += 4;
    CHECK((size - pos) == (size_t)count * 4, "%s: %u words announced, %zu bytes left", path, count, size - pos);
    words = malloc(((size_t)count + 1) * 4);
    CHECK(words != NULL, "memory");
    for (at = 0; at < count; at++) {
        words[at] = LE32(data + pos + (size_t)at * 4);
    }
    gpu_select_reset();
    drawing_mode = 0xE1000000u;
    for (at = 0; at < count;) {
        const u32 head = words[at++], len = head & 0xFFFFFFu, kind = head >> 24;
        u32 i;

        CHECK(kind <= 4 && len <= count - at, "%s: a bad chunk at word %u", path, at - 1);
        if (kind == 0 && len != 0) {
            const u32 c = words[at] >> 24;
            const int polygon = c >= 0x20 && c <= 0x3F;

            if (c == 0xE1) {
                drawing_mode = words[at];
            }
            if (polygon && !flat_quad(words + at, len)) {
                scene_polys++;
            }
            if ((how == PAINT_A || how == PAINT_B) && polygon && !flat_quad(words + at, len)) {
                paint(words + at, len, how == PAINT_A ? 0x0000FFu : 0xFF0000u);
            } else {
                if (polygon && (c & 4u)) {
                    drawing_mode = (drawing_mode & ~0x9FFu) | ((words[at + 2 + (c & 16u ? 3u : 2u)] >> 16) & 0x9FFu);
                }
                (void)gpu_select_gp0(words + at, len);
                if (polygon && (how == TIES_A || how == TIES_B)) {
                    (void)mark_ties(words + at, len, how == TIES_A ? 0x0000FFu : 0xFF0000u);
                }
            }
        } else if (kind == 2 && len != 0) {
            (void)gpu_select_gp0(words + at, len);
        } else if (kind == 1) {
            for (i = 0; i < len; i++) {
                gpu_select_gp1(words[at + i]);
            }
        } else if (kind == 3) {
            for (i = 0; i < len; i++) {
                (void)gpu_select_gpuread();
            }
        }
        at += len;
    }
    free(words);
    free(data);
    pc_display_area(&area);
    CHECK(!area.blank && !area.depth24 && area.w >= 256 && area.h >= 200, "%s: the display is %ux%u", path, area.w, area.h);
    printf("scenes: %s %ux%u, %u polygons of the scene\n", path, area.w, area.h, scene_polys);
}

static void write_file(const char *path, const char *head, const u8 *data, size_t size) {
    FILE *f = fopen(path, "wb");

    CHECK(f != NULL && fputs(head, f) >= 0 && fwrite(data, 1, size, f) == size && fclose(f) == 0, "%s cannot be written", path);
}

/* The pixels of the picture that a polygon of the scene reaches in any way: 255 where one sample or more changes with the colour
 * painted where those polygons are, at the original size on the original renderer or at any size the pictures compared are drawn at.
 * (A sliver may cover no pixel at the original size and a sample at a larger one.) 0: flat, drawn by nothing but flat pictures. The
 * larger drawings are read from the renderer, not from the presenter. */
static void scene_mask(const char *path, const char *out) {
    static const u32 sizes[] = {2, 3, 4, 6, 8};
    static u8 a[PC_DISPLAY_RGB_MAX], b[PC_DISPLAY_RGB_MAX], mask[PC_DISPLAY_RGB_MAX / 3];
    char head[64];
    u32 x, y, i, n = 0, small = 0;

    to_mode(GPU_SELECT_SOFT);
    play_scene(path, PAINT_A);
    CHECK(area.w == LW && area.h == LH, "%s: a display of %ux%u", path, area.w, area.h);
    CHECK(pc_display_rgb(gpu_select_vram(), &area, a, sizeof(a)) == (size_t)area.w * area.h * 3, "the picture");
    play_scene(path, PAINT_B);
    CHECK(pc_display_rgb(gpu_select_vram(), &area, b, sizeof(b)) == (size_t)area.w * area.h * 3, "the picture");
    memset(mask, 0, sizeof(mask));
    for (x = 0; x < LW * LH; x++) {
        if (memcmp(a + (size_t)x * 3, b + (size_t)x * 3, 3) != 0) {
            mask[x] = 255;
            small++;
        }
    }
    to_mode(GPU_SELECT_VULKAN);
    for (i = 0; i < SDL_arraysize(sizes); i++) {
        const u32 s = sizes[i];
        u8 *p, *q;

        to_scale(s);
        play_scene(path, PAINT_A);
        p = scaled_rgb(s);
        play_scene(path, PAINT_B);
        q = scaled_rgb(s);
        for (y = 0; y < LH * s; y++) {
            for (x = 0; x < LW * s; x++) {
                const size_t at = ((size_t)y * LW * s + x) * 3;

                if (memcmp(p + at, q + at, 3) != 0) {
                    mask[(size_t)(y / s) * LW + x / s] = 255;
                }
            }
        }
        free(p);
        free(q);
    }
    for (x = 0; x < LW * LH; x++) {
        n += mask[x] != 0;
    }
    snprintf(head, sizeof(head), "P5\n%u %u\n255\n", area.w, area.h);
    write_file(out, head, mask, (size_t)area.w * area.h);
    printf("scenes: mask %s: %u of %u pixels belong to the scene, %u of them at the original size\n", path, n, area.w * area.h, small);
}

/* The pixels of the original picture whose last drawing is a stretched flat picture at a half-texel tie: 255 where the picture
 * changes with the colour of mark_ties' dots, so whatever is drawn over such a pixel later takes it out again. And the original
 * renderer's picture. */
static void tie_mask(const char *path, const char *out, const char *picture) {
    static u8 a[PC_DISPLAY_RGB_MAX], b[PC_DISPLAY_RGB_MAX], mask[PC_DISPLAY_RGB_MAX / 3];
    char head[64];
    u32 i, n = 0;

    to_mode(GPU_SELECT_SOFT);
    play_scene(path, TIES_A);
    CHECK(pc_display_rgb(gpu_select_vram(), &area, a, sizeof(a)) == LW * LH * 3, "the picture");
    play_scene(path, TIES_B);
    CHECK(pc_display_rgb(gpu_select_vram(), &area, b, sizeof(b)) == LW * LH * 3, "the picture");
    for (i = 0; i < LW * LH; i++) {
        mask[i] = memcmp(a + (size_t)i * 3, b + (size_t)i * 3, 3) != 0 ? 255 : 0;
        n += mask[i] != 0;
    }
    snprintf(head, sizeof(head), "P5\n%u %u\n255\n", LW, LH);
    write_file(out, head, mask, LW * LH);
    play_scene(path, AS_DRAWN);
    CHECK(pc_display_rgb(gpu_select_vram(), &area, a, sizeof(a)) == LW * LH * 3, "the picture");
    snprintf(head, sizeof(head), "P6\n%u %u\n255\n", LW, LH);
    write_file(picture, head, a, LW * LH * 3);
    printf("scenes: ties %s: %u pixels end on a half-texel tie\n", path, n);
}

static void case_scenes(const char *dir, u32 n, u32 k, char **files, int count) {
    PcVideo *v = NULL;
    int i;

    for (i = 0; i < count; i++) {
        const char *slash = strrchr(files[i], '/'), *base = slash ? slash + 1 : files[i], *dot = strrchr(base, '.');
        const int len = dot ? (int)(dot - base) : (int)strlen(base);
        char out[512], head[64];
        u8 *shown;
        u32 w = 0, h = 0, p;

        if (k == 0) {
            snprintf(out, sizeof(out), "%s/%.*s-mask.pgm", dir, len, base);
            scene_mask(files[i], out);
            {
                char picture[512];

                snprintf(out, sizeof(out), "%s/%.*s-ties.pgm", dir, len, base);
                snprintf(picture, sizeof(picture), "%s/%.*s-soft.ppm", dir, len, base);
                tie_mask(files[i], out, picture);
            }
            continue;
        }
        if (v == NULL) {
            to_mode(GPU_SELECT_VULKAN);
            v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
#ifdef BEFORE
            CHECK(k == 1, "the code before the option draws nothing larger");
            to_scale(n);
#else
            to_picture(n, k);
#endif
        }
        play_scene(files[i], AS_DRAWN);
        resize((int)(area.w * n), (int)(area.h * n));
        CHECK(pc_display_rgb(gpu_select_vram(), &area, native_rgb, sizeof(native_rgb)) == (size_t)area.w * area.h * 3, "the picture");
        for (p = 0; p < 2; p++) {       /* twice: the first picture of all moves the renderer onto the window's device */
            const PcVideoArea at = {area.x, area.y, 0};

            if (p == 1) {
                play_scene(files[i], AS_DRAWN);
            }
            pc_video_set_area(v, &at);
            CHECK(pc_video_present(v, native_rgb, area.w, area.h, err, sizeof(err)) == 0, "%s", err);
        }
        CHECK(pc_video_direct(v) == n, "%s: direct %u at scale %u", files[i], pc_video_direct(v), n);
        shown = copy_shown(v, &w, &h);
        CHECK(w == area.w * n && h == area.h * n, "%s: a window of %ux%u", files[i], w, h);
        for (p = 0; p < w * h; p++) {
            memmove(shown + (size_t)p * 3, shown + (size_t)p * 4, 3);
        }
        snprintf(out, sizeof(out), "%s/%.*s-%u-%u.ppm", dir, len, base, n, k);
        snprintf(head, sizeof(head), "P6\n%u %u\n255\n", w, h);
        write_file(out, head, shown, (size_t)w * h * 3);
        free(shown);
    }
    if (v != NULL) {
        pc_video_close(v);
    }
}

#ifndef BEFORE
/* Each captured frame at scale 4 in a window of 1920 x 1440 with the sharp filter, in one window for all four: neither filter,
 * "Smooth edges", FSR 1, both. Written to DIR/NAME-filters-0.ppm to -3.ppm (bit 0: Smooth edges, bit 1: FSR 1). */
static void case_filters(const char *dir, char **files, int count) {
    PcVideo *v;
    int i;
    u32 how;

    pc_option_start();
    to_mode(GPU_SELECT_VULKAN);
    v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    resize(1920, 1440);
    for (i = 0; i < count; i++) {
        const char *slash = strrchr(files[i], '/'), *base = slash ? slash + 1 : files[i], *dot = strrchr(base, '.');
        const int len = dot ? (int)(dot - base) : (int)strlen(base);

        for (how = 0; how < 4; how++) {
            char out[512];
            u8 *shown;
            u32 w, h, p;

            to_picture(4, how & 1 ? 2 : 1);
            upscaler(how >> 1);
            for (p = 0; p < 2; p++) {
                PcVideoArea at = {0};

                play_scene(files[i], AS_DRAWN);
                CHECK(pc_display_rgb(gpu_select_vram(), &area, native_rgb, sizeof(native_rgb)) == (size_t)area.w * area.h * 3, "the picture");
                at.x = area.x;
                at.y = area.y;
                pc_video_set_area(v, &at);
                CHECK(pc_video_present(v, native_rgb, area.w, area.h, err, sizeof(err)) == 0, "%s", err);
            }
            CHECK(pc_video_direct(v) == 4, "%s: direct %u", files[i], pc_video_direct(v));
            shown = copy_shown(v, &w, &h);
            CHECK(w == 1920 && h == 1440, "%s: a window of %ux%u", files[i], w, h);
            for (p = 0; p < w * h; p++) {
                memmove(shown + (size_t)p * 3, shown + (size_t)p * 4, 3);
            }
            snprintf(out, sizeof(out), "%s/%.*s-filters-%u.ppm", dir, len, base, how);
            write_file(out, "P6\n1920 1440\n255\n", shown, (size_t)w * h * 3);
            free(shown);
        }
    }
    pc_video_close(v);
}

/* the marked pixels of one quad at (x, y), w x h, texture (u, v) to (u + du, v + dv), as they are in VRAM */
static u32 marked(s32 x, s32 y, s32 w, s32 h, u32 u, u32 v, u32 du, u32 dv, u32 dv3, u32 want_row) {
    const u32 q[9] = {CMD(0x2C, 0x808080), XY(x, y), UV(u, v, 0), XY(x + w, y), UV(u + du, v, 0x010A), XY(x, y + h), UV(u, v + dv, 0),
                      XY(x + w, y + h), UV(u + du, v + dv3, 0)};
    const u16 *vram;
    u32 i, said, n = 0;

    gpu_select_reset();
    GP0(0xE1000000u | 0x050Au, 0xE2000000u, 0xE3000000u, 0xE4000000u | ((LH - 1u) << 10) | (LW - 1u), 0xE5000000u, 0xE6000000u);
    GP0(CMD(0x02, 0), XY(0, 0), XY(LW, LH));
    said = mark_ties(q, 9, 0x0000FFu);
    vram = gpu_select_vram();
    for (i = 0; i < LW * LH; i++) {
        const u32 px = vram[i / LW * 1024u + i % LW];

        if (px != 0) {
            CHECK(want_row == ~0u || i / LW == want_row, "a mark at %u,%u", i % LW, i / LW);
            n++;
        }
    }
    CHECK(said == n, "%u dots, %u marks", said, n);
    return n;
}

/* the numbers are worked out by hand */
static void case_ties(void) {
    to_mode(GPU_SELECT_SOFT);
    /* the shop's wall: 44 lines for 31 rows, a tie at line 22 only (15 1/2); 23 columns for 19: 23 is odd, never a tie */
    CHECK(marked(136, 93, 23, 44, 62, 16, 19, 31, 31, 115) == 23, "the shop's wall");
    /* one to one, and three times as large: thirds only */
    CHECK(marked(10, 10, 32, 32, 0, 0, 32, 32, 32, ~0u) == 0, "one to one");
    CHECK(marked(10, 10, 96, 96, 0, 0, 32, 32, 32, ~0u) == 0, "three times");
    /* twice as large: every odd column or line: 64 x 64 less the 32 x 32 where both are even */
    CHECK(marked(10, 10, 64, 64, 0, 0, 32, 32, 32, ~0u) == 64u * 64u - 32u * 32u, "twice");
    CHECK(marked(10, 10, 64, 32, 0, 0, 32, 32, 32, ~0u) == 32u * 32u, "twice as wide");
    /* the airship's one column in the story after a GAME OVER, 65 texels for 6 lines, corner 3 six texels lower: line 3 only (158 1/2) */
    CHECK(marked(312, 59, 1, 6, 41, 126, 9, 65, 71, 62) == 1, "the airship");
    /* 4 x 4, v 0 to 2 on the left: lines 1 and 3 of the first triangle, 4 + 2 pixels. The second has 3 pixels more, (2,3) (3,2) (3,3):
     * with v 3 at corner 3 they are at 1 3/4, 1 1/4 and 2, no tie, though the first triangle's rule would give 1 1/2, 1 and 1 1/2 */
    CHECK(marked(10, 10, 4, 4, 0, 0, 0, 2, 3, ~0u) == 6, "uneven corners");
    /* with v 4 there: 2, 1 1/2 and 2 1/2, two ties more */
    CHECK(marked(10, 10, 4, 4, 0, 0, 0, 2, 4, ~0u) == 8, "uneven corners, ties in both halves");
    puts("ties: 8 quads as worked out");
}

/* The time of a frame as the player waits for it: the captured frame's commands drawn, the picture shown and the graphics device
 * idle. The capture's three frames of lead are drawn with it, the same at every setting. */
static void case_cost(u32 n, u32 k, u32 passes, char **files, int count) {
    PcVideo *v;
    double all = 0;
    int i;

    CHECK(passes >= 1, "no passes");
    to_mode(GPU_SELECT_VULKAN);
    v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
    pc_video_keep_shown(0);
    to_picture(n, k);
    for (i = 0; i < count; i++) {
        u32 p;
        Uint64 t0 = 0;
        double ms;

        for (p = 0; p < passes + 3; p++) {      /* three to warm up */
            PcVideoArea at = {0};

            if (p == 3) {
                t0 = SDL_GetTicksNS();
            }
            play_scene(files[i], AS_DRAWN);
            if (p == 0) {
                resize((int)(area.w * n), (int)(area.h * n));
            }
            CHECK(pc_display_rgb(gpu_select_vram(), &area, native_rgb, sizeof(native_rgb)) == (size_t)area.w * area.h * 3, "the picture");
            at.x = area.x;
            at.y = area.y;
            pc_video_set_area(v, &at);
            CHECK(pc_video_present(v, native_rgb, area.w, area.h, err, sizeof(err)) == 0 && pc_video_direct(v) == n, "%s", err);
        }
        ms = (double)(SDL_GetTicksNS() - t0) / 1e6 / passes;
        all += ms;
        printf("cost: scale %u smooth edges %s %s: %.3f ms a frame\n", n, k > 1 ? "on" : "off", files[i], ms);
    }
    printf("cost: scale %u smooth edges %s on %s: %.3f ms a frame over all captures\n", n, k > 1 ? "on" : "off", gpu_vk_device_name(), all / count);
    pc_video_close(v);
}
#endif

int main(int argc, char **argv) {
    const char *name = argc >= 2 ? argv[1] : "";

    if (strcmp(name, "scenes") == 0 && argc >= 6) case_scenes(argv[2], (u32)atoi(argv[3]), (u32)atoi(argv[4]), argv + 5, argc - 5);
#ifndef BEFORE
    else if (strcmp(name, "cost") == 0 && argc >= 6) case_cost((u32)atoi(argv[2]), (u32)atoi(argv[3]), (u32)atoi(argv[4]), argv + 5, argc - 5);
    else if (strcmp(name, "filters") == 0 && argc >= 4) case_filters(argv[2], argv + 3, argc - 3);
    else if (strcmp(name, "ties") == 0) case_ties();
    else if (strcmp(name, "flat") == 0 && argc == 3) case_flat((u32)atoi(argv[2]));
    else if (strcmp(name, "shrink") == 0 && argc == 3) case_shrink((u32)atoi(argv[2]));
    else if (strcmp(name, "memory") == 0) case_from_memory();
    else if (strcmp(name, "limit") == 0) case_limit4();
    else if (strcmp(name, "room") == 0) case_room();
    else if (strcmp(name, "alloc") == 0 && argc == 3) case_smooth_alloc(argv[2]);
    else if (strcmp(name, "fsr") == 0 && argc == 3) case_fsr((u32)atoi(argv[2]));
    else if (strcmp(name, "both") == 0 && argc == 4) case_both((u32)atoi(argv[2]), (u32)atoi(argv[3]));
    else if (strcmp(name, "random") == 0 && argc == 4) case_random((u32)atoi(argv[2]), (u32)atoi(argv[3]));
#endif
    else {
        (void)scaleplay_main;
        CHECK(0, "no case \"%s\"", name);
    }
    puts("smoothedges: PASS");
    return 0;
}
