/* DATA-OK: test model, not game data (scratchpad offsets and synthetic values only). */
/* The asm model of Map_part_collide (src/pc/functest/Map_part_collide.c): a register-level reading of the asm in goto form, written from the asm listing label by label (the labels
 * in the comments are the asm's), not from the C in src/main/collide_moji_hud.c. The registers keep the asm's names (t0..t9, s0..s3, a0..a3, v0, v1); the delay slots are
 * written where they matter (a slot that changes a register the target reads); every `div` is a guard: a zero divisor or INT_MIN / -1 is a trap (`break`), the sweeps skip
 * those cases; a `mult` is the low 32 bits. The five callees run for real (the production C: the model puts its image into the scratchpad and `ps1ram`, calls the callee,
 * reads the memory back; the callees have their own tests: Map_edge_move.c, Map_wall_resolve_yz.c, Map_wall_resolve_xy.c, Map_wall_resolve_diagonal.c, Map_wall_resolve_corner.c). The memory the model
 * reads and writes is the test's image (BD_LEN bytes: the box area in `ps1ram`, the scratchpad window), through the accessors below. */
#ifndef BDMODEL_H
#define BDMODEL_H

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

#define BD_AREA 0x000C4120u
#define BD_BOX (BD_AREA + 0x10u)
#define BD_AREA_LEN 0x30u
#define BD_SP_LO 0xB0u
#define BD_SP_LEN 0x90u
#define BD_LEN (BD_AREA_LEN + BD_SP_LEN)

/* the path ids: every branch of the asm the random cases must reach */
#define BD_PATHS(X)                                                                                                                                         \
    X(R_LOW) X(R_HIGH)                                                                                                                                      \
    X(T0_IN) X(T0_LOW) X(T0_HIGH)                                                                                                                           \
    X(T1_FAST) X(T1_CALL) X(T2_CALL) X(T3_FAST_D2) X(T3_FAST_F6) X(T3_CALL0) X(T3_CALL1) X(T15)                                                              \
    X(W4_0) X(W4_1) X(W6_0) X(W6_1) X(W1C_0) X(W1C_1) X(W1C_2) X(W1C_3)                                                                                      \
    X(DW33_F8BC) X(DW33_FBE8) X(DW33_FF14A) X(DW33_FF14B) X(DW33_TIE)                                                                                       \
    X(DW49_F8BC) X(DW49_FBE8) X(DW49_FF14A) X(DW49_FF14B) X(DW49_TIE)                                                                                       \
    X(DW65_F8BC) X(DW65_FBE8) X(DW65_FF14A) X(DW65_FF14B) X(DW65_TIE)                                                                                       \
    X(DW81_F8BC) X(DW81_FBE8) X(DW81_FF14A) X(DW81_FF14B) X(DW81_TIE)                                                                                       \
    X(T35_FAST) X(FF14_M0) X(FF14_M1) X(FF14_M2) X(FF14_M3)                                                                                     \
    X(C144_ZERO) X(C144_D2NEG) X(C144_D2POS) X(E17C_ZERO) X(E17C_D2NEG) X(E17C_D2POS) X(C0C8_ZERO) X(C0C8_D2NEG) X(C0C8_D2POS)                                \
    X(S8_STEP) X(S9_STEP) X(S10_STEP) X(S11_STEP) X(STEP_FAIL) X(STEP_OK)                                                                                   \
    X(S8_CLAMP) X(S8_NOCLAMP) X(S8_Q3POS) X(S8_Q3NEG) X(S9_CLAMP) X(S9_NOCLAMP) X(S9_Q3POS) X(S9_Q3NEG)                                                      \
    X(S10_CLAMP) X(S10_NOCLAMP) X(S10_Q3POS) X(S10_Q3NEG) X(S11_CLAMP) X(S11_NOCLAMP) X(S11_Q3POS) X(S11_Q3NEG)                                              \
    X(S12_F4) X(S12_FC) X(S12_F4_CLAMP) X(S12_F4_NOCLAMP) X(S12_FC_CLAMP) X(S12_FC_NOCLAMP) X(S12_F4_NPOS) X(S12_F4_NNEG) X(S12_FC_NPOS) X(S12_FC_NNEG)       \
    X(S13_F8) X(S13_F0) X(S13_F8_CLAMP) X(S13_F8_NOCLAMP) X(S13_F0_CLAMP) X(S13_F0_NOCLAMP) X(S13_F8_NPOS) X(S13_F8_NNEG) X(S13_F0_NPOS) X(S13_F0_NNEG)     \
    X(S14_SEL0) X(S14_SEL1) X(S14_SEL2) X(S14_SEL3) X(S14_N0POS) X(S14_N0NEG) X(S14_N1POS) X(S14_N1NEG) X(S14_N2POS) X(S14_N2NEG) X(S14_N3POS) X(S14_N3NEG) \
    X(RAMP16) X(RAMP17) X(RAMP18) X(RAMP19) X(RAMP_CAP) X(RAMP_NOCAP) X(RAMP_OK) X(RAMP_FAIL_LOW) X(RAMP_FAIL_HIGH)                                          \
    X(D18_STEP) X(D19_STEP) X(D1A_STEP) X(D1B_STEP) X(D25_STEP) X(D35_STEP) X(D45_STEP) X(D55_STEP)         \
    X(D0_LIM_A0) X(D0_LIM_KEEP) X(D1_LIM_A0) X(D1_LIM_KEEP) X(D2_LIM_A0) X(D2_LIM_KEEP) X(D3_LIM_A0) X(D3_LIM_KEEP)                                          \
    X(D4_LIM_A0) X(D4_LIM_KEEP) X(D5_LIM_A0) X(D5_LIM_KEEP) X(D6_LIM_A0) X(D6_LIM_KEEP) X(D7_LIM_A0) X(D7_LIM_KEEP)                                          \
    X(D_SKIP0) X(D_SKIP1) X(D_SKIP2) X(D_SKIP3)                                                                                                             \
    X(D0_Q2POS) X(D0_Q2NEG) X(D0_Q3POS) X(D0_Q3NEG) X(D1_Q2POS) X(D1_Q2NEG) X(D1_Q3POS) X(D1_Q3NEG)                                                         \
    X(D2_Q2POS) X(D2_Q2NEG) X(D2_Q3POS) X(D2_Q3NEG) X(D3_Q2POS) X(D3_Q2NEG) X(D3_Q3POS) X(D3_Q3NEG)                                                         \
    X(D4_Q2POS) X(D4_Q2NEG) X(D4_Q3POS) X(D4_Q3NEG) X(D5_Q2POS) X(D5_Q2NEG) X(D5_Q3POS) X(D5_Q3NEG)                                                         \
    X(D6_Q2POS) X(D6_Q2NEG) X(D6_Q3POS) X(D6_Q3NEG) X(D7_Q2POS) X(D7_Q2NEG) X(D7_Q3POS) X(D7_Q3NEG)                                                         \
    X(FIN_LOW) X(FIN_HIGH) X(FIN_NEAR) X(FIN_CALL_ZERO) X(FIN_CALL_NZ) X(FIN_D2NEG) X(FIN_D2POS)                              \
    X(FIN_F6SET) X(FIN_FAR) X(FIN_LIM)                                                                                                                      \
    X(BIG_TYPE) X(DEAD_TYPE) X(S14_UNREACH)

#define BD_X_ID(n) P_##n,
#define BD_X_NAME(n) #n,
enum { BD_PATHS(BD_X_ID) BD_NPATHS };
static const char *const bd_pnames[] = {BD_PATHS(BD_X_NAME)};

static int bd_paths[BD_NPATHS];
static int bd_model_broken; /* control: the shared tail of the model clears S+0x106..0x10A to a wrong value */

#define P(n) (bd_paths[P_##n]++)
#define PI(n) (bd_paths[n]++)

/* image access: an address is a ps1ram offset (>= 0x1000) in the area, else a scratchpad address in the window */
static u32 bd_idx(u32 a) {
    return a >= 0x1000u ? a - BD_AREA : BD_AREA_LEN + (a - BD_SP_LO);
}
static u16 bd_r16(const u8 *img, u32 a) {
    u16 v;

    memcpy(&v, img + bd_idx(a), 2);
    return v;
}
static s16 bd_rs16(const u8 *img, u32 a) {
    return (s16)bd_r16(img, a);
}
static void bd_w16(u8 *img, u32 a, u16 v) {
    memcpy(img + bd_idx(a), &v, 2);
}
static u8 bd_r8(const u8 *img, u32 a) {
    return img[bd_idx(a)];
}

static void bd_load(const u8 *img) {
    memcpy(ps1ram + BD_AREA, img, BD_AREA_LEN);
    memcpy(g_scratch + BD_SP_LO, img + BD_AREA_LEN, BD_SP_LEN);
}
static void bd_read(u8 *img) {
    memcpy(img, ps1ram + BD_AREA, BD_AREA_LEN);
    memcpy(img + BD_AREA_LEN, g_scratch + BD_SP_LO, BD_SP_LEN);
}

s32 Map_edge_move(s16 *pos, s16 *pos2, s32 flags);
s32 Map_wall_resolve_yz(s16 *pos, s16 *dst, s32 edge_sel);
s32 Map_wall_resolve_xy(s16 *pos, s16 *dst, s32 edge_sel);
s32 Map_wall_resolve_diagonal(s16 *pos, s32 mode);
s32 Map_wall_resolve_corner(s16 *pos, s32 mode);

enum { BF_F44C, BF_F8BC, BF_FBE8, BF_FF14, BF_501E8 };

/* a jal of the asm: the callee runs on the model's image (a0 = S+0xC0, a1 = S+0xC8) */
static s32 bd_callee(u8 *img, int fn, s32 a2) {
    s32 r = 0;

    bd_load(img);
    switch (fn) {
    case BF_F44C:
        r = Map_edge_move((s16 *)(g_scratch + 0xC0), (s16 *)(g_scratch + 0xC8), a2);
        break;
    case BF_F8BC:
        r = Map_wall_resolve_yz((s16 *)(g_scratch + 0xC0), (s16 *)(g_scratch + 0xC8), a2);
        break;
    case BF_FBE8:
        r = Map_wall_resolve_xy((s16 *)(g_scratch + 0xC0), (s16 *)(g_scratch + 0xC8), a2);
        break;
    case BF_FF14:
        r = Map_wall_resolve_diagonal((s16 *)(g_scratch + 0xC0), a2);
        break;
    default:
        r = Map_wall_resolve_corner((s16 *)(g_scratch + 0xC0), a2);
        break;
    }
    bd_read(img);
    return r;
}

/* the asm of Map_wall_resolve_diagonal breaks (break 7) on a zero denominator den = dx * dx + dz * dz (32-bit) and (break 6) on -2^31 / -1; the model reaches it through the real callee, so the
 * predicate is evaluated first, from the image, as Map_wall_resolve_diagonal.c's model does (an independent reading of the asm, not the C): the case is a trap of the model and is not run, and
 * the sanitized build never executes the C division (UBSan reports before the CPU traps) */
static int bd_ff14_trap(const u8 *img, s32 mode) {
    s32 dx, dz, t, den, n0, n2;

    if (mode < 0 || mode > 3)
        return 0;
    dx = (s32)bd_rs16(img, mode & 1 ? 0xF0 : 0xF8) - ((s32)bd_rs16(img, 0xC0) + ((mode & 1) ? 4 : -4));
    dz = (s32)bd_rs16(img, mode & 2 ? 0xFC : 0xF4) - ((s32)bd_rs16(img, 0xC4) + ((mode & 2) ? -4 : 4));
    t = (s32)((u32)dx * (u32)dz);
    den = (s32)((u32)dx * (u32)dx + (u32)dz * (u32)dz);
    n0 = (s32)((u32)t * (u32)dz);
    n2 = (s32)((u32)t * (u32)dx);
    return den == 0 || (den == -1 && (n0 == INT32_MIN || n2 == INT32_MIN));
}

#define LH(o) ((s32)bd_rs16(img, (o)))
#define LHU(o) ((s32)bd_r16(img, (o)))
#define LBS(o) ((s32)(s8)bd_r8(img, (o)))
#define LBU(o) ((s32)bd_r8(img, (o)))
#define SH(o, v) bd_w16(img, (o), (u16)(v))
#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))
#define DIVI(dst, n, d)                                                                                                                                     \
    do {                                                                                                                                                    \
        s32 n_ = (n), d_ = (d);                                                                                                                             \
        if (d_ == 0 || (d_ == -1 && n_ == INT32_MIN)) {                                                                                                     \
            *trap = 1;                                                                                                                                      \
            return 0;                                                                                                                                       \
        }                                                                                                                                                   \
        dst = n_ / d_;                                                                                                                                      \
    } while (0)

/* the asm's 8 diagonal-slope bodies, by the order of the jump table: D598 (0x18, 0x24), D6DC (0x25), D80C (0x19, 0x34), D9A8 (0x35), DB34 (0x1A, 0x44), DCC8 (0x45),
 * DDF8 (0x1B, 0x54), DF8C (0x55) */
#define BDD(k, what) (P_D0_##what + 2 * (k))
#define BDQ(k, what) (P_D0_##what + 4 * (k))

/* the four diagonal walls' decision (C170, C234, C2FC, C3D4: P1 = a * (x1 - x0), P2 = b * (z1 - z0), 32-bit products): returns the t9 the asm sets (4, 5: Map_wall_resolve_yz mode t9 - 4;
 * 6, 7: Map_wall_resolve_xy mode t9 - 6) or 0 for .L8004E17C. The operands as the asm builds them: C170 a = S126 + |D8|, b = |DC| - S128; C234 a = |D8| - S124, b = |DC| - S128;
 * C2FC a = S126 + |D8|, b = S12A + |DC|; C3D4 a = S126 + |D8|, b = |DC| - S128 */
static s32 bd_dwsel(u8 *img, s32 type, s32 t5, s32 t6, s32 t4, s32 t8) {
    s32 d8 = LH(0xD8), dc = LH(0xDC), v0, v1, a1, a0, fam = (type >> 4), r;
    s32 ad = d8 < 0 ? -d8 : d8;
    s32 cd = dc < 0 ? -dc : dc;

    switch (fam) {
    case 2: /* 0x21 0x22 */
        a1 = MUL(LH(0x126) + ad, t6 - t5);
        v1 = MUL(cd - LH(0x128), t8 - t4);
        break;
    case 3: /* 0x31 0x32 */
        a1 = MUL(ad - LH(0x124), t6 - t5);
        v1 = MUL(cd - LH(0x128), t8 - t4);
        break;
    case 4: /* 0x41 0x42 */
        a1 = MUL(LH(0x126) + ad, t6 - t5);
        v1 = MUL(LH(0x12A) + cd, t8 - t4);
        break;
    default: /* 0x51 0x52 */
        a1 = MUL(LH(0x126) + ad, t6 - t5);
        v1 = MUL(cd - LH(0x128), t8 - t4);
        break;
    }
    (void)a0;
    {
        /* the paths, per family: [F8BC, FBE8, FF14 with P2 < P1, FF14 with P1 < P2, tie] */
        int base = P_DW33_F8BC + (fam - 2) * 5;

        if (v1 < a1) {
            v0 = LBU(0xFF) & (fam == 3 || fam == 5 ? 2 : 1);
            if (v0 != 0) {
                PI(base + 0);
                return fam == 2 || fam == 3 ? 4 : 5;
            }
            PI(base + 2);
            return 0;
        }
        if (a1 < v1) {
            v0 = LBU(0xFF) & (fam == 2 || fam == 3 ? 8 : 4);
            if (v0 != 0) {
                PI(base + 1);
                r = fam == 2 ? 6 : fam == 3 ? 7 : fam == 4 ? 6 : 7;
                return r;
            }
            PI(base + 3);
            return 0;
        }
        PI(base + 4);
        return 0;
    }
}

static s32 bd_model(u8 *img, u32 type_in, int *trap) {
    s32 t0 = 0, t1 = 0, t2, t3, t4, t5, t6, t7, t8, t9, s0, s1 = 0, s3 = 0;
    s32 a0 = 0, a1 = 0, a2, a3, v0, v1, sp = 0;

    a2 = LH(0x12E);
    t5 = LH(BD_BOX + 0);
    t6 = LH(BD_BOX + 2);
    t4 = LH(BD_BOX + 4);
    t8 = LH(BD_BOX + 6);
    a3 = LH(BD_BOX + 8);
    t2 = LH(BD_BOX + 10);
    t7 = a3 - a2;
    v0 = LH(0x12C);
    s0 = t2 - v0;
    t3 = a3;
    t9 = (s32)(type_in & 0xFF);
    if (!(t9 < 0x56)) {
        P(BIG_TYPE);
        goto L_E2E0;
    }
    switch (t9) {
    case 0: case 32: case 48: case 64: case 80:
        goto L_BE5C;
    case 1:
        goto L_BE7C;
    case 2:
        goto L_BF10;
    case 3:
        goto L_BF60;
    case 4: case 5:
        goto L_C028;
    case 6: case 7:
        goto L_C07C;
    case 8:
        goto L_C50C;
    case 9:
        goto L_C684;
    case 10:
        goto L_C7FC;
    case 11:
        goto L_C974;
    case 12:
        goto L_CAEC;
    case 13:
        goto L_CD28;
    case 14:
        goto L_CF68;
    case 15:
        goto L_BFE8;
    case 16:
        goto L_D384;
    case 17:
        goto L_D3F4;
    case 18:
        goto L_D464;
    case 19:
        goto L_D4D4;
    case 24: case 36:
        goto L_D598;
    case 25: case 52:
        goto L_D80C;
    case 26: case 68:
        goto L_DB34;
    case 27: case 84:
        goto L_DDF8;
    case 28: case 29: case 30: case 31:
        goto L_C104;
    case 33: case 34:
        goto L_C170;
    case 35: case 51: case 67: case 83:
        goto L_C4B0;
    case 37:
        goto L_D6DC;
    case 49: case 50:
        goto L_C234;
    case 53:
        goto L_D9A8;
    case 65: case 66:
        goto L_C2FC;
    case 69:
        goto L_DCC8;
    case 81: case 82:
        goto L_C3D4;
    case 85:
        goto L_DF8C;
    default: /* 20..23, 38..47, 54..63, 70..79 */
        P(DEAD_TYPE);
        goto L_E2E0;
    }

L_BE5C: /* type 0 (also 0x20, 0x30, 0x40, 0x50): inside the y range? */
    a0 = LH(0xC2);
    v1 = t7 < a0;
    if (v1 == 0) {
        P(T0_LOW);
        return 0;
    }
    v0 = a0 < s0;
    PI(v0 ? P_T0_IN : P_T0_HIGH);
    return v0;

L_BE7C: /* type 1 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); goto L_E2E0; }
    a0 = 0xF6;
    v0 = LBS(0xF6);
    SH(0xF2, t7);
    SH(0xFA, s0);
    s3 = 1; /* delay slot of the bnez */
    if (v0 != 0)
        goto L_BEF0;
    v0 = v1 - t7;
    v0 = v0 < 8;
    if (v0 == 0)
        goto L_BEF0;
    v0 = LBS(0xFF);
    if (v0 != 0)
        goto L_BEF0;
    v0 = 0x100;
    SH(0xC2, t7);
    SH(a0, v0); /* delay slot of the j */
    P(T1_FAST);
    goto L_E2C8;
L_BEF0:
    P(T1_CALL);
    v0 = bd_callee(img, BF_F44C, 1);
    goto L_C144;

L_BF10: /* type 2 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); goto L_E2E0; }
    s3 = 1;
    SH(0xF2, t7);
    SH(0xFA, s0);
    P(T2_CALL);
    v0 = bd_callee(img, BF_F44C, 0);
    goto L_C144;

L_BF60: /* type 3 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); v0 = s3; goto L_E2E4; }
    v0 = LH(0xD2);
    SH(0xF2, t7);
    SH(0xFA, s0);
    s3 = 1;
    if (v0 >= 0) {
        P(T3_FAST_D2);
        goto L_BFB4;
    }
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_BFC4;
    P(T3_FAST_F6);
L_BFB4:
    SH(0xC2, t7);
    v0 = 0x100;
    goto L_C160;
L_BFC4:
    v0 = bd_callee(img, BF_F44C, 3);
    if (v0 == 0) {
        P(T3_CALL0);
        v0 = s3;
        goto L_E2E4;
    }
    P(T3_CALL1);
    goto L_E2C8;

L_BFE8: /* type 15 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); v0 = s3; goto L_E2E4; }
    SH(0xF2, t7);
    SH(0xFA, s0);
    SH(0xC2, s0);
    s3 = 1;
    P(T15);
    goto L_E2C8;

L_C028: /* types 4, 5 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); v0 = s3; goto L_E2E4; }
    s3 = 1;
    SH(0xF2, t7);
    SH(0xFA, s0);
L_C05C:
    PI(t9 == 4 ? P_W4_0 : P_W4_1);
    v0 = bd_callee(img, BF_F8BC, t9 - 4);
    goto L_C0C8;

L_C07C: /* types 6, 7 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); v0 = s3; goto L_E2E4; }
    s3 = 1;
    SH(0xF2, t7);
    SH(0xFA, s0);
L_C0B4:
    PI(t9 == 6 ? P_W6_0 : P_W6_1);
    v0 = bd_callee(img, BF_FBE8, t9 - 6);
L_C0C8:
    if (v0 == 0) {
        P(C0C8_ZERO);
        goto L_C0F4;
    }
    v0 = LH(0xD2);
    if (v0 < 0) {
        P(C0C8_D2NEG);
        goto L_C0EC;
    }
    P(C0C8_D2POS);
    v0 = 0x100;
    SH(0xF6, v0);
L_C0EC:
    SH(0x108, 0);
L_C0F4:
    SH(0x106, 0);
    goto L_E2D8;

L_C104: /* types 28..31 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); goto L_E2E0; }
    s3 = 1;
    SH(0xF2, t7);
    SH(0xFA, s0);
    PI(P_W1C_0 + (t9 - 0x1C));
    v0 = bd_callee(img, BF_501E8, t9 - 0x1C);
L_C144:
    if (v0 == 0) {
        P(C144_ZERO);
        v0 = s3;
        goto L_E2E4;
    }
    v0 = LH(0xD2);
    if (v0 < 0) {
        P(C144_D2NEG);
        goto L_E2C8;
    }
    P(C144_D2POS);
    v0 = 0x100;
L_C160:
    SH(0xF6, v0);
    goto L_E2C8;

L_C170: /* types 33, 34 (C170), 49, 50 (C234), 65, 66 (C2FC), 81, 82 (C3D4): the diagonal walls; the four bodies share the range test */
L_C234:
L_C2FC:
L_C3D4:
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); v0 = s3; goto L_E2E4; }
    s3 = 1;
    SH(0xF2, t7);
    SH(0xFA, s0);
    t9 = bd_dwsel(img, t9, t5, t6, t4, t8); /* the asm's per-family multiplications and tests; 0 = .L8004E17C, else the new t9 of .L8004C2DC/.C3CC/.C480/.C4AC */
    if (t9 == 0) {
        t9 = (s32)(type_in & 0xFF);
        goto L_E17C;
    }
    if (t9 < 6)
        goto L_C05C;
    goto L_C0B4;

L_E17C: /* Map_wall_resolve_diagonal with the mode (type >> 4) - 2 */
    a1 = (s32)((u32)t9 >> 4);
    a1 = a1 - 2;
    if (bd_ff14_trap(img, a1)) {
        *trap = 1;
        return 0;
    }
    PI(P_FF14_M0 + (a1 & 3));
    v0 = bd_callee(img, BF_FF14, a1);
    if (v0 == 0) {
        P(E17C_ZERO);
        v0 = s3;
        goto L_E2E4;
    }
    v0 = LH(0xD2);
    if (v0 < 0) {
        P(E17C_D2NEG);
        goto L_E2C8;
    }
    P(E17C_D2POS);
    v0 = 0x100;
    SH(0xF6, v0);
    goto L_E2C8;

L_C4B0: /* types 35, 51, 67, 83 */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) { P(R_LOW); goto L_E2E0; }
    v0 = v1 < s0;
    if (v0 == 0) { P(R_HIGH); v0 = s3; goto L_E2E4; }
    v0 = LH(0xD2);
    SH(0xF2, t7);
    SH(0xFA, s0);
    s3 = 1;
    if (v0 < 0)
        goto L_E17C;
    v0 = 0x100;
    SH(0xC2, t7);
    SH(0xF6, v0);
    P(T35_FAST);
    v0 = s3;
    goto L_E2E4;

L_C50C: /* type 8 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_C554;
    v0 = LBU(0xFF) & 8;
    if (v0 == 0)
        goto L_C554;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(S8_STEP);
        goto L_E118;
    }
L_C554:
    v0 = LH(0x12A);
    v1 = LH(0x128);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    a2 = t8 - t4;
    DIVI(v0, v0, a2);
    a0 = LH(0xC4);
    a3 = a3 - v0;
    t1 = t2 - a3;
    v0 = t8 - a0;
    v0 = MUL(t1, v0);
    DIVI(v0, v0, a2);
    v1 = LH(0xF4);
    a1 = a0 - v1;
    t0 = a3 + v0;
    v0 = t0 < t3;
    a0 = v1;
    if (v0 != 0) {
        P(S8_CLAMP);
        t0 = t3;
    } else {
        P(S8_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a2, v0);
    DIVI(v1, v0, t1);
    if (v1 <= 0) {
        P(S8_Q3NEG);
        goto L_CD20;
    }
    P(S8_Q3POS);
    v0 = a0 + v1;
    SH(0xF4, v0);
    t1 = 0x20;
    goto L_E1B8;

L_C684: /* type 9 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_C6CC;
    v0 = LBU(0xFF) & 4;
    if (v0 == 0)
        goto L_C6CC;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(S9_STEP);
        goto L_E118;
    }
L_C6CC:
    v0 = LH(0x12A);
    v1 = LH(0x128);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    a2 = t8 - t4;
    DIVI(v0, v0, a2);
    a0 = LH(0xC4);
    a3 = a3 - v0;
    t1 = t2 - a3;
    v0 = a0 - t4;
    v0 = MUL(t1, v0);
    DIVI(v0, v0, a2);
    v1 = LH(0xFC);
    a1 = v1 - a0;
    t0 = a3 + v0;
    v0 = t0 < t3;
    a0 = v1;
    if (v0 != 0) {
        P(S9_CLAMP);
        t0 = t3;
    } else {
        P(S9_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a2, v0);
    DIVI(v1, v0, t1);
    if (v1 <= 0) {
        P(S9_Q3NEG);
        goto L_CD20;
    }
    P(S9_Q3POS);
    v0 = a0 - v1;
    SH(0xFC, v0);
    t1 = 0x20;
    goto L_E1B8;

L_C7FC: /* type 10 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_C844;
    v0 = LBU(0xFF) & 1;
    if (v0 == 0)
        goto L_C844;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(S10_STEP);
        goto L_E118;
    }
L_C844:
    v0 = LH(0x126);
    v1 = LH(0x124);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    a2 = t6 - t5;
    DIVI(v0, v0, a2);
    v1 = LH(0xC0);
    a3 = a3 - v0;
    t1 = t2 - a3;
    v0 = v1 - t5;
    v0 = MUL(t1, v0);
    DIVI(a0, v0, a2);
    sp = 0xF8;
    v0 = LH(0xF8);
    a1 = v0 - v1;
    t0 = a3 + a0;
    a0 = v0;
    v0 = t0 < t3;
    if (v0 != 0) {
        P(S10_CLAMP);
        t0 = t3;
    } else {
        P(S10_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a2, v0);
    DIVI(v1, v0, t1);
    if (v1 <= 0) {
        P(S10_Q3NEG);
        goto L_CF60;
    }
    P(S10_Q3POS);
    v0 = a0 - v1;
    SH(sp, v0);
    goto L_CF60;

L_C974: /* type 11 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_C9BC;
    v0 = LBU(0xFF) & 2;
    if (v0 == 0)
        goto L_C9BC;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(S11_STEP);
        goto L_E118;
    }
L_C9BC:
    v0 = LH(0x126);
    v1 = LH(0x124);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    a2 = t6 - t5;
    DIVI(v0, v0, a2);
    v1 = LH(0xC0);
    a3 = a3 - v0;
    t1 = t2 - a3;
    v0 = t6 - v1;
    v0 = MUL(t1, v0);
    DIVI(a0, v0, a2);
    sp = 0xF0;
    v0 = LH(0xF0);
    a1 = v1 - v0;
    t0 = a3 + a0;
    a0 = v0;
    v0 = t0 < t3;
    if (v0 != 0) {
        P(S11_CLAMP);
        t0 = t3;
    } else {
        P(S11_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a2, v0);
    DIVI(v1, v0, t1);
    if (v1 <= 0) {
        P(S11_Q3NEG);
        goto L_CF60;
    }
    P(S11_Q3POS);
    v0 = a0 + v1;
    SH(sp, v0);
    goto L_CF60;

L_CAEC: /* type 12 */
    v0 = LH(0x12A);
    v1 = LH(0x128);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    a1 = t8 - t4;
    DIVI(v1, v0, a1);
    a2 = LH(0xC4);
    v0 = a3 - t2;
    v0 = v0 - v1;
    a3 = a3 + v0;
    v0 = (s32)((u32)a1 >> 31);
    v0 = a1 + v0;
    v0 = v0 >> 1;
    v0 = t4 + v0;
    v0 = a2 < v0;
    a0 = t2 - a3;
    if (v0 == 0)
        goto L_CC48;
    P(S12_F4);
    v0 = t8 - a2;
    v0 = MUL(a0, v0);
    DIVI(v0, v0, a1);
    t0 = a3 + v0;
    v0 = t0 < t3;
    if (v0 != 0) {
        P(S12_F4_CLAMP);
        t0 = t3;
    } else {
        P(S12_F4_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a1, v0);
    DIVI(a1, v0, a0);
    if (a1 > 0) {
        P(S12_F4_NPOS);
        v0 = LHU(0xF4);
        v0 = v0 + a1;
        SH(0xF4, v0);
    } else {
        P(S12_F4_NNEG);
    }
    v0 = LH(0xF4);
    a1 = a2 - v0;
    goto L_CD20;
L_CC48:
    P(S12_FC);
    v0 = a2 - t4;
    v0 = MUL(a0, v0);
    DIVI(v0, v0, a1);
    t0 = a3 + v0;
    v0 = t0 < t3;
    if (v0 != 0) {
        P(S12_FC_CLAMP);
        t0 = t3;
    } else {
        P(S12_FC_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a1, v0);
    DIVI(a1, v0, a0);
    if (a1 > 0) {
        P(S12_FC_NPOS);
        v0 = LHU(0xFC);
        v0 = v0 - a1;
        SH(0xFC, v0);
    } else {
        P(S12_FC_NNEG);
    }
    v0 = LH(0xFC);
    a1 = v0 - a2;
L_CD20:
    t1 = 0x20;
    goto L_E1B8;

L_CD28: /* type 13 */
    v0 = LH(0x126);
    v1 = LH(0x124);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    a1 = t6 - t5;
    DIVI(v1, v0, a1);
    v0 = a3 - t2;
    v0 = v0 - v1;
    a3 = a3 + v0;
    v0 = (s32)((u32)a1 >> 31);
    v0 = a1 + v0;
    v0 = v0 >> 1;
    v1 = LH(0xC0);
    v0 = t5 + v0;
    v0 = v0 < v1;
    a0 = t2 - a3;
    if (v0 == 0)
        goto L_CE88;
    P(S13_F8);
    v0 = v1 - t5;
    v0 = MUL(a0, v0);
    DIVI(v0, v0, a1);
    t0 = a3 + v0;
    v0 = t0 < t3;
    if (v0 != 0) {
        P(S13_F8_CLAMP);
        t0 = t3;
    } else {
        P(S13_F8_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a1, v0);
    DIVI(a1, v0, a0);
    if (a1 > 0) {
        P(S13_F8_NPOS);
        v0 = LHU(0xF8);
        v0 = v0 - a1;
        SH(0xF8, v0);
    } else {
        P(S13_F8_NNEG);
    }
    v1 = LH(0xC0);
    v0 = LH(0xF8);
    a1 = v0 - v1;
    goto L_CF60;
L_CE88:
    P(S13_F0);
    v0 = t6 - v1;
    v0 = MUL(a0, v0);
    DIVI(v0, v0, a1);
    t0 = a3 + v0;
    v0 = t0 < t3;
    if (v0 != 0) {
        P(S13_F0_CLAMP);
        t0 = t3;
    } else {
        P(S13_F0_NOCLAMP);
    }
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a1, v0);
    DIVI(a1, v0, a0);
    if (a1 > 0) {
        P(S13_F0_NPOS);
        v0 = LHU(0xF0);
        v0 = v0 + a1;
        SH(0xF0, v0);
    } else {
        P(S13_F0_NNEG);
    }
    v1 = LH(0xC0);
    v0 = LH(0xF0);
    a1 = v1 - v0;
L_CF60:
    t1 = 0x10;
    goto L_E1B8;

L_CF68: /* type 14 */
    t9 = LH(0xC4);
    t3 = t6 - t5;
    s1 = t9 - t4;
    v0 = MUL(s1, t3);
    a2 = t8 - t4;
    DIVI(v1, v0, a2);
    t8 = t8 - t9;
    v0 = MUL(t8, t3);
    DIVI(a0, v0, a2);
    t4 = LH(0xC0);
    v0 = a3 - t2;
    a3 = a3 + v0;
    v1 = t5 + v1;
    v1 = t4 < v1;
    a0 = t5 + a0;
    a0 = t4 < a0;
    a1 = v1 << 1;
    if (a0 != 0)
        a1 = a1 | 1;
    v0 = 1;
    if (a1 == v0)
        goto L_D134;
    v0 = a1 < 2;
    if (v0 == 0)
        goto L_D04C;
    v1 = t2 - a3;
    if (a1 == 0)
        goto L_D068;
    P(S14_UNREACH);
    goto L_E1B8;
L_D04C:
    v0 = 2;
    if (a1 == v0)
        goto L_D1F8;
    v0 = 3;
    v1 = t2 - a3;
    if (a1 == v0)
        goto L_D2BC;
    P(S14_UNREACH);
    goto L_E1B8;
L_D068:
    P(S14_SEL0);
    v0 = t4 - t5;
    v0 = MUL(v1, v0);
    DIVI(a0, v0, t3);
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(t3, v0);
    DIVI(a1, v0, v1);
    t0 = a3 + a0;
    if (a1 > 0) {
        P(S14_N0POS);
        v0 = LHU(0xF8);
        v0 = v0 - a1;
        SH(0xF8, v0);
    } else {
        P(S14_N0NEG);
    }
    v1 = LH(0xC4);
    v0 = LH(0xF8);
    t1 = 0x10;
    a1 = v0 - v1;
    goto L_E1B8;
L_D134:
    P(S14_SEL1);
    v1 = t2 - a3;
    v0 = MUL(v1, t8);
    DIVI(a0, v0, a2);
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a2, v0);
    DIVI(a1, v0, v1);
    t0 = a3 + a0;
    if (a1 > 0) {
        P(S14_N1POS);
        v0 = LHU(0xF4);
        v0 = v0 + a1;
        SH(0xF4, v0);
    } else {
        P(S14_N1NEG);
    }
    v0 = LH(0xF4);
    t1 = 0x20;
    a1 = t9 - v0;
    goto L_E1B8;
L_D1F8:
    P(S14_SEL2);
    v1 = t2 - a3;
    v0 = MUL(v1, s1);
    DIVI(a0, v0, a2);
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(a2, v0);
    DIVI(a1, v0, v1);
    t0 = a3 + a0;
    if (a1 > 0) {
        P(S14_N2POS);
        v0 = LHU(0xFC);
        v0 = v0 - a1;
        SH(0xFC, v0);
    } else {
        P(S14_N2NEG);
    }
    v0 = LH(0xFC);
    t1 = 0x20;
    a1 = t9 + v0;
    goto L_E1B8;
L_D2BC:
    P(S14_SEL3);
    v0 = t6 - t4;
    v0 = MUL(v1, v0);
    DIVI(a0, v0, t3);
    v0 = LH(0xC2);
    v0 = t2 - v0;
    v0 = MUL(t3, v0);
    DIVI(a1, v0, v1);
    t0 = a3 + a0;
    if (a1 > 0) {
        P(S14_N3POS);
        v0 = LHU(0xF0);
        v0 = v0 + a1;
        SH(0xF0, v0);
    } else {
        P(S14_N3NEG);
    }
    v1 = LH(0xC0);
    v0 = LH(0xF0);
    t1 = 0x10;
    a1 = v1 - v0;
    goto L_E1B8;

L_D384: /* type 16 */
    P(RAMP16);
    v0 = LH(0x12A);
    v1 = LH(0x128);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    v1 = t8 - t4;
    DIVI(v0, v0, v1);
    a3 = a3 + v0;
    v0 = LH(0xC4);
    a0 = t2 - a3;
    v0 = t8 - v0;
    goto L_D540;
L_D3F4: /* type 17 */
    P(RAMP17);
    v0 = LH(0x12A);
    v1 = LH(0x128);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    v1 = t8 - t4;
    DIVI(v0, v0, v1);
    a3 = a3 + v0;
    v0 = LH(0xC4);
    a0 = t2 - a3;
    v0 = v0 - t4;
    goto L_D540;
L_D464: /* type 18 */
    P(RAMP18);
    v0 = LH(0x126);
    v1 = LH(0x124);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    v1 = t6 - t5;
    DIVI(v0, v0, v1);
    a3 = a3 + v0;
    v0 = LH(0xC0);
    a0 = t2 - a3;
    v0 = v0 - t5;
    goto L_D540;
L_D4D4: /* type 19 */
    P(RAMP19);
    v0 = LH(0x126);
    v1 = LH(0x124);
    a0 = t2 - a3;
    v0 = v0 - v1;
    v0 = MUL(a0, v0);
    v1 = t6 - t5;
    DIVI(v0, v0, v1);
    a3 = a3 + v0;
    v0 = LH(0xC0);
    a0 = t2 - a3;
    v0 = t6 - v0;
L_D540:
    v0 = MUL(a0, v0);
    DIVI(v1, v0, v1);
    t0 = a3 + v1;
    v0 = t2 < t0;
    if (v0 != 0) {
        P(RAMP_CAP);
        t0 = t2;
    } else {
        P(RAMP_NOCAP);
    }
    /* L_E294 */
    v0 = LH(0x12C);
    v1 = LH(0xC2);
    t0 = t0 - v0;
    v0 = t7 < v1;
    if (v0 == 0) {
        P(RAMP_FAIL_LOW);
        goto L_E2E0;
    }
    v0 = v1 < t0;
    if (v0 == 0) {
        P(RAMP_FAIL_HIGH);
        goto L_E2E0;
    }
    v0 = t0 + 1;
    s3 = 1;
    SH(0xC2, v0);
    P(RAMP_OK);
    goto L_E2C8;

/* the eight diagonal slopes: D598 (0x18, 0x24), D6DC (0x25), D80C (0x19, 0x34), D9A8 (0x35), DB34 (0x1A, 0x44), DCC8 (0x45), DDF8 (0x1B, 0x54), DF8C (0x55) */
L_D598: /* the x edge F8, the z edge F4 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_D5E0;
    v0 = LBU(0xFF) & 9;
    if (v0 == 0)
        goto L_D5E4;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D18_STEP);
        goto L_E118;
    }
L_D5E0:
L_D5E4:
    sp = 0xF8;
    v1 = LH(0xF8);
    t1 = LH(0xC0);
    v0 = LH(0xF4);
    t0 = LH(0xC4);
    a1 = v1 - t1;
    s1 = v0;
    a0 = t0 - v0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(0, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(0, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t1 - t5;
    v1 = t8 - t0;
    v0 = v0 + v1;
    v0 = MUL(a2, v0);
    a0 = t6 - t5;
    DIVI(v0, v0, a0);
    v1 = (s32)(type_in & 0xFFFF);
    t0 = a3 + v0;
    v0 = 0x18;
    if ((type_in & 0xFF) == 0x18) {
        P(D_SKIP0);
        goto L_E110;
    }
    v0 = LH(0xC2);
    a3 = t2 - v0;
    v0 = MUL(a0, a3);
    DIVI(v1, v0, a2);
    if (v1 > 0) {
        PI(BDQ(0, Q2POS));
        v0 = t3 - v1;
        SH(sp, v0);
    } else {
        PI(BDQ(0, Q2NEG));
    }
    goto L_D94C;
L_D94C:
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        /* which body: D94C is shared by D598 and D80C; counted by the type */
        PI(((type_in & 0xFF) == 0x24 || (type_in & 0xFF) == 0x18) ? BDQ(0, Q3NEG) : BDQ(2, Q3NEG));
        goto L_E110;
    }
    PI(((type_in & 0xFF) == 0x24 || (type_in & 0xFF) == 0x18) ? BDQ(0, Q3POS) : BDQ(2, Q3POS));
    v0 = s1 + v1;
    SH(0xF4, v0);
    t1 = 0x30;
    goto L_E1B8;

L_D6DC: /* 0x25: x edge F8, z edge F4 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_D724;
    v0 = LBU(0xFF) & 6;
    if (v0 == 0)
        goto L_D728;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D25_STEP);
        goto L_E118;
    }
L_D724:
L_D728:
    sp = 0xF8;
    v1 = LH(0xF8);
    t1 = LH(0xC0);
    v0 = LH(0xF4);
    t0 = LH(0xC4);
    a1 = v1 - t1;
    t9 = v0;
    a0 = t0 - v0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(1, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(1, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t1 - t5;
    v1 = t8 - t0;
    v0 = v0 + v1;
    v1 = MUL(a2, v0);
    v0 = t6 - t5;
    DIVI(a0, v1, v0);
    v1 = LH(0xC2);
    a3 = t2 - v1;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    t0 = t2 - a0;
    if (v1 > 0) {
        PI(BDQ(1, Q2POS));
        v0 = t3 - v1;
        SH(sp, v0);
    } else {
        PI(BDQ(1, Q2NEG));
    }
    /* DAD8 */
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        PI(BDQ(1, Q3NEG));
        goto L_E110;
    }
    PI(BDQ(1, Q3POS));
    v0 = t9 + v1;
    SH(0xF4, v0);
    t1 = 0x30;
    goto L_E1B8;

L_D80C: /* 0x19, 0x34: x edge F0, z edge F4 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_D854;
    v0 = LBU(0xFF) & 0xA;
    if (v0 == 0)
        goto L_D858;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D19_STEP);
        goto L_E118;
    }
L_D854:
L_D858:
    sp = 0xF0;
    t1 = LH(0xC0);
    v1 = LH(0xF0);
    v0 = LH(0xF4);
    t0 = LH(0xC4);
    a1 = t1 - v1;
    s1 = v0;
    a0 = t0 - v0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(2, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(2, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t6 - t1;
    v1 = t8 - t0;
    v0 = v0 + v1;
    v0 = MUL(a2, v0);
    a0 = t6 - t5;
    DIVI(v0, v0, a0);
    t0 = a3 + v0;
    if ((type_in & 0xFF) == 0x19) {
        P(D_SKIP1);
        goto L_E110;
    }
    v0 = LH(0xC2);
    a3 = t2 - v0;
    v0 = MUL(a0, a3);
    DIVI(v1, v0, a2);
    if (v1 > 0) {
        PI(BDQ(2, Q2POS));
        v0 = t3 + v1;
        SH(sp, v0);
    } else {
        PI(BDQ(2, Q2NEG));
    }
    goto L_D94C;

L_D9A8: /* 0x35: x edge F0, z edge F4 */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_D9F0;
    v0 = LBU(0xFF) & 5;
    if (v0 == 0)
        goto L_D9F4;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D35_STEP);
        goto L_E118;
    }
L_D9F0:
L_D9F4:
    sp = 0xF0;
    t1 = LH(0xC0);
    v1 = LH(0xF0);
    v0 = LH(0xF4);
    t0 = LH(0xC4);
    a1 = t1 - v1;
    t9 = v0;
    a0 = t0 - v0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(3, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(3, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t6 - t1;
    v1 = t8 - t0;
    v0 = v0 + v1;
    v1 = MUL(a2, v0);
    v0 = t6 - t5;
    DIVI(a0, v1, v0);
    v1 = LH(0xC2);
    a3 = t2 - v1;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    t0 = t2 - a0;
    if (v1 > 0) {
        PI(BDQ(3, Q2POS));
        v0 = t3 + v1;
        SH(sp, v0);
    } else {
        PI(BDQ(3, Q2NEG));
    }
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        PI(BDQ(3, Q3NEG));
        goto L_E110;
    }
    PI(BDQ(3, Q3POS));
    v0 = t9 + v1;
    SH(0xF4, v0);
    t1 = 0x30;
    goto L_E1B8;

L_DB34: /* 0x1A, 0x44: x edge F8, z edge FC */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_DB7C;
    v0 = LBU(0xFF) & 5;
    if (v0 == 0)
        goto L_DB80;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D1A_STEP);
        goto L_E118;
    }
L_DB7C:
L_DB80:
    sp = 0xF8;
    v1 = LH(0xF8);
    t1 = LH(0xC0);
    v0 = LH(0xFC);
    t0 = LH(0xC4);
    a1 = v1 - t1;
    s1 = v0;
    a0 = v0 - t0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(4, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(4, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t1 - t5;
    v1 = t0 - t4;
    v0 = v0 + v1;
    v0 = MUL(a2, v0);
    a0 = t6 - t5;
    DIVI(v0, v0, a0);
    t0 = a3 + v0;
    if ((type_in & 0xFF) == 0x1A) {
        P(D_SKIP2);
        goto L_E110;
    }
    v0 = LH(0xC2);
    a3 = t2 - v0;
    v0 = MUL(a0, a3);
    DIVI(v1, v0, a2);
    if (v1 > 0) {
        PI(BDQ(4, Q2POS));
        v0 = t3 - v1;
        SH(sp, v0);
    } else {
        PI(BDQ(4, Q2NEG));
    }
    /* DC74 */
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        PI(BDQ(4, Q3NEG));
        goto L_E110;
    }
    PI(BDQ(4, Q3POS));
    v0 = s1 - v1;
    goto L_E108;

L_DCC8: /* 0x45: x edge F8, z edge FC */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_DD10;
    v0 = LBU(0xFF) & 0xA;
    if (v0 == 0)
        goto L_DD14;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D45_STEP);
        goto L_E118;
    }
L_DD10:
L_DD14:
    sp = 0xF8;
    v1 = LH(0xF8);
    t1 = LH(0xC0);
    v0 = LH(0xFC);
    t0 = LH(0xC4);
    a1 = v1 - t1;
    t9 = v0;
    a0 = v0 - t0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(5, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(5, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t1 - t5;
    v1 = t0 - t4;
    v0 = v0 + v1;
    v1 = MUL(a2, v0);
    v0 = t6 - t5;
    DIVI(a0, v1, v0);
    v1 = LH(0xC2);
    a3 = t2 - v1;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    t0 = t2 - a0;
    if (v1 > 0) {
        PI(BDQ(5, Q2POS));
        v0 = t3 - v1;
        SH(sp, v0);
    } else {
        PI(BDQ(5, Q2NEG));
    }
    /* E0BC */
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        PI(BDQ(5, Q3NEG));
        goto L_E110;
    }
    PI(BDQ(5, Q3POS));
    v0 = t9 - v1;
    goto L_E108;

L_DDF8: /* 0x1B, 0x54: x edge F0, z edge FC */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_DE40;
    v0 = LBU(0xFF) & 6;
    if (v0 == 0)
        goto L_DE44;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D1B_STEP);
        goto L_E118;
    }
L_DE40:
L_DE44:
    sp = 0xF0;
    t1 = LH(0xC0);
    v1 = LH(0xF0);
    v0 = LH(0xFC);
    t0 = LH(0xC4);
    a1 = t1 - v1;
    s1 = v0;
    a0 = v0 - t0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(6, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(6, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t6 - t1;
    v1 = t0 - t4;
    v0 = v0 + v1;
    v0 = MUL(a2, v0);
    a0 = t6 - t5;
    DIVI(v0, v0, a0);
    t0 = a3 + v0;
    if ((type_in & 0xFF) == 0x1B) {
        P(D_SKIP3);
        goto L_E110;
    }
    v0 = LH(0xC2);
    a3 = t2 - v0;
    v0 = MUL(a0, a3);
    DIVI(v1, v0, a2);
    if (v1 > 0) {
        PI(BDQ(6, Q2POS));
        v0 = t3 + v1;
        SH(sp, v0);
    } else {
        PI(BDQ(6, Q2NEG));
    }
    /* DF38 */
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        PI(BDQ(6, Q3NEG));
        goto L_E110;
    }
    PI(BDQ(6, Q3POS));
    v0 = s1 - v1;
    goto L_E108;

L_DF8C: /* 0x55: x edge F0, z edge FC */
    v0 = LBS(0xF6);
    if (v0 != 0)
        goto L_DFD4;
    v0 = LBU(0xFF) & 9;
    if (v0 == 0)
        goto L_DFD8;
    v0 = LH(0xC2) - t7;
    if (v0 < 0x20) {
        P(D55_STEP);
        goto L_E118;
    }
L_DFD4:
L_DFD8:
    sp = 0xF0;
    t1 = LH(0xC0);
    v1 = LH(0xF0);
    v0 = LH(0xFC);
    t0 = LH(0xC4);
    a1 = t1 - v1;
    t9 = v0;
    a0 = v0 - t0;
    v0 = a0 < a1;
    t3 = v1;
    if (v0 != 0) {
        PI(BDD(7, LIM_A0));
        a1 = a0;
    } else {
        PI(BDD(7, LIM_KEEP));
    }
    a2 = t2 - a3;
    v0 = t6 - t1;
    v1 = t0 - t4;
    v0 = v0 + v1;
    v1 = MUL(a2, v0);
    v0 = t6 - t5;
    DIVI(a0, v1, v0);
    v1 = LH(0xC2);
    a3 = t2 - v1;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    t0 = t2 - a0;
    if (v1 > 0) {
        PI(BDQ(7, Q2POS));
        v0 = t3 + v1;
        SH(sp, v0);
    } else {
        PI(BDQ(7, Q2NEG));
    }
    v0 = t8 - t4;
    v0 = MUL(v0, a3);
    DIVI(v1, v0, a2);
    if (v1 <= 0) {
        PI(BDQ(7, Q3NEG));
        goto L_E110;
    }
    PI(BDQ(7, Q3POS));
    v0 = t9 - v1;
L_E108:
    SH(0xFC, v0);
L_E110:
    t1 = 0x30;
    goto L_E1B8;

L_E118: /* the step: lift to lo */
    v1 = LH(0xC2);
    v0 = t7 < v1;
    if (v0 == 0) {
        P(STEP_FAIL);
        goto L_E2E0;
    }
    v0 = v1 < s0;
    if (v0 == 0) {
        P(STEP_FAIL);
        goto L_E2E0;
    }
    v1 = 0x20;
    v0 = LHU(0x112);
    a0 = LHU(0x116);
    SH(0xC2, t7);
    SH(0x108, 0);
    img[bd_idx(0xFF)] = (u8)v1;
    SH(0x106, v0);
    SH(0x10A, a0);
    s3 = 1;
    P(STEP_OK);
    goto L_E2E0;

L_E1B8: /* the common finish of the slopes */
    v0 = LH(0x12E);
    v1 = LH(0xC2);
    t0 = t0 - v0;
    v0 = t0 < v1;
    if (v0 == 0) {
        P(FIN_LOW);
        goto L_E2E0;
    }
    v0 = v1 < s0;
    if (v0 == 0) {
        P(FIN_HIGH);
        v0 = s3;
        goto L_E2E4;
    }
    v0 = LBS(0xF6);
    s3 = 1;
    if (v0 != 0) {
        P(FIN_F6SET);
        goto L_E228;
    }
    v0 = v1 - t0;
    v0 = v0 < 0x20;
    if (v0 == 0) {
        P(FIN_FAR);
        goto L_E228;
    }
    v0 = v1 - t7;
    v0 = v0 < a1;
    if (v0 == 0) {
        P(FIN_LIM);
        goto L_E22C;
    }
    SH(0xC2, t0);
    SH(0x108, 0);
    P(FIN_NEAR);
    v0 = s3;
    goto L_E2E4;
L_E228:
L_E22C:
    SH(0xF2, t0);
    SH(0xFA, s0);
    v0 = bd_callee(img, BF_F44C, t1 | 0x43);
    if (v0 != 0) {
        P(FIN_CALL_NZ);
        SH(0x106, 0);
        SH(0x108, 0);
        SH(0x10A, 0);
    } else {
        P(FIN_CALL_ZERO);
    }
    v0 = LH(0xD2);
    if (v0 < 0) {
        P(FIN_D2NEG);
        goto L_E2E0;
    }
    P(FIN_D2POS);
    v0 = 0x100;
    SH(0xF6, v0);
    v0 = s3;
    goto L_E2E4;

L_E2C8:
    SH(0x106, bd_model_broken ? 0x40 : 0);
    SH(0x108, 0);
L_E2D8:
    SH(0x10A, 0);
L_E2E0:
    v0 = s3;
L_E2E4:
    return v0;
}

#endif
