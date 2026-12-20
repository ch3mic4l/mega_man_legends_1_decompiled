/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, button-mask bits and expected byte values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Actor_action_choose_by_facing` (src/main/game_8003BE40.c): the walk/stand step of an actor record, word 2 of the action table Actor_action_first_handlers. The asm is read
 * from Actor_action_choose_by_facing.s of the matching build's split (0x42C bytes). s1 = the halfword +0x11C (held), v1 = the signed byte +0x112 (d), a2 = the halfword +0x11E (edge), all three
 * loaded at entry, in this order:
 *
 *   - d = 0: mask = the halfwords +0x124 | +0x126 | +0x12C | +0x12E | +0x138 | +0x13A | +0x13C; held & mask zero: +9 = 0, the halfword +0xA = 0 and Actor_action_flags_reset(rec) (stores in this
 *     order); else Actor_try_weapon_request(rec, 1), then Actor_try_jump_with_recovery, Actor_try_walk_backward(rec, 0), Actor_try_move_back(rec, 0), the first to answer non-zero ends it; then held & (+0x124) zero: the
 *     default above; held & (+0x134) zero: end; else +9 = 1 and the halfword +0xA = 0;
 *   - d = 1 and d = 3: m = +0x12C | +0x12E; the same mask test, then (held & m) == m, then Actor_test_held_weapon_request(rec) non-zero: the default below. Actor_try_weapon_request(rec, 1), Actor_try_jump_with_recovery (end
 *     when non-zero); held & (+0x134) zero: Actor_try_move_forward, then (d = 1: Actor_try_move_back, Actor_try_move_right; d = 3: Actor_try_move_left, Actor_try_move_back) with arg 0 (end when non-zero), then
 *     x = held & (+0x12C for d = 1, +0x12E for d = 3) (non-zero: end, else the default); held & (+0x134) non-zero: the byte D_800C1B93 non-zero is the default, else the same x;
 *   - d = 2: the mask test without m; then edge & (+0x13A | +0x13C) non-zero: +0x176 = 2 when edge & (+0x13A) is non-zero, else 1, and the default; else Actor_try_jump_with_recovery (end when
 *     non-zero); held & (+0x134) zero: held & (+0x126) non-zero ends it, else Actor_try_move_forward, Actor_try_move_left(rec, 0), Actor_try_move_right(rec, 0) (the last answer non-zero: end, else the default);
 *     held & (+0x134) non-zero: D_800C1B93 non-zero is the default, else x = held & (+0x126);
 *   - any other d: the default. The default: the unsigned byte +0xA below 5: the byte +0xA = 5. "x": x zero is the default; else the unsigned byte +0xA below 5: +9 = 5, the halfword +0xA = 0
 *     and Actor_action_flags_reset(rec); in every case the end.
 * Every callee runs for real: Actor_try_weapon_request over the chain Weapon_dispatch_attack_request / Weapon_apply_attack_selection / Actor_anim_request / Weapon_select_normal_attack_animation / Weapon_select_special_attack_animation and Actor_test_pool_room over the pool, Actor_test_held_weapon_request over
 * the table Weapon_attack_rows, the starters on the record, Actor_action_flags_reset.
 *
 * Expectations: (1) the literal rows `fixtures`: the complete image (the record's 0x900 bytes, the table window around Weapon_attack_rows, the pool, the counter bytes and the global bytes) = the initial
 * snapshot plus only the changes listed by hand (`out`, little-endian stores; unchanged bytes included). Every row is built from the asm's branches, not from the C. The record's base: the masks
 * +0x124 +0x126 +0x12C +0x12E +0x134 +0x138 +0x13A +0x13C are the bits 1 2 4 8 0x10 0x20 0x40 0x80, +0x174 = 0xC0 (Actor_try_weapon_request is blocked: it stores only +0x176 = 0) except where a row says
 * otherwise, +0x176 = 0x5C, +0x175 = 0x07, +0x177 = 9, +0xAC = 0x21, +0xA4 = 0x14 (Actor_action_flags_reset stores +0x174 = 0, +0x177 = 0, +0x175 = 0x06, +0x104 = 0x21, +0x100 = 0x14), +9 = 0x33,
 * +0xA = 2, +0x113 = 0x66; (2) `model()`, the asm instruction by instruction in its order (the loads and stores of the image in the asm's order, separate temporaries), calling the same real
 * callees; for every row model == literal == C. The collateral-store control (`fi_control`), the stray-store controls over the whole of `ps1ram` and the scratchpad and inside the windows, and the model-only
 * controls (`model_wrong` 1..N, each rejected by the actual row runner). Seeded random cases with the paths counted. The whole of `ps1ram` and the scratchpad is compared with the machine's original state
 * after every model and every C run (outside the windows); a run that left a byte changed gets the whole original restored. Everything the test installs (the record, the table window, the pool, the
 * counters, the global bytes) lies in the windows of the checked image and is installed again by every case. */
#define CH_LEN 0x900u
#include "chain.h"
#include "actorhelpers.h"

#include "memmap.h"

extern u8 Weapon_attack_rows[], Pool_child_effect_records[], Actor_effect_counts_by_class[], Actor_effect_limits[], Player_effect_limit_rows[], D_800C1B93[], D_800C4C48[];
extern s8 D_800B5320[], Player_mode6_effect_limit_row[];

void Actor_action_choose_by_facing(u8 *rec);
s32 Actor_try_weapon_request(u8 *rec, s32 request);
s32 Actor_test_held_weapon_request(u8 *rec);
s32 Actor_try_move_forward(u8 *rec);
s32 Actor_try_move_left(u8 *rec, s32 use_edge);
s32 Actor_try_move_right(u8 *rec, s32 use_edge);
s32 Actor_try_move_back(u8 *rec, s32 use_edge);
s32 Actor_try_walk_backward(u8 *rec, s32 use_edge);
s32 Actor_try_jump_with_recovery(u8 *rec);

#define LAUNDER(sym) ({ u8 *p_ = (u8 *)(sym); __asm__("" : "+r"(p_)); p_; })
#define P_TAB ((u8 *)LAUNDER(Weapon_attack_rows))
#define P_POOL ((u8 *)LAUNDER(Pool_child_effect_records))
#define P_CNT ((u8 *)LAUNDER(Actor_effect_counts_by_class))
#define P_T37 ((u8 *)LAUNDER(Actor_effect_limits))
#define P_SEL ((u8 *)LAUNDER(Player_effect_limit_rows))
#define P_MODE ((u8 *)LAUNDER(D_800B5320))
#define P_B6D8 ((u8 *)LAUNDER(Player_mode6_effect_limit_row))
#define P_C1B93 ((u8 *)LAUNDER(D_800C1B93))
#define P_C4C48 ((u8 *)LAUNDER(D_800C4C48))

#define TAB_LO 0x600u
#define TAB_LEN 0xC00u
#define POOL_LEN (16u * 0x10Cu)
#define CNT_LO 0x10u
#define CNT_LEN 0x30u
#define GLB_LEN 8u /* mode, selector, +0x56D8, D_800C1B93, D_800C4C48, three bytes padding it to a word */
#define IMG_LEN (CH_LEN + TAB_LEN + POOL_LEN + CNT_LEN + GLB_LEN)
#define OFF_TAB CH_LEN
#define OFF_POOL (OFF_TAB + TAB_LEN)
#define OFF_CNT (OFF_POOL + POOL_LEN)
#define OFF_GLB (OFF_CNT + CNT_LEN)
#define G_MODE 0
#define G_SEL 1
#define G_B6D8 2
#define G_C1B93 3
#define G_C4C48 4

typedef struct {
    u8 b[IMG_LEN];
} Img;
_Static_assert(IMG_LEN <= 0x4000, "fi_control's buffer");

static void img_get(Img *m) {
    memcpy(m->b, rec_at(0), CH_LEN);
    memcpy(m->b + OFF_TAB, P_TAB - TAB_LO, TAB_LEN);
    memcpy(m->b + OFF_POOL, P_POOL, POOL_LEN);
    memcpy(m->b + OFF_CNT, P_CNT - CNT_LO, CNT_LEN);
    memset(m->b + OFF_GLB, 0, GLB_LEN);
    m->b[OFF_GLB + G_MODE] = P_MODE[0];
    m->b[OFF_GLB + G_SEL] = P_SEL[0];
    m->b[OFF_GLB + G_B6D8] = P_B6D8[0];
    m->b[OFF_GLB + G_C1B93] = P_C1B93[0];
    m->b[OFF_GLB + G_C4C48] = P_C4C48[0];
}
static void img_put(const Img *m) {
    memcpy(rec_at(0), m->b, CH_LEN);
    memcpy(P_TAB - TAB_LO, m->b + OFF_TAB, TAB_LEN);
    memcpy(P_POOL, m->b + OFF_POOL, POOL_LEN);
    memcpy(P_CNT - CNT_LO, m->b + OFF_CNT, CNT_LEN);
    P_MODE[0] = m->b[OFF_GLB + G_MODE];
    P_SEL[0] = m->b[OFF_GLB + G_SEL];
    P_B6D8[0] = m->b[OFF_GLB + G_B6D8];
    P_C1B93[0] = m->b[OFF_GLB + G_C1B93];
    P_C4C48[0] = m->b[OFF_GLB + G_C4C48];
}

typedef struct {
    u32 lo, len;
} Win;
static Win rwin[16]; /* the windows, ascending and disjoint (built at the start from the symbols' places) */
static unsigned nrwin;
static u8 orig_ram[PS1_RAM_SIZE], orig_sp[PS1_SCRATCH_SIZE]; /* the machine state before the test touched anything: the baseline of every comparison and every recovery */
static int g_dirty;

static void add_win(u32 lo, u32 len) {
    unsigned i = nrwin++;

    FT_CHECK(i < sizeof(rwin) / sizeof(rwin[0]));
    while (i > 0 && rwin[i - 1].lo > lo) {
        rwin[i] = rwin[i - 1];
        i--;
    }
    rwin[i].lo = lo;
    rwin[i].len = len;
}
static u32 ps1off(const u8 *p) {
    return (u32)(p - ps1ram);
}

static int outside_diff(u32 *off) {
    u32 pos = 0, i, k;

    for (i = 0; i <= nrwin; i++) {
        u32 end = i < nrwin ? rwin[i].lo : PS1_RAM_SIZE;

        if (end > pos && memcmp(ps1ram + pos, orig_ram + pos, end - pos) != 0) {
            for (k = pos; k < end; k++)
                if (ps1ram[k] != orig_ram[k]) {
                    *off = k;
                    return 1;
                }
        }
        if (i < nrwin)
            pos = rwin[i].lo + rwin[i].len;
    }
    if (memcmp(g_scratch, orig_sp, PS1_SCRATCH_SIZE) != 0) {
        for (k = 0; k < PS1_SCRATCH_SIZE; k++)
            if (g_scratch[k] != orig_sp[k]) {
                *off = k;
                return 2;
            }
    }
    return 0;
}
static void restore_orig(void) {
    memcpy(ps1ram, orig_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, orig_sp, PS1_SCRATCH_SIZE);
}

static int model_wrong;
typedef struct {
    int arm[5];                                    /* d = 0, 1, 2, 3, other */
    int gate0, gate1, gate2, gate3;                /* the mask test failed in the arm */
    int all_m1, all_m3;                            /* (held & m) == m in arms 1, 3 */
    int e41044[2];                                 /* Actor_test_held_weapon_request answered non-zero in arms 1, 3 */
    int b68;                                       /* Actor_try_weapon_request ran */
    int h6dc[4], h30c, h4fc[4], h380[3], h3d4[2], h468[2]; /* the starters that answered non-zero (6dc by arm) */
    int tail0_none, tail0_124miss, tail0_set, tail0_end; /* arm 0 after the starters */
    int e176_1, e176_2;
    int b134[4], c1b93_hit[3];
    int x_zero[3], x_end[3], fd00_skip, fd00_run;
    int dflt, dflt_store;
} Stat;

/* the asm, instruction by instruction in its order; s1 = held, v1 = d, a2 = edge, s0 = r. The helper calls take `a0` = the record (it is a0 at every call). */
static void model(u8 *r, Stat *st) {
    s32 s1, v0, v1, a0, a1, a2;

    s1 = rd16u(r + 0x11C); /* PS1-layout */
    v1 = (s8)r[0x112]; /* PS1-layout */
    a2 = rd16u(r + 0x11E); /* PS1-layout */
    if (model_wrong == 14)
        v1 = (u8)v1 & 3;
    if (model_wrong == 13 && v1 == 1)
        v1 = 3;
    else if (model_wrong == 13 && v1 == 3)
        v1 = 1;
    if (v1 == 1)
        goto L_A90;
    if (v1 < 2) {
        if (v1 == 0)
            goto L_9DC;
        goto L_D78;
    }
    if (v1 == 2)
        goto L_B70;
    if (v1 == 3)
        goto L_C5C;
    goto L_D78;

L_9DC:
    st->arm[0]++;
    a0 = rd16u(r + 0x124); /* PS1-layout */
    a1 = rd16u(r + 0x126); /* PS1-layout */
    v0 = rd16u(r + 0x12C); /* PS1-layout */
    v1 = rd16u(r + 0x12E); /* PS1-layout */
    a0 |= a1;
    v0 |= v1;
    a0 |= v0;
    v0 = rd16u(r + 0x138); /* PS1-layout */
    v1 = rd16u(r + 0x13A); /* PS1-layout */
    a1 = rd16u(r + 0x13C); /* PS1-layout */
    v0 |= a0;
    v1 |= a1;
    v0 |= v1;
    if (model_wrong == 3)
        v0 &= ~0x80;
    v0 = s1 & v0;
    if (v0 == 0) {
        st->gate0++;
        goto L_A88;
    }
    Actor_try_weapon_request(r, model_wrong == 1 ? 0 : 1);
    st->b68++;
    v0 = Actor_try_jump_with_recovery(r);
    if (v0 != 0) {
        st->h6dc[0]++;
        goto L_D90;
    }
    if (model_wrong != 16) {
        v0 = Actor_try_walk_backward(r, 0);
        if (v0 != 0) {
            st->h30c++;
            goto L_D90;
        }
    }
    v0 = Actor_try_move_back(r, 0);
    if (v0 != 0) {
        st->h4fc[0]++;
        goto L_D90;
    }
    v0 = rd16u(r + 0x124); /* PS1-layout */
    v0 &= s1;
    if (v0 == 0) {
        st->tail0_124miss++;
        goto L_A88;
    }
    v0 = rd16u(r + 0x134); /* PS1-layout */
    v0 &= s1;
    if (model_wrong == 2)
        v0 = 1;
    if (v0 == 0) {
        st->tail0_end++;
        goto L_D90;
    }
    st->tail0_set++;
    r[9] = 1; /* PS1-layout */
    wr16(r, 0xA, 0);
    goto L_D90;
L_A88:
    st->tail0_none++;
    r[9] = 0; /* PS1-layout */
    goto L_D24;

L_A90:
    st->arm[1]++;
    a0 = rd16u(r + 0x124); /* PS1-layout */
    v1 = rd16u(r + 0x126); /* PS1-layout */
    a1 = rd16u(r + 0x12C); /* PS1-layout */
    v0 = rd16u(r + 0x12E); /* PS1-layout */
    a0 |= v1;
    a2 = a1 | v0;
    if (model_wrong == 4)
        a2 = a1;
    a0 |= a2;
    v0 = rd16u(r + 0x138); /* PS1-layout */
    v1 = rd16u(r + 0x13A); /* PS1-layout */
    a1 = rd16u(r + 0x13C); /* PS1-layout */
    v0 |= a0;
    v1 |= a1;
    v0 |= v1;
    v0 = s1 & v0;
    if (v0 == 0) {
        st->gate1++;
        goto L_D78;
    }
    v0 = s1 & a2;
    if (v0 == a2) {
        st->all_m1++;
        goto L_D78;
    }
    if (model_wrong != 5) {
        v0 = Actor_test_held_weapon_request(r);
        if (v0 != 0) {
            st->e41044[0]++;
            goto L_D78;
        }
    }
    Actor_try_weapon_request(r, 1);
    st->b68++;
    v0 = Actor_try_jump_with_recovery(r);
    if (v0 != 0) {
        st->h6dc[1]++;
        goto L_D90;
    }
    v0 = rd16u(r + 0x134); /* PS1-layout */
    v0 &= s1;
    if (v0 != 0)
        goto L_B50;
    v0 = Actor_try_move_forward(r);
    if (v0 != 0) {
        st->h380[0]++;
        goto L_D90;
    }
    v0 = Actor_try_move_back(r, 0);
    if (v0 != 0) {
        st->h4fc[1]++;
        goto L_D90;
    }
    v0 = Actor_try_move_right(r, 0);
    if (v0 != 0) {
        st->h468[0]++;
        goto L_D90;
    }
    v0 = rd16u(r + 0x12C); /* PS1-layout */
    v0 &= s1;
    st->x_zero[0] += v0 == 0;
    st->x_end[0] += v0 != 0;
    goto L_D70;
L_B50:
    st->b134[1]++;
    v0 = P_C1B93[0];
    if (model_wrong == 6)
        v0 = v0 == 0;
    if (v0 != 0) {
        st->c1b93_hit[0]++;
        goto L_D78;
    }
    v0 = rd16u(r + (model_wrong == 7 ? 0x12E : 0x12C));
    v0 &= s1;
    goto L_D00;

L_B70:
    st->arm[2]++;
    v1 = rd16u(r + 0x124); /* PS1-layout */
    a1 = rd16u(r + 0x126); /* PS1-layout */
    v0 = rd16u(r + 0x12C); /* PS1-layout */
    a0 = rd16u(r + 0x12E); /* PS1-layout */
    v1 |= a1;
    v0 |= a0;
    v1 |= v0;
    v0 = rd16u(r + 0x138); /* PS1-layout */
    a1 = rd16u(r + 0x13A); /* PS1-layout */
    a0 = rd16u(r + 0x13C); /* PS1-layout */
    v0 |= v1;
    v1 = a1 | a0;
    v0 |= v1;
    v0 = s1 & v0;
    if (v0 == 0) {
        st->gate2++;
        goto L_D78;
    }
    v0 = (model_wrong == 8 ? s1 : a2) & v1;
    if (v0 == 0)
        goto L_BD4;
    v0 = a1 & (model_wrong == 8 ? s1 : a2);
    if (v0 == 0)
        goto L_BC8;
    st->e176_2++;
    r[0x176] = model_wrong == 9 ? 1 : 2; /* PS1-layout */
    goto L_D78;
L_BC8:
    st->e176_1++;
    r[0x176] = model_wrong == 9 ? 2 : 1; /* PS1-layout */
    goto L_D78;
L_BD4:
    v0 = Actor_try_jump_with_recovery(r);
    if (v0 != 0) {
        st->h6dc[2]++;
        goto L_D90;
    }
    v0 = rd16u(r + 0x134); /* PS1-layout */
    v0 &= s1;
    if (v0 != 0)
        goto L_C3C;
    v0 = rd16u(r + 0x126); /* PS1-layout */
    v0 &= s1;
    if (v0 != 0) {
        st->h4fc[2]++; /* counted as its own exit: "126 held" */
        goto L_D90;
    }
    v0 = Actor_try_move_forward(r);
    if (v0 != 0) {
        st->h380[1]++;
        goto L_D90;
    }
    v0 = Actor_try_move_left(r, 0);
    if (v0 != 0) {
        st->h3d4[0]++;
        goto L_D90;
    }
    v0 = Actor_try_move_right(r, 0);
    st->h468[1] += v0 != 0;
    goto L_D70;
L_C3C:
    st->b134[2]++;
    v0 = P_C1B93[0];
    if (v0 != 0) {
        st->c1b93_hit[1]++;
        goto L_D78;
    }
    v0 = rd16u(r + 0x126); /* PS1-layout */
    v0 &= s1;
    goto L_D00;

L_C5C:
    st->arm[3]++;
    a0 = rd16u(r + 0x124); /* PS1-layout */
    v1 = rd16u(r + 0x126); /* PS1-layout */
    a1 = rd16u(r + 0x12C); /* PS1-layout */
    v0 = rd16u(r + 0x12E); /* PS1-layout */
    a0 |= v1;
    a2 = a1 | v0;
    a0 |= a2;
    v0 = rd16u(r + 0x138); /* PS1-layout */
    v1 = rd16u(r + 0x13A); /* PS1-layout */
    a1 = rd16u(r + 0x13C); /* PS1-layout */
    v0 |= a0;
    v1 |= a1;
    v0 |= v1;
    v0 = s1 & v0;
    if (v0 == 0) {
        st->gate3++;
        goto L_D78;
    }
    v0 = s1 & a2;
    if (v0 == a2) {
        st->all_m3++;
        goto L_D78;
    }
    v0 = Actor_test_held_weapon_request(r);
    if (v0 != 0) {
        st->e41044[1]++;
        goto L_D78;
    }
    Actor_try_weapon_request(r, 1);
    st->b68++;
    v0 = Actor_try_jump_with_recovery(r);
    if (v0 != 0) {
        st->h6dc[3]++;
        goto L_D90;
    }
    v0 = rd16u(r + 0x134); /* PS1-layout */
    v0 &= s1;
    if (v0 == 0)
        goto L_D34;
    st->b134[3]++;
    v0 = P_C1B93[0];
    if (v0 != 0) {
        st->c1b93_hit[2]++;
        goto L_D78;
    }
    v0 = rd16u(r + 0x12E); /* PS1-layout */
    v0 &= s1;
    goto L_D00;
L_D00:
    if (v0 == 0) {
        st->x_zero[1 + (r[0x112] == 3)]++; /* PS1-layout */
        goto L_D78;
    }
    st->x_end[1 + (r[0x112] == 3)]++; /* PS1-layout */
    v0 = r[0xA]; /* PS1-layout */
    v0 = model_wrong == 10 ? v0 <= 5 : model_wrong == 11 ? (s8)v0 < 5 : v0 < 5;
    if (v0 == 0) {
        st->fd00_skip++;
        goto L_D90;
    }
    st->fd00_run++;
    r[9] = 5; /* PS1-layout */
    goto L_D24;
L_D24:
    wr16(r, 0xA, 0);
    Actor_action_flags_reset(r);
    goto L_D90;
L_D34:
    v0 = Actor_try_move_forward(r);
    if (v0 != 0) {
        st->h380[2]++;
        goto L_D90;
    }
    if (model_wrong == 12) {
        v0 = Actor_try_move_back(r, 0);
        if (v0 != 0) {
            st->h4fc[3]++;
            goto L_D90;
        }
        v0 = Actor_try_move_left(r, 0);
        if (v0 != 0) {
            st->h3d4[1]++;
            goto L_D90;
        }
    } else {
        v0 = Actor_try_move_left(r, 0);
        if (v0 != 0) {
            st->h3d4[1]++;
            goto L_D90;
        }
        v0 = Actor_try_move_back(r, 0);
        if (v0 != 0) {
            st->h4fc[3]++;
            goto L_D90;
        }
    }
    v0 = rd16u(r + 0x12E); /* PS1-layout */
    v0 &= s1;
    st->x_zero[2] += v0 == 0;
    st->x_end[2] += v0 != 0;
L_D70:
    if (v0 != 0)
        goto L_D90;
L_D78:
    st->dflt++;
    v0 = r[0xA]; /* PS1-layout */
    v0 = v0 < 5;
    if (v0 == 0)
        goto L_D90;
    st->dflt_store++;
    if (model_wrong == 15)
        wr16(r, 0xA, 5);
    else
        r[0xA] = 5; /* PS1-layout */
L_D90:
    return;
}

typedef struct {
    u16 off;
    u8 n;
    u32 v;
} St;
#define B(o, v) {(o), 1, (v)}
#define H(o, v) {(o), 2, (v)}
#define W(o, v) {(o), 4, (v)}

typedef struct {
    const char *name;
    s8 d;
    u16 held, edge;
    u8 c1b93;
    s8 i170, i171;
    u8 t170, t171; /* the first bytes of the table rows i170 and i171 (Actor_test_held_weapon_request and Actor_try_weapon_request read them) */
    St in[16];
    St out[18];
} Fx;

/* the base record's expectations: Actor_try_weapon_request blocked (+0x174 = 0xC0) stores +0x176 = 0; Actor_action_flags_reset */
#define Z68 B(0x176, 0)
#define A3 B(0x174, 0), B(0x177, 0), B(0x175, 0x06), B(0x104, 0x21), B(0x100, 0x14)
#define DF B(0xA, 5)
#define SET0 B(9, 0), H(0xA, 0), A3 /* the arm-0 default: +9 = 0, +0xA = 0, Actor_action_flags_reset */
#define ST5 B(9, 5), H(0xA, 0), A3 /* the "x" start: +9 = 5, +0xA = 0, Actor_action_flags_reset */
#define T D0
#define D0 .t170 = 5, .t171 = 5

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
static const Fx fixtures[] = {
    /* d = 0 */
    {.name = "d0: held 0: the default arm 0 (+9 = 0, +0xA = 0, Actor_action_flags_reset), no Actor_try_weapon_request", D0, .d = 0, .held = 0, .out = {SET0}},
    {.name = "d0: held = +0x134 only (not in the mask): the default", D0, .d = 0, .held = 0x10, .out = {SET0}},
    {.name = "d0: held = a bit no mask has: the default", D0, .d = 0, .held = 0x0100, .out = {SET0}},
    {.name = "d0: edge = every mask bit, held 0: the default (the edge is not the held word)", D0, .d = 0, .held = 0, .edge = 0xFF, .out = {SET0}},
    {.name = "d0: held = +0x13C: Actor_try_weapon_request then nothing starts, +0x124 not held: the default", D0, .d = 0, .held = 0x80, .out = {Z68, SET0}},
    {.name = "d0: held = +0x13A: the default after Actor_try_weapon_request", D0, .d = 0, .held = 0x40, .out = {Z68, SET0}},
    {.name = "d0: held = +0x138 (edge 0): the default after Actor_try_weapon_request", D0, .d = 0, .held = 0x20, .out = {Z68, SET0}},
    {.name = "d0: held = +0x12E: the default after Actor_try_weapon_request", D0, .d = 0, .held = 0x08, .out = {Z68, SET0}},
    {.name = "d0: held = +0x12C: the default after Actor_try_weapon_request", D0, .d = 0, .held = 0x04, .out = {Z68, SET0}},
    {.name = "d0: held = +0x124: Actor_try_weapon_request, +0x134 not held: the end with no other store", D0, .d = 0, .held = 0x01, .out = {Z68}},
    {.name = "d0: held = +0x124 | +0x134: +9 = 1, +0xA = 0", D0, .d = 0, .held = 0x11, .out = {Z68, B(9, 1), H(0xA, 0)}},
    {.name = "d0: held = +0x124 | +0x13A | edge 0 (Actor_try_weapon_request unblocked, row byte 0: Weapon_dispatch_attack_request request 1 refuses and clears +9, +0xA, +0xB): argument 1 reaches it",
     D0, .d = 0, .held = 0x41, .t170 = 0, .t171 = 0, .in = {B(0x174, 0), B(0x175, 0xFF), B(0x177, 1), B(0x170, 0), B(0x171, 0)}, .out = {B(0x174, 0), B(0x175, 0xFF), B(0x177, 1), B(9, 0), H(0xA, 0), Z68}},
    {.name = "d0: edge +0x138 (Actor_try_jump_with_recovery): +9 = 8, +0xA = 0 and nothing after it", D0, .d = 0, .held = 0x13, .edge = 0x20, .out = {Z68, B(9, 8), H(0xA, 0)}},
    {.name = "d0: edge +0x138 | +0x126, held +0x124: the same", D0, .d = 0, .held = 0x01, .edge = 0x22, .out = {Z68, B(9, 8), H(0xA, 0)}},
    {.name = "d0: held = +0x126 | +0x134 (Actor_try_walk_backward): +9 = 1, +0xA = 0x100", D0, .d = 0, .held = 0x12, .out = {Z68, B(9, 1), H(0xA, 0x100)}},
    {.name = "d0: held = +0x124 | +0x126 | +0x134 (Actor_try_walk_backward first): +9 = 1, +0xA = 0x100", D0, .d = 0, .held = 0x13, .out = {Z68, B(9, 1), H(0xA, 0x100)}},
    {.name = "d0: held = +0x126 (Actor_try_move_back): +9 = 2, +0xA = 0, +0x112 = 2, +0x113 = the old +0x112 (0)", D0, .d = 0, .held = 0x02, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 2), B(0x113, 0)}},
    {.name = "d0: held = +0x124 | +0x126 (Actor_try_move_back), not the +0x124 tail", D0, .d = 0, .held = 0x03, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 2), B(0x113, 0)}},
    {.name = "d0: +0x124 = 0x8000, held 0x8000: the halfword is unsigned: Actor_try_weapon_request and the end", D0, .d = 0, .held = 0x8000, .in = {H(0x124, 0x8000)}, .out = {H(0x124, 0x8000), Z68}},
    {.name = "d0: +0x13C = 0x8000, held 0x8000: the default after Actor_try_weapon_request", D0, .d = 0, .held = 0x8000, .in = {H(0x13C, 0x8000)}, .out = {H(0x13C, 0x8000), Z68, SET0}},
    /* d = 1 */
    {.name = "d1: held 0: the default (+0xA = 5, no other store)", D0, .d = 1, .held = 0, .out = {DF}},
    {.name = "d1: held = +0x134 only: the default", D0, .d = 1, .held = 0x10, .out = {DF}},
    {.name = "d1: held & (+0x12C | +0x12E) == both: the default", D0, .d = 1, .held = 0x0D, .out = {DF}},
    {.name = "d1: +0x12C = +0x12E = 0x0C, held 0x05: held & m = 4 != m: proceeds (Actor_try_move_forward hits)", D0, .d = 1, .held = 0x05, .in = {H(0x12C, 0x0C), H(0x12E, 0x0C)},
     .out = {H(0x12C, 0x0C), H(0x12E, 0x0C), Z68, B(9, 2), H(0xA, 0), B(0x112, 0), B(0x113, 1)}},
    {.name = "d1: +0x12C = +0x12E = 0x0C, held 0x0C: held & m == m: the default", D0, .d = 1, .held = 0x0C, .in = {H(0x12C, 0x0C), H(0x12E, 0x0C)}, .out = {H(0x12C, 0x0C), H(0x12E, 0x0C), DF}},
    {.name = "d1: Actor_test_held_weapon_request via +0x13C and the row of +0x170 = 3 (byte 0): the default, no Actor_try_weapon_request", D0, .d = 1, .held = 0x81, .i170 = 3, .t170 = 0, .in = {B(0x170, 3)}, .out = {B(0x170, 3), DF}},
    {.name = "d1: Actor_test_held_weapon_request via +0x13A and the row of +0x171 = -2 (byte 0): the default", D0, .d = 1, .held = 0x41, .i171 = -2, .t171 = 0, .in = {B(0x171, 0xFE)}, .out = {B(0x171, 0xFE), DF}},
    {.name = "d1: +0x13C held but the row of +0x170 nonzero: Actor_test_held_weapon_request answers 0: Actor_try_move_forward hits", D0, .d = 1, .held = 0x81, .i170 = 3, .t170 = 7, .in = {B(0x170, 3)},
     .out = {B(0x170, 3), Z68, B(9, 2), H(0xA, 0), B(0x112, 0), B(0x113, 1)}},
    {.name = "d1: edge +0x138 (Actor_try_jump_with_recovery): +9 = 8, +0xA = 0", D0, .d = 1, .held = 0x01, .edge = 0x20, .out = {Z68, B(9, 8), H(0xA, 0)}},
    {.name = "d1: Actor_try_move_forward (held +0x124): +9 = 2, +0xA = 0, +0x112 = 0, +0x113 = 1", D0, .d = 1, .held = 0x01, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 0), B(0x113, 1)}},
    {.name = "d1: Actor_try_move_back (held +0x126): +0x112 = 2, +0x113 = 1", D0, .d = 1, .held = 0x02, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 2), B(0x113, 1)}},
    {.name = "d1: Actor_try_move_right (held +0x12E): +0x112 = 3, +0x113 = 1", D0, .d = 1, .held = 0x08, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 3), B(0x113, 1)}},
    {.name = "d1: held = +0x12C: no starter, x = held & +0x12C non-zero: the end", D0, .d = 1, .held = 0x04, .out = {Z68}},
    {.name = "d1: held = +0x138: no starter, x = 0: the default", D0, .d = 1, .held = 0x20, .out = {Z68, DF}},
    {.name = "d1: held = +0x13A: no starter, x = 0: the default", D0, .d = 1, .held = 0x40, .out = {Z68, DF}},
    {.name = "d1: held = +0x13C: no starter, x = 0: the default", D0, .d = 1, .held = 0x80, .out = {Z68, DF}},
    {.name = "d1: held = +0x12C | +0x134, D_800C1B93 0: x non-zero, +0xA = 2 < 5: +9 = 5, +0xA = 0, Actor_action_flags_reset", D0, .d = 1, .held = 0x14, .out = {Z68, ST5}},
    {.name = "d1: the same with D_800C1B93 = 1: the default", D0, .d = 1, .held = 0x14, .c1b93 = 1, .out = {Z68, DF}},
    {.name = "d1: the same with D_800C1B93 = 0x80: the default (byte non-zero)", D0, .d = 1, .held = 0x14, .c1b93 = 0x80, .out = {Z68, DF}},
    {.name = "d1: held = +0x124 | +0x134, D_800C1B93 0: x = 0: the default", D0, .d = 1, .held = 0x11, .out = {Z68, DF}},
    {.name = "d1: x start with +0xA = 4: the start", D0, .d = 1, .held = 0x14, .in = {B(0xA, 4)}, .out = {Z68, ST5}},
    {.name = "d1: x start with +0xA = 5: nothing", D0, .d = 1, .held = 0x14, .in = {B(0xA, 5)}, .out = {B(0xA, 5), Z68}},
    {.name = "d1: x start with +0xA = 0xFF (unsigned byte): nothing", D0, .d = 1, .held = 0x14, .in = {B(0xA, 0xFF)}, .out = {B(0xA, 0xFF), Z68}},
    {.name = "d1: x start with +0xA = 0x80: nothing", D0, .d = 1, .held = 0x14, .in = {B(0xA, 0x80)}, .out = {B(0xA, 0x80), Z68}},
    {.name = "d1: the default with +0xA = 4: +0xA = 5", D0, .d = 1, .held = 0, .in = {B(0xA, 4)}, .out = {DF}},
    {.name = "d1: the default with +0xA = 5: no store", D0, .d = 1, .held = 0, .in = {B(0xA, 5)}, .out = {B(0xA, 5)}},
    {.name = "d1: the default with +0xA = 0xFF: no store", D0, .d = 1, .held = 0, .in = {B(0xA, 0xFF)}, .out = {B(0xA, 0xFF)}},
    {.name = "d1: the default with +0xA = 0x80: no store", D0, .d = 1, .held = 0, .in = {B(0xA, 0x80)}, .out = {B(0xA, 0x80)}},
    {.name = "d1: the default with +0xA = 0: +0xA = 5 (byte store: +0xB kept)", D0, .d = 1, .held = 0, .in = {B(0xA, 0)}, .out = {DF}},
    {.name = "d1: x = +0x12C & held with +0x12C = 0x8000: non-zero (unsigned halfword)", D0, .d = 1, .held = 0x8010, .in = {H(0x12C, 0x8000)}, .out = {H(0x12C, 0x8000), Z68, ST5}},
    /* d = 3 */
    {.name = "d3: held 0: the default", D0, .d = 3, .held = 0, .out = {DF}},
    {.name = "d3: held = +0x134 only: the default", D0, .d = 3, .held = 0x10, .out = {DF}},
    {.name = "d3: held & (+0x12C | +0x12E) == both: the default", D0, .d = 3, .held = 0x0D, .out = {DF}},
    {.name = "d3: Actor_test_held_weapon_request via +0x13C: the default", D0, .d = 3, .held = 0x81, .i170 = 3, .t170 = 0, .in = {B(0x170, 3)}, .out = {B(0x170, 3), DF}},
    {.name = "d3: Actor_test_held_weapon_request via +0x13A: the default", D0, .d = 3, .held = 0x41, .i171 = -2, .t171 = 0, .in = {B(0x171, 0xFE)}, .out = {B(0x171, 0xFE), DF}},
    {.name = "d3: edge +0x138 (Actor_try_jump_with_recovery): +9 = 8, +0xA = 0", D0, .d = 3, .held = 0x01, .edge = 0x20, .out = {Z68, B(9, 8), H(0xA, 0)}},
    {.name = "d3: Actor_try_move_forward (held +0x124): +0x112 = 0, +0x113 = 3", D0, .d = 3, .held = 0x01, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 0), B(0x113, 3)}},
    {.name = "d3: Actor_try_move_left (held +0x12C): +0x112 = 1, +0x113 = 3", D0, .d = 3, .held = 0x04, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 1), B(0x113, 3)}},
    {.name = "d3: held = +0x126 | +0x12C: Actor_try_move_left first (+0x112 = 1), not Actor_try_move_back", D0, .d = 3, .held = 0x06, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 1), B(0x113, 3)}},
    {.name = "d3: Actor_try_move_back (held +0x126): +0x112 = 2, +0x113 = 3", D0, .d = 3, .held = 0x02, .out = {Z68, B(9, 2), H(0xA, 0), B(0x112, 2), B(0x113, 3)}},
    {.name = "d3: held = +0x12E: no starter (Actor_try_move_left wants +0x12C), x = held & +0x12E non-zero: the end", D0, .d = 3, .held = 0x08, .out = {Z68}},
    {.name = "d3: held = +0x138: x = 0: the default", D0, .d = 3, .held = 0x20, .out = {Z68, DF}},
    {.name = "d3: held = +0x13C: the default", D0, .d = 3, .held = 0x80, .out = {Z68, DF}},
    {.name = "d3: held = +0x12E | +0x134, D_800C1B93 0: x = held & +0x12E: +9 = 5, +0xA = 0, Actor_action_flags_reset", D0, .d = 3, .held = 0x18, .out = {Z68, ST5}},
    {.name = "d3: the same with D_800C1B93 = 1: the default", D0, .d = 3, .held = 0x18, .c1b93 = 1, .out = {Z68, DF}},
    {.name = "d3: held = +0x12C | +0x134: x = held & +0x12E = 0: the default", D0, .d = 3, .held = 0x14, .out = {Z68, DF}},
    {.name = "d3: x start with +0xA = 5: nothing", D0, .d = 3, .held = 0x18, .in = {B(0xA, 5)}, .out = {B(0xA, 5), Z68}},
    {.name = "d3: x start with +0xA = 4: the start", D0, .d = 3, .held = 0x18, .in = {B(0xA, 4)}, .out = {Z68, ST5}},
    {.name = "d3: x start with +0xA = 0xFF: nothing", D0, .d = 3, .held = 0x18, .in = {B(0xA, 0xFF)}, .out = {B(0xA, 0xFF), Z68}},
    /* d = 2 */
    {.name = "d2: held 0: the default", D0, .d = 2, .held = 0, .out = {DF}},
    {.name = "d2: held = +0x134 only: the default", D0, .d = 2, .held = 0x10, .out = {DF}},
    {.name = "d2: held 0, edge = +0x13A: the mask test fails first: the default", D0, .d = 2, .held = 0, .edge = 0x40, .out = {DF}},
    {.name = "d2: edge = +0x13A: +0x176 = 2 and the default", D0, .d = 2, .held = 0x01, .edge = 0x40, .out = {B(0x176, 2), DF}},
    {.name = "d2: edge = +0x13C: +0x176 = 1 and the default", D0, .d = 2, .held = 0x01, .edge = 0x80, .out = {B(0x176, 1), DF}},
    {.name = "d2: edge = +0x13A | +0x13C: +0x176 = 2 and the default", D0, .d = 2, .held = 0x01, .edge = 0xC0, .out = {B(0x176, 2), DF}},
    {.name = "d2: edge = +0x138 (Actor_try_jump_with_recovery): +9 = 8, +0xA = 0, no Actor_try_weapon_request", D0, .d = 2, .held = 0x01, .edge = 0x20, .out = {B(9, 8), H(0xA, 0)}},
    {.name = "d2: Actor_try_move_forward (held +0x124): +0x112 = 0, +0x113 = 2", D0, .d = 2, .held = 0x01, .out = {B(9, 2), H(0xA, 0), B(0x112, 0), B(0x113, 2)}},
    {.name = "d2: held +0x126: the end with no store", D0, .d = 2, .held = 0x02, .out = {}},
    {.name = "d2: Actor_try_move_left (held +0x12C): +0x112 = 1, +0x113 = 2", D0, .d = 2, .held = 0x04, .out = {B(9, 2), H(0xA, 0), B(0x112, 1), B(0x113, 2)}},
    {.name = "d2: Actor_try_move_right (held +0x12E): +0x112 = 3, +0x113 = 2", D0, .d = 2, .held = 0x08, .out = {B(9, 2), H(0xA, 0), B(0x112, 3), B(0x113, 2)}},
    {.name = "d2: held = +0x138: no starter: the default", D0, .d = 2, .held = 0x20, .out = {DF}},
    {.name = "d2: held = +0x13A: the default", D0, .d = 2, .held = 0x40, .out = {DF}},
    {.name = "d2: held = +0x13C: the default", D0, .d = 2, .held = 0x80, .out = {DF}},
    {.name = "d2: held = +0x126 | +0x134, D_800C1B93 0: x = held & +0x126: +9 = 5, +0xA = 0, Actor_action_flags_reset", D0, .d = 2, .held = 0x12, .out = {ST5}},
    {.name = "d2: the same with D_800C1B93 = 1: the default", D0, .d = 2, .held = 0x12, .c1b93 = 1, .out = {DF}},
    {.name = "d2: held = +0x124 | +0x134: x = 0: the default", D0, .d = 2, .held = 0x11, .out = {DF}},
    {.name = "d2: x start with +0xA = 5: nothing", D0, .d = 2, .held = 0x12, .in = {B(0xA, 5)}, .out = {B(0xA, 5)}},
    {.name = "d2: x start with +0xA = 0xFF: nothing", D0, .d = 2, .held = 0x12, .in = {B(0xA, 0xFF)}, .out = {B(0xA, 0xFF)}},
    {.name = "d2: +0x126 = 0x8000, held 0x8000: the end with no store", D0, .d = 2, .held = 0x8000, .in = {H(0x126, 0x8000)}, .out = {H(0x126, 0x8000)}},
    /* any other d */
    {.name = "d4: the default (+0xA = 5)", D0, .d = 4, .held = 0x01, .out = {DF}},
    {.name = "d4, +0xA = 5: nothing", D0, .d = 4, .held = 0x01, .in = {B(0xA, 5)}, .out = {B(0xA, 5)}},
    {.name = "d = -1: the default", D0, .d = -1, .held = 0x01, .out = {DF}},
    {.name = "d = -128: the default", D0, .d = -128, .held = 0x01, .out = {DF}},
    {.name = "d = 127: the default", D0, .d = 127, .held = 0x01, .out = {DF}},
    {.name = "d = 5 (d & 3 = 1): the default, not arm 1", D0, .d = 5, .held = 0x04, .out = {DF}},
    {.name = "d = 8 (d & 3 = 0): the default, not arm 0", D0, .d = 8, .held = 0x04, .out = {DF}},
    {.name = "d = -2 (0xFE, d & 3 = 2): the default", D0, .d = -2, .held = 0x04, .out = {DF}},
    {.name = "d = -3 (0xFD, d & 3 = 1): the default", D0, .d = -3, .held = 0x04, .out = {DF}},
    {.name = "d = -1 with +0xA = 0x80: no store", D0, .d = -1, .held = 0x01, .in = {B(0xA, 0x80)}, .out = {B(0xA, 0x80)}},
};
#pragma GCC diagnostic pop

static void put_st(u8 *p, const St *s) {
    u32 k;

    for (k = 0; k < s->n; k++)
        p[s->off + k] = (u8)(s->v >> (8 * k));
}

static void build_want(const Fx *x, const Img *init, Img *want) {
    u32 k;

    *want = *init;
    for (k = 0; k < sizeof(x->out) / sizeof(x->out[0]) && x->out[k].n; k++)
        put_st(want->b, &x->out[k]);
}

/* the window's pattern: the record, the table rows, the pool with every slot dead (flag byte bit 0 clear), the counters, the globals */
static void fill_all(void) {
    u32 k;

    ch_fill();
    for (k = 0; k < TAB_LEN; k++)
        (P_TAB - TAB_LO)[k] = (u8)(0x20 + k * 5);
    for (k = 0; k < POOL_LEN; k++)
        P_POOL[k] = (u8)(0x5A + k * 3);
    for (k = 0; k < 16; k++)
        P_POOL[k * 0x10C] &= 0xFE;
    for (k = 0; k < CNT_LEN; k++)
        (P_CNT - CNT_LO)[k] = 0x11;
    P_MODE[0] = 0;
    P_SEL[0] = 0;
    P_B6D8[0] = 5;
    P_T37[0] = 1;
    P_C1B93[0] = 0;
    P_C4C48[0] = 0;
}

/* the base record of the rows: the masks as single bits, Actor_try_weapon_request blocked, the fields Actor_action_flags_reset and the starters store into set to known values */
static void base_setup(void) {
    u8 *r;
    u32 k;

    fill_all();
    r = rec_at(0);
    for (k = 0x108; k < CH_LEN; k++)
        r[k] = 0;
    wr16(r, 0x124, 0x01);
    wr16(r, 0x126, 0x02);
    wr16(r, 0x12C, 0x04);
    wr16(r, 0x12E, 0x08);
    wr16(r, 0x134, 0x10);
    wr16(r, 0x138, 0x20);
    wr16(r, 0x13A, 0x40);
    wr16(r, 0x13C, 0x80);
    r[0x174] = 0xC0; /* PS1-layout */
    r[0x175] = 0x07; /* PS1-layout */
    r[0x176] = 0x5C; /* PS1-layout */
    r[0x177] = 9; /* PS1-layout */
    r[0xAC] = 0x21; /* PS1-layout */
    r[0xA4] = 0x14; /* PS1-layout */
    r[9] = 0x33; /* PS1-layout */
    r[0xA] = 2; /* PS1-layout */
    r[0x113] = 0x66; /* PS1-layout */
    r[0x170] = 0; /* PS1-layout */
    r[0x171] = 0; /* PS1-layout */
}

typedef struct {
    unsigned n_cases;
    unsigned arm[5], gate, all_m, e41044, b68, h6dc, h30c, h4fc, h380, h3d4, h468, e176, b134, c1b93, x_zero, x_end, fd00_skip, fd00_run, dflt, dflt_store;
    unsigned tail0_none, tail0_124miss, tail0_set, tail0_end, order_both;
} Counts;
static Counts ct;
static unsigned fx_fail;

static struct {
    int on, sp;
    u32 off;
} g_stray;
static void stray_store(void) {
    if (g_stray.on) {
        if (g_stray.sp)
            g_scratch[g_stray.off] ^= 0x5A;
        else
            ps1ram[g_stray.off] ^= 0x5A;
    }
}

static void check_outside(const char *what, const char *who) {
    u32 off = 0;
    int w = outside_diff(&off);

    if (w) {
        chain_fails++;
        if (!chain_quiet) {
            fprintf(stderr, "%s: %s left %s byte 0x%X changed outside the windows\n", what, who, w == 1 ? "ps1ram" : "scratchpad", off);
            functest_check(0, "no byte outside the windows changed", __FILE__, __LINE__);
        }
        g_dirty = 1;
    }
}

static void run_one(const Fx *x, const char *what) {
    static Img init, img_m, img_c, want;
    static Stat st;

    if (g_dirty) {
        Img keep;

        img_get(&keep);
        restore_orig();
        img_put(&keep);
        g_dirty = 0;
    }
    img_get(&init);
    memset(&st, 0, sizeof(st));
    model(rec_at(0), &st);
    stray_store();
    check_outside(what, "the model");
    img_get(&img_m);
    if (g_dirty) {
        restore_orig();
        g_dirty = 0;
    }
    img_put(&init);
    Actor_action_choose_by_facing(rec_at(0));
    stray_store();
    check_outside(what, "the C");
    img_get(&img_c);
    if (g_dirty) {
        restore_orig();
        g_dirty = 0;
    }
    RK(memcmp(&img_m, &img_c, sizeof(Img)) == 0);
    if (x != NULL) {
        int ok;

        build_want(x, &init, &want);
        ok = chain_quiet ? (!fi_differs(want.b, img_m.b, IMG_LEN) && !fi_differs(want.b, img_c.b, IMG_LEN))
                         : (!fi_cmp(what, "the model", want.b, img_m.b, 0, IMG_LEN) && !fi_cmp(what, "the C", want.b, img_c.b, 0, IMG_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control(want.b, img_c.b, img_m.b, IMG_LEN));
    } else {
        ct.n_cases++;
        ct.arm[0] += st.arm[0] > 0;
        ct.arm[1] += st.arm[1] > 0;
        ct.arm[2] += st.arm[2] > 0;
        ct.arm[3] += st.arm[3] > 0;
        ct.gate += st.gate0 + st.gate1 + st.gate2 + st.gate3 > 0;
        ct.all_m += st.all_m1 + st.all_m3 > 0;
        ct.e41044 += st.e41044[0] + st.e41044[1] > 0;
        ct.b68 += st.b68 > 0;
        ct.h6dc += st.h6dc[0] + st.h6dc[1] + st.h6dc[2] + st.h6dc[3] > 0;
        ct.h30c += st.h30c > 0;
        ct.h4fc += st.h4fc[0] + st.h4fc[1] + st.h4fc[3] > 0;
        ct.h380 += st.h380[0] + st.h380[1] + st.h380[2] > 0;
        ct.h3d4 += st.h3d4[0] + st.h3d4[1] > 0;
        ct.h468 += st.h468[0] + st.h468[1] > 0;
        ct.e176 += st.e176_1 + st.e176_2 > 0;
        ct.b134 += st.b134[1] + st.b134[2] + st.b134[3] > 0;
        ct.c1b93 += st.c1b93_hit[0] + st.c1b93_hit[1] + st.c1b93_hit[2] > 0;
        ct.x_zero += st.x_zero[0] + st.x_zero[1] + st.x_zero[2] > 0;
        ct.x_end += st.x_end[0] + st.x_end[1] + st.x_end[2] > 0;
        ct.fd00_skip += st.fd00_skip > 0;
        ct.fd00_run += st.fd00_run > 0;
        ct.dflt += st.dflt > 0;
        ct.dflt_store += st.dflt_store > 0;
        ct.tail0_none += st.tail0_none > 0;
        ct.tail0_124miss += st.tail0_124miss > 0;
        ct.tail0_set += st.tail0_set > 0;
        ct.tail0_end += st.tail0_end > 0;
        ct.arm[4] += st.arm[0] + st.arm[1] + st.arm[2] + st.arm[3] == 0;
    }
}

static void fx_run(const Fx *x) {
    u32 k;
    u8 *r;

    base_setup();
    r = rec_at(0);
    wr16(r, 0x11C, x->held);
    wr16(r, 0x11E, x->edge);
    r[0x112] = (u8)x->d; /* PS1-layout */
    for (k = 0; k < sizeof(x->in) / sizeof(x->in[0]) && x->in[k].n; k++)
        put_st(r, &x->in[k]);
    P_TAB[x->i170 * 12] = x->t170;
    P_TAB[x->i171 * 12] = x->t171;
    P_C1B93[0] = x->c1b93;
    run_one(x, x->name);
}

static u32 pick16(void) {
    static const u16 set[] = {0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x05, 0x0C, 0x14, 0x18, 0x11, 0x12, 0x03, 0x06, 0x0D, 0x41, 0x81, 0x8000, 0x100, 0xFFFF, 0x0F, 0xFF, 0x30, 0xC0};
    u32 r = rng();

    return r % 5 == 0 ? (r >> 8) & 0xFFFFu : set[(r >> 4) % (sizeof(set) / sizeof(set[0]))];
}
static u32 pick_mask(void) {
    static const u16 set[] = {0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x03, 0x0C, 0x30, 0xC0, 0x8000, 0x101, 0x12, 0x14, 0x18};
    u32 r = rng();

    return r % 8 == 0 ? (r >> 8) & 0xFFFFu : set[(r >> 4) % (sizeof(set) / sizeof(set[0]))];
}
static s32 edge_idx(void) {
    static const s32 e[] = {0, 1, 2, -1, -2, 127, -128, 5, -5, 60, -60};
    return rng() % 3 ? e[rng() % (sizeof(e) / sizeof(e[0]))] : (s32)(s8)rng();
}

static void run_case(void) {
    static const u32 ms[] = {0x124, 0x126, 0x12C, 0x12E, 0x134, 0x138, 0x13A, 0x13C};
    u8 *r;
    u32 k, t;
    s32 i170, i171;
    char what[32];

    base_setup();
    r = rec_at(0);
    for (k = 0; k < 8; k++)
        wr16(r, (s32)ms[k], rng() % 3 ? pick_mask() : (u32)(1u << k));
    wr16(r, 0x128, pick_mask());
    wr16(r, 0x12A, pick_mask());
    wr16(r, 0x11C, pick16());
    wr16(r, 0x11E, rng() % 3 ? pick16() : 0);
    t = rng() % 16;
    r[0x112] = (u8)(t < 12 ? (s32)(t & 3) : t == 12 ? (s32)(s8)rng() : t == 13 ? 4 : t == 14 ? -1 : (s32)rnd(-128, 127)); /* PS1-layout */
    i170 = edge_idx();
    i171 = rng() % 8 ? edge_idx() : i170;
    r[0x170] = (u8)i170; /* PS1-layout */
    r[0x171] = (u8)i171; /* PS1-layout */
    r[0x174] = rng() % 2 ? 0xC0 : (rng() % 2 ? (u8)(rng() & 0x3F) : (u8)rng()); /* PS1-layout */
    r[0x175] = rng() % 3 ? (u8)(rng() % 2 ? 0xFF : (rng() | 3)) : (u8)rng(); /* PS1-layout */
    r[0x176] = rng() % 3 ? (u8)rng() : (u8)(rng() & 3); /* PS1-layout */
    r[0x177] = (u8)(rng() % 4 == 0 ? rng() : rng() % 4); /* PS1-layout */
    wr16(r, 0x4FA + i170 * 8, rng() % 3 ? (u16)rnd(-2, 3) : (u16)rng());
    wr16(r, 0x4FA + i171 * 8, rng() % 3 ? (u16)rnd(-2, 3) : (u16)rng());
    P_TAB[i170 * 12] = rng() % 3 ? (u8)rnd(0, 3) : (u8)rng();
    P_TAB[i171 * 12] = rng() % 3 ? (u8)rnd(0, 3) : (u8)rng();
    r[9] = (u8)rnd(0, 12); /* PS1-layout */
    r[0xA] = (u8)(rng() % 3 ? (s32)rnd(0, 8) : (s32)(u8)rng()); /* PS1-layout */
    r[0x113] = (u8)rng(); /* PS1-layout */
    r[0xAC] = (u8)rng(); /* PS1-layout */
    r[0xA4] = (u8)rng(); /* PS1-layout */
    r[0xAD] = rng() % 2 ? r[0xAC] : (u8)rng(); /* PS1-layout */
    P_T37[0] = rng() % 4 ? 1 : 0;
    P_C1B93[0] = rng() % 3 == 0 ? (u8)(rng() % 3 ? 1 : rng()) : 0;
    P_C4C48[0] = (u8)(rng() % 2 ? rng() : 0);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

/* the model-only control: each wrong model must be rejected by the actual row runner on at least one row: 1 Actor_try_weapon_request gets 0, 2 arm 0 sets +9 = 1 whether or not +0x134 is held, 3 arm 0's mask leaves out
 * +0x13C, 4 arm 1's m is +0x12C alone, 5 arm 1 skips Actor_test_held_weapon_request, 6 arm 1's D_800C1B93 test is inverted, 7 arm 1's x is +0x12E, 8 arm 2 tests the held word where the asm tests the edge, 9 arm 2's
 * +0x176 values are swapped, 10 the start wants +0xA <= 5, 11 the start compares +0xA as signed, 12 arm 3 runs Actor_try_move_back before Actor_try_move_left, 13 d = 1 and d = 3 swapped, 14 the dispatch is on d & 3,
 * 15 the default stores a halfword, 16 arm 0 skips Actor_try_walk_backward */
#define N_WRONG 16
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
            if (g_dirty) {
                restore_orig();
                g_dirty = 0;
            }
        }
        if (rejected < 1)
            fprintf(stderr, "model control %d rejected %u\n", w, rejected);
        FT_CHECK(rejected >= 1);
    }
}

static void stray_controls(void) {
    u32 tab_lo = ps1off(P_TAB) - TAB_LO, pool_lo = ps1off(P_POOL), cnt_lo = ps1off(P_CNT) - CNT_LO;
    struct {
        int sp;
        u32 off;
    } sites[] = {{0, 0x1000}, {0, 0x100000}, {0, PS1_RAM_SIZE - 1}, {0, CH_REC - 1}, {0, CH_REC + CH_LEN}, {0, tab_lo - 1}, {0, tab_lo + TAB_LEN}, {0, pool_lo - 1}, {0, pool_lo + POOL_LEN},
                 {0, cnt_lo - 1}, {0, cnt_lo + CNT_LEN}, {0, ps1off(P_C1B93) + 1}, {0, ps1off(P_C4C48) - 1}, {1, 0}, {1, 0x100}, {1, PS1_SCRATCH_SIZE - 1},
                 /* inside the windows: only the literal image can see them */
                 {0, CH_REC}, {0, CH_REC + CH_LEN - 1}, {0, tab_lo}, {0, tab_lo + TAB_LEN - 1}, {0, pool_lo}, {0, pool_lo + POOL_LEN - 1}, {0, cnt_lo}, {0, cnt_lo + CNT_LEN - 1},
                 {0, ps1off(P_C1B93)}, {0, ps1off(P_C4C48)}, {0, ps1off(P_MODE)}};
    unsigned k;

    for (k = 0; k < sizeof(sites) / sizeof(sites[0]); k++) {
        unsigned before = chain_fails;

        g_stray.on = 1;
        g_stray.sp = sites[k].sp;
        g_stray.off = sites[k].off;
        chain_quiet = 1;
        fx_run(&fixtures[0]);
        chain_quiet = 0;
        g_stray.on = 0;
        FT_CHECK(chain_fails >= before + (k < 16 ? 2u : 1u)); /* outside the windows: both runs report it; inside: the literal image does */
        chain_fails = before;
        if (g_dirty) {
            restore_orig();
            g_dirty = 0;
        }
    }
}

void functest_Actor_action_choose_by_facing(void) {
    int i;
    static Img saved;

    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_sp, g_scratch, PS1_SCRATCH_SIZE);
    img_get(&saved);
    nrwin = 0;
    add_win(CH_REC, CH_LEN);
    add_win(ps1off(P_TAB) - TAB_LO, TAB_LEN);
    add_win(ps1off(P_POOL), POOL_LEN);
    add_win(ps1off(P_CNT) - CNT_LO, CNT_LEN);
    add_win(ps1off(P_MODE), 1);
    add_win(ps1off(P_SEL), 1);
    add_win(ps1off(P_B6D8), 1);
    add_win(ps1off(P_C1B93), 1);
    add_win(ps1off(P_C4C48), 1);
    for (i = 1; i < (int)nrwin; i++)
        FT_CHECK(rwin[i - 1].lo + rwin[i - 1].len <= rwin[i].lo); /* ascending and disjoint */
    FT_CHECK(ps1off(P_T37) >= ps1off(P_TAB) - TAB_LO && ps1off(P_T37) < ps1off(P_TAB) - TAB_LO + TAB_LEN); /* Actor_effect_limits lies in the table window */
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    stray_controls();
    memset(&ct, 0, sizeof(ct));
    ct.n_cases = 0;
    for (i = 0; i < 30000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "8003F97C counts: cases %u arm0 %u arm1 %u arm2 %u arm3 %u other %u gate %u all-m %u e41044 %u b68 %u h6dc %u h30c %u h4fc %u h380 %u h3d4 %u h468 %u e176 %u b134 %u c1b93 %u x-zero %u x-end %u "
                "fd00-skip %u fd00-run %u dflt %u dflt-store %u t0-none %u t0-124miss %u t0-set %u t0-end %u\n",
                ct.n_cases, ct.arm[0], ct.arm[1], ct.arm[2], ct.arm[3], ct.arm[4], ct.gate, ct.all_m, ct.e41044, ct.b68, ct.h6dc, ct.h30c, ct.h4fc, ct.h380, ct.h3d4, ct.h468, ct.e176, ct.b134, ct.c1b93,
                ct.x_zero, ct.x_end, ct.fd00_skip, ct.fd00_run, ct.dflt, ct.dflt_store, ct.tail0_none, ct.tail0_124miss, ct.tail0_set, ct.tail0_end);
    FT_CHECK(ct.arm[0] > 1000 && ct.arm[1] > 1000 && ct.arm[2] > 1000 && ct.arm[3] > 1000 && ct.arm[4] > 500);
    FT_CHECK(ct.gate > 500 && ct.all_m > 100 && ct.e41044 > 100 && ct.b68 > 3000 && ct.h6dc > 200 && ct.h30c > 50 && ct.h4fc > 200 && ct.h380 > 200 && ct.h3d4 > 100 && ct.h468 > 100);
    FT_CHECK(ct.e176 > 100 && ct.b134 > 500 && ct.c1b93 > 100 && ct.x_zero > 200 && ct.x_end > 200 && ct.fd00_skip > 50 && ct.fd00_run > 100 && ct.dflt > 1000 && ct.dflt_store > 500);
    FT_CHECK(ct.tail0_none > 100 && ct.tail0_124miss > 20 && ct.tail0_set > 20 && ct.tail0_end > 20);
    img_put(&saved);
    FT_CHECK(memcmp(ps1ram, orig_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, orig_sp, PS1_SCRATCH_SIZE) == 0);
}
