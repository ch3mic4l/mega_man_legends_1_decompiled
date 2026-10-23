/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `func_8010FE4C` of the st05 overlay (src/ovl/st05/text_8010C8A0.c, MATCHING since m7-swfix14; the C symbol of the PC build is st05__func_8010FE4C): the init of a stage
 * object (the Leave choice of the SUPPORT screen's scene, handler of the table at D_80130638 that func_80104774 steps): sets bit 1 of the first byte, calls the bank wrapper
 * func_8002F9C4 on the record with its byte +3 (the address, when not 0), stores the words 0x158 and 0x15C and the halfword 0x15E, clears the sub-record at +0x368 (halfword +0, word +4,
 * halfwords +0xA, +0xE) and sets its +0xC and +0x10 (-0xDFC, 0x190), clears the halfwords 0x54, 0x58, 0x6E, 0xB0, 0xB2 and the words 0x44, 0x48, 0x78, 0x10, sets +8 = 1, +9 = 0, the
 * halfword +0xA = 0 (in the delay slot of the call that follows), calls func_800322A8(record, 2, 0) and the object's per-frame step func_8010FF58(record).
 * Not reproduced (documented in the function's comment): the original copies the position words +0x1C..+0x28 to its outgoing-argument area before func_800322A8; that function reads three
 * arguments, so the copy has no effect the test could see (it reads, never writes, game memory).
 *
 * The three callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook`, FTG_F9C4, FTG_22A8, and FTG_ST05_FF58, an FTG_D double of the overlay's own C function; test doubles of
 * pc_functest only): one log record per call (callee, arguments as RAM offsets, a snapshot of the record), then the case's scripted effect (a byte stored into RAM after the n-th call of a
 * callee: "the callee changed this byte"). The expectation is `model()`, the asm in its order (the first byte is read before the first call, the byte +3 before it as well, every store of the
 * second part after the first call, the halfword +0xA before the second call). The call log (count, order, arguments, snapshots) and the final 2 MiB image must equal the C run's.
 * Independent of the model: (1) **literal rows**: the call list and the stores as numbers, the expected complete image = the initial image plus those stores, compared byte for byte with the
 * C's result and the unflawed model's (a shared stray store must be rejected); (2) every byte outside the written ranges is unchanged. Flawed models (the first byte read after the call,
 * the second argument always the address, the stores before the first call, +0xA stored after the second call, a wrong constant, swapped calls, a stray store) run on the same cases and
 * **must each be rejected** at least once. */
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

void st05__func_8010FE4C(StgRec *obj);
/* the target has the production type (include/ovl/st05obj.h) and the dispatch type of the state table D_80131320 */
_Static_assert(FT_SAME_TYPE(st05__func_8010FE4C, func_8010FE4C), "st05__func_8010FE4C vs func_8010FE4C");
_Static_assert(FT_SAME_TYPE(st05__func_8010FE4C, StgFn), "st05__func_8010FE4C vs StgFn");

#define SZ_R 0x380u
#define MAXCALL 6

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
    u8 f03;
    Mut mut[2];
    u32 nmut;
} Case;
typedef struct {
    u32 off, len;
    U64 val;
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
    F_NONE, F_F00_AFTER, F_ARG_ALWAYS, F_STORES_EARLY, F_0A_LATE, F_74_WRONG, F_CALLS_SWAPPED, F_08_ZERO, F_10_NOT_CLEARED, F_22A8_ARG, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "first byte read after the callee", "second argument always the address", "the second part stored before the first call",
                                               "+0xA stored after func_800322A8", "sub +0xC = -0xDFB", "the two calls swapped", "+8 = 0", "+0x10 not cleared", "func_800322A8(rec, 2, 1)",
                                               "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[FTG_N + 1]; /* by hook kind: the kinds grew past 64 (pc-san) */
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x10FE4Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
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

static void call(int kind, long long a, long long b, long long c) {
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
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_F9C4) {
        call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    } else if (kind == FTG_22A8) {
        call(kind, hoff((const void *)(intptr_t)a), b, c);
    } else if (kind == FTG_ST05_FF58) {
        call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return 0;
}
static void install(void) {
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
}

/* the stores after the first call (and, in the flawed model F_STORES_EARLY, before it) */
static void second_part(u32 o, u32 s) {
    wr32(o + 0x158, 0x02000200);
    wr32(o + 0x15C, 0x200);
    wr16(o + 0x15E, 0x4210);
    wr16(s, 0);
    wr32(s + 4, 0);
    wr16(s + 0xC, flaw == F_74_WRONG ? 0xF205 : 0xF204);
    wr16(s + 0x10, 0x190);
    wr16(s + 0xE, 0);
    wr16(s + 0xA, 0);
    wr16(o + 0x54, 0);
    wr16(o + 0x58, 0);
    wr32(o + 0x44, 0);
    wr32(o + 0x48, 0);
    wr16(o + 0x6E, 0);
    wr16(o + 0xB0, 0);
    wr16(o + 0xB2, 0);
    wr32(o + 0x78, 0);
    if (flaw != F_10_NOT_CLEARED) {
        wr32(o + 0x10, 0);
    }
    wb(o + 8, flaw == F_08_ZERO ? 0 : 1);
    wb(o + 9, 0);
}

/* func_8010FE4C.s: the asm in its order */
static void model(u32 o) {
    u32 s = o + 0x368, f03, a1;

    if (flaw != F_F00_AFTER) {
        wb(o, rb(o) | 2); /* lbu, ori, sb: before the first call */
    }
    f03 = rb(o + 3); /* lbu before the call */
    a1 = (f03 != 0 || flaw == F_ARG_ALWAYS) ? o + 3 : 0;
    if (flaw == F_STORES_EARLY) {
        second_part(o, s);
    }
    if (flaw == F_CALLS_SWAPPED) {
        call(FTG_22A8, o, 2, 0);
        call(FTG_F9C4, o, a1, 0);
    } else {
        call(FTG_F9C4, o, a1, 0);
        if (flaw == F_F00_AFTER) {
            wb(o, rb(o) | 2);
        }
        if (flaw != F_STORES_EARLY) {
            second_part(o, s);
        }
        if (flaw != F_0A_LATE) {
            wr16(o + 0xA, 0); /* in the delay slot of the jal */
        }
        call(FTG_22A8, o, 2, flaw == F_22A8_ARG ? 1 : 0);
    }
    if (flaw == F_0A_LATE) {
        wr16(o + 0xA, 0);
    }
    call(FTG_ST05_FF58, o, 0, 0);
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wb(cs->rec + 3, cs->f03);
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
static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "func_8010FE4C: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* every byte outside the function's written ranges (and the bytes a scripted effect names) equals the initial image */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, o = cs->rec, k;
    static const u32 W[][2] = {{0x00, 1}, {0x08, 4}, {0x10, 4}, {0x44, 8}, {0x54, 6}, {0x6E, 2}, {0x78, 4}, {0xB0, 4}, {0x158, 8}, {0x368, 2}, {0x36C, 4}, {0x372, 2}, {0x374, 6}};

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
    u32 k;

    for (k = 0; k < x->len; k++) {
        ram[cs->rec + x->off + k] = (u8)(x->val >> (8 * k));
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
    st05__func_8010FE4C((StgRec *)(ps1ram + cs->rec)); /* the synthetic RAM record: cast at the call boundary */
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

static void check_case(const Case *cs, const Lit *lit) {
    int f;

    setup(cs);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n == 3);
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
            fprintf(stderr, "func_8010FE4C: literal row \"%s\": the call list differs\n", cs->name);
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
        setup(cs);
        memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
        run_model(cs, f);
        if (f == F_NONE) {
            int eq = logs_equal(&c_log, &m_log) && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0;

            if (!eq) {
                fprintf(stderr, "func_8010FE4C: %s (rec 0x%X): the C and the asm model differ\n", cs->name, cs->rec);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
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

static void st(Lit *l, u32 off, u32 len, U64 val) {
    l->st[l->nst++] = (St){off, len, val};
}
static void ex(Lit *l, int kind, long long a, long long b, long long c) {
    Ex *e = &l->ex[l->nex++];

    e->kind = kind;
    e->v[0] = a;
    e->v[1] = b;
    e->v[2] = c;
}
/* a row on the 0xA5 image: all the stores of the function as numbers; f00 is the first byte of the image */
static void row(Lit *l, const char *name, u32 rec, u8 f03, u8 f00) {
    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.f03 = f03;
    ex(l, FTG_F9C4, rec, f03 != 0 ? rec + 3 : 0, 0);
    ex(l, FTG_22A8, rec, 2, 0);
    ex(l, FTG_ST05_FF58, rec, 0, 0);
    st(l, 0x00, 1, (u8)(f00 | 2));
    st(l, 0x03, 1, f03);
    st(l, 0x158, 4, 0x02000200);
    st(l, 0x15C, 4, 0x200);
    st(l, 0x15E, 2, 0x4210);
    st(l, 0x368, 2, 0);
    st(l, 0x36C, 4, 0);
    st(l, 0x374, 2, 0xF204);
    st(l, 0x378, 2, 0x190);
    st(l, 0x376, 2, 0);
    st(l, 0x372, 2, 0);
    st(l, 0x54, 2, 0);
    st(l, 0x58, 2, 0);
    st(l, 0x44, 4, 0);
    st(l, 0x48, 4, 0);
    st(l, 0x6E, 2, 0);
    st(l, 0xB0, 2, 0);
    st(l, 0xB2, 2, 0);
    st(l, 0x78, 4, 0);
    st(l, 0x10, 4, 0);
    st(l, 0x08, 1, 1);
    st(l, 0x09, 1, 0);
    st(l, 0x0A, 2, 0);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0xA5, PS1_RAM_SIZE);
    row(&l, "byte +3 not 0", O0, 0x37, 0xA5);
    check_case(&l.cs, &l);
    row(&l, "byte +3 is 0", O0, 0, 0xA5);
    check_case(&l.cs, &l);
    row(&l, "byte +3 is 0x80, other address", 0x00100000u, 0x80, 0xA5);
    check_case(&l.cs, &l);
    /* the callee changes the first byte and the stored words: the first byte keeps the callee's value (set before the call, not touched after), the words are the function's (stored after) */
    {
        Lit m;

        row(&m, "func_8002F9C4 changes +0 and +0x158", O0, 1, 0xA5);
        m.cs.nmut = 2;
        m.cs.mut[0] = (Mut){FTG_F9C4, 0, O0, 0x00};
        m.cs.mut[1] = (Mut){FTG_F9C4, 0, O0 + 0x158, 0x11};
        m.st[0].val = 0x00; /* the callee's value stays */
        check_case(&m.cs, &m);
    }
}

/* ---- the sweep ---- */
static void sweep(u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.f03 = ((r & 3u) == 0) ? 0 : (u8)(r >> 8);
        switch ((r >> 4) % 4u) {
        case 0: cs.rec = 0x00140000u; break;
        case 1: cs.rec = 0x00100000u + ((r2 >> 8) & 0x3Cu); break;
        case 2: cs.rec = ((r2 >> 3) % 0x1F0000u) & ~3u; break;
        default: cs.rec = 0x000B51B0u; break; /* the player record's address: other stage records overlay nothing the function reads */
        }
        if (cs.rec + SZ_R >= PS1_RAM_SIZE) {
            cs.rec = 0x00140000u;
        }
        if ((r2 & 3u) != 0u) { /* a callee changes a byte after its call */
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = ((r2 >> 2) & 1u) ? FTG_22A8 : FTG_F9C4;
            m->nth = 0;
            switch ((r2 >> 3) % 5u) {
            case 0: m->addr = cs.rec; break;
            case 1: m->addr = cs.rec + 3; break;
            case 2: m->addr = cs.rec + 0x158 + ((r2 >> 9) & 7u); break;
            case 3: m->addr = cs.rec + 0x368 + ((r2 >> 9) & 0xFu); break;
            default: m->addr = cs.rec + 0x44 + ((r2 >> 9) & 7u); break;
            }
            m->val = (u8)(r >> 13);
        }
        check_case(&cs, NULL);
    }
}

void functest_st05_func_8010FE4C(void) {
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
    sweep(3000);
    FT_CHECK(ft_gen_hook == NULL);
    printf("func_8010FE4C: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_F00_AFTER; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_F00_AFTER; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "func_8010FE4C: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
