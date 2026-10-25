/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801088B0` of the st09 overlay (src/ovl/st09/text_801059D4.c; the C symbol of the PC build is st09__func_801088B0): the set-up of a stage 9 actor
 * (a 0x390-byte record), the state-table entry of D_8011DF88's row. The asm (func_801088B0.s of the matching build's split, 476 bytes), in its order, R the record (a0):
 *   - f00 is read, the halfwords +0x54, +0x58 and the word +0x64 are cleared, f00 | 2 is stored (the delay slot of the first call); func_8002F9C4(R, 0);
 *   - the words +0x158 = 0x02000200, +0x15C = 0x200, the halfword +0x348 = 0xE; R[2] is read, +0x34C and +0x350 = 0, D_80098844 is read, +0x35C and +0x360 = 0, type = PS1_P(table[R[2]]);
 *     func_80036478(R + 0x36C, type[0xF], -0x60); then v = the halfword +0x1A, +0x37E = 4, R[2] is read AGAIN, +0x1A = 0, +0x37C = v, D_80098844 is read again, h = type'[8], R[3] is read
 *     (a0), +0x78 = (PS1_KSEG0_BASE | 0x11DFACu), +0x10 = 0, the halfwords +0x6E, +0xB0, +0xB2 = h (the last in the delay slot of the branch on R[3]);
 *   - R[3] == 0: y = func_80048E6C(R); the halfword +0x16 = y, the word +0x20 = y << 16, +8 = 1, +9 = 0, the halfword +0xA = 0 (delay slot), func_800322A8(R, 0, 0);
 *   - R[3] == 1: q = func_8001DA58(the halfword +0x37C); q != 0 takes the third path; q == 0: f00 is read AGAIN (after the call), +8 = 1, +9 = 4, +0xA = 0xFF, +0xB = 0, f00 & 0xFD (delay slot),
 *     func_800322A8(R, 0, 0), then the halfword +0x348 is read AGAIN: ((v | 0x40) & 0xFFF9);
 *   - otherwise (and q != 0): y = func_80048E6C(R), +0x16, +0x20 as above, +8 = 1, +9 = 1, +0xA = 0 (delay slot), func_800322A8(R, 0, 0), the halfword +0x66 = 0;
 *   - last, in every path: the halfword +0x15E = 0x4210.
 *
 * The five callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook` and `ft_hook_func_8001DA58`; test doubles of pc_functest only): one log record per call (callee, arguments as RAM
 * offsets, a snapshot of the record), then the case's scripted effect (a byte stored into RAM after the n-th call of a callee: "the callee changed this byte"); func_80048E6C and func_8001DA58
 * return the case's values. The expectation is `model()`, the asm in its order (the reads that come again are separate reads). The call log (count, order, arguments, snapshots) and the final 2 MiB
 * image must equal the C run's. Independent of the model: (1) **literal rows**, one per path: the call list and the stores as numbers, the expected complete image = the initial image plus those stores,
 * compared byte for byte with the C's result and the unflawed model's (a shared stray store must be rejected); (2) every byte outside the written ranges is unchanged. Flawed models run on the
 * same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st09__func_801088B0(u8 *obj);

#define TAB1 0x00098844u /* D_80098844: the PS1 address of the pointer table */
#define PT 0x001A0000u   /* the pointer table: one PS1 address per object type (256 entries) */
#define PT2 0x001C0000u  /* a second pointer table (entries shifted by one type record): a scripted effect can repoint D_80098844 at it */
#define RR 0x001B0000u   /* the type records, 16 of 0x10 bytes; PT[i] = (PS1_KSEG0_BASE | 0x1B0000U) + (i & 15) * 0x10 */
#define SZ_R 0x390u
#define MAXCALL 6
#define K_DA58 FTG_N /* the log kind of func_8001DA58 (its own hook, not the generic one) */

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
    u8 t;      /* +2 */
    u8 k;      /* +3 */
    u16 pw;    /* +0x1A */
    u16 w37c;  /* +0x348 before the call (the flags) */
    u8 c0;     /* +0 */
    u8 h8, hF; /* the type record's bytes +8 and +0xF */
    s32 ret;   /* what func_80048E6C returns */
    s32 q;     /* what func_8001DA58 returns */
    Mut mut[3];
    u32 nmut;
} Case;
typedef struct {
    u32 off, len; /* off is absolute */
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
    F_NONE, F_F00_AFTER, F_T_STALE, F_PTR_STALE, F_37C_ZERO, F_1A_KEPT, F_37E_3, F_FLAGS_8, F_PATH0_09, F_Q_INV, F_DA58_ARG, F_F00_NOCLEAR, F_F00_BEFORE_DA58, F_FLAGS_EARLY, F_A_FE, F_B_KEPT,
    F_66_KEPT, F_66_EARLY, F_20_Y0, F_78_WRONG, F_Y_31, F_22A8_ARG, F_15E_EARLY, F_K1_AS_DEFAULT, F_PATH4_09, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "f00 | 2 stored after the callee", "stale +2 for the height", "stale D_80098844 for the height", "+0x37C = 0", "+0x1A not cleared", "+0x37E = 3",
                                               "+0x348 = 0x8", "path 0 stores +9 = 1", "func_8001DA58's result inverted", "func_8001DA58 gets the word +0x37C", "f00 & 0xFD not applied", "f00 read before func_8001DA58",
                                               "+0x348 read before func_800322A8", "+0xA = 0xFE", "+0xB not cleared", "+0x66 not cleared", "+0x66 cleared before the call", "word +0x20 = 0", "+0x78 wrong", "y = ret + 1",
                                               "func_800322A8(rec, 1, 0)", "+0x15E stored before the last call", "byte +3 == 1 takes the default path unasked", "path 4 stores +9 = 4", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[FTG_N + 2]; /* by hook kind, with K_DA58 */
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x1088B0u;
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
    if (kind == FTG_8E6C) {
        return (long long)cur->ret;
    }
    return kind == K_DA58 ? (long long)cur->q : 0;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_6478 || kind == FTG_8E6C || kind == FTG_22A8) {
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    if (kind == FTG_F9C4) {
        return call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    }
    return 0;
}
static s32 h_da58(u32 n) {
    return (s32)call(K_DA58, n, 0, 0);
}
static void install(void) {
    ft_gen_hook = gen;
    ft_hook_func_8001DA58 = h_da58;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_func_8001DA58 = NULL;
}

/* the type record of byte `t` in the table at PS1 address `tp`: PT[t] is a PS1 address (both read now) */
static u32 type_rec(u32 tp, u32 t) {
    return rd32((tp & 0x1FFFFFu) + t * 4) & 0x1FFFFFu;
}

/* the number of calls the path makes */
static u32 ncalls(const Case *cs) {
    return (cs->k == 1 && cs->q != 0) ? 5 : 4;
}

/* the paths: the asm's third path (the default, and the byte +3 == 1 with q != 0) */
static void path_default(u32 o) {
    s32 y = (s32)call(FTG_8E6C, o, 0, 0);

    wr16(o + 0x16, y + (flaw == F_Y_31 ? 1 : 0));
    wr32(o + 0x20, flaw == F_20_Y0 ? 0 : (u32)y << 16);
    wb(o + 8, 1);
    wb(o + 9, 1);
    wr16(o + 0xA, 0);
    if (flaw == F_66_EARLY) {
        wr16(o + 0x66, 0);
    }
    call(FTG_22A8, o, flaw == F_22A8_ARG ? 1 : 0, 0);
    if (flaw != F_66_KEPT && flaw != F_66_EARLY) {
        wr16(o + 0x66, 0);
    }
}

/* func_801088B0.s: the asm in its order */
static void model(u32 o) {
    u32 s = o + 0x348, f00, t, t1, tab1, hf, h, pw, k, fl;
    s32 q;

    f00 = rb(o); /* lbu first */
    wr16(o + 0x54, 0);
    wr16(o + 0x58, 0);
    wr32(o + 0x64, 0);
    if (flaw != F_F00_AFTER) {
        wb(o, f00 | 2); /* the delay slot of the first call's jal */
    }
    call(FTG_F9C4, o, 0, 0);
    if (flaw == F_F00_AFTER) {
        wb(o, rb(o) | 2);
    }
    wr32(o + 0x158, 0x02000200);
    wr32(o + 0x15C, 0x200);
    wr16(s, flaw == F_FLAGS_8 ? 0x8 : 0xE);
    t = rb(o + 2);
    wr32(o + 0x34C, 0);
    wr32(o + 0x350, 0);
    tab1 = rd32(TAB1); /* lw D_80098844, before the stores of +0x35C and +0x360 */
    wr32(o + 0x35C, 0);
    wr32(o + 0x360, 0);
    hf = rb(type_rec(tab1, t) + 0xF);
    call(FTG_6478, o + 0x36C, hf, 0xFFFFFFA0ULL);
    pw = rd16(o + 0x1A); /* lhu */
    wr16(o + 0x37E, flaw == F_37E_3 ? 3 : 4);
    t1 = flaw == F_T_STALE ? t : rb(o + 2); /* lbu 2(s0) again */
    if (flaw != F_1A_KEPT) {
        wr16(o + 0x1A, 0);
    }
    wr16(o + 0x37C, flaw == F_37C_ZERO ? 0 : pw);
    h = rb(type_rec(flaw == F_PTR_STALE ? tab1 : rd32(TAB1), t1) + 8); /* lw D_80098844 again */
    k = rb(o + 3);
    wr32(o + 0x78, flaw == F_78_WRONG ? (PS1_KSEG0_BASE | 0x11DFB0u) : (PS1_KSEG0_BASE | 0x11DFACu));
    wr32(o + 0x10, 0);
    wr16(o + 0x6E, h);
    wr16(o + 0xB0, h);
    wr16(o + 0xB2, h); /* the delay slot of the branch */
    if (flaw == F_K1_AS_DEFAULT && k == 1) {
        k = 2;
    }
    if (flaw == F_15E_EARLY) {
        wr16(o + 0x15E, 0x4210);
    }
    if (k == 0) {
        s32 y = (s32)call(FTG_8E6C, o, 0, 0);

        wr16(o + 0x16, y);
        wr32(o + 0x20, flaw == F_20_Y0 ? 0 : (u32)y << 16);
        wb(o + 8, 1);
        wb(o + 9, flaw == F_PATH0_09 ? 1 : 0);
        wr16(o + 0xA, 0);
        call(FTG_22A8, o, flaw == F_22A8_ARG ? 1 : 0, 0);
    } else if (k == 1) {
        u32 arg = flaw == F_DA58_ARG ? rd32(o + 0x37C) : rd16(o + 0x37C); /* lhu */

        if (flaw == F_F00_BEFORE_DA58) {
            f00 = rb(o);
        }
        q = (s32)call(K_DA58, arg, 0, 0);
        if (flaw == F_Q_INV ? q == 0 : q != 0) {
            path_default(o);
        } else {
            u32 f = flaw == F_F00_BEFORE_DA58 ? f00 : rb(o); /* lbu again, after the call */

            wb(o + 8, 1);
            wb(o + 9, flaw == F_PATH4_09 ? 9 : 4);
            wb(o + 0xA, flaw == F_A_FE ? 0xFE : 0xFF);
            if (flaw != F_B_KEPT) {
                wb(o + 0xB, 0);
            }
            wb(o, flaw == F_F00_NOCLEAR ? f : (f & 0xFD)); /* the delay slot of the jal */
            fl = flaw == F_FLAGS_EARLY ? rd16(s) : 0;
            call(FTG_22A8, o, flaw == F_22A8_ARG ? 1 : 0, 0);
            if (flaw != F_FLAGS_EARLY) {
                fl = rd16(s); /* lhu after the call */
            }
            wr16(s, (fl | 0x40) & 0xFFF9);
        }
    } else {
        path_default(o);
    }
    wr16(o + 0x15E, 0x4210);
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    u32 i, o = cs->rec;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    /* the fixtures first, the record over them: an overlapping placement sees the record's bytes */
    wr32(TAB1, PS1_KSEG0_BASE | PT);
    for (i = 0; i < 0x100; i++) {
        wr32(PT + i * 4, PS1_KSEG0_BASE | (RR + (i & 15u) * 0x10u));
        wr32(PT2 + i * 4, PS1_KSEG0_BASE | (RR + ((i + 1u) & 15u) * 0x10u));
    }
    wb(RR + (cs->t & 15u) * 0x10u + 8, cs->h8);
    wb(RR + (cs->t & 15u) * 0x10u + 0xF, cs->hF);
    wb(o, cs->c0);
    wb(o + 2, cs->t);
    wb(o + 3, cs->k);
    wr16(o + 0x1A, cs->pw);
    wr16(o + 0x37C, cs->w37c); /* the halfword func_8001DA58 gets is the one the function stored from +0x1A */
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
            fprintf(stderr, "func_801088B0: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* every byte outside the function's written ranges (and the bytes a scripted effect names) equals the initial image */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, o = cs->rec, k;
    static const u32 W[][2] = {{0x00, 1}, {0x08, 4}, {0x10, 4}, {0x16, 2}, {0x1A, 2}, {0x20, 4}, {0x54, 2}, {0x58, 2}, {0x64, 4}, {0x66, 2}, {0x6E, 2}, {0x78, 4}, {0xB0, 4}, {0x158, 8},
                               {0x15E, 2}, {0x348, 2}, {0x34C, 8}, {0x35C, 8}, {0x37C, 4}};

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

static void apply_st(u8 *ram, const St *x) {
    u32 k;

    for (k = 0; k < x->len; k++) {
        ram[x->off + k] = (u8)(x->val >> (8 * k));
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
    st09__func_801088B0(ps1ram + cs->rec); /* the synthetic RAM record: the state table calls it with a byte pointer */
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
    u32 k, scr_ok = 1;

    setup(cs);
    run_c(cs);
    ncases++;
    FT_CHECK(cs->nmut != 0 || c_log.n == ncalls(cs)); /* a scripted effect can change the byte +3 or the query: the model has the count then */
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    for (k = 0; k < PS1_SCRATCH_SIZE; k++) {
        scr_ok = scr_ok && g_scratch[k] == 0x6B; /* the function neither reads nor writes the scratchpad */
    }
    FT_CHECK(scr_ok);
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
            fprintf(stderr, "func_801088B0: literal row \"%s\": the call list differs\n", cs->name);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (i = 0; i < lit->nst; i++) {
            apply_st(exp_ram, &lit->st[i]);
        }
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        nlit++;
        {
            static const u32 POS[] = {0x1F0010u, 0u, PS1_RAM_SIZE - 1u};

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
                fprintf(stderr, "func_801088B0: %s (rec 0x%X): the C and the asm model differ\n", cs->name, cs->rec);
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
/* a row on the 0xA5 image: all the stores of the function as numbers; f00 is the first byte of the image, the +0x37C halfword of the image is the case's w37c (the argument of func_8001DA58 is the one stored from +0x1A) */
static void row(Lit *l, const char *name, u32 rec, u8 k, u16 pw, s32 q, u8 t, u8 h8, u8 hF, s32 ret) {
    u32 y = (u16)ret;
    int path4 = k == 1 && q == 0;

    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.t = t;
    l->cs.k = k;
    l->cs.pw = pw;
    l->cs.w37c = 0xA5A5;
    l->cs.c0 = 0xA5;
    l->cs.h8 = h8;
    l->cs.hF = hF;
    l->cs.ret = ret;
    l->cs.q = q;
    ex(l, FTG_F9C4, rec, 0, 0);
    ex(l, FTG_6478, rec + 0x36C, hF, 0xFFFFFFA0ULL);
    if (k == 1) {
        ex(l, K_DA58, pw, 0, 0);
    }
    if (k != 0 && !(k == 1 && q == 0)) {
        ex(l, FTG_8E6C, rec, 0, 0);
    } else if (k == 0) {
        ex(l, FTG_8E6C, rec, 0, 0);
    }
    ex(l, FTG_22A8, rec, 0, 0);
    st(l, rec + 0x00, 1, path4 ? (0xA5 | 2) & 0xFD : 0xA5 | 2);
    st(l, rec + 0x54, 2, 0);
    st(l, rec + 0x58, 2, 0);
    st(l, rec + 0x64, 4, 0);
    st(l, rec + 0x158, 4, 0x02000200);
    st(l, rec + 0x15C, 4, 0x200);
    st(l, rec + 0x348, 2, path4 ? 0x48 : 0xE);
    st(l, rec + 0x34C, 4, 0);
    st(l, rec + 0x350, 4, 0);
    st(l, rec + 0x35C, 4, 0);
    st(l, rec + 0x360, 4, 0);
    st(l, rec + 0x37E, 2, 4);
    st(l, rec + 0x37C, 2, pw);
    st(l, rec + 0x1A, 2, 0);
    st(l, rec + 0x78, 4, (PS1_KSEG0_BASE | 0x11DFACu));
    st(l, rec + 0x10, 4, 0);
    st(l, rec + 0x6E, 2, h8);
    st(l, rec + 0xB0, 2, h8);
    st(l, rec + 0xB2, 2, h8);
    if (path4) {
        st(l, rec + 0x08, 1, 1);
        st(l, rec + 0x09, 1, 4);
        st(l, rec + 0x0A, 1, 0xFF);
        st(l, rec + 0x0B, 1, 0);
    } else {
        st(l, rec + 0x16, 2, y);
        st(l, rec + 0x20, 4, (U64)y << 16);
        st(l, rec + 0x08, 1, 1);
        st(l, rec + 0x09, 1, k == 0 ? 0 : 1);
        st(l, rec + 0x0A, 2, 0);
        if (k != 0) {
            st(l, rec + 0x66, 2, 0);
        }
    }
    st(l, rec + 0x15E, 2, 0x4210);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0xA5, PS1_RAM_SIZE);
    row(&l, "path 0 (byte +3 == 0)", O0, 0, 0x1234, 0, 0x21, 0x3, 0x9, 0x100);
    check_case(&l.cs, &l);
    row(&l, "byte +3 == 1, q == 0", O0, 1, 0x00F3, 0, 0x02, 0x7, 0xF0, -0x20);
    check_case(&l.cs, &l);
    row(&l, "byte +3 == 1, q != 0", 0x00100000u, 1, 0xFFFF, 5, 0x7F, 0xFF, 0x80, 0x7FFF);
    check_case(&l.cs, &l);
    row(&l, "byte +3 == 2 (default)", O0, 2, 0x0001, 0, 0x30, 0x1, 0x2, -1);
    check_case(&l.cs, &l);
    row(&l, "byte +3 == 0xFF (default)", O0, 0xFF, 0x0002, 1, 0x31, 0x1, 0x2, 0x12345);
    check_case(&l.cs, &l);
    /* the callee changes the record's first byte and a stored word: the first byte keeps the callee's value (stored before the call, not touched after), the words are the function's */
    {
        Lit m;

        row(&m, "func_8002F9C4 changes +0 and +0x158", O0, 0, 3, 0, 4, 5, 6, 0x40);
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
        u32 r = rng(), r2 = rng(), r3 = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.t = (u8)(r >> 8);
        switch ((r >> 16) & 7u) {
        case 0: cs.k = 0; break;
        case 1:
        case 2:
        case 3: cs.k = 1; break;
        case 4: cs.k = 2; break;
        case 5: cs.k = 0xFF; break;
        default: cs.k = (u8)(r >> 20); break;
        }
        cs.pw = (u16)(r2 >> 16);
        cs.w37c = (u16)(r3 >> 16);
        cs.c0 = (u8)(r2 >> 24);
        cs.h8 = (u8)r3;
        cs.hF = (u8)(r3 >> 8);
        cs.ret = (s32)((r3 >> 16) << ((r2 >> 12) & 0xFu)) * (((r3 >> 3) & 1u) ? -1 : 1);
        cs.q = ((r2 >> 7) & 1u) ? (s32)(r2 >> 8) : 0;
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

            switch ((r2 >> 2) % 5u) {
            case 0: m->kind = FTG_F9C4; break;
            case 1: m->kind = FTG_6478; break;
            case 2: m->kind = FTG_8E6C; break;
            case 3: m->kind = K_DA58; break;
            default: m->kind = FTG_22A8; break;
            }
            m->nth = 0;
            switch ((r2 >> 4) % 8u) {
            case 0: m->addr = cs.rec; break;
            case 1: m->addr = cs.rec + 2; break; /* +2: the second read after func_80036478 */
            case 2: m->addr = cs.rec + (((r2 >> 9) & 1u) ? 3u : 0x66u + ((r2 >> 10) & 1u)); break; /* +3 (the path), or +0x66 (cleared by the word at +0x64 first, and again after the last call) */
            case 3: m->addr = cs.rec + 0x1A + ((r2 >> 9) & 1u); break;
            case 4: m->addr = cs.rec + 0x348 + ((r2 >> 9) & 1u); break;
            case 5: m->addr = cs.rec + 0x37C + ((r2 >> 9) & 1u); break;
            case 6: m->addr = TAB1 + 2; break; /* D_80098844 repointed at the second table */
            default: m->addr = PT + (((r2 >> 9) & 0xFFu) << 2) + ((r2 >> 21) & 1u); break; /* a low byte of a pointer of the table (the high ones would make an address the game never has) */
            }
            m->val = m->addr == TAB1 + 2 ? 0x1C : (u8)(r >> 13);
        }
        check_case(&cs, NULL);
    }
}

void functest_st09_func_801088B0(void) {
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
    FT_CHECK(ft_hook_func_8001DA58 == NULL);
    printf("func_801088B0: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_F00_AFTER; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_F00_AFTER; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "func_801088B0: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
