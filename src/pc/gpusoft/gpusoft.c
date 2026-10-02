/* Test of the software GPU (`make pc-test`): src/pc/gpu/gpu_soft.c on small synthetic scenes. The expected values are
 * worked out by hand from psx-spx (the rules, then the pixels), not read back from the implementation: where a number
 * comes from a choice psx-spx leaves open (docs/pc-port.md, "Software GPU") the comment says so. No SDL3, no game
 * code. Prints the scene checksum and one summary line; exit 0 if every check passed, 1 otherwise. */
#include "psyq/libgpu.h"

#include "gpu_classic.h"
#include "gpu_soft.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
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

#define XY(x, y) (((((u32)(y)) & 0x7FFu) << 16) | (((u32)(x)) & 0x7FFu))
#define WH(w, h) (((u32)(h) << 16) | (u32)(w))
#define RGB(r, g, b) (((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))
#define CMD(c, rgb) (((u32)(c) << 24) | (rgb))
#define P5(r, g, b) ((u32)(r) | ((u32)(g) << 5) | ((u32)(b) << 10))
#define GRAY5(v) P5(v, v, v)

#define E1(v) (0xE1000000u | (u32)(v))
#define E3(x, y) (0xE3000000u | ((u32)(y) << 10) | (u32)(x))
#define E4(x, y) (0xE4000000u | ((u32)(y) << 10) | (u32)(x))
#define E5(x, y) (0xE5000000u | (((u32)(y) & 0x7FFu) << 11) | ((u32)(x) & 0x7FFu))
#define E6(v) (0xE6000000u | (u32)(v))

#define E1_ABR(n) ((u32)(n) << 5)
#define E1_DITHER 0x200u

/* GP0(80h), VRAM->VRAM; not written as a literal: the lint reads 0x80000000 as a PS1 address */
#define GP0_VV (0x80u << 24)

#define TERM 0x55555555u   /* a polyline terminator word: (w & F000F000h) == 50005000h */

/* the words go through a heap copy of exactly their size: a decoder that reads past `count` is a heap overflow the
 * sanitizer build sees */
static u32 gp0n(const u32 *w, u32 n) {
    u32 *copy = malloc((size_t)n * sizeof(u32));
    u32 r;

    memcpy(copy, w, (size_t)n * sizeof(u32));
    r = gpu_soft_gp0(copy, n);
    free(copy);
    return r;
}

#define GP0(...) gp0n((const u32[]){__VA_ARGS__}, (u32)(sizeof((const u32[]){__VA_ARGS__}) / sizeof(u32)))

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
    CHECK(s.textured_skipped == 32);                    /* 16 textured polygons, 16 textured rectangles */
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
    setup();
    GP0(E5(600, 0));
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(-512, 0), XY(512, 0), XY(0, 10));        /* dx = 1024: not drawn */
    CHECK(count_all() == 0 && stats().dropped_size == 1);
    GP0(CMD(0x20, RGB(255, 255, 255)), XY(-512, 0), XY(511, 0), XY(0, 10));        /* dx = 1023: drawn */
    CHECK(px(600, 5) != 0 && stats().dropped_size == 1);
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
    /* the quad (-600,0) (-600,6) (-100,0) (600,6): the diagonal v1-v3 is 1200 wide, so the second triangle is not
     * drawn (counted) and the first, with the offset 700 (100,0) (100,6) (600,0), is (the per-triangle choice): row 3
     * runs from x = 100 to its hypotenuse at 350 */
    setup();
    GP0(E5(700, 0));
    GP0(CMD(0x28, RGB(255, 255, 255)), XY(-600, 0), XY(-600, 6), XY(-100, 0), XY(600, 6));
    CHECK(stats().dropped_size == 1 && px(200, 3) != 0 && px(500, 3) == 0 && px(900, 3) == 0);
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
    /* and a shaded one running the other way, right to left: the same colour at the same pixel */
    setup();
    GP0(CMD(0x50, RGB(0xF8, 0xF8, 0xF8)), XY(8, 0), RGB(0, 0, 0), XY(0, 0));
    CHECK(row_is(0, 0, ramp, 9));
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

    /* VRAM->VRAM: an overlapping copy gives every pixel its source's old value */
    setup();
    GP0(0xA0000000u, XY(0, 0), WH(4, 1), 0x000B000Au, 0x000D000Cu);
    GP0(GP0_VV, XY(0, 0), XY(1, 0), WH(4, 1));
    CHECK(px(0, 0) == 0xA && px(1, 0) == 0xA && px(2, 0) == 0xB && px(3, 0) == 0xC && px(4, 0) == 0xD);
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

int main(void) {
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
    test_scene();
    if (n_failed != 0) {
        printf("pc-gpusoft: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-gpusoft: scene VRAM hash 0x%08x (FNV-1a 32, 1 MiB, little-endian words)\n", scene_hash);
    printf("pc-gpusoft: PASS (%d checks)\n", n_checks);
    return 0;
}
