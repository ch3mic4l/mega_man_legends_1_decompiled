/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_wall_resolve_corner (FUNCTIONAL C in src/main/collide_moji_hud.c; asm src: asm/us/main/nonmatchings/collide_moji_hud/Map_wall_resolve_corner.s): the division-free sibling of
 * Map_wall_resolve_diagonal: for the mode arg1 (0..3; others return 0) the distances dx = edge x - x, dz = edge z - z (32 bit; the edges S+0xF8/0xF0 and S+0xF4/0xFC as in 8004FF14 but the
 * position is not offset), the smaller of |dx|, |dz| fixes both components (e[0], e[2] as the C comment says), e[1] from S+0xD2/0xF2/0xFA/0xC2, then the y move (result 1) or the x
 * and z move with the setters Map_record_move_x and Map_record_move_z (result 0; no S+0x10C/0x110 stores). The harness is wmtest.h (literal images, model, collateral-store control,
 * sweeps, the model-only control); the callees run for real (C); the function does not reach the asm functions Map_edge_move or Map_edge_move_nearer, so no path is uncovered for that
 * reason. No division, no traps. Paths the random cases must reach (model path id): 0 invalid mode, 1 y move, 2 xz move with S+0xD2 = 0, 3 xz move because |e0| < |e1| (the
 * |dz| < |dx| branch: +4 added to each id, 5 y, 6 xz D2 0, 7 xz). Hand mutations of the C this test fails are listed in the commit. */
#include "wmtest.h"

s32 Map_wall_resolve_corner(s16 *pos, s32 mode);

static s32 model(u8 *img, s32 mode, int *trap, int *path) {
    s16 e[3];
    s32 dx, dz, ax, az, e1, br;

    (void)trap;
    if (mode < 0 || mode > 3) {
        *path = 0;
        return 0;
    }
    dx = (s32)wm_rs16(img, mode & 1 ? 0xF0 : 0xF8) - wm_rs16(img, WM_A0);
    dz = (s32)wm_rs16(img, mode & 2 ? 0xFC : 0xF4) - wm_rs16(img, WM_A0 + 4);
    ax = wm_abs(dx);
    az = wm_abs(dz);
    br = az < ax;
    if (br) {
        e[0] = (s16)(dx > 0 ? az : -az);
        e[2] = (s16)dz;
    } else {
        e[0] = (s16)dx;
        e[2] = (s16)(dz > 0 ? ax : -ax);
    }
    e1 = (s32)(wm_rs16(img, 0xD2) > 0 ? wm_r16(img, 0xF2) : wm_r16(img, 0xFA));
    e[1] = (s16)((u16)e1 - wm_r16(img, 0xC2));
    if (wm_rs16(img, 0xD2) != 0) {
        ax = wm_abs(e[0]);
        if (!(e[1] >= 0 ? ax < e[1] : ax < -e[1])) {
            wm_add16(img, WM_A0 + 2, e[1]);
            wm_wff(img, 0x20);
            wm_w16(img, 0x102, (u16)-(u16)e[1]);
            *path = 1 + 4 * br;
            return 1;
        }
        *path = 3 + 4 * br;
    } else
        *path = 2 + 4 * br;
    wm_add16(img, WM_A0, e[0]);
    wm_add16(img, WM_A0 + 4, e[2]);
    wm_b74(img, e);
    wm_bb4(img, e);
    return 0;
}

static s32 call(s16 *a0, s16 *a1, s32 m) {
    (void)a1;
    return Map_wall_resolve_corner(a0, m);
}

static const WTest T = {"Map_wall_resolve_corner", call, model, 0, 0x501E8u, 0xEEu, 0};

/* Rows: IN(mode, a x y z, b x y z, D0 D2 D4, FF, F0 F2 F4 F8 FA FC, C0 C2 C4), the result, the changes. x 100, y 2, z 200 unless said. */
static const WFix fixtures[] = {
    /* mode 0: dx = F8 130 - 100 = 30, dz = F4 240 - 200 = 40: |dz| is not below |dx|: e0 = 30, e2 = +|dx| = 30 (dz > 0): x 130, z 230, B74 FF 1, BB4 FF 4 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 240, 130, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 130), CA(2, 230), CF(4)}},
    /* |dz| 30 < |dx| 40 (F8 140, F4 230): e0 = +|dz| = 30 (dx > 0), e2 = dz = 30 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 230, 140, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 130), CA(2, 230), CF(4)}},
    /* mode 1, dx = F0 60 - 100 = -40, dz = 30: |dz| < |dx|: e0 = -|dz| = -30 (dx <= 0), e2 = 30: x 70, z 230, B74 FF 2, BB4 FF 4 */
    {IN(1, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 60, 0x10, 230, 140, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 70), CA(2, 230), CF(4)}},
    /* mode 2: dx = F8 130 - 100 = 30, dz = FC 160 - 200 = -40: not below: e0 = 30, e2 = -|dx| = -30 (dz <= 0): x 130, z 170, FF 8 */
    {IN(2, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 240, 130, 0x60, 160, 0x40, 2, 0x10), 0, {CA(0, 130), CA(2, 170), CF(8)}},
    /* mode 3: dx = F0 60 - 100 = -40, dz = FC 170 - 200 = -30: |dz| < |dx|: e0 = -30, e2 = dz = -30: x 70, z 170, FF 8 */
    {IN(3, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 60, 0x10, 240, 130, 0x60, 170, 0x40, 2, 0x10), 0, {CA(0, 70), CA(2, 170), CF(8)}},
    /* dz 0, dx 30: |dz| < |dx|: e0 = 0 (dx > 0 gives +|dz| = 0), e2 = 0: nothing moves, B74 FF 2 (e0 not > 0), BB4 FF 8 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 200, 130, 0x60, 0x70, 0x40, 2, 0x10), 0, {CF(8)}},
    /* dx 0, dz 0: not below: e0 = 0, e2 = -|dx| = 0: FF 8 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 200, 100, 0x60, 0x70, 0x40, 2, 0x10), 0, {CF(8)}},
    /* dx 0, dz 5: not below (5 < 0 is false): e0 = 0, e2 = +|dx| = 0: FF 8 (e2 not > 0) */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 205, 100, 0x60, 0x70, 0x40, 2, 0x10), 0, {CF(8)}},
    /* D2 1, e1 = F2 0x12 - C2 0x10 = 2 <= |e0| 30: the y move: y 4, FF 0x20, S+0x102 = -2, result 1 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0, 0x12, 240, 130, 0x60, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 4), CS(0x102, 0xFFFE), CF(0x20)}},
    /* D2 1 but e0 30 < e1 0x40: the xz move of the first row */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0, 0x50, 240, 130, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(0, 130), CA(2, 230), CF(4)}},
    /* D2 -1 uses FA 0x0C: e1 = -4: |e0| 30 is not below 4: the y move: y 0xFFFE, S+0x102 = 4, result 1 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, -1, 0, 0, 0, 0x12, 240, 130, 0x0C, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 0xFFFE), CS(0x102, 4), CF(0x20)}},
    /* D2 -1, FA 0xFFD0: e1 = -64, |e0| 30 < 64: the xz move */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, -1, 0, 0, 0, 0x12, 240, 130, 0xFFD0, 0x70, 0x40, 0x10, 0x10), 0, {CA(0, 130), CA(2, 230), CF(4)}},
    /* e1 = 30 equals |e0|: the y move: y 32, S+0x102 = -30 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0, 0x2E, 240, 130, 0x60, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 32), CS(0x102, 0xFFE2), CF(0x20)}},
    /* modes 4 and -1: nothing changes, result 0 */
    {IN(4, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0, 0x12, 240, 130, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {{0, 0, 0}}},
    {IN(-1, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0, 0x12, 240, 130, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {{0, 0, 0}}},
    /* dx = F8 0x8000 (-32768) - 0x7FFF = -65535, dz = F4 0x7FFF - z 0x8000 (-32768) = 65535: |dz| is not below |dx|: e0 = (s16)dx = 1, e2 = +|dx| = 65535 -> -1: x 0x8000, z 0x7FFF, FF 8 */
    {IN(0, 0x7FFF, 2, -32768, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0x7FFF, 0x8000, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 0x8000), CA(2, 0x7FFF), CF(8)}},
};

void functest_Map_wall_resolve_corner(void) {
    wm_run(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])), 0, 60000);
}
