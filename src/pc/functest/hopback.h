/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, state values and expected values derived by hand from the asm.
 * Shared equivalence test of the 504 B stage handler family 202, Stg_hopper_hop_back (tools/families.py --extent: st05 0x8010AECC, st06 0x80108A00,
 * st0a 0x80102460, st0c 0x80102370, st10 0x801019F0, st11 0x80100CAC; slot 2 of each unit's five-entry hopper mode table; disassembly equal but for the relocations, whose
 * targets are the jump table of the unit and the main routines Actor_move_by_heading and Contact_move_actor). A file defines HH_TARGET (the PC
 * symbol), HH_TEST (the test) and HH_LABEL, then includes this header (the d16pairadd.h pattern). m7-stgapply63 r1 gave four copies
 * st10's body (formlint repairs), so each of them has an entry file.
 *
 * The model, read from the asm (st10's split, instruction by instruction; R = the record, S = R + 0x348, the group kept in s1):
 *   - lbu state (+0xA); 5 or more (sltiu, so also 0x80..0xFF) returns; else the jump table picks case 0..4;
 *   - case 0: +0xAC = 0x25, +0x44 = -0xB (sh), +0x46 = -0x18 (sh), state reread (lbu) + 1, +0x110 = 7 (sb), the flags S+0 read (lhu),
 *     S+4 = 4, S+8 = 0, the flags & 0xFFF7 stored; falls into case 1;
 *   - case 1: v = lhu S+4 - 1, sh v; (s16)v >= 0: when (s16)v < 2, Actor_move_by_heading(R, lh +0x44, lh +0x46, 0) then Contact_move_actor(R)
 *     (result unused); returns. Else S+4 = 0xB, +0xAC = 0x26, state reread + 1, falls into case 2;
 *   - case 2: v1 = lhu S+4 - 1 (a 32-bit value: -1 when S+4 is 0), v0 = 8 - v1, a2 = (v0 << 19) >> 12 (sra), sh v1 to S+4,
 *     a1 = lh +0x44 << 4, +0x46 = v0 << 3 (sh), Actor_move_by_heading(R, a1, a2, 0); hit = Contact_move_actor(R); hit 0 returns; hit & 0xF00
 *     stores 0 to +0x44; hit & 0x1000 clear returns; lh S+4 (reread after the calls) > 0 returns; else S+4 = 0x26, +0xAC = 0x27,
 *     state reread + 1; returns;
 *   - case 3: v = lhu S+4 - 1, sh v; bit 15 clear returns; else S+4 = 0x11, +0xAC = 0x28, state reread + 1, falls into case 4;
 *   - case 4: v = lhu S+4 - 1, sh v; bit 15 clear returns; else the flags (lhu S+0) | 0x109 and +0x110 = 6.
 * Each case compares ALL of ps1ram and the scratchpad with the model (screenfix.h's sf_diff), each callee's arguments, its record
 * pointer and the whole record at the call. The hooks scribble fields after their call (the counter, +0x44, +0x46 and the state
 * byte), so a value cached across a call instead of reread shows. Negative controls: ten flawed models, each must disagree with
 * the C on some case; eleven literal rows (worked by hand from the asm) are checked against the C and the model. */
#include "functest.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "screenfix.h"
#include "wraps.h"
#include "ovl/stgrec.h"

#include <stdlib.h>

void HH_TARGET(StgRec *rec);

_Static_assert(FT_SAME_TYPE(*ft_hook_Actor_move_by_heading, Actor_move_by_heading), "the move hook has the declaration of Actor_move_by_heading");
_Static_assert(FT_SAME_TYPE(*ft_hook_Contact_move_actor, Contact_move_actor), "the probe hook has the declaration of Contact_move_actor");

#define HH_REC 0x001F0000u
#define HH_LEN 0x400u
#define HH_S (HH_REC + 0x348u)

enum { HH_EV_MOVE = 1, HH_EV_PROBE };
#define HH_MAXEV 4

typedef struct {
    int kind;
    s32 a, b, c;
    u8 rec[HH_LEN]; /* the whole record at the call */
} HhEv;
typedef struct {
    HhEv e[HH_MAXEV];
    unsigned n;
} HhLog;

typedef struct {
    u32 hit;                         /* Contact_move_actor's answer */
    u16 m_cnt, m_f44, m_f46;         /* scribbled (xor) after Actor_move_by_heading */
    u8 m_state;
    u16 p_cnt, p_f44;                /* ... after Contact_move_actor */
    u8 p_state;
} HhCase;

static HhLog hh_log;
static const HhCase *hh_c;
static int hh_rec_ok;

static void hh_ev(HhLog *lg, SfImg *m, int kind, s32 a, s32 b, s32 c) {
    if (lg->n < HH_MAXEV) {
        HhEv *e = &lg->e[lg->n];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        if (m != NULL) {
            u32 i;

            for (i = 0; i < HH_LEN; i++) {
                e->rec[i] = sf_ld8(m, HH_REC + i);
            }
        } else {
            memcpy(e->rec, ps1ram + HH_REC, HH_LEN);
        }
    }
    lg->n++;
}
static u16 hh_r16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void hh_w16(u32 off, u16 v) { memcpy(ps1ram + off, &v, 2); }

/* the hooks (the C under test calls these through the wraps) */
static void hh_move(u8 *rec, s32 a, s32 b, s32 c) {
    hh_rec_ok &= rec == ps1ram + HH_REC;
    hh_ev(&hh_log, NULL, HH_EV_MOVE, a, b, c);
    hh_w16(HH_S + 4, hh_r16(HH_S + 4) ^ hh_c->m_cnt);
    hh_w16(HH_REC + 0x44, hh_r16(HH_REC + 0x44) ^ hh_c->m_f44);
    hh_w16(HH_REC + 0x46, hh_r16(HH_REC + 0x46) ^ hh_c->m_f46);
    ps1ram[HH_REC + 0xA] ^= hh_c->m_state;
}
static s32 hh_probe(u8 *rec) {
    hh_rec_ok &= rec == ps1ram + HH_REC;
    hh_ev(&hh_log, NULL, HH_EV_PROBE, 0, 0, 0);
    hh_w16(HH_S + 4, hh_r16(HH_S + 4) ^ hh_c->p_cnt);
    hh_w16(HH_REC + 0x44, hh_r16(HH_REC + 0x44) ^ hh_c->p_f44);
    ps1ram[HH_REC + 0xA] ^= hh_c->p_state;
    return (s32)hh_c->hit;
}

/* the model's callees: the same log and scribbles on the model image */
static void hm_move(SfImg *m, HhLog *lg, const HhCase *c, s32 a, s32 b) {
    hh_ev(lg, m, HH_EV_MOVE, a, b, 0);
    sf_st16(m, HH_S + 4, sf_ld16(m, HH_S + 4) ^ c->m_cnt);
    sf_st16(m, HH_REC + 0x44, sf_ld16(m, HH_REC + 0x44) ^ c->m_f44);
    sf_st16(m, HH_REC + 0x46, sf_ld16(m, HH_REC + 0x46) ^ c->m_f46);
    sf_st8(m, HH_REC + 0xA, sf_ld8(m, HH_REC + 0xA) ^ c->m_state);
}
static s32 hm_probe(SfImg *m, HhLog *lg, const HhCase *c) {
    hh_ev(lg, m, HH_EV_PROBE, 0, 0, 0);
    sf_st16(m, HH_S + 4, sf_ld16(m, HH_S + 4) ^ c->p_cnt);
    sf_st16(m, HH_REC + 0x44, sf_ld16(m, HH_REC + 0x44) ^ c->p_f44);
    sf_st8(m, HH_REC + 0xA, sf_ld8(m, HH_REC + 0xA) ^ c->p_state);
    return (s32)c->hit;
}

enum { HP_GE5, HP_S0, HP_S1, HP_S2, HP_S3, HP_S4, HP_C1CALL, HP_C1TO2, HP_HIT0, HP_F00, HP_ADV, HP_POS, HP_C3TO4, HP_DONE, HP_N };
static unsigned hh_paths[HP_N];

/* flaw 0 = the asm; 1..10 = the flawed models */
static void hh_model(SfImg *m, const HhCase *c, HhLog *lg, int flaw, unsigned *paths) {
    u8 st = sf_ld8(m, HH_REC + 0xA);
    u32 v, v0, v1;
    s32 hit;
    s16 cur;

    if (st >= 5) {
        paths[HP_GE5]++;
        return;
    }
    paths[HP_S0 + st]++;
    switch (st) {
    case 0: {
        u16 fl;

        sf_st8(m, HH_REC + 0xAC, 0x25);
        sf_st16(m, HH_REC + 0x44, 0xFFF5);
        if (flaw != 5) {
            sf_st16(m, HH_REC + 0x46, 0xFFE8);
        }
        sf_st8(m, HH_REC + 0x110, 7);
        sf_st8(m, HH_REC + 0xA, sf_ld8(m, HH_REC + 0xA) + 1);
        fl = sf_ld16(m, HH_S);
        sf_st16(m, HH_S + 4, 4);
        sf_st16(m, HH_S + 8, 0);
        sf_st16(m, HH_S, fl & 0xFFF7);
    }
    /* fall through */
    case 1:
        v = (sf_ld16(m, HH_S + 4) - 1u) & 0xFFFFu;
        sf_st16(m, HH_S + 4, (u16)v);
        if (!(v & 0x8000u)) {
            if ((s16)v < (flaw == 1 ? 3 : 2)) {
                s32 a1 = (s16)sf_ld16(m, HH_REC + 0x44);

                if (flaw == 9) {
                    a1 *= 16;
                }
                paths[HP_C1CALL]++;
                hm_move(m, lg, c, a1, (s16)sf_ld16(m, HH_REC + 0x46));
                (void)hm_probe(m, lg, c);
            }
            return;
        }
        paths[HP_C1TO2]++;
        sf_st16(m, HH_S + 4, 0xB);
        sf_st8(m, HH_REC + 0xAC, 0x26);
        sf_st8(m, HH_REC + 0xA, sf_ld8(m, HH_REC + 0xA) + 1);
    /* fall through */
    case 2:
        v1 = (u32)sf_ld16(m, HH_S + 4) - 1u;
        v0 = 8u - v1;
        sf_st16(m, HH_S + 4, (u16)v1);
        sf_st16(m, HH_REC + 0x46, (u16)(v0 << 3));
        hm_move(m, lg, c, (s32)(s16)sf_ld16(m, HH_REC + 0x44) * 16, flaw == 4 ? (s32)(v0 << 7) : (s32)(v0 << 19) >> 12);
        hit = hm_probe(m, lg, c);
        if (hit == 0) {
            paths[HP_HIT0]++;
            return;
        }
        if ((hit & 0xF00) && (flaw != 7 || (hit & 0x1000))) {
            paths[HP_F00]++;
            sf_st16(m, HH_REC + 0x44, 0);
        }
        if (!(hit & 0x1000)) {
            return;
        }
        cur = flaw == 3 ? (s16)(u16)v1 : (s16)sf_ld16(m, HH_S + 4); /* flaw 3 keeps the value from before the calls */
        if (flaw == 2 ? cur >= 0 : cur > 0) {
            paths[HP_POS]++;
            return;
        }
        paths[HP_ADV]++;
        sf_st16(m, HH_S + 4, 0x26);
        sf_st8(m, HH_REC + 0xAC, 0x27);
        sf_st8(m, HH_REC + 0xA, sf_ld8(m, HH_REC + 0xA) + 1);
        return;
    case 3:
        v = (sf_ld16(m, HH_S + 4) - 1u) & 0xFFFFu;
        sf_st16(m, HH_S + 4, (u16)v);
        if (!(v & 0x8000u)) {
            return;
        }
        paths[HP_C3TO4]++;
        sf_st16(m, HH_S + 4, 0x11);
        sf_st8(m, HH_REC + 0xAC, 0x28);
        sf_st8(m, HH_REC + 0xA, sf_ld8(m, HH_REC + 0xA) + 1);
        if (flaw == 10) {
            return;
        }
    /* fall through */
    case 4:
        v = (sf_ld16(m, HH_S + 4) - 1u) & 0xFFFFu;
        sf_st16(m, HH_S + 4, (u16)v);
        if (!(v & 0x8000u)) {
            return;
        }
        paths[HP_DONE]++;
        sf_st16(m, HH_S, sf_ld16(m, HH_S) | (flaw == 6 ? 0x108 : 0x109));
        sf_st8(m, HH_REC + 0x110, flaw == 8 ? 7 : 6);
        return;
    }
}

/* the literal rows: a record of fixed fields (the rest random), worked by hand from the asm */
typedef struct {
    const char *what;
    u8 state;
    u16 cnt;
    u32 hit;
    /* expected after the call */
    u8 x_state, x_ac, x_110;
    u16 x_cnt, x_44, x_46, x_flags;
    unsigned x_n;     /* calls */
    s32 x_a, x_b;     /* Actor_move_by_heading's a1 and a2 when called */
} HhRow;
#define HH_AC0 0x5Au
#define HH_1100 0x33u
#define HH_44 0x0003u
#define HH_46 0x0005u
#define HH_FL 0x00F8u
static const HhRow hh_rows[] = {
    {"state 0: set-up, then case 1 counts 4 -> 3", 0, 0x7777, 0, 1, 0x25, 7, 3, 0xFFF5, 0xFFE8, 0x00F0, 0, 0, 0},
    {"state 1, counter 2 -> 1: the two calls", 1, 2, 0, 1, HH_AC0, HH_1100, 1, HH_44, HH_46, HH_FL, 2, 3, 5},
    {"state 1, counter 3 -> 2: no call", 1, 3, 0, 1, HH_AC0, HH_1100, 2, HH_44, HH_46, HH_FL, 0, 0, 0},
    {"state 1, counter 0: case 2 with 0xB, hit 0", 1, 0, 0, 2, 0x26, HH_1100, 10, HH_44, 0xFFF0, HH_FL, 2, 48, -256},
    {"state 2, counter 1, hit 0x1100: +0x44 cleared, state 3", 2, 1, 0x1100, 3, 0x27, HH_1100, 0x26, 0, 64, HH_FL, 2, 48, 1024},
    {"state 2, counter 5, hit 0x1000: counter 4 > 0 stays", 2, 5, 0x1000, 2, HH_AC0, HH_1100, 4, HH_44, 32, HH_FL, 2, 48, 512},
    {"state 2, counter 0x8000: the 13-bit wrap of a2", 2, 0x8000, 0, 2, HH_AC0, HH_1100, 0x7FFF, HH_44, 0x0048, HH_FL, 2, 48, 1152},
    {"state 3, counter 0: case 4 with 0x11 -> 0x10", 3, 0, 0, 4, 0x28, HH_1100, 0x10, HH_44, HH_46, HH_FL, 0, 0, 0},
    {"state 4, counter 0: flags | 0x109, +0x110 = 6", 4, 0, 0, 4, HH_AC0, 6, 0xFFFF, HH_44, HH_46, 0x01F9, 0, 0, 0},
    {"state 4, counter 1 -> 0: stays", 4, 1, 0, 4, HH_AC0, HH_1100, 0, HH_44, HH_46, HH_FL, 0, 0, 0},
    {"state 5: nothing", 5, 0, 0, 5, HH_AC0, HH_1100, 0, HH_44, HH_46, HH_FL, 0, 0, 0},
};

static u32 hh_rng_state = 0x2026B3u;
static u32 hh_rng(void) {
    hh_rng_state = hh_rng_state * 1103515245u + 12345u;
    return hh_rng_state >> 8;
}

static void hh_build(SfImg *m) {
    sf_reset(m);
    sf_add(m, HH_REC, HH_LEN);
    sf_random(m);
}

/* runs the C on the image pre and checks it against the model (flaw 0); returns 1 when the C agrees with model `flaw` */
static int hh_agree(const SfImg *pre, const HhCase *c, int flaw) {
    static SfImg want;
    HhLog mlog;
    unsigned junk[HP_N] = {0};
    unsigned i;
    u32 d;

    want = *pre;
    mlog.n = 0;
    hh_model(&want, c, &mlog, flaw, junk);
    sf_to_ram((SfImg *)pre);
    hh_log.n = 0;
    hh_rec_ok = 1;
    hh_c = c;
    HH_TARGET((StgRec *)(ps1ram + HH_REC));
    d = sf_diff(&want);
    if (d != 0 || !hh_rec_ok || hh_log.n != mlog.n) {
        if (d == 0) {
            sf_restore();
        }
        return 0;
    }
    for (i = 0; i < mlog.n && i < HH_MAXEV; i++) {
        if (hh_log.e[i].kind != mlog.e[i].kind || hh_log.e[i].a != mlog.e[i].a || hh_log.e[i].b != mlog.e[i].b || hh_log.e[i].c != mlog.e[i].c ||
            memcmp(hh_log.e[i].rec, mlog.e[i].rec, HH_LEN) != 0) {
            sf_restore();
            return 0;
        }
    }
    sf_restore();
    return 1;
}

static void hh_random_case(HhCase *c, SfImg *pre) {
    static const u16 cnts[] = {0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 0x26, 0x7FFF, 0x8000, 0x8001, 0xFFFE, 0xFFFF};
    static const u32 hits[] = {0, 0x100, 0x800, 0x1000, 0x1100, 0x1F00, 0x0FFF, 0xFFFFFFFFu, 0x2000, 0x80001000u};
    u32 r = hh_rng();
    u8 st;
    u16 cnt;

    memset(c, 0, sizeof(*c));
    hh_build(pre);
    st = (r & 7) < 6 ? (u8)(hh_rng() % 5) : (u8)(5 + hh_rng() % 251);
    cnt = (hh_rng() & 3) ? cnts[hh_rng() % (sizeof(cnts) / sizeof(cnts[0]))] : (u16)hh_rng();
    sf_st8(pre, HH_REC + 0xA, st);
    sf_st16(pre, HH_S + 4, cnt);
    c->hit = (hh_rng() & 3) ? hits[hh_rng() % (sizeof(hits) / sizeof(hits[0]))] : hh_rng();
    if (hh_rng() & 1) {
        c->m_cnt = (u16)hh_rng();
        c->m_f44 = (u16)hh_rng();
        c->m_f46 = (u16)hh_rng();
        c->m_state = (u8)hh_rng();
    }
    if (hh_rng() & 1) {
        c->p_cnt = (hh_rng() & 1) ? (u16)hh_rng() : (u16)(cnt ^ 0x8000u);
        c->p_f44 = (u16)hh_rng();
        c->p_state = (u8)hh_rng();
    }
}

void HH_TEST(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    static SfImg pre, want;
    HhCase c;
    HhLog mlog;
    unsigned i, f, k;
    unsigned rejected[11];
    unsigned nrows = (unsigned)(sizeof(hh_rows) / sizeof(hh_rows[0]));

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    ft_hook_Actor_move_by_heading = hh_move;
    ft_hook_Contact_move_actor = hh_probe;
    memset(hh_paths, 0, sizeof(hh_paths));
    memset(rejected, 0, sizeof(rejected));

    /* (1) the literal rows: the C against the hand-worked values, and the model on the same image */
    for (i = 0; i < nrows; i++) {
        const HhRow *w = &hh_rows[i];
        unsigned junk[HP_N] = {0};

        memset(&c, 0, sizeof(c));
        c.hit = w->hit;
        hh_build(&pre);
        sf_st8(&pre, HH_REC + 0xA, w->state);
        sf_st16(&pre, HH_S + 4, w->cnt);
        sf_st8(&pre, HH_REC + 0xAC, HH_AC0);
        sf_st8(&pre, HH_REC + 0x110, HH_1100);
        sf_st16(&pre, HH_REC + 0x44, HH_44);
        sf_st16(&pre, HH_REC + 0x46, HH_46);
        sf_st16(&pre, HH_S, HH_FL);
        want = pre;
        mlog.n = 0;
        hh_model(&want, &c, &mlog, 0, junk);
        FT_CHECK(sf_ld8(&want, HH_REC + 0xA) == w->x_state && sf_ld8(&want, HH_REC + 0xAC) == w->x_ac && sf_ld8(&want, HH_REC + 0x110) == w->x_110);
        FT_CHECK(sf_ld16(&want, HH_S + 4) == w->x_cnt && sf_ld16(&want, HH_REC + 0x44) == w->x_44 && sf_ld16(&want, HH_REC + 0x46) == w->x_46);
        FT_CHECK(sf_ld16(&want, HH_S) == w->x_flags && mlog.n == w->x_n);
        if (w->x_n != 0) {
            FT_CHECK(mlog.e[0].kind == HH_EV_MOVE && mlog.e[0].a == w->x_a && mlog.e[0].b == w->x_b && mlog.e[0].c == 0 && mlog.e[1].kind == HH_EV_PROBE);
        }
        if (w->state == 0) {
            FT_CHECK(sf_ld16(&want, HH_S + 8) == 0);
        }
        k = (unsigned)hh_agree(&pre, &c, 0);
        if (!k) {
            fprintf(stderr, HH_LABEL ": literal row \"%s\": the C differs from the model\n", w->what);
        }
        FT_CHECK(k);
    }

    /* (2) random cases: the C == the model; each flawed model must disagree somewhere */
    for (i = 0; i < 1500; i++) {
        hh_random_case(&c, &pre);
        want = pre;
        mlog.n = 0;
        hh_model(&want, &c, &mlog, 0, hh_paths);
        k = (unsigned)hh_agree(&pre, &c, 0);
        if (!k) {
            fprintf(stderr, HH_LABEL ": random case %u (state %u, counter 0x%X, hit 0x%X): the C differs from the model\n", i, sf_ld8(&pre, HH_REC + 0xA),
                    sf_ld16(&pre, HH_S + 4), c.hit);
        }
        FT_CHECK(k);
        for (f = 1; f <= 10; f++) {
            if (!rejected[f] && !hh_agree(&pre, &c, (int)f)) {
                rejected[f]++;
            }
        }
    }
    for (f = 1; f <= 10; f++) {
        if (!rejected[f]) {
            fprintf(stderr, HH_LABEL ": flawed model %u was not rejected\n", f);
        }
        FT_CHECK(rejected[f] != 0);
    }
    for (i = 0; i < HP_N; i++) {
        if (hh_paths[i] == 0) {
            fprintf(stderr, HH_LABEL ": path %u was never taken\n", i);
        }
        FT_CHECK(hh_paths[i] != 0);
    }

    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
