/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, row and record offsets, and values derived by hand from the asm. */
/* Equivalence test of the spawn-row walker (FUNCTIONAL: MATCHING in m7-cgenfam2, demoted in m7-cgenfam2fix for its unproven `s8` latch; the PS1 build is INCLUDE_ASM): `Stg_row_spawn_walk` of the st13 overlay (src/ovl/st13/text_80104F90.c; the C symbol of the PC build is st13__Stg_row_spawn_walk), `func_8010C968` of st0e
 * (st0e__Stg_row_spawn_walk) and `Stg_row_spawn_walk` of st14 (st14__Stg_row_spawn_walk): three 700-byte functions with the same asm under masking of the relocations (the normalised splits are identical), so the same C body in each overlay
 * (records in include/ovl/stgrowspawn.h) and one test that runs each of the three on the same scenes. The asm (Stg_row_spawn_walk.s of the matching build's split), step by step, with R the stage record in a0 and T the
 * row list in a1: s1 = T, s0 = T + 0x10 (so the row's byte n is at s0 + n - 0x10), s3 = R + 0x2C, s2 = 0 (skip):
 *   - row: v1 = lbu row[1] (the kind). If it is 0x20: v1 = lbu row[2]; v0 = s2; if row[2] == 0x35 { a0 = lw s3[8] (the word at R + 0x34); if the flag query of a0 is not 0 { s2 = 1; v0 = 1 } }; if v0 is not 0: next row.
 *     Else the query of 0x60C: if set, func_8001DCD0(0x60C) (clears it); a0 = Pool_take_class20_actor(); store the object (below).
 *   - any other kind: s2 = 0 (so a 0x20 row keeps the s2 of the row before it, whatever that row was, and every other kind clears it). Kind 0x60: if row[2] == 0x2A { v1 = lb row[8]; if v1 == 2 { s2 = (query of the word at
 *     R + 0x2C) != 0 } else if v1 == 1 { if the query of the word at R + 0x30 is not 0 { s2 = 1 } } }; if s2 is not 0: next row; else a0 = Pool_take_class60_actor(); store the object. Kind 0xE0: v1 = Pool_take_classE0_object(); if it is 0: next row; else the record
 *     gets row[0] at +0, row[2..5] at +2..+5, row[8..0xB] at +0xC..+0xF, the halfwords row+0xC, row+0xE, row+0x10 at +0x38, +0x3A, +0x3C. Any other kind: next row.
 *   - the object of 0x20 and 0x60 rows (a0; 0: next row): row[0] at +0, row[2..5] at +2..+5, the halfword row[7] << 4 at +0x56, row[8..0xB] at +0xC..+0xF, the halfwords row+0xC at +0x14 and row+0xE at +0x16, then
 *     the word (lh +0x14) << 16 at +0x1C, the halfword row+0x10 at +0x18, the words (lh +0x16) << 16 at +0x20 and (lh +0x18) << 16 at +0x24.
 *   - next row: s1 += 0x14, s0 += 0x14; repeat while lb s1[0] != -1 (the first row is never tested: a do-while).
 * Nothing else is written but the stack. The callees run **for real** (the three pool allocators, with their in-use words D_800987E8 / D_800987CC / D_800989CC; func_8001DCD0 clears a scene flag) except the flag
 * query Sce_flag_test, which is a double (it answers from the image's flag table, the bit n & 7 from the top of byte n >> 3, as the real one does). All five callees record into ONE ordered event log (the hooks of
 * wraps.h: Sce_flag_test's double, ft_gen_hook for func_8001DCD0, ft_hook_st08_hit for Pool_take_class20_actor, ft_hook_Pool_take_class60_actor, ft_hook_Pool_take_classE0_object; each but the query delegates to the real callee): a query with
 * its number and answer, a clear with its number, an allocation with its pool and the slot it returned. So the order of the calls shows, e.g. that on a 0x20 row with 0x60C set the clear (0x8010810C) comes
 * before the allocation (0x80108114); any other callee reaching a hook is logged as a stray event.
 *
 * Expectations. (1) `lits`: a literal scene (every number below worked out by hand from the description above): nine rows, the expected object fields written as numbers, and the expected event log. (2) `model()`: the
 * asm above on a register copy over the same image, calling the same callees through the same hooks; the C's final 2 MiB image and its event log (every call, its arguments and its result, in order) must equal the
 * model's, on 400 seeded scenes for each of the three units, and the model must give the literal scene's event log too.
 * Model-only controls (each must differ from the asm model on at least three cases): s2 cleared at the start of every row, s2 not cleared by the other kinds, the 0x35 test reading R + 0x30, the selectors 1 and 2 swapped,
 * 0x60C not cleared, the word +0x1C made from the halfword +0x16, the byte 7 shifted by 3, the first row tested for the end, the halfwords of an 0xE0 record swapped (+0x38 / +0x3C), the 0x20 object from the
 * 0x60 pool, the word +0x18 from row+0xE, the sub-kind 0x36 for 0x35, the selector 2 answered negated, the 0xE0 record's halfwords stored only when the row byte 8 is nonzero, the 0x20 row's
 * allocation made between the query of 0x60C and its clear (the image is the same: only the event log tells). Hand mutants of the C under test that this test fails are listed in the reports of m7-families5-r1
 * and m7-ftcov1v-r2. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_row_spawn_walk(StgRec *, u32);
void st0e__Stg_row_spawn_walk(StgRec *, s32);
void st14__Stg_row_spawn_walk(StgRec *, s32);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
void func_8001DCD0(u32 flag);
u8 *__real_Pool_take_class20_actor(void);
u8 *__real_Pool_take_class60_actor(void);
u8 *__real_Pool_take_classE0_object(void);
void __real_func_8001DCD0(u32 n);

#define A(off) (PS1_KSEG0_BASE + (off))
#define O_SCE 0x000BE378u   /* Sce_flag */
#define O_USED_A 0x000987E8u /* D_800987E8: the in-use word of the 0x3C0-byte pool of Pool_take_class20_actor */
#define O_USED_B 0x000987CCu /* D_800987CC: the 0x10C-byte pool of Pool_take_class60_actor */
#define O_USED_C 0x000989CCu /* D_800989CC: the 0x50-byte pool of Pool_take_classE0_object */
#define O_POOL_A 0x0009F108u /* D_8009F108: 16 slots */
#define O_POOL_B 0x0009CF88u /* D_8009CF88: 32 slots */
#define O_POOL_C 0x000BF118u /* D_800BF118: 32 records */
#define O_REC 0x001F0000u    /* the stage record */
#define O_ROWS 0x00171000u   /* the row list */
#define NUNIT 3
#define NFLAW 15

typedef void CallFn(u32 table);

static void call_st13(u32 t) { st13__Stg_row_spawn_walk((StgRec *)(ps1ram + O_REC), t); }
static void call_st0e(u32 t) { st0e__Stg_row_spawn_walk((StgRec *)(ps1ram + O_REC), (s32)t); }
static void call_st14(u32 t) { st14__Stg_row_spawn_walk((StgRec *)(ps1ram + O_REC), (s32)t); }
static void model(u32 table, unsigned flaw);
static void call_model(u32 t) { model(t, 0); }

static const struct {
    const char *name;
} units[NUNIT + 1] = {
    {"st13 Stg_row_spawn_walk"},
    {"st0e Stg_row_spawn_walk"},
    {"st14 Stg_row_spawn_walk"},
    {"the asm model"},
};

static u32 rd8(u32 off) { return ps1ram[off]; }
static u32 rd16(u32 off) { return (u32)ps1ram[off] | ((u32)ps1ram[off + 1] << 8); }
static u32 rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void wr16(u32 off, u32 v) { ps1ram[off] = (u8)v; ps1ram[off + 1] = (u8)(v >> 8); }
static void wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static u32 alloc_off(const u8 *p) { return p == NULL ? 0 : (u32)(p - ps1ram); } /* a pool slot's offset, 0 for none */

/* the common event log of the five callees: kind, argument (a flag number), result (a query's answer, an allocation's slot offset) */
enum { EV_Q = 1, EV_CLR, EV_A, EV_B, EV_C, EV_STRAY };
typedef struct {
    u32 kind, arg, res;
} Ev;
#define MAXEV 64
static Ev ev_log[MAXEV];
static int ev_n;
static void ev_put(u32 kind, u32 arg, u32 res) {
    if (ev_n < MAXEV) {
        ev_log[ev_n].kind = kind;
        ev_log[ev_n].arg = arg;
        ev_log[ev_n].res = res;
    }
    ev_n++;
}
/* the double of Sce_flag_test */
static s32 q_hook(u32 n) {
    s32 v = (rd8(O_SCE + (n >> 3)) & (0x80u >> (n & 7))) != 0;

    ev_put(EV_Q, n, (u32)v);
    return v;
}
/* the recording wrappers of the other four, which call the real callees */
static long long ev_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_DCD0) {
        ev_put(EV_CLR, (u32)a, 0);
        __real_func_8001DCD0((u32)a);
    } else {
        ev_put(EV_STRAY, (u32)kind, 0);
    }
    return 0;
}
static long long ev_st08(int kind, long long a, long long b, long long c) {
    u8 *p;

    (void)a;
    (void)b;
    (void)c;
    if (kind != FTG_ST08_31418) {
        ev_put(EV_STRAY, (u32)kind, 0);
        return 0;
    }
    p = __real_Pool_take_class20_actor();
    ev_put(EV_A, 0, alloc_off(p));
    return (long long)(intptr_t)p;
}
static u8 *ev_alloc_b(void) {
    u8 *p = __real_Pool_take_class60_actor();

    ev_put(EV_B, 0, alloc_off(p));
    return p;
}
static u8 *ev_alloc_c(void) {
    u8 *p = __real_Pool_take_classE0_object();

    ev_put(EV_C, 0, alloc_off(p));
    return p;
}
static int ev_same(int n_a, const Ev *a, int n_b, const Ev *b) { return n_a == n_b && memcmp(a, b, sizeof(Ev) * (unsigned)(n_a < MAXEV ? n_a : MAXEV)) == 0; }

static u8 *snap, *img_c, *img_m;

/* the asm on a register copy over the image; flaw 0 is the asm, 1.. the model-only controls */
static void model(u32 table, unsigned flaw) {
    u32 s1 = table & 0x1FFFFFu, s0 = s1 + 0x10, s2 = 0, s3 = O_REC + 0x2C, v0, v1, a0;
    int first = 1;

    for (;;) {
        u32 obj = 0;
        int make = 0, kind_e0 = 0;

        if (flaw == 8 && first && (s8)rd8(s1) == -1)
            break;
        first = 0;
        if (flaw == 1)
            s2 = 0;
        v1 = rd8(s0 - 0xF);
        if (v1 == 0x20) {
            v1 = rd8(s0 - 0xE);
            v0 = s2;
            if (v1 == (flaw == 12 ? 0x36u : 0x35u)) {
                a0 = rd32(s3 + (flaw == 3 ? 4u : 8u));
                if (q_hook(a0) != 0) {
                    s2 = 1;
                    v0 = s2;
                }
            }
            if (v0 != 0)
                goto next;
            if (flaw == 15) { /* the allocation between the query and the clear */
                v0 = q_hook(0x60C);
                obj = alloc_off(Pool_take_class20_actor());
                if (v0 != 0)
                    func_8001DCD0(0x60C);
            } else {
                if (q_hook(0x60C) != 0 && flaw != 5)
                    func_8001DCD0(0x60C);
                obj = alloc_off(flaw == 10 ? Pool_take_class60_actor() : Pool_take_class20_actor());
            }
            make = obj != 0;
        } else {
            if (flaw != 2)
                s2 = 0;
            if (v1 == 0x60) {
                v1 = rd8(s0 - 0xE);
                v0 = s2;
                if (v1 == 0x2A) {
                    u32 sel = (u32)(s32)(s8)rd8(s0 - 8);

                    if (flaw == 4 && (sel == 1 || sel == 2))
                        sel = 3 - sel;
                    if (sel == 2) {
                        a0 = rd32(s3 + 0);
                        s2 = q_hook(a0) != 0;
                        if (flaw == 13)
                            s2 = !s2;
                    } else if (sel == 1) {
                        a0 = rd32(s3 + 4);
                        if (q_hook(a0) != 0)
                            s2 = 1;
                    }
                    v0 = s2;
                }
                if (v0 != 0)
                    goto next;
                obj = alloc_off(Pool_take_class60_actor());
                make = obj != 0;
            } else if (v1 == 0xE0) {
                u32 r = alloc_off(Pool_take_classE0_object());

                if (r == 0)
                    goto next;
                kind_e0 = 1;
                obj = r;
                make = 1;
            } else
                goto next;
        }
        if (make) {
            if (kind_e0) {
                wr8(obj + 0, rd8(s1));
                wr8(obj + 2, rd8(s0 - 0xE));
                wr8(obj + 3, rd8(s0 - 0xD));
                wr8(obj + 4, rd8(s0 - 0xC));
                wr8(obj + 5, rd8(s0 - 0xB));
                wr8(obj + 0xC, rd8(s0 - 8));
                wr8(obj + 0xD, rd8(s0 - 7));
                wr8(obj + 0xE, rd8(s0 - 6));
                wr8(obj + 0xF, rd8(s0 - 5));
                if (flaw != 9) {
                    wr16(obj + 0x38, rd16(s0 - 4));
                    wr16(obj + 0x3A, rd16(s0 - 2));
                    wr16(obj + 0x3C, rd16(s0 + 0));
                } else {
                    wr16(obj + 0x38, rd16(s0 + 0));
                    wr16(obj + 0x3A, rd16(s0 - 2));
                    wr16(obj + 0x3C, rd16(s0 - 4));
                }
                if (flaw == 14 && rd8(s0 - 8) == 0) {
                    wr16(obj + 0x38, 0);
                    wr16(obj + 0x3A, 0);
                    wr16(obj + 0x3C, 0);
                }
            } else {
                u32 v, w;

                wr8(obj + 0, rd8(s1));
                wr8(obj + 2, rd8(s0 - 0xE));
                wr8(obj + 3, rd8(s0 - 0xD));
                wr8(obj + 4, rd8(s0 - 0xC));
                wr8(obj + 5, rd8(s0 - 0xB));
                wr16(obj + 0x56, rd8(s0 - 9) << (flaw == 7 ? 3 : 4));
                wr8(obj + 0xC, rd8(s0 - 8));
                wr8(obj + 0xD, rd8(s0 - 7));
                wr8(obj + 0xE, rd8(s0 - 6));
                wr8(obj + 0xF, rd8(s0 - 5));
                wr16(obj + 0x14, rd16(s0 - 4));
                wr16(obj + 0x16, rd16(s0 - 2));
                v = (u32)(s32)(s16)rd16(obj + 0x14);
                w = rd16(s0 + 0);
                if (flaw == 6)
                    v = (u32)(s32)(s16)rd16(obj + 0x16);
                wr32(obj + 0x1C, v << 16);
                wr16(obj + 0x18, flaw == 11 ? rd16(s0 - 2) : w);
                v = (u32)(s32)(s16)rd16(obj + 0x16);
                wr32(obj + 0x20, v << 16);
                v = (u32)(s32)(s16)rd16(obj + 0x18);
                wr32(obj + 0x24, v << 16);
            }
        }
    next:
        s1 += 0x14;
        s0 += 0x14;
        if ((s8)rd8(s1) == -1)
            break;
    }
}

/* the pattern image the cases start from */
static u8 pat_ram[PS1_RAM_SIZE];

typedef struct {
    u32 s;
} Rng;
static u32 rn(Rng *r) {
    r->s = r->s * 1664525u + 1013904223u;
    return r->s >> 8;
}

/* a random scene: the record's three flag numbers, the flag table, the pools' in-use words and a row list */
static void gen(unsigned seed) {
    Rng r = {seed * 2654435761u + 77u};
    static const u32 used_pick[6] = {0u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0xC0000000u, 0x7FFFFFFFu, 0xFFFF0000u};
    u32 k, nrows, i;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0x100; k++)
        wr8(O_SCE + k, (rn(&r) % 3u) ? 0 : rn(&r)); /* sparse bits */
    wr32(O_REC + 0x2C, (rn(&r) % 4u) ? 0x100u + rn(&r) % 0x40u : 0x60Cu);
    wr32(O_REC + 0x30, (rn(&r) % 4u) ? 0x100u + rn(&r) % 0x40u : 0x60Cu);
    wr32(O_REC + 0x34, (rn(&r) % 4u) ? 0x100u + rn(&r) % 0x40u : 0x60Cu);
    for (k = 0; k < 3; k++) { /* a few of the numbers are made to hit set bits */
        u32 n = rd32(O_REC + 0x2C + 4 * k);

        if (rn(&r) % 2u)
            wr8(O_SCE + (n >> 3), rd8(O_SCE + (n >> 3)) | (0x80u >> (n & 7)));
        else
            wr8(O_SCE + (n >> 3), rd8(O_SCE + (n >> 3)) & ~(0x80u >> (n & 7)));
    }
    if (rn(&r) % 2u)
        wr8(O_SCE + (0x60Cu >> 3), rd8(O_SCE + (0x60Cu >> 3)) | (0x80u >> (0x60Cu & 7)));
    k = rn(&r) % 8u;
    wr32(O_USED_A, k < 6 ? used_pick[k] : (rn(&r) << 8) | rn(&r));
    k = rn(&r) % 8u;
    wr32(O_USED_B, k < 6 ? used_pick[k] : (rn(&r) << 8) | rn(&r));
    k = rn(&r) % 8u;
    wr32(O_USED_C, k < 6 ? used_pick[k] : (rn(&r) << 8) | rn(&r));
    nrows = 1 + rn(&r) % 7u;
    for (i = 0; i < nrows; i++) {
        u32 at = O_ROWS + 0x14u * i, p = rn(&r) % 16u;
        u32 kind = p < 5 ? 0x20u : p < 10 ? 0x60u : p < 14 ? 0xE0u : rn(&r);
        u32 f02 = (rn(&r) % 3u) ? ((kind == 0x20u) ? 0x35u : (kind == 0x60u) ? 0x2Au : rn(&r)) : rn(&r);
        u32 f08 = (rn(&r) % 4u) ? 1u + rn(&r) % 2u : ((rn(&r) % 2u) ? 0u : rn(&r));

        if (rn(&r) % 6u == 0)
            f02 = (f02 == 0x35u) ? 0x36u : 0x35u;
        wr8(at + 0, (rn(&r) % 12u == 0 && i == 0) ? 0xFFu : rn(&r) % 0xFFu);
        wr8(at + 1, kind);
        wr8(at + 2, f02);
        for (k = 3; k < 8; k++)
            wr8(at + k, rn(&r));
        wr8(at + 8, f08);
        for (k = 9; k < 0xC; k++)
            wr8(at + k, rn(&r));
        wr16(at + 0xC, (rn(&r) % 3u) ? rn(&r) : 0x8000u | rn(&r));
        wr16(at + 0xE, (rn(&r) % 3u) ? rn(&r) : 0x8000u | rn(&r));
        wr16(at + 0x10, (rn(&r) % 3u) ? rn(&r) : 0x8000u | rn(&r));
        wr16(at + 0x12, rn(&r));
    }
    wr8(O_ROWS + 0x14u * nrows, 0xFF); /* the end row */
    wr8(O_ROWS + 0x14u * nrows + 1, 0x20);
    for (k = 0; k < 0x14; k++)
        wr8(O_ROWS + 0x14u * (nrows + 1) + k, 0xFE); /* nothing past the end row may be read */
}

#define NCASE 400

/* NCASE seeded scenes of one unit against the model; unit 0 also counts the flaw controls. */
static int same_run(unsigned unit, CallFn *fn, unsigned seen[NFLAW + 1]) {
    u32 table = A(O_ROWS);
    static Ev log_m[MAXEV], log_c[MAXEV];
    int n_m, n_c, ok = 1;
    unsigned f, i;

    for (i = 0; i < NCASE; i++) {
        gen(unit * 100000u + i);
        memcpy(snap, ps1ram, PS1_RAM_SIZE);
        ev_n = 0;
        fn(table);
        memcpy(img_c, ps1ram, PS1_RAM_SIZE);
        n_c = ev_n;
        memcpy(log_c, ev_log, sizeof log_c);
        memcpy(ps1ram, snap, PS1_RAM_SIZE);
        ev_n = 0;
        model(table, 0);
        memcpy(img_m, ps1ram, PS1_RAM_SIZE);
        n_m = ev_n;
        memcpy(log_m, ev_log, sizeof log_m);
        if (n_m > MAXEV) {
            fprintf(stderr, "%s (case %u): %d events overflow the log\n", units[unit].name, i, n_m);
            ok = 0;
        }
        if (memcmp(img_c, img_m, PS1_RAM_SIZE) != 0 || !ev_same(n_c, log_c, n_m, log_m)) {
            u32 k;
            int e;

            for (k = 0; k < PS1_RAM_SIZE; k++)
                if (img_c[k] != img_m[k])
                    break;
            for (e = 0; e < n_c && e < n_m && e < MAXEV; e++)
                if (memcmp(&log_c[e], &log_m[e], sizeof(Ev)) != 0)
                    break;
            fprintf(stderr, "%s (case %u): the C and the asm model differ (first image byte 0x%X, %d vs %d events, first differing event %d)\n", units[unit].name, i, (unsigned)k, n_c, n_m, e);
            ok = 0;
        }
        if (unit == 0) {
            for (f = 1; f <= NFLAW; f++) {
                memcpy(ps1ram, snap, PS1_RAM_SIZE);
                ev_n = 0;
                model(table, f);
                if (memcmp(ps1ram, img_m, PS1_RAM_SIZE) != 0 || !ev_same(ev_n, ev_log, n_m, log_m))
                    seen[f]++;
            }
        }
        memcpy(ps1ram, snap, PS1_RAM_SIZE);
    }
    return ok;
}

/* the literal scene, every number worked out by hand from the description in the header */
typedef struct {
    u8 f00, kind, f02, f03, f04, f05, f06, f07, f08, f09, f0A, f0B;
    u16 f0C, f0E, f10;
} LitRow;

static void put_row(u32 at, const LitRow *r) {
    wr8(at + 0, r->f00);
    wr8(at + 1, r->kind);
    wr8(at + 2, r->f02);
    wr8(at + 3, r->f03);
    wr8(at + 4, r->f04);
    wr8(at + 5, r->f05);
    wr8(at + 6, r->f06);
    wr8(at + 7, r->f07);
    wr8(at + 8, r->f08);
    wr8(at + 9, r->f09);
    wr8(at + 0xA, r->f0A);
    wr8(at + 0xB, r->f0B);
    wr16(at + 0xC, r->f0C);
    wr16(at + 0xE, r->f0E);
    wr16(at + 0x10, r->f10);
    wr16(at + 0x12, 0x5A5A);
}

static int lits(unsigned unit, CallFn *fn) {
    static const LitRow rows[9] = {
        /* 0: a 0x20 row: spawns in slot 0 of the pool A and clears the flag 0x60C */
        {0x12, 0x20, 0x11, 0x22, 0x33, 0x44, 0x55, 0x07, 0x81, 0x91, 0xA1, 0xB1, 0x8001, 0x7FFF, 0x1234},
        /* 1: a 0x60 row of selector 2, the flag 0x100 is set: skipped */
        {0x13, 0x60, 0x2A, 0x01, 0x02, 0x03, 0x04, 0x05, 0x02, 0x06, 0x07, 0x08, 0x0101, 0x0202, 0x0303},
        /* 2: a 0x60 row of selector 1, the flag 0x101 is clear: slot 0 of the pool B */
        {0x14, 0x60, 0x2A, 0x23, 0x34, 0x45, 0x56, 0xFF, 0x01, 0x92, 0xA2, 0xB2, 0x0102, 0x0304, 0xFFFF},
        /* 3: an 0xE0 row: record 0 of the pool C */
        {0x15, 0xE0, 0x56, 0x67, 0x78, 0x89, 0x9A, 0xAB, 0x01, 0x02, 0x03, 0x04, 0xAAAA, 0xBBBB, 0xCCCC},
        /* 4: a 0x20 row of the sub-kind 0x35, the flag 0x102 is set: skipped, and the skip stays set */
        {0x16, 0x20, 0x35, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x0001, 0x0001, 0x0001},
        /* 5: a 0x20 row of another sub-kind: skipped through the skip of the row before */
        {0x17, 0x20, 0x00, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0002, 0x0002, 0x0002},
        /* 6: another kind: clears the skip, makes nothing */
        {0x18, 0x77, 0x00, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x0003, 0x0003, 0x0003},
        /* 7: a 0x20 row: slot 1 of the pool A */
        {0x19, 0x20, 0x00, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A7B, 0x7C7D, 0x7E7F},
        /* 8: the end row */
        {0xFF, 0x20, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    };
    /* row 0: the query of 0x60C (set), its clear, then the allocation; row 1: the query of f2C = 0x100 (set: skipped); row 2: the query of f30 = 0x101 (clear), the pool B; row 3: the pool C; row 4: the
     * query of f34 = 0x102 (set: skipped); rows 5 and 6: nothing; row 7: the query of 0x60C (now clear: no clear), the pool A's next slot */
    static const Ev want[10] = {
        {EV_Q, 0x60C, 1}, {EV_CLR, 0x60C, 0}, {EV_A, 0, O_POOL_A}, {EV_Q, 0x100, 1}, {EV_Q, 0x101, 0},
        {EV_B, 0, O_POOL_B}, {EV_C, 0, O_POOL_C}, {EV_Q, 0x102, 1}, {EV_Q, 0x60C, 0}, {EV_A, 0, O_POOL_A + 0x3C0},
    };
    int ok = 1;
    unsigned i, n;
    u32 k, a0 = O_POOL_A, a1 = O_POOL_A + 0x3C0, b0 = O_POOL_B, c0 = O_POOL_C;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0x100; k++)
        wr8(O_SCE + k, 0);
    wr32(O_REC + 0x2C, 0x100);
    wr32(O_REC + 0x30, 0x101);
    wr32(O_REC + 0x34, 0x102);
    wr8(O_SCE + (0x100u >> 3), 0x80u >> (0x100u & 7)); /* 0x100 set */
    wr8(O_SCE + (0x102u >> 3), rd8(O_SCE + (0x102u >> 3)) | (0x80u >> (0x102u & 7))); /* 0x102 set, 0x101 clear */
    wr8(O_SCE + (0x60Cu >> 3), 0x80u >> (0x60Cu & 7));                                /* 0x60C set */
    wr32(O_USED_A, 0);
    wr32(O_USED_B, 0);
    wr32(O_USED_C, 0);
    for (i = 0; i < 9; i++)
        put_row(O_ROWS + 0x14u * i, &rows[i]);
    wr32(O_ROWS + 0x14u * 9, 0xFEFEFEFEu);
    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    ev_n = 0;
    fn(A(O_ROWS));
    n = (unsigned)ev_n;
    if (n != 10) {
        fprintf(stderr, "%s: literal: %u events (want 10)\n", units[unit].name, n);
        ok = 0;
    }
    for (i = 0; i < 10 && i < n && i < MAXEV; i++)
        if (memcmp(&ev_log[i], &want[i], sizeof(Ev)) != 0) {
            fprintf(stderr, "%s: literal: event %u is %u %X %X (want %u %X %X)\n", units[unit].name, i, ev_log[i].kind, ev_log[i].arg, ev_log[i].res, want[i].kind, want[i].arg, want[i].res);
            ok = 0;
        }
    /* the flag 0x60C is cleared, the others as they were (the byte 0x20 holds the flags 0x100 and 0x102) */
    if ((rd8(O_SCE + (0x60Cu >> 3)) & (0x80u >> (0x60Cu & 7))) != 0 || rd8(O_SCE + 0x20u) != 0xA0u) /* 0x100 and 0x102 share the byte 0x20: bits 0x80 and 0x20 */ {
        fprintf(stderr, "%s: literal: the flag table after the run is wrong\n", units[unit].name);
        ok = 0;
    }
    /* object 0 (row 0), slot 0 of the pool A: bytes, 0x56 = 7 << 4, the halfwords and the 16.16 words (0x8001 is negative, 0x7FFF is not) */
    if (!(rd8(a0 + 0) == 0x12 && rd8(a0 + 2) == 0x11 && rd8(a0 + 3) == 0x22 && rd8(a0 + 4) == 0x33 && rd8(a0 + 5) == 0x44 && rd16(a0 + 0x56) == 0x70 && rd8(a0 + 0xC) == 0x81 && rd8(a0 + 0xD) == 0x91 &&
          rd8(a0 + 0xE) == 0xA1 && rd8(a0 + 0xF) == 0xB1 && rd16(a0 + 0x14) == 0x8001 && rd16(a0 + 0x16) == 0x7FFF && rd16(a0 + 0x18) == 0x1234 && rd32(a0 + 0x1C) == (0x8001u << 16) &&
          rd32(a0 + 0x20) == 0x7FFF0000u && rd32(a0 + 0x24) == 0x12340000u && rd8(a0 + 6) == 3)) {
        fprintf(stderr, "%s: literal: object 0 is wrong\n", units[unit].name);
        ok = 0;
    }
    /* object 1 (row 2), slot 0 of the pool B */
    if (!(rd8(b0 + 0) == 0x14 && rd8(b0 + 2) == 0x2A && rd8(b0 + 3) == 0x23 && rd8(b0 + 4) == 0x34 && rd8(b0 + 5) == 0x45 && rd16(b0 + 0x56) == 0xFF0 && rd8(b0 + 0xC) == 0x01 && rd8(b0 + 0xD) == 0x92 &&
          rd8(b0 + 0xE) == 0xA2 && rd8(b0 + 0xF) == 0xB2 && rd16(b0 + 0x14) == 0x0102 && rd16(b0 + 0x16) == 0x0304 && rd16(b0 + 0x18) == 0xFFFF && rd32(b0 + 0x1C) == 0x01020000u &&
          rd32(b0 + 0x20) == 0x03040000u && rd32(b0 + 0x24) == 0xFFFF0000u && rd8(b0 + 6) == 3)) {
        fprintf(stderr, "%s: literal: object 1 is wrong\n", units[unit].name);
        ok = 0;
    }
    /* the record of row 3, record 0 of the pool C */
    if (!(rd8(c0 + 0) == 0x15 && rd8(c0 + 2) == 0x56 && rd8(c0 + 3) == 0x67 && rd8(c0 + 4) == 0x78 && rd8(c0 + 5) == 0x89 && rd8(c0 + 0xC) == 0x01 && rd8(c0 + 0xD) == 0x02 && rd8(c0 + 0xE) == 0x03 &&
          rd8(c0 + 0xF) == 0x04 && rd16(c0 + 0x38) == 0xAAAA && rd16(c0 + 0x3A) == 0xBBBB && rd16(c0 + 0x3C) == 0xCCCC && rd8(c0 + 6) == 3)) {
        fprintf(stderr, "%s: literal: record 0 is wrong\n", units[unit].name);
        ok = 0;
    }
    /* object 3 (row 7), slot 1 of the pool A */
    if (!(rd8(a1 + 0) == 0x19 && rd8(a1 + 2) == 0x00 && rd8(a1 + 3) == 0x71 && rd8(a1 + 4) == 0x72 && rd8(a1 + 5) == 0x73 && rd16(a1 + 0x56) == 0x750 && rd8(a1 + 0xC) == 0x76 && rd8(a1 + 0xD) == 0x77 &&
          rd8(a1 + 0xE) == 0x78 && rd8(a1 + 0xF) == 0x79 && rd16(a1 + 0x14) == 0x7A7B && rd16(a1 + 0x16) == 0x7C7D && rd16(a1 + 0x18) == 0x7E7F && rd32(a1 + 0x1C) == 0x7A7B0000u &&
          rd32(a1 + 0x20) == 0x7C7D0000u && rd32(a1 + 0x24) == 0x7E7F0000u)) {
        fprintf(stderr, "%s: literal: object 3 is wrong\n", units[unit].name);
        ok = 0;
    }
    /* the in-use words: two slots of the pool A, one of each of the others */
    if (rd32(O_USED_A) != 0xC0000000u || rd32(O_USED_B) != (1u << 31) || rd32(O_USED_C) != (1u << 31)) {
        fprintf(stderr, "%s: literal: in-use words %08X %08X %08X (want C0000000 and two of the top bit)\n", units[unit].name, rd32(O_USED_A), rd32(O_USED_B), rd32(O_USED_C));
        ok = 0;
    }
    /* nothing else changed: outside the three used slots and records (each pool slot's header is written by the allocator), the in-use words and the flag byte of 0x60C */
    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if ((k >= O_POOL_A && k < O_POOL_A + 2 * 0x3C0) || (k >= O_POOL_B && k < O_POOL_B + 0x10C) || (k >= O_POOL_C && k < O_POOL_C + 0x50))
            continue;
        if (k == O_USED_A || k == O_USED_B || k == O_USED_C || (k >= O_USED_A && k < O_USED_A + 4) || (k >= O_USED_B && k < O_USED_B + 4) || (k >= O_USED_C && k < O_USED_C + 4) || k == O_SCE + (0x60Cu >> 3))
            continue;
        if (ps1ram[k] != snap[k]) {
            fprintf(stderr, "%s: literal: a store outside the objects at 0x%X\n", units[unit].name, k);
            ok = 0;
            break;
        }
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    return ok;
}


void functest_st13_Stg_row_spawn_walk(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    snap = malloc(PS1_RAM_SIZE);
    img_c = malloc(PS1_RAM_SIZE);
    img_m = malloc(PS1_RAM_SIZE);
    FT_CHECK(snap != NULL && img_c != NULL && img_m != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    ft_hook_Sce_flag_test = q_hook;
    ft_gen_hook = ev_gen;
    ft_hook_st08_hit = ev_st08;
    ft_hook_Pool_take_class60_actor = ev_alloc_b;
    ft_hook_Pool_take_classE0_object = ev_alloc_c;

    /* st0e and st14 have the st13 asm word for word (relocations aside). The model gives the literal scene's log too. */
    FT_CHECK(lits(NUNIT, call_model));
    FT_CHECK(lits(0, call_st13));
    FT_CHECK(same_run(0, call_st13, seen));
    FT_CHECK(lits(1, call_st0e));
    FT_CHECK(same_run(1, call_st0e, seen));
    FT_CHECK(lits(2, call_st14));
    FT_CHECK(same_run(2, call_st14, seen));
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13_Stg_row_spawn_walk: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    ft_hook_Sce_flag_test = NULL;
    ft_gen_hook = NULL;
    ft_hook_st08_hit = NULL;
    ft_hook_Pool_take_class60_actor = NULL;
    ft_hook_Pool_take_classE0_object = NULL;
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
    free(snap);
    free(img_c);
    free(img_m);
}
