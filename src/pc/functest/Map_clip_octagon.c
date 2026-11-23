/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived coordinates, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_clip_octagon` (src/main/game_800485E4.c): the box test of the types 0x70..0x7F (index 7 of the table D_8008AA24 of
 * Map_collide_move), a rounded box: the diamond of Map_clip_diamond with its cuts scaled by 0x16A1 / 4096 (sqrt 2) and the result grown by 0x35 / 256 of the extent
 * and clamped to the box. Stage rung of `build/pc/fncov/default.json`. A leaf: nothing is replaced. The harness (boxtest.h) holds the images and the sweeps;
 * this file holds what is specific to the function, read from Map_clip_octagon.s of the matching build's split:
 *
 *   - the box is four halfwords at the argument (x0 x1 y0 y1, each loaded unsigned), all four loaded before the first store; each is stored back (the low 16
 *     bits) as box[i] - sp[0x126], - sp[0x124], - sp[0x12A], - sp[0x128] (unsigned halfwords, 32-bit arithmetic), the register copies sign-extended from 16 bits;
 *   - px the signed halfword at sp 0xC0: x0 < px and px < x1 or else 0; py the signed halfword at sp 0xC4: y0 < py and py < y1 or else 0 (no division before
 *     these tests, so a zero extent never reaches one: the extents are at least 2 on the path that divides);
 *   - dy = y1 - y0, m = y0 + dy / 2, d = |m - py|, cx = ((d * (x1 - x0)) / dy * 0x16A1) >> 12 (arithmetic shift); dx = x1 - x0, m = x0 + dx / 2, d = |m - px|,
 *     cy = ((d * dy) / dx * 0x16A1) >> 12; xl = x0 + cx, xr = x1 - cx, then xl < px < xr or else 0, yt = y0 + cy, yb = y1 - cy, then yt < py < yb or else 0
 *     (the point is read again before each, from the same words);
 *   - ix = ((x1 - x0) * 0x35) >> 8 and iy = ((y1 - y0) * 0x35) >> 8; the four words are stored as halfwords and then, by a comparison of the 16-bit truncated
 *     value with the box, replaced: sp 0xF0 = xl - ix, replaced by x0 when that (as a signed halfword) is below x0; 0xF8 = xr + ix, replaced by x1 when above;
 *     0xF4 = yt - iy, replaced by y0 when y0 is below it (`slt a1, v0` at 0x8004F3FC: y0 < value, the opposite sense of the x clamp, so a low value stays and a
 *     value above y0 becomes y0); 0xFC = yb + iy, replaced by y1 when above; the result is 1.
 *
 * Two independent expectations: (1) the literal rows `fixtures` (hand-derived coordinates and results, the stored halfwords and the complete expected image:
 * boxtest.h `bt_row`); (2) `model()`, the asm's 32-bit register sequence; and a construction in 64-bit integers. For every row: literal == model ==
 * construction == C on the result and the complete memory image, plus the collateral-store control. Swept and random cases: boxtest.h. The model's and the
 * C's clamp compares the wrapped 16-bit value, so a result below -32768 wraps (one literal row covers it). Hand mutations of the C that this test fails are
 * listed in the commit that added it. */
#include "boxtest.h"

s32 Map_clip_octagon(s16 *box);

static s32 call_c(s16 *box, s32 mode) {
    (void)mode;
    return Map_clip_octagon(box);
}

static const BTest T;

static int ylow_reversed; /* only the model-only control sets it: the wrong sense of the y-low replacement, f < y0 */

static BRes model(const BIn *in) {
    BRes r;
    s32 v[4], x0, x1, y0, y1, px, py, dy, dx, m, d, cx, cy, xl, xr, yt, yb, ix, iy, f;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    bt_prologue(&T, in, v, r.box);
    x0 = v[0];
    x1 = v[1];
    y0 = v[2];
    y1 = v[3];
    px = in->px;
    if (!(x0 < px && px < x1))
        return r;
    py = in->py;
    if (!(y0 < py && py < y1))
        return r;
    dy = y1 - y0;
    m = y0 + dy / 2;
    d = m - py;
    if (d < 0)
        d = py - m;
    r.fits &= bt_fits32((int64_t)d * (x1 - x0));
    cx = bt_mul(d, x1 - x0) / dy;
    r.fits &= bt_fits32((int64_t)cx * 0x16A1);
    cx = bt_mul(cx, 0x16A1) >> 12;
    dx = x1 - x0;
    m = x0 + dx / 2;
    d = m - px;
    if (d < 0)
        d = px - m;
    r.fits &= bt_fits32((int64_t)d * (y1 - y0));
    cy = bt_mul(d, y1 - y0) / dx;
    r.fits &= bt_fits32((int64_t)cy * 0x16A1);
    cy = bt_mul(cy, 0x16A1) >> 12;
    xl = x0 + cx;
    xr = x1 - cx;
    if (!(xl < px && px < xr))
        return r;
    yt = y0 + cy;
    yb = y1 - cy;
    if (!(yt < py && py < yb))
        return r;
    ix = bt_mul(x1 - x0, 0x35) >> 8;
    iy = bt_mul(y1 - y0, 0x35) >> 8;
    r.wrote = 1;
    r.ret = 1;
    f = (s16)(xl - ix);
    r.out[0] = f < x0 ? (u16)x0 : (u16)(xl - ix);
    f = (s16)(xr + ix);
    r.out[2] = x1 < f ? (u16)x1 : (u16)(xr + ix);
    f = (s16)(yt - iy);
    r.out[1] = (ylow_reversed ? f < y0 : y0 < f) ? (u16)y0 : (u16)(yt - iy); /* slt v0, y0, f (0x8004F3FC), beqz: replace when y0 < f */
    f = (s16)(yb + iy);
    r.out[3] = y1 < f ? (u16)y1 : (u16)(yb + iy);
    return r;
}

static BRes model_ylow_reversed(const BIn *in) {
    BRes r;

    ylow_reversed = 1;
    r = model(in);
    ylow_reversed = 0;
    return r;
}

static BRes construct(const BIn *in) {
    BRes r;
    int64_t v[4], x0, x1, y0, y1, dx, dy, my, mx, dpy, dpx, qx, qy, cx, cy, ix, iy, lo;
    int64_t px = in->px, py = in->py;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    bt_coords(&T, in, v, r.box);
    x0 = v[0];
    x1 = v[1];
    y0 = v[2];
    y1 = v[3];
    if (!(x0 < px && px < x1 && y0 < py && py < y1))
        return r;
    dx = x1 - x0;
    dy = y1 - y0;
    my = y0 + dy / 2;
    mx = x0 + dx / 2;
    dpy = my > py ? my - py : py - my;
    dpx = mx > px ? mx - px : px - mx;
    qx = dpy * dx / dy; /* how far from the middle row the point is, in units of the width */
    qy = dpx * dy / dx;
    r.fits = bt_fits32(dpy * dx) && bt_fits32(dpx * dy) && bt_fits32(qx * 0x16A1) && bt_fits32(qy * 0x16A1);
    cx = qx * 0x16A1 / 4096; /* the quotients are not negative: the shift is a division */
    cy = qy * 0x16A1 / 4096;
    if (!(x0 + cx < px && px < x1 - cx && y0 + cy < py && py < y1 - cy))
        return r;
    ix = dx * 0x35 / 256;
    iy = dy * 0x35 / 256;
    r.wrote = 1;
    r.ret = 1;
    lo = x0 + cx - ix;
    r.out[0] = bt_sx16((u32)(lo & 0xFFFF)) < x0 ? (u16)x0 : (u16)(lo & 0xFFFF);
    lo = x1 - cx + ix;
    r.out[2] = bt_sx16((u32)(lo & 0xFFFF)) > x1 ? (u16)x1 : (u16)(lo & 0xFFFF);
    lo = y0 + cy - iy;
    r.out[1] = y0 < bt_sx16((u32)(lo & 0xFFFF)) ? (u16)y0 : (u16)(lo & 0xFFFF);
    lo = y1 - cy + iy;
    r.out[3] = bt_sx16((u32)(lo & 0xFFFF)) > y1 ? (u16)y1 : (u16)(lo & 0xFFFF);
    return r;
}

static const BTest T = {"Map_clip_octagon", call_c, model, construct, {-1, -1, -1, -1}, BT_NOFLIP, 0x4F150u, 0, 0};

/* a literal row: the stored box, the offsets (sp 0x126, 0x124, 0x12A, 0x128), P, the result, the box halfwords after the call, whether the four outputs are
 * written and their values (sp 0xF0, 0xF4, 0xF8, 0xFC) */
#define ROW(bx0, bx1, by0, by1, sx0, sx1, sy0, sy1, px, py, ret, nb0, nb1, nb2, nb3, wrote, f0, f4, f8, fc)                                              \
    {{0, {(u16)(bx0), (u16)(bx1), (u16)(by0), (u16)(by1)}, {(u16)(sx0), (u16)(sx1), (u16)(sy0), (u16)(sy1)}, (px), (py), 0, 0},                          \
     (ret),                                                                                                                                                 \
     {(u16)(nb0), (u16)(nb1), (u16)(nb2), (u16)(nb3)},                                                                                                      \
     (wrote),                                                                                                                                               \
     {(u16)(f0), (u16)(f4), (u16)(f8), (u16)(fc)}}

static const BFix fixtures[] = {
    /* box x 0..10, y 0..10 (dx = dy = 10: ix = iy = 10 * 53 >> 8 = 2), no offsets. P (5, 5): both cuts 0; x is clamped to the box on both sides, y high likewise, but
     * y low is 0 - 2 = -2 and the asm replaces it only when y0 < -2 (0 < -2 is false): -2 stays */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 1, 0, 10, 0, 10, 1, 0, -2, 10, 10),
    /* P (5, 2): d = 3, q = 3, cx = 3 * 5793 >> 12 = 4; cy = 0: xl = 4, xr = 6, the outputs 4 - 2 = 2 and 6 + 2 = 8 stay, y high clamped, y low 0 - 2 = -2 stays */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 2, 1, 0, 10, 0, 10, 1, 2, -2, 8, 10),
    /* P (5, 1): d = 4, cx = 4 * 5793 >> 12 = 5: xl = 5 is not below px = 5 */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 1, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (3, 5): cx = 0, cy = 2 * 5793 >> 12 = 2: yt = 2, yb = 8, the outputs 2 - 2 = 0 and 8 + 2 = 10 */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 3, 5, 1, 0, 10, 0, 10, 1, 0, 0, 10, 10),
    /* P (3, 2): cx = 4: xl = 4 is not below px = 3 */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 3, 2, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (4, 4): cx = cy = 1 (5793 >> 12): the outputs 1 - 2 = -1 (x: below x0, clamped to 0; y: not above y0 = 0, stays -1) and 9 + 2 = 11 (clamped to 10) */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 4, 4, 1, 0, 10, 0, 10, 1, 0, -1, 10, 10),
    /* P on the box's edges: not strictly inside */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 0, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 10, 5, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 0, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 10, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* box 0..100 square (ix = iy = 100 * 53 >> 8 = 20). P (50, 35): d = 15, cx = 15 * 5793 >> 12 = 21, cy = 0: xl = 21, xr = 79: outputs 21 - 20 = 1 and 79 + 20 = 99; y: yt - iy = 0 - 20 = -20 stays (0 < -20 is false), yb + iy = 120 clamps to 100 */
    ROW(0, 100, 0, 100, 0, 0, 0, 0, 50, 35, 1, 0, 100, 0, 100, 1, 1, -20, 99, 100),
    /* P (35, 50): the same in y: cy = 21, yt = 21, yb = 79: yt - iy = 1 is above y0 = 0 and is replaced by it (0 < 1): 0; yb + iy = 99 stays; x: xl - ix = -20 clamps to 0, xr + ix = 120 to 100 */
    ROW(0, 100, 0, 100, 0, 0, 0, 0, 35, 50, 1, 0, 100, 0, 100, 1, 0, 0, 100, 99),
    /* P (35, 35): both cuts 21 (d = 15, q = 15, 15 * 5793 >> 12 = 21): x outputs 1 and 99; y low 1 is replaced by 0 (0 < 1), y high 99 stays */
    ROW(0, 100, 0, 100, 0, 0, 0, 0, 35, 35, 1, 0, 100, 0, 100, 1, 1, 0, 99, 99),
    /* P (29, 35): cy = 21 * 5793 >> 12 = 29: yt = 29, yb = 71: outputs 29 - 20 = 9 and 71 + 20 = 91; y low 9 is above y0 = 0 and is replaced by it (0 < 9): 0; x: cx = 21, outputs 1 and 99 */
    ROW(0, 100, 0, 100, 0, 0, 0, 0, 29, 35, 1, 0, 100, 0, 100, 1, 1, 0, 99, 91),
    /* P (21, 35): d = 29, cy = 29 * 5793 >> 12 = 41; xl = 21 is not below px = 21 */
    ROW(0, 100, 0, 100, 0, 0, 0, 0, 21, 35, 0, 0, 100, 0, 100, 0, 0, 0, 0, 0),
    /* P (22, 35): cy = 28 * 5793 >> 12 = 39: yt = 39 is not below py = 35 */
    ROW(0, 100, 0, 100, 0, 0, 0, 0, 22, 35, 0, 0, 100, 0, 100, 0, 0, 0, 0, 0),
    /* a wide box 0..20 by 0..10 (ix = 20 * 53 >> 8 = 4, iy = 2), P (8, 3): cx: d = 2, q = 2 * 20 / 10 = 4, 4 * 5793 >> 12 = 5; cy: d = 2, q = 2 * 10 / 20 = 1,
     * cy = 1: xl = 5, xr = 15, yt = 1, yb = 9: outputs 5 - 4 = 1 and 15 + 4 = 19; y low 1 - 2 = -1 stays (0 < -1 is false), y high 9 + 2 = 11 -> 10 */
    ROW(0, 20, 0, 10, 0, 0, 0, 0, 8, 3, 1, 0, 20, 0, 10, 1, 1, -1, 19, 10),
    /* odd extents x 0..7 (dx 7, ix = 7 * 53 >> 8 = 1), y 0..5 (dy 5, iy = 1), P (5, 3): cx: d = |2 - 3| = 1, q = 7 / 5 = 1, cx = 1; cy: d = |3 - 5| = 2,
     * q = 2 * 5 / 7 = 1, cy = 1: xl = 1, xr = 6, yt = 1, yb = 4: outputs 1 - 1 = 0, 6 + 1 = 7, 0, 5 */
    ROW(0, 7, 0, 5, 0, 0, 0, 0, 5, 3, 1, 0, 7, 0, 5, 1, 0, 0, 7, 5),
    /* the negative quadrant x -100..0, y -100..0, P (-50, -65): m = -100 + 50 = -50, d = |-50 + 65| = 15, cx = 21 (cy = 0): xl = -79, xr = -21: outputs -79 - 20 = -99 (above x0), -21 + 20 = -1;
     * y: cy = 0, yt = -100, iy = 20: -100 - 20 = -120 stays (-100 < -120 is false), yb 0 + 20 clamps to 0 */
    ROW(-100, 0, -100, 0, 0, 0, 0, 0, -50, -65, 1, -100, 0, -100, 0, 1, -99, -120, -1, 0),
    /* y -5..0 (dy 5, iy = 1), x 0..4 (dx 4, ix = 4 * 53 >> 8 = 0), P (2, -1): m = -5 + 2 = -3, d = 2, q = 2 * 4 / 5 = 1, cx = 1; cy = 0: xl = 1, xr = 3: outputs 1,
     * 3; yt = -5 - 1 = -6 stays (-5 < -6 is false), yb = 0 + 1 clamps to 0 */
    ROW(0, 4, -5, 0, 0, 0, 0, 0, 2, -1, 1, 0, 4, -5, 0, 1, 1, -6, 3, 0),
    /* the offsets, each different: the stored box 3, 14, 2, 11 minus 3 (sp 0x126), 4 (0x124), 2 (0x12A), 1 (0x128) is the box 0..10, 0..10 of the second row, which
     * the function stores back (its outputs 2, -2, 8, 10 included) */
    ROW(3, 14, 2, 11, 3, 4, 2, 1, 5, 2, 1, 0, 10, 0, 10, 1, 2, -2, 8, 10),
    /* the offset 0x8000 wraps the stored halfword: 0 - 0x8000 stores 0x8000 (x0 = -32768); x1 = 100, y 0..100: dx 32868, dy 100, ix = 32868 * 53 >> 8 = 6804, iy = 20. P (-20000, 50):
     * cx = 0 (the row 50 is the middle), cy: m = -32768 + 16434 = -16334, d = 3666, q = 3666 * 100 / 32868 = 11, cy = 11 * 5793 >> 12 = 15: xl = -32768, xr = 100, yt = 15, yb = 85.
     * xl - ix = -39572 wraps to 25964 as a halfword, which is not below x0: stored as is; 100 + 6804 clamps to 100; y low 15 - 20 = -5 stays (0 < -5 is false); 85 + 20 clamps to 100 */
    ROW(0, 100, 0, 100, 0x8000, 0, 0, 0, -20000, 50, 1, 0x8000, 100, 0, 100, 1, 25964, -5, 100, 100),
};

void functest_Map_clip_octagon(void) {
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
    /* and the model with the wrong y-low comparison (replace when f < y0, the production C's former mistake) must be rejected on the two rows that tell the senses apart */
    bt_control_model(&T, model_ylow_reversed, &fixtures[0]);
    bt_control_model(&T, model_ylow_reversed, &fixtures[11]);
    bt_sweeps(&T);
    /* both outcomes were reached; no division trap is possible on this function's path */
    FT_CHECK(bt_nret[0] > 100 && bt_nret[1] > 100);
    FT_CHECK(bt_npass > 500 && bt_ntrap == 0);
}
