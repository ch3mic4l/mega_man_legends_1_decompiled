/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_wall_resolve_diagonal (FUNCTIONAL C in src/main/collide_moji_hud.c; asm src: asm/us/main/nonmatchings/collide_moji_hud/Map_wall_resolve_diagonal.s): moves the position arg0
 * (halfwords x y z) towards the contact edges for the mode arg1 (0..3; others return 0): the distances dx, dz (32 bit), t = dx * dz, den = dx * dx + dz * dz,
 * e[0] = t * dz / den, e[2] = t * dx / den (signed 32-bit products and quotients, the results kept in 16 bits), e[1] from S+0xD2/0xF2/0xFA/0xC2, then the y move (result 1)
 * or the x and z move with the setters Map_record_move_x and Map_record_move_z (result 0). The harness is wmtest.h (literal images, model, collateral-store control, sweeps, the
 * model-only control); the callees run for real (C); the function does not reach the asm functions Map_edge_move or Map_edge_move_nearer, so no path is uncovered for that reason.
 * The asm traps (break 7) when den is 0 and (break 6) for -2^31 / -1; the C's divisions are PS1_DIV, so it stops the same way: the trap rows (den 0, also by
 * wrapping: dx 65536) and every trapping random case run on the C, which must stop with the code and store nothing (break 6 cannot happen: dx * dx + dz * dz
 * is never 3 mod 4, so never -1). arg1 of the harness (the second record)
 * is not part of this function. Paths the random cases must reach (model path id): 0 invalid mode, 1 y move, 2 xz move with S+0xD2 = 0, 3 xz move because |e0| < |e1|,
 * 4 xz move because |e2| < |e1|. Hand mutations of the C this test fails are listed in the commit. */
#include "wmtest.h"

s32 Map_wall_resolve_diagonal(s16 *pos, s32 mode);

static s32 model(u8 *img, s32 mode, int *trap, int *path) {
    s16 e[3];
    s32 ex, ez, dx, dz, t, den, n0, n2, ae, e1;

    if (mode < 0 || mode > 3) {
        *path = 0;
        return 0;
    }
    ex = (s32)wm_rs16(img, mode & 1 ? 0xF0 : 0xF8);
    dx = ex - ((s32)wm_rs16(img, WM_A0) + ((mode & 1) ? 4 : -4));
    ez = (s32)wm_rs16(img, mode & 2 ? 0xFC : 0xF4);
    dz = ez - ((s32)wm_rs16(img, WM_A0 + 4) + ((mode & 2) ? -4 : 4));
    t = (s32)((u32)dx * (u32)dz);
    den = (s32)((u32)dx * (u32)dx + (u32)dz * (u32)dz);
    n0 = (s32)((u32)t * (u32)dz);
    n2 = (s32)((u32)t * (u32)dx);
    if (den == 0 || (den == -1 && (n0 == INT32_MIN || n2 == INT32_MIN))) {
        *trap = den == 0 ? 7 : 6;
        return 0;
    }
    e[0] = (s16)(n0 / den);
    e[2] = (s16)(n2 / den);
    e1 = (s32)(wm_rs16(img, 0xD2) > 0 ? wm_r16(img, 0xF2) : wm_r16(img, 0xFA)) - 0;
    e[1] = (s16)((u16)e1 - wm_r16(img, 0xC2));
    if (wm_rs16(img, 0xD2) != 0) {
        ae = wm_abs(e[0]);
        if (!(e[1] >= 0 ? ae < e[1] : ae < -e[1])) {
            ae = wm_abs(e[2]);
            if (!(e[1] >= 0 ? ae < e[1] : ae < -e[1])) {
                wm_add16(img, WM_A0 + 2, e[1]);
                wm_wff(img, 0x20);
                wm_w16(img, 0x102, (u16)-(u16)e[1]);
                *path = 1;
                return 1;
            }
            *path = 4;
        } else
            *path = 3;
    } else
        *path = 2;
    wm_add16(img, WM_A0, e[0]);
    wm_add16(img, WM_A0 + 4, e[2]);
    wm_w16(img, 0x10C, (u16)-(u16)e[0]);
    wm_w16(img, 0x110, (u16)-(u16)e[2]);
    wm_b74(img, e);
    wm_bb4(img, e);
    return 0;
}

static s32 call(s16 *a0, s16 *a1, s32 m) {
    (void)a1;
    return Map_wall_resolve_diagonal(a0, m);
}

static const WTest T = {"Map_wall_resolve_diagonal", call, model, 0, 0xFF14u, 0x1Fu, 1};

/* Rows: IN(mode, a x y z, b x y z, D0 D2 D4, FF, F0 F2 F4 F8 FA FC, C0 C2 C4), the result, the changes. x 100, y 2, z 200 unless said. The quotients truncate towards zero. */
static const WFix fixtures[] = {
    /* mode 0: dx = F8 0x7E - (100 - 4) = 30, dz = F4 0xF4 - (200 + 4) = 40: t 1200, den 2500, e0 = 48000 / 2500 = 19, e2 = 36000 / 2500 = 14; D2 0: x 119, z 214,
     * S+0x10C = -19, S+0x110 = -14, B74 FF 1 then BB4 FF 4 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0xF4, 0x7E, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 119), CA(2, 214), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    /* mode 1: dx = F0 0x4A - 104 = -30, dz = F4 0xF4 - 204 = 40: t -1200, e0 = -48000 / 2500 = -19, e2 = 36000 / 2500 = 14: x 81, z 214, S+0x10C = 19, S+0x110 = -14, B74 FF 2, BB4 FF 4 */
    {IN(1, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0x4A, 0x10, 0xF4, 0x7E, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 81), CA(2, 214), CS(0x10C, 0x0013), CS(0x110, 0xFFF2), CF(4)}},
    /* mode 2: dx = F8 0x7E - 96 = 30, dz = FC 0x9C - 196 = -40: e0 = 19, e2 = -36000 / 2500 = -14: x 119, z 186, S+0x10C = -19, S+0x110 = 14, FF 1 then 8 */
    {IN(2, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0x4A, 0x10, 0xF4, 0x7E, 0x60, 0x9C, 0x40, 2, 0x10), 0, {CA(0, 119), CA(2, 186), CS(0x10C, 0xFFED), CS(0x110, 0x000E), CF(8)}},
    /* mode 3: dx = F0 0x4A - 104 = -30, dz = FC 0x9C - 196 = -40: e0 = -19, e2 = -14: x 81, z 186, S+0x10C = 19, S+0x110 = 14, FF 2 then 8 */
    {IN(3, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0x4A, 0x10, 0xF4, 0x7E, 0x60, 0x9C, 0x40, 2, 0x10), 0, {CA(0, 81), CA(2, 186), CS(0x10C, 0x0013), CS(0x110, 0x000E), CF(8)}},
    /* modes 4 and -1: nothing changes, result 0 */
    {IN(4, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x4A, 0x10, 0xF4, 0x7E, 0x60, 0x9C, 0x40, 2, 0x10), 0, {{0, 0, 0}}},
    {IN(-1, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x4A, 0x10, 0xF4, 0x7E, 0x60, 0x9C, 0x40, 2, 0x10), 0, {{0, 0, 0}}},
    /* D2 1, e1 = F2 0x12 - C2 0x10 = 2 <= |e0| 19 and |e2| 14: the y move: y 4, FF 0x20, S+0x102 = -2, result 1 (no x/z store) */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x10, 0x12, 0xF4, 0x7E, 0x60, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 4), CS(0x102, 0xFFFE), CF(0x20)}},
    /* D2 1 but |e0| 19 < e1 = 0x40: the xz move as the first row */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x10, 0x50, 0xF4, 0x7E, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(0, 119), CA(2, 214), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    /* e1 = 16: |e0| 19 >= 16 but |e2| 14 < 16: the xz move */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x10, 0x20, 0xF4, 0x7E, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(0, 119), CA(2, 214), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    /* D2 -1 uses FA: FA 0x0C - 0x10 = -4: |e0| 19 and |e2| 14 are not below 4: the y move: y 2 - 4 = 0xFFFE, S+0x102 = 4, result 1 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, -1, 0, 0, 0x10, 0x20, 0xF4, 0x7E, 0x0C, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 0xFFFE), CS(0x102, 4), CF(0x20)}},
    /* D2 -1, FA 0xFFD0 - 0x10 = -64: |e0| 19 < 64: the xz move */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, -1, 0, 0, 0x10, 0x20, 0xF4, 0x7E, 0xFFD0, 0x70, 0x40, 0x10, 0x10), 0, {CA(0, 119), CA(2, 214), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    /* e1 = 19 equals |e0|: not below: then |e2| 14 < 19: the xz move */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x10, 0x23, 0xF4, 0x7E, 0x60, 0x70, 0x40, 0x10, 0x10), 0, {CA(0, 119), CA(2, 214), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    /* e1 = 14 equals |e2| (and |e0| 19 > 14): the y move: y 16, S+0x102 = -14 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 0x10, 0x1E, 0xF4, 0x7E, 0x60, 0x70, 0x40, 0x10, 0x10), 1, {CA(1, 16), CS(0x102, 0xFFF2), CF(0x20)}},
    /* a zero dx: t 0, e0 = e2 = 0: nothing moves, S+0x10C and S+0x110 become 0, FF 2 then 8 (mode 0: F8 96, F4 0xF4 -> dz 40) */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0x10, 0x10, 0xF4, 96, 0x60, 0x70, 0x40, 2, 0x10), 0, {CS(0x10C, 0), CS(0x110, 0), CF(8)}},
    /* FF 1 before: B74 clears S+0x106: the first row with FF 1 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 1, 0, 0x10, 0xF4, 0x7E, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 119), CA(2, 214), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CS(0x106, 0), CF(4)}},
    /* the products wrap in 32 bits: dx 3000, dz 4000 (F8 0xC18, F4 0x106C): t 12e6, t * dz mod 2^32 = 755359744, t * dx mod 2^32 = 1640261632, den 25e6: e0 = 30, e2 = 65 */
    {IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0x10, 0x10, 0x106C, 0xC18, 0x60, 0x70, 0x40, 2, 0x10), 0, {CA(0, 130), CA(2, 265), CS(0x10C, 0xFFE2), CS(0x110, 0xFFBF), CF(4)}},
};

/* trap rows: den 0, the first division traps (break 7) before any store */
static const WIn trap_rows[] = {
    /* mode 0: dx = F8 96 - (100 - 4) = 0, dz = F4 0xCC - (200 + 4) = 0 */
    IN(0, 100, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0xCC, 96, 0x60, 0x70, 0x40, 2, 0x10),
    /* mode 0, x -32768: dx = F8 32764 - (-32768 - 4) = 65536, dz 0: den = 2^32 wraps to 0 */
    IN(0, -32768, 2, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0xCC, 32764, 0x60, 0x70, 0x40, 2, 0x10),
    /* mode 3: dx = F0 104 - (100 + 4) = 0, dz = FC 196 - (200 - 4) = 0 */
    IN(3, 100, 2, 200, 0, 0, 0, 0, 1, 0, 0, 104, 0x10, 0xF4, 0x7E, 0x60, 196, 0x40, 2, 0x10),
};

void functest_Map_wall_resolve_diagonal(void) {
    size_t i;

    wm_run(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])), 0, 60000);
    FT_CHECK(wm_ntraprun == wm_ntrap); /* every trapping random case ran on the C */
    for (i = 0; i < sizeof(trap_rows) / sizeof(trap_rows[0]); i++)
        wm_trap_row(&T, &trap_rows[i], 7);
    wm_trap_control(&T, &fixtures[0].in);
    FT_CHECK(wm_ntraprun == wm_ntrap + (int)(sizeof(trap_rows) / sizeof(trap_rows[0])));
}
