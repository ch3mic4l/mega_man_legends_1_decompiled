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
 *   alloc MODE      a failed memory allocation planted at each allocation in turn (MODE once: that one; from: it and all later)
 *   random A B      orders A..A+B-1: the option, the scale, the renderer and the window's size changed at random between frames */
#define main scaleplay_main
#include "pc_scaleplay.c"
#undef main

#include "../src/pc/features/smooth_edges.h"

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

static void case_memory(void) {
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
static void smooth_sequence(const char *what, char *line, size_t line_size) {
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
    smooth_sequence("no failure", line, sizeof(line));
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
        smooth_sequence(what, line, sizeof(line));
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
    u32 order, k, steps = 0, on = 0, soft = 0;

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
        }
        to_mode(GPU_SELECT_SOFT);
        fresh();
        to_mode(GPU_SELECT_VULKAN);
        v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST);
        for (k = 0; k < ORDERS_STEPS; k++) {
            char what[128];
            u32 r;

            rnd_state = state;
            r = below(5);
            if (r == 0 || k == 3) smooth ^= 1;
            else if (r == 1) n = 1 + below(5);
            else if (r == 2) vulkan = !vulkan;
            else if (r == 3) si = (int)below(SDL_arraysize(sizes));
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
                    frame(k, 6000 + order, 20, 0);  /* and one with edges, drawn over it, then put back */
                    resize((int)(LW * n), (int)(LH * n));
                    show(v, 1);
                    mixed += check_shrunk(v, n, what);
                    frame(k, 5000 + order, 14, 1);
                    on++;
                }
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
    CHECK(on >= count && soft >= count / 2, "the option on in %u steps, the original renderer in %u", on, soft);
    printf("random: %u orders, %u steps, %u with the option on, %u on the original renderer\n", count, steps, on, soft);
}

int main(int argc, char **argv) {
    const char *name = argc >= 2 ? argv[1] : "";

    if (strcmp(name, "flat") == 0 && argc == 3) case_flat((u32)atoi(argv[2]));
    else if (strcmp(name, "shrink") == 0 && argc == 3) case_shrink((u32)atoi(argv[2]));
    else if (strcmp(name, "memory") == 0) case_memory();
    else if (strcmp(name, "limit") == 0) case_limit4();
    else if (strcmp(name, "room") == 0) case_room();
    else if (strcmp(name, "alloc") == 0 && argc == 3) case_smooth_alloc(argv[2]);
    else if (strcmp(name, "random") == 0 && argc == 4) case_random((u32)atoi(argv[2]), (u32)atoi(argv[3]));
    else {
        (void)scaleplay_main;
        CHECK(0, "no case \"%s\"", name);
    }
    puts("smoothedges: PASS");
    return 0;
}
