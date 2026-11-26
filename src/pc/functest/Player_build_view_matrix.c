/* DATA-OK: synthetic angles and positions in ps1ram; the expectations are worked out by hand from the asm or through the GTE library. */
/* Test of main `Player_build_view_matrix` (src/main/game_8003545C.c, MATCHING; named in m7-mainname33 r1, was `func_800355F0`), written for m7-mainname33 r1,
 * where its closing 32-byte copy `*(Words32 *)out = *(Words32 *)&view` became the plain `*out = view` (the same eight lw/sw pairs).
 * The asm: o = slot * 0x5F4; the SVECTOR (vx = -pitch & 0xFFF, vy = (lhu D_800B5206[o] + lhu D_800B52C6[o] + 0x800) & 0xFFF, vz = 0)
 * goes to RotMatrixYXZ, TransposeMatrix copies its result into the second matrix; the VECTOR (-lh D_800B51C4[o], 0x96 - lh
 * D_800B51C6[o], -lh D_800B51C8[o]) goes through ApplyMatrixLV(view, v, &view.t); then the whole 32-byte view (m and t) is copied
 * to `out`, which is returned. Checked: (1) by hand, the identity (yaw sum 0x800, pitch 0) and the half turn (yaw sum 0), where
 * t is the negated offset or x, 0x96 - y, z exactly; (2) for both player slots and edge / random inputs, against the same library
 * calls on the asm's arguments: the nine m entries and three t words, the returned pointer, and the bytes around `out` untouched.
 * The real libgte reads the quarter-wave table D_80092348, which is zero in the test's RAM: the test writes the formula
 * 4096 * sin(2 pi i / 4096) there and restores it. A copy of 16 bytes, a lost 0x800, a lost negation, a +0x96 or the wrong slot stride each fail. */
#include "functest.h"
#include "common.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <math.h>
#include <string.h>

MATRIX *Player_build_view_matrix(MATRIX *out, s32 player_slot, s32 pitch);

#define YAW_A_OFF 0x000B5206u /* D_800B5206: the yaw halfword +0x56 of player record 0 */
#define YAW_B_OFF 0x000B52C6u /* D_800B52C6: the turn halfword +0x116 */
#define POS_OFF 0x000B51C4u   /* D_800B51C4 / C6 / C8: the position halfwords x, y, z */
#define STRIDE 0x5F4u

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

static void put_h(u32 off, s32 v) {
    s16 h = (s16)v;
    memcpy(ps1ram + off, &h, 2);
}

static void set_slot(s32 slot, s32 yaw_a, s32 yaw_b, s32 x, s32 y, s32 z) {
    u32 o = (u32)slot * STRIDE;
    put_h(YAW_A_OFF + o, yaw_a);
    put_h(YAW_B_OFF + o, yaw_b);
    put_h(POS_OFF + o, x);
    put_h(POS_OFF + 2 + o, y);
    put_h(POS_OFF + 4 + o, z);
}

/* the asm's sequence on its own arguments, through the same library routines */
static void model(MATRIX *want, s32 yaw_a, s32 yaw_b, s32 x, s32 y, s32 z, s32 pitch) {
    SVECTOR ang;
    MATRIX rot;
    VECTOR v, t;
    ang.vx = (s16)(-pitch & 0xFFF);
    ang.vy = (s16)((((u32)(u16)yaw_a + (u32)(u16)yaw_b + 0x800) & 0xFFF));
    ang.vz = 0;
    ang.pad = 0;
    RotMatrixYXZ(&ang, &rot);
    TransposeMatrix(&rot, want);
    v.vx = -(s32)(s16)x;
    v.vy = 0x96 - (s32)(s16)y;
    v.vz = -(s32)(s16)z;
    v.pad = 0;
    ApplyMatrixLV(want, &v, &t); /* the asm hands &view.t[0]: the three words land there */
    want->t[0] = t.vx;
    want->t[1] = t.vy;
    want->t[2] = t.vz;
}

static int same(const MATRIX *a, const MATRIX *b) {
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++)
            if (a->m[i][j] != b->m[i][j]) return 0;
        if (a->t[i] != b->t[i]) return 0;
    }
    return 1;
}

/* calls the game function with `out` in the middle of a sentinel buffer; checks the return and the bytes around it */
static void run(MATRIX *got, s32 slot, s32 pitch) {
    static u8 buf[sizeof(MATRIX) + 32];
    MATRIX *out = (MATRIX *)(void *)(buf + 16);
    unsigned i;
    memset(buf, 0xA5, sizeof(buf));
    FT_CHECK(Player_build_view_matrix(out, slot, pitch) == out);
    for (i = 0; i < 16; i++) FT_CHECK(buf[i] == 0xA5 && buf[16 + sizeof(MATRIX) + i] == 0xA5);
    memcpy(got, out, sizeof(MATRIX));
}

static u32 rng_state = 0x355F0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

void functest_Player_build_view_matrix(void) {
    static const s32 edge[] = {0, 1, -1, 0x7FF, 0x800, 0x801, 0xFFF, 0x1000, 0x7FFF, -0x8000, 0x1234, -0x1235};
    static s16 old_table[1025];
    MATRIX got, want;
    unsigned i, j, k, cases = 0;
    s32 slot;

    memcpy(old_table, D_80092348, sizeof(old_table));
    for (i = 0; i < 1025; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));

    /* (1a) by hand: yaw sum 0x800 (vy = 0) and pitch 0: the identity, so t = (-x, 0x96 - y, -z) */
    set_slot(0, 0x400, 0x400, 0x123, -0x45, 0x678);
    set_slot(1, 0x7FF, 0x1, -0x200, 0x300, -0x10);
    run(&got, 0, 0);
    FT_CHECK(got.m[0][0] == 0x1000 && got.m[1][1] == 0x1000 && got.m[2][2] == 0x1000);
    FT_CHECK(got.m[0][1] == 0 && got.m[0][2] == 0 && got.m[1][0] == 0 && got.m[1][2] == 0 && got.m[2][0] == 0 && got.m[2][1] == 0);
    FT_CHECK(got.t[0] == -0x123 && got.t[1] == 0x96 + 0x45 && got.t[2] == -0x678);
    /* (1b) slot 1 reads its own record, 0x5F4 further on */
    run(&got, 1, 0);
    FT_CHECK(got.m[0][0] == 0x1000 && got.m[2][2] == 0x1000);
    FT_CHECK(got.t[0] == 0x200 && got.t[1] == 0x96 - 0x300 && got.t[2] == 0x10);
    /* (1c) by hand: yaw sum 0 (vy = 0x800, the half turn) and pitch 0: m = diag(-1, 1, -1), so t = (x, 0x96 - y, z) */
    set_slot(0, 0, 0, 0x123, -0x45, 0x678);
    run(&got, 0, 0);
    FT_CHECK(got.m[0][0] == -0x1000 && got.m[1][1] == 0x1000 && got.m[2][2] == -0x1000);
    FT_CHECK(got.t[0] == 0x123 && got.t[1] == 0x96 + 0x45 && got.t[2] == 0x678);

    /* (2) both slots, edge and random inputs, against the library sequence on the asm's arguments */
    for (slot = 0; slot < 2; slot++) {
        for (i = 0; i < sizeof(edge) / sizeof(edge[0]); i++) {
            for (j = 0; j < sizeof(edge) / sizeof(edge[0]); j++) {
                for (k = 0; k < 4; k++) {
                    s32 ya = edge[i], yb = edge[j];
                    s32 x = (s32)(s16)rng(), y = (s32)(s16)rng(), z = (s32)(s16)rng();
                    s32 pitch = k == 0 ? edge[(i + j) % (sizeof(edge) / sizeof(edge[0]))] : (s32)rng();
                    set_slot(slot, ya, yb, x, y, z);
                    set_slot(1 - slot, ~ya, ~yb, ~x, ~y, ~z); /* the other record differs in every input */
                    model(&want, ya, yb, x, y, z, pitch);
                    run(&got, slot, pitch);
                    FT_CHECK(same(&got, &want));
                    cases++;
                }
            }
        }
    }
    FT_CHECK(cases == 2 * 12 * 12 * 4);
    memcpy(D_80092348, old_table, sizeof(old_table));
}
