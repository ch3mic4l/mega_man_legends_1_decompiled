/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `func_8010A844` of the st00 overlay (src/ovl/st00/text_80106B10.c, MATCHING since m7-swfix14; the C symbol of the PC build is st00__func_8010A844): the set-up of an actor
 * slot whose group sits at record +0x4E0 (the twin of func_80102410, group at +0x328). The expectation comes from the original asm, read instruction by instruction
 * (func_8010A844.s of the matching build's split): the halfwords +0x54 and +0x58 and the word +0x64 are cleared, the first byte is read before them and written back with bit 1 set in
 * the delay slot of the call func_8002F9C4(record, 0); the words +0x158 = 0x02000200 and +0x15C = 0x200 (the second a whole word, over +0x15E); the group: flags (+0x4E0) = 0x2E, +0x4E4
 * and +0x4E8 cleared, then (after the table word D_8009884C is loaded) +0x4F4 and +0x4F8; func_80036478(record + 0x504, descriptor byte +0xF, -0x60) with the descriptor =
 * (the word at D_8009884C)[byte +2] + (signed byte +0xD) * 16; then the halfword +0x1A is read, byte +2 and the table word are read a second time, the words +0x514 and +0x518 are cleared,
 * the halfword +0x51C = (+0x1A), +0x78 = the address of D_8011C1B4, +0x10 cleared and the descriptor byte +8 * 16 goes into +0x6E, +0xB0 and +0xB2 (the last in the delay slot of the test);
 * byte +3 & 0x7F == 0: y = func_80049448(record), else y = func_80048E6C(record): the word +0x20 = y << 16 (all 32 bits of the result shifted), the halfwords +0x51E and +0x16 = y, +8 = 1,
 * +9 = 1 (first case) or 0 (second); +0xA = 0 (the delay slot of the call) and func_800322A8(record, 1 or 0, 0); the halfword +0x15E = 0x4210.
 *
 * The callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only): one log record per call (callee, arguments as RAM offsets, a snapshot
 * of the record at the call), then the case's scripted effect (a byte stored into RAM after the n-th call of a callee: "the callee changed this byte"). The two height functions return the
 * case's value (all 32 bits). The expectation is `model()`, the asm in its order, with every read of memory at the point the asm does it. Independent of the model: (1) **literal rows**:
 * the call list and the stores as numbers, the expected complete image = the initial image plus those stores, compared byte for byte with the C's result and the unflawed model's
 * (a shared stray store must be rejected); (2) every byte outside the written ranges is unchanged. Placements: the record at several RAM offsets, among them ones where a store of the
 * function lands on the table word, the pointer-table entry or the descriptor byte that is read later (the order of reads and stores is then visible). Flawed models run on the same cases
 * and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st00__func_8010A844(StgRec *o);

#define TAB1 0x0009884Cu /* D_8009884C: the PS1 address of the pointer table */
#define PT 0x001A0000u   /* the pointer table: 256 words, one PS1 address per object type; 1,024 are filled so that a mutated table word still reads valid entries */
#define DB 0x00182000u   /* the descriptors: four areas of 0x1000 bytes, the base 0x800 into each (the index byte is signed, 16 bytes a step) */
#define SZ_R 0x540u
#define MAXCALL 6
#define DADDR 0x0011C1B4u /* D_8011C1B4 */

typedef unsigned long long U64;

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;
typedef struct {
    int kind;
    u32 nth, addr;
    u8 val;
} Mut;
typedef struct {
    const char *name;
    u32 rec;
    s8 d;        /* +0xD */
    u8 t;        /* +2 */
    u8 c0;       /* +0 */
    u8 c3;       /* +3 */
    u16 h1a;     /* +0x1A */
    u8 hF, h8;   /* the descriptor bytes +0xF and +8 */
    s32 ret;     /* the value func_80049448 / func_80048E6C return */
    Mut mut[3];
    u32 nmut;
} Case;
typedef struct {
    u32 off, len;
    U64 val;
    int rel;
} St;
typedef struct {
    int kind;
    long long v[3];
} Ex;
typedef struct {
    Case cs;
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[48];
} Lit;

enum {
    F_NONE, F_D_UNSIGNED, F_STRIDE8, F_CALL_ORDER, F_C0_AFTER, F_T_STALE, F_TAB_STALE, F_V_EARLY, F_H_EARLY, F_SHIFT3, F_COND_FULL, F_SWAP_BRANCH, F_NO_51E, F_Y_SHIFT15,
    F_ANIM_SWAP, F_STRAY, F_NO_64, F_A_KEPT, F_78_WRONG, F_ARG_C, F_15E_EARLY, F_FLAGS_2F, F_NO_10, F_9_ONE, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "+0xD read unsigned", "descriptor stride 8", "callees swapped", "+0 read after the callee", "stale +2 for the height",
                                               "stale table word for the height", "+0x1A read before the callee", "descriptor +8 read before the callee", "height << 3",
                                               "+3 tested whole", "branches swapped", "+0x51E not stored", "y shifted by 15", "animation argument swapped", "stray RAM store",
                                               "+0x64 not cleared", "+0xA kept", "+0x78 wrong", "func_80036478 third argument 0x60", "+0x15E stored before the animation call",
                                               "group flags 0x2F", "+0x10 not cleared", "+9 always 1"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[FTG_N]; /* by the callee's FTG_ number */
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x10A844u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}
static u32 rb(u32 off) {
    return ps1ram[off];
}
static void wb(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL) {
        return 0;
    }
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long call(int kind, long long a, long long b, long long c) {
    Call *r;
    u32 n = nth_of[kind]++, i;

    if (curlog->n < MAXCALL) {
        r = &curlog->c[curlog->n];
        memset(r, 0, sizeof(*r));
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, ps1ram + cur_rec, SZ_R);
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].addr] = cur->mut[i].val;
        }
    }
    return (kind == FTG_49448 || kind == FTG_8E6C) ? (long long)cur->ret : 0;
}

static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_F9C4:
        return call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    case FTG_6478:
    case FTG_22A8:
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    case FTG_49448:
    case FTG_8E6C:
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    default:
        return 0;
    }
}
static void install(void) {
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
}

/* the descriptor of type `t`, index `d`: the table word D_8009884C -> PT -> the area base, + d * 16 */
static u32 desc_of(u32 tab, u32 t, s32 d, int stride16) {
    u32 p = rd32((tab & 0x1FFFFFu) + t * 4) & 0x1FFFFFu;

    return p + (u32)(d * (stride16 ? 16 : 8));
}

/* func_8010A844.s: the asm in its order */
static void model(u32 o) {
    u32 s = o + 0x4E0, c0, t, tab, a1, v, t2, tab2, h, c3, v1;
    s32 d, d2;
    long long r;
    int cond;

    c0 = rb(o);
    wr16(o + 0x54, 0);
    wr16(o + 0x58, 0);
    if (flaw != F_NO_64) {
        wr32(o + 0x64, 0);
    }
    if (flaw == F_CALL_ORDER) {
        /* the callees are swapped: func_80036478 first, taking the values the asm takes after func_8002F9C4 */
        t = rb(o + 2);
        tab = rd32(TAB1);
        d = flaw == F_D_UNSIGNED ? (s32)rb(o + 0xD) : (s32)(s8)rb(o + 0xD);
        a1 = rb(desc_of(tab, t, d, 1) + 0xF);
        call(FTG_6478, o + 0x504, a1, 0xFFFFFFA0u);
        wb(o, c0 | 2);
        call(FTG_F9C4, o, 0, 0);
    } else {
        if (flaw == F_C0_AFTER) {
            call(FTG_F9C4, o, 0, 0);
            wb(o, rb(o) | 2);
        } else {
            wb(o, c0 | 2); /* the delay slot of the jal */
            call(FTG_F9C4, o, 0, 0);
        }
    }
    t = rb(o + 2);
    wr32(o + 0x158, 0x02000200);
    wr32(o + 0x15C, 0x200);
    wr16(s, flaw == F_FLAGS_2F ? 0x2F : 0x2E);
    wr32(s + 4, 0);
    wr32(s + 8, 0);
    tab = rd32(TAB1);
    wr32(s + 0x14, 0);
    wr32(s + 0x18, 0);
    if (flaw != F_CALL_ORDER) {
        d = flaw == F_D_UNSIGNED ? (s32)rb(o + 0xD) : (s32)(s8)rb(o + 0xD); /* lb 0xD(s0) */
        a1 = rb(desc_of(tab, t, d, flaw != F_STRIDE8) + 0xF);
        v = 0;
        h = 0;
        if (flaw == F_V_EARLY) {
            v = rd16(o + 0x1A);
        }
        if (flaw == F_H_EARLY) {
            h = rb(desc_of(tab, t, d, 1) + 8);
        }
        call(FTG_6478, o + 0x504, a1, flaw == F_ARG_C ? 0x60u : 0xFFFFFFA0u);
    } else {
        v = 0;
        h = 0;
    }
    if (flaw != F_V_EARLY) {
        v = rd16(o + 0x1A);
    }
    t2 = (flaw == F_T_STALE) ? t : rb(o + 2);
    wr32(s + 0x34, 0);
    wr32(s + 0x38, 0);
    wr16(s + 0x3C, v);
    tab2 = (flaw == F_TAB_STALE) ? tab : rd32(TAB1);
    d2 = flaw == F_D_UNSIGNED ? (s32)rb(o + 0xD) : (s32)(s8)rb(o + 0xD);
    if (flaw != F_H_EARLY) {
        h = rb(desc_of(tab2, t2, d2, flaw != F_STRIDE8) + 8);
    }
    wr32(o + 0x78, flaw == F_78_WRONG ? (PS1_KSEG0_BASE | (DADDR + 4u)) : (PS1_KSEG0_BASE | DADDR));
    c3 = rb(o + 3);
    if (flaw != F_NO_10) {
        wr32(o + 0x10, 0);
    }
    v1 = (h << (flaw == F_SHIFT3 ? 3 : 4)) & 0xFFFFu;
    wr16(o + 0x6E, v1);
    wr16(o + 0xB0, v1);
    wr16(o + 0xB2, v1);
    cond = flaw == F_COND_FULL ? (c3 == 0) : ((c3 & 0x7F) == 0);
    if (flaw == F_SWAP_BRANCH) {
        cond = !cond;
    }
    if (cond) {
        r = call(FTG_49448, o, 0, 0);
    } else {
        r = call(FTG_8E6C, o, 0, 0);
    }
    wr32(o + 0x20, ((u32)r << (flaw == F_Y_SHIFT15 ? 15 : 16)));
    if (flaw != F_NO_51E) {
        wr16(o + 0x51E, (u32)r);
    }
    wr16(o + 0x16, (u32)r);
    wb(o + 8, 1);
    wb(o + 9, (cond || flaw == F_9_ONE) ? 1 : 0);
    if (flaw != F_A_KEPT) {
        wr16(o + 0xA, 0);
    }
    if (flaw == F_15E_EARLY) {
        wr16(o + 0x15E, 0x4210);
    }
    call(FTG_22A8, o, flaw == F_ANIM_SWAP ? (cond ? 0 : 1) : (cond ? 1 : 0), 0);
    wr16(o + 0x15E, 0x4210);
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static u32 desc_addr(u32 t, s32 d) {
    return DB + (t & 3u) * 0x1000u + 0x800u + (u32)(d * 16);
}
static void setup(const Case *cs) {
    u32 i, o = cs->rec;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    /* the fixtures first, the record over them: an overlapping placement sees the record's bytes */
    wr32(TAB1, PS1_KSEG0_BASE | PT);
    for (i = 0; i < 1024; i++) {
        wr32(PT + i * 4, PS1_KSEG0_BASE | (DB + (i & 3u) * 0x1000u + 0x800u));
    }
    wb(desc_addr(cs->t, cs->d) + 0xF, cs->hF);
    wb(desc_addr(cs->t, cs->d) + 8, cs->h8);
    wb(o, cs->c0);
    wb(o + 2, cs->t);
    wb(o + 3, cs->c3);
    wb(o + 0xD, (u8)cs->d);
    wr16(o + 0x1A, cs->h1a);
}

static int logs_equal(const Log *a, const Log *b) {
    u32 i;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n && i < MAXCALL; i++) {
        if (memcmp(&a->c[i], &b->c[i], sizeof(Call)) != 0) {
            return 0;
        }
    }
    return 1;
}
static void dump_log(const char *who, const Log *l) {
    u32 i;

    fprintf(stderr, "  %s: %u calls:", who, l->n);
    for (i = 0; i < l->n && i < MAXCALL; i++) {
        fprintf(stderr, " %d(%lld,%lld,%lld)", l->c[i].kind, l->c[i].v[0], l->c[i].v[1], l->c[i].v[2]);
    }
    fprintf(stderr, "\n");
}
static void dump_snap(const Log *a, const Log *b) {
    u32 i, k;

    for (i = 0; i < a->n && i < b->n && i < MAXCALL; i++) {
        for (k = 0; k < SZ_R; k++) {
            if (a->c[i].rec[k] != b->c[i].rec[k]) {
                fprintf(stderr, "  call %u: record byte +0x%X: %02X vs %02X\n", i, k, a->c[i].rec[k], b->c[i].rec[k]);
                return;
            }
        }
    }
}
static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "func_8010A844: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* every byte outside the function's written ranges (and the bytes a scripted effect names) equals the initial image */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, o = cs->rec;
    static const u32 W[][2] = {{0x00, 1}, {0x08, 4}, {0x10, 4}, {0x16, 2}, {0x20, 4}, {0x54, 2}, {0x58, 2}, {0x64, 4}, {0x6E, 2}, {0x78, 4}, {0xB0, 4}, {0x158, 8},
                               {0x4E0, 2}, {0x4E4, 8}, {0x4F4, 8}, {0x514, 8}, {0x51C, 4}};
    u32 k;

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    for (k = 0; k < sizeof(W) / sizeof(W[0]); k++) {
        memcpy(tmp2_ram + o + W[k][0], init + o + W[k][0], W[k][1]);
    }
    for (i = 0; i < cs->nmut; i++) {
        tmp2_ram[cs->mut[i].addr] = init[cs->mut[i].addr];
    }
    return memcmp(tmp2_ram, init, PS1_RAM_SIZE) == 0;
}

static int ncases, nlit, ncontrols;
static int rejected[F_NFLAW];

static void apply_st(u8 *ram, const Case *cs, const St *x) {
    u32 o = x->off + (x->rel ? cs->rec : 0), k;

    for (k = 0; k < x->len; k++) {
        ram[o + k] = (u8)(x->val >> (8 * k));
    }
}

static void run_c(const Case *cs) {
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    cur = cs;
    cur_rec = cs->rec;
    curlog = &c_log;
    memset(&c_log, 0, sizeof(c_log));
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st00__func_8010A844((StgRec *)(ps1ram + cs->rec));
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}
static void run_model(const Case *cs, int f) {
    cur = cs;
    cur_rec = cs->rec;
    curlog = &m_log;
    memset(&m_log, 0, sizeof(m_log));
    memset(nth_of, 0, sizeof(nth_of));
    flaw = f;
    model(cs->rec);
    flaw = 0;
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}

static void check_case(const Case *cs, int with_flaws, const Lit *lit) {
    int f;

    setup(cs);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n == 4);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    if (lit != NULL) {
        u32 i, j;
        int ok = c_log.n == lit->nex;

        for (i = 0; ok && i < lit->nex; i++) {
            ok = c_log.c[i].kind == lit->ex[i].kind;
            for (j = 0; ok && j < 3; j++) {
                ok = c_log.c[i].v[j] == lit->ex[i].v[j];
            }
        }
        if (!ok) {
            fprintf(stderr, "func_8010A844: literal row \"%s\": the call list differs\n", cs->name);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (i = 0; i < lit->nst; i++) {
            apply_st(exp_ram, cs, &lit->st[i]);
        }
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        nlit++;
        {
            static const u32 POS[] = {0x1F0010u, 0u, PS1_RAM_SIZE - 1u};
            u32 k;

            for (k = 0; k < 3; k++) { /* a stray byte anywhere must be seen by the literal comparison */
                memcpy(tmp_ram, c_ram, PS1_RAM_SIZE);
                tmp_ram[POS[k]] ^= 1;
                ncontrols++;
                FT_CHECK(memcmp(tmp_ram, exp_ram, PS1_RAM_SIZE) != 0);
            }
        }
    }
    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f] > 40)) {
            continue;
        }
        setup(cs);
        memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
        run_model(cs, f);
        if (f == F_NONE) {
            int eq = logs_equal(&c_log, &m_log) && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0;

            if (!eq) {
                fprintf(stderr, "func_8010A844: %s (rec 0x%X, d %d): the C and the asm model differ\n", cs->name, cs->rec, cs->d);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
                dump_snap(&c_log, &m_log);
                report_diff(cs->name, "model vs C", m_ram, c_ram);
            }
            FT_CHECK(eq);
            FT_CHECK(outside_unchanged(m_ram, init_ram, cs));
            if (lit != NULL) {
                FT_CHECK(memcmp(m_ram, exp_ram, PS1_RAM_SIZE) == 0);
                memcpy(tmp_ram, c_ram, PS1_RAM_SIZE); /* a shared stray store: equal for C and model, rejected by the literal image */
                memcpy(tmp2_ram, m_ram, PS1_RAM_SIZE);
                tmp_ram[0x1F0010] ^= 1;
                tmp2_ram[0x1F0010] ^= 1;
                FT_CHECK(memcmp(tmp_ram, tmp2_ram, PS1_RAM_SIZE) == 0);
                FT_CHECK(memcmp(tmp_ram, exp_ram, PS1_RAM_SIZE) != 0);
                ncontrols++;
            }
        } else if (!logs_equal(&c_log, &m_log) || memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
}

/* ---- the literal rows ---- */
#define O0 0x00140000u

static void st(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->st[l->nst++] = (St){off, len, val, rel};
}
static void ex(Lit *l, int kind, long long a, long long b, long long c) {
    Ex *e = &l->ex[l->nex++];

    e->kind = kind;
    e->v[0] = a;
    e->v[1] = b;
    e->v[2] = c;
}
/* a row on the random image: all the stores of the function as numbers */
static void row(Lit *l, const char *name, u32 rec, s8 d, u8 t, u8 c0, u8 c3, u16 h1a, u8 hF, u8 h8, s32 ret) {
    int first = (c3 & 0x7F) == 0;
    u32 y16 = (u32)ret & 0xFFFFu;

    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.d = d;
    l->cs.t = t;
    l->cs.c0 = c0;
    l->cs.c3 = c3;
    l->cs.h1a = h1a;
    l->cs.hF = hF;
    l->cs.h8 = h8;
    l->cs.ret = ret;
    ex(l, FTG_F9C4, rec, 0, 0);
    ex(l, FTG_6478, rec + 0x504, hF, 0xFFFFFFA0LL);
    ex(l, first ? FTG_49448 : FTG_8E6C, rec, 0, 0);
    ex(l, FTG_22A8, rec, first ? 1 : 0, 0);
    st(l, 0x00, 1, (u8)(c0 | 2), 1);
    st(l, 0x54, 2, 0, 1);
    st(l, 0x58, 2, 0, 1);
    st(l, 0x64, 4, 0, 1);
    st(l, 0x158, 4, 0x02000200, 1);
    st(l, 0x15C, 4, 0x200, 1);
    st(l, 0x4E0, 2, 0x2E, 1);
    st(l, 0x4E4, 4, 0, 1);
    st(l, 0x4E8, 4, 0, 1);
    st(l, 0x4F4, 4, 0, 1);
    st(l, 0x4F8, 4, 0, 1);
    st(l, 0x514, 4, 0, 1);
    st(l, 0x518, 4, 0, 1);
    st(l, 0x51C, 2, h1a, 1);
    st(l, 0x78, 4, PS1_KSEG0_BASE | DADDR, 1);
    st(l, 0x10, 4, 0, 1);
    st(l, 0x6E, 2, (u32)h8 << 4, 1);
    st(l, 0xB0, 2, (u32)h8 << 4, 1);
    st(l, 0xB2, 2, (u32)h8 << 4, 1);
    st(l, 0x20, 4, (U64)((u32)ret << 16), 1);
    st(l, 0x51E, 2, y16, 1);
    st(l, 0x16, 2, y16, 1);
    st(l, 0x08, 1, 1, 1);
    st(l, 0x09, 1, first ? 1 : 0, 1);
    st(l, 0x0A, 2, 0, 1);
    st(l, 0x15E, 2, 0x4210, 1);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0xA5, PS1_RAM_SIZE);
    row(&l, "first branch, negative index", O0, -3, 5, 0x04, 0x00, 0x1234, 0x21, 0x7F, 0x0123);
    check_case(&l.cs, 1, &l);
    row(&l, "first branch, byte 3 = 0x80 (bit 7 is masked)", O0, 127, 0xFF, 0xFF, 0x80, 0xFFFF, 0xFF, 0xFF, -0x1234);
    check_case(&l.cs, 1, &l);
    row(&l, "second branch, byte 3 = 1", O0, -128, 0, 0x00, 0x01, 0x0000, 0x00, 0x00, 0x7FFF8000);
    check_case(&l.cs, 1, &l);
    row(&l, "first branch, type 4 (wraps to area 0), result beyond a halfword", O0, 0, 4, 0x01, 0x7F, 0x8765, 0x80, 0x01, (s32)0xABCD8001u);
    check_case(&l.cs, 1, &l);
    row(&l, "second branch, byte 3 = 0xFF", 0x00100000u, 1, 3, 0x7E, 0xFF, 0x00FF, 0x10, 0x20, 0x0000);
    check_case(&l.cs, 1, &l);
}

/* ---- the sweep ---- */
static const s8 DS[] = {0, -1, 1, 2, -2, 127, -128, 5, -64};
static const s32 RETS[] = {0, 1, -1, 0x7FFF, -0x8000, 0x8000, 0x12345678, INT32_MIN, (s32)0xFFFF0001, 0x00010000, 0x5A5A};

static void sweep(u32 n) {
    u32 i;
    /* the stores before the first lookup, then before the second, then the mutations' targets */
    static const u32 E1[] = {0x54, 0x58, 0x64, 0x158, 0x15C, 0x4E0, 0x4E4, 0x4E8, 0x4F4, 0x4F8};
    static const u32 E2[] = {0x54, 0x58, 0x64, 0x158, 0x15C, 0x4E0, 0x4E4, 0x4E8, 0x4F4, 0x4F8, 0x514, 0x518, 0x51C};

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng(), dsc, x;

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.d = ((r & 7u) == 0) ? (s8)(r >> 8) : DS[(r >> 3) % 9u];
        cs.t = ((r >> 12) & 3u) == 0 ? (u8)(r >> 14) : (u8)((r >> 14) & 0x1F);
        cs.c0 = (u8)(r >> 20);
        cs.c3 = (((r2 >> 24) & 3u) == 0) ? (u8)(((r2 >> 26) & 1u) << 7) : (u8)(r2 >> 20);
        cs.h1a = (u16)(r2 >> 4);
        cs.hF = (u8)r2;
        cs.h8 = (u8)(r2 >> 8);
        cs.ret = ((r3 & 3u) == 0) ? (s32)(rng()) : RETS[(r3 >> 2) % 11u];
        dsc = desc_addr(cs.t, cs.d);
        /* placements: far away, or a store of the function on the descriptor byte that is read later (the table word and its entries are never overwritten: a constant there is no valid address) */
        switch ((r2 >> 28) % 7u) {
        case 0: cs.rec = 0x00140000u; break;
        case 1: cs.rec = 0x00100000u; break;
        case 2: cs.rec = (dsc + 0xFu) - E1[(r3 >> 8) % 10u]; break;
        case 3: cs.rec = (dsc + 8u) - E1[(r3 >> 8) % 10u]; break;
        case 4: cs.rec = (dsc + 0xFu) - E2[(r3 >> 8) % 13u]; break;
        case 5: cs.rec = (dsc + 8u) - E2[(r3 >> 8) % 13u]; break;
        default: cs.rec = (desc_addr(cs.t, 0) + 0xFu) - E2[(r3 >> 8) % 13u]; break; /* the record on the descriptor area, the index byte decides */
        }
        cs.rec &= ~3u; /* the real record is a word-aligned struct (UBSan alignment); an overlapping placement stays 4-aligned */
        if (cs.rec + SZ_R >= PS1_RAM_SIZE) {
            cs.rec = 0x00140000u;
        }
        cs.nmut = 0;
        x = r3 >> 16;
        if ((x & 3u) != 0u) { /* a callee changes a byte after its call */
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = (x & 4u) ? FTG_6478 : FTG_F9C4;
            m->nth = 0;
            switch ((x >> 3) % 8u) {
            case 0: m->addr = cs.rec + 2; break;
            case 1: m->addr = cs.rec + 3; break;
            case 2: m->addr = cs.rec + 0xD; break;
            case 3: m->addr = cs.rec + 0x1A + ((x >> 8) & 1u); break;
            case 4: m->addr = TAB1 + ((x >> 8) & 1u); break; /* the table word moves within the filled entries */
            case 5: m->addr = PT + (u32)cs.t * 4u + ((x >> 8) & 1u); break; /* an entry moves within RAM */
            case 6: m->addr = dsc + (((x >> 8) & 1u) ? 0xFu : 8u); break;
            default: m->addr = cs.rec + 0x4E0 + ((x >> 8) & 0x3Fu); break;
            }
            m->val = (u8)(r >> 5);
            if (m->addr == TAB1) {
                m->val &= 0xFCu;
            } else if (m->addr == TAB1 + 1u) {
                m->val &= 3u;
            }
            if (((x >> 12) & 1u) != 0u) {
                Mut *m2 = &cs.mut[cs.nmut++];

                m2->kind = FTG_6478;
                m2->nth = 0;
                m2->addr = dsc + (((x >> 13) & 1u) ? 0xFu : 8u);
                m2->val = (u8)(r2 >> 3);
            }
        }
        check_case(&cs, 1, NULL);
    }
}

void functest_st00_func_8010A844(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    literal_rows();
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    sweep(6000);
    FT_CHECK(ft_gen_hook == NULL);
    printf("func_8010A844: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_D_UNSIGNED; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_D_UNSIGNED; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "func_8010A844: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
