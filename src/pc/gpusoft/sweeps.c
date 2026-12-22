/* The sweep scenes of the comparison with PCSX-Redux (scenes.h; docs/pc-redux.md, "Comparing with PCSX-Redux"): one
 * scene per rule gpu_soft.c had to choose. Each draws a grid of independent shapes from a fixed seed (so a differing
 * pixel can be traced to its cell), or a handful of hand-placed cases. The words are synthetic; no game data. */
#include "scenes.h"

#include "gpu_soft.h"
#include "words.h"

#include <stdio.h>
#include <stdint.h>

#define RGBM ((1u << 24) - 1u)      /* the 24-bit colour of a command word */
#define WHITE RGBM

/* ---- small helpers ------------------------------------------------------------------------------------------ */

static u32 rng;

static void seed(u32 s) {
    rng = s;
}

static u32 rnd(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static s32 rr(s32 lo, s32 hi) {
    return lo + (s32)(rnd() % (u32)(hi - lo + 1));
}

/* a colour with every channel >= 10h */
static u32 rcol(void) {
    return (rnd() & RGBM) | 0x101010u;
}

/* the state every scene starts its drawing from: full draw area, no offset, no window, no mask */
static void env(u32 e1) {
    GP0(E1(e1));
    GP0(0xE2000000u);
    GP0(E3(0, 0));
    GP0(E4(1023, 511));
    GP0(E5(0, 0));
    GP0(E6(0));
}

static void area(s32 x1, s32 y1, s32 x2, s32 y2) {
    GP0(E3(x1, y1));
    GP0(E4(x2, y2));
}

static void fill(u32 col, u32 x, u32 y, u32 w, u32 h) {
    GP0(CMD(0x02, col & RGBM), XY(x, y), WH(w, h));
}

static const u32 stripe_cols[8] = {0x000000u, 0x404040u, 0x808080u, 0xF8F8F8u, 0xF80000u, 0x00F800u, 0x0000F8u, 0x7090B0u};

/* vertical stripes of 16 columns each (x a multiple of 16), the backdrop of the semi-transparency scenes */
static void stripes(u32 x, u32 y, u32 w, u32 h) {
    u32 i;

    for (i = 0; i * 16 < w; i++) {
        fill(stripe_cols[i & 7u], x + 16 * i, y, 16, h);
    }
}

typedef struct {
    s32 x[4], y[4];
    u32 c[4];
    u32 u[4], v[4];
} Poly;

/* a polygon command: cmd is the command byte (20h flat tri, +4 textured, +8 quad, +10h Gouraud, +2 semi, +1 raw) */
static void poly(u32 cmd, const Poly *p, u32 clut, u32 tpage) {
    u32 w[20];
    u32 n = 0, i;
    u32 nv = (cmd & 8u) ? 4u : 3u;

    for (i = 0; i < nv; i++) {
        if (i == 0) {
            w[n++] = CMD(cmd, p->c[0] & RGBM);
        } else if (cmd & 0x10u) {
            w[n++] = p->c[i] & RGBM;
        }
        w[n++] = XY(p->x[i], p->y[i]);
        if (cmd & 4u) {
            w[n++] = UV(p->u[i], p->v[i], i == 0 ? clut : (i == 1 ? tpage : 0u));
        }
    }
    gp0n(w, n);
}

static void tri(u32 cmd, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, u32 c0, u32 c1, u32 c2) {
    Poly p = {{x0, x1, x2, 0}, {y0, y1, y2, 0}, {c0, c1, c2, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};

    poly(cmd & ~8u, &p, 0, 0);
}

static void quad(u32 cmd, const s32 *x, const s32 *y, u32 c0, u32 c1, u32 c2, u32 c3) {
    Poly p = {{x[0], x[1], x[2], x[3]}, {y[0], y[1], y[2], y[3]}, {c0, c1, c2, c3}, {0, 0, 0, 0}, {0, 0, 0, 0}};

    poly(cmd | 8u, &p, 0, 0);
}

/* a line: cmd 40h flat / 50h Gouraud (+2 semi) */
static void line(u32 cmd, s32 x0, s32 y0, u32 c0, s32 x1, s32 y1, u32 c1) {
    if (cmd & 0x10u) {
        GP0(CMD(cmd, c0 & RGBM), XY(x0, y0), c1 & RGBM, XY(x1, y1));
    } else {
        GP0(CMD(cmd, c0 & RGBM), XY(x0, y0), XY(x1, y1));
    }
}

/* a polyline of n vertices (cmd 48h flat / 58h Gouraud, +2 semi) closed with the terminator */
static void polyline(u32 cmd, u32 n, const s32 *x, const s32 *y, const u32 *c) {
    u32 w[40];
    u32 k = 0, i;
    u32 first = c[0] & RGBM;

    /* PCSX-Redux (measured, docs/pc-redux.md "Comparing with PCSX-Redux") also tests the command word against the terminator
     * pattern: a shaded polyline whose command word is 58xx5xxxh (the G colour's high nibble 5) never starts there and the
     * stream desynchronises. psx-spx tests only the words after the first vertex, and gpu_soft follows it; the scenes keep
     * clear of the ambiguity so that one scene measures one thing. */
    if ((CMD(cmd, first) & 0xF000F000u) == 0x50005000u) {
        first &= ~0x1000u;
    }
    w[k++] = CMD(cmd, first);
    w[k++] = XY(x[0], y[0]);
    for (i = 1; i < n; i++) {
        if (cmd & 0x10u) {
            w[k++] = c[i] & RGBM;
        }
        w[k++] = XY(x[i], y[i]);
    }
    w[k++] = TERM;
    gp0n(w, k);
}

/* a rectangle: cmd 60h variable, 68h 1x1, 70h 8x8, 78h 16x16 (+1 raw, +2 semi, +4 textured) */
static void rect(u32 cmd, u32 col, s32 x, s32 y, u32 u, u32 v, u32 clut, u32 w, u32 h) {
    u32 words[4];
    u32 n = 0;

    words[n++] = CMD(cmd, col & RGBM);
    words[n++] = XY(x, y);
    if (cmd & 4u) {
        words[n++] = UV(u, v, clut);
    }
    if ((cmd & 0x18u) == 0) {
        words[n++] = WH(w, h);
    }
    gp0n(words, n);
}

/* a halfword image into VRAM through GP0(A0h); `d` must hold w * h halfwords (the macro below passes its size: a source
 * that is too small is a bug of the scene, not data to read) */
static void up_checked(u32 x, u32 y, u32 w, u32 h, const u16 *d, size_t avail) {
    u32 n = (w * h + 1) / 2;
    u32 *buf;
    u32 i;

    if ((size_t)w * h > avail) {
        fprintf(stderr, "sweeps: up(%u, %u, %u, %u) from a source of %zu halfwords\n", x, y, w, h, avail);
        exit(2);
    }
    buf = malloc((size_t)(3 + n) * sizeof(u32));
    buf[0] = CMD(0xA0, 0);
    buf[1] = XY(x, y);
    buf[2] = WH(w, h);
    memset(buf + 3, 0, (size_t)n * sizeof(u32));
    for (i = 0; i < w * h; i++) {
        buf[3 + i / 2] |= (u32)d[i] << (16 * (i & 1u));
    }
    gp0n(buf, 3 + n);
    free(buf);
}

#define up(x, y, w, h, d) up_checked(x, y, w, h, d, sizeof(d) / sizeof((d)[0]))

/* a VRAM to VRAM copy */
static void copy(u32 sx, u32 sy, u32 dx, u32 dy, u32 w, u32 h) {
    GP0(CMD(0x80, 0), XY(sx, sy), XY(dx, dy), WH(w, h));
}

#define NO_CELLS 0, 0

/* ---- fills -------------------------------------------------------------------------------------------------- */

/* a background over the whole VRAM width: two fills, because a width field of 400h is 0 for the hardware's formula */
static void fill_all(u32 col, u32 y, u32 h) {
    fill(col, 0, y, 512, h);
    fill(col, 512, y, 512, h);
}

/* x a multiple of 16 and a width up to 3F0h: the fills every renderer agrees on (psx-spx's rounding rules are unambiguous here) */
static void sc_fill_basic(void) {
    static const u32 f[][4] = {{0, 0, 16, 8}, {16, 20, 17, 8}, {32, 40, 1, 5}, {48, 60, 31, 4}, {96, 70, 65, 3},
                               {192, 80, 16, 1}, {288, 90, 400, 2}, {16, 100, 33, 7}, {0, 110, 15, 9},
                               {16, 120, 1008, 1}, {0, 130, 1008, 5}, {16, 140, 1, 1}, {16, 150, 2, 3}};
    u32 i;

    seed(1);
    env(0);
    for (i = 0; i < sizeof(f) / sizeof(f[0]); i++) {
        fill(rcol(), f[i][0], f[i][1], f[i][2], f[i][3]);
    }
    fill(0x010203u, 0, 200, 64, 4);          /* low colour bits are dropped */
    fill(WHITE, 64, 200, 64, 4);
    fill(0x8F4F2Fu, 128, 200, 64, 4);
}

/* x not a multiple of 16: psx-spx masks the coordinate with 3F0h (rounds it down); the width then rounds up as above */
static void sc_fill_x_unaligned(void) {
    static const u32 f[][4] = {{5, 20, 17, 8}, {33, 40, 1, 5}, {100, 70, 65, 3}, {200, 80, 16, 1}, {300, 90, 400, 2},
                               {17, 100, 33, 7}, {1, 110, 15, 9}, {15, 140, 1, 1}, {1000, 200, 20, 5}};
    u32 i;

    seed(4);
    env(0);
    for (i = 0; i < sizeof(f) / sizeof(f[0]); i++) {
        fill(rcol(), f[i][0], f[i][1], f[i][2], f[i][3]);
    }
}

/* the width field's extremes: ((w & 3FFh) + 0Fh) & ~0Fh is 0 for 0 and 400h (nothing drawn), 3FF -> 3F0, 401 -> 10h */
static void sc_fill_width_edge(void) {
    seed(5);
    env(0);
    fill(rcol(), 0, 0, 0, 10);
    fill(rcol(), 0, 30, 0x400, 2);
    fill(rcol(), 0, 40, 0x3FF, 2);
    fill(rcol(), 16, 50, 0x400, 2);
    fill(rcol(), 32, 80, 0x401, 2);
    fill(rcol(), 32, 100, 0x7FF, 2);
}

static void sc_fill_state(void) {
    /* the fill ignores the draw area, the offset, the mask check and the dither; and it clears the mask bit */
    env(E1_DITHER | E1_ABR(2));
    GP0(E5(30, 30));
    GP0(E6(1));
    rect(0x60, 0xFF8000u, -20, -20, 0, 0, 0, 100, 40);      /* offset is (30,30): lands at (10,10); the mask is set */
    area(100, 100, 110, 110);                                  /* the fill below lies outside this area */
    GP0(E5(0, 0));
    GP0(E6(3));                                                /* check + set */
    fill(0x20C040u, 0, 0, 64, 64);                             /* over masked pixels: a fill is not checked */
    area(0, 0, 1023, 511);
    GP0(E6(2));
    rect(0x60, WHITE, 8, 8, 0, 0, 0, 100, 100);            /* the fill cleared the mask bit: drawn where it covered */
    GP0(E6(0));
}

/* aligned x; the rectangle that runs past the VRAM edge continues at the other side (psx-spx) */
static void sc_fill_wrap(void) {
    seed(2);
    env(0);
    fill(rcol(), 992, 20, 64, 5);
    fill(rcol(), 0, 500, 16, 20);
    fill(rcol(), 1008, 508, 16, 8);
    fill(rcol(), 496, 510, 32, 6);
    fill(rcol(), 960, 300, 100, 300);
}

static void sc_fill_height_edge(void) {
    seed(3);
    env(0);
    fill(rcol(), 0, 20, 16, 0);
    fill(rcol(), 0, 60, 16, 0x200);
    fill(rcol(), 32, 90, 16, 0x201);
    fill(rcol(), 64, 120, 16, 0x1FF);
}

/* ---- triangles ---------------------------------------------------------------------------------------------- */

static void sc_tri_orders(void) {
    static const int perm[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    static const s32 vx[3] = {10, 28, 6}, vy[3] = {5, 12, 26};
    u32 i;

    seed(4);
    env(0);
    for (i = 0; i < 12; i++) {
        s32 ox = (s32)(i % 6) * 40 + 4, oy = (s32)(i / 6) * 40 + 4;
        const int *p = perm[i % 6];
        s32 mx = i >= 6 ? -1 : 1;      /* the second row is the mirror image */
        s32 x[3], y[3];
        int k;

        for (k = 0; k < 3; k++) {
            x[k] = mx > 0 ? vx[p[k]] : 32 - vx[p[k]];
            y[k] = vy[p[k]];
        }
        tri(0x20, ox + x[0], oy + y[0], ox + x[1], oy + y[1], ox + x[2], oy + y[2], rcol(), 0, 0);
    }
}

static void sc_tri_flat_random(void) {
    s32 cx, cy;

    seed(5);
    env(0);
    for (cy = 0; cy < 15; cy++) {
        for (cx = 0; cx < 32; cx++) {
            s32 ox = cx * 32, oy = cy * 32;

            tri(0x20, ox + rr(0, 31), oy + rr(0, 31), ox + rr(0, 31), oy + rr(0, 31), ox + rr(0, 31), oy + rr(0, 31),
                rcol(), 0, 0);
        }
    }
}

static void sc_tri_tiny(void) {
    s32 cx, cy;

    seed(6);
    env(0);
    for (cy = 0; cy < 60; cy++) {
        for (cx = 0; cx < 128; cx++) {
            s32 ox = cx * 8, oy = cy * 8;

            tri(0x20, ox + rr(1, 5), oy + rr(1, 5), ox + rr(1, 5), oy + rr(1, 5), ox + rr(1, 5), oy + rr(1, 5), rcol(), 0, 0);
        }
    }
}

static void sc_tri_degenerate(void) {
    seed(7);
    env(0);
    tri(0x20, 4, 4, 14, 14, 24, 24, rcol(), 0, 0);                  /* collinear */
    tri(0x20, 44, 4, 44, 4, 60, 20, rcol(), 0, 0);                  /* a repeated vertex */
    tri(0x20, 84, 20, 100, 20, 116, 20, rcol(), 0, 0);              /* flat: all on one row */
    tri(0x20, 124, 4, 124, 30, 125, 30, rcol(), 0, 0);              /* a one-pixel-wide sliver */
    tri(0x20, 164, 4, 194, 5, 164, 5, rcol(), 0, 0);                /* 30 x 1 */
    tri(0x20, 204, 4, 234, 4, 204, 6, rcol(), 0, 0);                /* 30 x 2, a flat top */
    tri(0x20, 244, 4, 274, 5, 244, 6, rcol(), 0, 0);                /* a thin wedge */
    tri(0x20, 284, 4, 285, 4, 284, 5, rcol(), 0, 0);                /* the smallest */
    tri(0x20, 4, 44, 5, 45, 6, 46, rcol(), 0, 0);                   /* collinear, diagonal */
    tri(0x20, 44, 44, 44, 74, 50, 59, rcol(), 0, 0);                /* a vertical left edge */
    tri(0x20, 84, 44, 114, 44, 99, 74, rcol(), 0, 0);               /* a flat top, apex below */
    tri(0x20, 124, 74, 154, 74, 139, 44, rcol(), 0, 0);             /* a flat bottom, apex above */
}

static void sc_quad_shared_semi(void) {
    s32 cx, cy;

    seed(8);
    env(E1_ABR(1));
    fill_all(0x101010u, 0, 480);
    for (cy = 0; cy < 12; cy++) {
        for (cx = 0; cx < 25; cx++) {
            s32 ox = cx * 40, oy = cy * 40;
            s32 x[4], y[4];

            x[0] = ox + rr(2, 12);  y[0] = oy + rr(2, 12);
            x[1] = ox + rr(26, 38); y[1] = oy + rr(2, 12);
            x[2] = ox + rr(2, 12);  y[2] = oy + rr(26, 38);
            x[3] = ox + rr(26, 38); y[3] = oy + rr(26, 38);
            quad(0x28 | 2, x, y, 0x282828u, 0, 0, 0);
        }
    }
}

static void sc_quad_concave_semi(void) {
    s32 cx, cy;

    seed(9);
    env(E1_ABR(1));
    fill_all(0x101010u, 0, 480);
    for (cy = 0; cy < 12; cy++) {
        for (cx = 0; cx < 25; cx++) {
            s32 ox = cx * 40, oy = cy * 40;
            s32 x[4], y[4];

            x[0] = ox + 2;  y[0] = oy + 2;
            x[1] = ox + 36; y[1] = oy + rr(2, 8);
            x[2] = ox + rr(2, 8); y[2] = oy + 36;
            x[3] = ox + rr(8, 28); y[3] = oy + rr(8, 28);
            quad(0x28 | 2, x, y, 0x282828u, 0, 0, 0);
        }
    }
}

static void sc_tri_offset(void) {
    env(0);
    GP0(E5(-40, -30));
    tri(0x20, 50, 40, 90, 40, 50, 80, 0xFF4040u, 0, 0);
    GP0(E5(1000, 400));
    tri(0x20, -980, -380, -940, -380, -980, -340, 0x40FF40u, 0, 0);
    GP0(E5(-1000, -400));
    tri(0x20, 1020, 420, 1000, 460, 1023, 450, 0x4040FFu, 0, 0);
    GP0(E5(100, 50));
    tri(0x20, -90, -40, -60, -40, -90, -10, 0xFFFF40u, 0, 0);       /* partly left of the area */
    GP0(E5(300, 200));
    quad(0x28, (s32[]){0, 40, 0, 40}, (s32[]){0, 0, 40, 40}, 0x40FFFFu, 0, 0, 0);
    GP0(E5(-1024, 0));
    tri(0x20, 1024 - 1, 100, 1023, 130, 1000, 100, 0xFF40FFu, 0, 0);
}

static void sc_tri_offset_overflow(void) {
    /* vertex plus offset beyond the 11-bit range: what the sum does is measured, not assumed. Every case is placed so that a
     * renderer that wraps the sum to 11 bits draws it inside the 1024 x 512 area and one that does not draws nothing (an
     * offset of 0 beyond the area would show nothing on either side); case 1 is a control inside the range. */
    env(0);
    GP0(E5(100, 100));
    tri(0x20, 100, 300, 160, 300, 100, 340, 0xFF4040u, 0, 0);                   /* 1: (200,400): drawn by every renderer */
    GP0(E5(-100, 0));
    tri(0x20, -1000, 100, -960, 100, -1000, 140, 0x40FF40u, 0, 0);              /* 2: x -1100 (wrapped 948) */
    GP0(E5(-1000, 0));
    tri(0x20, -1000, 150, -960, 150, -1000, 190, 0x4040FFu, 0, 0);              /* 3: x -2000 (wrapped 48) */
    GP0(E5(0, -1000));
    tri(0x20, 300, -1000, 340, -1000, 300, -960, 0xFFFF40u, 0, 0);              /* 4: y -2000 (wrapped 48) */
    GP0(E5(1000, 0));
    tri(0x20, 1000, 200, 1020, 200, 1000, 230, 0xFF40FFu, 0, 0);                /* 5: x 2000..2020 (wrapped -48..-28): nothing */
    GP0(E5(0, 0));
}

/* R14 for rectangles (probe, not psx-spx: the position + offset of a rectangle, never measured before): the same four cases
 * as the triangles, each placed so that a renderer which wraps the sum to 11 bits draws inside the 1024 x 512 area and one that
 * does not draws nothing; the first is a control inside the range. */
static void sc_rect_offset_overflow(void) {
    env(0);
    GP0(E5(100, 100));
    rect(0x60, 0xFF4040u, 100, 300, 0, 0, 0, 40, 20);            /* 1: (200,400): drawn by every renderer */
    GP0(E5(-100, 0));
    rect(0x60, 0x40FF40u, -1000, 100, 0, 0, 0, 40, 20);          /* 2: x -1100 (wrapped 948) */
    GP0(E5(-1000, 0));
    rect(0x70, 0x4040FFu, -1000, 150, 0, 0, 0, 0, 0);            /* 3: 8x8, x -2000 (wrapped 48) */
    GP0(E5(0, -1000));
    rect(0x78, 0xFFFF40u, 300, -1000, 0, 0, 0, 0, 0);            /* 4: 16x16, y -2000 (wrapped 48) */
    GP0(E5(1000, 0));
    rect(0x60, 0xFF40FFu, 1000, 200, 0, 0, 0, 20, 30);           /* 5: x 2000 (wrapped -48): nothing (right of -48 + 20) */
    GP0(E5(0, 0));
}

static void sc_tri_oversize(void) {
    env(0);
    tri(0x20, 0, 0, 1023, 0, 0, 10, 0xFF4040u, 0, 0);               /* 1023 wide: drawn */
    tri(0x20, -1, 20, 1023, 20, 0, 30, 0x40FF40u, 0, 0);            /* 1024 wide: not drawn */
    tri(0x20, 0, 40, 10, 40, 0, 451, 0x4040FFu, 0, 0);              /* 411 tall */
    tri(0x20, 100, 0, 110, 0, 100, 511, 0xFFFF40u, 0, 0);           /* 511 tall: drawn */
    tri(0x20, 120, -1, 130, -1, 120, 511, 0xFF40FFu, 0, 0);         /* 512 tall: not drawn */
    tri(0x20, 140, 0, 150, 0, 140, 512, 0x40FFFFu, 0, 0);           /* 512 tall by the bottom edge: not drawn */
    area(0, 0, 1023, 511);
    /* a quad whose vertices 1 and 3 (x = -500, 500) are 1000 apart, under the limit: drawn (scene quad-oversize has the
     * limit cases) */
    quad(0x28, (s32[]){300, -500, 300, 500}, (s32[]){200, 200, 210, 210}, 0xFF8000u, 0, 0, 0);
    /* a quad whose vertices 0 and 3 are 1023 apart (at the limit; quad-oversize has them 1024 apart, never compared) */
    quad(0x28, (s32[]){0, 20, 40, 1023}, (s32[]){300, 300, 320, 320}, 0x8000FFu, 0, 0, 0);
    quad(0x28, (s32[]){0, 20, 0, 20}, (s32[]){400, 400, 430, 430}, 0x00FF80u, 0, 0, 0);
    /* negative coordinates spanning zero, with and without an offset */
    tri(0x20, -500, 460, 500, 460, 0, 470, 0x80FF00u, 0, 0);
    GP0(E5(500, 0));
    tri(0x20, -500, 480, 500, 480, 0, 490, 0xFF0080u, 0, 0);
    GP0(E5(0, 0));
}

/* Oversize quads (task gpuquad1): a 16x16 quad (vertices 0 TL, 1 TR, 2 BL, 3 BR) in a 64x64 cell, the drawing area
 * clipped to the cell, with one vertex pair pulled apart to exactly the limit (1023 wide / 511 tall: drawn) or one past
 * it (1024 / 512). Pairs 0-1 and 0-2 are edges of the triangle 0,1,2 only, 1-3 and 2-3 of 1,2,3 only, 1-2 of both,
 * and 0-3 of neither. The other vertices stay within 600 of each other, so only the named pair reaches the limit.
 * Flat colour: one quad's two triangles cannot be told apart by colour, but the pixel count in the cell can (R16's
 * triangle order does not show). Every cell's x stays below 512 so that x + 512 fits the 11-bit range. */
static void oversize_quad(s32 cell, s32 a, s32 b, s32 dx, s32 dy, u32 col) {
    s32 cx = (cell % 8) * 64 + 32, cy = (cell / 8) * 64 + 32;
    s32 x[4] = {cx - 8, cx + 8, cx - 8, cx + 8};
    s32 y[4] = {cy - 8, cy - 8, cy + 8, cy + 8};

    if (dx != 0) {
        x[a] = cx - dx / 2;
        x[b] = x[a] + dx;
    }
    if (dy != 0) {
        y[a] = cy - dy / 2;
        y[b] = y[a] + dy;
    }
    area(cx - 32, cy - 32, cx + 31, cy + 31);
    quad(0x28, x, y, col, 0, 0, 0);
}

static void sc_quad_oversize(void) {
    static const s32 pairs[6][2] = {{0, 1}, {0, 2}, {1, 2}, {1, 3}, {2, 3}, {0, 3}};
    static const s32 sizes[4][2] = {{1023, 0}, {1024, 0}, {0, 511}, {0, 512}};
    static const u32 cols[6] = {0xFF4040u, 0x40FF40u, 0x4040FFu, 0xFFFF40u, 0xFF40FFu, 0x40FFFFu};
    s32 p, s, cell = 0;

    env(0);
    for (p = 0; p < 6; p++) {
        for (s = 0; s < 4; s++) {
            oversize_quad(cell++, pairs[p][0], pairs[p][1], sizes[s][0], sizes[s][1], cols[p]);
        }
    }
    /* neither pair pulled (control), then two pairs at once, one in each triangle: 0-1 1024 wide, 2-3 512 tall */
    oversize_quad(cell++, 0, 1, 0, 0, 0xC0C0C0u);
    {
        s32 cx = (cell % 8) * 64 + 32, cy = (cell / 8) * 64 + 32;
        s32 x[4] = {cx - 512, cx + 512, cx - 8, cx + 8};
        s32 y[4] = {cy - 8, cy - 8, cy - 256, cy + 256};

        area(cx - 32, cy - 32, cx + 31, cy + 31);
        quad(0x28, x, y, 0x808080u, 0, 0, 0);
    }
    area(0, 0, 1023, 511);
}

/* ---- Gouraud ------------------------------------------------------------------------------------------------ */

static void gouraud_tris(u32 dither) {
    s32 cx, cy;

    seed(10);
    env(dither ? E1_DITHER : 0);
    for (cy = 0; cy < 15; cy++) {
        for (cx = 0; cx < 32; cx++) {
            s32 ox = cx * 32, oy = cy * 32;

            tri(0x30, ox + rr(0, 31), oy + rr(0, 31), ox + rr(0, 31), oy + rr(0, 31), ox + rr(0, 31), oy + rr(0, 31),
                rcol(), rcol(), rcol());
        }
    }
}

static void sc_gouraud_tri(void) {
    gouraud_tris(0);
}

static void sc_gouraud_tri_dither(void) {
    gouraud_tris(1);
}

static void gouraud_quads(u32 dither) {
    s32 cx, cy;

    seed(11);
    env(dither ? E1_DITHER : 0);
    for (cy = 0; cy < 12; cy++) {
        for (cx = 0; cx < 25; cx++) {
            s32 ox = cx * 40, oy = cy * 40;
            s32 x[4], y[4];

            x[0] = ox + rr(2, 12);  y[0] = oy + rr(2, 12);
            x[1] = ox + rr(26, 38); y[1] = oy + rr(2, 12);
            x[2] = ox + rr(2, 12);  y[2] = oy + rr(26, 38);
            x[3] = ox + rr(26, 38); y[3] = oy + rr(26, 38);
            quad(0x38, x, y, rcol(), rcol(), rcol(), rcol());
        }
    }
}

static void sc_gouraud_quad(void) {
    gouraud_quads(0);
}

static void sc_gouraud_quad_dither(void) {
    gouraud_quads(1);
}

static void gouraud_ramps(u32 dither) {
    static const s32 widths[] = {16, 31, 64, 100, 255, 256, 300, 500, 1000};
    u32 i;
    s32 y = 0;

    env(dither ? E1_DITHER : 0);
    for (i = 0; i < sizeof(widths) / sizeof(widths[0]); i++) {
        s32 w = widths[i];

        /* black to white, white to black, red only, blue only: a horizontal ramp is a quad with equal colours down */
        quad(0x38, (s32[]){0, w, 0, w}, (s32[]){y, y, y + 6, y + 6}, 0x000000u, WHITE, 0x000000u, WHITE);
        quad(0x38, (s32[]){0, w, 0, w}, (s32[]){y + 6, y + 6, y + 12, y + 12}, WHITE, 0x000000u, WHITE, 0x000000u);
        quad(0x38, (s32[]){0, w, 0, w}, (s32[]){y + 12, y + 12, y + 18, y + 18}, 0x0000FFu, 0x0000A0u, 0x0000FFu, 0x0000A0u);
        quad(0x38, (s32[]){0, w, 0, w}, (s32[]){y + 18, y + 18, y + 24, y + 24}, 0x300000u, 0xFF0000u, 0x300000u, 0xFF0000u);
        y += 26;
    }
    /* vertical ramps */
    for (i = 0; i < 6; i++) {
        s32 h = (s32)(16 << i) > 240 ? 240 : (s32)(16 << i);
        s32 x = (s32)i * 60;

        quad(0x38, (s32[]){x, x + 50, x, x + 50}, (s32[]){y, y, y + h, y + h}, 0x000000u, 0x000000u, WHITE, WHITE);
    }
    /* big triangles with three distinct colours */
    tri(0x30, 400, 240, 700, 250, 450, 470, 0xFF0000u, 0x00FF00u, 0x0000FFu);
    tri(0x30, 720, 250, 1000, 470, 740, 300, 0xFF8000u, 0x0080FFu, 0x80FF80u);
    tri(0x30, 100, 440, 395, 445, 200, 479, 0x101010u, 0xF0F0F0u, 0x808080u);
}

static void sc_gouraud_ramps(void) {
    gouraud_ramps(0);
}

static void sc_gouraud_ramps_dither(void) {
    gouraud_ramps(1);
}

static void sc_flat_dither(void) {
    /* dither on (E1 bit 9): flat polygons, rectangles, fills and flat lines with colours that dither would change */
    seed(12);
    env(E1_DITHER);
    tri(0x20, 4, 4, 60, 4, 4, 60, 0x7F7F7Fu, 0, 0);
    quad(0x28, (s32[]){70, 130, 70, 130}, (s32[]){4, 4, 60, 60}, 0x838383u, 0, 0, 0);
    rect(0x60, 0x818181u, 140, 4, 0, 0, 0, 56, 56);
    rect(0x78, 0x8C8C8Cu, 210, 4, 0, 0, 0, 0, 0);
    fill(0x808080u, 240, 0, 32, 64);
    tri(0x30, 4, 160, 60, 160, 4, 216, 0x7F7F7Fu, 0x808080u, 0x818181u);
}

/* flat lines in a dithered environment: horizontal and vertical lines, where the line's own geometry is not in question */
static void sc_flat_line_dither(void) {
    seed(12);
    env(E1_DITHER);
    line(0x40, 4, 70, 0x7D7D7Du, 120, 70, 0);
    line(0x40, 4, 100, 0x838383u, 120, 100, 0);
    line(0x40, 130, 70, 0x838383u, 130, 130, 0);
    line(0x50, 4, 130, 0x7F7F7Fu, 120, 130, 0x818181u);       /* a Gouraud line with almost equal colours */
    line(0x50, 150, 70, 0x101010u, 150, 130, 0xE0E0E0u);
}

/* ---- semi-transparency, mask -------------------------------------------------------------------------------- */

static void sc_semi_poly(void) {
    u32 m;

    for (m = 0; m < 4; m++) {
        s32 ox = (s32)m * 256;

        env(E1_ABR(m));      /* the reset's drawing area is (0,0)-(0,0): without E3/E4 every primitive is clipped */
        stripes((u32)ox, 0, 256, 300);
        /* flat and Gouraud triangles and quads over the stripes; colours chosen to saturate both ways */
        tri(0x22, ox + 4, 4, ox + 100, 4, ox + 4, 90, 0x9090A0u, 0, 0);
        tri(0x32, ox + 110, 4, ox + 250, 4, ox + 110, 90, 0xFF0000u, 0x00FF00u, 0x0000FFu);
        quad(0x2A, (s32[]){ox + 4, ox + 100, ox + 4, ox + 100}, (s32[]){100, 100, 190, 190}, 0xF8F8F8u, 0, 0, 0);
        quad(0x3A, (s32[]){ox + 110, ox + 250, ox + 110, ox + 250}, (s32[]){100, 100, 190, 190}, 0x000000u, WHITE, 0x808080u, 0x202020u);
        tri(0x22, ox + 4, 200, ox + 60, 200, ox + 4, 290, 0x080808u, 0, 0);
        tri(0x22, ox + 70, 200, ox + 130, 200, ox + 70, 290, 0x404040u, 0, 0);
        tri(0x22, ox + 140, 200, ox + 200, 200, ox + 140, 290, 0xE0E0E0u, 0, 0);
    }
}

/* semi-transparency selected by the E1 mode for rectangles and lines too (the page's ABR) */
static void sc_semi_rect_line(void) {
    u32 m;

    for (m = 0; m < 4; m++) {
        s32 ox = (s32)m * 256;

        env(E1_ABR(m));
        stripes((u32)ox, 0, 256, 200);
        rect(0x62, 0xA0A0A0u, ox + 4, 4, 0, 0, 0, 100, 40);
        rect(0x62, 0x303030u, ox + 120, 4, 0, 0, 0, 100, 40);
        rect(0x6A, 0xF08010u, ox + 4, 60, 0, 0, 0, 0, 0);
        rect(0x72, 0xF08010u, ox + 20, 60, 0, 0, 0, 0, 0);
        rect(0x7A, 0x80F010u, ox + 40, 60, 0, 0, 0, 0, 0);
        line(0x42, ox + 4, 100, 0xC0C0C0u, ox + 200, 120, 0);
        line(0x52, ox + 4, 130, 0xFF0000u, ox + 200, 150, 0x0000FFu);
        {
            s32 x[4] = {ox + 4, ox + 100, ox + 150, ox + 220}, y[4] = {160, 190, 160, 190};
            u32 c[4] = {0x808080u, WHITE, 0x404040u, 0xA0A0A0u};

            polyline(0x4A, 4, x, y, c);
        }
    }
}

static void sc_mask_draw(void) {
    seed(13);
    env(0);
    stripes(0, 0, 256, 128);
    /* 1: set the mask bit while drawing */
    GP0(E6(1));
    tri(0x20, 10, 10, 120, 20, 40, 100, 0xFF2020u, 0, 0);
    rect(0x60, 0x20FF20u, 100, 40, 0, 0, 0, 60, 30);
    tri(0x30, 140, 60, 250, 70, 170, 126, 0xFF0000u, 0x00FF00u, 0x0000FFu);
    /* 2: check the mask only: shapes drawn over the masked ones keep out of them */
    GP0(E6(2));
    rect(0x60, WHITE, 0, 0, 0, 0, 0, 256, 20);
    rect(0x60, 0x00FFFFu, 90, 30, 0, 0, 0, 100, 90);
    /* 3: check and set: draws only on clear pixels and masks what it draws */
    GP0(E6(3));
    stripes(0, 130, 256, 100);
    rect(0x62, 0x404040u, 10, 140, 0, 0, 0, 100, 60);
    GP0(E6(2));
    rect(0x60, 0xFF00FFu, 0, 130, 0, 0, 0, 256, 100);
    /* 4: semi-transparent over masked pixels, mask bit set by a semi-transparent draw */
    GP0(E6(0));
    stripes(0, 240, 256, 60);
    GP0(E6(1));
    GP0(E1(E1_ABR(1)));
    rect(0x62, 0x303030u, 8, 250, 0, 0, 0, 100, 30);
    GP0(E6(2));
    rect(0x62, 0x707070u, 0, 240, 0, 0, 0, 256, 60);
    GP0(E6(0));
    /* 5: the mask bit of the destination does not change the colour of a plain overwrite */
    rect(0x60, 0x102030u, 0, 320, 0, 0, 0, 40, 40);
    GP0(E6(1));
    rect(0x60, 0x102030u, 50, 320, 0, 0, 0, 40, 40);
    GP0(E6(0));
    quad(0x28, (s32[]){100, 140, 100, 140}, (s32[]){320, 320, 360, 360}, 0x6080A0u, 0, 0, 0);
}

/* the mask bit with lines: horizontal and vertical ones, whose pixels no renderer places differently */
static void sc_mask_line(void) {
    env(0);
    stripes(0, 0, 256, 100);
    GP0(E6(1));
    line(0x40, 4, 10, 0x2020FFu, 200, 10, 0);
    line(0x40, 20, 4, 0x2020FFu, 20, 90, 0);
    GP0(E6(2));
    line(0x40, 0, 10, 0xFFFF00u, 250, 10, 0);
    line(0x40, 20, 0, 0xFFFF00u, 20, 99, 0);
    GP0(E6(3));
    line(0x40, 0, 50, 0xFF00FFu, 250, 50, 0);
    GP0(E6(0));
}

static void sc_mask_xfer(void) {
    u16 img[32 * 16];
    u32 i;

    seed(14);
    env(0);
    for (i = 0; i < 32 * 16; i++) {
        img[i] = (u16)(((rnd() & 0x7FFFu) | 1u) | ((i % 5 == 0) ? 0x8000u : 0u));       /* some pixels carry bit 15 */
    }
    up(0, 0, 32, 16, img);
    /* mask bit set by the copies */
    GP0(E6(1));
    up(40, 0, 32, 16, img);
    copy(0, 0, 80, 0, 32, 16);
    /* check: nothing is written over a masked pixel */
    GP0(E6(0));
    fill(0x404040u, 0, 40, 256, 16);
    GP0(E6(1));
    rect(0x60, 0x80FF80u, 16, 44, 0, 0, 0, 20, 8);                   /* masked pixels in the fill */
    GP0(E6(2));
    up(0, 40, 32, 16, img);
    copy(0, 0, 40, 40, 32, 16);
    copy(0, 0, 80, 40, 32, 16);
    /* check and set together, copy source with bit 15 set */
    GP0(E6(0));
    fill(0x404040u, 0, 80, 256, 16);
    GP0(E6(1));
    rect(0x60, 0x80FF80u, 16, 84, 0, 0, 0, 20, 8);
    GP0(E6(3));
    up(0, 80, 32, 16, img);
    copy(0, 0, 40, 80, 32, 16);
    GP0(E6(0));
}

/* ---- lines -------------------------------------------------------------------------------------------------- */

static void line_grid(u32 cmd, u32 dither, u32 seed_v) {
    s32 cx, cy;

    seed(seed_v);
    env(dither ? E1_DITHER : 0);
    for (cy = 0; cy < 15; cy++) {
        for (cx = 0; cx < 32; cx++) {
            s32 ox = cx * 32, oy = cy * 32;

            line(cmd, ox + rr(0, 31), oy + rr(0, 31), rcol(), ox + rr(0, 31), oy + rr(0, 31), rcol());
        }
    }
}

static void sc_line_flat(void) {
    line_grid(0x40, 0, 15);
}

static void sc_line_gouraud(void) {
    line_grid(0x50, 0, 16);
}

static void sc_line_gouraud_dither(void) {
    line_grid(0x50, 1, 16);
}

static void sc_line_flat_dither(void) {
    line_grid(0x40, 1, 15);
}

static void sc_line_axes(void) {
    s32 i;

    env(0);
    /* the eight octants and the axes from one centre, every length 1..30 */
    for (i = 1; i <= 30; i++) {
        s32 ox = (i - 1) % 10 * 100 + 50, oy = (i - 1) / 10 * 100 + 50;

        line(0x40, ox, oy, WHITE, ox + i, oy, 0);
        line(0x40, ox, oy, 0xFF8080u, ox, oy + i, 0);
        line(0x40, ox, oy, 0x80FF80u, ox - i, oy, 0);
        line(0x40, ox, oy, 0x8080FFu, ox, oy - i, 0);
        line(0x40, ox, oy, 0xFFFF40u, ox + i, oy + i, 0);
        line(0x40, ox, oy, 0x40FFFFu, ox - i, oy + i, 0);
        line(0x40, ox, oy, 0xFF40FFu, ox + i, oy - i, 0);
        line(0x40, ox, oy, 0xA0A0A0u, ox - i, oy - i, 0);
        line(0x40, ox, oy, 0xC08040u, ox + 2 * i, oy + i, 0);
        line(0x40, ox, oy, 0x4080C0u, ox - i, oy + 2 * i, 0);
    }
}

static void sc_polyline(void) {
    s32 cx, cy;
    u32 g;

    seed(17);
    env(0);
    for (g = 0; g < 2; g++) {
        for (cy = 0; cy < 7; cy++) {
            for (cx = 0; cx < 32; cx++) {
                s32 ox = cx * 32, oy = (s32)g * 240 + cy * 32;
                s32 x[5], y[5];
                u32 c[5];
                u32 n = 3 + rnd() % 3, k;

                for (k = 0; k < n; k++) {
                    x[k] = ox + rr(0, 31);
                    y[k] = oy + rr(0, 31);
                    c[k] = rcol();
                }
                polyline(g ? 0x58 : 0x48, n, x, y, c);
            }
        }
    }
}

static void sc_line_edges(void) {
    env(0);
    area(100, 100, 200, 180);
    /* crossing every side of the area, from far outside */
    line(0x40, 0, 140, 0xFF8080u, 300, 140, 0);
    line(0x40, 150, 0, 0x80FF80u, 150, 300, 0);
    line(0x40, 0, 0, 0x8080FFu, 300, 300, 0);
    line(0x40, 300, 0, 0xFFFF80u, 0, 300, 0);
    line(0x50, 90, 190, 0xFF0000u, 210, 90, 0x0000FFu);
    line(0x40, 100, 100, WHITE, 100, 100, 0);                /* zero length, at the corner */
    line(0x50, 120, 120, 0xFF0000u, 120, 120, 0x0000FFu);        /* zero length, Gouraud */
    line(0x40, 200, 180, WHITE, 201, 180, 0);                /* the last column, one past */
    line(0x40, 110, 110, 0xA0A0A0u, 111, 111, 0);
    area(0, 0, 1023, 511);
    GP0(E5(50, 50));
    line(0x40, -40, 10, WHITE, 100, 20, 0);
    line(0x40, 10, -40, 0xFF8080u, 20, 100, 0);
    GP0(E5(0, 0));
    /* long lines: 1023 across drawn, 1024 not; 511 down drawn, 512 not */
    line(0x40, 0, 300, WHITE, 1023, 310, 0);
    line(0x40, 0, 320, 0xFF8080u, 1024, 330, 0);
    line(0x40, 0, 340, 0x80FF80u, -1, 350, 0);
    line(0x40, 600, 0, 0x8080FFu, 610, 511, 0);
    line(0x40, 620, 0, 0xFFFF80u, 630, 512, 0);
    line(0x40, 640, -1, 0x80FFFFu, 650, 511, 0);
    line(0x50, 0, 400, 0x000000u, 1000, 410, WHITE);
    /* negative-going and steep */
    line(0x40, 300, 200, WHITE, 290, 280, 0);
    line(0x40, 320, 280, WHITE, 330, 200, 0);
}

/* ---- rectangles --------------------------------------------------------------------------------------------- */

static void sc_rect_var(void) {
    s32 cx, cy;

    seed(18);
    env(0);
    for (cy = 0; cy < 13; cy++) {
        for (cx = 0; cx < 28; cx++) {
            s32 ox = cx * 36, oy = cy * 36;

            rect(0x60, rcol(), ox + rr(0, 4), oy + rr(0, 4), 0, 0, 0, (u32)rr(1, 31), (u32)rr(1, 31));
        }
    }
    for (cx = 0; cx < 20; cx++) {
        rect(0x60, rcol(), cx * 40, 470, 0, 0, 0, 1, (u32)(cx + 1));
        rect(0x60, rcol(), cx * 40 + 4, 470, 0, 0, 0, (u32)(cx + 1), 1);
    }
}

static void sc_rect_fixed(void) {
    s32 cx, cy;

    seed(19);
    env(0);
    for (cy = 0; cy < 15; cy++) {
        for (cx = 0; cx < 32; cx++) {
            u32 cmd = 0x68u + 8u * (u32)((cx + cy) % 3);

            rect(cmd, rcol(), cx * 32 + rr(0, 14), cy * 32 + rr(0, 14), 0, 0, 0, 0, 0);
        }
    }
}

static void sc_rect_clip(void) {
    s32 i;

    seed(20);
    env(0);
    area(200, 100, 327, 227);
    for (i = 0; i < 40; i++) {
        s32 x = rr(150, 340), y = rr(60, 240);

        rect(0x60, rcol(), x, y, 0, 0, 0, (u32)rr(1, 60), (u32)rr(1, 60));
    }
    rect(0x78, WHITE, 192, 92, 0, 0, 0, 0, 0);
    rect(0x78, WHITE, 320, 220, 0, 0, 0, 0, 0);
    rect(0x70, 0xFF0000u, 196, 150, 0, 0, 0, 0, 0);
    area(900, 400, 1023, 511);
    rect(0x60, 0x00FF00u, 1000, 490, 0, 0, 0, 40, 40);
    rect(0x60, 0xFF00FFu, 890, 390, 0, 0, 0, 30, 30);
    GP0(E5(-30, -20));
    area(0, 0, 300, 300);
    rect(0x60, 0xFFFF00u, 20, 30, 0, 0, 0, 50, 50);        /* partly left/above after the offset */
    rect(0x60, 0x00FFFFu, 330, 320, 0, 0, 0, 20, 20);
    GP0(E5(0, 0));
    area(0, 400, 1023, 400);
    rect(0x60, 0x808080u, 100, 380, 0, 0, 0, 50, 50);      /* one row of area */
    area(300, 0, 300, 511);
    rect(0x60, 0x808080u, 280, 100, 0, 0, 0, 50, 50);      /* one column */
    area(500, 100, 400, 200);                                  /* x2 < x1: empty */
    rect(0x60, WHITE, 380, 80, 0, 0, 0, 200, 200);
    area(100, 300, 0, 200);                                    /* both reversed */
    rect(0x60, WHITE, 0, 150, 0, 0, 0, 200, 200);
}

/* ---- transfers ---------------------------------------------------------------------------------------------- */

static void sc_xfer_cpu(void) {
    static u16 img[1024 * 40];      /* the biggest upload below is 1024 x 40 */
    u32 i;

    seed(21);
    env(0);
    for (i = 0; i < 1024 * 40; i++) {
        img[i] = (u16)(rnd() & 0xFFFFu);
    }
    up(0, 0, 16, 8, img);
    up(100, 50, 5, 3, img);            /* 15 halfwords: an odd count, the last word is half padding */
    up(300, 60, 1, 7, img);
    up(0, 200, 1024, 1, img);          /* one full row */
    up(0, 220, 1, 1, img);
    up(5, 230, 3, 3, img);
    up(1, 240, 1023, 2, img);
    up(1023, 250, 1, 3, img);
    up(0, 300, 1024, 40, img);
    up(1000, 400, 24, 112, img);       /* ends exactly on the VRAM's last column and row */
}

/* a rectangle that runs past the right or bottom edge: psx-spx says the position wraps, x and y without carry */
static void sc_xfer_cpu_wrap(void) {
    static u16 img[1024 * 4];
    u32 i;

    seed(21);
    env(0);
    for (i = 0; i < 1024 * 4; i++) {
        img[i] = (u16)(rnd() & 0xFFFFu);
    }
    up(1020, 100, 8, 4, img);          /* wraps in x */
    up(500, 508, 8, 8, img);           /* wraps in y */
    up(1020, 508, 8, 8, img);          /* both */
    up(200, 200, 1024, 1, img);        /* a full row from the middle */
}

/* the size fields at their extremes: the data phase has psx-spx's length ((w - 1) & 3FFh) + 1 by ((h - 1) & 1FFh) + 1 pixels.
 * A renderer that reads the fields differently expects another number of data words and takes the following commands for
 * image data, so every case is a scene of its own and ends with GP1(01h) (reset the command buffer: cancels a transfer still
 * waiting for data), which the player's stream repeats; the observation is then the size field's alone. */
static void xfer_sized(u32 x, u32 y, u32 wf, u32 hf) {
    u32 w = ((wf - 1u) & 0x3FFu) + 1u, h = ((hf - 1u) & 0x1FFu) + 1u;
    u32 n = (w * h + 1) / 2;
    u32 *buf = malloc((size_t)(3 + n) * sizeof(u32));
    u32 i;

    buf[0] = CMD(0xA0, 0);
    buf[1] = XY(x, y);
    buf[2] = WH(wf, hf);
    for (i = 0; i < n; i++) {
        buf[3 + i] = 0x04200421u * (i % 7u + 1u) + i;
    }
    gp0n(buf, 3 + n);
    free(buf);
    gpu_soft_gp1(0x01000000u);
}

static void sc_xfer_cpu_size_w1025(void) {
    env(0);
    xfer_sized(10, 300, 1025, 1);        /* width 1025: 1 pixel */
}

static void sc_xfer_cpu_size_h513(void) {
    env(0);
    xfer_sized(20, 310, 3, 0x201);       /* height 513: 1 row */
}

static void sc_xfer_cpu_size_w0(void) {
    env(0);
    xfer_sized(30, 320, 0, 1);           /* width 0: 1024 pixels */
}

static void sc_xfer_cpu_size_h0(void) {
    env(0);
    xfer_sized(40, 330, 2, 0);           /* height 0: 512 rows */
}

/* ---- VRAM -> CPU: GP0(C0h) and GPUREAD ------------------------------------------------------------------------- */

/* the four corners of the VRAM hold a different random 64 x 64 image each (so a word read says where it came from), so that a
 * rectangle that wraps at the right and bottom edge reads data from two, or four, of them; one scene per rectangle: a read that delivers another number of words on the other
 * renderer cannot disturb the next one */
static void read_setup(void) {
    static u16 img[64 * 64];
    u32 i;

    static const u32 at[4][2] = {{0, 0}, {960, 0}, {0, 448}, {960, 448}};
    u32 k;

    seed(25);
    env(0);
    for (k = 0; k < 4; k++) {
        for (i = 0; i < 64 * 64; i++) {
            img[i] = (u16)(rnd() & 0xFFFFu);
        }
        up(at[k][0], at[k][1], 64, 64, img);
    }
}

static void sc_read_inside(void) {
    read_setup();
    scenes_read(3, 5, 16, 8);
}

static void sc_read_right(void) {
    read_setup();
    scenes_read(1020, 10, 8, 4);         /* x = 1020..1023, then 0..3 */
}

static void sc_read_bottom(void) {
    read_setup();
    scenes_read(10, 508, 8, 8);          /* y = 508..511, then 0..3 */
}

static void sc_read_both(void) {
    read_setup();
    scenes_read(1020, 508, 8, 8);
}

static void sc_read_odd(void) {
    read_setup();
    scenes_read(3, 5, 5, 3);             /* 15 pixels: the last word is half padding */
}

static void sc_read_odd_wrap(void) {
    read_setup();
    scenes_read(1022, 509, 3, 3);        /* 9 pixels across both edges */
}

static void sc_read_row(void) {
    read_setup();
    scenes_read(0, 10, 1024, 1);
    scenes_read(0, 511, 1024, 1);
}

static void sc_read_1x1(void) {
    read_setup();
    scenes_read(7, 7, 1, 1);
}

/* the size fields at their extremes, psx-spx: ((w - 1) & 3FFh) + 1 by ((h - 1) & 1FFh) + 1, 0 meaning the maximum */
static void sc_read_size_w0(void) {
    read_setup();
    scenes_read(0, 10, 0, 1);
}

static void sc_read_size_h0(void) {
    read_setup();
    scenes_read(10, 0, 2, 0);
}

static void sc_read_size_w1025(void) {
    read_setup();
    scenes_read(10, 10, 1025, 1);
}

static void sc_read_size_h513(void) {
    read_setup();
    scenes_read(10, 10, 3, 0x201);
}

static void sc_xfer_vram(void) {
    static u16 img[64 * 64];
    u32 i;

    seed(22);
    env(0);
    for (i = 0; i < 64 * 64; i++) {
        img[i] = (u16)(rnd() & 0x7FFFu);
    }
    up(0, 0, 64, 64, img);
    copy(0, 0, 100, 0, 64, 64);              /* disjoint */
    copy(0, 0, 32, 32, 64, 64);              /* overlapping down-right */
    copy(100, 0, 110, 10, 64, 64);           /* overlapping, other source */
    copy(100, 0, 90, 0, 64, 64);             /* overlapping left (same rows) */
    copy(100, 0, 100, 10, 64, 20);           /* overlapping up/down in one column */
    copy(0, 0, 200, 0, 1, 1);
    copy(0, 0, 202, 0, 3, 5);
    copy(960, 0, 0, 100, 40, 10);
    copy(0, 0, 0, 300, 1024, 1);
}

/* source or destination rectangles that run past the VRAM edge */
static void sc_xfer_vram_wrap(void) {
    static u16 img[64 * 64];
    u32 i;

    seed(22);
    env(0);
    for (i = 0; i < 64 * 64; i++) {
        img[i] = (u16)(rnd() & 0x7FFFu);
    }
    up(0, 0, 64, 64, img);
    up(960, 448, 64, 64, img);
    copy(1000, 0, 0, 100, 40, 10);           /* source wraps in x (reads past 1023) */
    copy(0, 0, 1000, 150, 64, 10);           /* destination wraps in x */
    copy(0, 0, 300, 505, 64, 20);            /* destination wraps in y */
    copy(0, 500, 400, 300, 64, 20);          /* source wraps in y */
    copy(1000, 500, 600, 300, 40, 20);       /* both */
    copy(0, 0, 700, 300, 1024, 1);
}

/* the size fields of the copy, one scene per case so that each observation is a single field's. The source rows 0..R-1 hold
 * distinguishable data (a nonzero code per row, or per column in the 1024-wide case) so that the destination says which source
 * pixel arrived where; the destination band is disjoint from the source band and starts as 0 (the reset's clear), so an
 * unchanged destination means the command did nothing, whatever edge adjustment (clamp, mask, wrap, restart) is applied */
static void xfer_vram_small(u32 dx, u32 dy, u32 w, u32 h) {
    static u16 img[64 * 64];
    u32 i;

    seed(24);
    env(0);
    for (i = 0; i < 64 * 64; i++) {
        img[i] = (u16)(rnd() & 0x7FFFu) | 1u;
    }
    up(0, 0, 64, 64, img);
    copy(0, 0, dx, dy, w, h);
}

static void sc_xfer_vram_size_w0(void) {
    xfer_vram_small(500, 400, 0, 5);          /* width 0 */
}

static void sc_xfer_vram_size_h0(void) {
    xfer_vram_small(500, 420, 8, 0);          /* height 0 */
}

/* width 1025: row 0 and 1 of the source hold a different nonzero value in each of the 1024 columns (value = column + 1), the
 * destination starts at x 100 so that every column the copy delivers lands in a column of another value; a copy of 1 column
 * puts one pixel at (100, 200), of 1024 columns every column of both rows, wrapped (or restarted) at the edge */
static void sc_xfer_vram_size_w1025(void) {
    static u16 img[1024 * 2];
    u32 i;

    env(0);
    for (i = 0; i < 1024 * 2; i++) {
        img[i] = (u16)((i & 1023u) + 1u);
    }
    up(0, 0, 1024, 2, img);
    copy(0, 0, 100, 200, 1025, 2);
}

/* height 513 and the control height 512: the source is a 400-wide band of 512 rows, row r filled with the nonzero code r + 1 (a
 * different 15-bit colour in every row), the destination (500, 300) a disjoint band that wraps in y after 212 rows. The
 * rows that arrive say how many rows were copied and which; 512 rows (clamp, or the 513th being row 0 again) can't be told
 * from 513 here, as the 513th row is the first one copied to the first destination row again */
static void rows_source(void) {
    u32 r;

    env(0);
    for (r = 0; r < 512; r++) {
        u32 code = r + 1u;

        fill(((code & 31u) << 3) | (((code >> 5) & 31u) << 11), 0, r, 400, 1);
    }
}

static void sc_xfer_vram_size_h512(void) {
    rows_source();
    copy(0, 0, 500, 300, 400, 512);
}

static void sc_xfer_vram_size_h513(void) {
    rows_source();
    copy(0, 0, 500, 300, 400, 0x201);
}

/* ---- area, offset ------------------------------------------------------------------------------------------- */

/* the clipped end of horizontal and vertical lines */
static void sc_area_clip_line(void) {
    env(0);
    area(50, 40, 120, 90);
    line(0x40, 0, 60, 0xFFFF00u, 250, 60, 0);
    line(0x40, 100, 0, 0x00FFFFu, 100, 200, 0);
    line(0x40, 120, 30, 0xFF00FFu, 120, 100, 0);
    line(0x40, 40, 90, 0x80FF80u, 130, 90, 0);
    area(0, 0, 1023, 511);
}

static void sc_area_clip(void) {
    s32 i;

    seed(23);
    env(0);
    area(50, 40, 120, 90);
    for (i = 0; i < 12; i++) {
        s32 ox = rr(0, 150), oy = rr(0, 110);

        tri(0x20, ox, oy, ox + rr(10, 60), oy + rr(0, 30), ox + rr(0, 30), oy + rr(10, 60), rcol(), 0, 0);
    }
    area(0, 0, 1023, 511);
    area(300, 40, 300, 40);              /* one pixel */
    rect(0x60, WHITE, 290, 30, 0, 0, 0, 30, 30);
    area(400, 40, 399, 40);
    rect(0x60, WHITE, 390, 30, 0, 0, 0, 30, 30);
    area(0, 0, 1023, 511);
    area(1000, 480, 1023, 511);          /* the corner */
    tri(0x20, 990, 470, 1023, 470, 990, 511, 0xFF8040u, 0, 0);
    area(0, 0, 0, 0);
    rect(0x60, WHITE, -5, -5, 0, 0, 0, 10, 10);
}

/* the E1 draw-to-display bit and a display area: drawing inside the shown region (CHOICE 10) */
static void sc_draw_to_display(void) {
    env(0);
    gpu_soft_gp1(0x03000000u);          /* display on */
    gpu_soft_gp1(0x05000000u);          /* display start (0,0) */
    gpu_soft_gp1(0x06000000u | 0x260u | (0xC60u << 12));
    gpu_soft_gp1(0x07000000u | 0x10u | (0x100u << 10));
    gpu_soft_gp1(0x08000001u);          /* 320 x 240, non-interlaced */
    GP0(E1(0));                         /* DFE = 0: drawing to the display area prohibited */
    rect(0x60, 0xFF4040u, 10, 10, 0, 0, 0, 40, 40);
    rect(0x60, 0x40FF40u, 400, 10, 0, 0, 0, 40, 40);              /* outside the display area */
    tri(0x20, 100, 10, 140, 10, 100, 50, 0x4040FFu, 0, 0);
    GP0(E1(0x400u));                    /* DFE = 1: allowed */
    rect(0x60, 0xFFFF40u, 60, 10, 0, 0, 0, 40, 40);
    line(0x40, 10, 100, WHITE, 200, 100, 0);
    GP0(E1(0));
    fill(0x808080u, 0, 150, 64, 16);                                /* a fill is not a drawing command */
    {
        static const u16 tiny[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

        up(160, 150, 4, 4, tiny);
    }
    copy(160, 150, 200, 150, 4, 4);
}

/* ---- textures ----------------------------------------------------------------------------------------------- */

/* the texture pages and CLUTs every textured scene uploads (all outside the draw area env_tex() sets) */
#define P15A_X 768u
#define P15B_Y 256u
#define P8_X 640u
#define P4_X 576u
#define TP15A(abr) PAGE(12, 0, abr, 2)
#define TP15B(abr) PAGE(12, 1, abr, 2)
#define TP8(abr) PAGE(10, 0, abr, 1)
#define TP4(abr) PAGE(9, 0, abr, 0)
#define CL8 CLUT(0, 500)
#define CL4 CLUT(0, 501)
#define CL4S CLUT(0, 502)
#define CL8S CLUT(0, 503)

static u16 t15(u32 u, u32 v) {
    u32 r = (u * 7 + v) & 31u;
    u32 g = (v * 5 + (u >> 3)) & 31u;
    u32 b = ((u ^ v) * 3 + (u >> 5) + (v >> 5) + 1) & 31u;
    u32 val = r | (g << 5) | (b << 10);

    return (u16)(val ? val : 1u);
}

static u16 t15b(u32 u, u32 v) {
    return (u16)(t15(u, v) | ((((u >> 2) ^ (v >> 2)) & 1u) << 15));
}

static u32 t4idx(u32 u, u32 v) {
    return (u + 3 * v + (v >> 2)) & 15u;
}

static u32 t8idx(u32 u, u32 v) {
    return (u * 3 + v * 5 + (u >> 4)) & 255u;
}

static u16 clcol(u32 i) {
    return (u16)(i == 0 ? 0u : (((i * 13) & 31u) | (((i * 7 + 3) & 31u) << 5) | (((i * 5 + 9) & 31u) << 10)));
}

static u16 clcols(u32 i) {
    return (u16)(clcol(i) | ((i & 2u) ? 0x8000u : 0u));       /* the semi-transparency bit on some entries */
}

static u16 tex_buf[256 * 256];

static void load_t15(int bpage) {
    u32 u, v;

    for (v = 0; v < 256; v++) {
        for (u = 0; u < 256; u++) {
            tex_buf[v * 256 + u] = bpage ? t15b(u, v) : t15(u, v);
        }
    }
    up(P15A_X, bpage ? P15B_Y : 0, 256, 256, tex_buf);
}

static void load_t8(void) {
    u32 u, v;

    for (v = 0; v < 256; v++) {
        for (u = 0; u < 256; u += 2) {
            tex_buf[v * 128 + u / 2] = (u16)(t8idx(u, v) | (t8idx(u + 1, v) << 8));
        }
    }
    up(P8_X, 0, 128, 256, tex_buf);
}

static void load_t4(void) {
    u32 u, v;

    for (v = 0; v < 256; v++) {
        for (u = 0; u < 256; u += 4) {
            tex_buf[v * 64 + u / 4] = (u16)(t4idx(u, v) | (t4idx(u + 1, v) << 4) | (t4idx(u + 2, v) << 8) | (t4idx(u + 3, v) << 12));
        }
    }
    up(P4_X, 0, 64, 256, tex_buf);
}

static void load_cluts(void) {
    u16 c[256];
    u32 i;

    for (i = 0; i < 256; i++) {
        c[i] = clcol(i);
    }
    up(0, 500, 256, 1, c);
    up(0, 501, 16, 1, c);          /* the first 16 entries as a 4-bit CLUT */
    for (i = 0; i < 256; i++) {
        c[i] = clcols(i);
    }
    up(0, 502, 16, 1, c);
    up(0, 503, 256, 1, c);
}

static void load_all_tex(void) {
    load_t15(0);
    load_t15(1);
    load_t8();
    load_t4();
    load_cluts();
}

/* the draw area the textured scenes keep to: the texture pages (x >= 576) and the CLUT rows (y >= 500) stay untouched */
static void env_tex(u32 e1) {
    env(e1);
    area(0, 0, 575, 479);
}

/* the four corners' (TL, TR, BL, BR) UVs of a w x h screen rectangle by mapping type */
static void tex_uv(u32 type, s32 w, s32 h, u32 *u, u32 *v) {
    s32 bu = rr(0, 140), bv = rr(0, 140);
    s32 du = w, dv = h;
    s32 cu[4], cv[4];
    int k;

    switch (type & 7u) {
    case 0:
        break;
    case 1:
        du = w - 1;
        dv = h - 1;
        break;
    case 2:
        du = w / 2;
        dv = h / 2;
        break;
    case 3:
        du = 2 * w;
        dv = 2 * h;
        break;
    case 4:
        du = -w;
        break;
    case 5:
        break;
    case 6:
        du = w * 3 / 2;
        dv = h * 2 / 3;
        break;
    default:
        break;
    }
    if (du < 0) {
        bu += w;
    }
    cu[0] = bu;      cv[0] = bv;
    cu[1] = bu + du; cv[1] = bv;
    cu[2] = bu;      cv[2] = bv + dv;
    cu[3] = bu + du; cv[3] = bv + dv;
    if ((type & 7u) == 5) {                     /* rotated a quarter turn */
        cu[1] = bu;      cv[1] = bv + w;
        cu[2] = bu + h;  cv[2] = bv;
        cu[3] = bu + h;  cv[3] = bv + w;
    }
    if ((type & 7u) == 7) {
        for (k = 0; k < 4; k++) {
            cu[k] = rr(0, 255);
            cv[k] = rr(0, 255);
        }
    }
    for (k = 0; k < 4; k++) {
        u[k] = (u32)cu[k] & 255u;
        v[k] = (u32)cv[k] & 255u;
    }
}

/* a grid of textured polygons (9 x 7 cells of 64) with cmd, depth, semi mode abr, dither */
static void tex_grid_c(u32 cmd, u32 depth, u32 abr, u32 dither, u32 seed_v, u32 rand_flat) {
    s32 cx, cy;
    u32 tpage = depth == 2 ? TP15A(abr) : (depth == 1 ? TP8(abr) : TP4(abr));
    u32 clut = depth == 2 ? 0u : (depth == 1 ? CL8 : CL4);

    seed(seed_v);
    load_all_tex();
    env_tex((dither ? E1_DITHER : 0) | E1_ABR(abr));
    for (cy = 0; cy < 7; cy++) {
        for (cx = 0; cx < 9; cx++) {
            Poly p;
            s32 x0 = cx * 64 + rr(2, 10), y0 = cy * 64 + rr(2, 10);
            s32 w = rr(24, 50), h = rr(24, 50);
            u32 type = (u32)(cx + cy * 9) & 7u;
            int k;

            tex_uv(type, w, h, p.u, p.v);
            p.x[0] = x0;     p.y[0] = y0;
            p.x[1] = x0 + w; p.y[1] = y0;
            p.x[2] = x0;     p.y[2] = y0 + h;
            p.x[3] = x0 + w; p.y[3] = y0 + h;
            for (k = 0; k < 4; k++) {
                p.c[k] = (cmd & 0x10u) || rand_flat ? rcol() : 0x808080u;
            }
            poly(cmd, &p, clut, tpage);
        }
    }
}

static void tex_grid(u32 cmd, u32 depth, u32 abr, u32 dither, u32 seed_v) {
    tex_grid_c(cmd, depth, abr, dither, seed_v, 0);
}

static void sc_tq_15_raw(void)  { tex_grid(0x2D, 2, 0, 0, 30); }
static void sc_tq_8_raw(void)   { tex_grid(0x2D, 1, 0, 0, 31); }
static void sc_tq_4_raw(void)   { tex_grid(0x2D, 0, 0, 0, 32); }
static void sc_tq_15_mod80(void) { tex_grid(0x2C, 2, 0, 0, 33); }
static void sc_tq_4_mod80(void) { tex_grid(0x2C, 0, 0, 0, 34); }
static void sc_tt_15_raw(void)  { tex_grid(0x25, 2, 0, 0, 35); }
static void sc_tt_4_raw(void)   { tex_grid(0x25, 0, 0, 0, 36); }
static void sc_tt_8_raw(void)   { tex_grid(0x25, 1, 0, 0, 37); }
static void sc_tq_15_gouraud(void) { tex_grid(0x3C, 2, 0, 0, 38); }
static void sc_tq_15_gouraud_dither(void) { tex_grid(0x3C, 2, 0, 1, 38); }
static void sc_tq_4_gouraud_dither(void) { tex_grid(0x3C, 0, 0, 1, 39); }
static void sc_tt_15_gouraud(void) { tex_grid(0x34, 2, 0, 0, 40); }
static void sc_tt_15_gouraud_dither(void) { tex_grid(0x34, 2, 0, 1, 40); }

/* R9 probes (task r9rule1): a 15-bit "UV-ID" texture whose texel at (u, v) is u | v << 8 (0 becomes 1), so every pixel of a raw
 * textured polygon shows the (u, v) it sampled. */
static void load_uvid(void) {
    u32 u, v;

    for (v = 0; v < 256; v++) {
        for (u = 0; u < 256; u++) {
            tex_buf[v * 256 + u] = (u16)((u | (v << 8)) != 0u ? (u | (v << 8)) : 1u);
        }
    }
    up(P15A_X, 0, 256, 256, tex_buf);
}

static void uvid_poly(u32 cmd, const s32 *x, const s32 *y) {
    Poly p = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
    u32 i;

    for (i = 0; i < 4; i++) {
        p.x[i] = x[i];
        p.y[i] = y[i];
        p.u[i] = (u32)rr(0, 255);
        p.v[i] = (u32)rr(0, 255);
    }
    poly(cmd, &p, 0, TP15A(0));
}

/* the side of the edge 1-2 that vertex k lies on (sign of the cross product) */
static s32 side(const s32 *x, const s32 *y, int k) {
    s32 c = (x[2] - x[1]) * (y[k] - y[1]) - (y[2] - y[1]) * (x[k] - x[1]);

    return c > 0 ? 1 : (c < 0 ? -1 : 0);
}

/* random raw triangles and convex quads (two rows of 64 x 60 cells each; the quads' corners stay in their own quadrant) */
static void sc_uvid_polys(void) {
    s32 cx, cy;

    seed(61);
    env_tex(0);
    load_uvid();
    for (cy = 0; cy < 8; cy++) {
        for (cx = 0; cx < 9; cx++) {
            s32 ox = cx * 64, oy = cy * 60;
            s32 x[4] = {0, 0, 0, 0}, y[4] = {0, 0, 0, 0}; /* a triangle leaves [3] at 0 */

            if ((cx + cy) & 1) {
                x[0] = ox + rr(1, 62); y[0] = oy + rr(1, 58);
                x[1] = ox + rr(1, 62); y[1] = oy + rr(1, 58);
                x[2] = ox + rr(1, 62); y[2] = oy + rr(1, 58);
                uvid_poly(0x25, x, y);
            } else {
                do {        /* convex: 0 and 3 on either side of the shared edge 1-2, so the triangle order (R16) cannot show */
                    x[0] = ox + rr(1, 28);  y[0] = oy + rr(1, 27);
                    x[1] = ox + rr(34, 62); y[1] = oy + rr(1, 27);
                    x[2] = ox + rr(1, 28);  y[2] = oy + rr(32, 58);
                    x[3] = ox + rr(34, 62); y[3] = oy + rr(32, 58);
                } while (side(x, y, 0) * side(x, y, 3) >= 0);
                uvid_poly(0x2D, x, y);
            }
        }
    }
}

/* slivers: tall raw triangles whose middle vertex lies about 1/16 pixel off the long edge, so the row through it ("longest" in
 * docs/pc-redux.md R9) is near the 1000h floor (kept when 3000 <= |longest| <= 5500, 16.16) */
static void sc_uvid_slivers(void) {
    s32 cx, cy;

    seed(62);
    env_tex(0);
    load_uvid();
    for (cy = 0; cy < 2; cy++) {
        for (cx = 0; cx < 18; cx++) {
            s32 x[4] = {0, 0, 0, 0}, y[4] = {0, 0, 0, 0}; /* uvid_poly copies all four */

            for (;;) {
                s32 h = rr(30, 230), ty = cy * 240 + rr(1, 238 - h), tx = cx * 32 + rr(8, 24);
                s32 by = ty + h, bx = tx + rr(-8, 8), my = ty + rr(1, h - 1);
                s32 mx = tx + (s32)(((int64_t)(bx - tx) * (my - ty) * 2 + h) / (2 * h));
                int64_t temp = (int64_t)(my - ty) * 65536 / h;
                int64_t longest = temp * (bx - tx) + (int64_t)(tx - mx) * 65536;
                int64_t mag = longest < 0 ? -longest : longest;

                if (mag >= 3000 && mag <= 5500 && (int64_t)(mx - tx) * (by - ty) != (int64_t)(my - ty) * (bx - tx)) {
                    x[0] = tx; y[0] = ty;
                    x[1] = mx; y[1] = my;
                    x[2] = bx; y[2] = by;
                    break;
                }
            }
            uvid_poly(0x25, x, y);
        }
    }
}

/* quads whose two triangles overlap (folded, bow-tie): Redux draws triangle 1-2-3 first and 0-1-2 over it (R16) */
static void sc_uvid_quad_fold(void) {
    s32 cx, cy;

    seed(63);
    env_tex(0);
    load_uvid();
    for (cy = 0; cy < 8; cy++) {
        for (cx = 0; cx < 9; cx++) {
            s32 ox = cx * 64, oy = cy * 60;
            s32 x[4], y[4];

            x[0] = ox + rr(1, 28);  y[0] = oy + rr(1, 27);
            x[1] = ox + rr(34, 62); y[1] = oy + rr(1, 27);
            x[2] = ox + rr(34, 62); y[2] = oy + rr(32, 58);   /* 0 and 3 on the same side of the diagonal 1-2 */
            x[3] = ox + rr(1, 28);  y[3] = oy + rr(32, 58);
            uvid_poly(0x2D, x, y);
        }
    }
}
/* R10 probe: a textured Gouraud quad (colour ramp 10h..F0h across 48 pixels, 1:1 15-bit texture, dither off) whose span is cut by
 * the draw area's left edge at 0, 1, 2 and 3 pixels from the quad's left edge. Redux colours the pixel pairs from the span's
 * first pixel (R10); this scene tells whether that is the first pixel inside the draw area or the first pixel of the unclipped
 * span (they differ when the clip is an odd number of pixels in). */
static void sc_tex_gouraud_clip(void) {
    s32 k;

    load_all_tex();
    env_tex(0);
    for (k = 0; k < 4; k++) {
        Poly p;
        s32 x0 = k * 64 + 8;

        p.x[0] = x0;      p.y[0] = 10 + k * 40;
        p.x[1] = x0 + 48; p.y[1] = 10 + k * 40;
        p.x[2] = x0;      p.y[2] = 40 + k * 40;
        p.x[3] = x0 + 48; p.y[3] = 40 + k * 40;
        p.c[0] = 0x101010u; p.c[1] = 0xF0F0F0u; p.c[2] = 0x101010u; p.c[3] = 0xF0F0F0u;
        p.u[0] = 0;  p.v[0] = 0;
        p.u[1] = 48; p.v[1] = 0;
        p.u[2] = 0;  p.v[2] = 30;
        p.u[3] = 48; p.v[3] = 30;
        area(x0 + k, 0, 575, 479);
        poly(0x3C, &p, 0, TP15A(0));
    }
}

static void sc_tq_15_flatcolor(void) { tex_grid_c(0x2C, 2, 0, 0, 41, 1); }       /* a random flat colour */
static void sc_tq_8_flat_dither(void) { tex_grid_c(0x2C, 1, 0, 1, 42, 1); }

/* modulation: colour values around 80h, per channel and grey, with and without dither */
static void modulate_scene(u32 dither) {
    static const u32 vals[] = {0x00, 0x08, 0x20, 0x40, 0x7F, 0x80, 0x81, 0xA0, 0xC0, 0xFF};
    u32 i;

    seed(43);
    load_all_tex();
    env_tex(dither ? E1_DITHER : 0);
    for (i = 0; i < sizeof(vals) / sizeof(vals[0]); i++) {
        u32 c = vals[i];
        u32 cols[4] = {c * 0x010101u, c | 0x808000u, 0x800080u | (c << 8), 0x008080u | (c << 16)};
        u32 k;

        for (k = 0; k < 4; k++) {
            Poly p;
            s32 x0 = (s32)i * 56 + 2, y0 = (s32)k * 60 + 2;

            tex_uv(0, 48, 48, p.u, p.v);
            p.u[0] = p.u[2] = 20; p.u[1] = p.u[3] = 68;
            p.v[0] = p.v[1] = 20 + 8 * (u32)k; p.v[2] = p.v[3] = 68 + 8 * (u32)k;
            p.x[0] = x0; p.y[0] = y0; p.x[1] = x0 + 48; p.y[1] = y0;
            p.x[2] = x0; p.y[2] = y0 + 48; p.x[3] = x0 + 48; p.y[3] = y0 + 48;
            p.c[0] = p.c[1] = p.c[2] = p.c[3] = cols[k];
            poly(0x2C, &p, 0, TP15A(0));
            if (k == 3) {
                /* 4-bit with the same colour below */
                p.y[0] = p.y[1] = y0 + 62; p.y[2] = p.y[3] = y0 + 110;
                p.c[0] = p.c[1] = p.c[2] = p.c[3] = cols[0];
                poly(0x2C, &p, CL4, TP4(0));
            }
        }
    }
}

static void sc_tex_modulate(void) { modulate_scene(0); }
static void sc_tex_modulate_dither(void) { modulate_scene(1); }

static void sc_tex_semi(void) {
    u32 m;

    load_all_tex();
    env_tex(0);
    for (m = 0; m < 4; m++) {
        s32 ox = (s32)m * 144;
        u32 k;

        stripes((u32)ox, 0, 128, 300);
        for (k = 0; k < 6; k++) {
            Poly p;
            s32 y0 = (s32)k * 48 + 4;
            u32 cmd = (k & 1u) ? 0x2Fu : 0x2Eu;          /* semi-transparent, raw or modulated */
            u32 tpage = k < 2 ? TP15B(m) : (k < 4 ? TP4(m) : TP8(m));
            u32 clut = k < 2 ? 0u : (k < 4 ? CL4S : CL8S);

            p.x[0] = p.x[2] = ox + 4; p.x[1] = p.x[3] = ox + 68;
            p.y[0] = p.y[1] = y0; p.y[2] = p.y[3] = y0 + 40;
            p.u[0] = p.u[2] = 8; p.u[1] = p.u[3] = 72;
            p.v[0] = p.v[1] = 8 + 4 * (u32)k; p.v[2] = p.v[3] = 48 + 4 * (u32)k;
            p.c[0] = p.c[1] = p.c[2] = p.c[3] = 0x808080u;
            poly(cmd, &p, clut, tpage);
            /* the same through a rectangle with the page of E1 */
            GP0(E1PAGE(k < 2 ? 12 : (k < 4 ? 9 : 10), k < 2 ? 1 : 0, m, k < 2 ? 2 : (k < 4 ? 0 : 1)));
            rect(0x64u | (cmd & 3u), 0x808080u, ox + 76, y0, 8 + 4 * (u32)k, 8, clut, 40, 40);
        }
    }
}

/* R15 probe: semi-transparent modulated texels whose product exceeds 1Fh (colours over 80h), over the stripes, in each
 * blend mode (one column per ABR). Rows: 15-bit page with STP on every other 4x4 texel block (so each primitive has
 * blended and opaque texels), then 4-bit and 8-bit CLUTs with STP entries, and a raw row (no modulation: the control);
 * each row as a polygon and as a rectangle (E1's page). Dither off: flat polygons. Dither on: Gouraud polygons with four
 * equal colours (Redux does not dither a flat-modulated polygon, R11, which would hide this rule) and a flat raw control
 * (a raw Gouraud one is another question: Redux dithers it, gpu_soft does not); rectangles never dither. */
static void tex_semi_bright(u32 dither) {
    static const struct {
        u32 col, depth, raw;
    } rows[] = {
        {0xC0C0C0u, 2, 0}, {WHITE, 2, 0}, {0xC0FFA0u, 2, 0}, {0x909090u, 2, 0}, {0x808080u, 2, 0},
        {0x40E0C0u, 2, 0}, {0xC0C0C0u, 0, 0}, {WHITE, 1, 0}, {0xC0C0C0u, 2, 1},
    };
    u32 m;

    load_all_tex();
    env_tex(dither ? E1_DITHER : 0);
    for (m = 0; m < 4; m++) {
        s32 ox = (s32)m * 144;
        u32 k;

        stripes((u32)ox, 0, 144, 436);
        for (k = 0; k < sizeof(rows) / sizeof(rows[0]); k++) {
            Poly p;
            s32 y0 = (s32)k * 48 + 4;
            u32 d = rows[k].depth;
            u32 cmd = rows[k].raw ? 0x2Fu : (dither ? 0x3Eu : 0x2Eu);   /* the raw control flat: no dither either way */
            u32 tpage = d == 2 ? TP15B(m) : (d == 0 ? TP4(m) : TP8(m));
            u32 clut = d == 2 ? 0u : (d == 0 ? CL4S : CL8S);

            p.x[0] = p.x[2] = ox + 4; p.x[1] = p.x[3] = ox + 68;
            p.y[0] = p.y[1] = y0; p.y[2] = p.y[3] = y0 + 40;
            p.u[0] = p.u[2] = 8; p.u[1] = p.u[3] = 72;
            p.v[0] = p.v[1] = 8 + 4 * k; p.v[2] = p.v[3] = 48 + 4 * k;
            p.c[0] = p.c[1] = p.c[2] = p.c[3] = rows[k].col;
            poly(cmd, &p, clut, tpage);
            GP0(E1PAGE(d == 2 ? 12 : (d == 0 ? 9 : 10), d == 2 ? 1 : 0, m, d) | (dither ? E1_DITHER : 0u));
            rect(0x66u | rows[k].raw, rows[k].col, ox + 76, y0, 8 + 4 * k, 8, clut, 56, 40);
        }
    }
}

static void sc_tex_semi_bright(void) { tex_semi_bright(0); }
static void sc_tex_semi_bright_dither(void) { tex_semi_bright(1); }

static void sc_tex_window(void) {
    static const u32 mo[][4] = {{1, 1, 0, 0}, {1, 1, 1, 1}, {3, 3, 1, 2}, {7, 0, 2, 0}, {0, 7, 0, 3}, {2, 2, 3, 3},
                                {31, 31, 0, 0}, {31, 31, 5, 5}, {4, 4, 9, 9}, {5, 3, 6, 1}, {16, 16, 3, 3}, {8, 1, 31, 31}};
    u32 i;

    load_all_tex();
    env_tex(0);
    for (i = 0; i < sizeof(mo) / sizeof(mo[0]); i++) {
        u32 depth;

        for (depth = 0; depth < 3; depth++) {
            Poly p;
            s32 x0 = (s32)(i % 6) * 90 + 4, y0 = (s32)(i / 6) * 220 + (s32)depth * 70 + 4;

            GP0(0xE2000000u | mo[i][0] | (mo[i][1] << 5) | (mo[i][2] << 10) | (mo[i][3] << 15));
            p.x[0] = p.x[2] = x0; p.x[1] = p.x[3] = x0 + 64;
            p.y[0] = p.y[1] = y0; p.y[2] = p.y[3] = y0 + 64;
            p.u[0] = p.u[2] = 16; p.u[1] = p.u[3] = 80;
            p.v[0] = p.v[1] = 16; p.v[2] = p.v[3] = 80;
            p.c[0] = 0x808080u;
            poly(0x2D, &p, depth == 0 ? CL4 : (depth == 1 ? CL8 : 0u),
                 depth == 0 ? TP4(0) : (depth == 1 ? TP8(0) : TP15A(0)));
        }
    }
    GP0(0xE2000000u);
}

static void tex_rects(u32 depth, u32 seed_v, u32 flip) {
    static const u32 cmds[] = {0x64, 0x65, 0x6C, 0x6D, 0x74, 0x75, 0x7C, 0x7D, 0x66, 0x67, 0x7E, 0x6E};
    s32 cx, cy;
    u32 page = depth == 2 ? PAGE(12, 0, 1, 2) : (depth == 1 ? PAGE(10, 0, 1, 1) : PAGE(9, 0, 1, 0));
    u32 clut = depth == 2 ? 0u : (depth == 1 ? CL8 : CL4);

    seed(seed_v);
    load_all_tex();
    env_tex(0);
    GP0(E1(page | (flip << 12)));
    for (cy = 0; cy < 7; cy++) {
        for (cx = 0; cx < 9; cx++) {
            u32 cmd = cmds[(cx + cy * 9) % 12];

            if (flip) {
                GP0(E1(page | (((u32)(cx + cy) & 3u) << 12)));
            }
            rect(cmd, rcol(), cx * 64 + rr(2, 20), cy * 64 + rr(2, 20), (u32)rr(0, 255), (u32)rr(0, 255), clut,
                 (u32)rr(4, 40), (u32)rr(4, 40));
        }
    }
}

static void sc_trect_15(void)      { tex_rects(2, 50, 0); }
static void sc_trect_8(void)       { tex_rects(1, 51, 0); }
static void sc_trect_4(void)       { tex_rects(0, 52, 0); }
static void sc_trect_15_flip(void) { tex_rects(2, 53, 1); }
static void sc_trect_4_flip(void)  { tex_rects(0, 54, 1); }

static void sc_trect_clip(void) {
    s32 i;

    seed(55);
    load_all_tex();
    env_tex(0);
    GP0(E1(PAGE(12, 0, 0, 2)));
    area(100, 100, 300, 250);
    for (i = 0; i < 30; i++) {
        rect(0x65, 0, rr(60, 330), rr(60, 280), (u32)rr(0, 255), (u32)rr(0, 255), 0, (u32)rr(8, 80), (u32)rr(8, 80));
    }
    area(0, 0, 575, 479);
    /* u and v running past 255 inside one rectangle */
    rect(0x65, 0, 340, 100, 230, 230, 0, 60, 60);
    rect(0x65, 0, 420, 100, 255, 255, 0, 20, 20);
    GP0(E1(PAGE(12, 0, 0, 2) | (1u << 12)));
    rect(0x65, 0, 340, 200, 20, 100, 0, 60, 60);                  /* flipped, running below zero */
    GP0(E1(PAGE(12, 0, 0, 2) | (2u << 12)));
    rect(0x65, 0, 420, 200, 100, 20, 0, 60, 60);
    GP0(E1(PAGE(12, 0, 0, 2) | (3u << 12)));
    rect(0x65, 0, 500, 200, 10, 10, 0, 60, 60);
    area(100, 300, 150, 340);
    GP0(E1(PAGE(12, 0, 0, 2) | (1u << 12)));
    rect(0x65, 0, 90, 290, 100, 100, 0, 80, 80);                  /* flipped and clipped on the left/top */
    area(0, 0, 575, 479);
    GP0(E1(PAGE(12, 0, 0, 2)));
}

static void sc_tex_page_state(void) {
    Poly p;

    load_all_tex();
    env_tex(0);
    p.x[0] = p.x[2] = 4; p.x[1] = p.x[3] = 68;
    p.y[0] = p.y[1] = 4; p.y[2] = p.y[3] = 68;
    p.u[0] = p.u[2] = 8; p.u[1] = p.u[3] = 72;
    p.v[0] = p.v[1] = 8; p.v[2] = p.v[3] = 72;
    p.c[0] = p.c[1] = p.c[2] = p.c[3] = 0x808080u;
    GP0(E1(PAGE(12, 0, 0, 2)));
    rect(0x65, 0, 4, 80, 8, 8, 0, 64, 64);                       /* E1's 15-bit page */
    poly(0x2D, &p, CL4, TP4(0));                                  /* a polygon with its own 4-bit page */
    rect(0x65, 0, 80, 80, 8, 8, CL4, 64, 64);                     /* afterwards: whose page does the rectangle use? */
    GP0(E1(PAGE(10, 0, 0, 1)));
    rect(0x65, 0, 160, 80, 8, 8, CL8, 64, 64);
    p.x[0] += 80; p.x[1] += 80; p.x[2] += 80; p.x[3] += 80;
    poly(0x2D, &p, 0, TP15A(0));
    rect(0x65, 0, 160, 4, 8, 8, 0, 64, 64);
    p.x[0] += 80; p.x[1] += 80; p.x[2] += 80; p.x[3] += 80;
    poly(0x2D, &p, 0, PAGE(12, 0, 0, 3));                         /* texture page type 3: 15-bit */
    stripes(0, 160, 256, 80);
    GP0(E1(0));
    p.y[0] = p.y[1] = 164; p.y[2] = p.y[3] = 236;
    p.x[0] = p.x[2] = 4; p.x[1] = p.x[3] = 68;
    poly(0x2E, &p, 0, TP15B(1));                                  /* semi-transparent, mode 1 from the attribute */
    rect(0x66, 0x808080u, 80, 164, 8, 8, 0, 64, 64);              /* semi rectangle: mode from E1 after the polygon */
    GP0(E1(E1_ABR(3)));
    p.x[0] = p.x[2] = 160; p.x[1] = p.x[3] = 224;
    poly(0x2E, &p, 0, TP15B(0));
    rect(0x66, 0x808080u, 230, 164, 8, 8, 0, 20, 64);
    GP0(E1(0x800u | PAGE(12, 0, 0, 2)));                          /* bit 11: the second texture page row */
    rect(0x65, 0, 4, 250, 8, 8, 0, 64, 64);
    GP0(E1(0));
}

static void sc_tex_cache(void) {
    u32 u, v;

    /* a texture overwritten without GP0(01h): does the next draw see the new texels? */
    seed(56);
    load_t15(0);
    load_t4();
    load_cluts();
    env_tex(0);
    GP0(E1(PAGE(12, 0, 0, 2)));
    rect(0x65, 0, 4, 4, 0, 0, 0, 64, 64);
    for (v = 0; v < 64; v++) {
        for (u = 0; u < 64; u++) {
            tex_buf[v * 64 + u] = (u16)(0x7FFFu - t15(u, v));
        }
    }
    up(P15A_X, 0, 64, 64, tex_buf);
    rect(0x65, 0, 80, 4, 0, 0, 0, 64, 64);                        /* after the overwrite, no cache flush */
    GP0(CMD(0x01, 0));
    rect(0x65, 0, 160, 4, 0, 0, 0, 64, 64);                       /* after GP0(01h) */
    /* a CLUT overwritten the same way */
    GP0(E1(PAGE(9, 0, 0, 0)));
    rect(0x65, 0, 4, 100, 0, 0, CL4, 64, 64);
    {
        u16 c[16];

        for (u = 0; u < 16; u++) {
            c[u] = (u16)(0x7FFFu - clcol(u));
        }
        c[0] = 0;
        up(0, 501, 16, 1, c);
    }
    rect(0x65, 0, 80, 100, 0, 0, CL4, 64, 64);
    GP0(CMD(0x01, 0));
    rect(0x65, 0, 160, 100, 0, 0, CL4, 64, 64);
}

static void sc_tex_vram_wrap(void) {
    u32 u, v;

    /* a 15-bit page at x = 960: its right part lies beyond the VRAM edge; the upload wraps to x = 0..191 */
    env(0);
    area(0, 100, 575, 479);
    for (v = 0; v < 16; v++) {
        for (u = 0; u < 256; u++) {
            tex_buf[v * 256 + u] = t15(u, v);
        }
    }
    up(960, 0, 256, 16, tex_buf);
    GP0(E1(PAGE(15, 0, 0, 2)));
    rect(0x65, 0, 4, 110, 0, 0, 0, 256, 16);
    rect(0x65, 0, 4, 140, 40, 0, 0, 200, 16);
    {
        Poly p;

        p.x[0] = p.x[2] = 4; p.x[1] = p.x[3] = 260;
        p.y[0] = p.y[1] = 170; p.y[2] = p.y[3] = 186;
        p.u[0] = p.u[2] = 0; p.u[1] = p.u[3] = 255;
        p.v[0] = p.v[1] = 0; p.v[2] = p.v[3] = 15;
        p.c[0] = 0x808080u;
        poly(0x2D, &p, 0, PAGE(15, 0, 0, 2));
    }
}

/* ---- the driver --------------------------------------------------------------------------------------------- */

typedef struct {
    const char *name;
    void (*fn)(void);
    u32 cw, ch;
} Sweep;

static void sc_dither_phase(void) {
    /* A constant Gouraud colour straddling three quantisation boundaries, with an odd offset. */
    env(E1_DITHER);
    GP0(E5(1, 3));
    GP0(CMD(0x30, RGB(7, 8, 10)), XY(0, 0), RGB(7, 8, 10), XY(24, 0), RGB(7, 8, 10), XY(0, 24));
}

static void sc_window_wrap(void) {
    load_all_tex();
    env_tex(PAGE(12, 0, 0, 2));
    /* Noncontiguous masks, both axes wrap. Clear E2 for the neighbouring control. */
    GP0(0xE2000000u | 21u | (10u << 5) | (19u << 10) | (27u << 15));
    GP0(CMD(0x65, 0), XY(8, 8), UV(248, 248, 0), WH(32, 32));
    GP0(0xE2000000u);
    GP0(CMD(0x65, 0), XY(40, 8), UV(248, 248, 0), WH(32, 32));
}

static void sc_line_copy_read(void) {
    /* Dither is off to isolate two Redux differences: copies and reads restart crossing axes at zero (R2),
     * and copies ignore the E6h mask settings (R3). */
    env(E1_ABR(1));
    GP0(CMD(0x5A, RGB(175, 5, 47)), XY(9, 2), RGB(1, 89, 251), XY(0, 2),
        RGB(240, 50, 8), XY(0, 8), TERM);
    GP0(E6(1));
    GP0(GP0_VV, XY(0, 2), XY(1022, 511), WH(5, 3));
    GP0(E6(2));
    GP0(GP0_VV, XY(1022, 511), XY(1023, 511), WH(7, 3));
    GP0(E6(0));
    GP0(GP0_VV, XY(1022, 511), XY(1023, 511), WH(7, 3));
    scenes_read(1022, 511, 9, 3);
}

static const Sweep sweeps[] = {
    {"fill-basic", sc_fill_basic, NO_CELLS},
    {"fill-state", sc_fill_state, NO_CELLS},
    {"fill-wrap", sc_fill_wrap, NO_CELLS},
    {"fill-height-edge", sc_fill_height_edge, NO_CELLS},
    {"fill-x-unaligned", sc_fill_x_unaligned, NO_CELLS},
    {"fill-width-edge", sc_fill_width_edge, NO_CELLS},
    {"tri-orders", sc_tri_orders, 40, 40},
    {"tri-flat-random", sc_tri_flat_random, 32, 32},
    {"tri-tiny", sc_tri_tiny, 8, 8},
    {"tri-degenerate", sc_tri_degenerate, NO_CELLS},
    {"quad-shared-diagonal-semi", sc_quad_shared_semi, 40, 40},
    {"quad-concave-semi", sc_quad_concave_semi, 40, 40},
    {"tri-offset", sc_tri_offset, NO_CELLS},
    {"tri-offset-overflow", sc_tri_offset_overflow, NO_CELLS},
    {"rect-offset-overflow", sc_rect_offset_overflow, NO_CELLS},
    {"tri-oversize", sc_tri_oversize, NO_CELLS},
    {"quad-oversize", sc_quad_oversize, NO_CELLS},
    {"gouraud-tri", sc_gouraud_tri, 32, 32},
    {"gouraud-tri-dither", sc_gouraud_tri_dither, 32, 32},
    {"gouraud-quad", sc_gouraud_quad, 40, 40},
    {"gouraud-quad-dither", sc_gouraud_quad_dither, 40, 40},
    {"gouraud-ramps", sc_gouraud_ramps, NO_CELLS},
    {"gouraud-ramps-dither", sc_gouraud_ramps_dither, NO_CELLS},
    {"flat-dither", sc_flat_dither, NO_CELLS},
    {"flat-line-dither", sc_flat_line_dither, NO_CELLS},
    {"semi-poly", sc_semi_poly, NO_CELLS},
    {"semi-rect-line", sc_semi_rect_line, NO_CELLS},
    {"mask-draw", sc_mask_draw, NO_CELLS},
    {"mask-line", sc_mask_line, NO_CELLS},
    {"mask-xfer", sc_mask_xfer, NO_CELLS},
    {"line-flat", sc_line_flat, 32, 32},
    {"line-flat-dither", sc_line_flat_dither, 32, 32},
    {"line-gouraud", sc_line_gouraud, 32, 32},
    {"line-gouraud-dither", sc_line_gouraud_dither, 32, 32},
    {"line-axes", sc_line_axes, NO_CELLS},
    {"polyline", sc_polyline, 32, 32},
    {"line-edges", sc_line_edges, NO_CELLS},
    {"rect-var", sc_rect_var, 36, 36},
    {"rect-fixed", sc_rect_fixed, 32, 32},
    {"rect-clip", sc_rect_clip, NO_CELLS},
    {"xfer-cpu", sc_xfer_cpu, NO_CELLS},
    {"xfer-cpu-wrap", sc_xfer_cpu_wrap, NO_CELLS},
    {"xfer-vram", sc_xfer_vram, NO_CELLS},
    {"xfer-vram-wrap", sc_xfer_vram_wrap, NO_CELLS},
    {"xfer-vram-size-w0", sc_xfer_vram_size_w0, NO_CELLS},
    {"xfer-vram-size-h0", sc_xfer_vram_size_h0, NO_CELLS},
    {"xfer-vram-size-w1025", sc_xfer_vram_size_w1025, NO_CELLS},
    {"xfer-vram-size-h512", sc_xfer_vram_size_h512, NO_CELLS},
    {"xfer-vram-size-h513", sc_xfer_vram_size_h513, NO_CELLS},
    {"xfer-cpu-size-w1025", sc_xfer_cpu_size_w1025, NO_CELLS},
    {"xfer-cpu-size-h513", sc_xfer_cpu_size_h513, NO_CELLS},
    {"xfer-cpu-size-w0", sc_xfer_cpu_size_w0, NO_CELLS},
    {"xfer-cpu-size-h0", sc_xfer_cpu_size_h0, NO_CELLS},
    {"read-inside", sc_read_inside, NO_CELLS},
    {"read-right", sc_read_right, NO_CELLS},
    {"read-bottom", sc_read_bottom, NO_CELLS},
    {"read-both", sc_read_both, NO_CELLS},
    {"read-odd", sc_read_odd, NO_CELLS},
    {"read-odd-wrap", sc_read_odd_wrap, NO_CELLS},
    {"read-row", sc_read_row, NO_CELLS},
    {"read-1x1", sc_read_1x1, NO_CELLS},
    {"read-size-w0", sc_read_size_w0, NO_CELLS},
    {"read-size-h0", sc_read_size_h0, NO_CELLS},
    {"read-size-w1025", sc_read_size_w1025, NO_CELLS},
    {"read-size-h513", sc_read_size_h513, NO_CELLS},
    {"area-clip", sc_area_clip, NO_CELLS},
    {"area-clip-line", sc_area_clip_line, NO_CELLS},
    {"draw-to-display", sc_draw_to_display, NO_CELLS},
    {"tex-quad-15-raw", sc_tq_15_raw, 64, 64},
    {"tex-quad-8-raw", sc_tq_8_raw, 64, 64},
    {"tex-quad-4-raw", sc_tq_4_raw, 64, 64},
    {"tex-quad-15-mod80", sc_tq_15_mod80, 64, 64},
    {"tex-quad-4-mod80", sc_tq_4_mod80, 64, 64},
    {"tex-tri-15-raw", sc_tt_15_raw, 64, 64},
    {"tex-tri-8-raw", sc_tt_8_raw, 64, 64},
    {"tex-tri-4-raw", sc_tt_4_raw, 64, 64},
    {"tex-quad-15-gouraud", sc_tq_15_gouraud, 64, 64},
    {"tex-quad-15-gouraud-dither", sc_tq_15_gouraud_dither, 64, 64},
    {"tex-quad-4-gouraud-dither", sc_tq_4_gouraud_dither, 64, 64},
    {"tex-tri-15-gouraud", sc_tt_15_gouraud, 64, 64},
    {"tex-tri-15-gouraud-dither", sc_tt_15_gouraud_dither, 64, 64},
    {"tex-uvid-polys", sc_uvid_polys, NO_CELLS},
    {"tex-uvid-slivers", sc_uvid_slivers, NO_CELLS},
    {"tex-uvid-quad-fold", sc_uvid_quad_fold, NO_CELLS},
    {"tex-gouraud-clip", sc_tex_gouraud_clip, NO_CELLS},
    {"tex-quad-15-flat", sc_tq_15_flatcolor, 64, 64},
    {"tex-quad-8-flat-dither", sc_tq_8_flat_dither, 64, 64},
    {"tex-modulate", sc_tex_modulate, NO_CELLS},
    {"tex-modulate-dither", sc_tex_modulate_dither, NO_CELLS},
    {"tex-semi", sc_tex_semi, NO_CELLS},
    {"tex-semi-bright", sc_tex_semi_bright, NO_CELLS},
    {"tex-semi-bright-dither", sc_tex_semi_bright_dither, NO_CELLS},
    {"tex-window", sc_tex_window, NO_CELLS},
    {"tex-rect-15", sc_trect_15, 64, 64},
    {"tex-rect-8", sc_trect_8, 64, 64},
    {"tex-rect-4", sc_trect_4, 64, 64},
    {"tex-rect-15-flip", sc_trect_15_flip, 64, 64},
    {"tex-rect-4-flip", sc_trect_4_flip, 64, 64},
    {"tex-rect-clip", sc_trect_clip, NO_CELLS},
    {"tex-page-state", sc_tex_page_state, NO_CELLS},
    {"tex-cache", sc_tex_cache, NO_CELLS},
    {"tex-vram-wrap", sc_tex_vram_wrap, NO_CELLS},
    {"line-copy-read", sc_line_copy_read, NO_CELLS},
    {"window-wrap", sc_window_wrap, NO_CELLS},
    {"dither-phase", sc_dither_phase, NO_CELLS},
};

void scenes_sweeps(void) {
    u32 i;

    for (i = 0; i < sizeof(sweeps) / sizeof(sweeps[0]); i++) {
        scenes_begin(sweeps[i].name, sweeps[i].cw, sweeps[i].ch);
        sweeps[i].fn();
        scenes_end();
    }
}
