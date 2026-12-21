/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, event ids, flag masks and the expected values derived by hand from the asm. */
/* Equivalence test of `Stg_bounce_update` of the st00 overlay (MATCHING since stagebig1; the four copies in st09, st14, st1a and st1d share the body) (src/ovl/st00/charging_actors.c; the C symbol of the PC build is st00__Stg_bounce_update): a state handler of an
 * actor slot whose group sits at record +0x328 (a moving object that bounces off walls: the speeds +0x44 / +0x48 change sign by the hit mask). The expectation comes from the original
 * asm, read instruction by instruction (Stg_bounce_update.s of the matching build's split):
 *
 *   - first, when the group word +0x14 (record +0x33C) has bit 25, the halfword +8 (record +0x330) is cleared; the state byte (+0xA) is 0, 1 or 2 (compares with 1, then with 2 and with 0) and
 *     anything else leaves at once;
 *   - state 0 sets +0xA = 1 and +0xAC = 4, calls rsin(+0x56): +0x44 = (-rsin) >> 7 (a logical shift of the negated 32-bit value, the low 16 bits stored), +0x46 = 0x20 and +0x4E = 0x10 (both stored
 *     in the delay slots around the calls), rcos(+0x56): +0x48 = (-rcos) >> 7; +0x32C = 0x73; then the byte at (the word at D_80098844)[byte +2] + (signed halfword +0x32E) * 16 + 0xA is loaded (lbu),
 *     the halfword +0x328 is stored with bit 3 cleared, and last +0x330 = the byte; then state 1's block;
 *   - state 1: when the signed byte +0xA6 is 1, Sound_queue_command_at(0xB5, record + 0x14); the counter (group +4, record +0x32C) counts down (lhu, -1, sh) and is tested as a signed halfword: below 0 or bit 25 of the
 *     group word +0x14 gives group +8 = 0, state 2, counter 2 and then state 2's block; else the signed halfword +0x6E at most 0 sets bit 0 of the group flags (+0x328) and leaves; else a counter below
 *     0x64 (signed) moves the record: +0x1C += +0x44 << 16 (stored before the call), Record_height_probe(record) answers a height h; with the halfword +0x16 (y, sign-extended, loaded before the call) not equal to h
 *     (all 32 bits) +0x20 += +0x46 << 16 and +0x46 = +0x46 + +0x4E (16 bits), else +0x46 = 0x20; +0x24 += +0x48 << 16; Math_round_fixed_to_s16(record + 0x1C, record + 0x14). Then Contact_move_actor(record) answers the hit
 *     mask, stored to the group word +0x48 (record +0x370) in the delay slot after the call; 0 leaves; a mask with a bit of 0xF00 calls Sound_queue_command_at(0xDE, record + 0x14); the group word +0x48 is reloaded
 *     (the call may have changed it): bit 8 gives +0x44 = -|+0x44|, else bit 9 gives +0x44 = |+0x44|; the word is reloaded again: bit 10 gives +0x48 = -|+0x48| and leaves, else bit 11 gives +0x48 = |+0x48|;
 *   - state 2: the counter counts down; negative (signed) gives +0x6E = 0, the group +0x38 = 0 and the group flags |= 0x41.
 *
 * The callees are recording doubles (wraps.h): Sound_queue_command_at, Record_height_probe and Contact_move_actor by their own hooks and Math_round_fixed_to_s16 by the generic one (FTG_30150); each call is logged with the arguments and
 * the whole record as it is at the call, so a store moved across a call shows. rsin and rcos run for real (the model calls them too, with the same argument).
 *
 * Expectations. (1) The literal rows: the fields and the events written down by hand from the list above (`rows`), every other byte of the record and of the windows unchanged, and a few bytes of the record
 * as an event finds them. (2) `model()`, the asm above over an image of the windows (the record 0x400 bytes, the table word D_80098844, the table of descriptor addresses and the descriptors) with the
 * events recorded from the image at the call: model == literal rows, and C == model on the whole image (all of ps1ram and the scratchpad, sf_diff: a collateral store shows) and on the event list. The
 * scratchpad is filled with a pattern before the snapshot, and a control runs the C with a hook that writes one scratchpad byte: the compare must fail at that byte. The
 * model-only controls (`g_wrong` 1..32, each rejected by a literal row), among them the descriptor byte read after a store that overlaps it. (3) Seeded random cases with the paths counted: every state
 * byte, both signs of the counter, the hit masks with each bit and the pairs, heights beyond a halfword, the descriptor table in KSEG0 and KSEG1, the descriptor byte overlapping three record fields. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

/* the rows override single fields of the BASE initializer on purpose */
#pragma GCC diagnostic ignored "-Woverride-init"

/* the shared declaration of the handler (include/ovl/st00_handlers.h), under the PC build's overlay prefix */
#define Stg_bounce_update st00__Stg_bounce_update
#include "ovl/st00_handlers.h"
#undef Stg_bounce_update

_Static_assert(FT_SAME_TYPE(st00__Stg_bounce_update, StgFn), "Stg_bounce_update is a stage-object handler (StgFn)");
/* the same function in four more overlays (identical asm under masking of the relocations, no unit-specific symbol): the test runs each */
void st09__Stg_bounce_update(StgRec *);
void st14__Stg_bounce_update(StgRec *);
void st1a__Stg_bounce_update(StgRec *);
void st1d__Stg_bounce_update(StgRec *);
static StgFn *g_fn; /* the unit under test */
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled (round(4096 * sin), the library's rule) */

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define G (REC + 0x328u) /* the group */
#define DW 0x00098840u   /* the window around D_80098844 (0x98844) */
#define DW_LEN 0x10u
#define TB 0x00181000u /* the table of descriptor addresses: 256 words */
#define TB_LEN 0x400u
#define DB 0x00182000u /* the descriptors: four of 0x100 bytes, a base 0x80 into each */
#define DB_LEN 0x400u

enum { EV_SOUND = 1, EV_PROBE, EV_HEIGHT, EV_MOVE };

typedef struct {
    int kind;
    s32 a, b;
    u32 snap[6]; /* state, fAC, counter, group +8, group flags, group +0x48 */
    u8 rec[REC_LEN]; /* the whole record at the call: every byte a callee may read through the pointer it gets */
    u8 posb[8];      /* Sound_queue_command_at's call: the eight bytes at the position pointer it was given */
} Ev;
#define MAXEV 8

typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    u8 state, f02, fac, fa6;
    u16 cnt, flags;
    s16 g6, g8, g38;
    s16 f56, f6e, pos_y, f44, f46, f48, f4e;
    u32 w14, w1c, w20, w24, g48;
    s32 height, hit;
    u32 snd_xor; /* what the sound hook xors into the group word +0x48 after logging a 0xDE call */
    int kseg1;   /* the word D_80098844 and the table entries address KSEG1 */
    u8 dbyte;    /* the descriptor byte the case reads */
    int alias;   /* 0 the descriptor is separate; 1 its byte is the low byte of the group flags; 2 the low byte of +0x32C; 3 the low byte of +0x48 */
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log g_log;
static const Case *g_case;
static int g_hook_rec_ok;
static int g_inject_sp; /* the control: the sound hook writes one byte of the scratchpad during the C run */
#define INJECT_SP 0x123u
static unsigned g_hook_bad;

#define RK(c) do { if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "st00 Stg_bounce_update (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

static u32 desc_off(u8 f02) { return DB + 0x100u * (f02 % 4u) + 0x80u; }

/* where the descriptor byte of a case sits: the separate descriptor, or one of the three record bytes the function stores before or after it reads */
static u32 alias_at(int alias) { return alias == 1 ? G : alias == 2 ? REC + 0x32Cu : REC + 0x48u; }
static u32 byte_addr(const Case *c) {
    return c->alias == 0 ? desc_off(c->f02) + (u32)((s32)c->g6 * 16 + 0xA) : alias_at(c->alias);
}

static void rec_ram(u8 *rec) { memcpy(rec, ps1ram + REC, REC_LEN); }

static void snap_ram(u32 *s) {
    s[0] = ps1ram[REC + 0xA];
    s[1] = ps1ram[REC + 0xAC];
    s[2] = 0;
    memcpy(&s[2], ps1ram + G + 4, 2);
    s[3] = 0;
    memcpy(&s[3], ps1ram + G + 8, 2);
    s[4] = 0;
    memcpy(&s[4], ps1ram + G, 2);
    memcpy(&s[5], ps1ram + G + 0x48, 4);
}

static void ev_add(Log *lg, int kind, s32 a, s32 b, const u32 *snap, const u8 *rec, const u8 *posb) {
    Ev *e;

    if (lg->n >= MAXEV) {
        g_hook_bad++;
        return;
    }
    e = &lg->e[lg->n++];
    e->kind = kind;
    e->a = a;
    e->b = b;
    memcpy(e->snap, snap, sizeof(e->snap));
    memcpy(e->rec, rec, REC_LEN);
    if (posb != NULL) {
        memcpy(e->posb, posb, 8);
    } else {
        memset(e->posb, 0, 8);
    }
}
/* the event of a double: the state and the whole record as they are in ps1ram at the call */
static void ev_ram(Log *lg, int kind, s32 a, s32 b, const u8 *posb) {
    u32 s[6];
    static u8 rec[REC_LEN];

    snap_ram(s);
    rec_ram(rec);
    ev_add(lg, kind, a, b, s, rec, posb);
}

static void h_sound(s16 id, void *pos) {
    ev_ram(&g_log, EV_SOUND, id, (s32)((u8 *)pos - ps1ram) - (s32)REC, (u8 *)pos);
    if (g_inject_sp) {
        g_scratch[INJECT_SP] ^= 0x5Au;
    }
    if (id == 0xDE) {
        u32 w;

        memcpy(&w, ps1ram + G + 0x48, 4);
        w ^= g_case->snd_xor;
        memcpy(ps1ram + G + 0x48, &w, 4);
    }
}
static s32 h_probe(u8 *rec) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_PROBE, 0, 0, NULL);
    return g_case->hit;
}
static s32 h_height(u8 *rec) {
    g_hook_rec_ok &= rec == ps1ram + REC;
    ev_ram(&g_log, EV_HEIGHT, 0, 0, NULL);
    return g_case->height;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind != FTG_30150) {
        g_hook_bad++;
        return 0;
    }
    ev_ram(&g_log, EV_MOVE, (s32)((u8 *)(intptr_t)a - ps1ram) - (s32)REC, (s32)((u8 *)(intptr_t)b - ps1ram) - (s32)REC, NULL);
    return 0;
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
    if (c->alias != 0) {
        /* the entry of this case addresses a base from which the byte lands in the record: the base itself is outside every window (only the final address is read) */
        sf_st32(m, TB + 4 * c->f02, (c->kseg1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + alias_at(c->alias) - (u32)((s32)c->g6 * 16 + 0xA));
    }
    sf_st8(m, REC + 0xA, c->state);
    sf_st8(m, REC + 2, c->f02);
    sf_st8(m, REC + 0xAC, c->fac);
    sf_st8(m, REC + 0xA6, c->fa6);
    sf_st16(m, G + 4, c->cnt);
    sf_st16(m, G, c->flags);
    sf_st16(m, G + 6, (u16)c->g6);
    sf_st16(m, G + 8, (u16)c->g8);
    sf_st32(m, G + 0x14, c->w14);
    sf_st16(m, G + 0x38, (u16)c->g38);
    sf_st32(m, G + 0x48, c->g48);
    sf_st16(m, REC + 0x56, (u16)c->f56);
    sf_st16(m, REC + 0x6E, (u16)c->f6e);
    sf_st16(m, REC + 0x16, (u16)c->pos_y);
    sf_st16(m, REC + 0x44, (u16)c->f44);
    sf_st16(m, REC + 0x46, (u16)c->f46);
    sf_st16(m, REC + 0x48, (u16)c->f48);
    sf_st16(m, REC + 0x4E, (u16)c->f4e);
    sf_st32(m, REC + 0x1C, c->w1c);
    sf_st32(m, REC + 0x20, c->w20);
    sf_st32(m, REC + 0x24, c->w24);
    if (c->alias == 0) {
        sf_st8(m, byte_addr(c) - 1u, (u8)(c->dbyte ^ 0x55u));
        sf_st8(m, byte_addr(c) + 1u, (u8)(c->dbyte ^ 0xAAu));
    }
    sf_st8(m, byte_addr(c), c->dbyte);
}

static void m_snap(SfImg *m, u32 *s) {
    s[0] = sf_ld8(m, REC + 0xA);
    s[1] = sf_ld8(m, REC + 0xAC);
    s[2] = sf_ld16(m, G + 4);
    s[3] = sf_ld16(m, G + 8);
    s[4] = sf_ld16(m, G);
    s[5] = sf_ld32(m, G + 0x48);
}
static void m_ev(SfImg *m, Log *lg, int kind, s32 a, s32 b) {
    u32 s[6];
    u8 rec[REC_LEN], posb[8];
    unsigned i;

    m_snap(m, s);
    for (i = 0; i < REC_LEN; i++) {
        rec[i] = sf_ld8(m, REC + i);
    }
    memcpy(posb, rec + 0x14, 8);
    ev_add(lg, kind, a, b, s, rec, kind == EV_SOUND ? posb : NULL);
}

static s32 absv(s32 v) { return v < 0 ? -v : v; }

static void model(SfImg *m, const Case *c, Log *lg) {
    u8 ph = 0;
    s32 cnt, y, h, d44;
    u32 hit, w;

    lg->n = 0;
    if ((sf_ld32(m, G + 0x14) & (g_wrong == 1 ? 0x01000000u : 0x02000000u)) != 0) {
        sf_st16(m, G + 8, 0);
    }
    ph = sf_ld8(m, REC + 0xA);
    if (ph > 2) {
        return;
    }
    if (ph == 0) {
        s32 sn, cs;
        u32 tw, dp;
        u8 b = 0;
        u32 baddr;

        sf_st8(m, REC + 0xA, 1);
        sf_st8(m, REC + 0xAC, 4);
        sn = rsin((s16)sf_ld16(m, REC + 0x56));
        sf_st16(m, REC + 0x44, (u16)((g_wrong == 2 ? (u32)sn : (u32)-sn) >> 7));
        sf_st16(m, REC + 0x46, 0x20);
        sf_st16(m, REC + 0x4E, g_wrong == 32 ? 0x20 : 0x10);
        cs = rcos((s16)sf_ld16(m, REC + 0x56));
        if (g_wrong == 22) {
            b = sf_ld8(m, byte_addr(c)); /* the descriptor byte read before +0x48 is stored */
        }
        sf_st16(m, REC + 0x48, (u16)((u32)-(g_wrong == 3 ? sn : cs) >> 7));
        if (g_wrong == 21) {
            b = sf_ld8(m, byte_addr(c)); /* read before +0x32C is stored */
        }
        sf_st16(m, REC + 0x32C, 0x73);
        tw = sf_ld32(m, 0x98844u) & 0x1FFFFFu;
        dp = sf_ld32(m, tw + 4u * sf_ld8(m, REC + 2)) & 0x1FFFFFu;
        baddr = dp + (u32)((s32)(s16)sf_ld16(m, G + 6) * 16 + (g_wrong == 4 ? 0xB : 0xA));
        if (g_wrong != 20 && g_wrong != 21 && g_wrong != 22) {
            b = sf_ld8(m, baddr);
        }
        sf_st16(m, G, (u16)(sf_ld16(m, G) & (g_wrong == 5 ? 0xFFFBu : 0xFFF7u)));
        if (g_wrong == 20) {
            b = sf_ld8(m, baddr); /* read after the flags are stored */
        }
        sf_st16(m, G + 8, b);
        ph = 1;
    }
    if (ph == 1) {
        if (g_wrong == 6 ? (s8)sf_ld8(m, REC + 0xA6) != 0 : (s8)sf_ld8(m, REC + 0xA6) == 1) {
            m_ev(m, lg, EV_SOUND, 0xB5, 0x14);
        }
        sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
        cnt = (s16)sf_ld16(m, G + 4);
        if ((g_wrong == 7 ? cnt <= 0 : cnt < 0) || (sf_ld32(m, G + 0x14) & 0x02000000u) != 0) {
            sf_st16(m, G + 8, 0);
            sf_st8(m, REC + 0xA, 2);
            sf_st16(m, G + 4, g_wrong == 8 ? 3 : 2);
            ph = 2;
        } else {
            if (g_wrong == 9 ? (s16)sf_ld16(m, REC + 0x6E) < 0 : (s16)sf_ld16(m, REC + 0x6E) <= 0) {
                if (g_wrong != 10) {
                    sf_st16(m, G, (u16)(sf_ld16(m, G) | 1u));
                }
                return;
            }
            if (g_wrong == 11 ? cnt <= 0x64 : cnt < 0x64) {
                u32 nw;

                d44 = (s16)sf_ld16(m, REC + 0x44);
                y = (s16)sf_ld16(m, REC + 0x16);
                nw = sf_ld32(m, REC + 0x1C) + ((u32)d44 << 16);
                if (g_wrong != 12) {
                    sf_st32(m, REC + 0x1C, nw);
                }
                m_ev(m, lg, EV_HEIGHT, 0, 0);
                if (g_wrong == 12) {
                    sf_st32(m, REC + 0x1C, nw);
                }
                h = c->height;
                if (g_wrong == 13 ? (s16)h != y : h != y) {
                    s32 s46 = (s32)(s16)sf_ld16(m, REC + (g_wrong == 14 ? 0x4E : 0x46)); /* flawed 14: the +0x20 step takes +0x4E */

                    sf_st32(m, REC + 0x20, sf_ld32(m, REC + 0x20) + ((u32)s46 << 16));
                    sf_st16(m, REC + 0x46, (u16)(sf_ld16(m, REC + 0x46) + sf_ld16(m, REC + 0x4E)));
                } else {
                    sf_st16(m, REC + 0x46, g_wrong == 15 ? 0x10 : 0x20);
                }
                if (g_wrong != 31) {
                    sf_st32(m, REC + 0x24, sf_ld32(m, REC + 0x24) + ((u32)(s32)(s16)sf_ld16(m, REC + 0x48) << 16));
                }
                m_ev(m, lg, EV_MOVE, 0x1C, 0x14);
            }
            m_ev(m, lg, EV_PROBE, 0, 0);
            hit = (u32)c->hit;
            if (g_wrong != 16) {
                sf_st32(m, G + 0x48, hit);
            }
            if (hit == 0) {
                return;
            }
            if ((hit & (g_wrong == 17 ? 0x700u : 0xF00u)) != 0) {
                m_ev(m, lg, EV_SOUND, 0xDE, 0x14);
                sf_st32(m, G + 0x48, sf_ld32(m, G + 0x48) ^ c->snd_xor);
            }
            w = g_wrong == 30 ? hit : sf_ld32(m, G + 0x48);
            if ((w & 0x100u) != 0) {
                d44 = (s16)sf_ld16(m, REC + 0x44);
                sf_st16(m, REC + 0x44, (u16)(g_wrong == 24 ? -d44 : -absv(d44)));
            } else if ((w & 0x200u) != 0) {
                d44 = (s16)sf_ld16(m, REC + 0x44);
                sf_st16(m, REC + 0x44, (u16)(g_wrong == 25 ? -absv(d44) : absv(d44)));
            }
            if (g_wrong == 26 && (w & 0x100u) != 0 && (w & 0x200u) != 0) {
                d44 = (s16)sf_ld16(m, REC + 0x44);
                sf_st16(m, REC + 0x44, (u16)absv(d44)); /* the 0x200 test also runs after the 0x100 arm */
            }
            w = sf_ld32(m, G + 0x48);
            if ((w & 0x400u) != 0) {
                d44 = (s16)sf_ld16(m, REC + 0x48);
                sf_st16(m, REC + 0x48, (u16)(g_wrong == 27 ? absv(d44) : -absv(d44)));
                if (g_wrong == 29 && (w & 0x800u) != 0) {
                    d44 = (s16)sf_ld16(m, REC + 0x48);
                    sf_st16(m, REC + 0x48, (u16)absv(d44)); /* the 0x800 test also runs after the 0x400 arm */
                }
            } else if ((w & 0x800u) != 0) {
                d44 = (s16)sf_ld16(m, REC + 0x48);
                sf_st16(m, REC + 0x48, (u16)(g_wrong == 28 ? -absv(d44) : absv(d44)));
            }
            return;
        }
    }
    /* state 2 */
    sf_st16(m, G + 4, (u16)(sf_ld16(m, G + 4) - 1));
    cnt = (s16)sf_ld16(m, G + 4);
    if (g_wrong == 18 ? cnt <= 0 : cnt < 0) {
        sf_st16(m, REC + 0x6E, 0);
        if (g_wrong != 19) {
            sf_st16(m, G + 0x38, 0);
        }
        sf_st16(m, G, (u16)(sf_ld16(m, G) | (g_wrong == 23 ? 0x40u : 0x41u)));
    }
}

typedef struct {
    u16 off;
    u8 w;
    u32 v;
} Exp;
typedef struct {
    int ev, off, w;
    u32 v;
} EvChk;

typedef struct {
    const char *name;
    Case c;
    Exp e[14];
    unsigned nev;
    int kind[4];
    s32 a[4], b[4];
    EvChk chk[3];
} Row;

#define EG 0x328u
/* the case every row starts from (a few fields overridden per row): state 1, a counter that does not move the record, no hit, a positive speed in each direction */
#define BASE .state = 1, .f02 = 3, .fac = 7, .cnt = 0x100, .flags = 0x20, .g6 = 1, .g8 = 0x1234, .g38 = 0x2222, .f56 = 0x123, .f6e = 5, .pos_y = 100, .f44 = 0x30, .f46 = 0x40, .f48 = 0x50, \
              .f4e = 8, .w1c = 0x10000000u, .w20 = 0x20000000u, .w24 = 0x30000000u, .g48 = 0xAAAA5555u, .height = 100, .dbyte = 0x9C
#define X(o, w_, v_) {(o), (w_), (v_)}
#define NOEV 0, {0}, {0}, {0}
#define NOCHK {{0}}
/* the moving block's three events and its results for the base values (counter 0x10 -> 0xF, y = height): +0x1C, +0x46 = 0x20, +0x24 */
#define MOVED X(EG + 4, 2, 0xF), X(0x1C, 4, 0x10300000u), X(0x46, 2, 0x20), X(0x24, 4, 0x30500000u)
#define MOVEEV 3, {EV_HEIGHT, EV_MOVE, EV_PROBE}, {0, 0x1C, 0}, {0, 0x14, 0}
/* state 0 with +0x56 = 0: the first block's results (+0x44 = 0, +0x48 = 0xFFE0, counter 0x73 counted to 0x72) */
#define P0 X(0xA, 1, 1), X(0xAC, 1, 4), X(0x44, 2, 0), X(0x46, 2, 0x20), X(0x4E, 2, 0x10), X(0x48, 2, 0xFFE0), X(EG + 4, 2, 0x72), X(EG + 0x48, 4, 0)
#define PROBE1 1, {EV_PROBE}, {0}, {0}
#define HITSND 2, {EV_PROBE, EV_SOUND}, {0, 0xDE}, {0, 0x14}

static const Row rows[] = {
    {"state 1, counter 0x100: counts to 0xFF, no move, the probe answers 0 and is stored",
     {BASE}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0)}, PROBE1, {{0, EG + 0x48, 4, 0xAAAA5555u}}},
    {"state 1, counter 0x10: moves with the height equal to y",
     {BASE, .cnt = 0x10}, {MOVED, X(EG + 0x48, 4, 0)}, MOVEEV, {{0, 0x1C, 4, 0x10300000u}, {1, 0x46, 2, 0x20}, {1, 0x24, 4, 0x30500000u}}},
    {"state 1, height 101 against y 100: +0x20 += 0x40 << 16, +0x46 += 8",
     {BASE, .cnt = 0x10, .height = 101}, {X(EG + 4, 2, 0xF), X(0x1C, 4, 0x10300000u), X(0x20, 4, 0x20400000u), X(0x46, 2, 0x48), X(0x24, 4, 0x30500000u), X(EG + 0x48, 4, 0)}, MOVEEV,
     {{0, 0x20, 4, 0x20000000u}, {1, 0x20, 4, 0x20400000u}, {1, 0x46, 2, 0x48}}},
    {"state 1, height 0x10000 against y 0: all 32 bits are compared",
     {BASE, .cnt = 0x10, .height = 0x10000, .pos_y = 0}, {X(EG + 4, 2, 0xF), X(0x1C, 4, 0x10300000u), X(0x20, 4, 0x20400000u), X(0x46, 2, 0x48), X(0x24, 4, 0x30500000u), X(EG + 0x48, 4, 0)}, MOVEEV, NOCHK},
    {"state 1, counter 0x64: counts to 0x63 and moves; negative speeds shift in as negative",
     {BASE, .cnt = 0x64, .f44 = -0x10, .f48 = -0x20, .f46 = -4, .height = 7}, {X(EG + 4, 2, 0x63), X(0x1C, 4, 0x0FF00000u), X(0x20, 4, 0x1FFC0000u), X(0x46, 2, 4), X(0x24, 4, 0x2FE00000u), X(EG + 0x48, 4, 0)},
     MOVEEV, NOCHK},
    {"state 1, all three speeds -1 (a negative value shifted left by 16 as unsigned bits), height 101: +0x1C, +0x20, +0x24 gain 0xFFFF0000, +0x46 = 0xFFFF + 8 wraps to 7",
     {BASE, .cnt = 0x10, .f44 = -1, .f46 = -1, .f48 = -1, .height = 101}, {X(EG + 4, 2, 0xF), X(0x1C, 4, 0x0FFF0000u), X(0x20, 4, 0x1FFF0000u), X(0x46, 2, 7), X(0x24, 4, 0x2FFF0000u), X(EG + 0x48, 4, 0)},
     MOVEEV, NOCHK},
    {"state 1, the three positions wrap past the word boundary: 0x7FFFFFFF + 0x10000 = 0x8000FFFF, 0xFFFF0000 + 0x10000 = 0",
     {BASE, .cnt = 0x10, .f44 = 1, .f46 = 1, .f48 = 1, .w1c = 0x7FFFFFFFu, .w20 = 0xFFFF0000u, .w24 = 0xFFFF0000u, .height = 101}, {X(EG + 4, 2, 0xF), X(0x1C, 4, (1u << 31) | 0xFFFFu), X(0x20, 4, 0), X(0x46, 2, 9), X(0x24, 4, 0), X(EG + 0x48, 4, 0)},
     MOVEEV, NOCHK},
    {"state 1, counter 0x65: counts to 0x64, no move",
     {BASE, .cnt = 0x65}, {X(EG + 4, 2, 0x64), X(EG + 0x48, 4, 0)}, PROBE1, NOCHK},
    {"state 1, counter 1: counts to 0, still moves (not negative)",
     {BASE, .cnt = 1}, {X(EG + 4, 2, 0), X(0x1C, 4, 0x10300000u), X(0x46, 2, 0x20), X(0x24, 4, 0x30500000u), X(EG + 0x48, 4, 0)}, MOVEEV, NOCHK},
    {"state 1, +0xA6 = 1: the sound 0xB5 comes first with the counter not yet counted",
     {BASE, .fa6 = 1}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0)}, 2, {EV_SOUND, EV_PROBE}, {0xB5, 0}, {0x14, 0}, {{0, EG + 4, 2, 0x100}}},
    {"state 1, +0xA6 = 0xFF: no sound",
     {BASE, .fa6 = 0xFF}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0)}, PROBE1, NOCHK},
    {"state 1, counter 0: negative, the group +8 and the state change, then state 2 counts 2 to 1",
     {BASE, .cnt = 0}, {X(0xA, 1, 2), X(EG + 4, 2, 1), X(EG + 8, 2, 0)}, NOEV, NOCHK},
    {"state 1, group word bit 25: the same with a positive counter",
     {BASE, .cnt = 5, .w14 = 0x02000000u}, {X(0xA, 1, 2), X(EG + 4, 2, 1), X(EG + 8, 2, 0)}, NOEV, NOCHK},
    {"state 1, group word bit 24 only: no change of state, +8 stays",
     {BASE, .cnt = 0x105, .w14 = 0x01000000u}, {X(EG + 4, 2, 0x104), X(EG + 0x48, 4, 0)}, PROBE1, NOCHK},
    {"state 1, +0x6E = 0: flag 1 and leaves, no probe",
     {BASE, .cnt = 0x10, .f6e = 0}, {X(EG + 4, 2, 0xF), X(EG, 2, 0x21)}, NOEV, NOCHK},
    {"state 1, +0x6E = -1: the same",
     {BASE, .cnt = 0x10, .f6e = -1}, {X(EG + 4, 2, 0xF), X(EG, 2, 0x21)}, NOEV, NOCHK},
    {"state 1, +0x6E = 1: the probe runs",
     {BASE, .cnt = 0x10, .f6e = 1}, {MOVED, X(EG + 0x48, 4, 0)}, MOVEEV, NOCHK},
    {"state 2, counter 2: counts to 1, nothing else",
     {BASE, .state = 2, .cnt = 2}, {X(EG + 4, 2, 1)}, NOEV, NOCHK},
    {"state 2, counter 1: counts to 0, not negative",
     {BASE, .state = 2, .cnt = 1}, {X(EG + 4, 2, 0)}, NOEV, NOCHK},
    {"state 2, counter 0: negative: +0x6E = 0, the group +0x38 = 0, flags |= 0x41",
     {BASE, .state = 2, .cnt = 0}, {X(EG + 4, 2, 0xFFFF), X(0x6E, 2, 0), X(EG + 0x38, 2, 0), X(EG, 2, 0x61)}, NOEV, NOCHK},
    {"state 3: nothing", {BASE, .state = 3}, {X(0, 0, 0)}, NOEV, NOCHK},
    {"state 0xFF: nothing", {BASE, .state = 0xFF, .cnt = 0}, {X(0, 0, 0)}, NOEV, NOCHK},
    {"state 0xFF with group bit 25: only +8 is cleared",
     {BASE, .state = 0xFF, .w14 = 0x02000000u}, {X(EG + 8, 2, 0)}, NOEV, NOCHK},
    {"state 0, +0x56 = 0: rsin 0, rcos 0x1000; +0x48 = 0xFFE0; the descriptor byte in +8, flags 0x2F -> 0x27",
     {BASE, .state = 0, .f56 = 0, .flags = 0x2F}, {P0, X(EG, 2, 0x27), X(EG + 8, 2, 0x9C)}, PROBE1, {{0, 0xA, 1, 1}}},
    {"state 0, +0x56 = 0x400, +0xA6 = 1: rsin 0x1000, rcos 0; +0x44 = 0xFFE0; the sound sees state 1, fAC 4, the new speed, the counter 0x73",
     {BASE, .state = 0, .f56 = 0x400, .fa6 = 1}, {X(0xA, 1, 1), X(0xAC, 1, 4), X(0x44, 2, 0xFFE0), X(0x46, 2, 0x20), X(0x4E, 2, 0x10), X(0x48, 2, 0), X(EG + 4, 2, 0x72), X(EG + 8, 2, 0x9C), X(EG + 0x48, 4, 0)}, 2,
     {EV_SOUND, EV_PROBE}, {0xB5, 0}, {0x14, 0}, {{0, 0xA, 1, 1}, {0, 0x44, 2, 0xFFE0}, {0, EG + 4, 2, 0x73}}},
    {"state 0, +0x56 = 0x200: rsin 2896, rcos 2896; +0x44 = +0x48 = 0xFFE9 (-2896 >> 7 logical, 16 bits)",
     {BASE, .state = 0, .f56 = 0x200}, {X(0xA, 1, 1), X(0xAC, 1, 4), X(0x44, 2, 0xFFE9), X(0x46, 2, 0x20), X(0x4E, 2, 0x10), X(0x48, 2, 0xFFE9), X(EG + 4, 2, 0x72), X(EG + 8, 2, 0x9C), X(EG + 0x48, 4, 0)}, PROBE1, NOCHK},
    {"state 0 with group bit 25: +8 cleared first, the byte stored, then cleared again by the state change",
     {BASE, .state = 0, .f56 = 0, .w14 = 0x02000000u}, {X(0xA, 1, 2), X(0xAC, 1, 4), X(0x44, 2, 0), X(0x46, 2, 0x20), X(0x4E, 2, 0x10), X(0x48, 2, 0xFFE0), X(EG + 4, 2, 1), X(EG + 8, 2, 0)}, NOEV, NOCHK},
    {"state 0, +0x32E = -1, f02 0xFE: the descriptor byte at -16 + 0xA, not its neighbours",
     {BASE, .state = 0, .f56 = 0, .g6 = -1, .f02 = 0xFE, .dbyte = 0x81}, {P0, X(EG + 8, 2, 0x81)}, PROBE1, NOCHK},
    {"state 0, the descriptor byte is the low byte of the group flags: read before the flags are stored",
     {BASE, .state = 0, .f56 = 0, .flags = 0x015F, .dbyte = 0x5F, .alias = 1}, {P0, X(EG, 2, 0x0157), X(EG + 8, 2, 0x5F)}, PROBE1, NOCHK},
    {"state 0, the descriptor byte is the low byte of +0x32C: read after the 0x73 is stored (KSEG1)",
     {BASE, .state = 0, .f56 = 0, .alias = 2, .kseg1 = 1}, {P0, X(EG + 8, 2, 0x73)}, PROBE1, NOCHK},
    {"state 0, the descriptor byte is the low byte of +0x48: read after +0x48 is stored",
     {BASE, .state = 0, .f56 = 0, .alias = 3}, {P0, X(EG + 8, 2, 0xE0)}, PROBE1, NOCHK},
    {"hit 0x100, +0x44 = 0x30: the sound 0xDE, +0x44 = -0x30",
     {BASE, .hit = 0x100}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x100), X(0x44, 2, 0xFFD0)}, HITSND, {{1, EG + 0x48, 4, 0x100}}},
    {"hit 0x100, +0x44 = -0x30: -|v| again",
     {BASE, .hit = 0x100, .f44 = -0x30}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x100), X(0x44, 2, 0xFFD0)}, HITSND, NOCHK},
    {"hit 0x200, +0x44 = -0x30: |v|",
     {BASE, .hit = 0x200, .f44 = -0x30}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x200), X(0x44, 2, 0x30)}, HITSND, NOCHK},
    {"hit 0x200, +0x44 = 0x30: unchanged",
     {BASE, .hit = 0x200}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x200), X(0x44, 2, 0x30)}, HITSND, NOCHK},
    {"hit 0x300: the 0x100 arm only (the 0x200 test is not reached)",
     {BASE, .hit = 0x300}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x300), X(0x44, 2, 0xFFD0)}, HITSND, NOCHK},
    {"hit 0x400, +0x48 = 0x50: -0x50",
     {BASE, .hit = 0x400}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x400), X(0x48, 2, 0xFFB0)}, HITSND, NOCHK},
    {"hit 0x400, +0x48 = -0x50: -|v|",
     {BASE, .hit = 0x400, .f48 = -0x50}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x400), X(0x48, 2, 0xFFB0)}, HITSND, NOCHK},
    {"hit 0x800, +0x48 = -0x50: |v|",
     {BASE, .hit = 0x800, .f48 = -0x50}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x800), X(0x48, 2, 0x50)}, HITSND, NOCHK},
    {"hit 0xC00: the 0x400 arm only",
     {BASE, .hit = 0xC00}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0xC00), X(0x48, 2, 0xFFB0)}, HITSND, NOCHK},
    {"hit 0xF00: both axes",
     {BASE, .hit = 0xF00}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0xF00), X(0x44, 2, 0xFFD0), X(0x48, 2, 0xFFB0)}, HITSND, NOCHK},
    {"hit 0x1000: stored, no sound, no arm",
     {BASE, .hit = 0x1000}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x1000)}, PROBE1, NOCHK},
    {"hit 0x200 and the sound changes the group word to 0x300: the word is reloaded, the 0x100 arm runs",
     {BASE, .hit = 0x200, .snd_xor = 0x100}, {X(EG + 4, 2, 0xFF), X(EG + 0x48, 4, 0x300), X(0x44, 2, 0xFFD0)}, HITSND, NOCHK},
    {"moving and a hit 0x100 with a height above y: the probe comes after the move",
     {BASE, .cnt = 0x10, .hit = 0x100, .height = 101}, {X(EG + 4, 2, 0xF), X(0x1C, 4, 0x10300000u), X(0x20, 4, 0x20400000u), X(0x46, 2, 0x48), X(0x24, 4, 0x30500000u), X(EG + 0x48, 4, 0x100), X(0x44, 2, 0xFFD0)},
     4, {EV_HEIGHT, EV_MOVE, EV_PROBE, EV_SOUND}, {0, 0x1C, 0, 0xDE}, {0, 0x14, 0, 0x14}, NOCHK},
};

/* how many literal rows the image `m` (a model's) and its events `lg` differ from; `pre` is the case's pre-image */
static unsigned check_row(const Row *r, SfImg *m, SfImg *pre, const Log *lg, const char *what) {
    unsigned before = fx_fail, i, k;
    static u8 cov[REC_LEN];

    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 14 && r->e[i].w != 0; i++) {
        u32 v = r->e[i].w == 1 ? sf_ld8(m, REC + r->e[i].off) : r->e[i].w == 2 ? sf_ld16(m, REC + r->e[i].off) : sf_ld32(m, REC + r->e[i].off);

        if (!g_wrong && v != r->e[i].v) {
            fprintf(stderr, "  field +0x%X (%u bytes): got 0x%X, wanted 0x%X\n", (unsigned)r->e[i].off, (unsigned)r->e[i].w, v, r->e[i].v);
        }
        RK(v == r->e[i].v);
        for (k = 0; k < r->e[i].w; k++) {
            cov[r->e[i].off + k] = 1;
        }
    }
    for (i = 0; i < REC_LEN; i++) { /* every byte not named above is as it was */
        if (!cov[i]) {
            RK(sf_ld8(m, REC + i) == sf_ld8(pre, REC + i));
        }
    }
    for (i = 0; i < DW_LEN; i++) {
        RK(sf_ld8(m, DW + i) == sf_ld8(pre, DW + i));
    }
    for (i = 0; i < TB_LEN; i++) {
        RK(sf_ld8(m, TB + i) == sf_ld8(pre, TB + i));
    }
    for (i = 0; i < DB_LEN; i++) {
        RK(sf_ld8(m, DB + i) == sf_ld8(pre, DB + i));
    }
    RK(lg->n == r->nev);
    for (i = 0; i < r->nev && i < lg->n; i++) {
        RK(lg->e[i].kind == r->kind[i]);
        RK(lg->e[i].a == r->a[i]);
        RK(lg->e[i].b == r->b[i]);
    }
    for (i = 0; i < 3 && r->chk[i].w != 0; i++) {
        const EvChk *k2 = &r->chk[i];
        u32 v = 0;

        if ((unsigned)k2->ev < lg->n) {
            memcpy(&v, lg->e[k2->ev].rec + k2->off, (size_t)k2->w);
            RK(v == k2->v);
        } else {
            RK(0);
        }
    }
    return fx_fail - before;
}

static unsigned c_paths[12];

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
    g_case = c;
    g_hook_rec_ok = 1;
    g_fn((StgRec *)(ps1ram + REC));
    mdl = want;
    d = sf_diff(&mdl);
    if (d != 0) {
        fprintf(stderr, "st00 Stg_bounce_update: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    FT_CHECK(d == 0);
    FT_CHECK(g_hook_rec_ok && g_hook_bad == 0);
    FT_CHECK(g_log.n == mlog.n);
    if (g_log.n == mlog.n) {
        unsigned i;

        for (i = 0; i < mlog.n; i++) {
            FT_CHECK(g_log.e[i].kind == mlog.e[i].kind && g_log.e[i].a == mlog.e[i].a && g_log.e[i].b == mlog.e[i].b);
            FT_CHECK(memcmp(g_log.e[i].snap, mlog.e[i].snap, sizeof(mlog.e[i].snap)) == 0);
            FT_CHECK(memcmp(g_log.e[i].rec, mlog.e[i].rec, REC_LEN) == 0); /* every byte of the record a callee could read */
            FT_CHECK(memcmp(g_log.e[i].posb, mlog.e[i].posb, 8) == 0);
        }
    }
    {
        u32 w48 = 0;
        unsigned i;
        int moved = 0, probed = 0;

        for (i = 0; i < mlog.n; i++) {
            moved |= mlog.e[i].kind == EV_MOVE;
            probed |= mlog.e[i].kind == EV_PROBE;
        }
        memcpy(&w48, ps1ram + G + 0x48, 4); /* after the call: the group word */
        if (c->state > 2) {
            c_paths[0]++;
        } else {
            c_paths[1 + c->state]++;
        }
        c_paths[4] += (unsigned)moved;
        if (probed && c->hit != 0) {
            c_paths[5]++;
            c_paths[6] += (c->hit & 0x100) != 0;
            c_paths[7] += (c->hit & 0x200) != 0;
            c_paths[8] += (c->hit & 0x400) != 0;
            c_paths[9] += (c->hit & 0x800) != 0;
            c_paths[10] += (c->hit & 0xC00) == 0xC00 || (c->hit & 0x300) == 0x300;
            c_paths[11] += (c->hit & 0xF00) != 0;
        }
        (void)w48;
    }
}

/* The scratchpad control: a row whose model run makes a sound; the C run with the sound hook writing one scratchpad byte must fail the whole-image compare at exactly that byte
 * (sf_diff covers the scratchpad as well as ps1ram). */
static void scratch_write_control(void) {
    unsigned i, k;
    unsigned nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    for (i = 0; i < nrows; i++) {
        SfImg pre, want;
        Log mlog;
        u32 d;
        int snd = 0;

        build(&pre, &rows[i].c);
        want = pre;
        g_wrong = 0;
        model(&want, &rows[i].c, &mlog);
        for (k = 0; k < mlog.n; k++) {
            snd |= mlog.e[k].kind == EV_SOUND;
        }
        if (!snd) {
            continue;
        }
        sf_to_ram(&pre);
        g_log.n = 0;
        g_case = &rows[i].c;
        g_hook_rec_ok = 1;
        g_inject_sp = 1;
        g_fn((StgRec *)(ps1ram + REC));
        g_inject_sp = 0;
        d = sf_diff(&want);
        FT_CHECK(d == PS1_RAM_SIZE + INJECT_SP + 1u);
        return;
    }
    FT_CHECK(0); /* no row makes a sound: the control did not run */
}

/* One unit: the literal rows, the flawed models and the seeded cases against `fn`. */
static void run_unit(StgFn *fn) {
    Case c;
    unsigned i, w, flawed;
    unsigned nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    g_fn = fn;
    memset(c_paths, 0, sizeof(c_paths));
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

    scratch_write_control();

    /* the flawed models: each must be rejected by at least one literal row */
    for (w = 1; w <= 32; w++) {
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
            fprintf(stderr, "st00 Stg_bounce_update: flawed model %u was not rejected by any literal row\n", w);
        }
        FT_CHECK(flawed > 0);
    }
    fx_fail = 0;

    /* (3) seeded random cases */
    memset(&c, 0, sizeof(c));
    for (i = 0; i < 5000; i++) {
        static const u16 cnts[] = {0, 1, 2, 3, 0x10, 0x30, 0x62, 0x63, 0x64, 0x65, 0x7FFF, 0x8000, 0x8001, 0xFFFF};
        static const u32 hits[] = {0x100, 0x200, 0x300, 0x400, 0x800, 0xC00, 0xF00, 0x500, 0xA00, 0x1000, 1u << 31, 0x100000u};

        c.state = (u8)(sf_rng() % 8u == 0 ? sf_rng() : sf_rng() % 3u);
        c.cnt = sf_rng() % 3u ? cnts[sf_rng() % 14u] : (u16)sf_rng();
        c.f02 = (u8)sf_rng();
        c.fac = (u8)sf_rng();
        c.fa6 = sf_rng() % 3u ? (u8)(sf_rng() % 3u) : (u8)sf_rng();
        c.flags = (u16)sf_rng();
        c.g6 = (s16)(sf_rng() % 8u) - 3;
        c.g8 = (s16)sf_rng();
        c.g38 = (s16)sf_rng();
        c.w14 = sf_rng() & 1u ? sf_rng() | 0x02000000u : sf_rng() & ~0x02000000u;
        c.f56 = (s16)sf_rng();
        c.f6e = sf_rng() % 3u ? (s16)(sf_rng() % 5u) - 1 : (s16)sf_rng();
        c.pos_y = (s16)sf_rng();
        c.f44 = (s16)sf_rng();
        c.f46 = (s16)sf_rng();
        c.f48 = (s16)sf_rng();
        c.f4e = (s16)sf_rng();
        c.w1c = sf_rng();
        c.w20 = sf_rng();
        c.w24 = sf_rng();
        c.g48 = sf_rng();
        c.height = sf_rng() % 3u ? (s32)(c.pos_y + (s32)(sf_rng() % 3u) - 1) : (s32)sf_rng();
        c.hit = sf_rng() % 4u == 0 ? 0 : sf_rng() % 2u ? (s32)hits[sf_rng() % 12u] : (s32)(sf_rng() & 0xFFFu);
        c.snd_xor = sf_rng() % 3u ? 0u : (sf_rng() & 0xF00u);
        c.kseg1 = (int)(sf_rng() & 1u);
        c.dbyte = (u8)sf_rng();
        c.alias = sf_rng() % 4u == 0 ? (int)(1 + sf_rng() % 3u) : 0;
        run_case(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "st00 Stg_bounce_update: state>=3 %u, 0..2: %u %u %u, moved %u, hit %u (0x100 %u, 0x200 %u, 0x400 %u, 0x800 %u, pairs %u, sound %u)\n", c_paths[0], c_paths[1], c_paths[2], c_paths[3],
                c_paths[4], c_paths[5], c_paths[6], c_paths[7], c_paths[8], c_paths[9], c_paths[10], c_paths[11]);
    }
    FT_CHECK(c_paths[0] > 20 && c_paths[1] > 100 && c_paths[2] > 100 && c_paths[3] > 100 && c_paths[4] > 100 && c_paths[5] > 100);
    FT_CHECK(c_paths[6] > 50 && c_paths[7] > 50 && c_paths[8] > 50 && c_paths[9] > 50 && c_paths[10] > 50 && c_paths[11] > 100);
}

void functest_st00_Stg_bounce_update(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    static StgFn *const units[] = {st00__Stg_bounce_update, st09__Stg_bounce_update, st14__Stg_bounce_update, st1a__Stg_bounce_update, st1d__Stg_bounce_update};
    unsigned i;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 1025; i++) {
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        g_scratch[i] = (u8)(i * 37u + 11u); /* a pattern, not zeros: a store of zero into the scratchpad shows */
    }
    sf_snapshot();
    ft_hook_Sound_queue_command_at = h_sound;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_Record_height_probe = h_height;
    ft_gen_hook = h_gen;

    for (i = 0; i < sizeof(units) / sizeof(units[0]); i++) {
        run_unit(units[i]);
    }
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
