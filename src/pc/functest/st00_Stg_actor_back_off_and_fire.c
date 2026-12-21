/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, event ids, the table slots and the expected values derived by hand from the asm. */
/* Equivalence test of `Stg_actor_back_off_and_fire` of the st00 overlay (src/ovl/st00/charging_actors.c, MATCHING since m7-swfix16; the C symbol of the PC build is st00__Stg_actor_back_off_and_fire): a state handler of an actor
 * slot whose group sits at record +0x328. The expectation comes from the original asm, read instruction by instruction (Stg_actor_back_off_and_fire.s of the matching build's split):
 *
 *   - the state byte (+0xA) is compared with 5 (sltiu: a value of 5 or more, so also 0x80..0xFF, leaves at once) and picks one of five blocks by the jump table jtbl_8010008C
 *     of the overlay's head data (the slots: 0 -> the start block, 1 -> 0x302C, 2 -> 0x30B8, 3 -> 0x30FC, 4 -> 0x313C, decoded from the .word list, not from the C);
 *   - the counter C is the group halfword +4 (record +0x32C), counted down in each block (lhu, -1, sh) and tested as a signed halfword;
 *   - state 0: +0xA = 1, +0xAC = 0x15, C = 0xD, the group +8 (+0x330) = 0 (stored in the delay slot of the call, so before it), Sound_queue_command_at(0xB1, record + 0x14), then block 1;
 *   - block 1: C - 1; >= 0: Actor_move_by_heading(record, -0x70, 0, 0) and the height block; else +0xA = 2 and C = (group +6 nonzero ? 0 : 0x10), then block 2;
 *   - block 2: C - 1; > 0 (bgtz) leaves; else +0xA = 3, +0xAC += 1, C = 0xB (stored in the delay slot of the call, before it), Stg_actor_spawn_shot(record), which asks Pool_take_class60_actor for an actor (the double: none) and stores 0 to +0x374;
 *   - block 3: C - 1; >= 0: Actor_move_by_heading(record, -(C) << 5, 0, 0) and the height block; else +0xA = 4, C = 6, then block 4;
 *   - block 4: C - 1; >= 0: Actor_move_by_heading(record, 0xE0, 0, 0) and the height block; else the byte at (the word at D_80098844)[byte +2] + (group +6) * 16 + 0xC is loaded (lbu,
 *     before the flag store), the group flags |= 1 and the group +0x34 = the byte;
 *   - the height block: Contact_move_actor(record) (result dropped), y = Record_height_probe(record); +0x16 = y (sh), the word +0x20 = y << 16 (all 32 bits of the result), d = (+0x16
 *     reloaded, lh) - (+0x2E); d >= 0x21 or d <= -0x21 (a signed compare with 0x21 on d, or on -d for a negative d) copies the 8 bytes at +0x2C to +0x14 and the 16 bytes at
 *     +0x34 to +0x1C.
 *
 * The callees are recording doubles (wraps.h: Sound_queue_command_at, Actor_move_by_heading, Contact_move_actor, Record_height_probe and, as the call inside the real Stg_actor_spawn_shot, Pool_take_class60_actor): each call is logged with the
 * arguments and a snapshot of the record's state byte, +0xAC, the counter, the group +8, the group flags and the group +0x34 at the call, so a store moved across a call shows.
 * Record_height_probe returns the case's height (all 32 bits, also values beyond a halfword).
 *
 * Expectations. (1) The literal rows: the fields and the events written down by hand from the list above (`lit_rows`), checked against the model. (2) `model()`, the asm
 * above over an image of the windows (the record 0x400 bytes, the table word D_80098844, the table of descriptor addresses and the descriptors) with the events recorded
 * from the image at the call: model == literal rows, and C == model on the whole image (all of ps1ram and the scratchpad, sf_diff: a collateral store shows) and on the event
 * list. The model-only controls (`g_wrong` 1..10, each rejected by a literal row). (3) Seeded random cases with the paths counted: every state byte, every counter sign, both
 * values of the group +6 test, the descriptor table in KSEG0 and KSEG1, restores and none, heights beyond a halfword. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "ovl/stgrec.h"

#include <stdlib.h>

void st00__Stg_actor_back_off_and_fire(StgRec *rec);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define G (REC + 0x328u) /* the group */
#define DW 0x00098840u   /* the window around D_80098844 (0x98844) */
#define DW_LEN 0x10u
#define TB 0x00181000u /* the table of descriptor addresses: 256 words */
#define TB_LEN 0x400u
#define DB 0x00182000u /* the descriptors: four of 0x100 bytes, a base 0x80 into each */
#define DB_LEN 0x400u
#define FIXW 0xC0DE0020u /* the word +0x20 the cases start with */

enum { EV_SOUND = 1, EV_MOVE, EV_PROBE, EV_HEIGHT, EV_F4078 };

typedef struct {
    int kind;
    s32 a, b, c;
    u32 snap[6]; /* state, fAC, counter, group +8, group flags, group +0x34 */
    u8 rec[REC_LEN]; /* the whole record at the call: every byte a callee may read through the pointer it gets */
    u8 posb[8];      /* Sound_queue_command_at's call: the eight bytes at the position pointer it was given (what the real function copies) */
} Ev;
#define MAXEV 8

typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    u8 state, f02, fac;
    u16 cnt, flags;
    s16 g6, g8, g34;
    s16 pos_y, pos2_y;
    u8 pos[8]; /* the position at +0x14 (x, y, z, w): bytes 2 and 3 are pos_y */
    s32 height;
    int kseg1;     /* the word D_80098844 and the table entries address KSEG1 */
    u8 dbyte;      /* the descriptor byte the case reads */
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log g_log;
static s32 g_height;
static int g_hook_rec_ok;
static unsigned g_hook_bad;

#define RK(c) do { if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "st00 Stg_actor_back_off_and_fire (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

static u32 desc_off(u8 f02) { return DB + 0x100u * (f02 % 4u) + 0x80u; }

static void rec_ram(u8 *rec) { memcpy(rec, ps1ram + REC, REC_LEN); }

static void snap_ram(u32 *s) {
    s[0] = ps1ram[REC + 0xA];
    s[1] = ps1ram[REC + 0xAC];
    memcpy(&s[2], ps1ram + G + 4, 2);
    s[2] &= 0xFFFFu;
    s[3] = 0;
    memcpy(&s[3], ps1ram + G + 8, 2);
    s[4] = 0;
    memcpy(&s[4], ps1ram + G, 2);
    s[5] = 0;
    memcpy(&s[5], ps1ram + G + 0x34, 2);
}

static void ev_add(Log *lg, int kind, s32 a, s32 b, s32 c, const u32 *snap, const u8 *rec, const u8 *posb) {
    Ev *e;

    if (lg->n >= MAXEV) {
        g_hook_bad++;
        return;
    }
    e = &lg->e[lg->n++];
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    memcpy(e->snap, snap, sizeof(e->snap));
    memcpy(e->rec, rec, REC_LEN);
    if (posb != NULL) {
        memcpy(e->posb, posb, 8);
    } else {
        memset(e->posb, 0, 8);
    }
}
/* the event of a double: the state and the whole record as they are in ps1ram at the call */
static void ev_ram(Log *lg, int kind, s32 a, s32 b, s32 c, const u8 *posb) {
    u32 s[6];
    static u8 rec[REC_LEN];

    snap_ram(s);
    rec_ram(rec);
    ev_add(lg, kind, a, b, c, s, rec, posb);
}

static void h_sound(s16 id, void *pos) {
    ev_ram(&g_log, EV_SOUND, id, (s32)((u8 *)pos - ps1ram) - (s32)REC, 0, (u8 *)pos);
}
static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_MOVE, a, b, c, NULL);
}
static s32 h_probe(u8 *rec) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_PROBE, 0, 0, 0, NULL);
    return 0x5A5A;
}
static s32 h_height(u8 *rec) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_HEIGHT, 0, 0, 0, NULL);
    return g_height;
}
/* Stg_actor_spawn_shot runs for real: its first act is Pool_take_class60_actor, whose double answers 0 (no actor), so it stores 0 to +0x374 and returns; it has no test of its own */
static u8 *h_alloc(void) {
    ev_ram(&g_log, EV_F4078, 0, 0, 0, NULL);
    return NULL;
}

static void build(SfImg *m, const Case *c) {
    u32 i;

    sf_reset(m);
    sf_add(m, REC, REC_LEN);
    sf_add(m, DW, DW_LEN);
    sf_add(m, TB, TB_LEN);
    sf_add(m, DB, DB_LEN);
    sf_random(m);
    sf_st32(m, 0x98844u, (c->kseg1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + TB);
    for (i = 0; i < 256; i++) {
        sf_st32(m, TB + 4 * i, (c->kseg1 && (i & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + desc_off((u8)i));
    }
    sf_st8(m, REC + 0xA, c->state);
    sf_st8(m, REC + 2, c->f02);
    sf_st8(m, REC + 0xAC, c->fac);
    sf_st16(m, G + 4, c->cnt);
    sf_st16(m, G, c->flags);
    sf_st16(m, G + 6, (u16)c->g6);
    sf_st16(m, G + 8, (u16)c->g8);
    sf_st16(m, G + 0x34, (u16)c->g34);
    for (i = 0; i < 8; i++) {
        sf_st8(m, REC + 0x14 + i, c->pos[i]);
    }
    sf_st16(m, REC + 0x16, (u16)c->pos_y);
    sf_st32(m, REC + 0x20, FIXW);
    sf_st16(m, REC + 0x2E, (u16)c->pos2_y);
    sf_st8(m, desc_off(c->f02) + (u32)((s32)c->g6 * 16 + 0xC), c->dbyte);
    sf_st8(m, desc_off(c->f02) + (u32)((s32)c->g6 * 16 + 0xB), (u8)(c->dbyte ^ 0x55u));
    sf_st8(m, desc_off(c->f02) + (u32)((s32)c->g6 * 16 + 0xD), (u8)(c->dbyte ^ 0xAAu));
}

static void m_snap(SfImg *m, u32 *s) {
    s[0] = sf_ld8(m, REC + 0xA);
    s[1] = sf_ld8(m, REC + 0xAC);
    s[2] = sf_ld16(m, G + 4);
    s[3] = sf_ld16(m, G + 8);
    s[4] = sf_ld16(m, G);
    s[5] = sf_ld16(m, G + 0x34);
}
static void m_ev(SfImg *m, Log *lg, int kind, s32 a, s32 b, s32 c) {
    u32 s[6];
    u8 rec[REC_LEN], posb[8];
    unsigned i;

    m_snap(m, s);
    for (i = 0; i < REC_LEN; i++) {
        rec[i] = sf_ld8(m, REC + i);
    }
    memcpy(posb, rec + 0x14, 8);
    ev_add(lg, kind, a, b, c, s, rec, kind == EV_SOUND ? posb : NULL);
}

/* the height block, after Actor_move_by_heading's event */
static void m_move(SfImg *m, Log *lg, s32 a, s32 hgt) {
    s32 y, d;
    u32 i;

    if (g_wrong == 12) {
        sf_st16(m, REC + 0x16, (u16)hgt); /* the height stored before the move */
    }
    if (g_wrong == 13) {
        sf_st32(m, REC + 0x20, (u32)hgt << 16); /* the fixed position stored before the move */
    }
    m_ev(m, lg, EV_MOVE, a, 0, 0);
    m_ev(m, lg, EV_PROBE, 0, 0, 0);
    if (g_wrong == 14) {
        sf_st16(m, REC + 0x16, (u16)hgt); /* the height stored between the probe and the height call */
    }
    m_ev(m, lg, EV_HEIGHT, 0, 0, 0);
    sf_st16(m, REC + 0x16, (u16)hgt);
    sf_st32(m, REC + 0x20, (u32)hgt << 16);
    y = (s16)sf_ld16(m, REC + 0x16);
    d = y - (s16)sf_ld16(m, REC + 0x2E);
    if (g_wrong == 7 ? (d >= 0 ? d >= 0x20 : -d >= 0x20) : (d >= 0 ? d >= 0x21 : -d >= 0x21)) {
        u8 t[24];

        for (i = 0; i < 8; i++) {
            t[i] = sf_ld8(m, REC + 0x2C + i);
        }
        for (i = 0; i < 16; i++) {
            t[8 + i] = sf_ld8(m, REC + 0x34 + i);
        }
        for (i = 0; i < 8; i++) {
            sf_st8(m, REC + 0x14 + i, t[i]);
        }
        for (i = 0; i < 16; i++) {
            sf_st8(m, REC + 0x1C + i, t[8 + i]);
        }
    }
}

static void model(SfImg *m, const Case *c, Log *lg) {
    u8 ph = sf_ld8(m, REC + 0xA);
    s16 cnt;

    lg->n = 0;
    if (ph >= 5) {
        return;
    }
    if (ph == 0) {
        sf_st8(m, REC + 0xA, 1);
        sf_st8(m, REC + 0xAC, 0x15);
        sf_st16(m, G + 4, 0xD);
        if (g_wrong != 1) {
            sf_st16(m, G + 8, 0);
        }
        if (g_wrong == 11) {
            sf_st16(m, REC + 0x16, 0); /* pos.y cleared before the sound call */
        }
        m_ev(m, lg, EV_SOUND, 0xB1, 0x14, 0);
        if (g_wrong == 1) {
            sf_st16(m, G + 8, 0);
        }
        ph = 1;
    }
    if (ph == 1) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (g_wrong == 2 ? cnt > 0 : cnt >= 0) {
            m_move(m, lg, -0x70, c->height);
            return;
        }
        sf_st8(m, REC + 0xA, 2);
        sf_st16(m, G + 4, (u16)((s16)sf_ld16(m, G + 6) != 0 ? (g_wrong == 3 ? 0x10 : 0) : (g_wrong == 3 ? 0 : 0x10)));
        ph = 2;
    }
    if (ph == 2) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (g_wrong == 4 ? cnt >= 0 : cnt > 0) {
            return;
        }
        sf_st8(m, REC + 0xA, 3);
        if (g_wrong != 6) {
            sf_st8(m, REC + 0xAC, (u8)(sf_ld8(m, REC + 0xAC) + 1));
        }
        sf_st16(m, G + 4, 0xB);
        m_ev(m, lg, EV_F4078, 0, 0, 0);
        sf_st32(m, REC + 0x374, 0);
        return;
    }
    if (ph == 3) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (cnt >= 0) {
            m_move(m, lg, g_wrong == 5 ? cnt * 32 : -cnt * 32, c->height);
            return;
        }
        sf_st8(m, REC + 0xA, 4);
        sf_st16(m, G + 4, 6);
        ph = 4;
    }
    if (ph == 4) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (cnt >= 0) {
            m_move(m, lg, g_wrong == 10 ? 0xD0 : 0xE0, c->height);
            return;
        } else {
            u32 tw = sf_ld32(m, 0x98844u) & 0x1FFFFFu;
            u32 dp = sf_ld32(m, tw + 4u * sf_ld8(m, REC + 2)) & 0x1FFFFFu;
            u8 b = sf_ld8(m, dp + (u32)((s32)(s16)sf_ld16(m, G + 6) * 16 + (g_wrong == 8 ? 0xB : 0xC)));

            sf_st16(m, G, (u16)(sf_ld16(m, G) | (g_wrong == 9 ? 2u : 1u)));
            sf_st16(m, G + 0x34, b);
        }
    }
}

typedef struct {
    const char *name;
    Case c;
    /* the literal result: the fields and the event list written down by hand */
    u8 state, fac;
    u16 cnt, flags;
    s16 g8, g34, pos_y;
    u32 fix_y;
    int restored;      /* the 8 + 16 bytes were copied from the second copy */
    unsigned nev;
    int kind[5];
    s32 arg[5];
    u32 snap_state[5]; /* the state byte at the event */
    u32 snap_cnt[5];   /* the counter at the event */
} Row;

#define CASE(st, cn, g6_, fl, f02_, fac_, hh, py, p2y) \
    {.state = (st), .cnt = (cn), .g6 = (g6_), .flags = (fl), .f02 = (f02_), .fac = (fac_), .height = (hh), .pos_y = (py), .pos2_y = (p2y), .g8 = 0x1234, .g34 = 0x2345, .dbyte = 0x9C, .pos = {0xA1, 0xA2, 0, 0, 0xA5, 0xA6, 0xA7, 0xA8}}

static const Row rows[] = {
    {"state 0: sound, then the first move", CASE(0, 0x7777, 0, 0x20, 0, 0, 100, 7, 100), 1, 0x15, 0xC, 0x20, 0, 0x2345, 100, 100u << 16, 0, 4,
     {EV_SOUND, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xB1, -0x70, 0, 0}, {1, 1, 1, 1}, {0xD, 0xC, 0xC, 0xC}},
    {"state 1, counter 0, group+6 nonzero: through block 2 to the call", CASE(1, 0, 5, 0x20, 3, 7, 0, 0, 0), 3, 8, 0xB, 0x20, 0x1234, 0x2345, 0, 0, 0, 1,
     {EV_F4078}, {0}, {3}, {0xB}},
    {"state 1, counter 0, group+6 zero: counter 0x10, block 2 counts it to 0xF", CASE(1, 0, 0, 0x20, 3, 7, 0, 0, 0), 2, 7, 0xF, 0x20, 0x1234, 0x2345, 0, 0, 0, 0, {0}, {0}, {0}, {0}},
    {"state 1, counter 3: moves by -0x70, counter 2", CASE(1, 3, 0, 0x20, 3, 7, 50, 0, 50), 1, 7, 2, 0x20, 0x1234, 0x2345, 50, 50u << 16, 0, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {-0x70, 0, 0}, {1, 1, 1}, {2, 2, 2}},
    {"state 1, counter 1: reaches 0, still moves", CASE(1, 1, 0, 0x20, 3, 7, 50, 0, 50), 1, 7, 0, 0x20, 0x1234, 0x2345, 50, 50u << 16, 0, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {-0x70, 0, 0}, {1, 1, 1}, {0, 0, 0}},
    {"state 2, counter 2: counts down, no event", CASE(2, 2, 0, 0x20, 3, 7, 0, 0, 0), 2, 7, 1, 0x20, 0x1234, 0x2345, 0, 0, 0, 0, {0}, {0}, {0}, {0}},
    {"state 2, counter 1: to state 3 with the call", CASE(2, 1, 0, 0x20, 3, 0xFF, 0, 0, 0), 3, 0, 0xB, 0x20, 0x1234, 0x2345, 0, 0, 0, 1,
     {EV_F4078}, {0}, {3}, {0xB}},
    {"state 3, counter 4: moves by -96, the height beyond a halfword", CASE(3, 4, 0, 0x20, 3, 7, 0x10005, 5, 5), 3, 7, 3, 0x20, 0x1234, 0x2345, 5, 0x00050000u, 0, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {-96, 0, 0}, {3, 3, 3}, {3, 3, 3}},
    {"state 3, counter 0: to state 4 with counter 6, moves by 0xE0", CASE(3, 0, 0, 0x20, 3, 7, 9, 0, 9), 4, 7, 5, 0x20, 0x1234, 0x2345, 9, 9u << 16, 0, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xE0, 0, 0}, {4, 4, 4}, {5, 5, 5}},
    {"state 4, counter 0: flag 1 and +0x34 = the descriptor byte (unsigned)", CASE(4, 0, 2, 0x22, 7, 7, 0, 0, 0), 4, 7, 0xFFFF, 0x23, 0x1234, 0x9C, 0, 0, 0, 0, {0}, {0}, {0}, {0}},
    {"state 4, counter 3: a height 0x20 below +0x2E: no restore", CASE(4, 3, 0, 0x20, 3, 7, 100, 0, 132), 4, 7, 2, 0x20, 0x1234, 0x2345, 100, 100u << 16, 0, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xE0, 0, 0}, {4, 4, 4}, {2, 2, 2}},
    {"state 4, counter 3: 0x21 below: restore", CASE(4, 3, 0, 0x20, 3, 7, 100, 0, 133), 4, 7, 2, 0x20, 0x1234, 0x2345, 133, 0, 1, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xE0, 0, 0}, {4, 4, 4}, {2, 2, 2}},
    {"state 4, counter 3: 0x20 above: no restore", CASE(4, 3, 0, 0x20, 3, 7, 200, 0, 168), 4, 7, 2, 0x20, 0x1234, 0x2345, 200, 200u << 16, 0, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xE0, 0, 0}, {4, 4, 4}, {2, 2, 2}},
    {"state 4, counter 3: 0x21 above: restore", CASE(4, 3, 0, 0x20, 3, 7, 200, 0, 167), 4, 7, 2, 0x20, 0x1234, 0x2345, 167, 0, 1, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xE0, 0, 0}, {4, 4, 4}, {2, 2, 2}},
    {"height 0x8000: +0x16 = -0x8000, far from +0x2E: restore", CASE(4, 3, 0, 0x20, 3, 7, 0x8000, 0, 0), 4, 7, 2, 0x20, 0x1234, 0x2345, 0, 0, 1, 3,
     {EV_MOVE, EV_PROBE, EV_HEIGHT}, {0xE0, 0, 0}, {4, 4, 4}, {2, 2, 2}},
    {"state 5: nothing", CASE(5, 3, 0, 0x20, 3, 7, 0, 0, 0), 5, 7, 3, 0x20, 0x1234, 0x2345, 0, 0, 0, 0, {0}, {0}, {0}, {0}},
    {"state 0xFF: nothing", CASE(0xFF, 3, 0, 0x20, 3, 7, 0, 0, 0), 0xFF, 7, 3, 0x20, 0x1234, 0x2345, 0, 0, 0, 0, {0}, {0}, {0}, {0}},
};

/* how many literal rows the image `m` (a model's) and its events `lg` differ from; `pre` is the case's pre-image (the restored words come from it) */
static unsigned check_row(const Row *r, SfImg *m, SfImg *pre, const Log *lg, const char *what) {
    unsigned before = fx_fail, i;
    u32 fixy;

    RK(sf_ld8(m, REC + 0xA) == r->state);
    RK(sf_ld8(m, REC + 0xAC) == r->fac);
    RK(sf_ld16(m, G + 4) == r->cnt);
    RK(sf_ld16(m, G) == r->flags);
    RK(sf_ld16(m, G + 8) == (u16)r->g8);
    RK(sf_ld16(m, G + 0x34) == (u16)r->g34);
    if (r->restored) {
        RK(sf_ld16(m, REC + 0x16) == sf_ld16(pre, REC + 0x2E));
        for (i = 0; i < 8; i++) {
            RK(sf_ld8(m, REC + 0x14 + i) == sf_ld8(pre, REC + 0x2C + i));
        }
        for (i = 0; i < 16; i++) {
            RK(sf_ld8(m, REC + 0x1C + i) == sf_ld8(pre, REC + 0x34 + i));
        }
    } else if (r->nev != 0 && r->kind[r->nev - 1] == EV_HEIGHT) {
        RK(sf_ld16(m, REC + 0x16) == (u16)r->pos_y);
        fixy = sf_ld32(m, REC + 0x20);
        RK(fixy == r->fix_y);
    }
    if (r->nev != 0 && r->kind[r->nev - 1] == EV_F4078) {
        RK(sf_ld32(m, REC + 0x374) == 0);
    }
    RK(lg->n == r->nev);
    for (i = 0; i < r->nev && i < lg->n; i++) {
        RK(lg->e[i].kind == r->kind[i]);
        RK(lg->e[i].a == r->arg[i]);
        RK(lg->e[i].snap[0] == r->snap_state[i]);
        RK(lg->e[i].snap[2] == r->snap_cnt[i]);
        if (r->kind[i] == EV_SOUND) {
            RK(lg->e[i].snap[3] == 0); /* +8 is cleared before the call (the store sits in its delay slot) */
        }
        /* the memory a callee reads, as the call finds it. No store to the position (+0x14: x, y, z, w), the fixed position (+0x20) or +0x2E happens before the last
         * call (the height is stored after Record_height_probe returns), so every event sees the case's own bytes, written down here by hand */
        {
            const u8 exp[8] = {0xA1, 0xA2, (u8)r->c.pos_y, (u8)((u16)r->c.pos_y >> 8), 0xA5, 0xA6, 0xA7, 0xA8};

            RK(memcmp(lg->e[i].rec + 0x14, exp, 8) == 0);
            if (r->kind[i] == EV_SOUND) {
                RK(memcmp(lg->e[i].posb, exp, 8) == 0);
            }
            RK(lg->e[i].rec[0x20] == (FIXW & 0xFF) && lg->e[i].rec[0x21] == ((FIXW >> 8) & 0xFF) && lg->e[i].rec[0x22] == ((FIXW >> 16) & 0xFF) && lg->e[i].rec[0x23] == (FIXW >> 24));
            RK(lg->e[i].rec[0x2E] == (u8)r->c.pos2_y && lg->e[i].rec[0x2F] == (u8)((u16)r->c.pos2_y >> 8));
            RK(lg->e[i].snap[1] == (r->kind[i] == EV_SOUND ? 0x15u : r->kind[i] == EV_F4078 ? r->fac : (r->c.state == 0 ? 0x15u : r->c.fac)));
        }
    }
    return fx_fail - before;
}

static unsigned c_paths[8];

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
    g_height = c->height;
    g_hook_rec_ok = 1;
    st00__Stg_actor_back_off_and_fire((StgRec *)(ps1ram + REC));
    mdl = want;
    d = sf_diff(&mdl);
    if (d != 0) {
        fprintf(stderr, "st00 Stg_actor_back_off_and_fire: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    FT_CHECK(d == 0);
    FT_CHECK(g_hook_rec_ok && g_hook_bad == 0);
    FT_CHECK(g_log.n == mlog.n);
    if (g_log.n == mlog.n) {
        unsigned i;

        for (i = 0; i < mlog.n; i++) {
            FT_CHECK(g_log.e[i].kind == mlog.e[i].kind && g_log.e[i].a == mlog.e[i].a && g_log.e[i].b == mlog.e[i].b && g_log.e[i].c == mlog.e[i].c);
            FT_CHECK(memcmp(g_log.e[i].snap, mlog.e[i].snap, sizeof(mlog.e[i].snap)) == 0);
            FT_CHECK(memcmp(g_log.e[i].rec, mlog.e[i].rec, REC_LEN) == 0); /* every byte of the record a callee could read */
            FT_CHECK(memcmp(g_log.e[i].posb, mlog.e[i].posb, 8) == 0);
        }
    }
    if (c->state >= 5) {
        c_paths[0]++;
    } else {
        c_paths[1 + c->state]++;
    }
    if (mlog.n > 1 && mlog.e[mlog.n - 1].kind == EV_HEIGHT) {
        c_paths[6]++;
    }
}

void functest_st00_Stg_actor_back_off_and_fire(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    Case c;
    unsigned i, w, flawed;
    unsigned nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    ft_hook_Sound_queue_command_at = h_sound;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_Record_height_probe = h_height;
    ft_hook_Pool_take_class60_actor = h_alloc;

    /* (1) the literal rows against the model, and the C == the model on each */
    for (i = 0; i < nrows; i++) {
        SfImg pre, m;
        Log lg;
        const char *what = rows[i].name;

        build(&pre, &rows[i].c);
        m = pre;
        g_wrong = 0;
        model(&m, &rows[i].c, &lg);
        FT_CHECK(check_row(&rows[i], &m, &pre, &lg, what) == 0);
        run_case(&rows[i].c, what);
    }

    /* the flawed models: each must be rejected by at least one literal row */
    for (w = 1; w <= 14; w++) {
        flawed = 0;
        for (i = 0; i < nrows; i++) {
            SfImg pre, m;
            Log lg;
            const char *what = rows[i].name;

            build(&pre, &rows[i].c);
            m = pre;
            g_wrong = (int)w;
            model(&m, &rows[i].c, &lg);
            if (check_row(&rows[i], &m, &pre, &lg, what) != 0) {
                flawed++;
            }
        }
        g_wrong = 0;
        if (flawed == 0) {
            fprintf(stderr, "st00 Stg_actor_back_off_and_fire: flawed model %u was not rejected by any literal row\n", w);
        }
        FT_CHECK(flawed > 0);
    }
    fx_fail = 0;

    /* (3) seeded random cases */
    memset(&c, 0, sizeof(c));
    for (i = 0; i < 3000; i++) {
        static const u16 cnts[] = {0, 1, 2, 3, 6, 0xB, 0x10, 0x7FFF, 0x8000, 0x8001, 0xFFFF};

        c.state = (u8)(sf_rng() % 8u == 0 ? sf_rng() : sf_rng() % 5u);
        c.cnt = sf_rng() % 3u ? cnts[sf_rng() % 11u] : (u16)sf_rng();
        c.f02 = (u8)sf_rng();
        c.fac = (u8)sf_rng();
        c.flags = (u16)sf_rng();
        c.g6 = (s16)(sf_rng() % 8u) - 3;
        c.g8 = (s16)sf_rng();
        c.g34 = (s16)sf_rng();
        c.pos_y = (s16)sf_rng();
        for (w = 0; w < 8; w++) {
            c.pos[w] = (u8)sf_rng();
        }
        c.height = sf_rng() % 3u ? (s32)(c.pos_y + (s32)(sf_rng() % 100u) - 50) : (s32)sf_rng();
        c.pos2_y = sf_rng() % 4u ? (s16)(c.height + (s32)(sf_rng() % 100u) - 50) : (s16)sf_rng();
        c.kseg1 = (int)(sf_rng() & 1u);
        c.dbyte = (u8)sf_rng();
        run_case(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "st00 Stg_actor_back_off_and_fire: state>=5 %u, 0..4: %u %u %u %u %u, with a height block %u\n", c_paths[0], c_paths[1], c_paths[2], c_paths[3], c_paths[4], c_paths[5],
                c_paths[6]);
    }
    FT_CHECK(c_paths[0] > 20 && c_paths[1] > 100 && c_paths[2] > 100 && c_paths[3] > 100 && c_paths[4] > 100 && c_paths[5] > 100 && c_paths[6] > 500);
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;
    ft_hook_Pool_take_class60_actor = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
