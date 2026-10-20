/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `func_8010C35C` of the st00 overlay (src/ovl/st00/text_8010A9C8.c; the C symbol of the PC build is st00__func_8010C35C): the damage step of an
 * actor slot whose group sits at record +0x4E0. The expectation comes from the original asm (func_8010C35C.s of the matching build's split), read instruction by instruction and
 * written as `model()` over an image of the windows (screenfix.h), independent of the C:
 *   amount a = (word at +0x4F4) & its low 24 bits; 0: nothing. Else bits 0x38000000 of that word clear: sound 0xA3 (at the record's +0x14), nothing else. Else: +0xB2 := +0x6E (halfword, the
 *   old value), +0x6E -= a (halfword); if the result (as s16) is <= 0: group flags +0x4E0 := (flags & 0xFFFD) | 4 and a := (descriptor byte +9) * 16, the descriptor = (word at D_8009884C)[byte +2]
 *   (a PS1 address, then + (signed byte +0xD) * 16). Flag 4 (re-read) set: +0x4EA += a (halfword); if (s16)+0x4EA >= descriptor byte +9 * 16: sound 0xA2, then by the state byte +9: 0 -> 6;
 *   1, 2, 3, 9, 11 -> 7; 4, 5, 10 -> y = +0x16 (halfword, signed) read before func_80048E6C(rec): equal -> 6, else y re-read before func_80049448(rec): equal -> 7, else the effect record
 *   (func_80031618, real: byte 0 := 5, +2 := 0x80, +3 := 0x40, the record's +0x14..+0x1B copied to +0x38), func_8003187C(rec), func_80047228(rec, rec + 0x14, signed byte +0xD), sound 0xA1;
 *   then the halfword +0xA := 0 and +0x4EA := 0. Below the limit: sound 0xA0 (the halfword +0x4EA stays). Flag 4 clear: sound 0xA2 if (s16)+0x4EA >= the limit else 0xA0, nothing stored.
 *   Every path that took the amount ends with +0x15E := 0x7FFF. The return value is 1.
 * The callees (func_8001A050, func_80048E6C, func_80049448, func_8003187C, func_80047228) are recording doubles (wraps.h, test doubles of pc_functest only): the log of the calls, in order,
 * is compared with the model's; func_80031618 runs for real over the pool windows. The record at +0x16 can be changed by func_80048E6C's double (the asm reads it again before the second call).
 * Each double also records the memory its real callee reads at its entry (the sound's eight position bytes, the record inputs of the two probes, the bytes func_80047228 reads), compared with the model's at the same point of the asm. All of ps1ram and the scratchpad are compared after each call (sf_diff). Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "screenfix.h"
#include "wraps.h"

#include <stdint.h>
#include <stdlib.h>

s32 st00__func_8010C35C(StgRec *rec);

#define REC 0x00170000u
#define REC_LEN 0x520u
#define TBLW 0x00171000u /* the 8 pointers of the descriptor table (D_8009884C points here) */
#define AREA 0x00172000u /* the descriptor areas: id i at AREA + 0x1000 + 0x100 * i, rows of 16 bytes, row -128..127 */
#define AREA_LEN 0x2000u
#define AMT ((1u << 24) - 1u) /* the low 24 bits of the word at +0x4F4 */
#define TOP (1u << 31)
#define BITS 0x00098838u
#define POOL 0x000A3B40u
#define POOL_LEN (64u * 0x48u)
#define DTAB 0x0009884Cu

enum { K_SND = 1, K_E6C, K_9448, K_187C, K_47228 };
typedef struct {
    int kind;
    u32 a, b;
    s32 c;
    u8 in[16]; /* the memory the real callee reads at its entry (see ev_inputs) */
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
    s8 row;           /* +0xD */
    u8 d9;            /* the descriptor byte +9 */
    s16 y;            /* +0x16 */
    s32 r6c, r9448;   /* the doubles' results */
    int mut16;        /* the double of func_80048E6C stores `mutv` into +0x16 */
    s16 mutv;
    u32 bits[2];
} Case;

static const Case *cur;

/* The memory each real callee reads at its entry, taken at the call: from ps1ram in the doubles (w == NULL), from the model's image in the model, so the same moment of the asm:
 * the sound copies the eight position bytes (func_8001A050(id, pos)); func_80048E6C and func_80049448 read the animation-set byte +1, the position +0x14..+0x1B and the vector
 * word +0x78 (func_80048E6C also the halfword +0x2E); func_80047228 reads the bytes +1 and +2 and, through func_80046B34, the position; func_8003187C reads the slot address only. */
static void ev_inputs(Ev *e, SfImg *w) {
    u32 spans[4][2];
    unsigned ns = 0, i, j, n = 0;

    switch (e->kind) {
    case K_SND:
        spans[ns][0] = e->b, spans[ns++][1] = 8;
        break;
    case K_E6C:
        spans[ns][0] = e->a + 1, spans[ns++][1] = 1;
        spans[ns][0] = e->a + 0x14, spans[ns++][1] = 8;
        spans[ns][0] = e->a + 0x2E, spans[ns++][1] = 2;
        spans[ns][0] = e->a + 0x78, spans[ns++][1] = 4;
        break;
    case K_9448:
        spans[ns][0] = e->a + 1, spans[ns++][1] = 1;
        spans[ns][0] = e->a + 0x14, spans[ns++][1] = 8;
        spans[ns][0] = e->a + 0x78, spans[ns++][1] = 4;
        break;
    case K_47228:
        spans[ns][0] = e->a + 1, spans[ns++][1] = 2;
        spans[ns][0] = e->b, spans[ns++][1] = 8;
        break;
    default:
        break;
    }
    for (i = 0; i < ns; i++) {
        for (j = 0; j < spans[i][1]; j++) {
            e->in[n++] = w != NULL ? sf_ld8(w, spans[i][0] + j) : ps1ram[spans[i][0] + j];
        }
    }
    e->nin = n;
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
    sf_add(m, TBLW, 0x40u);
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
    for (i = 0; i < 8; i++) {
        sf_st32(m, TBLW + 4 * i, PS1_KSEG0_BASE + area_of(i));
    }
    sf_st8(m, desc_addr(c), c->d9);
    sf_st32(m, REC + 0x4F4, c->w);
    sf_st16(m, REC + 0x6E, c->life);
    sf_st16(m, REC + 0x4E0, c->grp);
    sf_st16(m, REC + 0x4EA, c->cnt);
    sf_st16(m, REC + 0xA, c->st);
    sf_st8(m, REC + 2, c->id);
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
    F_ARG_U,        /* the row byte passed to func_80047228 unsigned */
    F_15E_NO,       /* +0x15E not stored when the counter is below the limit */
    F_NOFLAG_ADD,   /* flag 4 clear path adds too */
    F_FLAGS2,       /* group flag 2 is not cleared */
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
        model(&alt, c, flaw, &had);
        if (sf_diff_img(&want, &alt) != 0 || !same_log(&mlog, &alog)) {
            rej[flaw]++;
        }
    }
    sf_quiet = 0;
    sf_to_ram(&pre);
    memset(&clog, 0, sizeof(clog));
    curlog = &clog;
    cur = c;
    ret = st00__func_8010C35C((StgRec *)(ps1ram + REC));
    d = sf_diff(&want);
    if (d != 0) {
        fprintf(stderr, "st00 func_8010C35C: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    FT_CHECK(d == 0);
    FT_CHECK(ret == 1);
    if (!same_log(&mlog, &clog)) {
        fprintf(stderr, "st00 func_8010C35C: %s: the call log differs (%u vs %u calls)\n", what, clog.n, mlog.n);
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
            if (mlog.e[i].kind == K_187C && !had) {
                n_nofx++;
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

void functest_st00_func_8010C35C(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    Case c;
    u32 i;
    unsigned f;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    ft_hook_func_8001A050 = dsnd;
    ft_hook_func_80048E6C = de6c;
    ft_hook_func_80047228 = d47;
    ft_hook_pool = dpool;
    ft_gen_hook = dgen;
    /* literal rows */
    memset(&c, 0, sizeof(c));
    c.id = 2;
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
        fprintf(stderr, "st00 func_8010C35C: cases %u effect-record %u no-record %u 0xA3 %u any-call %u\n", n_cases, n_fx, n_nofx, n_snd[3], n_snd[0]);
        for (f = 1; f < F_N; f++) {
            fprintf(stderr, "  flaw %u rejected %u times\n", f, rej[f]);
        }
    }
    FT_CHECK(n_fx > 100 && n_nofx > 50 && n_snd[3] > 100);
    for (f = 1; f < F_N; f++) {
        FT_CHECK(rej[f] > 0);
    }
    ft_hook_func_8001A050 = NULL;
    ft_hook_func_80048E6C = NULL;
    ft_hook_func_80047228 = NULL;
    ft_hook_pool = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
