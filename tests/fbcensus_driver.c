/* The framebuffer census (src/pc/gpu/fbcensus.c) on synthetic GPU streams, for tests/test_vk_fbcensus.py: built straight from the
 * sources with the host gcc, no game and no SDL3. `fbcensus_driver MODE` plays one stream into the software GPU and prints the
 * census table (the format tools/pc/vk_fbcensus.py reads) on stdout:
 *   cases   each of the cases the census knows, once: a textured polygon sampling the last display buffer (TEX), a textured rectangle
 *           whose page only overlaps it (TEXPAGE), one whose palette row lies in the display buffer (CLUT), a VRAM-to-VRAM copy
 *           (COPY), a VRAM read (READ), an upload into the display buffer (UPLOAD);
 *   empty   the same set-up with drawing, a texture, an upload and a fill that never touch the picture: no row;
 *   target  an off-screen drawing area used as a texture in the same frame, the next one and the one after (drawn, drawn-last, none);
 *   more    an upload over an off-screen area drawn to in this frame (UPLOAD, target drawn), then an ordering-table packet cut short
 *           (2 words of a 7-word polygon: an overrun, nothing drawn) followed by a directly sent textured rectangle, which must be a
 *           direct row and not the cut packet's;
 *   off     the `cases` stream without the census started: no row, no frame;
 *   stage   one ordering-table packet and one direct read, each sent twice in stage 5 and twice in stage 6, nothing else changed:
 *           a row per stage;
 *   wrap    accesses of which only the part that wraps at a VRAM edge, or inside the texture page, lies in the picture: an upload, a
 *           read, a copy's source, a copy's destination, a page at the right edge, a sprite whose U passes 255, an 8-bit palette row
 *           at the right edge, a texture over a fill that wraps;
 *   variants  the forms of the commands `cases` does not hold: a textured quad, a Gouraud triangle and quad, a sprite under a texture
 *           window, an 8-bit palette row in the picture, a 15-bit texture whose palette word points into the picture (no row), the
 *           1x1, 8x8 and 16x16 rectangles, a copy whose destination only was drawn to;
 *   areas N   N fills of different rectangles in one frame (the hook keeps 16 drawn areas a frame: `area_over` counts the rest).
 * Without a table:
 *   reads N   N different VRAM reads; prints `rows=R dropped=D` (the hook's table holds FBCENSUS_MAX_ROWS rows);
 *   regions SEED COUNT   COUNT random accesses of each kind (upload, read, copy, fill, textured rectangle in 15, 8 and 4 bits, the
 *           same under a texture window, textured polygon, palette row in 4 and 8 bits): the regions fbcensus_access gives for the
 *           command against the pixels the software GPU really read or wrote, seen from outside the GPU (a mask bit or a pattern
 *           laid in VRAM before the command, the picture read after it). One line per kind; exit 1 with the first difference.
 * The writer pc_game uses (fbcensus_begin_dir), which prints nothing on stdout:
 *   name unix|windows LEG       the table's name for the press file LEG by that system's path rules, or `refused: <message>` (exit 3);
 *   dir DIR [LEG]               the `cases` stream with the table left to the writer: DIR/<name>.fbcensus.tsv at exit (exit 2 with the
 *                               message when the census does not start);
 *   swap DIR LEG MOVED ALT      the same, and once the census has started DIR is renamed to MOVED and DIR becomes a link to ALT. */
#include "common.h"
#include "fbcensus.h"
#include "gpu_soft.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static u32 frames;

static u32 pass(void) {
    return 100 + frames;
}

static s32 stage_now = 5;

static s32 stage(void) {
    return stage_now;
}

static void gp0(u32 a) {
    gpu_soft_gp0(&a, 1);
}

static u32 xy(u32 x, u32 y) {
    return (y << 16) | x;
}

/* display start (GP1 05h): one frame */
static void flip(u32 x, u32 y) {
    gpu_soft_gp1(0x05000000u | (y << 10) | x);
    frames++;
}

static void area(u32 x1, u32 y1, u32 x2, u32 y2) {
    gp0(0xE3000000u | (y1 << 10) | x1);
    gp0(0xE4000000u | (y2 << 10) | x2);
}

static void flat_triangle(void) {
    u32 w[4] = {0x20808080u, xy(1, 1), xy(9, 1), xy(1, 9)};

    gpu_soft_gp0(w, 4);
}

/* a textured rectangle (GP0 64h), sent directly */
static void sprite(u32 u, u32 v, u32 clut, u32 w, u32 h) {
    u32 p[4] = {0x64808080u, xy(2, 2), (clut << 16) | (v << 8) | u, xy(w, h)};

    gpu_soft_gp0(p, 4);
}

static void upload(u32 x, u32 y) {
    u32 p[4] = {0xA0000000u, xy(x, y), xy(2, 1), 0x7FFF7FFFu};

    gpu_soft_gp0(p, 4);
}

static void setup(void) {
    gpu_soft_reset();
    gpu_soft_gp1(0x08000001u);                  /* 320 x 240 */
    flip(0, 0);
    flip(0, 240);                               /* shown: (0,240); the buffer before: (0,0) */
    area(0, 0, 319, 239);
}

static void cases(void) {
    /* an ordering-table packet in PS1 RAM at 0x1000: POLY_FT3, 15-bit page 0 (texels = VRAM words), U/V 10..50 */
    u32 *p = (u32 *)(void *)(ps1ram + 0x1000);
    u32 copy[4] = {0x80000000u, xy(0, 0), xy(640, 256), xy(16, 16)};
    u32 read[3] = {0xC0000000u, xy(700, 300), xy(2, 1)};

    setup();
    p[0] = 0x24808080u;
    p[1] = xy(1, 1);
    p[2] = (10u << 8) | 10u;
    p[3] = xy(9, 1);
    p[4] = (0x100u << 16) | (10u << 8) | 50u;
    p[5] = xy(1, 9);
    p[6] = (50u << 8) | 10u;
    gpu_soft_sink(p, 7, NULL);
    gp0(0xE1000104u);                           /* 15-bit page at (256,0): texels 200..207 are VRAM x 456..463 */
    sprite(200, 0, 0, 8, 8);
    gp0(0xE100000Au);                           /* 4-bit page at (640,0), the palette row at (0,250): in the shown buffer */
    sprite(0, 0, 250u << 6, 8, 8);
    gpu_soft_gp0(copy, 4);
    gpu_soft_gp0(read, 3);
    (void)gpu_soft_gpuread();
    upload(100, 300);
    upload(700, 10);                            /* a texture upload: no case */
}

static void empty(void) {
    u32 fill[3] = {0x02000000u, xy(0, 0), xy(320, 240)};

    setup();
    gpu_soft_gp0(fill, 3);
    flat_triangle();
    gp0(0xE100010Au);                           /* 15-bit page at (640,0) */
    sprite(0, 0, 0, 16, 16);
    gp0(0xE100000Au);                           /* 4-bit page at (640,0), the palette at (640,300) */
    sprite(0, 0, (300u << 6) | 40u, 16, 16);
    upload(700, 10);
}

static void target(void) {
    int i;

    setup();
    area(512, 256, 575, 319);                   /* an off-screen drawing area */
    flat_triangle();
    area(0, 0, 319, 239);
    gp0(0xE1000118u);                           /* 15-bit page at (512,256) */
    for (i = 0; i < 3; i++) {
        sprite(0, 0, 0, 16, 16);                /* the frame it was drawn in, the next, the one after */
        flip(0, (u32)(i & 1) * 240u);
    }
}

static void more(void) {
    u32 *p = (u32 *)(void *)(ps1ram + 0x1000);

    setup();
    area(512, 256, 575, 319);                   /* an off-screen drawing area */
    flat_triangle();
    area(0, 0, 319, 239);
    upload(520, 260);
    p[0] = 0x24808080u;
    p[1] = xy(1, 1);
    gpu_soft_sink(p, 2, NULL);                  /* cut short: the GPU counts an overrun and draws nothing */
    gp0(0xE1000104u);                           /* 15-bit page at (256,0), as in `cases` */
    sprite(200, 0, 0, 8, 8);
}

static void upload_wh(u32 x, u32 y, u32 w, u32 h) {
    u32 p[3] = {0xA0000000u, xy(x, y), xy(w, h)};
    u32 data = 0x7FFF7FFFu, k;

    gpu_soft_gp0(p, 3);
    for (k = 0; k < (w * h + 1u) / 2u; k++) {
        gpu_soft_gp0(&data, 1);
    }
}

/* POLY_FT3 words at `p`: 15-bit page 0 (texels = VRAM words), U/V 10..50, as in `cases` */
static void ft3(u32 *p) {
    p[0] = 0x24808080u;
    p[1] = xy(1, 1);
    p[2] = (10u << 8) | 10u;
    p[3] = xy(9, 1);
    p[4] = (0x100u << 16) | (10u << 8) | 50u;
    p[5] = xy(1, 9);
    p[6] = (50u << 8) | 10u;
}

static void stages(void) {
    /* a packet in the stage overlays' window (PS1 address 0x80140010): the tool names it from the stage's own symbol file */
    u32 *p = (u32 *)(void *)(ps1ram + 0x140010);
    u32 read[3] = {0xC0000000u, xy(700, 300), xy(2, 1)};
    int k;

    setup();
    ft3(p);
    for (k = 0; k < 4; k++) {
        stage_now = 5 + (k & 1);
        flip(0, 240);                           /* the same display start: only the frame and the stage move on */
        gpu_soft_sink(p, 7, NULL);
        gpu_soft_gp0(read, 3);
    }
    stage_now = 5;
}

static void wrap(void) {
    u32 read[3] = {0xC0000000u, xy(1000, 500), xy(30, 20)};
    u32 copy_src[4] = {0x80000000u, xy(1010, 300), xy(800, 300), xy(20, 4)};      /* to a place no page of this stream holds */
    u32 copy_dst[4] = {0x80000000u, xy(700, 400), xy(1010, 500), xy(20, 20)};
    u32 fill[3] = {0x02000000u, xy(1008, 484), xy(32, 4)};

    setup();
    upload_wh(1000, 10, 32, 1);                 /* x 1000..1023 and 0..7: the last eight words lie in the buffer at (0,0) */
    gpu_soft_gp0(read, 3);                      /* x 1000..1023, 0..5; y 500..511, 0..7 */
    gpu_soft_gp0(copy_src, 4);                  /* the source's x 0..5 lie in the shown buffer */
    gpu_soft_gp0(copy_dst, 4);                  /* the destination's x 0..5, y 0..7 lie in the buffer at (0,0) */
    gp0(0xE100010Fu);                           /* 15-bit page at (960,0): its texels 64..255 are VRAM x 0..191 */
    sprite(100, 0, 0, 8, 8);
    gp0(0xE1000104u);                           /* 15-bit page at (256,0); U 250..255 then 0..73: only the second part is in the buffer */
    sprite(250, 0, 0, 80, 8);
    gp0(0xE100008Au);                           /* 8-bit page at (640,0), the palette's 256 words from (1008,100): x 1008..1023, 0..239 */
    sprite(0, 0, (100u << 6) | 63u, 8, 8);
    gpu_soft_gp0(fill, 3);                      /* x 1008..1023 and 0..15, below both buffers */
    gp0(0xE1000110u);                           /* 15-bit page at (0,256): V 228 is line 484 */
    sprite(0, 228, 0, 8, 4);
}

static void variants(void) {
    u32 quad[9] = {0x2C808080u, xy(1, 1), (10u << 8) | 10u, xy(9, 1), (0x100u << 16) | (10u << 8) | 50u, xy(1, 9), (60u << 8) | 10u,
                   xy(9, 9), (60u << 8) | 50u};
    u32 gtri[9] = {0x34808080u, xy(1, 1), (20u << 8) | 20u, 0x808080u, xy(9, 1), (0x100u << 16) | (20u << 8) | 30u, 0x808080u, xy(1, 9),
                   (40u << 8) | 20u};
    u32 gquad[12] = {0x3C808080u, xy(1, 1), (100u << 8) | 5u, 0x808080u, xy(9, 1), (0x100u << 16) | (100u << 8) | 9u, 0x808080u, xy(1, 9),
                     (120u << 8) | 5u, 0x808080u, xy(9, 9), (130u << 8) | 9u};
    u32 sized[3] = {0, xy(2, 2), (70u << 8) | 70u};
    u32 copy[4] = {0x80000000u, xy(700, 300), xy(520, 260), xy(16, 16)};
    u32 k;

    setup();
    gpu_soft_gp0(quad, 9);
    gpu_soft_gp0(gtri, 9);
    gpu_soft_gp0(gquad, 12);
    gp0(0xE1000100u);                           /* 15-bit page at (0,0) */
    gp0(0xE200081Fu);                           /* texture window: U = (U AND 7) OR 16, V as it is */
    sprite(200, 30, 0, 8, 8);
    gp0(0xE2000000u);
    gp0(0xE100008Au);                           /* 8-bit page at (640,0), the palette's 256 words at (0,50) */
    sprite(0, 0, 50u << 6, 8, 8);
    gp0(0xE100010Au);                           /* 15-bit page at (640,0): the palette word (line 60) is not used */
    sprite(0, 0, 60u << 6, 8, 8);
    gp0(0xE1000100u);
    for (k = 1; k < 4; k++) {
        sized[0] = 0x64808080u | (k << 27);     /* 6Ch 1x1, 74h 8x8, 7Ch 16x16 */
        gpu_soft_gp0(sized, 3);
    }
    area(512, 256, 575, 319);                   /* an off-screen drawing area */
    flat_triangle();
    area(0, 0, 319, 239);
    gpu_soft_gp0(copy, 4);                      /* the source nowhere, the destination in the area drawn to */
}

static void areas(u32 n) {
    u32 fill[3] = {0x02000000u, 0, xy(16, 4)};
    u32 k;

    setup();
    for (k = 0; k < n; k++) {
        fill[1] = xy(320 + 16 * k, 480);
        gpu_soft_gp0(fill, 3);
    }
}

static void reads(u32 n) {
    u32 read[3] = {0xC0000000u, 0, xy(2, 1)};
    u32 k;

    setup();
    for (k = 0; k < n; k++) {
        read[1] = xy(k & 1023u, 256 + ((k >> 10) & 255u));
        read[2] = xy(2 + (k >> 18), 1);
        gpu_soft_gp0(read, 3);
    }
}

/* ---- regions: fbcensus_access against the software GPU's own pixels ------------------------------------------------------------ */

#define VW GPU_SOFT_VRAM_W
#define VH GPU_SOFT_VRAM_H
#define NPIX (VW * VH)
#define TAG 0x4000u             /* on every pattern word: a value without it did not come from the pattern */
#define MARK 0x2000u            /* the drawing block before the command */

static u16 *vr;                 /* the software GPU's VRAM (written here only to lay a background before a command) */
static u8 got[NPIX], want[NPIX], wrote[NPIX];
static u16 accx[NPIX], accy[NPIX];
static u32 rs;
static u32 st_multi, st_equal, st_empty;
static const char *kind_now;
static u32 case_now;
static u32 dbg_w[16], dbg_n;
static GpuSoftEnv dbg_env;
static u32 tap_reads;

static u32 rnd(u32 n) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return n != 0 ? rs % n : 0;
}

/* a coordinate: near an edge half of the time */
static u32 edge(u32 max) {
    switch (rnd(4)) {
    case 0:
        return rnd(48);
    case 1:
        return max - 1u - rnd(48);
    default:
        return rnd(max);
    }
}

/* a raw 16-bit size field: 0 (the maximum), small, large, and with bits above the field */
static u32 raw_size(u32 max) {
    u32 v;

    switch (rnd(10)) {
    case 0:
        v = 0;
        break;
    case 1:
        v = max - rnd(8);
        break;
    case 2:
    case 3:
        v = 1u + rnd(300);
        break;
    default:
        v = 1u + rnd(64);
        break;
    }
    if (rnd(4) == 0) {
        v += max * (1u + rnd(3));
    }
    return v & 0xFFFFu;
}

/* a raw position word: x and y with bits above their fields */
static u32 raw_xy(void) {
    u32 x = edge(VW), y = edge(VH);

    if (rnd(4) == 0) {
        x |= rnd(64) << 10;
        y |= rnd(128) << 9;
    }
    return (y << 16) | x;
}

static int fail(const char *what, u32 x, u32 y) {
    u32 i, k;
    FbCensusAccess a;

    printf("MISMATCH regions %s #%u: (%u,%u) %s\n", kind_now, (unsigned)case_now, (unsigned)x, (unsigned)y, what);
    printf("  command:");
    for (i = 0; i < dbg_n; i++) {
        printf(" %08X", (unsigned)dbg_w[i]);
    }
    printf("\n  environment:");
    for (i = 0; i < 6; i++) {
        printf(" %08X", (unsigned)dbg_env.e[i]);
    }
    fbcensus_access(dbg_w, dbg_n, &dbg_env, &a);
    for (k = 0; k < 4; k++) {
        const FbCensusRegion *r = k == 0 ? &a.a : k == 1 ? &a.b : k == 2 ? &a.page : &a.pal;

        printf("\n  census %s:", k == 0 ? "a" : k == 1 ? "b" : k == 2 ? "page" : "pal");
        for (i = 0; i < r->n; i++) {
            printf(" %u,%u,%u,%u", (unsigned)r->r[i].x, (unsigned)r->r[i].y, (unsigned)r->r[i].w, (unsigned)r->r[i].h);
        }
    }
    printf("\n");
    return 1;
}

/* the census's access for the command, as the census itself asks for it: with the environment the command meets */
static void census(const u32 *w, u32 n, FbCensusAccess *a) {
    memcpy(dbg_w, w, n * sizeof(u32));
    dbg_n = n;
    gpu_soft_env(&dbg_env);
    fbcensus_access(w, n, &dbg_env, a);
}

/* want[] = the region's pixels. 1 (after the message) when a rectangle is empty or leaves VRAM, or two of them share a pixel. */
static int mark(const FbCensusRegion *r) {
    u32 i, x, y;

    memset(want, 0, sizeof(want));
    for (i = 0; i < r->n; i++) {
        const FbCensusRect *q = &r->r[i];

        if (q->w == 0 || q->h == 0 || (u32)q->x + q->w > VW || (u32)q->y + q->h > VH) {
            return fail("a census rectangle that is empty or leaves VRAM starts here", q->x, q->y);
        }
        for (y = q->y; y < (u32)q->y + q->h; y++) {
            for (x = q->x; x < (u32)q->x + q->w; x++) {
                if (want[y * VW + x]) {
                    return fail("is in two rectangles of one census region", x, y);
                }
                want[y * VW + x] = 1;
            }
        }
    }
    return 0;
}

/* got[] (the GPU's pixels) against the region: every pixel of got[] in it and, with `equal`, every pixel of it in got[] */
static int check(const FbCensusRegion *r, const FbCensusAccess *a, int equal, const char *verb) {
    char text[160];
    u32 p, same = 1, any = 0;

    if (a->over != 0) {
        return fail("the census region has more parts than it holds", 0, 0);
    }
    if (mark(r) != 0) {
        return 1;
    }
    for (p = 0; p < NPIX; p++) {
        any |= got[p];
        if (got[p] && !want[p]) {
            snprintf(text, sizeof(text), "%s by the GPU, not in the census's regions", verb);
            return fail(text, p % VW, p / VW);
        }
        if (want[p] && !got[p]) {
            if (equal) {
                snprintf(text, sizeof(text), "in the census's regions, not %s by the GPU", verb);
                return fail(text, p % VW, p / VW);
            }
            same = 0;
        }
    }
    st_multi += r->n > 1;
    st_equal += same;
    st_empty += !any;
    return 0;
}

static void lay(u16 v) {
    u32 p;

    for (p = 0; p < NPIX; p++) {
        vr[p] = v;
    }
}

/* the pattern: every word holds its own x (pass 0) or y (pass 1) */
static void lay_xy(int pass) {
    u32 x, y;

    for (y = 0; y < VH; y++) {
        for (x = 0; x < VW; x++) {
            vr[y * VW + x] = (u16)((pass == 0 ? x : y) | TAG);
        }
    }
}

/* GP0(A0h): the words written, by the mask bit the GPU sets on them */
static int k_upload(void) {
    u32 w[3] = {0xA0000000u, 0, 0};
    u32 data = 0x12341234u, p;
    FbCensusAccess a;

    w[1] = raw_xy();
    w[2] = (raw_size(VH) << 16) | raw_size(VW);
    lay(1);
    gp0(0xE6000001u);
    census(w, 3, &a);
    gpu_soft_gp0(w, 3);
    while (gpu_soft_xfer_pending()) {
        gpu_soft_gp0(&data, 1);
    }
    gp0(0xE6000000u);
    for (p = 0; p < NPIX; p++) {
        got[p] = (vr[p] & 0x8000u) != 0;
    }
    return check(&a.a, &a, 1, "written");
}

static void count_reads(int kind, const u32 *words, u32 count, void *user) {
    (void)words;
    (void)count;
    (void)user;
    tap_reads += kind == GPU_SOFT_TAP_READ;
}

/* GP0(C0h): the words read, by the values that come back through GPUREAD */
static int k_read(void) {
    u32 w[3] = {0xC0000000u, 0, 0};
    u32 n[2] = {0, 0}, k;
    int pass;
    FbCensusAccess a;

    w[1] = raw_xy();
    w[2] = (raw_size(VH) << 16) | raw_size(VW);
    census(w, 3, &a);
    gpu_soft_set_tap(count_reads, NULL);
    for (pass = 0; pass < 2; pass++) {
        u16 *acc = pass == 0 ? accx : accy;

        lay_xy(pass);
        gpu_soft_gp0(w, 3);
        for (;;) {
            u32 before = tap_reads, word = gpu_soft_gpuread(), half;

            if (tap_reads == before) {
                break;          /* no read was pending any more */
            }
            for (half = 0; half < 2; half++) {
                u32 v = (word >> (16u * half)) & 0xFFFFu;

                if ((v & TAG) != 0 && n[pass] < NPIX) {
                    acc[n[pass]++] = (u16)(v & 0x3FFFu);
                } else if (v != 0 || half == 0) {
                    gpu_soft_set_tap(NULL, NULL);
                    return fail("a word came back that is no pattern word (or more words than VRAM holds); the read starts here", w[1] & 0x3FFu,
                                (w[1] >> 16) & 0x1FFu);
                }
            }
        }
    }
    gpu_soft_set_tap(NULL, NULL);
    if (n[0] != n[1]) {
        return fail("the two passes read different numbers of words; the read starts here", w[1] & 0x3FFu, (w[1] >> 16) & 0x1FFu);
    }
    memset(got, 0, sizeof(got));
    for (k = 0; k < n[0]; k++) {
        if (accx[k] >= VW || accy[k] >= VH) {
            return fail("a pattern word outside VRAM came back", accx[k], accy[k]);
        }
        got[accy[k] * VW + accx[k]] = 1;
    }
    return check(&a.a, &a, 1, "read");
}

/* GP0(80h): the destination by the mask bit; the source by the pattern words found in the destination afterwards. A source word
 * the same copy had already overwritten hands on the word it was given, so the picture shows where each written word first came
 * from (its root): every root is a source word, and a source word that is no root is one of the copy's own destination words. */
static int k_copy(void) {
    u32 w[4] = {0x80000000u, 0, 0, 0};
    u32 p, multi, equal, empty, same = 1;
    FbCensusAccess a;

    w[1] = raw_xy();
    w[2] = raw_xy();
    w[3] = (raw_size(VH) << 16) | raw_size(VW);
    lay(1);
    gp0(0xE6000001u);
    census(w, 4, &a);
    gpu_soft_gp0(w, 4);
    gp0(0xE6000000u);
    for (p = 0; p < NPIX; p++) {
        wrote[p] = (vr[p] & 0x8000u) != 0;
        got[p] = wrote[p];
    }
    multi = st_multi;               /* a copy is counted once, below */
    equal = st_equal;
    empty = st_empty;
    if (check(&a.b, &a, 1, "written") != 0) {
        return 1;
    }
    st_multi = multi;
    st_equal = equal;
    st_empty = empty;
    lay_xy(0);
    gpu_soft_gp0(w, 4);
    for (p = 0; p < NPIX; p++) {
        accx[p] = vr[p];
    }
    lay_xy(1);
    gpu_soft_gp0(w, 4);
    memset(got, 0, sizeof(got));
    for (p = 0; p < NPIX; p++) {
        if (wrote[p]) {
            u32 x = accx[p], y = vr[p];

            if ((x & TAG) == 0 || (y & TAG) == 0 || (x & 0x3FFFu) >= VW || (y & 0x3FFFu) >= VH) {
                return fail("was written with a word that is no pattern word", p % VW, p / VW);
            }
            got[(y & 0x3FFFu) * VW + (x & 0x3FFFu)] = 1;
        }
    }
    if (mark(&a.a) != 0) {
        return 1;
    }
    for (p = 0; p < NPIX; p++) {
        if (got[p] && !want[p]) {
            return fail("read by the GPU (a written word came from it), not in the census's source regions", p % VW, p / VW);
        }
        if (want[p] && !got[p]) {
            if (!wrote[p]) {
                return fail("in the census's source regions, neither read nor written by the GPU", p % VW, p / VW);
            }
            same = 0;               /* a source word the copy overwrote before it read it */
        }
    }
    st_multi += a.a.n > 1 || a.b.n > 1;
    st_equal += same;
    return 0;
}

/* GP0(02h): the words written, by the mask bit the fill clears */
static int k_fill(void) {
    u32 w[3] = {0x02000000u, 0, 0};
    u32 p;
    FbCensusAccess a;

    w[0] |= rnd(0x1000000u);
    w[1] = raw_xy();
    w[2] = (raw_size(VH) << 16) | raw_size(VW);
    lay(0x8001u);
    census(w, 3, &a);
    gpu_soft_gp0(w, 3);
    for (p = 0; p < NPIX; p++) {
        got[p] = (vr[p] & 0x8000u) == 0;
    }
    return check(&a.b, &a, 1, "written");
}

/* A textured primitive's set-up: its page, a drawing area inside a 256 x 256 block of VRAM the page's columns do not reach, and
 * for a palette texture an identity palette in another such block. The page's columns are worked out here, apart from the census. */
typedef struct {
    u32 depth, tbx, tby;        /* 0 = 4-bit, 1 = 8-bit, 2 = 15-bit */
    u32 bx, by;                 /* the drawing block */
    u32 cx, cy;                 /* the identity palette (depth < 2) */
    s32 ax1, ay1, ax2, ay2, ox, oy;
    u32 clut;
} Tex;

static int block_free(const Tex *t, u32 b) {
    u32 width = t->depth == 0 ? 64u : t->depth == 1 ? 128u : 256u, k;

    for (k = 0; k < width; k++) {
        if (((t->tbx * 64u + k) % VW) / 256u == b) {
            return 0;
        }
    }
    return 1;
}

static void tex_setup(Tex *t, u32 depth, int own_palette) {
    u32 b, c2;

    memset(t, 0, sizeof(*t));
    t->depth = depth;
    t->tbx = rnd(16);
    t->tby = rnd(2);
    do {
        b = rnd(4);
    } while (!block_free(t, b));
    t->bx = b * 256u;
    t->by = rnd(2) * 256u;
    if (own_palette) {
        /* any palette row; the drawing block goes to the other half of VRAM, so no palette word lies in it */
        t->clut = (rnd(512) << 6) | rnd(64);
        t->cy = (t->clut >> 6) & 0x1FFu;
        t->by = t->cy < 256u ? 256u : 0u;
    } else if (depth < 2) {
        do {
            c2 = rnd(4);
        } while (c2 == b || !block_free(t, c2));
        t->cx = c2 * 256u + (depth == 0 ? 16u * rnd(16) : 0u);
        t->cy = rnd(512);
        t->clut = (t->cy << 6) | (t->cx / 16u);
    } else {
        t->clut = rnd(0x8000u);         /* not used by a 15-bit texture */
    }
    t->ax1 = (s32)(t->bx + rnd(64));
    t->ax2 = (s32)(t->bx + 255u - rnd(64));
    t->ay1 = (s32)(t->by + rnd(64));
    t->ay2 = (s32)(t->by + 255u - rnd(64));
    t->ox = (s32)rnd(65) - 32;
    t->oy = (s32)rnd(65) - 32;
    gp0(0xE3000000u | ((u32)t->ay1 << 10) | (u32)t->ax1);
    gp0(0xE4000000u | ((u32)t->ay2 << 10) | (u32)t->ax2);
    gp0(0xE5000000u | (((u32)t->oy & 0x7FFu) << 11) | ((u32)t->ox & 0x7FFu));
}

/* a vertex word for the pixel (px, py) of VRAM under the drawing offset */
static u32 vertex(const Tex *t, s32 px, s32 py) {
    return (((u32)(py - t->oy) & 0x7FFu) << 16) | ((u32)(px - t->ox) & 0x7FFu);
}

static u32 passes_of(u32 depth) {
    return depth == 0 ? 6u : depth == 1 ? 4u : 2u;
}

/* The background of pass `pass`: every VRAM word tells one digit of its own x or y to whoever samples it as a texel (15-bit: the
 * whole x or y; 8-bit: both bytes one byte of it; 4-bit: all nibbles one nibble of it), the drawing block is MARK, and a palette
 * texture's palette is the identity, so the pixel drawn is the digit. */
static void lay_tex(const Tex *t, u32 pass) {
    u32 half = passes_of(t->depth) / 2u, x, y, k;
    u32 bits = t->depth == 0 ? 4u : 8u;

    for (y = 0; y < VH; y++) {
        for (x = 0; x < VW; x++) {
            u32 v = pass < half ? x : y, d;

            if (t->depth == 2) {
                vr[y * VW + x] = (u16)(v | TAG);
            } else {
                d = (v >> (bits * (pass % half))) & ((1u << bits) - 1u);
                vr[y * VW + x] = (u16)(t->depth == 0 ? d * 0x1111u : d * 0x0101u);
            }
        }
    }
    for (y = t->by; y < t->by + 256u; y++) {
        for (x = t->bx; x < t->bx + 256u; x++) {
            vr[y * VW + x] = (u16)MARK;
        }
    }
    if (t->depth < 2) {
        for (k = 0; k < (t->depth == 0 ? 16u : 256u); k++) {
            vr[t->cy * VW + t->cx + k] = (u16)(k | TAG);
        }
    }
}

/* Draws the command once per pass with the mask bit set on what it draws, and collects from the drawn pixels the VRAM word each
 * texel came from. 0, got[] filled; 1 after the message. */
static int sample(const Tex *t, const u32 *w, u32 n) {
    u32 np = passes_of(t->depth), half = np / 2u, bits = t->depth == 0 ? 4u : 8u, pass, x, y;

    for (pass = 0; pass < np; pass++) {
        lay_tex(t, pass);
        gp0(0xE6000001u);
        gpu_soft_gp0(w, n);
        gp0(0xE6000000u);
        for (y = t->by; y < t->by + 256u; y++) {
            for (x = t->bx; x < t->bx + 256u; x++) {
                u32 p = y * VW + x, v = vr[p];
                int drawn = (v & 0x8000u) != 0;

                if (pass == 0) {
                    wrote[p] = (u8)drawn;
                    accx[p] = accy[p] = 0;
                } else if (wrote[p] != (u8)drawn) {
                    return fail("is drawn in one pass and not in another", x, y);
                }
                if (!drawn) {
                    continue;
                }
                if ((v & TAG) == 0) {
                    return fail("was drawn from a word that is no pattern word (a texel from the drawing block?)", x, y);
                }
                v &= 0x3FFFu;
                if (t->depth == 2) {
                    *(pass == 0 ? &accx[p] : &accy[p]) = (u16)v;
                } else if (pass < half) {
                    accx[p] |= (u16)(v << (bits * pass));
                } else {
                    accy[p] |= (u16)(v << (bits * (pass - half)));
                }
            }
        }
    }
    memset(got, 0, sizeof(got));
    for (y = t->by; y < t->by + 256u; y++) {
        for (x = t->bx; x < t->bx + 256u; x++) {
            u32 p = y * VW + x;

            if (wrote[p]) {
                if (accx[p] >= VW || accy[p] >= VH) {
                    return fail("was drawn from a word outside VRAM", x, y);
                }
                got[accy[p] * VW + accx[p]] = 1;
            }
        }
    }
    return 0;
}

/* a textured rectangle (raw: the pixel is the texel), any of its four sizes, partly outside the drawing area */
static u32 rect_words(const Tex *t, u32 *w) {
    u32 sv = rnd(4);
    s32 px = t->ax1 - 24 + (s32)rnd((u32)(t->ax2 - t->ax1) + 48u), py = t->ay1 - 24 + (s32)rnd((u32)(t->ay2 - t->ay1) + 48u);

    w[0] = 0x65808080u | (sv << 27);
    w[1] = vertex(t, px, py);
    w[2] = (t->clut << 16) | (rnd(256) << 8) | rnd(256);
    w[3] = ((rnd(4) == 0 ? rnd(400) : rnd(80)) << 16) | (rnd(4) == 0 ? rnd(400) : rnd(80));
    return sv == 0 ? 4u : 3u;
}

static int rect_case(u32 depth, int window) {
    Tex t;
    u32 w[4], n;
    FbCensusAccess a;

    tex_setup(&t, depth, 0);
    gp0(0xE1000000u | t.tbx | (t.tby << 4) | ((depth == 2 && rnd(4) == 0 ? 3u : depth) << 7) | (rnd(2) << 12) | (rnd(2) << 13));
    gp0(0xE2000000u | (window ? rnd(0x100000u) : 0u));
    n = rect_words(&t, w);
    census(w, n, &a);
    if (sample(&t, w, n) != 0) {
        return 1;
    }
    gp0(0xE2000000u);
    return check(&a.a, &a, !window, "read");
}

static int k_rect15(void) {
    return rect_case(2, 0);
}

static int k_rect8(void) {
    return rect_case(1, 0);
}

static int k_rect4(void) {
    return rect_case(0, 0);
}

static int k_window(void) {
    return rect_case(rnd(3), 1);
}

/* a textured triangle or quad, flat or Gouraud (raw), its own page word against another page in GP0(E1h) */
static int k_poly(void) {
    Tex t;
    u32 w[12], n = 0, k, depth = rnd(3);
    u32 quad = rnd(2), gouraud = rnd(2), u0 = rnd(256), v0 = rnd(256), span = rnd(3) == 0 ? 256u : 1u + rnd(64);
    FbCensusAccess a;

    tex_setup(&t, depth, 0);
    gp0(0xE1000000u | ((t.tbx + 5u) & 15u) | ((t.tby ^ 1u) << 4) | (((depth + 1u) % 3u) << 7) | (rnd(2) << 12) | (rnd(2) << 13));
    gp0(0xE2000000u);
    w[n++] = 0x25808080u | (quad << 27) | (gouraud << 28);
    for (k = 0; k < (quad ? 4u : 3u); k++) {
        u32 uv = ((v0 + rnd(span)) & 0xFFu) << 8 | ((u0 + rnd(span)) & 0xFFu);

        if (gouraud && k > 0) {
            w[n++] = 0x808080u;
        }
        w[n++] = vertex(&t, t.ax1 - 16 + (s32)rnd((u32)(t.ax2 - t.ax1) + 32u), t.ay1 - 16 + (s32)rnd((u32)(t.ay2 - t.ay1) + 32u));
        w[n++] = uv | (k == 0 ? t.clut << 16 : k == 1 ? (t.tbx | (t.tby << 4) | (depth << 7)) << 16 : 0u);
    }
    census(w, n, &a);
    if (sample(&t, w, n) != 0) {
        return 1;
    }
    return check(&a.a, &a, 0, "read");
}

/* The palette row of a 4-bit or 8-bit rectangle, anywhere in VRAM: the palette words read, by the pattern words drawn. The x of
 * the words read and their y come from two passes whose texels differ, so the two are compared as columns and as lines. */
static int palette_case(u32 depth) {
    Tex t;
    u32 w[4], n, x, y, i, pass, same = 1, any = 0;
    static u8 colx[VW], coly[VH], wantx[VW], wanty[VH];
    FbCensusAccess a;

    tex_setup(&t, depth, 1);
    gp0(0xE1000000u | t.tbx | (t.tby << 4) | (depth << 7) | (rnd(2) << 12) | (rnd(2) << 13));
    gp0(0xE2000000u);
    n = rect_words(&t, w);
    census(w, n, &a);
    if (a.over != 0) {
        return fail("the census region has more parts than it holds", 0, 0);
    }
    memset(colx, 0, sizeof(colx));
    memset(coly, 0, sizeof(coly));
    memset(wantx, 0, sizeof(wantx));
    memset(wanty, 0, sizeof(wanty));
    for (pass = 0; pass < 2; pass++) {
        lay_xy((int)pass);
        for (y = t.by; y < t.by + 256u; y++) {
            for (x = t.bx; x < t.bx + 256u; x++) {
                vr[y * VW + x] = (u16)MARK;
            }
        }
        gp0(0xE6000001u);
        gpu_soft_gp0(w, n);
        gp0(0xE6000000u);
        for (y = t.by; y < t.by + 256u; y++) {
            for (x = t.bx; x < t.bx + 256u; x++) {
                u32 v = vr[y * VW + x];

                if ((v & 0x8000u) == 0) {
                    continue;
                }
                if ((v & TAG) == 0 || (v & 0x3FFFu) >= (pass == 0 ? (u32)VW : (u32)VH)) {
                    return fail("was drawn from a word that is no pattern word", x, y);
                }
                (pass == 0 ? colx : coly)[v & 0x3FFFu] = 1;
                any = 1;
            }
        }
    }
    if (mark(&a.pal) != 0) {
        return 1;
    }
    for (i = 0; i < a.pal.n; i++) {
        for (x = a.pal.r[i].x; x < (u32)a.pal.r[i].x + a.pal.r[i].w; x++) {
            wantx[x] = 1;
        }
        for (y = a.pal.r[i].y; y < (u32)a.pal.r[i].y + a.pal.r[i].h; y++) {
            wanty[y] = 1;
        }
    }
    for (x = 0; x < VW; x++) {
        if (colx[x] && !wantx[x]) {
            return fail("(a column: any line) a palette word read by the GPU, not in the census's palette row", x, t.cy);
        }
        same &= colx[x] == wantx[x];
    }
    for (y = 0; y < VH; y++) {
        if (coly[y] && !wanty[y]) {
            return fail("(a line: any column) a palette word read by the GPU, not in the census's palette row", 0, y);
        }
        same &= coly[y] == wanty[y];
    }
    st_multi += a.pal.n > 1;
    st_equal += same;
    st_empty += !any;
    return 0;
}

static int k_clut4(void) {
    return palette_case(0);
}

static int k_clut8(void) {
    return palette_case(1);
}

static int regions(u32 seed, u32 count) {
    static const struct {
        const char *name;
        int (*run)(void);
    } kinds[] = {{"upload", k_upload}, {"read", k_read}, {"copy", k_copy}, {"fill", k_fill}, {"rect15", k_rect15}, {"rect8", k_rect8},
                 {"rect4", k_rect4}, {"window", k_window}, {"polygon", k_poly}, {"clut4", k_clut4}, {"clut8", k_clut8}};
    u32 k, i;

    vr = (u16 *)(uintptr_t)gpu_soft_vram();
    for (k = 0; k < sizeof(kinds) / sizeof(kinds[0]); k++) {
        gpu_soft_reset();
        rs = (seed ^ ((k + 1u) * 0x9E3779B9u)) | 1u;
        st_multi = st_equal = st_empty = 0;
        kind_now = kinds[k].name;
        for (i = 0; i < count; i++) {
            case_now = i;
            if (kinds[k].run() != 0) {
                return 1;
            }
        }
        printf("regions %s: %u accesses, %u of more than one rectangle, %u equal, %u without a pixel\n", kinds[k].name, (unsigned)count,
               (unsigned)st_multi, (unsigned)st_equal, (unsigned)st_empty);
    }
    return 0;
}

int main(int argc, char **argv) {
    static const FbCensusContext ctx = {pass, stage};
    char err[512];
    const char *mode = argc == 2 ? argv[1] : "";

/* FBCENSUS_NAME_MAX comes with fbcensus_leg_name: without it (the header before m7-fbpath20a, for the run that shows the tests fail
 * there) this mode is left out and ends as a usage error */
#ifdef FBCENSUS_NAME_MAX
    if (argc == 4 && strcmp(argv[1], "name") == 0 && (strcmp(argv[2], "unix") == 0 || strcmp(argv[2], "windows") == 0)) {
        char name[FBCENSUS_NAME_MAX + 1];

        if (fbcensus_leg_name(argv[3], strcmp(argv[2], "windows") == 0, name, sizeof(name), err, sizeof(err)) != 0) {
            printf("refused: %s\n", err);
            return name[0] == '\0' ? 3 : 1;
        }
        printf("%s\n", name);
        return 0;
    }
#endif
    if (((argc == 3 || argc == 4) && strcmp(argv[1], "dir") == 0) || (argc == 6 && strcmp(argv[1], "swap") == 0)) {
        if (fbcensus_begin_dir(argv[2], argc >= 4 ? argv[3] : NULL, &ctx, err, sizeof(err)) != 0) {
            fprintf(stderr, "fbcensus_driver: %s\n", err);
            return 2;
        }
        if (argc == 6 && (rename(argv[2], argv[4]) != 0 || symlink(argv[5], argv[2]) != 0)) {
            fprintf(stderr, "fbcensus_driver: cannot swap the folder\n");
            return 1;
        }
        cases();
        return 0;       /* the census is live: the writer ends it and writes the table at exit */
    }
    if (argc == 4 && strcmp(argv[1], "regions") == 0) {
        return regions((u32)strtoul(argv[2], NULL, 10), (u32)strtoul(argv[3], NULL, 10));
    }
    if (argc == 3 && (strcmp(argv[1], "reads") == 0 || strcmp(argv[1], "areas") == 0)) {
        mode = argv[1];
    }
    if (strcmp(mode, "off") != 0 && fbcensus_begin(&ctx, err, sizeof(err)) != 0) {
        fprintf(stderr, "fbcensus_driver: %s\n", err);
        return 2;
    }
    if (strcmp(mode, "cases") == 0 || strcmp(mode, "off") == 0) {
        cases();
    } else if (strcmp(mode, "empty") == 0) {
        empty();
    } else if (strcmp(mode, "target") == 0) {
        target();
    } else if (strcmp(mode, "more") == 0) {
        more();
    } else if (strcmp(mode, "stage") == 0) {
        stages();
    } else if (strcmp(mode, "wrap") == 0) {
        wrap();
    } else if (strcmp(mode, "variants") == 0) {
        variants();
    } else if (strcmp(mode, "areas") == 0) {
        areas((u32)strtoul(argv[2], NULL, 10));
    } else if (strcmp(mode, "reads") == 0) {
        reads((u32)strtoul(argv[2], NULL, 10));
        printf("rows=%u dropped=%u\n", (unsigned)fbcensus_rows(), (unsigned)fbcensus_dropped());
        fbcensus_end();
        return 0;
    } else {
        fprintf(stderr, "usage: fbcensus_driver cases|empty|target|more|off|stage|wrap|variants | areas N | reads N | regions SEED COUNT | "
                "name unix|windows LEG | dir DIR [LEG] | swap DIR LEG MOVED ALT\n");
        return 2;
    }
    if (strcmp(mode, "off") != 0) {
        /* a second begin while one is live is refused */
        if (fbcensus_begin(&ctx, err, sizeof(err)) == 0 || !fbcensus_active()) {
            fprintf(stderr, "fbcensus_driver: a second census started\n");
            return 1;
        }
        fbcensus_end();
    }
    return fbcensus_write(stdout, mode) == 0 && !fbcensus_active() ? 0 : 1;
}
