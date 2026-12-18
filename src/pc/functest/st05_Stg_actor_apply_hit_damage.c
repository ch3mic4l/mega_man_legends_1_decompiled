/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, the constants and the expected stores of the truth table (written from the asm's description, no bytes read from the disc or the EXE). */
/* Equivalence test of `Stg_actor_apply_hit_damage` of the st05 overlay (src/ovl/st05/text_8011A194.c, MATCHING since m7-swfix16; the C symbol of the PC build is st05__Stg_actor_apply_hit_damage; m7-card-t9zo): the damage step
 * of the stage object that St05_step_landing_actor_states steps. The expectation comes from the original asm (Stg_actor_apply_hit_damage.s of the matching build's split), read instruction by instruction:
 *
 *   fB2 (+0xB2) = f6E (+0x6E, the hit points, signed halfword). The nine rows are the words at +0x450 + 0x10 * i; a row hits when its low 24 bits (the damage) are not 0 and one of the bits
 *   0x08000000 / 0x10000000 is set. The type record is the word table Stage_class_40_kind_table -> [f02] -> record (bytes +9, +0xB, +0xC are read).
 *   f09 (+9) is not 3: rows 0..7 in order: a hit takes the damage off f6E, stores 0x7FFF to the halfwords at +0x186 + 24 * (i & 3) + 8 / + 16 / + 24, and plays Sound_queue_command_at(0xA2 for i & 3 == 0,
 *       else 0xA0, record + 0x14) (the sum of the damage of the rows 0 and 4 is kept). The ninth row (+0x4D0) hit: halfwords +0x186 and +0x1EE = 0x7FFF, f6E - damage, sound 0xA0. A byte
 *       f74 (+0x74) of 1 clears the sum.
 *   f09 is 3: every row that hits plays sound 0xA3; nothing else changes.
 *   then: f6E equal to fB2: done. f6E at 0 or less: with the byte +0x52D = 1: flags (+0x440, halfword) = (flags | 4) & 0xFF7D, f09 = 0xB, halfword +0xA = 0, done; else f6E = 1.
 *   With flag 4 set: halfword +0x44A += the sum; as a signed halfword not below 4 * (type +9): f09 = 0xA, +0xA = 0, +0x44A = 0.
 *   Flag 0x200 is set when 64 * (type +0xB) is not below f6E, flag 0x400 likewise with the type byte +0xC. Returns 1 on every path.
 *
 * The callee Sound_queue_command_at is a **recording double** (wraps.h: ft_hook_Sound_queue_command_at; test double of pc_functest only): one log entry per call (the id, the position argument's offset, and the hit
 * points and the halfwords +0x186 and +0x18E as they are at the call, so the order of the stores against the call is pinned). Two layers: a set of literal rows (the stores and calls written by
 * hand from the table above) and a seeded sweep, both against `model()` (the asm's control flow on a shadow copy of the RAM): model == literal == C is required of each row, the C against the model
 * and a whole-RAM compare (no stray store) of each sweep case. Controls: each of the flawed models must fail at least one case. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/st05obj.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 st05__Stg_actor_apply_hit_damage(StgRec *obj);
_Static_assert(FT_SAME_TYPE(st05__Stg_actor_apply_hit_damage, Stg_actor_apply_hit_damage), "st05__Stg_actor_apply_hit_damage vs Stg_actor_apply_hit_damage");

#define R 0x000C9000u   /* the record's place in RAM */
#define TBL 0x000CA000u /* the table Stage_class_40_kind_table points to: 256 words */
#define TYP 0x000CA800u /* the type records, 16 bytes each */
#define WLO 0x000C8000u /* the window the cases write: the record, the table and the records */
#define WLEN 0x4000u
#define DREF 0x0009884Cu /* Stage_class_40_kind_table */
#define MAXEV 20
#define DMG_MASK 0xFFFFFFu /* the damage: the low 24 bits of a row word */

typedef struct {
    s32 id;
    s32 pos, hp, h186, h18e;
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
} Evs;
typedef unsigned long long U64;
typedef struct {
    u32 off, len;
    U64 val;
} St;

static u8 keep_ram[PS1_RAM_SIZE], base_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], fl_ram[PS1_RAM_SIZE];
static Evs c_ev, m_ev, w_ev, fl_ev;
static int pos_ok;

static void put(u8 *ram, u32 off, u32 len, U64 v) {
    u32 k;

    for (k = 0; k < len; k++) {
        ram[off + k] = (u8)(v >> (8 * k));
    }
}
static U64 get(const u8 *ram, u32 off, u32 len) {
    U64 v = 0;
    u32 k;

    for (k = 0; k < len; k++) {
        v |= (U64)ram[off + k] << (8 * k);
    }
    return v;
}
static s32 gets16(const u8 *ram, u32 off) {
    return (s16)get(ram, off, 2);
}

static void ev_add(Evs *l, const u8 *ram, s32 id, u32 posoff) {
    if (l->n < MAXEV) {
        Ev *e = &l->e[l->n];

        e->id = id;
        e->pos = (s32)posoff;
        e->hp = gets16(ram, R + 0x6E);
        e->h186 = (s32)get(ram, R + 0x186, 2);
        e->h18e = (s32)get(ram, R + 0x18E, 2);
        l->n++;
    } else {
        l->n = MAXEV + 1;
    }
}
static int ev_equal(const Evs *x, const Evs *y) {
    int k;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (k = 0; k < x->n; k++) {
        if (memcmp(&x->e[k], &y->e[k], sizeof(Ev)) != 0) {
            return 0;
        }
    }
    return 1;
}
static void ev_report(const char *what, const Evs *g, const Evs *w) {
    int k;

    fprintf(stderr, "Stg_actor_apply_hit_damage(%s): %d calls, want %d\n", what, g->n, w->n);
    for (k = 0; k < g->n && k < w->n && k < MAXEV; k++) {
        if (memcmp(&g->e[k], &w->e[k], sizeof(Ev)) != 0) {
            fprintf(stderr, "  call %d: id 0x%X pos 0x%X hp %d h186 0x%X h18e 0x%X, want id 0x%X pos 0x%X hp %d h186 0x%X h18e 0x%X\n", k, g->e[k].id, g->e[k].pos, g->e[k].hp, g->e[k].h186,
                    g->e[k].h18e, w->e[k].id, w->e[k].pos, w->e[k].hp, w->e[k].h186, w->e[k].h18e);
            break;
        }
    }
}

static void h_sound(s16 id, void *pos) {
    pos_ok &= (u8 *)pos == ps1ram + R + 0x14;
    ev_add(&c_ev, ps1ram, id, (u32)((u8 *)pos - ps1ram));
}

typedef enum {
    F_NONE,
    F_NO_FB2,        /* fB2 not saved: the early return compares with stale data */
    F_ANY_FLAG,      /* a row hits on the damage alone */
    F_FLAG08_ONLY,   /* only the bit 0x08000000 */
    F_FLAG10_ONLY,   /* only the bit 0x10000000 */
    F_SOUND_A0,      /* the first row plays 0xA0 too */
    F_SUM_ALL,       /* the sum takes every row */
    F_SUM_ROW0,      /* the sum takes only row 0 */
    F_NO_F74,        /* f74 does not clear the sum */
    F_F74_NZ,        /* any nonzero f74 clears the sum */
    F_NO_ROW8,       /* the ninth row ignored in the damage modes */
    F_STRIDE16,      /* the group stride 16 */
    F_M3_A0,         /* mode 3 plays 0xA0 */
    F_M3_DAMAGE,     /* mode 3 takes the damage too */
    F_M3_GE,         /* the mode test f09 >= 3 */
    F_SOUND_FIRST,   /* the sound before the stores */
    F_NO_EARLY,      /* an unchanged f6E does not return */
    F_LT0,           /* leave only below 0 */
    F_LEAVE_NZ,      /* the leave test: byte +0x52D nonzero */
    F_NO_ONE,        /* f6E not set to 1 */
    F_NO_CLR_A,      /* leave: +0xA not cleared */
    F_ADD_ALWAYS,    /* the sum added without flag 4 */
    F_CAP_LE,        /* cap: total <= limit is not enough */
    F_CAP_UNSIGNED,  /* cap compared unsigned */
    F_NO_CLR_44A,    /* cap: +0x44A kept */
    F_CAP_SHIFT3,    /* limit 8 * type +9 */
    F_B_SHIFT5,      /* 32 * type +0xB */
    F_BC_SWAP,       /* the type bytes swapped */
    F_B_LE,          /* the 0x200 test strict: a tie sets nothing */
    F_LEAVE_FLAGS,   /* leave: flags |= 4 only */
    F_NFLAW
} Flaw;

/* the asm over a shadow RAM */
static s32 model(u8 *m, Flaw f, Evs *out) {
    s32 hp, sum = 0, total, i, first;
    u32 flags, w, dmg, g;
    int mode3;

    out->n = 0;
    if (f != F_NO_FB2) {
        put(m, R + 0xB2, 2, get(m, R + 0x6E, 2));
    }
    mode3 = f == F_M3_GE ? get(m, R + 9, 1) >= 3 : get(m, R + 9, 1) == 3;
    if (!mode3) {
        for (i = 0; i < 8; i++) {
            w = (u32)get(m, R + 0x450 + 16 * i, 4);
            dmg = w & DMG_MASK;
            if (f == F_ANY_FLAG ? dmg != 0 : f == F_FLAG08_ONLY ? (dmg != 0 && (w & 0x08000000)) : f == F_FLAG10_ONLY ? (dmg != 0 && (w & 0x10000000)) : (dmg != 0 && (w & 0x18000000))) {
                first = f == F_SUM_ROW0 ? i == 0 : (i & 3) == 0;
                g = R + 0x186 + (f == F_STRIDE16 ? 16 : 24) * (i & 3);
                if (f == F_SOUND_FIRST) {
                    ev_add(out, m, (i & 3) == 0 && f != F_SOUND_A0 ? 0xA2 : 0xA0, R + 0x14);
                }
                put(m, R + 0x6E, 2, get(m, R + 0x6E, 2) - dmg);
                put(m, g + 8, 2, 0x7FFF);
                put(m, g + 16, 2, 0x7FFF);
                put(m, g + 24, 2, 0x7FFF);
                if (f == F_SUM_ALL || first) {
                    sum += (s32)dmg;
                }
                if (f != F_SOUND_FIRST) {
                    ev_add(out, m, ((i & 3) == 0 && f != F_SOUND_A0) ? 0xA2 : 0xA0, R + 0x14);
                }
            }
        }
        w = (u32)get(m, R + 0x4D0, 4);
        dmg = w & DMG_MASK;
        if (f != F_NO_ROW8 && dmg != 0 && (w & 0x18000000)) {
            put(m, R + 0x186, 2, 0x7FFF);
            put(m, R + 0x1EE, 2, 0x7FFF);
            put(m, R + 0x6E, 2, get(m, R + 0x6E, 2) - dmg);
            ev_add(out, m, 0xA0, R + 0x14);
        }
        if (f == F_F74_NZ ? get(m, R + 0x74, 1) != 0 : f != F_NO_F74 && get(m, R + 0x74, 1) == 1) {
            sum = 0;
        }
    } else {
        for (i = 0; i < 9; i++) {
            w = (u32)get(m, R + 0x450 + 16 * i, 4);
            dmg = w & DMG_MASK;
            if (dmg != 0 && (w & 0x18000000)) {
                if (f == F_M3_DAMAGE) {
                    put(m, R + 0x6E, 2, get(m, R + 0x6E, 2) - dmg);
                }
                ev_add(out, m, f == F_M3_A0 ? 0xA0 : 0xA3, R + 0x14);
            }
        }
    }
    hp = gets16(m, R + 0x6E);
    if (f != F_NO_EARLY && gets16(m, R + 0xB2) == hp) {
        return 1;
    }
    if (f == F_LT0 ? hp < 0 : hp <= 0) {
        if (f == F_LEAVE_NZ ? get(m, R + 0x52D, 1) != 0 : get(m, R + 0x52D, 1) == 1) {
            flags = (u32)get(m, R + 0x440, 2);
            put(m, R + 0x440, 2, f == F_LEAVE_FLAGS ? flags | 4 : (flags | 4) & 0xFF7D);
            put(m, R + 9, 1, 0xB);
            if (f != F_NO_CLR_A) {
                put(m, R + 0xA, 2, 0);
            }
            return 1;
        }
        if (f != F_NO_ONE) {
            put(m, R + 0x6E, 2, 1);
        }
    }
    {
        u32 tbl = (u32)get(m, DREF, 4) & 0x1FFFFF;
        u32 rec = (u32)get(m, tbl + 4 * get(m, R + 2, 1), 4) & 0x1FFFFF;
        u32 b9 = (u32)get(m, rec + 9, 1), bb = (u32)get(m, rec + 0xB, 1), bc = (u32)get(m, rec + 0xC, 1);

        if (f == F_BC_SWAP) {
            bb = bc;
            bc = (u32)get(m, rec + 0xB, 1);
        }
        if (f == F_ADD_ALWAYS) {
            put(m, R + 0x44A, 2, get(m, R + 0x44A, 2) + sum);
        }
        if (get(m, R + 0x440, 2) & 4) {
            if (f != F_ADD_ALWAYS) {
                put(m, R + 0x44A, 2, get(m, R + 0x44A, 2) + sum);
            }
            total = gets16(m, R + 0x44A);
            if (f == F_CAP_UNSIGNED ? !((u32)(u16)total < b9 * 4) : f == F_CAP_LE ? !(total <= (s32)(b9 * 4)) : f == F_CAP_SHIFT3 ? !(total < (s32)(b9 * 8)) : !(total < (s32)(b9 * 4))) {
                put(m, R + 9, 1, 0xA);
                put(m, R + 0xA, 2, 0);
                if (f != F_NO_CLR_44A) {
                    put(m, R + 0x44A, 2, 0);
                }
            }
        }
        hp = gets16(m, R + 0x6E);
        if (f == F_B_LE ? (s32)(bb * 64) > hp : !((s32)(bb * (f == F_B_SHIFT5 ? 32 : 64)) < hp)) {
            put(m, R + 0x440, 2, get(m, R + 0x440, 2) | 0x200);
        }
        if (!((s32)(bc * 64) < hp)) {
            put(m, R + 0x440, 2, get(m, R + 0x440, 2) | 0x400);
        }
    }
    return 1;
}

static int rej[F_NFLAW];

/* the window and the word Stage_class_40_kind_table are the only places a case writes; the rest of the RAM is the image `keep_ram` */
static void load_window(u8 *dst, const u8 *src) {
    memcpy(dst + WLO, src + WLO, WLEN);
}

static int cmp_all(const char *what, const char *which, const u8 *want, const u8 *got) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if (want[k] != got[k]) {
            fprintf(stderr, "Stg_actor_apply_hit_damage(%s): %s differs at RAM 0x%X: 0x%02X, want 0x%02X\n", what, which, k, got[k], want[k]);
            return 1;
        }
    }
    return 0;
}

/* one case: the initial image is `base_ram`; `lit` (may be NULL) the literal expectation */
static void run_case(const char *what, const Evs *lit_ev, const St *post, int npost) {
    int ok = 1, f, k;
    s32 cr, mr;

    load_window(ps1ram, base_ram);
    c_ev.n = 0;
    pos_ok = 1;
    cr = st05__Stg_actor_apply_hit_damage((StgRec *)(ps1ram + R));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    load_window(ps1ram, keep_ram);

    memcpy(m_ram, keep_ram, PS1_RAM_SIZE);
    load_window(m_ram, base_ram);
    mr = model(m_ram, F_NONE, &m_ev);
    if (cr != 1 || mr != 1 || !pos_ok) {
        fprintf(stderr, "Stg_actor_apply_hit_damage(%s): return %d (model %d), position argument ok %d\n", what, cr, mr, pos_ok);
        ok = 0;
    }
    if (!ev_equal(&c_ev, &m_ev)) {
        ev_report(what, &c_ev, &m_ev);
        ok = 0;
    }
    if (cmp_all(what, "the C against the model", m_ram, c_ram)) {
        ok = 0;
    }
    if (lit_ev != NULL) {
        memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
        load_window(exp_ram, base_ram);
        for (k = 0; k < npost; k++) {
            put(exp_ram, post[k].off, post[k].len, post[k].val);
        }
        if (!ev_equal(lit_ev, &m_ev)) {
            ev_report("the model against the literal row", &m_ev, lit_ev);
            ok = 0;
        }
        if (!ev_equal(lit_ev, &c_ev)) {
            ev_report("the literal row", &c_ev, lit_ev);
            ok = 0;
        }
        if (cmp_all(what, "the literal image against the C", exp_ram, c_ram) || cmp_all(what, "the literal image against the model", exp_ram, m_ram)) {
            ok = 0;
        }
    }
    FT_CHECK(ok);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(fl_ram, keep_ram, PS1_RAM_SIZE);
        load_window(fl_ram, base_ram);
        (void)model(fl_ram, (Flaw)f, &fl_ev);
        if (!ev_equal(&fl_ev, &c_ev) || memcmp(fl_ram + WLO, c_ram + WLO, WLEN) != 0) {
            rej[f]++;
        }
    }
}

static u32 rng_state = 0x11DA0Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

#define W(o, l, v) put(base_ram, R + (o), (l), (v))
#define ROW(i, v) put(base_ram, R + 0x450 + 16 * (i), 4, (v))
#define P(o, l, v) \
    do {           \
        post[np].off = R + (o); \
        post[np].len = (l);     \
        post[np].val = (v);     \
        np++;                   \
    } while (0)
#define EV(id_, hp_, a_, b_) ((Ev){(id_), (s32)(R + 0x14), (hp_), (a_), (b_)})

/* the window: filler 0x5A, the type table, the nine rows clear, record 1 with the type bytes b9 / bb / bc; the hit points hp, the mode byte f09 */
static void fresh(u32 b9, u32 bb, u32 bc, s32 hp, u32 f09) {
    u32 i;

    memcpy(base_ram, keep_ram, PS1_RAM_SIZE);
    memset(base_ram + WLO, 0x5A, WLEN);
    for (i = 0; i < 256; i++) {
        put(base_ram, TBL + 4 * i, 4, PS1_A(ps1ram + TYP + 16 * i));
    }
    put(base_ram, TYP + 16 * 1 + 9, 1, b9);
    put(base_ram, TYP + 16 * 1 + 0xB, 1, bb);
    put(base_ram, TYP + 16 * 1 + 0xC, 1, bc);
    W(2, 1, 1);
    W(9, 1, f09);
    W(0x6E, 2, (u16)hp);
    W(0x74, 1, 0);
    W(0x440, 2, 0);
    W(0x44A, 2, 0);
    W(0x52D, 1, 0);
    for (i = 0; i < 9; i++) {
        ROW(i, 0);
    }
}

static void evs(Evs *e, int n, const Ev *list) {
    int k;

    e->n = n;
    for (k = 0; k < n; k++) {
        e->e[k] = list[k];
    }
}

void functest_st05_Stg_actor_apply_hit_damage(void) {
    St post[40];
    Ev evl[12];
    int np, i, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    put(keep_ram, DREF, 4, PS1_A(ps1ram + TBL));
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    ft_hook_Sound_queue_command_at = h_sound;
    memset(rej, 0, sizeof rej);

    /* 1. the literal rows (type bytes: limit 4 * 10 = 40, flag 0x200 at 64 * 2 = 128 and below, 0x400 at 64 * 1 = 64 and below) */
    /* no row hits: nothing, f6E 500 kept (the early return: no flag set although 128 < 500) */
    fresh(10, 2, 1, 500, 0);
    np = 0;
    P(0xB2, 2, 500);
    evs(&w_ev, 0, evl);
    run_case("no hit", &w_ev, post, np);

    /* a row with damage and no flag bit: no hit; flag bit and no damage: no hit */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x07000020);
    ROW(1, 0x18000000);
    np = 0;
    P(0xB2, 2, 500);
    evs(&w_ev, 0, evl);
    run_case("no flag, no damage", &w_ev, post, np);

    /* row 0, damage 30, bit 0x08000000: hp 470, the group halfwords at +0x18E / +0x196 / +0x19E, sound 0xA2 after the stores; no flag 4 */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x08000000 | 30);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 470);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    evl[0] = EV(0xA2, 470, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("row 0", &w_ev, post, np);

    /* row 5 (group 1), bit 0x10000000, damage 7: +0x1A6 / +0x1AE / +0x1B6, sound 0xA0 */
    fresh(10, 2, 1, 500, 0);
    ROW(5, 0x10000000 | 7);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 493);
    P(0x1A6, 2, 0x7FFF);
    P(0x1AE, 2, 0x7FFF);
    P(0x1B6, 2, 0x7FFF);
    evl[0] = EV(0xA0, 493, 0x5A5A, 0x5A5A);
    evs(&w_ev, 1, evl);
    run_case("row 5", &w_ev, post, np);

    /* row 4 (group 0 again): the first of its group, sound 0xA2, the same three halfwords as row 0 */
    fresh(10, 2, 1, 500, 0);
    ROW(4, 0x08000000 | 1);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 499);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    evl[0] = EV(0xA2, 499, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("row 4", &w_ev, post, np);

    /* the ninth row: +0x186 and +0x1EE, sound 0xA0 with them stored */
    fresh(10, 2, 1, 500, 0);
    ROW(8, 0x18000000 | 9);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 491);
    P(0x186, 2, 0x7FFF);
    P(0x1EE, 2, 0x7FFF);
    evl[0] = EV(0xA0, 491, 0x7FFF, 0x5A5A);
    evs(&w_ev, 1, evl);
    run_case("row 8", &w_ev, post, np);

    /* mode 3: rows 2 and 8 hit, only the sounds 0xA3; hp unchanged: the early return */
    fresh(10, 2, 1, 500, 3);
    ROW(2, 0x08000000 | 50);
    ROW(8, 0x10000000 | 60);
    np = 0;
    P(0xB2, 2, 500);
    evl[0] = EV(0xA3, 500, 0x5A5A, 0x5A5A);
    evl[1] = EV(0xA3, 500, 0x5A5A, 0x5A5A);
    evs(&w_ev, 2, evl);
    run_case("mode 3", &w_ev, post, np);

    /* the hit points drop to -100 (row 0 damage 600 off 500), the byte +0x52D is 1: leave (flags 0xFFFF -> 0xFF7D | 4 = 0xFF7D, f09 = 0xB, +0xA = 0) */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x08000000 | 600);
    W(0x52D, 1, 1);
    W(0x440, 2, 0xFFFF);
    W(0xA, 2, 0x1234);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, (u16)-100);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    P(0x440, 2, 0xFF7D);
    P(9, 1, 0xB);
    P(0xA, 2, 0);
    evl[0] = EV(0xA2, -100, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("leave", &w_ev, post, np);

    /* the same, +0x52D = 2: not the leave; the hit points become 1; no flag 4; 128 and 64 are not below 1: flags 0x200 and 0x400 */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x08000000 | 600);
    W(0x52D, 1, 2);
    W(0x440, 2, 0);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 1);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    P(0x440, 2, 0x600);
    evl[0] = EV(0xA2, -100, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("floor 1", &w_ev, post, np);

    /* flag 4, row 0 damage 30, +0x44A = 5: 35, below the limit 40: nothing more; hp 470 above both flag levels */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x08000000 | 30);
    W(0x440, 2, 4);
    W(0x44A, 2, 5);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 470);
    P(0x44A, 2, 35);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    evl[0] = EV(0xA2, 470, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("flag 4, below the limit", &w_ev, post, np);

    /* flag 4, damage 40 on +0x44A = 5 (rows 0 and 4: the sum is 40 + 2): 47 is not below 40: f09 = 0xA, +0xA = 0, +0x44A = 0 */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x08000000 | 40);
    ROW(4, 0x08000000 | 2);
    ROW(1, 0x08000000 | 3);
    W(0x440, 2, 4);
    W(0x44A, 2, 5);
    W(0xA, 2, 0x4321);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 455);
    P(0x44A, 2, 0);
    P(9, 1, 0xA);
    P(0xA, 2, 0);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    P(0x1A6, 2, 0x7FFF);
    P(0x1AE, 2, 0x7FFF);
    P(0x1B6, 2, 0x7FFF);
    /* the calls come in the row order 0, 1, 4 with the hit points as they are at each call: 500 - 40 = 460, 460 - 3 = 457, 457 - 2 = 455 */
    evl[0] = EV(0xA2, 460, 0x5A5A, 0x7FFF);
    evl[1] = EV(0xA0, 457, 0x5A5A, 0x7FFF);
    evl[2] = EV(0xA2, 455, 0x5A5A, 0x7FFF);
    evs(&w_ev, 3, evl);
    run_case("flag 4, at the limit", &w_ev, post, np);

    /* the same with f74 = 1: the sum is 0, +0x44A stays 5 and the state is kept */
    fresh(10, 2, 1, 500, 0);
    ROW(0, 0x08000000 | 40);
    W(0x440, 2, 4);
    W(0x44A, 2, 5);
    W(0x74, 1, 1);
    np = 0;
    P(0xB2, 2, 500);
    P(0x6E, 2, 460);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    evl[0] = EV(0xA2, 460, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("flag 4, f74 1", &w_ev, post, np);

    /* the hit points 100 after a hit (damage 1): 128 is not below 100: flag 0x200; 64 is below 100: no 0x400 */
    fresh(10, 2, 1, 101, 0);
    ROW(0, 0x08000000 | 1);
    np = 0;
    P(0xB2, 2, 101);
    P(0x6E, 2, 100);
    P(0x440, 2, 0x200);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    evl[0] = EV(0xA2, 100, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("flag 0x200", &w_ev, post, np);

    /* a tie: the hit points 128 exactly (type +0xB = 2, 64 * 2 = 128 is not below 128): 0x200 set; +0xC = 2 gives 0x400 too */
    fresh(10, 2, 2, 129, 0);
    ROW(0, 0x08000000 | 1);
    np = 0;
    P(0xB2, 2, 129);
    P(0x6E, 2, 128);
    P(0x440, 2, 0x600);
    P(0x18E, 2, 0x7FFF);
    P(0x196, 2, 0x7FFF);
    P(0x19E, 2, 0x7FFF);
    evl[0] = EV(0xA2, 128, 0x5A5A, 0x7FFF);
    evs(&w_ev, 1, evl);
    run_case("tie", &w_ev, post, np);

    /* 2. the seeded sweep */
    for (k = 0; k < 4000; k++) {
        u32 hpv;

        fresh(rng() % 40, rng() % 12, rng() % 12, 0, 0);
        hpv = (rng() & 7) == 0 ? (u32)(rng() % 9) - 4 : (rng() & 1) ? rng() % 2400 : (u32)((s32)(rng() % 70000) - 20000);
        W(0x6E, 2, (u16)hpv);
        W(2, 1, (rng() & 3) == 0 ? rng() & 0xFF : 1);
        if ((rng() & 3) == 0) {
            u32 q = rng() & 0xFF;

            put(base_ram, TYP + 16 * q + 9, 1, rng() % 40);
            put(base_ram, TYP + 16 * q + 0xB, 1, rng() % 12);
            put(base_ram, TYP + 16 * q + 0xC, 1, rng() % 12);
        }
        W(9, 1, (rng() & 3) == 0 ? 3 : (rng() & 3) ? (rng() % 14) : (rng() & 0xFF));
        W(0x74, 1, (rng() & 3) == 0 ? 1 : (rng() & 7) == 0 ? (rng() & 0xFF) : 0);
        W(0x52D, 1, (rng() & 3) == 0 ? 1 : (rng() & 3) == 0 ? (rng() & 0xFF) : 0);
        W(0x440, 2, (rng() & 1) ? ((rng() & 1) ? 4 : rng() & 0xFFFF) : 0);
        W(0x44A, 2, (rng() & 7) == 0 ? rng() & 0xFFFF : rng() % 60);
        W(0xA, 2, rng() & 0xFFFF);
        W(0xB2, 2, rng() & 0xFFFF);
        for (i = 0; i < 9; i++) {
            u32 dm = (rng() & 3) == 0 ? 0 : (rng() & 1) ? rng() % 60 : rng() % 700;
            u32 fl = (rng() & 3) == 0 ? 0 : (rng() & 3) == 0 ? 0x08000000u : (rng() & 1) ? 0x10000000u : 0x18000000u;

            ROW(i, fl | dm | ((rng() & 7) == 0 ? (rng() & 0xE7) << 24 : 0));
        }
        for (i = 0; i < 0x30; i++) {
            put(base_ram, R + 0x180 + i * 8, 2, rng());
        }
        /* ties: the hit points after row 0 land on 0, on 64 * type +0xB or +0xC, and the sum lands on the limit 4 * type +9 */
        if ((rng() & 3) == 0) {
            u32 q = (u32)get(base_ram, R + 2, 1);
            u32 tb = (u32)get(base_ram, TYP + 16 * q + 0xB, 1), tc = (u32)get(base_ram, TYP + 16 * q + 0xC, 1), t9 = (u32)get(base_ram, TYP + 16 * q + 9, 1);
            u32 d0 = 1 + rng() % 50, tg = (rng() & 1) ? (rng() & 1) * 64 * tb : (rng() & 1) ? 64 * tc : 0;

            for (i = 1; i < 9; i++) {
                ROW(i, 0);
            }
            W(9, 1, 0);
            ROW(0, 0x08000000 | d0);
            W(0x6E, 2, (u16)(tg + d0));
            if ((rng() & 1) != 0) {
                W(0x440, 2, 4);
                ROW(4, 0);
                W(0x74, 1, 0);
                W(0x44A, 2, (u16)(4 * t9 - d0));
            }
        }
        run_case("sweep", NULL, NULL, 0);
    }

    for (i = F_NONE + 1; i < F_NFLAW; i++) {
        if (rej[i] == 0) {
            fprintf(stderr, "Stg_actor_apply_hit_damage: flawed model %d was never rejected\n", i);
        }
        FT_CHECK(rej[i] > 0);
    }

    ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
