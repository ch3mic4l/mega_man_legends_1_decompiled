/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_wall_resolve_xy (src/main/collide_moji_hud.c; FUNCTIONAL until m7-lane6big16, MATCHING since; asm src: asm/us/main/nonmatchings/collide_moji_hud/Map_wall_resolve_xy.s): the x-axis twin of
 * Map_wall_resolve_yz: moves the position arg0 (and, when no wall is touched, arg1) along x or y against the contact edges of the scratchpad. The harness is wmtest.h (literal
 * images, the model, the collateral-store control, sweeps, the model-only control); the callees run for real (Map_wall_probe_side_x, Map_wall_probe_side_y, Map_record_move_x/BF4 are C): the
 * function does not reach the asm functions Map_edge_move or Map_edge_move_nearer, so no path is uncovered for that reason. Paths the random cases must reach (model path id):
 * 0 x wall without the y probe, 1 x wall with the y probe set but |e1| >= |e0|, 2 y wall, 3 no wall, y move, 4 no wall, x move. arg0 and arg1 are never the same record.
 * Hand mutations of the C this test fails are listed in the commit. */
#include "wmtest.h"

s32 Map_wall_resolve_xy(s16 *pos, s16 *dst, s32 edge_sel);

/* the asm, read register by register: e[0] (the edge S+0xF0 for arg2 != 0, else S+0xF8, minus S+0xC0), e[1], the probes, the wall move, else the nearer-edge picks */
static s32 pick(const u8 *img, u32 lo, u32 hi, u32 c) {
    s32 d1 = (s32)wm_rs16(img, lo) - wm_rs16(img, c);
    s32 d2 = (s32)wm_rs16(img, hi) - wm_rs16(img, c);
    s32 first;
    u16 v;

    if (d1 < 0)
        d1 = (s32)wm_rs16(img, c) - wm_rs16(img, lo);
    first = d2 < 0 ? d1 < (s32)wm_rs16(img, c) - wm_rs16(img, hi) : d1 < d2;
    v = first ? wm_r16(img, lo) : wm_r16(img, hi);
    return (s16)(v - wm_r16(img, c));
}

static s32 model(u8 *img, s32 mode, int *trap, int *path) {
    s16 e[3] = {0, 0, 0x1234};
    s32 a, b, ay;
    u16 v;

    (void)trap;
    v = mode != 0 ? wm_r16(img, 0xF0) : wm_r16(img, 0xF8);
    e[0] = (s16)(v - wm_r16(img, 0xC0));
    v = wm_rs16(img, 0xD2) < 0 ? wm_r16(img, 0xFA) : wm_r16(img, 0xF2);
    e[1] = (s16)(v - wm_r16(img, 0xC2));
    a = wm_a24(img, e);
    b = wm_afc(img, e);
    if (a || b) {
        ay = wm_abs(e[1]);
        if (b && (e[0] >= 0 ? ay < e[0] : ay < -e[0])) {
            wm_add16(img, WM_A0 + 2, e[1]);
            wm_w16(img, 0x102, (u16)-(u16)e[1]);
            *path = 2;
            return wm_bf4(img, e);
        }
        wm_add16(img, WM_A0, e[0]);
        wm_w16(img, 0x100, (u16)-(u16)e[0]);
        *path = b ? 1 : 0;
        wm_b74(img, e);
        return 0;
    }
    e[0] = (s16)pick(img, 0xF0, 0xF8, 0xC0);
    e[1] = (s16)pick(img, 0xF2, 0xFA, 0xC2);
    ay = wm_abs(e[1]);
    if (e[0] >= 0 ? ay < e[0] : ay < -e[0]) {
        wm_add16(img, WM_A0 + 2, e[1]);
        wm_add16(img, WM_A1 + 2, e[1]);
        *path = 3;
        return wm_bf4(img, e);
    }
    wm_add16(img, WM_A0, e[0]);
    wm_add16(img, WM_A1, e[0]);
    *path = 4;
    wm_b74(img, e);
    return 0;
}

static s32 call(s16 *a0, s16 *a1, s32 m) {
    return Map_wall_resolve_xy(a0, a1, m);
}

static const WTest T = {"Map_wall_resolve_xy", call, model, 1, 0xFBE8u, 0x1Fu, 0};

/* Rows: IN(mode, a x y z, b x y z, D0 D2 D4, FF, F0 F2 F4 F8 FA FC, C0 C2 C4), the result, the changes (CA/CB arg0/arg1 halfword i, CS scratchpad halfword, CF the FF byte).
 * The sentinel fill (0xA0.. in the area, 0xB0.. in the window) is everywhere else. */
static const WFix fixtures[] = {
    /* x wall, x probe only (D0 1, FF 0, e0 = F8 0x30 - C0 0x10 = 0x20 > 0): x 1 + 0x20 = 0x21, S+0x100 = -0x20, B74 sets FF 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 1, 0, 0, 0, 0x100, 5, 0x40, 0x30, 0x60, 0x70, 0x10, 2, 0x10), 0, {CA(0, 0x21), CS(0x100, 0xFFE0), CF(1)}},
    /* arg2 != 0 uses S+0xF0 = 5: e0 = 5 - 0x10 = -11, x 1 - 11 = -10, S+0x100 = 11, FF 2 */
    {IN(1, 1, 2, 3, 0x11, 0x12, 0x13, 1, 0, 0, 0, 5, 5, 0x40, 0x30, 0x60, 0x70, 0x10, 2, 0x10), 0, {CA(0, 0xFFF6), CS(0x100, 0x000B), CF(2)}},
    /* y wall with e1 = 0x14 - 0x10 = 4 < e0 = 0x20 (D2 1, FF 0): y 2 + 4 = 6, S+0x102 = -4, BF4 (e1 > 0) sets FF 0x10 and returns 0 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x40, 0x30, 0x60, 0x70, 0x10, 0x10, 0x10), 0, {CA(1, 6), CS(0x102, 0xFFFC), CF(0x10)}},
    /* e1 = 0x0C - 0x10 = -4: y 2 - 4 = -2, S+0x102 = 4, BF4 sets FF 0x20 and returns 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x0C, 0x40, 0x30, 0x60, 0x70, 0x10, 0x10, 0x10), 1, {CA(1, 0xFFFE), CS(0x102, 4), CF(0x20)}},
    /* the y probe is set but |e1| = 4 is not below -e0 = 3 (arg2 1: F0 0x0D - 0x10): the x move: x 1 - 3 = -2, S+0x100 = 3, B74 (e0 <= 0) sets FF 2 */
    {IN(1, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x0D, 0x14, 0x40, 0x30, 0x60, 0x70, 0x10, 0x10, 0x10), 0, {CA(0, 0xFFFE), CS(0x100, 3), CF(2)}},
    /* |e1| = 4 equals e0 = 4: not below, the x move: x 5, S+0x100 = -4, FF 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x40, 0x14, 0x60, 0x70, 0x10, 0x10, 0x10), 0, {CA(0, 5), CS(0x100, 0xFFFC), CF(1)}},
    /* both probes set, e1 = 2 < e0 = 0x20: the y move (y 4, S+0x102 = -2, FF 0x10, 0) */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 1, 1, 0, 0, 0x100, 0x12, 0x40, 0x30, 0x60, 0x70, 0x10, 0x10, 0x10), 0, {CA(1, 4), CS(0x102, 0xFFFE), CF(0x10)}},
    /* FF 1 set before an x move: B74 clears S+0x106 (the probe passes: e0 > 0 tests bit 2 only) and sets FF 1 again: x 0x21, S+0x100 = -0x20 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 1, 0, 0, 1, 0x100, 5, 0x40, 0x30, 0x60, 0x70, 0x10, 2, 0x10), 0, {CA(0, 0x21), CS(0x100, 0xFFE0), CS(0x106, 0), CF(1)}},
    /* FF 2 blocks the x probe (e0 > 0 tests bit 2): no wall (D2 0). x pick: F0 0x13 is 3 from C0 0x10, F8 0x20 is 0x10 away: F0, e0 = 3; y pick: F2 0x40 (0x30), FA 0x11 (d2 1:
     * 0x30 < 1 no): FA, e1 = 1; 1 < 3: y move on both records (arg0 y 3, arg1 y 0x13), BF4 sets FF 0x10 and returns 0 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 1, 0, 0, 2, 0x13, 0x40, 0x40, 0x20, 0x11, 0x70, 0x10, 0x10, 0x10), 0, {CA(1, 3), CB(1, 0x13), CF(0x10)}},
    /* no wall, the first edge below the working point: F0 0x0C (|d1| 4), F8 0x08 (d2 -8: 4 < 8): F0, e0 = -4; y: F2 0x14 (4), FA 0x60 (0x50): F2, e1 = 4; 4 is not below 4: the x move
     * on both records (arg0 x 1 - 4 = 0xFFFD, arg1 x 0x11 - 4 = 0x0D), B74 clears S+0x106 (FF 2 set before) and sets FF 2 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 2, 0x0C, 0x14, 0x40, 0x08, 0x60, 0x70, 0x10, 0x10, 0x10), 0, {CA(0, 0xFFFD), CB(0, 0x0D), CS(0x106, 0), CF(2)}},
    /* the second edge: F0 0x30 (0x20), F8 0x18 (d2 8: no): F8, e0 = 8; F2 0x30 (0x20), FA 0x0C (d2 -4: no): FA, e1 = -4; 4 < 8: y move, y 2 - 4, arg1 y 0x12 - 4, BF4 -> 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x30, 0x30, 0x40, 0x18, 0x0C, 0x70, 0x10, 0x10, 0x10), 1, {CA(1, 0xFFFE), CB(1, 0x0E), CF(0x20)}},
    /* a tie (4 and 4) takes the second edge: F0 0x0C is -4, F8 0x14 is +4: e0 = 4; FA 0x14: e1 = 4; the x move, x 5 and 0x15, FF 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x0C, 0x30, 0x40, 0x14, 0x14, 0x70, 0x10, 0x10, 0x10), 0, {CA(0, 5), CB(0, 0x15), CF(1)}},
    /* the 16-bit wrap of the sum: y 0x7FFF + 4 = 0x8003 */
    {IN(0, 1, 0x7FFF, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x40, 0x30, 0x60, 0x70, 0x10, 0x10, 0x10), 0, {CA(1, 0x8003), CS(0x102, 0xFFFC), CF(0x10)}},
    /* the distances in 32 bits: C0 0x8001 (-32767), F0 0x7FFF (d1 65534), F8 0x8004 (d2 3): F8 (a 16-bit |d1| of 2 would pick F0), e0 = 3; F2 0x13 (3), FA 0x60: e1 = 3; the tie: x move */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x7FFF, 0x13, 0x40, 0x8004, 0x60, 0x70, 0x8001, 0x10, 0x10), 0, {CA(0, 4), CB(0, 0x14), CF(1)}},
};

void functest_Map_wall_resolve_xy(void) {
    wm_run(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])), 2, 60000);
}
