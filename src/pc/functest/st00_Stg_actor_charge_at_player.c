/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, event ids, the table slots and the expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_actor_charge_at_player` of the st00 overlay (src/ovl/st00/charging_actors.c; the C symbol of the PC build is st00__Stg_actor_charge_at_player): a state handler of an
 * actor slot whose group sits at record +0x328 (the sibling of Stg_actor_back_off_and_fire). The expectation comes from the original asm, read instruction by instruction (Stg_actor_charge_at_player.s of the
 * matching build's split):
 *
 *   - first, the word at +0x33C (lw) and 0x02000000: set stores a zero halfword to the group's +8 (+0x330); then the state byte (+0xA) is compared with 6 (sltiu: 6 or more, so also
 *     0x80..0xFF, leaves) and picks one of six blocks by the jump table jtbl_80100074 of the overlay's head data (the slots: 0 -> the start block, 1 -> 0x2D40, 2 -> 0x2D68,
 *     3 -> 0x2DD0, 4 -> 0x2DF0, 5 -> 0x2F60, decoded from the .word list, not from the C);
 *   - the counter C is the group halfword +4 (record +0x32C), counted down in blocks 1, 2, 4 and 5 (lhu, -1, sh), tested as a signed halfword;
 *   - state 0: +0xA = 1, +0xAC = 2, the halfword +0x64 = 0, C = 5, then the byte (+0xA) of the descriptor (the word D_80098844 -> a table of words, indexed by the byte +2 -> the
 *     descriptor, + the group halfword +6 * 16) goes to the group +8 (lbu, read after the four stores, stored last), then block 1;
 *   - block 1: C - 1; >= 0 leaves; else +0xA = 2 and C = 5, then block 2;
 *   - block 2: C - 1; > 0 (bgtz) leaves; else +0xA = 3 (stored in the delay slot of the call), Sound_queue_command_at(0xB4, record + 0x14); then the group flags (lhu, after the call) bit 0x20: set
 *     -> C = the signed byte +0xD (read after the call) and the flags & 0xFFDF; clear -> C = 0x2D; leaves;
 *   - block 3: C (signed halfword) < 4 -> +0xA = 4 and +0x64 = 0x100; then block 4;
 *   - block 4: C - 1; < 0 -> +0xA = 5, +0xAC + 1, C = 0xA, group +8 = 0, then block 5; else the word +0x33C & 0x02000000 -> byte +9 = 6, the halfword +0xA = 0, leaves; else
 *     Bearing_step_yaw(record + 0x14, Player_work_pos, lh +0x56, lh +0x64) (the halfwords loaded before the call), its result to the group +0x44 (sh), +0x56 = (lhu +0x56, after the call, + result) & 0xFFF
 *     (stored in the delay slot of the next call), Actor_move_by_heading(record, 0x300, 0, 0), Contact_move_actor(record) whose result goes to the group +0x48 (sw, in the delay slot of the next
 *     call), y = Record_height_probe(record); +0x16 = y (sh), the word +0x20 = y << 16, d = (+0x16 reloaded, lh) - (+0x2E, lh, read after the call); d >= 0x21 or d <= -0x21 sets the byte +9 = 8, the
 *     halfword +0xA = 0, ORs 0x40 into the byte +3, copies the 8 bytes at +0x2C to +0x14 and the 16 bytes at +0x34 to +0x1C and sets C = -1; then, in both cases, the word group +0x48 (lw,
 *     read last) & 0xF00 sets C = -1;
 *   - block 5: the byte +3 & 0x20 -> Pool_defer_class20_free(record); then C - 1; < 0 -> the group +0x34 = 0x1E and the group flags |= 1.
 *
 * The callees are recording doubles (wraps.h: Sound_queue_command_at, Actor_move_by_heading, Contact_move_actor, Record_height_probe, Bearing_step_yaw and Pool_defer_class20_free): each call is logged with the arguments, a snapshot of
 * the fields the function writes and the whole record at the call, so a store moved across a call shows. Every hook may change the fields the asm reads AFTER the call (the "scribble"):
 * the sound call the group flags and the byte +0xD, the turn call the halfword +0x56, the height call the halfword +0x2E, the group +0x48 and the halfword +0x2C, the free call the counter; the
 * model changes them at the same point, so a read moved in front of its call shows too.
 *
 * Expectations. (1) The literal rows: the fields and the events written down by hand from the list above (`rows`), checked against the model. (2) `model()`, the asm above over an image of the
 * windows (the record 0x400 bytes, the table word D_80098844, the table of descriptor addresses, the descriptors, the player's position Player_work_pos and two windows for the table-over-record
 * placements) with the events recorded from the image at the call: model == literal rows, and C == model on the whole image (all of ps1ram and the scratchpad, sf_diff: a collateral store
 * shows) and on the event list. The model-only controls (`g_wrong` 1..22, each rejected by a literal row). (3) The placements where a read of state 0 meets a store of the same block (the
 * descriptor byte on the state byte, +0xAC, +0x64, the counter; the table entry on the state byte's word), the accepted counts asserted. (4) Seeded random cases with the paths counted.
 * 34 of 34 hand mutants of the C (constants, compare directions, store order around the calls, dropped stores, the halfword clear of +0xA) are killed. */
#include "functest.h"
#include "actorhelpers.h"
#include "screenfix.h"
#include "stgturn.h"
#include "wraps.h"
#include "ovl/stgrec.h"

/* The handler under test: st00's by default; st1a's copy (the same asm, st1a_Stg_actor_charge_at_player.c) defines CP_TARGET, CP_TEST and
 * CP_LABEL, declares its function and includes this file, so one asm model checks both. */
#ifndef CP_TARGET
#define CP_TARGET st00__Stg_actor_charge_at_player
#define CP_TEST functest_st00_Stg_actor_charge_at_player
#define CP_LABEL "st00 Stg_actor_charge_at_player"
/* the shared declaration of the handler (include/ovl/st00_handlers.h), under the PC build's overlay prefix */
#define Stg_actor_charge_at_player st00__Stg_actor_charge_at_player
#include "ovl/st00_handlers.h"
#undef Stg_actor_charge_at_player
#endif

#include <stdlib.h>

/* CS() gives the defaults of a row and the row's own designators override them (the later designator wins) */
#pragma GCC diagnostic ignored "-Woverride-init"

_Static_assert(FT_SAME_TYPE(CP_TARGET, StgFn), "Stg_actor_charge_at_player is a stage-object handler (StgFn)");
_Static_assert(FT_SAME_TYPE(*ft_hook_Bearing_step_yaw, Bearing_step_yaw), "the turn hook has the declaration of Bearing_step_yaw");
_Static_assert(FT_SAME_TYPE(*ft_hook_Pool_defer_class20_free, Pool_defer_class20_free), "the free hook has the declaration of Pool_defer_class20_free");

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define G (REC + 0x328u) /* the group */
#define DW 0x00098840u   /* the window around D_80098844 (0x98844) */
#define DW_LEN 0x10u
#define TB 0x00181000u /* the table of descriptor addresses: 256 words */
#define TB_LEN 0x400u
#define DB 0x00182000u /* the descriptors: four of 0x100 bytes, a base 0x80 into each */
#define DB_LEN 0x400u
#define PLW 0x000B51C0u /* the window around Player_work_pos (the player's position) */
#define PLW_LEN 0x10u
#define O1 0x00013000u /* the descriptor a table entry gets when the state byte of its word is 1 */
#define O2 0x00003000u /* ... and 0 */
#define O_LEN 0x20u
#define FIXW 0xC0DE0020u /* the word +0x20 the cases start with */

enum { EV_SOUND = 1, EV_MOVE, EV_PROBE, EV_HEIGHT, EV_TURN, EV_FREE };
enum { NSNAP = 10 };

typedef struct {
    int kind;
    s32 a, b, c;
    u32 snap[NSNAP]; /* state, fAC, counter, group +8, group flags, group +0x34, group +0x44, group +0x48, +0x56, +0x64 */
    u8 rec[REC_LEN]; /* the whole record at the call: every byte a callee may read through the pointer it gets */
    u8 posb[8];      /* Sound_queue_command_at's call: the eight bytes at the position pointer it was given */
} Ev;
#define MAXEV 8

typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    u8 state, f02, fac, f03, f08, f09, f0b, f0d;
    u16 cnt, flags;
    s16 g6, g8, g34;
    u32 f33c, g48;
    u16 f56, f64;
    s16 pos_y, pos2_y;
    u8 pos[8]; /* the position at +0x14 (x, y, z, w): bytes 2 and 3 are pos_y */
    s32 height, turn, probe;
    int kseg1; /* the word D_80098844 and the table entries address KSEG1 */
    u8 dbyte;  /* the descriptor byte the case reads */
    int ov;    /* the placement: 0 none, 1 the descriptor byte on +0xA, 2 on +0xAC, 3 on +0x64, 4 on the counter, 5 the table entry on the word +8..+0xB */
    u16 sc_g0;  /* the scribble: after the sound call the group flags ^= sc_g0 and +0xD ^= sc_f0d */
    u8 sc_f0d;
    u16 sc_f56; /* after the turn call +0x56 ^= */
    u16 sc_p2y; /* after the height call +0x2E ^= */
    u16 sc_p2x; /* ... +0x2C ^= */
    u32 sc_g48; /* ... group +0x48 ^= */
    u16 sc_g4;  /* after the free call the counter ^= */
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log g_log;
static const Case *g_c;
static int g_hook_rec_ok;
static unsigned g_hook_bad;

#define RK(c) do { if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, CP_LABEL " (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

static u32 desc_off(u8 f02) { return DB + 0x100u * (f02 % 4u) + 0x80u; }

static void rec_ram(u8 *rec) { memcpy(rec, ps1ram + REC, REC_LEN); }

static u32 ram16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static u32 ram32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void snap_ram(u32 *s) {
    s[0] = ps1ram[REC + 0xA];
    s[1] = ps1ram[REC + 0xAC];
    s[2] = ram16(G + 4);
    s[3] = ram16(G + 8);
    s[4] = ram16(G);
    s[5] = ram16(G + 0x34);
    s[6] = ram16(G + 0x44);
    s[7] = ram32(G + 0x48);
    s[8] = ram16(REC + 0x56);
    s[9] = ram16(REC + 0x64);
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
    u32 s[NSNAP];
    static u8 rec[REC_LEN];

    snap_ram(s);
    rec_ram(rec);
    ev_add(lg, kind, a, b, c, s, rec, posb);
}
static void ram_st16(u32 off, u32 v) {
    u16 w = (u16)v;

    memcpy(ps1ram + off, &w, 2);
}
static void ram_st32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }

static void h_sound(s16 id, void *pos) {
    ev_ram(&g_log, EV_SOUND, id, (s32)((u8 *)pos - ps1ram) - (s32)REC, 0, (u8 *)pos);
    ram_st16(G, ram16(G) ^ g_c->sc_g0);
    ps1ram[REC + 0xD] ^= g_c->sc_f0d;
}
static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_MOVE, a, b, c, NULL);
}
static s32 h_probe(u8 *rec) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_PROBE, 0, 0, 0, NULL);
    return g_c->probe;
}
static s32 h_height(u8 *rec) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_HEIGHT, 0, 0, 0, NULL);
    ram_st16(REC + 0x2E, ram16(REC + 0x2E) ^ g_c->sc_p2y);
    ram_st16(REC + 0x2C, ram16(REC + 0x2C) ^ g_c->sc_p2x);
    ram_st32(G + 0x48, ram32(G + 0x48) ^ g_c->sc_g48);
    return g_c->height;
}
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    ev_ram(&g_log, EV_TURN, (s32)((u8 *)a - ps1ram) - (s32)REC, (s32)((u8 *)b - ps1ram), (s32)((u32)(u16)base | ((u32)(u16)lim << 16)), NULL);
    ram_st16(REC + 0x56, ram16(REC + 0x56) ^ g_c->sc_f56);
    return g_c->turn;
}
static void h_free(u8 *rec) {
    ev_ram(&g_log, EV_FREE, (s32)(rec - ps1ram) - (s32)REC, 0, 0, NULL);
    ram_st16(G + 4, ram16(G + 4) ^ g_c->sc_g4);
}

static void build(SfImg *m, const Case *c) {
    u32 i;
    u32 base = c->kseg1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
    u32 daddr = desc_off(c->f02) + (u32)((s32)c->g6 * 16 + 0xA);

    sf_reset(m);
    sf_add(m, REC, REC_LEN);
    sf_add(m, DW, DW_LEN);
    sf_add(m, TB, TB_LEN);
    sf_add(m, DB, DB_LEN);
    sf_add(m, PLW, PLW_LEN);
    sf_add(m, O1, O_LEN);
    sf_add(m, O2, O_LEN);
    sf_random(m);
    sf_st32(m, 0x98844u, base + TB);
    for (i = 0; i < 256; i++) {
        sf_st32(m, TB + 4 * i, (c->kseg1 && (i & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + desc_off((u8)i));
    }
    sf_st8(m, REC + 0xA, c->state);
    sf_st8(m, REC + 2, c->f02);
    sf_st8(m, REC + 0xAC, c->fac);
    sf_st8(m, REC + 3, c->f03);
    sf_st8(m, REC + 8, c->f08);
    sf_st8(m, REC + 9, c->f09);
    sf_st8(m, REC + 0xB, c->f0b);
    sf_st8(m, REC + 0xD, c->f0d);
    sf_st16(m, G + 4, c->cnt);
    sf_st16(m, G, c->flags);
    sf_st16(m, G + 6, (u16)c->g6);
    sf_st16(m, G + 8, (u16)c->g8);
    sf_st16(m, G + 0x34, (u16)c->g34);
    sf_st32(m, REC + 0x33C, c->f33c);
    sf_st32(m, G + 0x48, c->g48);
    sf_st16(m, REC + 0x56, c->f56);
    sf_st16(m, REC + 0x64, c->f64);
    for (i = 0; i < 8; i++) {
        sf_st8(m, REC + 0x14 + i, c->pos[i]);
    }
    sf_st16(m, REC + 0x16, (u16)c->pos_y);
    sf_st32(m, REC + 0x20, FIXW);
    sf_st16(m, REC + 0x2E, (u16)c->pos2_y);
    sf_st8(m, daddr, c->dbyte);
    sf_st8(m, daddr - 1, (u8)(c->dbyte ^ 0x55u));
    sf_st8(m, daddr + 1, (u8)(c->dbyte ^ 0xAAu));
    switch (c->ov) {
    case 1: /* the byte read is the state byte +0xA (stored 1 first) */
        sf_st32(m, TB + 4u * c->f02, base + REC - (u32)((s32)c->g6 * 16));
        break;
    case 2: /* +0xAC (stored 2) */
        sf_st32(m, TB + 4u * c->f02, base + REC + 0xAC - 0xA - (u32)((s32)c->g6 * 16));
        break;
    case 3: /* +0x64 (stored 0, a halfword) */
        sf_st32(m, TB + 4u * c->f02, base + REC + 0x64 - 0xA - (u32)((s32)c->g6 * 16));
        break;
    case 4: /* the counter (stored 5, a halfword) */
        sf_st32(m, TB + 4u * c->f02, base + G + 4 - 0xA - (u32)((s32)c->g6 * 16));
        break;
    case 5: /* the table entry is the word +8..+0xB: (0x80 << 24) | (state << 16) | 0x3000, read after the state byte is stored */
        sf_st32(m, 0x98844u, base + REC + 8 - 4u * c->f02);
        sf_st8(m, REC + 8, 0x00);
        sf_st8(m, REC + 9, 0x30);
        sf_st8(m, REC + 0xB, 0x80);
        sf_st8(m, O1 + (u32)((s32)c->g6 * 16 + 0xA), c->dbyte);
        sf_st8(m, O2 + (u32)((s32)c->g6 * 16 + 0xA), (u8)(c->dbyte ^ 0x5Au));
        break;
    default:
        break;
    }
}

static void m_snap(SfImg *m, u32 *s) {
    s[0] = sf_ld8(m, REC + 0xA);
    s[1] = sf_ld8(m, REC + 0xAC);
    s[2] = sf_ld16(m, G + 4);
    s[3] = sf_ld16(m, G + 8);
    s[4] = sf_ld16(m, G);
    s[5] = sf_ld16(m, G + 0x34);
    s[6] = sf_ld16(m, G + 0x44);
    s[7] = sf_ld32(m, G + 0x48);
    s[8] = sf_ld16(m, REC + 0x56);
    s[9] = sf_ld16(m, REC + 0x64);
}
static void m_ev(SfImg *m, Log *lg, int kind, s32 a, s32 b, s32 c) {
    u32 s[NSNAP];
    u8 rec[REC_LEN], posb[8];
    unsigned i;

    m_snap(m, s);
    for (i = 0; i < REC_LEN; i++) {
        rec[i] = sf_ld8(m, REC + i);
    }
    memcpy(posb, rec + 0x14, 8);
    ev_add(lg, kind, a, b, c, s, rec, kind == EV_SOUND ? posb : NULL);
}

/* the byte of the descriptor: D_80098844 -> table[f02] -> descriptor, + g6 * 16 + 0xA, with the KSEG bits dropped */
static u8 m_desc(SfImg *m) {
    u32 tw = sf_ld32(m, 0x98844u) & 0x1FFFFFu;
    u32 dp = sf_ld32(m, tw + 4u * sf_ld8(m, REC + 2)) & 0x1FFFFFu;

    return sf_ld8(m, dp + (u32)((s32)(s16)sf_ld16(m, G + 6) * 16 + (g_wrong == 2 ? 0xB : 0xA)));
}

/* the height block, after the probe: the height call, the stores, the compare and the restore */
static void m_height_block(SfImg *m, Log *lg, const Case *c) {
    s32 y, d;
    u32 i;

    if (g_wrong != 13) {
        sf_st32(m, G + 0x48, (u32)c->probe); /* the probe's result is stored in the delay slot of the height call */
    }
    m_ev(m, lg, EV_HEIGHT, 0, 0, 0);
    sf_st16(m, REC + 0x2E, (u16)(sf_ld16(m, REC + 0x2E) ^ c->sc_p2y));
    sf_st16(m, REC + 0x2C, (u16)(sf_ld16(m, REC + 0x2C) ^ c->sc_p2x));
    sf_st32(m, G + 0x48, sf_ld32(m, G + 0x48) ^ c->sc_g48);
    if (g_wrong == 13) {
        sf_st32(m, G + 0x48, (u32)c->probe);
    }
    sf_st16(m, REC + 0x16, (u16)c->height);
    sf_st32(m, REC + 0x20, (u32)c->height << 16);
    y = (s16)sf_ld16(m, REC + 0x16);
    d = y - (s16)sf_ld16(m, REC + 0x2E);
    if (g_wrong == 14 ? (d >= 0 ? d >= 0x20 : -d >= 0x20) : (d >= 0 ? d >= 0x21 : -d >= 0x21)) {
        u8 t[24];

        sf_st8(m, REC + 9, 8);
        if (g_wrong == 21) {
            sf_st8(m, REC + 0xA, 0);
        } else {
            sf_st16(m, REC + 0xA, 0);
        }
        if (g_wrong != 15) {
            sf_st8(m, REC + 3, (u8)(sf_ld8(m, REC + 3) | 0x40));
        }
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
        if (g_wrong != 16) {
            sf_st16(m, G + 4, 0xFFFF);
        }
    }
    if (sf_ld32(m, G + 0x48) & (g_wrong == 17 ? 0xE00u : 0xF00u)) {
        sf_st16(m, G + 4, 0xFFFF);
    }
}

static void model(SfImg *m, const Case *c, Log *lg) {
    u8 ph;
    s16 cnt;

    lg->n = 0;
    if (g_wrong != 20 && (sf_ld32(m, REC + 0x33C) & 0x02000000u)) {
        sf_st16(m, G + 8, 0);
    }
    ph = sf_ld8(m, REC + 0xA);
    if (ph >= 6) {
        return;
    }
    if (ph == 0) {
        u8 pre = g_wrong == 1 ? m_desc(m) : 0;

        sf_st8(m, REC + 0xA, 1);
        sf_st8(m, REC + 0xAC, 2);
        sf_st16(m, REC + 0x64, 0);
        sf_st16(m, G + 4, 5);
        sf_st16(m, G + 8, g_wrong == 1 ? pre : m_desc(m));
        ph = 1;
    }
    if (ph == 1) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (g_wrong == 3 ? cnt > 0 : cnt >= 0) {
            return;
        }
        sf_st8(m, REC + 0xA, 2);
        sf_st16(m, G + 4, 5);
        ph = 2;
    }
    if (ph == 2) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (g_wrong == 4 ? cnt >= 0 : cnt > 0) {
            return;
        }
        sf_st8(m, REC + 0xA, 3);
        if (g_wrong == 6) {
            sf_st16(m, G + 4, 0x2D); /* the counter stored before the call */
        }
        m_ev(m, lg, EV_SOUND, g_wrong == 5 ? 0xB5 : 0xB4, 0x14, 0);
        sf_st16(m, G, (u16)(sf_ld16(m, G) ^ c->sc_g0));
        sf_st8(m, REC + 0xD, (u8)(sf_ld8(m, REC + 0xD) ^ c->sc_f0d));
        if (sf_ld16(m, G) & 0x20) {
            s32 v = g_wrong == 7 ? (s32)sf_ld8(m, REC + 0xD) : (s32)(s8)sf_ld8(m, REC + 0xD);

            sf_st16(m, G + 4, (u16)v);
            sf_st16(m, G, (u16)(sf_ld16(m, G) & (g_wrong == 8 ? 0xFFFFu : 0xFFDFu)));
        } else {
            sf_st16(m, G + 4, 0x2D);
        }
        return;
    }
    if (ph == 3) {
        cnt = (s16)sf_ld16(m, G + 4);
        if (g_wrong == 9 ? cnt <= 4 : cnt < 4) {
            sf_st8(m, REC + 0xA, 4);
            sf_st16(m, REC + 0x64, g_wrong == 10 ? 0x80 : 0x100);
        }
        ph = 4;
    }
    if (ph == 4) {
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (cnt < 0) {
            sf_st8(m, REC + 0xA, 5);
            sf_st8(m, REC + 0xAC, (u8)(sf_ld8(m, REC + 0xAC) + (g_wrong == 22 ? 0 : 1)));
            sf_st16(m, G + 4, 0xA);
            sf_st16(m, G + 8, 0);
            ph = 5;
        } else {
            u16 b56, l64;
            s32 turn;

            if (sf_ld32(m, REC + 0x33C) & 0x02000000u) {
                sf_st8(m, REC + 9, 6);
                sf_st16(m, REC + 0xA, 0);
                return;
            }
            b56 = sf_ld16(m, REC + 0x56);
            l64 = sf_ld16(m, REC + 0x64);
            m_ev(m, lg, EV_TURN, 0x14, 0xB51C4, (s32)((u32)b56 | ((u32)l64 << 16)));
            sf_st16(m, REC + 0x56, (u16)(sf_ld16(m, REC + 0x56) ^ c->sc_f56));
            turn = c->turn;
            sf_st16(m, G + 0x44, (u16)turn);
            sf_st16(m, REC + 0x56, (u16)(((g_wrong == 11 ? b56 : sf_ld16(m, REC + 0x56)) + (u32)turn) & (g_wrong == 12 ? 0x7FFu : 0xFFFu)));
            m_ev(m, lg, EV_MOVE, 0x300, 0, 0);
            m_ev(m, lg, EV_PROBE, 0, 0, 0);
            m_height_block(m, lg, c);
            return;
        }
    }
    if (ph == 5) {
        if (sf_ld8(m, REC + 3) & (g_wrong == 18 ? 0x10 : 0x20)) {
            m_ev(m, lg, EV_FREE, 0, 0, 0);
            sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) ^ c->sc_g4));
        }
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if (cnt < 0) {
            sf_st16(m, G + 0x34, g_wrong == 19 ? 0x1F : 0x1E);
            sf_st16(m, G, (u16)(sf_ld16(m, G) | 1));
        }
    }
}

typedef struct {
    const char *name;
    Case c;
    /* the literal result: the fields and the event list written down by hand */
    u8 state, fac, f09, f0b, f03;
    u16 cnt, flags, f56, f64;
    s16 g8, g34, g44, pos_y;
    u32 fix_y, g48;
    int restored; /* the 8 + 16 bytes were copied from the second copy */
    unsigned nev;
    int kind[5];
    s32 arg[5];
    u32 snap_state[5]; /* the state byte at the event */
    u32 snap_cnt[5];   /* the counter at the event */
} Row;

/* the defaults of a row; the arguments override them (a later designator wins) */
#define CS(...) {.f02 = 3, .fac = 7, .f03 = 0, .f08 = 0x22, .f09 = 0x11, .f0b = 0x33, .f0d = 5, .g8 = 0x1234, .g34 = 0x2345, .f56 = 0x0FF0, .f64 = 0x0456, .dbyte = 0x9C, \
                 .pos = {0xA1, 0xA2, 0, 0, 0xA5, 0xA6, 0xA7, 0xA8}, __VA_ARGS__}
/* a row's expected fields that stay the case's own: the macro states them in the row (state, fac, f09, f0b, f03, cnt, flags, f56, f64, g8, g34, g44, pos_y, fix_y, g48, restored) */
#define NOEV 0, {0}, {0}, {0}, {0}

static const Row rows[] = {
    {"state 0: the descriptor byte, then block 1 counts 5 to 4", CS(.state = 0, .cnt = 0x7777, .g6 = 1, .flags = 0x20), 1, 2, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0, 0x9C, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 0, the group word bit 25: +8 cleared, then loaded from the descriptor", CS(.state = 0, .cnt = 0x7777, .g6 = 0, .f33c = 0x02000000, .flags = 0x20), 1, 2, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0, 0x9C, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 1 with the group word bit 25: +8 cleared, counter 3 -> 2", CS(.state = 1, .cnt = 3, .f33c = 0x02000000, .flags = 0x20), 1, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 1, counter 3: 2, leaves", CS(.state = 1, .cnt = 3, .flags = 0x20), 1, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 1, counter 1: reaches 0, still leaves", CS(.state = 1, .cnt = 1, .flags = 0x20), 1, 7, 0x11, 0x33, 0, 0, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 1, counter 0: state 2, counter 5, block 2 counts it to 4", CS(.state = 1, .cnt = 0, .flags = 0x20), 2, 7, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 2, counter 2: 1 > 0, leaves", CS(.state = 2, .cnt = 2, .flags = 0x20), 2, 7, 0x11, 0x33, 0, 1, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 2, counter 1: state 3, the sound, flag 0x20 set: counter = the signed byte +0xD, flag cleared", CS(.state = 2, .cnt = 1, .flags = 0x23, .f0d = 0xF0), 3, 7, 0x11, 0x33, 0, 0xFFF0, 0x03, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, 1,
     {EV_SOUND}, {0xB4}, {3}, {0}},
    {"state 2, counter 0 (-1 <= 0): the sound, flag 0x20 clear: counter 0x2D, flags unchanged", CS(.state = 2, .cnt = 0, .flags = 0x1D, .f0d = 0xF0), 3, 7, 0x11, 0x33, 0, 0x2D, 0x1D, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, 1,
     {EV_SOUND}, {0xB4}, {3}, {0xFFFF}},
    {"state 2, counter 1, flags 0x20 and +0xD = 0x7F: counter 0x7F", CS(.state = 2, .cnt = 1, .flags = 0x20, .f0d = 0x7F), 3, 7, 0x11, 0x33, 0, 0x7F, 0, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, 1,
     {EV_SOUND}, {0xB4}, {3}, {0}},
    {"state 3, counter 3 (< 4): state 4, +0x64 = 0x100; block 4: counter 2, the turn/move/probe/height path, no restore", CS(.state = 3, .cnt = 3, .flags = 0x20, .turn = 0x20, .probe = 0x0F, .height = 100, .pos_y = 7, .pos2_y = 100),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0010, 0x0100, 0x1234, 0x2345, 0x20, 100, 100u << 16, 0x0F, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 3, counter 4 (>= 4): state kept, +0x64 kept; counter 3", CS(.state = 3, .cnt = 4, .flags = 0x20, .turn = -0x10, .probe = 0, .height = 50, .pos_y = 7, .pos2_y = 50),
     3, 7, 0x11, 0x33, 0, 3, 0x20, 0x0FE0, 0x0456, 0x1234, 0x2345, 0xFFF0, 50, 50u << 16, 0, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {3, 3, 3, 3}, {3, 3, 3, 3}},
    {"state 4, counter 1: the group word bit 25: +9 = 6, the halfword +0xA = 0, no event", CS(.state = 4, .cnt = 1, .flags = 0x20, .f33c = 0x02000000), 0, 7, 6, 0, 0, 0, 0x20, 0x0FF0, 0x0456, 0, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 4, counter 0: state 5, +0xAC + 1, counter 0xA, +8 = 0; block 5: no free, counter 9", CS(.state = 4, .cnt = 0, .flags = 0x20, .f33c = 0x02000000), 5, 8, 0x11, 0x33, 0, 9, 0x20, 0x0FF0, 0x0456, 0, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 4, counter 0, byte +3 = 0x20: the free call, then counter 9", CS(.state = 4, .cnt = 0, .f03 = 0x20, .flags = 0x20), 5, 8, 0x11, 0x33, 0x20, 9, 0x20, 0x0FF0, 0x0456, 0, 0x2345, 0, 0, 0, 0, 0, 1, {EV_FREE}, {0}, {5}, {0xA}},
    {"state 5, counter 0: counter -1: +0x34 = 0x1E, flag 1", CS(.state = 5, .cnt = 0, .flags = 0x20), 5, 7, 0x11, 0x33, 0, 0xFFFF, 0x21, 0x0FF0, 0x0456, 0x1234, 0x1E, 0, 0, 0, 0, 0, NOEV},
    {"state 5, counter 5: 4, nothing else", CS(.state = 5, .cnt = 5, .flags = 0x20), 5, 7, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 4, counter 3: a negative height (-100): the word +0x20 is its low 16 bits shifted up (0xFF9C0000)", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = -100, .pos_y = 0, .pos2_y = -100),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, -100, 0xFF9C0000u, 1, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: a height with a high word (0x12345678): +0x16 and the word +0x20 keep the low halfword (0x5678, 0x56780000)", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 0x12345678, .pos_y = 0, .pos2_y = 0x5678),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0x5678, 0x56780000u, 1, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: the height 0x20 below +0x2E: no restore", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 100, .pos_y = 0, .pos2_y = 132),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 100, 100u << 16, 1, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: 0x21 below: restore, counter -1", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 100, .pos_y = 0, .pos2_y = 133),
     0, 7, 8, 0, 0x40, 0xFFFF, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 133, 0, 1, 1, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: 0x20 above: no restore", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 200, .pos_y = 0, .pos2_y = 168),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 200, 200u << 16, 1, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: 0x21 above: restore", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 200, .pos_y = 0, .pos2_y = 167),
     0, 7, 8, 0, 0x40, 0xFFFF, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 167, 0, 1, 1, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3, the probe's result has bit 0x100: counter -1 after the height block", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 0x100, .height = 10, .pos_y = 0, .pos2_y = 10),
     4, 7, 0x11, 0x33, 0, 0xFFFF, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 10, 10u << 16, 0x100, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3, the probe's result 0xFF: no bit 0xF00", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 0xFF, .height = 10, .pos_y = 0, .pos2_y = 10),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 10, 10u << 16, 0xFF, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: +0x56 is changed by the turn call: the sum uses the reloaded value", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0x20, .probe = 1, .height = 10, .pos_y = 0, .pos2_y = 10, .sc_f56 = 0x0101),
     4, 7, 0x11, 0x33, 0, 2, 0x20, 0x0F11, 0x0456, 0x1234, 0x2345, 0x20, 10, 10u << 16, 1, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: the height call changes the group +0x48 (bit 0x200 set after it): counter -1", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 10, .pos_y = 0, .pos2_y = 10, .sc_g48 = 0x200),
     4, 7, 0x11, 0x33, 0, 0xFFFF, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 10, 10u << 16, 0x201, 0, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 4, counter 3: the height call changes +0x2E (the difference is read after it): restore", CS(.state = 4, .cnt = 3, .flags = 0x20, .turn = 0, .probe = 1, .height = 100, .pos_y = 0, .pos2_y = 100, .sc_p2y = 0x0100, .sc_p2x = 0x0203),
     0, 7, 8, 0, 0x40, 0xFFFF, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 1, 1, 4, {EV_TURN, EV_MOVE, EV_PROBE, EV_HEIGHT}, {0x14, 0x300, 0, 0}, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {"state 6: nothing", CS(.state = 6, .cnt = 3, .flags = 0x20), 6, 7, 0x11, 0x33, 0, 3, 0x20, 0x0FF0, 0x0456, 0x1234, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"state 0xFF with the group word bit 25: only +8 is cleared", CS(.state = 0xFF, .cnt = 3, .flags = 0x20, .f33c = 0x02000000), 0xFF, 7, 0x11, 0x33, 0, 3, 0x20, 0x0FF0, 0x0456, 0, 0x2345, 0, 0, 0, 0, 0, NOEV},
    /* the placements: the descriptor byte on a byte the block has just stored (state 0, g6 = 1, so the table slot is REC - 16 + 0xA ...) */
    {"placement: the descriptor byte is the state byte (stored 1)", CS(.state = 0, .cnt = 0x7777, .g6 = 1, .flags = 0x20, .ov = 1), 1, 2, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0, 1, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"placement: the descriptor byte is +0xAC (stored 2)", CS(.state = 0, .cnt = 0x7777, .g6 = -2, .flags = 0x20, .ov = 2), 1, 2, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0, 2, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"placement: the descriptor byte is the low byte of +0x64 (stored 0)", CS(.state = 0, .cnt = 0x7777, .g6 = 2, .flags = 0x20, .ov = 3, .f64 = 0x77AB), 1, 2, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0, 0, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"placement: the descriptor byte is the low byte of the counter (stored 5)", CS(.state = 0, .cnt = 0x77AB, .g6 = 0, .flags = 0x20, .ov = 4), 1, 2, 0x11, 0x33, 0, 4, 0x20, 0x0FF0, 0, 5, 0x2345, 0, 0, 0, 0, 0, NOEV},
    {"placement: the table entry is the word +8..+0xB, read with the state byte stored", CS(.state = 0, .cnt = 0x7777, .g6 = 1, .f02 = 0, .flags = 0x20, .ov = 5, .dbyte = 0xC3), 1, 2, 0x30, 0x80, 0, 4, 0x20, 0x0FF0, 0, 0xC3, 0x2345, 0, 0, 0, 0, 0, NOEV},
};

/* how many literal rows the image `m` (a model's) and its events `lg` differ from; `pre` is the case's pre-image (the restored words come from it) */
static unsigned check_row(const Row *r, SfImg *m, SfImg *pre, const Log *lg, const char *what) {
    unsigned before = fx_fail, i;

    RK(sf_ld8(m, REC + 0xA) == r->state);
    RK(sf_ld8(m, REC + 0xAC) == r->fac);
    RK(sf_ld8(m, REC + 9) == r->f09);
    RK(sf_ld8(m, REC + 0xB) == r->f0b);
    RK(sf_ld8(m, REC + 3) == r->f03);
    RK(sf_ld16(m, G + 4) == r->cnt);
    RK(sf_ld16(m, G) == r->flags);
    RK(sf_ld16(m, REC + 0x56) == r->f56);
    RK(sf_ld16(m, REC + 0x64) == r->f64);
    RK(sf_ld16(m, G + 8) == (u16)r->g8);
    RK(sf_ld16(m, G + 0x34) == (u16)r->g34);
    {
        int turned = 0;

        for (i = 0; i < r->nev; i++) {
            turned |= r->kind[i] == EV_TURN;
        }
        RK(sf_ld16(m, G + 0x44) == (turned ? (u16)r->g44 : sf_ld16(pre, G + 0x44))); /* only the turn path stores it */
    }
    if (r->nev != 0 && r->kind[r->nev - 1] == EV_HEIGHT) {
        RK(sf_ld32(m, G + 0x48) == r->g48 || r->restored);
        if (r->restored) {
            u8 src[8];

            for (i = 0; i < 8; i++) {
                src[i] = sf_ld8(pre, REC + 0x2C + i);
            }
            src[0] ^= (u8)r->c.sc_p2x; /* the height call's scribbles are in the copied bytes */
            src[1] ^= (u8)(r->c.sc_p2x >> 8);
            src[2] ^= (u8)r->c.sc_p2y;
            src[3] ^= (u8)(r->c.sc_p2y >> 8);
            RK(sf_ld16(m, REC + 0x16) == (u16)(src[2] | ((u32)src[3] << 8)));
            for (i = 0; i < 8; i++) {
                RK(sf_ld8(m, REC + 0x14 + i) == src[i]);
            }
            for (i = 0; i < 16; i++) {
                RK(sf_ld8(m, REC + 0x1C + i) == sf_ld8(pre, REC + 0x34 + i));
            }
        } else {
            RK(sf_ld16(m, REC + 0x16) == (u16)r->pos_y);
            RK(sf_ld32(m, REC + 0x20) == r->fix_y);
        }
    }
    RK(lg->n == r->nev);
    for (i = 0; i < r->nev && i < lg->n; i++) {
        RK(lg->e[i].kind == r->kind[i]);
        RK(lg->e[i].a == r->arg[i]);
        RK(lg->e[i].snap[0] == r->snap_state[i]);
        RK(lg->e[i].snap[2] == r->snap_cnt[i]);
        if (r->kind[i] == EV_TURN) {
            RK(lg->e[i].b == 0xB51C4);
            RK(lg->e[i].c == (s32)((u32)r->c.f56 | ((u32)(r->c.state == 3 && (s16)r->c.cnt < 4 ? 0x100u : r->c.f64) << 16)));
        }
        if (r->kind[i] == EV_HEIGHT) {
            RK(lg->e[i].snap[7] == (u32)r->c.probe); /* the probe's result is in the group +0x48 before the height call */
            RK(lg->e[i].snap[6] == (u16)r->c.turn);  /* ... and the turn in +0x44 */
        }
        if (r->kind[i] == EV_PROBE) {
            RK(lg->e[i].snap[7] == sf_ld32(pre, G + 0x48)); /* not stored yet */
        }
        if (r->kind[i] == EV_SOUND) {
            const u8 exp[8] = {0xA1, 0xA2, (u8)r->c.pos_y, (u8)((u16)r->c.pos_y >> 8), 0xA5, 0xA6, 0xA7, 0xA8};

            RK(memcmp(lg->e[i].posb, exp, 8) == 0);
            RK(lg->e[i].snap[3] == (u16)(r->c.f33c & 0x02000000u ? 0 : r->c.g8) && lg->e[i].snap[4] == r->c.flags); /* the flags and +8 as they were: the scribble comes after the call */
        }
    }
    return fx_fail - before;
}

static unsigned c_paths[16];
enum { P_GE6, P_S0, P_S1, P_S2, P_S3, P_S4, P_S5, P_HEIGHT, P_RESTORE, P_FREE, P_SOUND, P_STOP, P_OV, P_G48, P_N };

static unsigned g_ov_used[6];

static void run_case(const Case *c, const char *what) {
    SfImg pre, want, mdl;
    Log mlog;
    u32 d;

    build(&pre, c);
    want = pre;
    g_wrong = 0;
    g_c = c;
    model(&want, c, &mlog);
    sf_to_ram(&pre);
    g_log.n = 0;
    g_hook_rec_ok = 1;
    CP_TARGET((StgRec *)(ps1ram + REC));
    mdl = want;
    d = sf_diff(&mdl);
    if (d != 0) {
        fprintf(stderr, CP_LABEL ": %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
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
    if (c->state >= 6) {
        c_paths[P_GE6]++;
    } else {
        c_paths[P_S0 + c->state]++;
    }
    if (mlog.n > 1 && mlog.e[mlog.n - 1].kind == EV_HEIGHT) {
        c_paths[P_HEIGHT]++;
        if (sf_ld8(&mdl, REC + 9) == 8) {
            c_paths[P_RESTORE]++;
        }
        if (sf_ld32(&mdl, G + 0x48) & 0xF00) {
            c_paths[P_G48]++;
        }
    }
    {
        unsigned i;

        for (i = 0; i < mlog.n; i++) {
            c_paths[mlog.e[i].kind == EV_FREE ? P_FREE : mlog.e[i].kind == EV_SOUND ? P_SOUND : P_N - 1] += mlog.e[i].kind == EV_FREE || mlog.e[i].kind == EV_SOUND;
        }
    }
    if ((c->f33c & 0x02000000u) && c->state == 4 && mlog.n == 0) {
        c_paths[P_STOP]++;
    }
    if (c->ov != 0 && c->state == 0) {
        c_paths[P_OV]++;
        g_ov_used[c->ov]++;
    }
}

void CP_TEST(void) {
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
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Pool_defer_class20_free = h_free;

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
    for (w = 1; w <= 22; w++) {
        flawed = 0;
        for (i = 0; i < nrows; i++) {
            SfImg pre, m;
            Log lg;
            const char *what = rows[i].name;

            build(&pre, &rows[i].c);
            m = pre;
            g_wrong = (int)w;
            sf_quiet = 1;
            model(&m, &rows[i].c, &lg);
            sf_quiet = 0;
            if (check_row(&rows[i], &m, &pre, &lg, what) != 0) {
                flawed++;
            }
        }
        g_wrong = 0;
        if (flawed == 0) {
            fprintf(stderr, CP_LABEL ": flawed model %u was not rejected by any literal row\n", w);
        }
        FT_CHECK(flawed > 0);
    }
    fx_fail = 0;
    sf_oob = 0;

    /* (4) seeded random cases */
    memset(&c, 0, sizeof(c));
    for (i = 0; i < 4000; i++) {
        static const u16 cnts[] = {0, 1, 2, 3, 4, 5, 6, 0xA, 0x2D, 0x7FFF, 0x8000, 0x8001, 0xFFFF};
        static const u32 probes[] = {0, 1, 0xFF, 0x100, 0x200, 0x400, 0x800, 0xF00, 0x1000, 0xFFFFFFFFu, 0xA0000100u};

        c.state = (u8)(sf_rng() % 8u == 0 ? sf_rng() : sf_rng() % 6u);
        c.cnt = sf_rng() % 3u ? cnts[sf_rng() % 13u] : (u16)sf_rng();
        c.f02 = (u8)sf_rng();
        c.fac = (u8)sf_rng();
        c.f03 = (u8)sf_rng();
        c.f08 = (u8)sf_rng();
        c.f09 = (u8)sf_rng();
        c.f0b = (u8)sf_rng();
        c.f0d = (u8)sf_rng();
        c.flags = (u16)sf_rng();
        c.g6 = (s16)(sf_rng() % 8u) - 3;
        c.g8 = (s16)sf_rng();
        c.g34 = (s16)sf_rng();
        c.f33c = sf_rng() % 4u == 0 ? 0x02000000u | (u32)sf_rng() : (u32)sf_rng() & ~0x02000000u;
        c.g48 = sf_rng();
        c.f56 = (u16)sf_rng();
        c.f64 = (u16)sf_rng();
        c.pos_y = (s16)sf_rng();
        for (w = 0; w < 8; w++) {
            c.pos[w] = (u8)sf_rng();
        }
        c.height = sf_rng() % 3u ? (s32)(c.pos_y + (s32)(sf_rng() % 100u) - 50) : (s32)sf_rng();
        c.pos2_y = sf_rng() % 4u ? (s16)(c.height + (s32)(sf_rng() % 100u) - 50) : (s16)sf_rng();
        c.turn = sf_rng() % 4u ? (s32)(s16)sf_rng() : (s32)sf_rng();
        c.probe = (s32)(sf_rng() % 2u ? probes[sf_rng() % 11u] : sf_rng());
        c.kseg1 = (int)(sf_rng() & 1u);
        c.dbyte = (u8)sf_rng();
        c.ov = 0;
        if (c.state == 0 && sf_rng() % 3u == 0) {
            c.ov = 1 + (int)(sf_rng() % 5u);
            if (c.ov == 5) {
                c.g6 = (s16)(sf_rng() & 1u);
                c.f02 = (u8)(sf_rng() % 3u);
            }
        }
        if (sf_rng() % 2u) {
            c.sc_g0 = (u16)sf_rng();
            c.sc_f0d = (u8)sf_rng();
            c.sc_f56 = (u16)sf_rng();
            c.sc_p2y = (u16)sf_rng();
            c.sc_p2x = (u16)sf_rng();
            c.sc_g48 = sf_rng();
            c.sc_g4 = (u16)sf_rng();
        } else {
            c.sc_g0 = 0;
            c.sc_f0d = 0;
            c.sc_f56 = c.sc_p2y = c.sc_p2x = c.sc_g4 = 0;
            c.sc_g48 = 0;
        }
        run_case(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, CP_LABEL ": state>=6 %u, 0..5: %u %u %u %u %u %u, height block %u, restore %u, free %u, sound %u, stop %u, placements %u (%u %u %u %u %u), g48 %u\n", c_paths[P_GE6], c_paths[P_S0],
                c_paths[P_S1], c_paths[P_S2], c_paths[P_S3], c_paths[P_S4], c_paths[P_S5], c_paths[P_HEIGHT], c_paths[P_RESTORE], c_paths[P_FREE], c_paths[P_SOUND], c_paths[P_STOP], c_paths[P_OV], g_ov_used[1],
                g_ov_used[2], g_ov_used[3], g_ov_used[4], g_ov_used[5], c_paths[P_G48]);
    }
    FT_CHECK(c_paths[P_GE6] > 20 && c_paths[P_S0] > 100 && c_paths[P_S1] > 100 && c_paths[P_S2] > 100 && c_paths[P_S3] > 100 && c_paths[P_S4] > 100 && c_paths[P_S5] > 100);
    FT_CHECK(c_paths[P_HEIGHT] > 500 && c_paths[P_RESTORE] > 50 && c_paths[P_FREE] > 30 && c_paths[P_SOUND] > 100 && c_paths[P_STOP] > 10 && c_paths[P_G48] > 50);
    FT_CHECK(g_ov_used[1] > 20 && g_ov_used[2] > 20 && g_ov_used[3] > 20 && g_ov_used[4] > 20 && g_ov_used[5] > 20);
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Pool_defer_class20_free = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
