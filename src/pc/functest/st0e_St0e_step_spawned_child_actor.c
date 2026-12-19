/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `St0e_step_spawned_child_actor` of the st0e overlay (src/ovl/st0e/text_8010148C.c; the C symbol of the PC build is st0e__St0e_step_spawned_child_actor): the per-frame step of an actor
 * record. The asm (St0e_step_spawned_child_actor.s of the matching build's split, 400 bytes), in order, s0 = the record:
 *   - the motion block is saved with unaligned word copies: 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C;
 *   - v0 = word 0x80, byte 0xAD = lbu 0xAC, halfword 0x15E = 0x4210; when v0 > 0x5F5E0F (unsigned) and lbu 6 & 0x80 is clear: byte 8 = 2, byte 9 = 0, return (no call);
 *   - St0e_apply_child_hit_damage(rec); v0 = Chase_step_toward_player(rec + 0x348, rec); word 0x358 = v0;
 *   - the handler: the word St0e_spawned_child_actor_mode_handlers + 4 * lbu 9 (read after the above), a code address, is called with rec;
 *   - lbu 8 (after the handler): when it is not 2: a1 = lbu 0xAC, v0 = lbu 0xAD (both after the handler); a1 != v0: Actor_anim_select_yaw_pose(rec, a1, 0), else Actor_anim_tick_b(rec); then St0e_update_move_contact_flags(rec);
 *     lh 0x6E (after it) nonzero: St0e_add_actor_near_entry(rec); then lbu 0 (after both) & 2: Shadow_queue_actor(rec, 0x40, 0x200, 0).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only) and
 * the handler a native function the table address resolves to (the r4 function table): one log record per call (callee, arguments as RAM offsets, a snapshot of the record at the call), then the
 * case's scripted effect (a byte stored into RAM after the call of a callee: "the callee changed this byte"; the offsets 9, 8, 0xAC, 0x6E, 0x6F and 0 are the ones the function reads after a call) and, for
 * Chase_step_toward_player, its scripted result. The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): the three copies, 0xAD, 0x15E as numbers from
 * the initial record, the early-out's stores and its absence of calls, the word 0x358. Model-only controls (each must differ from the asm model on at least three cases): the +0x5C copy missing, the fix copy
 * of 12 bytes, 0x15E = 0x4211, a signed early-out compare, the early-out mask 0x40, ">=" for the early-out, f09 read before St0e_apply_child_hit_damage, f09 read before Chase_step_toward_player, f08 read before the handler,
 * fAC / fAD read before the handler, fAD swapped into the Actor_anim_select_yaw_pose call, Actor_anim_select_yaw_pose's arguments reordered, f6E read before St0e_update_move_contact_flags, f6E tested as a byte, f00 read before St0e_update_move_contact_flags,
 * f00 read before St0e_add_actor_near_entry, Chase_step_toward_player's arguments swapped, the word stored at 0x35C, the word stored after the handler, the draw's arguments swapped, "& 4" for the draw test. */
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

void st0e__St0e_step_spawned_child_actor(StgRec *arg0);

#define REC 0x001F0000u
#define SZ_R 0x600u
#define TAB 0x001103B0u /* St0e_spawned_child_actor_mode_handlers: the handler table, 8 entries */
#define NH 3
#define HADDR(n) (PS1_KSEG0_BASE + 0x11000u + 0x100u * (n))
#define NFLAW 21
#define MAXCALL 12
#define K_H 200 /* log kind of handler n: K_H + n (above the FTG_ kinds) */

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

/* a scripted effect: after the call of `kind` the byte at record offset `off` becomes `val` */
typedef struct {
    int kind;
    u32 off;
    u8 val;
} Mut;
#define NMUT 9
#define NMUTS (NMUT + 4) /* the two K_H + 0 candidates add two more entries each (the other handlers' state bytes) */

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
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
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
    if (kind == FTG_3648C) {
        event(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
        return ret3648;
    }
    if (kind == FTG_C8CC)
        event(kind, hoff((const void *)(intptr_t)a), b, (long long)(u32)(c & 0xFFFFFFFFu) | ((c >> 32) << 8));
    else if (kind == FTG_22A8)
        event(kind, hoff((const void *)(intptr_t)a), (long long)(u32)b, (long long)(u32)c);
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
    u32 w80, idx, idx0, idx1, st, a1, v0, h6e, fac0, fad0, f00a, f00b, f00, v3648;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    memset(nth_of, 0, sizeof nth_of);
    /* PS1-layout: the record's motion block, the bytes 6 / 8 / 9 / 0xAC / 0xAD / 0x6E / 0, the words 0x80 / 0x358 and the halfword 0x15E, as in the asm above */
    rcopy(im, 0x2C, 0x14, 8);
    rcopy(im, 0x34, 0x1C, flaw == 2 ? 12 : 16);
    if (flaw != 1)
        rcopy(im, 0x5C, 0x54, 8);
    w80 = rd32(r + 0x80);
    r[0xAD] = r[0xAC];
    wr16(r + 0x15E, flaw == 3 ? 0x4211 : 0x4210);
    {
        int big = flaw == 4 ? (w80 > 0x5F5E0Fu && (int32_t)w80 > 0) : flaw == 6 ? w80 >= 0x5F5E0Fu : w80 > 0x5F5E0Fu;

        if (big && !(r[6] & (flaw == 5 ? 0x40u : 0x80u))) { /* PS1-layout */
            r[8] = 2; /* PS1-layout */
            r[9] = 0; /* PS1-layout */
            return;
        }
    }
    idx0 = r[9]; /* PS1-layout */
    event(FTG_ST0E_50A0, REC, 0, 0);
    idx1 = r[9]; /* PS1-layout */ /* flaw 7 takes f09 before St0e_apply_child_hit_damage, flaw 8 before Chase_step_toward_player */
    if (flaw == 17)
        event(FTG_3648C, REC, REC + 0x348, 0);
    else
        event(FTG_3648C, REC + 0x348, REC, 0);
    v3648 = (u32)ret3648;
    if (flaw != 19)
        wr32(r + (flaw == 18 ? 0x35C : 0x358), v3648);
    idx = flaw == 7 ? idx0 : flaw == 8 ? idx1 : r[9]; /* PS1-layout */
    st = r[8]; /* PS1-layout */
    fac0 = r[0xAC]; /* PS1-layout */
    fad0 = r[0xAD]; /* PS1-layout */
    {
        unsigned h = (rd32(im + TAB + 4u * idx) - HADDR(0)) / 0x100u;

        event(K_H + (int)h, REC, 0, 0);
    }
    if (flaw == 19)
        wr32(r + 0x358, v3648); /* PS1-layout */
    if (flaw != 9)
        st = r[8]; /* PS1-layout */
    if (flaw != 10) {
        fac0 = r[0xAC]; /* PS1-layout */
        fad0 = r[0xAD]; /* PS1-layout */
    }
    if (st != 2) {
        a1 = fac0;
        v0 = fad0;
        if (a1 != v0) {
            if (flaw == 11)
                event(FTG_22A8, REC, v0, 0);
            else if (flaw == 12)
                event(FTG_22A8, REC, 0, a1);
            else
                event(FTG_22A8, REC, a1, 0);
        } else {
            event(FTG_2488, REC, 0, 0);
        }
        h6e = rd16(r + 0x6E); /* PS1-layout */
        f00a = r[0]; /* PS1-layout */ /* flaw 15 takes f00 before St0e_update_move_contact_flags, flaw 16 after it but before St0e_add_actor_near_entry */
        event(FTG_ST0E_5148, REC, 0, 0);
        if (flaw != 13)
            h6e = rd16(r + 0x6E); /* PS1-layout */
        if (flaw == 14)
            h6e &= 0xFFu;
        f00b = r[0]; /* PS1-layout */
        if (h6e != 0)
            event(FTG_ST0E_51B0, REC, 0, 0);
        f00 = flaw == 15 ? f00a : flaw == 16 ? f00b : r[0]; /* PS1-layout */
        if (f00 & (flaw == 21 ? 4u : 2u)) {
            if (flaw == 20)
                event(FTG_C8CC, REC, 0x200, 0x40);
            else
                event(FTG_C8CC, REC, 0x40, 0x200);
        }
    }
}

static int run_case(const char *what, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r;
    u32 w80, early;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    /* the bytes the function reads: f80 around the early-out bound, f06 bit 7, f09 in 0..7, f08 in 0..3, f6E zero / byte-zero / nonzero, f00 any */
#define RB() (s = s * 1664525u + 1013904223u, (u8)(s >> 20))
    switch (t % 4u) {
    case 0: wr32(ps1ram + REC + 0x80, (u32)RB() * 0x1000u); break;
    case 1: wr32(ps1ram + REC + 0x80, 0x5F5E10u + RB()); break;
    case 2: wr32(ps1ram + REC + 0x80, 0x5F5E0Fu); break;
    default: wr32(ps1ram + REC + 0x80, PS1_KSEG0_BASE | ((u32)RB() << 8)); break;
    }
    ps1ram[REC + 6] = (u8)((ps1ram[REC + 6] & 0x7Fu) | ((RB() & 1u) << 7));
    ps1ram[REC + 9] = (u8)(RB() & 7);
    ps1ram[REC + 8] = (u8)(RB() & 3);
    switch (t % 3u) {
    case 0: wr16(ps1ram + REC + 0x6E, 0); break;
    case 1: wr16(ps1ram + REC + 0x6E, (u32)(1 + RB() % 3) << 8); break;
    default: {
        u32 lo = 1 + RB() % 5;
        wr16(ps1ram + REC + 0x6E, lo | ((u32)RB() << 8));
        break;
    }
    }
    for (k = 0; k < 8; k++)
        wr32(ps1ram + TAB + 4 * k, HADDR(k % NH));
    ret3648 = (s32)(RB() * 0x01010101u);
    nmut = 0;
    {
        static const struct { int kind; u32 off; } cand[NMUT] = {
            {FTG_ST0E_50A0, 9}, {FTG_3648C, 9}, {FTG_ST0E_50A0, 0xAC}, {K_H + 0, 8}, {K_H + 0, 0xAC}, {FTG_ST0E_5148, 0x6E}, {FTG_ST0E_5148, 0x6F}, {FTG_ST0E_5148, 0}, {FTG_ST0E_51B0, 0},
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
                if (cand[c].off == 0x6E || cand[c].off == 0x6F)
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
    st0e__St0e_step_spawned_child_actor((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st0e St0e_step_spawned_child_actor (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        for (k = 0; k < (u32)mlog.n && k < (u32)clog.n && k < MAXCALL; k++)
            fprintf(stderr, "  call %u: got kind %d (%llx %llx %llx) want kind %d (%llx %llx %llx) rec %s\n", k, clog.c[k].kind, clog.c[k].v[0], clog.c[k].v[1], clog.c[k].v[2], mlog.c[k].kind, mlog.c[k].v[0], mlog.c[k].v[1], mlog.c[k].v[2], memcmp(clog.c[k].rec, mlog.c[k].rec, SZ_R) ? "differs" : "same");
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st0e St0e_step_spawned_child_actor (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0e St0e_step_spawned_child_actor (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial record is keep_ram) */
    r = ps1ram + REC;
    w80 = rd32(keep_ram + REC + 0x80);
    early = (w80 > 0x5F5E0Fu && !(keep_ram[REC + 6] & 0x80u));
    /* PS1-layout: the record's motion block, byte 0xAD, the halfword 0x15E and the word 0x358 as numbers from the asm above */
    if (memcmp(r + 0x2C, keep_ram + REC + 0x14, 8) != 0 || memcmp(r + 0x34, keep_ram + REC + 0x1C, 16) != 0 || memcmp(r + 0x5C, keep_ram + REC + 0x54, 8) != 0 || /* PS1-layout */
        r[0xAD] != keep_ram[REC + 0xAC] || (r[0x15E] != 0x10 || r[0x15F] != 0x42) || /* PS1-layout */
        (early ? (clog.n != 0 || r[8] != 2 || r[9] != 0) : (clog.n < 3 || clog.c[0].kind != FTG_ST0E_50A0 || clog.c[1].kind != FTG_3648C || rd32(r + 0x358) != (u32)ret3648))) { /* PS1-layout */
        fprintf(stderr, "st0e St0e_step_spawned_child_actor (%s, seed %u): by construction: a field is wrong\n", what, seed);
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

void functest_st0e_St0e_step_spawned_child_actor(void) {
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
    for (i = 0; i < 1600; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x3000u + i * 7u, i, seen));
    }
    pc_r4_install(NULL);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0e St0e_step_spawned_child_actor: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
