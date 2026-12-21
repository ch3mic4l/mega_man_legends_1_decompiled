/* Equivalence test of the FUNCTIONAL `Map_clip_wall_left_top` (src/main/collide_moji_hud.c): the box clip for a slanted wall, the right-leaning kind (the mirror
 * image of `Map_clip_wall_right_top`), of a collision box against two points in scratchpad coordinates. Stage rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Map_clip_wall_left_top.s of the matching build's split):
 *
 *   - the second argument is compared with 0x35 and only then; the box is four halfwords at arg0 ([0] and [1] the x range, [2] and [3] the y
 *     range, each loaded UNSIGNED) and the scratchpad halfwords 0x126, 0x124, 0x12A, 0x128 (unsigned) are combined with them in that order, in 32
 *     bits: for any other value box[0] - sp[0x126], box[1] + sp[0x124], box[2] - sp[0x12A], box[3] + sp[0x128]; for 0x35 the sign of each is the
 *     opposite. Each result is stored back as a halfword (the low 16 bits; the box is rewritten whatever the later tests say) and the register
 *     copy is sign-extended from 16 bits: x0, x1, y0, y1;
 *   - dx = x1 - x0 and dy = y1 - y0 (32-bit); the point P is the signed halfwords at sp 0xC0 (px) and 0xC4 (py). The left edge: xl = x1 -
 *     (py - y0) * dx / dy - 4, the product wrapping in 32 bits and the division signed, toward zero; the register is replaced by x0 when it is less
 *     than x0. The top edge: yt = y1 - (px - x0) * dy / dx - 4, replaced by y0 when it is less than y0. A zero dx or dy would trap (a break after the
 *     compare of the divisor), as would an INT_MIN dividend with a divisor of -1: neither is a case here;
 *   - four strict signed tests, in this order, and any failure returns 0 with nothing else written (the scratchpad words 0xF0.. stay): xl < px,
 *     px < x1, yt < py, py < y1. A pass needs dx > 0 and dy > 0, so both divisors are positive then;
 *   - on a pass: the second point Q is the signed halfwords at sp 0xC8 (qx) and 0xCC (qy); the four halfwords are stored: sp 0xF0 = xl, 0xF8 = x1,
 *     0xF4 = yt, 0xFC = y1 (low 16 bits of the 32-bit registers); the result is 1 when x1 - (qy - y0) * dx / dy < qx, or else when y1 - (qx - x0) *
 *     dy / dx < qy (both signed 32-bit, the divisions toward zero, the numerators negative for a Q outside the box), and 2 when neither.
 *
 * Two independent expectations: (1) by construction, in 64-bit integers with the two edge lines written as such (the wall runs from (x1, y0) to
 * (x0, y1): its x at a given height and its y at a given x), the clamps as min and max; (2) `asm_model()`, the asm's 32-bit register sequence.
 * Neither calls the C. Synthetic data: the box in `ps1ram`, the scratchpad halfwords in `g_scratch`; every other byte of both areas is a sentinel
 * and must be unchanged. A case whose product reaches 2^31 has no 64-bit "by construction" value equal to the asm's: there the asm model (32-bit wrap,
 * like the PC build's -fwrapv) is the only expectation and the case is counted. A case with a zero dx or dy (the asm traps) is not run. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 Map_clip_wall_left_top(s16 *box, s32 type);

#define BOX_OFF 0x000C4100u
#define BOX_AREA (BOX_OFF - 0x20u)
#define BOX_AREA_LEN 0x60u
#define SP_LO 0xA0u /* the scratchpad halfwords used lie in 0xC0..0x12B */
#define SP_LEN 0x90u

#define SP_X0 0x126u
#define SP_X1 0x124u
#define SP_Y0 0x12Au
#define SP_Y1 0x128u
#define SP_PX 0xC0u
#define SP_PY 0xC4u
#define SP_QX 0xC8u
#define SP_QY 0xCCu
#define SP_OUT_XL 0xF0u
#define SP_OUT_X1 0xF8u
#define SP_OUT_YT 0xF4u
#define SP_OUT_Y1 0xFCu

#define FLIP 0x35 /* the argument that flips every sign */

typedef struct {
    s32 mode;               /* the second argument */
    u16 bx0, bx1, by0, by1; /* the box as stored */
    u16 sx0, sx1, sy0, sy1; /* the offsets (sp 0x126, 0x124, 0x12A, 0x128) */
    s16 px, py, qx, qy;     /* the points (sp 0xC0, 0xC4; 0xC8, 0xCC) */
} In;

static u32 rng_state = 0x4E750u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static s16 sx16(u32 v) {
    return (s16)(u16)(v & 0xFFFFu); /* the low 16 bits as a signed halfword */
}

static void put16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

typedef struct {
    s32 ret;
    u16 box[4];
    int wrote;  /* the four outputs are written */
    u16 out[4]; /* xl, yt, x1, y1 at sp 0xF0, 0xF4, 0xF8, 0xFC */
    int fits;   /* every product the path computes stays below 2^31 in size */
    int trap;   /* the asm would trap (a zero divisor): not run */
} Res;

static int fits32(int64_t p) {
    return p >= -((int64_t)1 << 31) && p < ((int64_t)1 << 31);
}

/* the asm on 32-bit registers (every product wraps like the asm's multiply); the names are the asm's registers */
static Res asm_model(const In *in) {
    Res r;
    s32 t5, t4, t1, t2, t0, a1, v0, v1, a3, a0, a2, t3;
    s32 qy, qx;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    if (in->mode != FLIP) {
        v0 = (s32)(u32)((u32)in->bx0 - in->sx0);
        r.box[0] = (u16)v0;
        t5 = (s16)v0;
        v1 = (s32)(u32)(in->bx1 + in->sx1);
        r.box[1] = (u16)v1;
        t4 = (s16)v1;
        v0 = (s32)(u32)((u32)in->by0 - in->sy0);
        r.box[2] = (u16)v0;
        t1 = (s16)v0;
        v1 = (s32)(u32)(in->by1 + in->sy1);
    } else {
        v0 = (s32)(u32)(in->bx0 + in->sx0);
        r.box[0] = (u16)v0;
        t5 = (s16)v0;
        v1 = (s32)(u32)((u32)in->bx1 - in->sx1);
        r.box[1] = (u16)v1;
        t4 = (s16)v1;
        v0 = (s32)(u32)(in->by0 + in->sy0);
        r.box[2] = (u16)v0;
        t1 = (s16)v0;
        v1 = (s32)(u32)((u32)in->by1 - in->sy1);
    }
    t2 = (s16)v1;
    r.box[3] = (u16)v1;
    t3 = in->py;
    t0 = t4 - t5; /* dx */
    a1 = t2 - t1; /* dy */
    if (t0 == 0 || a1 == 0) {
        r.trap = 1;
        return r;
    }
    r.fits &= fits32((int64_t)(t3 - t1) * t0) && fits32((int64_t)(in->px - t5) * a1);
    v0 = (s32)((u32)(t3 - t1) * (u32)t0);
    v0 = v0 / a1;
    v0 = t4 - v0;
    a3 = v0 - 4;
    if (a3 < t5)
        a3 = t5;
    a0 = in->px;
    v0 = (s32)((u32)(a0 - t5) * (u32)a1);
    v0 = v0 / t0;
    v0 = t2 - v0;
    a2 = v0 - 4;
    if (a2 < t1)
        a2 = t1;
    if (!(a3 < a0) || !(a0 < t4) || !(a2 < t3) || !(t3 < t2)) {
        r.ret = 0;
        return r;
    }
    qy = in->qy;
    qx = in->qx;
    r.fits &= fits32((int64_t)(qy - t1) * t0) && fits32((int64_t)(qx - t5) * a1);
    a0 = (s32)((u32)(qy - t1) * (u32)t0) / a1;
    v0 = (s32)((u32)(qx - t5) * (u32)a1) / t0;
    r.wrote = 1;
    r.out[0] = (u16)a3;
    r.out[1] = (u16)a2;
    r.out[2] = (u16)t4;
    r.out[3] = (u16)t2;
    a3 = t4 - a0;
    v1 = a3 < qx;
    a2 = t2 - v0;
    if (v1)
        r.ret = 1;
    else
        r.ret = (a2 < qy) ? 1 : 2;
    return r;
}

static int64_t tdiv(int64_t n, int64_t d) {
    return n / d; /* C's division truncates toward zero, like the asm's div */
}

/* by construction, in 64-bit integers: the wall runs from the box's corner (x1, y0) to (x0, y1); the left edge of the trimmed box is where the wall's
 * line passes the point's height, 4 further left and no further than x0; the top edge is where it passes the point's x, 4 higher than that and no
 * higher than y0's row; the point must lie strictly inside; Q is then compared with the same two line positions */
static Res by_construction(const In *in) {
    Res r;
    int flip = in->mode == FLIP;
    int64_t x0 = sx16(flip ? (u32)in->bx0 + in->sx0 : (u32)in->bx0 - in->sx0);
    int64_t x1 = sx16(flip ? (u32)in->bx1 - in->sx1 : (u32)in->bx1 + in->sx1);
    int64_t y0 = sx16(flip ? (u32)in->by0 + in->sy0 : (u32)in->by0 - in->sy0);
    int64_t y1 = sx16(flip ? (u32)in->by1 - in->sy1 : (u32)in->by1 + in->sy1);
    int64_t px = in->px, py = in->py, qx = in->qx, qy = in->qy;
    int64_t dx = x1 - x0, dy = y1 - y0, xl, yt, n1, n2;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    r.box[0] = (u16)(flip ? (u32)in->bx0 + in->sx0 : (u32)in->bx0 - in->sx0);
    r.box[1] = (u16)(flip ? (u32)in->bx1 - in->sx1 : (u32)in->bx1 + in->sx1);
    r.box[2] = (u16)(flip ? (u32)in->by0 + in->sy0 : (u32)in->by0 - in->sy0);
    r.box[3] = (u16)(flip ? (u32)in->by1 - in->sy1 : (u32)in->by1 + in->sy1);
    if (dx == 0 || dy == 0) {
        r.trap = 1;
        return r;
    }
    n1 = (py - y0) * dx;
    n2 = (px - x0) * dy;
    r.fits = fits32(n1) && fits32(n2);
    xl = x1 - tdiv(n1, dy) - 4;
    if (xl < x0)
        xl = x0;
    yt = y1 - tdiv(n2, dx) - 4;
    if (yt < y0)
        yt = y0;
    if (!(xl < px && px < x1 && yt < py && py < y1)) {
        r.ret = 0;
        return r;
    }
    {
        int64_t m1 = (qy - y0) * dx, m2 = (qx - x0) * dy;

        r.fits = r.fits && fits32(m1) && fits32(m2);
        r.ret = (x1 - tdiv(m1, dy) < qx || y1 - tdiv(m2, dx) < qy) ? 1 : 2;
    }
    r.wrote = 1;
    r.out[0] = (u16)xl;
    r.out[1] = (u16)yt;
    r.out[2] = (u16)x1;
    r.out[3] = (u16)y1;
    return r;
}

static void fill_sentinels(void) {
    u32 i;
    for (i = 0; i < BOX_AREA_LEN; i++)
        ps1ram[BOX_AREA + i] = (u8)(0xA0 | ((i * 5) & 0xF));
    for (i = 0; i < SP_LEN; i++)
        g_scratch[SP_LO + i] = (u8)(0xB0 | ((i * 3) & 0xF));
}

static int ncalls, noverflow, ntrap, npass, nret[3];

static void run_case(const In *in);

/* run_case plus the hand-worked result: `ret`, and for a pass the trimmed box's left edge xl and top edge yt */
static void pin(In in, int want, int xl, int yt) {
    Res a = asm_model(&in), c = by_construction(&in);

    FT_CHECK(c.ret == want && a.ret == want);
    if (want != 0) {
        FT_CHECK(a.wrote && c.wrote);
        if (!((s16)a.out[0] == xl && (s16)c.out[0] == xl && (s16)a.out[1] == yt && (s16)c.out[1] == yt))
            fprintf(stderr, "Map_clip_wall_left_top pin: P (%d, %d) Q (%d, %d): asm model xl %d yt %d, construction xl %d yt %d, hand xl %d yt %d\n", in.px, in.py, in.qx,
                    in.qy, (s16)a.out[0], (s16)a.out[1], (s16)c.out[0], (s16)c.out[1], xl, yt);
        FT_CHECK((s16)a.out[0] == xl && (s16)c.out[0] == xl && (s16)a.out[1] == yt && (s16)c.out[1] == yt);
    } else {
        FT_CHECK(!a.wrote && !c.wrote);
    }
    run_case(&in);
}

static void run_case(const In *in) {
    Res w = by_construction(in);
    Res m = asm_model(in);
    u8 want_box[BOX_AREA_LEN], want_sp[SP_LEN];
    s32 got;
    int ok, k;

    if (w.trap || m.trap) {
        FT_CHECK(w.trap && m.trap);
        ntrap++;
        return;
    }
    if (!w.fits) {
        /* a product of 2^31 or more: the exact value by construction is not the 32-bit one; the PC build is -fwrapv (the C's signed multiplication
         * wraps like the asm's mult), so the asm's wrapped arithmetic is the only expectation here */
        w = m;
        noverflow++;
    }
    FT_CHECK(w.ret == m.ret && w.wrote == m.wrote && memcmp(w.box, m.box, sizeof(w.box)) == 0 && memcmp(w.out, m.out, sizeof(w.out)) == 0);

    fill_sentinels();
    put16(ps1ram, BOX_OFF, in->bx0);
    put16(ps1ram, BOX_OFF + 2, in->bx1);
    put16(ps1ram, BOX_OFF + 4, in->by0);
    put16(ps1ram, BOX_OFF + 6, in->by1);
    put16(g_scratch, SP_X0, in->sx0);
    put16(g_scratch, SP_X1, in->sx1);
    put16(g_scratch, SP_Y0, in->sy0);
    put16(g_scratch, SP_Y1, in->sy1);
    put16(g_scratch, SP_PX, (u16)in->px);
    put16(g_scratch, SP_PY, (u16)in->py);
    put16(g_scratch, SP_QX, (u16)in->qx);
    put16(g_scratch, SP_QY, (u16)in->qy);
    memcpy(want_box, ps1ram + BOX_AREA, BOX_AREA_LEN);
    memcpy(want_sp, g_scratch + SP_LO, SP_LEN);
    for (k = 0; k < 4; k++)
        put16(want_box, BOX_OFF - BOX_AREA + 2u * (u32)k, w.box[k]);
    if (w.wrote) {
        put16(want_sp, SP_OUT_XL - SP_LO, w.out[0]);
        put16(want_sp, SP_OUT_YT - SP_LO, w.out[1]);
        put16(want_sp, SP_OUT_X1 - SP_LO, w.out[2]);
        put16(want_sp, SP_OUT_Y1 - SP_LO, w.out[3]);
    }

    got = Map_clip_wall_left_top((s16 *)(ps1ram + BOX_OFF), in->mode);
    ncalls++;
    nret[w.ret]++;
    npass += w.wrote;

    ok = got == w.ret && memcmp(ps1ram + BOX_AREA, want_box, BOX_AREA_LEN) == 0 && memcmp(g_scratch + SP_LO, want_sp, SP_LEN) == 0;
    if (!ok)
        fprintf(stderr,
                "Map_clip_wall_left_top: mode 0x%X box raw 0x%X 0x%X 0x%X 0x%X offsets 0x%X 0x%X 0x%X 0x%X P (%d, %d) Q (%d, %d): got %d want %d (box/scratch %s)\n",
                (unsigned)in->mode, in->bx0, in->bx1, in->by0, in->by1, in->sx0, in->sx1, in->sy0, in->sy1, in->px, in->py, in->qx, in->qy, got, w.ret,
                memcmp(ps1ram + BOX_AREA, want_box, BOX_AREA_LEN) == 0 && memcmp(g_scratch + SP_LO, want_sp, SP_LEN) == 0 ? "same" : "differ");
    FT_CHECK(ok);
}

/* a box x0..x1 by y0..y1 (the coordinates AFTER the offsets): the stored halfwords are what the function's sign choice turns back into them */
static In mk(s32 mode, s32 x0, s32 x1, s32 y0, s32 y1, u16 sx0, u16 sx1, u16 sy0, u16 sy1, s32 px, s32 py, s32 qx, s32 qy) {
    In i;
    int flip = mode == FLIP;

    i.mode = mode;
    i.sx0 = sx0;
    i.sx1 = sx1;
    i.sy0 = sy0;
    i.sy1 = sy1;
    i.bx0 = (u16)(flip ? x0 - sx0 : x0 + sx0);
    i.bx1 = (u16)(flip ? x1 + sx1 : x1 - sx1);
    i.by0 = (u16)(flip ? y0 - sy0 : y0 + sy0);
    i.by1 = (u16)(flip ? y1 + sy1 : y1 - sy1);
    i.px = (s16)px;
    i.py = (s16)py;
    i.qx = (s16)qx;
    i.qy = (s16)qy;
    return i;
}

void functest_Map_clip_wall_left_top(void) {
    static const u16 OFFS[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234};
    static const s32 MODES[] = {0, FLIP, 0x34, 0x36, -1, 0x135};
    int a, b, c, d, e, f, g, h, m;
    u32 k;
    In in;

    ncalls = noverflow = ntrap = npass = 0;
    nret[0] = nret[1] = nret[2] = 0;

    /* hand-derived pins, each against the result worked out by hand and against both models. Box x 0..10, y 0..10 (dx = dy = 10): the left edge is
     * 10 - py - 4 = 6 - py (never below 0) and the top edge 6 - px (never below 0); P (5, 5): left edge 1, top edge 1. The wall's line gives the
     * x 10 - qy at Q's height and the y 10 - qx at Q's x, so Q is "beyond" it (1) when qx + qy > 10 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 6, 5), 1, 1, 1);   /* 10 - 5 = 5 < 6 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 5, 5), 2, 1, 1);   /* 5 < 5 no; 10 - 5 = 5 < 5 no */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 4, 5), 2, 1, 1);
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 4, 7), 1, 1, 1);   /* 10 - 7 = 3 < 4 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 2, 2), 2, 1, 1);
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 3, 8), 1, 1, 1);   /* 10 - 8 = 2 < 3 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 2, 5, 1, 1), 2, 1, 4);   /* P (2, 5): left edge 1 < 2, top edge 6 - 2 = 4 < 5 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 9, 9, 0, 0), 2, 0, 0);   /* P (9, 9): both edges 6 - 9 = -3 raised to 0 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 1, 5, 0, 0), 0, 0, 0);   /* P (1, 5): left edge 1, 1 < 1 fails */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 0, 5, 0, 0), 0, 0, 0);   /* px on x0: not right of the left edge 1 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 10, 5, 0, 0), 0, 0, 0);  /* px on x1 */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 10, 0, 0), 0, 0, 0);  /* py on y1: left edge 0, top edge 1, 10 < 10 fails */
    pin(mk(0, 0, 10, 0, 10, 0, 0, 0, 0, 9, 0, 0, 0), 0, 0, 0);   /* P (9, 0): left edge 6 < 9, the top edge -3 is raised to y0 = 0 and 0 < 0 fails */
    /* x 0..3, y 0..10 (dx 3, dy 10): P (2, 5): left edge 3 - 5 * 3 / 10 - 4 = 3 - 1 - 4 = -2 raised to 0, top edge 10 - 2 * 10 / 3 - 4 = 10 - 6 - 4 = 0 (Q far right and below: 1) */
    pin(mk(0, 0, 3, 0, 10, 0, 0, 0, 0, 2, 5, 100, 100), 1, 0, 0);
    pin(mk(0, 0, 3, 0, 10, 0, 0, 0, 0, 2, 0, 100, 100), 0, 0, 0);  /* P (2, 0): the top edge stays at y0 = 0 and 0 < 0 fails */
    pin(mk(0, 0, 3, 0, 10, 0, 0, 0, 0, 1, 3, 100, 100), 0, 0, 0);  /* P (1, 3): top edge 10 - 10 / 3 - 4 = 3, 3 < 3 fails (the left edge 0 < 1 and 1 < 3 pass) */
    pin(mk(0, 0, 3, 0, 10, 0, 0, 0, 0, 1, 4, 100, 100), 1, 0, 3);  /* P (1, 4): top edge 3 < 4 passes; Q: 3 - 300 / 10 < 100 */
    /* x 0..10, y 0..3 (dx 10, dy 3), P (5, 2): left edge 10 - 20 / 3 - 4 = 10 - 6 - 4 = 0 (6.67 cut to 6), top edge 3 - 15 / 10 - 4 = 3 - 1 - 4 = -2 raised to 0 */
    pin(mk(0, 0, 10, 0, 3, 0, 0, 0, 0, 5, 2, 14, -1), 1, 0, 0);   /* Q (14, -1): the line at qy is 10 - (-10 / 3) = 10 + 3 = 13 (toward zero; cut down 14): 13 < 14 */
    pin(mk(0, 0, 10, 0, 3, 0, 0, 0, 0, 5, 2, 13, -1), 2, 0, 0);   /* 13 < 13 no; 3 - 39 / 10 = 3 - 3 = 0 < -1 no */
    pin(mk(0, 0, 10, 0, 3, 0, 0, 0, 0, 5, 2, -3, 4), 1, 0, 0);    /* 10 - 40 / 3 = -3 < -3 no, but 3 - (-9 / 10) = 3 - 0 = 3 < 4: the second compare alone (cut down: 4 < 4 no) */
    pin(mk(0, 0, 10, 0, 3, 0, 0, 0, 0, 5, 2, -3, 3), 2, 0, 0);    /* 10 - 10 = 0 < -3 no; 3 < 3 no */
    pin(mk(0, 0, 10, 0, 3, 0, 0, 0, 0, 5, 2, 8, 1), 1, 0, 0);     /* 10 - 10 / 3 = 7 < 8 */
    pin(mk(0, 0, 10, 0, 3, 0, 0, 0, 0, 5, 2, 7, 1), 2, 0, 0);     /* 7 < 7 no; 3 - 21 / 10 = 1 < 1 no */
    /* the offsets: the stored halfwords are the box's coordinates moved by the offsets with the sign the mode picks; the same box and points in both modes */
    pin(mk(0, 0, 10, 0, 10, 3, 2, 1, 4, 5, 5, 6, 5), 1, 1, 1);
    pin(mk(FLIP, 0, 10, 0, 10, 3, 2, 1, 4, 5, 5, 6, 5), 1, 1, 1);
    pin(mk(FLIP, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 5, 5), 2, 1, 1);

    /* every box up to 6 wide and tall at two positions (the second one negative) with offsets, in both modes, every P from -1 to 7 around it; each P that
     * passes gets every Q from -1 to 7, the others one Q */
    for (m = 0; m < 2; m++)
        for (a = 0; a < 2; a++)
            for (b = 1; b <= 6; b++)
                for (c = 1; c <= 6; c++)
                    for (e = -1; e <= 7; e++)
                        for (f = -1; f <= 7; f++) {
                            s32 x0 = a ? -3 : 0, y0 = a ? 2 : 0;
                            u16 o = OFFS[(m * 3 + a * 2 + b) % 6];

                            in = mk(m ? FLIP : 0, x0, x0 + b, y0, y0 + c, o, (u16)(o + 1), (u16)(o ^ 0x55), (u16)(o + 0x100), x0 + e, y0 + f, x0, y0);
                            if (asm_model(&in).wrote) {
                                for (g = -1; g <= 7; g++)
                                    for (h = -1; h <= 7; h++) {
                                        in.qx = (s16)(x0 + g);
                                        in.qy = (s16)(y0 + h);
                                        run_case(&in);
                                    }
                            } else {
                                run_case(&in);
                            }
                        }

    /* inverted and degenerate boxes (x1 < x0, y1 < y0, one side of zero extent), every P and Q a few steps around: no pass is possible for the
     * inverted ones, and the zero extent traps in the asm and is not run */
    for (m = 0; m < 2; m++)
        for (a = -3; a <= 3; a++)
            for (b = -3; b <= 3; b++)
                for (e = -4; e <= 4; e += 2)
                    for (f = -4; f <= 4; f += 2) {
                        in = mk(m ? FLIP : 0, 0, a, 0, b, 7, 9, 11, 13, e, f, f, e);
                        run_case(&in);
                    }

    /* the raw halfwords and offsets at their edges: the combination wraps modulo 2^16 and the result is sign-extended; every mode value that is not 0x25
     * takes the first sign choice */
    for (a = 0; a < 6; a++)
        for (b = 0; b < 6; b++)
            for (c = 0; c < 6; c++)
                for (d = 0; d < 6; d++)
                    for (e = 0; e < 3; e++) {
                        static const u16 RAW[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x4000};
                        static const s16 PT[] = {0, -1, 1, 0x7FFF, (s16)0x8000};

                        in.mode = MODES[(a + b + c + d + e) % 6];
                        in.bx0 = RAW[a];
                        in.bx1 = RAW[b];
                        in.by0 = RAW[c];
                        in.by1 = RAW[d];
                        in.sx0 = OFFS[e];
                        in.sx1 = OFFS[(e + 1) % 6];
                        in.sy0 = OFFS[(e + 2) % 6];
                        in.sy1 = OFFS[(e + 3) % 6];
                        for (g = 0; g < 4; g++) {
                            in.px = PT[g];
                            in.qx = PT[(g + 2) % 5];
                            for (h = 0; h < 4; h++) {
                                in.py = PT[(h + g) % 5];
                                in.qy = PT[(h + 1) % 5];
                                run_case(&in);
                            }
                        }
                    }

    /* wide boxes at the extremes of the 16-bit range */
    in = mk(0, -32768, 32767, -3, 3, 0, 0, 0, 0, 100, 1, 0, 0);
    run_case(&in);
    in = mk(0, -32768, 32767, -3, 3, 0, 0, 0, 0, 0, 1, -32768, -2);
    run_case(&in);
    in = mk(FLIP, -3, 3, -32768, 32767, 0, 0, 0, 0, 1, 20000, 2, 32767);
    run_case(&in);
    in = mk(0, -32768, -32767, -32768, -32767, 0, 0, 0, 0, -32768, -32768, 0, 0); /* dx 1, dy 1: no integer point lies strictly inside */
    run_case(&in);
    in = mk(0, -100, 100, 0, 2, 0, 0, 0, 0, 99, 1, 99, 1); /* dy 2, P in the middle row: the right edge -100 + 100 + 4 = 4 raised... lowered to x1 */
    run_case(&in);

    /* random boxes, offsets, modes and points: moderate sizes (every case a hit or a near miss), and wide ones whose products may overflow 32 bits (the
     * asm model is then the only expectation, counted); P near the box, Q around it and out to twice its size either way */
    for (k = 0; k < 40000; k++) {
        s32 x0 = (s32)(rng() % 4001) - 2000, y0 = (s32)(rng() % 4001) - 2000;
        s32 bw = (s32)(rng() % (k % 5 == 0 ? 30000 : 1500)) + 1, bh = (s32)(rng() % (k % 7 == 0 ? 30000 : 900)) + 1;
        s32 px, py, qx, qy;

        if (x0 + bw > 32767)
            bw = 32767 - x0;
        if (y0 + bh > 32767)
            bh = 32767 - y0;
        px = x0 + (s32)(rng() % (u32)(bw + 4)) - 2;
        py = y0 + (s32)(rng() % (u32)(bh + 4)) - 2;
        qx = x0 + (s32)(rng() % (u32)(3 * bw + 4)) - bw - 2;
        qy = y0 + (s32)(rng() % (u32)(3 * bh + 4)) - bh - 2;
        in = mk((k & 1) ? FLIP : (s32)(rng() % 3 == 0 ? 0x25 : 0), x0, x0 + bw, y0, y0 + bh, (u16)rng(), (u16)rng(), (u16)rng(), (u16)rng(), px, py, qx, qy);
        run_case(&in);
    }
    /* every outcome was reached, some random cases overflowed 32 bits (the asm model alone judged them), and a zero extent was seen and skipped */
    FT_CHECK(nret[0] > 100 && nret[1] > 100 && nret[2] > 100);
    FT_CHECK(npass > 1000 && noverflow > 0 && noverflow < ncalls / 10 && ntrap > 0);
}
