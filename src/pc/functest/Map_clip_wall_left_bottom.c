/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived coordinates, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_clip_wall_left_bottom` (src/main/collide_moji_hud.c): the box test of the types 0x50..0x5F (index 5 of the table Map_box_tests of
 * Map_collide_move), the mirror image of Map_clip_wall_right_bottom: a left-leaning slanted wall whose left and bottom edges are trimmed. Stage rung of
 * `build/pc/fncov/default.json`. A leaf: nothing is replaced. The harness (boxtest.h) holds the images and the sweeps; this file holds what is specific to the
 * function, read from Map_clip_wall_left_bottom.s of the matching build's split:
 *
 *   - the second argument is compared with 0x55 and only then. The box is four halfwords at arg0 (x0 x1 y0 y1, each loaded unsigned, each stored back as the low
 *     16 bits and kept sign-extended from 16 bits): for any other value x0 = box[0] - sp[0x126], x1 = box[1] + sp[0x124], y0 = box[2] + sp[0x12A], y1 = box[3] -
 *     sp[0x128] (unsigned halfwords, 32-bit arithmetic); for 0x55 each sign is the opposite;
 *   - dx = x1 - x0, dy = y1 - y0 (32-bit); py the signed halfword at sp 0xC4: xl = x0 + (py - y0) * dx / dy - 4, replaced by x0 when xl < x0 (the product wraps in
 *     32 bits, the division is signed toward zero; a zero dy, or an INT_MIN dividend with -1, traps: not run); px the signed halfword at sp 0xC0: yb = y0 + (px -
 *     x0) * dy / dx + 4, replaced by y1 when y1 < yb (a zero dx traps);
 *   - four strict signed tests, in 32 bits and in this order, any failure returning 0 with nothing else written: xl < px, px < x1, y0 < py, py < yb;
 *   - on a pass the second point Q (signed halfwords sp 0xC8 = qx, 0xCC = qy) is read, both quotients a = (qy - y0) * dx / dy and b = (qx - x0) * dy / dx are computed
 *     (both divisors tested) and the words sp 0xF0 = xl, 0xF4 = y0, 0xF8 = x1, 0xFC = yb are stored (the low 16 bits); the result is 1 when x0 + a < qx or else
 *     qy < y0 + b, and 2 when neither.
 *
 * Two independent expectations: (1) the literal rows `fixtures` (hand-derived coordinates and results, the stored halfwords and the complete expected image:
 * boxtest.h `bt_row`); (2) `model()`, the asm's 32-bit register sequence; and a construction in 64-bit integers (the two edge lines written as such). For every
 * row: literal == model == construction == C on the result and the complete memory image, plus the collateral-store control. Swept and random cases: boxtest.h.
 * Hand mutations of the C that this test fails are listed in the commit that added it. */
#include "boxtest.h"

s32 Map_clip_wall_left_bottom(s16 *box, s32 type);

static s32 call_c(s16 *box, s32 mode) {
    return Map_clip_wall_left_bottom(box, mode);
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
    if (bt_divtrap(v0, a1)) {
        r.trap = 1;
        return r;
    }
    v0 = v0 / a1;
    a3 = t5 + v0 - 4;
    if (a3 < t5)
        a3 = t5;
    a0 = in->px;
    r.fits &= bt_fits32((int64_t)(a0 - t5) * a1);
    v0 = bt_mul(a0 - t5, a1);
    if (bt_divtrap(v0, t0)) {
        r.trap = 1;
        return r;
    }
    v0 = v0 / t0;
    a2 = t3 + v0 + 4;
    if (t1 < a2)
        a2 = t1;
    if (!(a3 < a0) || !(a0 < t4) || !(t3 < t2) || !(t2 < a2))
        return r;
    t2 = in->qy;
    r.fits &= bt_fits32((int64_t)(t2 - t3) * t0) && bt_fits32((int64_t)(in->qx - t5) * a1);
    v0 = bt_mul(t2 - t3, t0);
    if (bt_divtrap(v0, a1)) {
        r.trap = 1;
        return r;
    }
    qa = v0 / a1;
    v0 = bt_mul(in->qx - t5, a1);
    if (bt_divtrap(v0, t0)) {
        r.trap = 1;
        return r;
    }
    qb = v0 / t0;
    r.wrote = 1;
    r.out[0] = (u16)a3;
    r.out[1] = (u16)t3;
    r.out[2] = (u16)t4;
    r.out[3] = (u16)a2;
    if (t5 + qa < in->qx)
        r.ret = 1;
    else
        r.ret = (t2 < t3 + qb) ? 1 : 2;
    return r;
}

static BRes construct(const BIn *in) {
    BRes r;
    int64_t v[4], x0, x1, y0, y1, dx, dy, xl, yb, n1, n2, m1, m2;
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
        r.trap = 1;
        return r;
    }
    /* the wall runs from the box's top-left corner down to its bottom-right one: the left edge is where the wall passes the point's height, 4 further left and
     * no further than x0; the bottom edge where it passes the point's x, 4 further down and no further than y1 */
    n1 = (py - y0) * dx;
    n2 = (px - x0) * dy;
    m1 = (qy - y0) * dx;
    m2 = (qx - x0) * dy;
    r.fits = bt_fits32(n1) && bt_fits32(n2);
    xl = x0 + n1 / dy - 4;
    if (xl < x0)
        xl = x0;
    yb = y0 + n2 / dx + 4;
    if (yb > y1)
        yb = y1;
    if (!(xl < px && px < x1 && y0 < py && py < yb))
        return r;
    r.fits = r.fits && bt_fits32(m1) && bt_fits32(m2);
    r.wrote = 1;
    r.out[0] = (u16)xl;
    r.out[1] = (u16)y0;
    r.out[2] = (u16)x1;
    r.out[3] = (u16)yb;
    r.ret = (x0 + m1 / dy < qx || qy < y0 + m2 / dx) ? 1 : 2;
    return r;
}

static const BTest T = {"Map_clip_wall_left_bottom", call_c, model, construct, {-1, 1, 1, -1}, 0x55, 0x4ECD0u, 1, 0};

/* a literal row: mode, the stored box, the offsets (sp 0x126, 0x124, 0x12A, 0x128), P and Q, the result, the box halfwords after the call, whether the four
 * outputs are written and their values (sp 0xF0, 0xF4, 0xF8, 0xFC) */
#define ROW(mode, bx0, bx1, by0, by1, sx0, sx1, sy0, sy1, px, py, qx, qy, ret, nb0, nb1, nb2, nb3, wrote, f0, f4, f8, fc)                                \
    {{(mode), {(u16)(bx0), (u16)(bx1), (u16)(by0), (u16)(by1)}, {(u16)(sx0), (u16)(sx1), (u16)(sy0), (u16)(sy1)}, (px), (py), (qx), (qy)},               \
     (ret),                                                                                                                                                 \
     {(u16)(nb0), (u16)(nb1), (u16)(nb2), (u16)(nb3)},                                                                                                      \
     (wrote),                                                                                                                                               \
     {(u16)(f0), (u16)(f4), (u16)(f8), (u16)(fc)}}

static const BFix fixtures[] = {
    /* box x 0..10, y 0..10 (dx = dy = 10), no offsets, P (5, 5): xl = 0 + 5 - 4 = 1, yb = 0 + 5 + 4 = 9: the pass trims to 1..10 by 0..9. The quotients of Q are
     * a = qy and b = qx here: the result is 1 when qy < qx or qy < qx again with the roles as in the asm: x0 + a < qx, qy < y0 + b */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 5, 5, 2, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (6, 5): 0 + 5 < 6 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 6, 5, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (4, 5): 5 < 4 no, 5 < 4 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 4, 5, 2, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (4, 6): 6 < 4 no, 6 < 4 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 4, 6, 2, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (3, 1): 1 < 3 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 3, 1, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (9, 0): 0 < 9 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 9, 0, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (0, 0): 0 < 0 no, 0 < 0 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 0, 0, 2, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (-1, -1): -1 < -1 no, -1 < -1 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, -1, -1, 2, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (5, -3): a = -3: -3 < 5 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 5, -3, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* Q (-3, 5): a = 5: 5 < -3 no; b = -3: 5 < -3 no */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 5, -3, 5, 2, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* P (5, 2): xl = 2 - 4 = -2, below x0: lowered to 0 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 2, 5, 5, 2, 0, 10, 0, 10, 1, 0, 0, 10, 9),
    /* P (2, 8): xl = 8 - 4 = 4: 4 < 2 fails */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 2, 8, 5, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (5, 8): xl = 4 (4 < 5), yb = 9 (8 < 9) */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 8, 5, 5, 2, 0, 10, 0, 10, 1, 4, 0, 10, 9),
    /* P (5, 9): yb = 9: 9 < 9 fails */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 9, 5, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (5, 7): xl = 3, yb = 9 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 7, 5, 5, 2, 0, 10, 0, 10, 1, 3, 0, 10, 9),
    /* P (9, 5): xl = 1, yb = 9 + 4 = 13 lowered to y1 = 10 */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 9, 5, 5, 5, 2, 0, 10, 0, 10, 1, 1, 0, 10, 10),
    /* px on x1, on x0, py on y0: not strictly inside */
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 10, 5, 5, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 0, 5, 5, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    ROW(0, 0, 10, 0, 10, 0, 0, 0, 0, 5, 0, 5, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* a wide box x 0..20, y 0..10 (dx 20, dy 10), P (10, 5): xl = 0 + 5 * 20 / 10 - 4 = 6, yb = 0 + 10 * 10 / 20 + 4 = 9. Q (12, 3): a = 3 * 20 / 10 = 6, 6 < 12 */
    ROW(0, 0, 20, 0, 10, 0, 0, 0, 0, 10, 5, 12, 3, 1, 0, 20, 0, 10, 1, 6, 0, 20, 9),
    /* Q (5, 5): a = 10: 10 < 5 no; b = 5 * 10 / 20 = 2: 5 < 2 no */
    ROW(0, 0, 20, 0, 10, 0, 0, 0, 0, 10, 5, 5, 5, 2, 0, 20, 0, 10, 1, 6, 0, 20, 9),
    /* a tall box x 0..5, y 0..10 (dx 5, dy 10), P (2, 5): xl = 5 * 5 / 10 - 4 = 2 - 4 = -2 lowered to 0, yb = 2 * 10 / 5 + 4 = 8. Q (3, 4): a = 4 * 5 / 10 = 2: 2 < 3 */
    ROW(0, 0, 5, 0, 10, 0, 0, 0, 0, 2, 5, 3, 4, 1, 0, 5, 0, 10, 1, 0, 0, 5, 8),
    /* Q (1, 4): a = 2: 2 < 1 no; b = 1 * 10 / 5 = 2: 4 < 2 no */
    ROW(0, 0, 5, 0, 10, 0, 0, 0, 0, 2, 5, 1, 4, 2, 0, 5, 0, 10, 1, 0, 0, 5, 8),
    /* odd extents x 0..7 (dx 7), y 0..5 (dy 5), P (3, 2): xl = 2 * 7 / 5 - 4 = 2 - 4 -> 0 (14 / 5 toward zero), yb = 3 * 5 / 7 + 4 = 2 + 4 = 6 lowered to 5 */
    ROW(0, 0, 7, 0, 5, 0, 0, 0, 0, 3, 2, 0, 0, 2, 0, 7, 0, 5, 1, 0, 0, 7, 5),
    /* Q (7, 5): a = 5 * 7 / 5 = 7: 7 < 7 no; b = 7 * 5 / 7 = 5: 5 < 5 no */
    ROW(0, 0, 7, 0, 5, 0, 0, 0, 0, 3, 2, 7, 5, 2, 0, 7, 0, 5, 1, 0, 0, 7, 5),
    /* Q (7, 4): a = 4 * 7 / 5 = 5 (28 / 5 toward zero): 5 < 7 */
    ROW(0, 0, 7, 0, 5, 0, 0, 0, 0, 3, 2, 7, 4, 1, 0, 7, 0, 5, 1, 0, 0, 7, 5),
    /* Q (6, 5): a = 7: 7 < 6 no; b = 6 * 5 / 7 = 4: 5 < 4 no */
    ROW(0, 0, 7, 0, 5, 0, 0, 0, 0, 3, 2, 6, 5, 2, 0, 7, 0, 5, 1, 0, 0, 7, 5),
    /* the negative quadrant x -10..0, y -10..0, P (-5, -5): xl = -10 + 5 - 4 = -9, yb = -10 + 5 + 4 = -1 */
    ROW(0, -10, 0, -10, 0, 0, 0, 0, 0, -5, -5, -5, -5, 2, -10, 0, -10, 0, 1, -9, -10, 0, -1),
    /* y -5..0 (dy 5), x 0..4 (dx 4), P (2, -3): xl = 0 + 2 * 4 / 5 - 4 = -3 lowered to 0, yb = -5 + 2 * 5 / 4 + 4 = -5 + 2 + 4 = 1 lowered to 0. Q = P: a = 2 * 4 / 5 = 1, 0 + 1 < 2 */
    ROW(0, 0, 4, -5, 0, 0, 0, 0, 0, 2, -3, 2, -3, 1, 0, 4, -5, 0, 1, 0, -5, 4, 0),
    /* the offsets, each different: x0 = raw - 3 (sp 0x126), x1 = raw + 4 (0x124), y0 = raw + 2 (0x12A), y1 = raw - 1 (0x128): the raw box 3, 6, -2, 11 is the box
     * 0..10, 0..10 of the first row, which the function stores back */
    ROW(0, 3, 6, -2, 11, 3, 4, 2, 1, 5, 5, 6, 5, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* any mode but 0x55 takes the same signs */
    ROW(0x54, 3, 6, -2, 11, 3, 4, 2, 1, 5, 5, 6, 5, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* mode 0x55 flips all four signs: the raw box -3, 14, 2, 9 with the same offsets is x0 = -3 + 3 = 0, x1 = 14 - 4 = 10, y0 = 2 - 2 = 0, y1 = 9 + 1 = 10 */
    ROW(0x55, -3, 14, 2, 9, 3, 4, 2, 1, 5, 5, 6, 5, 1, 0, 10, 0, 10, 1, 1, 0, 10, 9),
    /* the offset 0x8000 wraps the stored halfword: 0 - 0x8000 stores 0x8000 (x0 = -32768); x1 = 100, y 0..100: dx 32868, dy 100, P (0, 50): xl = -32768 + 50 * 32868 / 100 - 4 =
     * -32768 + 16434 - 4 = -16338: -16338 < 0; yb = 0 + (0 + 32768) * 100 / 32868 + 4 = 99 + 4 = 103 lowered to 100. Q (0, 0): a = 0, -32768 + 0 < 0 */
    ROW(0, 0, 100, 0, 100, 0x8000, 0, 0, 0, 0, 50, 0, 0, 1, 0x8000, 100, 0, 100, 1, -16338, 0, 100, 100),
};

void functest_Map_clip_wall_left_bottom(void) {
    size_t i;

    bt_rng_state = T.seed;
    bt_ncalls = bt_noverflow = bt_ntrap = bt_npass = 0;
    bt_nret[0] = bt_nret[1] = bt_nret[2] = 0;
    bt_nrows = 0;
    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        bt_row(&T, &fixtures[i]);
    FT_CHECK(bt_nrows == (int)(sizeof(fixtures) / sizeof(fixtures[0])));
    /* the model-only controls: every row through every generic wrong model (return, wrote flag, each output word, each box halfword) must be rejected */
    bt_ncontrols = 0;
    bt_controls(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])));
    FT_CHECK(bt_ncontrols >= 6 * (int)(sizeof(fixtures) / sizeof(fixtures[0])));
    bt_sweeps(&T);
    /* every outcome was reached, some random cases overflowed 32 bits (the model alone judged them), a zero extent was seen and skipped */
    FT_CHECK(bt_nret[0] > 100 && bt_nret[1] > 100 && bt_nret[2] > 100);
    FT_CHECK(bt_npass > 1000 && bt_noverflow > 0 && bt_noverflow < bt_ncalls / 10 && bt_ntrap > 0);
}
