/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH copies of `Stg_slot_emitter_spiral_step` in st0b and st0d (src/ovl/st0b/effects_and_shots.c,
 * src/ovl/st0d/near_actors_and_awards.c; C symbols <unit>__Stg_slot_emitter_spiral_step; m7-demfunc1). Their asm is the same apart from the two word tables (K: st0b
 * D_8011BE30, st0d St0d_spiral_emitter_distances; Y = K + 0x10). The expectation comes from st0b's asm (Stg_slot_emitter_spiral_step.s of the matching build's split, 0x1F0
 * bytes), read instruction by instruction:
 *
 *   t = Nearobj_lookup_id((s8) byte +0xC); d = (s8) byte +0xD; d == 0: byte t[0] & 1 clear, or d == 1: halfword t+0x44 == 0 (lh): byte +8 += 1 and return. Else
 *   f = (s8) byte +0xF; f < 0x40: byte +0xF = f + 1; halfwords +0x1C/+0x1E/+0x20 = t+0x14/+0x16/+0x18; a = ((s16) t+0x56 + 0x800) & 0xFFF, k = K[d] (lw):
 *   +0x1C += (u32)(rsin(a) * k) >> 12 (srl: a logical shift), then +0x20 += (u32)(rcos(a) * k) >> 12 (t+0x56 read again for it), then +0x1E -= Y[(s8) +0xD]
 *   (read again). Then for i = 0..5, slot = rec + 0x28 + 2 i: flags = byte slot[0]; flags & 1: draw(rec, (t+0x56 (lhu, read again each time) + 0x800) &
 *   0xFFF, (s8) slot[1]), then slot[1] = (read after the call) + 1, and to 0 when (s8) of that >= 0x19; else when i < (s8) byte +0xF >> 2 (byte +0xF read
 *   again, the compare unsigned: a negative limit sets every slot): slot[0] = flags | 1.
 *
 * The callees: Nearobj_lookup_id a scripted double (wraps.h: ft_hook_Nearobj_lookup_id), Stg_draw_slot_pair_spiral a recording double (FUNCTEST_OVL_DOUBLES, FTG_D:
 * FTG_ST0B_SPIRAL_DRAW / FTG_ST0D_SPIRAL_DRAW) that may rewrite t+0x56, byte +0xF and the current slot's step (so each must be read again after it); rsin
 * and rcos run for real (pure: the libgte HLE, the model calls the same). Every call is logged with its arguments and a snapshot of the record's first 0x40
 * bytes. Two independent expectations: literal rows (by hand) and `model()`, the asm in its order over an image of ps1ram, for a seeded sweep; model-only
 * controls (`g_wrong` 1..15) must each be rejected. ps1ram and the scratchpad are restored at the end and checked byte for byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st0b__Stg_slot_emitter_spiral_step(StgRec *rec);
void st0d__Stg_slot_emitter_spiral_step(StgRec *rec);

#define REC_A 0x001C0000u /* the records */
#define T_A 0x001A0000u   /* the looked-up objects */
#define SNAP 0x40u
#define SINE 0x00092348u /* D_80092348: libgte's quarter-wave table, read by rsin and rcos */

enum { K_LOOKUP = 1, K_DRAW };

typedef void StepFn(StgRec *rec);

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static unsigned g_wrong;
static u32 g_k;     /* the copy's K table */
static int g_kind;  /* the copy's FTG kind of the draw */

typedef struct {
    int kind;
    long long a, b, c;
    u8 snap[SNAP];
} Call;
typedef struct {
    int n;
    Call e[8];
} Log;
static Log clog, mlog;
static Log *cur_log;
static u8 *cur_img;
static u32 cur_rec;

/* the doubles' script */
static u32 s_t;          /* the object Nearobj_lookup_id returns */
static u32 d_poke;       /* bit i: the draw of slot i rewrites t+0x56, byte +0xF and the slot's step */
static u16 d_ang[6];
static u8 d_f0f[6], d_step[6];
static int d_slot;       /* the slot of the current draw (set by the caller of draw_effect) */

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static void log_call(int kind, long long a, long long b, long long c) {
    Log *l = cur_log;

    if (l->n < 8) {
        l->e[l->n].kind = kind;
        l->e[l->n].a = a;
        l->e[l->n].b = b;
        l->e[l->n].c = c;
        memcpy(l->e[l->n].snap, cur_img + cur_rec, SNAP);
    }
    l->n++;
}
static void draw_effect(u8 *img, long long r, long long angle, long long step) {
    log_call(K_DRAW, r, angle, step);
    if (d_slot >= 0 && d_slot < 6 && (d_poke >> d_slot) & 1) {
        wr16(img + s_t + 0x56, d_ang[d_slot]);
        img[cur_rec + 0xF] = d_f0f[d_slot];
        img[cur_rec + 0x28 + 2 * d_slot + 1] = d_step[d_slot];
    }
}
static u8 *h_lookup(s32 id) {
    log_call(K_LOOKUP, id, 0, 0);
    return ps1ram + s_t;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    if (kind == g_kind) {
        /* the slot being drawn: the next one after the last drawn whose flag 1 was set before the call (the loop sets it only on slots it does not draw) */
        for (d_slot++; d_slot < 6 && !(base[cur_rec + 0x28 + 2 * d_slot] & 1); d_slot++)
            ;
        draw_effect(ps1ram, (long long)((u8 *)(intptr_t)a - ps1ram), b, c);
    } else {
        log_call(-kind, 0, 0, 0); /* any other call is logged as an unexpected one */
    }
    return 0;
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    u8 *r = img + rec, *t;
    s32 d, f, a, k;
    u32 i;

    /* PS1-layout: record bytes at the asm's offsets (+0xC, +0xD) */
    cur_img = img;
    cur_rec = rec;
    cur_log = &mlog;
    log_call(K_LOOKUP, g_wrong == 1 ? (long long)r[0xC] : (long long)(s8)r[0xC], 0, 0);
    t = img + s_t;
    d = (s8)r[0xD];
    if ((d == 0 && !(t[0] & (g_wrong == 2 ? 2 : 1))) || (d == 1 && (s16)rd16(t + (g_wrong == 3 ? 0x46 : 0x44)) == 0)) {
        /* PS1-layout: record and window bytes at the asm's offsets (r[8]) */
        if (g_wrong != 4)
            r[8] = (u8)(r[8] + 1);
        return;
    }
    /* PS1-layout: record bytes at the asm's offsets (+0xF, +0x1C, +0x14, +0x1E, +0x20, +0x18, +0x56, +0x800) */
    f = (s8)r[0xF];
    if (f < (g_wrong == 5 ? 0x3F : 0x40))
        r[0xF] = (u8)(f + 1);
    wr16(r + 0x1C, rd16(t + 0x14));
    wr16(r + 0x1E, rd16(t + (g_wrong == 6 ? 0x18 : 0x16)));
    wr16(r + 0x20, rd16(t + 0x18));
    a = ((s16)rd16(t + 0x56) + 0x800) & 0xFFF;
    k = (s32)rd32(img + g_k + (g_wrong == 7 ? 0x10 : 0) + 4 * d);
    {
        u32 p = (u32)(g_wrong == 8 ? rcos(a) : rsin(a)) * (u32)k; /* srl or sra is not a control: the halfword store keeps bits 12..27 either way */

        /* PS1-layout: record bytes at the asm's offsets (+0x1C) */
        wr16(r + 0x1C, (u16)(rd16(r + 0x1C) + (p >> 12)));
    }
    /* PS1-layout: record bytes at the asm's offsets (+0x56, +0x800, +0x20, +0x10, +0xD) */
    a = ((s16)rd16(t + 0x56) + 0x800) & 0xFFF;
    wr16(r + 0x20, (u16)(rd16(r + 0x20) + (((u32)rcos(a) * (u32)k) >> 12)));
    {
        /* PS1-layout: record bytes at the asm's offsets (+0x10, +0xD) */
        u32 y = rd32(img + g_k + 0x10 + 4 * (s8)r[0xD]);

        /* PS1-layout: record bytes at the asm's offsets (+0x1E) */
        wr16(r + 0x1E, (u16)(g_wrong == 9 ? rd16(r + 0x1E) + y : rd16(r + 0x1E) - y));
    }
    {
        /* PS1-layout: record bytes at the asm's offsets (+0x56) */
        u16 first = rd16(t + 0x56);

        for (i = 0; i < 6; i++) {
            /* PS1-layout: record bytes at the asm's offsets (+0x28) */
            u8 *slot = r + 0x28 + 2 * i;
            u8 flags = slot[0];

            if (flags & 1) {
                /* PS1-layout: record bytes at the asm's offsets (+0x56) */
                u16 ang = g_wrong == 15 ? first : rd16(t + 0x56);

                /* PS1-layout: record and window bytes at the asm's offsets (slot[1]) */
                d_slot = (int)i;
                draw_effect(img, rec, (ang + (g_wrong == 10 ? 0 : 0x800)) & 0xFFF, g_wrong == 14 ? (long long)slot[1] : (long long)(s8)slot[1]);
                slot[1] = (u8)(slot[1] + 1);
                if ((s8)slot[1] >= (g_wrong == 11 ? 0x18 : 0x19))
                    slot[1] = 0;
            } else {
                /* PS1-layout: record bytes at the asm's offsets (+0xF) */
                s32 lim = (s32)((u32)r[0xF] << 24) >> 26;
                int set = g_wrong == 13 ? (s32)i < lim : g_wrong == 12 ? i <= (u32)lim : i < (u32)lim;

                /* PS1-layout: record and window bytes at the asm's offsets (slot[0]) */
                if (set)
                    slot[0] = flags | 1;
            }
        }
    }
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 13;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}

static void run_c(StepFn *fn, u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_log = &clog;
    cur_img = ps1ram;
    cur_rec = rec;
    d_slot = -1;
    ft_hook_Nearobj_lookup_id = h_lookup;
    ft_gen_hook = h_gen;
    fn((StgRec *)(ps1ram + rec));
    ft_hook_Nearobj_lookup_id = NULL;
    ft_gen_hook = NULL;
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < 8; k++)
        if (clog.e[k].kind != mlog.e[k].kind || clog.e[k].a != mlog.e[k].a || clog.e[k].b != mlog.e[k].b || clog.e[k].c != mlog.e[k].c ||
            memcmp(clog.e[k].snap, mlog.e[k].snap, SNAP) != 0)
            return 0;
    return 1;
}
static int run_case(StepFn *fn, u32 rec) {
    run_c(fn, rec);
    memcpy(expect, base, PS1_RAM_SIZE);
    mlog.n = 0;
    model(expect, rec);
    return memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sbase, PS1_SCRATCH_SIZE) == 0 && same_log();
}
static void report(const char *unit, const char *what) {
    u32 k;

    if (!same_log())
        fprintf(stderr, "%s Stg_slot_emitter_spiral_step(%s): the call logs differ (%d calls, the model %d)\n", unit, what, clog.n, mlog.n);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "%s Stg_slot_emitter_spiral_step(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", unit, what, (unsigned)k, ps1ram[k], expect[k]);
            return;
        }
}

static u32 rng_state;
static u32 rnd(void) { /* xorshift32 */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* one random case: the record and the doubles' script; returns the record offset */
static u32 gen_case(u32 k) {
    u32 x = rnd(), rec = REC_A + 4 * (x & 0x3FFF), y = rnd();
    int i;

    fill(100 + k);
    s_t = T_A + 4 * ((x >> 14) & 0x3FFF);
    base[rec + 0xD] = (y & 3) == 3 ? (u8)(y >> 8) : (u8)(y & 1); /* 0 or 1 three times in four, else any byte */
    if ((y >> 3) & 1)
        wr16(base + s_t + 0x44, 0); /* the d == 1 return */
    if ((y >> 2) & 1)
        base[rec + 0xF] = (u8)((y >> 16) % 0x46); /* near the 0x40 cap, positive */
    d_poke = rnd() & 0x3F;
    for (i = 0; i < 6; i++) {
        u32 z = rnd();

        d_ang[i] = (u16)z;
        d_f0f[i] = (u8)(z >> 16);
        d_step[i] = (u8)(z >> 24);
        if ((z >> 3) & 1)
            base[rec + 0x28 + 2 * i + 1] = (u8)(0x14 + (z & 7)); /* steps near the 0x19 wrap */
    }
    return rec;
}

static void run_copy(const char *unit, u32 ktab, int kind, StepFn *fn) {
    unsigned k, w, bad = 0, n_ret = 0, n_draw = 0;

    g_k = ktab;
    g_kind = kind;
    /* 1. literal rows */
    {
        u32 rec = REC_A + 0x1000;
        u8 *e;
        int ok;

        /* d = 0 with t[0] & 1 clear: f08 += 1, nothing else */
        fill(1);
        s_t = T_A + 0x100;
        base[rec + 0xC] = 0xFE;
        base[rec + 0xD] = 0;
        base[s_t] = 0x40;
        base[rec + 8] = 0x33;
        d_poke = 0;
        run_c(fn, rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        expect[rec + 8] = 0x34;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 1 && clog.e[0].kind == K_LOOKUP && clog.e[0].a == -2;
        if (!ok)
            report(unit, "row return");
        FT_CHECK(ok);

        /* d = 1, t+0x44 != 0, angle 0x800 (a = 0: sin 0, cos 4096), K[1] = 0x2000, Y[1] = 5, f0F = 0x3F, slots: 0 set (step 0x18), 1 clear, 2 set (step 3),
         * 3..5 clear; the limit (0x40 >> 2 = 16) sets 1, 3, 4, 5 */
        fill(2);
        s_t = T_A + 0x200;
        base[rec + 0xC] = 7;
        base[rec + 0xD] = 1;
        wr16(base + s_t + 0x44, 9);
        wr16(base + s_t + 0x14, 0x100);
        wr16(base + s_t + 0x16, 0x200);
        wr16(base + s_t + 0x18, 0x300);
        wr16(base + s_t + 0x56, 0x800);
        wr16(base + SINE, 0);           /* rsin(0) reads entry 0 */
        wr16(base + SINE + 2 * 1024, 4096); /* rcos(0) = rsin(1024) reads entry 1024 (src/pc/psyq/libgte.c) */
        wr32(base + ktab + 4, 0x2000);
        wr32(base + ktab + 0x14, 5);
        base[rec + 0xF] = 0x3F;
        for (k = 0; k < 6; k++) {
            base[rec + 0x28 + 2 * k] = (k == 0 || k == 2) ? 0x81 : 0x80;
            base[rec + 0x29 + 2 * k] = k == 0 ? 0x18 : 3;
        }
        /* PS1-layout: record bytes at the asm's offsets (+0xF, +0x1C, +0x20, +0x2000, +0x1E, +0x29, +0x2D, +0x2A, +0x2E, +0x30, +0x32) */
        run_c(fn, rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        e = expect + rec;
        e[0xF] = 0x40;
        wr16(e + 0x1C, 0x100);         /* + (0 * 0x2000) >> 12 */
        wr16(e + 0x20, 0x300 + 0x2000); /* + (4096 * 0x2000) >> 12 */
        wr16(e + 0x1E, 0x200 - 5);
        e[0x29] = 0; /* 0x18 + 1 = 0x19 wraps */
        e[0x2D] = 4;
        e[0x2A] = e[0x2E] = e[0x30] = e[0x32] = 0x81;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 3 && clog.e[1].kind == K_DRAW && clog.e[1].a == (long long)rec && clog.e[1].b == 0 &&
             clog.e[1].c == 0x18 && clog.e[2].kind == K_DRAW && clog.e[2].c == 3;
        if (!ok)
            report(unit, "row step");
        FT_CHECK(ok);
        FT_CHECK(run_case(fn, rec));
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x5570u;
    for (k = 0; k < 4000; k++) {
        u32 rec = gen_case(k);

        if (!run_case(fn, rec)) {
            report(unit, "sweep");
            bad++;
        }
        if (mlog.n == 1)
            n_ret++;
        n_draw += mlog.n > 1;
    }
    FT_CHECK(bad == 0 && n_ret > 400 && n_draw > 1000);

    /* 3. the model-only controls (the first 500 sweep cases) */
    for (w = 1; w <= 15; w++) {
        unsigned rejected = 0;

        rng_state = 0x5570u;
        for (k = 0; k < 500; k++) {
            u32 rec = gen_case(k);

            g_wrong = w;
            if (!run_case(fn, rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "%s Stg_slot_emitter_spiral_step: the wrong model %u is not rejected\n", unit, w);
        FT_CHECK(rejected > 0);
    }
}

static void run_unit(const char *unit, u32 ktab, int kind, StepFn *fn) {
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    run_copy(unit, ktab, kind, fn);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}

void functest_st0b_Stg_slot_emitter_spiral_step(void) {
    run_unit("st0b", 0x11BE30u, FTG_ST0B_SPIRAL_DRAW, st0b__Stg_slot_emitter_spiral_step);
}
void functest_st0d_Stg_slot_emitter_spiral_step(void) {
    run_unit("st0d", 0x1124A8u, FTG_ST0D_SPIRAL_DRAW, st0d__Stg_slot_emitter_spiral_step);
}
