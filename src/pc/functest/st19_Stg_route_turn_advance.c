/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_route_turn_advance(rec)` of the st19 overlay (src/ovl/st19/proximity_actor_shots.c; the C symbol of the PC build is st19__Stg_route_turn_advance): a record's turn step.
 * The asm (424 bytes), s0 = the record, s1 = rec + 0xCC:
 *   - f56 (halfword 0x56) is stepped by 0x14 toward the target halfword 0xE4 (signed compares, the step masked & 0xFFF): when |f56 - tgt| >= 0x800 (the long way round) the direction
 *     is reversed (f56 > tgt: + 0x14, else - 0x14); after the step it is "done" when the distance is < 0x800 again and f56 has reached tgt on the stepping side (f56 >= tgt when it stepped
 *     up, tgt >= f56 when it stepped down); in the short-way case (f56 > tgt: - 0x14, else + 0x14) it is done when the step passed tgt. Done: f56 = tgt, byte 9 = 3, Stg_route_point_event(rec).
 *   - the speed: halfword 0x1C(s1) < halfword 0x1A(s1) (rec + 0xE8 < rec + 0xE6): f44 -= f4C, else f44 += f4C (halfwords 0x44, 0x4C), stored back as a halfword;
 *   - Actor_move_by_heading(rec, f44, 0, 0), Stg_route_actor_hit_on_contact(rec), then the halfword 0x18(s1) (rec + 0xE4, the target itself) = Bearing_between_svec(rec + 0x14, St19_route_points + 8 * byte 0x20(s1)) & 0xFFF.
 *
 * Expectations. `model()` replays that on an image of ps1ram: the halfword/byte stores into the image and a log of the four callee calls, which are **recording doubles** (wraps.h: the generic hook
 * `ft_gen_hook` for Stg_route_point_event and Stg_route_actor_hit_on_contact, the per-function hooks for Actor_move_by_heading and Bearing_between_svec; test doubles of pc_functest only) with, for Stg_route_point_event, a snapshot of
 * f56 and byte 9 at the call. The C's call log and the whole of ps1ram must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): the long-way
 * step direction wrong, the short-way direction wrong, the step 0x15, the 0x800 threshold 0x801, no & 0xFFF, byte 9 = 2, f56 = tgt omitted, the done test ">" for ">=", f44 sign swapped, the speed
 * compare swapped, Actor_move_by_heading given the old f44, Stg_route_actor_hit_on_contact before Actor_move_by_heading, the 0xE4 store omitted, no & 0xFFF on the bearing, the table index 4 * instead of 8 *, Stg_route_point_event not called. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "bearing.h"
#include "stgmove.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__Stg_route_turn_advance(StgRec *rec);

#define REC 0x001F0000u
#define TAB 0x001181A0u /* St19_route_points */
#define NFLAW 16
#define MAXEV 8

enum { K_B7F4 = 1, K_FEA4, K_BD20, K_3119 };

typedef struct {
    int kind;
    long long a, b, c;
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
} Log;

static Log *curlog;
static u32 ret3119;

static s32 rds(const u8 *p) {
    s16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, s32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void ev(int kind, long long a, long long b, long long c) {
    if (curlog->n < MAXEV) {
        Ev *e = &curlog->e[curlog->n];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
    }
    curlog->n++;
}

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_ST19_B7F4) {
        ev(K_B7F4, hoff((const void *)(intptr_t)a), rds(ps1ram + REC + 0x56), ps1ram[REC + 9]);
    } else if (kind == FTG_ST19_BD20) {
        ev(K_BD20, hoff((const void *)(intptr_t)a), 0, 0);
    }
    return 0;
}

static void h_fea4(u8 *rec, s32 a, s32 b, s32 c) {
    ev(K_FEA4, hoff(rec), a, (long long)(((unsigned long long)(u32)b << 32) | (u32)c));
}

static s32 h_3119(SVECTOR *a, SVECTOR *b) {
    ev(K_3119, hoff(a), hoff(b), 0);
    return (s32)ret3119;
}

#define MASK(x) (flaw == 4 ? (x) : ((x) & 0xFFF))

/* the asm on the image `im`; flaw 0 = the asm */
static void model(u8 *im, unsigned flaw, Log *l) {
    u8 *r = im + REC;
    /* PS1-layout: test-side byte views of the record */
    s32 f56 = rds(r + 0x56), tgt = rds(r + 0xE4), d, done = 0, f44, f4c, nf44, step = flaw == 3 ? 0x15 : 0x14;

    l->n = 0;
    curlog = l;
    d = f56 - tgt;
    if (d < 0) {
        d = -d;
    }
    if (d >= (flaw == 6 ? 0x801 : 0x800)) {
        if (tgt < f56) {
            f56 = MASK(f56 + (flaw == 1 ? -step : step));
            d = f56 - tgt;
            if (d < 0) {
                d = -d;
            }
            done = d < 0x800 && f56 >= tgt;
        } else {
            f56 = MASK(f56 - (flaw == 1 ? -step : step));
            d = f56 - tgt;
            if (d < 0) {
                d = -d;
            }
            done = d < 0x800 && tgt >= f56;
        }
    } else if (tgt < f56) {
        f56 = MASK(f56 - (flaw == 2 ? -step : step));
        done = tgt >= f56;
    } else {
        f56 = MASK(f56 + (flaw == 2 ? -step : step));
        done = flaw == 8 ? f56 > tgt : f56 >= tgt;
    }
    wr16(r + 0x56, f56); /* PS1-layout */
    if (done) {
        if (flaw != 7) {
            wr16(r + 0x56, tgt); /* PS1-layout */
        }
        r[9] = flaw == 5 ? 2 : 3; /* PS1-layout */
        if (flaw != 15) {
            /* PS1-layout: test-side byte views of the record */
            ev(K_B7F4, REC, rds(r + 0x56), r[9]);
        }
    }
    f44 = rds(r + 0x44); /* PS1-layout */
    f4c = rds(r + 0x4C); /* PS1-layout */
    {
        /* PS1-layout: test-side byte views of the record */
        s32 lo = rds(r + 0xE8), hi = rds(r + 0xE6);
        s32 less = flaw == 10 ? hi < lo : lo < hi;

        if (flaw == 9) {
            less = !less;
        }
        nf44 = less ? f44 - f4c : f44 + f4c;
    }
    wr16(r + 0x44, nf44); /* PS1-layout */
    if (flaw == 12) {
        ev(K_BD20, REC, 0, 0);
    }
    ev(K_FEA4, REC, flaw == 11 ? f44 : rds(r + 0x44), 0); /* PS1-layout */
    if (flaw != 12) {
        ev(K_BD20, REC, 0, 0);
    }
    ev(K_3119, REC + 0x14, TAB + r[0xEC] * (flaw == 14 ? 4u : 8u), 0); /* PS1-layout */
    if (flaw != 13) {
        wr16(r + 0xE4, flaw == 16 ? (s32)ret3119 : (s32)(ret3119 & 0xFFF)); /* PS1-layout */
    }
}

static int same_log(const Log *a, const Log *b) {
    int i;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n && i < MAXEV; i++) {
        if (a->e[i].kind != b->e[i].kind || a->e[i].a != b->e[i].a || a->e[i].b != b->e[i].b || a->e[i].c != b->e[i].c) {
            return 0;
        }
    }
    return 1;
}

void functest_st19_Stg_route_turn_advance(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *alt = malloc(PS1_RAM_SIZE);
    u32 s = 0x10B64Cu;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL && alt != NULL);
    if (saved == NULL || exp == NULL || alt == NULL) {
        free(saved);
        free(exp);
        free(alt);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = gen;
    ft_hook_Actor_move_by_heading = h_fea4;
    ft_hook_Bearing_between_svec = h_3119;

    for (c = 0; c < 700; c++) {
        Log lg, ml, cl;
        s32 f56, tgt;
        int k;

        for (k = 0; k < 0x100; k++) { /* the record: noise */
            s = s * 1664525u + 1013904223u;
            ps1ram[REC + k] = (u8)(s >> 16);
        }
        s = s * 1664525u + 1013904223u;
        f56 = (s >> 8) & 0xFFF;
        s = s * 1664525u + 1013904223u;
        tgt = (s >> 8) & 0xFFF;
        switch (c % 8) {
        case 1: /* the short way, close: the step passes or reaches tgt */
            tgt = (f56 + (s32)((s >> 4) % 0x30u) - 0x18) & 0xFFF;
            break;
        case 2: /* the long way round, close across the wrap */
            tgt = (f56 + 0x800 + (s32)((s >> 4) % 0x30u) - 0x18) & 0xFFF;
            break;
        case 3: /* exactly the threshold distance */
            tgt = (f56 + 0x800 + ((c >> 3) & 1)) & 0xFFF;
            break;
        case 4: /* one step away */
            tgt = (f56 + 0x14) & 0xFFF;
            break;
        case 5:
            tgt = (f56 - 0x14) & 0xFFF;
            break;
        case 6: /* the ends of the range */
            f56 = (c & 1) ? 0xFFA : 0x4;
            tgt = (c & 2) ? 0x2 : 0xFFE;
            break;
        case 7:
            tgt = f56;
            break;
        default:
            break;
        }
        if (c >= 400) { /* Include the signed-halfword and threshold boundaries of the other test. */
            static const u16 bases[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x7FFF, 0x8000, 0xFFFF};
            static const s32 deltas[] = {0, 1, -1, 0x13, -0x13, 0x14, -0x14, 0x15, -0x15, 0x7FF, -0x7FF, 0x800, -0x800, 0x801, -0x801};
            f56 = (s16)bases[(c - 400) % 8];
            tgt = f56 + deltas[((c - 400) / 8) % 15];
        }
        wr16(ps1ram + REC + 0x56, f56);
        wr16(ps1ram + REC + 0xE4, tgt);
        if (c % 5 == 0) { /* the speed compare: equal halfwords */
            memcpy(ps1ram + REC + 0xE6, ps1ram + REC + 0xE8, 2);
        }
        if (c % 7 == 0) { /* f44 + f4C overflows the halfword */
            wr16(ps1ram + REC + 0x44, 0x7FF0);
            wr16(ps1ram + REC + 0x4C, 0x30);
        }
        s = s * 1664525u + 1013904223u;
        ret3119 = (c % 3 == 0) ? (u32)(s >> 3) : (c % 3 == 1) ? (u32)-(s32)(s >> 20) : (s >> 8) & 0xFFF;
        memcpy(exp, ps1ram, PS1_RAM_SIZE);

        model(exp, 0, &lg);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, ps1ram, PS1_RAM_SIZE);
            model(alt, (unsigned)f, &ml);
            if (!same_log(&lg, &ml) || memcmp(alt + REC, exp + REC, 0x100) != 0) {
                diff[f]++;
            }
        }

        cl.n = 0;
        curlog = &cl;
        st19__Stg_route_turn_advance((StgRec *)(ps1ram + REC));
        FT_CHECK(same_log(&lg, &cl));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    ft_gen_hook = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Bearing_between_svec = NULL;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(alt);
}
