/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets, pool addresses and strides derived by hand from the asm and from func_80036294. */
/* Equivalence test of the FUNCTIONAL `Stg_object_with_children_step` of the st1d overlay (src/ovl/st1d/text_8010A570.c; the C symbol of the PC build is st1d__Stg_object_with_children_step): keeps the objects a record names
 * in step with it. The asm (Stg_object_with_children_step.s of the matching build's split, 268 bytes), in order; R = a0, the record; "obj(i)" = func_80036294(i), the near-object entry an id names:
 *   - m = obj(lb R+0x0C); if (lh m+0x6E < 0) { sb R+0x08 = 2; return }  (nothing else is read or written, no call);
 *   - if (!(lbu m+0x0C & 1)) Actor_anim_step_primary_b(R) (the generic hook FTG_2488: once, with R);
 *   - if (lb R+0x0D > 0) { s = obj(that); if (lh s+0x6E >= 0) copy the 8 bytes R+0x188..0x18F to s+0x14..0x1B (lwl/lwr, then swl/swr) };
 *   - if (lb R+0x0E > 0) { s = obj(that); if (lh s+0x6E >= 0) copy the 8 bytes R+0x190..0x197 to s+0x14..0x1B };
 *   - the asm also stores the 2nd and 3rd call results to 0x10(sp) and 0x14(sp): write-only frame slots, no effect.
 *
 * Fixtures: the record at O_REC, the 2 MiB image filled with a pattern, the halfword +0x6E of every object a case names (and the byte +0x0C of the first) written with values of its own,
 * the 16 source bytes of the record random. func_80036294 is the real one (the object address of each id is a literal table written by hand from the pools' bases and strides, not computed
 * by the code under test); Actor_anim_step_primary_b is recorded by the generic hook. The expectation is `model()`, the asm above on an image of ps1ram; the whole 2 MiB must equal it, and the calls must
 * be the model's. Cases: literal rows read straight from the list above; a random sweep over the ids (every pool, the ids 0x80..0xFF as negative bytes, 0), the halfword +0x6E (also 0x8000,
 * 0xFFFF, 0x7FFF, 0) and the byte +0x0C. Model-only controls (each must differ from the asm model on at least three cases) are listed at `model()`. */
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

void st1d__Stg_object_with_children_step(u8 *rec);

#define O_REC 0x00124000u /* the record: a synthetic offset in ps1ram, clear of every pool */
#define NFLAW 16

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static int ncalls, extra;
static u32 call_off;

static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_2488) {
        ncalls++;
        call_off = (u32)((const u8 *)(intptr_t)a - ps1ram);
        return 0;
    }
    extra++;
    return 0;
}

/* the ids and the physical offsets of their objects, by hand: pool base + slot * record size (class 0x00 0xB51B0 stride 0x5F4; 0x10 0xBFB20 0x10C; 0x20 0x9F108 0x3C0; 0x40 0xC3580 0x5A4;
 * 0x60 0x9CF88 0x10C; 0x80 and 0xA0 0xA3B40 0x48; 0xC0 0xA2D08 0x24; 0xE0 0xBF118 0x50) */
typedef struct {
    u8 id;
    u32 obj;
} Obj;

static const Obj objs[] = {
    {0x00, 0xB51B0u},
    {0x03, 0xB51B0u + 3u * 0x5F4u},
    {0x0F, 0xB51B0u + 15u * 0x5F4u},
    {0x10, 0xBFB20u},
    {0x13, 0xBFB20u + 3u * 0x10Cu},
    {0x1F, 0xBFB20u + 15u * 0x10Cu},
    {0x20, 0x9F108u},
    {0x3F, 0x9F108u + 0x1Fu * 0x3C0u},
    {0x40, 0xC3580u},
    {0x5F, 0xC3580u + 0x1Fu * 0x5A4u},
    {0x60, 0x9CF88u},
    {0x7E, 0x9CF88u + 0x1Eu * 0x10Cu},
    {0x80, 0xA3B40u},
    {0x9F, 0xA3B40u + 0x1Fu * 0x48u},
    {0xA0, 0xA3B40u + 0x20u * 0x48u},
    {0xBF, 0xA3B40u + 0x3Fu * 0x48u},
    {0xC0, 0xA2D08u},
    {0xDF, 0xA2D08u + 0x1Fu * 0x24u},
    {0xE0, 0xBF118u},
    {0xFF, 0xBF118u + 0x1Fu * 0x50u},
};
#define NOBJ (sizeof objs / sizeof objs[0])

static u32 objof(u8 id) {
    unsigned i;

    for (i = 0; i < NOBJ; i++)
        if (objs[i].id == id)
            return objs[i].obj;
    return 0;
}

/* the fixture's byte and halfword accessors: ram offsets are PS1 layout */
static u8 *at(u8 *im, u32 off) {
    return im + off; /* PS1-layout */
}

static s16 f6e(u8 *im, u32 obj) {
    u8 *p = at(im, obj + 0x6Eu);

    return (s16)(u16)(p[0] | ((u32)p[1] << 8)); /* PS1-layout */
}

typedef struct {
    u8 id0, id1, id2; /* the bytes at R+0x0C, +0x0D, +0x0E */
    u16 h0, h1, h2;   /* the halfwords +0x6E of the objects they name (written in the order 2, 1, 0) */
    u8 b0;            /* the byte +0x0C of the first object */
    u8 src[16];       /* the bytes at R+0x188..0x197 */
} In;

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls: 1 call when bit 0 is set, 2 state 3, 3 no state store, 4 second id >= 0, 5 third id >= 0, 6 second copy
 * from +0x190, 7 third copy from +0x188, 8 second object's +0x6E not tested, 9 third's not tested, 10 first test is <= 0, 11 first test is a byte compare of the low byte, 12 4-byte copies,
 * 13 call with the object, 14 third id as an unsigned byte, 15 call also on the state branch, 16 copy lands at +0x1C. *carg is the call's argument (offset) or 0 for no call. */
static void model(u8 *im, unsigned flaw, u32 *carg) {
    u8 *r = at(im, O_REC);
    u32 o0 = objof(r[0xC]), n; /* PS1-layout */
    s16 h;
    int id1 = (s8)r[0xD] /* PS1-layout */, id2 = (s8)r[0xE]; /* PS1-layout */
    u8 b;

    *carg = 0;
    h = f6e(im, o0);
    if (flaw == 10 ? h <= 0 : (flaw == 11 ? (h & 0x80) != 0 : h < 0)) {
        if (flaw != 3)
            r[8] = flaw == 2 ? 3 : 2; /* PS1-layout */
        if (flaw == 15)
            *carg = O_REC;
        return;
    }
    b = at(im, o0 + 0xCu)[0];
    if (flaw == 1 ? (b & 1) != 0 : (b & 1) == 0)
        *carg = flaw == 13 ? o0 : O_REC;
    n = flaw == 12 ? 4u : 8u;
    if (flaw == 4 ? id1 >= 0 : id1 > 0) {
        u32 s = objof(r[0xD]); /* PS1-layout */

        if (s != 0 && (flaw == 8 || f6e(im, s) >= 0))
            memmove(at(im, s + (flaw == 16 ? 0x1Cu : 0x14u)), at(im, O_REC + (flaw == 6 ? 0x190u : 0x188u)), n);
    }
    if (flaw == 14 ? r[0xE] != 0 : (flaw == 5 ? id2 >= 0 : id2 > 0)) { /* PS1-layout */
        u32 s = objof(r[0xE]); /* PS1-layout */

        if (s != 0 && (flaw == 9 || f6e(im, s) >= 0))
            memmove(at(im, s + (flaw == 16 ? 0x1Cu : 0x14u)), at(im, O_REC + (flaw == 7 ? 0x188u : 0x190u)), n);
    }
}

static void put16(u8 *im, u32 off, u16 v) {
    at(im, off)[0] = (u8)v;
    at(im, off)[1] = (u8)(v >> 8);
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k, want_arg, alt_arg;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    at(ps1ram, O_REC)[0xC] = in->id0;
    at(ps1ram, O_REC)[0xD] = in->id1;
    at(ps1ram, O_REC)[0xE] = in->id2;
    memcpy(at(ps1ram, O_REC + 0x188u), in->src, 16);
    if (objof(in->id2) && (s8)in->id2 > 0)
        put16(ps1ram, objof(in->id2) + 0x6Eu, in->h2);
    if (objof(in->id1) && (s8)in->id1 > 0)
        put16(ps1ram, objof(in->id1) + 0x6Eu, in->h1);
    put16(ps1ram, objof(in->id0) + 0x6Eu, in->h0);
    at(ps1ram, objof(in->id0) + 0xCu)[0] = in->b0;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, 0, &want_arg);

    ncalls = 0;
    extra = 0;
    call_off = 0;
    ft_gen_hook = gen;
    st1d__Stg_object_with_children_step((u8 *)at(ps1ram, O_REC));
    ft_gen_hook = NULL;

    if (extra != 0 || ncalls != (want_arg != 0) || (ncalls == 1 && call_off != want_arg)) {
        fprintf(stderr, "st1d Stg_object_with_children_step (%s): Actor_anim_step_primary_b called %d times with 0x%X (want %d with 0x%X), %d unexpected hook calls\n", what, ncalls, call_off, want_arg != 0, want_arg, extra);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1d Stg_object_with_children_step (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, f, &alt_arg);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || alt_arg != want_arg)
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above; the objects are distinct in every row */
typedef struct {
    In in;
    int called;  /* Actor_anim_step_primary_b is called */
    int state;   /* R+8 afterwards is 2 */
    int copy1;   /* the first copy happened */
    int copy2;   /* the second copy happened */
} Lit;

#define SRC {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}
static const Lit lits[] = {
    /* id0 id1 id2, h0 h1 h2, b0, src;  called state copy1 copy2 */
    {{0x00, 0x10, 0x20, 0x8000, 0, 0, 0, SRC}, 0, 1, 0, 0},      /* the first object's +0x6E is -0x8000: state 2 only */
    {{0x00, 0x10, 0x20, 0xFFFF, 0, 0, 0, SRC}, 0, 1, 0, 0},      /* -1 */
    {{0x00, 0x10, 0x20, 0x0000, 0, 0, 0, SRC}, 1, 0, 1, 1},      /* 0 and an even +0x0C: called, both copied */
    {{0x00, 0x10, 0x20, 0x7FFF, 0x0000, 0x8000, 1, SRC}, 0, 0, 1, 0}, /* odd +0x0C: not called; the third object negative: no second copy */
    {{0x40, 0x00, 0x00, 0x0001, 0x0001, 0x0001, 2, SRC}, 1, 0, 0, 0}, /* ids 0: not > 0, nothing copied */
    {{0x40, 0x80, 0xFF, 0x0001, 0x0001, 0x0001, 3, SRC}, 0, 0, 0, 0}, /* negative bytes: nothing copied */
    {{0x40, 0x7E, 0x60, 0x0001, 0x8000, 0x0001, 4, SRC}, 1, 0, 0, 1}, /* the second object negative */
    {{0xE0, 0x1F, 0x5F, 0x0000, 0x0000, 0x0000, 0xFE, SRC}, 1, 0, 1, 1},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static const u16 hs[] = {0x0000, 0x0001, 0x7FFF, 0x8000, 0xFFFF, 0x0080, 0x8001, 0x1234, 0xF000};

void functest_st1d_Stg_object_with_children_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x6C3F4E95u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const Lit *l = &lits[i];
        const u8 *o = at(ps1ram, O_REC);
        u32 d1 = objof(l->in.id1), d2 = objof(l->in.id2);

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, &l->in, NULL));
        if ((o[8] == 2) != l->state || ncalls != l->called) { /* PS1-layout */
            fprintf(stderr, "st1d Stg_object_with_children_step (%s): by construction: state %u (want 2: %d), calls %d (want %d)\n", name, o[8] /* PS1-layout */, l->state, ncalls, l->called); /* PS1-layout */
            FT_CHECK(0);
        }
        if (!l->state) {
            int c1 = d1 && memcmp(at(ps1ram, d1 + 0x14u), l->in.src, 8) == 0;
            int c2 = d2 && memcmp(at(ps1ram, d2 + 0x14u), l->in.src + 8, 8) == 0;

            if (c1 != l->copy1 || c2 != l->copy2) {
                fprintf(stderr, "st1d Stg_object_with_children_step (%s): by construction: copies %d %d (want %d %d)\n", name, c1, c2, l->copy1, l->copy2);
                FT_CHECK(0);
            }
        }
    }
    for (i = 0; i < 6000; i++) {
        char name[32];
        In in;
        unsigned j;

#define NEXT() rnd_next(&s)
        in.id0 = objs[NEXT() % NOBJ].id;
        in.id1 = NEXT() % 6u == 0 ? 0 : objs[NEXT() % NOBJ].id;
        in.id2 = NEXT() % 6u == 0 ? 0 : objs[NEXT() % NOBJ].id;
        in.h0 = NEXT() % 3u == 0 ? hs[NEXT() % (sizeof hs / sizeof hs[0])] : (u16)(NEXT() % 4u);
        in.h1 = hs[NEXT() % (sizeof hs / sizeof hs[0])];
        in.h2 = hs[NEXT() % (sizeof hs / sizeof hs[0])];
        in.b0 = (u8)NEXT();
        for (j = 0; j < 16; j++)
            in.src[j] = (u8)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d Stg_object_with_children_step: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
