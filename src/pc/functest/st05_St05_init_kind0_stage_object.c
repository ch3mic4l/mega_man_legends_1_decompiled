/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `St05_init_kind0_stage_object` of the st05 overlay (src/ovl/st05/paprika_and_talkers.c, MATCHING since m7-swfix14; the C symbol of the PC build is st05__St05_init_kind0_stage_object): the kind-0 handler of the stage object's
 * step driver, the set-up run. It sets the sub-block (record +0x328) counters, calls Chase_init on the sub-block's +0x28, sets bit 1 of the record's first byte (read after that call),
 * calls the bank wrapper Table_lookup_entry_stage on the record, fills the record's position (+0x14.. from the 8-byte start entry St05_kind0_object_starts + (s8)(+0xC) * 8) and the 16.16 copies, and sets the
 * height-derived +0x6E/+0xB0/+0xB2 (byte +8 of the object type record, looked up a second time through D_80098844 and the record's byte +2, times 16).
 *
 * The two callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only): one log record per call (callee, arguments as RAM offsets, a
 * snapshot of the record), then the case's scripted effect (a byte stored into RAM after the n-th call of a callee: "the callee changed this byte"). The expectation is `model()`, the asm in
 * its order: +0xC is read first (lb), the type record's byte +0xA before the callee, the record's first byte after it, the start-entry halfwords at the points the asm reads them (+0x6, then
 * +0x0, +0x2, then +0x4 after the first stores), +0x14/+0x16/+0x18 read back from memory (lh) for the 16.16 words, and byte +2 and D_80098844 read a second time for the height.
 * Independent of the model: (1) **literal rows**: the call list and the stores as numbers, the expected complete image = the initial image plus those stores, compared byte for byte with
 * the C's result and the unflawed model's (a shared stray store must be rejected); (2) every byte outside the written ranges is unchanged. Placements: the record at several RAM offsets, among
 * them ones where a store of the function lands on the start entry or on the type record that is read later (the order of reads and stores is then visible). Flawed models run on the same
 * cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__St05_init_kind0_stage_object(u8 *o, u8 *s);

#define TAB1 0x00098844u /* D_80098844: the PS1 address of the pointer table */
#define PT 0x001A0000u   /* the pointer table: one PS1 address per object type */
#define RR 0x001B0000u   /* the type records, 16 of 0x10 bytes; PT[i] = (PS1_KSEG0_BASE | 0x1B0000U) + (i & 15) * 0x10 */
#define ENT 0x00131910u  /* St05_kind0_object_starts: the start entries, 8 bytes each */
#define SZ_R 0x360u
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
    s8 c;       /* +0xC */
    u8 t;       /* +2 */
    u8 c0;      /* +0 */
    u8 h8, hA;  /* the type record's bytes +8 and +0xA */
    u16 ex, ey, ez, e56;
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
    F_NONE, F_C_UNSIGNED, F_STRIDE4, F_CALL_ORDER, F_C0_EARLY, F_T_STALE, F_15C_AFTER, F_X32_SHIFT15, F_Y_FROM_ENT, F_Z_FROM_ENT, F_78_WRONG, F_08_ZERO, F_SHIFT3, F_10_BYTE,
    F_56_E2, F_AD_FE, F_0C_ZERO, F_STRAY, F_H_EARLY, F_E1_BEFORE_X, F_NO_64, F_NO_AC, F_HA_AFTER, F_HA_LATE, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "+0xC read unsigned", "entry stride 4", "callees swapped", "+0 read before the callee", "stale +2 for the height", "+0x15C stored after +0x15E",
                                               "x32 shifted by 15", "y32 from the entry", "z32 from the entry", "+0x78 wrong", "+8 not 1", "height << 3", "+0x10 stored as a byte",
                                               "+0x56 from the third halfword", "+0xAD = 0xFE", "sub +0xC = 0", "stray RAM store", "height read before the stores", "entry +2 read before +0x14 is stored",
                                               "+0x64 not cleared", "+0xAC not cleared", "type byte +0xA read after the callee", "type byte +0xA read after the sub-block stores (the r1 C order)"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[64];
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x118FF8u;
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
    if (kind == FTG_6478) {
        call(kind, hoff((const void *)(intptr_t)a), b, c);
    } else if (kind == FTG_F9C4) {
        call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    }
    return 0;
}
static void install(void) {
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
}

/* the type record of byte `t`: PT[t] is a PS1 address, read through D_80098844 */
static u32 type_rec(u32 t) {
    u32 tab = rd32(TAB1) & 0x1FFFFFu, p = rd32(tab + t * 4) & 0x1FFFFFu;

    return p;
}

/* St05_init_kind0_stage_object.s: the asm in its order */
static void model(u32 o) {
    u32 s = o + 0x328, ent, a2, v0, v1, t, h, c0, ez32, yv;
    s32 c;

    c = flaw == F_C_UNSIGNED ? (s32)rb(o + 0xC) : (s32)(s8)rb(o + 0xC); /* 80118FFC */
    wr16(s, 0xA);
    wr16(s + 4, 0);
    wr16(s + 6, 0);
    wr16(s + 8, 0);
    wr16(s + 0xC, flaw == F_0C_ZERO ? 0 : 0xFFFF);
    t = rb(o + 2);
    a2 = (flaw == F_HA_AFTER || flaw == F_HA_LATE) ? 0 : rb(type_rec(t) + 0xA); /* lbu 0xA(v0): after the stores to +0xC, before +0x14, +0x12, +0x20.. */
    h = 0;
    if (flaw == F_H_EARLY) {
        h = rb(type_rec(rb(o + 2)) + 8);
    }
    wr16(s + 0x14, 8);
    wr16(s + 0x12, 8);
    ent = ENT + (u32)(c * (flaw == F_STRIDE4 ? 4 : 8));
    wr32(s + 0x20, 0);
    wr32(s + 0x24, 0);
    wr32(s + 0x18, 0);
    wr32(s + 0x1C, 0);
    if (flaw == F_HA_LATE) {
        a2 = rb(type_rec(t) + 0xA);
    }
    if (flaw == F_10_BYTE) {
        wb(s + 0x10, a2);
    } else {
        wr16(s + 0x10, a2);
    }
    c0 = rb(o);
    if (flaw == F_CALL_ORDER) {
        call(FTG_F9C4, o, 0, 0);
        wb(o, rb(o) | 2);
        call(FTG_6478, s + 0x28, 0xB, 0);
    } else {
        call(FTG_6478, s + 0x28, 0xB, 0);
        wb(o, (flaw == F_C0_EARLY ? c0 : rb(o)) | 2); /* lbu after the callee */
        call(FTG_F9C4, o, 0, 0);
    }
    if (flaw == F_HA_AFTER) {
        wr16(s + 0x10, rb(type_rec(t) + 0xA));
    }
    if (flaw == F_15C_AFTER) {
        wr32(o + 0x158, 0x02000200);
        wr16(o + 0x15E, 0x4210);
        wr32(o + 0x15C, 0x200);
    } else {
        wr32(o + 0x158, 0x02000200);
        wr32(o + 0x15C, 0x200);
        wr16(o + 0x15E, 0x4210);
    }
    wr16(o + 0x54, 0);
    v0 = rd16(ent + 6);
    wr16(o + 0x58, 0);
    wr16(o + 0x56, flaw == F_56_E2 ? rd16(ent + 4) : v0);
    if (flaw == F_E1_BEFORE_X) {
        yv = rd16(ent + 2);
        wr16(o + 0x14, rd16(ent));
        wr16(o + 0x16, yv);
    } else {
        wr16(o + 0x14, rd16(ent));
        wr16(o + 0x16, rd16(ent + 2));
    }
    v0 = (u32)((s32)(s16)rd16(o + 0x14) << (flaw == F_X32_SHIFT15 ? 15 : 16)); /* lh v0,0x14(s0) */
    v1 = rd16(ent + 4);
    wr32(o + 0x1C, v0);
    wb(o + 0xAD, flaw == F_AD_FE ? 0xFE : 0xFF);
    ez32 = (u32)((s32)(s16)rd16(o + 0x16) << 16);
    if (flaw == F_Y_FROM_ENT) {
        ez32 = (u32)((s32)(s16)rd16(ent + 2) << 16);
    }
    if (flaw != F_NO_64) {
        wr32(o + 0x64, 0);
    }
    if (flaw != F_NO_AC) {
        wb(o + 0xAC, 0);
    }
    wr16(o + 0x18, v1);
    v1 = (u32)((s32)(s16)rd16(o + 0x18) << 16);
    if (flaw == F_Z_FROM_ENT) {
        v1 = (u32)((s32)(s16)rd16(ent + 4) << 16);
    }
    wr32(o + 0x20, ez32);
    if (flaw != F_H_EARLY && flaw != F_T_STALE) {
        t = rb(o + 2); /* lbu 2(s0) again */
    }
    wr32(o + 0x24, v1);
    if (flaw != F_H_EARLY) {
        h = rb(type_rec(t) + 8);
    }
    wr32(o + 0x78, flaw == F_78_WRONG ? (PS1_KSEG0_BASE | 0x131928U) : (PS1_KSEG0_BASE | 0x131920U));
    wb(o + 8, flaw == F_08_ZERO ? 0 : 1);
    wb(o + 9, 0);
    wb(o + 0xA, 0);
    h = (h << (flaw == F_SHIFT3 ? 3 : 4)) & 0xFFFFu;
    wr16(o + 0x6E, h);
    wr16(o + 0xB0, h);
    wr16(o + 0xB2, h);
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    u32 i, o = cs->rec, ent = ENT + (u32)((s32)cs->c * 8);

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    /* the fixtures first, the record over them: an overlapping placement sees the record's bytes */
    wr32(TAB1, PS1_KSEG0_BASE | PT);
    for (i = 0; i < 0x140; i++) {
        wr32(PT + i * 4, PS1_KSEG0_BASE | (RR + (i & 15u) * 0x10u));
    }
    wb(RR + (cs->t & 15u) * 0x10u + 8, cs->h8);
    wb(RR + (cs->t & 15u) * 0x10u + 0xA, cs->hA);
    wr16(ent, cs->ex);
    wr16(ent + 2, cs->ey);
    wr16(ent + 4, cs->ez);
    wr16(ent + 6, cs->e56);
    wb(o, cs->c0);
    wb(o + 2, cs->t);
    wb(o + 0xC, (u8)cs->c);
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
            fprintf(stderr, "St05_init_kind0_stage_object: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* every byte outside the function's written ranges (and the bytes a scripted effect names) equals the initial image */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, o = cs->rec;
    static const u32 W[][2] = {{0x00, 1}, {0x08, 3}, {0x14, 6}, {0x1C, 12}, {0x54, 6}, {0x64, 4}, {0x6E, 2}, {0x78, 4}, {0xAC, 2}, {0xB0, 4}, {0x158, 8},
                               {0x328, 2}, {0x32C, 6}, {0x334, 2}, {0x338, 2}, {0x33A, 4}, {0x340, 16}};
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
    st05__St05_init_kind0_stage_object(ps1ram + cs->rec, ps1ram + cs->rec + 0x328);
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
    FT_CHECK(c_log.n == 2);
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
            fprintf(stderr, "St05_init_kind0_stage_object: literal row \"%s\": the call list differs\n", cs->name);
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
                fprintf(stderr, "St05_init_kind0_stage_object: %s (rec 0x%X, c %d): the C and the asm model differ\n", cs->name, cs->rec, cs->c);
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
/* a row on the 0xA5 image: all the stores of the function as numbers */
static void row_at(Lit *l, const char *name, u32 rec, u32 height, s8 c, u8 t, u8 c0, u8 h8, u8 hA, u16 x, u16 y, u16 z, u16 e56) {
    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.c = c;
    l->cs.t = t;
    l->cs.c0 = c0;
    l->cs.h8 = h8;
    l->cs.hA = hA;
    l->cs.ex = x;
    l->cs.ey = y;
    l->cs.ez = z;
    l->cs.e56 = e56;
    ex(l, FTG_6478, rec + 0x350, 0xB, 0);
    ex(l, FTG_F9C4, rec, 0, 0);
    st(l, 0x328, 2, 0xA, 1);
    st(l, 0x32C, 2, 0, 1);
    st(l, 0x32E, 2, 0, 1);
    st(l, 0x330, 2, 0, 1);
    st(l, 0x334, 2, 0xFFFF, 1);
    st(l, 0x33C, 2, 8, 1);
    st(l, 0x33A, 2, 8, 1);
    st(l, 0x348, 4, 0, 1);
    st(l, 0x34C, 4, 0, 1);
    st(l, 0x340, 4, 0, 1);
    st(l, 0x344, 4, 0, 1);
    st(l, 0x338, 2, hA, 1);
    st(l, 0x000, 1, (u8)(c0 | 2), 1);
    st(l, 0x158, 4, 0x02000200, 1);
    st(l, 0x15C, 4, 0x200, 1);
    st(l, 0x15E, 2, 0x4210, 1);
    st(l, 0x54, 2, 0, 1);
    st(l, 0x56, 2, e56, 1);
    st(l, 0x58, 2, 0, 1);
    st(l, 0x14, 2, x, 1);
    st(l, 0x16, 2, y, 1);
    st(l, 0x1C, 4, ((u32)x << 16), 1);
    st(l, 0xAD, 1, 0xFF, 1);
    st(l, 0x64, 4, 0, 1);
    st(l, 0xAC, 1, 0, 1);
    st(l, 0x18, 2, z, 1);
    st(l, 0x20, 4, ((u32)y << 16), 1);
    st(l, 0x24, 4, ((u32)z << 16), 1);
    st(l, 0x78, 4, (PS1_KSEG0_BASE | 0x131920U), 1);
    st(l, 0x08, 1, 1, 1);
    st(l, 0x09, 1, 0, 1);
    st(l, 0x0A, 1, 0, 1);
    st(l, 0x6E, 2, height, 1);
    st(l, 0xB0, 2, height, 1);
    st(l, 0xB2, 2, height, 1);
}
static void row(Lit *l, const char *name, s8 c, u8 t, u8 c0, u8 h8, u8 hA, u16 x, u16 y, u16 z, u16 e56) {
    row_at(l, name, O0, (u32)h8 << 4, c, t, c0, h8, hA, x, y, z, e56);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0xA5, PS1_RAM_SIZE);
    row(&l, "negative x, type 5", -3, 5, 0x04, 0x21, 0x7F, 0x8001, 0x0123, 0xFFFE, 0x4567);
    check_case(&l.cs, 1, &l);
    row(&l, "type 0xFF, entry +127, byte 0xFF", 127, 0xFF, 0xFF, 0xFF, 0xFF, 0x7FFF, 0x0000, 0x8000, 0xFFFF);
    check_case(&l.cs, 1, &l);
    row(&l, "entry -128, zero", -128, 0, 0x00, 0x00, 0x00, 0x0000, 0x0000, 0x0000, 0x0000);
    check_case(&l.cs, 1, &l);
    row(&l, "entry 0, type 16 (wraps to record 0)", 0, 16, 0x01, 0x80, 0x01, 0x1234, 0x8765, 0x0001, 0x00FF);
    check_case(&l.cs, 1, &l);
    /* the r1 finding: the record at 0x1AFD20 puts its sub-block's halfword +0x12 (the store of 8) on the byte +0xA of type 5's record (0x1B0050), which the asm has already read (0x7F) and
     * the halfword +0x10 (stored from it, as 0x007F) on the byte +8 the height is read from later: the height is 0x7F << 4 = 0x7F0, and the sub-block's +0x10 holds 0x7F, not the 8 a
     * late read of the byte gives (that C stored 8 and a height of 0x80) */
    {
        int before = rejected[F_HA_LATE];

        row_at(&l, "sub-block +0x12 on the type record's +0xA (aligned)", 0x001AFD20u, 0x7F0u, 0, 5, 0x04, 0x21, 0x7F, 0x1111, 0x2222, 0x3333, 0x4444);
        check_case(&l.cs, 1, &l);
        FT_CHECK(rejected[F_HA_LATE] == before + 1); /* this row alone tells the two orders apart: the model with the late read (the r1 C) is rejected by it */
    }
}

/* ---- the sweep ---- */
static const s8 CS[] = {0, -1, 1, 2, -2, 127, -128, 5, -64};

static void sweep(u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng(), ent;

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.c = ((r & 7u) == 0) ? (s8)(r >> 8) : CS[(r >> 3) % 9u];
        cs.t = ((r >> 12) & 3u) == 0 ? (u8)(r >> 14) : (u8)((r >> 14) & 0x1F);
        cs.c0 = (u8)(r >> 20);
        cs.h8 = (u8)r2;
        cs.hA = (u8)(r2 >> 8);
        cs.ex = (u16)(r2 >> 16);
        cs.ey = (u16)r3;
        cs.ez = (u16)(r3 >> 16);
        cs.e56 = (u16)(r >> 24 | r2 << 8);
        ent = ENT + (u32)((s32)cs.c * 8);
        /* placements: far away, or overlapping the start entry or the type record the function reads later */
        switch ((r2 >> 28) % 9u) {
        case 0: cs.rec = 0x00140000u; break;
        case 1: cs.rec = 0x00100000u; break;
        case 2: cs.rec = ent - 0x14u + ((r3 >> 8) & 6u); break;            /* +0x14.. lands on the entry */
        case 3: cs.rec = ent - 0x54u + ((r3 >> 8) & 6u); break;            /* +0x54.. lands on the entry */
        case 4: cs.rec = RR + (cs.t & 15u) * 0x10u + 8u - 0x14u - ((r3 >> 8) & 1u); break; /* a store at +0x14 lands on the type record's +8 */
        case 5: cs.rec = RR + (cs.t & 15u) * 0x10u + 8u - 0x6Eu + ((r3 >> 8) & 1u); break;
        case 8: {                                                        /* a sub-block store (+0x12 halfword, +0x18/+0x1C/+0x20/+0x24 words) lands on the type record's byte +0xA */
            static const u32 SUBOFF[5] = {0x12u, 0x18u, 0x1Cu, 0x20u, 0x24u};
            u32 k = (r3 >> 8) % 5u, tb = RR + (cs.t & 15u) * 0x10u + 0xAu;

            cs.rec = tb - (k == 0u ? 0u : 2u) - 0x328u - SUBOFF[k];
            break;
        }
        default: cs.rec = ent - 0x1Au + 2u * ((r3 >> 8) % 8u); break;     /* the entry lies on the 16.16 words and +0x18 */
        }
        cs.rec &= ~3u; /* the real record is a word-aligned struct (UBSan alignment); an overlapping placement stays 4-aligned */
        if (cs.rec + SZ_R >= PS1_RAM_SIZE) {
            cs.rec = 0x00140000u;
        }
        cs.nmut = 0;
        if ((r3 & 3u) != 0u) { /* a callee changes a byte after its call */
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = ((r3 >> 4) & 1u) ? FTG_6478 : FTG_F9C4;
            m->nth = 0;
            switch ((r3 >> 5) % 6u) {
            case 0: m->addr = cs.rec; break;
            case 1: m->addr = cs.rec + 2; break;
            case 2: m->addr = cs.rec + 0xC; break;
            case 3: m->addr = ent + ((r3 >> 9) & 7u); break;
            case 4: m->addr = RR + (cs.t & 15u) * 0x10u + (((r3 >> 12) & 1u) ? 8u : 0xAu); break;
            default: m->addr = cs.rec + 0x328 + ((r3 >> 9) & 0x1Fu); break;
            }
            m->val = (u8)(r >> 5);
            if (((r3 >> 16) & 1u) != 0u && cs.mut[0].addr != cs.rec + 2) {
                Mut *m2 = &cs.mut[cs.nmut++];

                m2->kind = FTG_F9C4;
                m2->nth = 0;
                m2->addr = cs.rec + 2;
                m2->val = (u8)(r2 >> 3);
            }
        }
        check_case(&cs, 1, NULL);
    }
}

void functest_st05_St05_init_kind0_stage_object(void) {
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
    sweep(4000);
    FT_CHECK(ft_gen_hook == NULL);
    printf("St05_init_kind0_stage_object: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_C_UNSIGNED; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_C_UNSIGNED; i < F_NFLAW; i++) {
        if (i == F_E1_BEFORE_X) {
            /* with a 4-aligned record (what the game has) the halfword store at +0x14 can only land on the entry's first halfword, so reading the second one early
             * is unobservable; it was rejected while unaligned placements were swept (UBSan forbids them), and stays as a documented equivalent */
            continue;
        }
        if (rejected[i] == 0) {
            fprintf(stderr, "St05_init_kind0_stage_object: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
