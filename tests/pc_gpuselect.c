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
 *   feats       (m7-shadowscope20a) the report's lines for what a row does not name: each of the four semi-transparency modes (by
 *               the draw mode, and by a textured polygon's own page), the mask bit set and checked (on a primitive and on an
 *               upload), a dithered line, a read (named, never compared), a feature of a call's second command, and a feature
 *               met only in a frame that is not compared (seen, no verdict); a line behind another command of its call (held
 *               by the compared call: judged) and a line with no pixel in the drawing area (seen, never judged)
 *   folded      (m7-shadowscope20afix1) a quad whose two triangles lie over each other (the arena's wrapped 2Eh): a pixel of both
 *               is near when each triangle's texel is within the step by itself (case_folded)
 *   folded2     (m7-shadowscope20afix1) the same for a folded quad whose u step is 2 (sub-city 1's 2Eh, a sliver seen from its
 *               edge, no sum wrapped): each triangle's texel within the quad's steps by itself (case_folded2)
 *   hunt        (m7-shadowscope20a) the twin test of the verdict, on HUNT_SEEDS random calls of one to three commands of nine
 *               kinds (flat, Gouraud, textured and semi-transparent polygons, rectangles, lines, a polyline, a shaded line)
 *               under a random draw mode (dithering, the four semi-transparency modes, a texture window): the call drawn
 *               clean, then again with one pixel of the Vulkan VRAM made wrong inside the box of one of its commands (a wrong
 *               mask bit or a wrong colour kept by the mask check). The second report must never say `inside the tolerance`,
 *               wherever the command stands in its call; the first seed that does is printed with its call
 *   listener-soft, glyphs-soft
 *               (any build) the parts of the two cases above that need no Vulkan driver
 *   carry       the state crosses a change of mode: a textured polygon's own texture page and blend mode (set after the last
 *               GP0(E1h)), an upload half sent, a read half done; by choice, by a failure, and towards the Vulkan GPU
 *   cancel      GP1(00h) and GP1(01h) in the middle of an upload, under each mask setting: the pixels that had arrived stay, on
 *               the Vulkan GPU, after a change by choice, after a failure, through shadow mode and after a change to Vulkan in
 *               the middle of the data; the VRAM and the port's reads are compared as they are
 *   streams FIRST COUNT [survey]
 *               COUNT random command streams (seeds FIRST...; every command class, GP1 words and GPUREAD reads between them),
 *               each cut at two random words (also inside an upload's data, inside a polyline, inside any other command), run
 *               three times: on the original renderer without a change; changed to Vulkan at the first cut and back by choice
 *               at the second; on Vulkan from the start and stopped by a forced failure at the second. After every call the
 *               software GPU's state and the call's answer, and at the end the VRAM, must equal the first run's.
 *               THE PIXELS (m7-vksink20afix3). The test writes the first run's pixels over the Vulkan GPU's only where it has
 *               first shown that the difference is one the design allows (renderer-plan.md, "Tolerance"). A command the Vulkan
 *               GPU does not draw to the bit (a Gouraud or textured polygon; a known gap: a line, a polygon under dithering, a
 *               texture under a texture window) is alone in its call (isolate). Before it the Vulkan VRAM must equal the first
 *               run's, every pixel (exact_before). After it every differing pixel must be covered by the command, a Gouraud
 *               polygon's within one step with the mask bit equal, a textured polygon's a pixel the original draws under a
 *               move of the texture coordinates inside the polygon's steps, and the class's share inside its limit (judge);
 *               only then are those pixels taken from the first run, so nothing is ever carried on: a copy, an upload or any
 *               other exact command over or from such pixels finds the first run's pixels, and its target, wrapped or not, is
 *               compared like any other pixel. Before a change and before a read the Vulkan VRAM as the switch shows it must
 *               equal the first run's (exact_pixels). Any other difference stops the test before a pixel is written.
 *               `survey`: a stream that fails is listed with its small picture and the next one runs; the status is then 1.
 *   control NAME
 *               the negative controls of that comparison (case_control): `none` passes, `missing`, `share`, `far`, `mask`,
 *               `beside` and `wrap` must each fail before a pixel is written over.
 *   cuts FIRST COUNT
 *               COUNT short streams of the classes both renderers draw to the bit, each cut after EVERY word (and before every
 *               GP1 word and read), each cut run four ways: Vulkan to the original by choice, Vulkan stopped by a failure, the
 *               original to Vulkan, Vulkan through shadow mode. Every pixel is compared; none is ever taken from another run.
 *
 * The scene holds only classes both renderers draw to the bit (fills, uploads, flat polygons, rectangles, textured rectangles,
 * semi-transparency, the mask settings): any difference is a failure. */
#include <setjmp.h>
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
    static char named[256];
    char why[256] = "";

    if (gpu_select_set_mode(mode, every, why, sizeof(why)) != 0) {
        printf("gpuselect: FAIL: mode %d refused: %s\n", (int)mode, why);
        exit(1);
    }
    CHECK(gpu_select_mode() == mode);
    if (mode != GPU_SELECT_SOFT && strcmp(named, vkback_device()) != 0) {       /* read by run() of the Python test: once, and at a change */
        snprintf(named, sizeof(named), "%s", vkback_device());
        fprintf(stderr, "drawing device: %s\n", named);
    }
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

/* ---- the strict comparison: what the Vulkan GPU may draw differently, proven before a pixel is taken over ---------------------- */

/* The limits of docs/design-2.0/renderer-plan.md, "Tolerance" (the TOL_* constants of src/pc/gpuvk/vkcmp.c; none is new here). */
#define TOL_GOURAUD_PERMILLE 15u        /* Gouraud, no texture: differing pixels per 1000 the class touched */
#define TOL_TEXTURED_PERMILLE 30u       /* textured, one colour or Gouraud */
#define TOL_SMALL 8u                    /* pixels allowed to a class beyond its share */
#define TOL_STEP 1u                     /* 5-bit steps a channel of an interpolated colour may be away */
#define TOL_STEEP 64                    /* texels per pixel a texture coordinate may run per texel of step */
#define TOL_STEEP_MAX 64                /* the largest step, in texels */

/* How a command is drawn by the Vulkan GPU under the environment it meets (the design's table, gpu_select.c's kind_of and
 * scope_of): to the bit; a Gouraud polygon without a texture; a textured polygon; or one of the known gaps (a line, a polygon under
 * dithering, a texture under a texture window: V4 to V6), which the design counts and does not judge. */
enum { J_EXACT, J_GOURAUD, J_TEXTURED, J_GAP, J_TEXRECT, J_KINDS };

typedef struct {
    unsigned long long touched, differing;      /* pixels the original renderer changed; pixels the Vulkan GPU holds differently */
    u32 commands, with_diff;
} ClassRow;

static const char *const j_name[J_KINDS] = {"exact", "a Gouraud polygon", "a textured polygon", "a known gap", "a textured rectangle"};
static ClassRow class_rows[256][2];     /* by GP0 code; [1]: in a known gap */
static int judged[MAX_OPS];             /* the class of the op's one command; J_EXACT: every command of it is drawn to the bit */
static u16 ref_now[PIXELS];             /* the original run's VRAM after the ops run so far (from its changes, below) */
static u16 ref_before[PIXELS];          /* and before the command being judged */
static u16 vk_now[PIXELS];              /* the Vulkan VRAM as read */
static u16 cover_black[PIXELS], soft_saved[PIXELS];
static u8 covered[PIXELS];              /* 1 where the command being judged covers the pixel */
static u32 diff_at[PIXELS];             /* the pixels that differ after it */
static u8 diff_near[PIXELS];
static u32 flat_words[3u * MAX_WORDS];
static u32 *d_idx;                      /* the original run's changes, op by op: pixel and new value */
static u16 *d_val;
static size_t d_n, d_cap, d_at[MAX_OPS + 1];
static u32 n_compared, n_before, n_judged[J_KINDS], n_with_diff[J_KINDS], n_taken[J_KINDS], n_written, n_cancelled, n_findings;
static int vk_equal;                    /* the Vulkan VRAM is known to equal ref_now: nothing was drawn since it was proven */
static int survey;                      /* `survey`: a stream that fails is listed and the next one runs; the status is 1 at the end */
static jmp_buf survey_jmp;
static GpuSoftState soft_now;
static GpuSoftEnv env_before;           /* the drawing environment before the command being judged */
static int scratch_open;
static int fail_op = -1;                /* the op a failure is about, when it is about one command */

/* the negative controls (case `control`): what is made wrong in the Vulkan VRAM right after the op that starts at pool word `word` */
enum { SPOIL_NONE, SPOIL_UNDRAW, SPOIL_FAR, SPOIL_MASK, SPOIL_BESIDE, SPOIL_ELSEWHERE };
static struct {
    int kind;
    u32 word;
} spoil;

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

static int class_of(u32 cmd, const u32 *e) {
    u32 group = cmd >> 5;
    u32 textured = (group == 1 || group == 3) && (cmd & 4u) != 0;

    if (group == 2) {
        return J_GAP;
    }
    if (group != 1 && group != 3) {
        return J_EXACT;
    }
    if (textured && (e[1] & 0xFFFFFu) != 0) {
        return J_GAP;
    }
    if (group == 1 && (e[0] & 0x200u) != 0 && ((cmd & 0x10u) != 0 || (textured && (cmd & 1u) == 0))) {
        return J_GAP;
    }
    if (group == 3) {       /* drawn to the bit; a textured one is watched all the same: alone in its call, nothing tolerated */
        return textured ? J_TEXRECT : J_EXACT;
    }
    return textured ? J_TEXTURED : (cmd & 0x10u) != 0 ? J_GOURAUD : J_EXACT;
}

/* The first command of the op `o` that is not drawn to the bit, from the software GPU's state as it is before the op: its class
 * (J_EXACT: the op has none; a textured rectangle counts here, J_TEXRECT: it is watched like them, with nothing tolerated), its
 * first word within the op and its length. A command that runs past the call's end is an overrun:
 * it and the rest of the call draw nothing. */
static int first_inexact(const Op *o, u32 *at, u32 *len) {
    GpuSoftEnv env;
    GpuSoftXfer up;
    const u32 *w = pool + o->at;
    u32 i = 0, left;

    if (o->kind != OP_GP0) {
        return J_EXACT;
    }
    gpu_soft_xfers(&up, NULL);
    gpu_soft_env(&env);
    left = up.active ? (up.w * up.h - up.idx + 1u) / 2u : 0u;
    while (i < o->n) {
        u32 cmd, n;
        int cls;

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
        cls = class_of(cmd, env.e);
        if (cls != J_EXACT) {       /* (a textured polygon, which rewrites the draw mode, is never exact: no later word is read here) */
            *at = i;
            *len = n;
            return cls;
        }
        if ((cmd >> 5) == 5) {
            left = (xfer_pixels(w[i + 2]) + 1u) / 2u;
        } else if (cmd >= 0xE1 && cmd <= 0xE6) {
            env.e[cmd - 0xE1] = w[i];
        }
        i += n;
    }
    return J_EXACT;
}

/* Every command that is not drawn to the bit gets a call of its own: the calls are split before and after it (as cut_at splits
 * them at a cut). On the original renderer, which decides what a word is. */
static void isolate(void) {
    u32 i, at, len;

    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    gpu_select_reset();
    for (i = 0; i < n_ops; i++) {
        if (first_inexact(&ops[i], &at, &len) != J_EXACT) {
            if (at != 0) {
                (void)cut_at(ops[i].at + at);       /* the exact commands before it; it starts the next op */
            } else if (len < ops[i].n) {
                (void)cut_at(ops[i].at + len);
            }
        }
        (void)run_op(&ops[i]);
    }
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

static void scratch_end(void);

static void stream_fail(u32 seed, const char *how, u32 c1, u32 c2, const char *text) {
    scratch_end();
    printf("gpuselect: FAIL stream %u, changed %s (first cut before op %u, second before op %u of %u): %s; pixels written over "
           "before this, in the whole run: %u\n", seed, how, c1, c2, n_ops, text, n_written);
    if (survey) {
        n_findings++;
        if (fail_op >= 0) {     /* the command, and the environment it met */
            const Op *o = &ops[fail_op];
            u32 k;

            printf("gpuselect:   op %d:", fail_op);
            for (k = 0; k < o->n && k < 14u; k++) {
                printf(" %08X", pool[o->at + k]);
            }
            printf("; environment");
            for (k = 0; k < 6; k++) {
                printf(" %08X", env_before.e[k]);
            }
            printf("\n");
        } else {
            dump_stream();
        }
        fail_op = -1;
        longjmp(survey_jmp, 1);
    }
    dump_stream();
    exit(1);
}

/* A small picture for a failure: 21 x 9 pixels around (x, y). `#` the pixel named, `x` another differing pixel the command does
 * not cover, `d` a differing pixel it covers, `o` a covered pixel that is equal, `.` the rest. `cover` 0: no command is judged
 * (`covered` means nothing), `x` is any other differing pixel. */
static void picture(const u16 *got, const u16 *want, u32 x, u32 y, int cover) {
    s32 dx, dy;

    for (dy = -4; dy <= 4; dy++) {
        printf("gpuselect:   y %4d  ", (int)y + dy);
        for (dx = -10; dx <= 10; dx++) {
            s32 px = (s32)x + dx, py = (s32)y + dy;
            u32 p = (u32)py * 1024u + (u32)px;

            if (px < 0 || px > 1023 || py < 0 || py > 511) {
                putchar(' ');
            } else if (dx == 0 && dy == 0) {
                putchar('#');
            } else if (got[p] != want[p]) {
                putchar(cover && covered[p] ? 'd' : 'x');
            } else {
                putchar(cover && covered[p] ? 'o' : '.');
            }
        }
        printf("\n");
    }
}

/* ---- the original run's VRAM at every op, from its changes ---- */

static void delta_record(u32 i) {
    const u16 *soft = gpu_soft_vram();
    u32 y, x;

    d_at[i] = d_n;
    for (y = 0; y < 512u; y++) {
        const u16 *s = soft + y * 1024u;
        u16 *r = ref_now + y * 1024u;

        if (memcmp(s, r, 1024u * sizeof(u16)) == 0) {
            continue;
        }
        for (x = 0; x < 1024u; x++) {
            if (s[x] != r[x]) {
                if (d_n == d_cap) {
                    d_cap = d_cap != 0 ? d_cap * 2u : 1u << 20;
                    d_idx = realloc(d_idx, d_cap * sizeof(*d_idx));
                    d_val = realloc(d_val, d_cap * sizeof(*d_val));
                    CHECK(d_idx != NULL && d_val != NULL);
                }
                d_idx[d_n] = y * 1024u + x;
                d_val[d_n++] = s[x];
                r[x] = s[x];
            }
        }
    }
    d_at[i + 1] = d_n;
}

static void delta_apply(u32 i) {
    size_t k;

    for (k = d_at[i]; k < d_at[i + 1]; k++) {
        ref_now[d_idx[k]] = d_val[k];
    }
}

/* ---- the software GPU as a scratch renderer while the Vulkan GPU draws: its state and VRAM are put back ---- */

static void scratch_begin(void) {
    CHECK(!scratch_open && gpu_select_mode() == GPU_SELECT_VULKAN);
    gpu_soft_state_get(&soft_now);
    memcpy(soft_saved, gpu_soft_vram(), sizeof(soft_saved));
    gpu_soft_set_quiet(1);
    gpu_soft_set_drawing(1);
    scratch_open = 1;
}

static void scratch_end(void) {
    if (scratch_open) {
        gpu_soft_write_vram(0, 0, 1024, 512, soft_saved);
        gpu_soft_state_set(&soft_now);
        gpu_soft_set_drawing(0);
        gpu_soft_set_quiet(0);
        scratch_open = 0;
    }
}

/* the command `w` drawn by the software GPU from the picture and the state before the op (`mask_off`: without the mask settings) */
static const u16 *scratch_draw(const GpuSoftState *before, const u32 *w, u32 n, int mask_off) {
    static const u32 off = 0xE6000000u;

    gpu_soft_state_set(before);
    gpu_soft_write_vram(0, 0, 1024, 512, ref_before);
    if (mask_off) {
        (void)gpu_soft_gp0(&off, 1);
    }
    (void)gpu_soft_gp0(w, n);
    return gpu_soft_vram();
}

/* Fills `covered` for the polygon, line or rectangle `w` (the design's coverage test): the software GPU draws its outline twice,
 * flat and opaque, in black and in white, without the mask settings; the pixels the two pictures differ in are the ones it
 * covers (so the drawing area, the offset and the size limit count as they do for the command itself). */
static void coverage(const GpuSoftState *before, const u32 *w, u32 count) {
    u32 cmd = w[0] >> 24, group = cmd >> 5, tex = (cmd >> 2) & 1u, gouraud = (cmd >> 4) & 1u, pass, p;
    const u16 *soft = NULL;

    for (pass = 0; pass < 2; pass++) {
        u32 colour = pass != 0 ? 0xFFFFFFu : 0u, n = 0, i;

        if (group == 1) {
            u32 nv = (cmd & 8u) ? 4u : 3u, idx = 1, v;

            flat_words[n++] = CMD((cmd & 8u) ? 0x28 : 0x20, colour);
            for (v = 0; v < nv; v++) {
                idx += v > 0 && gouraud;        /* past the vertex's colour word */
                flat_words[n++] = w[idx];
                idx += 1u + tex;                /* past its position word and its texture word */
            }
        } else if (group == 2) {        /* a polyline as its lines, one flat line each: no word of it is read as a terminator */
            for (i = 1; i + 1u + gouraud < count - ((cmd & 8u) ? 1u : 0u); i += 1u + gouraud) {
                flat_words[n++] = CMD(0x40, colour);
                flat_words[n++] = w[i];
                flat_words[n++] = w[i + 1u + gouraud];
            }
        } else {
            flat_words[n++] = CMD(0x60u | (cmd & 0x18u), colour);
            flat_words[n++] = w[1];
            if ((cmd & 0x18u) == 0) {
                flat_words[n++] = w[2 + tex];
            }
        }
        soft = scratch_draw(before, flat_words, n, 1);
        if (pass == 0) {
            memcpy(cover_black, soft, sizeof(cover_black));
        }
    }
    for (p = 0; p < PIXELS; p++) {
        covered[p] = cover_black[p] != soft[p];
    }
}

/* 1 when the two pixels have the same mask bit and no 5-bit channel is more than `tol` steps away */
static int near_px(u32 a, u32 b, u32 tol) {
    u32 k;

    if (((a ^ b) & 0x8000u) != 0) {
        return 0;
    }
    for (k = 0; k < 15; k += 5) {
        u32 ca = (a >> k) & 31u, cb = (b >> k) & 31u;

        if ((ca > cb ? ca - cb : cb - ca) > tol) {
            return 0;
        }
    }
    return 1;
}

/* the steps, in whole texels, the texture coordinates of the textured polygon `w` may be moved by (vkcmp.c's tex_rates and
 * tex_step: 1 while a coordinate runs at most TOL_STEEP texels per pixel, one more per further TOL_STEEP, at most TOL_STEEP_MAX) */
static void tex_steps(const u32 *w, s32 step[2]) {
    u32 cmd = w[0] >> 24, gouraud = (cmd >> 4) & 1u, nv = (cmd & 8u) ? 4u : 3u, idx = 1, v, t, k;
    long long rate[2] = {0, 0};
    s32 x[4], y[4], a[2][4];

    for (v = 0; v < nv; v++) {
        idx += (v > 0 && gouraud) + 1u;
        x[v] = sx11(w[idx - 1]);
        y[v] = sx11(w[idx - 1] >> 16);
        a[0][v] = (s32)(w[idx] & 0xFFu);
        a[1][v] = (s32)((w[idx] >> 8) & 0xFFu);
        idx++;
    }
    for (t = 0; t + 3 <= nv; t++) {
        long long x1 = x[t + 1] - x[t], y1 = y[t + 1] - y[t], x2 = x[t + 2] - x[t], y2 = y[t + 2] - y[t];
        long long area = x1 * y2 - y1 * x2;

        if (area == 0) {
            continue;
        }
        area = area < 0 ? -area : area;
        for (k = 0; k < 2; k++) {
            long long a1 = a[k][t + 1] - a[k][t], a2 = a[k][t + 2] - a[k][t];
            long long gx = a1 * y2 - a2 * y1, gy = a2 * x1 - a1 * x2;

            gx = (gx < 0 ? -gx : gx) / area;
            gy = (gy < 0 ? -gy : gy) / area;
            rate[k] = gx > rate[k] ? gx : rate[k];
            rate[k] = gy > rate[k] ? gy : rate[k];
        }
    }
    for (k = 0; k < 2; k++) {
        long long s = rate[k] <= TOL_STEEP ? 1 : (rate[k] + TOL_STEEP - 1) / TOL_STEEP;

        step[k] = (s32)(s > TOL_STEEP_MAX ? TOL_STEEP_MAX : s);
    }
}

/* The texel-distance test for the textured polygon `w` and its differing pixels diff_at[0..n), all covered: diff_near[k] becomes 1
 * where the Vulkan pixel is the pixel the software GPU draws (a Gouraud modulated one: within TOL_STEP of it) when every texture
 * coordinate is moved by a whole number of texels inside the polygon's steps; a coordinate that would leave 0..255 stops there.
 * Returns the pixels left far. */
static u32 texel_distance(const GpuSoftState *before, const u32 *w, u32 count, u32 n) {
    u32 cmd = w[0] >> 24, gouraud = (cmd >> 4) & 1u, raw = cmd & 1u, nv = (cmd & 8u) ? 4u : 3u;
    u32 tol = gouraud && !raw ? TOL_STEP : 0u, left = 0, k;
    s32 step[2], rings, ring, du, dv;

    for (k = 0; k < n; k++) {
        diff_near[k] = (u8)near_px(ref_now[diff_at[k]], vk_now[diff_at[k]], tol);
        left += !diff_near[k];
    }
    tex_steps(w, step);
    rings = step[0] > step[1] ? step[0] : step[1];
    for (ring = 1; ring <= rings && left != 0; ring++) {
        for (dv = -ring; dv <= ring && left != 0; dv++) {
            for (du = -ring; du <= ring && left != 0; du++) {
                u32 moved[12], idx = 1, v;
                const u16 *soft;

                if ((du != -ring && du != ring && dv != -ring && dv != ring) || du < -step[0] || du > step[0] || dv < -step[1] ||
                    dv > step[1]) {
                    continue;
                }
                memcpy(moved, w, count * sizeof(u32));
                for (v = 0; v < nv; v++) {
                    s32 tu, tv;

                    idx += (v > 0 && gouraud) + 1u;
                    tu = (s32)(moved[idx] & 0xFFu) + du;
                    tv = (s32)((moved[idx] >> 8) & 0xFFu) + dv;
                    tu = tu < 0 ? 0 : tu > 255 ? 255 : tu;
                    tv = tv < 0 ? 0 : tv > 255 ? 255 : tv;
                    moved[idx] = (moved[idx] & ~0xFFFFu) | (u32)tu | ((u32)tv << 8);
                    idx++;
                }
                soft = scratch_draw(before, moved, count, 0);
                for (k = 0; k < n; k++) {
                    if (!diff_near[k] && near_px(soft[diff_at[k]], vk_now[diff_at[k]], tol)) {
                        diff_near[k] = 1;
                        left--;
                    }
                }
            }
        }
    }
    return left;
}

/* For a failure's text: where the textured command `w` (a polygon, or a rectangle under the draw mode it met) reads its texture and
 * its palette, and how many pixels of each the command itself changed in the original run. The software GPU reads a texel when it
 * draws the pixel, from the VRAM as it is then; the design's Vulkan GPU reads both from a copy made before the primitive
 * (renderer-plan.md, "VRAM": "a primitive cannot read the image it draws into"). The texture's box is the one of the command's
 * own coordinates (a rectangle whose coordinates leave 0..255: the whole page). */
static void own_reads(char *out, size_t size, const u32 *w) {
    u32 cmd = w[0] >> 24, mode, clut, depth, shift, px, py, pw, ph, cx, cy, cn, p, own_tex = 0, own_clut = 0;
    s32 lo[2] = {255, 255}, hi[2] = {0, 0}, k;

    if ((cmd >> 5) == 1) {
        u32 gouraud = (cmd >> 4) & 1u, nv = (cmd & 8u) ? 4u : 3u, idx = 1, v;

        mode = clut = 0;
        for (v = 0; v < nv; v++) {
            idx += (v > 0 && gouraud) + 1u;
            for (k = 0; k < 2; k++) {
                s32 a = (s32)((w[idx] >> (8 * k)) & 0xFFu);

                lo[k] = a < lo[k] ? a : lo[k];
                hi[k] = a > hi[k] ? a : hi[k];
            }
            if (v == 0) {
                clut = w[idx] >> 16;
            } else if (v == 1) {
                mode = w[idx] >> 16;
            }
            idx++;
        }
    } else {
        u32 code = (cmd >> 3) & 3u;
        s32 side[2];

        mode = env_before.e[0];
        clut = w[2] >> 16;
        side[0] = code == 0 ? (s32)(w[3] & 0x3FFu) : code == 1 ? 1 : code == 2 ? 8 : 16;
        side[1] = code == 0 ? (s32)((w[3] >> 16) & 0x1FFu) : side[0];
        for (k = 0; k < 2; k++) {       /* either way along the axis: the draw mode's flips */
            s32 a = (s32)((w[2] >> (8 * k)) & 0xFFu);

            lo[k] = a - (side[k] - 1);
            hi[k] = a + (side[k] - 1);
            if (lo[k] < 0 || hi[k] > 255) {
                lo[k] = 0;
                hi[k] = 255;
            }
        }
    }
    depth = (mode >> 7) & 3u;
    shift = depth == 0 ? 2u : depth == 1 ? 1u : 0u;
    px = (mode & 15u) * 64u + ((u32)lo[0] >> shift);
    pw = ((u32)hi[0] >> shift) - ((u32)lo[0] >> shift) + 1u;
    py = ((mode >> 4) & 1u) * 256u + (u32)lo[1];
    ph = (u32)(hi[1] - lo[1]) + 1u;
    cx = (clut & 0x3Fu) * 16u;
    cy = (clut >> 6) & 0x1FFu;
    cn = depth == 0 ? 16u : depth == 1 ? 256u : 0u;
    for (p = 0; p < PIXELS; p++) {
        if (ref_now[p] != ref_before[p]) {
            u32 x = p % 1024u, y = p / 1024u;

            own_tex += ((x - px) & 1023u) < pw && ((y - py) & 511u) < ph;
            own_clut += cn != 0 && y == cy && ((x - cx) & 1023u) < cn;
        }
    }
    k = snprintf(out, size, "; the command reads a %s texture at (%u, %u), %u x %u pixels%s", depth == 0 ? "4-bit" : depth == 1 ? "8-bit" :
                 "15-bit", px, py, pw, ph, px + pw > 1024u ? " (over the right edge)" : "");
    if (cn != 0 && k > 0 && (size_t)k < size) {
        k += snprintf(out + k, size - (size_t)k, ", through the palette at (%u, %u), %u pixels%s", cx, cy, cn,
                      cx + cn > 1024u ? " (over the right edge)" : "");
    }
    if (k > 0 && (size_t)k < size) {
        if (own_tex + own_clut != 0) {
            snprintf(out + k, size - (size_t)k, ", and itself changes %u pixels of that texture and %u of that palette (the software "
                     "GPU reads them as they are at each pixel; the design's Vulkan GPU reads a copy made before the primitive)",
                     own_tex, own_clut);
        } else {
            snprintf(out + k, size - (size_t)k, ", and changes no pixel of either");
        }
    }
}

/* The Vulkan VRAM itself (not the switch's picture: the journal is not started again) against the original run's, every pixel,
 * before a command that is not drawn to the bit: no upload is half sent there, and every command since the last proof is one
 * both renderers draw to the bit, so any difference fails. */
static void exact_before(u32 seed, const char *how, u32 c1, u32 c2, u32 i) {
    GpuSoftXfer up;
    char text[280];
    u32 p;

    gpu_soft_xfers(&up, NULL);
    CHECK(!up.active && gpu_select_mode() == GPU_SELECT_VULKAN);
    CHECK(vkback_read(0, 0, 1024, 512, vk_now) == 1);
    n_before++;
    for (p = 0; p < PIXELS; p++) {
        if (vk_now[p] != ref_now[p]) {
            snprintf(text, sizeof(text), "before op %u the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is 0x%04X, and no "
                     "command the design tolerates a difference for has drawn since the last proof", i, p % 1024u, p / 1024u,
                     (unsigned)vk_now[p], (unsigned)ref_now[p]);
            picture(vk_now, ref_now, p % 1024u, p / 1024u, 0);
            stream_fail(seed, how, c1, c2, text);
        }
    }
}

/* of the differing pixels diff_at[0..n), the ones the command does not cover */
static u32 not_covered(u32 n) {
    u32 k, out = 0;

    for (k = 0; k < n; k++) {
        out += !covered[diff_at[k]];
    }
    return out;
}

/* After the op `i`, one command of the class `cls` alone, on the Vulkan GPU, which held the original's picture before it
 * (exact_before): every differing pixel must be one the design allows, and all of this is shown before one pixel is written.
 *   coverage   the command covers the pixel (every class, the known gaps too);
 *   distance   a Gouraud polygon: each channel within TOL_STEP, the mask bit equal; a textured one: the texel-distance test;
 *              a known gap: the design gives no limit (counted, not judged), so coverage is all that is asked;
 *   share      the class's differing pixels, over the whole run so far and this command included, within its permille of the
 *              pixels the class touched plus TOL_SMALL.
 * Then, and only if a pixel differs, the differing pixels' rectangle of the Vulkan VRAM takes the original run's pixels (the
 * others in it are written with the value they have), so the next command starts from the same picture. */
static void judge(u32 seed, const char *how, u32 c1, u32 c2, u32 i, int cls, const GpuSoftState *before) {
    const u32 *w = pool + ops[i].at;
    u32 count = ops[i].n, cmd = w[0] >> 24, n = 0, p, k, x0 = 1024, y0 = 512, x1 = 0, y1 = 0, far;
    u32 permille = cls == J_GOURAUD ? TOL_GOURAUD_PERMILLE : TOL_TEXTURED_PERMILLE;
    ClassRow *row = &class_rows[cmd][cls == J_GAP];
    char text[1100], own[600] = "";

    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN && cls != J_EXACT);
    CHECK(vkback_read(0, 0, 1024, 512, vk_now) == 1);
    for (p = 0; p < PIXELS; p++) {
        if (vk_now[p] != ref_now[p]) {
            u32 x = p % 1024u, y = p / 1024u;

            diff_at[n++] = p;
            x0 = x < x0 ? x : x0;
            x1 = x > x1 ? x : x1;
            y0 = y < y0 ? y : y0;
            y1 = y > y1 ? y : y1;
        }
    }
    n_judged[cls]++;
    row->commands++;
    row->touched += d_at[i + 1] - d_at[i];
    if (n == 0) {
        return;
    }
    scratch_begin();
    /* the scratch renderer draws the command itself as the original run did, or nothing below means anything */
    CHECK(memcmp(scratch_draw(before, w, count, 0), ref_now, sizeof(ref_now)) == 0);
    coverage(before, w, count);
    fail_op = (int)i;
    if (cls == J_TEXTURED || cls == J_TEXRECT) {
        own_reads(own, sizeof(own), w);
    }
    if (cls == J_TEXRECT) {     /* drawn to the bit: any difference */
        p = diff_at[0];
        snprintf(text, sizeof(text), "after op %u (%02Xh, %s) the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is 0x%04X, and "
                 "the design draws this class to the bit (%u pixels differ, %u of them outside the rectangle)%s", i, cmd, j_name[cls],
                 p % 1024u, p / 1024u, (unsigned)vk_now[p], (unsigned)ref_now[p], n, not_covered(n), own);
        picture(vk_now, ref_now, p % 1024u, p / 1024u, 1);
        stream_fail(seed, how, c1, c2, text);
    }
    for (k = 0; k < n; k++) {
        p = diff_at[k];
        if (!covered[p]) {
            snprintf(text, sizeof(text), "after op %u (%02Xh, %s) the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is 0x%04X, "
                     "and the command does not cover that pixel", i, cmd, j_name[cls], p % 1024u, p / 1024u, (unsigned)vk_now[p],
                     (unsigned)ref_now[p]);
            picture(vk_now, ref_now, p % 1024u, p / 1024u, 1);
            stream_fail(seed, how, c1, c2, text);
        }
    }
    if (cls == J_GOURAUD) {
        for (k = 0; k < n; k++) {
            p = diff_at[k];
            if (!near_px(ref_now[p], vk_now[p], TOL_STEP)) {
                snprintf(text, sizeof(text), "after op %u (%02Xh, %s) the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is "
                         "0x%04X: %s", i, cmd, j_name[cls], p % 1024u, p / 1024u, (unsigned)vk_now[p], (unsigned)ref_now[p],
                         ((vk_now[p] ^ ref_now[p]) & 0x8000u) != 0 ? "the mask bit differs" : "a channel is more than 1 step away");
                picture(vk_now, ref_now, p % 1024u, p / 1024u, 1);
                stream_fail(seed, how, c1, c2, text);
            }
        }
    } else if (cls == J_TEXTURED) {
        far = texel_distance(before, w, count, n);
        for (k = 0; far != 0 && k < n; k++) {
            p = diff_at[k];
            if (!diff_near[k]) {
                snprintf(text, sizeof(text), "after op %u (%02Xh, %s) the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is "
                         "0x%04X: no move of the texture coordinates within the polygon's steps gives that pixel (%u such pixels "
                         "of %u differing)%s", i, cmd, j_name[cls], p % 1024u, p / 1024u, (unsigned)vk_now[p], (unsigned)ref_now[p],
                         far, n, own);
                picture(vk_now, ref_now, p % 1024u, p / 1024u, 1);
                stream_fail(seed, how, c1, c2, text);
            }
        }
    }
    row->differing += n;
    row->with_diff++;
    if (cls != J_GAP && row->differing > row->touched * permille / 1000u + TOL_SMALL) {
        snprintf(text, sizeof(text), "after op %u (%02Xh, %s) the class's share is outside the design's limit: %llu differing of %llu "
                 "touched pixels in %u commands so far (%u of %u in this one), the limit is %u permille plus %u pixels; first at "
                 "(%u, %u)%s", i, cmd, j_name[cls], row->differing, row->touched, row->commands, n, (u32)(d_at[i + 1] - d_at[i]),
                 permille, TOL_SMALL, diff_at[0] % 1024u, diff_at[0] / 1024u, own);
        picture(vk_now, ref_now, diff_at[0] % 1024u, diff_at[0] / 1024u, 1);
        stream_fail(seed, how, c1, c2, text);
    }
    scratch_end();
    fail_op = -1;
    CHECK(signature() == ref_sig[i] && gpu_select_mode() == GPU_SELECT_VULKAN);     /* the scratch work left no trace */
    /* proven: only now is anything written */
    for (p = 0; p < y1 - y0 + 1u; p++) {
        memcpy(cover_black + p * (x1 - x0 + 1u), ref_now + (y0 + p) * 1024u + x0, (x1 - x0 + 1u) * sizeof(u16));
    }
    CHECK(vkback_write(x0, y0, x1 - x0 + 1u, y1 - y0 + 1u, cover_black) == 1);
    n_with_diff[cls]++;
    n_taken[cls] += n;
    n_written += n;
}

/* Before a change of mode or a read, on the Vulkan GPU: its VRAM as the switch shows it (an upload half sent included) against the
 * original run's before the op `i`, every pixel. Nothing is tolerated and nothing is written: what the design tolerates was
 * proven and put right at its own command (judge). */
static void exact_pixels(u32 seed, const char *how, u32 c1, u32 c2, u32 i) {
    const u16 *want, *got;
    char text[280];
    u32 p;

    CHECK(slot_of[i] >= 0 && gpu_select_mode() == GPU_SELECT_VULKAN);
    want = snaps[slot_of[i]];
    CHECK(memcmp(want, ref_now, sizeof(ref_now)) == 0);     /* the two records of the original run agree */
    got = gpu_select_vram();
    CHECK(gpu_select_mode() == GPU_SELECT_VULKAN);
    n_compared++;
    for (p = 0; p < PIXELS; p++) {
        if (got[p] != want[p]) {
            snprintf(text, sizeof(text), "before op %u the Vulkan GPU's pixel (%u, %u) is 0x%04X, the original's is 0x%04X, and no "
                     "command the design tolerates a difference for has drawn since the last proof", i, p % 1024u, p / 1024u,
                     (unsigned)got[p], (unsigned)want[p]);
            picture(got, want, p % 1024u, p / 1024u, 0);
            stream_fail(seed, how, c1, c2, text);
        }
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

/* the negative control's wrong pixels, in the Vulkan VRAM only, right after the op `i` and before anything looks at it */
static void spoil_after(u32 i) {
    u16 wrong;
    u32 p;

    if (spoil.kind == SPOIL_NONE || ops[i].kind != OP_GP0 || ops[i].at != spoil.word) {
        return;
    }
    for (p = 0; p < PIXELS && ref_now[p] == ref_before[p]; p++) {      /* the first pixel the command changed */
    }
    switch (spoil.kind) {
    case SPOIL_UNDRAW:      /* the command is missing: the picture before it */
        CHECK(vkback_write(0, 0, 1024, 512, ref_before) == 1);
        break;
    case SPOIL_FAR:         /* 16 steps away in every channel, on a pixel it drew */
    case SPOIL_MASK:        /* the mask bit of a pixel it drew */
        CHECK(p < PIXELS);
        wrong = ref_now[p] ^ (spoil.kind == SPOIL_FAR ? 0x4210u : 0x8000u);
        CHECK(vkback_write(p % 1024u, p / 1024u, 1, 1, &wrong) == 1);
        break;
    case SPOIL_BESIDE:      /* one step of red on (119, 109): inside the triangle's box, outside the triangle */
        wrong = ref_now[109u * 1024u + 119u] ^ 1u;
        CHECK(vkback_write(119, 109, 1, 1, &wrong) == 1);
        break;
    default:                /* a pixel no command of the stream reaches */
        wrong = 0x7C1F;
        CHECK(ref_now[400u * 1024u + 500u] != wrong && vkback_write(500, 400, 1, 1, &wrong) == 1);
        break;
    }
    printf("gpuselect: control: the Vulkan VRAM made wrong after op %u\n", i);
}

/* One op of a changed run; `watch`: the Vulkan GPU draws it. A command that is not drawn to the bit is alone in its op (isolate):
 * the Vulkan VRAM is proven equal before it and judged after it. */
static void step(u32 seed, const char *how, u32 c1, u32 c2, u32 i, int watch) {
    GpuSoftState before;
    int cls = watch ? judged[i] : J_EXACT;

    if (watch && ops[i].kind == OP_GP1 && ((ops[i].word >> 24) & 0x3Fu) <= 0x01) {
        GpuSoftXfer up;

        gpu_soft_xfers(&up, NULL);
        n_cancelled += up.active && up.idx != 0;
    }
    if (cls != J_EXACT || (watch && spoil.kind != SPOIL_NONE)) {
        memcpy(ref_before, ref_now, sizeof(ref_before));
    }
    if (cls != J_EXACT) {
        if (!vk_equal) {
            exact_before(seed, how, c1, c2, i);
        }
        gpu_soft_state_get(&before);
        gpu_soft_env(&env_before);
    }
    check_op(seed, how, c1, c2, i, run_op(&ops[i]));
    delta_apply(i);
    if (watch) {
        spoil_after(i);
    }
    if (cls != J_EXACT) {
        judge(seed, how, c1, c2, i, cls, &before);
        vk_equal = 1;
    } else {
        vk_equal = 0;
    }
}

/* The stream in `ops`, cut before the pool words w1 and w2, run three times (the file comment, `streams`). */
static void stream_runs(u32 seed, u32 w1, u32 w2, u32 *half_up, u32 *half_rd) {
    GpuSoftXfer x[2];
    u32 c1, c2, i, slots = 0, at, len;

    (void)cut_at(w1);
    (void)cut_at(w2);
    isolate();
    c1 = cut_at(w1);        /* the ops that start there, whatever was split since */
    c2 = cut_at(w2);
    CHECK(ops[c1].at == w1 && ops[c2].at == w2 && c1 <= c2);

    /* 1: the original renderer, no change */
    gpu_select_reset();
    memset(ref_now, 0, sizeof(ref_now));
    d_n = 0;
    for (i = 0; i < n_ops; i++) {
        slot_of[i] = -1;
        if (i == c1 || i == c2 || ops[i].kind == OP_READ) {
            CHECK(slots < MAX_SNAPS);
            slot_of[i] = (int)slots;
            memcpy(snaps[slots++], gpu_soft_vram(), sizeof(snaps[0]));
        }
        if (i == c2) {
            gpu_soft_xfers(&x[0], &x[1]);
            *half_up += x[0].active != 0;
            *half_rd += x[1].active != 0;
        }
        judged[i] = first_inexact(&ops[i], &at, &len);
        CHECK(judged[i] == J_EXACT || (at == 0 && len == ops[i].n));     /* alone in its op */
        ref_ret[i] = run_op(&ops[i]);
        ref_sig[i] = signature();
        delta_record(i);
    }
    memcpy(ref_final, gpu_soft_vram(), sizeof(ref_final));

    /* 2: to Vulkan at the first cut, back by choice at the second */
    gpu_select_reset();
    memset(ref_now, 0, sizeof(ref_now));
    for (i = 0; i < n_ops; i++) {
        if (i == c1) {
            to_mode(GPU_SELECT_VULKAN, 0);
            vk_equal = 0;
        }
        if (i == c2) {
            exact_pixels(seed, "by choice", c1, c2, i);
            to_mode(GPU_SELECT_SOFT, 0);
            check_vram(seed, "by choice", c1, c2, gpu_soft_vram(), snaps[slot_of[i]], "at the change back");
        } else if (ops[i].kind == OP_READ && gpu_select_mode() == GPU_SELECT_VULKAN) {
            exact_pixels(seed, "by choice", c1, c2, i);
        }
        step(seed, "by choice", c1, c2, i, gpu_select_mode() == GPU_SELECT_VULKAN);
    }
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    check_vram(seed, "by choice", c1, c2, gpu_soft_vram(), ref_final, "at the end");

    /* 3: Vulkan from the start, a forced failure at the second cut: the software GPU draws what came since the last picture */
    gpu_select_reset();
    memset(ref_now, 0, sizeof(ref_now));
    to_mode(GPU_SELECT_VULKAN, 0);
    vk_equal = 0;
    for (i = 0; i < n_ops; i++) {
        if (i == c2) {
            vkback_inject_failure("forced (test)");
        } else if (i < c2 && (i == c1 || ops[i].kind == OP_READ)) {
            exact_pixels(seed, "by a forced failure", c1, c2, i);
        }
        step(seed, "by a forced failure", c1, c2, i, i < c2);
    }
    (void)gpu_select_vram();        /* a failure no call has met yet is met here */
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    check_vram(seed, "by a forced failure", c1, c2, gpu_soft_vram(), ref_final, "at the end");
    vkback_inject_failure(NULL);
}

/* what the strict comparison did, and every class's share against its limit */
static void strict_report(void) {
    u32 cmd, gap;

    printf("gpuselect: strict: commands not drawn to the bit, each alone in its call, the Vulkan VRAM proven equal before it and "
           "judged after it: %u Gouraud polygons, %u textured polygons, %u in a known gap (lines, dithering, the texture window); "
           "with a difference: %u, %u, %u\n", n_judged[J_GOURAUD], n_judged[J_TEXTURED], n_judged[J_GAP], n_with_diff[J_GOURAUD],
           n_with_diff[J_TEXTURED], n_with_diff[J_GAP]);
    printf("gpuselect: strict: pixels taken from the original run, each after its proof (coverage; distance and mask bit; the "
           "class's share): %u in Gouraud polygons, %u in textured polygons, %u in a known gap's own coverage; anywhere else: 0\n",
           n_taken[J_GOURAUD], n_taken[J_TEXTURED], n_taken[J_GAP]);
    printf("gpuselect: strict: whole-VRAM comparisons with nothing tolerated: %u before a change or a read, %u before a command "
           "that is not drawn to the bit\n", n_compared, n_before);
    printf("gpuselect: strict: textured rectangles (drawn to the bit), each alone in its call and compared after it with nothing "
           "tolerated: %u\n", n_judged[J_TEXRECT]);
    for (cmd = 0; cmd < 256; cmd++) {
        for (gap = 0; gap < 2; gap++) {
            const ClassRow *r = &class_rows[cmd][gap];

            if (r->differing != 0) {
                printf("gpuselect: strict: class %02Xh%s: commands=%u with_difference=%u touched=%llu differing=%llu permille=%.2f%s\n",
                       cmd, gap ? " (a known gap: not judged)" : "", r->commands, r->with_diff, r->touched, r->differing,
                       r->touched != 0 ? 1000.0 * (double)r->differing / (double)r->touched : 0.0,
                       gap ? "" : (cmd & 4u) ? " limit=30 plus 8 pixels" : " limit=15 plus 8 pixels");
            }
        }
    }
}

/* after a stream that failed in a survey: the renderers as a new stream expects them */
static void survey_recover(void) {
    vkback_inject_failure(NULL);
    if (gpu_select_mode() != GPU_SELECT_SOFT) {
        to_mode(GPU_SELECT_SOFT, 0);
    }
}

static u32 cut_kind[W_KINDS], half_up, half_rd;

/* the stream of `seed` and its two cuts: the second by turns inside an upload's data, inside a polyline, anywhere */
static void one_stream(u32 seed) {
    u32 w1, w2;

    make_stream(seed, 0);
    w2 = pick_word(seed % 4u == 1 ? W_DATA : seed % 4u == 2 ? W_POLYLINE : W_KINDS, 1);
    if (w2 == n_pool) {
        w2 = pick_word(W_KINDS, 1);
    }
    w1 = below(w2 + 1u);
    cut_kind[what[w2]]++;
    stream_runs(seed, w1, w2, &half_up, &half_rd);
}

static void case_streams(u32 first, u32 count) {
    static u32 seed;

    for (seed = first; seed < first + count; seed++) {
        if (setjmp(survey_jmp) != 0) {      /* a stream of a survey failed (stream_fail) */
            survey_recover();
            continue;
        }
        one_stream(seed);
    }
    printf("gpuselect: streams %u to %u: %u streams, each changed by choice and by a forced failure: %u differences\n", first,
           first + count - 1u, count, n_findings);
    printf("gpuselect: second cut: inside an upload's data %u, inside a polyline %u, inside another command %u, before a command %u; "
           "with an upload half sent %u, with a read half done %u\n", cut_kind[W_DATA], cut_kind[W_POLYLINE], cut_kind[W_INSIDE],
           cut_kind[W_START], half_up, half_rd);
    strict_report();
    printf("gpuselect: uploads cancelled in the middle by GP1(00h) or GP1(01h) on the Vulkan GPU: %u\n", n_cancelled);
    if (n_findings != 0) {
        printf("gpuselect: FAIL streams: %u streams failed (listed above)\n", n_findings);
        exit(1);
    }
}

/* ---- control: the strict comparison's negative controls -------------------------------------------------------------------- */

/* A stream by hand through the same three runs: a fill, a Gouraud triangle, a two-pixel copy that wraps at (1023, 20), a no-op; on
 * the Vulkan GPU from the first word to the last op. `none` passes. Each other name makes the Vulkan VRAM wrong in one way the
 * design does not allow, and must fail before a pixel is written over:
 *   missing    the triangle is not there (its pixels are far);
 *   share      a triangle one step from its background is not there: every pixel is near and covered, the share is not;
 *   far        one pixel the triangle drew is 16 steps away;
 *   mask       one pixel the triangle drew has the other mask bit;
 *   beside     a pixel inside the triangle's box and outside the triangle is one step away;
 *   wrap       after the wrapped copy, a pixel at (500, 400), which neither the copy nor the triangle reaches. */
static void case_control(const char *name) {
    static const char *const names[] = {"none", "missing", "far", "mask", "beside", "wrap", "share"};
    static const int kinds[] = {SPOIL_NONE, SPOIL_UNDRAW, SPOIL_FAR, SPOIL_MASK, SPOIL_BESIDE, SPOIL_ELSEWHERE, SPOIL_UNDRAW};
    u32 k, at, triangle, copy, last;
    int share;

    for (k = 0; k < sizeof(names) / sizeof(names[0]) && strcmp(name, names[k]) != 0; k++) {
    }
    if (k == sizeof(names) / sizeof(names[0])) {
        printf("gpuselect: control: no such control: %s\n", name);
        exit(2);
    }
    share = strcmp(name, "share") == 0;
    n_pool = n_ops = owed = n_reads = 0;
    at = n_pool;
    put(0xE1000000u | 0x0400u | TPF_15 | PAGE_A, W_START);
    put(0xE3000000u, W_START);
    put(0xE4000000u | (511u << 10) | 1023u, W_START);
    put(CMD(0x02, 0x808080), W_START);
    put(XY(0, 0), W_INSIDE);
    put(XY(320, 240), W_INSIDE);
    add_op(OP_GP0, at, n_pool - at, 0);
    triangle = at = n_pool;
    put(CMD(0x30, share ? 0x888888 : 0x0000FF), W_START);
    put(XY(10, 10), W_INSIDE);
    put(share ? 0x888888u : 0x00FF00u, W_INSIDE);
    put(XY(120, 30), W_INSIDE);
    put(share ? 0x888888u : 0xFF0000u, W_INSIDE);
    put(XY(40, 110), W_INSIDE);
    copy = n_pool;
    put(0x80000000u, W_START);
    put(XY(100, 300), W_INSIDE);
    put(XY(1023, 20), W_INSIDE);
    put(XY(2, 1), W_INSIDE);
    add_op(OP_GP0, at, n_pool - at, 0);         /* one call: isolate gives the triangle its own */
    last = at = n_pool;
    put(0x00000000u, W_START);
    add_op(OP_GP0, at, n_pool - at, 0);
    spoil.kind = kinds[k];
    spoil.word = kinds[k] == SPOIL_ELSEWHERE ? copy : triangle;
    stream_runs(0, 0, last, &half_up, &half_rd);
    strict_report();
    CHECK(n_judged[J_GOURAUD] == 2 && n_before == 2 && n_compared == 2);     /* the triangle was judged in both changed runs */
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

/* ---- feats (m7-shadowscope20a): what a row does not say: the semi-transparency mode, the mask bit, dithered lines, reads ------ */

#define FEATS_GREY CMD(0x02, 0x404040), XY(0, 0), XY(512, 256)

/* One run: shadow mode afresh with every frame compared (scope_begin), the words `pre`, then the calls of `calls` (each a count
 * and its words, ended by a count of 0), the report under the title `gpuselect: feats NAME`. `read`: a read's answer is
 * fetched. tests/test_pc_gpuselect.py holds what each report must say. */
static void feats_run(const char *name, const u32 *pre, u32 n_pre, const u32 *calls, int read) {
    scope_begin(pre, n_pre);
    while (calls[0] != 0) {
        (void)gpu_select_gp0(calls + 1, calls[0]);
        calls += 1 + calls[0];
    }
    if (read) {
        (void)gpu_select_gpuread();
    }
    GP0(0xE6000000u);
    printf("gpuselect: feats %s\n", name);
    (void)gpu_select_report(stdout);
    to_mode(GPU_SELECT_SOFT, 0);
}

static void case_feats(void) {
    static const u32 semi_pre[4][4] = {{0xE1000400u, FEATS_GREY}, {0xE1000420u, FEATS_GREY}, {0xE1000440u, FEATS_GREY},
                                       {0xE1000460u, FEATS_GREY}};
    static const char *const semi_name[4] = {"semi-0", "semi-1", "semi-2", "semi-3"};
    static const u32 tri[] = {4, CMD(0x22, 0x808080), XY(20, 20), XY(60, 20), XY(20, 60), 0};
    /* a textured semi-transparent triangle whose own page has mode 2 (014Ah), then one without texture in a call of its own:
     * the draw mode had mode 0, and holds the page's mode behind the first */
    static const u32 page[] = {7, CMD(0x26, 0x808080), XY(400, 20), UV(0, 0, 0), XY(464, 20), UV(64, 0, 0x014A), XY(400, 84), UV(0, 64, 0),
                               4, CMD(0x22, 0x808080), XY(20, 20), XY(60, 20), XY(20, 60), 0};
    static const u32 set_pre[] = {0xE1000400u, 0xE6000001u};
    static const u32 check_pre[] = {0xE1000400u, 0xE6000002u};
    static const u32 both_pre[] = {0xE1000400u, 0xE6000003u};
    static const u32 flat[] = {4, CMD(0x20, 0x808080), XY(20, 20), XY(60, 20), XY(20, 60), 0};
    static const u32 rect[] = {3, CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), 0};
    static const u32 upload[] = {4, 0xA0000000u, XY(30, 30), XY(2, 1), 0x12340421u, 0};
    static const u32 dither_pre[] = {0xE1000600u};
    static const u32 line[] = {3, CMD(0x40, 0x808080), XY(20, 20), XY(60, 45), 0};
    static const u32 none_pre[] = {0xE1000400u};
    static const u32 rd[] = {3, 0xC0000000u, XY(0, 0), XY(2, 1), 0};
    /* two commands in one call: the row is the first one's, the feature is the second one's */
    static const u32 two[] = {7, CMD(0x20, 0x808080), XY(20, 20), XY(60, 20), XY(20, 60), CMD(0x62, 0x808080), XY(100, 20), XY(16, 16), 0};
    /* a line behind a triangle in one call, as the game sends its lines (the Cardon scene): the call is charged to the triangle's
     * row, and the line is held by a compared call all the same */
    static const u32 behind[] = {7, CMD(0x20, 0x808080), XY(20, 20), XY(60, 20), XY(20, 60), CMD(0x40, 0x808080), XY(100, 20), XY(140, 45), 0};
    /* a line with no pixel inside the drawing area behind a rectangle: its call is compared, and nothing of the line was */
    static const u32 outside[] = {6, CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), CMD(0x40, 0x808080), XY(-300, -300), XY(-200, -250), 0};
    /* the same call with a drawing offset behind it that would bring the line inside: the offset is the next call's, and the walk
     * that books the call's commands goes by the state the call met (not the state behind it, which the switch holds by then) */
    static const u32 outside_then_offset[] = {7, CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), CMD(0x40, 0x808080), XY(-300, -300),
                                              XY(-200, -250), 0xE5000000u | 320u | 320u << 11, 0};
    static const u32 rect_line[] = {6, CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), CMD(0x40, 0x808080), XY(140, 20), XY(180, 45), 0};
    static const u32 rect_tri_out[] = {7, CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), CMD(0x22, 0x808080), XY(-300, -300), XY(-260, -300),
                                       XY(-300, -260), 0};
    static const u32 rect_tri_in[] = {7, CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), CMD(0x22, 0x808080), XY(140, 20), XY(180, 20),
                                      XY(140, 60), 0};
    /* the other order (the command without a pixel first, the rectangle behind it) and another mode */
    static const u32 line_out_rect[] = {6, CMD(0x40, 0x808080), XY(-300, -300), XY(-200, -250), CMD(0x60, 0x808080), XY(100, 20), XY(16, 16), 0};
    static const u32 tri_out_rect[] = {7, CMD(0x22, 0x808080), XY(-300, -300), XY(-260, -300), XY(-300, -260), CMD(0x60, 0x808080),
                                       XY(100, 20), XY(16, 16), 0};
    int k;

    for (k = 0; k < 4; k++) {
        feats_run(semi_name[k], semi_pre[k], 4, tri, 0);
    }
    feats_run("semi-page", semi_pre[0], 4, page, 0);
    feats_run("mask-set", set_pre, 2, flat, 0);
    feats_run("mask-check", check_pre, 2, rect, 0);
    feats_run("mask-upload", both_pre, 2, upload, 0);
    feats_run("dither-line", dither_pre, 1, line, 0);
    feats_run("line", none_pre, 1, line, 0);        /* without the dither bit: no feature at all */
    feats_run("read", none_pre, 1, rd, 1);
    feats_run("two", semi_pre[1], 4, two, 0);
    feats_run("line-behind", none_pre, 1, behind, 0);
    feats_run("line-outside", none_pre, 1, outside, 0);
    feats_run("line-outside-then-offset", none_pre, 1, outside_then_offset, 0);
    /* m7-shadowscope20afix1 (the review's finding 2): the same call under dithering: the dithered line has no pixel that was
     * compared, so its feature is seen and not judged; moved inside the drawing area it is judged. And a semi-transparent
     * triangle outside the area behind the rectangle, and inside */
    feats_run("dither-outside", dither_pre, 1, outside, 0);
    feats_run("dither-inside", dither_pre, 1, rect_line, 0);
    feats_run("semi-outside", semi_pre[1], 4, rect_tri_out, 0);
    feats_run("semi-inside", semi_pre[1], 4, rect_tri_in, 0);
    feats_run("dither-outside-first", dither_pre, 1, line_out_rect, 0);
    feats_run("semi-outside-first", semi_pre[1], 4, tri_out_rect, 0);
    feats_run("semi-3-outside", semi_pre[3], 4, rect_tri_out, 0);
    /* met only in a frame that is not compared: seen, and no verdict */
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 2);
    frame(0);                                   /* the switch's first frame: of every 2, not compared */
    set_env();
    GP0(0xE1000460u, 0xE6000001u);
    (void)gpu_select_gp0(tri + 1, 4);
    GP0(0xE6000000u);
    frame(1);
    GP0(CMD(0x02, 0x102030), XY(0, 0), XY(64, 64));
    printf("gpuselect: feats not-compared\n");
    (void)gpu_select_report(stdout);
    to_mode(GPU_SELECT_SOFT, 0);
}

/* ---- hunt (m7-shadowscope20a): one wrong pixel is never called equal, on random calls ------------------------------------------ */

enum { HUNT_KINDS = 9, HUNT_SEEDS = 240, HUNT_MOST = 3 };
static const char *const hunt_name[HUNT_KINDS] = {"20h", "60h", "40h", "30h", "64h", "24h", "22h", "48h", "50h"};

/* one random command of kind `k` written at `w`, the box of its corners to `box` (x, y, w, h); returns its words */
static u32 hunt_command(u32 k, u32 *w, u32 *box) {
    u32 x = rnd() % 400u, y = rnd() % 180u, a = 8u + rnd() % 52u, b = 8u + rnd() % 52u, c = rnd() & 0xFFFFFFu;

    box[0] = x;
    box[1] = y;
    box[2] = a;
    box[3] = b;
    switch (k) {
    case 0:
    case 6:
        w[0] = CMD(k == 0 ? 0x20 : 0x22, c);
        w[1] = XY(x, y);
        w[2] = XY(x + a, y);
        w[3] = XY(x, y + b);
        return 4;
    case 1:
        w[0] = CMD(0x60, c);
        w[1] = XY(x, y);
        w[2] = XY(a, b);
        return 3;
    case 2:
        w[0] = CMD(0x40, c);
        w[1] = XY(x, y);
        w[2] = XY(x + a - 1u, y + b - 1u);
        return 3;
    case 3:
        w[0] = CMD(0x30, c);
        w[1] = XY(x, y);
        w[2] = rnd() & 0xFFFFFFu;
        w[3] = XY(x + a, y);
        w[4] = rnd() & 0xFFFFFFu;
        w[5] = XY(x, y + b);
        return 6;
    case 4:
        w[0] = CMD(0x64, 0x808080);
        w[1] = XY(x, y);
        w[2] = UV(0, 0, 0);
        w[3] = XY(a, b);
        return 4;
    case 5:
        w[0] = CMD(0x24, 0x808080);
        w[1] = XY(x, y);
        w[2] = UV(0, 0, 0);
        w[3] = XY(x + a, y);
        w[4] = UV(a, 0, 0x010A);
        w[5] = XY(x, y + b);
        w[6] = UV(0, b, 0);
        return 7;
    case 7:
        w[0] = CMD(0x48, c);
        w[1] = XY(x, y);
        w[2] = XY(x + a - 1u, y);
        w[3] = XY(x + a - 1u, y + b - 1u);
        w[4] = 0x55555555u;
        return 5;
    default:
        w[0] = CMD(0x50, c);
        w[1] = XY(x, y);
        w[2] = rnd() & 0xFFFFFFu;
        w[3] = XY(x + a - 1u, y + b - 1u);
        return 4;
    }
}

/* The definition under test: a call with one wrong pixel of the Vulkan VRAM inside the box of one of its commands never ends
 * `inside the tolerance`, whatever the command's kind, its place in the call and the draw mode. The wrong pixel is one the second
 * draw cannot put right: the mask check is on for it, and the pixel carries the mask bit on the Vulkan side only (with the
 * software GPU's own colour, or with an arbitrary one). */
static void case_hunt(void) {
    FILE *quiet = fopen("/dev/null", "w");
    u32 seed, clean_inside = 0, called_inside = 0, at_head[HUNT_KINDS] = {0}, behind[HUNT_KINDS] = {0}, k;

    CHECK(quiet != NULL);
    for (seed = 1; seed <= HUNT_SEEDS; seed++) {
        u32 call[HUNT_MOST * 8], boxes[HUNT_MOST][4], kinds[HUNT_MOST], pre[2], n_pre = 1, n = 0, count, i, j, px, py;
        u16 soft, wrong;

        rnd_state = 0x9E3779B9u * seed;
        pre[0] = 0xE1000000u | 0x0400u | 0x010Au | (rnd() % 2u) * 0x0200u | (rnd() % 4u) << 5;
        if (rnd() % 3u == 0) {
            pre[n_pre++] = 0xE2000000u | 0x00421u;
        }
        count = 1u + rnd() % HUNT_MOST;
        for (i = 0; i < count; i++) {
            kinds[i] = rnd() % HUNT_KINDS;
            n += hunt_command(kinds[i], call + n, boxes[i]);
        }
        scope_begin(pre, n_pre);
        (void)gpu_select_gp0(call, n);
        clean_inside += gpu_select_report(quiet) == 0;
        j = rnd() % count;
        px = boxes[j][0] + rnd() % boxes[j][2];
        py = boxes[j][1] + rnd() % boxes[j][3];
        soft = gpu_soft_vram()[py * 1024u + px];
        CHECK((soft & 0x8000u) == 0);
        wrong = (rnd() & 1u) != 0 ? 0xFC1Fu : (u16)(soft | 0x8000u);
        CHECK(vkback_write(px, py, 1, 1, &wrong) == 1);
        GP0(0xE6000002u);
        (void)gpu_select_gp0(call, n);
        GP0(0xE6000000u);
        (j == 0 ? at_head : behind)[kinds[j]]++;
        if (gpu_select_report(quiet) == 0) {
            if (called_inside++ == 0) {
                printf("gpuselect: hunt: seed %u: a wrong pixel 0x%04X at (%u, %u), in the box of command %u of %u (%s), was called "
                       "inside the tolerance; draw mode %08X, %u word(s) before the call; the call:", seed, wrong, px, py, j + 1u,
                       count, hunt_name[kinds[j]], pre[0], n_pre);
                for (i = 0; i < n; i++) {
                    printf(" %08X", call[i]);
                }
                printf("\n");
            }
        }
        to_mode(GPU_SELECT_SOFT, 0);
    }
    for (k = 0; k < HUNT_KINDS; k++) {
        printf("gpuselect: hunt: kind %s: wrong pixel in its box %u times as the call's first command, %u times behind another\n",
               hunt_name[k], at_head[k], behind[k]);
    }
    printf("gpuselect: hunt: seeds=%u clean_inside=%u wrong_pixel_called_inside=%u\n", (u32)HUNT_SEEDS, clean_inside, called_inside);
    CHECK(fclose(quiet) == 0);
    CHECK(called_inside == 0);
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

/* (m7-shadowscope20afix1) A folded quad through shadow mode: the arena's semi-transparent 2Eh of frame 7615 word for word (three
 * of its vertex sums wrap under R14, so its two triangles lie over each other and the second is blended over the first), on a
 * made-up texture (the texel (u, v) is the palette entry 1 + (u + 4 v) % 15), a made-up palette with the semi-transparency bit
 * in every entry, and a grey ground. The two renderers differ in pixels of it, each within a texel in each triangle by itself:
 * the judge's pairs (gpu_select.c, judge) call them near, and the run is inside the tolerance. Without the pairs it is not (the
 * mutant `pairs-not-tried`). */
static void case_folded(void) {
    static const u32 env[] = {0xE1000400u, 0xE2000000u, 0xE3040000u, 0xE407BD3Fu, 0xE5080000u, 0xE6000000u};
    static const u32 quad[] = {0x2E808080u, 0x03050002u, 0x3EF4E0E0u, 0x02F20053u, 0x0045E0FFu, 0x034A0001u, 0x2E80FFE0u, 0x03320060u,
                               0x3EF4FFFFu};
    static u32 tex[3 + 200], clut[3 + 8];
    int wrap = gpu_soft_offset_wrap();
    GpuSelectStats st;
    u32 i, j;

    gpu_soft_set_offset_wrap(1);
    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    CHECK(gpu_soft_offset_wrap());
    frame(0);
    set_env();
    tex[0] = 0xA0000000u;
    tex[1] = XY(374, 216);      /* the page 5 at (320, 0), 4 bits a texel: u 216..255, v 216..255 */
    tex[2] = XY(10, 40);
    for (i = 0; i < 200; i++) {
        tex[3 + i] = 0;
        for (j = 0; j < 8; j++) {
            u32 u = 4 * (374 + (2 * i) % 10 - 320) + j, v = 216 + (2 * i) / 10;

            tex[3 + i] |= (1u + (u + 4 * v) % 15u) << (4 * j);
        }
    }
    clut[0] = 0xA0000000u;
    clut[1] = XY(832, 251);     /* the palette 3EF4h */
    clut[2] = XY(16, 1);
    for (i = 0; i < 16; i++) {
        u32 c = 0x8000u | (i % 13u) | (((3 * i) % 13u) << 5) | (((5 * i) % 13u) << 10);

        clut[3 + i / 2] = (i & 1u) ? clut[3 + i / 2] | (c << 16) : c;
    }
    (void)gpu_select_gp0(tex, 3 + 200);
    (void)gpu_select_gp0(clut, 3 + 8);
    GP0(CMD(0x02, 0xC8C8C8), XY(0, 256), XY(320, 240));
    (void)gpu_select_gp0(env, 6);
    (void)gpu_select_gp0(quad, 9);
    gpu_select_stats(&st);
    printf("gpuselect: folded: %u differing\n", st.pixels_differing);
    CHECK(st.pixels_differing != 0);    /* or the pairs were never asked */
    CHECK(gpu_select_report(stdout) == 0);
    to_mode(GPU_SELECT_SOFT, 0);
    gpu_soft_set_offset_wrap(wrap);
}

/* One pixel of what the switch reads back from the Vulkan GPU, planted between the drawing and the judge (the build wraps
 * vkback_read). Off unless a case sets it. */
static struct { int on; u32 x, y, seen; u16 colour; } plant;
int __real_vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out);
int __wrap_vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out);
int __wrap_vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    int ok = __real_vkback_read(x, y, w, h, out);

    if (ok && plant.on && plant.x >= x && plant.x - x < w && plant.y >= y && plant.y - y < h) {
        out[(plant.y - y) * w + plant.x - x] = plant.colour;
        plant.seen++;
    }
    return ok;
}

/* (m7-shadowscope20afix1) A folded quad whose u step is 2 through shadow mode: sub-city 1's semi-transparent 2Eh of frame 5916
 * word for word, under that frame's drawing area and offset (no sum wraps: the quad is a sliver seen from its edge, and its
 * second triangle runs 66 texels of u a pixel). The pixel (68, 120) lies on the edge both triangles share, half way between two
 * texels in each: a card once took u 80 in one triangle and 81 in the other. The renderer now decides a tie exactly (prim.frag, round_at), so
 * the quad is drawn alike first, and then again with that pixel planted. The made-up texture (the texel (u, v) is the palette entry 1 + (u + 5 v) % 15) gives each of the 15 texels
 * within the steps an entry of its own; the made-up palette (entry e, d = e - 8: after the command's colour red d*d % 8, green
 * d*d / 8, blue d + 7) makes the sum of two entries on the black ground name both. The judge's pairs within the steps call the
 * pixel near; the judge that gives pairs only to a quad whose steps are 1 does not (the mutant `pairs-only-at-step-1`). */
static void case_folded2(void) {
    static const u32 env[] = {0xE100042Eu, 0xE2000000u, 0xE3000000u, 0xE403BD3Fu, 0xE5000000u, 0xE6000000u};
    static const u32 quad[] = {0x2E483030u, 0x00740047u, 0x3D08455Au, 0x007D0041u, 0x002E5E5Du, 0x00730047u, 0x00004544u, 0x007C0042u,
                               0x00005E40u};
    static u32 tex[3 + 216], clut[3 + 8];
    GpuSelectStats st;
    u32 i, j;

    to_mode(GPU_SELECT_SOFT, 0);
    gpu_select_reset();
    to_mode(GPU_SELECT_SHADOW, 1);
    frame(0);
    set_env();
    tex[0] = 0xA0000000u;
    tex[1] = XY(910, 64);       /* the page Eh at (896, 0), 4 bits a texel: u 56..103, v 64..99 */
    tex[2] = XY(12, 36);
    for (i = 0; i < 216; i++) {
        tex[3 + i] = 0;
        for (j = 0; j < 8; j++) {
            u32 u = 4 * (910 + (2 * i) % 12 - 896) + j, v = 64 + (2 * i) / 12;

            tex[3 + i] |= (1u + (u + 5 * v) % 15u) << (4 * j);
        }
    }
    clut[0] = 0xA0000000u;
    clut[1] = XY(128, 244);     /* the palette 3D08h */
    clut[2] = XY(16, 1);
    for (i = 0; i < 16; i++) {
        u32 sq = (i > 8 ? i - 8 : 8 - i) * (i > 8 ? i - 8 : 8 - i);
        u32 c = i == 0 ? 0u : 0x8000u | (((sq % 8u) * 128u + 47u) / 48u) | ((((sq / 8u) * 128u + 47u) / 48u) << 5) |
                                  ((((i - 1u) * 128u + 71u) / 72u) << 10);

        clut[3 + i / 2] = (i & 1u) ? clut[3 + i / 2] | (c << 16) : c;
    }
    (void)gpu_select_gp0(tex, 3 + 216);
    (void)gpu_select_gp0(clut, 3 + 8);
    GP0(CMD(0x02, 0x000000), XY(0, 0), XY(320, 240));
    (void)gpu_select_gp0(env, 6);
    (void)gpu_select_gp0(quad, 9);
    gpu_select_stats(&st);
    i = st.pixels_differing;
    GP0(CMD(0x02, 0x000000), XY(0, 0), XY(320, 240));
    /* v 82 in both, u 81 (entry 12) over u 80 (entry 11): red 0 + 1, green 2 + 1, blue 11 + 10 */
    plant.x = 68, plant.y = 120, plant.colour = 0x8000u | 1u | 3u << 5 | 21u << 10, plant.seen = 0, plant.on = 1;
    (void)gpu_select_gp0(quad, 9);
    plant.on = 0;
    CHECK(plant.seen != 0);
    gpu_select_stats(&st);
    printf("gpuselect: folded2: %u differing as drawn, %u with the planted pixel\n", i, st.pixels_differing - i);
    CHECK(st.pixels_differing != i);    /* or the pairs were never asked */
    CHECK(gpu_select_report(stdout) == 0);
    to_mode(GPU_SELECT_SOFT, 0);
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
                 {"rects", case_rects}, {"feats", case_feats}, {"hunt", case_hunt}, {"unseen", case_unseen},
                 {"flicker", case_flicker}, {"folded", case_folded}, {"folded2", case_folded2}};
    size_t i;

    if (argc == 3 && strcmp(argv[1], "control") == 0) {
        case_control(argv[2]);
        printf("gpuselect: PASS control %s\n", argv[2]);
        return 0;
    }
    if (argc == 5 && strcmp(argv[1], "streams") == 0 && strcmp(argv[4], "survey") == 0) {
        survey = 1;
        argc = 4;
    }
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
           "glyphs-soft|late|sampled|errors|rects|feats|hunt|unseen|flicker|folded|folded2|streams FIRST COUNT [survey]|cuts FIRST COUNT|control NAME\n");
    return 2;
}
