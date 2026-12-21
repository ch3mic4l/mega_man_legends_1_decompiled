/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, expected byte values, matrix words and queue addresses derived by hand from the asm; the sine
 * table is a formula of ours written to the symbol's address in `ps1ram`. */
/* Equivalence test of the FUNCTIONAL `Actor_action_jump_land` (src/main/actor_actions.c, 1,036 bytes, the play path's stop after Hud_life_gauge_close, m7-userpath22): the sibling of Actor_action_jump, one step of
 * a second scripted action of a player record by its phase byte +0xA. The asm is Actor_action_jump_land.s of the matching build's split (a jump table of eight entries behind an unsigned compare of
 * the byte against 8; the halfword +0x11C is loaded into a saved register at entry and kept; `E068` is Actor_stick_step, `41DDC` Actor_anim_request, `423A0`/`423C8` the two flag helpers):
 *
 *   - phase 0: +0x74 = +0x44D = 1, the phase + 2, +0xAD = +0xAC, +0x46 = -0x320 when bit 0 of +0x16B is set else -0x1C0, then +0x48 = 0 when (the halfword at +0x148 + 8 * the signed byte +0x112)
 *     AND the mask is zero; 423C8 (+0x175 |= 1), 41DDC(0x14, 0, 1), E068(the signed byte +0x112), the sound request 0x92 (Sound_queue_command);
 *   - phases 1 and 2: E068, then with (+0x138 AND the mask) nonzero +0x46 += 0x30 (the halfword stored) and, when that is not negative as a halfword, 41DDC(0x15, 0, 1) and the phase (loaded
 *     after the call: E068 may have set it) + 3; with it zero the phase + 1;
 *   - phase 3: E068, then h = the signed +0x46: when -h < 0x241 (the slti) 41DDC(0x15, 0, 1), +0x46 = 0, the phase (loaded after the call) + 2; else +0x46 = h + 0x240;
 *   - phase 4: 41DDC(0x12, 0, 1), +0x44 = 0x200, the phase + 1, then phase 5's code; phase 5: E068, +0x46 += 0x30;
 *   - phase 6, only when the signed byte +0xA7 is -1: 423A0 (the bytes +0x174, +0x177 = 0, +0x175 &= 0xFE, +0x104 = +0xAC, +0x100 = +0xA4), then by the signed byte d = +0x112: d in 0..3 test
 *     (+0x134 AND the mask); clear: (the direction word AND the mask), 0: +0x124, 1: +0x12C, 2: +0x126, 3: +0x12E; nonzero takes the "turn" arm; else (and with +0x134 met, except for d = 0 with
 *     the unsigned byte +0x44A >= 0x11) 41DDC(0x2A, 0x2B, 0x2D, 0x2C for d = 0..3; 0, 0) and the phase + 1; the exception and every other d: d outside 0..3 is the turn arm at once. The turn arm: +0x44 = 0x200,
 *     +9 = 2, +0x46 = 0, the HALFWORD +0xA = 2 (so +0xB = 0), 41DDC(0x17, 0, 0); the exception: +9 = 3, the halfword +0xA = 1, +0x44 = 0x300, +0x48 = 0, 41DDC(0x3B, 0, 0);
 *   - phase 7, only when +0xA7 is -1: +9 = 0, the halfwords +0xA, +0x44, +0x48 = 0, the byte +0x44A = 0, 423C8, 41DDC(0, 0, 0), the halfword +0x116 = 0, the byte +0x112 = 0, the halfword +0xB4 = 0;
 *   - the phase 8 and above: nothing.
 * 41DDC(rec, anim, 0, force) with force clear changes +0xAC (= anim) and +0xA4 (= 0) only when +0xAD differs from anim; with force it sets +0xAD = 0xFF first.
 * Actor_stick_step (the stick update and, with +0x74 zero, the fall: 41DDC(0x13 or 0x16), sound 0x93, +9 = 8, +0xA = 6) runs for real: its callees Actor_turn_accel_from_input/Actor_turn_accel (the angle +0x56 plus +0xB4)
 * and Actor_move_local -> Actor_move_by_heading -> Offset_rotate_y (RotMatrixY, ApplyMatrixLV of the libgte HLE) -> Math_round_fixed_to_s16 move the position +0x1C..+0x24 and refresh +0x14..+0x18. The real libgte reads
 * the quarter-wave table D_80092348, which the test fills with the formula 4096 * sin(2 pi i / 4096) over the whole-RAM pattern.
 *
 * Expectations: (1) the literal rows `fixtures`: the complete image (the whole RAM and scratchpad, the GTE's 64 registers) = the entry image plus only the changes listed by hand (`out`,
 * little-endian stores, the unchanged ones included). The position after E068 is the base position (0x10000, 0x20000, 0x18000) plus (+0x48, +0x46, -(+0x44)) << 12 at angle 0 (exact:
 * every component a multiple of 8, so ApplyMatrixLV's low part is zero and IR1..3, MAC1..3, IRGB and ORGB end as zeros; a row with +0x46 = -0x241 and one with 0xD pin the low part: IR2 = MAC2 =
 * -0x1000 / 0x5000), +0x14.. = (v >> 16) + ((v >> 15) & 1), the control registers 0..4 as the identity rotation. (2) `model()`, the asm's code over the same bytes with the real callees, run on
 * the entry image, then everything restored and the C run on the same input: model == literal == C, over the whole RAM, the whole scratchpad and the GTE. The collateral-store control (`fi_control`
 * on the record window and the far-store controls at RAM +0x1F0010 and scratchpad +0x1F00, applied to both results, must be rejected by the literal comparison) and the flawed asm-order models
 * (`F_*`, each must differ from the C on at least three runs). Seeded random cases (6,000: the phase, the masks, the stick words, d around zero and at the extremes, the unsigned byte +0x44A at its edges,
 * +0xAD equal to the animations, any angle, the queue slot including the sentinel; five record placements, two of them over the sound queue and over the sine table) with the paths counted.
 * (3) The calls of the five helpers are observed at their entry (wraps.c; the section "the observed calls" below): the order, every argument, the record window, the sound queue area and its
 * write pointer, the scratchpad, the GTE and the rest of the RAM at each call, in the model and in the C, against each other and (rows) against the literal list `ev` of the row; and one
 * input of one call changed around the real call and put back (bit 0 of +0x175, each argument, the queue pointer, far RAM and scratchpad, a GTE register, a window byte) must be rejected. */
#include "chain.h"
#include "actorhelpers.h"
#include "fullmem.h"

#include "gte_state.h"
#include "wraps.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void Actor_action_jump_land(u8 *rec);
void Actor_stick_step(u8 *rec, s16 idx);
void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table */

#define QBASE 0x000BE4F8u /* Sound_command_queue: the 0x14-byte request records */
#define QSENT 0x000BE6D8u /* Effect_sprite_queue: the sentinel (the write pointer may not reach it) */
#define QPTR 0x00098938u  /* Sound_queue_tail: the write pointer, a PS1 address */
#define QLEN 0x3Cu        /* three slots */
#define QELEN 0x14u       /* the slot at the sentinel */
#define QA(off) (PS1_KSEG0_BASE + (off))
#define TAB 0x00092348u   /* D_80092348 */

/* the record under test: R, a RAM offset (CH_REC for the rows) */
static u32 R = CH_REC;
static u8 *rp(u32 off) {
    return ps1ram + R + off;
}

/* the memory image: the whole RAM and scratchpad, and the GTE's registers */
typedef struct {
    FmImg m;
    u32 gte[64];
} Full;

static void full_save(Full *f) {
    fm_save(&f->m);
    pc_gte_get_regs(f->gte);
}
static void full_load(const Full *f) {
    fm_load(&f->m);
    pc_gte_set_regs((u32 *)f->gte);
}
static int full_equal(const Full *a, const Full *b) {
    return fm_equal(&a->m, &b->m) && memcmp(a->gte, b->gte, sizeof(a->gte)) == 0;
}
static int full_cmp(const char *what, const char *which, const Full *want, const Full *got) {
    u32 k;

    if (fm_cmp(what, which, &want->m, &got->m))
        return 1;
    for (k = 0; k < 64; k++)
        if (want->gte[k] != got->gte[k]) {
            fprintf(stderr, "%s: %s differs from the literal image at GTE register %u: 0x%08X, want 0x%08X\n", what, which, k, got->gte[k], want->gte[k]);
            return 1;
        }
    return 0;
}

/* The deliberately flawed asm-order models: each is the model with one access order, width or constant changed the way a careless reading of the asm would; the checks must reject every one. */
enum {
    F_NONE,
    F_P0_IDX,       /* phase 0: the +0x148 test ignores the byte +0x112 */
    F_P0_BIT1,      /* phase 0: bit 1 of +0x16B instead of bit 0 */
    F_P12_GT,       /* phases 1, 2: the sign test is "> 0" (zero also stays) */
    F_P3_240,       /* phase 3: the threshold 0x240 */
    F_P3_UNSIGNED,  /* phase 3: +0x46 read unsigned */
    F_P4_NO44,      /* phase 4: +0x44 = 0x200 missing */
    F_P6_SWAP,      /* phase 6: the direction words of d = 1 and d = 2 exchanged */
    F_P6_GT,        /* phase 6: the special arm for +0x44A > 0x11 */
    F_P6_SIGNED,    /* phase 6: +0x44A compared as a signed byte */
    F_P6_BYTEA,     /* phase 6: the turn arm stores the BYTE +0xA = 2 (+0xB stays) */
    F_P6_DEFAULT0,  /* phase 6: d outside 0..3 runs d = 0's code */
    F_P7_KEEP112,   /* phase 7: +0x112 not cleared */
    F_P12_STALE,    /* phases 1, 2: the phase byte read before E068 */
    F_P6_NO423A0,   /* phase 6: Actor_action_flags_reset missing */
    F_P0_FULLWORD,  /* phase 0: +0x48 cleared unless the mask holds ALL bits of the word */
    F_P6_SPECIAL_EARLY, /* phase 6, d = 0: the special arm tested before +0x134 */
    F_P6_TURN_46,   /* phase 6: the turn arm leaves +0x46 */
    F_P3_NOFORCE,   /* phase 3: the animation not forced */
    F_P6_FORCE,     /* phase 6: the animation forced */
    F_P7_TURN,      /* phase 7: +0x44A is not cleared */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    int st[9];
    int c0_keep, c0_clear, c0_odd, c0_even, c12_up, c12_neg, c12_clear, c3_hi, c3_else, c6_miss, c6_anim, c6_turn, c6_special, c6_d[5], e068, sentinel;
} Stat;

/* phase 6, the animation arm: 41DDC(anim, 0, 0), then the phase + 1 */
static void m_anim(u8 *r, u32 anim, Stat *st) {
    u32 v0;

    Actor_anim_request(r, (u8)anim, 0, FL(F_P6_FORCE) ? 1 : 0);
    /* PS1-layout: fixture actor record at +0xA. */
    v0 = r[0xA];
    v0 += 1;
    r[0xA] = (u8)v0;
    st->c6_anim++;
}
/* phase 6, the turn arm */
static void m_turn(u8 *r, Stat *st) {
    wr16(r, 0x44, 0x200);
    /* PS1-layout: fixture actor record at +0x9, +0xA. */
    r[9] = 2;
    if (!FL(F_P6_TURN_46))
        wr16(r, 0x46, 0);
    if (FL(F_P6_BYTEA))
        r[0xA] = 2;
    else
        wr16(r, 0xA, 2);
    Actor_anim_request(r, 0x17, 0, 0);
    st->c6_turn++;
}
static void m_special(u8 *r, Stat *st) {
    /* PS1-layout: fixture actor record at +0x9. */
    r[9] = 3;
    wr16(r, 0xA, 1);
    wr16(r, 0x44, 0x300);
    wr16(r, 0x48, 0);
    Actor_anim_request(r, 0x3B, 0, 0);
    st->c6_special++;
}

/* the asm, instruction by instruction: s1 = the mask halfword loaded at entry */
static void model(u8 *r, Stat *st) {
    /* PS1-layout: fixture actor record at +0x11C. */
    u32 s1 = rd16u(r + 0x11C);
    u32 v0, v1, a0, stale;
    s32 d;

    /* PS1-layout: fixture actor record at +0xA. */
    v1 = r[0xA];
    if (!(v1 < 8)) {
        st->st[8]++;
        return;
    }
    st->st[v1]++;
    switch (v1) {
    case 0:
        /* PS1-layout: fixture actor record at +0xA, +0x74, +0xAC, +0xAD, +0x16B, +0x44D. */
        r[0x74] = 1;
        r[0x44D] = 1;
        v0 = r[0xA];
        a0 = r[0xAC];
        v1 = r[0x16B];
        v0 += 2;
        v1 &= FL(F_P0_BIT1) ? 2u : 1u;
        r[0xA] = (u8)v0;
        r[0xAD] = (u8)a0;
        if (v1 != 0) {
            wr16(r, 0x46, (u32)-0x320);
            st->c0_odd++;
        } else {
            wr16(r, 0x46, (u32)-0x1C0);
            st->c0_even++;
        }
        /* PS1-layout: fixture actor record at +0x112. */
        d = (s32)(s8)r[0x112];
        v0 = (u32)d << 3;
        if (FL(F_P0_IDX))
            v0 = 0;
        v0 = rd16u(r + (s32)v0 + 0x148);
        v1 = v0;
        v0 &= s1;
        if (FL(F_P0_FULLWORD) ? (v0 != v1) : (v0 == 0)) {
            wr16(r, 0x48, 0);
            st->c0_clear++;
        } else {
            st->c0_keep++;
        }
        Actor_action_set_flag0(r);
        Actor_anim_request(r, 0x14, 0, 1);
        Actor_stick_step(r, (s16)(s32)(s8)r[0x112]); /* PS1-layout */
        Sound_queue_command(0x92, 0, 0);
        return;
    case 1:
    case 2:
        /* PS1-layout: fixture actor record at +0xA, +0x138. */
        stale = r[0xA];
        Actor_stick_step(r, (s16)(s32)(s8)r[0x112]); /* PS1-layout */
        v0 = rd16u(r + 0x138);
        v0 &= s1;
        if (v0 == 0) {
            /* PS1-layout: fixture actor record at +0xA. */
            v0 = FL(F_P12_STALE) ? stale : r[0xA];
            v0 += 1;
            r[0xA] = (u8)v0;
            st->c12_clear++;
            return;
        }
        /* PS1-layout: fixture actor record at +0x46. */
        v0 = rd16u(r + 0x46);
        v0 += 0x30;
        wr16(r, 0x46, v0);
        v0 <<= 16;
        if ((s32)v0 < (FL(F_P12_GT) ? 1 : 0)) {
            st->c12_neg++;
            return;
        }
        Actor_anim_request(r, 0x15, 0, 1);
        /* PS1-layout: fixture actor record at +0xA, +0x46. */
        v0 = FL(F_P12_STALE) ? stale : r[0xA];
        v0 += 3;
        r[0xA] = (u8)v0;
        st->c12_up++;
        return;
    case 3:
        Actor_stick_step(r, (s16)(s32)(s8)r[0x112]); /* PS1-layout */
        v0 = FL(F_P3_UNSIGNED) ? rd16u(r + 0x46) : (u32)rd16s(r + 0x46);
        v1 = v0;
        v0 = 0u - v0;
        if ((s32)v0 < (FL(F_P3_240) ? 0x240 : 0x241)) {
            Actor_anim_request(r, 0x15, 0, FL(F_P3_NOFORCE) ? 0 : 1);
            /* PS1-layout: fixture actor record at +0xA. */
            v0 = r[0xA];
            wr16(r, 0x46, 0);
            v0 += 2;
            r[0xA] = (u8)v0;
            st->c3_else++;
            return;
        }
        wr16(r, 0x46, v1 + 0x240);
        st->c3_hi++;
        return;
    case 4:
        Actor_anim_request(r, 0x12, 0, 1);
        /* PS1-layout: fixture actor record at +0xA, +0x46, +0xA7. */
        v0 = r[0xA];
        if (!FL(F_P4_NO44))
            wr16(r, 0x44, 0x200);
        v0 += 1;
        r[0xA] = (u8)v0;
        /* fall through */
    default:
        Actor_stick_step(r, (s16)(s32)(s8)r[0x112]); /* PS1-layout */
        v0 = rd16u(r + 0x46);
        v0 += 0x30;
        wr16(r, 0x46, v0);
        return;
    case 6:
        v1 = (u32)(s32)(s8)r[0xA7];
        if (v1 != 0xFFFFFFFFu) {
            st->c6_miss++;
            return;
        }
        if (!FL(F_P6_NO423A0))
            Actor_action_flags_reset(r);
        /* PS1-layout: fixture actor record at +0x112. */
        d = (s32)(s8)r[0x112];
        if (d < 0 || d > 3) {
            if (FL(F_P6_DEFAULT0))
                d = 0;
            else {
                st->c6_d[4]++;
                m_turn(r, st);
                return;
            }
        }
        st->c6_d[d]++;
        /* PS1-layout: fixture actor record at +0x44A. */
        if (d == 0 && FL(F_P6_SPECIAL_EARLY) && r[0x44A] >= 0x11) {
            m_special(r, st);
            return;
        }
        /* PS1-layout: fixture actor record at +0x134. */
        v0 = rd16u(r + 0x134);
        v0 &= s1;
        if (v0 == 0) {
            u32 dir = d == 0 ? 0x124u : d == 1 ? (FL(F_P6_SWAP) ? 0x126u : 0x12Cu) : d == 2 ? (FL(F_P6_SWAP) ? 0x12Cu : 0x126u) : 0x12Eu;

            v0 = rd16u(r + dir);
            v0 &= s1;
            if (v0 != 0) {
                m_turn(r, st);
                return;
            }
        } else if (d == 0) {
            /* PS1-layout: fixture actor record at +0x44A. */
            v0 = r[0x44A];
            if (FL(F_P6_SIGNED) ? ((s32)(s8)v0 >= 0x11) : FL(F_P6_GT) ? (v0 > 0x11) : (v0 >= 0x11)) {
                m_special(r, st);
                return;
            }
        }
        m_anim(r, d == 0 ? 0x2Au : d == 1 ? 0x2Bu : d == 2 ? 0x2Du : 0x2Cu, st);
        return;
    case 7:
        /* PS1-layout: fixture actor record at +0x9, +0xA7, +0x112, +0x44A. */
        v1 = (u32)(s32)(s8)r[0xA7];
        if (v1 != 0xFFFFFFFFu)
            return;
        r[9] = 0;
        wr16(r, 0xA, 0);
        wr16(r, 0x44, 0);
        wr16(r, 0x48, 0);
        if (!FL(F_P7_TURN))
            r[0x44A] = 0;
        Actor_action_set_flag0(r);
        Actor_anim_request(r, 0, 0, 0);
        wr16(r, 0x116, 0);
        if (!FL(F_P7_KEEP112))
            r[0x112] = 0;
        wr16(r, 0xB4, 0);
        return;
    }
}

typedef struct {
    u16 off;
    u8 n; /* 0 ends the list */
    u32 v;
} St;
#define B(o, v) {(o), 1, (v)}
#define H(o, v) {(o), 2, (v)}
#define W(o, v) {(o), 4, (v)}

/* One observed call of a helper, as the asm makes it (hand-derived: the callee, its arguments and the record window at the call's entry = the entry image plus the stores `pre` that precede
 * the call, in the asm's order). The record callees (423A0, 423C8, 41DDC, E068) get the record pointer first, then `arg[0..]` = animation, phase, force (41DDC) or the stick index (E068);
 * Sound_queue_command gets `arg[0..2]` = sound id and its two words. `qfin`: the sound queue is the row's final one (a sound request by an earlier call was made); `fin`: the whole window is the row's
 * final one (nothing in the window changes after this call). The GTE registers at the entry are the row's final ones after Actor_stick_step ran (its own matrix work), else the entry's. */
typedef struct {
    u8 fn;
    s32 arg[3];
    u8 qfin, fin;
    St pre[16];
} Lev;
#define V423A0 {FTO_423A0}
#define V423C8(...) {FTO_423C8, .pre = {__VA_ARGS__}}
#define V41DDC(an, ph, fo, ...) {FTO_41DDC, {an, ph, fo}, .pre = {__VA_ARGS__}}
#define V41DDCQ(an, ph, fo, ...) {FTO_41DDC, {an, ph, fo}, .qfin = 1, .pre = {__VA_ARGS__}}
#define VE068(ix, ...) {FTO_E068, {ix}, .pre = {__VA_ARGS__}}

typedef struct {
    const char *name;
    u8 state;
    u16 mask;
    St in[16];   /* the initial values over the neutral base */
    St out[32];  /* the changes, by hand */
    int lv;      /* E068 ran: 1 + the rotation: only angle 0 here */
    s32 ir2;     /* IR2 = MAC2 of ApplyMatrixLV's second pass */
    int nq;      /* a sound request appended */
    u16 qid;
    int qslot;   /* the write pointer's slot at the start: 0..2, 3 = the sentinel */
    Lev ev[5];   /* the calls of the helpers, in order (fn 0 ends the list) */
} Fx;

/* ApplyMatrixLV leaves RT = the rotation of RotMatrixY(0) on the identity: control registers 0..4 (m00|m01<<16, m02|m10<<16, m11|m12<<16, m20|m21<<16, m22) */
static const u32 rt_words[5] = {0x1000, 0, 0x1000, 0, 0x1000};

/* the neutral base: the whole-RAM pattern, then the bytes the chain reads set so that nothing but the row's fields matters */
static void base_setup(void) {
    u8 *r = rp(0);
    u32 k;

    for (k = 0x124; k < 0x154; k++)
        r[k] = 0;
    /* PS1-layout: fixture actor record at +0x9, +0x74, +0xA4, +0xA7, +0xAC, +0xAD, +0x100, +0x104, +0x112, +0x16B, +0x174, +0x175, +0x177, +0x44A, +0x44D. */
    r[9] = 5;
    r[0x74] = 1;
    r[0x112] = 0;
    wr16(r, 0x116, 0);
    r[0xA7] = 0;
    r[0x16B] = 0;
    wr16(r, 0x44, 0);
    wr16(r, 0x46, 0);
    wr16(r, 0x48, 0);
    wr16(r, 0x56, 0);
    wr16(r, 0x1C, 0);
    wr16(r, 0x1E, 1);
    wr16(r, 0x20, 0);
    wr16(r, 0x22, 2);
    wr16(r, 0x24, 0x8000);
    wr16(r, 0x26, 1);
    r[0xAD] = 0;
    r[0xAC] = 0x21;
    r[0xA4] = 9;
    r[0x175] = 0xA4;
    r[0x174] = 0x66;
    r[0x177] = 0x77;
    r[0x104] = 0x88;
    r[0x100] = 0x99;
    r[0x44A] = 0x10;
    r[0x44D] = 0x55;
}

static void put_st(u8 *p, const St *s) {
    u32 k;

    for (k = 0; k < s->n; k++)
        p[s->off + k] = (u8)(s->v >> (8 * k));
}

static const Fx fixtures[] = {
    {.name = "phase 0, mask 6 meets +0x148 = 0xE: +0x48 kept (0x10) and E068 adds 0x20; +0x16B odd: +0x46 = -0x320; +0xAD = +0xAC first, then the forced 0x14; sound 0x92",
     .state = 0x0, .mask = 0x0006,
     .in = {B(0x16B, 0x03), B(0xAC, 0x21), B(0xAD, 0x33), H(0x48, 0x0010), H(0x148, 0x000E)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0030), W(0x1C, 0x00040000), W(0x20, 0xFFD00000), W(0x24, 0x00018000), H(0x14, 0x0004), H(0x16, 0xFFD0), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), B(0x175, 0xA5)), VE068(0, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0, mask 6 and +0x148 = 8: +0x48 = 0; +0x16B even: -0x1C0; sound slot 2",
     .state = 0x0, .mask = 0x0006,
     .in = {B(0x16B, 0x02), H(0x48, 0x0010), H(0x148, 0x0008)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFE60000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFE6), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92, .qslot = 2,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5)), VE068(0, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0, +0x112 = 1: the phase-0 test and E068 read the second pair (+0x150 = 0xE kept, +0x48 0x10 -> 0x30), the decoy +0x148 = 8 would clear it",
     .state = 0x0, .mask = 0x0006,
     .in = {B(0x112, 0x01), B(0x16B, 0x00), H(0x48, 0x0010), H(0x150, 0x000E), H(0x148, 0x0008)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0030), W(0x1C, 0x00040000), W(0x20, 0xFFE60000), W(0x24, 0x00018000), H(0x14, 0x0004), H(0x16, 0xFFE6), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92, .qslot = 1,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), B(0x175, 0xA5)), VE068(1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0, +0x112 = 0xFF (-1): the pair at +0x140 = 8 gives 6 & 8 = 0: +0x48 = 0; the decoy +0x148 = 0xE would keep it",
     .state = 0x0, .mask = 0x0006,
     .in = {B(0x112, 0xFF), B(0x16B, 0x01), H(0x48, 0x0010), H(0x140, 0x0008), H(0x148, 0x000E)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFD00000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFD0), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), H(0x48, 0x0000)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5)), VE068(-1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0, mask 0, +0x148 = 0xE: +0x48 = 0",
     .state = 0x0, .mask = 0x0000,
     .in = {B(0x16B, 0x00), H(0x48, 0x0010), H(0x148, 0x000E)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFE60000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFE6), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5)), VE068(0, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0, mask 0xFFFF, +0x148 = 0: +0x48 = 0",
     .state = 0x0, .mask = 0xFFFF,
     .in = {B(0x16B, 0xFF), H(0x48, 0x0010), H(0x148, 0x0000)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFD00000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFD0), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92, .qslot = 1,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), H(0x48, 0x0000)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5)), VE068(0, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFCE0), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0, the queue at the sentinel: the sound is dropped, the pointer stays",
     .state = 0x0, .mask = 0x0006,
     .in = {B(0x16B, 0x02), H(0x48, 0x0010), H(0x148, 0x0008)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFE60000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFE6), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .qslot = 3,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5)), VE068(0, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0xA5), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 0 with +0x175 = 0x40 and +0x44 = 0x80 (E068: z = -0x80000)",
     .state = 0x0, .mask = 0x0006,
     .in = {B(0x16B, 0x02), B(0x175, 0x40), H(0x44, 0x0080), H(0x148, 0x0008)},
     .out = {B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0x175, 0x41), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00), H(0x48, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFE60000), W(0x24, 0xFFF98000), H(0x14, 0x0001), H(0x16, 0xFFE6), H(0x18, 0xFFFA), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x92,
     .ev = {V423C8(B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000)), V41DDC(0x14, 0, 1, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0x41)), VE068(0, B(0x74, 0x01), B(0x44D, 0x01), B(0xA, 0x02), H(0x46, 0xFE40), B(0xAD, 0x21), H(0x48, 0x0000), B(0x175, 0x41), B(0xAD, 0xFF), B(0xAC, 0x14), B(0xA4, 0x00)), {FTO_A008, {0x92, 0, 0}, .fin = 1}}},
    {.name = "phase 1, mask meets +0x138, +0x46 0x100 -> 0x130: forced 0x15, the phase + 3; E068 moves +0x20 by 0x100000",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x0100)},
     .out = {H(0x46, 0x0130), B(0xA, 0x04), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, H(0x46, 0x0130), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 1, +0x46 = -0x40 -> -0x10 < 0: stored, the phase stays",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFC0)},
     .out = {H(0x46, 0xFFF0), W(0x1C, 0x00010000), W(0x20, 0xFFFE0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFE), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 1, +0x46 = -0x30 -> 0: not negative: forced 0x15, the phase + 3",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFD0)},
     .out = {H(0x46, 0x0000), B(0xA, 0x04), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0xFFFF0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFF), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, H(0x46, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFFF0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFF), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 1, mask 0x10 and +0x138 = 0x20: no common bit: the phase + 1, +0x46 untouched",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0020), H(0x46, 0x0100)},
     .out = {B(0xA, 0x02), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 1, mask 0 with +0x138 nonzero: the phase + 1",
     .state = 0x1, .mask = 0x0000,
     .in = {H(0x138, 0x0010), H(0x46, 0x0020)},
     .out = {B(0xA, 0x02), W(0x1C, 0x00010000), W(0x20, 0x00040000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0004), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 2, mask meets +0x138, +0x46 0x100 -> 0x130: forced 0x15, the phase + 3; E068 moves +0x20 by 0x100000",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x0100)},
     .out = {H(0x46, 0x0130), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, H(0x46, 0x0130), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 2, +0x46 = -0x40 -> -0x10 < 0: stored, the phase stays",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFC0)},
     .out = {H(0x46, 0xFFF0), W(0x1C, 0x00010000), W(0x20, 0xFFFE0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFE), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 2, +0x46 = -0x30 -> 0: not negative: forced 0x15, the phase + 3",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFD0)},
     .out = {H(0x46, 0x0000), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0xFFFF0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFF), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, H(0x46, 0x0000), W(0x1C, 0x00010000), W(0x20, 0xFFFF0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFF), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 2, mask 0x10 and +0x138 = 0x20: no common bit: the phase + 1, +0x46 untouched",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0020), H(0x46, 0x0100)},
     .out = {B(0xA, 0x03), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 2, mask 0 with +0x138 nonzero: the phase + 1",
     .state = 0x2, .mask = 0x0000,
     .in = {H(0x138, 0x0010), H(0x46, 0x0020)},
     .out = {B(0xA, 0x03), W(0x1C, 0x00010000), W(0x20, 0x00040000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0004), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 1, +0x46 = 0x7FF0 -> 0x8020 (negative as a halfword): stored, the phase stays",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x7FF0)},
     .out = {H(0x46, 0x8020), W(0x1C, 0x00010000), W(0x20, 0x08010000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0801), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 1, mask 0xFFFF and +0x138 = 0x8000: the common bit is the top one",
     .state = 0x1, .mask = 0xFFFF,
     .in = {H(0x138, 0x8000), H(0x46, 0x0040)},
     .out = {H(0x46, 0x0070), B(0xA, 0x04), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, H(0x46, 0x0070), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 2, E068's fall (+0x74 = 0, +9 = 7): forced 0x13, sound 0x93, +9 = 8, +0xA = 6; then +0x46 0x40 -> 0x70: forced 0x15, +0xA = 6 + 3 = 9 (loaded after the call)",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x0040), B(0x74, 0x00), B(0x9, 0x07)},
     .out = {B(0x9, 0x08), B(0xA, 0x09), H(0x46, 0x0070), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 1,
     .ev = {VE068(0), V41DDCQ(0x15, 0, 1, B(0x9, 0x08), H(0x46, 0x0070), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0x0002), H(0xB4, 0x0000), B(0xA, 0x06), B(0xAD, 0xFF), B(0xAC, 0x13), B(0xA4, 0x00))}},
    {.name = "phase 1, E068's fall with +9 = 5 then +0x46 negative: forced 0x16 stays, +0xA = 6",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFC0), B(0x74, 0x00), B(0x9, 0x05)},
     .out = {B(0x9, 0x08), B(0xA, 0x06), H(0x46, 0xFFF0), B(0xAD, 0xFF), B(0xAC, 0x16), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0xFFFE0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFFE), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 2,
     .ev = {VE068(0)}},
    {.name = "phase 2, E068's fall and the mask clear of +0x138: +0xA = 6 + 1 = 7",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0020), H(0x46, 0x0040), B(0x74, 0x00), B(0x9, 0x07)},
     .out = {B(0x9, 0x08), B(0xA, 0x07), B(0xAD, 0xFF), B(0xAC, 0x13), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x93,
     .ev = {VE068(0)}},
    {.name = "phase 2, +0x112 = 1: E068 reads the second stick entry (+0x14C/+0x14E: +0x44 += 0x28; the decoy at +0x144 would subtract)",
     .state = 0x2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), B(0x112, 0x01), H(0x14C, 0x0030), H(0x14E, 0x0010), H(0x144, 0x0030), H(0x146, 0x0000), H(0x44, 0x0100), H(0x46, 0x0040)},
     .out = {H(0x44, 0x0128), H(0x46, 0x0070), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0xFFEF), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(1), V41DDC(0x15, 0, 1, H(0x44, 0x0128), H(0x46, 0x0070), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0xFFEF), H(0xB4, 0x0000))}},
    {.name = "phase 1, +0x112 = 0xFF (-1): stage 1 at +0x13C/+0x13E (+0x44 += 0x28), stage 2 at +0x140 equal to the mask: +0x48 = 0",
     .state = 0x1, .mask = 0x0010,
     .in = {H(0x138, 0x0010), B(0x112, 0xFF), H(0x13C, 0x0030), H(0x13E, 0x0010), H(0x140, 0x0010), H(0x142, 0x0000), H(0x144, 0x0030), H(0x146, 0x0000), H(0x44, 0x0100), H(0x48, 0x0020), H(0x46, 0x0040)},
     .out = {H(0x44, 0x0128), H(0x48, 0x0000), H(0x46, 0x0070), B(0xA, 0x04), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0xFFEF), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(-1), V41DDC(0x15, 0, 1, H(0x44, 0x0128), H(0x48, 0x0000), H(0x46, 0x0070), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0xFFEF), H(0xB4, 0x0000))}},
    {.name = "phase 3, +0x46 = -0x300: -h >= 0x241: +0x46 = -0xC0, the phase stays",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0xFD00)},
     .out = {H(0x46, 0xFF40), W(0x1C, 0x00010000), W(0x20, 0xFFD20000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFD2), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 3, +0x46 = -0x241 (the threshold): +0x46 = -1; E068's low part: IR2 = MAC2 = -0x1000",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0xFDBF)},
     .out = {H(0x46, 0xFFFF), W(0x1C, 0x00010000), W(0x20, 0xFFDDF000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFDE), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .ir2 = -4096,
     .ev = {VE068(0)}},
    {.name = "phase 3, +0x46 = -0x240: -h = 0x240 < 0x241: forced 0x15, +0x46 = 0, the phase + 2",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0xFDC0)},
     .out = {H(0x46, 0x0000), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0xFFDE0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFDE), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, W(0x1C, 0x00010000), W(0x20, 0xFFDE0000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFDE), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 3, +0x46 = 0: the same",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0x0000)},
     .out = {H(0x46, 0x0000), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00020000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0002), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, W(0x1C, 0x00010000), W(0x20, 0x00020000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0002), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 3, +0x46 = 0x100 (positive): the same, +0x46 = 0",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0x0100)},
     .out = {H(0x46, 0x0000), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0), V41DDC(0x15, 0, 1, W(0x1C, 0x00010000), W(0x20, 0x00120000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0012), H(0x18, 0x0002), H(0xB4, 0x0000))}},
    {.name = "phase 3, +0x46 = -0x8000: -h = 0x8000 >= 0x241: +0x46 = -0x7DC0",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0x8000)},
     .out = {H(0x46, 0x8240), W(0x1C, 0x00010000), W(0x20, 0xF8020000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xF802), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 3, E068's fall, then -h >= 0x241: +0xA = 6",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0xFD00), B(0x74, 0x00), B(0x9, 0x07)},
     .out = {B(0x9, 0x08), B(0xA, 0x06), H(0x46, 0xFF40), B(0xAD, 0xFF), B(0xAC, 0x13), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0xFFD20000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0xFFD2), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 1,
     .ev = {VE068(0)}},
    {.name = "phase 3, E068's fall, then the else arm: +0xA = 6 + 2 = 8 (loaded after the call), forced 0x15",
     .state = 0x3, .mask = 0x0000,
     .in = {H(0x46, 0x0000), B(0x74, 0x00), B(0x9, 0x07)},
     .out = {B(0x9, 0x08), B(0xA, 0x08), H(0x46, 0x0000), B(0xAD, 0xFF), B(0xAC, 0x15), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00020000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0002), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 2,
     .ev = {VE068(0), V41DDCQ(0x15, 0, 1, B(0x9, 0x08), W(0x1C, 0x00010000), W(0x20, 0x00020000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0002), H(0x18, 0x0002), H(0xB4, 0x0000), B(0xA, 0x06), B(0xAD, 0xFF), B(0xAC, 0x13), B(0xA4, 0x00))}},
    {.name = "phase 4: forced 0x12, +0x44 = 0x200, the phase 5, then E068 (z = -0x200000) and +0x46 0x40 -> 0x70",
     .state = 0x4, .mask = 0x0000,
     .in = {H(0x46, 0x0040), H(0x44, 0x0011)},
     .out = {H(0x44, 0x0200), B(0xA, 0x05), H(0x46, 0x0070), B(0xAD, 0xFF), B(0xAC, 0x12), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0xFFE18000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0xFFE2), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {V41DDC(0x12, 0, 1), VE068(0, H(0x44, 0x0200), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x12), B(0xA4, 0x00))}},
    {.name = "phase 4 with E068's fall (+9 = 8): forced 0x16 after the phase's 0x12, +0xA = 6",
     .state = 0x4, .mask = 0x0000,
     .in = {H(0x46, 0x0040), B(0x74, 0x00), B(0x9, 0x08)},
     .out = {H(0x44, 0x0200), B(0x9, 0x08), B(0xA, 0x06), H(0x46, 0x0070), B(0xAD, 0xFF), B(0xAC, 0x16), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00060000), W(0x24, 0xFFE18000), H(0x14, 0x0001), H(0x16, 0x0006), H(0x18, 0xFFE2), H(0xB4, 0x0000)},
     .lv = 1, .nq = 1, .qid = 0x93,
     .ev = {V41DDC(0x12, 0, 1), VE068(0, H(0x44, 0x0200), B(0xA, 0x05), B(0xAD, 0xFF), B(0xAC, 0x12), B(0xA4, 0x00))}},
    {.name = "phase 5, angle 0: the vector (+0x48 0x40, +0x46 0x18, +0x44 0x80) = (0x40000, 0x18000, -0x80000)",
     .state = 0x5, .mask = 0x0000,
     .in = {H(0x44, 0x0080), H(0x46, 0x0018), H(0x48, 0x0040)},
     .out = {H(0x46, 0x0048), W(0x1C, 0x00050000), W(0x20, 0x00038000), W(0x24, 0xFFF98000), H(0x14, 0x0005), H(0x16, 0x0004), H(0x18, 0xFFFA), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 5, +0x46 = 0xD: E068's low part IR2 = MAC2 = 0x5000",
     .state = 0x5, .mask = 0x0000,
     .in = {H(0x46, 0x000D)},
     .out = {H(0x46, 0x003D), W(0x1C, 0x00010000), W(0x20, 0x0002D000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0003), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .ir2 = 20480,
     .ev = {VE068(0)}},
    {.name = "phase 5: +0x46 = 0xFFE0 + 0x30 wraps in the halfword: 0x10",
     .state = 0x5, .mask = 0x0000,
     .in = {H(0x46, 0xFFE0)},
     .out = {H(0x46, 0x0010), W(0x1C, 0x00010000), W(0x20, 0x00000000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0000), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1,
     .ev = {VE068(0)}},
    {.name = "phase 5, E068's fall with the queue at the sentinel: the sound is dropped",
     .state = 0x5, .mask = 0x0000,
     .in = {B(0x74, 0x00), B(0x9, 0x07)},
     .out = {B(0x9, 0x08), B(0xA, 0x06), H(0x46, 0x0030), B(0xAD, 0xFF), B(0xAC, 0x13), B(0xA4, 0x00), W(0x1C, 0x00010000), W(0x20, 0x00020000), W(0x24, 0x00018000), H(0x14, 0x0001), H(0x16, 0x0002), H(0x18, 0x0002), H(0xB4, 0x0000)},
     .lv = 1, .qslot = 3,
     .ev = {VE068(0)}},
    {.name = "phase 6, +0xA7 = -1, byte 0: +0x134 and +0x124 clear: the animation 0x2A (not forced), +0xA = 7, +0xAC/+0xA4 copied to +0x104/+0x100 first",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2A), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 0, +0x175 = 0x40 (bit 0 clear): Actor_action_flags_reset leaves it, the animation 0x2A, +0xA = 7",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0x40)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0x40), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2A), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0x40), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 0, +0xAD = 0x2A already: the animation stays (+0xAC = 0x21, +0xA4 = 9), +0xA = 7",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0xAD, 0x2A)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 0, +0x134 clear, +0x124 meets the mask: the turn arm (+0x44 = 0x200, +9 = 2, +0x46 = 0, the halfword +0xA = 2, animation 0x17)",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x124, 0x0010), H(0x44, 0x1111), H(0x46, 0x2222)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 0, +0x124 = 0x20 (no common bit): the animation 0x2A",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x124, 0x0020)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2A), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 0, +0x134 meets, +0x44A = 0x10: the animation 0x2A although +0x124 meets too",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0x0010), H(0x124, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2A), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 0, +0x134 meets, +0x44A = 0x11: the special arm (+9 = 3, the halfword +0xA = 1, +0x44 = 0x300, +0x48 = 0, animation 0x3B)",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0x0010), B(0x44A, 0x11), H(0x48, 0x0077)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000), B(0xAC, 0x3B), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x3B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000))}},
    {.name = "phase 6, byte 0, +0x134 meets, +0x44A = 0xFF (unsigned compare): special",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0x0030), B(0x44A, 0xFF), H(0x48, 0x0077)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000), B(0xAC, 0x3B), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x3B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000))}},
    {.name = "phase 6, byte 0, +0x134 meets, +0x44A = 0x80: special (not a negative byte)",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0x0010), B(0x44A, 0x80), H(0x48, 0x0077)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000), B(0xAC, 0x3B), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x3B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000))}},
    {.name = "phase 6, byte 0, special with +0xAD = 0x3B already: +0xAC and +0xA4 stay",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0x0010), B(0x44A, 0x12), H(0x48, 0x0077), B(0xAD, 0x3B)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000)},
     .ev = {V423A0, V41DDC(0x3B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0x9, 0x03), H(0xA, 0x0001), H(0x44, 0x0300), H(0x48, 0x0000))}},
    {.name = "phase 6, byte 0, +0x134 meets the mask (0x10) only in a bit the mask lacks (0x20): no common bit: the animation path",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0x0020), B(0x44A, 0x40)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2A), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 1, everything clear: the animation 0x2B, +0xA = 7",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x01)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2B), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 1, +0x12C meets: the turn arm",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x01), H(0x12C, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 1, +0x134 and +0x12C meet: the animation 0x2B",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x01), H(0x134, 0x0010), H(0x12C, 0x0010), B(0x44A, 0x80)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2B), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 1, the decoy +0x124 meets but +0x12C does not: the animation 0x2B",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x01), H(0x124, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2B), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2B, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 2, +0x126 meets: the turn arm",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x02), H(0x126, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 2, +0x126 clear: the animation 0x2D",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x02), H(0x12C, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2D), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2D, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 3, +0x12E meets: the turn arm",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x03), H(0x12E, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 3, +0x12E clear: the animation 0x2C",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x03), H(0x126, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2C), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2C, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 3, +0x134 meets: the animation 0x2C",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x03), H(0x134, 0x0010), H(0x12E, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2C), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2C, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, byte 4: the turn arm whatever the masks",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x04), H(0x134, 0x0000), H(0x124, 0x0000), H(0x12C, 0x0000), H(0x126, 0x0000), H(0x12E, 0x0000)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 0x7F: the turn arm whatever the masks",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x7F), H(0x134, 0x0000), H(0x124, 0x0000), H(0x12C, 0x0000), H(0x126, 0x0000), H(0x12E, 0x0000)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 0x80 (-128): the turn arm whatever the masks",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x80), H(0x134, 0x0000), H(0x124, 0x0000), H(0x12C, 0x0000), H(0x126, 0x0000), H(0x12E, 0x0000)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 0xFF (-1): the turn arm whatever the masks",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0xFF), H(0x134, 0x0000), H(0x124, 0x0000), H(0x12C, 0x0000), H(0x126, 0x0000), H(0x12E, 0x0000)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 0xFE (-2): the turn arm whatever the masks",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0xFE), H(0x134, 0x0000), H(0x124, 0x0000), H(0x12C, 0x0000), H(0x126, 0x0000), H(0x12E, 0x0000)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, byte 5, +0x134 meets: still the turn arm",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), B(0x112, 0x05), H(0x134, 0x0010)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002), B(0xAC, 0x17), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x17, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), H(0x44, 0x0200), B(0x9, 0x02), H(0x46, 0x0000), H(0xA, 0x0002))}},
    {.name = "phase 6, mask 0, byte 0, +0x134 = 0xFFFF: no common bit: the animation 0x2A",
     .state = 0x6, .mask = 0x0000,
     .in = {B(0xA7, 0xFF), B(0x175, 0xA5), H(0x134, 0xFFFF)},
     .out = {B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09), B(0xA, 0x07), B(0xAC, 0x2A), B(0xA4, 0x00)},
     .ev = {V423A0, V41DDC(0x2A, 0, 0, B(0x174, 0x00), B(0x177, 0x00), B(0x175, 0xA4), B(0x104, 0x21), B(0x100, 0x09))}},
    {.name = "phase 6, +0xA7 = 0xFE: nothing",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0xFE), H(0x134, 0x0010), B(0x175, 0xA5)},
     .out = {}},
    {.name = "phase 6, +0xA7 = 0x7F: nothing",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0x7F), H(0x134, 0x0010), B(0x175, 0xA5)},
     .out = {}},
    {.name = "phase 6, +0xA7 = 0x00: nothing",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0x00), H(0x134, 0x0010), B(0x175, 0xA5)},
     .out = {}},
    {.name = "phase 6, +0xA7 = 0x01: nothing",
     .state = 0x6, .mask = 0x0010,
     .in = {B(0xA7, 0x01), H(0x134, 0x0010), B(0x175, 0xA5)},
     .out = {}},
    {.name = "phase 7, +0xA7 = -1: the reset (the animation 0 not forced: +0xAD = 5 differs: +0xAC = 0, +0xA4 = 0)",
     .state = 0x7, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), H(0x44, 0x0055), H(0x48, 0x0066), B(0x44A, 0x77), H(0x116, 0x1234), B(0x112, 0x07), H(0xB4, 0x0055), B(0xAD, 0x05)},
     .out = {B(0x9, 0x00), H(0xA, 0x0000), H(0x44, 0x0000), H(0x48, 0x0000), B(0x44A, 0x00), B(0x175, 0xA5), H(0x116, 0x0000), B(0x112, 0x00), H(0xB4, 0x0000), B(0xAC, 0x00), B(0xA4, 0x00)},
     .ev = {V423C8(B(0x9, 0x00), H(0xA, 0x0000), H(0x44, 0x0000), H(0x48, 0x0000), B(0x44A, 0x00)), V41DDC(0, 0, 0, B(0x9, 0x00), H(0xA, 0x0000), H(0x44, 0x0000), H(0x48, 0x0000), B(0x44A, 0x00), B(0x175, 0xA5))}},
    {.name = "phase 7, +0xAD = 0 already: +0xAC and +0xA4 stay",
     .state = 0x7, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), H(0x44, 0x0055), H(0x48, 0x0066), B(0x44A, 0x77), H(0x116, 0x1234), B(0x112, 0x07), H(0xB4, 0x0055), B(0xAD, 0x00)},
     .out = {B(0x9, 0x00), H(0xA, 0x0000), H(0x44, 0x0000), H(0x48, 0x0000), B(0x44A, 0x00), B(0x175, 0xA5), H(0x116, 0x0000), B(0x112, 0x00), H(0xB4, 0x0000)},
     .ev = {V423C8(B(0x9, 0x00), H(0xA, 0x0000), H(0x44, 0x0000), H(0x48, 0x0000), B(0x44A, 0x00)), V41DDC(0, 0, 0, B(0x9, 0x00), H(0xA, 0x0000), H(0x44, 0x0000), H(0x48, 0x0000), B(0x44A, 0x00), B(0x175, 0xA5))}},
    {.name = "phase 7, +0xA7 = 0xFE: nothing",
     .state = 0x7, .mask = 0x0010,
     .in = {B(0xA7, 0xFE), B(0xAD, 0x05), B(0x112, 0x07)},
     .out = {}},
    {.name = "phase 7, +0xA7 = 0x7F: nothing",
     .state = 0x7, .mask = 0x0010,
     .in = {B(0xA7, 0x7F), B(0xAD, 0x05), B(0x112, 0x07)},
     .out = {}},
    {.name = "phase 7, +0xA7 = 0x00: nothing",
     .state = 0x7, .mask = 0x0010,
     .in = {B(0xA7, 0x00), B(0xAD, 0x05), B(0x112, 0x07)},
     .out = {}},
    {.name = "phase 7, +0xA7 = 0x01: nothing",
     .state = 0x7, .mask = 0x0010,
     .in = {B(0xA7, 0x01), B(0xAD, 0x05), B(0x112, 0x07)},
     .out = {}},
    {.name = "phase 0x08: nothing",
     .state = 0x8, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), H(0x138, 0x0010), B(0x74, 0x00), H(0x46, 0x0100)},
     .out = {}},
    {.name = "phase 0x09: nothing",
     .state = 0x9, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), H(0x138, 0x0010), B(0x74, 0x00), H(0x46, 0x0100)},
     .out = {}},
    {.name = "phase 0x80: nothing",
     .state = 0x80, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), H(0x138, 0x0010), B(0x74, 0x00), H(0x46, 0x0100)},
     .out = {}},
    {.name = "phase 0xFF: nothing",
     .state = 0xFF, .mask = 0x0010,
     .in = {B(0xA7, 0xFF), H(0x138, 0x0010), B(0x74, 0x00), H(0x46, 0x0100)},
     .out = {}},
};

static void build_want(const Fx *x, const Full *init, Full *want) {
    u32 k, p;

    memcpy(want, init, sizeof(*want));
    for (k = 0; k < sizeof(x->out) / sizeof(x->out[0]) && x->out[k].n; k++)
        put_st(want->m.ram + R, &x->out[k]);
    if (x->nq) {
        u8 *slot = want->m.ram + QBASE + 0x14u * (u32)x->qslot;

        /* PS1-layout: fixture queue slot at +0x0, +0x2, +0x3, +0x4. */
        slot[0] = 0;
        slot[2] = (u8)x->qid;
        slot[3] = (u8)(x->qid >> 8);
        memset(slot + 4, 0, 8);
        memcpy(&p, init->m.ram + QPTR, 4);
        p += 0x14;
        memcpy(want->m.ram + QPTR, &p, 4);
    }
    if (x->lv) {
        u32 ir = (u32)x->ir2;
        s32 g = x->ir2 > 0 ? (x->ir2 >> 7 > 31 ? 31 : x->ir2 >> 7) : 0;

        for (k = 0; k < 5; k++)
            want->gte[32 + k] = rt_words[k];
        want->gte[9] = 0;
        want->gte[10] = ir;
        want->gte[11] = 0;
        want->gte[25] = 0;
        want->gte[26] = ir;
        want->gte[27] = 0;
        want->gte[28] = want->gte[29] = (u32)g << 5;
        want->gte[32 + 31] = 0;
    }
}

/* the kinds of input control (below, run_control) */
enum { CT_NONE, CT_BIT175, CT_ARG, CT_QPTR, CT_FARRAM, CT_FARSCR, CT_GTE, CT_WIN, CT_N };
typedef struct {
    unsigned n_cases, st[9], c0_keep, c0_clear, c0_odd, c0_even, c12_up, c12_neg, c12_clear, c3_hi, c3_else, c6_miss, c6_anim, c6_turn, c6_special, c6_d[5], e068, sentinel, n_place[5];
    unsigned n_far, n_far_ok, n_untouched;
    unsigned nev[FTO_N], n_ctl[CT_N], n_ctl_ok[CT_N], inv_b175_423a0, inv_force;
} Counts;
static Counts ct;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW];

/* whole RAM, scratchpad and GTE: the base (pattern fill and the sine table), the entry image of a run, the results of the C and the model, the literal image, a flawed model's result */
static Full im_base, im_entry, im_c, im_m, im_want, im_f;

static void gte_pattern(void) {
    u32 g[64], k;

    for (k = 0; k < 64; k++)
        g[k] = rng();
    pc_gte_set_regs(g);
}

static void queue_pattern(int slot) {
    u32 k, p;

    for (k = 0; k < QLEN; k++)
        ps1ram[QBASE + k] = (u8)(0xC3 + 5 * k);
    for (k = 0; k < QELEN; k++)
        ps1ram[QSENT + k] = (u8)(0x6B + 3 * k);
    p = slot == 3 ? QA(QSENT) : QA(QBASE + 0x14u * (u32)slot);
    memcpy(ps1ram + QPTR, &p, 4);
}

static void fill_sine(void) {
    int i;

    for (i = 0; i < 1025; i++) {
        s16 v = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));

        memcpy(ps1ram + TAB + 2u * (u32)i, &v, 2);
    }
}

/* ---- the observed calls of the helpers (wraps.c, ft_obs_pre / ft_obs_post): Actor_action_flags_reset, Actor_action_set_flag0, Actor_anim_request, Actor_stick_step and Sound_queue_command ----
 * Each call of one of the five, from the model and from the C, is recorded at its entry: the callee, the arguments it was given (a record pointer as the host pointer), the record window
 * (EVWIN bytes), the whole sound queue area and its write pointer, the scratchpad, the GTE registers, and whether every other RAM byte still equals the run's entry image: with the first
 * three of those a helper's whole input is in the record (the bytes it reads are all in the window; Actor_stick_step also reads the sine table and writes the GTE and the scratchpad, which
 * the entry image and the snapshots cover), so a changed input byte shows at the call whatever the final image says. The calls are compared (1) between the model and the C, in order, and
 * (2) with the row's literal list `ev` (Lev). The sound queue's followed pointer is checked at every request: 4-byte aligned, a slot of the queue or its sentinel, the 0xC bytes it
 * stores into the queue. The compiled calls are real calls (the functest-only copy of actor_actions.c is built without inlining, tools/pc/configure_pc.py FUNCTEST_DOUBLES), so
 * nothing bypasses the observer; a call that is missing is a failed row. Controls (below) change an input of one call around the real compiled callee and restore it, and must be rejected. */
#define EVWIN 0x460u
#define QXLEN (QSENT + QELEN - QBASE) /* the whole sound queue area: the slots and the sentinel slot */
#define EVMAX 12

typedef struct {
    int fn, depth;
    long long a[4];
    u8 win[EVWIN], q[QXLEN];
    u32 qptr;
    u8 scr[PS1_SCRATCH_SIZE];
    u32 gte[64];
    int rest; /* every RAM byte outside the window, the queue area and the write pointer still equals the run's entry image */
} Ev;
static Ev evlog[2][EVMAX]; /* 0: the model, 1: the C */
static int evn[2], evcur, evdepth, evover;

/* the controls: one input changed around one real call (the `ord`-th call of depth 0, in the runs of `runs`: bit 0 the model, bit 1 the C) and put back after it */
static struct {
    int kind, ord, arg, runs;
} ctl;
static int ctl_seen, ctl_pending;
static u8 ctl_b8;
static u32 ctl_w32;

static int rest_same(void) {
    u32 ex[3][2] = {{R, R + EVWIN}, {QBASE, QBASE + QXLEN}, {QPTR, QPTR + 4}}, pos = 0, i, j;

    for (i = 0; i < 3; i++)
        for (j = i + 1; j < 3; j++)
            if (ex[j][0] < ex[i][0]) {
                u32 t0 = ex[i][0], t1 = ex[i][1];

                ex[i][0] = ex[j][0];
                ex[i][1] = ex[j][1];
                ex[j][0] = t0;
                ex[j][1] = t1;
            }
    for (i = 0; i < 3; i++) {
        if (ex[i][0] > pos && memcmp(ps1ram + pos, im_entry.m.ram + pos, ex[i][0] - pos) != 0)
            return 0;
        if (ex[i][1] > pos)
            pos = ex[i][1];
    }
    return memcmp(ps1ram + pos, im_entry.m.ram + pos, PS1_RAM_SIZE - pos) == 0;
}

static void ctl_apply(int fn, long long a[4]) {
    u32 g[64];

    switch (ctl.kind) {
    case CT_BIT175:
        ctl_b8 = ps1ram[R + 0x175];
        ps1ram[R + 0x175] ^= 1;
        break;
    case CT_ARG:
        a[ctl.arg] += ctl.arg == 0 && fn != FTO_A008 ? 4 : 1;     /* the record pointer moves by a word: the real helper reads halfwords and words through it, an odd address would be undefined behaviour in the helper itself */
        break;
    case CT_QPTR:
        memcpy(&ctl_w32, ps1ram + QPTR, 4);
        g[0] = ctl_w32 + 4;
        memcpy(ps1ram + QPTR, g, 4);
        break;
    case CT_FARRAM:
        ps1ram[FM_FAR_RAM] ^= 0x5A;
        break;
    case CT_FARSCR:
        g_scratch[FM_FAR_SCR] ^= 0x5A;
        break;
    case CT_GTE:
        pc_gte_get_regs(g);
        g[5] ^= 0x1000;
        pc_gte_set_regs(g);
        break;
    case CT_WIN:
        ps1ram[R + 0x400] ^= 0x5A;
        break;
    default:
        break;
    }
    ctl_pending = 1;
}

/* the change is taken back after the call: the one bit to its original value (a helper that writes the byte keeps its own result in the other bits), the write pointer by the 4 it was moved */
static void ctl_undo(void) {
    u32 g[64], p;

    switch (ctl.kind) {
    case CT_BIT175:
        ps1ram[R + 0x175] = (u8)((ps1ram[R + 0x175] & 0xFE) | (ctl_b8 & 1));
        break;
    case CT_QPTR:
        memcpy(&p, ps1ram + QPTR, 4);
        p -= 4;
        memcpy(ps1ram + QPTR, &p, 4);
        break;
    case CT_FARRAM:
        ps1ram[FM_FAR_RAM] ^= 0x5A;
        break;
    case CT_FARSCR:
        g_scratch[FM_FAR_SCR] ^= 0x5A;
        break;
    case CT_GTE:
        pc_gte_get_regs(g);
        g[5] ^= 0x1000;
        pc_gte_set_regs(g);
        break;
    case CT_WIN:
        ps1ram[R + 0x400] ^= 0x5A;
        break;
    default:
        break;
    }
}

static void obs_pre(int fn, long long a[4]) {
    int d = evdepth++;
    Ev *e;

    if (d == 0) {
        int ord = ctl_seen++;

        if (ctl.kind != CT_NONE && ord == ctl.ord && (ctl.runs & (1 << evcur)) != 0)
            ctl_apply(fn, a);
    }
    if (evn[evcur] >= EVMAX) {
        evover = 1;
        return;
    }
    e = &evlog[evcur][evn[evcur]++];
    e->fn = fn;
    e->depth = d;
    memcpy(e->a, a, sizeof(e->a));
    memcpy(e->win, ps1ram + R, EVWIN);
    memcpy(e->q, ps1ram + QBASE, QXLEN);
    memcpy(&e->qptr, ps1ram + QPTR, 4);
    memcpy(e->scr, g_scratch, sizeof(e->scr));
    pc_gte_get_regs(e->gte);
    e->rest = rest_same();
}

static void obs_post(int fn) {
    (void)fn;
    evdepth--;
    if (evdepth == 0 && ctl_pending) {
        ctl_undo();
        ctl_pending = 0;
    }
}

static const char *evname(int fn) {
    static const char *const n[FTO_N] = {"?", "Actor_action_flags_reset", "Actor_action_set_flag0", "Actor_anim_request", "Actor_stick_step", "Sound_queue_command"};

    return fn > 0 && fn < FTO_N ? n[fn] : "?";
}

/* the sound queue's write pointer as Sound_queue_command follows it: 4-byte aligned, the sentinel or a slot of the queue, and then the 0xC bytes it stores (and the pointer word) inside the queue area */
static int q_ok(u32 p) {
    u32 o;

    if ((p & 3u) != 0)
        return 0;
    if (p == QA(QSENT))
        return 1;
    if (p < QA(QBASE))
        return 0;
    o = p - QA(QBASE);
    return o % QELEN == 0 && o + 0xCu <= QLEN && (QPTR & 3u) == 0;
}

#define EVFAIL(...)                                  \
    do {                                             \
        if (verbose) {                               \
            fprintf(stderr, "%s: %s: ", what, which); \
            fprintf(stderr, __VA_ARGS__);            \
            fputc('\n', stderr);                     \
        }                                            \
        return 0;                                    \
    } while (0)

/* the calls of a run against the row's literal list; 1 when they agree */
static int ev_lit(const Fx *x, const Ev *e, int n, const char *what, const char *which, int verbose) {
    int i = 0, k, seen_e068 = 0;

    for (k = 0; k < 5 && x->ev[k].fn; k++) {
        const Lev *l = &x->ev[k];
        const Ev *g;
        const Full *qs = l->qfin ? &im_want : &im_entry;
        const u32 *gw = seen_e068 && x->lv ? im_want.gte : im_entry.gte;
        u8 w[EVWIN];
        u32 j;

        while (i < n && e[i].depth != 0)
            i++;
        if (i >= n)
            EVFAIL("call %d (%s) is missing, %d call(s) seen", k, evname(l->fn), n);
        g = &e[i++];
        if (g->fn != l->fn)
            EVFAIL("call %d is %s, want %s", k, evname(g->fn), evname(l->fn));
        if (l->fn != FTO_A008 && g->a[0] != (long long)(intptr_t)rp(0))
            EVFAIL("call %d (%s): the record pointer is %p, want %p", k, evname(l->fn), (void *)(intptr_t)g->a[0], (void *)rp(0));
        for (j = 0; j < 3; j++)
            if (g->a[(l->fn == FTO_A008 ? 0 : 1) + j] != l->arg[j])
                EVFAIL("call %d (%s): argument %u is %lld, want %d", k, evname(l->fn), j, g->a[(l->fn == FTO_A008 ? 0 : 1) + j], l->arg[j]);
        memcpy(w, (l->fin ? im_want.m.ram : im_entry.m.ram) + R, EVWIN);
        for (j = 0; j < sizeof(l->pre) / sizeof(l->pre[0]) && l->pre[j].n; j++)
            put_st(w, &l->pre[j]);
        for (j = 0; j < EVWIN; j++)
            if (w[j] != g->win[j])
                EVFAIL("call %d (%s): record byte +0x%X is 0x%02X at the call, want 0x%02X", k, evname(l->fn), j, g->win[j], w[j]);
        if (memcmp(qs->m.ram + QBASE, g->q, QXLEN) != 0)
            EVFAIL("call %d (%s): the sound queue differs from the literal one", k, evname(l->fn));
        if (memcmp(qs->m.ram + QPTR, &g->qptr, 4) != 0)
            EVFAIL("call %d (%s): the queue write pointer is 0x%08X", k, evname(l->fn), g->qptr);
        if (memcmp(im_entry.m.scr, g->scr, sizeof(g->scr)) != 0)
            EVFAIL("call %d (%s): the scratchpad differs from the entry image", k, evname(l->fn));
        if (memcmp(gw, g->gte, sizeof(g->gte)) != 0)
            EVFAIL("call %d (%s): the GTE registers differ from the literal ones", k, evname(l->fn));
        if (!g->rest)
            EVFAIL("call %d (%s): RAM outside the record window and the queue differs from the entry image", k, evname(l->fn));
        if (l->fn == FTO_A008 && !q_ok(g->qptr))
            EVFAIL("call %d: the sound queue pointer 0x%08X is no slot of the queue (aligned, inside)", k, g->qptr);
        if (l->fn == FTO_E068)
            seen_e068 = 1;
    }
    for (; i < n; i++)
        if (e[i].depth == 0)
            EVFAIL("an extra call of %s", evname(e[i].fn));
    return 1;
}

/* the model's calls against the C's, all of them (nested ones too), every recorded input */
static int ev_same(int na, const Ev *a, int nb, const Ev *b, const char *what, const char *which, int verbose) {
    int i;

    if (na != nb)
        EVFAIL("the model made %d calls, the C %d", na, nb);
    for (i = 0; i < na; i++) {
        if (a[i].fn != b[i].fn || a[i].depth != b[i].depth)
            EVFAIL("call %d: %s (depth %d) against %s (depth %d)", i, evname(a[i].fn), a[i].depth, evname(b[i].fn), b[i].depth);
        if (memcmp(a[i].a, b[i].a, sizeof(a[i].a)) != 0)
            EVFAIL("call %d (%s): the arguments differ", i, evname(a[i].fn));
        if (memcmp(a[i].win, b[i].win, EVWIN) != 0)
            EVFAIL("call %d (%s): the record window differs", i, evname(a[i].fn));
        if (memcmp(a[i].q, b[i].q, QXLEN) != 0 || a[i].qptr != b[i].qptr)
            EVFAIL("call %d (%s): the sound queue differs", i, evname(a[i].fn));
        if (memcmp(a[i].scr, b[i].scr, sizeof(a[i].scr)) != 0)
            EVFAIL("call %d (%s): the scratchpad differs", i, evname(a[i].fn));
        if (memcmp(a[i].gte, b[i].gte, sizeof(a[i].gte)) != 0)
            EVFAIL("call %d (%s): the GTE registers differ", i, evname(a[i].fn));
        if (a[i].rest != b[i].rest)
            EVFAIL("call %d (%s): the rest of the RAM differs", i, evname(a[i].fn));
    }
    return 1;
}

/* what holds for every run, row or random case: the record pointer, the rest of the RAM untouched until the calls, a valid queue pointer at each sound request, no overflow of the log */
static int ev_valid(const Ev *e, int n, const char *what, const char *which, int verbose) {
    int i;

    if (evover)
        EVFAIL("more than %d calls", EVMAX);
    for (i = 0; i < n; i++) {
        if (e[i].fn != FTO_A008 && e[i].a[0] != (long long)(intptr_t)rp(0))
            EVFAIL("call %d (%s): the record pointer is wrong", i, evname(e[i].fn));
        if (!e[i].rest)
            EVFAIL("call %d (%s): RAM outside the record window and the queue differs from the entry image", i, evname(e[i].fn));
        if (e[i].fn == FTO_A008 && !q_ok(e[i].qptr))
            EVFAIL("call %d: the sound queue pointer 0x%08X is no slot of the queue (aligned, inside)", i, e[i].qptr);
    }
    return 1;
}

/* runs the model, then the C, from the entry image (taken now); fills im_m and im_c; the entry image is put back after each run */
static void run_both(Stat *st) {
    full_save(&im_entry);
    flaw = F_NONE;
    memset(st, 0, sizeof(*st));
    evn[0] = evn[1] = 0;
    evover = 0;
    ft_obs_pre = obs_pre;
    ft_obs_post = obs_post;
    evcur = 0;
    evdepth = 0;
    ctl_seen = 0;
    ctl_pending = 0;
    model(rp(0), st);
    full_save(&im_m);
    full_load(&im_entry);
    evcur = 1;
    evdepth = 0;
    ctl_seen = 0;
    ctl_pending = 0;
    Actor_action_jump_land(rp(0));
    ft_obs_pre = NULL;
    ft_obs_post = NULL;
    full_save(&im_c);
    full_load(&im_entry);
}

/* a flawed model on the entry image: counted as rejected when its whole result differs from the C's (im_c, filled by run_both); the entry image is put back */
static void run_flawed(int f) {
    Stat junk;

    flaw = f;
    memset(&junk, 0, sizeof(junk));
    model(rp(0), &junk);
    flaw = F_NONE;
    full_save(&im_f);
    full_load(&im_entry);
    flawruns[f]++;
    if (!full_equal(&im_f, &im_c))
        rej[f]++;
}

static void count_far(const Full *want, Full *c, Full *m) {
    ct.n_far_ok += (unsigned)fm_far_controls(&want->m, &c->m, &m->m, &ct.n_far);
}

/* one control: the `kind` applied at the `ord`-th call of the row, with `arg` the argument to change (CT_ARG), in the runs `runs` (bit 0 the model, bit 1 the C). It must be rejected: by the
 * model-against-C comparison of the calls when only the C had it, by the literal list in every case. Returns the number of controls run (1). The final image is looked at too, to count
 * the controls the images alone cannot see (a change the helper undoes or ignores). */
static void run_control(const Fx *x, int ord, int fn, int kind, int arg, int runs) {
    static Stat st;
    int lit_c, lit_m, same, rejected;
    int img;

    ctl.kind = kind;
    ctl.ord = ord;
    ctl.arg = arg;
    ctl.runs = runs;
    run_both(&st);
    ctl.kind = CT_NONE;
    lit_c = ev_lit(x, evlog[1], evn[1], x->name, "control", 0);
    lit_m = ev_lit(x, evlog[0], evn[0], x->name, "control", 0);
    same = ev_same(evn[0], evlog[0], evn[1], evlog[1], x->name, "control", 0);
    img = full_equal(&im_want, &im_c);
    if (runs == 2)
        rejected = !lit_c && lit_m && !same;
    else
        rejected = !lit_c && !lit_m && same;
    FT_CHECK(rejected);
    if (!rejected)
        fprintf(stderr, "%s: the control %d (call %d %s, argument %d, runs %d) was not rejected: literal C %d, literal model %d, model == C %d\n", x->name, kind, ord, evname(fn), arg, runs, lit_c, lit_m, same);
    ct.n_ctl[kind]++;
    ct.n_ctl_ok[kind] += rejected;
    if (rejected && img && kind == CT_BIT175 && fn == FTO_423A0)
        ct.inv_b175_423a0++;
    if (rejected && img && kind == CT_ARG && fn == FTO_41DDC && arg == 3 && x->ev[ord].arg[2] == 1)
        ct.inv_force++;
}

/* every control on every call of a row */
static void run_controls(const Fx *x) {
    int k, kind, j;

    for (k = 0; k < 5 && x->ev[k].fn; k++) {
        int fn = x->ev[k].fn;
        int a1 = fn == FTO_A008 ? 2 : fn == FTO_41DDC ? 3 : fn == FTO_E068 ? 1 : 0; /* the last argument to change; the record callees' index 0 is the record pointer */

        for (kind = CT_BIT175; kind < CT_N; kind++) {
            if (kind == CT_QPTR && fn != FTO_A008)
                continue;
            if (kind == CT_ARG) {
                for (j = 0; j <= a1; j++) {
                    run_control(x, k, fn, kind, j, 2);
                    run_control(x, k, fn, kind, j, 3);
                }
                continue;
            }
            run_control(x, k, fn, kind, 0, 2);
            if (kind == CT_BIT175)
                run_control(x, k, fn, kind, 0, 3);
        }
    }
}

static void fx_run(const Fx *x) {
    static Stat st;
    u32 k;
    int ok, f;

    R = CH_REC;
    full_load(&im_base);
    base_setup();
    rp(0)[0xA] = x->state;
    wr16(rp(0), 0x11C, x->mask);
    for (k = 0; k < sizeof(x->in) / sizeof(x->in[0]) && x->in[k].n; k++)
        put_st(rp(0), &x->in[k]);
    gte_pattern();
    queue_pattern(x->qslot);
    run_both(&st);
    build_want(x, &im_entry, &im_want);
    ok = !full_cmp(x->name, "the C", &im_want, &im_c) && !full_cmp(x->name, "the model", &im_want, &im_m);
    if (!ok)
        fx_fail++;
    FT_CHECK(ok);
    /* the calls of the helpers: the literal list, the model against the C, and what holds for every run */
    ok = ev_lit(x, evlog[1], evn[1], x->name, "the C", 1) && ev_lit(x, evlog[0], evn[0], x->name, "the model", 1) &&
         ev_same(evn[0], evlog[0], evn[1], evlog[1], x->name, "the C against the model", 1) && ev_valid(evlog[1], evn[1], x->name, "the C", 1) && ev_valid(evlog[0], evn[0], x->name, "the model", 1);
    if (!ok)
        fx_fail++;
    FT_CHECK(ok);
    for (k = 0; k < (u32)evn[1]; k++)
        ct.nev[evlog[1][k].fn]++;
    /* the collateral-store controls: on the record window, and far away (RAM +0x1F0010, scratchpad +0x1F00); the literal comparison must reject each */
    FT_CHECK(fi_control(im_want.m.ram + R, im_c.m.ram + R, im_m.m.ram + R, 0x460));
    count_far(&im_want, &im_c, &im_m);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    run_controls(x);
}

static u32 pick16(void) {
    static const u16 set[] = {0, 0x10, 0x20, 0x30, 0x40, 0x0F, 0x1000, 0x8000};
    u32 r = rng();

    return r % 4 == 0 ? (r >> 8) & 0xFFFFu : set[(r >> 4) % (sizeof(set) / sizeof(set[0]))];
}

/* a stick or direction word: often meeting the mask, in all or some of its bits */
static u32 pickw(u32 mask) {
    u32 r = rng() % 6;

    if (r == 0)
        return mask;
    if (r == 1)
        return mask | pick16();
    if (r == 2)
        return mask & rng();
    return (pick16());
}

static s32 pickv(void) {
    static const s32 edge[] = {0, 8, -8, 0x30, -0x30, 0x40, -0x40, 0x241, -0x241, -0x240, 0x240, 0x7FFF, -0x8000, 0x28, 0x280, -0x280, 0x1C0, 0x0D, -0x0D, 1, -1};
    u32 r = rng();

    if (r % 3 == 0)
        return edge[(r >> 4) % (sizeof(edge) / sizeof(edge[0]))];
    return (s16)((rng() >> 8) % 0x700u) - 0x380;
}

static const u32 placements[5] = {CH_REC, 0x00130000u, 0x00124004u, QBASE - 0x100u /* the sound queue inside the record */, TAB - 0x200u /* the sine table inside the record */};

static void run_case(void) {
    static Stat st;
    u8 *r;
    u32 k, t, mask, pl;
    char what[32];
    int f;
    static const u8 anims[] = {0x2A, 0x2B, 0x2C, 0x2D, 0x17, 0x3B, 0, 0x14, 0x15, 0x12, 0x13, 0x16};
    static const u8 b44a[] = {0x10, 0x11, 0x12, 0x80, 0xFF, 0, 0x7F};

    full_load(&im_base);
    pl = rng() % 5;
    R = placements[pl];
    base_setup();
    r = rp(0);
    t = rng() % 20;
    /* PS1-layout: fixture actor record at +0x9, +0xA, +0x74, +0xA4, +0xA7, +0xAC, +0xAD, +0x112, +0x16B, +0x174, +0x175, +0x177, +0x44A, +0x44D. */
    r[0xA] = t < 4 ? (u8)(rng() % 3) : t < 7 ? 3 : t < 8 ? (u8)(4 + rng() % 2) : t < 15 ? 6 : t < 17 ? 7 : t < 19 ? (u8)(8 + rng() % 3) : (u8)(0x80 + rng() % 128);
    mask = pick16();
    wr16(r, 0x11C, mask);
    for (k = 0x124; k < 0x154; k += 2)
        wr16(r, (s32)k, pickw(mask));
    wr16(r, 0x138, pickw(mask));
    r[0x112] = rng() % 6 ? (u8)rnd(-2, 4) : rng() % 2 ? (u8)(0x7F + rng() % 3) : (u8)rng();
    r[0x74] = rng() % 3 == 0 ? 0 : rng() % 6 == 0 ? (u8)rng() : 1;
    r[9] = rng() % 3 == 0 ? 7 : rng() % 2 ? 5 : (u8)rng();
    r[0xA7] = rng() % 6 ? 0xFF : (u8)rng();
    r[0x16B] = (u8)rng();
    r[0x44A] = rng() % 4 ? b44a[rng() % sizeof(b44a)] : (u8)rng();
    r[0xAD] = rng() % 3 ? anims[rng() % sizeof(anims)] : (u8)rng();
    r[0xAC] = (u8)rng();
    r[0xA4] = (u8)rng();
    r[0x44D] = (u8)rng();
    r[0x174] = (u8)rng();
    r[0x175] = (u8)rng();
    r[0x177] = (u8)rng();
    wr16(r, 0x44, (u32)pickv());
    wr16(r, 0x46, (u32)pickv());
    wr16(r, 0x48, (u32)pickv());
    wr16(r, 0x56, rng() % 2 ? (u32)(rng() % 4) * 0x400u : rng());
    wr16(r, 0x116, rng() % 3 ? 0 : rng());
    wr16(r, 0xB4, rng() % 4 ? (u32)rnd(-0x30, 0x30) : rng());
    for (k = 0; k < 3; k++) {
        s32 p = (s32)rng() >> 3;

        /* PS1-layout: fixture actor record at +0x1C. */
        memcpy(r + 0x1C + 4 * k, &p, 4);
    }
    /* the thresholds: the sign of +0x46 + 0x30 at zero, the phase 3 comparison at 0x240 / 0x241, the unsigned byte +0x44A at 0x11 with +0x134 meeting the mask or not */
    t = rng() % 8;
    /* PS1-layout: fixture actor record at +0xA. */
    if (t < 3 && r[0xA] >= 1 && r[0xA] <= 3) {
        mask |= 0x10;
        wr16(r, 0x11C, mask);
        wr16(r, 0x138, mask);
        /* PS1-layout: fixture actor record at +0xA. */
        wr16(r, 0x46, r[0xA] == 3 ? (t == 0 ? 0xFDBFu : t == 1 ? 0xFDC0u : 0xFDC1u) : (t == 0 ? 0xFFD0u : t == 1 ? 0xFFCFu : 0xFFD1u));
    /* PS1-layout: fixture actor record at +0xA. */
    } else if (t < 6 && r[0xA] == 6) {
        u32 d = t < 3 ? 0 : 1 + rng() % 3;

        /* PS1-layout: fixture actor record at +0xA7, +0x112, +0x44A. */
        r[0xA7] = 0xFF;
        r[0x112] = (u8)d;
        r[0x44A] = (u8)(t == 2 ? 0x10 : t < 3 ? 0x11 : rng());
        mask |= 0x10;
        wr16(r, 0x11C, mask);
        wr16(r, 0x134, t == 0 || t == 2 ? mask : 0);
        wr16(r, d == 0 ? 0x124 : d == 1 ? 0x12C : d == 2 ? 0x126 : 0x12E, rng() % 2 ? 0 : mask);
    }
    gte_pattern();
    queue_pattern(rng() % 5 == 0 ? 3 : (int)(rng() % 3));
    run_both(&st);
    ct.n_place[pl]++;
    {
        int ok = full_equal(&im_c, &im_m), evok;

        if (!ok) {
            snprintf(what, sizeof(what), "random case %u", ct.n_cases);
            (void)full_cmp(what, "the C", &im_m, &im_c);
        }
        FT_CHECK(ok);
        snprintf(what, sizeof(what), "random case %u", ct.n_cases);
        evok = ev_same(evn[0], evlog[0], evn[1], evlog[1], what, "the C against the model", 1) && ev_valid(evlog[1], evn[1], what, "the C", 1) && ev_valid(evlog[0], evn[0], what, "the model", 1);
        FT_CHECK(evok);
        for (k = 0; k < (u32)evn[1]; k++)
            ct.nev[evlog[1][k].fn]++;
        if (ct.n_cases % 8 == 0) {
            fm_copy(&im_want.m, &im_m.m); /* the model's image as the reference: the same far stray stores in both results must differ from it */
            count_far(&im_want, &im_c, &im_m);
        }
    }
    for (k = 0; k < 9; k++)
        ct.st[k] += st.st[k] > 0;
    ct.c0_keep += st.c0_keep > 0;
    ct.c0_clear += st.c0_clear > 0;
    ct.c0_odd += st.c0_odd > 0;
    ct.c0_even += st.c0_even > 0;
    ct.c12_up += st.c12_up > 0;
    ct.c12_neg += st.c12_neg > 0;
    ct.c12_clear += st.c12_clear > 0;
    ct.c3_hi += st.c3_hi > 0;
    ct.c3_else += st.c3_else > 0;
    ct.c6_miss += st.c6_miss > 0;
    ct.c6_anim += st.c6_anim > 0;
    ct.c6_turn += st.c6_turn > 0;
    ct.c6_special += st.c6_special > 0;
    for (k = 0; k < 5; k++)
        ct.c6_d[k] += st.c6_d[k] > 0;
    {
        u32 sent;

        memcpy(&sent, im_c.m.ram + QPTR, 4);
        ct.sentinel += sent == QA(QSENT);
    }
    if (ct.n_cases < 3000)
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(f);
    ct.n_cases++;
}

void functest_Actor_action_jump_land(void) {
    int i, f;
    static Full saved;
    unsigned nrows = (unsigned)(sizeof(fixtures) / sizeof(fixtures[0])), row_far;

    full_save(&saved);
    fm_pattern();
    fill_sine();
    full_save(&im_base);
    for (i = 0; i < (int)nrows; i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    row_far = ct.n_far;
    FT_CHECK(row_far == 2 * nrows && ct.n_far_ok == row_far);
    ct.n_cases = 0;
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "8003DC5C counts: cases %u phases %u %u %u %u %u %u %u %u %u keep48 %u clear48 %u odd %u even %u up %u neg %u clear %u hi %u else %u miss %u anim %u turn %u special %u d %u %u %u %u %u sentinel %u place %u %u %u %u %u\n",
                ct.n_cases, ct.st[0], ct.st[1], ct.st[2], ct.st[3], ct.st[4], ct.st[5], ct.st[6], ct.st[7], ct.st[8], ct.c0_keep, ct.c0_clear, ct.c0_odd, ct.c0_even, ct.c12_up, ct.c12_neg,
                ct.c12_clear, ct.c3_hi, ct.c3_else, ct.c6_miss, ct.c6_anim, ct.c6_turn, ct.c6_special, ct.c6_d[0], ct.c6_d[1], ct.c6_d[2], ct.c6_d[3], ct.c6_d[4], ct.sentinel, ct.n_place[0],
                ct.n_place[1], ct.n_place[2], ct.n_place[3], ct.n_place[4]);
    for (i = 0; i < 9; i++)
        FT_CHECK(ct.st[i] > 100);
    FT_CHECK(ct.c0_keep > 100 && ct.c0_clear > 100 && ct.c0_odd > 100 && ct.c0_even > 100);
    FT_CHECK(ct.c12_up > 100 && ct.c12_neg > 100 && ct.c12_clear > 100 && ct.c3_hi > 100 && ct.c3_else > 100);
    FT_CHECK(ct.c6_miss > 50 && ct.c6_anim > 200 && ct.c6_turn > 200 && ct.c6_special > 50);
    for (i = 0; i < 5; i++)
        FT_CHECK(ct.c6_d[i] > 100 && ct.n_place[i] > 500);
    FT_CHECK(ct.sentinel > 500 && ct.n_far > 700 && ct.n_far_ok == ct.n_far);
    /* every helper was reached by the observer (an inlined or bypassed call would have no event), and every control was rejected, including the ones the final images cannot see */
    for (i = 1; i < FTO_N; i++)
        FT_CHECK(ct.nev[i] > 100);
    for (i = CT_BIT175; i < CT_N; i++) {
        if (ct.n_ctl_ok[i] != ct.n_ctl[i])
            fprintf(stderr, "Actor_action_jump_land: the control kind %d was rejected %u times in %u runs\n", i, ct.n_ctl_ok[i], ct.n_ctl[i]);
        FT_CHECK(ct.n_ctl[i] >= (i == CT_QPTR ? 5u : 40u) && ct.n_ctl_ok[i] == ct.n_ctl[i]);
    }
    FT_CHECK(ct.inv_b175_423a0 >= 1 && ct.inv_force >= 1);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Actor_action_jump_land: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Actor_action_jump_land: %u rows + %u cases; helper calls observed %u %u %u %u %u (423A0 423C8 41DDC E068 A008); %u input controls (bit 0 of +0x175 %u, an argument %u, the queue pointer %u, far RAM %u, far scratchpad %u, a GTE register %u, a window byte %u: all rejected; %u+%u invisible to the final images); %u far-store controls (all rejected); flawed models rejected:",
           nrows, ct.n_cases, ct.nev[1], ct.nev[2], ct.nev[3], ct.nev[4], ct.nev[5],
           ct.n_ctl[1] + ct.n_ctl[2] + ct.n_ctl[3] + ct.n_ctl[4] + ct.n_ctl[5] + ct.n_ctl[6] + ct.n_ctl[7], ct.n_ctl[1], ct.n_ctl[2], ct.n_ctl[3], ct.n_ctl[4], ct.n_ctl[5], ct.n_ctl[6], ct.n_ctl[7],
           ct.inv_b175_423a0, ct.inv_force, ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    R = CH_REC;
    full_load(&saved);
}
