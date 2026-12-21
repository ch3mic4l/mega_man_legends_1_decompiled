/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_edge_move_nearer (FUNCTIONAL C in src/main/collide_moji_hud.c; asm src: asm/us/main/nonmatchings/collide_moji_hud/Map_edge_move_nearer.s), a listed big stop (1,032 B),
 * the callee of Map_edge_move that moves the position arg0 (and the second record arg1) against the nearer of two contact edges per axis (the nearer edge of S+0xF0/0xF8 from
 * x, S+0xF4/0xFC from z, S+0xF2/0xFA from y, the last always S+0xF2 with arg2 bit 1), as the y move (arg2 bit 0, small |e1|, S+0xFF & 0x30 clear; result Map_record_move_y's) or the
 * x or z move with the setters Map_record_move_x / Map_record_move_z. The harness is wmtest.h (literal images of every row, model == literal == C, collateral-store control, sweeps,
 * the model-only control), the model wm400.h; the callees Map_record_move_y, Map_record_move_x and Map_record_move_z run for real (C). The function reaches no asm callee. Besides the sweeps
 * with the two records apart there are sweeps where arg1 is arg0 (the asm stores arg0's halfword and loads arg1's afterwards, so an aliased call adds twice): model == C.
 * Hand mutations of the C this test fails are listed in the commit. */
#include "wm400.h"

s32 Map_edge_move_nearer(s16 *pos, s16 *pos2, s32 flags);

static s32 model(u8 *img, s32 mode, int *trap, int *path) {
    s16 e[3];

    (void)trap;
    return wm_400(img, mode, e, path);
}

static s32 call(s16 *a0, s16 *a1, s32 m) {
    return Map_edge_move_nearer(a0, wm_alias ? a0 : a1, m);
}

/* random inputs: edges around the record's own coordinates (the function reads them, not S+0xC0..), near, far or tied */
static void tweak(WIn *in) {
    u32 r = wm_rng();
    s32 span = (r & 4u) ? 41 : 401;
    s32 a0 = in->a[0], a1 = in->a[1], a2 = in->a[2];

    if (r % 5u == 0)
        return;
    in->f0 = (u16)(a0 + (s32)(wm_rng() % (u32)span) - span / 2);
    in->f8 = (u16)(a0 + (s32)(wm_rng() % (u32)span) - span / 2);
    in->f4 = (u16)(a2 + (s32)(wm_rng() % (u32)span) - span / 2);
    in->fc = (u16)(a2 + (s32)(wm_rng() % (u32)span) - span / 2);
    in->f2 = (u16)(a1 + (s32)(wm_rng() % (u32)span) - span / 2);
    in->fa = (u16)(a1 + (s32)(wm_rng() % (u32)span) - span / 2);
    if (r & 16u)
        in->f8 = (u16)(2 * a0 - (s32)in->f0); /* the two edges equally far (the tie goes to the second) */
    if (r & 32u)
        in->fc = (u16)(2 * a2 - (s32)in->f4);
    if (r & 64u)
        in->fa = (u16)(2 * a1 - (s32)in->f2);
    if (r & 128u) /* |e2| == |e0| when the first edges are the nearer */
        in->f4 = (u16)(a2 + ((s32)in->f0 - a0));
}

static const WTest T = {"Map_edge_move_nearer", call, model, 1, 0x50400u, 0x3FFu, 0};
static const WTest TA = {"Map_edge_move_nearer (aliased)", call, model, 1, 0xA1A5u, 0x3FFu, 0};

/* Rows: IN(flags, a x y z, b x y z, D0 D2 D4, FF, F0 F2 F4 F8 FA FC, C0 C2 C4), the result, the changes. The record a is (100, 50, 200), b (10, 20, 30), the working position
 * S+0xC0.. (0x11, 0x22, 0x33) which the function does not read. */
#define A3 100, 50, 200, 10, 20, 30, 0, 0, 0
#define CW 0x11, 0x22, 0x33
#define IN2(...) IN(__VA_ARGS__)
static const WFix fixtures[] = {
    /* 0: flags 0: x 100: F0 90 (10 away) against F8 130 (30): e0 = -10; z 200: F4 210 against F8-side FC 300: e2 = 10; y 50: F2 60 against FA 80: e1 = 10. |e0| = |e2|, S+0xFF 0:
     * the x move: a x 90, b x 0, B74: FF = 2 */
    {IN2(0, A3, 0, 90, 60, 210, 130, 80, 300, CW), 0, {CA(0, 90), CB(0, 0), CF(2)}},
    /* 1: e0 = -20 (F0 80, F8 150), e2 = 5 (F4 205): |e2| < |e0|, FF 0 (bits 2.. only matter via the detour): the z move: a z 205, b z 35, BB4: FF = 4 */
    {IN2(0, A3, 0, 80, 60, 205, 150, 80, 999, CW), 0, {CA(2, 205), CB(2, 35), CF(4)}},
    /* 2: flags 1, e0 = -30, e2 = -30, e1 = 5 (F2 55): 5 < 30, FF 0: the y move: a y 55, b y 25, S+0x102 = -5, BF4: e1 > 0 -> FF 0x10, result 0 */
    {IN2(1, A3, 0, 70, 55, 170, 150, 300, 300, CW), 0, {CA(1, 55), CB(1, 25), CS(0x102, 0xFFFB), CF(0x10)}},
    /* 3: e1 = -5 (F2 45): a y 45, b y 15, S+0x102 = 5, FF 0x20, result 1 */
    {IN2(1, A3, 0, 70, 45, 170, 150, 300, 300, CW), 1, {CA(1, 45), CB(1, 15), CS(0x102, 5), CF(0x20)}},
    /* 4: as 2 but FF 0x10: the y move is refused; |e0| = |e2| and FF & 3 clear: the x move: a x 70, b x -20, FF = 2 (B74 clears no S+0x106: FF & 3 = 0) */
    {IN2(1, A3, 0x10, 70, 55, 170, 150, 300, 300, CW), 0, {CA(0, 70), CB(0, 0xFFEC), CF(2)}},
    /* 5: e1 = 30 (F2 80), not below min(30, 30): refused for its size, the x move of row 4 */
    {IN2(1, A3, 0, 70, 80, 170, 150, 300, 300, CW), 0, {CA(0, 70), CB(0, 0xFFEC), CF(2)}},
    /* 6: FF 1, e0 = -10, e2 = 20 (F4 220): |e2| >= |e0| but FF & 3: |e0| < |e2| so the x move: a x 90, b x 0, B74 clears S+0x106 (FF & 3), FF = 2 */
    {IN2(0, A3, 1, 90, 60, 220, 130, 80, 300, CW), 0, {CA(0, 90), CB(0, 0), CS(0x106, 0), CF(2)}},
    /* 7: FF 2, |e0| = |e2| = 10: FF & 3 and not |e0| < |e2|: the z move: a z 210, b z 40, BB4: FF & 0xC clear, FF = 4 */
    {IN2(0, A3, 2, 90, 60, 210, 130, 80, 300, CW), 0, {CA(2, 210), CB(2, 40), CF(4)}},
    /* 8: flags 3: e1 from F2 60 although FA 51 is nearer: e1 = 10 < 30: the y move: a y 60, b y 30, S+0x102 = -10, FF 0x10 */
    {IN2(3, A3, 0, 70, 60, 170, 150, 51, 300, CW), 0, {CA(1, 60), CB(1, 30), CS(0x102, 0xFFF6), CF(0x10)}},
    /* 9: flags 1: F2 100 (50 away), FA 52 (2 away): FA, e1 = 2: the y move: a y 52, b y 22, S+0x102 = -2 */
    {IN2(1, A3, 0, 70, 100, 170, 150, 52, 300, CW), 0, {CA(1, 52), CB(1, 22), CS(0x102, 0xFFFE), CF(0x10)}},
    /* 10: flags 1: F2 60 and FA 40 equally far (10): the tie goes to FA, e1 = -10: a y 40, b y 10, S+0x102 = 10, FF 0x20, result 1 */
    {IN2(1, A3, 0, 70, 60, 170, 150, 40, 300, CW), 1, {CA(1, 40), CB(1, 10), CS(0x102, 10), CF(0x20)}},
    /* 11: F0 90 and F8 110 equally far: the tie goes to F8, e0 = +10; e2 = 5 (F4 205): |e2| < |e0|: the z move: a z 205, b z 35, FF = 4 */
    {IN2(0, A3, 0, 90, 60, 205, 110, 80, 999, CW), 0, {CA(2, 205), CB(2, 35), CF(4)}},
    /* 12: F0 105 (5 away) against F8 60 (40 below): F0, e0 = 5; z: F4 150 (50 away) against FC 210 (10): FC, e2 = 10: the x move: a x 105, b x 15, FF = 1 (e0 > 0) */
    {IN2(0, A3, 0, 105, 60, 150, 60, 80, 210, CW), 0, {CA(0, 105), CB(0, 15), CF(1)}},
    /* 13: F0 190 (90 away) against F8 60 (40 below): F8, e0 = -40; z: F4 205 (5): e2 = 5: the z move: a z 205, b z 35, FF = 4 */
    {IN2(0, A3, 0, 190, 60, 205, 60, 80, 250, CW), 0, {CA(2, 205), CB(2, 35), CF(4)}},
    /* 14: x -32768: F0 0x7FFF (65535 away) against F8 0x7FFE (65534): F8, e0 = 0xFFFE = -2; e2 = 5: the x move wraps: a x 0x7FFE, b x 8, FF = 2 */
    {IN2(0, -32768, 50, 200, 10, 20, 30, 0, 0, 0, 0, 0x7FFF, 60, 205, 0x7FFE, 80, 999, CW), 0, {CA(0, 0x7FFE), CB(0, 8), CF(2)}},
    /* 15: every edge on the record: e0 = e1 = e2 = 0, flags 1: not below 0: the x move by 0: only FF = 2 changes */
    {IN2(1, A3, 0, 100, 50, 200, 100, 50, 200, CW), 0, {CF(2)}},
    /* 16: flags 1, e1 = 0 (F2 = FA = 50), e0 = e2 = -30: the y move by 0: S+0x102 = 0, FF 0x20, result 1 */
    {IN2(1, A3, 0, 70, 50, 170, 150, 50, 300, CW), 1, {CS(0x102, 0), CF(0x20)}},
    /* 17: flag bits above bit 1 do nothing: the flags 0xFC with row 0's inputs: its result */
    {IN2(0xFC, A3, 0, 90, 60, 210, 130, 80, 300, CW), 0, {CA(0, 90), CB(0, 0), CF(2)}},
    /* 18: flags 0xFF: bits 0 and 1: row 8's y move */
    {IN2(0xFF, A3, 0, 70, 60, 170, 150, 51, 300, CW), 0, {CA(1, 60), CB(1, 30), CS(0x102, 0xFFF6), CF(0x10)}},
};

static void alias_sweep(void) {
    int i;

    wm_alias = 1;
    wm_rng_state = TA.seed;
    wm_ncalls = wm_ntrap = 0;
    memset(wm_paths, 0, sizeof(wm_paths));
    for (i = 0; i < 30000; i++) {
        WIn in = wm_random(&TA);

        wm_case(&TA, &in);
    }
    for (i = 0; i < 16; i++)
        if (TA.cover & (1u << i)) {
            if (wm_paths[i] < 100)
                fprintf(stderr, "%s: path %d reached only %d times\n", TA.name, i, wm_paths[i]);
            FT_CHECK(wm_paths[i] >= 100);
        }
    FT_CHECK(wm_ncalls == 30000);
    wm_alias = 0;
    fprintf(stderr, "%s: %d aliased cases\n", TA.name, wm_ncalls);
}

void functest_Map_edge_move_nearer(void) {
    wm_modes = 0xFFu;
    wm_tweak = tweak;
    wm_alias = 0;
    wm_run(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])), 0, 60000);
    alias_sweep();
    wm_modes = 0;
    wm_tweak = 0;
}
