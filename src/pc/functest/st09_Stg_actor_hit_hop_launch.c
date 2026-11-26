/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_actor_hit_hop_launch` of the st09 overlay (src/ovl/st09/text_8010A13C.c; the C symbol of the PC build is st09__Stg_actor_hit_hop_launch). The asm (Stg_actor_hit_hop_launch.s of the matching
 * build's split, 128 bytes), in order, s0 = the record:
 *   - Stg_actor_hop_wall_stop(rec); v0 = lb 0x74(s0); if v0 != 0 skip to the last call;
 *   - halfword 0x44 = 0x40; halfword 0x46 = (lbu 9(s0) == 6) ? -0xE0 : -0xA0; halfword 0x4E = 0x20; byte 0xA = lbu 0xA(s0) + 1;
 *   - Stg_actor_airborne_move(rec).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram; the two callees are C in the same translation unit, so they are FUNCTEST_OVL_DOUBLES entries (strong FTG_D doubles in wraps.c that reach the generic
 * hook, installed only inside the test); each logs one record (callee, the record's RAM offset, a snapshot of the record at the call) and changes nothing.
 * The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): the stores as numbers on a record of known contents (f44 = 0x40, f46 = -0xE0 only for
 * byte 9 == 6, f4E = 0x20, state + 1 modulo 256, nothing changed when byte 0x74 is nonzero, both calls made once, the first before any store).
 * Model-only controls (each must differ from the asm model on at least three cases): the first call missing, the calls swapped, the second call before the stores, the 0x74 test inverted, the byte-9 value 5,
 * the two heights swapped, f44 = 0x41, f4E = 0x21, f4E not written, f46 not written, state + 2, state not incremented, state incremented even when byte 0x74 is nonzero. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st09__Stg_actor_hit_hop_launch(StgRec *arg0);
void st09__Stg_actor_hop_wall_stop(StgRec *arg0);
void st09__Stg_actor_airborne_move(StgRec *arg0);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x200u
#define NFLAW 13
#define MAXCALL 4

typedef struct {
    int kind;
    u32 off;
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }

static void log_call(Log *l, const u8 *ram, int kind, u32 off) {
    if (l->n < MAXCALL) {
        Call *c = &l->c[l->n];

        memset(c, 0, sizeof *c);
        c->kind = kind;
        c->off = off;
        memcpy(c->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the overlay's Stg_actor_hop_wall_stop and Stg_actor_airborne_move (C in its own translation unit: FTG_D doubles, wraps.c) reach this hook; it logs one record (callee, the record's RAM offset, a snapshot) and changes nothing */
static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_ST09_E33C)
        log_call(&clog, ps1ram, 1, hoff((const void *)(intptr_t)a));
    else if (kind == FTG_ST09_E360)
        log_call(&clog, ps1ram, 2, hoff((const void *)(intptr_t)a));
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 y;
    int skip;

    /* PS1-layout: the record's bytes 9, 0xA, 0x74 and halfwords 0x44, 0x46, 0x4E, as in the asm above */
    if (flaw == 1)
        log_call(l, im, 2, REC);
    else
        log_call(l, im, 1, REC);
    skip = (flaw == 4) ? ((s8)r[0x74] == 0) : ((s8)r[0x74] != 0);
    if (flaw == 3)
        log_call(l, im, 2, REC);
    if (!skip) {
        y = (r[9] == (flaw == 5 ? 5 : 6)) ? 0xFF20u : 0xFF60u; /* PS1-layout */
        if (flaw == 6)
            y = (r[9] == 6) ? 0xFF60u : 0xFF20u; /* PS1-layout */
        wr16(r + 0x44, flaw == 7 ? 0x41 : 0x40); /* PS1-layout */
        if (flaw != 10)
            wr16(r + 0x46, y); /* PS1-layout */
        if (flaw != 9)
            wr16(r + 0x4E, flaw == 8 ? 0x21 : 0x20); /* PS1-layout */
        if (flaw != 12)
            r[0xA] = (u8)(r[0xA] + (flaw == 11 ? 2 : 1)); /* PS1-layout */
    } else if (flaw == 13) {
        r[0xA] = (u8)(r[0xA] + 1); /* PS1-layout */
    }
    if (flaw == 2)
        log_call(l, im, 1, REC);
    else if (flaw != 3)
        log_call(l, im, 2, REC);
}

static int run_case(const char *what, u32 seed, unsigned f74, unsigned f09, unsigned st, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    FtGenHook *prior_hook = ft_gen_hook;
    unsigned f;
    u8 *r;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    ps1ram[REC + 0x74] = (u8)f74;
    ps1ram[REC + 9] = (u8)f09;
    ps1ram[REC + 0xA] = (u8)st;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    ft_gen_hook = gen;
    st09__Stg_actor_hit_hop_launch((StgRec *)(ps1ram + REC));
    ft_gen_hook = prior_hook;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st09 Stg_actor_hit_hop_launch (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st09 Stg_actor_hit_hop_launch (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st09 Stg_actor_hit_hop_launch (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result */
    r = ps1ram + REC;
    {
        const u8 *o = keep_ram + REC;
        int go = (s8)o[0x74] == 0; /* PS1-layout */
        u32 want46 = go ? (o[9] == 6 ? 0xFF20u : 0xFF60u) : rd16(o + 0x46); /* PS1-layout */

        if (rd16(r + 0x44) != (go ? 0x40u : rd16(o + 0x44)) || rd16(r + 0x46) != want46 || rd16(r + 0x4E) != (go ? 0x20u : rd16(o + 0x4E)) || r[0xA] != (u8)(o[0xA] + (go ? 1 : 0)) || clog.n != 2 || /* PS1-layout */
            clog.c[0].kind != 1 || clog.c[1].kind != 2 || clog.c[0].off != REC || clog.c[1].off != REC || memcmp(clog.c[0].rec, o, SZ_R) != 0) {
            /* PS1-layout: the record offset +0x46 of the next statement */
            fprintf(stderr, "st09 Stg_actor_hit_hop_launch (%s, seed %u): by construction: a field is wrong (+0x46 %04X want %04X, state %02X)\n", what, seed, rd16(r + 0x46), want46, r[0xA]); /* PS1-layout */
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st09_Stg_actor_hit_hop_launch(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    FtGenHook *old_hook = ft_gen_hook;
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    /* A non-NULL prior hook makes accidental clearing observable. */
    ft_gen_hook = gen;
    for (i = 0; i < 400; i++) {
        char name[32];
        unsigned f74 = (i % 5u == 0) ? 0u : (i % 5u == 1) ? 0x80u : (i % 5u == 2) ? 1u : 0u;
        unsigned f09 = (i % 3u == 0) ? 6u : (i % 3u == 1) ? 5u : (i * 37u) & 0xFFu;
        unsigned st = (i % 7u == 0) ? 0xFFu : (i * 29u) & 0xFFu;

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x2000u + i * 7u, f74, f09, st, seen));
        FT_CHECK(ft_gen_hook == gen);
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st09 Stg_actor_hit_hop_launch: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    ft_gen_hook = old_hook;
    FT_CHECK(memcmp(ps1ram, old_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, old_scr, PS1_SCRATCH_SIZE) == 0);
    FT_CHECK(ft_gen_hook == old_hook);
    free(old_ram);
}
