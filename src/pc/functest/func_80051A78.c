/* Equivalence test of the FUNCTIONAL `func_80051A78` (src/main/game_800485E4.c): the pickup of a trigger entry by its kind. The expectation comes from the
 * original asm of func_80051A78 and of its callees func_8001DA58, func_8001DA8C and func_8001DDE4 (their .s files in the matching build's split), read
 * instruction by instruction; E is the entry, its kind the signed halfword E+2:
 *
 *   - kind 1: when the byte D_800C1B62 is 0 and scene flag 0x2C is set (byte n >> 3 of D_800BE378, mask 0x80 >> (n & 7)): func_8001DDE4(0x1B), result 1; else 0;
 *   - kind 2: when flag 0x28 is clear: set it, func_8001DDE4(0x18), result 1; else 0. Kind 3 the same with flag 0x29 and the scene 0x27;
 *   - any other kind (incl. 0, 4, -1 and 0x101, which a byte compare would take for 1): result 0, nothing written;
 *   - func_8001DDE4(s), when the halfword D_800B521E is not negative, writes the record D_800C4C48: byte +0 = 1, byte +1 = s, bytes +8..+0xB = 0, the words +4, +0xC,
 *     +0x10, +0x14, +0x18, +0x1C, +0xA4 = 0 and the words +0x24..+0x60 = 0; a negative halfword writes nothing.
 * Data is synthetic, in `ps1ram`: random flag bytes, random record bytes, the entry with any kind in {-1, 0, 1, 2, 3, 4, 0x101} and random other fields. Compared:
 * the result, the 0x100 flag bytes, the 0x100 bytes of D_800C4C48, and the entry's 0x18 bytes (only read). Every named case is counted and asserted to have
 * happened: each kind with its flag set and clear, kind 1 with a nonzero D_800C1B62, the negative D_800B521E, the default kinds. The by-construction model is
 * this description, written separately from the C; no callee is replaced.
 * Hand mutations of the C under test that this test fails (a scratch copy of game_800485E4.c each): D_800C1B62's `== 0` as `<= 1`; flag 0x2C as 0x2D; the scenes
 * 0x1B, 0x18, 0x27 each off by one; kind 2's flag set as 0x29 and kind 3's test as flag 0x28 and its set as 0x28; the switch on `(s8)ent->kind` (0x101 taken for 1);
 * the result 0 after a start. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The definition's entry type (src/main/game_800485E4.c): one 0x18-byte entry of the stage's trigger list. */
typedef struct {
    s16 flags;
    s16 kind;
    s16 h4;
    u8 b6;
    u8 b7;
    s16 pos[4];
    s16 dst[4];
} Stg_ent;
typedef char Stg_ent_size_is_0x18[sizeof(Stg_ent) == 0x18 ? 1 : -1];

s32 func_80051A78(Stg_ent *ent);

extern u8 D_800BE378[], D_800C4C48[], D_800C1B62[], D_800B521E[];

#define ENT_OFF 0x00148000u

static u32 rng_state = 0x51A78u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static int flagset(const u8 *fl, u32 n) {
    return (fl[n >> 3] & (0x80u >> (n & 7))) != 0;
}

static void zero32(u8 *b, u32 off) {
    memset(b + off, 0, 4);
}

enum { C_K1_START, C_K1_FLAG_CLEAR, C_K1_B62, C_K2_START, C_K2_FLAG_SET, C_K3_START, C_K3_FLAG_SET, C_DEFAULT_0, C_DEFAULT_4, C_DEFAULT_M1, C_DEFAULT_101, C_NEG_521E, C_N };
static unsigned cnt[C_N];

static void run_case(void) {
    u8 *ent = ps1ram + ENT_OFF;
    u8 fl[0x100], scn[0x100], ent_before[0x18], fl_want[0x100], scn_want[0x100];
    static const s16 kinds[] = {-1, 0, 1, 2, 3, 4, 0x101, 1, 2, 3};
    s16 kind = kinds[rng() % (sizeof(kinds) / sizeof(kinds[0]))];
    s32 want = 0, got, scene = -1, k;
    s16 h521e = (s16)(rng() % 4 == 0 ? -(s32)(1 + rng() % 9) : (s32)(rng() % 100));
    u8 b62 = rng() % 2 ? 0 : (u8)(1 + rng() % 5);

    for (k = 0; k < 0x18; k++)
        ent[k] = (u8)rng();
    memcpy(ent + 2, &kind, 2);
    /* random flag bytes, with the three flags the kinds test picked often enough to be both ways */
    for (k = 0; k < 0x100; k++)
        D_800BE378[k] = (u8)rng();
    for (k = 0; k < 0x100; k++)
        D_800C4C48[k] = (u8)rng();
    D_800C1B62[0] = b62;
    memcpy(D_800B521E, &h521e, 2);
    memcpy(fl, D_800BE378, sizeof(fl));
    memcpy(scn, D_800C4C48, sizeof(scn));
    memcpy(ent_before, ent, sizeof(ent_before));
    memcpy(fl_want, fl, sizeof(fl));
    memcpy(scn_want, scn, sizeof(scn));
    switch (kind) {
    case 1:
        if (b62 == 0 && flagset(fl, 0x2C)) {
            scene = 0x1B;
            want = 1;
            cnt[C_K1_START]++;
        } else {
            cnt[b62 != 0 ? C_K1_B62 : C_K1_FLAG_CLEAR]++;
        }
        break;
    case 2:
        if (!flagset(fl, 0x28)) {
            fl_want[0x28 >> 3] |= (u8)(0x80u >> (0x28 & 7));
            scene = 0x18;
            want = 1;
            cnt[C_K2_START]++;
        } else {
            cnt[C_K2_FLAG_SET]++;
        }
        break;
    case 3:
        if (!flagset(fl, 0x29)) {
            fl_want[0x29 >> 3] |= (u8)(0x80u >> (0x29 & 7));
            scene = 0x27;
            want = 1;
            cnt[C_K3_START]++;
        } else {
            cnt[C_K3_FLAG_SET]++;
        }
        break;
    default:
        cnt[kind == 0 ? C_DEFAULT_0 : kind == 4 ? C_DEFAULT_4 : kind == -1 ? C_DEFAULT_M1 : C_DEFAULT_101]++;
        break;
    }
    if (scene >= 0) {
        if (h521e >= 0) {
            scn_want[0] = 1;
            scn_want[1] = (u8)scene;
            for (k = 8; k < 0xC; k++)
                scn_want[k] = 0;
            zero32(scn_want, 4);
            zero32(scn_want, 0xC);
            zero32(scn_want, 0x10);
            zero32(scn_want, 0x14);
            zero32(scn_want, 0x18);
            zero32(scn_want, 0x1C);
            zero32(scn_want, 0xA4);
            for (k = 0x24; k <= 0x60; k += 4)
                zero32(scn_want, (u32)k);
        } else {
            cnt[C_NEG_521E]++;
        }
    }
    got = func_80051A78((Stg_ent *)ent);
    if (got != want)
        fprintf(stderr, "func_80051A78: kind %d: result %d want %d\n", kind, got, want);
    FT_CHECK(got == want);
    FT_CHECK(memcmp(D_800BE378, fl_want, sizeof(fl_want)) == 0);
    FT_CHECK(memcmp(D_800C4C48, scn_want, sizeof(scn_want)) == 0);
    FT_CHECK(memcmp(ent, ent_before, sizeof(ent_before)) == 0);
}

void functest_func_80051A78(void) {
    u8 sv_fl[0x100], sv_scn[0x100], sv_ent[0x18], sv_b62 = D_800C1B62[0], sv_521e[2];
    int i;
    unsigned miss = 0;

    memcpy(sv_fl, D_800BE378, sizeof(sv_fl));
    memcpy(sv_scn, D_800C4C48, sizeof(sv_scn));
    memcpy(sv_ent, ps1ram + ENT_OFF, sizeof(sv_ent));
    memcpy(sv_521e, D_800B521E, 2);
    for (i = 0; i < 4000; i++)
        run_case();
    for (i = 0; i < C_N; i++)
        if (cnt[i] < 20) {
            fprintf(stderr, "func_80051A78: named case %d reached only %u times\n", i, cnt[i]);
            miss++;
        }
    FT_CHECK(miss == 0);
    memcpy(D_800BE378, sv_fl, sizeof(sv_fl));
    memcpy(D_800C4C48, sv_scn, sizeof(sv_scn));
    memcpy(ps1ram + ENT_OFF, sv_ent, sizeof(sv_ent));
    D_800C1B62[0] = sv_b62;
    memcpy(D_800B521E, sv_521e, 2);
}
