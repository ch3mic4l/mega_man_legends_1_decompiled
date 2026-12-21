/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the 200 B family (m7-stagefam8): the st09 `Stg_actor_fade_step` (src/ovl/st09/ground_objects.c) and st0e `Stg_actor_fade_step`
 * (src/ovl/st0e/text_8010148C.c), the same body as st1d `Stg_actor_fade_step` (whose own test, st1d_Stg_actor_fade_step.c, this file is adapted from). Each copy
 * starts the fade of the record's colour bytes. The asm (200 bytes, identical in every copy), in order; a0 = the record `o`:
 *   - o[0xAC] = 5; Actor_anim_select_yaw_pose(o, 5, 0) (the generic hook, FTG_22A8: the C must call it exactly once, with o[0xAC] already 5 and o[0xA] not yet changed); o[0xA] = 6;
 *   - r = o[0x64], g = o[0x65], b = o[0x66] (b is read twice, once for the pack and once for the increment); o[0x15E] (halfword) = (r & 0x1F) | ((g & 0x1F) << 5) | ((b & 0x1F) << 10);
 *   - o[0x66] = b + 1; o[0x15E] = o[0x15E] | 0x8000 (the halfword is reloaded; the or is with -0x8000);
 *   - if (signed byte o[0x66] >= 0x10): o[0x15E] = the or'd value & 0x7FFF; o[0x66] = 0x10; if (signed byte o[0x64] != 0x10) { o[0x64] += 4; o[0x65] += 4 } (byte stores, wrapping).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram. The whole of ps1ram after the C must equal the model's. (2) By construction (independent of the model): literal rows
 * of the halfword and the three bytes, read straight from the record. Model-only controls (each must differ from the asm model on at least three cases per copy): no 0x8000, no 0x7FFF clear, no clamp of
 * byte 0x66, +4 on byte 0x64 only, +4 on byte 0x65 only, the guard on byte 0x64 left out, state 5, fAC 6, a stray store at 0x67, an unsigned compare of byte 0x66, the pack with the incremented
 * byte 0x66, the pack without the 0x1F masks, the threshold 0x11, the call's second argument 4. */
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

void st09__Stg_actor_fade_step(StgRec *obj);
void st0e__Stg_actor_fade_step(StgRec *obj);

static const struct {
    const char *name;
    void (*fn)(StgRec *);
} copies[] = {
    {"st09 Stg_actor_fade_step", st09__Stg_actor_fade_step},
    {"st0e Stg_actor_fade_step", st0e__Stg_actor_fade_step},
};
static unsigned cur; /* the copy under test */

#define OBJ0 0x001F2000u /* the first record: a synthetic offset in ps1ram */
#define NFLAW 14

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static int ncalls, extra;
static long long call_a, call_b, call_c;
static u8 call_fac, call_state;
static const u8 *obj_host;

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8) {
        ncalls++;
        call_a = a;
        call_b = b;
        call_c = c;
        call_fac = obj_host[0xAC];
        call_state = obj_host[0xA];
        return 0;
    }
    extra++;
    return 0;
}

typedef struct {
    u8 r, g, b; /* the bytes at 0x64, 0x65, 0x66 */
    u32 slot;   /* the record's index */
} In;

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls. *callb is the call's second argument */
static void model(u8 *im, const In *in, unsigned flaw, long long *callb) {
    u8 *o = im + OBJ0 + 0x200 * in->slot;
    u32 r = o[0x64] /* PS1-layout */, g = o[0x65] /* PS1-layout */, b = o[0x66] /* PS1-layout */, mask = flaw == 12 ? 0xFFu : 0x1Fu;
    u32 pack, v, nb;
    int clamp;

    *callb = flaw == 14 ? 4 : 5;
    o[0xAC] = flaw == 8 ? 6 : 5; /* PS1-layout */
    o[0xA] = flaw == 7 ? 5 : 6; /* PS1-layout */
    pack = (r & mask) | ((g & mask) << 5) | (((flaw == 11 ? b + 1 : b) & mask) << 10);
    pack &= 0xFFFFu;
    nb = (b + 1) & 0xFF;
    o[0x66] = (u8)nb; /* PS1-layout */
    v = flaw == 1 ? pack : (pack | 0x8000u);
    clamp = flaw == 10 ? nb >= 0x10 : (flaw == 13 ? (s8)nb >= 0x11 : (s8)nb >= 0x10);
    if (clamp) {
        if (flaw != 2)
            v &= 0x7FFFu;
        if (flaw != 3)
            o[0x66] = 0x10; /* PS1-layout */
        if ((flaw == 5 || (s8)r != 0x10)) {
            if (flaw != 6)
                o[0x64] = (u8)(r + 4); /* PS1-layout */
            if (flaw != 4)
                o[0x65] = (u8)(g + 4); /* PS1-layout */
        }
    }
    o[0x15E] = (u8)v; /* PS1-layout */
    o[0x15F] = (u8)(v >> 8); /* PS1-layout */
    if (flaw == 9)
        o[0x67] ^= 0x5A; /* PS1-layout */
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;
    u8 *o = ps1ram + OBJ0 + 0x200 * in->slot;
    long long cb, ab;
    u8 orig_state;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    o[0x64] = in->r; /* PS1-layout */
    o[0x65] = in->g; /* PS1-layout */
    o[0x66] = in->b; /* PS1-layout */
    orig_state = o[0xA]; /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, in, 0, &cb);

    ncalls = 0;
    extra = 0;
    obj_host = o;
    ft_gen_hook = gen;
    copies[cur].fn((StgRec *)o);
    ft_gen_hook = NULL;

    if (ncalls != 1 || extra != 0) {
        fprintf(stderr, "%s (%s): Actor_anim_select_yaw_pose called %d times (want 1), %d unexpected hook calls\n", copies[cur].name, what, ncalls, extra);
        ok = 0;
    } else if (call_a != (long long)(intptr_t)o || call_b != cb || call_c != 0 || call_fac != 5 || call_state != orig_state) {
        fprintf(stderr, "%s (%s): the call's arguments or the record at the call differ (b %lld, c %lld, fAC %u, state %u)\n", copies[cur].name, what, call_b, call_c, call_fac, call_state);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", copies[cur].name, what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, in, f, &ab);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || ab != cb)
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above */
typedef struct {
    In in;
    u16 f15e;
    u8 r, g, b; /* the bytes at 0x64..0x66 afterwards */
} Lit;

static const Lit lits[] = {
    /* r g b, slot; f15E, r g b after */
    {{0x00, 0x00, 0x00, 0}, 0x8000, 0x00, 0x00, 0x01}, /* nothing set: 0x8000, b = 1, no clamp */
    {{0x01, 0x02, 0x03, 1}, 0x8C41, 0x01, 0x02, 0x04}, /* 1 | 2 << 5 | 3 << 10 = 0xC41 */
    {{0x10, 0x05, 0x0F, 2}, 0x3CB0, 0x10, 0x05, 0x10}, /* clamp; r is 0x10: no +4 */
    {{0x03, 0x1F, 0x0F, 0}, 0x3FE3, 0x07, 0x23, 0x10}, /* clamp; +4 on r and g (g unmasked in the byte) */
    {{0xFF, 0xE0, 0x7F, 1}, 0xFC1F, 0xFF, 0xE0, 0x80}, /* b + 1 = 0x80 is negative: no clamp; the pack masks to 0x1F */
    {{0x10, 0x20, 0xFF, 2}, 0xFC10, 0x10, 0x20, 0x00}, /* b + 1 wraps to 0: no clamp */
    {{0x0E, 0xFC, 0x1F, 0}, 0x7F8E, 0x12, 0x00, 0x10}, /* clamp (b + 1 = 0x20); g + 4 wraps to 0 */
    {{0x10, 0x00, 0x0E, 1}, 0xB810, 0x10, 0x00, 0x0F}, /* b + 1 = 0x0F: just below the threshold */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void test_copy(void) {
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 s = 0x1D80F785u + cur;
    static const u8 bs[] = {0x0E, 0x0F, 0x10, 0x11, 0x1F, 0x7E, 0x7F, 0x80, 0xFE, 0xFF, 0x00, 0x01};

    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *o = ps1ram + OBJ0 + 0x200 * lits[i].in.slot;
        u16 h;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, &lits[i].in, NULL));
        h = (u16)(o[0x15E] | ((u32)o[0x15F] << 8)); /* PS1-layout */
        if (h != lits[i].f15e || o[0x64] != lits[i].r || o[0x65] != lits[i].g || o[0x66] != lits[i].b || o[0xAC] != 5 || o[0xA] != 6) { /* PS1-layout */
            fprintf(stderr, "%s (%s): by construction: f15E %04X want %04X, bytes %02X %02X %02X want %02X %02X %02X\n", copies[cur].name, name, h, lits[i].f15e, o[0x64] /* PS1-layout */, o[0x65] /* PS1-layout */, o[0x66] /* PS1-layout */, lits[i].r, lits[i].g, lits[i].b);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
        in.r = NEXT() % 3u == 0 ? 0x10 : (u8)NEXT();
        in.g = NEXT() % 4u == 0 ? (u8)(0xFC + NEXT() % 4u) : (u8)NEXT();
        in.b = NEXT() % 3u != 0 ? bs[NEXT() % sizeof bs] : (u8)NEXT();
        in.slot = NEXT() % 3u;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "%s: the model-only control %u differs from the asm on %u cases\n", copies[cur].name, f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
}

void functest_stagefam8_200(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (cur = 0; cur < sizeof copies / sizeof copies[0]; cur++)
        test_copy();
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
