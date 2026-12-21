/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived coordinates, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_clip_wall_right_bottom` (src/main/collide_moji_hud.c): the box test of the types 0x40..0x4F (index 4 of the table Map_box_tests of
 * Map_collide_move), a right-leaning slanted wall whose right and bottom edges are trimmed. Stage rung of `build/pc/fncov/default.json`. A leaf: nothing is replaced.
 * The harness (boxtest.h) holds the images and the sweeps; this file holds what is specific to the function, read from Map_clip_wall_right_bottom.s of the matching build's split:
 *
 *   - the second argument is compared with 0x45 and only then. The box is four halfwords at arg0 (x0 x1 y0 y1, each loaded unsigned, each stored back as the low
 *     16 bits and kept sign-extended from 16 bits): for any other value x0 = box[0] + sp[0x126], x1 = box[1] - sp[0x124], y0 = box[2] + sp[0x12A], y1 = box[3] -
 *     sp[0x128] (unsigned halfwords, 32-bit arithmetic); for 0x45 each sign is the opposite;
 *   - dx = x1 - x0, dy = y1 - y0 (32-bit); py the signed halfword at sp 0xC4: xr = x1 - (py - y0) * dx / dy + 4, replaced by x1 when x1 < xr (the product wraps in
 *     32 bits, the division is signed toward zero; a zero dy traps with break 7: the C's PS1_DIV stops the same way, run by the trap rows and the sweeps); px the signed halfword at sp 0xC0: yb = y1 - (px - x0) *
 *     dy / dx + 4, replaced by y1 when y1 < yb (a zero dx traps);
 *   - four strict signed tests, in 32 bits and in this order, any failure returning 0 with nothing else written: x0 < px, px < xr, y0 < py, py < yb;
 *   - on a pass the second point Q (signed halfwords sp 0xC8 = qx, 0xCC = qy) is read, both quotients a = (qy - y0) * dx / dy and b = (qx - x0) * dy / dx are computed
 *     (both divisors tested) and the words sp 0xF0 = x0, 0xF4 = y0, 0xF8 = xr, 0xFC = yb are stored (the low 16 bits); the result is 1 when qx < x1 - a or else qy < y1 -
 *     b, and 2 when neither.
 *
 * Two independent expectations: (1) the literal rows `fixtures` (hand-derived coordinates and results, the stored halfwords and the complete expected image:
 * boxtest.h `bt_row`); (2) `model()`, the asm's 32-bit register sequence; and a construction in 64-bit integers (the two edge lines written as such). For every
 * row: literal == model == construction == C on the result and the complete memory image, plus the collateral-store control. Swept and random cases: boxtest.h.
 * Hand mutations of the C that this test fails are listed in the commit that added it. */
#include "boxtest.h"

s32 Map_clip_wall_right_bottom(s16 *box, s32 type);

static s32 call_c(s16 *box, s32 mode) {
    return Map_clip_wall_right_bottom(box, mode);
}

static const BTest T;

static BRes model(const BIn *in) {
    BRes r;
    s32 v[4], t5, t4, t3, t1, t0, a1, v0, a3, a2, a0, qa, qb, t2;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    bt_prologue(&T, in, v, r.box);
    t5 = v[0];
    t4 = v[1];
    t3 = v[2];
    t1 = v[3];
    t2 = in->py;
    t0 = t4 - t5;
    a1 = t1 - t3;
    r.fits &= bt_fits32((int64_t)(t2 - t3) * t0);
    v0 = bt_mul(t2 - t3, t0);
    if ((r.trap = bt_divtrap(v0, a1)) != 0) {
        return r;
    }
    v0 = v0 / a1;
    a3 = t4 - v0 + 4;
    if (t4 < a3)
        a3 = t4;
    a0 = in->px;
    r.fits &= bt_fits32((int64_t)(a0 - t5) * a1);
    v0 = bt_mul(a0 - t5, a1);
    if ((r.trap = bt_divtrap(v0, t0)) != 0) {
        return r;
    }
    v0 = v0 / t0;
    a2 = t1 - v0 + 4;
    if (t1 < a2)
        a2 = t1;
    if (!(t5 < a0) || !(a0 < a3) || !(t3 < t2) || !(t2 < a2))
        return r;
    t2 = in->qy;
    r.fits &= bt_fits32((int64_t)(t2 - t3) * t0) && bt_fits32((int64_t)(in->qx - t5) * a1);
    v0 = bt_mul(t2 - t3, t0);
    if ((r.trap = bt_divtrap(v0, a1)) != 0) {
        return r;
    }
    qa = v0 / a1;
    v0 = bt_mul(in->qx - t5, a1);
    if ((r.trap = bt_divtrap(v0, t0)) != 0) {
        return r;
    }
    qb = v0 / t0;
    r.wrote = 1;
    r.out[0] = (u16)t5;
    r.out[1] = (u16)t3;
    r.out[2] = (u16)a3;
    r.out[3] = (u16)a2;
    a3 = t4 - qa;
    a2 = t1 - qb;
    if (in->qx < a3)
        r.ret = 1;
    else
        r.ret = (t2 < a2) ? 1 : 2;
    return r;
}

static BRes construct(const BIn *in) {
    BRes r;
    int64_t v[4], x0, x1, y0, y1, dx, dy, xr, yb, n1, n2, m1, m2;
    int64_t px = in->px, py = in->py, qx = in->qx, qy = in->qy;

    memset(&r, 0, sizeof(r));
    bt_coords(&T, in, v, r.box);
    x0 = v[0];
    x1 = v[1];
    y0 = v[2];
    y1 = v[3];
    dx = x1 - x0;
    dy = y1 - y0;
    if (dx == 0 || dy == 0) {
        r.trap = 7; /* a zero extent: break 7. INT_MIN / -1 (break 6) cannot happen: |(p - y0) * dx| needs 2^31 = 2^a * 2^b with a, b <= 15 */
        return r;
    }
    /* the wall runs from the box's bottom-right corner up to its top-left one: the right edge is where the wall passes the point's height, 4 further right
     * and no further than x1; the bottom edge where it passes the point's x, 4 further down and no further than y1 */
    n1 = (py - y0) * dx;
    n2 = (px - x0) * dy;
    m1 = (qy - y0) * dx;
    m2 = (qx - x0) * dy;
    r.fits = bt_fits32(n1) && bt_fits32(n2);
    xr = x1 - n1 / dy + 4;
    if (xr > x1)
        xr = x1;
    yb = y1 - n2 / dx + 4;
    if (yb > y1)
        yb = y1;
    if (!(x0 < px && px < xr && y0 < py && py < yb))
        return r;
    r.fits = r.fits && bt_fits32(m1) && bt_fits32(m2);
    r.wrote = 1;
    r.out[0] = (u16)x0;
    r.out[1] = (u16)y0;
    r.out[2] = (u16)xr;
    r.out[3] = (u16)yb;
    r.ret = (qx < x1 - m1 / dy || qy < y1 - m2 / dx) ? 1 : 2;
    return r;
}

static const BTest T = {"Map_clip_wall_right_bottom", call_c, model, construct, {1, -1, 1, -1}, 0x45, 0x4EA10u, 1, 1};

/* literal trap rows (the C's divisions are PS1_DIV): mode, the stored box, the offsets, P, the break code, the box halfwords after the call (stored before the
 * first division; nothing else is written) */
#define TROW(mode, bx0, bx1, by0, by1, sx0, sx1, sy0, sy1, px, py, code, nb0, nb1, nb2, nb3)                                                             \
    {{(mode), {(u16)(bx0), (u16)(bx1), (u16)(by0), (u16)(by1)}, {(u16)(sx0), (u16)(sx1), (u16)(sy0), (u16)(sy1)}, (px), (py), 0, 0}, (code),               \
     {(u16)(nb0), (u16)(nb1), (u16)(nb2), (u16)(nb3)}}

static const BTrapFix trap_rows[] = {
    /* x 0 + 1 .. 12 - 2 = 1..10, y 3 + 2 .. 9 - 4 = 5..5: dy 0, the first division (by dy) traps */
    TROW(0x44, 0, 12, 3, 9, 1, 2, 2, 4, 5, 5, 7, 1, 10, 5, 5),
    /* x 3 + 1 .. 5 - 1 = 4..4, y 0 + 2 .. 20 - 2 = 2..18: dx 0, the first division gives 0 / 16, the second (by dx) traps */
    TROW(0x44, 3, 5, 0, 20, 1, 1, 2, 2, 4, 6, 7, 4, 4, 2, 18),
    /* mode 0x45 flips the signs: x 5 - 1 .. 3 + 2 = 4..5, y 7 - 3 .. 1 + 3 = 4..4: dy 0 */
    TROW(0x45, 5, 3, 7, 1, 1, 2, 3, 3, 4, 4, 7, 4, 5, 4, 4),
};

/* a literal row: mode, the stored box, the offsets (sp 0x126, 0x124, 0x12A, 0x128), P and Q, the result, the box halfwords after the call, whether the four
 * outputs are written and their values (sp 0xF0, 0xF4, 0xF8, 0xFC) */
#define ROW(mode, bx0, bx1, by0, by1, sx0, sx1, sy0, sy1, px, py, qx, qy, ret, nb0, nb1, nb2, nb3, wrote, f0, f4, f8, fc)                                \
    {{(mode), {(u16)(bx0), (u16)(bx1), (u16)(by0), (u16)(by1)}, {(u16)(sx0), (u16)(sx1), (u16)(sy0), (u16)(sy1)}, (px), (py), (qx), (qy)},               \
     (ret),                                                                                                                                                 \
     {(u16)(nb0), (u16)(nb1), (u16)(nb2), (u16)(nb3)},                                                                                                      \
     (wrote),                                                                                                                                               \
     {(u16)(f0), (u16)(f4), (u16)(f8), (u16)(fc)}}

static const BFix fixtures[] = {
    /* box x 0..10, y 0..10 (dx = dy = 10), no offsets, P (5, 5): xr = 10 - 5 + 4 = 9, yb = 9: the pass trims to 9. Q (2, 5): 2 < 10 - 5 = 5: 1 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 2, 5, 1, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* Q (5, 5): 5 < 5 no, 5 < 10 - 5 no: 2 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 5, 5, 2, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* Q (4, 5): 4 < 5 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 4, 5, 1, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* Q (6, 5): 6 < 5 no, 5 < 10 - 6 = 4 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 6, 5, 2, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* Q (6, 3): 6 < 10 - 3 = 7 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 6, 3, 1, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* Q (8, 3): 8 < 7 no, 3 < 10 - 8 = 2 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 8, 3, 2, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* Q (9, 9): 9 < 1 no, 9 < 1 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 9, 9, 2, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* P (6, 6): xr = yb = 10 - 6 + 4 = 8; Q (0, 0) is left of the wall */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 6, 6, 0, 0, 1, 0, 10, 0, 10, 1, 0, 0, 8, 8),
    /* P (5, 2): xr = 10 - 2 + 4 = 12 lowered to x1 = 10, yb = 10 - 5 + 4 = 9. Q (9, 0): 9 < 10 - 0 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 2, 9, 0, 1, 0, 10, 0, 10, 1, 0, 0, 10, 9),
    /* Q (10, 0): 10 < 10 no, 0 < 10 - 10 = 0 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 2, 10, 0, 2, 0, 10, 0, 10, 1, 0, 0, 10, 9),
    /* P (8, 5): xr = 9 (8 < 9), yb = 10 - 8 + 4 = 6 (5 < 6); Q (3, 9): 3 < 10 - 9 = 1 no, 9 < 10 - 3 = 7 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 8, 5, 3, 9, 2, 0, 10, 0, 10, 1, 0, 0, 9, 6),
    /* P (9, 5): xr = 9: 9 < 9 fails */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 9, 5, 0, 0, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (5, 7): xr = 10 - 7 + 4 = 7, yb = 9 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 7, 0, 0, 1, 0, 10, 0, 10, 1, 0, 0, 7, 9),
    /* P (5, 8): xr = 6 (5 < 6), yb = 9 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 8, 0, 0, 1, 0, 10, 0, 10, 1, 0, 0, 6, 9),
    /* P (6, 8): xr = 6: 6 < 6 fails */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 6, 8, 0, 0, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* px on x0, py on y0: not strictly inside */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* x 0..10, y 0..5 (dx 10, dy 5), P (5, 2): xr = 10 - 2 * 10 / 5 + 4 = 10, yb = 5 - 5 * 5 / 10 + 4 = 7 lowered to y1 = 5. Q (-1, 5): -1 < 10 - 5 * 10 / 5 = 0 */
    ROW(0, 0, 10, 0, 5, 0, 0, 0, 0, 5, 2, -1, 5, 1, 0, 10, 0, 5, 1, 0, 0, 10, 5),
    /* Q (0, 5): 0 < 0 no, 5 < 5 - 0 no */
    ROW(0, 0, 10, 0, 5, 0, 0, 0, 0, 5, 2, 0, 5, 2, 0, 10, 0, 5, 1, 0, 0, 10, 5),
    /* x 0..5, y 0..10 (dx 5, dy 10), P (2, 5): xr = 5 - 5 * 5 / 10 + 4 = 7 lowered to 5, yb = 10 - 2 * 10 / 5 + 4 = 10. Q (5, -1): 5 < 5 - (-5 / 10 = 0) no; the second
     * line alone: -1 < 10 - 5 * 10 / 5 = 0 */
    ROW(0, 0, 5, 0, 10, 0, 0, 0, 0, 2, 5, 5, -1, 1, 0, 5, 0, 10, 1, 0, 0, 5, 10),
    /* Q (5, 0): 5 < 5 no, 0 < 0 no */
    ROW(0, 0, 5, 0, 10, 0, 0, 0, 0, 2, 5, 5, 0, 2, 0, 5, 0, 10, 1, 0, 0, 5, 10),
    /* the offsets, each different: x0 = raw + 3 (sp 0x126), x1 = raw - 4 (0x124), y0 = raw + 2 (0x12A), y1 = raw - 1 (0x128): the raw box -3, 14, -2, 11 is the box 0..10,
     * 0..10 of the first row, which the function stores back */
    ROW(0, -3, 14, -2, 11, 3, 4, 2, 1, 5, 5, 2, 5, 1, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* any mode but 0x45 takes the same signs */
    ROW(0x44, -3, 14, -2, 11, 3, 4, 2, 1, 5, 5, 2, 5, 1, 0, 10, 0, 10, 1, 0, 0, 9, 9),
    /* mode 0x45 flips all four: the raw box -3, 14, -2, 11 is x -6..18, y -4..12 (dx 24, dy 16). P (5, 5): xr = 18 - 9 * 24 / 16 + 4 = 18 - 13 + 4 = 9, yb = 12 - 11 * 16 / 24 + 4 =
     * 12 - 7 + 4 = 9. Q (2, 5): 2 < 18 - 9 * 24 / 16 = 5 */
    ROW(0x45, -3, 14, -2, 11, 3, 4, 2, 1, 5, 5, 2, 5, 1, -6, 18, -4, 12, 1, -6, -4, 9, 9),
};

void functest_Map_clip_wall_right_bottom(void) {
    size_t i;

    bt_rng_state = T.seed;
    bt_ncalls = bt_noverflow = bt_ntrap = bt_npass = bt_ntraprun = 0;
    bt_nret[0] = bt_nret[1] = bt_nret[2] = 0;
    bt_nrows = 0;
    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        bt_row(&T, &fixtures[i]);
    FT_CHECK(bt_nrows == (int)(sizeof(fixtures) / sizeof(fixtures[0])));
    /* the model-only controls: every row through every generic wrong model (return, wrote flag, each output word, each box halfword) must be rejected */
    bt_ncontrols = 0;
    bt_controls(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])));
    FT_CHECK(bt_ncontrols >= 6 * (int)(sizeof(fixtures) / sizeof(fixtures[0])));
    for (i = 0; i < sizeof(trap_rows) / sizeof(trap_rows[0]); i++)
        bt_trap_row(&T, &trap_rows[i]);
    bt_trap_control(&T, &fixtures[0].in);
    bt_sweeps(&T);
    /* every outcome was reached, some random cases overflowed 32 bits (the model alone judged them), a zero extent was seen and skipped */
    FT_CHECK(bt_nret[0] > 100 && bt_nret[1] > 100 && bt_nret[2] > 100);
    FT_CHECK(bt_npass > 1000 && bt_noverflow > 0 && bt_noverflow < bt_ncalls / 10 && bt_ntrap > 0);
    /* every trapping case (the rows and the sweeps) ran on the C and stopped with its break code */
    FT_CHECK(bt_ntraprun == bt_ntrap + (int)(sizeof(trap_rows) / sizeof(trap_rows[0])));
}
