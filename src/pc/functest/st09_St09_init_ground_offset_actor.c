/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St09_init_ground_offset_actor` of the st09 overlay (src/ovl/st09/ground_attacker.c; the C symbol of the PC build is st09__St09_init_ground_offset_actor): the set-up of a stage 9
 * actor (a 0x390-byte record). The asm (St09_init_ground_offset_actor.s of the matching build's split, 356 bytes), in its order, R the record (a0):
 *   - f00 is read, then the halfwords +0x54, +0x58 and the word +0x64 are cleared, then f00 | 2 is stored; s = (s8)R[0xD]; the scratchpad byte at 0x1F800000 is stored at St09_ground_offset_group_last_ticks + 2 * s;
 *     R[0xD] is read AGAIN (lb) and the byte 0 stored at St09_ground_offset_group_timers + 2 * (that value);
 *   - Table_lookup_entry_stage(R, 0); the words +0x158 = 0x02000200, +0x15C = 0x200, +0x380 = 1, the halfword +0x348 = 0xEE; R[2] is read, +0x37C and +0x384 = 0x1000, +0x34C, +0x350 = 0, D_80098844 is read
 *     (the table of type records), +0x35C and +0x360 = 0, the type record is PS1_P(table[R[2]]);
 *   - Chase_init(R + 0x36C, type[0xF], -0x60); then R[2] and D_80098844 are read AGAIN and h = type'[8]; +0x78 = (PS1_KSEG0_BASE | 0x11DEE4u), +0x10 = 0, the halfwords +0x6E, +0xB0, +0xB2 = h (the last in the
 *     delay slot of the next call); y = Record_height_probe(R) + 0x32 (halfword +0x16 = y, then read back with lh), +0x38C = -0x32, +8 = 1, +9 = 1, the halfword +0xA = 0 (in the delay slot of the next
 *     call), the word +0x20 = (s16)y << 16 (the delay slot of the next call), Actor_anim_select_yaw_pose(R, 0xC, 0), and last the halfword +0x15E = 0x4210.
 *
 * The four callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only): one log record per call (callee, arguments as RAM offsets, a snapshot of
 * the record and of the 0x300 bytes around St09_ground_offset_group_last_ticks), then the case's scripted effect (a byte stored into RAM after the n-th call of a callee: "the callee changed this byte"); Record_height_probe
 * returns the case's value. The expectation is `model()`, the asm in its order (the two reads of R[0xD], R[2] and D_80098844 are separate reads). The call log (count, order, arguments, snapshots) and the
 * final 2 MiB image and scratchpad must equal the C run's. Independent of the model: (1) **literal rows**: the call list and the stores as numbers, the expected complete image = the initial image
 * plus those stores, compared byte for byte with the C's result and the unflawed model's (a shared stray store must be rejected); (2) every byte outside the written ranges is unchanged.
 * Placements: the record at several RAM offsets, among them ones where a store of the function lands on R[0xD] itself (the second read of it sees the new byte). Flawed
 * models run on the same cases and **must each be rejected** at least once. */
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

void st09__St09_init_ground_offset_actor(StgRec *actor);

#define TAB1 0x00098844u /* D_80098844: the PS1 address of the pointer table */
#define PT 0x001A0000u   /* the pointer table: one PS1 address per object type (256 entries) */
#define PT2 0x001C0000u  /* a second pointer table (entries shifted by one type record): a scripted effect can repoint D_80098844 at it */
#define RR 0x001B0000u   /* the type records, 16 of 0x10 bytes; PT[i] = (PS1_KSEG0_BASE | 0x1B0000U) + (i & 15) * 0x10 */
#define TAB 0x0011E948u  /* St09_ground_offset_group_last_ticks: the byte pairs indexed by 2 * (s8)R[0xD] */
#define SNAP_LO (TAB - 0x100u)
#define SNAP_LEN 0x300u
#define SZ_R 0x390u
#define MAXCALL 6

typedef unsigned long long U64;

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u8 tab[SNAP_LEN];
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
    s8 d;      /* +0xD */
    u8 t;      /* +2 */
    u8 sb;     /* the scratchpad byte */
    u8 c0;     /* +0 */
    u8 h8, hF; /* the type record's bytes +8 and +0xF */
    s32 ret;   /* what Record_height_probe returns */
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

/* The placement where a table store lands on R[0xD] needs an odd record address (UB for a StgRec, flagged by UBSan's alignment check and never
 * produced on the PS1): the sanitizer build skips it. */
#if defined(__SANITIZE_ADDRESS__)
#define SAN_ODD_REC 1
#else
#define SAN_ODD_REC 0
#endif

enum {
    F_NONE, F_D_UNSIGNED, F_D_STALE, F_SB_ZERO, F_TAB_NOODD, F_CALL_ORDER, F_F00_AFTER, F_T_STALE, F_PTR_STALE, F_Y_31, F_F20_NOADD, F_F20_Y0, F_78_WRONG, F_0A_BYTE, F_HF_ZERO, F_HEIGHT_EARLY,
    F_38C_31, F_22A8_ARG, F_6478_ARG, F_FLAGS_E, F_NO_10, F_B2_ZERO, F_15E_EARLY, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "+0xD read unsigned", "+0xD not read again (the stale value)", "scratchpad byte not stored (0)", "St09_ground_offset_group_timers byte not stored",
                                               "a callee called first", "f00 | 2 stored after the callee", "stale +2 for the height", "stale D_80098844 for the height", "y = ret + 0x31", "word +0x20 from ret (no +0x32)",
                                               "word +0x20 = 0", "+0x78 wrong", "+0xA stored as a byte", "Chase_init's byte argument 0", "height read before the call", "+0x38C = -0x31",
                                               "Actor_anim_select_yaw_pose(rec, 0xB, 0)", "Chase_init(.., -0x5F)", "+0x348 = 0xE", "+0x10 not cleared", "+0xB2 not stored", "+0x15E stored before the call", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[FTG_N + 1]; /* by hook kind: the kinds grew past 64 (pc-san) */
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x105870u;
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
        memcpy(r->tab, ps1ram + SNAP_LO, SNAP_LEN);
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].addr] = cur->mut[i].val;
        }
    }
    return kind == FTG_8E6C ? (long long)cur->ret : 0;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_6478) {
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    if (kind == FTG_F9C4) {
        return call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    }
    if (kind == FTG_8E6C) {
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    if (kind == FTG_22A8) {
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return 0;
}
static void install(void) {
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
}

/* the type record of byte `t` in the table at PS1 address `tp`: PT[t] is a PS1 address (both read now) */
static u32 type_rec(u32 tp, u32 t) {
    return rd32((tp & 0x1FFFFFu) + t * 4) & 0x1FFFFFu;
}

/* St09_init_ground_offset_actor.s: the asm in its order */
static void model(u32 o) {
    u32 s = o + 0x348, f00, t, t1, tab1, hf, h = 0, d, d2, yy;
    s32 y;

    f00 = rb(o); /* lbu first */
    wr16(o + 0x54, 0);
    wr16(o + 0x58, 0);
    wr32(o + 0x64, 0);
    if (flaw != F_F00_AFTER) {
        wb(o, f00 | 2); /* the delay slot of the first call's jal */
    }
    d = flaw == F_D_UNSIGNED ? rb(o + 0xD) : (u32)(s32)(s8)rb(o + 0xD);
    wb(TAB + 2u * d, flaw == F_SB_ZERO ? 0 : g_scratch[0]);
    d2 = flaw == F_D_STALE ? d : (flaw == F_D_UNSIGNED ? rb(o + 0xD) : (u32)(s32)(s8)rb(o + 0xD));
    if (flaw != F_TAB_NOODD) {
        wb(TAB + 1u + 2u * d2, 0);
    }
    if (flaw == F_CALL_ORDER) {
        call(FTG_22A8, o, 0xC, 0);
    }
    call(FTG_F9C4, o, 0, 0);
    if (flaw == F_F00_AFTER) {
        wb(o, rb(o) | 2);
    }
    wr32(o + 0x158, 0x02000200);
    wr32(o + 0x15C, 0x200);
    wr32(o + 0x380, 1);
    wr16(s, flaw == F_FLAGS_E ? 0xE : 0xEE);
    t = rb(o + 2);
    wr32(o + 0x37C, 0x1000);
    wr32(o + 0x384, 0x1000);
    wr32(o + 0x34C, 0);
    wr32(o + 0x350, 0);
    tab1 = rd32(TAB1); /* lw D_80098844, before the stores of +0x35C and +0x360 */
    wr32(o + 0x35C, 0);
    wr32(o + 0x360, 0);
    hf = flaw == F_HF_ZERO ? 0 : rb(type_rec(tab1, t) + 0xF);
    if (flaw == F_HEIGHT_EARLY) {
        h = rb(type_rec(tab1, t) + 8);
    }
    call(FTG_6478, o + 0x36C, hf, flaw == F_6478_ARG ? 0xFFFFFFA1ULL : 0xFFFFFFA0ULL);
    t1 = flaw == F_T_STALE ? t : rb(o + 2); /* lbu 2(s0) again */
    if (flaw != F_HEIGHT_EARLY) {
        h = rb(type_rec(flaw == F_PTR_STALE ? tab1 : rd32(TAB1), t1) + 8); /* lw D_80098844 again */
    }
    wr32(o + 0x78, flaw == F_78_WRONG ? (PS1_KSEG0_BASE | 0x11DEE8u) : (PS1_KSEG0_BASE | 0x11DEE4u));
    if (flaw != F_NO_10) {
        wr32(o + 0x10, 0);
    }
    wr16(o + 0x6E, h);
    wr16(o + 0xB0, h);
    if (flaw != F_B2_ZERO) {
        wr16(o + 0xB2, h); /* the delay slot of the jal */
    }
    y = (s32)call(FTG_8E6C, o, 0, 0);
    yy = (u32)y << 16;
    y += flaw == F_Y_31 ? 0x31 : 0x32;
    wr16(o + 0x16, y);
    wr16(o + 0x38C, flaw == F_38C_31 ? 0xFFCF : 0xFFCE);
    wb(o + 8, 1);
    wb(o + 9, 1);
    if (flaw == F_0A_BYTE) {
        wb(o + 0xA, 0);
    } else {
        wr16(o + 0xA, 0);
    }
    if (flaw != F_F20_NOADD) {
        yy = (u32)((s32)(s16)rd16(o + 0x16) << 16); /* lh v1,0x16(s0), sll 16, stored in the delay slot of the last jal */
    }
    wr32(o + 0x20, flaw == F_F20_Y0 ? 0 : yy);
    if (flaw == F_15E_EARLY) {
        wr16(o + 0x15E, 0x4210);
    }
    call(FTG_22A8, o, flaw == F_22A8_ARG ? 0xB : 0xC, 0);
    if (flaw != F_15E_EARLY) {
        wr16(o + 0x15E, 0x4210);
    }
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    u32 i, o = cs->rec;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    g_scratch[0] = cs->sb;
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
    wb(o + 0xD, (u8)cs->d);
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
            fprintf(stderr, "St09_init_ground_offset_actor: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* every byte outside the function's written ranges (and the bytes a scripted effect names) equals the initial image */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, o = cs->rec, k;
    static const u32 W[][2] = {{0x00, 1}, {0x08, 4}, {0x10, 4}, {0x16, 2}, {0x20, 4}, {0x54, 2}, {0x58, 2}, {0x64, 4}, {0x6E, 2}, {0x78, 4}, {0xB0, 4}, {0x158, 8}, {0x15E, 2},
                               {0x348, 2}, {0x34C, 8}, {0x35C, 8}, {0x37C, 4}, {0x380, 8}, {0x38C, 2}};
    u32 d1 = (u32)(s32)cs->d, d2 = (o + 0xD == TAB + 2u * d1) ? (u32)(s32)(s8)cs->sb : d1; /* the second read of R[0xD] sees the byte the first table store wrote there */

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    for (k = 0; k < sizeof(W) / sizeof(W[0]); k++) {
        memcpy(tmp2_ram + o + W[k][0], init + o + W[k][0], W[k][1]);
    }
    tmp2_ram[TAB + 2u * d1] = init[TAB + 2u * d1];
    tmp2_ram[TAB + 1u + 2u * d1] = init[TAB + 1u + 2u * d1];
    tmp2_ram[TAB + 2u * d2] = init[TAB + 2u * d2];
    tmp2_ram[TAB + 1u + 2u * d2] = init[TAB + 1u + 2u * d2];
    for (i = 0; i < cs->nmut; i++) {
        tmp2_ram[cs->mut[i].addr] = init[cs->mut[i].addr];
    }
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (tmp2_ram[i] != init[i]) {
            fprintf(stderr, "St09_init_ground_offset_actor: byte 0x%X outside the written ranges changed (record 0x%X)\n", i, o);
            return 0;
        }
    }
    return 1;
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
    st09__St09_init_ground_offset_actor((StgRec *)(ps1ram + cs->rec)); /* the synthetic RAM record: cast at the call boundary */
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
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
    FT_CHECK(c_log.n == 4);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    {
        u32 k, ok = c_scr[0] == cs->sb;

        for (k = 1; k < PS1_SCRATCH_SIZE; k++) {
            ok = ok && c_scr[k] == 0x6B; /* the scratchpad is read, never written */
        }
        FT_CHECK(ok);
    }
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
            fprintf(stderr, "St09_init_ground_offset_actor: literal row \"%s\": the call list differs\n", cs->name);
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
                fprintf(stderr, "St09_init_ground_offset_actor: %s (rec 0x%X): the C and the asm model differ\n", cs->name, cs->rec);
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
static void row(Lit *l, const char *name, u32 rec, s8 d, u8 t, u8 sb, u8 h8, u8 hF, s32 ret) {
    u32 y = (u16)(ret + 0x32);

    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.d = d;
    l->cs.t = t;
    l->cs.sb = sb;
    l->cs.c0 = 0xA5;
    l->cs.h8 = h8;
    l->cs.hF = hF;
    l->cs.ret = ret;
    ex(l, FTG_F9C4, rec, 0, 0);
    ex(l, FTG_6478, rec + 0x36C, hF, 0xFFFFFFA0ULL);
    ex(l, FTG_8E6C, rec, 0, 0);
    ex(l, FTG_22A8, rec, 0xC, 0);
    st(l, rec + 0x00, 1, 0xA5 | 2);
    st(l, rec + 0x54, 2, 0);
    st(l, rec + 0x58, 2, 0);
    st(l, rec + 0x64, 4, 0);
    st(l, TAB + 2u * (u32)(s32)d, 1, sb);
    st(l, TAB + 1u + 2u * (u32)(s32)d, 1, 0);
    st(l, rec + 0x158, 4, 0x02000200);
    st(l, rec + 0x15C, 4, 0x200);
    st(l, rec + 0x380, 4, 1);
    st(l, rec + 0x348, 2, 0xEE);
    st(l, rec + 0x37C, 4, 0x1000);
    st(l, rec + 0x384, 4, 0x1000);
    st(l, rec + 0x34C, 4, 0);
    st(l, rec + 0x350, 4, 0);
    st(l, rec + 0x35C, 4, 0);
    st(l, rec + 0x360, 4, 0);
    st(l, rec + 0x78, 4, (PS1_KSEG0_BASE | 0x11DEE4u));
    st(l, rec + 0x10, 4, 0);
    st(l, rec + 0x6E, 2, h8);
    st(l, rec + 0xB0, 2, h8);
    st(l, rec + 0xB2, 2, h8);
    st(l, rec + 0x16, 2, y);
    st(l, rec + 0x38C, 2, 0xFFCE);
    st(l, rec + 0x08, 1, 1);
    st(l, rec + 0x09, 1, 1);
    st(l, rec + 0x0A, 2, 0);
    st(l, rec + 0x20, 4, (U64)y << 16);
    st(l, rec + 0x15E, 2, 0x4210);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0xA5, PS1_RAM_SIZE);
    row(&l, "d positive", O0, 5, 0x21, 0x37, 0x3, 0x9, 0x100);
    check_case(&l.cs, &l);
    row(&l, "d negative", O0, -3, 0x02, 0xC8, 0x7, 0xF0, -0x20);
    check_case(&l.cs, &l);
    row(&l, "y wraps the halfword", 0x00100000u, 0x7F, 0xFF, 0x00, 0xFF, 0x80, 0x7FFF);
    check_case(&l.cs, &l);
    /* the callee changes the record's first byte and a stored word: the first byte keeps the callee's value (stored before the call, not touched after), the words are the function's */
    {
        Lit m;

        row(&m, "Table_lookup_entry_stage changes +0 and +0x158", O0, 1, 3, 0x11, 4, 5, 0x40);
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
        cs.d = (s8)(r >> 20);
        cs.t = (u8)(r >> 8);
        cs.sb = (u8)(r2 >> 16);
        cs.c0 = (u8)(r2 >> 24);
        cs.h8 = (u8)r3;
        cs.hF = (u8)(r3 >> 8);
        cs.ret = (s32)((r3 >> 16) << ((r2 >> 12) & 0xFu)) * (((r3 >> 3) & 1u) ? -1 : 1);
        switch ((r >> 4) % 6u) {
        case 0: cs.rec = 0x00140000u; break;
        case 1: cs.rec = 0x00100000u + ((r2 >> 8) & 0x3Cu); break;
        case 2: cs.rec = ((r2 >> 3) % 0x1F0000u) & ~3u; break;
        case 3: cs.rec = TAB - 0xDu + 2u * (u32)(s32)cs.d; break;           /* a table store lands on R[0xD] itself: always an odd record, so not under UBSan (SAN_ODD_REC) */
        case 4: cs.rec = TAB - 0xCu + 2u * (u32)(s32)cs.d; break;           /* the zero of St09_ground_offset_group_timers lands on R[0xD] */
        default: cs.rec = 0x000B51B0u; break;                                /* the player record's address: other stage records overlay nothing the function reads */
        }
        if (cs.rec + SZ_R >= PS1_RAM_SIZE || (SAN_ODD_REC && (cs.rec & 3u) != 0u)) {
            cs.rec = 0x00140000u;
        }
        if ((r2 & 3u) != 0u) { /* a callee changes a byte after its call */
            Mut *m = &cs.mut[cs.nmut++];

            switch ((r2 >> 2) & 3u) {
            case 0: m->kind = FTG_F9C4; break;
            case 1: m->kind = FTG_6478; break;
            case 2: m->kind = FTG_8E6C; break;
            default: m->kind = FTG_22A8; break;
            }
            m->nth = 0;
            switch ((r2 >> 4) % 8u) {
            case 0: m->addr = cs.rec; break;
            case 1: m->addr = cs.rec + 2; break; /* f02: the second read after Chase_init */
            case 2: m->addr = cs.rec + 0xD; break;
            case 3: m->addr = cs.rec + 0x158 + ((r2 >> 9) & 7u); break;
            case 4: m->addr = cs.rec + 0x37C + ((r2 >> 9) & 0xFu); break;
            case 6: m->addr = TAB1 + 2; break; /* D_80098844 repointed at the second table */
            default: m->addr = PT + (((r2 >> 9) & 0xFFu) << 2) + ((r2 >> 21) & 1u); break; /* a low byte of a pointer of the table (the high ones would make an address the game never has) */
            }
            m->val = m->addr == TAB1 + 2 ? 0x1C : (u8)(r >> 13);
        }
        check_case(&cs, NULL);
    }
}

void functest_st09_St09_init_ground_offset_actor(void) {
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
    printf("St09_init_ground_offset_actor: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_D_UNSIGNED; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_D_UNSIGNED; i < F_NFLAW; i++) {
        if (SAN_ODD_REC && i == F_D_STALE) {
            continue; /* only the odd placement (the first table store on R[0xD]) rejects it; `make pc-test` runs it */
        }
        if (rejected[i] == 0) {
            fprintf(stderr, "St09_init_ground_offset_actor: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
