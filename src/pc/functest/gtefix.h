/* DATA-OK: test fixture helpers, no game data. */
/* The GTE part of a functest fixture: all 64 registers seeded (control 32..63 after data 0..31), snapshotted around the model and the C, and compared with an
 * expectation built from the callees' documented effects: the seeded state with the listed registers replaced. Shared by the tests of functions whose callees
 * (ApplyMatrixLV, SquareRoot0) leave marks in RT, IR, MAC, FLAG and LZCS / LZCR. */
#ifndef GTEFIX_H
#define GTEFIX_H

#include "common.h"
#include "psyq/libgte.h"
#include "gte_state.h"
#include "functest.h"

#include <stdio.h>
#include <string.h>

/* ---- the GTE: all 64 registers seeded, snapshotted and compared ----
 * The callees leave their marks: RotMatrixYXZ none; Math_rotate_point_about_pivot -> ApplyMatrixLV loads RT with the matrix and runs two MVMVAs on d = a - c, whose components are
 * multiples of 0x8000 ((x0 + x1) << 15, 0, (z0 + z1) << 15: the low 15 bits are 0), so the second pass has IR = 0 and leaves IR1..IR3 = 0, MAC1..MAC3 = 0, FLAG = 0 (and
 * IRGB / ORGB, derived from IR, 0); Math_horizontal_distance -> SquareRoot0 loads LZCS with dx * dx + dz * dz (and LZCR follows). Nothing else changes, on a hit, a miss or any other
 * path: the function has no early return before ApplyMatrixLV. The expectation is built from these facts (psx-spx MVMVA / LZCS), not from the code under test. */
enum { G_IR1 = 9, G_MAC1 = 25, G_LZCS = 30, G_LZCR = 31, G_RT = 32, G_FLAG = 63 };
static u32 gte_init[64];
static u32 gte_st = 0x9A5E0001u;
static inline u32 gte_rng(void) {
    gte_st ^= gte_st << 13;
    gte_st ^= gte_st >> 17;
    gte_st ^= gte_st << 5;
    return gte_st;
}
/* every register gets a pseudo-random value through the register-write path; what reads back is the initial state (set again and read again, the same) */
static inline void gte_seed(u32 tag) {
    u32 raw[64], again[64];
    int k;

    gte_st = 0x9A5E0001u ^ (tag * 0x9E3779B1u);
    for (k = 0; k < 64; k++)
        raw[k] = gte_rng();
    pc_gte_set_regs(raw);
    pc_gte_get_regs(gte_init);
    pc_gte_set_regs(gte_init);
    pc_gte_get_regs(again);
    FT_CHECK(memcmp(gte_init, again, sizeof(again)) == 0);
}
/* the leading-sign-bit count LZCR reports for LZCS = x */
static inline u32 lzcr_of(s32 x) {
    u32 n = 0;
    int i, sign = x < 0;

    for (i = 31; i >= 0 && (((u32)x >> i) & 1u) == (u32)sign; i--)
        n++;
    return n;
}
/* the state after the call: the seeded one with RT = rt, IR = MAC = FLAG = 0, and LZCS = lzcs (LZCR with it) when the call reached SquareRoot0 */
static inline void gte_spec(const u32 *init, const u32 rt[5], int hit, s32 lzcs, u32 *out) {
    int k;

    memcpy(out, init, 64 * sizeof(u32));
    for (k = 0; k < 5; k++)
        out[G_RT + k] = rt[k];
    for (k = 0; k < 3; k++) {
        out[G_IR1 + k] = 0;
        out[G_MAC1 + k] = 0;
    }
    out[28] = 0; /* IRGB, ORGB: derived from IR = 0 */
    out[29] = 0;
    out[G_FLAG] = 0;
    if (hit) {
        out[G_LZCS] = (u32)lzcs;
        out[G_LZCR] = lzcr_of(lzcs);
    }
}
static inline const char *gte_diff(const u32 *a, const u32 *b) {
    static char buf[80];
    int k;

    for (k = 0; k < 64; k++)
        if (a[k] != b[k]) {
            snprintf(buf, sizeof(buf), "GTE register %d (0x%08X vs 0x%08X)", k, a[k], b[k]);
            return buf;
        }
    return NULL;
}
static inline void rt_of_matrix(const MATRIX *m, u32 rt[5]) {
    rt[0] = (u32)(u16)m->m[0][0] | ((u32)(u16)m->m[0][1] << 16);
    rt[1] = (u32)(u16)m->m[0][2] | ((u32)(u16)m->m[1][0] << 16);
    rt[2] = (u32)(u16)m->m[1][1] | ((u32)(u16)m->m[1][2] << 16);
    rt[3] = (u32)(u16)m->m[2][0] | ((u32)(u16)m->m[2][1] << 16);
    rt[4] = (u32)(s32)m->m[2][2];
}

#endif
