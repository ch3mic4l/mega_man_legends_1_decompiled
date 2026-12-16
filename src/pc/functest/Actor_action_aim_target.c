/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, masks and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Actor_action_aim_target` (src/main/game_8003BE40.c, 712 bytes, the play path's stop after the m7-userpath25 stops): one step of the player record's aim at a
 * target record. The asm is Actor_action_aim_target.s of the matching build's split; a0 is the record `rec`:
 *
 *   - rec[0xA] == 0: rec[0xA] = 1 and the halfwords +0x44, +0x46, +0x48, +0x108, +0x10A, +0x10E are cleared (stores in that order);
 *   - s2 = the word Nearobj_target (the PS1 address of the target record, 0 for none). With s2 != 0 and bit 1 of Hud_drawn_gauges and Actor_manual_aim_requested(rec) == 0 the AIM path runs, else the TAIL;
 *   - AIM: v = Math_bearing_between_positions(rec + 0x14, s2 + 0x14) & 0xFFF -> halfword +0x10A; s1 = (s16)+0x56 - v (the halfword is read AFTER the call), then s1 > 0x800: s1 -= 0x1000, and s1 < -0x800:
 *     s1 += 0x1000 (tested on the new value); the lock-on byte (+0x174, signed byte, & 0xC0): zero -> Actor_turn_heading(rec, s1, 1); else Actor_test_held_weapon_request(rec) == 0 -> Actor_turn_heading(rec, s1, 0);
 *     then s1 = Math_pitch_between_positions(rec + 0x14, s2 + 0x14) - 0xC00 and v1 = (s16)+0x108 (read after the call). s1 == v1: +0x10E = 0. s1 - v1 > 0: a = (s16)+0x10E; a < 0 -> +0x10E = 0, else
 *     +0x10E = a + 4 (a halfword store) and the stored value >= 0x41 -> 0x40; then (cur, step) = (+0x108, +0x10E) read again: step < s1 - cur -> +0x108 = cur + step, else s1; +0x108 >= 0x1C1 ->
 *     0x1C0. s1 - v1 < 0 is the mirror image (a > 0 -> 0, else a - 4 and < -0x40 -> -0x40; s1 - cur < step -> cur + step, else s1; +0x108 < -0x1C0 -> -0x1C0). Last: Camera_set_aim_pitch(+0x108, 0x15E);
 *   - TAIL: Actor_aim_pitch_from_input(rec, 2, 0x40); Camera_set_aim_pitch((s16)+0x108, 0x15E); +0x10E = 0 (the branch's delay slot: before the next call); lock-on byte & 0xC0 zero -> Actor_aim_turn_step(rec, 4, 0x48, 1);
 *     else Actor_weapon_blocks_turn_movement(rec) == 0 -> Actor_aim_turn_step(rec, 4, 0x48, 0); else the halfword +0xB4 = 0.
 * Actor_test_held_weapon_request and Actor_weapon_blocks_turn_movement (MATCHING, same unit) run for real on the tables Weapon_attack_rows / Weapon_turn_allowed (12-byte rows, the byte at +0 and +2 of the row picked by the signed bytes
 * +0x170 / +0x171) and the halfwords +0x11C, +0x13C, +0x13A; the seven asm callees are recording doubles (wraps.h, ft_hook_Actor_action_aim_target): each logs its arguments, a copy of the record's
 * 0x200 bytes and the first eight bytes at each position argument as the callee would see them, and may change the record (a scribble: Actor_turn_heading sets +0x108 / +0x10E, Math_bearing_between_positions
 * +0x56, Math_pitch_between_positions +0x108) so that a read taken before the call instead of after it is a difference. The doubles return scripted results. The target record is synthetic data in `ps1ram`.
 *
 * Expectations: (1) the literal rows `rows` (hand-derived: the entry fields, the results the doubles return, the calls in order with their arguments, the fields that change): the complete
 * image (the whole RAM and scratchpad) = the entry image plus only those stores; the model and the C must both equal it and log the calls literally; (2) `model()`, the asm instruction by
 * instruction on the same bytes, against the C on seeded random cases (whole RAM and scratchpad, and the call logs, snapshots included); (3) the far-store controls and `fi_control` of the
 * window; (4) the flawed asm-order models (`F_*`), each of which must differ from the C on at least three runs. The cases cover every branch (counted). */
#include "chain.h"
#include "fullmem.h"
#include "wraps.h"

#include "memmap.h"
#include "actorhelpers.h"

#include <stdint.h>
#include <stdlib.h>


#define REC CH_REC
#define WIN 0x200u
#define TGT_OFF 0x000E8000u /* the target record, in ps1ram */
#define W_TGT 0x00097D08u   /* Nearobj_target */
#define W_FLAGS 0x00098B18u /* Hud_drawn_gauges */
#define TAB1 0x00089A88u    /* Weapon_attack_rows: 12-byte rows, byte +0 */
#define TAB3 0x00089A8Au    /* Weapon_turn_allowed: the same rows, byte +2 */
#define MAXEV 8
#define TGT_ADDR (PS1_KSEG0_BASE + TGT_OFF)

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static s32 r16(u32 off) {
    return rd16s(ps1ram + REC + off);
}
static void w16(u32 off, s32 v) {
    wr16(ps1ram + REC, (s32)off, (u32)v);
}

/* ---- the doubles ---- */
typedef struct {
    int fn;
    long long a[4];
    u8 rec[WIN];
    u8 pa[8], pb[8];
} Ev;
typedef struct {
    int n, over;
    Ev ev[MAXEV];
} Log;
typedef struct {
    s32 r3f224, rang, rdist;
    int sc_f188, sc_ang, sc_dist; /* the doubles change the record */
    s32 v108_f188, v10e_f188, v56_ang, v108_dist;
} Script;
static Script sc;
static Log lg;

static long long off_of(long long p) {
    return (long long)((u8 *)(intptr_t)p - ps1ram);
}

static long long hook(int fn, long long a, long long b, long long c, long long d) {
    Ev *e;
    int isrec = fn == FTE_3F224 || fn == FTE_3F188 || fn == FTE_41EF4 || fn == FTE_42094;
    int ispos = fn == FTE_31268 || fn == FTE_3129C;
    long long r = 0;

    if (lg.n >= MAXEV) {
        lg.over++;
        return 0;
    }
    e = &lg.ev[lg.n++];
    memset(e, 0, sizeof(*e));
    e->fn = fn;
    e->a[0] = isrec || ispos ? off_of(a) : a;
    e->a[1] = ispos ? off_of(b) : b;
    e->a[2] = c;
    e->a[3] = d;
    memcpy(e->rec, ps1ram + REC, WIN);
    if (ispos) {
        memcpy(e->pa, ps1ram + e->a[0], 8);
        memcpy(e->pb, ps1ram + e->a[1], 8);
    }
    switch (fn) {
    case FTE_3F224:
        r = sc.r3f224;
        break;
    case FTE_3F188:
        if (sc.sc_f188) {
            w16(0x108, sc.v108_f188);
            w16(0x10E, sc.v10e_f188);
        }
        break;
    case FTE_31268:
        if (sc.sc_ang)
            w16(0x56, sc.v56_ang);
        r = sc.rang;
        break;
    case FTE_3129C:
        if (sc.sc_dist)
            w16(0x108, sc.v108_dist);
        r = sc.rdist;
        break;
    default:
        break;
    }
    return r;
}
static long long call(int fn, const void *a, long long b, long long c, long long d) {
    return hook(fn, (long long)(intptr_t)a, b, c, d);
}

/* ---- the model: the asm in its order of access ---- */
enum {
    F_NONE,
    F_CLAMP_P,    /* the positive acceleration clamp tests > 0x41 */
    F_CLAMP_N,    /* the negative one tests < -0x41 */
    F_WRAP1,      /* only the first wrap of the turn */
    F_STORE_LATE, /* the tail clears +0x10E after the Actor_aim_turn_step branches (not before) */
    F_B4_BYTE,    /* the tail clears only the byte +0xB4 */
    F_CUR_EARLY,  /* +0x108 read before Math_pitch_between_positions */
    F_HEAD_EARLY, /* +0x56 read before Math_bearing_between_positions */
    F_NOINIT_10A, /* the first-call clear skips +0x10A */
    F_TAIL_SEL,   /* the tail asks Actor_test_held_weapon_request where the asm asks Actor_weapon_blocks_turn_movement */
    F_NOMASK,     /* the bearing is not masked with 0xFFF */
    F_ELEV_SIGN,  /* the elevation + 0xC00 */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned init, aim, t0, tflag, tcall, pos, neg, eq, pclamp, nclamp, pstep, nstep, whi, wlo, nolock, held, tnolock, t41158_0, tb4, pneg, nposv;
} Stat;

static int m41044(const u8 *rec) {
    /* PS1-layout: actor */
    u32 held = (u32)rd16u(rec + 0x11C);

    /* PS1-layout: actor */
    if (((held & (u32)rd16u(rec + 0x13C)) && ps1ram[TAB1 + (s32)(s8)rec[0x170] * 12] == 0) || ((held & (u32)rd16u(rec + 0x13A)) && ps1ram[TAB1 + (s32)(s8)rec[0x171] * 12] == 0))
        return 1;
    return 0;
}
static int m41158(const u8 *rec) {
    /* PS1-layout: actor */
    s32 a = (s32)(s8)rec[0x174] & 0xC0;

    /* PS1-layout: actor */
    if ((a == 0x40 && ps1ram[TAB3 + (s32)(s8)rec[0x170] * 12] == 0) || (a == 0x80 && ps1ram[TAB3 + (s32)(s8)rec[0x171] * 12] == 0))
        return 1;
    return 0;
}

static void model(Stat *st) {
    u8 *rec = ps1ram + REC;
    u32 s2;
    s32 s1, v1, a0, a1, v, head = 0;
    int aim = 0;

    /* PS1-layout: actor */
    if (rec[0xA] == 0) {
        st->init++;
        /* PS1-layout: actor */
        rec[0xA] = 1;
        w16(0x44, 0);
        w16(0x46, 0);
        w16(0x48, 0);
        w16(0x108, 0);
        if (!FL(F_NOINIT_10A))
            w16(0x10A, 0);
        w16(0x10E, 0);
    }
    s2 = rd32(W_TGT);
    if (s2 == 0)
        st->t0++;
    else if ((rd32(W_FLAGS) & 2) == 0)
        st->tflag++;
    else if (call(FTE_3F224, rec, 0, 0, 0) != 0)
        st->tcall++;
    else
        aim = 1;
    if (aim) {
        u8 *to = ps1ram + (s2 - PS1_KSEG0_BASE) + 0x14;

        st->aim++;
        if (FL(F_HEAD_EARLY))
            head = r16(0x56);
        /* PS1-layout: actor */
        v = (s32)call(FTE_31268, rec + 0x14, (long long)(intptr_t)to, 0, 0);
        if (!FL(F_NOMASK))
            v &= 0xFFF;
        w16(0x10A, v);
        s1 = (FL(F_HEAD_EARLY) ? head : r16(0x56)) - v;
        if (s1 > 0x800) {
            st->whi++;
            s1 -= 0x1000;
        }
        if (!FL(F_WRAP1) && s1 < -0x800) {
            st->wlo++;
            s1 += 0x1000;
        }
        /* PS1-layout: actor */
        if (((s32)(s8)rec[0x174] & 0xC0) == 0) {
            st->nolock++;
            call(FTE_3F188, rec, s1, 1, 0);
        } else if (m41044(rec) == 0) {
            call(FTE_3F188, rec, s1, 0, 0);
        } else {
            st->held++;
        }
        v1 = FL(F_CUR_EARLY) ? r16(0x108) : 0;
        /* PS1-layout: actor */
        s1 = (s32)((u32)call(FTE_3129C, rec + 0x14, (long long)(intptr_t)to, 0, 0) + (FL(F_ELEV_SIGN) ? 0xC00u : (u32)-0xC00));
        if (!FL(F_CUR_EARLY))
            v1 = r16(0x108);
        if (s1 == v1) {
            st->eq++;
            w16(0x10E, 0);
        } else if ((s32)((u32)s1 - (u32)v1) > 0) {
            st->pos++;
            a0 = r16(0x10E);
            if (a0 >= 0) {
                w16(0x10E, a0 + 4);
                if (FL(F_CLAMP_P) ? r16(0x10E) > 0x41 : r16(0x10E) >= 0x41) {
                    st->pclamp++;
                    w16(0x10E, 0x40);
                }
            } else {
                st->pneg++;
                w16(0x10E, 0);
            }
            a1 = r16(0x108);
            a0 = r16(0x10E);
            if (a0 < (s32)((u32)s1 - (u32)a1)) {
                st->pstep++;
                w16(0x108, a1 + a0);
            } else {
                w16(0x108, s1);
            }
            if (r16(0x108) >= 0x1C1) {
                st->pclamp++;
                w16(0x108, 0x1C0);
            }
        } else {
            st->neg++;
            a0 = r16(0x10E);
            if (a0 > 0) {
                st->nposv++;
                w16(0x10E, 0);
            } else {
                w16(0x10E, a0 - 4);
                if (FL(F_CLAMP_N) ? r16(0x10E) < -0x41 : r16(0x10E) < -0x40) {
                    st->nclamp++;
                    w16(0x10E, -0x40);
                }
            }
            a1 = r16(0x108);
            a0 = r16(0x10E);
            if ((s32)((u32)s1 - (u32)a1) < a0) {
                st->nstep++;
                w16(0x108, a1 + a0);
            } else {
                w16(0x108, s1);
            }
            if (r16(0x108) < -0x1C0) {
                st->nclamp++;
                w16(0x108, -0x1C0);
            }
        }
        hook(FTE_39630, r16(0x108), 0x15E, 0, 0);
        return;
    }
    /* the tail */
    call(FTE_41EF4, rec, 2, 0x40, 0);
    hook(FTE_39630, r16(0x108), 0x15E, 0, 0);
    if (!FL(F_STORE_LATE))
        w16(0x10E, 0);
    /* PS1-layout: actor */
    if (((s32)(s8)rec[0x174] & 0xC0) == 0) {
        st->tnolock++;
        call(FTE_42094, rec, 4, 0x48, 1);
    } else if ((FL(F_TAIL_SEL) ? m41044(rec) : m41158(rec)) == 0) {
        st->t41158_0++;
        call(FTE_42094, rec, 4, 0x48, 0);
    } else {
        st->tb4++;
        if (FL(F_B4_BYTE))
            /* PS1-layout: actor */
            rec[0xB4] = 0;
        else
            w16(0xB4, 0);
    }
    if (FL(F_STORE_LATE))
        w16(0x10E, 0);
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static Log log_c, log_m, log_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_log_bad;
static Stat tot;

static void run_both(Stat *st) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(&lg, 0, sizeof(lg));
    memset(st, 0, sizeof(*st));
    model(st);
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    Actor_action_aim_target(ps1ram + REC);
    log_c = lg;
    fm_save(&im_c);
    fm_load(&im_entry);
}

/* a flawed model on the entry image: rejected when its image or its call log differs from the C's */
static void run_flawed(int f) {
    Stat junk;

    flaw = f;
    memset(&lg, 0, sizeof(lg));
    memset(&junk, 0, sizeof(junk));
    model(&junk);
    log_f = lg;
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (!fm_equal(&im_f, &im_c) || memcmp(&log_f, &log_c, sizeof(Log)) != 0)
        rej[f]++;
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off, size, val;
    int ram; /* 1: `off` is an offset in ps1ram, 0: in the record */
} Pk;
#define P1(o, v) {o, 1, v, 0}
#define P2(o, v) {o, 2, (u32)(v) & 0xFFFFu, 0}
#define PR1(o, v) {o, 1, v, 1}
#define PR4(o, v) {o, 4, v, 1}
typedef struct {
    int fn;
    long long a[4];
} Cl;
typedef struct {
    const char *name;
    Pk set[12];
    s32 r3f224, rang, rdist;
    Cl calls[6];
    Pk want[8];
} Row;

#define RECP ((long long)REC)
#define FROM ((long long)REC + 0x14)
#define TO ((long long)TGT_OFF + 0x14)

static const Row rows[] = {
    /* 1: the first call clears the six halfwords; no target: the tail with no lock-on bit */
    {"init, no target",
     {P1(0xA, 0), P2(0x44, 0x111), P2(0x46, 0x222), P2(0x48, 0x333), P2(0x108, 0x55), P2(0x10A, 0x66), P2(0x10E, 0x77), PR4(W_TGT, 0), P1(0x174, 0)},
     0, 0, 0,
     {{FTE_41EF4, {RECP, 2, 0x40, 0}}, {FTE_39630, {0, 0x15E, 0, 0}}, {FTE_42094, {RECP, 4, 0x48, 1}}},
     {P1(0xA, 1), P2(0x44, 0), P2(0x46, 0), P2(0x48, 0), P2(0x108, 0), P2(0x10A, 0), P2(0x10E, 0)}},
    /* 2: no target, lock-on 0x40, row 0 of Weapon_turn_allowed is 0: Actor_weapon_blocks_turn_movement = 1: only +0xB4 = 0 and +0x10E = 0 */
    {"tail, lock 0x40, rowbyte 0",
     {P1(0xA, 1), PR4(W_TGT, 0), P1(0x174, 0x40), P1(0x170, 0), PR1(TAB3, 0), P2(0x108, 0x123), P2(0x10E, 7), P2(0xB4, 0x1234)},
     0, 0, 0,
     {{FTE_41EF4, {RECP, 2, 0x40, 0}}, {FTE_39630, {0x123, 0x15E, 0, 0}}},
     {P2(0x10E, 0), P2(0xB4, 0)}},
    /* 3: lock-on 0x80 (the signed byte -128) selects +0x171: row 1, byte 5: Actor_weapon_blocks_turn_movement = 0 -> Actor_aim_turn_step(.., 0) */
    {"tail, lock 0x80, row 1",
     {P1(0xA, 1), PR4(W_TGT, 0), P1(0x174, 0x80), P1(0x171, 1), PR1(TAB3 + 12, 5), P2(0x108, -5), P2(0x10E, 9)},
     0, 0, 0,
     {{FTE_41EF4, {RECP, 2, 0x40, 0}}, {FTE_39630, {-5, 0x15E, 0, 0}}, {FTE_42094, {RECP, 4, 0x48, 0}}},
     {P2(0x10E, 0)}},
    /* 4: a target, bit 1 of Hud_drawn_gauges clear: the tail without the Actor_manual_aim_requested call */
    {"target, flag bit clear",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 0xFFFFFFFDu), P1(0x174, 1), P2(0x108, 0x10), P2(0x10E, 2)},
     1, 0, 0,
     {{FTE_41EF4, {RECP, 2, 0x40, 0}}, {FTE_39630, {0x10, 0x15E, 0, 0}}, {FTE_42094, {RECP, 4, 0x48, 1}}},
     {P2(0x10E, 0)}},
    /* 5: Actor_manual_aim_requested returns 1: the tail after the call */
    {"Actor_manual_aim_requested = 1",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x108, 0x10), P2(0x10E, 2)},
     1, 0, 0,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_41EF4, {RECP, 2, 0x40, 0}}, {FTE_39630, {0x10, 0x15E, 0, 0}}, {FTE_42094, {RECP, 4, 0x48, 1}}},
     {P2(0x10E, 0)}},
    /* 6: aim, pitch below the elevation: bearing 0xABC (masked), turn 0x200 - 0xABC wrapped to 0x744, +0x10E 0x3C -> 0x40, the step reaches the elevation 0x50 */
    {"aim, up",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 6), P1(0x174, 0), P2(0x56, 0x200), P2(0x108, 0x10), P2(0x10E, 0x3C)},
     0, 0x1234ABC, 0xC50,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0x744, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0x50, 0x15E, 0, 0}}},
     {P2(0x10A, 0xABC), P2(0x10E, 0x40), P2(0x108, 0x50)}},
    /* 7: aim, pitch above the elevation, lock-on 0x40 and the button held (Actor_test_held_weapon_request = 1: no Actor_turn_heading), the turn 0xE00 wrapped to -0x200, +0x10E -0x3E -> -0x40 */
    {"aim, down, held",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0x40), P2(0x11C, 1), P2(0x13C, 1), P2(0x13A, 0), P1(0x170, 0), PR1(TAB1, 0), P2(0x56, 0xF00), P2(0x108, 0x10), P2(0x10E, -0x3E)},
     0, 0x100, 0xBD0,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {-0x30, 0x15E, 0, 0}}},
     {P2(0x10A, 0x100), P2(0x10E, -0x40), P2(0x108, -0x30)}},
    /* 8: aim, pitch at the elevation: +0x10E = 0 */
    {"aim, level",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, 0), P2(0x108, 0x20), P2(0x10E, 0x33)},
     0, 0, 0xC20,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0x20, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, 0)}},
    /* 9: the upper clamp of the pitch: 0x1B0 + 0x24 = 0x1D4 -> 0x1C0 */
    {"aim, up, clamp",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, 0), P2(0x108, 0x1B0), P2(0x10E, 0x20)},
     0, 0, 0xF00,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0x1C0, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, 0x24), P2(0x108, 0x1C0)}},
    /* 10: the lower clamp: -0x1B0 - 0x24 = -0x1D4 -> -0x1C0 */
    {"aim, down, clamp",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, 0), P2(0x108, -0x1B0), P2(0x10E, -0x20)},
     0, 0, 0x900,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {-0x1C0, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, -0x24), P2(0x108, -0x1C0)}},
    /* 11: rising with a falling +0x10E: the acceleration restarts at 0 (the pitch stays) */
    {"aim, up, reversal",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, 0), P2(0x108, 0), P2(0x10E, -8)},
     0, 0, 0xC05,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, 0)}},
    /* 12: falling with a rising +0x10E */
    {"aim, down, reversal",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, 0), P2(0x108, 0), P2(0x10E, 8)},
     0, 0, 0xBFB,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, 0)}},
    /* 13: the turn 0x7FFF is wrapped once (to 0x6FFF), not twice */
    {"aim, turn 0x7FFF",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, 0x7FFF), P2(0x108, 0x20), P2(0x10E, 0x33)},
     0, 0, 0xC20,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, 0x6FFF, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0x20, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, 0)}},
    /* 14: the turn -0x7FFF is wrapped once the other way (to -0x6FFF) */
    {"aim, turn -0x7FFF",
     {P1(0xA, 1), PR4(W_TGT, TGT_ADDR), PR4(W_FLAGS, 2), P1(0x174, 0), P2(0x56, -0x7FFF), P2(0x108, 0x20), P2(0x10E, 0x33)},
     0, 0, 0xC20,
     {{FTE_3F224, {RECP, 0, 0, 0}}, {FTE_31268, {FROM, TO, 0, 0}}, {FTE_3F188, {RECP, -0x6FFF, 1, 0}}, {FTE_3129C, {FROM, TO, 0, 0}}, {FTE_39630, {0x20, 0x15E, 0, 0}}},
     {P2(0x10A, 0), P2(0x10E, 0)}},
};

static void apply(FmImg *im, const Pk *k, int to_image) {
    u32 o = k->ram ? k->off : REC + k->off;
    u32 b;

    for (b = 0; b < k->size; b++) {
        u8 v = (u8)(k->val >> (8 * b));

        if (to_image)
            im->ram[o + b] = v;
        else
            ps1ram[o + b] = v;
    }
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    unsigned k, ncalls = 0;
    int ok, f;

    fm_load(&im_base);
    for (k = 0; k < sizeof(r->set) / sizeof(r->set[0]); k++)
        if (r->set[k].size != 0)
            apply(NULL, &r->set[k], 0);
    memset(&sc, 0, sizeof(sc));
    sc.r3f224 = r->r3f224;
    sc.rang = r->rang;
    sc.rdist = r->rdist;
    run_both(&st);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].size != 0)
            apply(&im_want, &r->want[k], 1);
    for (k = 0; k < sizeof(r->calls) / sizeof(r->calls[0]); k++)
        if (r->calls[k].fn != 0)
            ncalls++;
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && log_c.n == (int)ncalls && log_m.n == (int)ncalls && log_c.over == 0 && log_m.over == 0;
    for (k = 0; ok && k < ncalls; k++) {
        const Cl *c = &r->calls[k];
        int j;

        if (log_c.ev[k].fn != c->fn || log_m.ev[k].fn != c->fn)
            ok = 0;
        for (j = 0; j < 4; j++)
            if (log_c.ev[k].a[j] != c->a[j] || log_m.ev[k].a[j] != c->a[j])
                ok = 0;
    }
    ok = ok && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Actor_action_aim_target: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + REC, im_c.ram + REC, im_m.ram + REC, WIN));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static s32 pick16(void) {
    static const s16 edge[] = {0, 1, -1, 2, -2, 4, -4, 0x3C, -0x3C, 0x3D, -0x3D, 0x40, -0x40, 0x41, -0x41, 0x44, -0x44, 0x1C0, -0x1C0, 0x1BF, -0x1BF, 0x1C1, -0x1C1, 0x7FFF, -0x8000, 0x800, -0x800, 0x801, -0x801};
    u32 r = rng();

    return r % 3 == 0 ? edge[(r >> 4) % (sizeof(edge) / sizeof(edge[0]))] : r % 3 == 1 ? (s32)(s16)(rng() >> 5) : rnd(-0x200, 0x200);
}

static void setup_case(void) {
    u8 *rec;
    s32 i, cur, delta;
    u32 t;

    fm_load(&im_base);
    rec = ps1ram + REC;
    memset(&sc, 0, sizeof(sc));
    /* PS1-layout: actor */
    rec[0xA] = rng() % 4 == 0 ? 0 : (u8)(1 + rng() % 200);
    t = rng() % 4;
    /* PS1-layout: actor */
    rec[0x174] = (u8)((t << 6) | (rng() & 0x3F));
    w16(0x56, rng() % 3 == 0 ? pick16() : rnd(-0x1800, 0x1800));
    w16(0x108, pick16());
    w16(0x10E, pick16());
    w16(0x11C, (s32)(rng() & 0xFFFF));
    w16(0x13C, rng() % 2 ? (s32)(rng() & 0xFFFF) : r16(0x11C));
    w16(0x13A, rng() % 2 ? (s32)(rng() & 0xFFFF) : r16(0x11C));
    /* PS1-layout: actor */
    rec[0x170] = rng() % 10 == 0 ? (u8)rng() : (u8)rnd(-4, 4);
    /* PS1-layout: actor */
    rec[0x171] = rng() % 10 == 0 ? (u8)rng() : (u8)rnd(-4, 4);
    for (i = -4; i <= 4; i++) {
        ps1ram[TAB1 + i * 12] = rng() % 2 ? 0 : (u8)(1 + rng() % 255);
        ps1ram[TAB3 + i * 12] = rng() % 2 ? 0 : (u8)(1 + rng() % 255);
    }
    wr32(W_TGT, rng() % 6 == 0 ? 0 : TGT_ADDR);
    wr32(W_FLAGS, (rng() & ~2u) | (rng() % 5 ? 2u : 0u));
    for (i = 0; i < 12; i++)
        ps1ram[TGT_OFF + 0x14 + i] = (u8)rng();
    sc.r3f224 = rng() % 3 == 0 ? (rng() % 2 ? 1 : (s32)rng()) : 0;
    sc.rang = (s32)rng();
    sc.sc_f188 = rng() % 3 == 0;
    sc.sc_ang = rng() % 3 == 0;
    sc.sc_dist = rng() % 3 == 0;
    sc.v108_f188 = pick16();
    sc.v10e_f188 = pick16();
    sc.v56_ang = pick16();
    sc.v108_dist = pick16();
    cur = sc.sc_dist ? sc.v108_dist : sc.sc_f188 ? sc.v108_f188 : r16(0x108);
    t = rng() % 8;
    delta = t == 0 ? 0 : t == 1 ? 1 : t == 2 ? -1 : t == 3 ? rnd(-3, 3) : t == 4 ? rnd(-0x600, 0x600) : t == 5 ? rnd(-0x100, 0x100) : t == 6 ? (s32)(rng() >> 8) : rnd(-0x60, 0x60);
    sc.rdist = (s32)((u32)cur + (u32)delta + 0xC00u);
}

static void run_case(void) {
    static Stat st;
    int ok, f;

    setup_case();
    run_both(&st);
    ok = fm_equal(&im_c, &im_m) && memcmp(&log_c, &log_m, sizeof(Log)) == 0 && log_c.over == 0;
    if (!ok) {
        fprintf(stderr, "Actor_action_aim_target: random case %u: the C and the model differ\n", n_cases);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_log_bad++;
    }
    FT_CHECK(ok);
    tot.init += st.init > 0;
    tot.aim += st.aim > 0;
    tot.t0 += st.t0 > 0;
    tot.tflag += st.tflag > 0;
    tot.tcall += st.tcall > 0;
    tot.pos += st.pos > 0;
    tot.neg += st.neg > 0;
    tot.eq += st.eq > 0;
    tot.pclamp += st.pclamp > 0;
    tot.nclamp += st.nclamp > 0;
    tot.pstep += st.pstep > 0;
    tot.nstep += st.nstep > 0;
    tot.whi += st.whi > 0;
    tot.wlo += st.wlo > 0;
    tot.nolock += st.nolock > 0;
    tot.held += st.held > 0;
    tot.tnolock += st.tnolock > 0;
    tot.t41158_0 += st.t41158_0 > 0;
    tot.tb4 += st.tb4 > 0;
    tot.pneg += st.pneg > 0;
    tot.nposv += st.nposv > 0;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    if (n_cases < 4000)
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(f);
    n_cases++;
}

void functest_Actor_action_aim_target(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ft_hook_Actor_action_aim_target = hook;
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x3EEC0u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "8003EEC0 counts: cases %u init %u aim %u t0 %u tflag %u tcall %u pos %u neg %u eq %u pclamp %u nclamp %u pstep %u nstep %u whi %u wlo %u nolock %u held %u tnolock %u t41158_0 %u tb4 %u pneg %u nposv %u\n",
                n_cases, tot.init, tot.aim, tot.t0, tot.tflag, tot.tcall, tot.pos, tot.neg, tot.eq, tot.pclamp, tot.nclamp, tot.pstep, tot.nstep, tot.whi, tot.wlo, tot.nolock, tot.held,
                tot.tnolock, tot.t41158_0, tot.tb4, tot.pneg, tot.nposv);
    FT_CHECK(n_log_bad == 0);
    FT_CHECK(tot.init > 500 && tot.aim > 1000 && tot.t0 > 500 && tot.tflag > 200 && tot.tcall > 200);
    FT_CHECK(tot.pos > 500 && tot.neg > 500 && tot.eq > 50 && tot.pclamp > 100 && tot.nclamp > 100 && tot.pstep > 200 && tot.nstep > 200);
    FT_CHECK(tot.whi > 100 && tot.wlo > 100 && tot.nolock > 200 && tot.held > 20);
    FT_CHECK(tot.tnolock > 100 && tot.t41158_0 > 50 && tot.tb4 > 50 && tot.pneg > 50 && tot.nposv > 50);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Actor_action_aim_target: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Actor_action_aim_target: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    ft_hook_Actor_action_aim_target = NULL;
    fm_load(&saved);
}
