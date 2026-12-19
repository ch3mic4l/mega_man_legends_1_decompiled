/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of `Stg_take_hit_stagger_or_defeat` of the st00 overlay (st00 0x8010C35C, was `func_8010C35C`; MATCHING now, FUNCTIONAL when this test was written) (src/ovl/st00/text_8010A9C8.c; the C symbol of the PC build is st00__Stg_take_hit_stagger_or_defeat): the damage step of an
 * actor slot whose group sits at record +0x4E0. The expectation comes from the original asm (st00 func_8010C35C, the split's func_8010C35C.s before its C matched), read instruction by instruction and
 * written as `model()` over an image of the windows (screenfix.h), independent of the C:
 *   amount a = (word at +0x4F4) & its low 24 bits; 0: nothing. Else bits 0x38000000 of that word clear: sound 0xA3 (at the record's +0x14), nothing else. Else: +0xB2 := +0x6E (halfword, the
 *   old value), +0x6E -= a (halfword); if the result (as s16) is <= 0: group flags +0x4E0 := (flags & 0xFFFD) | 4 and a := (descriptor byte +9) * 16, the descriptor = (word at Stage_class_40_kind_table)[byte +2]
 *   (a PS1 address, then + (signed byte +0xD) * 16). Flag 4 (re-read) set: +0x4EA += a (halfword); if (s16)+0x4EA >= descriptor byte +9 * 16: sound 0xA2, then by the state byte +9: 0 -> 6;
 *   1, 2, 3, 9, 11 -> 7; 4, 5, 10 -> y = +0x16 (halfword, signed) read before Record_height_probe(rec): equal -> 6, else y re-read before Map_probe_record_ceiling(rec): equal -> 7, else the effect record
 *   (Pool_take_small_effect, real: byte 0 := 5, +2 := 0x80, +3 := 0x40, the record's +0x14..+0x1B copied to +0x38), Pool_defer_class40_free(rec), Stage_pickup_drop_row(rec, rec + 0x14, signed byte +0xD), sound 0xA1;
 *   then the halfword +0xA := 0 and +0x4EA := 0. Below the limit: sound 0xA0 (the halfword +0x4EA stays). Flag 4 clear: sound 0xA2 if (s16)+0x4EA >= the limit else 0xA0, nothing stored.
 *   Every path that took the amount ends with +0x15E := 0x7FFF. The return value is 1.
 * The callees (Sound_queue_command_at, Record_height_probe, Map_probe_record_ceiling, Pool_defer_class40_free, Stage_pickup_drop_row) are recording doubles (wraps.h, test doubles of pc_functest only): the log of the calls, in order,
 * is compared with the model's; Pool_take_small_effect runs for real over the pool windows. The record at +0x16 can be changed by Record_height_probe's double (the asm reads it again before the second call).
 * Each double also records the memory its real callee reads at its entry (the sound's eight position bytes, the record inputs of the two probes, the bytes Stage_pickup_drop_row reads), compared with the model's at the same point of the asm; and what the real callee
 * then follows: for both probes the vector whose address is the word at +0x78 (null: nothing; else its three words, which Map_set_probe_vector copies), for Stage_pickup_drop_row the class Pool_class_of_id gives the byte +1, the class-selected table's stored address
 * (D_80098844 / Stage_class_40_kind_table / Stage_class_60_kind_table / Stage_class_E0_kind_table), its entry word [byte +2 * 4] and the descriptor row's first word [row * 16] that goes to Stage_pickup_spray (the four tables differ, so a wrong class shows; a class of none of the four reads nothing).
 * All of ps1ram and the scratchpad are compared after each call (sf_diff). Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "screenfix.h"
#include "wraps.h"

#include <stdint.h>
#include <stdlib.h>

s32 st00__Stg_take_hit_stagger_or_defeat(StgRec *rec);

#define REC 0x00170000u
#define REC_LEN 0x520u
#define TBLW 0x00171000u /* the 8 pointers of the descriptor table of class 0x40 (Stage_class_40_kind_table points here); the tables of 0x20, 0x60, 0xE0 follow at +0x20 each */
#define TBLW_LEN 0x80u
#define VECW 0x00174000u /* the vectors (three words) the word at +0x78 can point to */
#define VECW_LEN 0x40u
#define TAB_OFF 0x10u /* the descriptor rows of the tables of 0x20, 0x60, 0xE0 sit 0x10, 0x20, 0x30 bytes after those of class 0x40 */
#define AREA 0x00172000u /* the descriptor areas: id i at AREA + 0x1000 + 0x100 * i, rows of 16 bytes, row -128..127 */
#define AREA_LEN 0x2000u
#define AMT ((1u << 24) - 1u) /* the low 24 bits of the word at +0x4F4 */
#define TOP (1u << 31)
#define BITS 0x00098838u
#define POOL 0x000A3B40u
#define POOL_LEN (64u * 0x48u)
#define DTAB 0x0009884Cu
#define DTAB20 0x00098844u
#define DTAB60 0x00098928u
#define DTABE0 0x0009892Cu
#define PSMASK 0x1FFFFFu /* a PS1 address's offset into ps1ram */

enum { K_SND = 1, K_E6C, K_9448, K_187C, K_47228 };
typedef struct {
    int kind;
    u32 a, b;
    s32 c;
    u8 in[48]; /* the memory the real callee reads at its entry and follows (see ev_inputs) */
    unsigned nin;
} Ev;
#define MAXEV 16
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;
static Log *curlog;

typedef struct {
    u32 w;            /* +0x4F4 */
    u16 life, grp, cnt, st; /* +0x6E, +0x4E0, +0x4EA, +0xA (+0xB zero) */
    u8 id, f09;       /* +2, +9 */
    u8 cls;           /* +1, the animation set (its class picks Stage_pickup_drop_row's table) */
    u32 vec;          /* the offset of the vector the word at +0x78 points to (VECW + ...), 0 for none */
    s8 row;           /* +0xD */
    u8 d9;            /* the descriptor byte +9 */
    s16 y;            /* +0x16 */
    s32 r6c, r9448;   /* the doubles' results */
    int mut16;        /* the double of Record_height_probe stores `mutv` into +0x16 */
    s16 mutv;
    u32 bits[2];
} Case;

static const Case *cur;

/* The class Pool_class_of_id gives a byte +1 (the asm's four instructions, written again here: the doubles and the model share it). */
static u32 cls_of(u32 b) {
    if (b < 0x20u) {
        return b & 0x10u;
    }
    b &= 0xE0u;
    return b == 0xA0u ? 0x80u : b;
}
static u32 cls_tab(u32 cls) {
    return cls == 0x40u ? DTAB : (cls == 0x20u ? DTAB20 : (cls == 0x60u ? DTAB60 : (cls == 0xE0u ? DTABE0 : 0)));
}

static int cap_flaw; /* a flawed capture of the model (F_TAB_FIXED, F_VEC_NOCAP), set while a flawed model runs */

static u8 rd8(SfImg *w, u32 off) {
    return w != NULL ? sf_ld8(w, off) : ps1ram[off];
}
static u32 rd32(SfImg *w, u32 off) {
    u32 v;

    if (w != NULL) {
        return sf_ld32(w, off);
    }
    memcpy(&v, ps1ram + off, 4); /* PS1-layout */
    return v;
}
static void put(Ev *e, SfImg *w, u32 off, unsigned len) {
    unsigned j;

    for (j = 0; j < len; j++) {
        e->in[e->nin++] = rd8(w, off + j);
    }
}
static void put32(Ev *e, u32 v) {
    unsigned j;

    for (j = 0; j < 4; j++) {
        e->in[e->nin++] = (u8)(v >> (8 * j));
    }
}
/* the vector whose address is the word at +0x78 (zero: none): the three words Map_set_probe_vector copies */
static void put_vec(Ev *e, SfImg *w, u32 rec) {
    u32 v = rd32(w, rec + 0x78);

    if (v != 0 && cap_flaw != 2) {
        put(e, w, v & PSMASK, 12);
    }
}

/* The memory each real callee reads at its entry and follows, taken at the call: from ps1ram in the doubles (w == NULL), from the model's image in the model, so the same moment of the asm:
 * the sound copies the eight position bytes (Sound_queue_command_at(id, pos)); Record_height_probe and Map_probe_record_ceiling read the animation-set byte +1, the position +0x14..+0x1B and the vector
 * word +0x78 (Record_height_probe also the halfword +0x2E) and, through Map_set_probe_vector, the vector's three words; Stage_pickup_drop_row reads the bytes +1 and +2 and the position, and follows the table
 * the class of byte +1 selects: the table's stored address, the entry [byte +2 * 4] and the row's first word [row * 16]; Pool_defer_class40_free reads the slot address only. */
static void ev_inputs(Ev *e, SfImg *w) {
    e->nin = 0;
    switch (e->kind) {
    case K_SND:
        put(e, w, e->b, 8);
        break;
    case K_E6C:
        put(e, w, e->a + 1, 1);
        put(e, w, e->a + 0x14, 8);
        put(e, w, e->a + 0x2E, 2);
        put(e, w, e->a + 0x78, 4);
        put_vec(e, w, e->a);
        break;
    case K_9448:
        put(e, w, e->a + 1, 1);
        put(e, w, e->a + 0x14, 8);
        put(e, w, e->a + 0x78, 4);
        put_vec(e, w, e->a);
        break;
    case K_47228: {
        u32 cls = cls_of(rd8(w, e->a + 1)), tv, tab, ent, row;

        put(e, w, e->a + 1, 2);
        put(e, w, e->b, 8);
        e->in[e->nin++] = (u8)cls;
        tv = cap_flaw == 1 ? DTAB : cls_tab(cls);
        if (tv != 0) {
            tab = rd32(w, tv);
            ent = rd32(w, (tab & PSMASK) + 4u * rd8(w, e->a + 2));
            row = rd32(w, (ent & PSMASK) + (u32)(e->c * 16));
            put32(e, tab);
            put32(e, ent);
            put32(e, row);
        }
        break;
    }
    default:
        break;
    }
}

static void rec_ev(int kind, u32 a, u32 b, s32 c, SfImg *w) {
    if (curlog->n < MAXEV) {
        Ev *e = &curlog->e[curlog->n];

        memset(e, 0, sizeof(*e));
        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        ev_inputs(e, w);
    }
    curlog->n++;
}
static u32 off_of(const void *p) {
    return (u32)((const u8 *)p - ps1ram);
}
static void dsnd(s16 id, void *pos) {
    rec_ev(K_SND, (u32)(u16)id, off_of(pos), 0, NULL);
}
static s32 de6c(u8 *rec) {
    rec_ev(K_E6C, off_of(rec), 0, 0, NULL);
    if (cur->mut16) {
        memcpy(rec + 0x16, &cur->mutv, 2); /* PS1-layout */
    }
    return cur->r6c;
}
static long long dgen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_49448) {
        rec_ev(K_9448, off_of((const void *)(intptr_t)a), 0, 0, NULL);
        return cur->r9448;
    }
    return 0;
}
static void d47(void *r, void *p, s32 c) {
    rec_ev(K_47228, off_of(r), off_of(p), c, NULL);
}
static void dpool(int kind, long long a) {
    if (kind == FTP_187C) {
        rec_ev(K_187C, off_of((const void *)(intptr_t)a), 0, 0, NULL);
    }
}

static void windows(SfImg *m) {
    sf_add(m, REC, REC_LEN);
    sf_add(m, TBLW, TBLW_LEN);
    sf_add(m, VECW, VECW_LEN);
    sf_add(m, 0x00098920u, 0x20u);
    sf_add(m, AREA, AREA_LEN);
    sf_add(m, 0x00098830u, 0x20u);
    sf_add(m, 0x000987E0u, 0x40u);
    sf_add(m, POOL - 0x20u, POOL_LEN + 0x40u);
}

static u32 area_of(u32 id) {
    return AREA + 0x1000u + 0x100u * id;
}
static u32 desc_addr(const Case *c) {
    return area_of(c->id) + (u32)((s32)c->row * 16) + 9u;
}

static void build(SfImg *m, const Case *c) {
    u32 i;

    sf_reset(m);
    windows(m);
    sf_random(m);
    sf_st32(m, DTAB, PS1_KSEG0_BASE + TBLW);
    sf_st32(m, DTAB20, PS1_KSEG0_BASE + TBLW + 0x20u);
    sf_st32(m, DTAB60, PS1_KSEG0_BASE + TBLW + 0x40u);
    sf_st32(m, DTABE0, PS1_KSEG0_BASE + TBLW + 0x60u);
    for (i = 0; i < 8; i++) {
        sf_st32(m, TBLW + 4 * i, PS1_KSEG0_BASE + area_of(i));
        sf_st32(m, TBLW + 0x20u + 4 * i, PS1_KSEG0_BASE + area_of(i) + TAB_OFF);
        sf_st32(m, TBLW + 0x40u + 4 * i, PS1_KSEG0_BASE + area_of(i) + 2 * TAB_OFF);
        sf_st32(m, TBLW + 0x60u + 4 * i, PS1_KSEG0_BASE + area_of(i) + 3 * TAB_OFF);
    }
    sf_st8(m, desc_addr(c), c->d9);
    sf_st32(m, REC + 0x4F4, c->w);
    sf_st16(m, REC + 0x6E, c->life);
    sf_st16(m, REC + 0x4E0, c->grp);
    sf_st16(m, REC + 0x4EA, c->cnt);
    sf_st16(m, REC + 0xA, c->st);
    sf_st8(m, REC + 1, c->cls);
    sf_st8(m, REC + 2, c->id);
    sf_st32(m, REC + 0x78, c->vec != 0 ? PS1_KSEG0_BASE + c->vec : 0);
    sf_st8(m, REC + 9, c->f09);
    sf_st8(m, REC + 0xD, (u8)c->row);
    sf_st16(m, REC + 0x16, (u16)c->y);
    sf_st32(m, BITS, c->bits[0]);
    sf_st32(m, BITS + 4, c->bits[1]);
    sf_st32(m, 0x0009880Cu, 0);
    sf_st32(m, 0x000987E8u, 0xFFFFFFFFu);
}

static void set_scratch(void) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = sf_rng();

        memcpy(g_scratch + i, &v, 4);
    }
    sf_snapshot_scratch();
}

static int first_free(const Case *c) {
    int bank, i;

    for (bank = 0; bank < 2; bank++) {
        for (i = 0; i < 32; i++) {
            if (!(c->bits[bank] & (TOP >> i))) {
                return bank * 32 + i;
            }
        }
    }
    return -1;
}

/* flaws of the model (each must be rejected by some case) */
enum {
    F_NONE,
    F_MASK_ANY,     /* the damage-flag test uses 0x38000000 as "all three" */
    F_LE_LT,        /* life <= 0 as life < 0 */
    F_UNSIGNED_LIFE,/* the life compared unsigned */
    F_FB2_NEW,      /* +0xB2 := the new life */
    F_A_KEEP,       /* the amount is not replaced by the descriptor */
    F_ROW_U,        /* the row byte read unsigned */
    F_ID_FIRST,     /* a wrong table index: byte +9 instead of +2 */
    F_CMP_GT,       /* >= as > */
    F_CMP_U,        /* the compare unsigned */
    F_ADD_NO,       /* the counter is not added */
    F_CLR_NO,       /* the counter is not cleared */
    F_9_NO7,        /* state 9 does not go to 7 */
    F_5_NO,         /* state 5 is not probed */
    F_Y_STALE,      /* y not re-read before the second probe */
    F_Y_U,          /* y read unsigned */
    F_EQ2_SKIP,     /* the second probe is skipped */
    F_FX_3,         /* the effect record's +3 is 0x41 */
    F_FX_NOPOS,     /* the position is not copied */
    F_ARG_U,        /* the row byte passed to Stage_pickup_drop_row unsigned */
    F_15E_NO,       /* +0x15E not stored when the counter is below the limit */
    F_NOFLAG_ADD,   /* flag 4 clear path adds too */
    F_FLAGS2,       /* group flag 2 is not cleared */
    F_TAB_FIXED,    /* Stage_pickup_drop_row's followed table is always the class 0x40 one (a capture flaw) */
    F_VEC_NOCAP,    /* the probes' vector words are not captured (a capture flaw) */
    F_N
};

static void snd(SfImg *w, u32 id) {
    rec_ev(K_SND, id, REC + 0x14u, 0, w);
}

/* the asm in its order; `w` is the image the expectation is built on, reads and stores in the asm's order */
static void model(SfImg *w, const Case *c, int flaw, int *had) {
    u32 wd = sf_ld32(w, REC + 0x4F4);
    u32 a = wd & AMT;
    u32 old, life, g, lim, cnt, id, tab, ds;
    s32 d;
    int k;

    *had = 0;
    if (a == 0) {
        return;
    }
    if ((flaw == F_MASK_ANY ? (wd & 0x38000000u) != 0x38000000u : (wd & 0x38000000u) == 0)) {
        snd(w, 0xA3);
        return;
    }
    old = sf_ld16(w, REC + 0x6E);
    life = (old - a) & 0xFFFFu;
    sf_st16(w, REC + 0x6E, (u16)life);
    sf_st16(w, REC + 0xB2, (u16)(flaw == F_FB2_NEW ? life : old));
    id = sf_ld8(w, REC + 2);
    if (flaw == F_ID_FIRST) {
        id = sf_ld8(w, REC + 9);
    }
    d = flaw == F_ROW_U ? (s32)sf_ld8(w, REC + 0xD) : (s32)(s8)sf_ld8(w, REC + 0xD);
    tab = sf_ld32(w, DTAB) & 0x1FFFFFu;
    ds = (sf_ld32(w, tab + id * 4) & 0x1FFFFFu) + (u32)(d * 16);
    lim = sf_ld8(w, ds + 9) * 16u;
    if (flaw == F_UNSIGNED_LIFE ? life == 0 : (flaw == F_LE_LT ? (s16)life < 0 : (s16)life <= 0)) {
        g = sf_ld16(w, REC + 0x4E0);
        g = flaw == F_FLAGS2 ? (g | 4) : ((g & 0xFFFDu) | 4);
        sf_st16(w, REC + 0x4E0, (u16)g);
        if (flaw != F_A_KEEP) {
            a = lim;
        }
    }
    if (sf_ld16(w, REC + 0x4E0) & 4) {
        cnt = (sf_ld16(w, REC + 0x4EA) + (flaw == F_ADD_NO ? 0u : a)) & 0xFFFFu;
        sf_st16(w, REC + 0x4EA, (u16)cnt);
        if (flaw == F_CMP_GT ? (s16)cnt > (s32)lim : (flaw == F_CMP_U ? (u32)cnt >= lim : (s16)cnt >= (s32)lim)) {
            u32 st = sf_ld8(w, REC + 9);
            s32 y, r;

            snd(w, 0xA2);
            if (st == 0) {
                sf_st8(w, REC + 9, 6);
            } else if (st == 1 || st == 2 || st == 3 || (st == 9 && flaw != F_9_NO7) || st == 11) {
                sf_st8(w, REC + 9, 7);
            } else if (st == 4 || (st == 5 && flaw != F_5_NO) || st == 10) {
                y = flaw == F_Y_U ? (s32)sf_ld16(w, REC + 0x16) : (s32)(s16)sf_ld16(w, REC + 0x16);
                rec_ev(K_E6C, REC, 0, 0, w);
                if (c->mut16) {
                    sf_st16(w, REC + 0x16, (u16)c->mutv);
                }
                r = c->r6c;
                if (y == r) {
                    sf_st8(w, REC + 9, 6);
                } else {
                    if (flaw != F_Y_STALE) {
                        y = (s32)(s16)sf_ld16(w, REC + 0x16);
                    }
                    rec_ev(K_9448, REC, 0, 0, w);
                    if (flaw != F_EQ2_SKIP && y == c->r9448) {
                        sf_st8(w, REC + 9, 7);
                    } else {
                        k = first_free(c);
                        if (k >= 0) {
                            u32 e = POOL + (u32)k * 0x48u, i;

                            *had = 1;
                            sf_st32(w, BITS + 4u * (u32)(k / 32), c->bits[k / 32] | (TOP >> (k % 32)));
                            sf_st16(w, e + 2, 0);
                            sf_st32(w, e + 4, 0);
                            sf_st32(w, e + 8, 0);
                            sf_st32(w, e + 0xC, 0);
                            sf_st8(w, e + 6, 3);
                            sf_st32(w, e + 0x10, 0);
                            sf_st8(w, e + 0, 5);
                            sf_st8(w, e + 2, 0x80);
                            sf_st8(w, e + 3, flaw == F_FX_3 ? 0x41 : 0x40);
                            for (i = 0; i < 8 && flaw != F_FX_NOPOS; i++) {
                                sf_st8(w, e + 0x38 + i, sf_ld8(w, REC + 0x14 + i));
                            }
                        }
                        rec_ev(K_187C, REC, 0, 0, w);
                        rec_ev(K_47228, REC, REC + 0x14u, flaw == F_ARG_U ? (s32)(u8)sf_ld8(w, REC + 0xD) : (s32)(s8)sf_ld8(w, REC + 0xD), w);
                        snd(w, 0xA1);
                    }
                }
            }
            sf_st16(w, REC + 0xA, 0);
            if (flaw != F_CLR_NO) {
                sf_st16(w, REC + 0x4EA, 0);
            }
        } else {
            snd(w, 0xA0);
        }
    } else {
        cnt = sf_ld16(w, REC + 0x4EA);
        if (flaw == F_NOFLAG_ADD) {
            cnt = (cnt + a) & 0xFFFFu;
            sf_st16(w, REC + 0x4EA, (u16)cnt);
        }
        snd(w, (s16)cnt >= (s32)lim ? 0xA2 : 0xA0);
    }
    if (!(flaw == F_15E_NO && !(sf_ld16(w, REC + 0x4E0) & 4))) {
        sf_st16(w, REC + 0x15E, 0x7FFF);
    }
}

static unsigned n_cases, n_fx, n_nofx, n_snd[4], rej[F_N];
static unsigned n_cls[5], n_probe_null, n_probe_vec; /* effect-record paths by class (0x20, 0x40, 0x60, 0xE0, other); probe calls with a null / a non-null vector */

static int same_log(const Log *a, const Log *b) {
    unsigned i;

    if (a->n != b->n || a->n > MAXEV) {
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (a->e[i].kind != b->e[i].kind || a->e[i].a != b->e[i].a || a->e[i].b != b->e[i].b || a->e[i].c != b->e[i].c || a->e[i].nin != b->e[i].nin ||
            memcmp(a->e[i].in, b->e[i].in, a->e[i].nin) != 0) {
            return 0;
        }
    }
    return 1;
}

static void run(const Case *c, const char *what) {
    SfImg pre, want, alt;
    Log mlog, clog, alog;
    int had, flaw;
    u32 d;
    s32 ret;
    u32 amount;

    set_scratch();
    build(&pre, c);
    want = pre;
    memset(&mlog, 0, sizeof(mlog));
    cur = c;
    curlog = &mlog;
    model(&want, c, F_NONE, &had);
    sf_quiet = 1;
    for (flaw = 1; flaw < F_N; flaw++) {
        alt = pre;
        memset(&alog, 0, sizeof(alog));
        curlog = &alog;
        cap_flaw = flaw == F_TAB_FIXED ? 1 : (flaw == F_VEC_NOCAP ? 2 : 0);
        model(&alt, c, flaw, &had);
        cap_flaw = 0;
        if (sf_diff_img(&want, &alt) != 0 || !same_log(&mlog, &alog)) {
            rej[flaw]++;
        }
    }
    sf_quiet = 0;
    sf_to_ram(&pre);
    memset(&clog, 0, sizeof(clog));
    curlog = &clog;
    cur = c;
    ret = st00__Stg_take_hit_stagger_or_defeat((StgRec *)(ps1ram + REC));
    d = sf_diff(&want);
    if (d != 0) {
        fprintf(stderr, "st00 Stg_take_hit_stagger_or_defeat: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    FT_CHECK(d == 0);
    FT_CHECK(ret == 1);
    if (!same_log(&mlog, &clog)) {
        fprintf(stderr, "st00 Stg_take_hit_stagger_or_defeat: %s: the call log differs (%u vs %u calls)\n", what, clog.n, mlog.n);
    }
    FT_CHECK(same_log(&mlog, &clog));
    n_cases++;
    amount = c->w & AMT;
    if (amount != 0 && (c->w & 0x38000000u) == 0) {
        n_snd[3]++;
    }
    if (mlog.n != 0) {
        n_snd[0]++;
    }
    if (had) {
        n_fx++;
    }
    {
        unsigned i;

        for (i = 0; i < mlog.n && i < MAXEV; i++) {
            u32 cl = cls_of(c->cls);

            if (mlog.e[i].kind == K_187C && !had) {
                n_nofx++;
            }
            if (mlog.e[i].kind == K_47228) {
                n_cls[cl == 0x20u ? 0 : (cl == 0x40u ? 1 : (cl == 0x60u ? 2 : (cl == 0xE0u ? 3 : 4)))]++;
            }
            if (mlog.e[i].kind == K_E6C || mlog.e[i].kind == K_9448) {
                if (c->vec == 0) {
                    n_probe_null++;
                } else {
                    n_probe_vec++;
                }
            }
        }
    }
}

static u32 pick16(void) {
    switch (sf_rng() % 4u) {
    case 0:
        return sf_rng() % 4u;
    case 1:
        return sf_rng() % 0x30u;
    case 2:
        return 0x8000u + sf_rng() % 4u - 2u;
    default:
        return sf_rng() & 0xFFFFu;
    }
}

static void rand_case(Case *c) {
    u32 r;

    memset(c, 0, sizeof(*c));
    r = sf_rng();
    c->w = r % 7u == 0 ? 0 : ((r & AMT) % 3u == 0 ? sf_rng() % 0x30u : (sf_rng() % 2u ? sf_rng() & AMT : sf_rng() % 0x400u));
    switch (sf_rng() % 6u) {
    case 0:
        c->w |= 0x38000000u;
        break;
    case 1:
        c->w |= 0x08000000u << (sf_rng() % 3u);
        break;
    case 2:
        c->w |= (sf_rng() & 0xC7000000u);
        break;
    case 3:
        c->w |= 0x30000000u;
        break;
    default:
        c->w |= (sf_rng() % 8u) << 27;
        break;
    }
    if (sf_rng() % 12u == 0) {
        c->w = (c->w & (~AMT)) | (1u << (sf_rng() % 24u)); /* one bit of the amount: bits 16..23 alone make it nonzero though the halfwords see 0 */
    }
    c->life = (u16)pick16();
    c->grp = (u16)(sf_rng() & 0xFFFFu);
    if (sf_rng() % 3u == 0) {
        c->grp &= 0xFFFBu;
    }
    c->cnt = (u16)pick16();
    c->st = (u16)(sf_rng() % 3u ? sf_rng() % 4u : sf_rng());
    c->id = (u8)(sf_rng() % 8u);
    switch (sf_rng() % 9u) {
    case 0:
    case 1:
    case 2:
        c->cls = (u8)(0x40u | sf_rng() % 0x20u);
        break;
    case 3:
        c->cls = (u8)(0x20u | sf_rng() % 0x20u);
        break;
    case 4:
        c->cls = (u8)(0x60u | sf_rng() % 0x20u);
        break;
    case 5:
        c->cls = (u8)(0xE0u | sf_rng() % 0x20u);
        break;
    case 6:
        c->cls = (u8)(0x80u | sf_rng() % 0x40u); /* 0x80..0xBF: the class 0x80, no table */
        break;
    case 7:
        c->cls = (u8)(0xC0u | sf_rng() % 0x20u); /* 0xC0..0xDF: the class 0xC0, no table */
        break;
    default:
        c->cls = (u8)(sf_rng() % 0x20u); /* 0 or 0x10 */
        break;
    }
    c->vec = sf_rng() % 3u == 0 ? 0 : VECW + 4u * (sf_rng() % 11u);
    c->f09 = (u8)(sf_rng() % 14u);
    c->row = (s8)(sf_rng() % 3u ? (s32)(sf_rng() % 16u) - 8 : (s32)(sf_rng() & 0xFFu));
    c->d9 = (u8)(sf_rng() % 3u ? sf_rng() % 0x30u : sf_rng());
    c->y = (s16)(sf_rng() % 4u ? sf_rng() % 0x200u : sf_rng());
    switch (sf_rng() % 5u) {
    case 0:
        c->r6c = c->y;
        break;
    case 1:
        c->r6c = (s32)(u16)c->y; /* equal as a halfword, not as a signed value (negative y) */
        break;
    case 2:
        c->r6c = (s32)(sf_rng() & 0xFFFFFu);
        break;
    default:
        c->r6c = c->y + 1 + (s32)(sf_rng() % 3u);
        break;
    }
    switch (sf_rng() % 5u) {
    case 0:
        c->r9448 = c->y;
        break;
    case 1:
        c->r9448 = (s32)(u16)c->y;
        break;
    case 2:
        c->r9448 = c->y + 0x10000;
        break;
    default:
        c->r9448 = (s32)sf_rng();
        break;
    }
    if (sf_rng() % 4u == 0) {
        c->mut16 = 1;
        c->mutv = (s16)(sf_rng() % 2u ? (u32)c->r9448 : sf_rng());
    }
    c->bits[0] = sf_rng() % 3u == 0 ? 0xFFFFFFFFu : (sf_rng() % 2u ? sf_rng() : 0);
    c->bits[1] = sf_rng() % 3u == 0 ? 0xFFFFFFFFu : (sf_rng() % 2u ? sf_rng() : 0);
    if (sf_rng() % 3u == 0) {
        static const u8 st3[3] = {4, 5, 10};

        c->f09 = st3[sf_rng() % 3u];
    }
    if (sf_rng() % 2u == 0) {
        c->grp |= 4;
    }
    if (sf_rng() % 6u == 0) {
        c->bits[0] = c->bits[1] = 0xFFFFFFFFu;
    }
    /* aim some cases at the paths: a flag-4 set, the life gone or not */
    if (sf_rng() % 3u == 0) {
        c->life = (u16)((c->w & AMT) + sf_rng() % 3u - 1u); /* the life ends at -1, 0, 1 */
    }
    if (sf_rng() % 3u == 0) {
        c->cnt = (u16)(c->d9 * 16u - (c->w & AMT) + sf_rng() % 3u - 1u); /* the counter lands at the limit -1, 0, +1 */
    }
    if (sf_rng() % 3u == 0) {
        c->cnt = (u16)(c->d9 * 16u + sf_rng() % 3u - 1u);
    }
}

void functest_st00_Stg_take_hit_stagger_or_defeat(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    Case c;
    u32 i;
    unsigned f;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    ft_hook_Sound_queue_command_at = dsnd;
    ft_hook_Record_height_probe = de6c;
    ft_hook_Stage_pickup_drop_row = d47;
    ft_hook_pool = dpool;
    ft_gen_hook = dgen;
    /* literal rows */
    memset(&c, 0, sizeof(c));
    c.id = 2;
    c.cls = 0x40;
    c.d9 = 5;
    c.life = 100;
    c.grp = 0x5;
    c.w = 0x08000000u | 10u;
    run(&c, "flag 4 set, life 100 -> 90, counter 0 + 10 < 80: sound 0xA0");
    c.w = 0;
    run(&c, "no amount: nothing");
    c.w = 10u;
    run(&c, "an amount without a damage flag: sound 0xA3");
    c.w = 0x08000000u | 90u;
    c.life = 90;
    c.f09 = 4;
    c.y = 20;
    c.r6c = 7;
    c.r9448 = 8;
    c.d9 = 3;
    run(&c, "life 0: the descriptor's 48 is added, flag 4, state 4 with both probes off: the effect record");
    c.bits[0] = c.bits[1] = 0;
    c.vec = VECW + 8;
    run(&c, "the same with a vector at +0x78: its three words are followed");
    for (i = 0; i < 6; i++) {
        static const u8 cl[6] = {0x20, 0x60, 0xE0, 0x10, 0x80, 0xC0};

        c.cls = cl[i];
        run(&c, "the same for the other classes: the table the class selects (none for 0x10, 0x80, 0xC0)");
    }
    c.cls = 0x40;
    c.vec = 0;
    c.bits[0] = c.bits[1] = 0xFFFFFFFFu;
    run(&c, "the same with the pool full: no effect record, the pool release and the sound still run");
    c.r9448 = 20;
    run(&c, "the second probe equal: state 7");
    c.r6c = 20;
    run(&c, "the first probe equal: state 6");
    for (i = 0; i < 6000; i++) {
        rand_case(&c);
        run(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "st00 Stg_take_hit_stagger_or_defeat: cases %u effect-record %u no-record %u 0xA3 %u any-call %u\n", n_cases, n_fx, n_nofx, n_snd[3], n_snd[0]);
        for (f = 1; f < F_N; f++) {
            fprintf(stderr, "  flaw %u rejected %u times\n", f, rej[f]);
        }
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "  Stage_pickup_drop_row calls by class 0x20 %u 0x40 %u 0x60 %u 0xE0 %u other %u; probe calls with a null vector %u, with one %u\n", n_cls[0], n_cls[1], n_cls[2], n_cls[3], n_cls[4], n_probe_null, n_probe_vec);
    }
    FT_CHECK(n_fx > 100 && n_nofx > 50 && n_snd[3] > 100);
    for (f = 0; f < 5; f++) {
        FT_CHECK(n_cls[f] > 20);
    }
    FT_CHECK(n_probe_null > 100 && n_probe_vec > 100);
    for (f = 1; f < F_N; f++) {
        FT_CHECK(rej[f] > 0);
    }
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Record_height_probe = NULL;
    ft_hook_Stage_pickup_drop_row = NULL;
    ft_hook_pool = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
