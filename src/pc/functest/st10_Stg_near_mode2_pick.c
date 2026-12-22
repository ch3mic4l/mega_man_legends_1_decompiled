/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table addresses and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_near_mode2_pick` of the st10 overlay (src/ovl/st10/area_spawns_and_near_actors.c; the C symbol of the PC build is st10__Stg_near_mode2_pick) (m7-stageasm15 r1).
 * 364 bytes of asm, s0 = rec (a0), the tables St10_near_mode2_action_choices (16 bytes, the selector), St10_near_mode2_delays (three rows of 16 bytes) and St10_near_walk_speeds (read by Stg_near_move_speed):
 *   sel = byte St10_near_mode2_action_choices[rand() & 0xF]; row = St10_near_mode2_delays[0].
 *   sel == 0: state (+0xA) += 1, or 2 when the halfword +0x35E != 0. If byte +0xD & 8: halfword +0x44 = Stg_near_move_speed(rec, 2), byte +0xAC = 2;
 *             else +0x44 = Stg_near_move_speed(rec, 1), +0xAC = Stg_near_walk_anim(+2). row = St10_near_mode2_delays[0].
 *   sel == 1: +0xAC = Stg_near_stand_anim(+2); row = St10_near_mode2_delays[1]; state += 3.
 *   sel == 2: +0xAC = Stg_near_walk_anim(+2); row = St10_near_mode2_delays[2]; halfword +0x364 = ((s16)+0x56 + 0x800) & 0xFFF; state += 4.
 *   any other sel: nothing but the final store, with row 0.
 *   halfword +0x350 (the tail at +0x348, field 8) = row[rand() & 0xF] (zero-extended byte). Return.
 * Stg_near_stand_anim, Stg_near_walk_anim and Stg_near_move_speed are plain C of the same unit and run for real; `model()` re-derives their results from their asm (C00: byte == 0x11; C10: 0 for
 * 0x39, 0x4C, 0x4D else 1; C50: arg != 1: 0x40 for +2 == 0x2A, 0x140 for 5, else 0x180; arg == 1: byte St10_near_walk_speeds[+2]).
 *
 * Expectations. (1) `model()`: the asm above on an image of ps1ram; rand is scripted (wraps.h: FTG_RAND through ft_gen_hook, a test double of pc_functest only): two draws per call, the
 * selector index first. The C's whole ps1ram afterwards, the scratchpad and the number of rand draws equal the model's. (2) By construction (independent of the model): the fields each
 * selector leaves. Model-only controls (each must differ from the asm model on at least three cases): state steps; the f35E test; mask 0x10 for 8; fAC 1 for the bit-3 path; C50's
 * argument; row of case 1 / default; f364 without +0x800 / without the mask; the index masks; the store at +0x352; C10 for C00. */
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

void st10__Stg_near_mode2_pick(StgRec *rec);

#define REC 0x001F0000u
#define T_SEL 0x0011455Cu
#define T_ROW 0x0011456Cu
#define T_C50 0x001143A8u
#define NFLAW 14

static u8 img[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

/* the scripted rand queue: two draws per case; the C consumes it through the generic hook (qi), the model through its own index (mi) */
static u32 qv[2];
static int qi, mi, rand_bad;
static long long gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind != FTG_RAND || qi >= 2) {
        rand_bad++;
        return 0;
    }
    return (long long)(s32)qv[qi++];
}
static u32 mrand(void) {
    if (mi >= 2) {
        rand_bad++;
        return 0;
    }
    return qv[mi++];
}

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

/* the callees' asm on the image `ram` */
static s32 c00(const u8 *r) { return r[2] == 0x11; } /* PS1-layout */
static s32 c10(const u8 *r) { return !(r[2] == 0x39 || r[2] == 0x4C || r[2] == 0x4D); } /* PS1-layout */
static s32 c50(const u8 *ram, const u8 *r, u32 a) {
    if ((a & 0xFF) != 1)
        return r[2] == 0x2A ? 0x40 : r[2] == 5 ? 0x140 : 0x180; /* PS1-layout */
    return ram[T_C50 + r[2]]; /* PS1-layout */
}

/* the asm, on the image `ram`, with the model-only control `flaw` */
static void model(u8 *ram, int flaw) {
    u8 *r = ram + REC;
    u32 sel = ram[T_SEL + (mrand() & (flaw == 10 ? 7u : 0xFu))];
    u32 row = 0;
    u32 st = r[0xA]; /* PS1-layout */

    if (flaw == 8 && sel > 2)
        row = 1;
    switch (sel) {
    case 0:
        st += (flaw == 1 ? rd16(r + 0x35E) == 0 && 0 : flaw == 2 ? rd16(r + 0x35E) == 0 : rd16(r + 0x35E) != 0) ? 2 : 1; /* PS1-layout */
        if (r[0xD] & (flaw == 3 ? 0x10 : 8)) { /* PS1-layout */
            wr16(r + 0x44, (u32)c50(ram, r, flaw == 5 ? 1 : 2)); /* PS1-layout */
            r[0xAC] = (u8)(flaw == 4 ? 1 : 2); /* PS1-layout */
        } else {
            wr16(r + 0x44, (u32)c50(ram, r, 1)); /* PS1-layout */
            r[0xAC] = (u8)c10(r); /* PS1-layout */
        }
        row = 0;
        break;
    case 1:
        r[0xAC] = (u8)(flaw == 14 ? c10(r) : c00(r)); /* PS1-layout */
        row = flaw == 6 ? 0 : 1;
        st += flaw == 12 ? 2 : 3;
        break;
    case 2:
        r[0xAC] = (u8)c10(r); /* PS1-layout */
        row = 2;
        /* PS1-layout: rec +0x56 and +0x364 */
        wr16(r + 0x364, flaw == 7 ? (u32)(s16)rd16(r + 0x56) & 0xFFF : flaw == 9 ? (u32)((s16)rd16(r + 0x56) + 0x800) : ((u32)(s16)rd16(r + 0x56) + 0x800) & 0xFFF); /* PS1-layout */
        st += flaw == 13 ? 3 : 4;
        break;
    default:
        break;
    }
    r[0xA] = (u8)st; /* PS1-layout */
    wr16(r + (flaw == 11 ? 0x352 : 0x350), ram[T_ROW + row * 16 + (mrand() & 0xFu)]); /* PS1-layout */
}

typedef void StepFn(StgRec *);

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    static const u8 selv[] = {0, 0, 1, 1, 2, 2, 3, 0xFF, 0, 1, 2, 0x80};
    static const u8 f02v[] = {0x11, 0x39, 0x4C, 0x4D, 0x2A, 5, 0, 0xFF, 0x40, 0x12};
    static const u8 f0dv[] = {0, 8, 0x10, 0x18, 0xF7, 0xFF, 0x80, 0x08};
    static const u16 f35[] = {0, 1, 0x8000, 0xFFFF, 0, 0x100};
    static const u16 f56v[] = {0, 0x7FF, 0x800, 0xFFF, 0x1000, 0x8000, 0xF800, 0xFFFF, 0x1234, 0x0801};
    static const u8 stv[] = {0, 1, 5, 0xFC, 0xFD, 0xFE, 0xFF, 0x7F};

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0x340; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    for (k = 0; k < 16; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[T_SEL + k] = selv[(s >> 20) % sizeof selv];
    }
    for (k = 0; k < 48; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[T_ROW + k] = (u8)((s >> 16) | 1u);
    }
    for (k = 0; k < 256; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[T_C50 + k] = (u8)(s >> 17);
    }
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 2] = f02v[(s >> 20) % sizeof f02v];
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 0xD] = f0dv[(s >> 20) % sizeof f0dv];
    s = s * 1664525u + 1013904223u;
    wr16(ps1ram + REC + 0x35E, f35[(s >> 20) % (sizeof f35 / sizeof f35[0])]);
    s = s * 1664525u + 1013904223u;
    wr16(ps1ram + REC + 0x56, f56v[(s >> 20) % (sizeof f56v / sizeof f56v[0])]);
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 0xA] = stv[(s >> 20) % sizeof stv];
    s = s * 1664525u + 1013904223u;
    qv[0] = (s >> 8) & 0x7FFFu;
    s = s * 1664525u + 1013904223u;
    qv[1] = (s >> 8) & 0x7FFFu;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mi = 0;
    rand_bad = 0;
    model(img, 0);
    if (mi != 2 || rand_bad != 0) {
        fprintf(stderr, "%s (%s): the model drew %d times\n", fn, what, mi);
        ok = 0;
    }

    qi = 0;
    ft_gen_hook = gen;
    step((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;

    if (qi != 2 || rand_bad != 0) {
        fprintf(stderr, "%s (%s, seed %u): the C drew rand %d times (want 2)\n", fn, what, seed, qi);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", fn, what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", fn, what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    {
        const u8 *r = ps1ram + REC, *o = keep_ram + REC;
        u32 sel = keep_ram[T_SEL + (qv[0] & 0xF)];
        u32 rw = sel == 1 ? 1 : sel == 2 ? 2 : 0;
        /* PS1-layout: rec +0x35E */
        u32 dst = sel == 0 ? (rd16(o + 0x35E) ? 2u : 1u) : sel == 1 ? 3u : sel == 2 ? 4u : 0u;
        int good = rd16(r + 0x350) == keep_ram[T_ROW + rw * 16 + (qv[1] & 0xF)] && r[0xA] == (u8)(o[0xA] + dst); /* PS1-layout */

        if (sel == 0) {
            if (o[0xD] & 8) /* PS1-layout */
                good = good && r[0xAC] == 2 && rd16(r + 0x44) == (o[2] == 0x2A ? 0x40u : o[2] == 5 ? 0x140u : 0x180u); /* PS1-layout */
            else
                good = good && rd16(r + 0x44) == keep_ram[T_C50 + o[2]] && r[0xAC] == !(o[2] == 0x39 || o[2] == 0x4C || o[2] == 0x4D); /* PS1-layout */
        } else if (sel == 1) {
            good = good && r[0xAC] == (o[2] == 0x11); /* PS1-layout */
        } else if (sel == 2) {
            good = good && rd16(r + 0x364) == (((u32)(s16)rd16(o + 0x56) + 0x800) & 0xFFF) && /* PS1-layout */
                   r[0xAC] == !(o[2] == 0x39 || o[2] == 0x4C || o[2] == 0x4D); /* PS1-layout */
        }
        if (sel > 2)
            good = good && memcmp(r, o, 0x350) == 0; /* PS1-layout */
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (sel %u)\n", fn, what, seed, sel);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            mi = 0;
            model(alt, (int)f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    (void)t;
    return ok;
}

void functest_st10_Stg_near_mode2_pick(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1500; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st10 Stg_near_mode2_pick", st10__Stg_near_mode2_pick, 0x7000u + i * 7u, i, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st10 Stg_near_mode2_pick: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
