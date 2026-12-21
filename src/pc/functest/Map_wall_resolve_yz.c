/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_wall_resolve_yz (FUNCTIONAL C in src/main/collide_moji_hud.c; asm src: asm/us/main/nonmatchings/collide_moji_hud/Map_wall_resolve_yz.s): moves the position
 * arg0 (and, when no wall is touched, arg1) along z or y against the contact edges of the scratchpad. The harness is wmtest.h (literal images, the model, the
 * collateral-store control, sweeps, the model-only control); the callees run for real (Map_wall_probe_side_z, Map_wall_probe_side_y, Map_record_move_x/BB4/BF4 are C): the function does not
 * reach the asm functions Map_edge_move or Map_edge_move_nearer, so no path is uncovered for that reason. Paths the random cases must reach (model path id): 0 z wall without the y
 * probe, 1 z wall with the y probe set but |e1| >= |e2|, 2 y wall, 3 no wall, y move, 4 no wall, z move. arg0 and arg1 are never the same record (the function reads arg1
 * only to add to it; the aliased call is not made by any caller known). Hand mutations of the C this test fails are listed in the commit. */
#include "wmtest.h"

s32 Map_wall_resolve_yz(s16 *pos, s16 *dst, s32 edge_sel);

/* the asm, read register by register: the distances e[2], e[1], the probes, the wall move, else the nearer-edge picks and the same choice on both records */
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
    s16 e[3] = {0x1234, 0, 0};
    s32 a, b, ay;
    u16 v;

    (void)trap;
    v = mode == 0 ? wm_r16(img, 0xF4) : wm_r16(img, 0xFC);
    e[2] = (s16)(v - wm_r16(img, 0xC4));
    v = wm_rs16(img, 0xD2) < 0 ? wm_r16(img, 0xFA) : wm_r16(img, 0xF2);
    e[1] = (s16)(v - wm_r16(img, 0xC2));
    a = wm_a90(img, e);
    b = wm_afc(img, e);
    if (a || b) {
        ay = wm_abs(e[1]);
        if (b && (e[2] >= 0 ? ay < e[2] : ay < -e[2])) {
            wm_add16(img, WM_A0 + 2, e[1]);
            wm_w16(img, 0x102, (u16)-(u16)e[1]);
            *path = 2;
            return wm_bf4(img, e);
        }
        wm_add16(img, WM_A0 + 4, e[2]);
        wm_w16(img, 0x104, (u16)-(u16)e[2]);
        *path = b ? 1 : 0;
        wm_bb4(img, e);
        return 0;
    }
    e[1] = (s16)pick(img, 0xF2, 0xFA, 0xC2);
    e[2] = (s16)pick(img, 0xF4, 0xFC, 0xC4);
    ay = wm_abs(e[1]);
    if (e[2] >= 0 ? ay < e[2] : ay < -e[2]) {
        wm_add16(img, WM_A0 + 2, e[1]);
        wm_add16(img, WM_A1 + 2, e[1]);
        *path = 3;
        return wm_bf4(img, e);
    }
    wm_add16(img, WM_A0 + 4, e[2]);
    wm_add16(img, WM_A1 + 4, e[2]);
    *path = 4;
    wm_bb4(img, e);
    return 0;
}

static s32 call(s16 *a0, s16 *a1, s32 m) {
    return Map_wall_resolve_yz(a0, a1, m);
}

static const WTest T = {"Map_wall_resolve_yz", call, model, 1, 0x8BC1u, 0x1Fu, 0};

/* Rows: IN(mode, a x y z, b x y z, D0 D2 D4, FF, F0 F2 F4 F8 FA FC, C0 C2 C4), the result, the changes (CA/CB arg0/arg1 halfword i, CS scratchpad halfword, CF the FF byte).
 * The sentinel fill (0xA0.. in the area, 0xB0.. in the window) is everywhere else. */
static const WFix fixtures[] = {
    /* z wall, z probe only (D4 1, FF 0, e2 = 0x30 - 0x10 = 0x20 > 0): arg0 z 3 + 0x20 = 0x23, S+0x104 = -0x20, BB4 sets FF 4 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 1, 0, 0x100, 5, 0x30, 0x200, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(2, 0x23), CS(0x104, 0xFFE0), CF(4)}},
    /* arg2 != 0 uses the edge S+0xFC = 5: e2 = 5 - 0x10 = -11, z 3 - 11 = -8, S+0x104 = 11, FF 8 */
    {IN(1, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 1, 0, 0x100, 5, 0x30, 0x200, 0x60, 5, 0x40, 2, 0x10), 0, {CA(2, 0xFFF8), CS(0x104, 0x000B), CF(8)}},
    /* y wall with e1 = 0x14 - 0x10 = 4 < e2 = 0x20 (D2 1, FF 0): y 2 + 4 = 6, S+0x102 = -4, BF4 (e1 > 0) sets FF 0x10 and returns 0 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x30, 0x200, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(1, 6), CS(0x102, 0xFFFC), CF(0x10)}},
    /* e1 = 0x0C - 0x10 = -4: y 2 - 4 = -2, S+0x102 = 4, BF4 sets FF 0x20 and returns 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x0C, 0x30, 0x200, 0x60, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 0xFFFE), CS(0x102, 4), CF(0x20)}},
    /* the y probe is set but |e1| = 4 is not below -e2 = 3 (arg2 1: FC 0x0D - 0x10): the z move: z 3 - 3 = 0, S+0x104 = 3, FF 8 */
    {IN(1, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x30, 0x200, 0x60, 0x0D, 0x40, 0x10, 0x10), 0, {CA(2, 0), CS(0x104, 3), CF(8)}},
    /* |e1| = 4 equals e2 = 4: not below, the z move: z 3 + 4 = 7, S+0x104 = -4, FF 4 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x14, 0x200, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(2, 7), CS(0x104, 0xFFFC), CF(4)}},
    /* both probes set, e1 = 2 < e2 = 0x20: the y move (y 4, S+0x102 = -2, FF 0x10, 0) */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 1, 0, 0x100, 0x12, 0x30, 0x200, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(1, 4), CS(0x102, 0xFFFE), CF(0x10)}},
    /* the contact bits block both probes (FF 0x28: bit 8 for e2 > 0, 0x20 for e1 > 0): no wall. y pick: F2 0x13 is 3 from C2 0x10, FA 0x20 is 0x10 away: F2, e1 = 3.
     * z pick: F4 0x30 is 0x20 from C4, FC 0x15 is 5 away: FC, e2 = 5. 3 < 5: y move on both records (arg0 y 5, arg1 y 0x15), BF4 sets FF 0x10 and returns 0 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 1, 1, 0x28, 0x100, 0x13, 0x30, 0x200, 0x20, 0x15, 0x40, 0x10, 0x10), 0, {CA(1, 5), CB(1, 0x15), CF(0x10)}},
    /* no wall (D2, D4 0), the first edge below the working point: F2 0x0C (|d1| 4), FA 0x08 (d2 -8: 4 < 8): F2, e1 = -4; z: F4 0x18 (8), FC 0x14 (d2 4: 8 < 4 no): e2 = 4;
     * |e1| = 4 is not below 4: the z move on both records (arg0 z 7, arg1 z 0x17), BB4 sets FF 4 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x100, 0x0C, 0x18, 0x200, 0x08, 0x14, 0x40, 0x10, 0x10), 0, {CA(2, 7), CB(2, 0x17), CF(4)}},
    /* z move with a negative e2 and FF 4 set, so BB4 clears S+0x10A. z pick: F4 0x0A (|d1| 6), FC 0 (d2 -0x10: 6 < 0x10): F4, e2 = -6; y pick: F2 0x40 (0x30), FA 0x60
     * (0x50): F2, e1 = 0x30, not below 6: z 3 - 6 = -3 (0xFFFD), arg1 z 0x13 - 6 = 0x0D, FF 8 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 4, 0x100, 0x40, 0x0A, 0x200, 0x60, 0x00, 0x40, 0x10, 0x10), 0, {CA(2, 0xFFFD), CB(2, 0x0D), CS(0x10A, 0), CF(8)}},
    /* the second edge: F2 0x30 (0x20), FA 0x0C (d2 -4: 0x20 < 4 no): FA, e1 = -4; F4 0x30, FC 0x18 (8): e2 = 8; |e1| 4 < 8: y move, y 2 - 4, arg1 y 0x12 - 4, BF4 -> 1 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x100, 0x30, 0x30, 0x200, 0x0C, 0x18, 0x40, 0x10, 0x10), 1, {CA(1, 0xFFFE), CB(1, 0x0E), CF(0x20)}},
    /* a tie of the two distances (4 and 4) takes the second edge FA (F2 0x0C is -4, FA 0x14 is +4): e1 = 4, e2 = 4 (FC 0x14): the z move, z 7 and 0x17, FF 4 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x100, 0x0C, 0x30, 0x200, 0x14, 0x14, 0x40, 0x10, 0x10), 0, {CA(2, 7), CB(2, 0x17), CF(4)}},
    /* the 16-bit wrap of the sum: y 0x7FFF + 4 = 0x8003 */
    {IN(0, 1, 0x7FFF, 3, 0x11, 0x12, 0x13, 0, 1, 0, 0, 0x100, 0x14, 0x30, 0x200, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(1, 0x8003), CS(0x102, 0xFFFC), CF(0x10)}},
    /* e2 from 16-bit values: F4 5 - C4 0xFFFB (-5) = 10, z 3 + 10 = 13, S+0x104 = -10 */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 1, 0, 0x100, 5, 5, 0x200, 0x60, 0x70, 0x40, 2, 0xFFFB), 0, {CA(2, 13), CS(0x104, 0xFFF6), CF(4)}},
    /* the distances in 32 bits: C2 0x8001 (-32767), F2 0x7FFF (d1 65534), FA 0x8004 (d2 3): FA (a 16-bit |d1| of 2 would pick F2), e1 = 3; z: e2 = 3 (FC 0x13); the tie: z move */
    {IN(0, 1, 2, 3, 0x11, 0x12, 0x13, 0, 0, 0, 0, 0x100, 0x7FFF, 0x30, 0x200, 0x8004, 0x13, 0x40, 0x8001, 0x10), 0, {CA(2, 6), CB(2, 0x16), CF(4)}},
};

void functest_Map_wall_resolve_yz(void) {
    wm_run(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])), 2, 60000);
}
