/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St1d_step_countdown_point_fx` of the st1d overlay (src/ovl/st1d/gunner_and_patrol.c; the C symbol of the PC build is st1d__St1d_step_countdown_point_fx): the countdown byte of a stage
 * record, and on every fourth count a pick from the 8-entry table Subcity_timed_effect_point_offsets (10-byte entries: a byte, a pad byte, eight bytes of position) and an effect record.
 * The asm (St1d_step_countdown_point_fx.s of the matching build's split, 340 bytes), in order; a0 = the record `o`, o+N = the byte offset N:
 *   - v = signed byte o[0x350]; when v == 0: o[0x08] = 2. Else, when (v & 3) == 0:
 *       e = Subcity_timed_effect_point_offsets + (o[0x34E] & 7) * 10; s = e[0]; the eight bytes e+2..e+9 are copied to o+0x340..0x347 (two lwl/lwr pairs: unaligned);
 *       fx = Pool_take_small_effect() (the pool allocator: a double here); when fx != NULL: fx[0] = 5, fx[2] = 0x80, fx[3] = 0x40, fx[0xD] = o[0x34E] & 3, and the halfwords
 *       fx+0x38 / 0x3A / 0x3C = (halfword o + s * 8 + 0x180 / 0x182 / 0x184) + (halfword o+0x340 / 0x342 / 0x344, the copied bytes);
 *   - always, last: o[0x350] = o[0x350] - 1 (a byte).
 * The allocator is a recording double (ft_hook_debris, FTG_31618): it logs its call and the record at the call (the copy is done, the countdown byte not yet decremented, the state byte
 * not yet stored) and returns the case's effect record or NULL.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram; the whole of ps1ram after the C must equal the model's, and so must the call count and the record at the
 * call. (2) By construction (independent of the model): literal rows with the stores as numbers. Model-only controls (each must differ from the asm model on at least three cases): no
 * state byte store, the test (v & 1), the table index & 3, a stride of 16, only four bytes copied, the copy from e+4, fx[0] 4, fx[2] 0x40, fx[3] 0x80, fx[0xD] = & 7, the first sum without the
 * copied halfword, the second sum from the first halfword, no decrement, the decrement only with an effect record, a stray store at 0x351, the copy after the call. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1d__St1d_step_countdown_point_fx(u8 *obj);

#define OBJ0 0x001F2000u /* the first record: a synthetic offset in ps1ram */
#define OBJ_STRIDE 0x400u
#define FX0 0x001F8000u /* the first effect record */
#define FX_STRIDE 0x60u
#define TAB 0x00114D70u /* Subcity_timed_effect_point_offsets */
#define NFLAW 16

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];

typedef struct {
    u8 b350, b34E, o8; /* the countdown byte, the pick byte, the state byte */
    u8 slot, fxslot;   /* the record's and the effect record's index */
    u8 fxnull;         /* the allocator returns NULL */
    u8 tab[80];        /* the table */
} In;

typedef struct {
    int ncalls;
    u8 b08, b350, c[8]; /* the record at the call */
} Snap;

static u8 rb(const u8 *im, u32 off) {
    return im[off];
}
static u16 rh(const u8 *im, u32 off) {
    return (u16)(im[off] | ((u32)im[off + 1] << 8));
}
static void wb(u8 *im, u32 off, u32 v) {
    im[off] = (u8)v;
}
static void wh(u8 *im, u32 off, u32 v) {
    im[off] = (u8)v;
    im[off + 1] = (u8)(v >> 8);
}

static Snap got;
static const u8 *obj_host;
static u32 fx_off;

static long long alloc_hook(int kind, long long a, long long b, long long c) {
    u32 i;

    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    got.ncalls++;
    got.b08 = rb(obj_host, 0x08);
    got.b350 = rb(obj_host, 0x350);
    for (i = 0; i < 8; i++)
        got.c[i] = rb(obj_host, 0x340 + i);
    return fx_off != 0 ? (long long)(intptr_t)(ps1ram + fx_off) : 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, const In *in, unsigned flaw, Snap *sn) {
    u32 o = OBJ0 + OBJ_STRIDE * in->slot;
    u32 fx = in->fxnull ? 0 : FX0 + FX_STRIDE * in->fxslot;
    u32 v = rb(im, o + 0x350), i, e, s, nbytes;
    u32 test = flaw == 2 ? (v & 1) : (v & 3);

    memset(sn, 0, sizeof *sn);
    if (v == 0) {
        if (flaw != 1)
            wb(im, o + 0x08, 2);
    } else if (test == 0) {
        e = TAB + 10 * (rb(im, o + 0x34E) & (flaw == 3 ? 3u : 7u));
        s = rb(im, e);
        nbytes = flaw == 5 ? 4 : 8;
        if (flaw != 16) {
            for (i = 0; i < nbytes; i++)
                wb(im, o + 0x340 + i, rb(im, e + (flaw == 6 ? 4 : 2) + i));
        }
        sn->ncalls = 1;
        sn->b08 = rb(im, o + 0x08);
        sn->b350 = rb(im, o + 0x350);
        for (i = 0; i < 8; i++)
            sn->c[i] = rb(im, o + 0x340 + i);
        if (flaw == 16) {
            for (i = 0; i < 8; i++)
                wb(im, o + 0x340 + i, rb(im, e + 2 + i));
        }
        if (fx != 0) {
            u32 sv = (flaw == 4 ? 16u : 8u) * s;

            wb(im, fx + 0, flaw == 7 ? 4 : 5);
            wb(im, fx + 2, flaw == 8 ? 0x40 : 0x80);
            wb(im, fx + 3, flaw == 9 ? 0x80 : 0x40);
            wb(im, fx + 0xD, rb(im, o + 0x34E) & (flaw == 10 ? 7u : 3u));
            wh(im, fx + 0x38, rh(im, o + sv + 0x180) + (flaw == 11 ? 0 : rh(im, o + 0x340)));
            wh(im, fx + 0x3A, rh(im, o + sv + 0x182) + rh(im, o + (flaw == 12 ? 0x340 : 0x342)));
            wh(im, fx + 0x3C, rh(im, o + sv + 0x184) + rh(im, o + 0x344));
        }
    }
    if (flaw == 14) {
        if (fx != 0 && v != 0 && test == 0)
            wb(im, o + 0x350, rb(im, o + 0x350) - 1);
    } else if (flaw != 13) {
        wb(im, o + 0x350, rb(im, o + 0x350) - 1);
    }
    if (flaw == 15)
        wb(im, o + 0x351, rb(im, o + 0x351) ^ 0x5A);
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k, i;
    u8 *o = ps1ram + OBJ0 + OBJ_STRIDE * in->slot;
    Snap want, w2;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    wb(ps1ram, OBJ0 + OBJ_STRIDE * in->slot + 0x350, in->b350);
    wb(ps1ram, OBJ0 + OBJ_STRIDE * in->slot + 0x34E, in->b34E);
    wb(ps1ram, OBJ0 + OBJ_STRIDE * in->slot + 0x08, in->o8);
    for (i = 0; i < 80; i++)
        wb(ps1ram, TAB + i, in->tab[i]);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, in, 0, &want);

    memset(&got, 0, sizeof got);
    obj_host = o;
    fx_off = in->fxnull ? 0 : FX0 + FX_STRIDE * in->fxslot;
    ft_hook_debris = alloc_hook;
    st1d__St1d_step_countdown_point_fx(o);
    ft_hook_debris = NULL;

    if (memcmp(&got, &want, sizeof got) != 0) {
        fprintf(stderr, "st1d St1d_step_countdown_point_fx (%s): the allocator call or the record at the call differs (calls %d want %d, state %u want %u, count %u want %u)\n", what, got.ncalls,
                want.ncalls, got.b08, want.b08, got.b350, want.b350);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1d St1d_step_countdown_point_fx (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, in, f, &w2);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || memcmp(&w2, &want, sizeof w2) != 0)
                seen[f]++;
        }
    return ok;
}

/* literal rows, written by hand from the description above: the table entry picked is (b34E & 7), its index byte is `s`, its bytes e+2..e+9 are `bytes`, and the three halfwords
 * at o + s * 8 + 0x180 are `sv`; the expected values are worked out by hand (halfwords are little-endian pairs of the copied bytes) */
typedef struct {
    u8 b350, b34E, o8, slot, fxslot, fxnull;
    u8 s, bytes[8];
    u16 sv[3];
    u8 want08, want350; /* the state byte and the countdown byte afterwards */
    u8 picked;          /* the pick ran */
    u8 fxd;             /* fx[0xD] */
    u16 sum[3];         /* the halfwords at fx+0x38, 0x3A, 0x3C */
} Lit;

static const Lit lits[] = {
    /* count 0: state 2, the count wraps to 0xFF; no pick */
    {0x00, 0x00, 0x77, 0, 0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 0x02, 0xFF, 0, 0, {0, 0, 0}},
    /* count 5: (5 & 3) != 0, only the countdown; the state byte is kept */
    {0x05, 0x03, 0x77, 1, 0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 0x77, 0x04, 0, 0, {0, 0, 0}},
    /* count 8, entry 3, index 2; the bytes 1..8 give the halfwords 0x0201, 0x0403, 0x0605: sums 0x0010 + 0x0201, 0xFFF0 + 0x0403 (wraps), 0x7FFF + 0x0605; fx[0xD] = 0x0B & 3 */
    {0x08, 0x0B, 0x66, 0, 1, 0, 2, {1, 2, 3, 4, 5, 6, 7, 8}, {0x0010, 0xFFF0, 0x7FFF}, 0x66, 0x07, 1, 3, {0x0211, 0x03F3, 0x8604}},
    /* the same with no effect record: the copy and the countdown still happen */
    {0x08, 0x0B, 0x66, 2, 2, 1, 2, {1, 2, 3, 4, 5, 6, 7, 8}, {0x0010, 0xFFF0, 0x7FFF}, 0x66, 0x07, 1, 3, {0, 0, 0}},
    /* count -4 (0xFC): (v & 3) == 0, the pick runs; entry 7, index 0: sums 0x0000 + 0xF2F1, 0x0001 + 0xF4F3, 0x8000 + 0xF6F5 (wraps) */
    {0xFC, 0xFF, 0x55, 1, 2, 0, 0, {0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8}, {0x0000, 0x0001, 0x8000}, 0x55, 0xFB, 1, 3, {0xF2F1, 0xF4F4, 0x76F5}},
    /* count 0x80 is negative, not zero: the pick runs; entry 4, index 1: sums 0x1234 + 0xBBAA, 0x5678 + 0xDDCC (wraps), 0x9ABC + 0xFFEE (wraps); fx[0xD] = 4 & 3 */
    {0x80, 0x04, 0x44, 0, 0, 0, 1, {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x11, 0x22}, {0x1234, 0x5678, 0x9ABC}, 0x44, 0x7F, 1, 0, {0xCDDE, 0x3444, 0x9AAA}},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st1d_St1d_step_countdown_point_fx(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x8B77C01Fu;
    static const u8 b350s[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x08, 0x0C, 0x10, 0x7C, 0x80, 0xFC, 0xFF, 0xFD};

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const Lit *l = &lits[i];
        In in;
        u32 o = OBJ0 + OBJ_STRIDE * l->slot, j;
        u32 fx = FX0 + FX_STRIDE * l->fxslot;
        u32 sv_off = o + 8u * l->s + 0x180;
        u8 saved[6];
        int bad = 0;

        snprintf(name, sizeof name, "row %u", i);
        memset(&in, 0, sizeof in);
        in.b350 = l->b350;
        in.b34E = l->b34E;
        in.o8 = l->o8;
        in.slot = l->slot;
        in.fxslot = l->fxslot;
        in.fxnull = l->fxnull;
        for (j = 0; j < 80; j++)
            in.tab[j] = (u8)(0xC0 + j);
        in.tab[10 * (l->b34E & 7u)] = l->s;
        for (j = 0; j < 8; j++)
            in.tab[10 * (l->b34E & 7u) + 2 + j] = l->bytes[j];
        for (j = 0; j < 6; j++)
            saved[j] = pat_ram[sv_off + j];
        for (j = 0; j < 3; j++)
            wh(pat_ram, sv_off + 2 * j, l->sv[j]);
        FT_CHECK(run_case(name, &in, NULL));
        if (rb(ps1ram, o + 0x08) != l->want08 || rb(ps1ram, o + 0x350) != l->want350)
            bad = 1;
        if (l->picked) {
            for (j = 0; j < 8; j++)
                if (rb(ps1ram, o + 0x340 + j) != l->bytes[j])
                    bad = 1;
            if (!l->fxnull) {
                if (rb(ps1ram, fx) != 5 || rb(ps1ram, fx + 2) != 0x80 || rb(ps1ram, fx + 3) != 0x40 || rb(ps1ram, fx + 0xD) != l->fxd)
                    bad = 1;
                for (j = 0; j < 3; j++)
                    if (rh(ps1ram, fx + 0x38 + 2 * j) != l->sum[j])
                        bad = 1;
            }
        }
        if (bad) {
            fprintf(stderr, "st1d St1d_step_countdown_point_fx (%s): by construction: state %02X want %02X, count %02X want %02X\n", name, rb(ps1ram, o + 0x08), l->want08, rb(ps1ram, o + 0x350),
                    l->want350);
            FT_CHECK(0);
        }
        for (j = 0; j < 6; j++)
            pat_ram[sv_off + j] = saved[j];
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;
        u32 e;

#define NEXT() rnd_next(&s)
        in.b350 = NEXT() % 3u == 0 ? (u8)NEXT() : b350s[NEXT() % sizeof b350s];
        in.b34E = (u8)NEXT();
        in.o8 = (u8)NEXT();
        in.slot = (u8)(NEXT() % 3u);
        in.fxslot = (u8)(NEXT() % 3u);
        in.fxnull = NEXT() % 5u == 0;
        for (e = 0; e < 80; e++)
            in.tab[e] = (u8)NEXT();
        for (e = 0; e < 8; e++)
            in.tab[10 * e] = (u8)(NEXT() % 11u); /* the index byte: a vector index of the record (0..10) */
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d St1d_step_countdown_point_fx: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
