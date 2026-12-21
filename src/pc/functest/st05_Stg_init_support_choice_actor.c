/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `Stg_init_support_choice_actor` of the st05 overlay (src/ovl/st05/leashed_route_actors.c, MATCHING since m7-swfix14; the C symbol of the PC build is st05__Stg_init_support_choice_actor): the second init of a stage
 * object (the Leave / Item Development choices of the SUPPORT screen's scene). The expectation comes from the original asm (Stg_init_support_choice_actor.s of the matching build), read instruction by instruction:
 *
 *   - sets bit 1 of the first byte (before the first call), calls the bank wrapper Table_lookup_entry_stage on the record with its byte +3 (the address, when the byte is not 0, else 0);
 *   - stores the words 0x158 (0x021A021A) and 0x15C (0x21A), the halfword 0x15E (0x4210); the sub-record at +0x348: halfword +0 and word +4 cleared;
 *   - loads the four words at +0x1C..+0x28 and then stores them to St05_support_choice_start_fix (RAM offset 0x137F58, 16 bytes); loads the two words at +0x14 and +0x18 (the 8-byte position; after those stores)
 *     and stores them at the sub-record's +0xC and +0x10; reads the signed halfword +0x56; calls Position_add_rotated_offset(sub + 0xC, St05_support_choice_start_fix, that angle, 0x100, 0, 0);
 *   - halfword sub +0xA = 0, halfwords +0x6E, +0xB0, +0xB2 = 0x80, word +0x78 = the address of St05_support_choice_collision_bounds, halfwords +0x54, +0x58 = 0, words +0x44, +0x48, +0x10 = 0, +8 = 1, +9 = 0, halfword +0xA = 0 (in the delay
 *     slot of the next call); Actor_anim_select_yaw_pose(record, 0, 0); St05_update_support_choice_actor(record).
 *
 * The four callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook`, FTG_F9C4, FTG_22A8, FTG_ST05_6B70, and ft_hook_Position_add_rotated_offset, its own hook; test doubles of pc_functest only):
 * one log record per call (callee, arguments as RAM offsets, a snapshot of the record, of the 16 bytes at St05_support_choice_start_fix and of the 8 bytes at the position it is given), then the case's scripted
 * effect (a byte stored into RAM after the n-th call of a callee: "the callee changed this byte"). The expectation is `model()`, the asm in its order on the whole 2 MiB RAM. The call log (count,
 * order, arguments, snapshots) and the final image must equal the C run's. Records are placed over St05_support_choice_start_fix at every 4-aligned distance, so that the copies' loads and stores overlap the
 * fields they read and write (the loads of a group before its stores; the position loaded after the fixed-point stores). Independent of the model: (1) **literal rows**: the call list, the snapshots and the
 * stores as numbers, the expected complete image = the initial image plus those stores, compared byte for byte with the C's result and the unflawed model's (a shared stray store must be rejected);
 * (2) every byte outside the written ranges is unchanged. Flawed models (the first byte read after the call, the second argument always the address, the position loaded before the fixed-point
 * stores, each word loaded and stored in turn, the angle read before the copies, a wrong constant, swapped calls, a stray store, ...) run on the same cases and **must each be rejected** at least once. */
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

void st05__Stg_init_support_choice_actor(StgRec *obj);
/* the target has the production type (include/ovl/st05obj.h) and the dispatch type of the state tables */
_Static_assert(FT_SAME_TYPE(st05__Stg_init_support_choice_actor, Stg_init_support_choice_actor), "st05__Stg_init_support_choice_actor vs Stg_init_support_choice_actor");
_Static_assert(FT_SAME_TYPE(st05__Stg_init_support_choice_actor, StgFn), "st05__Stg_init_support_choice_actor vs StgFn");

#define SZ_R 0x380u
#define MAXCALL 6
#define FIX 0x00137F58u /* St05_support_choice_start_fix */
#define D_14_ADDR (PS1_KSEG0_BASE + 0x131814u) /* St05_support_choice_collision_bounds, the address stored at +0x78 */
/* Keep this private hook kind after all shared kinds as the registry grows. */
enum { K_FFC4 = FTG_N, NKIND };

typedef unsigned long long U64;

typedef struct {
    int kind;
    long long v[6];
    u8 rec[SZ_R];
    u32 fixw[4], posw[2];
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
    u32 off, len;
    U64 val;
} St;
typedef struct {
    const char *name;
    u32 rec;
    u8 f03;
    Mut mut[2];
    u32 nmut;
    St pre[8]; /* stores into the initial image (the literal rows' source words) */
    u32 npre;
} Case;
typedef struct {
    int kind;
    long long v[6];
} Ex;
typedef struct {
    Case cs;
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[56];
} Lit;

enum {
    F_NONE, F_F00_AFTER, F_ARG_ALWAYS, F_STORES_EARLY, F_0A_LATE, F_78_WRONG, F_CALLS_SWAPPED, F_08_ZERO, F_10_NOT_CLEARED, F_22A8_ARG, F_STRAY,
    F_POS_FIRST, F_INTERLEAVED, F_ANG_EARLY, F_FFC4_FIX0, F_FFC4_A, F_FIX_POS_SWAPPED, F_6E_EARLY, F_ANG_UNSIGNED, F_SCR_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "first byte read after the callee", "second argument always the address", "the second part stored before the first call",
                                               "+0xA stored after Actor_anim_select_yaw_pose", "+0x78 = the address + 1", "the two last calls swapped", "+8 = 0", "+0x10 not cleared",
                                               "Actor_anim_select_yaw_pose(rec, 0, 1)", "stray RAM store", "the position loaded before the fixed-point stores", "each fixed-point word loaded and stored in turn",
                                               "the angle read before the copies", "Position_add_rotated_offset given a null fix", "Position_add_rotated_offset with 0x101", "the position copied before the fixed-point words",
                                               "+0x6E.. stored before Position_add_rotated_offset", "the angle read unsigned", "a stray scratchpad store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], tmp_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[NKIND];
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x116A2Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}
static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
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

static void callv(int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    Call *r;
    u32 n = nth_of[kind]++, i;

    if (curlog->n < MAXCALL) {
        r = &curlog->c[curlog->n];
        memset(r, 0, sizeof(*r));
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        r->v[3] = d;
        r->v[4] = e;
        r->v[5] = f;
        memcpy(r->rec, ps1ram + cur_rec, SZ_R);
        memcpy(r->fixw, ps1ram + FIX, 16);
        if (kind == K_FFC4 && (U64)a + 8 <= PS1_RAM_SIZE) {
            memcpy(r->posw, ps1ram + a, 8);
        }
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].addr] = cur->mut[i].val;
        }
    }
}
static void call(int kind, long long a, long long b, long long c) {
    callv(kind, a, b, c, 0, 0, 0);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_F9C4) {
        call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    } else if (kind == FTG_22A8) {
        call(kind, hoff((const void *)(intptr_t)a), b, c);
    } else if (kind == FTG_ST05_6B70) {
        call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return 0;
}
static void h_ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    callv(K_FFC4, hoff(pos), hoff(fix), ang, a, b, c);
}
static void install(void) {
    ft_gen_hook = gen;
    ft_hook_Position_add_rotated_offset = h_ffc4;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_Position_add_rotated_offset = NULL;
}

/* the stores after the position rounding (halfword +0xA of the sub-record to the stores that precede Actor_anim_select_yaw_pose's delay slot) */
static void third_part(u32 o, u32 s) {
    wr16(s + 0xA, 0);
    wr16(o + 0x6E, 0x80);
    wr16(o + 0xB0, 0x80);
    wr16(o + 0xB2, 0x80);
    wr32(o + 0x78, flaw == F_78_WRONG ? D_14_ADDR + 1 : D_14_ADDR);
    wr16(o + 0x54, 0);
    wr16(o + 0x58, 0);
    wr32(o + 0x44, 0);
    wr32(o + 0x48, 0);
    if (flaw != F_10_NOT_CLEARED) {
        wr32(o + 0x10, 0);
    }
    wb(o + 8, flaw == F_08_ZERO ? 0 : 1);
    wb(o + 9, 0);
}
/* the stores between the first call and the fixed-point copy */
static void second_part(u32 o, u32 s) {
    wr32(o + 0x158, 0x021A021A);
    wr32(o + 0x15C, 0x21A);
    wr16(o + 0x15E, 0x4210);
    wr16(s, 0);
    wr32(s + 4, 0);
}

/* Stg_init_support_choice_actor.s: the asm in its order */
static void model(u32 o) {
    u32 s = o + 0x348, f03, a1, w[4], p0 = 0, p1 = 0;
    long long ang = 0;
    int early_ang = flaw == F_ANG_EARLY;

    if (flaw != F_F00_AFTER) {
        wb(o, rb(o) | 2); /* lbu, ori, sb: before the first call */
    }
    f03 = rb(o + 3); /* lbu before the call */
    a1 = (f03 != 0 || flaw == F_ARG_ALWAYS) ? o + 3 : 0;
    if (early_ang) {
        ang = (s16)rd16(o + 0x56);
    }
    if (flaw == F_STORES_EARLY) {
        second_part(o, s);
    }
    call(FTG_F9C4, o, a1, 0);
    if (flaw == F_F00_AFTER) {
        wb(o, rb(o) | 2);
    }
    if (flaw != F_STORES_EARLY) {
        second_part(o, s);
    }
    if (flaw == F_POS_FIRST) {
        p0 = rd32(o + 0x14);
        p1 = rd32(o + 0x18);
    }
    if (flaw == F_INTERLEAVED) {
        u32 k;

        for (k = 0; k < 4; k++) {
            wr32(FIX + 4 * k, rd32(o + 0x1C + 4 * k));
        }
    } else if (flaw == F_FIX_POS_SWAPPED) {
        wr32(s + 0xC, rd32(o + 0x14));
        wr32(s + 0x10, rd32(o + 0x18));
        w[0] = rd32(o + 0x1C);
        w[1] = rd32(o + 0x20);
        w[2] = rd32(o + 0x24);
        w[3] = rd32(o + 0x28);
        wr32(FIX, w[0]);
        wr32(FIX + 4, w[1]);
        wr32(FIX + 8, w[2]);
        wr32(FIX + 12, w[3]);
    } else {
        w[0] = rd32(o + 0x1C); /* four lw, then four sw */
        w[1] = rd32(o + 0x20);
        w[2] = rd32(o + 0x24);
        w[3] = rd32(o + 0x28);
        wr32(FIX, w[0]);
        wr32(FIX + 4, w[1]);
        wr32(FIX + 8, w[2]);
        wr32(FIX + 12, w[3]);
    }
    if (flaw != F_POS_FIRST && flaw != F_FIX_POS_SWAPPED) {
        p0 = rd32(o + 0x14); /* lwl/lwr x2 (the record is 4-aligned), then swl/swr x2 */
        p1 = rd32(o + 0x18);
    }
    if (flaw != F_FIX_POS_SWAPPED) {
        wr32(s + 0xC, p0);
        wr32(s + 0x10, p1);
    }
    if (flaw == F_6E_EARLY) {
        third_part(o, s);
    }
    if (!early_ang) {
        ang = flaw == F_ANG_UNSIGNED ? (long long)rd16(o + 0x56) : (long long)(s16)rd16(o + 0x56);
    }
    callv(K_FFC4, s + 0xC, flaw == F_FFC4_FIX0 ? 0 : FIX, ang, flaw == F_FFC4_A ? 0x101 : 0x100, 0, 0);
    if (flaw != F_6E_EARLY) {
        third_part(o, s);
    }
    if (flaw == F_CALLS_SWAPPED) {
        call(FTG_ST05_6B70, o, 0, 0);
        wr16(o + 0xA, 0);
        call(FTG_22A8, o, 0, 0);
    } else {
        if (flaw != F_0A_LATE) {
            wr16(o + 0xA, 0); /* in the delay slot of the jal */
        }
        call(FTG_22A8, o, 0, flaw == F_22A8_ARG ? 1 : 0);
        if (flaw == F_0A_LATE) {
            wr16(o + 0xA, 0);
        }
        call(FTG_ST05_6B70, o, 0, 0);
    }
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
    if (flaw == F_SCR_STRAY) {
        g_scratch[0x100] ^= 1; /* a scratchpad write outside RAM: only the scratchpad comparison can see it */
    }
}

/* ---- fixtures ---- */
static void apply_st(u8 *ram, const Case *cs, const St *x) {
    u32 k;

    for (k = 0; k < x->len; k++) {
        ram[cs->rec + x->off + k] = (u8)(x->val >> (8 * k));
    }
}
static void setup(const Case *cs) {
    u32 i;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wb(cs->rec + 3, cs->f03);
    for (i = 0; i < cs->npre; i++) {
        apply_st(ps1ram, cs, &cs->pre[i]);
    }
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
        fprintf(stderr, " %d(%lld,%lld,%lld,%lld)", l->c[i].kind, l->c[i].v[0], l->c[i].v[1], l->c[i].v[2], l->c[i].v[3]);
    }
    fprintf(stderr, "\n");
}
static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Stg_init_support_choice_actor: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* every byte outside the function's written ranges (and the bytes a scripted effect names) equals the initial image */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, o = cs->rec, k;
    static const u32 W[][2] = {{0x00, 1}, {0x08, 4}, {0x10, 4}, {0x44, 8}, {0x54, 6}, {0x6E, 2}, {0x78, 4}, {0xB0, 4}, {0x158, 8}, {0x348, 2}, {0x34C, 4}, {0x352, 2}, {0x354, 8}};

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    for (k = 0; k < sizeof(W) / sizeof(W[0]); k++) {
        memcpy(tmp2_ram + o + W[k][0], init + o + W[k][0], W[k][1]);
    }
    memcpy(tmp2_ram + FIX, init + FIX, 16);
    for (i = 0; i < cs->nmut; i++) {
        tmp2_ram[cs->mut[i].addr] = init[cs->mut[i].addr];
    }
    return memcmp(tmp2_ram, init, PS1_RAM_SIZE) == 0;
}

static int ncases, nlit, ncontrols, novl;
static int rejected[F_NFLAW];

static void run_c(const Case *cs) {
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur = cs;
    cur_rec = cs->rec;
    curlog = &c_log;
    memset(&c_log, 0, sizeof(c_log));
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st05__Stg_init_support_choice_actor((StgRec *)(ps1ram + cs->rec)); /* the synthetic RAM record: cast at the call boundary */
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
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
    memcpy(m_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
}

static void check_case(const Case *cs, const Lit *lit) {
    int f;

    setup(cs);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n == 4);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    FT_CHECK(memcmp(c_scr, init_scr, PS1_SCRATCH_SIZE) == 0); /* the function writes nothing in the scratchpad */
    {
        static const u32 SPOS[] = {0u, 0x100u, PS1_SCRATCH_SIZE - 1u}; /* near, middle and far scratchpad bytes: a one-bit difference must be seen */
        u32 k;

        for (k = 0; k < 3; k++) {
            memcpy(tmp_scr, c_scr, PS1_SCRATCH_SIZE);
            tmp_scr[SPOS[k]] ^= 1;
            ncontrols++;
            FT_CHECK(memcmp(tmp_scr, init_scr, PS1_SCRATCH_SIZE) != 0);
        }
    }
    if (lit != NULL) {
        u32 i, j;
        int ok = c_log.n == lit->nex;

        for (i = 0; ok && i < lit->nex; i++) {
            ok = c_log.c[i].kind == lit->ex[i].kind;
            for (j = 0; ok && j < 6; j++) {
                ok = c_log.c[i].v[j] == lit->ex[i].v[j];
            }
        }
        if (!ok) {
            fprintf(stderr, "Stg_init_support_choice_actor: literal row \"%s\": the call list differs\n", cs->name);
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
        {
            u32 k;
            int scr_ok = 1;

            for (k = 0; k < PS1_SCRATCH_SIZE; k++) { /* independent of the snapshot: setup() filled the scratchpad with 0x6B */
                scr_ok &= c_scr[k] == 0x6B;
            }
            FT_CHECK(scr_ok);
        }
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
            int eq = logs_equal(&c_log, &m_log) && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0 && memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) == 0;

            if (!eq) {
                fprintf(stderr, "Stg_init_support_choice_actor: %s (rec 0x%X): the C and the asm model differ\n", cs->name, cs->rec);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
                report_diff(cs->name, "model vs C", m_ram, c_ram);
            }
            FT_CHECK(eq);
            FT_CHECK(outside_unchanged(m_ram, init_ram, cs));
            FT_CHECK(memcmp(m_scr, init_scr, PS1_SCRATCH_SIZE) == 0);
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
        } else if (!logs_equal(&c_log, &m_log) || memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) != 0) {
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
static void pre(Lit *l, u32 off, u32 len, U64 val) {
    l->cs.pre[l->cs.npre++] = (St){off, len, val};
}
static void ex(Lit *l, int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    Ex *x = &l->ex[l->nex++];

    x->kind = kind;
    x->v[0] = a;
    x->v[1] = b;
    x->v[2] = c;
    x->v[3] = d;
    x->v[4] = e;
    x->v[5] = f;
}
/* a row on the 0xA5 image with source words 0x11111111.. at +0x1C, 0xAAAA5555 / 0xBBBB6666 at +0x14 and the halfword +0x56 = h56: all the stores of the function as numbers */
static void row(Lit *l, const char *name, u32 rec, u8 f03, u8 f00, u32 h56) {
    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = rec;
    l->cs.f03 = f03;
    pre(l, 0x1C, 4, 0x11111111);
    pre(l, 0x20, 4, 0x22222222);
    pre(l, 0x24, 4, 0x33333333);
    pre(l, 0x28, 4, 0x44444444);
    pre(l, 0x14, 4, 0xAAAA5555);
    pre(l, 0x18, 4, 0xBBBB6666);
    pre(l, 0x56, 2, h56);
    ex(l, FTG_F9C4, rec, f03 != 0 ? rec + 3 : 0, 0, 0, 0, 0);
    ex(l, K_FFC4, rec + 0x354, FIX, (s16)h56, 0x100, 0, 0);
    ex(l, FTG_22A8, rec, 0, 0, 0, 0, 0);
    ex(l, FTG_ST05_6B70, rec, 0, 0, 0, 0, 0);
    st(l, 0x00, 1, (u8)(f00 | 2));
    st(l, 0x03, 1, f03);
    st(l, 0x158, 4, 0x021A021A);
    st(l, 0x15C, 4, 0x21A);
    st(l, 0x15E, 2, 0x4210);
    st(l, 0x348, 2, 0);
    st(l, 0x34C, 4, 0);
    st(l, FIX - rec, 4, 0x11111111);
    st(l, FIX - rec + 4, 4, 0x22222222);
    st(l, FIX - rec + 8, 4, 0x33333333);
    st(l, FIX - rec + 12, 4, 0x44444444);
    st(l, 0x354, 4, 0xAAAA5555);
    st(l, 0x358, 4, 0xBBBB6666);
    st(l, 0x352, 2, 0);
    st(l, 0x6E, 2, 0x80);
    st(l, 0xB0, 2, 0x80);
    st(l, 0xB2, 2, 0x80);
    st(l, 0x78, 4, D_14_ADDR);
    st(l, 0x54, 2, 0);
    st(l, 0x58, 2, 0);
    st(l, 0x44, 4, 0);
    st(l, 0x48, 4, 0);
    st(l, 0x10, 4, 0);
    st(l, 0x08, 1, 1);
    st(l, 0x09, 1, 0);
    st(l, 0x0A, 2, 0);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0xA5, PS1_RAM_SIZE);
    row(&l, "byte +3 not 0, angle -16", O0, 0x37, 0xA5, 0xFFF0);
    check_case(&l.cs, &l);
    {
        Call *c;

        setup(&l.cs); /* the snapshots at the position call: the 16 fixed-point bytes and the 8 position bytes as the function stored them */
        run_c(&l.cs);
        c = &c_log.c[1];
        FT_CHECK(c->fixw[0] == 0x11111111 && c->fixw[1] == 0x22222222 && c->fixw[2] == 0x33333333 && c->fixw[3] == 0x44444444);
        FT_CHECK(c->posw[0] == 0xAAAA5555 && c->posw[1] == 0xBBBB6666);
        memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    }
    row(&l, "byte +3 is 0, angle 0x7FF0", O0, 0, 0xA5, 0x7FF0);
    check_case(&l.cs, &l);
    row(&l, "byte +3 is 0x80, other address, angle 0x8000", 0x00100000u, 0x80, 0xA5, 0x8000);
    check_case(&l.cs, &l);
    /* the callees change bytes: the first byte keeps the callee's value (set before the call, not touched after), +0x158 and the stored words are the function's (stored after) */
    {
        Lit m;

        row(&m, "Table_lookup_entry_stage changes +0, +0x158, +0x1C", O0, 1, 0xA5, 0x0100);
        m.cs.nmut = 2;
        m.cs.mut[0] = (Mut){FTG_F9C4, 0, O0, 0x00};
        m.cs.mut[1] = (Mut){FTG_F9C4, 0, O0 + 0x158, 0x11};
        m.st[0].val = 0x00; /* the callee's value stays */
        check_case(&m.cs, &m);
    }
    /* St05_support_choice_start_fix over the record's own +0x20..+0x2F (the copy's destination overlaps three of its four source words: the loads come first, so the copy holds the original values) */
    row(&l, "record just before the fixed-point scratch", FIX - 0x20, 0x10, 0xA5, 0x1234);
    check_case(&l.cs, &l);
}

/* ---- the sweep ---- */
static void mut_addr(Mut *m, u32 rec, u32 r) {
    switch (r % 8u) {
    case 0: m->addr = rec; break;
    case 1: m->addr = rec + 3; break;
    case 2: m->addr = rec + 0x14 + ((r >> 4) & 7u); break;
    case 3: m->addr = rec + 0x1C + ((r >> 4) & 15u); break;
    case 4: m->addr = rec + 0x56 + ((r >> 4) & 1u); break;
    case 5: m->addr = rec + 0x348 + ((r >> 4) & 0x1Fu); break;
    case 6: m->addr = FIX + ((r >> 4) & 15u); break;
    default: m->addr = rec + 0x158 + ((r >> 4) & 7u); break;
    }
}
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

            m->kind = (int[]){FTG_22A8, FTG_F9C4, K_FFC4, FTG_ST05_6B70}[(r2 >> 2) & 3u];
            m->nth = 0;
            mut_addr(m, cs.rec, r2 >> 3);
            m->val = (u8)(r >> 13);
        }
        check_case(&cs, NULL);
    }
}
/* the record over St05_support_choice_start_fix at every 4-aligned distance: the fixed-point copy lands on the record's own fields (its sources, the sub-record, the cleared words), the position loads see the copy */
static void overlap_sweep(void) {
    u32 j;

    for (j = 0; j < (SZ_R + 32u) / 4u; j++) {
        Case cs;
        u32 r = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "overlap";
        cs.rec = FIX + 16 - 4 * j;
        cs.f03 = (j & 1u) ? 0x40 : 0;
        if ((j % 3u) == 0) {
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = (int[]){FTG_F9C4, K_FFC4, FTG_22A8}[(j / 3) % 3u];
            m->nth = 0;
            mut_addr(m, cs.rec, r);
            m->val = (u8)(r >> 9);
        }
        check_case(&cs, NULL);
        novl++;
    }
}

void functest_st05_Stg_init_support_choice_actor(void) {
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
    sweep(1500);
    overlap_sweep();
    FT_CHECK(ft_gen_hook == NULL && ft_hook_Position_add_rotated_offset == NULL);
    printf("Stg_init_support_choice_actor: %d cases (%d literal rows, %d overlapping placements); %d stray-byte controls; flawed models rejected:", ncases, nlit, novl, ncontrols);
    for (i = F_F00_AFTER; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_F00_AFTER; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_init_support_choice_actor: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
