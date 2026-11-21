/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_edge_move (FUNCTIONAL C in src/main/game_800485E4.c; asm src: asm/us/main/nonmatchings/game_800485E4/Map_edge_move.s), a listed big stop (1,136 B):
 * the contact move of a position arg0 (halfwords x y z; a second record arg1 for the nearer-edge case) against the edges S+0xF0..0xFC from the working position S+0xC0..: the
 * distances e[0] (x), e[2] (z), e[1] (y); three probes, by the flag word arg2: x (bit 0x10: Map_wall_probe_side_x, else Map_wall_probe_step_x), z (0x20: Map_wall_probe_side_z, else Map_wall_probe_step_z),
 * y-ish (0x40: func_80050B68, else Map_wall_probe_step_y & arg2); with none set the move is Map_edge_move_nearer's, else the y, x or z move by the comparisons of |e|. The harness is wmtest.h
 * (literal images of every row, model == literal == C, collateral-store control, sweeps, the model-only control), the model of Map_edge_move_nearer is wm400.h. Every callee runs for
 * real: the production Map_edge_move_nearer (a listed big stop, FUNCTIONAL C with its own test), Map_wall_probe_step_x/z/y, Map_wall_probe_side_x, Map_wall_probe_side_z and func_80050B68, the setters (all C). Besides the sweeps with the two
 * records apart there are sweeps with arg1 == arg0 (the second record only goes to Map_edge_move_nearer): model == C. Paths (the model's path ids) the random cases must reach:
 * 0 z (z probe only, no third), 1 z (third, |e2| < |e1|), 2 y (third only), 3 y (z probe and third, |e2| >= |e1|), 4 x (x probe only), 5 x (x probe and third, |e0| < |e1|), 6 y
 * (x probe and third, |e0| >= |e1|), 7 y with the extra store (both probes, third, |e1| below both, arg2 bit 1 clear), 8 the same without the store, 9 x (both probes), 10 z
 * (both probes), 11 Map_edge_move_nearer. Hand mutations of the C this test fails are listed in the commit. */
#include "wm400.h"

s32 Map_edge_move(s16 *arg0, s16 *arg1, s32 arg2);

/* the callees' models, from their asm (Map_wall_probe_step_x.s etc.): the plain probes add a magnitude test (|S+0xD0| >= |e0|, |S+0xD4| >= |e2|, |S+0xD2| >= |e1|) to the flag test */
static s32 wm_808(const u8 *img, const s16 *e) {
    return wm_rs16(img, 0xD0) != 0 && wm_abs(wm_rs16(img, 0xD0)) >= wm_abs(e[0]) && !(wm_r8(img, 0xFF) & (e[0] > 0 ? 2 : 1));
}
static s32 wm_8bc(const u8 *img, const s16 *e) {
    return wm_rs16(img, 0xD4) != 0 && wm_abs(wm_rs16(img, 0xD4)) >= wm_abs(e[2]) && !(wm_r8(img, 0xFF) & (e[2] > 0 ? 8 : 4));
}
static s32 wm_970(const u8 *img, const s16 *e) {
    return wm_rs16(img, 0xD2) != 0 && wm_abs(wm_rs16(img, 0xD2)) >= wm_abs(e[1]) && !(wm_r8(img, 0xFF) & (e[1] > 0 ? 0x20 : 0x10));
}

static s32 model(u8 *img, s32 fl, int *trap, int *path) {
    s16 e[3], e4[3];
    s32 s2, s0, w, ax, ay, az, m;
    u16 v;

    (void)trap;
    v = wm_rs16(img, 0xD0) >= 0 ? wm_r16(img, 0xF0) : wm_r16(img, 0xF8);
    e[0] = (s16)(v - wm_r16(img, 0xC0));
    v = wm_rs16(img, 0xD4) >= 0 ? wm_r16(img, 0xF4) : wm_r16(img, 0xFC);
    e[2] = (s16)(v - wm_r16(img, 0xC4));
    v = (wm_rs16(img, 0xD2) >= 0 || (fl & 2)) ? wm_r16(img, 0xF2) : wm_r16(img, 0xFA);
    e[1] = (s16)(v - wm_r16(img, 0xC2));
    s2 = (fl & 0x10) ? wm_a24(img, e) : wm_808(img, e);
    s0 = (fl & 0x20) ? wm_a90(img, e) : wm_8bc(img, e);
    w = (fl & 0x40) ? (e[1] != 0) : (wm_970(img, e) & fl);
    ax = wm_abs(e[0]);
    ay = wm_abs(e[1]);
    az = wm_abs(e[2]);
    if (!s2 && !s0 && !w) {
        *path = 11;
        return wm_400(img, fl, e4, &m);
    }
    if (!s2) {
        if (s0 && !w) { /* the z move */
            *path = 0;
        } else if (s0 && az < ay) {
            *path = 1;
        } else {
            *path = s0 ? 3 : 2; /* the y move */
            wm_add16(img, WM_A0 + 2, e[1]);
            wm_w16(img, 0x102, (u16)-(u16)e[1]);
            return wm_bf4(img, e);
        }
        wm_add16(img, WM_A0 + 4, e[2]);
        wm_w16(img, 0x110, (u16)-(u16)e[2]);
        wm_bb4(img, e);
        return 0;
    }
    if (!s0) {
        if (w && !(ax < ay)) {
            *path = 6;
            wm_add16(img, WM_A0 + 2, e[1]);
            wm_w16(img, 0x102, (u16)-(u16)e[1]);
            return wm_bf4(img, e);
        }
        *path = w ? 5 : 4;
        wm_add16(img, WM_A0, e[0]);
        wm_w16(img, 0x10C, (u16)-(u16)e[0]);
        wm_b74(img, e);
        return 0;
    }
    if (w) {
        m = ax < az ? ax : az;
        if (ay < m) {
            wm_add16(img, WM_A0 + 2, e[1]);
            if (!(fl & 2))
                wm_w16(img, 0x102, (u16)-(u16)e[1]);
            *path = (fl & 2) ? 8 : 7;
            return wm_bf4(img, e);
        }
    }
    if (ax < az) {
        *path = 9;
        wm_add16(img, WM_A0, e[0]);
        wm_w16(img, 0x100, (u16)-(u16)e[0]);
        wm_w16(img, 0x10C, (u16)-(u16)e[0]);
        wm_b74(img, e);
        return 0;
    }
    *path = 10;
    wm_add16(img, WM_A0 + 4, e[2]);
    wm_w16(img, 0x104, (u16)-(u16)e[2]);
    wm_w16(img, 0x110, (u16)-(u16)e[2]);
    wm_bb4(img, e);
    return 0;
}

static s32 call(s16 *a0, s16 *a1, s32 m) {
    return Map_edge_move(a0, wm_alias ? a0 : a1, m);
}

/* random inputs: the probes' flag words and magnitudes around the distances the function computes, ties between the |e| (the comparisons are all strict), edges around the
 * working position */
static s32 iabs(s32 v) {
    return v < 0 ? -v : v;
}

static void tweak(WIn *in) {
    u32 r = wm_rng();
    s32 fl = in->mode;
    s32 c0 = (s16)in->c0, c2 = (s16)in->c2, c4 = (s16)in->c4;
    u16 *xe, *ze, *ye;
    s32 e0, e1, e2, k, lo;

    if (r % 6u == 0)
        return;
    in->d0 = (s16)((wm_rng() & 1u ? 1 : -1) * (s32)(wm_rng() % 300u + 1u));
    in->d2 = (s16)((wm_rng() % 5u == 0 ? 0 : (wm_rng() & 1u ? 1 : -1)) * (s32)(wm_rng() % 300u + 1u));
    in->d4 = (s16)((wm_rng() & 1u ? 1 : -1) * (s32)(wm_rng() % 300u + 1u));
    xe = in->d0 >= 0 ? &in->f0 : &in->f8;
    ze = in->d4 >= 0 ? &in->f4 : &in->fc;
    ye = (in->d2 >= 0 || (fl & 2)) ? &in->f2 : &in->fa;
    *xe = (u16)(c0 + (s32)(wm_rng() % 161u) - 80);
    *ze = (u16)(c4 + (s32)(wm_rng() % 161u) - 80);
    *ye = (u16)(c2 + (s32)(wm_rng() % 161u) - 80);
    e0 = (s16)(*xe - (u16)c0);
    e2 = (s16)(*ze - (u16)c4);
    e1 = (s16)(*ye - (u16)c2);
    k = (s32)(wm_rng() % 8u);
    if (k == 1) /* |e2| == |e0| */
        *ze = (u16)(c4 + (wm_rng() & 1u ? e0 : -e0));
    else if (k == 2) /* |e1| == |e0| */
        *ye = (u16)(c2 + (wm_rng() & 1u ? e0 : -e0));
    else if (k == 3) /* |e1| == |e2| */
        *ye = (u16)(c2 + (wm_rng() & 1u ? e2 : -e2));
    else if (k == 4) { /* |e1| at or one below the smaller of |e0|, |e2| */
        lo = iabs(e0) < iabs(e2) ? iabs(e0) : iabs(e2);
        *ye = (u16)(c2 + (wm_rng() & 1u ? 1 : -1) * (lo - (s32)(wm_rng() & 1u)));
    }
    e0 = (s16)(*xe - (u16)c0);
    e2 = (s16)(*ze - (u16)c4);
    e1 = (s16)(*ye - (u16)c2);
    /* the plain probes pass when |D| >= |e|: magnitudes at, around or above the distance (the sign of D stays: it picked the edge) */
    if (wm_rng() & 1u)
        in->d0 = (s16)(in->d0 >= 0 ? iabs(e0) + (s32)(wm_rng() % 3u) - 1 : -(iabs(e0) + (s32)(wm_rng() % 3u) + 1));
    if (wm_rng() & 1u)
        in->d4 = (s16)(in->d4 >= 0 ? iabs(e2) + (s32)(wm_rng() % 3u) - 1 : -(iabs(e2) + (s32)(wm_rng() % 3u) + 1));
    if (wm_rng() % 3u != 0 && in->d2 != 0)
        in->d2 = (s16)(in->d2 >= 0 ? iabs(e1) + (s32)(wm_rng() % 3u) - 1 : -(iabs(e1) + (s32)(wm_rng() % 3u) + 1));
}

static const WTest T = {"Map_edge_move", call, model, 1, 0xF44Cu, 0xFFFu, 0};
static const WTest TA = {"Map_edge_move (aliased)", call, model, 1, 0xA1A6u, 0x800u, 0};

/* Rows: IN(arg2, a x y z, b x y z, D0 D2 D4, FF, F0 F2 F4 F8 FA FC, C0 C2 C4), the result, the changes. a is (10, 20, 30), b (1, 2, 3), the working position S+0xC0.. (100, 50, 200).
 * With D0, D4 >= 0 the edges are F0 and F4 (e0 = F0 - 100, e2 = F4 - 200), with D0, D4 < 0 F8 and FC; e1 = F2 - 50 (D2 >= 0 or arg2 bit 1) or FA - 50. */
#define PB 10, 20, 30, 1, 2, 3
#define CW 100, 50, 200
#define IN2(...) IN(__VA_ARGS__)
static const WFix fixtures[] = {
    /* 0: no probe passes (D0 = D2 = 0, D4 = 0): Map_edge_move_nearer(a, b, 0): a x 10: F0 130 (120 away) against F8 60 (50): F8, e0 = 50; z 30: F4 250 against FC 170 (140): FC, e2 = 140; y 20:
     * F2 80 (60 away) against FA 20 (0): FA, e1 = 0. |e0| = 50 < 140, FF 0: the x move: a x 60, b x 51, FF = 1 */
    {IN2(0, PB, 0, 0, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 60), CB(0, 51), CF(1)}},
    /* 1: z probe only (arg2 0: Map_wall_probe_step_z: D4 100 >= |e2| 50, F4 250 - 200): no third (D2 0): the z move: a z 80, S+0x110 = -50, FF = 4 (BB4) */
    {IN2(0, PB, 0, 0, 100, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(2, 80), CS(0x110, 0xFFCE), CF(4)}},
    /* 2: arg2 0x40 (third = e1 != 0), e1 = F2 130 - 50 = 80, |e2| 50 < 80: the z move as row 1 */
    {IN2(0x40, PB, 0, 0, 100, 0, 130, 130, 250, 60, 20, 170, CW), 0, {CA(2, 80), CS(0x110, 0xFFCE), CF(4)}},
    /* 3: e1 = 30 <= |e2| 50: the y move: a y 50, S+0x102 = -30, BF4: e1 > 0 -> FF 0x10, result 0 */
    {IN2(0x40, PB, 0, 0, 100, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(1, 50), CS(0x102, 0xFFE2), CF(0x10)}},
    /* 4: e1 = 50 = |e2| (a tie is not below): the y move: a y 70, S+0x102 = -50 */
    {IN2(0x40, PB, 0, 0, 100, 0, 130, 100, 250, 60, 20, 170, CW), 0, {CA(1, 70), CS(0x102, 0xFFCE), CF(0x10)}},
    /* 5: third only (z probe: D4 0 false): e1 = 30: the y move as row 3 */
    {IN2(0x40, PB, 0, 0, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(1, 50), CS(0x102, 0xFFE2), CF(0x10)}},
    /* 6: D2 -1 (FA 20): e1 = -30: a y 0xFFF6 (-10), S+0x102 = 30, BF4: not above 0 -> FF 0x20, result 1 */
    {IN2(0x40, PB, 0, -1, 0, 0, 130, 80, 250, 60, 20, 170, CW), 1, {CA(1, 0xFFF6), CS(0x102, 30), CF(0x20)}},
    /* 7: x probe only (arg2 0: Map_wall_probe_step_x: D0 100 >= |e0| 30, FF 0), no third: D0 >= 0 so F0: e0 = 30: the x move: a x 40, S+0x10C = -30, FF = 1 (B74) */
    {IN2(0, PB, 100, 0, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 40), CS(0x10C, 0xFFE2), CF(1)}},
    /* 8: D0 -100: F8 60, e0 = -40, |D0| >= 40: the x move: a x -30, S+0x10C = 40, FF = 2 */
    {IN2(0, PB, -100, 0, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 0xFFE2), CS(0x10C, 40), CF(2)}},
    /* 9: x probe and third, |e0| 30 < |e1| 80: the x move of row 7 */
    {IN2(0x40, PB, 100, 0, 0, 0, 130, 130, 250, 60, 20, 170, CW), 0, {CA(0, 40), CS(0x10C, 0xFFE2), CF(1)}},
    /* 10: |e1| 30 = |e0| (not above): the y move: a y 50, S+0x102 = -30, FF 0x10 */
    {IN2(0x40, PB, 100, 0, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(1, 50), CS(0x102, 0xFFE2), CF(0x10)}},
    /* 11: both probes (Map_wall_probe_step_x and Map_wall_probe_step_z pass), third (arg2 0x40), e1 = 10 < min(|e0| 30, |e2| 50), arg2 bit 1 clear: a y 30, S+0x102 = -10, FF 0x10, result 0 */
    {IN2(0x40, PB, 100, 0, 100, 0, 130, 60, 250, 60, 20, 170, CW), 0, {CA(1, 30), CS(0x102, 0xFFF6), CF(0x10)}},
    /* 12: arg2 0x42: bit 1 set: no S+0x102 store */
    {IN2(0x42, PB, 100, 0, 100, 0, 130, 60, 250, 60, 20, 170, CW), 0, {CA(1, 30), CF(0x10)}},
    /* 13: arg2 0x42 with D2 -1: e1 still from F2 (bit 1): the same */
    {IN2(0x42, PB, 100, -1, 100, 0, 130, 60, 250, 60, 20, 170, CW), 0, {CA(1, 30), CF(0x10)}},
    /* 14: both probes, no third (D2 0): |e0| 30 < |e2| 50: the x move with S+0x100: a x 40, S+0x100 = -30, S+0x10C = -30, FF = 1 */
    {IN2(0, PB, 100, 0, 100, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 40), CS(0x100, 0xFFE2), CS(0x10C, 0xFFE2), CF(1)}},
    /* 15: e2 = 20 (F4 220): the z move with S+0x104: a z 50, S+0x104 = -20, S+0x110 = -20, FF = 4 */
    {IN2(0, PB, 100, 0, 100, 0, 130, 80, 220, 60, 20, 170, CW), 0, {CA(2, 50), CS(0x104, 0xFFEC), CS(0x110, 0xFFEC), CF(4)}},
    /* 16: |e2| = |e0| = 30 (F4 230): not below: the z move: a z 60, S+0x104 = S+0x110 = -30 */
    {IN2(0, PB, 100, 0, 100, 0, 130, 80, 230, 60, 20, 170, CW), 0, {CA(2, 60), CS(0x104, 0xFFE2), CS(0x110, 0xFFE2), CF(4)}},
    /* 17: third with |e1| 30 = min 30: not below: |e0| 30 < |e2| 50: the x move (S+0x100, S+0x10C) */
    {IN2(0x40, PB, 100, 0, 100, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 40), CS(0x100, 0xFFE2), CS(0x10C, 0xFFE2), CF(1)}},
    /* 18: D0 -100, D4 -100: e0 = 60 - 100 = -40, e2 = 170 - 200 = -30: |e0| not below |e2|: the z move: a z 0, S+0x104 = 30, S+0x110 = 30, FF = 8 */
    {IN2(0, PB, -100, 0, -100, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(2, 0), CS(0x104, 30), CS(0x110, 30), CF(8)}},
    /* 19: arg2 0x30: the plain-probe magnitude test is gone (Map_wall_probe_side_x, Map_wall_probe_side_z): D0 5, D4 5 pass, x move as row 14: a x 40, S+0x100, S+0x10C = -30, FF = 1 */
    {IN2(0x30, PB, 5, 0, 5, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 40), CS(0x100, 0xFFE2), CS(0x10C, 0xFFE2), CF(1)}},
    /* 20: arg2 1: the third is Map_wall_probe_step_y & arg2: D2 100 >= |e1| 30, FF & 0x20 clear -> 1 & 1: the y move (only the third): a y 50, S+0x102 = -30, FF 0x10 */
    {IN2(1, PB, 0, 100, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(1, 50), CS(0x102, 0xFFE2), CF(0x10)}},
    /* 21: arg2 2: 1 & 2 = 0: no third: Map_edge_move_nearer(a, b, 2): e0 = 50, e2 = 140, e1 = F2 80 - 20 = 60 (bit 1): the x move: a x 60, b x 51, FF = 1 */
    {IN2(2, PB, 0, 100, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 60), CB(0, 51), CF(1)}},
    /* 22: arg2 0x80: the high bit does nothing: row 0's result */
    {IN2(0x80, PB, 0, 0, 0, 0, 130, 80, 250, 60, 20, 170, CW), 0, {CA(0, 60), CB(0, 51), CF(1)}},
    /* 23: Map_edge_move_nearer with arg2 1 (D2 0: the third 0): e1' = FA 35 - 20 = 15 (nearer than F2), min(50, 140) = 50: its y move: a y 35, b y 17, S+0x102 = -15, FF 0x10, result 0 */
    {IN2(1, PB, 0, 0, 0, 0, 130, 80, 250, 60, 35, 170, CW), 0, {CA(1, 35), CB(1, 17), CS(0x102, 0xFFF1), CF(0x10)}},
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
    if (wm_paths[11] < 100)
        fprintf(stderr, "%s: path 11 reached only %d times\n", TA.name, wm_paths[11]);
    FT_CHECK(wm_paths[11] >= 100);
    FT_CHECK(wm_ncalls == 30000);
    wm_alias = 0;
    fprintf(stderr, "%s: %d aliased cases\n", TA.name, wm_ncalls);
}

void functest_Map_edge_move(void) {
    wm_modes = 0xFFu;
    wm_tweak = tweak;
    wm_alias = 0;
    wm_run(&T, fixtures, (int)(sizeof(fixtures) / sizeof(fixtures[0])), 0, 80000);
    alias_sweep();
    wm_modes = 0;
    wm_tweak = 0;
}
