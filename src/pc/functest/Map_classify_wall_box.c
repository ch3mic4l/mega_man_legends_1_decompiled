/* Equivalence test of `Map_classify_wall_box` (MATCHING since m7-lane6gap1) (src/main/game_800485E4.c): the box clip of a collision box against a point, both in
 * scratchpad coordinates. Stage rung of `build/pc/fncov/default.json` (reached through the box-test table D_8008AA24, which no `jal` names).
 * The expectation comes from the original asm, read instruction by instruction (Map_classify_wall_box.s of the matching build's split):
 *
 *   - the box is four halfwords at arg0: [0] and [1] the x range, [2] and [3] the y range, each loaded UNSIGNED; the scratchpad halfwords 0x126,
 *     0x124, 0x12A, 0x128 (unsigned) are subtracted from them in that order (box[0] - sp[0x126], box[1] - sp[0x124], box[2] - sp[0x12A],
 *     box[3] - sp[0x128]) in 32 bits; each result is stored back as a halfword (the low 16 bits), and the register copy is sign-extended from
 *     16 bits (shift left 16, arithmetic shift right 16): x0, x1, y0, y1. The box is rewritten whatever the later tests say;
 *   - the point is the signed halfword at sp 0xC0 (px) and, only after the x tests have passed, the signed halfword at sp 0xC4 (py); each test is a
 *     strict signed compare: x0 < px, px < x1, y0 < py, py < y1; any failure returns 0 and writes nothing else (the scratchpad words 0xF0.. stay);
 *   - otherwise dx = x1 - x0, and two 32-bit products (py - y0) * dx and (y1 - py) * dx are each divided (signed division, divisor dy = y1 - y0,
 *     which the tests make at least 2, so the zero and the -1 traps never fire) toward zero: q0 and q1 (the products are not negative here);
 *   - then the four halfwords are stored: sp 0xF0 = x0, 0xF8 = x1, 0xF4 = y0, 0xFC = y1; the result is 1 + 2 * (px < x0 + q0) + (px < x0 + q1),
 *     the compares signed on the 32-bit sums (no truncation to 16 bits); so the result is 1..4 on a hit; the second argument is not read.
 *
 * Two independent expectations: (1) by construction: the inside test and the two edge positions in 64-bit integer arithmetic with an exact floor
 * division (the left edge's x at the point's height is x0 + (py - y0) * dx / dy, the right one's x0 + (y1 - py) * dx / dy, rounded down), the
 * result 1 + 2 * (point left of the first edge position) + (point left of the second); (2) `asm_model()`, the asm's 32-bit register sequence. Neither
 * calls the C. Synthetic data: the box in `ps1ram`, the scratchpad halfwords in `g_scratch`; every other byte of both areas is a sentinel and must be
 * unchanged (except the box's four halfwords and the four outputs). A case whose product (py - y0) * dx or (y1 - py) * dx reaches 2^31 has no
 * 64-bit "by construction" value equal to the asm's: there only the asm model (32-bit wrap, like the PC build's -fwrapv) is the expectation. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 Map_classify_wall_box(s16 *box, s32 arg1);

#define BOX_OFF 0x000C4100u
#define BOX_AREA (BOX_OFF - 0x20u)
#define BOX_AREA_LEN 0x60u
#define SP_LO 0xA0u /* the scratchpad words used lie in 0xC0..0x12B */
#define SP_LEN 0x90u

#define SP_X0 0x126u
#define SP_X1 0x124u
#define SP_Y0 0x12Au
#define SP_Y1 0x128u
#define SP_PX 0xC0u
#define SP_PY 0xC4u
#define SP_OUT_X0 0xF0u
#define SP_OUT_X1 0xF8u
#define SP_OUT_Y0 0xF4u
#define SP_OUT_Y1 0xFCu

typedef struct {
    u16 bx0, bx1, by0, by1; /* the box as stored */
    u16 sx0, sx1, sy0, sy1; /* the offsets (sp 0x126, 0x124, 0x12A, 0x128) */
    s16 px, py;             /* the point (sp 0xC0, 0xC4) */
} In;

static u32 rng_state = 0x4E304u;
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
    int wrote; /* the four outputs are written */
    u16 out[4]; /* x0, y0, x1, y1 at sp 0xF0, 0xF4, 0xF8, 0xFC */
    int fits;   /* the products stay below 2^31 */
} Res;

/* the asm on 32-bit registers (the two products wrap like the asm's multiply) */
static Res asm_model(const In *in) {
    Res r;
    s32 a3, a2, t2, t1, t3, t0;
    s32 v0, a1, v1, a0;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    a3 = (s32)(u32)(in->bx0 - in->sx0);
    r.box[0] = (u16)a3;
    a3 = (s16)a3;
    a2 = (s32)(u32)(in->bx1 - in->sx1);
    r.box[1] = (u16)a2;
    a2 = (s16)a2;
    t2 = (s32)(u32)(in->by0 - in->sy0);
    r.box[2] = (u16)t2;
    t2 = (s16)t2;
    t1 = (s32)(u32)(in->by1 - in->sy1);
    r.box[3] = (u16)t1;
    t1 = (s16)t1;
    t3 = in->px;
    if (!(a3 < t3) || !(t3 < a2)) {
        r.ret = 0;
        return r;
    }
    t0 = in->py;
    if (!(t2 < t0) || !(t0 < t1)) {
        r.ret = 0;
        return r;
    }
    v0 = t0 - t2;
    a1 = a2 - a3;
    {
        int64_t p0 = (int64_t)v0 * a1, p1 = (int64_t)(t1 - t0) * a1;

        r.fits = p0 >= 0 && p0 < (int64_t)1 << 31 && p1 >= 0 && p1 < (int64_t)1 << 31;
    }
    v1 = (s32)((u32)v0 * (u32)a1);
    v0 = t1 - t2;
    a0 = v1 / v0;
    v1 = (s32)((u32)(t1 - t0) * (u32)a1);
    v0 = v1 / v0;
    r.wrote = 1;
    r.out[0] = (u16)a3;
    r.out[1] = (u16)t2;
    r.out[2] = (u16)a2;
    r.out[3] = (u16)t1;
    a0 = a3 + a0;
    a0 = t3 < a0;
    v0 = a3 + v0;
    v0 = t3 < v0;
    a0 = (u32)a0 << 1;
    if (v0)
        a0 |= 1;
    r.ret = a0 + 1;
    return r;
}

/* by construction, in 64-bit integers: the point inside the box's open rectangle, the edge positions by exact floor division */
static Res by_construction(const In *in) {
    Res r;
    int64_t x0 = sx16((u32)in->bx0 - in->sx0), x1 = sx16((u32)in->bx1 - in->sx1);
    int64_t y0 = sx16((u32)in->by0 - in->sy0), y1 = sx16((u32)in->by1 - in->sy1);
    int64_t px = in->px, py = in->py;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    r.box[0] = (u16)(in->bx0 - in->sx0);
    r.box[1] = (u16)(in->bx1 - in->sx1);
    r.box[2] = (u16)(in->by0 - in->sy0);
    r.box[3] = (u16)(in->by1 - in->sy1);
    if (!(x0 < px && px < x1 && y0 < py && py < y1)) {
        r.ret = 0;
        return r;
    }
    {
        int64_t dx = x1 - x0, dy = y1 - y0;
        int64_t n0 = (py - y0) * dx, n1 = (y1 - py) * dx;
        int64_t xl = x0 + n0 / dy, xr = x0 + n1 / dy; /* the numerators are positive: the division rounds down */

        r.fits = n0 < ((int64_t)1 << 31) && n1 < ((int64_t)1 << 31);
        r.ret = (int)(1 + 2 * (px < xl) + (px < xr));
    }
    r.wrote = 1;
    r.out[0] = (u16)x0;
    r.out[1] = (u16)y0;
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

static int ncalls, noverflow;

static void run_case(const In *in);

/* run_case plus the hand-worked result */
static void pin(In in, int want) {
    FT_CHECK(by_construction(&in).ret == want);
    FT_CHECK(asm_model(&in).ret == want);
    run_case(&in);
}

static void run_case(const In *in) {
    Res w = by_construction(in);
    Res m = asm_model(in);
    u8 want_box[BOX_AREA_LEN], want_sp[SP_LEN];
    s32 got;
    int ok, k;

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
    memcpy(want_box, ps1ram + BOX_AREA, BOX_AREA_LEN);
    memcpy(want_sp, g_scratch + SP_LO, SP_LEN);
    for (k = 0; k < 4; k++)
        put16(want_box, BOX_OFF - BOX_AREA + 2u * (u32)k, w.box[k]);
    if (w.wrote) {
        put16(want_sp, SP_OUT_X0 - SP_LO, w.out[0]);
        put16(want_sp, SP_OUT_Y0 - SP_LO, w.out[1]);
        put16(want_sp, SP_OUT_X1 - SP_LO, w.out[2]);
        put16(want_sp, SP_OUT_Y1 - SP_LO, w.out[3]);
    }

    got = Map_classify_wall_box((s16 *)(ps1ram + BOX_OFF), (s32)rng()); /* the second argument is not read */
    ncalls++;

    ok = got == w.ret && memcmp(ps1ram + BOX_AREA, want_box, BOX_AREA_LEN) == 0 && memcmp(g_scratch + SP_LO, want_sp, SP_LEN) == 0;
    if (!ok)
        fprintf(stderr,
                "Map_classify_wall_box: box %d..%d x %d..%d (raw 0x%X 0x%X 0x%X 0x%X, offsets 0x%X 0x%X 0x%X 0x%X) point (%d, %d): got %d want %d (box/scratch %s)\n",
                (int)sx16((u32)in->bx0 - in->sx0), (int)sx16((u32)in->bx1 - in->sx1), (int)sx16((u32)in->by0 - in->sy0),
                (int)sx16((u32)in->by1 - in->sy1), in->bx0, in->bx1, in->by0, in->by1, in->sx0, in->sx1, in->sy0, in->sy1, in->px, in->py, got,
                w.ret, memcmp(ps1ram + BOX_AREA, want_box, BOX_AREA_LEN) == 0 && memcmp(g_scratch + SP_LO, want_sp, SP_LEN) == 0 ? "same" : "differ");
    FT_CHECK(ok);
}

/* a box x0..x1 by y0..y1 whose stored halfwords already include the offsets (box = want + offset, modulo 2^16) */
static In mk(s32 x0, s32 x1, s32 y0, s32 y1, u16 sx0, u16 sx1, u16 sy0, u16 sy1, s32 px, s32 py) {
    In i;

    i.sx0 = sx0;
    i.sx1 = sx1;
    i.sy0 = sy0;
    i.sy1 = sy1;
    i.bx0 = (u16)(x0 + sx0);
    i.bx1 = (u16)(x1 + sx1);
    i.by0 = (u16)(y0 + sy0);
    i.by1 = (u16)(y1 + sy1);
    i.px = (s16)px;
    i.py = (s16)py;
    return i;
}

void functest_Map_classify_wall_box(void) {
    static const u16 OFFS[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234};
    static const s32 XS[] = {-2, 0, 3};
    int a, b, c, d, e, f, g, h;
    u32 k;
    In in;

    /* hand-derived pins, each against the result worked out by hand and against both models. Box x 0..8, y 0..8 (dx 8, dy 8): at the point's
     * height py the first edge position is x0 + py * 8 / 8 = py and the second 8 - py; the result is 1 + 2 * (px < py) + (px < 8 - py) */
    ncalls = noverflow = 0;
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 4, 4), 1);  /* edges 4 and 4: px 4 is left of neither */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 3, 4), 4);  /* 3 < 4 and 3 < 4 */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 5, 1), 2);  /* edges 1 and 7: 5 < 1 no, 5 < 7 yes */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 0, 4), 0);  /* px on the left edge x0: outside (strict) */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 8, 4), 0);  /* px on the right edge: outside */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 4, 0), 0);  /* py on the top edge */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 4, 8), 0);  /* py on the bottom edge */
    pin(mk(0, 8, 0, 8, 0, 0, 0, 0, 7, 7), 1);  /* edges 7 and 1: 7 < 7 no, 7 < 1 no */
    {
        /* all four results by hand: box x 0..10, y 0..10 (edges py and 10 - py): result 1 + 2 * (px < py) + (px < 10 - py) */
        static const struct {
            s32 px, py, want;
        } P[] = {{4, 5, 4}, {1, 2, 4}, {5, 5, 1}, {6, 5, 1}, {9, 8, 1}, {9, 2, 1}, {8, 2, 1}, {2, 8, 3}, {1, 9, 3}, {6, 9, 3}, {3, 2, 2}, {7, 1, 2}};
        for (k = 0; k < sizeof(P) / sizeof(P[0]); k++)
            pin(mk(0, 10, 0, 10, 0, 0, 0, 0, P[k].px, P[k].py), P[k].want);
    }
    /* uneven: box x 2..9 (dx 7), y 1..4 (dy 3), py 2: positions 2 + 1 * 7 / 3 = 4 and 2 + 2 * 7 / 3 = 6 (both rounded down) */
    pin(mk(2, 9, 1, 4, 0, 0, 0, 0, 3, 2), 4);
    pin(mk(2, 9, 1, 4, 0, 0, 0, 0, 4, 2), 2);  /* 4 < 4 no, 4 < 6 yes */
    pin(mk(2, 9, 1, 4, 0, 0, 0, 0, 5, 2), 2);
    pin(mk(2, 9, 1, 4, 0, 0, 0, 0, 6, 2), 1);
    /* the offsets move the box: stored 7..14 with offsets 5 gives x 2..9 */
    pin(mk(2, 9, 1, 4, 5, 5, 5, 5, 4, 2), 2);

    /* every box up to 6 wide and tall at three positions and a few offsets (wrapping ones included), every point from -1 to 7 around it */
    for (a = 0; a < 3; a++)
        for (b = 0; b < 3; b++)
            for (c = 1; c <= 6; c++)
                for (d = 1; d <= 6; d++)
                    for (e = -1; e <= 7; e++)
                        for (f = -1; f <= 7; f++) {
                            u16 o = OFFS[(a * 3 + b) % 6];

                            in = mk(XS[a], XS[a] + c, XS[b], XS[b] + d, o, (u16)(o + 1), (u16)(o ^ 0x55), (u16)(o + 0x100), XS[a] + e, XS[b] + f);
                            run_case(&in);
                        }

    /* the offsets and raw halfwords at their edges: the subtraction wraps modulo 2^16 and the result is sign-extended (box values above 0x7FFF
     * become negative coordinates) */
    for (a = 0; a < 6; a++)
        for (b = 0; b < 6; b++)
            for (c = 0; c < 6; c++)
                for (d = 0; d < 6; d++)
                    for (e = 0; e < 3; e++) {
                        static const u16 RAW[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x4000};

                        in.bx0 = RAW[a];
                        in.bx1 = RAW[b];
                        in.by0 = RAW[c];
                        in.by1 = RAW[d];
                        in.sx0 = OFFS[e];
                        in.sx1 = OFFS[(e + 1) % 6];
                        in.sy0 = OFFS[(e + 2) % 6];
                        in.sy1 = OFFS[(e + 3) % 6];
                        for (g = 0; g < 4; g++) {
                            static const s16 PT[] = {0, -1, 1, 0x7FFF, (s16)0x8000};
                            in.px = PT[g];
                            for (h = 0; h < 4; h++) {
                                in.py = PT[(h + g) % 5];
                                run_case(&in);
                            }
                        }
                    }

    /* wide boxes at the extremes of the 16-bit range (the products stay below 2^31 when one side is short) */
    in = mk(-32768, 32767, -3, 3, 0, 0, 0, 0, 0, 0);
    run_case(&in);
    in = mk(-32768, 32767, -3, 3, 0, 0, 0, 0, 100, 1);
    run_case(&in);
    in = mk(-32768, 32767, -3, 3, 0, 0, 0, 0, -32767, -1);
    run_case(&in);
    in = mk(-3, 3, -32768, 32767, 0, 0, 0, 0, 1, 20000);
    run_case(&in);
    in = mk(-3, 3, -32768, 32767, 0, 0, 0, 0, -2, -32767);
    run_case(&in);
    in = mk(-32768, 32767, -32768, -32767, 0, 0, 0, 0, 0, -32768 + 1); /* dy 1: no integer py lies strictly between: 0 */
    run_case(&in);
    in = mk(-100, 100, 0, 2, 0, 0, 0, 0, 99, 1); /* dy 2, py in the middle: both edge positions are -100 + 100 = 0, px 99 is left of neither */
    run_case(&in);

    /* random boxes, offsets and points: moderate sizes (every case a hit or a near miss), and wide ones whose product may overflow 32 bits (run_case runs
     * those too, with the asm model as the only expectation, and counts them) */
    for (k = 0; k < 30000; k++) {
        s32 x0 = (s32)(rng() % 4001) - 2000, y0 = (s32)(rng() % 4001) - 2000;
        s32 bw = (s32)(rng() % (k % 5 == 0 ? 30000 : 1500)) + 1, bh = (s32)(rng() % (k % 7 == 0 ? 30000 : 900)) + 1;
        s32 px, py;

        if (x0 + bw > 32767)
            bw = 32767 - x0;
        if (y0 + bh > 32767)
            bh = 32767 - y0;
        px = x0 + (s32)(rng() % (u32)(bw + 4)) - 2;
        py = y0 + (s32)(rng() % (u32)(bh + 4)) - 2;
        in = mk(x0, x0 + bw, y0, y0 + bh, (u16)rng(), (u16)rng(), (u16)rng(), (u16)rng(), px, py);
        run_case(&in);
    }
    FT_CHECK(noverflow > 0 && noverflow < ncalls / 10); /* some random cases overflowed 32 bits and were judged by the asm model alone */
}
