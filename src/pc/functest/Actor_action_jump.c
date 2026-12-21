/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, expected byte values, matrix words and queue addresses derived by hand from the asm; the sine
 * table is a formula of ours written to the symbol's address in `ps1ram`. */
/* Equivalence test of the MATCHING `Actor_action_jump` (src/main/actor_actions.c): one step of an actor record's scripted action by its phase byte +0xA. The asm is read from
 * Actor_action_jump.s of the matching build's split (a jump table of seven entries behind an unsigned compare of the byte against 7; the halfword +0x11C is loaded into a saved
 * register at entry and kept; `E068` is Actor_stick_step, `41DDC` Actor_anim_request):
 *
 *   - phase 0: the byte +0x112 and the halfwords +0x116, +0xB4 = 0, the phase +1, then +0x48 = 0 when (+0x148 AND the mask) is zero; Actor_action_flags_reset (the byte +0x174 and +0x177 = 0,
 *     +0x175 &= 0xFE, +0x104 = +0xAC, +0x100 = +0xA4: read before 41DDC changes them), 41DDC(rec, 0x10, 0, 1) (force: +0xAD = 0xFF, +0xAC = 0x10, +0xA4 = 0);
 *   - phase 1: only when the signed byte +0xA7 is -1: +0x74 = 1, the phase +1, +0xAD = +0xAC (before 41DDC), +0x46 = -0x320 when bit 0 of +0x16B is set else -0x1C0, Actor_action_set_flag0
 *     (+0x175 |= 1), 41DDC(rec, 0x11, 0, 1), E068(rec, 0), sound request 0x92 (Sound_queue_command);
 *   - phase 2: E068(rec, the signed byte +0x112), then with (+0x138 AND the entry mask) nonzero +0x46 += 0x30 (halfword, stored) and, when that sum is not negative as a halfword,
 *     41DDC(rec, 0x12, 0, 1) and the phase (loaded after the call: E068 may have set it) + 2; with it zero the phase + 1;
 *   - phase 3: E068, then h = the signed +0x46: when -h < 0x241 (the slti) 41DDC(rec, 0x12, 0, 1), +0x46 = 0, the phase (loaded after the call) + 2; else +0x46 = h + 0x240;
 *   - phase 4: 41DDC(rec, 0x12, 0, 1), the phase + 1, then phase 5's code; phase 5: E068, +0x46 += 0x30; phase 6 and 7..255: nothing.
 * Actor_stick_step (the stick update and, with +0x74 zero, the fall: 41DDC(0x13 or 0x16), sound 0x93, +9 = 8, +0xA = 6) runs for real: its callees Actor_turn_accel_from_input/Actor_turn_accel (the angle
 * +0x56 plus +0xB4) and Actor_move_local -> Actor_move_by_heading -> Offset_rotate_y (RotMatrixY, ApplyMatrixLV of the libgte HLE) -> Math_round_fixed_to_s16 move the position +0x1C..+0x24 and refresh
 * +0x14..+0x18. The real libgte reads the quarter-wave table D_80092348, which is zero in the test's RAM: the test writes the formula 4096 * sin(2 pi i / 4096) there and restores it.
 *
 * Expectations: (1) the literal rows `fixtures`: the complete image (the record's 0x180 bytes, the first three queue slots and the slot at the sentinel, the queue's write pointer
 * Sound_queue_tail and all 64 GTE registers) = the initial snapshot plus only the changes listed by hand (`out`, little-endian stores; unchanged bytes included). The hand derivation of
 * the chain: angles 0, 0x400, 0x800 (and 0xC00 = 0x400 + the half turn of a negative +0x44) give the rotation matrices of RotMatrixY on the identity (sin 0 / 4096, cos 4096 / 0 / -4096:
 * by hand, the table's entries 0 and 1023 and the library's reflection); the offset is (the rotated (+0x48 << 12, +0x46 << 12, -(+0x44) << 12)) and adds to the position words
 * +0x1C..+0x24, +0x14.. = (v >> 16) + ((v >> 15) & 1); with every component a multiple of 8 the low part of ApplyMatrixLV's second pass is zero, so IR1..3, MAC1..3, IRGB, ORGB and FLAG
 * end as zeros (a row with +0x46 = 0xD and one with -0x241 pin the low part: IR2 = MAC2 = 0x5000 / -0x1000), the control registers 0..4 as the rotation matrix. Every row that does not run
 * E068 leaves the GTE as it was. (2) `model()`, the asm's code over the same bytes with the real callees, run on a snapshot, then everything restored and the C run on the same input:
 * model == literal == C. The collateral-store control (`fi_control`) and the model-only controls (`model_wrong` 1..10, each rejected by the actual row runner). Seeded random cases
 * (20,000: the phase, the masks, the stick words, +0x112 around zero, the vector at the halfword and threshold edges, any angle, the queue slot incl. the sentinel) with the paths counted. */
#include "chain.h"
#include "actorhelpers.h"

#include "gte_state.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void Actor_action_jump(u8 *rec);
void Actor_stick_step(u8 *rec, s16 idx);
void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

#define QBASE 0x000BE4F8u /* Sound_command_queue: the 0x14-byte request records */
#define QSENT 0x000BE6D8u /* Effect_sprite_queue: the sentinel (the write pointer may not reach it) */
#define QPTR 0x00098938u  /* Sound_queue_tail: the write pointer, a PS1 address */
#define QLEN 0x3Cu        /* three slots */
#define QELEN 0x14u       /* the slot at the sentinel */
#define QA(off) (PS1_KSEG0_BASE + (off))

typedef struct {
    u8 rec[CH_LEN];
    u8 q[QLEN];
    u8 qe[QELEN];
    u32 qptr;
    u32 gte[64];
} Img;
_Static_assert(sizeof(Img) == CH_LEN + QLEN + QELEN + 4 + 256, "Img has no padding");

static void img_get(Img *m) {
    memcpy(m->rec, rec_at(0), CH_LEN);
    memcpy(m->q, ps1ram + QBASE, QLEN);
    memcpy(m->qe, ps1ram + QSENT, QELEN);
    memcpy(&m->qptr, ps1ram + QPTR, 4);
    pc_gte_get_regs(m->gte);
}
static void img_put(const Img *m) {
    memcpy(rec_at(0), m->rec, CH_LEN);
    memcpy(ps1ram + QBASE, m->q, QLEN);
    memcpy(ps1ram + QSENT, m->qe, QELEN);
    memcpy(ps1ram + QPTR, &m->qptr, 4);
    pc_gte_set_regs(m->gte);
}

static int model_wrong;
typedef struct {
    int st[8];
    int c0_keep, c0_clear, c1_odd, c1_even, c1_miss, c2_up, c2_neg, c2_nomask, c3_hi, c3_else, sentinel, e068;
} Stat;

/* the asm, instruction by instruction: s1 = the mask halfword loaded at entry */
static void model(u8 *r, Stat *st) {
    /* PS1-layout: Actor work record at +0x11C. */
    u32 s1 = rd16u(r + 0x11C);
    u32 v0, v1;
    s32 a1;

    /* PS1-layout: Actor work record at +0xA. */
    v1 = r[0xA];
    if (!(v1 < 7)) {
        st->st[7]++;
        return;
    }
    st->st[v1]++;
    switch (v1) {
    case 0:
        /* PS1-layout: Actor work record at +0xA, +0x148, +0x112. */
        v0 = r[0xA];
        v1 = rd16u(r + 0x148);
        r[0x112] = 0;
        wr16(r, 0x116, 0);
        wr16(r, 0xB4, 0);
        v0 += 1;
        v1 &= model_wrong == 6 ? 0xFFFFu : s1;
        /* PS1-layout: Actor work record at +0xA. */
        r[0xA] = (u8)v0;
        if (v1 == 0 || model_wrong == 9) {
            wr16(r, 0x48, 0);
            st->c0_clear++;
        } else {
            st->c0_keep++;
        }
        Actor_action_flags_reset(r);
        Actor_anim_request(r, 0x10, 0, 1);
        return;
    case 1:
        /* PS1-layout: Actor work record at +0xA7. */
        v1 = (u32)(s32)(s8)r[0xA7];
        if (v1 != (model_wrong == 3 ? 1u : 0xFFFFFFFFu)) {
            st->c1_miss++;
            return;
        }
        /* PS1-layout: Actor work record at +0x74, +0xA, +0xAC, +0x16B. */
        r[0x74] = 1;
        v0 = r[0xA];
        a1 = r[0xAC];
        v1 = r[0x16B];
        v0 += 1;
        v1 &= model_wrong == 4 ? 2u : 1u;
        /* PS1-layout: Actor work record at +0xA, +0xAD. */
        r[0xA] = (u8)v0;
        r[0xAD] = (u8)a1;
        if (v1 != 0) {
            wr16(r, 0x46, (u32)-0x320);
            st->c1_odd++;
        } else {
            wr16(r, 0x46, (u32)-0x1C0);
            st->c1_even++;
        }
        Actor_action_set_flag0(r);
        Actor_anim_request(r, 0x11, 0, 1);
        Actor_stick_step(r, 0);
        Sound_queue_command(0x92, 0, 0);
        return;
    case 2:
        /* PS1-layout: Actor work record at +0x112, +0x74. */
        a1 = model_wrong == 5 ? (s32)r[0x112] : (s32)(s8)r[0x112];
        st->e068 += (s8)r[0x74] == 0;
        Actor_stick_step(r, (s16)a1);
        /* PS1-layout: Actor work record at +0x138. */
        v0 = rd16u(r + 0x138);
        v0 &= s1;
        if (v0 == 0) {
            /* PS1-layout: Actor work record at +0xA. */
            v0 = r[0xA];
            v0 += 1;
            /* PS1-layout: Actor work record at +0xA. */
            r[0xA] = (u8)v0;
            st->c2_nomask++;
            return;
        }
        /* PS1-layout: Actor work record at +0x46. */
        v0 = rd16u(r + 0x46);
        v0 += model_wrong == 7 ? 0x20 : 0x30;
        wr16(r, 0x46, v0);
        v0 <<= 16;
        if ((s32)v0 < (model_wrong == 8 ? 1 : 0)) {
            st->c2_neg++;
            return;
        }
        Actor_anim_request(r, 0x12, 0, 1);
        /* PS1-layout: Actor work record at +0xA. */
        v0 = r[0xA];
        v0 += 2;
        /* PS1-layout: Actor work record at +0xA. */
        r[0xA] = (u8)v0;
        st->c2_up++;
        return;
    case 3:
        /* PS1-layout: Actor work record at +0x112, +0x74. */
        a1 = model_wrong == 5 ? (s32)r[0x112] : (s32)(s8)r[0x112];
        st->e068 += (s8)r[0x74] == 0;
        Actor_stick_step(r, (s16)a1);
        /* PS1-layout: Actor work record at +0x46. */
        v0 = (u32)(s32)(model_wrong == 10 ? (s32)rd16u(r + 0x46) : rd16s(r + 0x46));
        v1 = v0;
        v0 = 0u - v0;
        if ((s32)v0 < (model_wrong == 1 ? 0x240 : 0x241)) {
            Actor_anim_request(r, 0x12, 0, 1);
            /* PS1-layout: Actor work record at +0xA. */
            v0 = r[0xA];
            wr16(r, 0x46, 0);
            v0 += 2;
            /* PS1-layout: Actor work record at +0xA. */
            r[0xA] = (u8)v0;
            st->c3_else++;
            return;
        }
        wr16(r, 0x46, v1 + 0x240);
        st->c3_hi++;
        return;
    case 4:
        Actor_anim_request(r, 0x12, 0, 1);
        /* PS1-layout: Actor work record at +0xA. */
        v0 = r[0xA];
        v0 += model_wrong == 2 ? 0 : 1;
        /* PS1-layout: Actor work record at +0xA. */
        r[0xA] = (u8)v0;
        /* fall through */
    default:
        /* PS1-layout: Actor work record at +0x112, +0x74. */
        a1 = (s32)(s8)r[0x112];
        st->e068 += (s8)r[0x74] == 0;
        Actor_stick_step(r, (s16)a1);
        /* PS1-layout: Actor work record at +0x46. */
        v0 = rd16u(r + 0x46);
        v0 += 0x30;
        wr16(r, 0x46, v0);
        return;
    case 6:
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

typedef struct {
    const char *name;
    u8 state;
    u16 mask;
    St in[14];   /* the initial values over the neutral base */
    St out[26];  /* the changes, by hand */
    int lv;      /* E068 ran: 1 + the rotation: 1 angle 0, 2 angle 0x400, 3 angle 0x800 */
    s32 ir2;     /* IR2 = MAC2 of ApplyMatrixLV's second pass */
    int nq;      /* a sound request appended */
    u16 qid;
    int qslot;   /* the write pointer's slot at the start: 0..2, 3 = the sentinel */
} Fx;

/* ApplyMatrixLV leaves RT = the rotation of RotMatrixY(angle) on the identity: control registers 0..4 (m00|m01<<16, m02|m10<<16, m11|m12<<16, m20|m21<<16, m22 sign-extended) */
static const u32 rt_words[3][5] = {
    {0x1000, 0, 0x1000, 0, 0x1000},        /* angle 0 */
    {0, 0x1000, 0x1000, 0xF000, 0},        /* 0x400: m02 = 0x1000, m20 = -0x1000 */
    {0xF000, 0, 0x1000, 0, 0xFFFFF000u},   /* 0x800: m00 = m22 = -0x1000 */
};

/* the neutral base: the pattern, then the bytes the chain reads set so that nothing but the row's fields matters */
static void base_setup(void) {
    u8 *r;
    u32 k;

    ch_fill();
    r = rec_at(0);
    for (k = 0x13C; k < 0x154; k++)
        r[k] = 0;
    for (k = 0x128; k < 0x12C; k++)
        r[k] = 0;
    /* PS1-layout: Actor work record at +9, +0x74, +0x112. */
    r[9] = 5;
    r[0x74] = 1;
    r[0x112] = 0;
    wr16(r, 0x116, 0);
    /* PS1-layout: Actor work record at +0xA7, +0x16B. */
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
}

static void put_st(u8 *p, const St *s) {
    u32 k;

    for (k = 0; k < s->n; k++)
        p[s->off + k] = (u8)(s->v >> (8 * k));
}

/* +0x14.. after Actor_move_by_heading: the halfword positions of the defaults (0x10000, 0x20000, 0x18000) are 1, 2, 2 */
#define POS0 H(0x14, 1), H(0x16, 2), H(0x18, 2)

static const Fx fixtures[] = {
    /* ---- phase 0 ---- */
    {.name = "phase 0, mask AND +0x148 nonzero: +0x48 kept",
     .state = 0, .mask = 0x0006,
     .in = {B(0x112, 0x77), H(0x116, 0x5A5A), H(0xB4, 0x1234), H(0x48, 0x0F0F), H(0x148, 0x0004), B(0x175, 0xFF), B(0xAC, 0x21), B(0xA4, 0x09), B(0xAD, 0x33)},
     .out = {B(0x112, 0), H(0x116, 0), H(0xB4, 0), B(0xA, 1), B(0x174, 0), B(0x177, 0), B(0x175, 0xFE), B(0x104, 0x21), B(0x100, 0x09), B(0xAD, 0xFF), B(0xAC, 0x10), B(0xA4, 0)}},
    {.name = "phase 0, mask AND +0x148 zero (mask 6, word 8): +0x48 = 0",
     .state = 0, .mask = 0x0006,
     .in = {B(0x112, 0x77), H(0x116, 0x5A5A), H(0xB4, 0x1234), H(0x48, 0x0F0F), H(0x148, 0x0008), B(0x175, 0xA5), B(0xAC, 0x7E), B(0xA4, 0xF0), B(0xAD, 0x7E)},
     .out = {B(0x112, 0), H(0x116, 0), H(0xB4, 0), B(0xA, 1), H(0x48, 0), B(0x174, 0), B(0x177, 0), B(0x175, 0xA4), B(0x104, 0x7E), B(0x100, 0xF0), B(0xAD, 0xFF), B(0xAC, 0x10), B(0xA4, 0)}},
    {.name = "phase 0, mask 0, +0x148 nonzero: +0x48 = 0, +0x175 = 1 -> 0",
     .state = 0, .mask = 0x0000,
     .in = {H(0x48, 0x0F0F), H(0x148, 0x0004), B(0x175, 0x01), B(0xAC, 0x01), B(0xA4, 0x02), B(0xAD, 0x01)},
     .out = {B(0x112, 0), H(0x116, 0), H(0xB4, 0), B(0xA, 1), H(0x48, 0), B(0x174, 0), B(0x177, 0), B(0x175, 0x00), B(0x104, 0x01), B(0x100, 0x02), B(0xAD, 0xFF), B(0xAC, 0x10), B(0xA4, 0)}},
    {.name = "phase 0, mask 0xFFFF, +0x148 zero: +0x48 = 0",
     .state = 0, .mask = 0xFFFF,
     .in = {H(0x48, 0x0F0F), H(0x148, 0x0000), B(0x175, 0xFE), B(0xAC, 0xC0), B(0xA4, 0x03)},
     .out = {B(0x112, 0), H(0x116, 0), H(0xB4, 0), B(0xA, 1), H(0x48, 0), B(0x174, 0), B(0x177, 0), B(0x175, 0xFE), B(0x104, 0xC0), B(0x100, 0x03), B(0xAD, 0xFF), B(0xAC, 0x10), B(0xA4, 0)}},
    /* ---- phase 1 ---- */
    {.name = "phase 1, +0xA7 = -1, +0x16B odd: -0x320, 41DDC(0x11), E068 at angle 0x400 (y = -0x320), sound 0x92",
     .state = 1, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x16B, 0x03), B(0xAC, 0x2A), B(0x74, 0), B(0x175, 0x40), H(0x56, 0x400), W(0x20, 0x00500000), W(0x1C, 0x00028000), W(0x24, 0xFFFF8000)},
     .out = {B(0x74, 1), B(0xA, 2), H(0x46, 0xFCE0), B(0x175, 0x41), B(0xAD, 0xFF), B(0xAC, 0x11), B(0xA4, 0), H(0xB4, 0), W(0x20, 0x001E0000), H(0x14, 3), H(0x16, 0x1E), H(0x18, 0)},
     .lv = 2, .ir2 = 0, .nq = 1, .qid = 0x92},
    {.name = "phase 1, +0xA7 = -1, +0x16B even (0xFE): -0x1C0, angle 0, sound slot 2",
     .state = 1, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x16B, 0xFE), B(0xAC, 0x2A), B(0x74, 0), B(0x175, 0x00), W(0x20, 0x00500000)},
     .out = {B(0x74, 1), B(0xA, 2), H(0x46, 0xFE40), B(0x175, 0x01), B(0xAD, 0xFF), B(0xAC, 0x11), B(0xA4, 0), H(0xB4, 0), W(0x20, 0x00340000), H(0x14, 1), H(0x16, 0x34), H(0x18, 2)},
     .lv = 1, .ir2 = 0, .nq = 1, .qid = 0x92, .qslot = 2},
    {.name = "phase 1, +0xA7 = 0xFE: nothing", .state = 1, .mask = 0, .in = {B(0xA7, 0xFE), B(0x74, 0)}},
    {.name = "phase 1, +0xA7 = 0x7F: nothing", .state = 1, .mask = 0, .in = {B(0xA7, 0x7F), B(0x74, 0)}},
    {.name = "phase 1, +0xA7 = 0x01: nothing", .state = 1, .mask = 0, .in = {B(0xA7, 0x01), B(0x74, 0)}},
    {.name = "phase 1, trigger with the queue at the sentinel: no record, the pointer stays",
     .state = 1, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x16B, 0x01), B(0xAC, 0x2A), B(0x74, 0), B(0x175, 0x40), W(0x20, 0x00500000)},
     .out = {B(0x74, 1), B(0xA, 2), H(0x46, 0xFCE0), B(0x175, 0x41), B(0xAD, 0xFF), B(0xAC, 0x11), B(0xA4, 0), H(0xB4, 0), W(0x20, 0x001E0000), H(0x14, 1), H(0x16, 0x1E), H(0x18, 2)},
     .lv = 1, .ir2 = 0, .nq = 0, .qslot = 3},
    /* ---- phase 2 ---- */
    {.name = "phase 2, mask AND +0x138: +0x46 0x100 -> 0x130 >= 0: 41DDC(0x12), phase 4; E068 moves +0x20 by 0x100000",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x0100)},
     .out = {H(0x46, 0x0130), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 4), H(0xB4, 0), W(0x20, 0x00120000), H(0x14, 1), H(0x16, 0x12), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 2, +0x46 = -0x40 -> -0x10 < 0: stored, phase stays",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFC0)},
     .out = {H(0x46, 0xFFF0), H(0xB4, 0), W(0x20, 0xFFFE0000), H(0x14, 1), H(0x16, 0xFFFE), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 2, +0x46 = -0x30 -> 0: not negative: 41DDC, phase 4",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFD0)},
     .out = {H(0x46, 0), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 4), H(0xB4, 0), W(0x20, 0xFFFF0000), H(0x14, 1), H(0x16, 0xFFFF), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 2, +0x46 = 0x7FF0 -> 0x8020 (negative as a halfword): stored, phase stays",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x7FF0)},
     .out = {H(0x46, 0x8020), H(0xB4, 0), W(0x20, 0x08010000), H(0x14, 1), H(0x16, 0x0801), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 2, mask AND +0x138 zero (0x10 vs 0x20): phase 3, +0x46 untouched by the phase",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0020), H(0x46, 0x0100)},
     .out = {B(0xA, 3), H(0xB4, 0), W(0x20, 0x00120000), H(0x14, 1), H(0x16, 0x12), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 2, mask 0, +0x138 nonzero: phase 3",
     .state = 2, .mask = 0x0000,
     .in = {H(0x138, 0x0010), H(0x46, 0x0020)},
     .out = {B(0xA, 3), H(0xB4, 0), W(0x20, 0x00040000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 2, E068's fall (+0x74 = 0, +9 = 7): 41DDC(0x13), sound 0x93, +9 = 8, +0xA = 6, then +0x46 0x70 >= 0: 41DDC(0x12), phase 6 + 2 = 8",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0x0040), B(0x74, 0), B(9, 7)},
     .out = {B(9, 8), B(0xA, 8), H(0x46, 0x0070), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), H(0xB4, 0), W(0x20, 0x00060000), H(0x14, 1), H(0x16, 6), H(0x18, 2)},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 1},
    {.name = "phase 2, E068's fall with +9 = 7, then +0x46 negative: AC stays 0x13, phase 6",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFC0), B(0x74, 0), B(9, 7)},
     .out = {B(9, 8), B(0xA, 6), H(0x46, 0xFFF0), B(0xAC, 0x13), B(0xAD, 0xFF), B(0xA4, 0), H(0xB4, 0), W(0x20, 0xFFFE0000), H(0x14, 1), H(0x16, 0xFFFE), H(0x18, 2)},
     .lv = 1, .nq = 1, .qid = 0x93},
    {.name = "phase 2, E068's fall with +9 = 5 (not 7): AC 0x16, then +0x46 negative",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), H(0x46, 0xFFC0), B(0x74, 0), B(9, 5)},
     .out = {B(9, 8), B(0xA, 6), H(0x46, 0xFFF0), B(0xAC, 0x16), B(0xAD, 0xFF), B(0xA4, 0), H(0xB4, 0), W(0x20, 0xFFFE0000), H(0x14, 1), H(0x16, 0xFFFE), H(0x18, 2)},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 2},
    {.name = "phase 2, +0x112 = 1: E068 reads the second stick entry (+0x14C/+0x14E: +0x44 += 0x28; the decoy at +0x144 would subtract)",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), B(0x112, 1), H(0x14C, 0x0030), H(0x14E, 0x0010), H(0x144, 0x0030), H(0x146, 0), H(0x44, 0x0100), H(0x46, 0x0040)},
     .out = {H(0x44, 0x0128), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 1), H(0x16, 6), H(0x18, 0xFFEF), H(0x46, 0x0070), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 4), H(0xB4, 0)},
     .lv = 1},
    {.name = "phase 2, +0x112 = 0xFF (-1): stage 1 at +0x13C/+0x13E (+0x44 += 0x28), stage 2 at +0x140 equal to the mask: +0x48 = 0",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), B(0x112, 0xFF), H(0x13C, 0x0030), H(0x13E, 0x0010), H(0x140, 0x0010), H(0x142, 0), H(0x144, 0x0030), H(0x146, 0), H(0x44, 0x0100), H(0x48, 0x0020), H(0x46, 0x0040)},
     .out = {H(0x44, 0x0128), H(0x48, 0), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 1), H(0x16, 6), H(0x18, 0xFFEF), H(0x46, 0x0070), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 4),
             H(0xB4, 0)},
     .lv = 1},
    {.name = "phase 2, +0x112 = 0xFF (-1): stage 2's select read is +0x142 (idx * 8 signed: m0 +0x140 partial, m1 +0x142 held: +0x48 -= 0x20; the row-0 decoy at +0x148/+0x14A would add)",
     .state = 2, .mask = 0x0010,
     .in = {H(0x138, 0x0010), B(0x112, 0xFF), H(0x13C, 0x0030), H(0x13E, 0x0010), H(0x140, 0x0030), H(0x142, 0x0010), H(0x144, 0x0030), H(0x146, 0), H(0x148, 0x0030),
            H(0x14A, 0), H(0x44, 0x0100), H(0x48, 0x0020), H(0x46, 0x0040)},
     .out = {H(0x44, 0x0128), H(0x48, 0), W(0x20, 0x00060000), W(0x24, 0xFFEF0000), H(0x14, 1), H(0x16, 6), H(0x18, 0xFFEF), H(0x46, 0x0070), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 4),
             H(0xB4, 0)},
     .lv = 1},
    /* ---- phase 3 ---- */
    {.name = "phase 3, +0x46 = -0x300: -h >= 0x241: +0x46 = -0xC0, phase stays",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0xFD00)},
     .out = {H(0x46, 0xFF40), H(0xB4, 0), W(0x20, 0xFFD20000), H(0x14, 1), H(0x16, 0xFFD2), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 3, +0x46 = -0x241 (the threshold): +0x46 = -1; E068's low part: IR2 = MAC2 = -0x1000",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0xFDBF)},
     .out = {H(0x46, 0xFFFF), H(0xB4, 0), W(0x20, 0xFFDDF000), H(0x14, 1), H(0x16, 0xFFDE), H(0x18, 2)},
     .lv = 1, .ir2 = -0x1000},
    {.name = "phase 3, +0x46 = -0x240: else branch: 41DDC(0x12), +0x46 = 0, phase 5",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0xFDC0)},
     .out = {H(0x46, 0), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 5), H(0xB4, 0), W(0x20, 0xFFDE0000), H(0x14, 1), H(0x16, 0xFFDE), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 3, +0x46 = 0: else branch",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0)},
     .out = {H(0x46, 0), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 5), H(0xB4, 0), POS0},
     .lv = 1},
    {.name = "phase 3, +0x46 = 0x100 (positive): else branch, +0x46 = 0",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0x0100)},
     .out = {H(0x46, 0), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 5), H(0xB4, 0), W(0x20, 0x00120000), H(0x14, 1), H(0x16, 0x12), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 3, +0x46 = -0x8000: -h = 0x8000 >= 0x241: +0x46 = -0x7DC0",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0x8000)},
     .out = {H(0x46, 0x8240), H(0xB4, 0), W(0x20, 0xF8020000), H(0x14, 1), H(0x16, 0xF802), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 3, E068's fall (+0x74 = 0, +9 = 7) then -h >= 0x241: AC 0x13, phase 6",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0xFD00), B(0x74, 0), B(9, 7)},
     .out = {B(9, 8), B(0xA, 6), H(0x46, 0xFF40), B(0xAC, 0x13), B(0xAD, 0xFF), B(0xA4, 0), H(0xB4, 0), W(0x20, 0xFFD20000), H(0x14, 1), H(0x16, 0xFFD2), H(0x18, 2)},
     .lv = 1, .nq = 1, .qid = 0x93},
    {.name = "phase 3, E068's fall then the else branch: phase 6 + 2 = 8 (loaded after the call)",
     .state = 3, .mask = 0,
     .in = {H(0x46, 0), B(0x74, 0), B(9, 7)},
     .out = {B(9, 8), B(0xA, 8), H(0x46, 0), B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), H(0xB4, 0), POS0},
     .lv = 1, .nq = 1, .qid = 0x93, .qslot = 1},
    /* ---- phase 4 and 5 ---- */
    {.name = "phase 4: 41DDC(0x12) first, phase 5, then phase 5's code: +0x46 0x40 -> 0x70",
     .state = 4, .mask = 0,
     .in = {H(0x46, 0x0040)},
     .out = {B(0xAC, 0x12), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 5), H(0xB4, 0), W(0x20, 0x00060000), H(0x14, 1), H(0x16, 6), H(0x18, 2), H(0x46, 0x0070)},
     .lv = 1},
    {.name = "phase 4 with E068's fall (+9 = 8): AC 0x16 after the phase's 0x12, phase 6",
     .state = 4, .mask = 0,
     .in = {H(0x46, 0x0040), B(0x74, 0), B(9, 8)},
     .out = {B(9, 8), B(0xAC, 0x16), B(0xAD, 0xFF), B(0xA4, 0), B(0xA, 6), H(0xB4, 0), W(0x20, 0x00060000), H(0x14, 1), H(0x16, 6), H(0x18, 2), H(0x46, 0x0070)},
     .lv = 1, .nq = 1, .qid = 0x93},
    {.name = "phase 5, angle 0: the vector (+0x48 0x40, +0x46 0x18, +0x44 0x80) = (0x40000, 0x18000, -0x80000)",
     .state = 5, .mask = 0,
     .in = {H(0x44, 0x0080), H(0x46, 0x0018), H(0x48, 0x0040)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x1C, 0x00050000), W(0x20, 0x00038000), W(0x24, 0xFFF98000), H(0x14, 5), H(0x16, 4), H(0x18, 0xFFFA)},
     .lv = 1},
    {.name = "phase 5, angle 0x400: (vz, vy, -vx) = (-0x80000, 0x18000, -0x40000)",
     .state = 5, .mask = 0,
     .in = {H(0x44, 0x0080), H(0x46, 0x0018), H(0x48, 0x0040), H(0x56, 0x0400)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x1C, 0xFFF90000), W(0x20, 0x00038000), W(0x24, 0xFFFD8000), H(0x14, 0xFFF9), H(0x16, 4), H(0x18, 0xFFFE)},
     .lv = 2},
    {.name = "phase 5, angle 0x800: (-vx, vy, -vz) = (-0x40000, 0x18000, 0x80000)",
     .state = 5, .mask = 0,
     .in = {H(0x44, 0x0080), H(0x46, 0x0018), H(0x48, 0x0040), H(0x56, 0x0800)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x1C, 0xFFFD0000), W(0x20, 0x00038000), W(0x24, 0x00098000), H(0x14, 0xFFFD), H(0x16, 4), H(0x18, 0x000A)},
     .lv = 3},
    {.name = "phase 5, +0x44 = -0x80: Offset_rotate_y flips the sign of z and x and adds the half turn: angle 0 -> 0x800",
     .state = 5, .mask = 0,
     .in = {H(0x44, 0xFF80), H(0x46, 0x0018), H(0x48, 0x0040)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x1C, 0x00050000), W(0x20, 0x00038000), W(0x24, 0x00098000), H(0x14, 5), H(0x16, 4), H(0x18, 0x000A)},
     .lv = 3},
    {.name = "phase 5, +0x46 = 0xD: ApplyMatrixLV's low part IR2 = MAC2 = 0x5000 (IRGB, ORGB saturate to 0x3E0)",
     .state = 5, .mask = 0,
     .in = {H(0x46, 0x000D)},
     .out = {H(0x46, 0x003D), H(0xB4, 0), W(0x20, 0x0002D000), H(0x14, 1), H(0x16, 3), H(0x18, 2)},
     .lv = 1, .ir2 = 0x5000},
    {.name = "phase 5, +0x116 = 0x100 with +0x56 = 0x500: the call turns by 0x400, +0x56 is restored",
     .state = 5, .mask = 0,
     .in = {H(0x46, 0x0018), H(0x56, 0x0500), H(0x116, 0x0100)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, Actor_turn_accel up: mask 0x10 AND (+0x128 | +0x12A = 0x30) = 0x10: +0xB4 8 -> 0xC, +0xB6 = 4, +0x56 0x3F4 -> 0x400",
     .state = 5, .mask = 0x0010,
     .in = {H(0x128, 0x0020), H(0x12A, 0x0010), H(0xB4, 8), H(0x56, 0x03F4), H(0x46, 0x0018)},
     .out = {H(0x46, 0x0048), H(0xB4, 0x000C), H(0xB6, 4), H(0x56, 0x0400), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, Actor_turn_accel down (mask AND +0x12A zero): +0xB4 -8 -> -12, +0xB6 = -4, +0x56 0x40C -> 0x400",
     .state = 5, .mask = 0x0010,
     .in = {H(0x128, 0x0010), H(0x12A, 0x0020), H(0xB4, 0xFFF8), H(0x56, 0x040C), H(0x46, 0x0018)},
     .out = {H(0x46, 0x0048), H(0xB4, 0xFFF4), H(0xB6, 0xFFFC), H(0x56, 0x0400), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, Actor_turn_accel up, clamped at +0x20: +0xB4 0x1E + 4 -> 0x20, +0x56 0x3E0 -> 0x400",
     .state = 5, .mask = 0x0010,
     .in = {H(0x128, 0x0020), H(0x12A, 0x0010), H(0xB4, 0x001E), H(0x56, 0x03E0), H(0x46, 0x0018)},
     .out = {H(0x46, 0x0048), H(0xB4, 0x0020), H(0xB6, 4), H(0x56, 0x0400), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, Actor_turn_accel up with +0xB4 negative: cleared, +0xB6 untouched",
     .state = 5, .mask = 0x0010,
     .in = {H(0x128, 0x0020), H(0x12A, 0x0010), H(0xB4, 0xFFFE), H(0x56, 0x0400), H(0x46, 0x0018)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, Actor_turn_accel down, clamped at -0x20: +0xB4 -0x20 -4 -> -0x20, +0x56 0x420 -> 0x400",
     .state = 5, .mask = 0x0010,
     .in = {H(0x128, 0x0010), H(0x12A, 0x0020), H(0xB4, 0xFFE0), H(0x56, 0x0420), H(0x46, 0x0018)},
     .out = {H(0x46, 0x0048), H(0xB4, 0xFFE0), H(0xB6, 0xFFFC), H(0x56, 0x0400), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, Actor_turn_accel down with +0xB4 positive: cleared, +0xB6 untouched",
     .state = 5, .mask = 0x0010,
     .in = {H(0x128, 0x0010), H(0x12A, 0x0020), H(0xB4, 5), H(0x56, 0x0400), H(0x46, 0x0018)},
     .out = {H(0x46, 0x0048), H(0xB4, 0), W(0x20, 0x00038000), H(0x14, 1), H(0x16, 4), H(0x18, 2)},
     .lv = 2},
    {.name = "phase 5, E068's fall with the queue at the sentinel: sound dropped, pointer stays",
     .state = 5, .mask = 0,
     .in = {B(0x74, 0), B(9, 7)},
     .out = {B(9, 8), B(0xA, 6), H(0x46, 0x0030), B(0xAC, 0x13), B(0xAD, 0xFF), B(0xA4, 0), H(0xB4, 0), POS0},
     .lv = 1, .nq = 0, .qslot = 3},
    /* ---- phases 6, 7.. : nothing ---- */
    {.name = "phase 6: nothing", .state = 6, .mask = 0x0010, .in = {H(0x138, 0x0010), B(0x74, 0), H(0x46, 0x0100)}},
    {.name = "phase 7: nothing", .state = 7, .mask = 0x0010, .in = {H(0x138, 0x0010), B(0x74, 0), H(0x46, 0x0100)}},
    {.name = "phase 0x80: nothing", .state = 0x80, .mask = 0x0010, .in = {H(0x138, 0x0010), B(0xA7, 0xFF), H(0x46, 0x0100)}},
    {.name = "phase 0xFF: nothing", .state = 0xFF, .mask = 0xFFFF, .in = {H(0x138, 0xFFFF), B(0xA7, 0xFF)}},
};

static void build_want(const Fx *x, const Img *init, Img *want) {
    u32 k;

    *want = *init;
    for (k = 0; k < sizeof(x->out) / sizeof(x->out[0]) && x->out[k].n; k++)
        put_st(want->rec, &x->out[k]);
    if (x->nq) {
        u8 *slot = want->q + 0x14 * (u32)x->qslot;

        /* PS1-layout: Actor work record at +0, +2, +3, +4. */
        slot[0] = 0;
        slot[2] = (u8)x->qid;
        slot[3] = (u8)(x->qid >> 8);
        memset(slot + 4, 0, 8);
        want->qptr = init->qptr + 0x14;
    }
    if (x->lv) {
        const u32 *rt = rt_words[x->lv - 1];
        u32 ir = (u32)x->ir2;
        s32 g = x->ir2 > 0 ? (x->ir2 >> 7 > 31 ? 31 : x->ir2 >> 7) : 0;

        for (k = 0; k < 5; k++)
            want->gte[32 + k] = rt[k];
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

typedef struct {
    unsigned n_cases, st[8], c0_keep, c0_clear, c1_odd, c1_even, c1_miss, c2_up, c2_neg, c2_nomask, c3_hi, c3_else, e068, sentinel;
} Counts;
static Counts ct;
static unsigned fx_fail;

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

static void run_one(const Fx *x, const char *what) {
    static Img init, img_m, img_c, want;
    static Stat st;

    img_get(&init);
    memset(&st, 0, sizeof(st));
    model(rec_at(0), &st);
    img_get(&img_m);
    img_put(&init);
    Actor_action_jump(rec_at(0));
    img_get(&img_c);
    RK(memcmp(&img_m, &img_c, sizeof(Img)) == 0);
    if (x != NULL) {
        int ok;

        build_want(x, &init, &want);
        ok = chain_quiet ? (!fi_differs((u8 *)&want, (u8 *)&img_m, sizeof(Img)) && !fi_differs((u8 *)&want, (u8 *)&img_c, sizeof(Img)))
                         : (!fi_cmp(what, "the model", (u8 *)&want, (u8 *)&img_m, 0, sizeof(Img)) && !fi_cmp(what, "the C", (u8 *)&want, (u8 *)&img_c, 0, sizeof(Img)));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control((u8 *)&want, (u8 *)&img_c, (u8 *)&img_m, sizeof(Img)));
    } else {
        int k;
        u32 sent;

        ct.n_cases++;
        for (k = 0; k < 8; k++)
            ct.st[k] += st.st[k] > 0;
        ct.c0_keep += st.c0_keep > 0;
        ct.c0_clear += st.c0_clear > 0;
        ct.c1_odd += st.c1_odd > 0;
        ct.c1_even += st.c1_even > 0;
        ct.c1_miss += st.c1_miss > 0;
        ct.c2_up += st.c2_up > 0;
        ct.c2_neg += st.c2_neg > 0;
        ct.c2_nomask += st.c2_nomask > 0;
        ct.c3_hi += st.c3_hi > 0;
        ct.c3_else += st.c3_else > 0;
        ct.e068 += st.e068 > 0;
        memcpy(&sent, ps1ram + QPTR, 4);
        ct.sentinel += sent == QA(QSENT);
    }
}

static void fx_run(const Fx *x) {
    u32 k;

    base_setup();
    rec_at(0)[0xA] = x->state;
    wr16(rec_at(0), 0x11C, x->mask);
    for (k = 0; k < sizeof(x->in) / sizeof(x->in[0]) && x->in[k].n; k++)
        put_st(rec_at(0), &x->in[k]);
    gte_pattern();
    queue_pattern(x->qslot);
    run_one(x, x->name);
}

static u32 pick16(void) {
    static const u16 set[] = {0, 0x10, 0x20, 0x30, 0x40, 0x0F, 0x1000, 0x8000};
    u32 r = rng();

    return r % 4 == 0 ? (r >> 8) & 0xFFFFu : set[(r >> 4) % (sizeof(set) / sizeof(set[0]))];
}

static s32 pickv(void) {
    static const s32 edge[] = {0, 8, -8, 0x30, -0x30, 0x40, -0x40, 0x241, -0x241, -0x240, 0x240, 0x7FFF, -0x8000, 0x28, 0x280, -0x280, 0x1C0, 0x0D, -0x0D, 1, -1};
    u32 r = rng();

    if (r % 3 == 0)
        return edge[(r >> 4) % (sizeof(edge) / sizeof(edge[0]))];
    return (s16)((rng() >> 8) % 0x700u) - 0x380;
}

static void run_case(void) {
    u8 *r;
    u32 k, t;
    char what[32];

    base_setup();
    r = rec_at(0);
    t = rng() % 16;
    /* PS1-layout: Actor work record at +0xA. */
    r[0xA] = t < 14 ? (u8)(rng() % 7) : (u8)(rng() % 2 ? 7 + rng() % 4 : 0x80 + rng() % 128);
    wr16(r, 0x11C, pick16());
    for (k = 0x130; k < 0x160; k += 2)
        wr16(r, (s32)k, pick16());
    wr16(r, 0x138, pick16());
    wr16(r, 0x128, pick16());
    wr16(r, 0x12A, pick16());
    /* PS1-layout: Actor work record at +0x112, +0x74, +9, +0xA7, +0x16B. */
    r[0x112] = rng() % 5 ? (u8)(rnd(-2, 2)) : (u8)rng();
    r[0x74] = rng() % 3 == 0 ? 0 : rng() % 6 == 0 ? (u8)rng() : 1;
    r[9] = rng() % 3 == 0 ? 7 : rng() % 2 ? 5 : (u8)rng();
    r[0xA7] = rng() % 3 ? 0xFF : (u8)rng();
    r[0x16B] = (u8)rng();
    wr16(r, 0x44, (u32)pickv());
    wr16(r, 0x46, (u32)pickv());
    wr16(r, 0x48, (u32)pickv());
    wr16(r, 0x56, rng() % 2 ? (u32)(rng() % 4) * 0x400u : rng());
    wr16(r, 0x116, rng() % 3 ? 0 : rng());
    wr16(r, 0xB4, rng() % 4 ? (u32)rnd(-0x30, 0x30) : rng());
    for (k = 0; k < 3; k++) {
        s32 p = (s32)rng() >> 3;

        /* PS1-layout: Actor work record at +0x1C. */
        memcpy(r + 0x1C + 4 * k, &p, 4);
    }
    /* PS1-layout: Actor work record at +0xAC, +0xAD. */
    r[0xAC] = (u8)rng();
    r[0xAD] = (u8)rng();
    gte_pattern();
    queue_pattern(rng() % 5 == 0 ? 3 : (int)(rng() % 3));
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

/* the model-only control: each wrong model must be rejected by the actual row runner on at least one row: 1 the phase 3 threshold 0x240, 2 phase 4 without its phase + 1, 3 phase 1
 * fires on +0xA7 == 1, 4 phase 1 tests bit 1 of +0x16B, 5 the byte +0x112 read unsigned, 6 phase 0 ANDs with 0xFFFF instead of the mask, 7 phase 2 adds 0x20, 8 phase 2's sign
 * test also exits on zero, 9 phase 0 clears +0x48 always, 10 phase 3 reads +0x46 unsigned */
#define N_WRONG 10
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= N_WRONG; w++) {
        unsigned rejected = 0;

        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            model_wrong = w;
            chain_quiet = 1;
            fx_run(&fixtures[i]);
            chain_quiet = 0;
            model_wrong = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
        }
        FT_CHECK(rejected >= 1);
    }
}

void functest_Actor_action_jump(void) {
    int i;
    static u8 saved_rec[CH_LEN];
    static Img saved;
    static s16 old_table[1025];

    img_get(&saved);
    memcpy(saved_rec, rec_at(0), CH_LEN);
    memcpy(old_table, D_80092348, sizeof(old_table));
    for (i = 0; i < 1025; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    ct.n_cases = 0;
    for (i = 0; i < 20000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "8003DA34 counts: cases %u phases %u %u %u %u %u %u %u %u keep48 %u clear48 %u odd %u even %u miss %u up %u neg %u nomask %u hi %u else %u e068-fall-ready %u sentinel %u\n",
                ct.n_cases, ct.st[0], ct.st[1], ct.st[2], ct.st[3], ct.st[4], ct.st[5], ct.st[6], ct.st[7], ct.c0_keep, ct.c0_clear, ct.c1_odd, ct.c1_even, ct.c1_miss, ct.c2_up,
                ct.c2_neg, ct.c2_nomask, ct.c3_hi, ct.c3_else, ct.e068, ct.sentinel);
    for (i = 0; i < 7; i++)
        FT_CHECK(ct.st[i] > 500);
    FT_CHECK(ct.st[7] > 500);
    FT_CHECK(ct.c0_keep > 100 && ct.c0_clear > 100 && ct.c1_odd > 100 && ct.c1_even > 100 && ct.c1_miss > 100);
    FT_CHECK(ct.c2_up > 100 && ct.c2_neg > 100 && ct.c2_nomask > 100 && ct.c3_hi > 100 && ct.c3_else > 100);
    FT_CHECK(ct.e068 > 1000 && ct.sentinel > 1000);
    memcpy(D_80092348, old_table, sizeof(old_table));
    img_put(&saved);
    memcpy(rec_at(0), saved_rec, CH_LEN);
}
