/* The sink switch (src/pc/gpu/gpu_select.c) and the Renderer option (src/pc/features/renderer_opt.c) on synthetic input: no game
 * data, no window. tests/test_pc_gpuselect.py builds and runs it, one case per run:
 *
 *   soft        (any build) the default mode is the software GPU's own calls: the same sink function, the same VRAM, the same hash
 *   no-vulkan   (a build without MML_VK) the Vulkan mode is refused with the reason, the row is greyed, the game's mode stays
 *   args        (any build) --renderer leaves the argument list; `original` starts nothing
 *   vulkan      the scene through the Vulkan GPU equals the software GPU's VRAM (exact classes only), a copy under both mask
 *               settings, a port read and the GP1(10h) latch included
 *   switch      a change of mode in the middle of the scene, both ways, and through shadow mode
 *   shadow      both renderers: nothing differs; then one wrong pixel is named with its class, and a pixel left by a frame that was
 *               not compared is counted as carried
 *   fallback    a failure of the Vulkan GPU in the middle: one line, the software GPU has the last picture and draws on
 *   cannot      (WITH_VULKAN, run with no driver) --renderer vulkan: one line, the original renderer, the row greyed
 *   scope       shadow mode judges every drawing kind: a line, a textured rectangle and a textured quad under a texture window, a
 *               dithered Gouraud triangle and a dithered textured triangle are each drawn clean (inside, the kind `judged`, the
 *               other kinds `not seen`), then with ONE wrong pixel on the Vulkan side (outside, the row named): for the textured
 *               polygons once a wrong mask bit and once an arbitrary colour, for the Gouraud one a pixel beside it that is one
 *               step away; a call the comparison cannot judge (two polygons in one call) and a pixel outside every compared call
 *               are counted as not judged and get no verdict; a kind met only in a frame that is not compared is said to have none
 *   listener    the packet listener (the flicker recorder's way in) in every mode: each packet heard before and after, the picture
 *               and shadow mode's count of compared calls the same as without it, across a change of mode and a failure; the
 *               hold on the software GPU's pixels refuses the Vulkan mode
 *   glyphs      button pictures (src/pc/features/glyphs.c) through the switch, in every mode: a recognised font upload, a change
 *               of layout, a change of renderer both ways, a fill over the cells, the font again in tiles, off; every picture
 *               equal to the original renderer's run, in shadow mode on both copies; then on Vulkan stopped by a failure. A
 *               triangle whose box reaches the font page and whose pixels do not keeps the pictures in every mode, one that
 *               writes there drops them. First: one GP0 call that uploads the font and draws from it, in a shadow frame that is
 *               not compared: both copies show the pictures in the drawing
 *   late        the same call under shadow every 2, then a compared frame: no listener's write came late, the verdict is inside
 *   sampled     shadow mode comparing every 4th and every 15th frame: a pixel that a compared frame leaves outside its compared
 *               calls is counted as stray when that frame ends (its frame boundary, the report when none follows, a change of
 *               mode), never as carried, and the run has no verdict; one left by a frame that is not compared stays carried;
 *               a compared frame whose end cannot be read, or that a failure cuts short, has no verdict either
 *   errors      the error branches of the listeners' calls, each run: the Vulkan picture unreadable before a watched primitive
 *               (the triangle beside the font page and the one into it), a listener's write between two calls and a read inside
 *               a call while the Vulkan GPU fails, a shadow call with the listener's writes whose Vulkan side fails, more writes
 *               in one call than the list holds, a write that does not fit the journal (in a call and between two)
 *   rects       (any build) the two rectangle calls refuse a rectangle that does not lie in the VRAM
 *   listener-soft, glyphs-soft
 *               (any build) the parts of the two cases above that need no Vulkan driver
 *   carry       the state crosses a change of mode: a textured polygon's own texture page and blend mode (set after the last
 *               GP0(E1h)), an upload half sent, a read half done; by choice, by a failure, and towards the Vulkan GPU
 *   cancel      GP1(00h) and GP1(01h) in the middle of an upload, under each mask setting: the pixels that had arrived stay, on
 *               the Vulkan GPU, after a change by choice, after a failure, through shadow mode and after a change to Vulkan in
 *               the middle of the data; the VRAM and the port's reads are compared as they are
 *   streams FIRST COUNT
 *               COUNT random command streams (seeds FIRST...; every command class, GP1 words and GPUREAD reads between them),
 *               each cut at two random words (also inside an upload's data, inside a polyline, inside any other command), run
 *               three times: on the original renderer without a change; changed to Vulkan at the first cut and back by choice
 *               at the second; on Vulkan from the start and stopped by a forced failure at the second. After every call the
 *               software GPU's state and the call's answer, and at the end the VRAM, must equal the first run's. Before a
 *               change and before a read the Vulkan VRAM is compared with the first run's (same_pixels): a pixel may differ
 *               only inside the box of a command the Vulkan GPU does not draw to the bit, and is then counted and taken from
 *               the first run.
 *   cuts FIRST COUNT
 *               COUNT short streams of the classes both renderers draw to the bit, each cut after EVERY word (and before every
 *               GP1 word and read), each cut run four ways: Vulkan to the original by choice, Vulkan stopped by a failure, the
 *               original to Vulkan, Vulkan through shadow mode. Every pixel is compared; none is ever taken from another run.
 *
 * The scene holds only classes both renderers draw to the bit (fills, uploads, flat polygons, rectangles, textured rectangles,
 * semi-transparency, the mask settings): any difference is a failure. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "../src/pc/features/glyphs.h"
#include "../src/pc/features/fix_flicker/fix_flicker.h"
#include "../src/pc/features/options/option_table.h"
#include "../src/pc/features/renderer_opt.h"
#include "../src/pc/gpu/gpu_classic.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/gpu_soft.h"
#include "../src/pc/gpu/vk/vk_backend.h"

#define PIXELS (1024u * 512u)
#define CHECK(c) do { if (!(c)) { printf("gpuselect: FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x, y) ((((u32)(y) & 0xFFFFu) << 16) | ((u32)(x) & 0xFFFFu))
#define CMD(code, rgb) (((u32)(code) << 24) | (u32)(rgb))
#define UV(u, v, upper) ((u32)(u) | ((u32)(v) << 8) | ((u32)(upper) << 16))     /* a texture coordinate word; `upper`: CLUT or page */
#define GP0(...) do { const u32 w_[] = {__VA_ARGS__}; (void)gpu_select_gp0(w_, (u32)(sizeof(w_) / sizeof(w_[0]))); } while (0)

static u16 reference[PIXELS];       /* the software GPU's VRAM after the whole scene */
static u16 halfway[PIXELS];         /* after part 1 */

static void frame(u32 n) {
    gpu_select_gp1(0x05000000u | ((n & 1u) * 240u) << 10);
}

static void set_env(void) {
    GP0(0xE1000000u | 0x0400u, 0xE2000000u, 0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u);
}

/* part 1: a frame of fills, an upload (a 16x16 texture of 15-bit pixels, every fourth with bit 15), flat polygons, rectangles */
static void part1(void) {
    static u32 tex[3 + 128];
    u32 i;

    frame(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(320, 240));
    GP0(CMD(0x02, 0x000000), XY(0, 240), XY(320, 240));
    tex[0] = 0xA0000000u;
    tex[1] = XY(640, 0);
    tex[2] = XY(16, 16);
    for (i = 0; i < 128; i++) {
        u32 a = (i * 2u * 37u + 5u) & 0x7FFFu, b = ((i * 2u + 1u) * 53u + 9u) & 0x7FFFu;

        tex[3 + i] = (a | ((i & 1u) ? 0x8000u : 0u)) | ((b == 0 ? 1u : b) << 16);
    }
    (void)gpu_select_gp0(tex, 3);                   /* the data in two later calls, as LoadImage sends it */
    (void)gpu_select_gp0(tex + 3, 100);
    (void)gpu_select_gp0(tex + 103, 28);
    GP0(CMD(0x20, 0x0000FF), XY(10, 10), XY(120, 30), XY(40, 110));
    GP0(CMD(0x28, 0x00FF00), XY(150, 20), XY(250, 25), XY(140, 100), XY(260, 120));
    GP0(CMD(0x22, 0xFF8040), XY(30, 30), XY(200, 60), XY(90, 150));
    GP0(CMD(0x60, 0x8080FF), XY(200, 150), XY(64, 40));
    GP0(CMD(0x78, 0xFFFFFF), XY(300, 200));
    GP0(CMD(0x62, 0x404040), XY(210, 160), XY(80, 50));
}

/* part 2: a second frame: textured rectangles (raw, modulated, blended), the mask settings, a copy under them, an odd fill */
static void part2(void) {
    frame(1);
    GP0(0xE1000000u | 0x0400u | 0x010Au);           /* page x 640, 15-bit, blend mode 0 */
    GP0(CMD(0x65, 0x808080), XY(20, 180), XY(0, 0) | (0u << 16), XY(16, 16));
    GP0(CMD(0x64, 0x406080), XY(50, 180), XY(0, 0), XY(16, 16));
    GP0(CMD(0x66, 0x808080), XY(80, 150), XY(0, 0), XY(16, 16));
    GP0(CMD(0x7D, 0x808080), XY(120, 180), XY(0, 0));
    GP0(0xE6000001u);                               /* set the mask bit while drawing */
    GP0(CMD(0x60, 0x2040C0), XY(260, 10), XY(30, 30));
    GP0(0xE6000002u);                               /* check the mask bit before drawing */
    GP0(CMD(0x60, 0xFFFFFF), XY(250, 0), XY(60, 60));
    GP0(0x80000000u, XY(640, 0), XY(280, 30), XY(16, 16));      /* a copy under "check", half over masked pixels */
    GP0(0xE6000001u);
    GP0(0x80000000u, XY(10, 10), XY(700, 300), XY(100, 90));    /* and one under "set" */
    GP0(0xE6000000u);
    GP0(CMD(0x02, 0x302010), XY(512, 256), XY(33, 7));
    GP0(CMD(0x2A, 0x80FF80), XY(0, 0), XY(319, 0), XY(0, 239), XY(319, 239));
}

static void equal_vram(const u16 *want, const char *what) {
    const u16 *got = gpu_select_vram();
    u32 i;

    for (i = 0; i < PIXELS; i++) {
        if (got[i] != want[i]) {
            printf("gpuselect: FAIL %s: pixel (%u, %u) is 0x%04X, the software GPU's is 0x%04X\n", what, i % 1024u, i / 1024u,
                   (unsigned)got[i], (unsigned)want[i]);
            exit(1);
        }
    }
}

/* the two parts on the software GPU alone, straight through its own calls: the reference */
static void make_reference(void) {
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    gpu_select_reset();
    part1();
    memcpy(halfway, gpu_soft_vram(), sizeof(halfway));
    part2();
    memcpy(reference, gpu_soft_vram(), sizeof(reference));
}

static void to_mode(GpuSelectMode mode, u32 every) {
    char why[256] = "";

    if (gpu_select_set_mode(mode, every, why, sizeof(why)) != 0) {
        printf("gpuselect: FAIL: mode %d refused: %s\n", (int)mode, why);
        exit(1);
    }
    CHECK(gpu_select_mode() == mode);
}

static void case_soft(void) {
    GpuPrimSink sink;
    GpuSelectStats st;
    const u32 tri[] = {CMD(0x20, 0x00FFFF), XY(400, 300), XY(500, 310), XY(420, 400)};
    u32 hash;

    make_reference();
    CHECK(gpu_select_vram() == gpu_soft_vram() && gpu_select_vram_hash() == gpu_soft_vram_hash());
    gpu_select_install();
    sink = gpu_set_prim_sink(NULL, NULL);
    CHECK(sink == gpu_soft_sink);                       /* the default mode installs the software GPU's own sink */
    hash = gpu_soft_vram_hash();
    sink(tri, 4, NULL);
    CHECK(gpu_soft_vram_hash() != hash);
    gpu_select_gp1(0x10000007u);
    CHECK(gpu_select_gpuread() == 2);
    gpu_select_stats(&st);
    CHECK(st.frames == 0 && st.commands == 0 && st.fallbacks == 0);     /* nothing of the switch ran */
}

static void case_no_vulkan(void) {
    char why[256] = "";

    CHECK(!vkback_built());
    CHECK(gpu_select_set_mode(GPU_SELECT_VULKAN, 0, why, sizeof(why)) == -1 && strstr(why, "no Vulkan renderer") != NULL);
    CHECK(gpu_select_set_mode(GPU_SELECT_SHADOW, 0, why, sizeof(why)) == -1);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    CHECK(pc_renderer_disabled() != NULL && strcmp(pc_renderer_disabled(), "Not included in this build") == 0);
    make_reference();
}

static void case_args(void) {
    char a0[] = "pc_game", a1[] = "--frames", a2[] = "5", a3[] = "--renderer", a4[] = "original", a5[] = "--window";
    char *argv[] = {a0, a1, a2, a3, a4, a5, NULL};
    int argc = 6;

    pc_renderer_opt_args(&argc, argv);
    CHECK(argc == 4 && argv[1] == a1 && argv[2] == a2 && argv[3] == a5 && argv[4] == NULL);
    CHECK(pc_renderer_option() == PC_RENDERER_ORIGINAL && pc_renderer_active() == PC_RENDERER_ORIGINAL);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    argc = 1;
    pc_renderer_opt_args(&argc, argv);                  /* no switch: nothing */
    CHECK(argc == 1);
}

/* `--renderer VALUE` through the option's own entry */
static void choose(const char *value) {
    char a0[] = "pc_game", a1[] = "--renderer", a2[32];
    char *argv[] = {a0, a1, a2, NULL};
    int argc = 3;

    snprintf(a2, sizeof(a2), "%s", value);
    pc_renderer_opt_args(&argc, argv);
    CHECK(argc == 1);
    pc_renderer_opt_start(NULL);
    pc_render_scale_start();
}

static void case_vulkan(void) {
    GpuSelectStats st;
    u16 want[6];
    u32 i;

    make_reference();
    CHECK(gpu_soft_read_vram(1022, 100, 3, 2, want) == 1);   /* a read that wraps at the right edge */
    gpu_select_reset();
    choose("vulkan");
    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && pc_renderer_active() == PC_RENDERER_VULKAN && pc_renderer_disabled() == NULL);
    gpu_select_reset();
    part1();
    equal_vram(halfway, "part 1 on the Vulkan GPU");
    part2();
    equal_vram(reference, "the scene on the Vulkan GPU");
    CHECK(gpu_select_vram() != gpu_soft_vram());
    GP0(0xC0000000u, XY(1022, 100), XY(3, 2));
    for (i = 0; i < 3; i++) {
        CHECK(gpu_select_gpuread() == ((u32)want[2 * i] | ((u32)want[2 * i + 1] << 16)));
    }
    gpu_select_gp1(0x10000007u);
    CHECK(gpu_select_gpuread() == 2);
    gpu_select_stats(&st);
    CHECK(st.frames == 2 && st.copies == 2 && st.reads == 1 && st.gap_lines == 0 && st.fallbacks == 0);
    GP0(CMD(0x40, 0xFFFFFF), XY(0, 0), XY(5, 5));           /* a line, a texture window, a dithered polygon: counted by kind */
    GP0(0xE2000000u | 0x00421u, CMD(0x64, 0x808080), XY(400, 400), XY(0, 0), XY(8, 8), 0xE2000000u);
    GP0(0xE1000000u | 0x0600u, CMD(0x30, 0xFF0000), XY(600, 300), 0x00FF00u, XY(650, 300), 0x0000FFu, XY(600, 350), 0xE1000000u | 0x0400u);
    gpu_select_stats(&st);
    CHECK(st.gap_lines == 1 && st.gap_window == 1 && st.gap_dither == 1);
    CHECK(gpu_select_vram_hash() != 0);
}

static void case_switch(void) {
    make_reference();
    gpu_select_reset();
    part1();
    to_mode(GPU_SELECT_VULKAN, 0);                          /* the Vulkan GPU takes the VRAM and the environment */
    equal_vram(halfway, "after the change to Vulkan");
    part2();
    equal_vram(reference, "part 2 on the Vulkan GPU after the change");
    to_mode(GPU_SELECT_SOFT, 0);                            /* and back: the software GPU takes the Vulkan VRAM */
    CHECK(gpu_select_vram() == gpu_soft_vram());
    equal_vram(reference, "after the change back");
    gpu_select_reset();
    to_mode(GPU_SELECT_VULKAN, 0);
    part1();
    to_mode(GPU_SELECT_SHADOW, 1);                          /* from Vulkan to shadow: the software GPU gets the pixels */
    part2();
    equal_vram(reference, "part 2 in shadow mode after part 1 on Vulkan");
    CHECK(gpu_select_report(stdout) == 0);
    to_mode(GPU_SELECT_SOFT, 0);
    equal_vram(reference, "after shadow mode");
}

static void case_shadow(void) {
    GpuSelectStats st;
    const u16 wrong = 0x7C1F;

    make_reference();
    gpu_select_reset();
    choose("shadow:1");
    CHECK(gpu_select_mode() == GPU_SELECT_SHADOW && pc_renderer_active() == PC_RENDERER_ORIGINAL);
    gpu_select_reset();
    part1();
    part2();
    equal_vram(reference, "shadow mode shows the software GPU's VRAM");
    CHECK(gpu_select_vram() == gpu_soft_vram());
    gpu_select_stats(&st);
    CHECK(st.frames == 2 && st.frames_compared == 2 && st.calls_compared >= 15 && st.pixels_differing == 0 && st.pixels_carried == 0);
    CHECK(gpu_select_report(stdout) == 0);
    /* the negative control: one wrong pixel in the Vulkan VRAM beside a flat triangle, inside its box */
    frame(2);
    CHECK(vkback_write(119, 109, 1, 1, &wrong) == 1);
    GP0(CMD(0x20, 0x123456), XY(10, 10), XY(120, 30), XY(40, 110));
    gpu_select_stats(&st);
    CHECK(st.pixels_differing == 1);
    CHECK(gpu_select_report(stdout) == 1);
    gpu_select_stats(&st);
    CHECK(st.rows_outside == 1);
    /* the comparison put the pixel right: the same triangle again differs nowhere */
    GP0(CMD(0x20, 0x123456), XY(10, 10), XY(120, 30), XY(40, 110));
    gpu_select_stats(&st);
    CHECK(st.pixels_differing == 1);
    /* a frame that is not compared leaves a pixel: the next compared frame counts it as carried */
    to_mode(GPU_SELECT_SHADOW, 2);
    frame(3);                                               /* the switch's fourth frame: of every 2, compared */
    gpu_select_stats(&st);
    CHECK(st.frames == 4 && st.frames_compared == 4 && st.pixels_carried == 0);
    frame(4);                                               /* its fifth: not compared */
    CHECK(vkback_write(900, 500, 1, 1, &wrong) == 1);
    GP0(CMD(0x20, 0x654321), XY(10, 10), XY(120, 30), XY(40, 110));
    gpu_select_stats(&st);
    CHECK(st.frames_compared == 4 && st.pixels_differing == 1 && st.pixels_carried == 0);
    frame(5);
    gpu_select_stats(&st);
    CHECK(st.pixels_carried == 1 && st.frames_compared == 5);
}

static void case_fallback(void) {
    static u16 picture[PIXELS];
    GpuPrimSink sink;
    GpuSelectStats st;
    const u32 tri[] = {CMD(0x20, 0x00FFFF), XY(400, 300), XY(500, 310), XY(420, 400)};
    u32 hash;

    make_reference();
    gpu_select_reset();
    to_mode(GPU_SELECT_VULKAN, 0);
    gpu_select_install();
    gpu_select_reset();
    part1();
    memcpy(picture, gpu_select_vram(), sizeof(picture));     /* the last picture shown */
    equal_vram(halfway, "before the failure");
    vkback_inject_failure("the device was lost (test)");
    part2();                                                /* the first call finds the failure; the rest draws on the software GPU */
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && pc_renderer_active() == PC_RENDERER_ORIGINAL);
    equal_vram(reference, "the software GPU after the failure");
    gpu_select_stats(&st);
    CHECK(st.fallbacks == 1);
    sink = gpu_set_prim_sink(NULL, NULL);
    CHECK(sink == gpu_soft_sink);
    hash = gpu_soft_vram_hash();
    sink(tri, 4, NULL);
    CHECK(gpu_soft_vram_hash() != hash);
    vkback_inject_failure(NULL);
}

/* ---- carry: the state crosses a change of mode -------------------------------------------------------------------------------- */

#define PAGE_A 10u      /* texture page x 640 */
#define PAGE_B 11u      /* texture page x 704 */
#define TPF_15 0x0100u

static void upload16(u32 x, u32 mul) {
    u32 w[3 + 128], i;

    w[0] = 0xA0000000u;
    w[1] = XY(x, 0);
    w[2] = XY(16, 16);
    for (i = 0; i < 128; i++) {
        u32 a = (i * 2u * mul + 5u) & 0x7FFFu, b = ((i * 2u + 1u) * (mul + 16u) + 9u) & 0x7FFFu;

        w[3 + i] = ((a == 0 ? 1u : a) | ((i & 1u) ? 0x8000u : 0u)) | ((b == 0 ? 1u : b) << 16);
    }
    (void)gpu_select_gp0(w, 3 + 128);
}

/* two textures, GP0(E1h) on page A with blend mode 0, then (`polygon`) a textured triangle without area whose own attribute says
 * page B and blend mode 1: it draws nothing and rewrites the draw mode */
static void carry_before(int polygon) {
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x203040), XY(0, 0), XY(320, 240));
    upload16(640, 37);
    upload16(704, 91);
    GP0(0xE1000000u | 0x0400u | TPF_15 | PAGE_A);
    if (polygon) {
        GP0(CMD(0x24, 0x808080), XY(5, 5), 0, XY(5, 5), (TPF_15 | 0x0020u | PAGE_B) << 16, XY(5, 5), 0);
    }
}

/* no GP0(E1h) here: a raw textured rectangle, a blended textured one, a blended flat one */
static void carry_after(void) {
    GP0(CMD(0x65, 0x808080), XY(20, 20), 0, XY(16, 16));
    GP0(CMD(0x66, 0x808080), XY(60, 20), 0, XY(16, 16));
    GP0(CMD(0x62, 0x404040), XY(100, 20), XY(30, 30));
}

static void case_carry(void) {
    static u16 want[PIXELS], other[PIXELS];
    static u32 data[3 + 60];
    u32 status, i, r0, r1;

    /* the original renderer, uninterrupted; and the proof that the scene shows the polygon's page: without it the picture differs */
    gpu_select_reset();
    carry_before(0);
    carry_after();
    memcpy(other, gpu_soft_vram(), sizeof(other));
    gpu_select_reset();
    carry_before(1);
    status = gpu_soft_status();
    CHECK((status & 0x1FFu) == (TPF_15 | 0x0020u | PAGE_B));
    carry_after();
    memcpy(want, gpu_soft_vram(), sizeof(want));
    CHECK(memcmp(want, other, sizeof(want)) != 0);

    /* by choice, from Vulkan to the original */
    gpu_select_reset();
    to_mode(GPU_SELECT_VULKAN, 0);
    gpu_select_reset();
    carry_before(1);
    CHECK(gpu_soft_status() == status);
    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(gpu_soft_status() == status);
    carry_after();
    equal_vram(want, "page B after the change back by choice");

    /* by a forced failure */
    gpu_select_reset();
    to_mode(GPU_SELECT_VULKAN, 0);
    gpu_select_reset();
    carry_before(1);
    vkback_inject_failure("the device was lost (test)");
    carry_after();
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && gpu_soft_status() == status);
    equal_vram(want, "page B after the forced failure");

    /* towards Vulkan: its GPU takes the draw mode the polygon left */
    gpu_select_reset();
    carry_before(1);
    to_mode(GPU_SELECT_VULKAN, 0);
    carry_after();
    equal_vram(want, "page B on the Vulkan GPU after the change to it");
    to_mode(GPU_SELECT_SOFT, 0);
    equal_vram(want, "and back");

    /* an upload half sent (under "check the mask bit", over pixels with the bit) and a read half done */
    data[0] = 0xA0000000u;
    data[1] = XY(1018, 20);                                 /* wraps at the right edge */
    data[2] = XY(12, 10);
    for (i = 0; i < 60; i++) {
        data[3 + i] = (0x1234u + i * 77u) | ((0x8421u + i * 131u) << 16);
    }
    gpu_select_reset();
    carry_before(1);
    GP0(0xE6000001u, CMD(0x60, 0x2040C0), XY(0, 22), XY(8, 4), 0xE6000002u);
    (void)gpu_select_gp0(data, 3 + 25);
    (void)gpu_select_gp0(data + 28, 35);
    GP0(0xC0000000u, XY(1020, 21), XY(3, 2));
    r0 = gpu_select_gpuread();
    r1 = gpu_select_gpuread();
    memcpy(want, gpu_soft_vram(), sizeof(want));
    for (i = 0; i < 3; i++) {       /* 0: Vulkan to the original by choice; 1: by a failure; 2: the original to Vulkan and back */
        gpu_select_reset();
        if (i != 2) {
            to_mode(GPU_SELECT_VULKAN, 0);
            gpu_select_reset();
        }
        carry_before(1);
        GP0(0xE6000001u, CMD(0x60, 0x2040C0), XY(0, 22), XY(8, 4), 0xE6000002u);
        (void)gpu_select_gp0(data, 3 + 25);
        if (i == 0) {
            to_mode(GPU_SELECT_SOFT, 0);
        } else if (i == 1) {
            vkback_inject_failure("the device was lost (test)");
        } else {
            to_mode(GPU_SELECT_VULKAN, 0);
        }
        (void)gpu_select_gp0(data + 28, 35);
        CHECK(i == 2 || gpu_select_mode() == GPU_SELECT_SOFT);
        GP0(0xC0000000u, XY(1020, 21), XY(3, 2));
        CHECK(gpu_select_gpuread() == r0);
        if (i == 2) {
            to_mode(GPU_SELECT_SOFT, 0);
        } else {
            to_mode(GPU_SELECT_VULKAN, 0);
        }
        CHECK(gpu_select_gpuread() == r1);
        equal_vram(want, i == 0 ? "an upload cut by a change by choice" : i == 1 ? "an upload cut by a failure" : "an upload cut by a change to Vulkan");
        to_mode(GPU_SELECT_SOFT, 0);
    }
}

/* ---- streams: random input, cut at random words ----------------------------------------------------------------------------- */

#define MAX_WORDS 8192u
#define MAX_OPS 512u
#define MAX_SNAPS 12u
#define MAX_READS 10u
#define NEVER 1000000000u       /* shadow mode comparing every NEVER-th frame: no comparison puts a pixel of the Vulkan VRAM right */

enum { OP_GP0, OP_GP1, OP_READ };
enum { W_START, W_INSIDE, W_DATA, W_POLYLINE, W_KINDS };

typedef struct {
    u8 kind;
    u32 at, n;      /* OP_GP0: pool[at .. at + n) */
    u32 word;       /* OP_GP1 */
} Op;

static u32 pool[MAX_WORDS];
static u8 what[MAX_WORDS];              /* what a pool word is: a command's first word, a later one, upload data, inside a polyline */
static Op ops[MAX_OPS];
static u32 n_pool, n_ops, owed, n_reads, rnd_state;
static u16 snaps[MAX_SNAPS][PIXELS];    /* the reference VRAM before the ops that have a slot */
static int slot_of[MAX_OPS];
static u16 ref_final[PIXELS];
static u32 ref_sig[MAX_OPS], ref_ret[MAX_OPS];

static u32 rnd(void) {
    rnd_state ^= rnd_state << 13;
    rnd_state ^= rnd_state >> 17;
    rnd_state ^= rnd_state << 5;
    return rnd_state;
}

static u32 below(u32 n) {
    return (rnd() >> 8) % n;
}

static void put(u32 word, u8 kind) {
    CHECK(n_pool < MAX_WORDS);
    pool[n_pool] = word;
    what[n_pool++] = kind;
}

static int exact_only;                  /* make_stream: only the classes both renderers draw to the bit (case `cuts`) */

static u32 vertex_near(void) {
    return XY((s32)below(420) - 40, (s32)below(330) - 40);
}

static u32 vertex(void) {
    return below(40) == 0 ? XY(below(2048), below(2048)) : XY((s32)below(420) - 40, (s32)below(330) - 40);
}

/* A copy; one in three lies over its own source, a few pixels before or after it, where the streams draw and upload: the original
 * renderer copies forward, pixel by pixel, from the VRAM as it is at that moment. */
static void copy_command(void) {
    put(0x80000000u, W_START);
    if (below(3) == 0) {
        u32 x = below(2) ? below(360) : 636u + below(120), y = below(2) ? below(260) : below(40);

        put(XY(x, y), W_INSIDE);
        put(XY((x + below(17) - 8u) & 0x3FFu, (y + below(13) - 6u) & 0x1FFu), W_INSIDE);
    } else {
        put(XY(below(1024), below(512)), W_INSIDE);
        put(XY(below(1024), below(512)), W_INSIDE);
    }
    put(XY(1u + below(40), 1u + below(30)), W_INSIDE);
}

/* one command, any class; an upload leaves its data owed */
static void command(void) {
    u32 r = below(100), cmd, i, nv;

    if (r < 22) {                   /* a polygon */
        cmd = 0x20u + below(32);
        nv = (cmd & 8u) ? 4u : 3u;
        put(CMD(cmd, rnd() & 0xFFFFFFu), W_START);
        for (i = 0; i < nv; i++) {
            if (i > 0 && (cmd & 0x10u)) {
                put(rnd() & 0xFFFFFFu, W_INSIDE);
            }
            put(vertex(), W_INSIDE);
            if (cmd & 4u) {         /* u, v and above them any CLUT or texture-page attribute */
                put(below(3) == 0 ? rnd() : (rnd() & 0xFFFFu) | ((TPF_15 * below(3) | (below(4) << 5) | (8u + below(4))) << 16), W_INSIDE);
            }
        }
    } else if (r < 32) {            /* a line or a polyline */
        cmd = 0x40u + below(32);
        nv = (cmd & 8u) ? 2u + below(4) : 2u;
        put(CMD(cmd, rnd() & 0xFFFFFFu), W_START);
        for (i = 0; i < nv; i++) {
            if (i > 0 && (cmd & 0x10u)) {
                put(rnd() & 0xFFFFFFu, (cmd & 8u) ? W_POLYLINE : W_INSIDE);
            }
            put(vertex(), (cmd & 8u) ? W_POLYLINE : W_INSIDE);
        }
        if (cmd & 8u) {
            put(0x55555555u, W_POLYLINE);
        }
    } else if (r < 50) {            /* a rectangle */
        cmd = 0x60u + below(32);
        put(CMD(cmd, rnd() & 0xFFFFFFu), W_START);
        put(vertex(), W_INSIDE);
        if (cmd & 4u) {
            put(rnd(), W_INSIDE);
        }
        if ((cmd & 0x18u) == 0) {
            put(XY(below(48), below(40)), W_INSIDE);
        }
    } else if (r < 56) {            /* a fill */
        put(CMD(0x02, rnd() & 0xFFFFFFu), W_START);
        put(XY(below(1024), below(512)), W_INSIDE);
        put(XY(1u + below(64), 1u + below(40)), W_INSIDE);
    } else if (r < 62) {            /* a copy, sometimes over an edge or over its own source */
        copy_command();
    } else if (r < 72) {            /* an upload */
        u32 w = 1u + below(12), h = 1u + below(10);

        put(0xA0000000u, W_START);
        put(below(4) == 0 ? XY(below(1024), below(512)) : XY(640u + below(120), below(40)), W_INSIDE);
        put(XY(w, h), W_INSIDE);
        owed = (w * h + 1u) / 2u;
    } else if (r < 76) {            /* a read */
        put(0xC0000000u, W_START);
        put(XY(below(1024), below(512)), W_INSIDE);
        put(XY(1u + below(3), 1u + below(3)), W_INSIDE);
    } else if (r < 96) {            /* the drawing environment */
        switch (below(6)) {
        case 0:
            put(0xE1000000u | (rnd() & 0x3FFFu), W_START);
            break;
        case 1:
            put(0xE2000000u | (below(2) ? 0u : rnd() & 0xFFFFFu), W_START);
            break;
        case 2:
            put(0xE3000000u | below(100) | (below(100) << 10), W_START);
            break;
        case 3:
            put(0xE4000000u | (200u + below(824)) | ((150u + below(362)) << 10), W_START);
            break;
        case 4:
            put(0xE5000000u | ((below(64) - 16u) & 0x7FFu) | (((below(64) - 16u) & 0x7FFu) << 11), W_START);
            break;
        default:
            put(0xE6000000u | below(4), W_START);
            break;
        }
    } else {                        /* the one-word rest: no-ops, the IRQ request, unknown codes */
        static const u8 codes[] = {0x00, 0x01, 0x03, 0x1F, 0xE0, 0xE7, 0xF5};

        put(((u32)codes[below(sizeof(codes))] << 24) | (rnd() & 0xFFFFFFu), W_START);
    }
}

/* One command of the classes both renderers draw to the bit: flat polygons and rectangles, 15-bit textured rectangles, fills,
 * copies, uploads, reads, the environment without dithering and without a texture window, and a textured triangle without area
 * (it draws nothing and rewrites the draw mode's page and blend bits). No word of these, read as a command of its own after a
 * cut, is of another class: a coordinate word's top byte is 00h..07h or FFh. */
static void command_exact(void) {
    u32 r = below(100), cmd, i, nv;

    if (r < 20) {                   /* a flat polygon */
        cmd = 0x20u | (below(2) << 1) | (below(2) << 3);
        nv = (cmd & 8u) ? 4u : 3u;
        put(CMD(cmd, rnd() & 0xFFFFFFu), W_START);
        for (i = 0; i < nv; i++) {
            put(vertex_near(), W_INSIDE);
        }
    } else if (r < 34) {            /* a flat rectangle */
        cmd = 0x60u | (below(2) << 1) | (below(4) << 3);
        put(CMD(cmd, rnd() & 0xFFFFFFu), W_START);
        put(vertex_near(), W_INSIDE);
        if ((cmd & 0x18u) == 0) {
            put(XY(below(48), below(40)), W_INSIDE);
        }
    } else if (r < 42) {            /* a textured rectangle from the page's first texels */
        cmd = 0x64u | below(4) | (below(2) ? 0x18u : 0u);
        put(CMD(cmd, below(2) ? 0x808080u : rnd() & 0xFFFFFFu), W_START);
        put(vertex_near(), W_INSIDE);
        put(below(8) | (below(8) << 8), W_INSIDE);
        if ((cmd & 0x18u) == 0) {
            put(XY(1u + below(16), 1u + below(16)), W_INSIDE);
        }
    } else if (r < 46) {            /* a textured triangle without area */
        u32 at = vertex_near();

        put(CMD(0x24u | below(4), 0x808080), W_START);
        put(at, W_INSIDE);
        put(0, W_INSIDE);
        put(at, W_INSIDE);
        put((TPF_15 | (below(4) << 5) | (PAGE_A + below(2))) << 16, W_INSIDE);
        put(at, W_INSIDE);
        put(0, W_INSIDE);
    } else if (r < 52) {            /* a fill */
        put(CMD(0x02, rnd() & 0xFFFFFFu), W_START);
        put(XY(below(1024), below(512)), W_INSIDE);
        put(XY(1u + below(64), 1u + below(40)), W_INSIDE);
    } else if (r < 58) {            /* a copy, sometimes over an edge or over its own source */
        copy_command();
    } else if (r < 72) {            /* an upload */
        u32 w = 1u + below(12), h = 1u + below(10);

        put(0xA0000000u, W_START);
        put(below(4) == 0 ? XY(below(1024), below(512)) : XY(640u + below(120), below(40)), W_INSIDE);
        put(XY(w, h), W_INSIDE);
        owed = (w * h + 1u) / 2u;
    } else if (r < 76) {            /* a read */
        put(0xC0000000u, W_START);
        put(XY(below(1024), below(512)), W_INSIDE);
        put(XY(1u + below(3), 1u + below(3)), W_INSIDE);
    } else if (r < 94) {            /* the drawing environment */
        switch (below(6)) {
        case 0:
            put(0xE1000000u | 0x0400u | TPF_15 | (below(4) << 5) | (PAGE_A + below(2)), W_START);
            break;
        case 1:
            put(0xE2000000u, W_START);
            break;
        case 2:
            put(0xE3000000u | below(100) | (below(100) << 10), W_START);
            break;
        case 3:
            put(0xE4000000u | (200u + below(824)) | ((150u + below(362)) << 10), W_START);
            break;
        case 4:
            put(0xE5000000u | ((below(64) - 16u) & 0x7FFu) | (((below(64) - 16u) & 0x7FFu) << 11), W_START);
            break;
        default:
            put(0xE6000000u | below(4), W_START);
            break;
        }
    } else {
        static const u8 codes[] = {0x00, 0x01, 0x03, 0x1F, 0xE0, 0xE7, 0xF5};

        put(((u32)codes[below(sizeof(codes))] << 24) | (rnd() & 0xFFFFFFu), W_START);
    }
}

static void add_op(u8 kind, u32 at, u32 n, u32 word) {
    CHECK(n_ops < MAX_OPS);
    ops[n_ops].kind = kind;
    ops[n_ops].at = at;
    ops[n_ops].n = n;
    ops[n_ops++].word = word;
}

static void data_words(u32 n) {
    static const u8 top[] = {0x00, 0x01, 0x03, 0x10, 0x1F, 0xE0, 0xE7, 0xF5, 0xFF};

    owed -= n;
    while (n-- != 0) {      /* exact_only: a data word read as a command after a cut is a one-word command without pixels */
        put(exact_only ? (rnd() & 0xFFFFFFu) | ((u32)top[below(sizeof(top))] << 24) : rnd(), W_DATA);
    }
}

/* the pixels of a transfer with the size word `size` */
static u32 xfer_pixels(u32 size) {
    return ((((size & 0xFFFFu) - 1u) & 0x3FFu) + 1u) * ((((size >> 16) - 1u) & 0x1FFu) + 1u);
}

/* one GP1 word in six comes as one of its mirrors: GP1(40h..FFh) are GP1(00h..3Fh) (psx-spx) */
static u32 gp1_mirror(void) {
    return below(6) == 0 ? (1u + below(3)) << 30 : 0u;
}

static void make_stream(u32 seed, int exact) {
    static const u8 gp1[] = {0x00, 0x01, 0x01, 0x02, 0x03, 0x04, 0x05, 0x05, 0x06, 0x07, 0x08, 0x10, 0x10, 0x10, 0x09};
    u32 target, at, i, k;
    int forced = 0;

    rnd_state = seed * 2654435761u + 0x9E3779B9u;
    rnd_state = rnd_state == 0 ? 1u : rnd_state;
    n_pool = n_ops = owed = n_reads = 0;
    exact_only = exact;
    target = exact ? 10u + below(8) : 40u + below(50);
    at = n_pool;
    put(0xE1000000u | 0x0400u | TPF_15 | PAGE_A, W_START);
    put(0xE3000000u, W_START);
    put(0xE4000000u | (511u << 10) | 1023u, W_START);
    add_op(OP_GP0, at, n_pool - at, 0);
    while (n_ops < target) {
        u32 r = below(100);

        if (exact && !forced && owed == 0 && n_ops >= target / 2u) {
            /* every such stream cancels one upload in the middle: a part of its data, then GP1(01h) or GP1(00h) */
            forced = 1;
            at = n_pool;
            put(0xA0000000u, W_START);
            put(XY(640u + below(120), below(40)), W_INSIDE);
            put(XY(4u + below(8), 2u + below(8)), W_INSIDE);
            owed = (xfer_pixels(pool[n_pool - 1u]) + 1u) / 2u;
            data_words(1u + below(owed - 1u));
            add_op(OP_GP0, at, n_pool - at, 0);
            owed = 0;
            add_op(OP_GP1, 0, 0, seed % 3u == 0 ? 0u : 0x01000000u);
            at = n_pool;                    /* and leaves one read half done */
            put(0xC0000000u, W_START);
            put(XY(640u + below(120), below(40)), W_INSIDE);
            put(XY(3, 2), W_INSIDE);
            add_op(OP_GP0, at, n_pool - at, 0);
            add_op(OP_READ, 0, 0, 0);
            n_reads++;
        } else if (owed != 0 && below(5) == 0) {       /* the upload is cancelled, in the middle or before its first data word */
            owed = 0;
            add_op(OP_GP1, 0, 0, (below(4) == 0 ? 0u : 0x01000000u) | gp1_mirror() | (rnd() & 0xFFFFFFu));
        } else if (r < 9) {
            u32 cmd = gp1[below(sizeof(gp1))];

            if (cmd == 0x00 && below(3) != 0) {
                cmd = 0x05;
            }
            if (cmd <= 0x01) {
                owed = 0;
            }
            add_op(OP_GP1, 0, 0, (cmd << 24) | gp1_mirror() | (cmd == 0x10 ? below(16) : cmd == 0x05 ? below(1024) | (below(512) << 10) : rnd() & 0xFFFFFFu));
        } else if (r < 20 && n_reads < MAX_READS) {
            n_reads++;
            add_op(OP_READ, 0, 0, 0);
        } else if (owed != 0) {     /* the data of an upload, in a call of its own: all of it or a part */
            at = n_pool;
            data_words(below(3) == 0 ? owed : 1u + below(owed));
            add_op(OP_GP0, at, n_pool - at, 0);
        } else {
            at = n_pool;
            k = 1u + below(4);
            for (i = 0; i < k && owed == 0; i++) {
                if (exact) {
                    command_exact();
                } else {
                    command();
                }
                if (owed != 0 && below(2) == 0) {       /* data in the command's own call */
                    data_words(below(2) == 0 ? owed : below(owed + 1u));
                }
            }
            add_op(OP_GP0, at, n_pool - at, 0);
        }
    }
}

/* the op that starts at pool word `word`: the call that holds it is split in two there if need be */
static u32 cut_at(u32 word) {
    u32 i, j;

    for (i = 0; i < n_ops; i++) {
        if (ops[i].kind == OP_GP0 && word >= ops[i].at && word < ops[i].at + ops[i].n) {
            break;
        }
    }
    CHECK(i < n_ops);
    if (word == ops[i].at) {
        return i;
    }
    CHECK(n_ops < MAX_OPS);
    for (j = n_ops; j > i + 1; j--) {
        ops[j] = ops[j - 1];
    }
    n_ops++;
    ops[i + 1].kind = OP_GP0;
    ops[i + 1].at = word;
    ops[i + 1].n = ops[i].at + ops[i].n - word;
    ops[i + 1].word = 0;
    ops[i].n = word - ops[i].at;
    return i + 1;
}

/* a pool word of the kind `want` (W_KINDS: any) from `from` on, at random; n_pool when there is none */
static u32 pick_word(u32 want, u32 from) {
    u32 i, n = 0, k;

    for (i = from; i < n_pool; i++) {
        n += want == W_KINDS || what[i] == want;
    }
    if (n == 0) {
        return n_pool;
    }
    k = below(n);
    for (i = from; i < n_pool; i++) {
        if ((want == W_KINDS || what[i] == want) && k-- == 0) {
            return i;
        }
    }
    return n_pool;
}

static u32 fnv(u32 h, u32 v) {
    u32 i;

    for (i = 0; i < 4; i++) {
        h = (h ^ ((v >> (8 * i)) & 0xFFu)) * 16777619u;
    }
    return h;
}

/* everything the software GPU holds between two commands that can be asked for, as one number */
static u32 signature(void) {
    GpuSoftEnv env;
    GpuSoftDisplay d;
    GpuSoftStats st;
    GpuSoftXfer x[2];
    u32 h = 2166136261u, i;
    const u32 *sw = (const u32 *)&st;

    gpu_soft_env(&env);
    gpu_soft_display(&d);
    gpu_soft_stats(&st);
    gpu_soft_xfers(&x[0], &x[1]);
    h = fnv(h, gpu_soft_status());
    for (i = 0; i < 6; i++) {
        h = fnv(h, env.e[i]);
    }
    h = fnv(fnv(fnv(h, d.start_x), d.start_y), d.hrange_x1);
    h = fnv(fnv(fnv(h, d.hrange_x2), d.vrange_y1), d.vrange_y2);
    h = fnv(fnv(fnv(fnv(h, d.mode), d.display_off), d.dma_dir), d.irq);
    for (i = 0; i < sizeof(st) / sizeof(u32); i++) {
        h = fnv(h, sw[i]);
    }
    for (i = 0; i < 2; i++) {
        h = fnv(fnv(fnv(h, (u32)x[i].active), x[i].x), x[i].y);
        h = fnv(fnv(fnv(h, x[i].w), x[i].h), x[i].idx);
    }
    h = fnv(h, (u32)gpu_soft_xfer_pending());
    return h;
}

static u32 run_op(const Op *o) {
    if (o->kind == OP_GP0) {
        return gpu_select_gp0(pool + o->at, o->n);
    }
    if (o->kind == OP_GP1) {
        gpu_select_gp1(o->word);
        return 0;
    }
    return gpu_select_gpuread();
}

/* ---- where the Vulkan GPU may hold another pixel than the original renderer ---------------------------------------------- */

/* A box of VRAM (x1, y1 inclusive) and why its pixels may differ: a command the Vulkan GPU draws inside a tolerance (a Gouraud or
 * textured polygon), one of its known gaps (a line, a dithered polygon, a texture under a texture window: renderer-plan.md, V4 to
 * V6), or a command it draws to the bit over or from such pixels. Collected by note_op from the words themselves and the software
 * GPU's environment before the call; emptied when the pixels have been compared. */
enum { BOX_TOLERANCE, BOX_GAP, BOX_CARRIED, BOX_KINDS };

typedef struct {
    s32 x0, y0, x1, y1;
    int kind;
} DrawBox;

static DrawBox boxes[MAX_WORDS];
static u32 n_boxes;
static u32 n_compared, n_differed, n_taken[BOX_KINDS], n_cancelled;

static s32 sx11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

/* the words of the command at w[0] (gpu_soft_gp0's lengths, psx-spx), or 0 when it runs past `avail` */
static u32 words_of(const u32 *w, u32 avail) {
    u32 cmd = w[0] >> 24, need = 1;

    switch (cmd >> 5) {
    case 0:
        need = cmd == 0x02 ? 3u : 1u;
        break;
    case 1:
        need = 1u + ((cmd & 8u) ? 4u : 3u) * (1u + ((cmd >> 2) & 1u)) + ((cmd & 8u) ? 3u : 2u) * ((cmd >> 4) & 1u);
        break;
    case 2:
        if (cmd & 8u) {
            u32 step = (cmd & 0x10u) ? 2u : 1u;

            for (need = step == 2 ? 4u : 3u; need < avail && (w[need] & 0xF000F000u) != 0x50005000u; need += step) {
            }
            need++;
        } else {
            need = (cmd & 0x10u) ? 4u : 3u;
        }
        break;
    case 3:
        need = 2u + ((cmd >> 2) & 1u) + (((cmd >> 3) & 3u) == 0 ? 1u : 0u);
        break;
    case 4:
        need = 4;
        break;
    case 5:
    case 6:
        need = 3;
        break;
    default:
        break;
    }
    return need <= avail ? need : 0;
}

static void box_add(s32 x0, s32 y0, s32 x1, s32 y1, int kind) {
    if (x0 > x1 || y0 > y1) {
        return;
    }
    CHECK(n_boxes < MAX_WORDS);
    boxes[n_boxes].x0 = x0;
    boxes[n_boxes].y0 = y0;
    boxes[n_boxes].x1 = x1;
    boxes[n_boxes].y1 = y1;
    boxes[n_boxes++].kind = kind;
}

/* the box of the polygon, line or rectangle at w[0] (`n` words) under the environment words `e`: its vertices' box, a pixel wider
 * each way, moved by the drawing offset, cut to the drawing area */
static void box_of_draw(const u32 *w, u32 n, const u32 *e, int kind) {
    u32 cmd = w[0] >> 24, group = cmd >> 5, i;
    s32 x0 = 4096, y0 = 4096, x1 = -4096, y1 = -4096;
    s32 ox = sx11(e[4]), oy = sx11(e[4] >> 11);
    s32 ax1 = (s32)(e[2] & 0x3FFu), ay1 = (s32)((e[2] >> 10) & 0x3FFu), ax2 = (s32)(e[3] & 0x3FFu), ay2 = (s32)((e[3] >> 10) & 0x3FFu);

    if (group == 3) {
        u32 size = (cmd >> 3) & 3u, sw = size == 0 ? w[2 + ((cmd >> 2) & 1u)] : 0;

        x0 = sx11(w[1]);
        y0 = sx11(w[1] >> 16);
        x1 = x0 + (s32)(size == 0 ? sw & 0x3FFu : size == 1 ? 1u : size == 2 ? 8u : 16u) - 1;
        y1 = y0 + (s32)(size == 0 ? (sw >> 16) & 0x1FFu : size == 1 ? 1u : size == 2 ? 8u : 16u) - 1;
    } else {
        u32 step = 1u + ((cmd >> 4) & 1u) + (group == 1 ? (cmd >> 2) & 1u : 0u);

        for (i = 1; i < n; i += step) {
            s32 x = sx11(w[i]), y = sx11(w[i] >> 16);

            if (group == 2 && (cmd & 8u) && i >= 3 && (w[i] & 0xF000F000u) == 0x50005000u) {
                break;
            }
            x0 = x < x0 ? x : x0;
            y0 = y < y0 ? y : y0;
            x1 = x > x1 ? x : x1;
            y1 = y > y1 ? y : y1;
        }
    }
    x0 += ox - 1;
    y0 += oy - 1;
    x1 += ox + 1;
    y1 += oy + 1;
    ay2 = ay2 > 511 ? 511 : ay2;
    box_add(x0 < ax1 ? ax1 : x0, y0 < ay1 ? ay1 : y0, x1 > ax2 ? ax2 : x1, y1 > ay2 ? ay2 : y1, kind);
}

/* Before the op `o` goes to the Vulkan GPU: the boxes of its commands whose pixels may differ, and the count of uploads that a
 * GP1(00h) or GP1(01h) ends after a part of their pixels has arrived. */
static void note_op(const Op *o) {
    GpuSoftEnv env;
    GpuSoftXfer up;
    const u32 *w = pool + o->at;
    u32 *e = env.e;
    u32 i = 0, left;

    gpu_soft_xfers(&up, NULL);
    if (o->kind == OP_GP1 && ((o->word >> 24) & 0x3Fu) <= 0x01 && up.active && up.idx != 0) {
        n_cancelled++;
    }
    if (o->kind != OP_GP0) {
        return;
    }
    gpu_soft_env(&env);
    left = up.active ? (up.w * up.h - up.idx + 1u) / 2u : 0u;
    while (i < o->n) {
        u32 cmd, group, n;

        if (left != 0) {
            n = left < o->n - i ? left : o->n - i;
            left -= n;
            i += n;
            continue;
        }
        n = words_of(w + i, o->n - i);
        if (n == 0) {
            break;
        }
        cmd = w[i] >> 24;
        group = cmd >> 5;
        if (group >= 1 && group <= 3) {
            u32 textured = group != 2 && (cmd & 4u) != 0;
            int gap = group == 2 || (textured && (e[1] & 0xFFFFFu) != 0)
                      || (group == 1 && (e[0] & 0x200u) != 0 && ((cmd & 0x10u) != 0 || (textured && (cmd & 1u) == 0)));

            if (gap || (group == 1 && (cmd & 0x14u) != 0) || n_boxes != 0) {
                box_of_draw(w + i, n, e, gap ? BOX_GAP : group == 1 && (cmd & 0x14u) != 0 ? BOX_TOLERANCE : BOX_CARRIED);
            }
        } else if (group == 4 && n_boxes != 0) {    /* a copy may bring such pixels: its target (the whole VRAM if it wraps) */
            u32 x = w[i + 2] & 0x3FFu, y = (w[i + 2] >> 16) & 0x1FFu;
            u32 cw = (((w[i + 3] & 0xFFFFu) - 1u) & 0x3FFu) + 1u, ch = (((w[i + 3] >> 16) - 1u) & 0x1FFu) + 1u;

            if (x + cw > 1024u || y + ch > 512u) {
                box_add(0, 0, 1023, 511, BOX_CARRIED);
            } else {
                box_add((s32)x, (s32)y, (s32)(x + cw - 1u), (s32)(y + ch - 1u), BOX_CARRIED);
            }
        } else if (group == 5) {
            left = (xfer_pixels(w[i + 2]) + 1u) / 2u;
        }
        if (cmd >= 0xE1 && cmd <= 0xE6) {
            e[cmd - 0xE1] = w[i];
        } else if (group == 1 && (cmd & 4u) != 0) {     /* a textured polygon's own page and blend bits */
            e[0] = (e[0] & ~0x9FFu) | ((w[i + 4 + ((cmd >> 4) & 1u)] >> 16) & 0x9FFu);
        }
        i += n;
    }
}

/* why the pixel may differ, or -1: it is in no box */
static int box_kind(s32 x, s32 y) {
    int kind = -1;
    u32 k;

    for (k = 0; k < n_boxes; k++) {
        if (x >= boxes[k].x0 && x <= boxes[k].x1 && y >= boxes[k].y0 && y <= boxes[k].y1) {
            if (boxes[k].kind == BOX_GAP) {
                return BOX_GAP;
            }
            kind = boxes[k].kind == BOX_TOLERANCE || kind == BOX_TOLERANCE ? BOX_TOLERANCE : BOX_CARRIED;
        }
    }
    return kind;
}

static void dump_stream(void) {
    u32 i, k;

    for (i = 0; i < n_ops; i++) {
        printf("gpuselect:   op %u: %s", i, ops[i].kind == OP_GP0 ? "GP0" : ops[i].kind == OP_GP1 ? "GP1" : "GPUREAD");
        if (ops[i].kind == OP_GP1) {
            printf(" %08X", ops[i].word);
        }
        for (k = 0; ops[i].kind == OP_GP0 && k < ops[i].n; k++) {
            printf(" %08X", pool[ops[i].at + k]);
        }
        printf("\n");
    }
}

static void stream_fail(u32 seed, const char *how, u32 c1, u32 c2, const char *text) {
    printf("gpuselect: FAIL stream %u, changed %s (first cut before op %u, second before op %u of %u): %s\n", seed, how, c1, c2, n_ops, text);
    dump_stream();
    exit(1);
}

/* Before a change of mode or a read, on the Vulkan GPU: its VRAM as the switch shows it against the original run's before the op
 * `i`, every pixel, first. A pixel outside every box differs for no reason the Vulkan GPU's drawing gives: that fails. The ones
 * inside are counted by kind, and only then, and only if there are any, both VRAMs take the original run's pixels (through shadow
 * mode, where both are in reach), so that the rest of the stream starts from the same picture. */
static void same_pixels(u32 seed, const char *how, u32 c1, u32 c2, u32 i) {
    const u16 *want, *got;
    char text[240];
    u32 p, differing = 0;

    CHECK(slot_of[i] >= 0 && gpu_select_mode() == GPU_SELECT_VULKAN);
    want = snaps[slot_of[i]];
    got = gpu_select_vram();
    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN);
    n_compared++;
    for (p = 0; p < PIXELS; p++) {
        if (got[p] != want[p]) {
            int kind = box_kind((s32)(p % 1024u), (s32)(p / 1024u));

            if (kind < 0) {
                snprintf(text, sizeof(text), "before op %u the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is 0x%04X, and no "
                         "command it draws differently reaches that pixel", i, p % 1024u, p / 1024u, (unsigned)got[p], (unsigned)want[p]);
                stream_fail(seed, how, c1, c2, text);
            }
            n_taken[kind]++;
            differing++;
        }
    }
    n_boxes = 0;
    if (differing != 0) {
        n_differed++;
        to_mode(GPU_SELECT_SHADOW, 0);
        gpu_soft_write_vram(0, 0, 1024, 512, want);
        CHECK(vkback_write(0, 0, 1024, 512, want) == 1);
        to_mode(GPU_SELECT_VULKAN, 0);
    }
}

static void check_op(u32 seed, const char *how, u32 c1, u32 c2, u32 i, u32 ret) {
    char text[320];
    u32 sig = signature();

    if (ret != ref_ret[i] || sig != ref_sig[i]) {
        snprintf(text, sizeof(text), "first difference after op %u (%s, first word 0x%08X): the call answers 0x%08X (original: 0x%08X), "
                 "the software GPU's state is %s", i, ops[i].kind == OP_GP0 ? "GP0" : ops[i].kind == OP_GP1 ? "GP1" : "GPUREAD",
                 ops[i].kind == OP_GP0 ? pool[ops[i].at] : ops[i].word, ret, ref_ret[i], sig == ref_sig[i] ? "equal" : "different");
        stream_fail(seed, how, c1, c2, text);
    }
}

static void check_vram(u32 seed, const char *how, u32 c1, u32 c2, const u16 *got, const u16 *want, const char *when) {
    char text[200];
    u32 i;

    for (i = 0; i < PIXELS; i++) {
        if (got[i] != want[i]) {
            snprintf(text, sizeof(text), "first difference %s: pixel (%u, %u) is 0x%04X, the original's is 0x%04X", when, i % 1024u, i / 1024u,
                     (unsigned)got[i], (unsigned)want[i]);
            stream_fail(seed, how, c1, c2, text);
        }
    }
}

static void case_streams(u32 first, u32 count) {
    u32 cut_kind[W_KINDS] = {0, 0, 0, 0}, half_up = 0, half_rd = 0;
    u32 seed;

    for (seed = first; seed < first + count; seed++) {
        GpuSoftXfer x[2];
        u32 c1, c2, w1, w2, i, slots = 0;

        /* the stream and its two cuts: the second by turns inside an upload's data, inside a polyline, anywhere */
        make_stream(seed, 0);
        w2 = pick_word(seed % 4u == 1 ? W_DATA : seed % 4u == 2 ? W_POLYLINE : W_KINDS, 1);
        if (w2 == n_pool) {
            w2 = pick_word(W_KINDS, 1);
        }
        w1 = below(w2 + 1u);
        c1 = cut_at(w1);
        c2 = cut_at(w2);
        c1 = cut_at(w1);        /* the second cut may have moved the first one's op */
        cut_kind[what[w2]]++;

        /* 1: the original renderer, no change */
        gpu_select_reset();
        for (i = 0; i < n_ops; i++) {
            slot_of[i] = -1;
            if (i == c1 || i == c2 || ops[i].kind == OP_READ) {
                CHECK(slots < MAX_SNAPS);
                slot_of[i] = (int)slots;
                memcpy(snaps[slots++], gpu_soft_vram(), sizeof(snaps[0]));
            }
            if (i == c2) {
                gpu_soft_xfers(&x[0], &x[1]);
                half_up += x[0].active != 0;
                half_rd += x[1].active != 0;
            }
            ref_ret[i] = run_op(&ops[i]);
            ref_sig[i] = signature();
        }
        memcpy(ref_final, gpu_soft_vram(), sizeof(ref_final));

        /* 2: to Vulkan at the first cut, back by choice at the second */
        gpu_select_reset();
        n_boxes = 0;
        for (i = 0; i < n_ops; i++) {
            if (i == c1) {
                to_mode(GPU_SELECT_VULKAN, 0);
            }
            if (i == c2) {
                same_pixels(seed, "by choice", c1, c2, i);
                to_mode(GPU_SELECT_SOFT, 0);
                check_vram(seed, "by choice", c1, c2, gpu_soft_vram(), snaps[slot_of[i]], "at the change back");
            } else if (ops[i].kind == OP_READ && gpu_select_mode() == GPU_SELECT_VULKAN) {
                same_pixels(seed, "by choice", c1, c2, i);
            }
            if (gpu_select_mode() == GPU_SELECT_VULKAN) {
                note_op(&ops[i]);
            }
            check_op(seed, "by choice", c1, c2, i, run_op(&ops[i]));
        }
        CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
        check_vram(seed, "by choice", c1, c2, gpu_soft_vram(), ref_final, "at the end");

        /* 3: Vulkan from the start, a forced failure at the second cut: the software GPU draws what came since the last picture */
        gpu_select_reset();
        to_mode(GPU_SELECT_VULKAN, 0);
        n_boxes = 0;
        for (i = 0; i < n_ops; i++) {
            if (i == c2) {
                vkback_inject_failure("forced (test)");
            } else if (i < c2 && (i == c1 || ops[i].kind == OP_READ)) {
                same_pixels(seed, "by a forced failure", c1, c2, i);
            }
            if (i < c2) {
                note_op(&ops[i]);
            }
            check_op(seed, "by a forced failure", c1, c2, i, run_op(&ops[i]));
        }
        (void)gpu_select_vram();        /* a failure no call has met yet is met here */
        CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
        check_vram(seed, "by a forced failure", c1, c2, gpu_soft_vram(), ref_final, "at the end");
        vkback_inject_failure(NULL);
    }
    printf("gpuselect: streams %u to %u: %u streams, each changed by choice and by a forced failure: 0 differences\n", first,
           first + count - 1u, count);
    printf("gpuselect: second cut: inside an upload's data %u, inside a polyline %u, inside another command %u, before a command %u; "
           "with an upload half sent %u, with a read half done %u\n", cut_kind[W_DATA], cut_kind[W_POLYLINE], cut_kind[W_INSIDE],
           cut_kind[W_START], half_up, half_rd);
    printf("gpuselect: compared first: %u comparisons of the whole VRAM before a change or a read, %u with a difference; pixels then "
           "taken from the original run: %u in a Gouraud or textured polygon's box, %u in a known gap's (lines, dithering, the "
           "texture window), %u in an exact command's over such pixels; anywhere else: 0\n", n_compared, n_differed,
           n_taken[BOX_TOLERANCE], n_taken[BOX_GAP], n_taken[BOX_CARRIED]);
    printf("gpuselect: uploads cancelled in the middle by GP1(00h) or GP1(01h) on the Vulkan GPU: %u\n", n_cancelled);
}

/* ---- cuts: short streams of exact classes, cut after every word -------------------------------------------------------------- */

/* the ops [from, to), each answer and the software GPU's state after it against the original run's */
static void run_ops(u32 seed, const char *how, u32 c, u32 from, u32 to) {
    u32 i;

    for (i = from; i < to; i++) {
        check_op(seed, how, c, c, i, run_op(&ops[i]));
    }
}

static void case_cuts(u32 first, u32 count) {
    u32 cuts = 0, half_up = 0, half_rd = 0, before_cancel = 0, after_cancel = 0, in_data = 0;
    u32 seed;

    for (seed = first; seed < first + count; seed++) {
        u32 k, places;

        make_stream(seed, 1);
        places = n_pool + n_ops;
        for (k = 1; k < places; k++) {      /* after the word k - 1; then before each op that is not a GP0 call */
            GpuSoftXfer x[2];
            u32 c, i, cancels;

            make_stream(seed, 1);
            CHECK(places == n_pool + n_ops);
            if (k < n_pool) {
                in_data += what[k] == W_DATA;
                c = cut_at(k);
            } else if (ops[k - n_pool].kind != OP_GP0) {
                c = k - n_pool;
            } else {
                continue;
            }
            cuts++;

            /* the original renderer, no change */
            gpu_select_reset();
            for (i = 0; i < n_ops; i++) {
                gpu_soft_xfers(&x[0], &x[1]);
                cancels = ops[i].kind == OP_GP1 && ((ops[i].word >> 24) & 0x3Fu) <= 0x01 && x[0].active && x[0].idx != 0;
                if (i == c) {
                    memcpy(snaps[0], gpu_soft_vram(), sizeof(snaps[0]));
                    half_up += x[0].active != 0;
                    half_rd += x[1].active != 0;
                    before_cancel += cancels;
                }
                after_cancel += i + 1u == c && cancels;
                ref_ret[i] = run_op(&ops[i]);
                ref_sig[i] = signature();
            }
            memcpy(ref_final, gpu_soft_vram(), sizeof(ref_final));

            /* Vulkan from the start, to the original by choice at the cut */
            gpu_select_reset();
            to_mode(GPU_SELECT_VULKAN, 0);
            run_ops(seed, "from Vulkan by choice", c, 0, c);
            to_mode(GPU_SELECT_SOFT, 0);
            check_vram(seed, "from Vulkan by choice", c, c, gpu_soft_vram(), snaps[0], "at the change");
            run_ops(seed, "from Vulkan by choice", c, c, n_ops);
            check_vram(seed, "from Vulkan by choice", c, c, gpu_soft_vram(), ref_final, "at the end");

            /* Vulkan from the start, a forced failure at the cut */
            gpu_select_reset();
            to_mode(GPU_SELECT_VULKAN, 0);
            run_ops(seed, "from Vulkan by a forced failure", c, 0, c);
            vkback_inject_failure("forced (test)");
            run_ops(seed, "from Vulkan by a forced failure", c, c, n_ops);
            (void)gpu_select_vram();
            CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
            check_vram(seed, "from Vulkan by a forced failure", c, c, gpu_soft_vram(), ref_final, "at the end");
            vkback_inject_failure(NULL);

            /* the original renderer, to Vulkan at the cut; its VRAM at the end, then back */
            gpu_select_reset();
            run_ops(seed, "to Vulkan", c, 0, c);
            to_mode(GPU_SELECT_VULKAN, 0);
            check_vram(seed, "to Vulkan", c, c, gpu_select_vram(), snaps[0], "at the change");
            run_ops(seed, "to Vulkan", c, c, n_ops);
            check_vram(seed, "to Vulkan", c, c, gpu_select_vram(), ref_final, "at the end, on the Vulkan GPU");
            CHECK(gpu_select_mode() == GPU_SELECT_VULKAN);
            to_mode(GPU_SELECT_SOFT, 0);
            check_vram(seed, "to Vulkan", c, c, gpu_soft_vram(), ref_final, "at the end, back on the original");

            /* Vulkan from the start, shadow mode from the cut, then Vulkan again and the original */
            gpu_select_reset();
            to_mode(GPU_SELECT_VULKAN, 0);
            run_ops(seed, "from Vulkan through shadow mode", c, 0, c);
            to_mode(GPU_SELECT_SHADOW, NEVER);
            check_vram(seed, "from Vulkan through shadow mode", c, c, gpu_soft_vram(), snaps[0], "at the change");
            run_ops(seed, "from Vulkan through shadow mode", c, c, n_ops);
            to_mode(GPU_SELECT_VULKAN, 0);
            to_mode(GPU_SELECT_SOFT, 0);
            check_vram(seed, "from Vulkan through shadow mode", c, c, gpu_soft_vram(), ref_final, "at the end");
        }
    }
    printf("gpuselect: cuts: streams %u to %u: %u cuts (after every word, before every GP1 word and read), each run four ways, every "
           "pixel compared, none taken from another run: 0 differences\n", first, first + count - 1u, cuts);
    printf("gpuselect: cuts: inside an upload's data %u, with an upload half sent %u, with a read half done %u, right before a "
           "GP1(00h) or GP1(01h) that cancels an upload in the middle %u, right after one %u\n", in_data, half_up, half_rd,
           before_cancel, after_cancel);
}

/* ---- cancel: GP1(00h) and GP1(01h) in the middle of an upload ---------------------------------------------------------------- */

static u32 cancel_data[3 + 60];

/* Pixels with the mask bit under a part of the upload's place, the mask setting `mask`, then an upload of 12 x 10 pixels over the
 * right edge of which 50 arrive in two calls, the GP1 `word`, and what uses the pixels: a copy of the upload's place and a read of
 * it through the port. `variant` says where the renderer changes. */
enum { V_ORIGINAL, V_VULKAN, V_CHOICE, V_FAIL_AFTER, V_FAIL_BEFORE, V_SHADOW, V_TO_VULKAN, V_VIA_SHADOW, V_COUNT };

static void cancel_run(int variant, u32 mask, u32 word, u32 *reads) {
    u32 i;

    gpu_select_reset();
    if (variant == V_SHADOW) {
        to_mode(GPU_SELECT_SHADOW, NEVER);
        gpu_select_reset();
    } else if (variant != V_ORIGINAL && variant != V_TO_VULKAN) {
        to_mode(GPU_SELECT_VULKAN, 0);
        gpu_select_reset();
    }
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x203040), XY(0, 0), XY(320, 240));
    GP0(0xE6000001u, CMD(0x60, 0x2040C0), XY(0, 22), XY(8, 4), 0xE6000000u | mask);
    (void)gpu_select_gp0(cancel_data, 3 + 10);
    if (variant == V_TO_VULKAN) {
        to_mode(GPU_SELECT_VULKAN, 0);
    } else if (variant == V_VIA_SHADOW) {
        to_mode(GPU_SELECT_SHADOW, NEVER);
    }
    (void)gpu_select_gp0(cancel_data + 13, 15);
    if (variant == V_FAIL_BEFORE) {
        vkback_inject_failure("the device was lost (test)");
    }
    gpu_select_gp1(word);
    if (variant == V_CHOICE || variant == V_TO_VULKAN) {
        to_mode(GPU_SELECT_SOFT, 0);
    } else if (variant == V_FAIL_AFTER) {
        vkback_inject_failure("the device was lost (test)");
    } else if (variant == V_SHADOW || variant == V_VIA_SHADOW) {
        to_mode(GPU_SELECT_VULKAN, 0);
    }
    GP0(0x80000000u, XY(1018, 20), XY(400, 300), XY(12, 10));
    GP0(0xC0000000u, XY(1020, 21), XY(3, 2));
    for (i = 0; i < 3; i++) {
        reads[i] = gpu_select_gpuread();
    }
}

static void case_cancel(void) {
    static const char *const name[V_COUNT] = {"", "on the Vulkan GPU", "after a change by choice", "after a failure behind the word",
                                              "after a failure before the word", "from shadow mode to Vulkan", "after a change to Vulkan in the data",
                                              "from Vulkan through shadow mode"};
    static const u32 words[2] = {0x01000000u, 0x00000000u};
    static u16 want[PIXELS];
    char text[160];
    u32 wi, mask, i;
    int variant;

    cancel_data[0] = 0xA0000000u;
    cancel_data[1] = XY(1018, 20);
    cancel_data[2] = XY(12, 10);
    for (i = 0; i < 60; i++) {
        cancel_data[3 + i] = (0x1234u + i * 77u) | ((0x8421u + i * 131u) << 16);
    }
    for (wi = 0; wi < 2; wi++) {
        for (mask = 0; mask < 4; mask++) {
            u32 r_want[3], r_got[3];

            cancel_run(V_ORIGINAL, mask, words[wi], r_want);
            memcpy(want, gpu_soft_vram(), sizeof(want));
            /* the scene shows the pixels that arrived: the first one, and the last one's copy */
            CHECK((want[20u * 1024u + 1018u] & 0x7FFFu) == (cancel_data[3] & 0x7FFFu));
            CHECK((want[304u * 1024u + 401u] & 0x7FFFu) == ((cancel_data[3 + 24] >> 16) & 0x7FFFu));
            for (variant = V_VULKAN; variant < V_COUNT; variant++) {
                cancel_run(variant, mask, words[wi], r_got);
                snprintf(text, sizeof(text), "GP1(%02Xh) in an upload, mask setting %u, %s", words[wi] >> 24, mask, name[variant]);
                if (variant == V_FAIL_AFTER || variant == V_FAIL_BEFORE) {
                    (void)gpu_select_vram();
                    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
                }
                equal_vram(want, text);
                if (memcmp(r_got, r_want, sizeof(r_got)) != 0) {
                    printf("gpuselect: FAIL %s: the port reads 0x%08X 0x%08X 0x%08X, the original's are 0x%08X 0x%08X 0x%08X\n", text,
                           r_got[0], r_got[1], r_got[2], r_want[0], r_want[1], r_want[2]);
                    exit(1);
                }
                to_mode(GPU_SELECT_SOFT, 0);
                equal_vram(want, text);
                vkback_inject_failure(NULL);
            }
        }
    }
}

/* ---- overlap: a copy over its own source ------------------------------------------------------------------------------------- */

/* An upload of 12 x 10 pixels over the right edge (every other one with the mask bit), the mask setting `mask`, and a copy of it to
 * `to`, which lies over it. */
static void overlap_run(int vulkan, u32 mask, u32 to) {
    u32 data[3 + 60], i;

    gpu_select_reset();
    if (vulkan) {
        to_mode(GPU_SELECT_VULKAN, 0);
        gpu_select_reset();
    }
    frame(0);
    set_env();
    data[0] = 0xA0000000u;
    data[1] = XY(1018, 20);
    data[2] = XY(12, 10);
    for (i = 0; i < 60; i++) {
        data[3 + i] = (0x1234u + i * 77u) | ((0x8421u + i * 131u) << 16);
    }
    (void)gpu_select_gp0(data, 3 + 60);
    GP0(0xE6000000u | mask, 0x80000000u, XY(1018, 20), to, XY(12, 10));
}

static void case_overlap(void) {
    static const u32 to[4] = {XY(1021, 23), XY(1015, 18), XY(1018, 20), XY(1019, 20)};     /* after, before, on, one pixel on */
    static u16 want[PIXELS];
    char text[160];
    u32 t, mask;

    for (t = 0; t < 4; t++) {
        for (mask = 0; mask < 4; mask++) {
            overlap_run(0, mask, to[t]);
            memcpy(want, gpu_soft_vram(), sizeof(want));
            if (t == 0 && mask == 0) {
                /* the scene shows the smear: the copy's pixel (3, 3) is read at (1021, 23), where its pixel (0, 0) was written before */
                CHECK(want[26u * 1024u + 0u] == 0x1234u);
            }
            if (t == 3 && mask == 0) {      /* one pixel on: the row's first pixel runs through the row */
                CHECK(want[20u * 1024u + 1023u] == 0x1234u && want[20u * 1024u + 5u] == 0x1234u);
            }
            overlap_run(1, mask, to[t]);
            snprintf(text, sizeof(text), "a copy over its own source to (%u, %u), mask setting %u, on the Vulkan GPU", to[t] & 0xFFFFu,
                     to[t] >> 16, mask);
            equal_vram(want, text);
            to_mode(GPU_SELECT_SOFT, 0);
            equal_vram(want, text);
        }
    }
}

/* ---- scope: every drawing kind is judged (m7-sinkmerge20afix1, finding 3) ----------------------------------------------------- */

static const u32 scope_none[] = {0xE1000000u | 0x0400u};
static const u32 scope_window[] = {0xE1000000u | 0x0400u | 0x010Au, 0xE2000000u | 0x00421u};
static const u32 scope_dither[] = {0xE1000000u | 0x0600u | 0x010Au};
static const u32 scope_quad[] = {CMD(0x2C, 0x808080), XY(300, 20), UV(0, 0, 0), XY(364, 20), UV(64, 0, 0x010A),
                                 XY(300, 84), UV(0, 64, 0), XY(364, 84), UV(64, 64, 0)};
static const u32 scope_textri[] = {CMD(0x24, 0x808080), XY(400, 20), UV(0, 0, 0), XY(464, 20), UV(64, 0, 0x010A), XY(400, 84),
                                   UV(0, 64, 0)};

/* shadow mode started afresh (so the rows are the run's own), a compared frame, a 64 x 64 texture at (640, 0) without a
 * transparent texel and without a mask bit, a black screen, then the environment words `pre` */
static void scope_begin(const u32 *pre, u32 n_pre) {
    static u32 tex[3 + 2048];
    u32 i;

    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    frame(0);
    set_env();
    tex[0] = 0xA0000000u;
    tex[1] = XY(640, 0);
    tex[2] = XY(64, 64);
    for (i = 0; i < 2048; i++) {
        tex[3 + i] = (((i * 2u * 37u + 5u) & 0x7FFEu) | 1u) | ((((i * 2u + 1u) * 53u + 9u) & 0x7FFEu) | 1u) << 16;
    }
    (void)gpu_select_gp0(tex, 3 + 2048);
    GP0(CMD(0x02, 0x000000), XY(0, 0), XY(512, 256));
    (void)gpu_select_gp0(pre, n_pre);
}

/* how the one wrong pixel of the Vulkan VRAM is made */
enum {
    WRONG_BESIDE,       /* beside the primitive, inside its box: an arbitrary colour */
    WRONG_BESIDE_NEAR,  /* beside the primitive, inside its box: one 5-bit step of red away from the software GPU's pixel */
    WRONG_MASKED,       /* on the primitive: an arbitrary colour with the mask bit, the second draw under "check the mask" */
    WRONG_MASK_BIT,     /* on the primitive: the software GPU's own colour with the mask bit set, the second draw under "check" */
    WRONG_COLOUR        /* on the primitive: both copies get the mask bit there, the Vulkan one an arbitrary colour; under "check" */
};

/* One drawing kind: its call `cmd` drawn clean, then again after the pixel (px, py) of the Vulkan VRAM was made wrong (`how`).
 * `exact`: the kind is drawn to the bit by both renderers, so the second draw differs in exactly the wrong pixel (an interpolated
 * polygon may differ in pixels of its own again). Prints both reports. Returns the second report's answer. */
static u32 scope_kind(const char *kind, const u32 *pre, u32 n_pre, const u32 *cmd, u32 n_cmd, u32 px, u32 py, int how, int exact) {
    GpuSelectStats st;
    u32 before, outside;
    u16 wrong = 0x7C1Fu, soft;

    scope_begin(pre, n_pre);
    (void)gpu_select_gp0(cmd, n_cmd);
    gpu_select_stats(&st);
    printf("gpuselect: scope %s: clean\n", kind);
    CHECK(gpu_select_report(stdout) == 0);
    before = st.pixels_differing;
    soft = gpu_soft_vram()[py * 1024u + px];
    if (how == WRONG_BESIDE_NEAR) {
        wrong = soft ^ 1u;
    } else if (how == WRONG_MASKED) {
        wrong = 0xFC1Fu;
    } else if (how == WRONG_MASK_BIT) {
        CHECK((soft & 0x8000u) == 0);
        wrong = soft | 0x8000u;
    } else if (how == WRONG_COLOUR) {
        const u16 keep = 0x8210u;

        CHECK(gpu_select_write_rect(px, py, 1, 1, &keep) == 1);     /* both copies */
        wrong = 0xFC1Fu;
    }
    CHECK(vkback_write(px, py, 1, 1, &wrong) == 1);
    if (how >= WRONG_MASKED) {
        GP0(0xE6000002u);
    }
    (void)gpu_select_gp0(cmd, n_cmd);
    GP0(0xE6000000u);
    gpu_select_stats(&st);
    printf("gpuselect: scope %s: 1 wrong pixel(s): %u differing\n", kind, st.pixels_differing - before);
    CHECK(exact ? st.pixels_differing - before == 1 : st.pixels_differing - before >= 1);
    outside = gpu_select_report(stdout);
    to_mode(GPU_SELECT_SOFT, 0);
    return outside;
}

/* a write watch that answers the first pixel written in the watched corner with one pixel of its own, once when armed */
static int scope_patch_armed;

static void scope_patch_once(GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    static const u16 own = 0x1234u;

    (void)x;
    (void)y;
    (void)w;
    (void)h;
    if (event == GPU_WRITE && scope_patch_armed) {
        scope_patch_armed = 0;
        CHECK(gpu_select_write_rect(100, 400, 1, 1, &own) == 1);
    }
}

static void case_scope(void) {
    static const u32 line[] = {CMD(0x40, 0xFFFFFF), XY(20, 20), XY(60, 45)};
    static const u32 rect[] = {CMD(0x64, 0x808080), XY(100, 20), UV(0, 0, 0), XY(16, 16)};
    static const u32 gouraud[] = {CMD(0x30, 0xFF0000), XY(200, 20), 0x00FF00u, XY(260, 20), 0x0000FFu, XY(200, 80)};
    static const u32 corner[] = {CMD(0x30, 0xFF0000), XY(970, 300), 0x00FF00u, XY(1010, 300), 0x0000FFu, XY(970, 340)};
    static u32 two[16];
    const u16 magenta = 0x7C1Fu;
    GpuSelectStats st;
    u32 outside;
    u16 px;

    /* one wrong pixel fails an exact kind (a line, a rectangle under a texture window) */
    CHECK(scope_kind("line", scope_none, 1, line, 3, 58, 22, WRONG_BESIDE, 1) == 1);
    CHECK(scope_kind("window-rectangle", scope_window, 2, rect, 4, 105, 25, WRONG_MASKED, 1) == 1);
    /* and an interpolated one, as the reference test judges it (vkcmp.c): a pixel beside the polygon is far though its colour is
     * one step away; on a textured polygon a wrong mask bit is far, and so is a colour no texel near has */
    CHECK(scope_kind("dither-gouraud", scope_dither, 1, gouraud, 6, 258, 78, WRONG_BESIDE_NEAR, 0) == 1);
    CHECK(scope_kind("window-quad-mask", scope_window, 2, scope_quad, 9, 320, 40, WRONG_MASK_BIT, 0) == 1);
    CHECK(scope_kind("window-quad-colour", scope_window, 2, scope_quad, 9, 320, 40, WRONG_COLOUR, 0) == 1);
    CHECK(scope_kind("dither-textured-mask", scope_dither, 1, scope_textri, 7, 410, 30, WRONG_MASK_BIT, 0) == 1);
    CHECK(scope_kind("dither-textured-colour", scope_dither, 1, scope_textri, 7, 410, 30, WRONG_COLOUR, 0) == 1);
    /* a call the comparison cannot draw again one command at a time (two textured polygons in it): its wrong pixel is counted as
     * not judged, and the report gives no verdict */
    memcpy(two, scope_quad, sizeof(scope_quad));
    memcpy(two + 9, scope_textri, sizeof(scope_textri));
    scope_begin(scope_window, 2);
    (void)gpu_select_gp0(two, 16);
    px = gpu_soft_vram()[40u * 1024u + 320u] | 0x8000u;
    CHECK(vkback_write(320, 40, 1, 1, &px) == 1);
    GP0(0xE6000002u);
    (void)gpu_select_gp0(two, 16);
    GP0(0xE6000000u);
    printf("gpuselect: scope two-commands\n");
    outside = gpu_select_report(stdout);
    gpu_select_stats(&st);
    CHECK(st.pixels_unjudged >= 1);
    CHECK(st.rows_unjudged == 1 && outside >= 1);
    to_mode(GPU_SELECT_SOFT, 0);
    /* the same wrong pixel in a call of ONE polygon while a recorder holds the software GPU's paint history (drawing the polygon
     * again would enter it): not drawn again, so not judged; no verdict */
    scope_begin(scope_window, 2);
    CHECK(gpu_select_hold_soft_pixels(1) == 0);
    (void)gpu_select_gp0(scope_quad, 9);
    px = gpu_soft_vram()[40u * 1024u + 320u] | 0x8000u;
    CHECK(vkback_write(320, 40, 1, 1, &px) == 1);
    GP0(0xE6000002u);
    (void)gpu_select_gp0(scope_quad, 9);
    GP0(0xE6000000u);
    printf("gpuselect: scope held\n");
    outside = gpu_select_report(stdout);
    gpu_select_stats(&st);
    CHECK(st.rows_unjudged == 1 && st.pixels_unjudged >= 1 && outside >= 1);
    CHECK(gpu_select_hold_soft_pixels(0) == 0);
    to_mode(GPU_SELECT_SOFT, 0);
    /* and in a call of one polygon a listener wrote pixels in (a dithered Gouraud triangle that draws into the watched corner; the
     * write watch answers its first pixel with a pixel of its own elsewhere): the software VRAM the polygon met is not the one
     * the comparison holds, so not judged; the listener's write is on both copies in time (none late); no verdict */
    scope_begin(scope_dither, 1);
    gpu_select_watch(scope_patch_once);
    (void)gpu_select_gp0(corner, 6);
    px = gpu_soft_vram()[310u * 1024u + 980u];
    CHECK((px & 0x8000u) == 0);
    px |= 0x8000u;
    CHECK(vkback_write(980, 310, 1, 1, &px) == 1);
    GP0(0xE6000002u);
    scope_patch_armed = 1;
    (void)gpu_select_gp0(corner, 6);
    CHECK(scope_patch_armed == 0);
    GP0(0xE6000000u);
    gpu_select_watch(NULL);
    printf("gpuselect: scope patched\n");
    outside = gpu_select_report(stdout);
    gpu_select_stats(&st);
    CHECK(st.pixels_unjudged >= 1 && st.rows_unjudged == 1 && st.patches_late == 0 && outside >= 1);
    to_mode(GPU_SELECT_SOFT, 0);
    /* a pixel that differs outside every compared call's box, every frame compared: nobody judged it; no verdict */
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(64, 64));
    CHECK(vkback_write(900, 500, 1, 1, &magenta) == 1);
    GP0(CMD(0x02, 0x302010), XY(0, 0), XY(64, 64));
    frame(1);
    gpu_select_stats(&st);
    CHECK(st.pixels_stray == 1);
    CHECK(st.pixels_carried == 0 && st.pixels_differing == 0);
    printf("gpuselect: scope stray\n");
    CHECK(gpu_select_report(stdout) == 1);
    to_mode(GPU_SELECT_SOFT, 0);
    /* a kind that came only in a frame that was not compared has no verdict, and the report says so */
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 2);
    frame(0);                                   /* the switch's first frame: of every 2, not compared */
    set_env();
    (void)gpu_select_gp0(line, 3);
    frame(1);
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(64, 64));
    gpu_select_stats(&st);
    CHECK(st.frames_compared == 1 && st.gap_lines == 1);
    printf("gpuselect: scope not-compared\n");
    CHECK(gpu_select_report(stdout) == 0);
    to_mode(GPU_SELECT_SOFT, 0);
}

/* ---- listener: the packet listener and the hold (finding 1) ------------------------------------------------------------------- */

static u32 heard_before, heard_after, heard_bad;
static int heard_tag;

static void hear_before(const u32 *words, u32 count, void *user) {
    heard_before++;
    heard_bad += heard_before != heard_after + 1u || user != &heard_tag || count < 3 || words[0] >> 24 < 0x20u;
}

static void hear_after(const u32 *words, u32 count, void *user) {
    heard_after++;
    heard_bad += heard_before != heard_after || user != &heard_tag || count < 3 || words[0] >> 24 < 0x20u;
}

/* a packet as gpu_walk_ot delivers it: to the sink that is installed */
static void packet(const u32 *words, u32 count) {
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);

    CHECK(sink != NULL && gpu_set_prim_sink(sink, NULL) == NULL);
    sink(words, count, NULL);
}

#define PACKETS 5u

/* a frame whose primitives come through the ordering table (classes both renderers draw to the bit) */
static void ot_frame(u32 n) {
    static const u32 a[] = {CMD(0x20, 0x0000FF), XY(10, 10), XY(120, 30), XY(40, 110)};
    static const u32 b[] = {CMD(0x28, 0x00FF00), XY(150, 20), XY(250, 25), XY(140, 100), XY(260, 120)};
    static const u32 c[] = {CMD(0x60, 0x8080FF), XY(200, 150), XY(64, 40)};
    static const u32 d[] = {CMD(0x62, 0x404040), XY(210, 160), XY(80, 50)};
    static const u32 e[] = {CMD(0x22, 0xFF8040), XY(30, 30), XY(200, 60), XY(90, 150)};

    frame(n);
    set_env();
    GP0(CMD(0x02, 0x102030 + n), XY(0, 0), XY(320, 240));
    packet(a, 4);
    packet(b, 5);
    packet(c, 3);
    packet(d, 3);
    packet(e, 4);
}

static void heard(u32 frames) {
    CHECK(heard_before == frames * PACKETS && heard_after == frames * PACKETS && heard_bad == 0);
}

static void case_listener_soft(void) {
    static u16 ref[PIXELS];
    char why[256] = "";

    gpu_select_reset();
    gpu_select_install();
    ot_frame(0);
    memcpy(ref, gpu_soft_vram(), sizeof(ref));
    gpu_select_reset();
    gpu_select_set_packet_listener(hear_before, hear_after, &heard_tag);
    ot_frame(0);
    heard(1);
    equal_vram(ref, "the original renderer under a packet listener");
    gpu_select_set_packet_listener(NULL, NULL, NULL);
    CHECK(gpu_set_prim_sink(NULL, NULL) == gpu_soft_sink);      /* without a listener the default sink is the software GPU's own */
    gpu_select_install();
    /* the hold: taken on the original renderer, it keeps the Vulkan mode away, in any build */
    CHECK(gpu_select_hold_soft_pixels(1) == 0);
    CHECK(gpu_select_set_mode(GPU_SELECT_VULKAN, 0, why, sizeof(why)) == -1 && strstr(why, "recorder") != NULL);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    CHECK(gpu_select_hold_soft_pixels(0) == 0);
}

static void case_listener(void) {
    static u16 ref[2][PIXELS];
    GpuSelectStats st;
    char why[256] = "";
    u32 plain_calls;

    case_listener_soft();
    heard_before = heard_after = 0;
    gpu_select_reset();
    ot_frame(0);
    memcpy(ref[0], gpu_soft_vram(), sizeof(ref[0]));
    ot_frame(1);
    memcpy(ref[1], gpu_soft_vram(), sizeof(ref[1]));
    /* shadow mode without a listener: how many calls it compares */
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    ot_frame(0);
    gpu_select_stats(&st);
    plain_calls = st.calls_compared;
    CHECK(plain_calls >= PACKETS && st.pixels_differing == 0);
    to_mode(GPU_SELECT_SOFT, 0);
    /* the same with the listener: every packet heard, the same comparisons, nothing differs */
    gpu_select_reset();
    gpu_select_set_packet_listener(hear_before, hear_after, &heard_tag);
    to_mode(GPU_SELECT_SHADOW, 1);
    ot_frame(0);
    heard(1);
    gpu_select_stats(&st);
    CHECK(st.calls_compared == plain_calls && st.pixels_differing == 0 && st.pixels_carried == 0);
    equal_vram(ref[0], "shadow mode under a packet listener");
    CHECK(gpu_select_report(stdout) == 0);
    /* the hold lets shadow mode be and refuses the Vulkan mode; given back, the mode changes with the listener in place */
    CHECK(gpu_select_hold_soft_pixels(1) == 0);
    CHECK(gpu_select_set_mode(GPU_SELECT_VULKAN, 0, why, sizeof(why)) == -1 && strstr(why, "recorder") != NULL);
    CHECK(gpu_select_mode() == GPU_SELECT_SHADOW);
    CHECK(gpu_select_hold_soft_pixels(0) == 0);
    to_mode(GPU_SELECT_VULKAN, 0);
    CHECK(gpu_select_hold_soft_pixels(1) == -1);
    ot_frame(1);
    heard(2);
    CHECK(gpu_select_vram() != gpu_soft_vram());
    equal_vram(ref[1], "the Vulkan GPU under a packet listener, after a change of mode");
    /* a failure: the software GPU goes on, the listener still hears */
    vkback_inject_failure("the device was lost (test)");
    ot_frame(0);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    heard(3);
    equal_vram(ref[0], "the software GPU under a packet listener, after the failure");
    vkback_inject_failure(NULL);
    /* and from the original renderer to Vulkan while it listens */
    to_mode(GPU_SELECT_VULKAN, 0);
    ot_frame(1);
    heard(4);
    equal_vram(ref[1], "the Vulkan GPU under a packet listener, from the original renderer");
    gpu_select_set_packet_listener(NULL, NULL, NULL);
    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(gpu_set_prim_sink(NULL, NULL) == gpu_soft_sink);
}

/* ---- glyphs: button pictures through the switch (finding 2) ------------------------------------------------------------------- */

#define FONT_X 960u
#define FONT_Y 256u
#define FONT_W 64u
#define FONT_H 256u
#define FONT_N (FONT_W * FONT_H)
#define GLYPH_REFS 8

static u16 font[FONT_N];
static u16 glyph_ref[GLYPH_REFS][PIXELS];

/* the SDL adapter's part (src/pc/features/input/glyph_input.c is not in this program): two fixed layouts, else the font's own */
void pc_glyph_bindings(GlyphLayout layout, Glyph out[8]) {
    static const char *const names[2][8] = {{"B", "Y", "A", "X", "LB", "LT", "RB", "RT"}, {"A", "X", "B", "Y", "L", "ZL", "R", "ZR"}};
    int i;

    memset(out, 0, 8 * sizeof(out[0]));
    for (i = 0; i < 8; i++) {
        if (layout == GLYPH_YBAX || layout == GLYPH_XABY) {
            out[i].style = i < 4 ? GLYPH_FACE : GLYPH_CAP;
            snprintf(out[i].label, sizeof(out[i].label), "%s", names[layout == GLYPH_XABY][i]);
        } else {
            out[i].style = GLYPH_ORIGINAL;
            out[i].original = i;
        }
    }
}

typedef struct {
    u32 h, v;
} Forged;

static int forged_cmp(const void *a, const void *b) {
    u32 x = ((const Forged *)a)->h, y = ((const Forged *)b)->h;

    return x < y ? -1 : x > y;
}

/* A page glyphs.c recognises as the game's font without holding a word of it: arbitrary pixels whose last two words are chosen so
 * that the page's FNV-1a is the one glyphs.c looks for (the hash is inverted over the last two bytes and met from the front). */
static void forge_font(void) {
    static Forged fwd[65536];
    const u32 prime = 16777619u, target = 0x7056C9F1u;
    u32 inv = prime, i, v, salt, lcg = 12345u;

    for (i = 0; i < 5; i++) {
        inv *= 2u - prime * inv;
    }
    CHECK(inv * prime == 1u);
    for (i = 0; i < FONT_N; i++) {
        lcg = lcg * 1664525u + 1013904223u;
        font[i] = (u16)(lcg >> 12);
    }
    for (salt = 0; salt < 65536u; salt++) {
        u32 h = 2166136261u;

        font[FONT_N - 3] = (u16)salt;
        for (i = 0; i < FONT_N - 2; i++) {
            h = (h ^ (font[i] & 255u)) * prime;
            h = (h ^ (u32)(font[i] >> 8)) * prime;
        }
        for (v = 0; v < 65536u; v++) {
            fwd[v].h = (((h ^ (v & 255u)) * prime) ^ (v >> 8)) * prime;
            fwd[v].v = v;
        }
        qsort(fwd, 65536, sizeof(fwd[0]), forged_cmp);
        for (v = 0; v < 65536u; v++) {
            Forged key = {(((target * inv) ^ (v >> 8)) * inv) ^ (v & 255u), 0};
            const Forged *hit = bsearch(&key, fwd, 65536, sizeof(fwd[0]), forged_cmp);

            if (hit != NULL) {
                u32 check = 2166136261u;

                font[FONT_N - 2] = (u16)hit->v;
                font[FONT_N - 1] = (u16)v;
                for (i = 0; i < FONT_N; i++) {
                    check = (check ^ (font[i] & 255u)) * prime;
                    check = (check ^ (u32)(font[i] >> 8)) * prime;
                }
                CHECK(check == target);
                return;
            }
        }
    }
    printf("gpuselect: FAIL: no page with the font's hash was found\n");
    exit(1);
}

/* the w x h rectangle of the font at page position (x, y), uploaded as LoadImage sends it: the command, then the data in calls */
static void font_upload(u32 x, u32 y, u32 w, u32 h) {
    static u32 data[FONT_N / 2];
    u32 i, n = w * h / 2u, at;

    for (i = 0; i < w * h; i += 2) {
        data[i / 2u] = (u32)font[(y + i / w) * FONT_W + x + i % w] | ((u32)font[(y + (i + 1u) / w) * FONT_W + x + (i + 1u) % w] << 16);
    }
    GP0(0xA0000000u, XY(FONT_X + x, FONT_Y + y), XY(w, h));
    for (at = 0; at < n; at += 300) {
        (void)gpu_select_gp0(data + at, n - at < 300 ? n - at : 300);
    }
}

/* every copy of the picture a mode holds against the original renderer's run: what the switch shows and, in shadow mode, the
 * Vulkan VRAM itself (in the Vulkan mode what the switch shows is the Vulkan VRAM read back) */
static void glyph_same(int ref, const char *what) {
    static u16 vk[PIXELS];
    u32 i;

    equal_vram(glyph_ref[ref], what);
    if (gpu_select_mode() == GPU_SELECT_VULKAN) {
        CHECK(gpu_select_vram() != gpu_soft_vram());
    } else if (gpu_select_mode() == GPU_SELECT_SHADOW) {
        CHECK(vkback_read(0, 0, 1024, 512, vk) == 1);
        for (i = 0; i < PIXELS; i++) {
            if (vk[i] != glyph_ref[ref][i]) {
                printf("gpuselect: FAIL %s: the Vulkan copy's pixel (%u, %u) is 0x%04X, the software GPU's is 0x%04X\n", what, i % 1024u,
                       i / 1024u, (unsigned)vk[i], (unsigned)glyph_ref[ref][i]);
                exit(1);
            }
        }
    }
}

/* the cell `cell` of the reference `ref` shows the layout's picture (`layout` GLYPH_OFF: the font's own pixels) */
static void glyph_cell(int ref, int cell, GlyphLayout layout) {
    Glyph all[8];
    u16 art[12][3];
    u32 x, y;

    pc_glyph_bindings(layout, all);
    pc_glyph_art(&all[cell], art);
    for (y = 0; y < 12; y++) {
        for (x = 0; x < 3; x++) {
            u16 got = glyph_ref[ref][(FONT_Y + 48u + y) * 1024u + FONT_X + (u32)cell * 3u + x];

            CHECK(got == (layout == GLYPH_OFF ? font[(48u + y) * FONT_W + (u32)cell * 3u + x] : art[y][x]));
        }
    }
}

/* a prompt's own copy of the font's shapes is the font's own pixels */
static void glyph_shapes(void) {
    u16 words[12][3];
    int cell;
    u32 i;

    for (cell = 0; cell < 8; cell++) {
        pc_glyph_pixels(&(Glyph){.style = GLYPH_ORIGINAL, .original = cell}, words);
        for (i = 0; i < 36; i++) {
            CHECK(words[i / 3][i % 3] == font[(48u + i / 3) * FONT_W + (u32)cell * 3u + i % 3]);
        }
    }
}

/* One step of the story: with `record` the original renderer's picture after it is kept as the reference (and checked for what it
 * must show), else the picture of the mode that runs is compared with it; `look` 0: nothing is read (a journal is left to grow). */
static void glyph_step(int step, int record, int look) {
    static const char *const names[GLYPH_REFS] = {"the font with the first layout's pictures", "after a change of layout",
                                                  "the first layout again", "after a triangle beside the font page",
                                                  "after a triangle into the font page", "after a fill over the cells",
                                                  "the font again, in tiles", "button pictures off"};
    u32 i;

    switch (step) {
    case 0:
        CHECK(pc_glyph_option("YBAX") == 0);        /* no font yet: nothing to patch */
        font_upload(0, 0, FONT_W, FONT_H);
        break;
    case 1:
        CHECK(pc_glyph_option("XABY") == 0);
        break;
    case 2:
        CHECK(pc_glyph_option("YBAX") == 0);
        break;
    case 3:     /* its box reaches the page (x >= 960, y >= 256), its pixels do not (the m7-sinkmerge20afix1 r1 review's triangle) */
        GP0(CMD(0x20, 0x00FFFF), XY(940, 240), XY(965, 240), XY(940, 265));
        break;
    case 4:     /* and one that draws into the page's first rows (above the cells): the pictures go */
        GP0(CMD(0x20, 0xFF00FF), XY(940, 240), XY(1000, 240), XY(940, 300));
        break;
    case 5:
        GP0(CMD(0x02, 0x00FF00), XY(FONT_X, FONT_Y + 44u), XY(16, 10));     /* over the upper rows of the first cells */
        break;
    case 6:
        for (i = 0; i < 16; i++) {
            font_upload(i % 2u * 32u, i / 2u * 32u, 32, 32);
        }
        break;
    default:
        CHECK(pc_glyph_option("off") == 0);
        break;
    }
    if (record) {
        int cell;

        CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
        memcpy(glyph_ref[step], gpu_soft_vram(), sizeof(glyph_ref[step]));
        if (step == 5) {        /* the pictures are gone: the fill, and under and beside it the font's own pixels */
            CHECK(glyph_ref[5][(FONT_Y + 50u) * 1024u + FONT_X] == 0x03E0u);
            CHECK(glyph_ref[5][(FONT_Y + 56u) * 1024u + FONT_X] == font[56u * FONT_W]);
            CHECK(glyph_ref[5][(FONT_Y + 50u) * 1024u + FONT_X + 20u] == font[50u * FONT_W + 20u]);
        } else {                /* step 3: the pictures stay; step 4: the triangle wrote into the page, the cells are the font's again */
            for (cell = 0; cell < 8; cell++) {
                glyph_cell(step, cell, step == 1 ? GLYPH_XABY : step == 4 || step == 7 ? GLYPH_OFF : GLYPH_YBAX);
            }
        }
        if (step == 3) {        /* the triangle is there, and no pixel of it in the page */
            CHECK(glyph_ref[3][245u * 1024u + 945u] == 0x03FFu);
            CHECK(memcmp(glyph_ref[3] + 256u * 1024u + 960u, glyph_ref[2] + 256u * 1024u + 960u, 64u * sizeof(u16)) == 0);
        } else if (step == 4) {
            CHECK(glyph_ref[4][258u * 1024u + 962u] == 0x7C1Fu);
        }
        for (i = 0; i < FONT_N; i++) {      /* outside the eight cells (or the fill, and the second triangle) the page is the font */
            u32 x = i % FONT_W, y = i / FONT_W;

            if ((step == 4 || step == 5) && x + y <= 24) {
                continue;
            }
            if (step == 5 ? !(y >= 44 && y < 54 && x < 16) : !(y >= 48 && y < 60 && x < 24)) {
                CHECK(glyph_ref[step][(FONT_Y + y) * 1024u + FONT_X + x] == font[i]);
            }
        }
    } else if (look) {
        glyph_same(step, names[step]);
    }
    if ((record || look) && step != 5) {        /* whatever stands on the page (step 5 filled the shapes over) */
        glyph_shapes();
    }
}

static void glyph_begin(GpuSelectMode mode) {
    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(pc_glyph_option("off") == 0);
    gpu_select_reset();
    if (mode != GPU_SELECT_SOFT) {
        to_mode(mode, 1);
    }
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(320, 240));
}

/* The shapes with button pictures off, so that nothing of the page is kept and they are read from the VRAM, in a renderer that alone
 * has the font: the software GPU's VRAM is another copy of it in every other step (watch_exact and a change of renderer write it). */
static void glyph_shapes_alone(GpuSelectMode mode) {
    u32 y, other = 0;

    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(pc_glyph_option("off") == 0);
    GP0(CMD(0x02, 0x102030), XY(FONT_X, FONT_Y), XY(FONT_W, FONT_H));
    glyph_begin(mode);
    font_upload(0, 0, FONT_W, FONT_H);
    for (y = 48; y < 60; y++) {
        other += memcmp(gpu_soft_vram() + (FONT_Y + y) * 1024u + FONT_X, font + y * FONT_W, 24u * sizeof(u16)) != 0;
    }
    CHECK(other == (mode == GPU_SELECT_VULKAN ? 12u : 0u));     /* else the test proves nothing */
    glyph_shapes();
}

static void case_glyphs_soft(void) {
    int step;

    forge_font();
    glyph_begin(GPU_SELECT_SOFT);
    for (step = 0; step < GLYPH_REFS; step++) {
        glyph_step(step, 1, 1);
    }
    CHECK(memcmp(glyph_ref[0], glyph_ref[1], sizeof(glyph_ref[0])) != 0 && memcmp(glyph_ref[0], glyph_ref[2], sizeof(glyph_ref[0])) == 0);
    for (step = 0; step < (int)FONT_H; step++) {        /* the font again: the page as it was with the first layout's pictures */
        CHECK(memcmp(glyph_ref[6] + (FONT_Y + (u32)step) * 1024u + FONT_X, glyph_ref[2] + (FONT_Y + (u32)step) * 1024u + FONT_X,
                     FONT_W * sizeof(u16)) == 0);
    }
}

/* One GP0 call that uploads the whole font and then draws the row of the eight cells from it (a raw textured rectangle to
 * (100, 100)), in shadow mode comparing every `every`-th frame, in the first frame, which is not compared (every > 1). The
 * original renderer's side recognises the font when the upload is complete, puts the pictures into the cells, and the rectangle
 * samples them. */
static void font_then_draw(u32 every) {
    static u32 call[3 + FONT_N / 2 + 4];
    u32 i;

    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(pc_glyph_option("off") == 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, every);
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(320, 240));
    CHECK(pc_glyph_option("YBAX") == 0);
    GP0(0xE1000000u | 0x0400u | 0x011Fu);           /* the page at (960, 256), 15-bit */
    call[0] = 0xA0000000u;
    call[1] = XY(FONT_X, FONT_Y);
    call[2] = XY(FONT_W, FONT_H);
    for (i = 0; i < FONT_N; i += 2) {
        call[3 + i / 2u] = (u32)font[i] | ((u32)font[i + 1u] << 16);
    }
    call[3 + FONT_N / 2] = CMD(0x65, 0x808080);
    call[4 + FONT_N / 2] = XY(100, 100);
    call[5 + FONT_N / 2] = UV(0, 48, 0);
    call[6 + FONT_N / 2] = XY(24, 12);
    (void)gpu_select_gp0(call, 3 + FONT_N / 2 + 4);
}

/* font_then_draw(4): both copies as they are right after the call, before anything is compared or put right */
static void glyph_one_call(void) {
    static u16 vk[PIXELS];
    const u16 *soft = gpu_soft_vram();
    GpuSelectStats st;
    Glyph all[8];
    u16 art[12][3];
    u32 i, x, y, cell, shown = 0, changed = 0;

    font_then_draw(4);
    gpu_select_stats(&st);
    CHECK(st.frames_compared == 0 && st.calls_compared == 0);
    /* the original renderer's drawing shows the pictures, not the font's own cells (else the test proves nothing) */
    pc_glyph_bindings(GLYPH_YBAX, all);
    for (cell = 0; cell < 8; cell++) {
        pc_glyph_art(&all[cell], art);
        for (y = 0; y < 12; y++) {
            for (x = 0; x < 3; x++) {
                if (art[y][x] != 0) {       /* texel 0 is transparent */
                    CHECK(soft[(100u + y) * 1024u + 100u + cell * 3u + x] == art[y][x]);
                    shown++;
                    changed += art[y][x] != font[(48u + y) * FONT_W + cell * 3u + x];
                }
            }
        }
    }
    CHECK(shown >= 24 && changed >= 24);
    CHECK(vkback_read(0, 0, 1024, 512, vk) == 1);
    for (i = 0; i < PIXELS; i++) {
        if (vk[i] != soft[i]) {
            printf("gpuselect: FAIL a font upload and a draw from it in one call, shadow every 4, a frame not compared: the Vulkan "
                   "copy's pixel (%u, %u) is 0x%04X, the software GPU's is 0x%04X\n", i % 1024u, i / 1024u, (unsigned)vk[i],
                   (unsigned)soft[i]);
            exit(1);
        }
    }
    gpu_select_stats(&st);
    CHECK(st.patches_late == 0 && st.frames_compared == 0);
    to_mode(GPU_SELECT_SOFT, 0);
}

/* the same call under shadow every 2, then a compared frame: nothing was carried, no write came late, the verdict is inside */
static void case_late(void) {
    GpuSelectStats st;
    u32 answer;

    forge_font();
    font_then_draw(2);
    frame(1);
    GP0(CMD(0x02, 0x302010), XY(0, 0), XY(64, 64));
    printf("gpuselect: late\n");
    answer = gpu_select_report(stdout);
    gpu_select_stats(&st);
    CHECK(st.frames_compared == 1 && st.calls_compared == 1);
    CHECK(st.patches_late == 0);
    CHECK(st.pixels_carried == 0 && st.pixels_differing == 0);
    CHECK(answer == 0);
    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(pc_glyph_option("off") == 0);
}

static void case_glyphs(void) {
    static const GpuSelectMode modes[2] = {GPU_SELECT_SHADOW, GPU_SELECT_VULKAN};
    GpuSelectStats st;
    int m, step;

    case_glyphs_soft();
    glyph_one_call();
    for (m = 0; m < 2; m++) {
        glyph_shapes_alone(modes[m]);
    }
    for (m = 0; m < 2; m++) {
        GpuSelectMode other = modes[m] == GPU_SELECT_VULKAN ? GPU_SELECT_SOFT : GPU_SELECT_VULKAN;

        glyph_begin(modes[m]);
        glyph_step(0, 0, 1);
        glyph_step(1, 0, 1);
        /* a change of renderer keeps the pictures, a change of layout in the other renderer shows there, and comes back */
        to_mode(other, 1);
        glyph_same(1, "after a change of renderer");
        glyph_step(2, 0, 1);
        to_mode(modes[m], 1);
        frame(1);       /* shadow mode compares again, and first the whole VRAM (carried) */
        glyph_same(2, "back in the first renderer");
        for (step = 3; step < GLYPH_REFS; step++) {
            glyph_step(step, 0, 1);
        }
        if (modes[m] == GPU_SELECT_SHADOW) {    /* shadow mode's comparison saw the pictures on both sides: nothing differs */
            gpu_select_stats(&st);
            CHECK(st.calls_compared != 0 && st.pixels_differing == 0 && st.pixels_carried == 0);
            CHECK(st.pixels_stray == 0 && st.patches_late == 0);
            CHECK(gpu_select_report(stdout) == 0);
        }
    }
    /* a failure: the pictures written since the picture was last read, between two calls and in the middle of one, are in the
     * journal at their place, so the software GPU's VRAM after it is the original run's */
    glyph_begin(GPU_SELECT_VULKAN);
    glyph_step(0, 0, 1);
    glyph_step(1, 0, 0);
    glyph_step(2, 0, 0);
    glyph_step(3, 0, 0);
    glyph_step(4, 0, 0);
    glyph_step(5, 0, 0);
    glyph_step(6, 0, 0);
    vkback_inject_failure("the device was lost (test)");
    GP0(0xE1000000u | 0x0400u);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    glyph_same(6, "the software GPU after the failure");
    glyph_step(7, 0, 1);
    vkback_inject_failure(NULL);
}

/* ---- sampled: shadow mode comparing every N-th frame, N > 1 (the m7-sinkmerge20afix2 r1 review, finding 1) ------------------ */

#define LOST "the device was lost (test)"
#define MUST(c, text) do { if (!(c)) { printf("gpuselect: FAIL %s (line %d: %s)\n", text, __LINE__, #c); exit(1); } } while (0)

/* Shadow mode comparing every `every`-th frame, started afresh, and the frames up to the first compared one (the switch's frame
 * number `every`), a fill in each: on return that compared frame is under way and nothing differs. */
static void sampled_begin(u32 every) {
    GpuSelectStats st;
    u32 i;

    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, every);
    for (i = 0; i < every; i++) {
        frame(i);
        if (i == 0) {
            set_env();
        }
        GP0(CMD(0x02, 0x102030), XY(0, 0), XY(64, 64));
    }
    gpu_select_stats(&st);
    CHECK(st.frames == every && st.frames_compared == 1 && st.calls_compared == 1);
    CHECK(st.pixels_carried == 0 && st.pixels_stray == 0 && st.pixels_differing == 0);
}

/* one pixel of the Vulkan VRAM made wrong, outside every call (the review's pixel is (900, 500)) */
static void sampled_plant(u32 x, u32 y) {
    const u16 magenta = 0x7C1Fu;

    CHECK(gpu_soft_vram()[y * 1024u + x] != magenta);
    CHECK(vkback_write(x, y, 1, 1, &magenta) == 1);
}

/* `n` more frames, a fill in each */
static void sampled_frames(u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        frame(i);
        GP0(CMD(0x02, 0x302010), XY(0, 0), XY(64, 64));
    }
}

static void sampled_title(const char *what, u32 every) {
    printf("gpuselect: sampled %s every %u\n", what, every);
}

/* The review's run: the pixel appears in a compared frame, outside the compared calls, and stays through the frames that are not
 * compared. It is counted when its own frame ends, as stray, and never as carried; the run has no verdict. */
static void sampled_stray(u32 every) {
    GpuSelectStats st;

    sampled_begin(every);
    GP0(CMD(0x02, 0x203040), XY(0, 0), XY(64, 64));
    sampled_plant(900, 500);
    GP0(CMD(0x02, 0x304050), XY(0, 0), XY(64, 64));
    sampled_frames(1);                  /* the compared frame ends */
    gpu_select_stats(&st);
    MUST(st.pixels_stray == 1, "a pixel left by a compared frame is stray when that frame ends");
    sampled_frames(every - 1u);         /* the rest of the frames that are not compared, and the next compared one */
    gpu_select_stats(&st);
    CHECK(st.frames == 2u * every && st.frames_compared == 2);
    MUST(st.pixels_stray == 1 && st.pixels_carried == 0, "a pixel left by a compared frame is not carried at the next compared frame");
    sampled_title("stray", every);
    MUST(gpu_select_report(stdout) == 1, "a stray pixel under a sampled run: the report's answer");
    to_mode(GPU_SELECT_SOFT, 0);
}

/* A polygon whose vertex leaves 11 signed bits with the drawing offset is drawn, by both renderers, where the wrapped sums lie
 * (gpu_soft.c, R14): raw (400, 10), (-500, 10), (-500, 100) under the offset (700, 0) is the triangle (-948, 10), (200, 10),
 * (200, 100), left of x = 200, and the sums without the wrap would put it right of x = 200. The call's box must be the first: a
 * wrong pixel of the Vulkan copy at (5, 95), in that box and beside the triangle, is charged to the call (a flat class: its row
 * fails), not left for the frame's end as a pixel outside every compared call. The town replay at shadow:15 ended without a
 * verdict over 346 such pixels. Where the triangle lies is read from the software VRAM here, not from the switch. With the fix, the left edge is x = 600:
 * the drawing area starts at 601, so cutting the right vertex to -948 hides the whole polygon. */
static void sampled_wrapped(int wrap) {
    int left = wrap ? -500 : -100;
    static u16 was[1024 * 512];
    const u16 *soft = gpu_soft_vram();
    GpuSelectStats st, st0;
    u32 i, drawn = 0, right = 0;

    sampled_begin(4);
    gpu_soft_set_offset_wrap(wrap);
    if (!wrap) GP0(0xE3000000u | 601u);
    GP0(0xE5000000u | 700u);
    memcpy(was, soft, sizeof(was));
    sampled_plant(wrap ? 5 : 950, 95);
    gpu_select_stats(&st0);
    GP0(CMD(0x20, 0x00FF00), XY(400, 10), XY(left, 10), XY(left, 100));
    for (i = 0; i < 1024u * 512u; i++) {
        if (was[i] != soft[i]) {
            drawn++;
            right += i % 1024u >= 200u;
        }
    }
    if (!wrap) {
        CHECK(drawn > 1000 && right == drawn && was[95u * 1024u + 950u] == soft[95u * 1024u + 950u] &&
              was[95u * 1024u + 610u] != soft[95u * 1024u + 610u]);
    } else CHECK(drawn > 1000 && right == 0 && was[95u * 1024u + 5u] == soft[95u * 1024u + 5u] && was[95u * 1024u + 190u] != soft[95u * 1024u + 190u]);
    gpu_select_stats(&st);
    MUST(st.calls_compared == st0.calls_compared + 1 && st.pixels_differing == st0.pixels_differing + 1,
         wrap ? "a wrong pixel in the box of a polygon the offset wraps is charged to its call" : "a wrong pixel in the unwrapped box");
    GP0(0xE5000000u);
    sampled_frames(1);
    gpu_select_stats(&st);
    MUST(st.pixels_stray == 0, "a polygon the offset wraps leaves nothing outside its call's box");
    printf("gpuselect: %s drew %u pixels\n", wrap ? "wrapped" : "unwrapped", drawn);
    sampled_title(wrap ? "wrapped" : "unwrapped", 4);
    CHECK(gpu_select_report(stdout) == 1);
    to_mode(GPU_SELECT_SOFT, 0);
}

static void case_sampled(void) {
    GpuSelectStats st;

    sampled_stray(4);
    sampled_stray(15);
    sampled_wrapped(1);
    sampled_wrapped(0);
    gpu_soft_set_offset_wrap(1);
    /* the pixel appears in the last compared frame and no frame boundary follows: the report itself asks */
    sampled_begin(4);
    sampled_plant(900, 500);
    sampled_title("last", 4);
    MUST(gpu_select_report(stdout) == 1, "a stray pixel in the last compared frame: the report's answer");
    gpu_select_stats(&st);
    MUST(st.pixels_stray == 1 && st.pixels_carried == 0, "a stray pixel in the last compared frame is counted by the report");
    sampled_title("last, asked again", 4);      /* counted once: the report put it right */
    CHECK(gpu_select_report(stdout) == 1);
    gpu_select_stats(&st);
    CHECK(st.pixels_stray == 1);
    to_mode(GPU_SELECT_SOFT, 0);
    /* the twin: the pixel appears in a frame that is NOT compared: carried, as before, and the verdict stands */
    sampled_begin(4);
    sampled_frames(1);
    sampled_plant(900, 500);
    sampled_frames(3);
    gpu_select_stats(&st);
    CHECK(st.frames == 8 && st.frames_compared == 2);
    MUST(st.pixels_carried == 1 && st.pixels_stray == 0, "a pixel left by a frame that is not compared is carried");
    sampled_title("carried", 4);
    MUST(gpu_select_report(stdout) == 0, "a carried pixel: the report's answer");
    to_mode(GPU_SELECT_SOFT, 0);
    /* one of each in one run: told apart */
    sampled_begin(4);
    sampled_plant(900, 500);
    sampled_frames(1);
    sampled_plant(901, 500);
    sampled_frames(3);
    gpu_select_stats(&st);
    MUST(st.pixels_stray == 1 && st.pixels_carried == 1, "a stray pixel and a carried pixel in one run are told apart");
    sampled_title("both", 4);
    CHECK(gpu_select_report(stdout) == 1);
    to_mode(GPU_SELECT_SOFT, 0);
    /* shadow mode is left in a compared frame (to the original renderer, to Vulkan): the frame ends there */
    sampled_begin(4);
    sampled_plant(900, 500);
    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_stats(&st);
    MUST(st.pixels_stray == 1, "a stray pixel is counted when shadow mode is left in a compared frame");
    sampled_title("left", 4);
    CHECK(gpu_select_report(stdout) == 1);
    sampled_begin(4);
    sampled_plant(900, 500);
    to_mode(GPU_SELECT_VULKAN, 0);
    gpu_select_stats(&st);
    MUST(st.pixels_stray == 1, "a stray pixel is counted when shadow mode is left for Vulkan in a compared frame");
    to_mode(GPU_SELECT_SOFT, 0);
    /* the Vulkan picture cannot be read where a compared frame ends: not known, so no verdict. First at the report ... */
    sampled_begin(4);
    vkback_inject_failure(LOST);
    sampled_title("unread", 4);
    MUST(gpu_select_report(stdout) == 1, "a compared frame whose end cannot be read: the report's answer");
    gpu_select_stats(&st);
    MUST(st.ends_unread == 1, "a compared frame whose end cannot be read is counted by the report");
    vkback_inject_failure(NULL);
    to_mode(GPU_SELECT_SOFT, 0);
    /* ... then at the frame boundary, where the failure ends shadow mode */
    sampled_begin(4);
    vkback_inject_failure(LOST);
    sampled_frames(1);
    vkback_inject_failure(NULL);
    gpu_select_stats(&st);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && st.fallbacks == 1);
    MUST(st.ends_unread == 1, "a failure that ends shadow mode in a compared frame is counted");
    sampled_title("cut short", 4);
    MUST(gpu_select_report(stdout) == 1, "a failure in a compared frame: the report's answer");
    /* ... and where shadow mode is left in a compared frame (no failure is met on that way: the Vulkan GPU is only stopped) */
    sampled_begin(4);
    vkback_inject_failure(LOST);
    to_mode(GPU_SELECT_SOFT, 0);
    vkback_inject_failure(NULL);
    gpu_select_stats(&st);
    CHECK(st.fallbacks == 0);
    MUST(st.ends_unread == 1, "a compared frame left while its end cannot be read is counted");
    sampled_title("left unread", 4);
    MUST(gpu_select_report(stdout) == 1, "a compared frame left while its end cannot be read: the report's answer");
    /* the nearest case that is not counted: the failure comes in a frame that is not compared; the compared frame before it was
     * whole, and its verdict stands (the fallback is on the report's first line) */
    sampled_begin(4);
    sampled_frames(1);
    vkback_inject_failure(LOST);
    sampled_frames(1);
    vkback_inject_failure(NULL);
    gpu_select_stats(&st);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && st.fallbacks == 1);
    MUST(st.ends_unread == 0, "a failure in a frame that is not compared ends no compared frame");
    sampled_title("failed outside", 4);
    CHECK(gpu_select_report(stdout) == 0);
}

/* ---- rects: the two rectangle calls refuse what does not lie in the VRAM (any build) ------------------------------------------ */

static void case_rects(void) {
    static const u32 bad[6][4] = {{1023, 0, 2, 1}, {0, 511, 1, 2}, {1024, 0, 1, 1}, {0, 512, 1, 1}, {10, 10, 0, 4}, {10, 10, 4, 0}};
    u16 px[8], was[8];
    u32 i, hash;

    gpu_select_reset();
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(1023, 511));
    hash = gpu_select_vram_hash();
    for (i = 0; i < 6; i++) {
        memset(px, 0x5A, sizeof(px));
        memcpy(was, px, sizeof(px));
        MUST(gpu_select_read_rect(bad[i][0], bad[i][1], bad[i][2], bad[i][3], px) == 0, "a read outside the VRAM is refused");
        CHECK(memcmp(px, was, sizeof(px)) == 0);
        MUST(gpu_select_write_rect(bad[i][0], bad[i][1], bad[i][2], bad[i][3], px) == 0, "a write outside the VRAM is refused");
        CHECK(gpu_select_vram_hash() == hash);
    }
    /* the nearest ones that are taken: the last pixel, the last two of the last row */
    px[0] = 0x1234u;
    px[1] = 0x4321u;
    CHECK(gpu_select_write_rect(1023, 511, 1, 1, px) == 1 && gpu_select_write_rect(1022, 510, 2, 1, px) == 1);
    CHECK(gpu_select_read_rect(1022, 510, 2, 2, was) == 1 && was[0] == 0x1234u && was[1] == 0x4321u && was[3] == 0x1234u);
}

/* ---- errors: the error branches of the listeners' calls, each run (m7-sinkmerge20afix3) --------------------------------------- */

static void errors_story(GpuSelectMode mode, int steps) {
    int step;

    glyph_begin(mode);
    for (step = 0; step < steps; step++) {
        glyph_step(step, 0, 0);
    }
    CHECK(gpu_select_mode() == mode);
}

static void errors_failed(const char *what) {
    GpuSelectStats st;

    gpu_select_stats(&st);
    MUST(gpu_select_mode() == GPU_SELECT_SOFT && st.fallbacks == 1, what);
    vkback_inject_failure(NULL);
}

/* a watch of the test's own: what it is armed for, once */
enum { ARM_NONE, ARM_FAIL_THEN_READ, ARM_FLOOD, ARM_BIG };
static int errors_arm;
static int errors_read = -1;
static u16 errors_big[128 * 128];

static void errors_watch(GpuWrite event, u32 x, u32 y, u32 w, u32 h) {
    static u16 got[64];
    u32 i;

    (void)x;
    (void)y;
    (void)w;
    (void)h;
    if (errors_arm == ARM_FAIL_THEN_READ && event == GPU_UPLOAD_BEGIN) {
        vkback_inject_failure(LOST);        /* the Vulkan GPU fails in the middle of the call */
    } else if (errors_arm == ARM_FAIL_THEN_READ && event == GPU_UPLOAD_END) {
        errors_arm = ARM_NONE;
        memset(got, 0x5A, sizeof(got));
        errors_read = gpu_select_read_rect(600, 300, 8, 8, got);
        for (i = 0; i < 64; i++) {
            errors_read += got[i] != 0x5A5Au ? 100 : 0;
        }
    } else if (errors_arm == ARM_FLOOD && event == GPU_WRITE) {
        errors_arm = ARM_NONE;
        for (i = 0; i < 65; i++) {          /* one more than the list of a call's patches holds */
            const u16 own = (u16)(0x0101u * (i + 1u));

            CHECK(gpu_select_write_rect(100 + i, 400, 1, 1, &own) == 1);
        }
    } else if (errors_arm == ARM_BIG && event == GPU_WRITE) {
        errors_arm = ARM_NONE;
        CHECK(gpu_select_write_rect(512, 300, 128, 128, errors_big) == 1);
    }
}

/* One GP0 call that uploads an 8 x 8 block to (600, 300). */
static void errors_upload(void) {
    u32 call[3 + 32], i;

    call[0] = 0xA0000000u;
    call[1] = XY(600, 300);
    call[2] = XY(8, 8);
    for (i = 0; i < 32; i++) {
        call[3 + i] = 0x00010001u * (i + 1u);
    }
    (void)gpu_select_gp0(call, 3 + 32);
}

/* One GP0 call that uploads the whole font, as font_then_draw's, without the drawing. */
static void errors_font_call(void) {
    static u32 call[3 + FONT_N / 2];
    u32 i;

    call[0] = 0xA0000000u;
    call[1] = XY(FONT_X, FONT_Y);
    call[2] = XY(FONT_W, FONT_H);
    for (i = 0; i < FONT_N; i += 2) {
        call[3 + i / 2u] = (u32)font[i] | ((u32)font[i + 1u] << 16);
    }
    (void)gpu_select_gp0(call, 3 + FONT_N / 2);
}

/* The journal filled to 7,159 words from its end by uploads that are never looked at (2 words for the frame's GP1 word, 7 for the
 * environment, 33 calls of 125,004 and one of 62,004 out of 4,194,304), then a listener's write of 128 x 128 pixels (8,198 journal
 * words: more than are left, and more than the 4,096 the journal keeps free for a call's own), from a watch inside a fill's call
 * (`in_call`) or between two calls, then a second fill over a corner of it. On the original renderer this is the reference.
 * `fail_early`: the Vulkan GPU fails between the write and the second fill, so nothing but the read right behind the write can
 * have kept its pixels (a call that ends reads the picture back too, and would hide a write between two calls that did not). */
static void errors_big_run(GpuSelectMode mode, int in_call, int fail_early) {
    static u32 up[3 + 125000];
    u32 i, k;

    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_watch(NULL);
    gpu_select_reset();
    if (mode != GPU_SELECT_SOFT) {
        to_mode(mode, 1);
    }
    frame(0);
    set_env();
    for (k = 0; k < 34; k++) {
        u32 n = k < 33 ? 125000u : 62000u;

        up[0] = 0xA0000000u;
        up[1] = k < 33 ? XY(0, 0) : XY(0, 256);
        up[2] = XY(1000, k < 33 ? 250 : 124);
        for (i = 0; i < n; i++) {
            up[3 + i] = ((i * 2654435761u + k * 40503u) >> 7) & 0x7FFF7FFFu;
        }
        (void)gpu_select_gp0(up, 3 + n);
    }
    for (i = 0; i < 128u * 128u; i++) {
        errors_big[i] = (u16)((i * 7u + 3u) & 0x7FFFu);
    }
    if (in_call) {
        gpu_select_watch(errors_watch);
        errors_arm = ARM_BIG;
    }
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(64, 64));
    if (in_call) {
        CHECK(errors_arm == ARM_NONE);
        gpu_select_watch(NULL);
    } else {
        CHECK(gpu_select_write_rect(512, 300, 128, 128, errors_big) == 1);
    }
    if (fail_early && mode != GPU_SELECT_SOFT) {
        CHECK(gpu_select_mode() == mode);
        vkback_inject_failure(LOST);
    }
    GP0(CMD(0x02, 0x00FF00), XY(624, 412), XY(32, 32));
}

static void case_errors(void) {
    static u16 want[PIXELS], vk[PIXELS];
    static const GpuSelectMode both[2] = {GPU_SELECT_VULKAN, GPU_SELECT_SHADOW};
    const u32 corner[] = {CMD(0x20, 0x00FFFF), XY(970, 300), XY(1010, 300), XY(970, 340)};
    GpuSelectStats st;
    u32 x, y, i;
    int m, k;

    case_glyphs_soft();
    /* 1. watch_exact, the Vulkan VRAM unreadable before the watched primitive. The triangle beside the font page (step 3): its
     * pixels are not known, so its box in the corner is reported as written and the listener gives the cells back; the fallback
     * then shows the original renderer's picture of that step with the font's own eight cells (the forged font's words, and
     * glyph_ref[3] from the original renderer's run: neither comes from the switch) */
    errors_story(GPU_SELECT_VULKAN, 3);
    vkback_inject_failure(LOST);
    glyph_step(3, 0, 0);
    errors_failed("the Vulkan mode ends when the picture cannot be read before a watched primitive");
    memcpy(want, glyph_ref[3], sizeof(want));
    for (y = 0; y < 12; y++) {
        for (x = 0; x < 24; x++) {
            want[(FONT_Y + 48u + y) * 1024u + FONT_X + x] = font[(48u + y) * FONT_W + x];
        }
    }
    CHECK(memcmp(want, glyph_ref[3], sizeof(want)) != 0);
    equal_vram(want, "after a triangle beside the font page that could not be read: the font's own cells, the rest as the original");
    glyph_step(4, 0, 1);
    glyph_step(5, 0, 1);
    glyph_step(6, 0, 1);        /* the font again: the pictures are back */
    /* the triangle that draws into the page (step 4), the same way: the original renderer's picture of that step */
    errors_story(GPU_SELECT_VULKAN, 4);
    vkback_inject_failure(LOST);
    glyph_step(4, 0, 0);
    errors_failed("the Vulkan mode ends when the picture cannot be read before a primitive that draws into the font page");
    equal_vram(glyph_ref[4], "after a triangle into the font page that could not be read");
    glyph_step(5, 0, 1);
    glyph_step(6, 0, 1);
    /* 2. a listener's write between two calls while the Vulkan GPU fails (a change of layout), in both modes */
    for (m = 0; m < 2; m++) {
        errors_story(both[m], 1);
        vkback_inject_failure(LOST);
        glyph_step(1, 0, 0);
        errors_failed(m == 0 ? "a listener's write between two calls meets the failure (Vulkan mode)"
                             : "a listener's write between two calls meets the failure (shadow mode)");
        glyph_same(1, "after a change of layout that met the failure");
        glyph_step(2, 0, 1);
    }
    /* 3. a read inside a call whose Vulkan side has failed: refused, nothing delivered; after the call the software GPU has the
     * call's pixels */
    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(pc_glyph_option("off") == 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_VULKAN, 0);
    frame(0);
    set_env();
    gpu_select_watch(errors_watch);
    errors_arm = ARM_FAIL_THEN_READ;
    errors_upload();
    gpu_select_watch(NULL);
    CHECK(errors_arm == ARM_NONE);
    MUST(errors_read == 0, "a read inside a call is refused when the Vulkan picture cannot be read, and delivers nothing");
    errors_failed("the Vulkan mode ends after a call in which the Vulkan GPU failed");
    CHECK(gpu_select_read_rect(600, 300, 8, 8, want) == 1);
    for (i = 0; i < 64; i++) {
        MUST(want[i] == (u16)(i / 2u + 1u), "the software GPU has the upload of the call in which the Vulkan GPU failed");
    }
    /* 4. shadow mode: a call in which the listener wrote (the font in one call: the pictures) while the Vulkan side fails */
    to_mode(GPU_SELECT_SOFT, 0);
    CHECK(pc_glyph_option("off") == 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    frame(0);
    set_env();
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(320, 240));
    CHECK(pc_glyph_option("YBAX") == 0);
    vkback_inject_failure(LOST);
    errors_font_call();
    errors_failed("shadow mode ends after a call in which the Vulkan GPU failed");
    glyph_same(0, "the software GPU after a font upload whose Vulkan side failed");
    CHECK(pc_glyph_option("off") == 0);
    /* 5. shadow mode: more writes of a listener in one call than the list holds (65): the one too many reaches the Vulkan copy
     * with the whole picture at the end of the call, is counted as late, and the run has no verdict */
    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    frame(0);
    set_env();
    gpu_select_watch(errors_watch);
    errors_arm = ARM_FLOOD;
    (void)gpu_select_gp0(corner, 4);
    gpu_select_watch(NULL);
    CHECK(errors_arm == ARM_NONE);
    gpu_select_stats(&st);
    MUST(st.patches_late == 1, "the write that did not fit the list is counted as late");
    CHECK(vkback_read(0, 0, 1024, 512, vk) == 1);
    for (i = 0; i < 65; i++) {
        CHECK(gpu_soft_vram()[400u * 1024u + 100u + i] == (u16)(0x0101u * (i + 1u)));
        MUST(vk[400u * 1024u + 100u + i] == (u16)(0x0101u * (i + 1u)), "every write of the listener is on the Vulkan copy after the call");
    }
    printf("gpuselect: errors flood\n");
    MUST(gpu_select_report(stdout) == 1, "a late write: the report's answer");
    gpu_select_stats(&st);
    CHECK(st.pixels_stray == 0 && st.pixels_differing == 0);
    to_mode(GPU_SELECT_SOFT, 0);
    /* 6. Vulkan mode: a listener's write that does not fit the journal, inside a call and between two; then a failure, a call
     * later or (between two calls) before any call has ended: the software GPU's picture is the original renderer's run of the
     * same input */
    for (k = 0; k < 3; k++) {
        static const char *const what[3] = {
            "the software GPU after a failure behind a write in a call that did not fit the journal",
            "the software GPU after a failure a call behind a write between two calls that did not fit the journal",
            "the software GPU after a failure behind a write between two calls that did not fit the journal",
        };
        int in_call = k == 0, early = k == 2;

        errors_big_run(GPU_SELECT_SOFT, in_call, early);
        memcpy(want, gpu_soft_vram(), sizeof(want));
        CHECK(want[300u * 1024u + 512u] == errors_big[0] && want[412u * 1024u + 624u] == 0x03E0u);
        errors_big_run(GPU_SELECT_VULKAN, in_call, early);
        if (!early) {
            CHECK(gpu_select_mode() == GPU_SELECT_VULKAN);
            vkback_inject_failure(LOST);
            GP0(0xE1000000u | 0x0400u);
        }
        errors_failed("the Vulkan mode ends at the failure behind a write that did not fit the journal");
        equal_vram(want, what[k]);
    }
    case_rects();
}

/* ---- unseen: Skip cutscene's flag (gpu_select_set_unseen) --------------------------------------------------------------------- */

#define AREA(x1, y1, x2, y2) 0xE3000000u | (x1) | ((y1) << 10), 0xE4000000u | (x2) | ((y2) << 10), 0xE5000000u

static u16 pixel(u32 x, u32 y) {
    return gpu_select_vram()[y * 1024u + x];
}

/* One picture as a scene draws it, and what lies elsewhere: a polygon, a rectangle, a line and a textured rectangle in the frame buffers; the same
 * kinds in a texture page and across the frame buffers' edge; an upload, a fill and a copy into the frame buffers and one out of them. */
static void unseen_scene(void) {
    const u32 up[] = {0xA0000000u, XY(100, 100), XY(2, 1), 0x12345678u};

    GP0(0xE1000400u | TPF_15 | PAGE_A, 0xE2000000u, 0xE6000000u);
    GP0(AREA(0u, 0u, 319u, 239u));
    GP0(CMD(0x20, 0x0000F8), XY(10, 10), XY(40, 10), XY(10, 40));
    GP0(CMD(0x60, 0x0000F8), XY(50, 10), XY(20, 20));
    GP0(CMD(0x40, 0x0000F8), XY(80, 10), XY(99, 10));
    GP0(CMD(0x65, 0x808080), XY(110, 10), UV(0, 0, 0), XY(8, 8));
    (void)gpu_select_gp0(up, 4);
    GP0(CMD(0x02, 0x00F800), XY(160, 100), XY(16, 8));
    GP0(0x80000000u, XY(640, 0), XY(200, 100), XY(8, 8));
    GP0(0x80000000u, XY(160, 100), XY(700, 100), XY(8, 8));
    GP0(AREA(640u, 0u, 767u, 255u));
    GP0(CMD(0x20, 0x0000F8), XY(650, 10), XY(680, 10), XY(650, 40));
    GP0(CMD(0x60, 0x0000F8), XY(700, 10), XY(20, 20));
    GP0(CMD(0x40, 0x0000F8), XY(730, 10), XY(749, 10));
    GP0(AREA(0u, 240u, 320u, 479u));        /* one column more than the frame buffers: drawn */
    GP0(CMD(0x60, 0x0000F8), XY(10, 260), XY(20, 20));
}

/* where the four kinds of drawing in the frame buffers put a pixel, and everything else the scene leaves */
static void unseen_look(const char *who, int drawn) {
    static const u16 in[4][2] = {{12, 12}, {55, 15}, {85, 10}, {112, 12}};
    static const struct { u16 x, y, want; } out[] = {{100, 100, 0x5678}, {101, 100, 0x1234}, {161, 101, 0x03E0}, {201, 101, 0x2A15}, {701, 101, 0x03E0},
                                                     {652, 12, 0x001F}, {705, 15, 0x001F}, {735, 10, 0x001F}, {15, 265, 0x001F}};
    u32 i;

    for (i = 0; i < 4; i++) {
        if ((pixel(in[i][0], in[i][1]) != 0) != drawn) {
            printf("gpuselect: FAIL unseen: %s: the drawing at (%u, %u) is %s\n", who, in[i][0], in[i][1], drawn ? "missing" : "there");
            exit(1);
        }
    }
    for (i = 0; i < sizeof(out) / sizeof(out[0]); i++) {
        if (pixel(out[i].x, out[i].y) != out[i].want) {
            printf("gpuselect: FAIL unseen: %s: (%u, %u) is 0x%04X, not 0x%04X: left out though something may need it\n", who, out[i].x, out[i].y,
                   (unsigned)pixel(out[i].x, out[i].y), (unsigned)out[i].want);
            exit(1);
        }
    }
}

static void unseen_page(void) {
    u32 page[2 + 1 + 32], i;

    page[0] = 0xA0000000u;                  /* the texture, and what the copy into the frame buffers takes */
    page[1] = XY(640, 0);
    page[2] = XY(8, 8);
    for (i = 3; i < 35; i++) page[i] = 0x2A152A15u;
    (void)gpu_select_gp0(page, 35);
}

static void unseen_start(GpuSelectMode mode) {
    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_set_unseen(0);
    gpu_select_reset();
    to_mode(mode, 1);
    unseen_page();
}

/* The stream of a seed with draw areas that lie in the frame buffers half of the time, and the flag changing at random calls: the VRAM, the answers and
 * the state after each call. `flag` 0: never set. */
static void unseen_run(u32 seed, GpuSelectMode mode, int flag, u32 *ret, u32 *sig, u16 *vram, u32 fail_at) {
    u32 i, x, on = 0;

    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_set_unseen(0);
    gpu_select_reset();
    to_mode(mode, 0);
    make_stream(seed, 1);
    if ((seed & 1u) != 0) pool[2] = 0xE4000000u | (511u << 10) | 319u;      /* every other stream begins with the frame buffers as its draw area */
    for (i = 3; i < n_pool; i++) {
        if (what[i] == W_START && pool[i] >> 24 == 0xE4u && ((x = pool[i] * 2654435761u >> 16) & 1u) != 0) {
            pool[i] = (pool[i] & ~0x3FFu) | (200u + (x >> 1) % 122u);     /* 200 to 321 */
        }
    }
    for (i = 0; i < n_ops; i++) {
        if (((seed * 31u + i) * 2654435761u >> 29) == 0 || i == 2) {
            on ^= 1u;
            gpu_select_set_unseen(flag && on);
        }
        if (i == fail_at) {
            vkback_inject_failure("the device was lost (test)");
        }
        ret[i] = run_op(&ops[i]);
        sig[i] = signature();
    }
    memcpy(vram, gpu_select_vram(), PIXELS * sizeof(u16));
    vkback_inject_failure(NULL);
    gpu_select_set_unseen(0);
}

/* Which frame buffer is old after a run nobody saw: `who` shows it at (x, y) */
static void old_look(const char *who, u32 x, u32 y, int want) {
    gpu_select_gp1(0x05000000u | y << 10 | x);
    if (gpu_select_picture_old() != want) {
        printf("gpuselect: FAIL unseen: %s: the frame buffer at (%u, %u) is called %s\n", who, x, y, want ? "new" : "old");
        exit(1);
    }
}

/* the fill that clears a frame buffer whole, the nearest that do not, and everything that only draws over what is there */
static void old_frames(GpuSelectMode mode) {
    static const struct { const char *name; u32 w[12], n, low, high; } what_draws[] = {
        {"a clear", {CMD(0x02, 0), XY(0, 0), XY(320, 240)}, 3, 0, 1},
        {"a clear below", {CMD(0x02, 0), XY(0, 256), XY(320, 240)}, 3, 1, 0},
        {"a clear of both", {CMD(0x02, 0), XY(0, 0), XY(320, 496)}, 3, 0, 0},
        {"a clear a column short", {CMD(0x02, 0), XY(0, 0), XY(304, 240)}, 3, 1, 1},
        {"a clear a row short", {CMD(0x02, 0), XY(0, 0), XY(320, 239)}, 3, 1, 1},
        {"a clear a column late", {CMD(0x02, 0), XY(16, 0), XY(320, 240)}, 3, 1, 1},
        {"a clear a row late", {CMD(0x02, 0), XY(0, 1), XY(320, 240)}, 3, 1, 1},
        {"a clear below a row late", {CMD(0x02, 0), XY(0, 257), XY(320, 240)}, 3, 1, 1},
        {"a polygon", {AREA(0u, 0u, 319u, 239u), CMD(0x20, 0xF8), XY(0, 0), XY(9, 0), XY(0, 9)}, 7, 1, 1},
        {"a rectangle over it all", {AREA(0u, 0u, 319u, 239u), CMD(0x62, 0xF8), XY(0, 0), XY(320, 240)}, 6, 1, 1},
        {"a line", {AREA(0u, 0u, 319u, 239u), CMD(0x40, 0xF8), XY(0, 0), XY(9, 0)}, 6, 1, 1},
        {"an upload", {0xA0000000u, XY(0, 0), XY(2, 1), 0}, 4, 1, 1},
        {"a copy of the other one", {0x80000000u, XY(0, 256), XY(0, 0), XY(320, 240)}, 4, 1, 1},
    };
    u32 i;

    for (i = 0; i < sizeof(what_draws) / sizeof(what_draws[0]); i++) {
        unseen_start(mode);
        old_look("before any skip", 0, 0, 0);
        gpu_select_set_unseen(1);
        (void)gpu_select_gp0(what_draws[2].w, what_draws[2].n);     /* a clear during the skip does not count */
        gpu_select_set_unseen(0);
        old_look("after a skip", 0, 0, 1);
        old_look("after a skip", 0, 256, 1);
        old_look("after a skip, right of them", 320, 0, 0);
        (void)gpu_select_gp0(what_draws[i].w, what_draws[i].n);
        old_look(what_draws[i].name, 0, 0, (int)what_draws[i].low);
        old_look(what_draws[i].name, 0, 256, (int)what_draws[i].high);
    }
}

static void case_unseen(void) {
    static const struct { GpuSelectMode mode; const char *name; } modes[] = {{GPU_SELECT_SOFT, "original"}, {GPU_SELECT_VULKAN, "Vulkan"},
                                                                          {GPU_SELECT_SHADOW, "shadow"}};
    static u16 all[PIXELS], hid[PIXELS], got[PIXELS];
    static u32 ret[3][MAX_OPS], sig[3][MAX_OPS];
    u32 m, i, seed, left_out = 0, streams = 300;

    for (m = 0; m < 3; m++) {
        unseen_start(modes[m].mode);
        gpu_select_set_unseen(1);
        unseen_scene();
        unseen_look(modes[m].name, modes[m].mode == GPU_SELECT_SHADOW);
        gpu_select_reset();                 /* the flag is the player's side: a reset of the GPU leaves it on */
        unseen_page();
        unseen_scene();
        unseen_look("after a reset", modes[m].mode == GPU_SELECT_SHADOW);
        unseen_start(modes[m].mode);
        unseen_scene();                     /* off again: everything is drawn */
        unseen_look(modes[m].name, 1);
        old_frames(modes[m].mode);
        if (modes[m].mode == GPU_SELECT_SHADOW) {
            CHECK(gpu_select_report(stdout) == 0);
        }
    }
    printf("gpuselect: unseen: left out in the frame buffers alone, on both; shadow mode draws all\n");

    /* the flag through a change of mode, both ways, and through shadow mode */
    unseen_start(GPU_SELECT_VULKAN);
    gpu_select_set_unseen(1);
    to_mode(GPU_SELECT_SOFT, 0);
    unseen_scene();
    unseen_look("original, set under Vulkan", 0);
    unseen_start(GPU_SELECT_SOFT);
    gpu_select_set_unseen(1);
    to_mode(GPU_SELECT_SHADOW, 1);
    to_mode(GPU_SELECT_VULKAN, 0);
    unseen_scene();
    unseen_look("Vulkan, set under the original, through shadow mode", 0);

    /* a failure during a skip: the picture before it is whole, what followed is hidden, and what comes after the skip is drawn */
    unseen_start(GPU_SELECT_VULKAN);
    unseen_scene();
    gpu_select_set_unseen(1);
    GP0(AREA(0u, 0u, 319u, 239u));
    vkback_inject_failure("the device was lost (test)");
    GP0(0xE1000400u | TPF_15 | PAGE_A);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    vkback_inject_failure(NULL);
    unseen_look("the original after a failure in a skip", 1);
    GP0(CMD(0x60, 0x0000F8), XY(250, 200), XY(20, 20));
    MUST(pixel(255, 205) == 0, "unseen: after a failure the skip goes on hidden");
    gpu_select_set_unseen(0);
    GP0(CMD(0x60, 0x0000F8), XY(250, 200), XY(20, 20));
    MUST(pixel(255, 205) == 0x001F, "unseen: after a failure and the end of the skip the drawing is back");

    /* a failure right after a skip: the journal, played again, draws what was drawn before; that makes no picture new */
    unseen_start(GPU_SELECT_VULKAN);
    gpu_select_set_unseen(1);
    unseen_scene();
    GP0(CMD(0x02, 0), XY(0, 0), XY(320, 496));
    gpu_select_set_unseen(0);
    vkback_inject_failure("the device was lost (test)");
    GP0(0xE1000400u | TPF_15 | PAGE_A);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    vkback_inject_failure(NULL);
    old_look("a failure right after a skip", 0, 0, 1);

    /* random streams with the flag changing: the Vulkan GPU leaves out what the original leaves out, to the pixel; answers and state are those of a
     * run that draws everything; a run whose Vulkan side fails in the middle keeps its answers and state too */
    for (seed = 1; seed <= streams; seed++) {
        unseen_run(seed, GPU_SELECT_SOFT, 0, ret[0], sig[0], all, ~0u);
        unseen_run(seed, GPU_SELECT_SOFT, 1, ret[1], sig[1], hid, ~0u);
        unseen_run(seed, GPU_SELECT_VULKAN, 1, ret[2], sig[2], got, ~0u);
        left_out += memcmp(all, hid, sizeof(all)) != 0;
        for (i = 0; i < PIXELS; i++) {
            if (got[i] != hid[i]) {
                printf("gpuselect: FAIL unseen: stream %u: pixel (%u, %u) is 0x%04X on Vulkan, 0x%04X on the original\n", seed, i % 1024u, i / 1024u,
                       (unsigned)got[i], (unsigned)hid[i]);
                exit(1);
            }
        }
        for (i = 0; i < n_ops; i++) {
            if (ret[1][i] != ret[2][i] || sig[1][i] != sig[2][i] || sig[0][i] != sig[1][i]) {
                printf("gpuselect: FAIL unseen: stream %u: the answer or the state after call %u of %u differs\n", seed, i, n_ops);
                exit(1);
            }
        }
        unseen_run(seed, GPU_SELECT_VULKAN, 1, ret[2], sig[2], got, 3u + seed % 5u);
        for (i = 0; i < n_ops; i++) {
            if (sig[1][i] != sig[2][i]) {
                printf("gpuselect: FAIL unseen: stream %u: the state after call %u differs behind a failure\n", seed, i);
                exit(1);
            }
        }
    }
    CHECK(left_out > streams / 4u);
    printf("gpuselect: unseen: %u random streams, something left out in %u\n", streams, left_out);
}

static void case_cannot(void) {
    make_reference();
    gpu_select_reset();
    choose("vulkan");
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && pc_renderer_option() == PC_RENDERER_VULKAN && pc_renderer_active() == PC_RENDERER_ORIGINAL);
    CHECK(pc_renderer_disabled() != NULL);
    printf("gpuselect: greyed: %s\n", pc_renderer_disabled());
    gpu_select_reset();
    part1();
    part2();
    equal_vram(reference, "the original renderer after Vulkan could not start");
}

/* The same two triangles on the original GPU and on Vulkan. Lose the device
 * after the switch, before any observer can refresh the second picture. */
static void flicker_loss(int on) {
    for (int vk = 0; vk <= 1; vk++) {
        CHECK(pc_option_set(PC_OPT_FIX_FLICKER, on) == 0);
        gpu_select_reset();
        if (vk) to_mode(GPU_SELECT_VULKAN, 0);
        set_env();
        GP0(0xE5000000u | 700u);
        GP0(CMD(0x20, 0x00FF00), XY(400, 10), XY(-100, 10), XY(-100, 100));
        CHECK(pc_option_set(PC_OPT_FIX_FLICKER, !on) == 0);
        GP0(CMD(0x20, 0x0000FF), XY(400, 110), XY(-100, 110), XY(-100, 200));
        if (!vk) {
            memcpy(reference, gpu_soft_vram(), sizeof(reference));
            CHECK((reference[20 * 1024 + 610] != 0) == on);
            CHECK((reference[120 * 1024 + 610] != 0) == !on);
        } else {
            CHECK(gpu_select_mode() == GPU_SELECT_VULKAN);
            vkback_inject_failure(LOST);
            (void)gpu_select_vram();
            errors_failed("lost Vulkan after flicker change");
            equal_vram(reference, "journal across flicker change");
        }
    }
}

static void case_flicker(void) {
    char why[256];

    pc_fix_flicker_install();
    pc_option_start();
    CHECK(gpu_soft_offset_wrap());
    /* Nobody chose a value, and the device is lost while Vulkan is entered: inside the readback of the change to "on". */
    to_mode(GPU_SELECT_SHADOW, 1);
    vkback_inject_failure(LOST);
    (void)gpu_select_set_mode(GPU_SELECT_VULKAN, 0, why, sizeof(why));
    errors_failed("lost Vulkan while entering it");
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT && !pc_option(PC_OPT_FIX_FLICKER));
    CHECK(gpu_soft_offset_wrap() == !pc_option(PC_OPT_FIX_FLICKER));
    to_mode(GPU_SELECT_VULKAN, 0);
    CHECK(!gpu_soft_offset_wrap());
    to_mode(GPU_SELECT_SHADOW, 1);
    CHECK(gpu_soft_offset_wrap());
    for (int on = 1; on >= 0; on--) {
        CHECK(pc_option_set(PC_OPT_FIX_FLICKER, on) == 0);
        to_mode(GPU_SELECT_SOFT, 0);
        CHECK(gpu_soft_offset_wrap() == !on);
        to_mode(GPU_SELECT_VULKAN, 0);
        CHECK(gpu_soft_offset_wrap() == !on);
        gpu_select_reset();
        pc_option_pass(1, 0);
        CHECK(gpu_soft_offset_wrap() == !on);
        to_mode(GPU_SELECT_SHADOW, 1);
        CHECK(gpu_soft_offset_wrap() == !on);
    }
    to_mode(GPU_SELECT_SOFT, 0);
    flicker_loss(0);
    flicker_loss(1);
}

int main(int argc, char **argv) {
    static const struct {
        const char *name;
        void (*run)(void);
    } cases[] = {{"soft", case_soft}, {"no-vulkan", case_no_vulkan}, {"args", case_args}, {"vulkan", case_vulkan},
                 {"switch", case_switch}, {"shadow", case_shadow}, {"fallback", case_fallback}, {"cannot", case_cannot},
                 {"carry", case_carry}, {"cancel", case_cancel}, {"overlap", case_overlap}, {"scope", case_scope},
                 {"listener", case_listener}, {"listener-soft", case_listener_soft}, {"glyphs", case_glyphs},
                 {"glyphs-soft", case_glyphs_soft}, {"late", case_late}, {"sampled", case_sampled}, {"errors", case_errors},
                  {"rects", case_rects}, {"unseen", case_unseen}, {"flicker", case_flicker}};
    size_t i;

    if (argc == 4 && (strcmp(argv[1], "streams") == 0 || strcmp(argv[1], "cuts") == 0)) {
        (argv[1][0] == 's' ? case_streams : case_cuts)((u32)strtoul(argv[2], NULL, 10), (u32)strtoul(argv[3], NULL, 10));
        printf("gpuselect: PASS %s\n", argv[1]);
        return 0;
    }

    for (i = 0; argc == 2 && i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (strcmp(argv[1], cases[i].name) == 0) {
            cases[i].run();
            printf("gpuselect: PASS %s\n", argv[1]);
            return 0;
        }
    }
    printf("usage: pc_gpuselect soft|no-vulkan|args|vulkan|switch|shadow|fallback|cannot|carry|cancel|overlap|scope|listener|listener-soft|glyphs|"
            "glyphs-soft|late|sampled|errors|rects|unseen|flicker|streams FIRST COUNT|cuts FIRST COUNT\n");
    return 2;
}
