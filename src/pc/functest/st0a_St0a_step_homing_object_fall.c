/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St0a_step_homing_object_fall(rec)` of the st0a overlay (src/ovl/st0a/text_8010F1F0.c; the C symbol of the PC build is st0a__St0a_step_homing_object_fall): a projectile step.
 * The asm, in its order, on the record r (r+N = the byte offset N), h(N) = signed halfword r+N:
 *   - the words r+0x1C, r+0x20 and r+0x24 += h(0x44) << 8, h(0x46) << 8 and h(0x48) << 8;
 *   - the high halfwords of those words (r+0x1E, r+0x22, r+0x26) are stored to r+0x14, r+0x16, r+0x18 and to r+0xAC, r+0xAE, r+0xB0;
 *   - h(0x44) += h(0x4C), h(0x46) += h(0x4E), h(0x48) += h(0x50) (16-bit wrap); h(0x46) > 0x3200 (signed) then h(0x46) := 0x3200;
 *   - r+0xB := r+0xB - 1 (u8 wrap); r+0xB == 0: St0a_spawn_kind_5_fx_at_actor(r) (an effect slot of Pool_take_class80_object, or NULL: fx+0 := 5, fx+2 := 0x80, fx+3 := 0x42, the 8 bytes fx+0x38 := the 8 bytes at r+0x14),
 *     then Pool_defer_class60_free(r) (the release of the record) and return;
 *   - else r+0xA := 3 and Hit_queue_target(r).
 *
 * Expectations. `model()` replays that on a copy of the fixture image and logs the callee calls; the C runs with **recording doubles** (wraps.h; test doubles of pc_functest only) for
 * Pool_take_class80_object (ft_hook_debris: answers the case's slot or NULL; St0a_spawn_kind_5_fx_at_actor itself runs for real, its stores are compared through the image), Pool_defer_class60_free (ft_hook_pool) and
 * Hit_queue_target (the generic hook). The call logs (kind and arguments, a pointer as its RAM offset) and the whole image must be equal.
 * Model-only controls: each flawed copy of the model must differ from the asm model on at least three cases (see NFLAW below). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__St0a_step_homing_object_fall(StgRec *rec);

#define REC 0x001F0000u
#define FX 0x001F0800u
#define SZ_WIN 0xC00u /* from REC: the record, a gap and the slot */
#define NFLAW 31
#define MAXCALL 4

enum { K_ALLOC = 1, K_POOL, K_NEXT };

typedef struct {
    int kind;
    long long v[2];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int slot;     /* Pool_take_class80_object answers the slot (1) or NULL (0) */
    u8 f0B;
    u32 w[3];     /* r+0x1C, r+0x20, r+0x24 */
    s16 v[3];     /* r+0x44, r+0x46, r+0x48 */
    s16 a[3];     /* r+0x4C, r+0x4E, r+0x50 */
} Case;

static Log *g_log;
static const Case *g_c;

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static u32 rdu16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static u32 rdu32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void log_call(Log *l, int kind, long long a, long long b) {
    if (l->n < MAXCALL) {
        Call *k = &l->c[l->n];

        k->kind = kind;
        k->v[0] = a;
        k->v[1] = b;
    }
    l->n++;
}

static void load(u8 *img, const Case *c) {
    int i;

    memset(img + REC, 0x77, SZ_WIN);
    img[REC + 0xB] = c->f0B;
    wr16(img + REC + 0x1A, 0xA55Au); /* PS1-layout: the pad half of the copied 8 bytes */
    for (i = 0; i < 3; i++) {
        wr32(img + REC + 0x1C + 4 * (u32)i, c->w[i]); /* PS1-layout */
        wr16(img + REC + 0x44 + 2 * (u32)i, (u32)c->v[i]); /* PS1-layout */
        wr16(img + REC + 0x4C + 2 * (u32)i, (u32)c->a[i]); /* PS1-layout */
    }
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm */
static void model(u8 *img, const Case *c, int flaw, Log *l) {
    u8 *r = img + REC;
    u8 *fx = img + FX;
    u32 w0, w1, w2, old14[2];
    s32 v0 = (s16)rdu16(r + 0x44); /* PS1-layout */
    s32 v1 = (s16)rdu16(r + 0x46); /* PS1-layout */
    s32 v2 = (s16)rdu16(r + 0x48); /* PS1-layout */
    s32 n0, n1, n2;
    u8 b;
    int zero;

    (void)c;
    l->n = 0;
    memset(l->c, 0, sizeof(l->c));
    w0 = rdu32(r + 0x1C) + (flaw == 1 ? (u32)v0 << 16 : (flaw == 4 ? (u32)(u16)v0 << 8 : (u32)v0 << 8)); /* PS1-layout */
    w1 = rdu32(r + 0x20) + (flaw == 2 ? (u32)v0 << 8 : (u32)v1 << 8); /* PS1-layout */
    w2 = rdu32(r + 0x24) + (flaw == 3 ? (u32)v1 << 8 : (u32)v2 << 8); /* PS1-layout */
    wr32(r + 0x1C, w0); /* PS1-layout */
    wr32(r + 0x20, w1); /* PS1-layout */
    wr32(r + 0x24, w2); /* PS1-layout */
    memcpy(old14, r + 0x14, 8); /* PS1-layout */
    {
        u32 tx = flaw == 5 ? (w0 & 0xFFFFu) : w0 >> 16;
        u32 ty = flaw == 6 ? w0 >> 16 : w1 >> 16;
        u32 tz = w2 >> 16;

        wr16(r + 0x14, tx); /* PS1-layout */
        wr16(r + 0x16, ty); /* PS1-layout */
        if (flaw != 7) {
            wr16(r + 0x18, tz); /* PS1-layout */
        }
        if (flaw != 8) {
            wr16(r + 0xAC, tx); /* PS1-layout */
        }
        wr16(r + 0xAE, flaw == 9 ? tx : ty); /* PS1-layout */
        wr16(r + 0xB0, flaw == 10 ? ty : tz); /* PS1-layout */
    }
    n0 = (s16)(v0 + (s16)rdu16(r + (flaw == 11 ? 0x4Eu : 0x4Cu))); /* PS1-layout */
    n1 = (s16)(v1 + (s16)rdu16(r + (flaw == 12 ? 0x4Cu : 0x4Eu))); /* PS1-layout */
    n2 = (s16)(v2 + (s16)rdu16(r + (flaw == 13 ? 0x4Cu : 0x50u))); /* PS1-layout */
    if (flaw == 17 && n0 > 0x3200) {
        n0 = 0x3200;
    }
    if (flaw == 15 ? (u32)(u16)n1 > 0x3200u : n1 > (flaw == 14 ? 0x3300 : 0x3200)) {
        n1 = flaw == 16 ? 0x3201 : 0x3200;
    }
    wr16(r + 0x44, (u32)n0); /* PS1-layout */
    wr16(r + 0x46, (u32)n1); /* PS1-layout */
    if (flaw != 30) {
        wr16(r + 0x48, (u32)n2); /* PS1-layout */
    }
    b = (u8)(r[0xB] - (flaw == 18 ? 2 : 1)); /* PS1-layout */
    r[0xB] = b; /* PS1-layout */
    zero = flaw == 19 ? (u8)(b + 1) == 0 : b == 0;
    if (zero) {
        log_call(l, K_ALLOC, 0, 0);
        if (g_c->slot) {
            fx[0] = flaw == 24 ? 4 : 5; /* PS1-layout */
            fx[2] = flaw == 23 ? 0x40 : 0x80; /* PS1-layout */
            fx[3] = flaw == 22 ? 0x40 : 0x42; /* PS1-layout */
            memcpy(fx + 0x38 /* PS1-layout */, flaw == 26 ? (u8 *)old14 : r + 0x14 /* PS1-layout */, flaw == 25 ? 6 : 8);
        }
        if (flaw != 27) {
            log_call(l, K_POOL, REC, 0);
        }
        if (flaw == 29) {
            log_call(l, K_NEXT, REC, 0);
        }
        if (flaw == 21) {
            r[0xA] = 3; /* PS1-layout */
        }
        return;
    }
    r[0xA] = flaw == 20 ? 2 : 3; /* PS1-layout */
    if (flaw != 28) {
        log_call(l, K_NEXT, REC, 0);
    }
    if (flaw == 31) {
        r[0x30] = r[0x30] + 1; /* PS1-layout */
    }
}

static long long h_debris(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    log_call(g_log, K_ALLOC, 0, 0);
    return g_c->slot ? (long long)(intptr_t)(ps1ram + FX) : 0;
}

static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_51BAC);
    log_call(g_log, K_NEXT, (u8 *)(intptr_t)a - ps1ram, 0);
    return 0;
}

static void h_pool(int kind, long long a) {
    FT_CHECK(kind == FTP_18D8);
    log_call(g_log, K_POOL, (u8 *)(intptr_t)a - ps1ram, 0);
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static s32 rnd_s16(u32 *s) {
    static const s16 pick[] = {0, 1, -1, 5, -5, 0x7FFF, -0x8000, 0x123, -0x321, 0x3100, 0x3200, 0x31FF, 0x3201, 0x7000};

    *s = *s * 1664525u + 1013904223u;
    return ((*s >> 16) & 1u) ? pick[(*s >> 20) % 14u] : (s16)(*s >> 8);
}

void functest_st0a_St0a_step_homing_object_fall(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *tmp = malloc(PS1_RAM_SIZE);
    u32 s = 0x111680u;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL && tmp != NULL);
    if (saved == NULL || exp == NULL || tmp == NULL) {
        free(saved);
        free(exp);
        free(tmp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 500; c++) {
        static const u8 f0Bs[] = {1, 1, 2, 0, 1, 0xFF, 5, 1, 3};
        Case cs;
        Log lg, ml, cl;
        int i;

        memset(&cs, 0, sizeof(cs));
        s = s * 1664525u + 1013904223u;
        cs.slot = (int)((s >> 16) % 3u) != 0;
        cs.f0B = f0Bs[(s >> 20) % 9u];
        for (i = 0; i < 3; i++) {
            s = s * 1664525u + 1013904223u;
            cs.w[i] = s;
            cs.v[i] = (s16)rnd_s16(&s);
            cs.a[i] = (s16)rnd_s16(&s);
        }

        g_c = &cs;
        memcpy(exp, saved, PS1_RAM_SIZE);
        load(exp, &cs);
        model(exp, &cs, 0, &lg);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, saved, PS1_RAM_SIZE);
            load(tmp, &cs);
            model(tmp, &cs, f, &ml);
            if (!same_log(&lg, &ml) || memcmp(tmp + REC, exp + REC, SZ_WIN) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram, &cs);
        memset(&cl, 0, sizeof(cl));
        g_log = &cl;
        ft_hook_debris = h_debris;
        ft_gen_hook = h_gen;
        ft_hook_pool = h_pool;
        st0a__St0a_step_homing_object_fall((StgRec *)(ps1ram + REC));
        ft_hook_debris = NULL;
        ft_gen_hook = NULL;
        ft_hook_pool = NULL;
        FT_CHECK(same_log(&lg, &cl));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(tmp);
}
