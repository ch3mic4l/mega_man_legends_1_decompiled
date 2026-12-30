/* Test of the software GPU (`make pc-test`): src/pc/gpu/gpu_soft.c on small synthetic scenes. The expected values are
 * worked out by hand from psx-spx (the rules, then the pixels), not read back from the implementation: where a number
 * comes from a choice psx-spx leaves open (docs/pc-port/software-gpu.md, "Software GPU") the comment says so. No SDL3, no game
 * code. Prints the scene checksum and one summary line; exit 0 if every check passed, 1 otherwise. */
#ifdef _WIN32
#include "../win/child_test_win.h"
#endif
#include "psyq/libgpu.h"

#include "gpu_classic.h"
#include "gpu_soft.h"
#include "gpucap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "scenes.h"
#include "words.h"

#include <stdint.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "gpusoft.c:%d: FAILED: %s\n", line, what);
    }
}

/* ---- words and pixels --------------------------------------------------------------------------------------- */

static u32 px(u32 x, u32 y) {
    return gpu_soft_vram()[y * GPU_SOFT_VRAM_W + x];
}

static u32 count_in(u32 x, u32 y, u32 w, u32 h) {
    u32 n = 0, xx, yy;

    for (yy = y; yy < y + h; yy++) {
        for (xx = x; xx < x + w; xx++) {
            n += px(xx, yy) != 0;
        }
    }
    return n;
}

static u32 count_all(void) {
    return count_in(0, 0, GPU_SOFT_VRAM_W, GPU_SOFT_VRAM_H);
}

/* a clean GPU with the whole VRAM as the draw area */
static void setup(void) {
    gpu_soft_reset();
    GP0(E3(0, 0));
    GP0(E4(1023, 511));
}

static GpuSoftStats stats(void) {
    GpuSoftStats s;

    gpu_soft_stats(&s);
    return s;
}

/* a row of pixels equals the expected values */
static int row_is(u32 x, u32 y, const u32 *want, u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        if (px(x + i, y) != want[i]) {
            return 0;
        }
    }
    return 1;
}

/* ---- GP1, the status, GPU info ------------------------------------------------------------------------------ */

static void test_gp1_and_status(void) {
    GpuSoftDisplay d;

    gpu_soft_reset();
    /* psx-spx, GP1(00h): "Accordingly, GP1.read becomes 14802000h" */
    CHECK(gpu_soft_status() == 0x14802000u);
    gpu_soft_display(&d);
    CHECK(d.display_off == 1 && d.dma_dir == 0 && d.irq == 0 && d.start_x == 0 && d.start_y == 0);
    CHECK(d.hrange_x1 == 0x200 && d.hrange_x2 == 0xC00 && d.vrange_y1 == 0x10 && d.vrange_y2 == 0x100 && d.mode == 0);

    /* GP1(10h): the values of a v2 GPU */
    gpu_soft_gp1(0x10000007u);
    CHECK(gpu_soft_gpuread() == 2);
    gpu_soft_gp1(0x10000008u);
    CHECK(gpu_soft_gpuread() == 0);
    GP0(0xE2012345u);
    gpu_soft_gp1(0x10000002u);
    CHECK(gpu_soft_gpuread() == 0x12345);               /* texture window: 20 bits */
    GP0(E3(5, 7));
    gpu_soft_gp1(0x10000003u);
    CHECK(gpu_soft_gpuread() == 0x1C05);                /* x | y << 10 */
    GP0(E4(0x3FF, 0x1FF));
    gpu_soft_gp1(0x10000004u);
    CHECK(gpu_soft_gpuread() == 0x7FFFF);
    GP0(E5(-3, 2));
    gpu_soft_gp1(0x10000005u);
    CHECK(gpu_soft_gpuread() == 0x17FD);                /* 22 bits: x 7FDh, y 2 << 11 */
    gpu_soft_gp1(0x10000000u);                          /* "returns nothing": the latch stays */
    CHECK(gpu_soft_gpuread() == 0x17FD);
    gpu_soft_gp1(0x10000013u);                          /* 13h mirrors 03h */
    CHECK(gpu_soft_gpuread() == 0x1C05);
    gpu_soft_gp1(0x50000007u);                          /* 50h mirrors 10h */
    CHECK(gpu_soft_gpuread() == 2);
    gpu_soft_gp1(0x1000000Fu);
    CHECK(gpu_soft_gpuread() == 2);                     /* 0Fh: nothing */

    /* GP1(00h) puts the environment back (VRAM stays) */
    setup();
    GP0(CMD(0x68, RGB(0xFF, 0xFF, 0xFF)), XY(3, 3));
    CHECK(px(3, 3) == GRAY5(31));
    gpu_soft_gp1(0);
    gpu_soft_gp1(0x10000003u);
    CHECK(gpu_soft_gpuread() == 0 && px(3, 3) == GRAY5(31));
    CHECK(gpu_soft_status() == 0x14802000u);

    /* the status follows GP0(E1h), GP0(E6h), GP1(03h/04h/08h): texture page x 3, y 1, ABR 2, 8-bit colours, dither,
     * drawing to display on; mask set and check; display on; DMA direction 2 (DREQ = 1); 320 wide, PAL, 24-bit,
     * interlaced (bit 13 reads 0 then) */
    gpu_soft_reset();
    GP0(E1(3 | 0x10 | (2 << 5) | (1 << 7) | 0x200 | 0x400));
    GP0(E6(3));
    gpu_soft_gp1(0x03000000u);
    gpu_soft_gp1(0x04000002u);
    gpu_soft_gp1(0x08000039u);
    CHECK(gpu_soft_status() == 0x56721ED3u);
    gpu_soft_gp1(0x03000001u);
    CHECK(gpu_soft_status() == 0x56F21ED3u);
    gpu_soft_gp1(0x04000003u);                          /* RFFL: DREQ follows bit 27, which is 0 */
    CHECK(gpu_soft_status() == (0x56F21ED3u & ~0x02000000u & ~0x40000000u) + 0x60000000u);
    gpu_soft_gp1(0x08000000u);                          /* interlace off again: bit 13 back */
    CHECK((gpu_soft_status() & 0x2000u) != 0);
    GP0(E1(0x800));                                     /* bit 11 shows in status bit 15 */
    CHECK((gpu_soft_status() & 0x8000u) != 0 && (gpu_soft_status() & 0x7FFu) == 0);

    gpu_soft_gp1(0x05000000u | (50u << 10) | 100u);
    gpu_soft_gp1(0x06000000u | (0xC60u << 12) | 0x260u);
    gpu_soft_gp1(0x07000000u | (0x100u << 10) | 0x10u);
    gpu_soft_display(&d);
    CHECK(d.start_x == 100 && d.start_y == 50 && d.hrange_x1 == 0x260 && d.hrange_x2 == 0xC60 && d.vrange_y1 == 0x10
          && d.vrange_y2 == 0x100);
    gpu_soft_gp1(0x08000080u);                          /* bit 7 (v1 flip) does nothing */
    gpu_soft_display(&d);
    CHECK(d.mode == 0);

    /* the IRQ: GP0(1Fh) sets bit 24, GP1(02h) clears it */
    gpu_soft_reset();
    GP0(0x1F000000u);
    CHECK((gpu_soft_status() & 0x01000000u) != 0 && stats().irqs == 1);
    gpu_soft_gp1(0x02000000u);
    CHECK((gpu_soft_status() & 0x01000000u) == 0);

    /* GP1 commands with no effect are counted */
    gpu_soft_reset();
    gpu_soft_gp1(0x09000001u);
    gpu_soft_gp1(0x0B000000u);
    gpu_soft_gp1(0x20000504u);
    gpu_soft_gp1(0x3F000000u);
    CHECK(stats().gp1_unknown == 4);
    gpu_soft_gp1(0x41000000u);                          /* 41h mirrors 01h: no count */
    CHECK(stats().gp1_unknown == 4);
}

/* ---- the decoder -------------------------------------------------------------------------------------------- */

/* psx-spx: the words of every GP0 command without its data phase, written out per class */
static u32 lit_len(u32 c) {
    u32 verts, per, extra;

    switch (c >> 5) {
    case 0:
        return c == 0x02 ? 3u : 1u;
    case 1: /* the command word carries vertex 0's colour: + a position per vertex, + a U/V per vertex if textured,
             * + a colour per vertex but the first if shaded */
        verts = (c & 8u) ? 4u : 3u;
        per = 1u + ((c & 4u) ? 1u : 0u);
        extra = (c & 0x10u) ? verts - 1u : 0u;
        return 1u + verts * per + extra;
    case 2:
        return (c & 0x10u) ? 4u : 3u;                   /* a single line; a polyline is built by the caller */
    case 3:
        return 2u + ((c & 4u) ? 1u : 0u) + (((c >> 3) & 3u) == 0 ? 1u : 0u);
    case 4:
        return 4u;
    case 5:
    case 6:
        return 3u;
    default:
        return 1u;
    }
}

static void test_decoder_lengths(void) {
    struct {
        u32 cmd, words;
    } literal[] = {
        {0x20, 4}, {0x24, 7}, {0x28, 5}, {0x2C, 9}, {0x30, 6}, {0x34, 9}, {0x38, 8}, {0x3C, 12}, {0x40, 3},
        {0x50, 4}, {0x60, 3}, {0x64, 4}, {0x68, 2}, {0x6C, 3}, {0x70, 2}, {0x74, 3}, {0x78, 2}, {0x7C, 3},
        {0x80, 4}, {0xA0, 3}, {0xC0, 3}, {0xE1, 1}, {0x02, 3},  {0x00, 1}, {0x1F, 1},
    };
    u32 i, c;
    GpuSoftStats s;
    u32 expected_ok = 1;

    for (i = 0; i < sizeof(literal) / sizeof(literal[0]); i++) {
        CHECK(lit_len(literal[i].cmd) == literal[i].words);
    }

    /* every command byte once, with its exact words and the sentinel GP0(E1h) after it: a length that is too short
     * leaves a filler word that decodes as a command of its own (3 executed), one that is too long eats the
     * sentinel (1 executed or an overrun) */
    gpu_soft_reset();
    for (c = 0; c < 256; c++) {
        u32 buf[16];
        u32 n = 0;
        u32 executed;

        memset(buf, 0, sizeof(buf));
        buf[0] = c << 24;
        if (c >= 0xA0 && c <= 0xBF) {
            buf[2] = WH(2, 1);
            buf[3] = 0xAAAABBBBu;
            n = 4;                                      /* header + one data word */
        } else if (c >= 0x80 && c <= 0x9F) {
            buf[3] = WH(1, 1);
            n = 4;
        } else if (c >= 0xC0 && c <= 0xDF) {
            buf[2] = WH(1, 1);
            n = 3;
        } else if ((c >> 5) == 2 && (c & 8u)) {
            n = (c & 0x10u) ? 5u : 4u;                  /* v0, [c1,] v1, terminator */
            buf[n - 1] = TERM;
        } else {
            n = lit_len(c);
        }
        buf[n] = E1(0);
        executed = gp0n(buf, n + 1);
        if (executed != 2 || gpu_soft_xfer_pending()) {
            expected_ok = 0;
            fprintf(stderr, "gpusoft.c: command %02X: %u commands executed, want 2\n", c, executed);
        }
        gpu_soft_gp1(0x01000000u);                      /* a C0h read stays pending: clear it */
    }
    CHECK(expected_ok);
    s = stats();
    CHECK(s.commands == 512);                           /* 256 commands + 256 sentinels */
    CHECK(s.nops == 39);                                /* 00h 01h 04h..1Eh E0h E7h..EFh */
    CHECK(s.unknown == 17);                             /* 03h F0h..FFh */
    CHECK(s.irqs == 1 && s.fills == 1);
    CHECK(s.polygons == 32 && s.lines == 32 && s.rects == 32 && s.transfers == 96);
    CHECK(s.env == 6 + 256);                            /* E1h..E6h and the sentinels */
    CHECK(s.textured == 32);                            /* 16 textured polygons, 16 textured rectangles */
    CHECK(s.overrun == 0 && s.dropped_size == 0);
    CHECK(s.nops + s.unknown + s.irqs + s.fills + s.polygons + s.lines + s.rects + s.transfers + s.env == s.commands);

    /* a polyline ends at its terminator, which is checked from the third vertex on: two vertices then a terminator,
     * and a terminator-looking second vertex is a vertex */
    gpu_soft_reset();
    CHECK(GP0(0x48000000u, 0, 0, TERM, E1(0)) == 2);
    CHECK(GP0(0x58000000u, 0, 0, 0, TERM, E1(0)) == 2);
    CHECK(GP0(0x48000000u, 0, 0x50005000u, TERM, E1(0)) == 2);          /* v1 is 50005000h: still a vertex */
    CHECK(GP0(0x48000000u, 0, 0, 0, 0, 0, TERM, E1(0)) == 2);           /* five vertices */
    CHECK(GP0(0x58000000u, 0, 0, 0, 0, 0, 0, 0, TERM, E1(0)) == 2);     /* four shaded vertices */
    CHECK(GP0(0x4800FFFFu, 0, 0, 0x5FFF5FFFu, E1(0)) == 2);             /* the mask is F000F000h: this ends it */
    CHECK(stats().overrun == 0);

    /* a command in the middle of a call is decoded after the previous one's words, several to a call */
    gpu_soft_reset();
    CHECK(GP0(E1(0), E3(1, 1), E4(9, 9), E5(2, 2), E6(0), CMD(0x68, RGB(255, 255, 255)), XY(0, 0), 0x00000000u) == 7);
    CHECK(px(2, 2) == GRAY5(31) && px(1, 1) == 0 && stats().overrun == 0);
}

static void test_overrun(void) {
    u32 before;
    GpuSoftStats s;

    setup();
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(0, 0));       /* something in VRAM, to see it unchanged */
    before = gpu_soft_vram_hash();
    gpu_soft_stats_reset();
    /* each of these runs past the end of its call: counted, skipped, nothing drawn, nothing read past the buffer */
    CHECK(GP0(CMD(0x28, RGB(255, 255, 255)), XY(1, 1), XY(9, 1), XY(1, 9)) == 0);         /* quad: 4 of 5 words */
    CHECK(GP0(CMD(0x30, RGB(255, 0, 0)), XY(1, 1), 0, XY(9, 1), 0) == 0);                /* shaded triangle: 5 of 6 */
    CHECK(GP0(CMD(0x60, RGB(255, 255, 255)), XY(1, 1)) == 0);                            /* variable rectangle */
    CHECK(GP0(CMD(0x02, RGB(255, 255, 255)), XY(0, 0)) == 0);                            /* fill */
    CHECK(GP0(0xA0000000u, XY(0, 0)) == 0 && !gpu_soft_xfer_pending());                   /* CPU->VRAM header */
    CHECK(GP0(GP0_VV, XY(0, 0), XY(8, 8)) == 0);                                    /* VRAM->VRAM */
    CHECK(GP0(0xC0000000u, XY(0, 0)) == 0);
    CHECK(GP0(CMD(0x48, RGB(255, 255, 255)), XY(1, 1), XY(9, 9)) == 0);                  /* polyline, no terminator */
    CHECK(GP0(CMD(0x48, RGB(255, 255, 255)), XY(1, 1), XY(9, 9), XY(20, 20)) == 0);
    CHECK(GP0(CMD(0x58, RGB(255, 255, 255)), XY(1, 1), 0, XY(9, 9), 0, XY(20, 20)) == 0);
    CHECK(GP0(CMD(0x40, RGB(255, 255, 255)), XY(1, 1)) == 0);
    CHECK(GP0(0u) == 1);                                                                 /* the word 0: a NOP, whole */
    s = stats();
    CHECK(s.overrun == 11);
    CHECK(gpu_soft_vram_hash() == before);
    /* a complete command first, the incomplete one after it: the first runs, the second is the overrun */
    gpu_soft_stats_reset();
    CHECK(GP0(CMD(0x68, RGB(255, 255, 255)), XY(5, 5), CMD(0x28, RGB(255, 255, 255)), XY(1, 1)) == 1);
    CHECK(px(5, 5) == GRAY5(31) && stats().overrun == 1 && stats().rects == 1 && stats().polygons == 0);
}

/* ---- fill --------------------------------------------------------------------------------------------------- */

static void test_fill(void) {
    u32 c = P5(31, 16, 1);       /* ff,80,08 >> 3 each; bit 15 clear */
    u32 x, y;

    setup();
    /* x 15h -> 10h, width 11h -> 20h, y 3, height 2 */
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0x15, 3), WH(0x11, 2));
    CHECK(c == 0x061F);
    CHECK(count_all() == 0x20 * 2);
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 0x40; x++) {
            u32 want = (x >= 0x10 && x < 0x30 && y >= 3 && y < 5) ? c : 0;

            if (px(x, y) != want) {
                CHECK(0);
            }
        }
    }
    /* rounding up: 3F1h is 400h (a whole row), 400h is 0 (nothing), 3F0h stays; height 0 and 200h are nothing */
    setup();
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0, 10), WH(0x3F1, 1));
    CHECK(count_in(0, 10, 1024, 1) == 1024 && count_all() == 1024);
    setup();
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0, 10), WH(0x400, 4));
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0, 10), WH(0x10, 0));
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0, 10), WH(0x10, 0x200));
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0, 10), WH(0, 4));
    CHECK(count_all() == 0);
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0, 10), WH(0x3F0, 1));
    CHECK(count_all() == 0x3F0);
    /* x wraps without carry into y; 511 rows are the most one fill covers: y 100h with 1FFh rows = 100h..1FFh and
     * 0..FEh, row FFh stays */
    setup();
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0x3F0, 0x100), WH(0x20, 0x1FF));
    CHECK(px(0x3F0, 0x100) == c && px(0x3FF, 0x1FF) == c && px(0, 0x100) == c && px(0xF, 0x100) == c);
    CHECK(px(0x3F0, 0) == c && px(0, 0xFE) == c && px(0x3FF, 0xFE) == c);
    CHECK(px(0x3F0, 0xFF) == 0 && px(0, 0xFF) == 0 && px(0x10, 0x100) == 0 && px(0x3EF, 0x100) == 0);
    CHECK(count_all() == 0x20 * 0x1FF);
    /* a fill is not clipped, offset or masked: area 1x1, offset (100,100), mask check on, pixel with bit 15 below */
    setup();
    GP0(E6(1));
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(0x10, 3));
    CHECK(px(0x10, 3) == 0xFFFF);
    GP0(E6(2), E3(0, 0), E4(1, 1), E5(100, 100));
    GP0(CMD(0x02, RGB(0xFF, 0x80, 0x08)), XY(0x10, 3), WH(0x10, 1));
    CHECK(px(0x10, 3) == c && px(0x1F, 3) == c && count_all() == 0x10);
}

/* ---- triangles and quads ------------------------------------------------------------------------------------ */

/* the number of drawn pixels of the hand-derived triangle (0,0) (4,0) (0,4): x + y < 4 */
static void test_triangles(void) {
    u32 x, y, n = 0;

    setup();
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(0, 0), XY(4, 0), XY(0, 4));
    for (y = 0; y < 6; y++) {
        for (x = 0; x < 6; x++) {
            u32 want = x + y < 4 ? GRAY5(31) : 0;

            CHECK(px(x, y) == want);
            n += px(x, y) != 0;
        }
    }
    CHECK(n == 10 && count_all() == 10);
    /* the hypotenuse x + y = 4 is a bottom/right edge, the top row y = 0 and the left column x = 0 are included */
    CHECK(px(3, 0) != 0 && px(4, 0) == 0 && px(0, 3) != 0 && px(0, 4) == 0 && px(2, 2) == 0 && px(2, 1) != 0);

    /* the vertex order does not matter (psx-spx): all six orders give the same pixels */
    {
        static const int order[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
        const u32 vx[3] = {XY(0, 0), XY(4, 0), XY(0, 4)};
        int o;

        for (o = 0; o < 6; o++) {
            setup();
            GP0(CMD(0x20, RGB(255, 255, 255)), vx[order[o][0]], vx[order[o][1]], vx[order[o][2]]);
            CHECK(count_all() == 10 && px(3, 0) != 0 && px(0, 3) != 0 && px(2, 2) == 0 && px(4, 0) == 0);
        }
    }
    /* a degenerate triangle (zero area) draws nothing */
    setup();
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(0, 0), XY(4, 4), XY(8, 8));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(3, 3), XY(3, 3), XY(3, 3));
    CHECK(count_all() == 0);

    /* two triangles that share the edge (8,0)-(0,8) cover the 8x8 square exactly once: B + F on black, F = 4 per
     * channel, so a doubled pixel would read 8 */
    setup();
    GP0(E1(E1_ABR(1)));
    GP0(CMD(0x22, RGB(0x20, 0x20, 0x20)), XY(0, 0), XY(8, 0), XY(0, 8));
    GP0(CMD(0x22, RGB(0x20, 0x20, 0x20)), XY(8, 0), XY(0, 8), XY(8, 8));
    CHECK(count_all() == 64);
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            CHECK(px(x, y) == GRAY5(4));
        }
    }
    CHECK(px(8, 0) == 0 && px(0, 8) == 0 && px(4, 4) == GRAY5(4));
}

static void test_quads(void) {
    u32 x, y;
    static const u32 diamond_a[4] = {XY(4, 0), XY(8, 4), XY(0, 4), XY(4, 8)};
    static const u32 diamond_b[4] = {XY(4, 0), XY(0, 4), XY(8, 4), XY(4, 8)};
    int variant;

    /* an axis-aligned quad: the rectangle [2,6) x [2,5), 12 pixels */
    setup();
    GP0(CMD(0x28, RGB(255, 255, 255)), XY(2, 2), XY(6, 2), XY(2, 5), XY(6, 5));
    CHECK(count_all() == 12 && count_in(2, 2, 4, 3) == 12);
    CHECK(px(2, 2) != 0 && px(5, 4) != 0 && px(6, 2) == 0 && px(2, 5) == 0);

    /* the diamond (4,0) (0,4) (8,4) (4,8) in either vertex order, hand-derived with the top-left rule: a pixel is in
     * if strictly inside or on the upper-left or lower-left edge; (4,0), (8,4) and (4,8) are out. Rows:
     * y=1: x 3..4, y=2: 2..5, y=3: 1..6, y=4: 0..7, y=5: 1..6, y=6: 2..5, y=7: 3..4; 32 pixels */
    for (variant = 0; variant < 2; variant++) {
        const u32 *d = variant == 0 ? diamond_a : diamond_b;

        setup();
        GP0(E1(E1_ABR(1)));
        GP0(CMD(0x2A, RGB(0x20, 0x20, 0x20)), d[0], d[1], d[2], d[3]);   /* B + F on black: a double pixel reads 8 */
        CHECK(count_all() == 32);
        for (y = 0; y < 10; y++) {
            u32 lo = y >= 1 && y <= 4 ? 4 - y : y - 4;
            u32 hi = y >= 1 && y <= 4 ? 3 + y : 11 - y;

            for (x = 0; x < 10; x++) {
                int in = y >= 1 && y <= 7 && x >= lo && x <= hi;

                CHECK(px(x, y) == (in ? GRAY5(4) : 0u));
            }
        }
    }
}

/* ---- Gouraud and dithering ---------------------------------------------------------------------------------- */

static void test_gouraud(void) {
    /* the quad (0,0) (8,0) (0,4) (8,4) with grey 00 on the left and F8 on the right is the plane c = 31 * x, exact in
     * integers on both triangles */
    static const u32 plain[8] = {GRAY5(0), GRAY5(3), GRAY5(7), GRAY5(11), GRAY5(15), GRAY5(19), GRAY5(23), GRAY5(27)};
    /* with dithering: (31x + offset) / 8 with psx-spx's matrix; rows 0..3 worked out by hand */
    static const u32 dith0[8] = {GRAY5(0), GRAY5(3), GRAY5(7), GRAY5(11), GRAY5(15), GRAY5(19), GRAY5(22), GRAY5(27)};
    static const u32 dith1[8] = {GRAY5(0), GRAY5(3), GRAY5(8), GRAY5(11), GRAY5(15), GRAY5(19), GRAY5(23), GRAY5(27)};
    static const u32 dith2[8] = {GRAY5(0), GRAY5(4), GRAY5(7), GRAY5(11), GRAY5(15), GRAY5(19), GRAY5(22), GRAY5(27)};
    static const u32 dith3[8] = {GRAY5(0), GRAY5(3), GRAY5(8), GRAY5(11), GRAY5(15), GRAY5(19), GRAY5(23), GRAY5(26)};
    u32 y;
    int d;

    for (d = 0; d < 2; d++) {
        setup();
        if (d) {
            GP0(E1(E1_DITHER));
        }
        GP0(CMD(0x38, RGB(0, 0, 0)), XY(0, 0), RGB(0xF8, 0xF8, 0xF8), XY(8, 0), RGB(0, 0, 0), XY(0, 4),
            RGB(0xF8, 0xF8, 0xF8), XY(8, 4));
        CHECK(count_all() == 7 * 4);                        /* column 0 is black: value 0, not counted */
        for (y = 0; y < 4; y++) {
            static const u32 *const rows[2][4] = {{plain, plain, plain, plain}, {dith0, dith1, dith2, dith3}};

            CHECK(row_is(0, y, rows[d][y], 8));
        }
        CHECK(px(8, 0) == 0 && px(0, 4) == 0 && px(7, 3) != 0 && px(8, 3) == 0);
    }

    /* a triangle with a different ramp per channel: red at (0,0), green at (8,0), blue at (0,8). At a vertex the
     * pixel is the vertex colour; on an edge midpoint two channels at half; at (2,2) the weights are 1/2, 1/4, 1/4 */
    setup();
    GP0(CMD(0x30, RGB(0xF8, 0, 0)), XY(0, 0), RGB(0, 0xF8, 0), XY(8, 0), RGB(0, 0, 0xF8), XY(0, 8));
    CHECK(px(0, 0) == P5(31, 0, 0));
    CHECK(px(4, 0) == P5(15, 15, 0));
    CHECK(px(0, 4) == P5(15, 0, 15));
    CHECK(px(2, 2) == P5(15, 7, 7));

    /* flat polygons and rectangles are not dithered even with the dither bit on: colour 07h would become 1 at the
     * +1..+3 positions; lines are, flat or shaded (psx-spx, "24bit RGB to 15bit RGB Dithering") */
    setup();
    GP0(E1(E1_DITHER));
    GP0(CMD(0x20, RGB(7, 7, 7)), XY(0, 0), XY(8, 0), XY(0, 8));
    GP0(CMD(0x60, RGB(7, 7, 7)), XY(20, 20), WH(8, 8));
    CHECK(count_all() == 0);
    GP0(CMD(0x40, RGB(7, 7, 7)), XY(0, 20), XY(7, 20));
    {
        const u32 want[8] = {0, 0, 0, GRAY5(1), 0, 0, 0, GRAY5(1)};     /* row 0 offsets -4 0 -3 +1: only +1 carries */

        CHECK(row_is(0, 20, want, 8));
    }
    GP0(CMD(0x40, RGB(7, 7, 7)), XY(0, 21), XY(7, 21));                  /* row 1: +2 -2 +3 -1 */
    {
        const u32 want[8] = {GRAY5(1), 0, GRAY5(1), 0, GRAY5(1), 0, GRAY5(1), 0};

        CHECK(row_is(0, 21, want, 8));
    }
    /* dither saturates: 255 + 1 stays 31, 0 - 4 stays 0 */
    setup();
    GP0(E1(E1_DITHER));
    GP0(CMD(0x40, RGB(255, 0, 255)), XY(0, 0), XY(7, 0));
    CHECK(px(3, 0) == P5(31, 0, 31) && px(0, 0) == P5(31, 0, 31));
}

/* ---- semi-transparency, the mask bit ------------------------------------------------------------------------ */

static void test_semi_transparency(void) {
    u32 abr;
    /* back (16,16,16) (a fill of 80h), front (8,16,31) (40h 80h F8h), per psx-spx's formulas on 5-bit channels:
     *   0: B/2+F/2 = (12,16,23)   1: B+F = (24,31,31) clamped   2: B-F = (8,0,0) clamped   3: B+F/4 = (18,20,23) */
    static const u32 want[4] = {P5(12, 16, 23), P5(24, 31, 31), P5(8, 0, 0), P5(18, 20, 23)};

    for (abr = 0; abr < 4; abr++) {
        setup();
        GP0(CMD(0x02, RGB(0x80, 0x80, 0x80)), XY(0, 0), WH(16, 1));
        GP0(E1(E1_ABR(abr)));
        GP0(CMD(0x6A, RGB(0x40, 0x80, 0xF8)), XY(3, 0));        /* 1x1, semi-transparent */
        CHECK(px(3, 0) == want[abr]);
        GP0(CMD(0x68, RGB(0x40, 0x80, 0xF8)), XY(4, 0));        /* not semi-transparent: the front colour as is */
        CHECK(px(4, 0) == P5(8, 16, 31));
        CHECK(px(5, 0) == GRAY5(16));
        /* a triangle and a line go through the same stage; a rectangle of 2x2 */
        GP0(CMD(0x22, RGB(0x40, 0x80, 0xF8)), XY(6, 0), XY(8, 0), XY(6, 1));      /* pixels (6,0) (7,0) */
        CHECK(px(6, 0) == want[abr] && px(7, 0) == want[abr] && px(8, 0) == GRAY5(16));
        GP0(CMD(0x42, RGB(0x40, 0x80, 0xF8)), XY(9, 0), XY(10, 0));
        CHECK(px(9, 0) == want[abr] && px(10, 0) == want[abr] && px(11, 0) == GRAY5(16));
        GP0(CMD(0x62, RGB(0x40, 0x80, 0xF8)), XY(12, 0), WH(2, 1));
        CHECK(px(12, 0) == want[abr] && px(13, 0) == want[abr] && px(14, 0) == GRAY5(16));
    }
    /* drawing twice blends twice (mode 1 saturates at 31) */
    setup();
    GP0(E1(E1_ABR(1)));
    GP0(CMD(0x62, RGB(0x20, 0x20, 0x20)), XY(0, 0), WH(1, 1));
    GP0(CMD(0x62, RGB(0x20, 0x20, 0x20)), XY(0, 0), WH(1, 1));
    CHECK(px(0, 0) == GRAY5(8));
}

static void test_mask_bit(void) {
    setup();
    /* set mask while drawing: the pixel's bit 15 is 1 */
    GP0(E6(1));
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(1, 1));
    CHECK(px(1, 1) == 0xFFFFu);
    /* the fill ignores the mask settings and writes bit 15 = 0 */
    GP0(E6(2));
    GP0(CMD(0x02, RGB(0, 0, 0)), XY(0, 0), WH(16, 1));       /* row 0 only: leaves (1,1) */
    CHECK(px(1, 1) == 0xFFFFu);
    /* check mask before draw: a pixel with bit 15 is protected, one without is written (bit 15 stays 0) */
    GP0(CMD(0x68, RGB(255, 0, 0)), XY(1, 1));
    CHECK(px(1, 1) == 0xFFFFu);
    GP0(CMD(0x68, RGB(255, 0, 0)), XY(2, 1));
    CHECK(px(2, 1) == P5(31, 0, 0));
    /* the same for a triangle, a line and a rectangle larger than a pixel */
    GP0(CMD(0x60, RGB(0, 255, 0)), XY(0, 1), WH(4, 1));
    CHECK(px(0, 1) == P5(0, 31, 0) && px(1, 1) == 0xFFFFu && px(2, 1) == P5(0, 31, 0) && px(3, 1) == P5(0, 31, 0));
    GP0(CMD(0x40, RGB(0, 0, 255)), XY(0, 1), XY(3, 1));
    CHECK(px(1, 1) == 0xFFFFu && px(0, 1) == P5(0, 0, 31));
    /* CPU->VRAM and VRAM->VRAM obey the check, per halfword */
    GP0(0xA0000000u, XY(0, 5), WH(2, 1), 0x00020001u);
    GP0(0xA0000000u, XY(0, 1), WH(3, 1), 0x00020001u, 0x00000003u);       /* pixels 1, 2, 3 over (0..2, 1) */
    CHECK(px(0, 1) == 1 && px(1, 1) == 0xFFFFu && px(2, 1) == 3);
    GP0(GP0_VV, XY(0, 5), XY(0, 1), WH(2, 1));
    CHECK(px(0, 1) == 1 && px(1, 1) == 0xFFFFu);
    /* set mask on a transfer: bit 15 set on every halfword, also on one that came with it clear */
    GP0(E6(1));
    GP0(0xA0000000u, XY(0, 8), WH(2, 1), 0x12348001u);
    CHECK(px(0, 8) == 0x8001 && px(1, 8) == 0x9234);
    GP0(GP0_VV, XY(0, 8), XY(0, 9), WH(2, 1));
    CHECK(px(0, 9) == 0x8001 && px(1, 9) == 0x9234);
    /* neither flag: a transfer stores the halfwords as sent, bit 15 included */
    GP0(E6(0));
    GP0(0xA0000000u, XY(0, 10), WH(2, 1), 0x12348001u);
    CHECK(px(0, 10) == 0x8001 && px(1, 10) == 0x1234);
    /* draw-then-check with E6 = 3: a pixel drawn with the set bit is then protected in the same command stream */
    GP0(E6(3));
    GP0(CMD(0x68, RGB(255, 0, 0)), XY(20, 20));
    GP0(CMD(0x68, RGB(0, 255, 0)), XY(20, 20));
    CHECK(px(20, 20) == (0x8000u | P5(31, 0, 0)));
    /* semi-transparent blending reads the old pixel regardless of its mask bit when the check is off */
    GP0(E6(0), E1(E1_ABR(1)));
    GP0(CMD(0x6A, RGB(0x20, 0x20, 0x20)), XY(20, 20));
    CHECK(px(20, 20) == P5(31, 4, 4));
}

/* ---- draw to display area (E1h bit 10, DFE) ----------------------------------------------------------------- */

/* CHOICE: DFE is stored (GPUSTAT bit 10) and does not protect the display area: with the display enabled and a
 * drawing inside the displayed region, the VRAM writes are identical with DFE clear and set. */
static void draw_in_display(u32 e1, u32 *hash, u32 *status) {
    setup();
    gpu_soft_gp1(0x03000000u);                              /* display on */
    gpu_soft_gp1(0x05000000u);                              /* display area at (0, 0) */
    gpu_soft_gp1(0x08000001u);                              /* 320 x 240 */
    GP0(E1(e1));
    GP0(CMD(0x60, RGB(255, 0, 0)), XY(10, 10), WH(8, 4));   /* rectangle inside the display area */
    GP0(CMD(0x20, RGB(0, 255, 0)), XY(40, 40), XY(60, 40), XY(40, 60));
    GP0(CMD(0x40, RGB(0, 0, 255)), XY(100, 100), XY(150, 120));
    *hash = gpu_soft_vram_hash();
    *status = gpu_soft_status();
}

static void test_draw_to_display(void) {
    u32 h0, s0, h1, s1;

    draw_in_display(0, &h0, &s0);
    CHECK(count_in(10, 10, 8, 4) == 32 && px(10, 10) == P5(31, 0, 0));
    CHECK(px(41, 41) == P5(0, 31, 0) && px(150, 120) == P5(0, 0, 31));
    draw_in_display(0x400u, &h1, &s1);
    CHECK(h0 == h1);                                        /* identical VRAM */
    CHECK(count_in(10, 10, 8, 4) == 32 && px(41, 41) == P5(0, 31, 0) && px(150, 120) == P5(0, 0, 31));
    CHECK((s0 & 0x400u) == 0 && (s1 & 0x400u) == 0x400u);   /* GPUSTAT bit 10 follows DFE */
    CHECK((s0 & ~0x400u) == (s1 & ~0x400u));                /* and nothing else changes */
    GP0(E1(0));
    CHECK((gpu_soft_status() & 0x400u) == 0);
}

/* ---- draw area, offset, size limits ------------------------------------------------------------------------- */

static void test_area_offset_limits(void) {
    u32 x, y;

    /* the draw area is inclusive: (2,3)..(5,6) is 4 x 4 pixels of a 10 x 10 rectangle */
    setup();
    GP0(E3(2, 3), E4(5, 6));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(0, 0), WH(10, 10));
    CHECK(count_all() == 16 && count_in(2, 3, 4, 4) == 16);
    /* the same clipping for a triangle and a line */
    setup();
    GP0(E3(2, 3), E4(5, 6));
    GP0(CMD(0x28, RGB(255, 255, 255)), XY(0, 0), XY(10, 0), XY(0, 10), XY(10, 10));
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 20), XY(10, 20));
    CHECK(count_all() == 16 && count_in(2, 3, 4, 4) == 16);
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 4), XY(10, 4));
    CHECK(count_all() == 16);
    /* an empty area draws nothing */
    setup();
    GP0(E3(5, 5), E4(2, 2));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(0, 0), WH(10, 10));
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(3, 3));
    CHECK(count_all() == 0);
    /* a one-pixel area */
    GP0(E3(3, 3), E4(3, 3));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(0, 0), WH(10, 10));
    CHECK(count_all() == 1 && px(3, 3) != 0);
    /* the area clips to VRAM too: a area larger than VRAM's rows */
    setup();
    GP0(E4(1023, 1023));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(1020, 508), WH(10, 10));
    CHECK(count_all() == 4 * 4 && px(1023, 511) != 0);

    /* the drawing offset: (3,1) moves a 1x1 at (1,1) to (4,2); (-2,-1) moves one at (3,3) to (1,2) */
    setup();
    GP0(E5(3, 1));
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(1, 1));
    CHECK(count_all() == 1 && px(4, 2) != 0);
    GP0(E5(-2, -1));
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(3, 3));
    CHECK(count_all() == 2 && px(1, 2) != 0);
    /* offset on a triangle, a line, a rectangle, a polyline */
    setup();
    GP0(E5(10, 10));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(0, 0), XY(4, 0), XY(0, 4));
    CHECK(count_all() == 10 && px(10, 10) != 0 && px(13, 10) != 0 && px(14, 10) == 0);
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 20), XY(3, 20));
    CHECK(count_in(10, 30, 4, 1) == 4);
    GP0(CMD(0x48, RGB(255, 255, 255)), XY(0, 30), XY(2, 30), XY(2, 32), TERM);
    CHECK(count_in(10, 40, 3, 1) == 3 && count_in(12, 40, 1, 3) == 3);
    /* the offset is not applied to the fill */
    setup();
    GP0(E5(100, 100));
    GP0(CMD(0x02, RGB(255, 255, 255)), XY(0, 0), WH(16, 1));
    CHECK(count_in(0, 0, 16, 1) == 16 && count_all() == 16);
    /* vertex fields are 11 bits: the upper bits are ignored, 7FFh is -1 */
    setup();
    GP0(E5(3, 3));
    GP0(CMD(0x68, RGB(255, 255, 255)), 0xFFFFFFFFu);
    CHECK(count_all() == 1 && px(2, 2) != 0);
    setup();
    GP0(CMD(0x68, RGB(255, 255, 255)), 0x0BF80003u);        /* x = 3, y = 0x7F8 & ... : bits 11-15 and 27-31 ignored */
    CHECK(px(3, 0) == 0 && count_all() == 0);              /* y = (0x0BF8 & 0x7FF) = 0x3F8 = 1016: off VRAM */

    /* a coordinate field of -1024 against 1023 is further than the limit */
    /* (the offset is 500, not 600: R14 wraps vertex + offset to 11 bits, and 511 + 600 would wrap; every sum below stays in
     * -1024..1023, so the test still measures the size limit only) */
    setup();
    GP0(E5(500, 0));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(-512, 0), XY(512, 0), XY(0, 10));        /* dx = 1024: not drawn */
    CHECK(count_all() == 0 && stats().dropped_size == 1);
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(-512, 0), XY(511, 0), XY(0, 10));        /* dx = 1023: drawn */
    CHECK(px(500, 5) != 0 && stats().dropped_size == 1);
    setup();
    GP0(E5(100, 250));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(0, -256), XY(0, 256), XY(10, 0));        /* dy = 512: not drawn */
    CHECK(count_all() == 0 && stats().dropped_size == 1);
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(0, -255), XY(0, 256), XY(10, 0));        /* dy = 511: drawn */
    CHECK(px(101, 250) != 0 && stats().dropped_size == 1);
    /* the coordinates wrap in their field before the distance is taken: +1025 is -1023 */
    setup();
    GP0(E5(600, 0));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(1025, 0), XY(-1023, 0), XY(0, 10));       /* the same x: a flat sliver */
    CHECK(stats().dropped_size == 0);
    /* a quad: the edge between its first and last vertex is not compared. (-600,0) to (600,6) is 1200 apart. */
    setup();
    GP0(E3(0, 0), E4(7, 7));
    GP0(CMD(0x28, RGB(255, 255, 255)), XY(-600, 0), XY(0, 0), XY(0, 6), XY(600, 6));
    CHECK(stats().dropped_size == 0);
    /* second triangle (0,0) (0,6) (600,6): row y has x < 100 y, so rows 1..5 are full in the 8 wide area; (0,0) is on
     * a right edge */
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            CHECK((px(x, y) != 0) == (y >= 1 && y <= 5));
        }
    }
    /* the quad (-600,0) (-600,6) (-100,0) (600,6): the edge v1-v3 of the second triangle is 1200 wide, so the whole quad is
     * undrawn (psx-spx: the polygon is not rendered; Redux agrees, task gpuquad1), the first triangle (100,0) (100,6)
     * (600,0) at offset 700 included, and it is counted once */
    setup();
    GP0(E5(700, 0));
    GP0(CMD(0x28, RGB(255, 255, 255)), XY(-600, 0), XY(-600, 6), XY(-100, 0), XY(600, 6));
    CHECK(stats().dropped_size == 1 && count_all() == 0);
}

/* ---- lines -------------------------------------------------------------------------------------------------- */

static void test_lines(void) {
    u32 i;
    const u32 ramp[9] = {GRAY5(0), GRAY5(3), GRAY5(7), GRAY5(11), GRAY5(15), GRAY5(19), GRAY5(23), GRAY5(27), GRAY5(31)};

    /* both end pixels are drawn */
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(5, 0));
    CHECK(count_all() == 6 && count_in(0, 0, 6, 1) == 6);
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(2, 1), XY(2, 4));
    CHECK(count_all() == 4 && count_in(2, 1, 1, 4) == 4);
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(4, 4));
    CHECK(count_all() == 5);
    for (i = 0; i < 5; i++) {
        CHECK(px(i, i) != 0);
    }
    /* the shallow line (0,0)-(4,2): with the major-axis DDA and ties rounding up (the choice documented in
     * docs/pc-port.md): (0,0) (1,1) (2,1) (3,2) (4,2); drawn from the other end the same five pixels */
    for (i = 0; i < 2; i++) {
        setup();
        if (i == 0) {
            GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(4, 2));
        } else {
            GP0(CMD(0x40, RGB(255, 255, 255)), XY(4, 2), XY(0, 0));
        }
        CHECK(count_all() == 5 && px(0, 0) != 0 && px(1, 1) != 0 && px(2, 1) != 0 && px(3, 2) != 0 && px(4, 2) != 0);
    }
    /* two coincident vertices: one pixel in the first vertex's colour (psx-spx) */
    setup();
    GP0(CMD(0x50, RGB(0xF8, 0, 0)), XY(7, 7), RGB(0, 0, 0xF8), XY(7, 7));
    CHECK(count_all() == 1 && px(7, 7) == P5(31, 0, 0));
    setup();
    GP0(CMD(0x40, RGB(0, 0xF8, 0)), XY(7, 7), XY(7, 7));
    CHECK(count_all() == 1 && px(7, 7) == P5(0, 31, 0));
    /* a shaded line: grey 00 to F8 over 8 steps, 31 per step, the last pixel is the end colour */
    setup();
    GP0(CMD(0x50, RGB(0, 0, 0)), XY(0, 0), RGB(0xF8, 0xF8, 0xF8), XY(8, 0));
    CHECK(row_is(0, 0, ramp, 9) && px(9, 0) == 0);
    /* and a shaded one with its vertices the other way, right to left: R6 (copied from PCSX-Redux) draws every line from its
     * left vertex and keeps the first colour at that end, so the first colour F8 is now at x = 0 and the second, 00, at x = 8:
     * channel 248 + floor((0 - 248) * i / 8) = 248 - 31 i for i = 0..8, >> 3: 31, 27, 23, 19, 15, 11, 7, 3, 0 (before R6 the
     * colours followed the vertices and this row was the same as the one above) */
    setup();
    GP0(CMD(0x50, RGB(0xF8, 0xF8, 0xF8)), XY(8, 0), RGB(0, 0, 0), XY(0, 0));
    {
        const u32 rev[9] = {GRAY5(31), GRAY5(27), GRAY5(23), GRAY5(19), GRAY5(15), GRAY5(11), GRAY5(7), GRAY5(3), GRAY5(0)};

        CHECK(row_is(0, 0, rev, 9) && px(9, 0) == 0);
    }
    /* a polyline: (0,0) (4,0) (4,4): 5 + 4 pixels (the corner once) */
    setup();
    GP0(CMD(0x48, RGB(255, 255, 255)), XY(0, 0), XY(4, 0), XY(4, 4), TERM);
    CHECK(count_all() == 9 && count_in(0, 0, 5, 1) == 5 && count_in(4, 0, 1, 5) == 5);
    /* a shaded polyline: second segment from (8,0) grey F8 down to (8,8) grey 00 (in the colour word position the
     * terminator replaces); values worked out with the half-up rounding: 248, 217, ..., 124 at i=4, ..., 0 */
    setup();
    GP0(CMD(0x58, RGB(0, 0, 0)), XY(0, 0), RGB(0xF8, 0xF8, 0xF8), XY(8, 0), RGB(0, 0, 0), XY(8, 8), TERM);
    CHECK(px(8, 0) == GRAY5(31) && px(8, 1) == GRAY5(27) && px(8, 4) == GRAY5(15) && px(8, 8) == 0);
    CHECK(count_all() == 7 + 8);                        /* row 0 from x = 1, column 8 down to y = 7: (8,8) and (0,0) are 0 */
    /* a segment beyond the size limit is not drawn, the others of the polyline are; (0,0) (5,0) (5,512) */
    setup();
    GP0(CMD(0x48, RGB(255, 255, 255)), XY(0, 0), XY(5, 0), XY(5, 512), TERM);
    CHECK(count_all() == 6 && stats().dropped_size == 1);
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(0, 512));
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(-512, 0), XY(512, 0));
    CHECK(count_all() == 0 && stats().dropped_size == 2);
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(0, 511));
    CHECK(count_all() == 512 && px(0, 511) != 0);
}

/* ---- rectangles --------------------------------------------------------------------------------------------- */

static void test_rects(void) {
    setup();
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(10, 10));
    CHECK(count_all() == 1 && px(10, 10) != 0);
    setup();
    GP0(CMD(0x70, RGB(255, 255, 255)), XY(20, 30));
    CHECK(count_all() == 64 && count_in(20, 30, 8, 8) == 64);
    setup();
    GP0(CMD(0x78, RGB(255, 255, 255)), XY(40, 50));
    CHECK(count_all() == 256 && count_in(40, 50, 16, 16) == 256);
    /* variable: 5 x 3 */
    setup();
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(5, 3));
    CHECK(count_all() == 15 && count_in(100, 100, 5, 3) == 15);
    /* psx-spx: Xsiz AND 3FFh, Ysiz AND 1FFh, and a masked zero is nothing at all (400h, 200h, 0) */
    setup();
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(0x400, 2));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(0x800, 2));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(0, 2));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(4, 0x200));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(4, 0));
    CHECK(count_all() == 0);
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(100, 100), WH(0x401, 2));                 /* one column, not 1024 */
    CHECK(count_all() == 2 && count_in(100, 100, 1, 2) == 2);
    setup();
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(0, 0), WH(0x3FF, 1));                     /* 1023 wide */
    CHECK(count_all() == 1023);
    setup();
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(0, 0), WH(3, 0x201));                     /* 1 row: 201h & 1FFh */
    CHECK(count_all() == 3);
    /* clipped by VRAM and the draw area at the negative edge: 8x8 at (-4,-4) leaves 4x4 */
    setup();
    GP0(CMD(0x70, RGB(255, 255, 255)), XY(-4, -4));
    CHECK(count_all() == 16 && count_in(0, 0, 4, 4) == 16);
    /* a rectangle is not dithered and ignores Gouraud: a colour of 7 stays 0 (see test_gouraud) and a full colour is
     * the 5-bit colour */
    setup();
    GP0(CMD(0x68, RGB(0xFF, 0x80, 0x07)), XY(0, 0));
    CHECK(px(0, 0) == P5(31, 16, 0));
}

/* ---- transfers ---------------------------------------------------------------------------------------------- */

static void test_transfers(void) {
    u32 i;
    u16 out[12];
    u32 want[12];
    GpuSoftStats s;

    /* CPU->VRAM across both edges: a 4x3 image at (1022,510); x wraps within the row, y wraps (no carry) */
    setup();
    GP0(0xA0000000u, XY(1022, 510), WH(4, 3), 0x10011000u, 0x10031002u, 0x10051004u, 0x10071006u, 0x10091008u,
        0x100B100Au);
    for (i = 0; i < 12; i++) {
        u32 x = (1022 + i % 4) & 1023;
        u32 y = (510 + i / 4) & 511;

        CHECK(px(x, y) == 0x1000 + i);
    }
    CHECK(count_all() == 12);
    /* read back the same way: the C0 command through GPUREAD (two pixels a word, low first), and the direct call */
    CHECK(gpu_soft_read_vram(1022, 510, 4, 3, out) == 1);
    for (i = 0; i < 12; i++) {
        CHECK(out[i] == 0x1000 + i);
        want[i] = 0x1000 + i;
    }
    GP0(0xC0000000u, XY(1022, 510), WH(4, 3));
    CHECK((gpu_soft_status() & 0x08000000u) != 0);          /* bit 27: read data ready */
    for (i = 0; i < 6; i++) {
        CHECK(gpu_soft_gpuread() == (want[2 * i] | (want[2 * i + 1] << 16)));
        CHECK(((gpu_soft_status() & 0x08000000u) != 0) == (i < 5));
    }
    CHECK(gpu_soft_gpuread() == (want[10] | (want[11] << 16)));      /* after the last word: the latch stays */
    /* an odd pixel count: the last word's upper halfword is padding both ways */
    setup();
    CHECK(GP0(0xA0000000u, XY(10, 20), WH(3, 1), 0x00020001u, 0xDEAD0003u, E1(0)) == 2);
    CHECK(px(10, 20) == 1 && px(11, 20) == 2 && px(12, 20) == 3 && px(13, 20) == 0 && count_all() == 3);
    GP0(0xC0000000u, XY(10, 20), WH(3, 1));
    CHECK(gpu_soft_gpuread() == 0x00020001u && gpu_soft_gpuread() == 0x00000003u);
    CHECK((gpu_soft_status() & 0x08000000u) == 0);

    /* split data phase: header and one word in one call, the rest in the next, then a command in the same call */
    setup();
    CHECK(GP0(0xA0000000u, XY(0, 0), WH(4, 2), 0x00020001u) == 1 && gpu_soft_xfer_pending());
    CHECK(GP0(0x00040003u, 0x00060005u) == 0 && gpu_soft_xfer_pending());
    CHECK(GP0(0x00080007u, CMD(0x68, RGB(255, 255, 255)), XY(9, 9)) == 1 && !gpu_soft_xfer_pending());
    CHECK(px(0, 0) == 1 && px(3, 0) == 4 && px(0, 1) == 5 && px(3, 1) == 8 && px(9, 9) == GRAY5(31));
    /* while a transfer waits the words are data, even ones that look like commands */
    setup();
    GP0(0xA0000000u, XY(0, 0), WH(2, 1));
    GP0(CMD(0x68, RGB(255, 255, 255)));
    CHECK(!gpu_soft_xfer_pending() && stats().rects == 0 && px(0, 0) == 0xFFFFu && px(1, 0) == 0x68FFu);
    /* GP1(01h) cancels a pending transfer */
    setup();
    GP0(0xA0000000u, XY(0, 0), WH(1024, 512));              /* raw size 400h x 200h: 1024 x 512, 262144 words */
    CHECK(gpu_soft_xfer_pending());
    gpu_soft_gp1(0x01000000u);
    CHECK(!gpu_soft_xfer_pending());
    GP0(CMD(0x68, RGB(255, 255, 255)), XY(1, 1));
    CHECK(px(1, 1) == GRAY5(31));
    /* sizes: 0 is the maximum, and the field wraps (psx-spx, "Masking for COPY Commands parameters") */
    GP0(0xA0000000u, XY(0, 0), 0u);
    CHECK(gpu_soft_xfer_pending());
    gpu_soft_gp1(0x01000000u);
    GP0(0xA0000000u, XY(0, 0), WH(0x401, 0x201), 0x00000077u);   /* 1 x 1: one data word */
    CHECK(!gpu_soft_xfer_pending() && px(0, 0) == 0x77);
    GP0(0xA0000000u, XY(0, 0), WH(0x400, 0x200));
    CHECK(gpu_soft_xfer_pending());
    gpu_soft_gp1(0x01000000u);
    /* the position fields wrap too: x 400h is 0, y 200h is 0 */
    setup();
    GP0(0xA0000000u, XY(0x400, 0x200), WH(1, 1), 0x00000055u);
    CHECK(px(0, 0) == 0x55);
    /* the CPU->VRAM transfer ignores the draw area and the offset */
    setup();
    GP0(E3(5, 5), E4(6, 6), E5(50, 50));
    GP0(0xA0000000u, XY(1, 1), WH(1, 1), 0x00000066u);
    CHECK(px(1, 1) == 0x66);

    /* VRAM->VRAM, R4 (copied from PCSX-Redux; psx-spx does not say): forward, pixel by pixel, reading the live VRAM. The 4 pixels
     * A B C D at x = 0..3 copied to x = 1..4: x1 = A (from x0), x2 = the new x1 = A, x3 = A, x4 = A: A A A A A (before R4 the
     * source was read first and this gave A A B C D) */
    setup();
    GP0(0xA0000000u, XY(0, 0), WH(4, 1), 0x000B000Au, 0x000D000Cu);
    GP0(GP0_VV, XY(0, 0), XY(1, 0), WH(4, 1));
    CHECK(px(0, 0) == 0xA && px(1, 0) == 0xA && px(2, 0) == 0xA && px(3, 0) == 0xA && px(4, 0) == 0xA);
    /* the same down a column: 3 rows A B C at y = 0..2 copied one row down smear A into rows 1..3 */
    setup();
    GP0(0xA0000000u, XY(0, 0), WH(1, 1), 0x0000000Au);
    GP0(0xA0000000u, XY(0, 1), WH(1, 1), 0x0000000Bu);
    GP0(0xA0000000u, XY(0, 2), WH(1, 1), 0x0000000Cu);
    GP0(GP0_VV, XY(0, 0), XY(0, 1), WH(1, 3));
    CHECK(px(0, 0) == 0xA && px(0, 1) == 0xA && px(0, 2) == 0xA && px(0, 3) == 0xA);
    setup();
    GP0(0xA0000000u, XY(2, 0), WH(4, 1), 0x000B000Au, 0x000D000Cu);
    GP0(GP0_VV, XY(2, 0), XY(0, 0), WH(4, 1));
    CHECK(px(0, 0) == 0xA && px(1, 0) == 0xB && px(2, 0) == 0xC && px(3, 0) == 0xD && px(4, 0) == 0xC && px(5, 0) == 0xD);
    /* across the edges both ways: the 4x3 image above from (1022,510) to (1000,100), then to (1023,511) wrapping */
    setup();
    GP0(0xA0000000u, XY(1022, 510), WH(4, 3), 0x10011000u, 0x10031002u, 0x10051004u, 0x10071006u, 0x10091008u,
        0x100B100Au);
    GP0(GP0_VV, XY(1022, 510), XY(1000, 100), WH(4, 3));
    for (i = 0; i < 12; i++) {
        CHECK(px(1000 + i % 4, 100 + i / 4) == 0x1000 + i);
    }
    GP0(GP0_VV, XY(1000, 100), XY(1023, 511), WH(4, 3));
    CHECK(px(1023, 511) == 0x1000 && px(0, 511) == 0x1001 && px(2, 511) == 0x1003 && px(1023, 0) == 0x1004);
    /* size 0 is the full VRAM; not tested for time, but the sizes decode: 1 x 1 */
    gpu_soft_stats_reset();
    GP0(GP0_VV, XY(0, 0), XY(5, 5), WH(1, 1));
    s = stats();
    CHECK(s.transfers == 1);

    /* invalid arguments of the direct read */
    CHECK(gpu_soft_read_vram(0, 0, 0, 1, out) == 0 && gpu_soft_read_vram(0, 0, 1025, 1, out) == 0
          && gpu_soft_read_vram(0, 0, 1, 513, out) == 0 && gpu_soft_read_vram(1024, 0, 1, 1, out) == 0
          && gpu_soft_read_vram(0, 512, 1, 1, out) == 0);
}

/* ---- textures ----------------------------------------------------------------------------------------------- */

/* a halfword image into VRAM through the GP0(A0h) stream */
static void upload(u32 x, u32 y, u32 w, u32 h, const u16 *d) {
    u32 n = (w * h + 1) / 2;
    u32 *buf = malloc((size_t)(3 + n) * sizeof(u32));
    u32 i;

    buf[0] = 0xA0000000u;
    buf[1] = XY(x, y);
    buf[2] = WH(w, h);
    memset(buf + 3, 0, (size_t)n * sizeof(u32));
    for (i = 0; i < w * h; i++) {
        buf[3 + i / 2] |= (u32)d[i] << (16 * (i & 1u));
    }
    gp0n(buf, 3 + n);
    free(buf);
}

/* the 15-bit test texture: texel (u, v) = 2000h | v << 8 | u, 16 x 16, never 0000h */
static u16 tex_val(u32 u, u32 v) {
    return (u16)(0x2000u | (v << 8) | u);
}

static void upload_tex15(u32 x, u32 y) {
    u16 d[256];
    u32 u, v;

    for (v = 0; v < 16; v++) {
        for (u = 0; u < 16; u++) {
            d[v * 16 + u] = tex_val(u, v);
        }
    }
    upload(x, y, 16, 16, d);
}

/* 4-bit texels, a CLUT row, raw rectangle: psx-spx "Texture Bitmaps": four texels to a halfword, the first in the low
 * nibble; texel 0 of this CLUT is 0000h: transparent; entry 3 has the semi-transparency bit, entry 4 is bit 15 alone
 * (black, not transparent) */
static void test_tex_4bit(void) {
    const u16 clut[16] = {0x0000, 0x001F, 0x03E0, 0xFC00, 0x8000};   /* 31,0,0 / 0,31,0 / bit 15 + 0,0,31 */
    const u16 img[3] = {0x3210, 0x2104, 0x0000};                      /* texels 0 1 2 3 | 4 0 1 2 ; row 1: 0 0 0 0 */

    setup();
    upload(0, 100, 16, 1, clut);
    upload(64, 0, 2, 1, img);
    upload(64, 1, 1, 1, img + 2);
    GP0(E1PAGE(1, 0, 0, 0));
    GP0(CMD(0x65, 0), XY(10, 10), UV(0, 0, CLUT(0, 100)), WH(8, 2));
    {
        const u32 want[8] = {0, 0x001F, 0x03E0, 0xFC00, 0x8000, 0, 0x001F, 0x03E0};

        CHECK(row_is(10, 10, want, 8));                 /* bit 15 of an entry is kept in the pixel (opaque command) */
    }
    CHECK(count_in(10, 11, 8, 1) == 0);                 /* the second row is all texel 0: transparent */
    CHECK(count_in(10, 10, 8, 2) == 6);
    /* starting at u = 2: texels 2 3 4 0 */
    GP0(CMD(0x65, 0), XY(10, 20), UV(2, 0, CLUT(0, 100)), WH(4, 1));
    {
        const u32 want[4] = {0x03E0, 0xFC00, 0x8000, 0};

        CHECK(row_is(10, 20, want, 4));
    }
    /* a different CLUT row: the same texels through another palette (entry 1 = 7FFFh) */
    {
        const u16 clut2[16] = {0, 0x7FFF, 0x1111};

        upload(32, 101, 16, 1, clut2);
    }
    GP0(CMD(0x65, 0), XY(10, 30), UV(0, 0, CLUT(32, 101)), WH(3, 1));
    {
        const u32 want[3] = {0, 0x7FFF, 0x1111};

        CHECK(row_is(10, 30, want, 3));
    }
}

/* 8-bit texels: two to a halfword, the first in the low byte; a 256-entry CLUT */
static void test_tex_8bit(void) {
    u16 clut[256];
    const u16 img[4] = {0x0100, 0xFF02, 0x0007, 0x8010};              /* texels 0 1 2 FF 7 0 10 80 */
    u32 i;

    for (i = 0; i < 256; i++) {
        clut[i] = i == 0 ? 0 : (u16)(0x1000 + i);
    }
    setup();
    upload(16, 101, 256, 1, clut);
    upload(128, 0, 4, 1, img);
    GP0(E1PAGE(2, 0, 0, 1));
    GP0(CMD(0x65, 0), XY(30, 30), UV(0, 0, CLUT(16, 101)), WH(8, 1));
    {
        const u32 want[8] = {0, 0x1001, 0x1002, 0x10FF, 0x1007, 0, 0x1010, 0x1080};

        CHECK(row_is(30, 30, want, 8));
    }
    GP0(CMD(0x65, 0), XY(30, 40), UV(3, 0, CLUT(16, 101)), WH(3, 1));       /* the high byte of a halfword first */
    {
        const u32 want[3] = {0x10FF, 0x1007, 0};

        CHECK(row_is(30, 40, want, 3));
    }
    /* tp = 3 is reserved and acts as 15-bit (psx-spx): texel 0 of this row is the halfword 0100h */
    GP0(E1PAGE(2, 0, 0, 3));
    GP0(CMD(0x65, 0), XY(30, 50), UV(0, 0, 0), WH(2, 1));
    CHECK(px(30, 50) == 0x0100 && px(31, 50) == 0xFF02);
}

/* 15-bit texels: no CLUT; 0000h is transparent, 8000h is black and drawn; bit 15 is kept */
static void test_tex_15bit(void) {
    const u16 img[8] = {0x0000, 0x0001, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x1234, 0x4321};
    const u32 want[8] = {0, 0x0001, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x1234, 0x4321};

    setup();
    upload(192, 0, 8, 1, img);
    GP0(E1PAGE(3, 0, 0, 2));
    GP0(CMD(0x65, 0), XY(40, 40), UV(0, 0, 0), WH(8, 1));
    CHECK(row_is(40, 40, want, 8));
    /* "set mask while drawing" forces bit 15 on whatever the texel says */
    GP0(E6(1));
    GP0(CMD(0x65, 0), XY(40, 41), UV(0, 0, 0), WH(8, 1));
    CHECK(px(41, 41) == 0x8001 && px(42, 41) == 0xFFFF && px(40, 41) == 0);
    /* "check mask before draw": a pixel with bit 15 set is write-protected, also against a texel */
    GP0(E6(2));
    GP0(CMD(0x65, 0), XY(40, 41), UV(1, 0, 0), WH(2, 1));
    CHECK(px(41, 41) == 0x8001 && px(42, 41) == 0xFFFF);
    GP0(CMD(0x65, 0), XY(40, 42), UV(1, 0, 0), WH(1, 1));
    CHECK(px(40, 42) == 0x0001);
}

/* texel bit 15 chooses semi-transparency for a semi-transparent command (psx-spx, "Semi-transparency", "Texture
 * Bitmaps"); the mode comes from GP0(E1h) for a rectangle */
static void test_tex_semi(void) {
    const u16 img[4] = {0x8000 | (u16)P5(5, 5, 5), (u16)P5(5, 5, 5), 0x8000 | (u16)P5(31, 31, 31), 0x8000};

    setup();
    upload(192, 0, 4, 1, img);
    GP0(CMD(0x02, RGB(0x80, 0x80, 0x80)), XY(48, 48), WH(16, 16));       /* the back: (16,16,16) */
    GP0(E1PAGE(3, 0, 1, 2));                                              /* B + F */
    GP0(CMD(0x67, 0), XY(50, 50), UV(0, 0, 0), WH(4, 1));
    {
        const u32 want[4] = {0x8000 | P5(21, 21, 21), P5(5, 5, 5), 0xFFFF, 0x8000 | P5(16, 16, 16)};

        CHECK(row_is(50, 50, want, 4));                 /* bit 15 clear: written as it is; set: blended, bit kept */
    }
    /* the same texels with an opaque command: all written as they are */
    GP0(CMD(0x65, 0), XY(50, 51), UV(0, 0, 0), WH(4, 1));
    {
        const u32 want[4] = {0x8000 | P5(5, 5, 5), P5(5, 5, 5), 0xFFFF, 0x8000};

        CHECK(row_is(50, 51, want, 4));
    }
    /* B - F (mode 2) over the back (16,16,16): 16 - 5 = 11; 16 - 31 clamps at 0 */
    GP0(E1PAGE(3, 0, 2, 2));
    GP0(CMD(0x67, 0), XY(50, 52), UV(0, 0, 0), WH(3, 1));
    {
        const u32 want[3] = {0x8000 | P5(11, 11, 11), P5(5, 5, 5), 0x8000};

        CHECK(row_is(50, 52, want, 3));
    }
    /* B/2 + F/2 (mode 0), B + F/4 (mode 3) on the first texel: (16 + 5) >> 1 = 10, 16 + (5 >> 2) = 17 */
    GP0(E1PAGE(3, 0, 0, 2));
    GP0(CMD(0x67, 0), XY(50, 53), UV(0, 0, 0), WH(1, 1));
    GP0(E1PAGE(3, 0, 3, 2));
    GP0(CMD(0x67, 0), XY(51, 53), UV(0, 0, 0), WH(1, 1));
    CHECK(px(50, 53) == (0x8000 | P5(10, 10, 10)) && px(51, 53) == (0x8000 | P5(17, 17, 17)));
}

/* modulation: texel * colour / 128 per channel on 8-bit values (a 5-bit texel channel c is c << 3), saturating; a rectangle
 * is never dithered */
static void test_tex_modulate(void) {
    const u16 img[4] = {(u16)P5(16, 16, 16), (u16)P5(31, 31, 31), (u16)P5(10, 10, 10), (u16)P5(1, 2, 3)};

    setup();
    upload(192, 0, 4, 1, img);
    GP0(E1(PAGE(3, 0, 0, 2) | E1_DITHER));
    GP0(CMD(0x64, RGB(0x40, 0x80, 0xFF)), XY(60, 60), UV(0, 0, 0), WH(4, 1));
    {
        /* 128: (64, 128, 255) -> 8 16 31 | 248: 124 -> 15, 248 -> 31, 494 -> 255 -> 31 | 80: 40 -> 5, 80 -> 10,
         * 159 -> 19 | 8 16 24: 4 -> 0, 16 -> 2, 47 -> 5 */
        const u32 want[4] = {P5(8, 16, 31), P5(15, 31, 31), P5(5, 10, 19), P5(0, 2, 5)};

        CHECK(row_is(60, 60, want, 4));
    }
    /* a colour of 80h leaves the texels exactly as they are (also with dither on: rectangles are not dithered) */
    GP0(CMD(0x64, RGB(0x80, 0x80, 0x80)), XY(60, 61), UV(0, 0, 0), WH(4, 1));
    {
        const u32 want[4] = {(u32)img[0], (u32)img[1], (u32)img[2], (u32)img[3]};

        CHECK(row_is(60, 61, want, 4));
    }
    /* brighter than 80h brightens and saturates: texel (16,16,16) = 128 with 0xC0: 192 -> 24; (31..) 248 * 192 >> 7 = 372 -> 31 */
    GP0(CMD(0x64, RGB(0xC0, 0xC0, 0xC0)), XY(60, 62), UV(0, 0, 0), WH(2, 1));
    CHECK(px(60, 62) == GRAY5(24) && px(61, 62) == GRAY5(31));
    /* a colour of 0 gives black: written (the texel is not transparent) */
    {
        const u16 fill = 0x7FFF;

        upload(60, 63, 1, 1, &fill);
    }
    GP0(CMD(0x64, 0), XY(60, 63), UV(0, 0, 0), WH(1, 1));
    CHECK(px(60, 63) == 0 && count_in(60, 63, 4, 1) == 0 && stats().textured > 0);
    /* and a raw texel ignores the colour */
    GP0(CMD(0x65, RGB(0x01, 0x02, 0x03)), XY(60, 64), UV(0, 0, 0), WH(4, 1));
    CHECK(px(60, 64) == img[0] && px(63, 64) == img[3]);
}

/* the texture window, GP0(E2h): Texcoord = (Texcoord AND (NOT (Mask * 8))) OR ((Offset AND Mask) * 8) per axis */
static void test_tex_window(void) {
    u32 x, y;
    int ok = 1;

    setup();
    upload_tex15(192, 0);
    GP0(E1PAGE(3, 0, 0, 2));
    /* mask X 3 (bits 3 and 4 of u), offset X 1: u' = (u & 7) | 8; the same for v with mask Y 1 and offset Y 1: v' = (v & 7) | 8 */
    GP0(0xE2000000u | 3u | (1u << 5) | (1u << 10) | (1u << 15));
    GP0(CMD(0x65, 0), XY(100, 100), UV(0, 0, 0), WH(16, 16));
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            ok &= px(100 + x, 100 + y) == tex_val((x & 7u) | 8u, (y & 7u) | 8u);
        }
    }
    CHECK(ok);
    /* mask X 1Fh, offset X 1: bits 3-7 of u are replaced by the offset's (u' = (u & 7) | 8); Y untouched */
    setup();
    upload_tex15(192, 0);
    GP0(E1PAGE(3, 0, 0, 2));
    GP0(0xE2000000u | 0x1Fu | (1u << 10));
    GP0(CMD(0x65, 0), XY(100, 100), UV(0, 0, 0), WH(4, 3));
    ok = 1;
    for (y = 0; y < 3; y++) {
        for (x = 0; x < 4; x++) {
            ok &= px(100 + x, 100 + y) == tex_val(8 + x, y);
        }
    }
    CHECK(ok);
    /* a window also applies to a polygon's texels, and GP1(10h) reads it back (20 bits) */
    gpu_soft_gp1(0x10000002u);
    CHECK(gpu_soft_gpuread() == (0x1Fu | (1u << 10)));
    /* the offset only counts where the mask is set: mask 0 leaves the coordinate alone whatever the offset */
    GP0(0xE2000000u | (7u << 10) | (7u << 15));
    GP0(CMD(0x65, 0), XY(110, 100), UV(2, 3, 0), WH(1, 1));
    CHECK(px(110, 100) == tex_val(2, 3));
}

/* rectangle sizes, a clipped corner, the X/Y flip bits (v2 GPU only: this GPU is a v2) */
static void test_tex_rects(void) {
    u32 x, y;
    int ok = 1;

    setup();
    upload_tex15(192, 0);
    GP0(E1PAGE(3, 0, 0, 2));
    GP0(CMD(0x6D, 0), XY(150, 150), UV(3, 5, 0));                      /* 1 x 1 raw */
    GP0(CMD(0x75, 0), XY(160, 150), UV(4, 2, 0));                      /* 8 x 8 raw */
    GP0(CMD(0x7D, 0), XY(180, 150), UV(0, 0, 0));                      /* 16 x 16 raw */
    CHECK(count_in(150, 150, 64, 16) == 1 + 64 + 256);
    CHECK(px(150, 150) == tex_val(3, 5) && px(151, 150) == 0 && px(150, 151) == 0);
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(160 + x, 150 + y) == tex_val(4 + x, 2 + y);
        }
    }
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            ok &= px(180 + x, 150 + y) == tex_val(x, y);
        }
    }
    CHECK(ok);
    /* modulated sizes take the same path (colour 80h: unchanged texels) */
    GP0(CMD(0x74, RGB(0x80, 0x80, 0x80)), XY(200, 150), UV(1, 1, 0));
    CHECK(px(200, 150) == tex_val(1, 1) && px(207, 157) == tex_val(8, 8) && count_in(200, 150, 8, 8) == 64);
    /* a draw area that cuts the left of the 16 x 16 at (180,150): the pixel at x = 184 still shows texel u = 4 */
    GP0(E3(184, 0));
    GP0(CMD(0x7D, 0), XY(180, 170), UV(0, 0, 0));
    CHECK(px(183, 170) == 0 && px(184, 170) == tex_val(4, 0) && px(195, 185) == tex_val(15, 15));
    GP0(E3(0, 0));

    /* X flip (E1h bit 12): u counts down from the UV word, v up */
    setup();
    upload_tex15(192, 0);
    GP0(E1(PAGE(3, 0, 0, 2) | 0x1000u));
    GP0(CMD(0x65, 0), XY(170, 170), UV(5, 3, 0), WH(4, 2));
    ok = 1;
    for (y = 0; y < 2; y++) {
        for (x = 0; x < 4; x++) {
            ok &= px(170 + x, 170 + y) == tex_val(5 - x, 3 + y);
        }
    }
    CHECK(ok);
    /* Y flip (bit 13) alone, then both */
    GP0(E1(PAGE(3, 0, 0, 2) | 0x2000u));
    GP0(CMD(0x65, 0), XY(170, 180), UV(5, 3, 0), WH(4, 2));
    GP0(E1(PAGE(3, 0, 0, 2) | 0x3000u));
    GP0(CMD(0x65, 0), XY(170, 190), UV(5, 3, 0), WH(4, 2));
    ok = 1;
    for (y = 0; y < 2; y++) {
        for (x = 0; x < 4; x++) {
            ok &= px(170 + x, 180 + y) == tex_val(5 + x, 3 - y);
            ok &= px(170 + x, 190 + y) == tex_val(5 - x, 3 - y);
        }
    }
    CHECK(ok);
    /* coordinates wrap in 8 bits: u = 254 counting up reads 254, 255, 0, 1 of the page row (outside the 16 x 16 texture
     * here: only texel u = 0 and 1 exist, the others read VRAM that is 0000h: transparent) */
    setup();
    upload_tex15(192, 0);
    GP0(E1PAGE(3, 0, 0, 2));
    GP0(CMD(0x65, 0), XY(170, 170), UV(254, 0, 0), WH(4, 1));
    CHECK(px(170, 170) == 0 && px(171, 170) == 0 && px(172, 170) == tex_val(0, 0) && px(173, 170) == tex_val(1, 0));
}

static void test_tex_polygons(void) {
    u32 x, y;
    int ok = 1;
    u16 flat[64];

    /* a raw triangle mapped 1:1: texel (dx, dy) at pixel (200 + dx, 200 + dy), where dx + dy < 8 (the hypotenuse is a
     * bottom/right edge: not drawn); the page is the polygon's own attribute word */
    setup();
    upload_tex15(192, 0);
    GP0(CMD(0x25, 0), XY(200, 200), UV(0, 0, 0), XY(208, 200), UV(8, 0, PAGE(3, 0, 0, 2)), XY(200, 208), UV(0, 8, 0));
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(200 + x, 200 + y) == (x + y < 8 ? tex_val(x, y) : 0u);
        }
    }
    CHECK(ok);
    CHECK(count_in(200, 200, 8, 8) == 36);
    /* a 2:1 minification: u = round-half-up(dx / 2) = (dx + 1) >> 1 (CHOICE: the sample is at the pixel's integer position) */
    setup();
    upload_tex15(192, 0);
    GP0(CMD(0x25, 0), XY(200, 200), UV(0, 0, 0), XY(208, 200), UV(4, 0, PAGE(3, 0, 0, 2)), XY(200, 208), UV(0, 4, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(200 + x, 200 + y) == (x + y < 8 ? tex_val((x + 1) >> 1, (y + 1) >> 1) : 0u);
        }
    }
    CHECK(ok);

    /* a textured quad: the two triangles 0,1,2 and 1,2,3; (u, v) rises 1:1 across it and every pixel is covered once */
    setup();
    upload_tex15(192, 0);
    GP0(CMD(0x2D, 0), XY(100, 100), UV(0, 0, 0), XY(108, 100), UV(8, 0, PAGE(3, 0, 0, 2)), XY(100, 108), UV(0, 8, 0),
        XY(108, 108), UV(8, 8, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(100 + x, 100 + y) == tex_val(x, y);
        }
    }
    CHECK(ok && count_in(100, 100, 8, 8) == 64);

    /* Gouraud modulation: a constant texel (16,16,16) = 128, vertex brightness 80h, 80h, 00h at (0,0), (8,0), (0,8): the
     * brightness at row dy is 80h * (8 - dy) / 8 = 16 * (8 - dy) exactly, the channel 128 * that >> 7 = the same, > 3 */
    setup();
    {
        u32 i;

        for (i = 0; i < 64; i++) {
            flat[i] = (u16)P5(16, 16, 16);
        }
    }
    upload(192, 0, 8, 8, flat);
    GP0(CMD(0x34, RGB(0x80, 0x80, 0x80)), XY(200, 200), UV(0, 0, 0), RGB(0x80, 0x80, 0x80), XY(208, 200),
        UV(0, 0, PAGE(3, 0, 0, 2)), 0u, XY(200, 208), UV(0, 0, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(200 + x, 200 + y) == (x + y < 8 ? GRAY5(2 * (8 - y)) : 0u);
        }
    }
    CHECK(ok);
}

/* dither and the polygon rules of psx-spx: dithering acts on polygons that are Gouraud shaded or modulated (a modulated
 * texture is dithered, flat or shaded); never on a raw texture (CHOICE: also with the Gouraud bit set) */
static void test_tex_dither(void) {
    u16 flat[64];
    u32 x, y, i;
    int ok;
    /* the matrix of psx-spx on texel channel 80 (texel 10 << 3): (80 + offset) >> 3 */
    static const u32 want_dither[4][4] = {{9, 10, 9, 10}, {10, 9, 10, 9}, {9, 10, 9, 10}, {10, 9, 10, 9}};

    for (i = 0; i < 64; i++) {
        flat[i] = (u16)P5(10, 10, 10);
    }
    setup();
    upload(192, 0, 8, 8, flat);
    GP0(E1(E1_DITHER));
    /* a flat modulated quad with colour 80h, dither on */
    GP0(CMD(0x2C, RGB(0x80, 0x80, 0x80)), XY(96, 96), UV(0, 0, 0), XY(104, 96), UV(8, 0, PAGE(3, 0, 0, 2)), XY(96, 104),
        UV(0, 8, 0), XY(104, 104), UV(8, 8, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(96 + x, 96 + y) == GRAY5(want_dither[y & 3][x & 3]);
        }
    }
    CHECK(ok);
    CHECK((gpu_soft_status() & 0x200u) != 0);           /* the polygon's attribute did not touch DTD */
    /* a Gouraud modulated quad (all colours 80h) is the same */
    GP0(CMD(0x3C, RGB(0x80, 0x80, 0x80)), XY(112, 96), UV(0, 0, 0), RGB(0x80, 0x80, 0x80), XY(120, 96),
        UV(8, 0, PAGE(3, 0, 0, 2)), RGB(0x80, 0x80, 0x80), XY(112, 104), UV(0, 8, 0), RGB(0x80, 0x80, 0x80), XY(120, 104),
        UV(8, 8, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(112 + x, 96 + y) == GRAY5(want_dither[y & 3][x & 3]);
        }
    }
    CHECK(ok);
    /* raw: the texel exactly, with dither on, flat or with the Gouraud bit */
    GP0(CMD(0x2D, 0), XY(128, 96), UV(0, 0, 0), XY(136, 96), UV(8, 0, PAGE(3, 0, 0, 2)), XY(128, 104), UV(0, 8, 0),
        XY(136, 104), UV(8, 8, 0));
    GP0(CMD(0x3D, 0), XY(144, 96), UV(0, 0, 0), 0u, XY(152, 96), UV(8, 0, PAGE(3, 0, 0, 2)), 0u, XY(144, 104),
        UV(0, 8, 0), 0u, XY(152, 104), UV(8, 8, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(128 + x, 96 + y) == GRAY5(10) && px(144 + x, 96 + y) == GRAY5(10);
        }
    }
    CHECK(ok);
    /* dither off: the modulated quad is exact too (80 >> 3 = 10) */
    GP0(E1(0));
    GP0(CMD(0x2C, RGB(0x80, 0x80, 0x80)), XY(160, 96), UV(0, 0, 0), XY(168, 96), UV(8, 0, PAGE(3, 0, 0, 2)), XY(160, 104),
        UV(0, 8, 0), XY(168, 104), UV(8, 8, 0));
    ok = 1;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            ok &= px(160 + x, 96 + y) == GRAY5(10);
        }
    }
    CHECK(ok);
}

/* The rules copied from PCSX-Redux where psx-spx is silent (docs/pc-redux.md, "Comparing with PCSX-Redux", the R items). Each
 * expectation is worked out by hand from the rule's formula; a comment says which R item a check pins. */
static void test_measured_rules(void) {
    u16 flat[256];
    u32 i, x, y;
    int ok;

    /* R6 lines, x-major: drawn from the left vertex, pixel i = 0..n at x = sx + i, y = sy + floor((da * (2i + 1) + n - 1) / (2n)).
     * (0,0)-(4,3): n = 4, da = 3: i = 0..4 -> floor(6/8)=0, floor(12/8)=1, floor(18/8)=2, floor(24/8)=3, floor(30/8)=3, so
     * (0,0) (1,1) (2,2) (3,3) (4,3). (Before R6 the tie at i = 3 went the other way: (3,2).) Either vertex order gives the same
     * pixels, because the left vertex starts the line. */
    for (i = 0; i < 2; i++) {
        setup();
        if (i == 0) {
            GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(4, 3));
        } else {
            GP0(CMD(0x40, RGB(255, 255, 255)), XY(4, 3), XY(0, 0));
        }
        CHECK(count_all() == 5 && px(0, 0) != 0 && px(1, 1) != 0 && px(2, 2) != 0 && px(3, 3) != 0 && px(4, 3) != 0);
    }
    /* R6, going up: (0,3)-(4,0): n = 4, da = 3, y = 3 - (0, 1, 2, 3, 3): (0,3) (1,2) (2,1) (3,0) (4,0) */
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 3), XY(4, 0));
    CHECK(count_all() == 5 && px(0, 3) != 0 && px(1, 2) != 0 && px(2, 1) != 0 && px(3, 0) != 0 && px(4, 0) != 0);
    /* R6, y-major: pixel i at y = sy + i, x = sx + floor((2 * da * i + n - 1) / (2n)). (0,0)-(3,4): n = 4, da = 3: floor((6i + 3) / 8)
     * = 0, 1, 1, 2, 3: (0,0) (1,1) (1,2) (2,3) (3,4) */
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(0, 0), XY(3, 4));
    CHECK(count_all() == 5 && px(0, 0) != 0 && px(1, 1) != 0 && px(1, 2) != 0 && px(2, 3) != 0 && px(3, 4) != 0);
    /* R6, y-major going up, the vertices the other way round: left vertex (0,4), y = 4 - i, the same x: (0,4) (1,3) (1,2) (2,1) (3,0) */
    setup();
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(3, 0), XY(0, 4));
    CHECK(count_all() == 5 && px(0, 4) != 0 && px(1, 3) != 0 && px(1, 2) != 0 && px(2, 1) != 0 && px(3, 0) != 0);
    /* R6, a vertical Gouraud line from (2,5) in F8 to (2,1) in 00: the left end is the one with the smaller y (same x), (2,1), and it
     * gets the first colour: channel 248 - 62 i for i = 0..4 at y = 1..5 -> 31, 23, 15, 7, 0 after >> 3 */
    setup();
    GP0(CMD(0x50, RGB(0xF8, 0xF8, 0xF8)), XY(2, 5), RGB(0, 0, 0), XY(2, 1));
    CHECK(px(2, 1) == GRAY5(31) && px(2, 2) == GRAY5(23) && px(2, 3) == GRAY5(15) && px(2, 4) == GRAY5(7) && px(2, 5) == 0
          && count_all() == 4);

    /* R9 colour stepping (gpu_soft.c raster_tri): the x gradient comes from the row through the middle vertex,
     * dx = trunc((temp * (b - t) + (t - m) * 65536) * 65536 / longest), and the value floor(start + dx * x + 32768) >> 16. A grey
     * triangle (0,0) 07h, (6,0) 08h, (0,6) 07h: top (0,0), middle (6,0), temp = 0, longest = -6 * 65536, dx = trunc(65536 / 6) = 10922
     * (10922.67). Row 0 starts at (0,0) on the left edge: 32768 + 10922 x = 32768, 43690, 54612, 65534, 76456, 87378 for x = 0..5:
     * / 65536 = 0, 0, 0, 0 (65534 is just under 1: the exact tie 7.5 that a round-half-up rounds to 8), 1, 1: the channels
     * 7, 7, 7, 7, 8, 8, so 5-bit 0, 0, 0, 0, 1, 1. */
    setup();
    GP0(CMD(0x30, RGB(7, 7, 7)), XY(0, 0), RGB(8, 8, 8), XY(6, 0), RGB(7, 7, 7), XY(0, 6));
    CHECK(count_in(0, 0, 6, 1) == 2 && px(4, 0) == GRAY5(1) && px(5, 0) == GRAY5(1) && px(3, 0) == 0);
    /* R9, a falling ramp: (0,0) 08h, (6,0) 07h, (0,6) 08h: dx = -10922 (truncated towards zero; a floor would give -10923).
     * 8 * 65536 + 32768 - 10922 x = 557056, 546134, 535212, 524290 (x = 3: 8.00003, a floor of the gradient would give 524287, 7),
     * 513368, 502446 for x = 0..5 -> 8, 8, 8, 8, 7, 7: 5-bit 1, 1, 1, 1, 0, 0 */
    setup();
    GP0(CMD(0x30, RGB(8, 8, 8)), XY(0, 0), RGB(7, 7, 7), XY(6, 0), RGB(8, 8, 8), XY(0, 6));
    CHECK(count_in(0, 0, 6, 1) == 4 && px(3, 0) == GRAY5(1) && px(4, 0) == 0 && px(5, 0) == 0);
    /* R9 for u: a raw triangle (100,100) u 0, (106,100) u 1, (100,106) v 6 with the 16 x 16 test texture: u(x) = (32768 + 10922 x) >> 16
     * = 0, 0, 0, 0, 1, 1 for x = 0..5 (x = 3 is the tie again), v(y) = (32768 + 65536 y) >> 16 = y (the left edge steps v by
     * trunc(6 * 65536 / 6) a row), and the pixels with x + y < 6 are drawn */
    setup();
    upload_tex15(192, 0);
    GP0(CMD(0x25, 0), XY(100, 100), UV(0, 0, 0), XY(106, 100), UV(1, 0, PAGE(3, 0, 0, 2)), XY(100, 106), UV(0, 6, 0));
    ok = 1;
    for (y = 0; y < 6; y++) {
        for (x = 0; x < 6; x++) {
            ok &= px(100 + x, 100 + y) == (x + y < 6 ? tex_val(x >= 4 ? 1u : 0u, y) : 0u);
        }
    }
    CHECK(ok);

    /* R10, textured Gouraud without dither: the colour of a pixel pair comes from the pair's first pixel. A constant texel
     * (16,16,16) = 128 modulated by a grey c gives c (128 * c >> 7), 5-bit c >> 3. The triangle (100,100) 00h, (116,100) 80h,
     * (100,116) 00h: area 256, gx = 128 * 16 * 65536 / 256 = 8 * 65536 exactly, so the colour at column x is 8 x and, taken from the
     * pair's first pixel, 8 * (x & ~1): 5-bit 0, 0, 2, 2, 4, 4, 6, 6, 8, 8, ... (a colour per pixel would give 0, 1, 2, 3, ...) */
    for (i = 0; i < 256; i++) {
        flat[i] = (u16)P5(16, 16, 16);
    }
    setup();
    upload(192, 0, 16, 16, flat);
    GP0(CMD(0x34, RGB(0, 0, 0)), XY(100, 100), UV(0, 0, 0), RGB(0x80, 0x80, 0x80), XY(116, 100), UV(0, 0, PAGE(3, 0, 0, 2)),
        RGB(0, 0, 0), XY(100, 116), UV(0, 0, 0));
    ok = 1;
    for (x = 0; x < 16; x++) {
        ok &= px(100 + x, 100) == GRAY5(x & ~1u) && px(100 + x, 108) == (x < 8 ? GRAY5(x & ~1u) : 0u);
    }
    CHECK(ok);
    /* R10, a span clipped by the draw area counts its pairs from its first pixel inside the area (measured, scene tex-gouraud-clip):
     * with the area starting at x = 101 the pixels 101, 102 take the colour of 101 (8: 5-bit 1), 103, 104 that of 103 (24: 3) ... */
    GP0(CMD(0x02, 0), XY(96, 96), WH(32, 32));
    GP0(E3(101, 0));
    GP0(CMD(0x34, RGB(0, 0, 0)), XY(100, 100), UV(0, 0, 0), RGB(0x80, 0x80, 0x80), XY(116, 100), UV(0, 0, PAGE(3, 0, 0, 2)),
        RGB(0, 0, 0), XY(100, 116), UV(0, 0, 0));
    CHECK(px(100, 100) == 0 && px(101, 100) == GRAY5(1) && px(102, 100) == GRAY5(1) && px(103, 100) == GRAY5(3)
          && px(104, 100) == GRAY5(3) && px(105, 100) == GRAY5(5) && px(106, 100) == GRAY5(5));
    /* R10, dither on: per pixel. Row 100 (matrix row 0: -4 0 -3 +1 over x & 3): (8 x + m) >> 3 clamped at 0 = 0, 1, 1, 3, 3, 5, 5, 7
     * for x = 0..7 */
    setup();
    upload(192, 0, 16, 16, flat);
    GP0(E1(E1_DITHER));
    GP0(CMD(0x34, RGB(0, 0, 0)), XY(100, 100), UV(0, 0, 0), RGB(0x80, 0x80, 0x80), XY(116, 100), UV(0, 0, PAGE(3, 0, 0, 2)),
        RGB(0, 0, 0), XY(100, 116), UV(0, 0, 0));
    {
        const u32 want[8] = {0, GRAY5(1), GRAY5(1), GRAY5(3), GRAY5(3), GRAY5(5), GRAY5(5), GRAY5(7)};

        CHECK(row_is(100, 100, want, 8));
    }

    /* R14: vertex + drawing offset wraps to 11 signed bits. Offset (-100, 0): the vertices (-1000,100) (-960,100) (-1000,140) sum
     * to x = -1100 and -1060, which wrap (+2048) to 948 and 988: a 40 x 40 right triangle at (948,100), 40 + 39 + ... + 1 = 820
     * pixels, row 100 from x = 948 to 987 (988 is on the right edge), the last row 139 one pixel */
    setup();
    GP0(E5(-100, 0));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(-1000, 100), XY(-960, 100), XY(-1000, 140));
    CHECK(count_all() == 820 && px(948, 100) != 0 && px(987, 100) != 0 && px(988, 100) == 0 && px(947, 100) == 0
          && px(948, 139) != 0 && px(949, 139) == 0 && px(948, 140) == 0);
    /* y wraps the same way: offset (0, -1000), vertices (300,-1000) (340,-1000) (300,-960): y = -2000 -> 48 and -1960 -> 88 */
    setup();
    GP0(E5(0, -1000));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(300, -1000), XY(340, -1000), XY(300, -960));
    CHECK(count_all() == 820 && px(300, 48) != 0 && px(339, 48) != 0 && px(300, 87) != 0 && px(300, 88) == 0);
    /* a sum beyond +1023 wraps to negative: x = 1000 + 1000 = 2000 -> -48 and 1020 + 1000 -> -28: nothing is drawn */
    setup();
    GP0(E5(1000, 0));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(1000, 200), XY(1020, 200), XY(1000, 230));
    CHECK(count_all() == 0);
    /* "Fix flicker" (gpu_soft_set_offset_wrap(0)): the sum is not wrapped, so the first of these is out of sight. A wall below the screen, y 760
     * to 780, in the lower display buffer: wrapped, 1016 stays and 1036 becomes -1012, and it is torn through the whole buffer; not wrapped, it
     * draws nothing, and nor does a line there. What does not wrap is the same either way, and a reset keeps the setting */
    {
        int wrap;

        for (wrap = 1; wrap >= 0; wrap--) {
            u32 torn, line;

            gpu_soft_set_offset_wrap(wrap);
            setup();
            CHECK(gpu_soft_offset_wrap() == wrap);
            GP0(E5(-100, 0));
            GP0(CMD(0x20, RGB(255, 255, 255)), XY(-1000, 100), XY(-960, 100), XY(-1000, 140));
            CHECK(count_all() == (wrap ? 820u : 0u));
            GP0(E5(0, 256));
            GP0(CMD(0x28, RGB(255, 255, 255)), XY(100, 760), XY(150, 760), XY(100, 780), XY(150, 780));
            torn = count_all();
            CHECK(wrap ? torn > 820u + 10000u : torn == 0);
            GP0(CMD(0x40, RGB(255, 255, 255)), XY(400, 760), XY(400, 780));
            line = count_all() - torn;
            CHECK(wrap ? line > 200u : line == 0);
            GP0(CMD(0x20, RGB(255, 255, 255)), XY(600, 100), XY(640, 100), XY(600, 140));
            CHECK(px(600, 356) != 0 && count_all() == torn + line + 820u);
        }
        gpu_soft_set_offset_wrap(1);
    }
    /* the size check (psx-spx, 1023 x 511) reads the arriving vertices, not the wrapped ones. Offset (-1000,0): (-1000,100)
     * (1000,100) (-1000,120) has a horizontal edge of 2000, so it is undrawn, although the wrapped x = 48, 0 and 48 are 48 apart */
    setup();
    GP0(E5(-1000, 0));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(-1000, 100), XY(1000, 100), XY(-1000, 120));
    CHECK(count_all() == 0 && stats().dropped_size == 1);
    /* the same for a quad: offset (-100,0), v0 (1000,60) v1 (-1000,100) v2 (-960,100) v3 (-1000,140). Triangle v0 v1 v2 has
     * the edge v0-v1 of 2000 (wrapped it would be (900,60) (948,100) (988,100), 88 apart, and be drawn), so the whole quad is
     * undrawn, the 40 x 40 triangle v1 v2 v3 included (task gpuquad1: one oversize triangle takes the quad) */
    setup();
    GP0(E5(-100, 0));
    GP0(CMD(0x28, RGB(255, 255, 255)), XY(1000, 60), XY(-1000, 100), XY(-960, 100), XY(-1000, 140));
    CHECK(count_all() == 0 && stats().dropped_size == 1);
    /* a line is wrapped the same way: (-1000,50)-(-960,50) at offset (-100,0) is (948,50)-(988,50) */
    setup();
    GP0(E5(-100, 0));
    GP0(CMD(0x40, RGB(255, 255, 255)), XY(-1000, 50), XY(-960, 50));
    CHECK(count_all() == 41 && px(948, 50) != 0 && px(988, 50) != 0 && px(947, 50) == 0 && px(989, 50) == 0);
    /* a rectangle's position is not wrapped (measured: the scene rect-offset-overflow agrees with PCSX-Redux with no wrap; psx-spx is
     * silent): (-1000,100) + (-100,0) = -1100 is off the area, nothing is drawn at 948 */
    setup();
    GP0(E5(-100, 0));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(-1000, 100), WH(40, 20));
    CHECK(count_all() == 0);

    /* R15 (measured, scenes tex-semi-bright and -dither): a semi-transparent modulated texel enters the blend unsaturated. Back
     * 60h (5-bit 12), texel (30,3,13) with bit 15, colour C0h, no dither: F = t * 192 >> 7 = (45,4,19). Mode 0 (12+F)>>1 =
     * (28,8,15) (saturating F first gave 21 for red); mode 1 (31,16,31); mode 2 12-F = (0,8,0); mode 3 quarters the texel first,
     * 12 + ((t >> 2) * 192 >> 7) = (22,12,16). The texel without bit 15 is saturated as before: (31,4,19), written as it is */
    {
        const u16 img[2] = {0x8000 | (u16)P5(30, 3, 13), (u16)P5(30, 3, 13)};
        const u32 want[4] = {P5(28, 8, 15), P5(31, 16, 31), P5(0, 8, 0), P5(22, 12, 16)};
        u32 abr;

        setup();
        upload(192, 0, 2, 1, img);
        GP0(CMD(0x02, RGB(0x60, 0x60, 0x60)), XY(48, 48), WH(16, 16));
        ok = 1;
        for (abr = 0; abr < 4; abr++) {
            GP0(E1PAGE(3, 0, abr, 2));
            GP0(CMD(0x66, RGB(0xC0, 0xC0, 0xC0)), XY(50, 50 + (s32)abr), UV(0, 0, 0), WH(2, 1));
            ok &= px(50, 50 + abr) == (0x8000u | want[abr]) && px(51, 50 + abr) == P5(31, 4, 19);
        }
        CHECK(ok);
        /* with dither, the blend works on 8-bit values and the dither comes after it: B = 96, F = t * 8 * 192 >> 7 = (360,36,156),
         * (100,100) has offset -4. Mode 0 ((96+F)>>1) - 4 = (224,62,122) >> 3 = (28,7,15); mode 2 96-F-4 = (0,56,0) -> (0,7,0) */
        setup();
        upload(192, 0, 2, 1, img);
        GP0(CMD(0x02, RGB(0x60, 0x60, 0x60)), XY(96, 96), WH(16, 16));
        GP0(E1(E1_DITHER));
        GP0(CMD(0x36, RGB(0xC0, 0xC0, 0xC0)), XY(100, 100), UV(0, 0, 0), RGB(0xC0, 0xC0, 0xC0), XY(104, 100),
            UV(0, 0, PAGE(3, 0, 0, 2)), RGB(0xC0, 0xC0, 0xC0), XY(100, 104), UV(0, 0, 0));
        GP0(CMD(0x36, RGB(0xC0, 0xC0, 0xC0)), XY(100, 104), UV(0, 0, 0), RGB(0xC0, 0xC0, 0xC0), XY(104, 104),
            UV(0, 0, PAGE(3, 0, 2, 2)), RGB(0xC0, 0xC0, 0xC0), XY(100, 108), UV(0, 0, 0));
        CHECK(px(100, 100) == (0x8000u | P5(28, 7, 15)) && px(100, 104) == (0x8000u | P5(0, 7, 0)));
        /* a lone pixel (the last of a polygon span of odd length, no dither) keeps 5 * c fraction bits: the flat triangle
         * (200,200) (203,200) (200,203) has rows of 3, 2 and 1 pixels, so (202,200) and (200,202) are lone. Mode 2: G is
         * (12 << 5) - ((3 << 5) * 192 >> 7) = 240, >> 5 = 7 (8 on 5 bits), R and B go below 0. Mode 3: G is
         * 384 + ((96 >> 2) * 192 >> 7) = 420, >> 5 = 13; B (12 << 10) + ((13 << 10 >> 2) * 192 >> 7) = 17280, >> 10 = 16 */
        for (abr = 2; abr < 4; abr++) {
            const u32 lone = abr == 2 ? P5(0, 7, 0) : P5(22, 13, 16);

            setup();
            upload(192, 0, 2, 1, img);
            GP0(CMD(0x02, RGB(0x60, 0x60, 0x60)), XY(192, 192), WH(16, 16));
            GP0(CMD(0x26, RGB(0xC0, 0xC0, 0xC0)), XY(200, 200), UV(0, 0, 0), XY(203, 200), UV(0, 0, PAGE(3, 0, abr, 2)),
                XY(200, 203), UV(0, 0, 0));
            CHECK(px(200, 200) == (0x8000u | want[abr]) && px(201, 200) == (0x8000u | want[abr])
                  && px(202, 200) == (0x8000u | lone) && px(200, 201) == (0x8000u | want[abr])
                  && px(201, 201) == (0x8000u | want[abr]) && px(200, 202) == (0x8000u | lone)
                  && px(203, 200) == P5(12, 12, 12) && px(202, 201) == P5(12, 12, 12));
        }
    }
}

/* a textured polygon's page attribute rewrites GP0(E1h) bits 0-8 and 11 (GPUSTAT shows them) and leaves 9-10 and
 * 12-13 alone, and later primitives (a rectangle included) use that page */
static void test_tex_page_state(void) {
    setup();
    upload_tex15(192, 0);
    /* E1h: X flip, DTD, DFE and an unrelated page (x 15, y 256, mode 3, 4-bit) that the polygon replaces */
    GP0(E1(0xF | 0x10 | (3 << 5) | 0x200 | 0x400 | 0x1000));
    /* attribute 3F43h: page x 3, y 0, ABR 2, 15-bit; bit 11 set; the unused bits 9, 10, 12, 13 set; bits 14-15 clear */
    GP0(CMD(0x25, 0), XY(5, 5), UV(0, 0, 0), XY(6, 5), UV(0, 0, 0x3F43), XY(5, 6), UV(0, 0, 0));
    /* bits 0-8 of the status are the attribute's (143h), bits 9 and 10 stay from E1h, bit 15 is the attribute's bit 11 */
    CHECK((gpu_soft_status() & 0x87FFu) == (0x8000u | 0x600u | 0x143u));
    CHECK((gpu_soft_status() & 0x1800u) == 0);          /* the mask bits of E6h are not E1h's */
    /* a raw rectangle afterwards: the polygon's page (x 192, 15-bit) and E1h's X flip: u = 5, 4, 3 */
    GP0(CMD(0x65, 0), XY(20, 20), UV(5, 0, 0), WH(3, 1));
    CHECK(px(20, 20) == tex_val(5, 0) && px(21, 20) == tex_val(4, 0) && px(22, 20) == tex_val(3, 0));
    /* the attribute's ABR (2) is what a semi-transparent rectangle now uses: texel 8001h over a back of (1,0,0): B - F */
    {
        const u16 one = 0x8000 | 0x0003;

        upload(192, 0, 1, 1, &one);
    }
    GP0(CMD(0x02, RGB(0x78, 0, 0)), XY(32, 32), WH(16, 1));   /* back (15,0,0) */
    GP0(CMD(0x67, 0), XY(33, 32), UV(0, 0, 0), WH(1, 1));
    CHECK(px(33, 32) == (0x8000 | P5(12, 0, 0)));              /* 15 - 3 */
    /* a polygon that is too big to draw still takes the page (CHOICE) */
    GP0(CMD(0x25, 0), XY(0, 0), UV(0, 0, 0), XY(10, 0), UV(0, 0, PAGE(5, 1, 1, 0)), XY(0, 600), UV(0, 0, 0));
    CHECK((gpu_soft_status() & 0x1FFu) == PAGE(5, 1, 1, 0) && stats().dropped_size == 1);
    /* an untextured polygon, a line or a rectangle does not touch the page */
    GP0(CMD(0x20, 0), XY(0, 0), XY(2, 0), XY(0, 2));
    CHECK((gpu_soft_status() & 0x1FFu) == PAGE(5, 1, 1, 0));
}

/* ---- the sink, an ordering table, the checksum -------------------------------------------------------------- */

PRIM_BUF(ot_buf, 64);
PRIM_BUF(prim_buf, 1024);

/* a primitive of `n` words after its tag at word `slot` of prim_buf, linked into entry `entry` of the table */
static void add(u32 *ot, u32 entry, u32 slot, u32 n, const u32 *words) {
    u32 *p = (u32 *)prim_buf + slot;
    u32 i;

    p[0] = 0;
    setlen(p, n);
    for (i = 0; i < n; i++) {
        p[1 + i] = words[i];
    }
    addPrim(&ot[entry], p);
}

#define ADD(ot, entry, slot, ...) add(ot, entry, slot, (u32)(sizeof((const u32[]){__VA_ARGS__}) / sizeof(u32)), (const u32[]){__VA_ARGS__})

/* the end-to-end scene: ClearOTagR + addPrim of hand-made packets (raw words behind a P_TAG), drawn by DrawOTag
 * through the sink. Drawn from ot + 3 down to ot + 0; inside an entry the last one added is drawn first. */
static void build_and_draw_scene(void) {
    u32 *ot = (u32 *)ot_buf;

    setup();
    ClearOTagR(ot, 4);
    /* ot[3]: one packet of five environment commands: draw mode (B + F), area (0,0)-(63,63), offset 0, mask off */
    ADD(ot, 3, 0, E1(E1_ABR(1)), E3(0, 0), E4(63, 63), E5(0, 0), E6(0));
    /* ot[2]: the flat blue triangle (offset by 10,10 in its own words) added first, the grey fill after it: the fill is
     * drawn first */
    ADD(ot, 2, 8, CMD(0x20, RGB(0, 0, 0xF8)), XY(10, 10), XY(20, 10), XY(10, 20));
    ADD(ot, 2, 16, CMD(0x02, RGB(0x80, 0x80, 0x80)), XY(0, 0), WH(64, 64));
    /* ot[1]: a semi-transparent 4x4 rectangle over the triangle's corner */
    ADD(ot, 1, 24, CMD(0x62, RGB(0x40, 0, 0)), XY(12, 12), WH(4, 4));
    /* ot[0]: a shaded line along y = 60, grey 0 to F8 over 31 steps (8 per step: grey i at x = i) */
    ADD(ot, 0, 32, CMD(0x50, RGB(0, 0, 0)), XY(0, 60), RGB(0xF8, 0xF8, 0xF8), XY(31, 60));
    gpu_set_prim_sink(gpu_soft_sink, NULL);
    DrawOTag(ot + 3);
    gpu_set_prim_sink(NULL, NULL);
}

static u32 fnv_vram(void) {
    const u16 *v = gpu_soft_vram();
    u32 h = 2166136261u;
    u32 i;

    for (i = 0; i < GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H; i++) {
        h = (h ^ (u32)(v[i] & 0xFFu)) * 16777619u;
        h = (h ^ (u32)(v[i] >> 8)) * 16777619u;
    }
    return h;
}

static u32 scene_hash;

static void test_scene(void) {
    u32 x, y, n_blue = 0, again;
    u32 dp, dw;

    gpu_default_sink_reset();
    build_and_draw_scene();
    gpu_default_sink_stats(&dp, &dw);
    CHECK(dp == 0 && dw == 0);                          /* the sink received everything, the default none */
    CHECK(stats().commands == 2 + 5 + 4);                /* setup's E3 and E4, the environment packet, four primitives */
    CHECK(stats().env == 5 + 2 && stats().fills == 1 && stats().polygons == 1 && stats().rects == 1
          && stats().lines == 1);
    /* the background (16,16,16) (the fill: B/2... no, a fill, the mode does not matter), the triangle's 55 pixels
     * at (10,10): x + y < 20 from there, blue (0,0,31); the rectangle at (12,12) 4x4 adds (8,0,0) (mode B + F) */
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
            u32 want = GRAY5(16);

            if (x >= 10 && y >= 10 && (x - 10) + (y - 10) < 10) {
                want = P5(0, 0, 31);
                n_blue++;
            }
            if (x >= 12 && x < 16 && y >= 12 && y < 16) {
                want = want == P5(0, 0, 31) ? P5(8, 0, 31) : P5(24, 16, 16);
            }
            if (y == 60 && x < 32) {
                want = GRAY5(x);
            }
            CHECK(px(x, y) == want);
        }
    }
    CHECK(n_blue == 55);
    CHECK(px(15, 15) == P5(24, 16, 16) && px(14, 15) == P5(8, 0, 31) && px(12, 12) == P5(8, 0, 31));
    CHECK(px(64, 0) == 0 && px(0, 64) == 0);
    /* the checksum is of the VRAM bytes (FNV-1a, little-endian words), deterministic, and equals an independent one */
    scene_hash = gpu_soft_vram_hash();
    CHECK(scene_hash == fnv_vram());
    build_and_draw_scene();
    again = gpu_soft_vram_hash();
    CHECK(again == scene_hash);
    /* an empty VRAM hashes to the FNV-1a of 1 MiB of zero bytes */
    gpu_soft_reset();
    CHECK(gpu_soft_vram_hash() == fnv_vram() && gpu_soft_vram_hash() != scene_hash);

    /* gpu_soft_install does what gpu_set_prim_sink(gpu_soft_sink, NULL) does */
    gpu_soft_install();
    {
        u32 *ot = (u32 *)ot_buf;

        ClearOTagR(ot, 2);
        ADD(ot, 1, 0, CMD(0x68, RGB(255, 255, 255)), XY(7, 7));
        ADD(ot, 1, 8, E3(0, 0));
        DrawOTag(ot + 1);
    }
    gpu_set_prim_sink(NULL, NULL);
    CHECK(px(7, 7) == 0 && count_all() == 0);            /* area (0,0)-(0,0) after the reset: the rectangle is outside */
    gpu_soft_install();
    {
        u32 *ot = (u32 *)ot_buf;

        ClearOTagR(ot, 2);
        ADD(ot, 1, 0, CMD(0x68, RGB(255, 255, 255)), XY(7, 7));      /* the last one added is drawn first */
        ADD(ot, 1, 8, E4(1023, 511));
        DrawOTag(ot + 1);
    }
    gpu_set_prim_sink(NULL, NULL);
    CHECK(px(7, 7) == GRAY5(31));
}

/* ---- the libgpu calls: packets word for word, and the environments end to end ---------------------------------- */

static jmp_buf fatal_jmp;
static char last_message[200];

static void on_fatal(const char *message) {
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

/* runs fn(arg) with the fatal hook installed; 1 if it hit ps1_fatal (the message is in last_message) */
static int is_fatal(void (*fn)(void *), void *arg) {
    volatile int fatal = 0;
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);

    last_message[0] = 0;
    if (setjmp(fatal_jmp) == 0) {
        fn(arg);
    } else {
        fatal = 1;
    }
    ps1_set_fatal_hook(old);
    return fatal;
}

static void do_load_too_wide(void *arg) {
    RECT r = {0, 0, 1025, 1};

    LoadImage(&r, arg);
}

static void do_store_null(void *arg) {
    RECT r = {0, 0, 1, 1};

    StoreImage(&r, arg);
}

static void test_hle_packets(void) {
    POLY_F4 f4;
    TILE tl;
    DR_MOVE mv;
    DR_MODE dm;
    DR_AREA da;
    RECT r;
    RECT tw;

    /* GetTPage / GetClut: tp << 7 | abr << 5 | (y & 100h) >> 4 | x >> 6 | (y & 200h) << 2 ; y << 6 | x >> 4 */
    CHECK(GetTPage(1, 2, 320, 256) == ((1 << 7) | (2 << 5) | 16 | 5));
    CHECK(GetTPage(2, 3, 960, 512) == ((2 << 7) | (3 << 5) | 15 | 0x800));
    CHECK(GetTPage(0, 0, 0, 0) == 0);
    CHECK(GetClut(320, 200) == ((200 << 6) | 20));
    CHECK(GetClut(0, 511) == (511 << 6));

    /* SetSemiTrans sets and clears bit 1 of the command byte, nothing else */
    memset(&f4, 0, sizeof(f4));
    setPolyF4(&f4);
    CHECK(f4.code == 0x28 && getlen(&f4) == 5);
    SetSemiTrans(&f4, 1);
    CHECK(f4.code == 0x2A);
    SetSemiTrans(&f4, 0);
    CHECK(f4.code == 0x28);
    setShadeTex(&f4, 1);
    CHECK(f4.code == 0x29);
    setShadeTex(&f4, 0);
    CHECK(f4.code == 0x28);

    /* SetTile = setTile */
    memset(&tl, 0xEE, sizeof(tl));
    SetTile(&tl);
    CHECK(getlen(&tl) == 3 && tl.code == 0x60);

    /* SetDrawMove: GP0(01h), GP0(80h), source, destination, size; 5 words */
    r.x = 10;
    r.y = 20;
    r.w = 30;
    r.h = 40;
    SetDrawMove(&mv, &r, 100, 200);
    CHECK(getlen(&mv) == 5 && mv.code[0] == 0x01000000u && mv.code[1] == GP0_VV && mv.code[2] == XY(10, 20)
          && mv.code[3] == XY(100, 200) && mv.code[4] == WH(30, 40));
    /* measured (tools/pc/redux_libgpu.py, "setdrawmove"): the same words for any rectangle, verbatim, and a tag length 0
     * when w or h is 0 (a negative one still 5) */
    r.w = 0;
    SetDrawMove(&mv, &r, 100, 200);
    CHECK(getlen(&mv) == 0 && mv.code[0] == 0x01000000u && mv.code[1] == GP0_VV && mv.code[4] == WH(0, 40));
    r.w = -4;
    r.h = -4;
    SetDrawMove(&mv, &r, 100, 200);
    CHECK(getlen(&mv) == 5 && mv.code[4] == (((u32)(u16)-4 << 16) | (u32)(u16)-4));

    /* SetDrawMode: GP0(E1h) page bits 0-8 and 11, DTD bit 9, DFE bit 10; GP0(E2h) or a NOP */
    SetDrawMode(&dm, 1, 1, 0x943, NULL);
    CHECK(getlen(&dm) == 2 && dm.code[0] == (0xE1000000u | 0x943u | 0x200u | 0x400u) && dm.code[1] == 0);
    SetDrawMode(&dm, 0, 0, 0x3FFF, NULL);
    CHECK(dm.code[0] == (0xE1000000u | 0x9FFu));         /* bits 12-15 and 9-10 of tpage are not copied */
    tw.x = 8;
    tw.y = 16;
    tw.w = 32;
    tw.h = 64;
    SetDrawMode(&dm, 1, 0, 5, &tw);
    /* mask x = (~31 & FFh) / 8 = 1Ch, mask y = (~63 & FFh) / 8 = 18h, offset x = 8 / 8 = 1, offset y = 16 / 8 = 2 */
    CHECK(dm.code[0] == (0xE1000000u | 5u | 0x400u) && dm.code[1] == 0xE201071Cu);

    /* SetDrawArea: GP0(E3h) top left, GP0(E4h) bottom right inclusive */
    r.x = 16;
    r.y = 32;
    r.w = 64;
    r.h = 48;
    SetDrawArea(&da, &r);
    CHECK(getlen(&da) == 2 && da.code[0] == 0xE3008010u && da.code[1] == 0xE4013C4Fu);
    /* measured ("setdrawarea"): both corners are clamped to VRAM (x 0..1023, y 0..511), the sum first: (-5, -7, 10, 10)
     * gives E3 0 and E4 (2, 4); (1020, 500, 100, 100) gives the corner (1023, 511) twice; an empty rectangle E4 (0, 0) */
    r.x = -5;
    r.y = -7;
    r.w = 10;
    r.h = 10;
    SetDrawArea(&da, &r);
    CHECK(da.code[0] == 0xE3000000u && da.code[1] == 0xE4000804u);
    r.x = 1020;
    r.y = 500;
    r.w = 100;
    r.h = 100;
    SetDrawArea(&da, &r);
    CHECK(da.code[0] == 0xE307D3FCu && da.code[1] == 0xE407FFFFu);
    r.x = 0;
    r.y = 0;
    r.w = 0;
    r.h = 0;
    SetDrawArea(&da, &r);
    CHECK(da.code[0] == 0xE3000000u && da.code[1] == 0xE4000000u);
    /* the sum is a 16-bit one: 2 + 32767 - 1 wraps to -32768 (0), 0 + -32768 - 1 wraps to 32767 (the corner) */
    r.x = 2;
    r.y = 3;
    r.w = 32767;
    r.h = 32767;
    SetDrawArea(&da, &r);
    CHECK(da.code[0] == 0xE3000C02u && da.code[1] == 0xE4000000u);
    r.x = 0;
    r.y = 0;
    r.w = -32768;
    r.h = -32768;
    SetDrawArea(&da, &r);
    CHECK(da.code[0] == 0xE3000000u && da.code[1] == 0xE407FFFFu);
}

/* the packets drawn from an ordering table do what the library says */
static void test_hle_in_table(void) {
    u32 *ot = (u32 *)ot_buf;
    DR_MOVE *mv = (DR_MOVE *)prim_buf;
    DR_MODE *dm = (DR_MODE *)(prim_buf + 64);
    DR_AREA *da = (DR_AREA *)(prim_buf + 128);
    TILE *tl = (TILE *)(prim_buf + 192);
    RECT r;
    RECT tw;
    GpuSoftStats s;

    setup();
    ClearOTagR(ot, 4);
    /* drawn from ot[3] down: area, then the tile (white, 4 x 4 at (2,3)), then the move of it to (50,60), then a mode */
    r.x = 0;
    r.y = 0;
    r.w = 8;
    r.h = 8;
    SetDrawArea(da, &r);
    AddPrim(&ot[3], da);
    SetTile(tl);
    setRGB0(tl, 255, 255, 255);
    setXY0(tl, 2, 3);
    setWH(tl, 4, 4);
    AddPrim(&ot[2], tl);
    r.x = 2;
    r.y = 3;
    r.w = 4;
    r.h = 4;
    SetDrawMove(mv, &r, 50, 60);
    AddPrim(&ot[1], mv);
    tw.x = 0;
    tw.y = 0;
    tw.w = 8;
    tw.h = 8;
    SetDrawMode(dm, 0, 1, 0x20, &tw);
    AddPrim(&ot[0], dm);
    gpu_soft_install();
    DrawOTag(ot + 3);
    gpu_set_prim_sink(NULL, NULL);
    gpu_soft_stats(&s);
    CHECK(count_in(2, 3, 4, 4) == 16 && count_in(0, 0, 8, 8) == 16);
    CHECK(count_in(50, 60, 4, 4) == 16 && px(50, 60) == GRAY5(31) && count_in(46, 56, 12, 12) == 16);
    CHECK((gpu_soft_status() & 0x7FFu) == (0x20u | 0x200u));      /* page ABR 1, dither on, drawing to display off */
    gpu_soft_gp1(0x10000002u);
    CHECK(gpu_soft_gpuread() == 0x3FFu);                          /* window 8 x 8 at 0: masks (~7 & FFh) / 8 = 1Fh, offsets 0 */
    CHECK(s.fills == 0 && s.transfers == 1 && s.rects == 1);
}

static void test_hle_images(void) {
    RECT r;
    u8 *src = malloc(19);             /* exactly 9 halfwords plus a leading odd byte: the pointer is unaligned */
    u8 *back = malloc(18);
    u16 *vram;
    u32 i;
    u8 *big = malloc(2200);

    for (i = 0; i < 19; i++) {
        src[i] = (u8)(0x11 * (i + 1) + 3);
    }
    setup();
    r.x = 1022;
    r.y = 511;
    r.w = 3;
    r.h = 3;
    LoadImage(&r, src + 1);                      /* wraps in x and in y; the odd count's last word is padded */
    for (i = 0; i < 9; i++) {
        u16 want = (u16)(src[1 + 2 * i] | (src[2 + 2 * i] << 8));
        u32 x = (1022 + i % 3) & 1023;
        u32 y = (511 + i / 3) & 511;

        CHECK(px(x, y) == want);
    }
    CHECK(count_all() == 9 && !gpu_soft_xfer_pending());
    /* StoreImage reads it back into a buffer of exactly the size */
    memset(back, 0xCC, 18);
    StoreImage(&r, back);
    CHECK(memcmp(back, src + 1, 18) == 0);
    /* a longer transfer than one 256-word chunk: 100 x 11 halfwords = 2200 bytes: the data is a rolling pattern */
    for (i = 0; i < 2200; i++) {
        big[i] = (u8)(i * 7 + (i >> 8));
    }
    r.x = 200;
    r.y = 300;
    r.w = 100;
    r.h = 11;
    LoadImage(&r, big);
    vram = (u16 *)malloc(2200);
    CHECK(gpu_soft_read_vram(200, 300, 100, 11, vram) == 1 && memcmp(vram, big, 2200) == 0);
    free(vram);
    /* MoveImage copies, ClearImage fills (GP0(02h): the fill is in 16-pixel steps horizontally, psx-spx) */
    {
        RECT m;

        m.x = 200;
        m.y = 300;
        m.w = 100;
        m.h = 11;
        MoveImage(&m, 400, 10);
        vram = (u16 *)malloc(2200);
        CHECK(gpu_soft_read_vram(400, 10, 100, 11, vram) == 1 && memcmp(vram, big, 2200) == 0);
        free(vram);
        m.x = 16;
        m.y = 16;
        m.w = 16;
        m.h = 2;
        ClearImage(&m, 8, 16, 24);
        CHECK(px(16, 16) == P5(1, 2, 3) && px(31, 17) == P5(1, 2, 3) && px(15, 16) == 0 && px(32, 16) == 0
              && px(16, 18) == 0);
    }
    /* an empty rectangle does nothing at all, with a NULL pointer too; a rectangle larger than VRAM is a bug */
    {
        RECT e;
        GpuSoftStats s0, s1;

        e.x = 0;
        e.y = 0;
        e.w = 0;
        e.h = 5;
        gpu_soft_stats(&s0);
        LoadImage(&e, NULL);
        StoreImage(&e, NULL);
        MoveImage(&e, 1, 1);
        e.w = 5;
        e.h = -1;
        ClearImage(&e, 1, 1, 1);
        gpu_soft_stats(&s1);
        CHECK(s0.commands == s1.commands && !gpu_soft_xfer_pending());
    }
    CHECK(is_fatal(do_load_too_wide, src) && strstr(last_message, "LoadImage") != NULL);
    CHECK(is_fatal(do_store_null, NULL) && strstr(last_message, "StoreImage") != NULL);
    CHECK(DrawSync(0) == 0 && DrawSync(1) == 0);
    free(src);
    free(back);
    free(big);
}

/* the DISPENV `d` put, and the GP1(05h)..(08h) state it leaves */
static void put_disp(DISPENV *d, GpuSoftDisplay *dd) {
    PutDispEnv(d);
    gpu_soft_display(dd);
}

/* every expectation below is derived by hand from what the original library did in PCSX-Redux (tools/pc/redux_libgpu.py;
 * docs/pc-port/libgpu-hle.md, "libgpu HLE": the case named in each comment), not from this implementation */
static void test_hle_env(void) {
    DRAWENV e;
    DISPENV d;
    GpuSoftDisplay dd;
    u8 raw[sizeof(DRAWENV)];
    u32 i;

    /* sizes and the defaults: set-def-draw writes the first 0x1C bytes and leaves dr_env alone; dfe is 1 for h <= 256 */
    CHECK(sizeof(DRAWENV) == 92 && sizeof(DISPENV) == 20);
    memset(&e, 0xEE, sizeof(e));
    CHECK(SetDefDrawEnv(&e, 0, 0, 320, 240) == &e);
    CHECK(e.clip.x == 0 && e.clip.y == 0 && e.clip.w == 320 && e.clip.h == 240 && e.ofs[0] == 0 && e.ofs[1] == 0
          && e.tw.x == 0 && e.tw.y == 0 && e.tw.w == 0 && e.tw.h == 0 && e.tpage == 0x0A && e.dtd == 1 && e.dfe == 1
          && e.isbg == 0 && e.r0 == 0 && e.g0 == 0 && e.b0 == 0);
    memcpy(raw, &e, sizeof(raw));
    for (i = 0x1C; i < sizeof(raw); i++) {
        CHECK(raw[i] == 0xEE);
    }
    SetDefDrawEnv(&e, 16, 256, 320, 240);
    CHECK(e.clip.x == 16 && e.clip.y == 256 && e.ofs[0] == 16 && e.ofs[1] == 256);
    SetDefDrawEnv(&e, 0, 0, 256, 256);
    CHECK(e.dfe == 1);
    SetDefDrawEnv(&e, 0, 0, 256, 257);
    CHECK(e.dfe == 0);
    SetDefDrawEnv(&e, 0, 0, 640, 480);
    CHECK(e.dfe == 0);
    SetDefDrawEnv(&e, 0, 0, 320, -1);
    CHECK(e.dfe == 1);
    SetDefDrawEnv(&e, 0, 0, 320, 32768);
    CHECK(e.dfe == 0);          /* compared as a 32-bit int, not as the stored s16 */
    memset(&d, 0xEE, sizeof(d));
    CHECK(SetDefDispEnv(&d, 0, 240, 320, 240) == &d);
    CHECK(d.disp.x == 0 && d.disp.y == 240 && d.disp.w == 320 && d.disp.h == 240 && d.screen.x == 0 && d.screen.y == 0
          && d.screen.w == 0 && d.screen.h == 0 && d.isinter == 0 && d.isrgb24 == 0 && d.pad0 == 0 && d.pad1 == 0);

    /* PutDrawEnv, no background (put-draw): E3, E4, E5, E1, E2, E6 in dr_env.code, six words, the tag's link the end mark */
    setup();
    gpu_soft_stats_reset();
    SetDefDrawEnv(&e, 0, 0, 320, 240);
    CHECK(PutDrawEnv(&e) == &e);
    CHECK(getlen(&e.dr_env) == 6 && getaddr(&e.dr_env) == PSX_OT_END && e.dr_env.code[0] == 0xE3000000u
          && e.dr_env.code[1] == 0xE403BD3Fu && e.dr_env.code[2] == 0xE5000000u && e.dr_env.code[3] == 0xE100060Au
          && e.dr_env.code[4] == 0xE2000000u && e.dr_env.code[5] == 0xE6000000u);
    CHECK(stats().env == 6 && stats().commands == 6 && stats().fills == 0);
    CHECK((gpu_soft_status() & 0x7FFu) == 0x60Au);
    gpu_soft_gp1(0x10000003u);
    CHECK(gpu_soft_gpuread() == 0);
    gpu_soft_gp1(0x10000004u);
    CHECK(gpu_soft_gpuread() == ((239u << 10) | 319u));
    /* the new area is in force: a rectangle at (319,239) is drawn, at (320,0) it is not */
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(319, 239), WH(1, 1));
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(320, 0), WH(1, 1));
    CHECK(px(319, 239) == GRAY5(31) && px(320, 0) == 0);

    /* an offset, a texture window and a background with x and w multiples of 64: a FILL (02h), nine words (put-draw-bg2:
     * fill iff clip.x and the clamped w are both multiples of 64; the fill ignores the offset and the area) */
    setup();
    gpu_soft_stats_reset();
    SetDefDrawEnv(&e, 64, 32, 64, 48);
    e.ofs[0] = 20;
    e.ofs[1] = 30;
    e.tw.x = 8;
    e.tw.y = 16;
    e.tw.w = 32;
    e.tw.h = 64;
    e.tpage = 0x9AB;                    /* bits 0-8 and 11 reach E1h */
    e.dtd = 0;
    e.dfe = 0;
    e.isbg = 1;
    e.r0 = 8;
    e.g0 = 16;
    e.b0 = 24;
    PutDrawEnv(&e);
    CHECK(getlen(&e.dr_env) == 9 && e.dr_env.code[0] == 0xE3008040u && e.dr_env.code[1] == 0xE4013C7Fu
          && e.dr_env.code[2] == 0xE500F014u && e.dr_env.code[3] == (0xE1000000u | 0x9ABu)
          && e.dr_env.code[4] == 0xE201071Cu && e.dr_env.code[5] == 0xE6000000u && e.dr_env.code[6] == 0x02181008u
          && e.dr_env.code[7] == XY(64, 32) && e.dr_env.code[8] == WH(64, 48));
    CHECK(stats().env == 6 && stats().fills == 1 && stats().commands == 7);
    CHECK(px(64, 32) == P5(1, 2, 3) && px(127, 79) == P5(1, 2, 3) && px(63, 32) == 0 && px(128, 79) == 0
          && px(64, 80) == 0 && count_all() == 64 * 48);
    gpu_soft_gp1(0x10000005u);
    CHECK(gpu_soft_gpuread() == ((30u << 11) | 20u));
    gpu_soft_gp1(0x10000002u);
    CHECK(gpu_soft_gpuread() == (0x1Cu | (0x18u << 5) | (1u << 10) | (2u << 15)));
    /* the offset is added to a primitive's vertices, the clip is in force: a pixel at (50,5) + (20,30) lands at (70,35) */
    GP0(CMD(0x60, RGB(255, 255, 255)), XY(50, 5), WH(1, 1));
    CHECK(px(70, 35) == GRAY5(31));
    /* PutDrawEnv writes GP0(E6h) 0 every time: a mask setting does not survive it */
    GP0(E6(3));
    CHECK((gpu_soft_status() & 0x1800u) == 0x1800u);
    PutDrawEnv(&e);
    CHECK((gpu_soft_status() & 0x1800u) == 0);

    /* any other clip.x or w: a TILE (60h), which the drawing offset moves: its position is the clip's minus ofs, so it lands
     * on the clip; the size is clamped to 1023 x 511 (put-draw-bg2 / -bg-w / -bg-x / -bg-ofs: x = 16 tile, w = 17 tile,
     * w = 1024 tile of 1023, a negative w a fill of width 0, the kind independent of ofs, a fill's position independent
     * of it) */
    setup();
    gpu_soft_stats_reset();
    SetDefDrawEnv(&e, 16, 32, 64, 48);
    e.ofs[0] = 20;
    e.ofs[1] = 30;
    e.isbg = 1;
    e.r0 = 8;
    e.g0 = 16;
    e.b0 = 24;
    PutDrawEnv(&e);
    CHECK(getlen(&e.dr_env) == 9 && e.dr_env.code[6] == 0x60181008u && e.dr_env.code[7] == ((2u << 16) | 0xFFFCu)
          && e.dr_env.code[8] == WH(64, 48));
    CHECK(stats().fills == 0 && stats().commands == 7);
    /* the tile is sent at (16 - 20, 32 - 30) = (-4,2) and the offset puts it at (16,32), inside the area (16,32)-(79,79) */
    CHECK(px(16, 32) == P5(1, 2, 3) && px(79, 79) == P5(1, 2, 3) && px(15, 32) == 0 && px(16, 31) == 0 && px(80, 79) == 0
          && count_all() == 64 * 48);
    e.clip.x = 0;
    e.clip.w = 1024;
    e.clip.h = 600;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[6] == 0x60181008u && e.dr_env.code[7] == ((2u << 16) | 0xFFECu) && e.dr_env.code[8] == WH(1023, 511));
    e.clip.w = -64;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[6] == 0x02181008u && e.dr_env.code[8] == WH(0, 511));
    e.clip.x = -64;
    e.clip.w = 64;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[6] == 0x02181008u && e.dr_env.code[7] == ((32u << 16) | 0xFFC0u));
    e.clip.x = -16;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[6] == 0x60181008u);
    /* a texture window of a non-power-of-two size, and an empty one, take psx-spx's formula as it is (setdrawmode) */
    e.isbg = 0;
    e.tw.x = 0;
    e.tw.y = 0;
    e.tw.w = 21;
    e.tw.h = 21;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[4] == 0xE20003BDu);
    e.tw.w = 16;
    e.tw.h = 0;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[4] == 0xE200001Eu);
    /* the clamped corners (E3 / E4 of PutDrawEnv are SetDrawArea's) */
    e.clip.x = 1020;
    e.clip.y = 500;
    e.clip.w = 100;
    e.clip.h = 100;
    PutDrawEnv(&e);
    CHECK(e.dr_env.code[0] == 0xE307D3FCu && e.dr_env.code[1] == 0xE407FFFFu);

    /* PutDispEnv, 320 x 240 (put-disp-w / -screen): the default screen gives the display ranges 608..3168 (x) and 16..256
     * (y), whatever the width */
    setup();
    SetDefDispEnv(&d, 16, 256, 320, 240);
    CHECK(PutDispEnv(&d) == &d);
    gpu_soft_display(&dd);
    CHECK(dd.start_x == 16 && dd.start_y == 256 && dd.hrange_x1 == 608 && dd.hrange_x2 == 608 + 2560 && dd.vrange_y1 == 16
          && dd.vrange_y2 == 16 + 240 && dd.mode == 1);
    /* the start is 10 bits per axis */
    d.disp.x = 1025;
    d.disp.y = -1;
    put_disp(&d, &dd);
    CHECK(dd.start_x == 1 && dd.start_y == 0x1FF);       /* the library sends 10 bits (3FFh); this GPU keeps 9 for y */
    /* 256, 512, 640 wide, interlaced 24-bit 640 x 480 (put-disp-h, -rgb) */
    SetDefDispEnv(&d, 0, 0, 256, 240);
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 608 && dd.hrange_x2 == 608 + 2560 && dd.mode == 0);
    SetDefDispEnv(&d, 0, 0, 512, 240);
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 608 && dd.mode == 2);
    SetDefDispEnv(&d, 0, 0, 640, 480);
    d.isinter = 1;
    d.isrgb24 = 1;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 608 && dd.mode == (3 | 4 | 0x10 | 0x20));
    SetDefDispEnv(&d, 0, 0, 368, 240);
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 608 && dd.hrange_x2 == 608 + 2560 && dd.mode == 0x40);
    /* the vertical bits: 480 lines and interlace come from disp.h > 256 alone; isinter alone sets only the interlace bit */
    SetDefDispEnv(&d, 0, 0, 320, 256);
    put_disp(&d, &dd);
    CHECK(dd.mode == 1);
    SetDefDispEnv(&d, 0, 0, 320, 257);
    put_disp(&d, &dd);
    CHECK(dd.mode == (1 | 4 | 0x20));
    SetDefDispEnv(&d, 0, 0, 320, 240);
    d.isinter = 1;
    put_disp(&d, &dd);
    CHECK(dd.mode == (1 | 0x20));
    /* the width thresholds of the horizontal resolution, found one width at a time (put-disp-wfine); any width is accepted */
    {
        static const struct {
            s16 w;
            u8 mode;
        } widths[] = {{0, 0},    {-1, 0},   {100, 0},  {280, 0},   {281, 1},   {320, 1},   {352, 1},   {353, 0x40},
                      {384, 0x40}, {400, 0x40}, {401, 2}, {512, 2}, {560, 2}, {561, 3}, {640, 3}, {1024, 3}, {32767, 3}};

        for (i = 0; i < sizeof(widths) / sizeof(widths[0]); i++) {
            SetDefDispEnv(&d, 0, 0, widths[i].w, 240);
            put_disp(&d, &dd);
            CHECK(dd.mode == widths[i].mode);
        }
    }
    /* the screen offset and size: X1 = 608 + 10 x, X2 = X1 + 10 w, Y1 = 16 + y, Y2 = Y1 + h (put-disp-screen, -sx, -sw,
     * -sy, -sh) */
    SetDefDispEnv(&d, 0, 0, 320, 240);
    d.screen.x = 4;
    d.screen.y = 8;
    d.screen.w = 128;
    d.screen.h = 120;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 608 + 40 && dd.hrange_x2 == 608 + 40 + 1280 && dd.vrange_y1 == 24 && dd.vrange_y2 == 24 + 120);
    /* the clamps: X1 500..3290; X2 the unclamped sum, at least X1 + 80, at most 3290 */
    d.screen.x = -150;
    d.screen.w = 0;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 500 && dd.hrange_x2 == 608 - 1500 + 2560);
    d.screen.x = -1000;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 500 && dd.hrange_x2 == 580);
    d.screen.x = 300;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 3290 && dd.hrange_x2 == 3290);
    d.screen.x = 15;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x1 == 758 && dd.hrange_x2 == 3290);
    d.screen.x = 0;
    d.screen.w = 1;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x2 == 608 + 80);
    d.screen.w = 9;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x2 == 608 + 90);
    d.screen.w = -5;
    put_disp(&d, &dd);
    CHECK(dd.hrange_x2 == 608 + 80);
    /* Y1 16..256; Y2 the unclamped sum, at least Y1 + 2, at most 258 */
    d.screen.w = 0;
    d.screen.h = 0;
    d.screen.y = -10;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y1 == 16 && dd.vrange_y2 == 6 + 240);
    d.screen.y = -300;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y1 == 16 && dd.vrange_y2 == 18);
    d.screen.y = 3;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y1 == 19 && dd.vrange_y2 == 258);
    d.screen.y = 300;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y1 == 256 && dd.vrange_y2 == 258);
    d.screen.y = 0;
    d.screen.h = 2;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y2 == 18);
    d.screen.h = 100;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y2 == 116);
    d.screen.h = 241;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y2 == 257);
    d.screen.h = 300;
    put_disp(&d, &dd);
    CHECK(dd.vrange_y2 == 258);

    /* SetDispMask and ResetGraph (setdispmask, resetgraph) */
    SetDispMask(1);
    gpu_soft_display(&dd);
    CHECK(dd.display_off == 0 && (gpu_soft_status() & 0x00800000u) == 0);
    SetDispMask(0);
    gpu_soft_display(&dd);
    CHECK(dd.display_off == 1);
    SetDispMask(-1);
    gpu_soft_display(&dd);
    CHECK(dd.display_off == 0);
    GP0(E1(0x1FF));
    GP0(0xA0000000u, XY(0, 0), WH(2, 2));                /* a transfer waiting for data */
    CHECK(gpu_soft_xfer_pending());
    ResetGraph(1);                                       /* GP1(02h), GP1(01h): the transfer is cancelled, the settings stay */
    CHECK(!gpu_soft_xfer_pending() && (gpu_soft_status() & 0x1FFu) == 0x1FFu);
    ResetGraph(0);                                       /* GP1(00h): everything back, VRAM stays; then GP0(E1h) 3000h */
    CHECK(gpu_soft_status() == 0x14802000u);
    GP0(E1(0));
    ResetGraph(5);                                       /* GP1(00h) alone */
    CHECK(gpu_soft_status() == 0x14802000u);
    ResetGraph(3);
    CHECK(gpu_soft_status() == 0x14802000u);

    /* LoadImage selects the DMA direction as the original does (loadimage-words): none (0) up to 15 data words, which go
     * through GP0 one by one, and CPU-to-GPU (2) from 16 words on, whose blocks of 16 words go by DMA; PutDrawEnv and
     * DrawOTag select CPU-to-GPU. The ordering table cases are gputest's. */
    {
        static u8 pix[128];
        RECT r;

        r.x = 0;
        r.y = 0;
        r.w = 4;
        r.h = 4;                                         /* 8 words */
        LoadImage(&r, pix);
        CHECK(((gpu_soft_status() >> 29) & 3u) == 0);
        r.w = 8;
        r.h = 8;                                         /* 32 words: two blocks */
        LoadImage(&r, pix);
        CHECK(((gpu_soft_status() >> 29) & 3u) == 2);
        r.w = 4;
        r.h = 4;
        LoadImage(&r, pix);
        CHECK(((gpu_soft_status() >> 29) & 3u) == 0);
        PutDrawEnv(&e);
        CHECK(((gpu_soft_status() >> 29) & 3u) == 2);
    }
}

/* ---- the exit-test-1 scene: a synthetic TIM, LoadImage, a POLY_FT4, addPrim, ClearOTagR, DrawOTag ---------------- */

/* A TIM file as psx-spx's "TIM" section lays it out: ID 10h, flags (bits 0-2 pixel mode: 0 = 4-bit; bit 3: has a CLUT),
 * then the CLUT block and the image block, each {u32 block size including these 12 bytes, u16 x, y, w (in halfwords), h,
 * data}. Built here from a pattern, never from game data. */
#define TIM_W 16        /* texels */
#define TIM_H 8
#define TIM_X 512       /* where the image goes in VRAM (in halfwords: 4 per row of 16 texels) */
#define TIM_CLUT_X 0
#define TIM_CLUT_Y 480
#define TIM_SIZE (8 + 12 + 32 + 12 + (TIM_W / 4) * 2 * TIM_H)

static u32 tim_texel(u32 u, u32 v) {
    return (u + 2 * v) % 15 + 1;                        /* 1..15: never the transparent entry 0 */
}

static u16 tim_color(u32 i) {
    return (u16)P5(2 * i, i, 31 - i);                   /* never 0000h */
}

static void put16(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
}

static void put32(u8 *p, u32 v) {
    put16(p, v & 0xFFFFu);
    put16(p + 2, v >> 16);
}

static u32 get16(const u8 *p) {
    return (u32)p[0] | ((u32)p[1] << 8);
}

static u32 get32(const u8 *p) {
    return get16(p) | (get16(p + 2) << 16);
}

static void build_tim(u8 *tim) {
    u32 i, u, v;
    u8 *p = tim;

    put32(p, 0x10);
    put32(p + 4, 0x8);                                   /* 4-bit, has a CLUT */
    p += 8;
    put32(p, 12 + 32);
    put16(p + 4, TIM_CLUT_X);
    put16(p + 6, TIM_CLUT_Y);
    put16(p + 8, 16);
    put16(p + 10, 1);
    for (i = 0; i < 16; i++) {
        put16(p + 12 + 2 * i, tim_color(i));
    }
    p += 12 + 32;
    put32(p, 12 + (TIM_W / 4) * 2 * TIM_H);
    put16(p + 4, TIM_X);
    put16(p + 6, 0);
    put16(p + 8, TIM_W / 4);
    put16(p + 10, TIM_H);
    for (v = 0; v < TIM_H; v++) {
        for (u = 0; u < TIM_W; u += 4) {
            u32 half = tim_texel(u, v) | (tim_texel(u + 1, v) << 4) | (tim_texel(u + 2, v) << 8) | (tim_texel(u + 3, v) << 12);

            put16(p + 12 + (v * (TIM_W / 4) + u / 4) * 2, half);
        }
    }
}

/* the scene's pixels: the background fill of the environment, the textured quad (modulated by 80h, no dither) at
 * (20,20), the white tile at (60,30), everything else untouched */
#define SCENE_BG P5(4, 8, 12)

static void check_tim_scene(void) {
    u32 x, y;
    int ok = 1;

    for (y = 0; y < 64; y++) {
        for (x = 0; x < 80; x++) {
            u32 want = SCENE_BG;

            if (x >= 20 && x < 20 + TIM_W && y >= 20 && y < 20 + TIM_H) {
                want = tim_color(tim_texel(x - 20, y - 20));
            }
            if (x >= 60 && x < 64 && y >= 30 && y < 34) {
                want = GRAY5(31);
            }
            if (x >= 64) {
                want = SCENE_BG;
            }
            ok &= px(x, y) == want;
        }
    }
    CHECK(ok);
    CHECK(px(511, 255) == SCENE_BG && px(0, 256) == 0);      /* the background fill is the clip area, no more */
}

/* `ot` and `prim` hold the table (4 entries) and the primitives (POLY_FT4, TILE and DR_MODE back to back): ps1ram or a
 * PRIM_BUF buffer; `tim` is where the file sits in host memory */
static u32 run_tim_scene(u32 *ot, u8 *prim, const u8 *tim) {
    POLY_FT4 *ft4 = (POLY_FT4 *)prim;
    TILE *tl = (TILE *)(prim + sizeof(POLY_FT4));
    DR_MODE *dm = (DR_MODE *)(prim + sizeof(POLY_FT4) + sizeof(TILE));
    DRAWENV env;
    RECT rc, ri;
    const u8 *clut = tim + 8;
    const u8 *img = clut + get32(clut);

    CHECK(get32(tim) == 0x10 && (get32(tim + 4) & 7u) == 0 && (get32(tim + 4) & 8u) != 0);
    gpu_soft_reset();
    gpu_soft_install();
    ResetGraph(0);
    SetDefDrawEnv(&env, 0, 0, 512, 256);
    env.dtd = 0;
    env.isbg = 1;
    env.r0 = 0x20;
    env.g0 = 0x40;
    env.b0 = 0x60;
    PutDrawEnv(&env);
    setRECT(&rc, (s16)get16(clut + 4), (s16)get16(clut + 6), (s16)get16(clut + 8), (s16)get16(clut + 10));
    LoadImage(&rc, (u8 *)(clut + 12));
    setRECT(&ri, (s16)get16(img + 4), (s16)get16(img + 6), (s16)get16(img + 8), (s16)get16(img + 10));
    LoadImage(&ri, (u8 *)(img + 12));
    DrawSync(0);
    CHECK(px(TIM_X, 0) == (u32)(tim_texel(0, 0) | (tim_texel(1, 0) << 4) | (tim_texel(2, 0) << 8) | (tim_texel(3, 0) << 12))
          && px(TIM_CLUT_X + 5, TIM_CLUT_Y) == tim_color(5));

    ClearOTagR(ot, 4);
    memset(prim, 0, sizeof(POLY_FT4) + sizeof(TILE) + sizeof(DR_MODE));
    setPolyFT4(ft4);
    setRGB0(ft4, 0x80, 0x80, 0x80);
    setXY4(ft4, 20, 20, 20 + TIM_W, 20, 20, 20 + TIM_H, 20 + TIM_W, 20 + TIM_H);
    setUV4(ft4, 0, 0, TIM_W, 0, 0, TIM_H, TIM_W, TIM_H);
    ft4->tpage = (u16)getTPage(0, 0, TIM_X, 0);
    ft4->clut = (u16)getClut(TIM_CLUT_X, TIM_CLUT_Y);
    CHECK(ft4->tpage == 8 && ft4->clut == (u16)((480 << 6) | 0));
    addPrim(&ot[2], ft4);
    setTile(tl);
    setRGB0(tl, 255, 255, 255);
    setXY0(tl, 60, 30);
    setWH(tl, 4, 4);
    addPrim(&ot[1], tl);
    SetDrawMode(dm, 1, 0, (s32)getTPage(2, 0, 0, 0), NULL);
    addPrim(&ot[3], dm);
    DrawOTag(ot + 3);
    gpu_set_prim_sink(NULL, NULL);
    return gpu_soft_vram_hash();
}

static u32 exit_hash;

static void test_tim_scene(void) {
    u8 tim[TIM_SIZE];
    u8 *ram_tim = ps1ram + 0x1D0000;                     /* past anything the game would use: this program owns it */
    u32 *ram_ot = (u32 *)(ps1ram + 0x1C0000);
    u8 *ram_prim = ps1ram + 0x1C1000;
    u32 h_ram, h_buf;
    GpuSoftStats s;

    build_tim(tim);
    /* the file's own structure, read back the way a loader reads it */
    CHECK(sizeof(tim) == TIM_SIZE && get32(tim + 8) == 44 && get32(tim + 8 + 44) == 12 + 8 * 8);
    memcpy(ram_tim, tim, sizeof(tim));

    /* the primitives and the table in ps1ram, the file in ps1ram */
    h_ram = run_tim_scene(ram_ot, ram_prim, ram_tim);
    gpu_soft_stats(&s);
    CHECK(s.polygons == 1 && s.textured == 1 && s.rects == 1 && s.transfers == 2 && s.fills == 1);
    check_tim_scene();
    exit_hash = h_ram;

    /* the same in PRIM_BUF buffers and a file on the stack: the same pixels */
    h_buf = run_tim_scene((u32 *)ot_buf, prim_buf, tim);
    check_tim_scene();
    CHECK(h_buf == h_ram && h_ram == fnv_vram());
}

/* The reset the exported scenes start with (scenes.c): GP1(00h) and four GP0(02h) fills of 512 x 256 must clear a VRAM that
 * holds anything, which is what gpu_soft_reset's memset does; the single 400h x 200h fill the first version used is empty
 * under psx-spx's masking (width 400h -> 0, height 200h -> 0) and clears nothing. */
static void test_recorded_reset(void) {
    const u32 *fills;
    u32 n, i, nonzero = 0;
    const u16 *v;

    gpu_soft_reset();
    GP0(E6(3));                                  /* mask set and check: fills ignore them */
    GP0(CMD(0x02, RGB(255, 255, 255)), XY(0, 0), WH(512, 256));
    GP0(CMD(0x02, RGB(255, 255, 255)), XY(512, 0), WH(512, 256));
    GP0(CMD(0x02, RGB(255, 255, 255)), XY(0, 256), WH(512, 256));
    GP0(CMD(0x02, RGB(255, 255, 255)), XY(512, 256), WH(512, 256));
    CHECK(px(0, 0) == GRAY5(31) && px(1023, 511) == GRAY5(31) && px(512, 256) == GRAY5(31));

    gpu_soft_gp1(0x00000000u);
    GP0(CMD(0x02, 0), XY(0, 0), 0x02000400u);    /* the first version's clear: empty */
    CHECK(px(0, 0) == GRAY5(31) && px(1023, 511) == GRAY5(31));

    n = scenes_reset_fills(&fills);
    CHECK(n == 12);
    for (i = 0; i + 3 <= n; i += 3) {
        gp0n(fills + i, 3);
    }
    v = gpu_soft_vram();
    for (i = 0; i < (u32)GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H; i++) {
        nonzero += v[i] != 0;
    }
    CHECK(nonzero == 0);
}

/* ---- the GPU input capture (src/pc/gpu/gpucap.c) ---------------------------------------------------------------- */

static u16 cap_vram[GPU_SOFT_VRAM_W * GPU_SOFT_VRAM_H];
static u32 cap_played;

static void cap_note(u32 index, const char *name, u32 nwords, void *user) {
    (void)index;
    (void)name;
    (void)nwords;
    (void)user;
    cap_played++;
}

static int same_display(const GpuSoftDisplay *a, const GpuSoftDisplay *b) {
    return a->start_x == b->start_x && a->start_y == b->start_y && a->hrange_x1 == b->hrange_x1 && a->hrange_x2 == b->hrange_x2 &&
           a->vrange_y1 == b->vrange_y1 && a->vrange_y2 == b->vrange_y2 && a->mode == b->mode && a->display_off == b->display_off;
}

/* the state gpu_soft is in: VRAM kept in cap_vram, the environment and display next to it */
static void cap_state(GpuSoftEnv *env, GpuSoftDisplay *disp) {
    memcpy(cap_vram, gpu_soft_vram(), sizeof(cap_vram));
    gpu_soft_env(env);
    gpu_soft_display(disp);
}

/* plays `w` into a fresh gpu_soft and checks it ends in the state `env`/`disp`/cap_vram describe */
static int cap_replays(const u32 *w, u32 n, const GpuSoftEnv *env, const GpuSoftDisplay *disp) {
    GpuSoftEnv e2;
    GpuSoftDisplay d2;
    char err[200];
    int ok;

    gpu_soft_reset();
    ok = scenes_play_words(w, n, err, sizeof(err)) == 0;
    gpu_soft_env(&e2);
    gpu_soft_display(&d2);
    return ok && memcmp(cap_vram, gpu_soft_vram(), sizeof(cap_vram)) == 0 && memcmp(env, &e2, sizeof(e2)) == 0 && same_display(disp, &d2);
}

#ifdef _WIN32
/* open_memstream is absent in MinGW. Materialize the same synthetic capture after
 * the writer closes; no runtime implementation is changed by this test adapter. */
static void capture_close(FILE *f, u8 **data, size_t *size) {
    long n;
    CHECK(fflush(f) == 0);
    n = ftell(f);
    CHECK(n >= 0);
    *size = n < 0 ? 0 : (size_t)n;
    *data = malloc(*size + 1);
    CHECK(*data != NULL);
    rewind(f);
    if (*data) CHECK(fread(*data, 1, *size, f) == *size);
    fclose(f);
}
#endif

static void test_gpucap(void) {
    const u16 img[8] = {(u16)P5(31, 0, 0), (u16)P5(0, 31, 0), (u16)P5(0, 0, 31), (u16)P5(31, 31, 0), (u16)P5(0, 31, 31), (u16)P5(31, 0, 31),
                        (u16)P5(9, 17, 25), (u16)P5(30, 2, 12)};
    GpuSoftEnv env, env2;
    GpuSoftDisplay disp;
    char err[200];
    u32 *w, n, i;
    u8 *data;
    size_t size;
    FILE *mem;
    const u32 *fills;

    /* the environment words, hand-derived: each GP0(E1h..E6h) word masked to its field, the command byte put back */
    setup();
    GP0(E1(PAGE(5, 1, 2, 1) | E1_DITHER | 0x400u));
    GP0(0xE2012345u);
    GP0(E3(3, 4));
    GP0(E4(900, 500));
    GP0(E5(-5, 7));
    GP0(E6(1));
    gpu_soft_env(&env);
    CHECK(env.e[0] == (0xE1000000u | PAGE(5, 1, 2, 1) | 0x600u) && env.e[1] == 0xE2012345u && env.e[2] == E3(3, 4) &&
          env.e[3] == E4(900, 500) && env.e[4] == E5(-5, 7) && env.e[5] == 0xE6000001u);
    GP0(E6(2));
    gpu_soft_env(&env2);
    CHECK(env2.e[5] == 0xE6000002u && memcmp(env.e, env2.e, 5 * sizeof(u32)) == 0);
    GP0(E1(0x3000u | PAGE(1, 0, 0, 0)));            /* the flips are part of the draw mode */
    gpu_soft_env(&env2);
    CHECK(env2.e[0] == (0xE1000000u | 0x3000u | PAGE(1, 0, 0, 0)));
    gpu_soft_gp0((const u32[]){0xE1FFFFFFu}, 1);    /* bits beyond the 14 of the draw mode do not show */
    gpu_soft_env(&env2);
    CHECK(env2.e[0] == 0xE1003FFFu);

    /* state before the capture: an environment, a display area and something drawn */
    setup();
    GP0(E1(E1_DITHER | PAGE(3, 0, 0, 2)));
    GP0(E5(2, 3));
    GP0(CMD(0x38, RGB(255, 0, 0)), XY(10, 10), RGB(0, 255, 0), XY(60, 14), RGB(0, 0, 255), XY(20, 70), RGB(255, 255, 0), XY(64, 66));
    gpu_soft_gp1(0x03000000u);                  /* the display on (GP1(00h) leaves it blanked) */
    gpu_soft_gp1(0x08000001u);
    gpu_soft_gp1(0x06000000u | 0x260u | (0xC60u << 12));
    gpu_soft_gp1(0x07000000u | 0x10u | (0x100u << 10));
    gpu_soft_gp1(0x05000000u | 8u | (256u << 10));
    CHECK(gpucap_begin(err, sizeof(err)) == 0 && gpucap_active());
    CHECK(gpucap_begin(err, sizeof(err)) != 0 && strstr(err, "already") != NULL);

    /* inside the capture: an image uploaded in two calls, a textured quad from it, a polyline, a VRAM copy, a read, a display change */
    GP0(0xA0000000u, XY(192, 0), WH(8, 1), img[0] | ((u32)img[1] << 16), img[2] | ((u32)img[3] << 16));
    CHECK(gpu_soft_xfer_pending());
    gpu_soft_gp0((const u32[]){img[4] | ((u32)img[5] << 16), img[6] | ((u32)img[7] << 16)}, 2);
    GP0(E1(PAGE(3, 0, 0, 2)));
    GP0(CMD(0x2C, RGB(128, 128, 128)), XY(100, 100), UV(0, 0, 0), XY(116, 100), UV(7, 0, PAGE(3, 0, 0, 2)), XY(100, 112), UV(0, 0, 0),
        XY(116, 112), UV(7, 0, 0));
    GP0(CMD(0x48, RGB(0, 200, 100)), XY(0, 200), XY(50, 230), XY(90, 205), TERM);
    GP0(GP0_VV, XY(100, 100), XY(300, 300), WH(16, 12));
    GP0(0xC0000000u, XY(100, 100), WH(4, 2));
    for (i = 0; i < 4; i++) {
        (void)gpu_soft_gpuread();
    }
    gpu_soft_gp1(0x05000000u | 0u | (0u << 10));
    gpu_soft_gp1(0x03000001u);                  /* and blanked again */
    CHECK(gpucap_primitives() == 2);       /* the quad and the polyline; the copy and the upload are transfers */
    CHECK(gpucap_event_words() > 40);
    gpucap_end();
    CHECK(!gpucap_active());
    cap_state(&env, &disp);                                     /* the state the capture ended in */
    {
        u32 recorded = gpucap_event_words();

        GP0(CMD(0x02, RGB(1, 2, 3)), XY(0, 0), WH(16, 16));     /* after the end: not recorded */
        CHECK(gpucap_event_words() == recorded);
    }
    w = gpucap_scene_words(&n, err, sizeof(err));
    CHECK(w != NULL);
    if (w != NULL) {
        GpuSoftEnv e2;
        GpuSoftDisplay d2;

        /* structure: the reset (GP1 then the four recorded fills), then the upload of the whole VRAM */
        CHECK(w[0] == ((1u << 24) | 1u) && w[1] == 0);
        CHECK(scenes_reset_fills(&fills) == 12);
        for (i = 0; i < 4; i++) {
            CHECK(w[2 + 4 * i] == 3u && memcmp(w + 3 + 4 * i, fills + 3 * i, 3 * sizeof(u32)) == 0);
        }
        CHECK(w[18] == 3u && w[19] == 0xA0000000u && w[20] == 0 && w[21] == WH(1024, 512) && w[22] == ((2u << 24) | 262144u));
        /* the stream ends in the state the capture ended in: VRAM, environment and display exactly */
        CHECK(cap_replays(w, n, &env, &disp));
        CHECK(disp.start_x == 0 && disp.start_y == 0 && disp.display_off == 1 && env.e[0] == (0xE1000000u | PAGE(3, 0, 0, 2)));
        /* the quad (drawn at the offset 2,3) and the upload */
        CHECK(px(110, 110) != 0 && px(192, 0) == P5(31, 0, 0) && px(199, 0) == P5(30, 2, 12));
        /* the start alone (up to the display words) is the state before the capture */
        gpu_soft_reset();
        CHECK(scenes_play_words(w, 23 + 262144 + 12 + 6, err, sizeof(err)) == 0);
        gpu_soft_env(&e2);
        gpu_soft_display(&d2);
        CHECK(e2.e[0] == (0xE1000000u | E1_DITHER | PAGE(3, 0, 0, 2)) && e2.e[4] == E5(2, 3));
        CHECK(d2.start_x == 8 && d2.start_y == 256 && d2.mode == 1 && d2.hrange_x1 == 0x260 && d2.hrange_x2 == 0xC60 &&
              d2.vrange_y1 == 0x10 && d2.vrange_y2 == 0x100 && d2.display_off == 0);
        /* the gradient triangle was in; the upload and the quad were not */
        CHECK(px(30, 30) != 0 && px(192, 0) == 0 && px(110, 110) == 0);
        free(w);
    }

    /* the file form: written, parsed and played, in the same state */
#ifdef _WIN32
    mem = pc_test_capture();
#else
    mem = open_memstream((char **)(void *)&data, &size);
#endif
    CHECK(mem != NULL);
    if (mem != NULL) {
        u32 h_file;

        CHECK(gpucap_write(mem, "gpucap-test", err, sizeof(err)) == 0);
#ifdef _WIN32
        capture_close(mem, &data, &size);
#else
        fclose(mem);
#endif
        gpu_soft_reset();
        cap_played = 0;
        CHECK(scenes_play_image(data, size, cap_note, NULL, err, sizeof(err)) == 0 && cap_played == 1);
        h_file = gpu_soft_vram_hash();
        w = gpucap_scene_words(&n, err, sizeof(err));
        gpu_soft_reset();
        CHECK(w != NULL && scenes_play_words(w, n, err, sizeof(err)) == 0 && gpu_soft_vram_hash() == h_file);
        CHECK(size == 8 + 4 + 2 + 11 + 8 + 4 * (size_t)n && memcmp(data, "GPUSCN02", 8) == 0 && memcmp(data + 14, "gpucap-test", 11) == 0);
        free(w);
        /* negative controls: the parser refuses what is not a scenes file */
        CHECK(scenes_play_image(data, size - 4, cap_note, NULL, err, sizeof(err)) != 0 && strstr(err, "truncated") != NULL);
        data[0] ^= 1;
        CHECK(scenes_play_image(data, size, cap_note, NULL, err, sizeof(err)) != 0 && strstr(err, "magic") != NULL);
        data[0] ^= 1;
        memcpy(data, "GPUSCN01", 8);                      /* the old version is refused by name, not read */
        CHECK(scenes_play_image(data, size, cap_note, NULL, err, sizeof(err)) != 0 && strstr(err, "old scenes file") != NULL);
        memcpy(data, "GPUSCN02", 8);
        {
            u32 bad[2] = {(9u << 24) | 1u, 0};

            CHECK(scenes_play_words(bad, 2, err, sizeof(err)) != 0 && strstr(err, "chunk header") != NULL);
        }
        free(data);
    }
    {
        char name[200];

        memset(name, 'x', sizeof(name) - 1);
        name[sizeof(name) - 1] = 0;
#ifdef _WIN32
        mem = pc_test_capture();
#else
        mem = open_memstream((char **)(void *)&data, &size);
#endif
        CHECK(gpucap_write(mem, name, err, sizeof(err)) != 0);
#ifdef _WIN32
        capture_close(mem, &data, &size);
#else
        fclose(mem);
#endif
        free(data);
    }

    /* a capture refuses to start with a GP0(A0h) upload waiting for data, and one with a reset inside replays to the same VRAM */
    setup();
    GP0(0xA0000000u, XY(0, 0), WH(4, 2), 0x00020001u);
    CHECK(gpu_soft_xfer_pending() && gpucap_begin(err, sizeof(err)) != 0 && strstr(err, "waiting") != NULL && !gpucap_active());
    gpu_soft_gp1(0x01000000u);
    setup();
    GP0(CMD(0x02, RGB(0, 90, 0)), XY(0, 0), WH(64, 64));
    CHECK(gpucap_begin(err, sizeof(err)) == 0);
    gpu_soft_reset();                                           /* recorded as GP1(00h) and the four fills */
    GP0(E3(0, 0));
    GP0(E4(255, 255));
    GP0(CMD(0x20, RGB(200, 100, 50)), XY(5, 5), XY(50, 8), XY(20, 40));
    gpucap_end();
    cap_state(&env, &disp);
    w = gpucap_scene_words(&n, err, sizeof(err));
    CHECK(w != NULL && cap_replays(w, n, &env, &disp));
    CHECK(gpu_soft_vram()[0] == 0 && gpu_soft_vram()[10 * 1024 + 20] != 0);     /* the first fill's green is gone: the reset cleared it */
    free(w);

    /* a packet the ordering-table walker delivers (gpu_soft_sink) is announced by a metadata chunk (kind 4, its word count) that no player
     * feeds to a GPU; a command sent directly is not announced. The words are exactly the ones gpu_soft received: a game's own NOP, direct
     * or inside a packet, is a command like any other (here with the bit pattern the earlier marker used) */
    setup();
    CHECK(gpucap_begin(err, sizeof(err)) == 0);
    GP0(E3(0, 0));                                              /* direct */
    GP0(0x00540001u);                                           /* a direct NOP of the game's */
    {
        const u32 pkt[4] = {CMD(0x20, RGB(10, 200, 30)), XY(40, 40), XY(80, 44), XY(50, 90)};
        const u32 nop[1] = {0x00540001u};

        gpu_soft_sink(pkt, 4, NULL);                            /* through the walker's sink */
        gpu_soft_sink(nop, 1, NULL);                            /* the same NOP inside a packet */
    }
    GP0(CMD(0x60, RGB(200, 10, 30)), XY(100, 100), WH(8, 8));  /* direct again: no metadata */
    gpucap_end();
    cap_state(&env, &disp);
    w = gpucap_scene_words(&n, err, sizeof(err));
    CHECK(w != NULL);
    if (w != NULL) {
        u32 at = 23 + 262144 + 12 + 6 + 2;      /* past the start state, then E3 */
        u32 metas = 0, nops = 0, direct = 0, ot_cmds = 0, after_meta = 0;

        CHECK(w[at - 2] == 1u && w[at - 1] == E3(0, 0));
        while (at < n) {
            u32 count = w[at] & ((1u << 24) - 1u), kind = w[at] >> 24;

            CHECK(kind <= 4u && at + 1 + count <= n);
            if (kind == 4u) {
                CHECK(count == 1 && (w[at + 1] == 4u || w[at + 1] == 1u));      /* the two packets' word counts */
                metas++;
                after_meta = w[at + 1];
            } else if (kind == 0 && w[at + 1] == 0x00540001u) {
                nops++;
                if (after_meta != 0) {
                    ot_cmds++;
                }
                after_meta = 0;
            } else if (kind == 0 && (w[at + 1] >> 24) == 0x60u) {
                direct++;
            } else if (kind == 0 && (w[at + 1] >> 24) == 0x20u) {
                CHECK(after_meta == 4u && count == 4u);                          /* the packet's command follows its metadata */
                ot_cmds++;
                after_meta = 0;
            }
            at += 1 + count;
        }
        CHECK(metas == 2 && nops == 2 && ot_cmds == 2 && direct == 1 && at == n);
        CHECK(cap_replays(w, n, &env, &disp));                  /* the replay reaches the capture's state: the metadata went nowhere */
        free(w);
    }

    /* an upload whose header and data come in two packets (the data is a delivery of its own): the capture holds the words as gpu_soft
     * received them, no word between the header and its data, and the replay ends in the capture's VRAM */
    setup();
    CHECK(gpucap_begin(err, sizeof(err)) == 0);
    {
        const u32 head[3] = {0xA0000000u, XY(16, 16), WH(4, 2)};
        const u32 data[4] = {0x7FFF0001u, 0x001F03E0u, 0x03FF7C00u, 0x00007FFFu};

        gpu_soft_sink(head, 3, NULL);
        CHECK(gpu_soft_xfer_pending());
        gpu_soft_sink(data, 4, NULL);
        CHECK(!gpu_soft_xfer_pending());
    }
    gpucap_end();
    cap_state(&env, &disp);
    w = gpucap_scene_words(&n, err, sizeof(err));
    CHECK(w != NULL && gpu_soft_vram()[16 * 1024 + 16] == 0x0001u && gpu_soft_vram()[17 * 1024 + 16] == 0x7C00u);
    if (w != NULL) {
        u32 at = 23 + 262144 + 12 + 6, kinds[8], k = 0;

        while (at < n && k < 8) {
            kinds[k++] = w[at] >> 24;
            at += 1 + (w[at] & ((1u << 24) - 1u));
        }
        CHECK(at == n && k == 4 && kinds[0] == 4u && kinds[1] == 0u && kinds[2] == 4u && kinds[3] == 2u);    /* meta, header, meta, image */
        CHECK(cap_replays(w, n, &env, &disp));
        free(w);
    }
}

/* `pc_gpusoft --export-scenes DIR`: the scenes for the comparison with PCSX-Redux (scenes.h; tools/pc/redux_vram.py): the
 * two scenes above and the sweeps of sweeps.c. Nothing is checked here; the VRAM of every scene is saved as it is. */
static int export_scenes(const char *dir) {
    u8 tim[TIM_SIZE];
    u8 *ram_tim = ps1ram + 0x1D0000;
    u32 *ram_ot = (u32 *)(ps1ram + 0x1C0000);
    u8 *ram_prim = ps1ram + 0x1C1000;

    if (scenes_open(dir) != 0) {
        return 2;
    }
    scenes_begin("ot-scene", 0, 0);
    gpu_default_sink_reset();
    build_and_draw_scene();
    scenes_end();
    build_tim(tim);
    memcpy(ram_tim, tim, sizeof(tim));
    scenes_begin("tim-scene", 0, 0);
    run_tim_scene(ram_ot, ram_prim, ram_tim);
    scenes_end();
    scenes_sweeps();
    return scenes_close() == 0 ? 0 : 1;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--export-scenes") == 0) {
        return export_scenes(argv[2]);
    }
    if (argc == 4 && strcmp(argv[1], "--play-scenes") == 0) {
        return scenes_play_file(argv[2], argv[3]);
    }
    if (argc != 1) {
        fprintf(stderr, "usage: pc_gpusoft [--export-scenes DIR | --play-scenes FILE DIR]\n");
        return 2;
    }
    test_gp1_and_status();
    test_decoder_lengths();
    test_overrun();
    test_fill();
    test_triangles();
    test_quads();
    test_gouraud();
    test_semi_transparency();
    test_mask_bit();
    test_draw_to_display();
    test_area_offset_limits();
    test_lines();
    test_rects();
    test_transfers();
    test_tex_4bit();
    test_tex_8bit();
    test_tex_15bit();
    test_tex_semi();
    test_tex_modulate();
    test_tex_window();
    test_tex_rects();
    test_tex_polygons();
    test_tex_dither();
    test_measured_rules();
    test_tex_page_state();
    test_scene();
    test_hle_packets();
    test_hle_in_table();
    test_hle_images();
    test_hle_env();
    test_tim_scene();
    test_recorded_reset();
    test_gpucap();
    if (n_failed != 0) {
        printf("pc-gpusoft: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-gpusoft: scene VRAM hash 0x%08x (FNV-1a 32, 1 MiB, little-endian words)\n", scene_hash);
    printf("pc-gpusoft: exit-test-1 scene VRAM hash 0x%08x (synthetic 4-bit TIM, POLY_FT4, ps1ram and PRIM_BUF alike)\n",
           exit_hash);
    printf("pc-gpusoft: PASS (%d checks)\n", n_checks);
    return 0;
}
