/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, player offsets, state numbers and expected values derived by hand from the asm. */
/* Equivalence test of `Stg_interactive_object_state` of the st00 overlay (src/ovl/st00/interactive_objects.c, MATCHING again since m7-fp5fam1, ruling FP5-Q1 (a), user 2026-12-01; first MATCHING in m7-swfix16, FUNCTIONAL in between; the C symbol of the PC build is st00__Stg_interactive_object_state): the state
 * handler of an interactive stage object. The expectation comes from the original asm, read instruction by instruction (Stg_interactive_object_state.s of the matching build's split,
 * 0x438 bytes):
 *
 *   - the state byte S = rec[8] (lbu) picks a block by the jump table jtbl_801000D4 (sltiu 0xB: 11 or more goes to the tail; the slots, decoded from the .word list: 0 ->
 *     6B5C, 1 -> 6B74, 2 -> 6BC8, 3 -> 6C00, 4 -> 6C58, 5 -> 6C64, 6 -> 6E70, 7 -> 6CB4, 8 -> 6E0C, 9 -> 6E70, 10 -> 6EA0); s0 = rec, s1 = the player (Player_work), s2 = rec + 0x308;
 *   - 0: Stg_interactive_object_setup(rec), then rec[8] = rec[8] + 1 (reloaded after the call) and on into 1; 1: Stg_interactive_object_available(rec) & 0xFF nonzero: Actor_anim_select_yaw_pose(rec, 0, 0); zero:
 *     Actor_anim_select_yaw_pose(rec, 2, 0x10) and the halfword +0x308 |= 2 (reloaded after the call); then rec[8] + 1 (reloaded) and on into 2;
 *   - 2: the player's word +0x184 must equal rec's PS1 address (anything else: the tail, no store); then Stg_interactive_object_facing_test(rec) & 0xFF nonzero: rec[8] = rec[8] + 1
 *     (reloaded), zero: the word +0x184 = 0; then the tail;
 *   - 3: Actor_end_check(player) zero: the tail; else the player's byte +8 = 3, +9 = 0, +0x448 = 0x30, the word +0xC = 0 (the last store sits in the delay slot of the call,
 *     so it is made before it), Pool_apply_flags(0x3FE, 1), then rec[0] |= 1, rec[6] |= 1, rec[8] + 1 (all read after the call); 4: rec[8] + 1;
 *   - 5: the halfword +0x308 & 2 clear: Actor_anim_select_yaw_pose(rec, 1, 0) and Sound_queue_command_at(0x103, rec + 0x14); set: rec[8] + 1; then in both rec[8] = rec[8] + 1 (reloaded);
 *     8: the same with the word D_80098A58 & 0x08000000 clear (set: straight to the tail), Actor_anim_select_yaw_pose(rec, 2, 0) and the sound 0x104;
 *   - 6 and 9: the signed byte +0xA7 negative: rec[8] + 1; then Actor_anim_tick_b(rec) and the tail;
 *   - 7: Stg_interactive_object_available(rec) & 0xFF zero: Moji_start_row_message(2, 2, 0, 0). Otherwise by the signed byte d = +0xD: 0: Player_post_request(rec + 0x14, 2, 0, signed +0xE); 1:
 *     Player_post_request(rec + 0x14, 2, 0, 0); a negative d: Moji_start_row_message(2, 1, ((d & 0x7F) << 8 | +0xE), 0) (the asm multiplies by 10 and divides by 10 again) and
 *     Sce_flag_set(signed +0xC + 0x400); else the signed byte +0xE equal to -1: Moji_start_row_message(2, 2, 0, 0); else by the signed byte +0xC, 0x40 or 0x42: Player_post_request(rec + 0x14, 2, 0, 0xC), any
 *     other: Moji_start_row_message(2, 0, +0xE (unsigned), 0); then Sce_flag_set(signed +0xC + 0x400) and the player's byte +0x448 = 0x35 (the store sits in the delay slot of the jump); every
 *     path then rec[8] = rec[8] + 1 (reloaded);
 *   - 10: Pool_apply_flags(0x3FE, 2), Actor_work_clear(player), the player's byte +0 (read after the call) |= 2 and the word +0x184 = 0 (stored first), the halfword +0x308 &= 0xFFFD,
 *     rec[8] = 1; then the tail;
 *   - the tail (also for 6, 9 and every state of 11 or more): Hit_queue_test(rec, 1, 0, 0), Nearobj_append_single(rec + 0x14, 0x28, 0, 0x8000, rec[1], rec + 0x320, 0x04000000, 0, 0x80), the
 *     word +0x320 = 0.
 *
 * The callees are recording doubles (wraps.h/wraps.c: the generic hook for the nine one-to-four-argument callees, the own hooks of Sound_queue_command_at and Nearobj_append_single): each call is
 * logged with its arguments (a pointer as the offset from ps1ram) and a snapshot of the whole record window and the player window at the call, so a store moved across a call shows.
 * A case may make one call write a value to the record or the player (a poke: the callee changes the byte the asm reloads), which tells a reload from a remembered value.
 *
 * Expectations. (1) The literal rows: the complete image of the windows = the initial image with only the changes listed by hand, and the events (kind, arguments, the state
 * byte, the player's byte +8 and word +0xC seen at the call) written down by hand. (2) `model()`, the asm above over an image of the windows in the asm's order, with the events
 * recorded from the image at the call: model == literal rows, and C == model on the whole image (all of ps1ram and the scratchpad, sf_diff: a collateral store shows) and on the
 * events. The model-only controls (`g_wrong` 1..16, each rejected by a literal row). (3) Seeded random cases with the paths counted. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdlib.h>

void st00__Stg_interactive_object_state(StgRec *rec);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define REC_A (PS1_KSEG0_BASE + REC) /* the record's PS1 address */
#define PL 0x000B51B0u               /* Player_work, the player */
#define PL_LEN 0x460u
#define FLG 0x00098A58u /* D_80098A58 */
#define FLG_W 0x00098A50u
#define FLG_LEN 0x10u

enum {
    EV_6974 = 1, EV_73A4, EV_73F0, EV_22A8, EV_1A050, EV_EE90, EV_42238, EV_42314, EV_63BC8, EV_5C150, EV_DA8C, EV_2488, EV_51B68, EV_41BC
};
#define NARG 9

typedef struct {
    int kind;
    long long a[NARG];
    u8 rec[REC_LEN];
    u8 pl[PL_LEN];
} Ev;
#define MAXEV 16

typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    u8 st, f00, f01, f06, f0D, f0E, f0C, fA7;
    u16 f308;
    int f184m;                  /* the player's word +0x184: 0 = rec's KSEG0 address, 1 = 0, 2 = rec's KSEG1 address, 3 = rec + 1 */
    s32 r73A4, r73F0, r42238;   /* the callees' answers (the asm keeps only the low byte of the first two) */
    u32 flg;                    /* D_80098A58 */
    u8 pk, p09, p00, p448;      /* the player's bytes +8, +9, +0, +0x448 */
    u32 pw;                     /* the player's word +0xC */
    int pat;                    /* the call that writes the poke after it was logged (-1: none) */
    u32 poff, pval;
    u8 pwid;
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log g_log;
static const Case *g_c;
static unsigned g_hook_bad;

#define RK(c) do { if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "st00 Stg_interactive_object_state (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

static void ev_add(Log *lg, int kind, const long long *a, const u8 *rec, const u8 *pl) {
    Ev *e;

    if (lg->n >= MAXEV) {
        g_hook_bad++;
        return;
    }
    e = &lg->e[lg->n++];
    e->kind = kind;
    memcpy(e->a, a, sizeof(e->a));
    memcpy(e->rec, rec, REC_LEN);
    memcpy(e->pl, pl, PL_LEN);
}

/* the poke after logged call number `idx` */
static void poke_ram(const Case *c, unsigned idx) {
    if (c->pat < 0 || (unsigned)c->pat != idx) {
        return;
    }
    switch (c->pwid) {
    case 1:
        ps1ram[c->poff] = (u8)c->pval;
        break;
    case 2:
        *(u16 *)(ps1ram + c->poff) = (u16)c->pval;
        break;
    default:
        *(u32 *)(ps1ram + c->poff) = c->pval;
        break;
    }
}

static long long off_of(const void *p) { return (long long)((const u8 *)p - ps1ram); }

static long long h_ev(int kind, long long a0, long long a1, long long a2, long long a3, long long a4, long long a5, long long a6, long long a7, long long a8) {
    long long a[NARG] = {a0, a1, a2, a3, a4, a5, a6, a7, a8};
    unsigned idx = g_log.n;

    ev_add(&g_log, kind, a, ps1ram + REC, ps1ram + PL);
    poke_ram(g_c, idx);
    return kind == EV_73A4 ? g_c->r73A4 : kind == EV_73F0 ? g_c->r73F0 : kind == EV_42238 ? g_c->r42238 : 0;
}

static long long hook(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_ST00_6974:
        return h_ev(EV_6974, off_of((void *)(intptr_t)a), 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_ST00_73A4:
        return h_ev(EV_73A4, off_of((void *)(intptr_t)a), 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_ST00_73F0:
        return h_ev(EV_73F0, off_of((void *)(intptr_t)a), 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_22A8:
        return h_ev(EV_22A8, off_of((void *)(intptr_t)a), (s32)b, (s32)c, 0, 0, 0, 0, 0, 0);
    case FTG_EE90:
        return h_ev(EV_EE90, (s32)a, (s32)b, 0, 0, 0, 0, 0, 0, 0);
    case FTG_42238:
        return h_ev(EV_42238, off_of((void *)(intptr_t)a), 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_42314:
        return h_ev(EV_42314, off_of((void *)(intptr_t)a), 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_63BC8:
        return h_ev(EV_63BC8, (long long)(u32)a, (s32)b, (s32)(u32)c, (s32)(c >> 32), 0, 0, 0, 0, 0);
    case FTG_5C150:
        return h_ev(EV_5C150, (s32)a, (s32)b, (long long)(u32)c, (s32)(c >> 32), 0, 0, 0, 0, 0);
    case FTG_DA8C:
        return h_ev(EV_DA8C, (long long)(u32)a, 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_2488:
        return h_ev(EV_2488, off_of((void *)(intptr_t)a), 0, 0, 0, 0, 0, 0, 0, 0);
    case FTG_51B68:
        return h_ev(EV_51B68, off_of((void *)(intptr_t)a), (s32)b, (s32)(u32)c, (long long)(u32)(c >> 32), 0, 0, 0, 0, 0);
    default:
        g_hook_bad++;
        return 0;
    }
}
static void h_sound(s16 id, void *pos) { (void)h_ev(EV_1A050, id, off_of(pos), 0, 0, 0, 0, 0, 0, 0); }
static s32 h_41bc(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    return (s32)h_ev(EV_41BC, off_of(a), b, c, d, e, off_of(f), g, h, i);
}

static void build(SfImg *m, const Case *c) {
    sf_reset(m);
    sf_add(m, REC, REC_LEN);
    sf_add(m, PL, PL_LEN);
    sf_add(m, FLG_W, FLG_LEN);
    sf_random(m);
    sf_st8(m, REC + 8, c->st);
    sf_st8(m, REC + 0, c->f00);
    sf_st8(m, REC + 1, c->f01);
    sf_st8(m, REC + 6, c->f06);
    sf_st8(m, REC + 0xD, c->f0D);
    sf_st8(m, REC + 0xE, c->f0E);
    sf_st8(m, REC + 0xC, c->f0C);
    sf_st8(m, REC + 0xA7, c->fA7);
    sf_st16(m, REC + 0x308, c->f308);
    sf_st32(m, REC + 0x320, 0x0BADF00Du);
    sf_st32(m, PL + 0x184, c->f184m == 0 ? REC_A : c->f184m == 1 ? 0u : c->f184m == 2 ? PS1_KSEG1_BASE + REC : REC_A + 1u);
    sf_st32(m, FLG, c->flg);
    sf_st8(m, PL + 8, c->pk);
    sf_st8(m, PL + 9, c->p09);
    sf_st8(m, PL + 0, c->p00);
    sf_st8(m, PL + 0x448, c->p448);
    sf_st32(m, PL + 0xC, c->pw);
}

static void m_poke(SfImg *m, const Case *c, unsigned idx) {
    if (c->pat < 0 || (unsigned)c->pat != idx) {
        return;
    }
    switch (c->pwid) {
    case 1:
        sf_st8(m, c->poff, (u8)c->pval);
        break;
    case 2:
        sf_st16(m, c->poff, (u16)c->pval);
        break;
    default:
        sf_st32(m, c->poff, c->pval);
        break;
    }
}

/* one callee call of the model: the event (the windows as they are), the poke, the answer */
static long long m_ev(SfImg *m, Log *lg, const Case *c, int kind, long long a0, long long a1, long long a2, long long a3, long long a4, long long a5, long long a6, long long a7, long long a8) {
    long long a[NARG] = {a0, a1, a2, a3, a4, a5, a6, a7, a8};
    u8 rec[REC_LEN], pl[PL_LEN];
    unsigned i, idx = lg->n;

    for (i = 0; i < REC_LEN; i++) {
        rec[i] = sf_ld8(m, REC + i);
    }
    for (i = 0; i < PL_LEN; i++) {
        pl[i] = sf_ld8(m, PL + i);
    }
    ev_add(lg, kind, a, rec, pl);
    m_poke(m, c, idx);
    return kind == EV_73A4 ? c->r73A4 : kind == EV_73F0 ? c->r73F0 : kind == EV_42238 ? c->r42238 : 0;
}
#define E0(k, ...) m_ev(m, lg, c, k, __VA_ARGS__)

static void model(SfImg *m, const Case *c, Log *lg) {
    u8 st = sf_ld8(m, REC + 8), v;
    s32 d, e, cc;

    lg->n = 0;
    if (st >= 11) {
        goto L_tail;
    }
    switch (st) {
    case 0: goto L_6B5C;
    case 1: goto L_6B74;
    case 2: goto L_6BC8;
    case 3: goto L_6C00;
    case 4: goto L_6C58;
    case 5: goto L_6C64;
    case 6: goto L_6E70;
    case 7: goto L_6CB4;
    case 8: goto L_6E0C;
    case 9: goto L_6E70;
    default: goto L_6EA0;
    }
L_6B5C:
    E0(EV_6974, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    if (g_wrong == 1) {
        goto L_tail;
    }
    sf_st8(m, REC + 8, (u8)(sf_ld8(m, REC + 8) + 1));
L_6B74:
    if ((E0(EV_73A4, REC, 0, 0, 0, 0, 0, 0, 0, 0) & 0xFF) != (g_wrong == 2 ? 0xFFu : 0u)) {
        E0(EV_22A8, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    } else {
        E0(EV_22A8, REC, 2, 0x10, 0, 0, 0, 0, 0, 0);
        sf_st16(m, REC + 0x308, (u16)(sf_ld16(m, REC + 0x308) | (g_wrong == 3 ? 1u : 2u)));
    }
    sf_st8(m, REC + 8, (u8)(sf_ld8(m, REC + 8) + 1));
L_6BC8:
    if ((g_wrong == 4 ? sf_ld32(m, PL + 0x184) == REC_A : sf_ld32(m, PL + 0x184) != REC_A)) {
        goto L_tail;
    }
    if ((E0(EV_73F0, REC, 0, 0, 0, 0, 0, 0, 0, 0) & 0xFF) != 0) {
        v = (u8)(sf_ld8(m, REC + 8) + 1);
        goto L_6ED8;
    }
    if (g_wrong != 5) {
        sf_st32(m, PL + 0x184, 0);
    }
    goto L_6EDC;
L_6C00:
    if (E0(EV_42238, PL, 0, 0, 0, 0, 0, 0, 0, 0) == 0) {
        goto L_6EDC;
    }
    sf_st8(m, PL + 8, 3);
    if (g_wrong != 6) {
        sf_st8(m, PL + 9, 0);
    }
    sf_st8(m, PL + 0x448, g_wrong == 7 ? 0x31 : 0x30);
    if (g_wrong == 8) {
        E0(EV_EE90, 0x3FE, 1, 0, 0, 0, 0, 0, 0, 0);
        sf_st32(m, PL + 0xC, 0);
    } else {
        sf_st32(m, PL + 0xC, 0);
        E0(EV_EE90, 0x3FE, 1, 0, 0, 0, 0, 0, 0, 0);
    }
    sf_st8(m, REC + 0, (u8)(sf_ld8(m, REC + 0) | 1));
    sf_st8(m, REC + 6, (u8)(sf_ld8(m, REC + 6) | 1));
    sf_st8(m, REC + 8, (u8)(sf_ld8(m, REC + 8) + 1));
    goto L_6EDC;
L_6C58:
    v = (u8)(sf_ld8(m, REC + 8) + 1);
    goto L_6ED8;
L_6C64:
    if ((sf_ld16(m, REC + 0x308) & 2) == 0) {
        E0(EV_22A8, REC, 1, 0, 0, 0, 0, 0, 0, 0);
        E0(EV_1A050, 0x103, REC + 0x14, 0, 0, 0, 0, 0, 0, 0);
        if (g_wrong == 9) {
            goto L_6EDC;
        }
    } else {
        sf_st8(m, REC + 8, (u8)(sf_ld8(m, REC + 8) + 1));
    }
    v = (u8)(sf_ld8(m, REC + 8) + 1);
    goto L_6ED8;
L_6CB4:
    if ((E0(EV_73A4, REC, 0, 0, 0, 0, 0, 0, 0, 0) & 0xFF) == 0) {
        goto L_6DEC;
    }
    d = (s8)sf_ld8(m, REC + 0xD);
    if (d == 0) {
        E0(EV_63BC8, REC_A + 0x14, 2, 0, (s8)sf_ld8(m, REC + 0xE), 0, 0, 0, 0, 0);
        goto L_6E00;
    }
    if (d == (g_wrong == 10 ? 2 : 1)) {
        E0(EV_63BC8, REC_A + 0x14, 2, 0, 0, 0, 0, 0, 0, 0);
        goto L_6E00;
    }
    if ((d & 0x80) != 0) {
        s32 n = ((d & 0x7F) << 8) | sf_ld8(m, REC + 0xE);

        E0(EV_5C150, 2, 1, n * 10 / 10, 0, 0, 0, 0, 0, 0);
        E0(EV_DA8C, (s32)((s8)sf_ld8(m, REC + 0xC) + 0x400), 0, 0, 0, 0, 0, 0, 0, 0);
        goto L_6E00;
    }
    e = (s8)sf_ld8(m, REC + 0xE);
    if (e == -1) {
        goto L_6DEC;
    }
    cc = (s8)sf_ld8(m, REC + 0xC);
    if (cc == 0x40 || (g_wrong != 11 && cc == 0x42)) {
        E0(EV_63BC8, REC_A + 0x14, 2, 0, 0xC, 0, 0, 0, 0, 0);
    } else {
        E0(EV_5C150, 2, 0, e & 0xFF, 0, 0, 0, 0, 0, 0);
    }
    E0(EV_DA8C, (s32)((s8)sf_ld8(m, REC + 0xC) + 0x400), 0, 0, 0, 0, 0, 0, 0, 0);
    if (g_wrong != 12) {
        sf_st8(m, PL + 0x448, 0x35);
    }
    goto L_6E00;
L_6DEC:
    E0(EV_5C150, 2, 2, 0, 0, 0, 0, 0, 0, 0);
L_6E00:
    v = (u8)(sf_ld8(m, REC + 8) + 1);
    goto L_6ED8;
L_6E0C:
    if ((g_wrong != 13 && (sf_ld32(m, FLG) & 0x08000000u) != 0)) {
        goto L_tail;
    }
    if ((sf_ld16(m, REC + 0x308) & 2) == 0) {
        E0(EV_22A8, REC, 2, 0, 0, 0, 0, 0, 0, 0);
        E0(EV_1A050, 0x104, REC + 0x14, 0, 0, 0, 0, 0, 0, 0);
    } else {
        sf_st8(m, REC + 8, (u8)(sf_ld8(m, REC + 8) + 1));
    }
    v = (u8)(sf_ld8(m, REC + 8) + 1);
    goto L_6ED8;
L_6E70:
    if (g_wrong == 14 ? (s8)sf_ld8(m, REC + 0xA7) > 0 : (s8)sf_ld8(m, REC + 0xA7) >= 0) {
        goto L_6E90;
    }
    sf_st8(m, REC + 8, (u8)(sf_ld8(m, REC + 8) + 1));
L_6E90:
    E0(EV_2488, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    goto L_tail;
L_6EA0:
    E0(EV_EE90, 0x3FE, 2, 0, 0, 0, 0, 0, 0, 0);
    E0(EV_42314, PL, 0, 0, 0, 0, 0, 0, 0, 0);
    sf_st32(m, PL + 0x184, 0);
    sf_st8(m, PL + 0, (u8)(sf_ld8(m, PL + 0) | 2));
    sf_st16(m, REC + 0x308, (u16)(sf_ld16(m, REC + 0x308) & (g_wrong == 15 ? 0xFFFEu : 0xFFFDu)));
    v = 1;
L_6ED8:
    sf_st8(m, REC + 8, v);
L_6EDC:
L_tail:
    E0(EV_51B68, REC, 1, 0, 0, 0, 0, 0, 0, 0);
    E0(EV_41BC, REC + 0x14, 0x28, 0, 0x8000, sf_ld8(m, REC + 1), REC + 0x320, 0x04000000, 0, g_wrong == 16 ? 0x81 : 0x80);
    sf_st32(m, REC + 0x320, 0);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off;
    u8 w;
    u32 val;
} Patch;

typedef struct {
    int kind;
    long long a[NARG];
    u8 st;  /* rec[8] at the call */
    u8 pk;  /* the player's byte +8 at the call */
    u32 pw; /* the player's word +0xC at the call */
} REv;

#define MAXP 12
#define MAXRE 8
typedef struct {
    const char *name;
    Case c;
    unsigned np, ne;
    Patch p[MAXP];
    REv e[MAXRE];
} Row;

static Row g_rows[40];
static unsigned g_nrows;

/* the default case: all bytes with recognisable values, the player bound to the record (word +0x184 = rec) */
static Case mk(u8 st) {
    Case c;

    memset(&c, 0, sizeof(c));
    c.st = st;
    c.f00 = 0x10;
    c.f01 = 0x77;
    c.f06 = 0x20;
    c.f0D = 5;
    c.f0E = 0x33;
    c.f0C = 0x11;
    c.fA7 = 0;
    c.f308 = 0x0100;
    c.f184m = 0;
    c.r73A4 = 1;
    c.r73F0 = 1;
    c.r42238 = 1;
    c.pk = 1;
    c.p09 = 0x55;
    c.p00 = 0x10;
    c.p448 = 0x7A;
    c.pw = 0x12345678u;
    c.pat = -1;
    return c;
}

static Row *row(const char *name, Case c) {
    Row *r = &g_rows[g_nrows++];

    memset(r, 0, sizeof(*r));
    r->name = name;
    r->c = c;
    return r;
}
static void patch(Row *r, u32 off, u8 w, u32 val) {
    FT_CHECK(r->np < MAXP);
    r->p[r->np].off = off;
    r->p[r->np].w = w;
    r->p[r->np].val = val;
    r->np++;
}
static void evt(Row *r, int kind, u8 st, u8 pk, u32 pw, long long a0, long long a1, long long a2, long long a3, long long a4, long long a5, long long a6, long long a7, long long a8) {
    REv *e = &r->e[r->ne++];

    FT_CHECK(r->ne <= MAXRE);
    e->kind = kind;
    e->a[0] = a0; e->a[1] = a1; e->a[2] = a2; e->a[3] = a3; e->a[4] = a4; e->a[5] = a5; e->a[6] = a6; e->a[7] = a7; e->a[8] = a8;
    e->st = st;
    e->pk = pk;
    e->pw = pw;
}
/* the tail's two events and the clear of the word +0x320, with the state byte, the player's byte +8 and the word +0xC at the tail */
static void tail(Row *r, u8 st, u8 pk, u32 pw) {
    evt(r, EV_51B68, st, pk, pw, REC, 1, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_41BC, st, pk, pw, REC + 0x14, 0x28, 0, 0x8000, r->c.f01, REC + 0x320, 0x04000000, 0, 0x80);
    patch(r, REC + 0x320, 4, 0);
}

static void rows_init(void) {
    Case c;
    Row *r;

    /* state 0: Stg_interactive_object_setup, state 1, on into 1 (Stg_interactive_object_available = 1: animation 0), state 2, on into 2 (the player bound: Stg_interactive_object_facing_test = 1: state 3) */
    r = row("state 0: through 1 and 2 to state 3", mk(0));
    evt(r, EV_6974, 0, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_73A4, 1, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_22A8, 1, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_73F0, 2, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 3);
    tail(r, 3, 1, 0x12345678u);

    c = mk(0);
    c.r73A4 = 0x100; /* only the low byte counts: zero */
    c.r73F0 = 0x200;
    r = row("state 0, Stg_interactive_object_available = 0x100 (low byte zero): animation 2, group flag 2; Stg_interactive_object_facing_test low byte zero: unbind", c);
    evt(r, EV_6974, 0, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_73A4, 1, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_22A8, 1, 1, 0x12345678u, REC, 2, 0x10, 0, 0, 0, 0, 0, 0);
    evt(r, EV_73F0, 2, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 2);
    patch(r, REC + 0x308, 2, 0x0102);
    patch(r, PL + 0x184, 4, 0);
    tail(r, 2, 1, 0x12345678u);

    c = mk(0);
    c.pat = 0; /* Stg_interactive_object_setup sets the state byte to 5: the increment is of the reloaded byte */
    c.poff = REC + 8;
    c.pwid = 1;
    c.pval = 5;
    c.f184m = 1;
    r = row("state 0, the callee sets state 5: reloaded, 6; on into 1 and 2 (not bound: the tail)", c);
    evt(r, EV_6974, 0, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_73A4, 6, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_22A8, 6, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 7);
    tail(r, 7, 1, 0x12345678u);

    c = mk(1);
    c.r73A4 = 0;
    c.pat = 1; /* Actor_anim_select_yaw_pose sets the flags: the halfword is reloaded */
    c.poff = REC + 0x308;
    c.pwid = 2;
    c.pval = 0x0040;
    c.f184m = 2;
    r = row("state 1, answer 0: animation 2; the group halfword was changed by the callee: the OR is of the reloaded value; KSEG1 address: not bound", c);
    evt(r, EV_73A4, 1, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_22A8, 1, 1, 0x12345678u, REC, 2, 0x10, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 2);
    patch(r, REC + 0x308, 2, 0x0042);
    tail(r, 2, 1, 0x12345678u);

    r = row("state 2, bound, Stg_interactive_object_facing_test nonzero: state 3", mk(2));
    evt(r, EV_73F0, 2, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 3);
    tail(r, 3, 1, 0x12345678u);

    c = mk(2);
    c.r73F0 = 0;
    r = row("state 2, bound, Stg_interactive_object_facing_test zero: unbind", c);
    evt(r, EV_73F0, 2, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, PL + 0x184, 4, 0);
    tail(r, 2, 1, 0x12345678u);

    c = mk(2);
    c.f184m = 3; /* rec + 1: not equal */
    r = row("state 2, not bound: the tail only", c);
    tail(r, 2, 1, 0x12345678u);

    r = row("state 3, Actor_end_check nonzero: the player to state 3, the record marked", mk(3));
    evt(r, EV_42238, 3, 1, 0x12345678u, PL, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_EE90, 3, 3, 0, 0x3FE, 1, 0, 0, 0, 0, 0, 0, 0);
    patch(r, PL + 8, 1, 3);
    patch(r, PL + 9, 1, 0);
    patch(r, PL + 0x448, 1, 0x30);
    patch(r, PL + 0xC, 4, 0);
    patch(r, REC + 0, 1, 0x11);
    patch(r, REC + 6, 1, 0x21);
    patch(r, REC + 8, 1, 4);
    tail(r, 4, 3, 0);

    c = mk(3);
    c.r42238 = 0;
    r = row("state 3, Actor_end_check zero: the tail only", c);
    evt(r, EV_42238, 3, 1, 0x12345678u, PL, 0, 0, 0, 0, 0, 0, 0, 0);
    tail(r, 3, 1, 0x12345678u);

    r = row("state 4: state 5", mk(4));
    patch(r, REC + 8, 1, 5);
    tail(r, 5, 1, 0x12345678u);

    r = row("state 5, group flag 2 clear: animation 1 and sound 0x103, state 6", mk(5));
    evt(r, EV_22A8, 5, 1, 0x12345678u, REC, 1, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_1A050, 5, 1, 0x12345678u, 0x103, REC + 0x14, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 6);
    tail(r, 6, 1, 0x12345678u);

    c = mk(5);
    c.f308 = 0x0102;
    r = row("state 5, group flag 2 set: state 7", c);
    patch(r, REC + 8, 1, 7);
    tail(r, 7, 1, 0x12345678u);

    r = row("state 6, +0xA7 non-negative: Actor_anim_tick_b only", mk(6));
    evt(r, EV_2488, 6, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    tail(r, 6, 1, 0x12345678u);

    c = mk(9);
    c.fA7 = 0x80;
    r = row("state 9, +0xA7 negative: state 10, Actor_anim_tick_b", c);
    evt(r, EV_2488, 10, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 10);
    tail(r, 10, 1, 0x12345678u);

    c = mk(6);
    c.fA7 = 0x7F;
    r = row("state 6, +0xA7 = 0x7F (largest positive): stay", c);
    evt(r, EV_2488, 6, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    tail(r, 6, 1, 0x12345678u);

    c = mk(7);
    c.f0D = 0;
    c.f0E = 0xFE;
    r = row("state 7, kind 0: Player_post_request with the signed byte +0xE", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_63BC8, 7, 1, 0x12345678u, REC_A + 0x14, 2, 0, -2, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.f0D = 1;
    r = row("state 7, kind 1: Player_post_request with 0", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_63BC8, 7, 1, 0x12345678u, REC_A + 0x14, 2, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.f0D = (u8)0x83;
    c.f0E = 0x21;
    c.f0C = 0xFF; /* -1: Sce_flag_set(0x3FF) */
    r = row("state 7, kind 0x83: Moji_start_row_message with 0x321, then Sce_flag_set", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_5C150, 7, 1, 0x12345678u, 2, 1, 0x321, 0, 0, 0, 0, 0, 0);
    evt(r, EV_DA8C, 7, 1, 0x12345678u, 0x3FF, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.f0E = 0xFF;
    r = row("state 7, kind 5, +0xE = -1: Moji_start_row_message(2, 2, 0, 0)", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_5C150, 7, 1, 0x12345678u, 2, 2, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.f0C = 0x40;
    r = row("state 7, kind 5, +0xC = 0x40: Player_post_request(.., 0xC), Sce_flag_set(0x440), the player's +0x448 = 0x35", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_63BC8, 7, 1, 0x12345678u, REC_A + 0x14, 2, 0, 0xC, 0, 0, 0, 0, 0);
    evt(r, EV_DA8C, 7, 1, 0x12345678u, 0x440, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, PL + 0x448, 1, 0x35);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.f0C = 0x42;
    r = row("state 7, kind 5, +0xC = 0x42: as 0x40", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_63BC8, 7, 1, 0x12345678u, REC_A + 0x14, 2, 0, 0xC, 0, 0, 0, 0, 0);
    evt(r, EV_DA8C, 7, 1, 0x12345678u, 0x442, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, PL + 0x448, 1, 0x35);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.f0C = 0x41;
    c.f0E = 0x90;
    r = row("state 7, kind 5, +0xC = 0x41, +0xE = 0x90: Moji_start_row_message(2, 0, 0x90, 0), Sce_flag_set(0x441), +0x448 = 0x35", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_5C150, 7, 1, 0x12345678u, 2, 0, 0x90, 0, 0, 0, 0, 0, 0);
    evt(r, EV_DA8C, 7, 1, 0x12345678u, 0x441, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, PL + 0x448, 1, 0x35);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    c = mk(7);
    c.r73A4 = 0;
    r = row("state 7, Stg_interactive_object_available zero: Moji_start_row_message(2, 2, 0, 0)", c);
    evt(r, EV_73A4, 7, 1, 0x12345678u, REC, 0, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_5C150, 7, 1, 0x12345678u, 2, 2, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 8);
    tail(r, 8, 1, 0x12345678u);

    r = row("state 8, group flag 2 clear: animation 2 and sound 0x104, state 9", mk(8));
    evt(r, EV_22A8, 8, 1, 0x12345678u, REC, 2, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_1A050, 8, 1, 0x12345678u, 0x104, REC + 0x14, 0, 0, 0, 0, 0, 0, 0);
    patch(r, REC + 8, 1, 9);
    tail(r, 9, 1, 0x12345678u);

    c = mk(8);
    c.f308 = 0x0002;
    r = row("state 8, group flag 2 set: state 10", c);
    patch(r, REC + 8, 1, 10);
    tail(r, 10, 1, 0x12345678u);

    c = mk(8);
    c.flg = 0x08000000u;
    r = row("state 8, D_80098A58 bit 0x08000000: the tail only", c);
    tail(r, 8, 1, 0x12345678u);

    c = mk(10);
    c.f308 = 0x0103;
    r = row("state 10: release the player, clear group flag 2, state 1", c);
    evt(r, EV_EE90, 10, 1, 0x12345678u, 0x3FE, 2, 0, 0, 0, 0, 0, 0, 0);
    evt(r, EV_42314, 10, 1, 0x12345678u, PL, 0, 0, 0, 0, 0, 0, 0, 0);
    patch(r, PL + 0x184, 4, 0);
    patch(r, PL + 0, 1, 0x12);
    patch(r, REC + 0x308, 2, 0x0101);
    patch(r, REC + 8, 1, 1);
    tail(r, 1, 1, 0x12345678u);

    r = row("state 11: the tail only", mk(11));
    tail(r, 11, 1, 0x12345678u);

    r = row("state 0xFF: the tail only", mk(0xFF));
    tail(r, 0xFF, 1, 0x12345678u);
}

/* the number of literal-row failures of the model's image `m` and events `lg`; `pre` is the case's initial image */
static unsigned check_row(const Row *r, SfImg *m, SfImg *pre, const Log *lg, const char *what) {
    unsigned before = fx_fail, i, k;
    SfImg want = *pre;

    for (i = 0; i < r->np; i++) {
        if (r->p[i].w == 1) {
            sf_st8(&want, r->p[i].off, (u8)r->p[i].val);
        } else if (r->p[i].w == 2) {
            sf_st16(&want, r->p[i].off, (u16)r->p[i].val);
        } else {
            sf_st32(&want, r->p[i].off, r->p[i].val);
        }
    }
    RK(sf_diff_img(m, &want) == 0);
    RK(lg->n == r->ne);
    for (i = 0; i < r->ne && i < lg->n; i++) {
        RK(lg->e[i].kind == r->e[i].kind);
        for (k = 0; k < NARG; k++) {
            RK(lg->e[i].a[k] == r->e[i].a[k]);
        }
        RK(lg->e[i].rec[8] == r->e[i].st);
        RK(lg->e[i].pl[8] == r->e[i].pk);
        RK(lg->e[i].pl[0xC] == (u8)r->e[i].pw && lg->e[i].pl[0xD] == (u8)(r->e[i].pw >> 8) && lg->e[i].pl[0xE] == (u8)(r->e[i].pw >> 16) && lg->e[i].pl[0xF] == (u8)(r->e[i].pw >> 24));
    }
    return fx_fail - before;
}

static unsigned c_paths[16];

static void run_case(const Case *c, const char *what) {
    SfImg pre, want, mdl;
    Log mlog;
    u32 d;

    build(&pre, c);
    want = pre;
    g_wrong = 0;
    model(&want, c, &mlog);
    sf_to_ram(&pre);
    g_log.n = 0;
    g_c = c;
    st00__Stg_interactive_object_state((StgRec *)(ps1ram + REC));
    mdl = want;
    d = sf_diff(&mdl);
    if (d != 0) {
        fprintf(stderr, "st00 Stg_interactive_object_state: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    FT_CHECK(d == 0);
    FT_CHECK(g_hook_bad == 0);
    FT_CHECK(g_log.n == mlog.n);
    if (g_log.n == mlog.n) {
        unsigned i;

        for (i = 0; i < mlog.n; i++) {
            FT_CHECK(g_log.e[i].kind == mlog.e[i].kind);
            FT_CHECK(memcmp(g_log.e[i].a, mlog.e[i].a, sizeof(mlog.e[i].a)) == 0);
            FT_CHECK(memcmp(g_log.e[i].rec, mlog.e[i].rec, REC_LEN) == 0); /* every byte of the record a callee could read */
            FT_CHECK(memcmp(g_log.e[i].pl, mlog.e[i].pl, PL_LEN) == 0);
        }
    }
    c_paths[c->st < 11 ? c->st : 11]++;
    if (c->pat >= 0 && (unsigned)c->pat < mlog.n) {
        c_paths[12]++;
    }
}

void functest_st00_Stg_interactive_object_state(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    Case c;
    unsigned i, w, flawed;
    static const struct {
        u32 off;
        u8 w;
    } pokes[] = {{REC + 8, 1}, {REC + 0x308, 2}, {REC + 0xD, 1}, {REC + 0xE, 1}, {REC + 0xC, 1}, {REC + 0xA7, 1}, {REC + 0, 1}, {REC + 6, 1}, {REC + 1, 1},
                 {PL + 0x184, 4}, {PL + 0, 1}, {PL + 8, 1}, {PL + 0xC, 4}, {FLG, 4}, {REC + 0x320, 4}};

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    ft_gen_hook = hook;
    ft_hook_Sound_queue_command_at = h_sound;
    ft_hook_Nearobj_append_single = h_41bc;
    rows_init();

    /* (1) the literal rows against the model, and the C == the model on each */
    for (i = 0; i < g_nrows; i++) {
        SfImg pre, m;
        Log lg;
        const char *what = g_rows[i].name;

        build(&pre, &g_rows[i].c);
        m = pre;
        g_wrong = 0;
        model(&m, &g_rows[i].c, &lg);
        FT_CHECK(check_row(&g_rows[i], &m, &pre, &lg, what) == 0);
        run_case(&g_rows[i].c, what);
    }

    /* the flawed models: each must be rejected by at least one literal row */
    for (w = 1; w <= 16; w++) {
        flawed = 0;
        for (i = 0; i < g_nrows; i++) {
            SfImg pre, m;
            Log lg;
            const char *what = g_rows[i].name;

            build(&pre, &g_rows[i].c);
            m = pre;
            g_wrong = (int)w;
            model(&m, &g_rows[i].c, &lg);
            if (check_row(&g_rows[i], &m, &pre, &lg, what) != 0) {
                flawed++;
            }
        }
        g_wrong = 0;
        if (flawed == 0) {
            fprintf(stderr, "st00 Stg_interactive_object_state: flawed model %u was not rejected by any literal row\n", w);
        }
        FT_CHECK(flawed > 0);
    }
    fx_fail = 0;

    /* (3) seeded random cases */
    for (i = 0; i < 6000; i++) {
        static const u8 bytes[] = {0, 1, 2, 0x40, 0x42, 0x41, 0x7F, 0x80, 0x81, 0xFE, 0xFF};
        static const s32 answers[] = {0, 1, 0x100, 0x1FF, -1, 0x80, 0xFF};

        c = mk((u8)(sf_rng() % 10u == 0 ? sf_rng() : sf_rng() % 11u));
        c.f00 = (u8)sf_rng();
        c.f01 = (u8)sf_rng();
        c.f06 = (u8)sf_rng();
        c.f0D = sf_rng() % 4u ? bytes[sf_rng() % 11u] : (u8)sf_rng();
        c.f0E = sf_rng() % 4u ? bytes[sf_rng() % 11u] : (u8)sf_rng();
        c.f0C = sf_rng() % 4u ? bytes[sf_rng() % 11u] : (u8)sf_rng();
        c.fA7 = sf_rng() % 3u ? bytes[sf_rng() % 11u] : (u8)sf_rng();
        c.f308 = (u16)sf_rng();
        c.f184m = sf_rng() % 4u == 0 ? (int)(sf_rng() % 4u) : 0;
        c.r73A4 = answers[sf_rng() % 7u];
        c.r73F0 = answers[sf_rng() % 7u];
        c.r42238 = answers[sf_rng() % 7u];
        c.flg = sf_rng() % 2u ? 0x08000000u : (u32)sf_rng();
        c.pk = (u8)sf_rng();
        c.p09 = (u8)sf_rng();
        c.p00 = (u8)sf_rng();
        c.p448 = (u8)sf_rng();
        c.pw = sf_rng();
        if (sf_rng() % 3u == 0) {
            unsigned pi = sf_rng() % (unsigned)(sizeof(pokes) / sizeof(pokes[0]));

            c.pat = (int)(sf_rng() % 6u);
            c.poff = pokes[pi].off;
            c.pwid = pokes[pi].w;
            c.pval = sf_rng();
        }
        run_case(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "st00 Stg_interactive_object_state: states 0..10, 11+: %u %u %u %u %u %u %u %u %u %u %u %u, pokes that fired %u\n", c_paths[0], c_paths[1], c_paths[2], c_paths[3], c_paths[4],
                c_paths[5], c_paths[6], c_paths[7], c_paths[8], c_paths[9], c_paths[10], c_paths[11], c_paths[12]);
    }
    for (i = 0; i < 12; i++) {
        FT_CHECK(c_paths[i] > 100);
    }
    FT_CHECK(c_paths[12] > 200);
    ft_gen_hook = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Nearobj_append_single = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
