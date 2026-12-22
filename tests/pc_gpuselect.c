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
 *
 * The scene holds only classes both renderers draw to the bit (fills, uploads, flat polygons, rectangles, textured rectangles,
 * semi-transparency, the mask settings): any difference is a failure. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "../src/pc/features/renderer_opt.h"
#include "../src/pc/gpu/gpu_classic.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/gpu_soft.h"
#include "../src/pc/gpu/vk/vk_backend.h"

#define PIXELS (1024u * 512u)
#define CHECK(c) do { if (!(c)) { printf("gpuselect: FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x, y) ((((u32)(y) & 0xFFFFu) << 16) | ((u32)(x) & 0xFFFFu))
#define CMD(code, rgb) (((u32)(code) << 24) | (u32)(rgb))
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
    const PcRendererRow *row = pc_renderer_row();

    pc_renderer_opt_args(&argc, argv);
    CHECK(argc == 4 && argv[1] == a1 && argv[2] == a2 && argv[3] == a5 && argv[4] == NULL);
    CHECK(pc_renderer_option() == PC_RENDERER_ORIGINAL && pc_renderer_active() == PC_RENDERER_ORIGINAL);
    CHECK(gpu_select_mode() == GPU_SELECT_SOFT);
    CHECK(strcmp(row->key, "graphics.renderer") == 0 && strcmp(row->label, "Renderer") == 0 && row->count == 2
          && strcmp(row->values[PC_RENDERER_ORIGINAL], "Original") == 0 && row->def == PC_RENDERER_ORIGINAL
          && row->disabled == pc_renderer_disabled);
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
    GP0(CMD(0x40, 0xFFFFFF), XY(0, 0), XY(5, 5));           /* a line: counted as a gap, not drawn */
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

int main(int argc, char **argv) {
    static const struct {
        const char *name;
        void (*run)(void);
    } cases[] = {{"soft", case_soft}, {"no-vulkan", case_no_vulkan}, {"args", case_args}, {"vulkan", case_vulkan},
                 {"switch", case_switch}, {"shadow", case_shadow}, {"fallback", case_fallback}, {"cannot", case_cannot}};
    size_t i;

    for (i = 0; argc == 2 && i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (strcmp(argv[1], cases[i].name) == 0) {
            cases[i].run();
            printf("gpuselect: PASS %s\n", argv[1]);
            return 0;
        }
    }
    printf("usage: pc_gpuselect soft|no-vulkan|args|vulkan|switch|shadow|fallback|cannot\n");
    return 2;
}
