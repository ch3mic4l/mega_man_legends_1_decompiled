/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_actor_chaser_frame_update` of the st13 overlay (src/ovl/st13/stage_entry_and_ruins_foes.c; the C symbol of the PC build is st13__Stg_actor_chaser_frame_update): the per-frame step of an actor
 * record. The asm (Stg_actor_chaser_frame_update.s of the matching build's split, 316 bytes), in order, s0 = the record:
 *   - the motion block is saved with unaligned word copies: 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C;
 *   - v1 = lbu 0xAC, a1 = lbu 0x74, halfword 0x15E = 0x4210, byte 0xAD = v1, byte 0x75 = a1 (in the delay slot of the jal); Stg_take_hit_knock_back(rec);
 *   - v0 = lb 0xC (read after the call): when it is nonzero s1 = rec + 0x4E0 and v0 = Chase_step_toward_player(s1, rec), else v0 = 1; word 0x4F0 = v0;
 *   - the handler: the word St13_actor_chaser_mode_handlers + 4 * lbu 9 (read after the above), a code address, is called with rec;
 *   - v1 = lbu 8 (after the handler): when it is not 2: Stg_actor_chaser_check_wall_and_ground(rec), Stg_actor_queue_hit_test(rec), then lbu 0 (after both) & 2: Shadow_queue_actor(rec, 0x118, 0x200, 0).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only) and
 * the handler a native function the table address resolves to (the r4 function table): one log record per call (callee, arguments as RAM offsets, a snapshot of the record at the call), then the
 * case's scripted effect (a byte stored into RAM after the n-th call of a callee: "the callee changed this byte"; the offsets 0xC, 9, 8 and 0 are the ones the function reads after a call) and, for
 * Chase_step_toward_player, its scripted result. The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): the three copies, 0x15E, 0xAD, 0x75 as
 * numbers from the initial record. Model-only controls (each must differ from the asm model on at least three cases): the rot copy missing, the fix copy of 12 bytes, 0x15E = 0x4211, 0xAD read after
 * Stg_take_hit_knock_back, f0C read before Stg_take_hit_knock_back, f09 read before Chase_step_toward_player, Stg_actor_queue_hit_test before Stg_actor_chaser_check_wall_and_ground, f08 read before the handler, f00 read before Stg_actor_queue_hit_test, the word 0x4F0 stored
 * after the handler, the draw's arguments swapped, Chase_step_toward_player's arguments swapped, 0x75 not copied, "& 4" for the draw test. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_actor_chaser_frame_update(StgRec *rec);

#define REC 0x001F0000u
#define SZ_R 0x600u
#define TAB 0x00117518u /* St13_actor_chaser_mode_handlers: the handler table, 8 entries */
#define NH 3
#define HADDR(n) (PS1_KSEG0_BASE + 0x11000u + 0x100u * (n))
#define NFLAW 15
#define MAXCALL 12
#define K_H FTG_N /* log kind of handler n: K_H + n (above the FTG_ kinds) */

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

/* a scripted effect: after the nth call of `kind` the byte at record offset `off` becomes `val` */
typedef struct {
    int kind;
    u32 off;
    u8 val;
} Mut;
#define NMUT 7
#define NMUTS (NMUT + 2) /* the K_H + 0 candidate adds two more entries (the other handlers' state bytes) */

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static u32 nth_of[K_H + NH];
static Mut muts[NMUTS];
static unsigned nmut;
static s32 ret3648;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* one call: the log record, then the scripted effects of the case (each callee is called at most once) */
static void event(int kind, long long a, long long b, long long c) {
    unsigned i;

    nth_of[kind]++;
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, cur_ram + REC, SZ_R);
    }
    curlog->n++;
    for (i = 0; i < nmut; i++)
        if (muts[i].kind == kind)
            cur_ram[REC + muts[i].off] = muts[i].val;
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_3648C) {
        event(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
        return ret3648;
    }
    if (kind == FTG_C8CC)
        event(kind, hoff((const void *)(intptr_t)a), b, (long long)(u32)(c & 0xFFFFFFFFu) | ((c >> 32) << 8));
    else
        event(kind, hoff((const void *)(intptr_t)a), 0, 0);
    return 0;
}

static void handler(unsigned h, StgRec *r) { event(K_H + (int)h, hoff(r), 0, 0); }
static void h0(StgRec *r) { handler(0, r); }
static void h1(StgRec *r) { handler(1, r); }
static void h2(StgRec *r) { handler(2, r); }
static const Ps1FnEntry r4_e[] = {
    {HADDR(0), (void (*)(void))h0},
    {HADDR(1), (void (*)(void))h1},
    {HADDR(2), (void (*)(void))h2},
};
static const char *const r4_n[] = {"h0", "h1", "h2"};
static const Ps1FnTable r4_t = {r4_e, r4_n, NH, NULL, 0};

static void rcopy(u8 *im, u32 dst, u32 src, u32 n) { memmove(im + REC + dst, im + REC + src, n); }

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 v1, a1, v0, idx, st, f0;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    memset(nth_of, 0, sizeof nth_of);
    /* PS1-layout: the record's motion block, the bytes 0xC / 9 / 8 / 0 / 0xAC / 0xAD / 0x74 / 0x75, the halfword 0x15E, the word 0x4F0, as in the asm above */
    rcopy(im, 0x2C, 0x14, 8);
    rcopy(im, 0x34, 0x1C, flaw == 2 ? 12 : 16);
    if (flaw != 1)
        rcopy(im, 0x5C, 0x54, 8);
    v1 = r[0xAC];
    a1 = r[0x74];
    wr16(r + 0x15E, flaw == 3 ? 0x4211 : 0x4210);
    if (flaw != 13)
        r[0x75] = (u8)a1; /* PS1-layout */
    if (flaw != 4)
        r[0xAD] = (u8)v1; /* PS1-layout */
    if (flaw == 5)
        v0 = (u32)(s32)(s8)r[0xC]; /* PS1-layout */
    else
        v0 = 0;
    event(FTG_ST13_0DDC, REC, 0, 0);
    if (flaw == 4)
        r[0xAD] = r[0xAC]; /* PS1-layout */
    if (flaw == 15)
        r[0x75] = r[0x74]; /* PS1-layout */
    if (flaw != 5)
        v0 = (u32)(s32)(s8)r[0xC]; /* PS1-layout */
    idx = r[9]; /* PS1-layout */
    if (v0 != 0) {
        if (flaw == 12)
            event(FTG_3648C, REC, REC + 0x4E0, 0);
        else
            event(FTG_3648C, REC + 0x4E0, REC, 0);
        v0 = (u32)ret3648;
    } else {
        v0 = 1;
    }
    if (flaw != 6)
        idx = r[9]; /* PS1-layout */
    st = r[8]; /* PS1-layout */
    if (flaw != 10)
        wr32(r + 0x4F0, v0); /* PS1-layout */
    {
        unsigned h = (rd32(im + TAB + 4u * idx) - HADDR(0)) / 0x100u;

        event(K_H + (int)h, REC, 0, 0);
    }
    if (flaw == 10)
        wr32(r + 0x4F0, v0); /* PS1-layout */
    if (flaw != 8)
        st = r[8]; /* PS1-layout */
    if (st != 2) {
        f0 = r[0]; /* PS1-layout */
        if (flaw == 7) {
            event(FTG_ST13_0FA4, REC, 0, 0);
            event(FTG_ST13_103C, REC, 0, 0);
        } else {
            event(FTG_ST13_103C, REC, 0, 0);
            event(FTG_ST13_0FA4, REC, 0, 0);
        }
        if (flaw != 9)
            f0 = r[0]; /* PS1-layout */
        if (f0 & (flaw == 14 ? 4u : 2u)) {
            if (flaw == 11)
                event(FTG_C8CC, REC, 0x200, 0x118);
            else
                event(FTG_C8CC, REC, 0x118, 0x200);
        }
    }
}

static int run_case(const char *what, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r;
    u32 f0c_after;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    /* the bytes the function reads: f0C in {0, small, negative}, f09 in 0..7, f08 in 0..3, f00 any */
#define RB() (s = s * 1664525u + 1013904223u, (u8)(s >> 20))
    switch (t % 3u) {
    case 0: ps1ram[REC + 0xC] = 0; break;
    case 1: ps1ram[REC + 0xC] = (u8)(1 + RB() % 5); break;
    default: ps1ram[REC + 0xC] = (u8)(0x80 + RB() % 4); break;
    }
    ps1ram[REC + 9] = (u8)(RB() & 7);
    ps1ram[REC + 8] = (u8)(RB() & 3);
    for (k = 0; k < 8; k++)
        wr32(ps1ram + TAB + 4 * k, HADDR(k % NH));
    ret3648 = (s32)(RB() * 0x01010101u);
    nmut = 0;
    {
        static const struct { int kind; u32 off; } cand[NMUT] = {
            {FTG_ST13_0DDC, 0xC}, {FTG_ST13_0DDC, 0xAC}, {FTG_ST13_0DDC, 0x74}, {FTG_3648C, 9}, {K_H + 0, 8}, {FTG_ST13_103C, 0}, {FTG_ST13_0FA4, 0},
        };
        unsigned c;

        for (c = 0; c < NMUT; c++) {
            u8 v = RB();

            if (RB() & 1u) {
                u8 val = v;

                if (cand[c].off == 9)
                    val = (u8)(v & 7);
                if (cand[c].off == 8)
                    val = (u8)(v & 3);
                if (cand[c].off == 0xC)
                    val = (u8)((v & 1u) ? 0 : v | 1u);
                muts[nmut].kind = cand[c].kind;
                muts[nmut].off = cand[c].off;
                muts[nmut].val = val;
                nmut++;
                /* the same effect for the other two handlers' state byte */
                if (cand[c].kind == K_H + 0) {
                    muts[nmut] = muts[nmut - 1];
                    muts[nmut].kind = K_H + 1;
                    nmut++;
                    muts[nmut] = muts[nmut - 1];
                    muts[nmut].kind = K_H + 2;
                    nmut++;
                }
            }
        }
        if (nmut > NMUTS)
            nmut = NMUTS;
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    memset(nth_of, 0, sizeof nth_of);
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    st13__Stg_actor_chaser_frame_update((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st13 Stg_actor_chaser_frame_update (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        for (k = 0; k < (u32)mlog.n && k < (u32)clog.n && k < MAXCALL; k++)
            fprintf(stderr, "  call %u: got kind %d (%llx %llx %llx) want kind %d (%llx %llx %llx) rec %s\n", k, clog.c[k].kind, clog.c[k].v[0], clog.c[k].v[1], clog.c[k].v[2], mlog.c[k].kind, mlog.c[k].v[0], mlog.c[k].v[1], mlog.c[k].v[2], memcmp(clog.c[k].rec, mlog.c[k].rec, SZ_R) ? "differs" : "same");
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 Stg_actor_chaser_frame_update (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st13 Stg_actor_chaser_frame_update (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial record is keep_ram) */
    r = ps1ram + REC;
    f0c_after = keep_ram[REC + 0xC];
    for (k = 0; k < nmut; k++)
        if (muts[k].kind == FTG_ST13_0DDC && muts[k].off == 0xC)
            f0c_after = muts[k].val;
    /* PS1-layout: the record's motion block, bytes 0xAD / 0x75, the halfword 0x15E and the word 0x4F0 as numbers from the asm above */
    if (memcmp(r + 0x2C, keep_ram + REC + 0x14, 8) != 0 || memcmp(r + 0x34, keep_ram + REC + 0x1C, 16) != 0 || memcmp(r + 0x5C, keep_ram + REC + 0x54, 8) != 0 || /* PS1-layout */
        r[0xAD] != keep_ram[REC + 0xAC] || r[0x75] != keep_ram[REC + 0x74] || /* PS1-layout */
        (r[0x15E] != 0x10 || r[0x15F] != 0x42) || clog.n < 2 || clog.c[0].kind != FTG_ST13_0DDC || /* PS1-layout */
        rd32(r + 0x4F0) != (f0c_after == 0 ? 1u : (u32)ret3648)) { /* PS1-layout */
        fprintf(stderr, "st13 Stg_actor_chaser_frame_update (%s, seed %u): by construction: a field is wrong\n", what, seed);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            al.n = 0;
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st13_Stg_actor_chaser_frame_update(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    pc_r4_install(&r4_t);
    for (i = 0; i < 1200; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x3000u + i * 7u, i, seen));
    }
    pc_r4_install(NULL);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 Stg_actor_chaser_frame_update: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
