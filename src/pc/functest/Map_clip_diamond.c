/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived coordinates, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_clip_diamond` (src/main/game_800485E4.c): the box test of the types 0x60..0x6F (index 6 of the table D_8008AA24 of
 * Map_collide_move), a diamond. Stage rung of `build/pc/fncov/default.json` (the box tests of Map_part_collide's callers). A leaf: nothing is replaced. The harness
 * (boxtest.h) holds the images and the sweeps; this file holds what is specific to the function, read from Map_clip_diamond.s of the matching build's split:
 *
 *   - the box is four halfwords at the argument (x0 x1 y0 y1, each loaded unsigned), all four loaded before the first store; each is stored back (the low 16
 *     bits) as box[i] - sp[0x126], - sp[0x124], - sp[0x12A], - sp[0x128] (unsigned halfwords, 32-bit arithmetic), the register copies sign-extended from 16 bits;
 *   - dy = y1 - y0 (32-bit); py the signed halfword at sp 0xC4; the middle my = y0 + dy / 2 (dy / 2 toward zero: the `srl 31`, add, `sra 1` sequence); d =
 *     |my - py|; cx = (d * (x1 - x0)) / dy (the product wraps in 32 bits, the division signed toward zero; a zero dy or an INT_MIN dividend with -1 traps: not
 *     run). dx = x1 - x0; px the signed halfword at sp 0xC0; mx = x0 + dx / 2; d = |mx - px|; cy = (d * (y1 - y0)) / dx (zero dx traps);
 *   - the point is read again (sp 0xC0, then 0xC4) for the four strict signed tests, in 32 bits and in this order, any failure returning 0 with nothing else written:
 *     x0 + cx < px, px < x1 - cx, y0 + cy < py, py < y1 - cy;
 *   - on a pass the words sp 0xF0 = x0 + cx, 0xF4 = y0 + cy, 0xF8 = x1 - cx, 0xFC = y1 - cy are stored (the low 16 bits) and the result is 1.
 *
 * Two independent expectations: (1) the literal rows `fixtures` (hand-derived coordinates and results, the stored halfwords and the complete expected image:
 * boxtest.h `bt_row`); (2) `model()`, the asm's 32-bit register sequence; and a construction in 64-bit integers (the four cut lines written as such). For every
 * row: literal == model == construction == C on the result and the complete memory image, plus the collateral-store control. Swept and random cases: boxtest.h.
 * Hand mutations of the C that this test fails are listed in the commit that added it. */
#include "boxtest.h"

s32 Map_clip_diamond(s16 *box);

static s32 call_c(s16 *box, s32 mode) {
    (void)mode;
    return Map_clip_diamond(box);
}

static const BTest T;

static BRes model(const BIn *in) {
    BRes r;
    s32 v[4], x0, x1, y0, y1, dy, dx, t0, v0, cx, cy, a3, a2, a1, v1;

    memset(&r, 0, sizeof(r));
    r.fits = 1;
    bt_prologue(&T, in, v, r.box);
    x0 = v[0];
    x1 = v[1];
    y0 = v[2];
    y1 = v[3];
    dy = y1 - y0;
    t0 = y0 + ((s32)((u32)dy + ((u32)dy >> 31)) >> 1);
    v0 = t0 - in->py;
    if (v0 < 0)
        v0 = in->py - t0;
    r.fits &= bt_fits32((int64_t)v0 * (x1 - x0));
    v0 = bt_mul(v0, x1 - x0);
    if (bt_divtrap(v0, dy)) {
        r.trap = 1;
        return r;
    }
    cx = v0 / dy;
    dx = x1 - x0;
    t0 = x0 + ((s32)((u32)dx + ((u32)dx >> 31)) >> 1);
    v0 = t0 - in->px;
    if (v0 < 0)
        v0 = in->px - t0;
    r.fits &= bt_fits32((int64_t)v0 * (y1 - y0));
    v0 = bt_mul(v0, y1 - y0);
    if (bt_divtrap(v0, dx)) {
        r.trap = 1;
        return r;
    }
    cy = v0 / dx;
    a3 = (s32)((u32)x0 + (u32)cx);
    if (!(a3 < in->px))
        return r;
    a2 = (s32)((u32)x1 - (u32)cx);
    a1 = (s32)((u32)y0 + (u32)cy);
    if (!(in->px < a2))
        return r;
    v1 = (s32)((u32)y1 - (u32)cy);
    if (!(a1 < in->py) || !(in->py < v1))
        return r;
    r.wrote = 1;
    r.out[0] = (u16)a3;
    r.out[1] = (u16)a1;
    r.out[2] = (u16)a2;
    r.out[3] = (u16)v1;
    r.ret = 1;
    return r;
}

static BRes construct(const BIn *in) {
    BRes r;
    int64_t v[4], x0, x1, y0, y1, dx, dy, my, mx, dpy, dpx, n1, n2, cx, cy;
    int64_t px = in->px, py = in->py;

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
    my = y0 + dy / 2;
    mx = x0 + dx / 2;
    dpy = my > py ? my - py : py - my;
    dpx = mx > px ? mx - px : px - mx;
    n1 = dpy * dx; /* the distance in y of the point from the middle of the side, scaled to the width: the diamond's slope */
    n2 = dpx * dy;
    r.fits = bt_fits32(n1) && bt_fits32(n2);
    cx = n1 / dy;
    cy = n2 / dx;
    if (!(x0 + cx < px && px < x1 - cx && y0 + cy < py && py < y1 - cy))
        return r;
    r.ret = 1;
    r.wrote = 1;
    r.out[0] = (u16)(x0 + cx);
    r.out[1] = (u16)(y0 + cy);
    r.out[2] = (u16)(x1 - cx);
    r.out[3] = (u16)(y1 - cy);
    return r;
}

static const BTest T = {"Map_clip_diamond", call_c, model, construct, {-1, -1, -1, -1}, BT_NOFLIP, 0x4EF90u, 0, 0};

/* a literal row: mode, the stored box, the offsets (sp 0x126, 0x124, 0x12A, 0x128), P and Q, the result, the box halfwords after the call, whether the four
 * outputs are written and their values (sp 0xF0, 0xF4, 0xF8, 0xFC) */
#define ROW(bx0, bx1, by0, by1, sx0, sx1, sy0, sy1, px, py, ret, nb0, nb1, nb2, nb3, wrote, f0, f4, f8, fc)                                              \
    {{0, {(u16)(bx0), (u16)(bx1), (u16)(by0), (u16)(by1)}, {(u16)(sx0), (u16)(sx1), (u16)(sy0), (u16)(sy1)}, (px), (py), 0, 0},                          \
     (ret),                                                                                                                                                 \
     {(u16)(nb0), (u16)(nb1), (u16)(nb2), (u16)(nb3)},                                                                                                      \
     (wrote),                                                                                                                                               \
     {(u16)(f0), (u16)(f4), (u16)(f8), (u16)(fc)}}

static const BFix fixtures[] = {
    /* box x 0..10, y 0..10 (dx = dy = 10), no offsets. P in the middle: both cuts 0 */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 5, 1, 0, 10, 0, 10, 1, 0, 0, 10, 10),
    /* P (5, 1): 4 from the middle row: cx = 4 * 10 / 10 = 4: x range 4..6 holds 5 */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 1, 1, 0, 10, 0, 10, 1, 4, 0, 6, 10),
    /* P (5, 0): cx = 5, the x range is empty: 5 < 5 fails */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 5, 0, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (2, 2): cx = 3, left edge 3: 3 < 2 fails */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 2, 2, 0, 0, 10, 0, 10, 0, 0, 0, 0, 0),
    /* P (4, 4): cx = cy = 1: the box 1..9 by 1..9 holds it */
    ROW(0, 10, 0, 10, 0, 0, 0, 0, 4, 4, 1, 0, 10, 0, 10, 1, 1, 1, 9, 9),
    /* a wide box x 0..20, y 0..10 (dx 20, dy 10): P (10, 2): cx = 3 * 20 / 10 = 6, cy = 0 */
    ROW(0, 20, 0, 10, 0, 0, 0, 0, 10, 2, 1, 0, 20, 0, 10, 1, 6, 0, 14, 10),
    /* P (7, 4): cx = 1 * 20 / 10 = 2, cy = 3 * 10 / 20 = 1 (30 / 20 toward zero) */
    ROW(0, 20, 0, 10, 0, 0, 0, 0, 7, 4, 1, 0, 20, 0, 10, 1, 2, 1, 18, 9),
    /* P (7, 2): cx = 6, cy = 1: 6 < 7 < 14 and 1 < 2 < 9 */
    ROW(0, 20, 0, 10, 0, 0, 0, 0, 7, 2, 1, 0, 20, 0, 10, 1, 6, 1, 14, 9),
    /* P (7, 1): cx = 4 * 20 / 10 = 8: 8 < 7 fails */
    ROW(0, 20, 0, 10, 0, 0, 0, 0, 7, 1, 0, 0, 20, 0, 10, 0, 0, 0, 0, 0),
    /* odd extents x 0..7 (dx 7), y 0..5 (dy 5): the middles are 3 and 2 (7 / 2 and 5 / 2 toward zero). P (3, 2) is the middle: no cut */
    ROW(0, 7, 0, 5, 0, 0, 0, 0, 3, 2, 1, 0, 7, 0, 5, 1, 0, 0, 7, 5),
    /* P (3, 1): d = 1, cx = 1 * 7 / 5 = 1 (7 / 5 toward zero) */
    ROW(0, 7, 0, 5, 0, 0, 0, 0, 3, 1, 1, 0, 7, 0, 5, 1, 1, 0, 6, 5),
    /* P (1, 1): cx = 1: the left edge 1 is not below px = 1 */
    ROW(0, 7, 0, 5, 0, 0, 0, 0, 1, 1, 0, 0, 7, 0, 5, 0, 0, 0, 0, 0),
    /* P (5, 3): d_y = |2 - 3| = 1, cx = 1; d_x = |3 - 5| = 2, cy = 2 * 5 / 7 = 1 (10 / 7 toward zero): 1 < 5 < 6 and 1 < 3 < 4 */
    ROW(0, 7, 0, 5, 0, 0, 0, 0, 5, 3, 1, 0, 7, 0, 5, 1, 1, 1, 6, 4),
    /* the negative quadrant x -10..0, y -10..0: P (-5, -5) is the middle */
    ROW(-10, 0, -10, 0, 0, 0, 0, 0, -5, -5, 1, -10, 0, -10, 0, 1, -10, -10, 0, 0),
    /* y -5..0 (dy 5): the middle is -5 + 5 / 2 = -3 (5 / 2 = 2 toward zero), x 0..4. P (2, -3) is the middle */
    ROW(0, 4, -5, 0, 0, 0, 0, 0, 2, -3, 1, 0, 4, -5, 0, 1, 0, -5, 4, 0),
    /* P (2, -1): d = |-3 + 1| = 2, cx = 2 * 4 / 5 = 1 */
    ROW(0, 4, -5, 0, 0, 0, 0, 0, 2, -1, 1, 0, 4, -5, 0, 1, 1, -5, 3, 0),
    /* x -5..0 (dx 5): the middle is -3; P (-3, 2) in y 0..4 (middle 2): no cut */
    ROW(-5, 0, 0, 4, 0, 0, 0, 0, -3, 2, 1, -5, 0, 0, 4, 1, -5, 0, 0, 4),
    /* an inverted box (x0 = 10, x1 = 0): the left edge is not below px */
    ROW(10, 0, 0, 10, 0, 0, 0, 0, 5, 5, 0, 10, 0, 0, 10, 0, 0, 0, 0, 0),
    /* the offsets, each different: stored box 3, 14, 2, 11 minus 3 (sp 0x126), 4 (0x124), 2 (0x12A), 1 (0x128) is the box 0..10, 0..10 of the second row: the stored
     * halfwords become 0, 10, 0, 10 and P (5, 1) gives the same cut */
    ROW(3, 14, 2, 11, 3, 4, 2, 1, 5, 1, 1, 0, 10, 0, 10, 1, 4, 0, 6, 10),
    /* the offset 0x8000 wraps the stored halfword: 0 - 0x8000 stores 0x8000 (x0 = -32768); x1 = 100 - 0 and y 0..100: dx 32868, dy 100, P (0, 50): cx = 0, the middle
     * x is -32768 + 16434 = -16334, cy = 16334 * 100 / 32868 = 49: the cut box -32768..100 by 49..51 */
    ROW(0, 100, 0, 100, 0x8000, 0, 0, 0, 0, 50, 1, 0x8000, 100, 0, 100, 1, 0x8000, 49, 100, 51),
};

/* At py 0/1/2 the thin box's first low-word quotient passes immediately below,
 * through and above an overflowing edge sum; also reverse and transpose the box.
 * All twelve literal cases reject the point and leave the complete image alone. */
static void wrapped_edges(void) {
    int reverse, transpose, py;
    for (reverse = 0; reverse < 2; reverse++) {
        for (transpose = 0; transpose < 2; transpose++) {
            for (py = 0; py <= 2; py++) {
                s32 lo = reverse ? 32767 : -32768;
                s32 hi = reverse ? -32768 : 32767;
                BIn in = transpose ? bt_mk(&T, 0, -32768, -32767, lo, hi, 0, 0, 0, 0, py, 0, 0, 0)
                                   : bt_mk(&T, 0, lo, hi, -32768, -32767, 0, 0, 0, 0, 0, py, 0, 0);
                BRes m = model(&in);
                u8 snap[BT_IMG_LEN], got[BT_IMG_LEN];
                s32 ret;
                FT_CHECK(!m.trap && m.ret == 0 && !m.wrote);
                bt_snapshot(snap, &in);
                bt_load(snap);
                ret = call_c((s16 *)(ps1ram + BT_BOX_OFF), 0);
                bt_read(got);
                FT_CHECK(ret == 0 && memcmp(snap, got, BT_IMG_LEN) == 0);
            }
        }
    }
}

void functest_Map_clip_diamond(void) {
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
    wrapped_edges();
    bt_sweeps(&T);
    /* both outcomes were reached, some random cases overflowed 32 bits (the model alone judged them), a zero extent was seen and skipped */
    FT_CHECK(bt_nret[0] > 100 && bt_nret[1] > 100);
    FT_CHECK(bt_npass > 500 && bt_noverflow > 0 && bt_noverflow < bt_ncalls / 10 && bt_ntrap > 0);
}
