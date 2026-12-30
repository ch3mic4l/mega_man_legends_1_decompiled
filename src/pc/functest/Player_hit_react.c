/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag bits, table addresses and expected values derived by hand from the asm. */
/* Equivalence test of `Player_hit_react` (MATCHING since m7-swfix20; src/main/actor_actions.c): the hit reaction of an object record `rec` (the damage word at +0x188, the
 * hit direction vector at +0x190, health at +0x6E). The asm is Player_hit_react.s of the matching build's split. In words (n = D_800C4C48, f = the word at
 * +0x188, D = f & 0xFFFFFF in the asm's own mask, 24 bits, L = 0x1000000):
 *
 *   - n != 0: return, nothing is stored.
 *   - D == 0 and f & L == 0 ("small"): when rec[9] - 0xB (unsigned) >= 2, rec[0x73] -= 4 and a result with bit 7 set (a signed byte below 0) is set to 0; else
 *     nothing. Return.
 *   - otherwise dmg = D; when D != 0: dmg -= (D * (s8 rec[0x16C])) >> 2 (arithmetic), and a 0 becomes 1.
 *   - v = s8 rec[0x71]. v > 0: skip the next step. v == 0: the angle ang is Bearing_between_svec(rec + 0x190, rec + 0x14) when the halfword at +0x196 is not 0,
 *     else ratan2(s16 at +0x190, s16 at +0x194) + 0x800; rec[0x71] = ((ang - s16 rec[0x56] + s16 rec[0x116] + 0x200) & 0xFFF) / 0x400 + 1 (1..4); v < 0 with
 *     v & 0x7F == 1: rec[0x116] += 0x800. For v <= 0 then: rec[0x71] & 0x7F == 2: rec[0x112] = (rec[0x112] + 1) & 3, rec[0x116] += 0x400; == 4: the same
 *     with -1 and -0x400.
 *   - rec[0x174] = rec[0x177] = 0; f & L: Hud_check_or_open_life_gauge(dmg); f & 0x40000000: Hud_hold_life_gauge_open(); then (Hud_check_or_open_life_gauge(0) or Hud_test_inhibit_after_cooldown()) != 0: h = s16 rec[0x6E];
 *     h > 0: rec[0x6E] = h - dmg (16 bits) and, when that halfword is <= 0, rec[0x6E] = 0 and Hud_hold_life_gauge_open(); h <= 0: rec[0x6E] = h - dmg; then
 *     t = rec[0x73] + dmg (byte, loaded AFTER the calls), rec[0x73] = t, and when ((s8 rec[0x16A]) + 1) * 16 < (s8) t: rec[9] = 0xC, rec[0xA] = 1, else
 *     Actor_hit_reaction_start(rec, f). Neither: (s16 rec[0x6E] > 0 ? Hud_check_or_open_life_gauge(dmg) : Hud_hold_life_gauge_open()), then Actor_hit_reaction_start(rec, f).
 *   - then r = rand() & 0x100; rec[0x56] = rec[0x56] - 0x80 + r (16 bits); rec[0xB] = (rec[0x71] & 0x7F) == 1 (rec[0x71] loaded AFTER the calls and rand).
 *
 * What the memory is: the test works on one image of three windows of `ps1ram` (the scene byte, the callees' D_800BBD80 block with its surroundings, an area
 * for the record); `take`/`put` copy it, the model and the C run on the same start snapshot, with rand seeded the same way (psyq_srand). Two record places: A
 * (an area of its own) and B (REC_B, chosen so that the callees' globals D_800BBD81..Player_invulnerability_timer lie INSIDE the record: Hud_life_gauge_state is rec[0x71], Hud_life_gauge_close_inhibit is
 * rec[0x73], D_800BBD82/83 are rec[0x6E]/[0x6F] (the health halfword), D_800BBD90 and Player_invulnerability_timer are rec[0x7C] and rec[0x80]): the callees' stores then change what the
 * function loads afterwards, which fixes the order of its loads against its calls (rec[0x73] and the health halfword loaded after the calls). Place B does not
 * fix the final rec[0x71] load: its alias Hud_life_gauge_state is only changed from 0 to 2 by the helpers, and the angle block has made a zero byte nonzero before them.
 * Place C (REC_C = D_800BBD81 - 0x71: D_800BBD81 is rec[0x71], Hud_life_gauge_state is rec[0x75]) does: Hud_life_gauge_open sets D_800BBD81 = 0x1C on a record whose byte was 1, so
 * only a rec[0x71] load AFTER the state-helper calls gives the right rec[0xB]. REC_B and REC_C are word aligned like every record the game has.
 *
 * Expectations: (1) the literal rows `rows` (the initial fields, the callees' globals and the complete expected changes, derived by hand from the description
 * above and the callees' definitions (Hud_life_gauge_open sets Hud_life_gauge_state = 2 and D_800BBD81 = 0x1C when Hud_life_gauge_state is 0; Hud_check_or_open_life_gauge(a) returns 0 when
 * Player_invulnerability_timer > 0, 1 when Hud_life_gauge_state is neither 0 nor 3, else 0 for a == 0, else calls Hud_life_gauge_open and clears D_800BBD82, D_800BBD83 and D_800BBD90 and returns 1;
 * Hud_test_inhibit_after_cooldown returns Hud_life_gauge_close_inhibit unless Player_invulnerability_timer > 0; Hud_hold_life_gauge_open sets Hud_life_gauge_close_inhibit = 1 and calls Hud_life_gauge_open unless Player_invulnerability_timer > 0; Actor_hit_reaction_start(rec, f):
 * rec[9] = 0xC and rec[0xA] = 0 when rec[0x74] != 0 or f & 0x41000000 or s16 rec[0x6E] <= 0, else nothing when rec[9] == 0xB and rec[0xA] < 2, else rec[9] = 0xB, rec[0xA] = 0;
 * Bearing_between_svec: dz = (b.vz - a.vz) << 4, dx = (b.vx - a.vx) << 16, dz == 0: 0xC00 for dx >= 0, else 0x400; dz > 0: catan(dx / dz) + 0x800; dz < 0:
 * (0x1000 - catan(-dx / dz)) & 0xFFF; the rows with dz != 0 use dx == 0 so that only catan(0) counts, whatever the table), every byte of the three windows not listed stays as it was:
 * model == literal image == C on the complete image. (2) `model()`, the asm with its registers over `ps1ram` (every load sees the stores before it, the real
 * callee chain: the production Hud_check_or_open_life_gauge, Hud_test_inhibit_after_cooldown, Hud_hold_life_gauge_open, Actor_hit_reaction_start, Bearing_between_svec, ratan2, rand and the library arctangent psyq_catan, whose HLE
 * since m7-catan is the real one; it reads its arctangent table from ps1ram (D_80092B64), which is zero in the test's RAM: the test writes a table from the
 * formula round(4096 / (2 pi) * atan(2^-i)) there and restores it); on seeded random scenes the C and the model must agree on the image; path counters assert that the
 * scenes reach every path of the function and of its callee inputs (the model counts them); the record place B is a share of the scenes. The collateral-store control
 * applies a stray store to both results of every row, and four flawed models (the multiplier byte loaded unsigned, the final rec[0x71] byte read after the
 * angle/switch block but before the state-helper calls (only the place-C row fails it), the rec[0x73] load hoisted before the calls, ratan2's arguments swapped)
 * must each make the literal rows fail. Hand mutations of the C under test that this test fails are listed in the commit.
 * What no scene can show: a record that is not word aligned (the asm's lw would fault), and the scratchpad as a record place. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "kernel.h"
#include "psyq/libgte.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

void Player_hit_react(u8 *rec);
s32 Hud_check_or_open_life_gauge(s32 request_open);
s32 Hud_test_inhibit_after_cooldown(void);
void Hud_hold_life_gauge_open(void);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
void Actor_hit_reaction_start(u8 *rec, u32 flags);

typedef unsigned long long U64;

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))
#define LOW24 ((1u << 24) - 1u)

#define SC_P 0x000C4C48u /* D_800C4C48 */
#define G81 0x000BBD81u  /* the callees' globals */
#define G82 0x000BBD82u
#define G83 0x000BBD83u
#define G85 0x000BBD85u
#define G87 0x000BBD87u
#define G90 0x000BBD90u /* a halfword */
#define G94 0x000BBD94u /* a halfword */
#define REC_A 0x00150100u
#define REC_B (G85 - 0x71u)
#define REC_C (G81 - 0x71u) /* D_800BBD81 is rec[0x71]: the callee's store changes the byte the function reads last */

enum { S_SC, S_B, S_A, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {0x000C4C40u, 0x10u}, {0x000BBD00u, 0x1C0u}, {0x00150000u, 0x400u},
};
#define IMG_LEN (0x10u + 0x1C0u + 0x400u)

typedef struct {
    u8 b[IMG_LEN];
} Img;

static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "Player_hit_react test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
}
static void set(Img *m, u32 phys, u32 len, U64 v) {
    u32 k;
    u8 *p = ip(m, phys, len);

    for (k = 0; k < len; k++)
        p[k] = (u8)(v >> (8 * k));
}
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 s, k, off = 0;

    for (s = 0; s < NSEG; s++) {
        for (k = 0; k < seg[s].len; k++)
            if (a->b[off + k] != b->b[off + k]) {
                snprintf(buf, sizeof(buf), "byte 0x%X (0x%02X vs 0x%02X)", seg[s].base + k, a->b[off + k], b->b[off + k]);
                return buf;
            }
        off += seg[s].len;
    }
    return NULL;
}

/* ps1ram helpers for the model */
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}
static u32 ld8(u32 a) {
    return *at(a);
}
static u32 ld8s(u32 a) {
    return (u32)(s32)(s8)*at(a);
}
static u32 ld16u(u32 a) {
    u16 h;

    memcpy(&h, at(a), 2);
    return h;
}
static u32 ld16s(u32 a) {
    return (u32)(s32)(s16)ld16u(a);
}
static u32 ld32(u32 a) {
    u32 v;

    memcpy(&v, at(a), 4);
    return v;
}
static void st8(u32 a, u32 v) {
    *at(a) = (u8)v;
}
static void st16(u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(at(a), &h, 2);
}
/* the arithmetic right shift, spelled out */
static u32 sra(u32 x, int n) {
    u32 r = x >> n;

    if (x & SGN)
        r |= ~(0xFFFFFFFFu >> n);
    return r;
}

extern s32 D_80092B64[12]; /* libgte's arctangent words: catan reads them, they are zero in the test's RAM until filled */

/* the arctangent argument Bearing_between_svec passes to the library's catan (the real psyq_catan runs, docs/pc-port/libgte-set-up-and-libsys.md "libgte set-up and libsys"): counted at the model's
 * call of Bearing_between_svec from the same two vectors, so that the scenes are known to reach a nonzero argument */
static unsigned catan_calls, catan_nonzero;
static void count_catan(u32 a, u32 b) {
    s32 dz = (s32)((u32)(ld16s(b + 4) - ld16s(a + 4)) << 4), dx = (s32)((u32)(ld16s(b) - ld16s(a)) << 16);

    if (dz != 0) {
        catan_calls++;
        if ((dz > 0 ? dx / dz : -dx / dz) != 0)
            catan_nonzero++;
    }
}

enum {
    C_SCENE, C_SMALL_NOOP9B, C_SMALL_NOOP9C, C_SMALL_DEC, C_SMALL_CLAMP, C_MULT_POS, C_MULT_NEG, C_MULT_ZERO, C_DMG_ONE, C_DMG_NEG, C_DMG_ZERO,
    C_V_POS, C_V_ZERO_P6, C_V_ZERO_RATAN, C_V_NEG_1, C_V_NEG_OTHER, C_CASE2, C_CASE4, C_V0_R1, C_V0_R2, C_V0_R3, C_V0_R4,
    C_CALL_D8C4_FLAG, C_CALL_98C_FLAG, C_YES_BY_8C4, C_YES_BY_938, C_NO, C_NO_HPOS, C_NO_HNEG, C_H_POS, C_H_CLAMP, C_H_NEG, C_H_HIGH_WRAP,
    C_T_TRUE, C_T_FALSE, C_41_C74, C_41_FLAGS, C_41_HNEG, C_41_RET, C_41_B, C_RBIT1, C_RBIT0, C_B1, C_B0, C_LAYOUT_B, C_CALLEE_TOUCH_REC, C_D94_POS, NCOV
};
static const char *const cov_name[NCOV] = {
    "scene", "small9B", "small9C", "smallDec", "smallClamp", "multPos", "multNeg", "multZero", "dmgOne", "dmgNeg", "dmgZero",
    "vPos", "v0P6", "v0Ratan", "vNeg1", "vNegOther", "case2", "case4", "v0r1", "v0r2", "v0r3", "v0r4",
    "d8c4Flag", "98cFlag", "yesBy8C4", "yesBy938", "no", "noHpos", "noHneg", "hPos", "hClamp", "hNeg", "hHighWrap",
    "tTrue", "tFalse", "41c74", "41flags", "41hneg", "41ret", "41b", "rbit1", "rbit0", "b1", "b0", "layoutB", "calleeTouchRec", "d94pos",
};
static unsigned cov[NCOV];
static int flaw; /* the model-only controls: 1 the multiplier loaded unsigned, 2 the final rec[0x71] byte read before the state-helper calls, 3 the rec[0x73] load hoisted, 4 ratan2's arguments swapped */

/* the bytes rec[0x6D..0x74] and the callees' D_800BBD90/94 as the callees see them: a signature to count the callee stores that land in the record */
static u32 rec_sig(u32 s0) {
    u32 k, h = 0;

    for (k = 0x6Du; k <= 0x74u; k++)
        h = h * 31u + ld8(s0 + k);
    return h * 31u + ld16u(s0 + 0x7Cu) * 7u + ld16u(s0 + 0x80u);
}

/* the asm with its registers; s0 = the record's address; rand's result comes from the same generator the C uses */
static void model(u32 s0) {
    u32 s1, s2, v0, v1, a0, a1, a2, early71, early73, sig;

    early71 = 0;
    early73 = 0;
    if (ld8(SC_P) != 0) {
        cov[C_SCENE]++;
        return;
    }
    s2 = ld32(s0 + 0x188);
    s1 = s2 & LOW24;
    a1 = s0 + 0x190;
    if (s1 == 0) {
        if ((s2 & (1u << 24)) == 0)
            goto L800419F0;
        cov[C_DMG_ZERO]++;
        goto L800417C4;
    }
    v0 = flaw == 1 ? ld8(s0 + 0x16C) : ld8s(s0 + 0x16C);
    cov[(s32)v0 > 0 ? C_MULT_POS : (s32)v0 < 0 ? C_MULT_NEG : C_MULT_ZERO]++;
    a2 = (u32)((long long)(s32)s1 * (long long)(s32)v0);
    v0 = sra(a2, 2);
    s1 -= v0;
    if (s1 == 0) {
        s1 = 1;
        cov[C_DMG_ONE]++;
    }
    if ((s32)s1 < 0)
        cov[C_DMG_NEG]++;
L800417C4:
    v0 = ld8s(s0 + 0x71);
    early73 = ld8(s0 + 0x73);
    v1 = v0;
    if ((s32)v0 > 0) {
        cov[C_V_POS]++;
        goto L800418B0;
    }
    if (v0 != 0)
        goto L80041838;
    v0 = ld16s(a1 + 6);
    a0 = a1;
    if (v0 == 0)
        goto L800417FC;
    cov[C_V_ZERO_P6]++;
    count_catan(a0, s0 + 0x14);
    v0 = (u32)Bearing_between_svec(PS1_P(SVECTOR, a0), PS1_P(SVECTOR, s0 + 0x14));
    a0 = v0;
    goto L80041810;
L800417FC:
    cov[C_V_ZERO_RATAN]++;
    a0 = ld16s(a1);
    a1 = ld16s(a1 + 4);
    v0 = flaw == 4 ? (u32)ratan2((s32)a1, (s32)a0) : (u32)ratan2((s32)a0, (s32)a1);
    a0 = v0 + 0x800u;
L80041810:
    v0 = ld16s(s0 + 0x56);
    v1 = ld16s(s0 + 0x116);
    v0 = a0 - v0;
    v0 = v0 + v1;
    v0 = v0 + 0x200u;
    v0 = v0 & 0xFFFu;
    v0 = v0 >> 10;
    v0 = v0 + 1u;
    cov[C_V0_R1 + (v0 - 1u)]++;
    st8(s0 + 0x71, v0);
    goto L80041854;
L80041838:
    v1 = v1 & 0x7Fu;
    if (v1 != 1) {
        cov[C_V_NEG_OTHER]++;
        goto L80041854;
    }
    cov[C_V_NEG_1]++;
    v0 = ld16u(s0 + 0x116);
    v0 = v0 + 0x800u;
    st16(s0 + 0x116, v0);
L80041854:
    v0 = ld8(s0 + 0x71);
    v1 = v0 & 0x7Fu;
    if (v1 == 2)
        goto L8004187C;
    if (v1 == 4)
        goto L80041894;
    goto L800418B4;
L8004187C:
    cov[C_CASE2]++;
    v0 = ld8(s0 + 0x112);
    v1 = ld16u(s0 + 0x116);
    v0 = (v0 + 1u) & 3u;
    v1 = v1 + 0x400u;
    goto L800418A8;
L80041894:
    cov[C_CASE4]++;
    v0 = ld8(s0 + 0x112);
    v1 = ld16u(s0 + 0x116);
    v0 = (v0 - 1u) & 3u;
    v1 = v1 - 0x400u;
L800418A8:
    st8(s0 + 0x112, v0);
    st16(s0 + 0x116, v1);
L800418B0:
L800418B4:
    early71 = ld8(s0 + 0x71); /* flaw 2: the byte as it is after the angle/switch block, before the state-helper calls */
    v0 = s2 & (1u << 24);
    st8(s0 + 0x174, 0);
    st8(s0 + 0x177, 0);
    sig = rec_sig(s0);
    if (v0 != 0) {
        cov[C_CALL_D8C4_FLAG]++;
        Hud_check_or_open_life_gauge((s32)s1);
    }
    if (s2 & 0x40000000u) {
        cov[C_CALL_98C_FLAG]++;
        Hud_hold_life_gauge_open();
    }
    v0 = (u32)Hud_check_or_open_life_gauge(0);
    if ((s32)ld16s(G94) > 0)
        cov[C_D94_POS]++;
    if (v0 != 0) {
        cov[C_YES_BY_8C4]++;
        goto L80041904;
    }
    v0 = (u32)Hud_test_inhibit_after_cooldown();
    if (v0 == 0)
        goto L8004197C;
    cov[C_YES_BY_938]++;
L80041904:
    if (rec_sig(s0) != sig)
        cov[C_CALLEE_TOUCH_REC]++;
    v0 = ld16s(s0 + 0x6E);
    v1 = v0;
    if ((s32)v0 <= 0) {
        cov[C_H_NEG]++;
        goto L80041938;
    }
    cov[C_H_POS]++;
    v0 = v1 - s1;
    st16(s0 + 0x6E, v0);
    v0 = v0 << 16;
    if ((s32)v0 > 0) {
        if ((s32)(v1 - s1) <= 0)
            cov[C_H_HIGH_WRAP]++;
        goto L80041940;
    }
    cov[C_H_CLAMP]++;
    st16(s0 + 0x6E, 0);
    Hud_hold_life_gauge_open();
    goto L80041940;
L80041938:
    v0 = v1 - s1;
    st16(s0 + 0x6E, v0);
L80041940:
    v1 = flaw == 3 ? early73 : ld8(s0 + 0x73);
    v0 = ld8s(s0 + 0x16A);
    v1 = v1 + s1;
    st8(s0 + 0x73, v1);
    v1 = sra(v1 << 24, 24);
    v0 = v0 + 1u;
    v0 = v0 << 4;
    a2 = (s32)v0 < (s32)v1;
    if (a2 == 0) {
        cov[C_T_FALSE]++;
        goto L800419A4;
    }
    cov[C_T_TRUE]++;
    st8(s0 + 9, 0xC);
    st8(s0 + 0xA, 1);
    goto L800419B0;
L8004197C:
    cov[C_NO]++;
    v0 = ld16s(s0 + 0x6E);
    if ((s32)v0 <= 0) {
        cov[C_NO_HNEG]++;
        goto L8004199C;
    }
    cov[C_NO_HPOS]++;
    Hud_check_or_open_life_gauge((s32)s1);
    goto L800419A4;
L8004199C:
    Hud_hold_life_gauge_open();
L800419A4:
    if (ld8(s0 + 0x74) != 0)
        cov[C_41_C74]++;
    else if (s2 & 0x41000000u)
        cov[C_41_FLAGS]++;
    else if ((s32)ld16s(s0 + 0x6E) <= 0)
        cov[C_41_HNEG]++;
    else if (ld8(s0 + 9) == 0xB && ld8(s0 + 0xA) < 2)
        cov[C_41_RET]++;
    else
        cov[C_41_B]++;
    Actor_hit_reaction_start(PS1_P(u8, s0), s2);
L800419B0:
    v0 = (u32)psyq_rand();
    v0 = v0 & 0x100u;
    cov[v0 ? C_RBIT1 : C_RBIT0]++;
    v1 = ld16u(s0 + 0x56);
    a0 = flaw == 2 ? early71 : ld8(s0 + 0x71);
    v1 = v1 - 0x80u;
    v1 = v1 + v0;
    a0 = a0 & 0x7Fu;
    st16(s0 + 0x56, v1);
    if (a0 != 1) {
        cov[C_B0]++;
        st8(s0 + 0xB, 0);
        return;
    }
    cov[C_B1]++;
    st8(s0 + 0xB, 1);
    return;
L800419F0:
    v0 = ld8(s0 + 9);
    v0 = v0 - 0xBu;
    if (v0 < 2u) {
        cov[ld8(s0 + 9) == 0xB ? C_SMALL_NOOP9B : C_SMALL_NOOP9C]++;
        return;
    }
    v0 = ld8(s0 + 0x73);
    v0 = v0 - 4u;
    st8(s0 + 0x73, v0);
    v0 = v0 << 24;
    if ((s32)v0 >= 0) {
        cov[C_SMALL_DEC]++;
        return;
    }
    cov[C_SMALL_CLAMP]++;
    st8(s0 + 0x73, 0);
}

/* ---- the literal rows ---- */
typedef struct {
    int rel; /* 1: addr is an offset into the record, 0: a physical address */
    u32 addr, len;
    U64 val;
} Pt;
#define RF(o, n, v) {1, (o), (n), (v)}
#define AB(a, n, v) {0, (a), (n), (v)}
#define FL(v) RF(0x188, 4, v)
#define BUSY AB(G85, 1, 2) /* Hud_life_gauge_state = 2: Hud_check_or_open_life_gauge(0) returns 1 and nothing else changes */
#define END0 {0, 0, 0, 0}

typedef struct {
    const char *name;
    int layout; /* 0: record at REC_A, 1: record at REC_B, 2: record at REC_C */
    int rbit;   /* rand's bit 8 (0 or 0x100) for the row's seed */
    Pt init[12];
    Pt want[16];
} Row;

/* the read fields start at 0 (rows list their own); every other byte of the windows is 0xA5 */
static const struct {
    u32 off, len;
} rec_zero[] = {{9, 1}, {0xA, 1}, {0x14, 8}, {0x56, 2}, {0x6E, 2}, {0x71, 1}, {0x73, 1}, {0x74, 1}, {0x112, 1}, {0x116, 2}, {0x16A, 1}, {0x16C, 1}, {0x188, 4}, {0x190, 8}};
static const struct {
    u32 addr, len;
} abs_zero[] = {{SC_P, 1}, {G81, 1}, {G82, 1}, {G83, 1}, {G85, 1}, {G87, 1}, {G90, 2}, {G94, 2}};

/* the common "main path, busy, health 50, the record ends in 41A44's flag arm" parts of the v rows */
#define VINIT FL(0x01000005u), BUSY, RF(0x6E, 2, 50)
#define VWANT RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 45), RF(0x73, 1, 5), RF(9, 1, 0xC), RF(0xA, 1, 0)

static const Row rows[] = {
    {"scene byte 1: nothing", 0, 0, {AB(SC_P, 1, 1), FL(0x01000005u), RF(0x71, 1, 3)}, {END0}},
    {"scene byte 0xFF: nothing", 0, 0, {AB(SC_P, 1, 0xFF), FL(0x40000005u)}, {END0}},
    /* the small path */
    {"small 9 = 0xB: nothing", 0, 0, {FL(0x40000000u), RF(9, 1, 0xB), RF(0x73, 1, 10)}, {END0}},
    {"small 9 = 0xC: nothing", 0, 0, {FL(0x7E000000u), RF(9, 1, 0xC), RF(0x73, 1, 10)}, {END0}},
    {"small 9 = 0xA: 73 - 4", 0, 0, {FL(0), RF(9, 1, 0xA), RF(0x73, 1, 10)}, {RF(0x73, 1, 6), END0}},
    {"small 9 = 0xD: 73 - 4", 0, 0, {FL(0xFE000000u), RF(9, 1, 0xD), RF(0x73, 1, 0x20)}, {RF(0x73, 1, 0x1C), END0}},
    {"small 73 = 4: 0", 0, 0, {FL(0), RF(0x73, 1, 4)}, {RF(0x73, 1, 0)}},
    {"small 73 = 3: negative, 0", 0, 0, {FL(0), RF(0x73, 1, 3)}, {RF(0x73, 1, 0)}},
    {"small 73 = 0x84: 0x80, 0", 0, 0, {FL(0), RF(0x73, 1, 0x84)}, {RF(0x73, 1, 0)}},
    {"small 73 = 0x83: 0x7F stays", 0, 0, {FL(0), RF(0x73, 1, 0x83)}, {RF(0x73, 1, 0x7F)}},
    {"small 73 = 0: 0xFC, 0", 0, 0, {FL(0), RF(0x73, 1, 0)}, {RF(0x73, 1, 0)}},
    {"small 73 = 0xFF: 0xFB, 0", 0, 0, {FL(0), RF(0x73, 1, 0xFF)}, {RF(0x73, 1, 0)}},
    {"small 73 = 0x7C: 0x78", 0, 0, {FL(0), RF(0x73, 1, 0x7C)}, {RF(0x73, 1, 0x78)}},
    /* the whole path, the health and the angle of the compare */
    {"v 3, dmg 100, health 1000: 900, t 105, flag arm", 0, 0x100,
     {FL(0x01000064u), RF(0x71, 1, 3), BUSY, RF(0x6E, 2, 1000), RF(0x73, 1, 5), RF(0x56, 2, 0x300)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 900), RF(0x73, 1, 105), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0x380), RF(0xB, 1, 0)}},
    {"the same, rand bit 0", 0, 0,
     {FL(0x01000064u), RF(0x71, 1, 3), BUSY, RF(0x6E, 2, 1000), RF(0x73, 1, 5), RF(0x56, 2, 0x300)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 900), RF(0x73, 1, 105), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0x280), RF(0xB, 1, 0)}},
    {"v 1: rec[0xB] 1, 56 wraps", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x73, 1, 15), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 16), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"t = 17 > 16: flag arm", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x73, 1, 16), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 17), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"limit 0 (16A = 0xFF), t 1: flag arm", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 0xFF), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 1), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"limit 0, t 0: 41A44", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 0xFF), RF(0x73, 1, 0xFF), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 0), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"limit 0, t -1: 41A44", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 0xFF), RF(0x73, 1, 0xFE), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 0xFF), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"limit 0x800 (16A = 0x7F), t 0x7F: 41A44", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 0x7F), RF(0x73, 1, 0x7E), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 0x7F), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"limit -2032 (16A = 0x80), t -128: flag arm", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 0x80), RF(0x73, 1, 0x7F), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 0x80), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    {"t -128 against limit 16: 41A44 (flags without bit 24: 0xB)", 0, 0,
     {FL(1), RF(0x71, 1, 1), BUSY, RF(0x6E, 2, 50), RF(0x73, 1, 0x7F), RF(0x56, 2, 0x10)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 0x80), RF(9, 1, 0xB), RF(0xA, 1, 0), RF(0x56, 2, 0xFF90), RF(0xB, 1, 1)}},
    /* the damage: the multiplier and the 24-bit mask */
    {"dmg 100, mult 4: 0 becomes 1", 0, 0,
     {FL(0x01000064u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 4)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 999), RF(0x73, 1, 1), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 100, mult -4: 200", 0, 0,
     {FL(0x01000064u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 0xFC)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 800), RF(0x73, 1, 0xC8), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 1, mult 127: -30", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 127)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 1030), RF(0x73, 1, 0xE2), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 3, mult -128: 99", 0, 0,
     {FL(0x01000003u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 0x80)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 901), RF(0x73, 1, 0x63), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 1, mult 3: 1", 0, 0,
     {FL(0x01000001u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 3)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 999), RF(0x73, 1, 1), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 0 with the flag: no multiplier, 0 stays", 0, 0,
     {FL(0x01000000u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 100)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 1000), RF(0x73, 1, 0), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 0xFFFFFF, mult 127: -515899361", 0, 0,
     {FL(0x01FFFFFFu), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 127)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0x3C9), RF(0x73, 1, 0x1F), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 0xFFFFFF, mult -128: 553648095", 0, 0,
     {FL(0x01FFFFFFu), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 0x80)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0x409), RF(0x73, 1, 0xDF), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 0x7FFFFF, mult 1: 0x600000", 0, 0,
     {FL(0x017FFFFFu), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1000), RF(0x16C, 1, 1)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0x3E8), RF(0x73, 1, 0), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg bits above 24 stay out of the damage (f = 0x7F000005, no flag 24)", 0, 0,
     {FL(0x7E000005u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G87, 1, 1), RF(0x6E, 2, 45), RF(0x73, 1, 5), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 0x800000 alone: the main path (bit 23 counts), health stays", 0, 0,
     {FL(0x00800000u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 50), RF(0x73, 1, 0), RF(9, 1, 0xB), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"dmg 0x800000, mult 4: 0 becomes 1", 0, 0,
     {FL(0x00800000u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50), RF(0x16C, 1, 4)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 49), RF(0x73, 1, 1), RF(9, 1, 0xB), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    /* the angle: rec[0x71] = 0 */
    {"v 0, ratan2(0, 100) = 0: 71 = 3", 0, 0,
     {VINIT, RF(0x194, 2, 100)},
     {VWANT, RF(0x71, 1, 3), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0, ratan2(1, 0) = 0x400: 71 = 4, case 4", 0, 0,
     {VINIT, RF(0x190, 2, 1)},
     {VWANT, RF(0x71, 1, 4), RF(0x112, 1, 3), RF(0x116, 2, 0xFC00), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0, ratan2(0, -1) = 0x800: 71 = 1, B 1", 0, 0x100,
     {VINIT, RF(0x194, 2, 0xFFFF)},
     {VWANT, RF(0x71, 1, 1), RF(0x56, 2, 0x80), RF(0xB, 1, 1)}},
    {"v 0, ratan2(-1, 0) = -0x400: 71 = 2, case 2", 0, 0,
     {VINIT, RF(0x190, 2, 0xFFFF), RF(0x112, 1, 3), RF(0x116, 2, 0x100)},
     {VWANT, RF(0x71, 1, 2), RF(0x112, 1, 0), RF(0x116, 2, 0x500), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0, ratan2(1, 1) = 0x200, 56 and 116 set", 0, 0x100,
     {VINIT, RF(0x190, 2, 1), RF(0x194, 2, 1), RF(0x56, 2, 0x180), RF(0x116, 2, 0x300), RF(0x112, 1, 0xF7)},
     {VWANT, RF(0x71, 1, 4), RF(0x112, 1, 2), RF(0x116, 2, 0xFF00), RF(0x56, 2, 0x200), RF(0xB, 1, 0)}},
    {"v 0, ratan2(1, -1) = 0x600, 56 negative: 71 = 1", 0, 0,
     {VINIT, RF(0x190, 2, 1), RF(0x194, 2, 0xFFFF), RF(0x56, 2, 0xFF00)},
     {VWANT, RF(0x71, 1, 1), RF(0x56, 2, 0xFE80), RF(0xB, 1, 1)}},
    {"v 0, +6 != 0, dz 0, dx >= 0: 0xC00, 71 = 4", 0, 0,
     {VINIT, RF(0x190, 2, 10), RF(0x192, 2, 3), RF(0x194, 2, 50), RF(0x196, 2, 1), RF(0x14, 2, 20), RF(0x18, 2, 50)},
     {VWANT, RF(0x71, 1, 4), RF(0x112, 1, 3), RF(0x116, 2, 0xFC00), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0, +6 != 0, dz 0, dx < 0: 0x400, 71 = 2", 0, 0,
     {VINIT, RF(0x190, 2, 10), RF(0x194, 2, 50), RF(0x196, 2, 0x8000), RF(0x14, 2, 5), RF(0x18, 2, 50)},
     {VWANT, RF(0x71, 1, 2), RF(0x112, 1, 1), RF(0x116, 2, 0x400), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0, +6 != 0, dz > 0, dx 0: catan(0) + 0x800, 71 = 3", 0, 0,
     {VINIT, RF(0x190, 2, 10), RF(0x194, 2, 50), RF(0x196, 2, 7), RF(0x14, 2, 10), RF(0x18, 2, 60)},
     {VWANT, RF(0x71, 1, 3), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0, +6 != 0, dz < 0, dx 0: (0x1000 - catan(0)) & 0xFFF, 71 = 1", 0, 0,
     {VINIT, RF(0x190, 2, 10), RF(0x194, 2, 50), RF(0x196, 2, 1), RF(0x14, 2, 10), RF(0x18, 2, 40)},
     {VWANT, RF(0x71, 1, 1), RF(0x56, 2, 0xFF80), RF(0xB, 1, 1)}},
    {"v 0x81: 116 += 0x800, no case, B 1", 0, 0,
     {VINIT, RF(0x71, 1, 0x81), RF(0x116, 2, 0x100)},
     {VWANT, RF(0x116, 2, 0x900), RF(0x56, 2, 0xFF80), RF(0xB, 1, 1)}},
    {"v 0x82: case 2, 112 and 116 wrap", 0, 0,
     {VINIT, RF(0x71, 1, 0x82), RF(0x116, 2, 0xFE00), RF(0x112, 1, 0xF7)},
     {VWANT, RF(0x112, 1, 0), RF(0x116, 2, 0x200), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0x84: case 4", 0, 0,
     {VINIT, RF(0x71, 1, 0x84), RF(0x116, 2, 0x100)},
     {VWANT, RF(0x112, 1, 3), RF(0x116, 2, 0xFD00), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0x80: nothing", 0, 0,
     {VINIT, RF(0x71, 1, 0x80), RF(0x116, 2, 0x100), RF(0x112, 1, 1)},
     {VWANT, RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0xFF: nothing", 0, 0,
     {VINIT, RF(0x71, 1, 0xFF), RF(0x116, 2, 0x100), RF(0x112, 1, 1)},
     {VWANT, RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 2 (> 0): the switch is skipped", 0, 0,
     {VINIT, RF(0x71, 1, 2), RF(0x116, 2, 0x77), RF(0x112, 1, 1)},
     {VWANT, RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 4 (> 0): the switch is skipped", 0, 0,
     {VINIT, RF(0x71, 1, 4), RF(0x116, 2, 0x77), RF(0x112, 1, 1)},
     {VWANT, RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"v 0x7F (> 0): nothing, B 0", 0, 0,
     {VINIT, RF(0x71, 1, 0x7F)},
     {VWANT, RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    /* the callee arms */
    {"no-branch (D85 0, D87 0), health 50: Hud_check_or_open_life_gauge(16), 41A44 sets 0xB", 0, 0x100,
     {FL(0x10), RF(0x71, 1, 5), RF(0x6E, 2, 50), AB(G82, 1, 7), AB(G83, 1, 8), AB(G90, 2, 0x1234), RF(0x56, 2, 0x200)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G85, 1, 2), AB(G81, 1, 0x1C), AB(G82, 1, 0), AB(G83, 1, 0), AB(G90, 2, 0), RF(9, 1, 0xB), RF(0xA, 1, 0), RF(0x56, 2, 0x280),
      RF(0xB, 1, 0)}},
    {"no-branch, health 0: Hud_hold_life_gauge_open, 41A44 sets 0xC", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), RF(0x6E, 2, 0), RF(0x56, 2, 0x200)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G87, 1, 1), AB(G85, 1, 2), AB(G81, 1, 0x1C), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0x180), RF(0xB, 1, 0)}},
    {"no-branch, D94 > 0: the callees do nothing, 41A44 returns early", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), RF(0x6E, 2, 50), AB(G94, 2, 5), RF(9, 1, 0xB), RF(0xA, 1, 1), AB(G82, 1, 7), RF(0x56, 2, 0x200)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x56, 2, 0x180), RF(0xB, 1, 0)}},
    {"no-branch, D85 3: Hud_check_or_open_life_gauge(16) clears but keeps D85", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), RF(0x6E, 2, 50), AB(G85, 1, 3), AB(G82, 1, 7), AB(G83, 1, 8), AB(G90, 2, 0x1234)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G82, 1, 0), AB(G83, 1, 0), AB(G90, 2, 0), RF(9, 1, 0xB), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"flag 30: Hud_hold_life_gauge_open, then yes by D85 = 2, 41A44 flag arm", 0, 0,
     {FL(0x40000010u), RF(0x71, 1, 5), RF(0x6E, 2, 50)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G85, 1, 2), AB(G81, 1, 0x1C), AB(G87, 1, 1), RF(0x6E, 2, 34), RF(0x73, 1, 16), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80),
      RF(0xB, 1, 0)}},
    {"yes by Hud_test_inhibit_after_cooldown (D87 1): no callee writes, 41A44 sets 0xB", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), RF(0x6E, 2, 50), AB(G87, 1, 1)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 34), RF(0x73, 1, 16), RF(9, 1, 0xB), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"41A44 early return in the yes arm: 9 = 0xB, A = 1 stay", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 2), RF(9, 1, 0xB), RF(0xA, 1, 1)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 34), RF(0x73, 1, 16), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"41A44 with 9 = 0xB, A = 2: A reset to 0", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 2), RF(9, 1, 0xB), RF(0xA, 1, 2)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 34), RF(0x73, 1, 16), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"41A44 with rec[0x74] != 0: 0xC", 0, 0,
     {FL(0x10), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50), RF(0x16A, 1, 2), RF(0x74, 1, 1), RF(9, 1, 0xB), RF(0xA, 1, 1)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 34), RF(0x73, 1, 16), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health clamps: 6E = 0, D87 = 1", 0, 0,
     {FL(0x01000064u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 100)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G87, 1, 1), RF(0x6E, 2, 0), RF(0x73, 1, 100), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health goes negative: 6E = 0, D87 = 1", 0, 0,
     {FL(0x01000064u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 50)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), AB(G87, 1, 1), RF(0x6E, 2, 0), RF(0x73, 1, 100), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health -5: -105, no clamp, no D87", 0, 0,
     {FL(0x01000064u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 0xFFFB)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0xFF97), RF(0x73, 1, 100), RF(9, 1, 0xC), RF(0xA, 1, 1), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health 0, dmg 3: -3", 0, 0,
     {FL(0x01000003u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 0)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0xFFFD), RF(0x73, 1, 3), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health -32768, dmg 3: 0x7FFD, no clamp", 0, 0,
     {FL(0x01000003u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 0x8000)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0x7FFD), RF(0x73, 1, 3), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health 1, dmg 0: stays 1", 0, 0,
     {FL(0x01000000u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 1)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 1), RF(0x73, 1, 0), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"yes arm, health 0x7FFF, dmg 0x10005: the halfword 0x7FFA is positive, no clamp", 0, 0,
     {FL(0x01010005u), RF(0x71, 1, 5), BUSY, RF(0x6E, 2, 0x7FFF)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 0x7FFA), RF(0x73, 1, 5), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    /* the callees' globals inside the record (place B) */
    {"B: v = D85 = 0 gets 3 from the angle; the callees clear the health bytes; t reads D87", 1, 0,
     {FL(0x01000005u), RF(0x6E, 1, 0x34), RF(0x6F, 1, 0x12), RF(0x73, 1, 1), RF(0x7C, 2, 0x5566), RF(0x194, 2, 100), RF(0x56, 2, 0)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x71, 1, 3), RF(0x6E, 2, 0xFFFB), RF(0x73, 1, 6), RF(0x7C, 2, 0), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    {"B: flag 30 sets D87 = rec[0x73] = 1 before t is loaded", 1, 0,
     {FL(0x40000005u), RF(0x71, 1, 5), RF(0x6E, 1, 100), RF(0x6F, 1, 0), RF(0x73, 1, 0x20)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x6E, 2, 95), RF(0x73, 1, 6), RF(9, 1, 0xC), RF(0xA, 1, 0), RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
    /* place C (D81 = rec[0x71], D82 = rec[0x72], D83 = rec[0x73], D85 = rec[0x75], D90 = rec[0x80], D94 = rec[0x84]): v = 1 skips the angle block, so rec[0x71] is
     * still 1 when the state helpers run; Hud_check_or_open_life_gauge(5) (D94 = 0, D85 = 0) calls Hud_life_gauge_open, which sets D85 = 2 and D81 = rec[0x71] = 0x1C, and clears D82, D83, D90;
     * the yes arm then reads rec[0x73] = 0 (t = 5), 41A44 takes the 0xC arm by flag 24, and the last decision loads rec[0x71] = 0x1C: rec[0xB] = 0 (a byte read before the calls gives 1) */
    {"C: the callee rewrites rec[0x71] (1 -> 0x1C) after the angle block: rec[0xB] = 0", 2, 0,
     {FL(0x01000005u), RF(0x71, 1, 1), RF(0x6E, 2, 100), RF(0x72, 1, 9), RF(0x73, 1, 7), RF(0x80, 2, 0x1234)},
     {RF(0x174, 1, 0), RF(0x177, 1, 0), RF(0x71, 1, 0x1C), RF(0x72, 1, 0), RF(0x73, 1, 5), RF(0x75, 1, 2), RF(0x6E, 2, 95), RF(0x80, 2, 0), RF(9, 1, 0xC), RF(0xA, 1, 0),
      RF(0x56, 2, 0xFF80), RF(0xB, 1, 0)}},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

static unsigned fails;
static int quiet; /* the flawed models' reports are expected */
#define REPORT(...) do { if (!quiet) fprintf(stderr, __VA_ARGS__); } while (0)

static u32 rec_of(int layout) {
    return layout == 2 ? REC_C : layout ? REC_B : REC_A;
}
static u32 pt_addr(const Pt *p, u32 rec) {
    return p->rel ? rec + p->addr : p->addr;
}

static void base_image(Img *m, const Row *r) {
    u32 k, rec = rec_of(r->layout);

    memset(m->b, 0xA5, IMG_LEN);
    for (k = 0; k < sizeof(rec_zero) / sizeof(rec_zero[0]); k++)
        set(m, rec + rec_zero[k].off, rec_zero[k].len, 0);
    for (k = 0; k < sizeof(abs_zero) / sizeof(abs_zero[0]); k++)
        set(m, abs_zero[k].addr, abs_zero[k].len, 0);
    for (k = 0; k < 12 && r->init[k].len != 0; k++)
        set(m, pt_addr(&r->init[k], rec), r->init[k].len, r->init[k].val);
}

/* seeds of the rand generator: the first result's bit 8 set and clear, found from the generator's published formula (not by calling it), then confirmed */
static u32 seed_hi, seed_lo;
static u32 seed_for(int rbit) {
    return rbit ? seed_hi : seed_lo;
}
static void find_seeds(void) {
    u32 s;
    int have_hi = 0, have_lo = 0;

    for (s = 1; !(have_hi && have_lo); s++) {
        u32 x = s * 0x41C64E6Du + 0x3039u;
        u32 r = (x >> 16) & 0x7FFFu;

        if ((r & 0x100u) && !have_hi) {
            seed_hi = s;
            have_hi = 1;
        } else if (!(r & 0x100u) && !have_lo) {
            seed_lo = s;
            have_lo = 1;
        }
    }
    psyq_srand(seed_hi);
    FT_CHECK((psyq_rand() & 0x100) != 0);
    psyq_srand(seed_lo);
    FT_CHECK((psyq_rand() & 0x100) == 0);
}

/* the stray-store control: both results get the same byte flipped at several places; they still equal each other and the literal image must reject them */
static int collateral_ok(const Img *want, const Img *cs, const Img *ms) {
    static const u32 pos[7] = {SC_P + 3u, G87 + 0x20u, G94 + 0x40u, REC_A - 0x20u, REC_A + 0x1B0u, REC_B + 0x60u, REC_A + 0x2A0u};
    static Img cm, cc;
    int p, ok = 1;

    for (p = 0; p < 7; p++) {
        cm = *ms;
        cc = *cs;
        *ip(&cm, pos[p], 1) ^= 0x5A;
        *ip(&cc, pos[p], 1) ^= 0x5A;
        if (same(&cm, &cc) != NULL || same(&cm, want) == NULL || same(&cc, want) == NULL)
            ok = 0;
    }
    return ok;
}

static void run_row(const Row *r) {
    static Img start, ms, cs, want;
    u32 k, rec = rec_of(r->layout);
    const char *d;

    base_image(&start, r);
    put(&start);
    psyq_srand(seed_for(r->rbit));
    model(K(rec));
    take(&ms);
    put(&start);
    psyq_srand(seed_for(r->rbit));
    Player_hit_react(PS1_P(u8, K(rec)));
    take(&cs);
    want = start;
    for (k = 0; k < 16 && r->want[k].len != 0; k++)
        set(&want, pt_addr(&r->want[k], rec), r->want[k].len, r->want[k].val);
    if ((d = same(&cs, &ms)) != NULL) {
        REPORT("Player_hit_react %s: C differs from the model: %s\n", r->name, d);
        fails++;
    }
    if ((d = same(&cs, &want)) != NULL) {
        REPORT("Player_hit_react %s: C differs from the literal image: %s\n", r->name, d);
        fails++;
    }
    if ((d = same(&ms, &want)) != NULL) {
        REPORT("Player_hit_react %s: model differs from the literal image: %s\n", r->name, d);
        fails++;
    }
    if (same(&cs, &ms) == NULL && !collateral_ok(&want, &cs, &ms)) {
        REPORT("Player_hit_react %s: the collateral-store control was not rejected\n", r->name);
        fails++;
    }
}

/* ---- seeded random scenes ---- */
static u32 rng_state = 0x4174C5EDu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rnd(u32 lo, u32 hi) {
    return lo + rng() % (hi - lo + 1u);
}
static u32 pickv(const u32 *t, u32 n) {
    return t[rng() % n];
}

static u32 cur_rec;
static void rf(Img *m, u32 off, u32 len, u32 v) {
    set(m, cur_rec + off, len, v);
}

static void gen(Img *m, int *layout, u32 *seed) {
    static const u32 hbias[] = {0, 1, 2, 50, 100, 1000, 0x7FFF, 0x8000, 0xFFFF, 0xFFFB, 0xFF00};
    static const u32 mbias[] = {0, 0, 4, 0xFC, 0x7F, 0x80, 3, 1, 0xFF};
    static const u32 vbias[] = {0, 0, 0, 1, 2, 3, 4, 5, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x84, 0xFF, 0x85};
    static const u32 dbias[] = {1, 2, 3, 4, 5, 16, 64, 100, 255, 256, 0x10005, 0x7FFFFF, 0x800000, LOW24, 0x8000, 1000};
    static const u32 b9[] = {0xB, 0xC, 0xA, 0xD, 0, 0xFF, 0x0B, 0xC};
    static const u32 g85[] = {0, 0, 1, 2, 2, 3, 3, 0xFF, 0x7F};
    static const u32 g87[] = {0, 0, 1, 1, 0xFF};
    static const u32 g94[] = {0, 0, 0, 0, 1, 5, 0x7FFF, 0xFFFF, 0x8000};
    static const u32 lim[] = {0, 1, 2, 0x7F, 0x80, 0xFF, 0xFE};
    u32 k, f, dm, vx, vz, c;

    *layout = (rng() % 100u) < 28u;
    cur_rec = rec_of(*layout);
    *seed = rng();
    for (k = 0; k < IMG_LEN; k++)
        m->b[k] = (u8)rng();
    /* the scene byte: the body runs in most scenes */
    set(m, SC_P, 1, rng() % 16u == 0 ? rnd(1, 255) : 0);
    /* the flags */
    c = rng() % 20u;
    if (c < 3) {
        f = 0;
        dm = 0;
    } else if (c < 5) {
        f = 1u << 24;
        dm = 0;
    } else {
        dm = rng() % 3u == 0 ? rng() & LOW24 : pickv(dbias, sizeof(dbias) / sizeof(dbias[0]));
        f = dm;
    }
    if (rng() % 2u)
        f |= 1u << 24;
    if (rng() % 2u)
        f |= 0x40000000u;
    if (rng() % 3u == 0)
        f |= (rng() & 0xBE000000u);
    rf(m, 0x188, 4, f);
    rf(m, 0x16C, 1, rng() % 4u == 0 ? rng() : pickv(mbias, sizeof(mbias) / sizeof(mbias[0])));
    rf(m, 0x71, 1, rng() % 4u == 0 ? rng() : pickv(vbias, sizeof(vbias) / sizeof(vbias[0])));
    /* the vector p at +0x190 and b at +0x14: boxes that make dz 0, dx 0 and the plain cases happen */
    vx = (rng() % 3u == 0) ? 0 : rng() % 4u == 0 ? rng() : rnd(0, 40);
    vz = (rng() % 3u == 0) ? 0 : rng() % 4u == 0 ? rng() : rnd(0, 40);
    rf(m, 0x190, 2, vx);
    rf(m, 0x192, 2, rng());
    rf(m, 0x194, 2, vz);
    rf(m, 0x196, 2, rng() % 2u ? 0 : rng());
    c = rng() % 4u;
    rf(m, 0x14, 2, c == 0 ? vx : c == 1 ? vx + rnd(0, 5) : rng() % 64u);
    rf(m, 0x16, 2, rng());
    c = rng() % 4u;
    rf(m, 0x18, 2, c == 0 ? vz : c == 1 ? vz + rnd(0, 5) : rng() % 64u);
    rf(m, 0x1A, 2, rng());
    rf(m, 0x56, 2, rng() % 3u == 0 ? rng() : rnd(0, 0x300));
    rf(m, 0x116, 2, rng() % 3u == 0 ? rng() : pickv(hbias, sizeof(hbias) / sizeof(hbias[0])) * 3u);
    rf(m, 0x112, 1, rng());
    rf(m, 0x6E, 2, rng() % 5u == 0 ? rng() : pickv(hbias, sizeof(hbias) / sizeof(hbias[0])));
    rf(m, 0x73, 1, rng() % 3u == 0 ? rng() : pickv((const u32[]){0, 1, 4, 15, 16, 0x7E, 0x7F, 0x80, 0xFE, 0xFF, 10}, 11));
    rf(m, 0x16A, 1, rng() % 3u == 0 ? rng() : pickv(lim, sizeof(lim) / sizeof(lim[0])));
    rf(m, 9, 1, pickv(b9, sizeof(b9) / sizeof(b9[0])));
    rf(m, 0xA, 1, rng() % 3u == 0 ? rng() : rnd(0, 3));
    rf(m, 0x74, 1, rng() % 4u == 0 ? rng() : 0);
    /* the callees' globals last. Place A: they are separate bytes. Place B: D85, D87 and D82/D83 are the record's own v, t and health bytes, drawn above
     * from the record's distributions; only the bytes the record's fields do not cover (D81, D90, D94) are drawn here */
    set(m, G81, 1, rng());
    set(m, G90, 2, rng());
    set(m, G94, 2, pickv(g94, sizeof(g94) / sizeof(g94[0])));
    if (*layout == 0) {
        set(m, G82, 1, rng());
        set(m, G83, 1, rng());
        set(m, G85, 1, pickv(g85, sizeof(g85) / sizeof(g85[0])));
        set(m, G87, 1, pickv(g87, sizeof(g87) / sizeof(g87[0])));
    }
}

void functest_Player_hit_react(void) {
    static Img start, ms, cs;
    static const char *const flaw_name[] = {"", "multiplier loaded unsigned", "final rec[0x71] read before the state-helper calls", "rec[0x73] hoisted before the calls", "ratan2 arguments swapped"};
    int i, k, layout;
    u32 seed;
    unsigned before, layoutB = 0;
    s32 old_table[12];

    memcpy(old_table, D_80092B64, sizeof(old_table));
    for (i = 0; i < 12; i++)
        D_80092B64[i] = (s32)lround(4096.0 / (2.0 * M_PI) * atan(pow(2.0, -(double)i)));
    find_seeds();
    for (i = 0; i < NROWS; i++)
        run_row(&rows[i]);
    /* the model-only controls: each flawed model must be reported by the literal rows */
    for (k = 1; k <= 4; k++) {
        before = fails;
        flaw = k;
        quiet = 1;
        for (i = 0; i < NROWS; i++)
            run_row(&rows[i]);
        quiet = 0;
        flaw = 0;
        if (fails <= before)
            fprintf(stderr, "Player_hit_react: the flawed model (%s) was not reported by the literal rows\n", flaw_name[k]);
        FT_CHECK(fails > before);
        fails = before;
    }

    memset(cov, 0, sizeof(cov));
    catan_calls = catan_nonzero = 0;
    for (k = 0; k < 40000; k++) {
        gen(&start, &layout, &seed);
        put(&start);
        psyq_srand(seed);
        model(K(rec_of(layout)));
        take(&ms);
        put(&start);
        psyq_srand(seed);
        Player_hit_react(PS1_P(u8, K(rec_of(layout))));
        take(&cs);
        if (layout)
            layoutB++;
        if (same(&cs, &ms) != NULL) {
            fprintf(stderr, "Player_hit_react random case %d (place %c): C differs from the model: %s\n", k, layout ? 'B' : 'A', same(&cs, &ms));
            fails++;
        }
    }
    cov[C_LAYOUT_B] = layoutB;
    for (k = 0; k < NCOV; k++)
        printf("%s%s %u", k ? ", " : "Player_hit_react coverage: ", cov_name[k], cov[k]);
    printf("; catan calls %u (nonzero %u)\n", catan_calls, catan_nonzero);
    for (k = 0; k < NCOV; k++) {
        if (cov[k] < 150) {
            fprintf(stderr, "Player_hit_react: path %s reached only %u times\n", cov_name[k], cov[k]);
            fails++;
        }
    }
    FT_CHECK(catan_calls > 300 && catan_nonzero > 100);
    FT_CHECK(fails == 0);
    memcpy(D_80092B64, old_table, sizeof(old_table));
}
