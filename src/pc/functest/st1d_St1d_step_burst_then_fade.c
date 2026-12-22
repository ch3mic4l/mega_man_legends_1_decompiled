/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH(narrow-latch) `St1d_step_burst_then_fade` of the st1d overlay (src/ovl/st1d/stage_entry_and_path_actor.c; the C symbol of the PC build is st1d__St1d_step_burst_then_fade): a five-state handler of a stage
 * record `h` (a table-called state function). g = h + 0x3E0 is a sub-record; the asm (St1d_step_burst_then_fade.s of the matching build's split, 520 bytes), in order:
 *   - the switch is on the unsigned byte h[0x0A]; a state above 4 does nothing at all (no tail either);
 *   - state 0: v = signed halfword g[0x4C] (= h[0x42C]); when v == 0: h[0x0A] += 1. Else, when (v & 3) == 0:
 *       e = Subcity_linked_actor_effect_point_offsets + (g[0x52] & 7) * 10; s = e[0]; the eight bytes e+2..e+9 are copied to g+0x38..0x3F (= h+0x418..0x41F: two lwl/lwr pairs, unaligned);
 *       fx = Pool_take_small_effect() (the pool allocator: a double here); when fx != NULL: fx[0] = 5, fx[2] = 0x80, fx[3] = 0x40, fx[0xD] = g[0x52] & 3, and the halfwords
 *       fx+0x38 / 0x3A / 0x3C = (halfword h + s * 8 + 0x180 / 0x182 / 0x184) + (halfword g+0x38 / 0x3A / 0x3C, the copied bytes);
 *     always, last, on every path of state 0: g[0x4C] = (u16)g[0x4C] - 1 (a halfword store);
 *   - state 1: Hud_row_remove_object(h) (the HUD-row removal: a double), then Fade_start_task(0xE) (a double), then h[0x0A] += 1 (after the calls);
 *   - state 2: when the signed halfword Fade_timer == 0: h[0x00] &= 0xFD, then h[0x0A] += 1;
 *   - state 3: Fade_start_task(6), then h[0x0A] += 1 (after the call);
 *   - state 4: when Fade_timer == 0: h[0x08] = 2.
 * The doubles log their calls in order: the call's kind and argument, the state byte, the halfword g[0x4C] and the bytes g+0x38..0x3F at the call (the allocator returns the case's
 * effect record or NULL).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram; the whole of ps1ram after the C must equal the model's, and so must the call log. (2) By
 * construction (independent of the model): literal rows with the stores as numbers. Model-only controls (each must differ from the asm model on at least three cases): no state
 * store when v == 0, the test (v & 1), the table index & 3, a stride of 16, only four bytes copied, the copy from e+4, fx[0] 4, fx[2] 0x40, fx[3] 0x80, fx[0xD] = & 7, the first sum
 * without the copied halfword, the second sum from the first halfword, no decrement, the decrement only with an effect record, a stray store at h+0x433, state 1 without the
 * Fade_start_task call, its two calls swapped, Fade_start_task(0xD), Fade_start_task(7) in state 3, state 2 without the f00 clear, the clear 0xFB, the state 4 value 3, states 2 and 4
 * ignoring Fade_timer, a state above 4 doing the decrement, the state 1 increment before the calls, Fade_timer tested as a byte, v == 0 tested as a byte, a byte decrement. */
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

void st1d__St1d_step_burst_then_fade(u8 *h);

#define OBJ0 0x001F2000u /* the first record: a synthetic offset in ps1ram */
#define OBJ_STRIDE 0x500u
#define FX0 0x001F8000u /* the first effect record */
#define FX_STRIDE 0x60u
#define TAB 0x00114B50u /* Subcity_linked_actor_effect_point_offsets */
#define D98A72 0x00098A72u
#define NFLAW 29

#define K_ALLOC 1u
#define K_17C30 2u
#define K_5D6E8 3u

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];

typedef struct {
    u8 st, b00, b08;   /* the state byte, h[0], h[8] */
    u16 g4C;           /* the countdown */
    u8 g52;            /* the pick byte */
    u16 d98;           /* Fade_timer */
    u8 slot, fxslot;   /* the record's and the effect record's index */
    u8 fxnull;         /* the allocator returns NULL */
    u8 tab[80];        /* the table */
} In;

typedef struct {
    u8 kind, b0A;
    u16 g4C;
    u32 arg;
    u8 c[8]; /* g+0x38..0x3F */
} Ev;

typedef struct {
    int n;
    Ev ev[3];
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

static void add_ev(Snap *sn, const u8 *im, u32 o, u32 kind, u32 arg) {
    Ev *e = &sn->ev[sn->n++];
    u32 i;

    e->kind = (u8)kind;
    e->b0A = rb(im, o + 0x0A);
    e->g4C = rh(im, o + 0x42C);
    e->arg = arg;
    for (i = 0; i < 8; i++)
        e->c[i] = rb(im, o + 0x418 + i);
}

static long long alloc_hook(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    FT_CHECK(got.n < 3);
    add_ev(&got, obj_host, 0, K_ALLOC, 0);
    return fx_off != 0 ? (long long)(intptr_t)(ps1ram + fx_off) : 0;
}

static long long gen_hook(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    FT_CHECK(got.n < 3);
    if (kind == FTG_17C30) {
        add_ev(&got, obj_host, 0, K_17C30, (u32)a);
    } else {
        FT_CHECK(kind == FTG_5D6E8);
        add_ev(&got, obj_host, 0, K_5D6E8, (u32)((const u8 *)(intptr_t)a - ps1ram));
    }
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, const In *in, unsigned flaw, Snap *sn) {
    u32 o = OBJ0 + OBJ_STRIDE * in->slot;
    u32 g = o + 0x3E0;
    u32 fx = in->fxnull ? 0 : FX0 + FX_STRIDE * in->fxslot;
    u32 st = rb(im, o + 0x0A), i, e, s, nbytes, v, picked = 0;
    int tail = 0, d98zero;

    memset(sn, 0, sizeof *sn);
    d98zero = flaw == 27 ? rb(im, D98A72) == 0 : rh(im, D98A72) == 0;
    switch (st) {
    case 0:
        v = rh(im, g + 0x4C);
        tail = 1;
        if (flaw == 28 ? (v & 0xFFu) == 0 : v == 0) {
            if (flaw != 1)
                wb(im, o + 0x0A, st + 1);
        } else if ((v & (flaw == 2 ? 1u : 3u)) == 0) {
            e = TAB + 10 * (rb(im, g + 0x52) & (flaw == 3 ? 3u : 7u));
            s = rb(im, e);
            nbytes = flaw == 5 ? 4 : 8;
            for (i = 0; i < nbytes; i++)
                wb(im, g + 0x38 + i, rb(im, e + (flaw == 6 ? 4 : 2) + i));
            add_ev(sn, im, o, K_ALLOC, 0);
            if (fx != 0) {
                u32 sv = (flaw == 4 ? 16u : 8u) * s;

                picked = 1;
                wb(im, fx + 0, flaw == 7 ? 4 : 5);
                wb(im, fx + 2, flaw == 8 ? 0x40 : 0x80);
                wb(im, fx + 3, flaw == 9 ? 0x80 : 0x40);
                wb(im, fx + 0xD, rb(im, g + 0x52) & (flaw == 10 ? 7u : 3u));
                wh(im, fx + 0x38, rh(im, o + sv + 0x180) + (flaw == 11 ? 0 : rh(im, g + 0x38)));
                wh(im, fx + 0x3A, rh(im, o + sv + 0x182) + rh(im, g + (flaw == 12 ? 0x38 : 0x3A)));
                wh(im, fx + 0x3C, rh(im, o + sv + 0x184) + rh(im, g + 0x3C));
            }
        }
        if (flaw == 14 && !picked)
            tail = 0;
        break;
    case 1:
        if (flaw == 26)
            wb(im, o + 0x0A, st + 1);
        if (flaw == 17) {
            add_ev(sn, im, o, K_17C30, 0xE);
            add_ev(sn, im, o, K_5D6E8, o);
        } else {
            add_ev(sn, im, o, K_5D6E8, o);
            if (flaw != 16)
                add_ev(sn, im, o, K_17C30, flaw == 18 ? 0xD : 0xE);
        }
        if (flaw != 26)
            wb(im, o + 0x0A, st + 1);
        break;
    case 2:
        if (flaw == 23 || d98zero) {
            wb(im, o + 0x00, rb(im, o + 0x00) & (flaw == 20 ? 0xFFu : flaw == 21 ? 0xFBu : 0xFDu));
            wb(im, o + 0x0A, st + 1);
        }
        break;
    case 3:
        add_ev(sn, im, o, K_17C30, flaw == 19 ? 7 : 6);
        wb(im, o + 0x0A, st + 1);
        break;
    case 4:
        if (flaw == 24 || d98zero)
            wb(im, o + 0x08, flaw == 22 ? 3 : 2);
        break;
    default:
        if (flaw == 25)
            tail = 1;
        break;
    }
    if (tail && flaw != 13) {
        u32 c = rh(im, g + 0x4C);

        wh(im, g + 0x4C, flaw == 29 ? (c & 0xFF00u) | ((c - 1) & 0xFFu) : c - 1);
    }
    if (flaw == 15)
        wb(im, o + 0x433, rb(im, o + 0x433) ^ 0x5A);
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k, i;
    u32 oo = OBJ0 + OBJ_STRIDE * in->slot;
    u8 *o = ps1ram + oo;
    Snap want, w2;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    wb(ps1ram, oo + 0x0A, in->st);
    wb(ps1ram, oo + 0x00, in->b00);
    wb(ps1ram, oo + 0x08, in->b08);
    wh(ps1ram, oo + 0x42C, in->g4C);
    wb(ps1ram, oo + 0x432, in->g52);
    wh(ps1ram, D98A72, in->d98);
    for (i = 0; i < 80; i++)
        wb(ps1ram, TAB + i, in->tab[i]);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, in, 0, &want);

    memset(&got, 0, sizeof got);
    obj_host = o;
    fx_off = in->fxnull ? 0 : FX0 + FX_STRIDE * in->fxslot;
    ft_hook_debris = alloc_hook;
    ft_gen_hook = gen_hook;
    st1d__St1d_step_burst_then_fade(o);
    ft_hook_debris = NULL;
    ft_gen_hook = NULL;

    /* the hooks logged the record at oo = 0 relative to obj_host: the model logs at its own offset, so compare the logs with the arg of the HUD-row removal made relative */
    for (i = 0; i < (u32)want.n; i++)
        if (want.ev[i].kind == K_5D6E8)
            want.ev[i].arg = oo;
    if (memcmp(&got, &want, sizeof got) != 0) {
        fprintf(stderr, "st1d St1d_step_burst_then_fade (%s): the call log differs (calls %d want %d)\n", what, got.n, want.n);
        for (i = 0; i < (u32)got.n && i < (u32)want.n; i++)
            fprintf(stderr, "  call %u: kind %u/%u arg %X/%X state %u/%u count %04X/%04X\n", i, got.ev[i].kind, want.ev[i].kind, got.ev[i].arg, want.ev[i].arg, got.ev[i].b0A,
                    want.ev[i].b0A, got.ev[i].g4C, want.ev[i].g4C);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1d St1d_step_burst_then_fade (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, in, f, &w2);
            for (i = 0; i < (u32)w2.n; i++)
                if (w2.ev[i].kind == K_5D6E8)
                    w2.ev[i].arg = oo;
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || memcmp(&w2, &want, sizeof w2) != 0)
                seen[f]++;
        }
    return ok;
}

/* literal rows, written by hand from the description above. In state 0 the table entry picked is (g52 & 7), its index byte is `s`, its bytes e+2..e+9 are `bytes`, and the three
 * halfwords at h + s * 8 + 0x180 are `sv`; the expected values are worked out by hand (halfwords are little-endian pairs of the copied bytes). `nev` and `ev` are the expected calls:
 * 'a' the allocator, 'e' the HUD-row removal (Hud_row_remove_object), 'E' Fade_start_task(0xE), '6' Fade_start_task(6). */
typedef struct {
    u8 st, b00, b08, g52, slot, fxslot, fxnull;
    u16 g4C, d98;
    u8 s, bytes[8];
    u16 sv[3];
    u8 want0A, want00, want08; /* the state byte, h[0] and h[8] afterwards */
    u16 want4C;                /* g[0x4C] afterwards */
    u8 picked;                 /* the pick ran */
    u8 fxd;                    /* fx[0xD] */
    u16 sum[3];                /* the halfwords at fx+0x38, 0x3A, 0x3C */
    const char *ev;            /* the expected calls */
} Lit;

static const Lit lits[] = {
    /* state 0, count 0: the state byte goes to 1, the count wraps to 0xFFFF; no pick */
    {0, 0x11, 0x22, 0, 0, 0, 0, 0x0000, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 1, 0x11, 0x22, 0xFFFF, 0, 0, {0, 0, 0}, ""},
    /* state 0, count 5: (5 & 3) != 0, only the countdown */
    {0, 0x11, 0x22, 3, 1, 0, 0, 0x0005, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 0, 0x11, 0x22, 0x0004, 0, 0, {0, 0, 0}, ""},
    /* Row 0 with the largest point index, paired with row 7 and index 0 below. */
    {0, 0x11, 0x22, 0, 0, 0, 0, 4, 0, 255, {1, 0, 2, 0, 3, 0, 4, 0}, {10, 20, 30}, 0, 0x11, 0x22, 3, 1, 0, {11, 22, 33}, "a"},
    /* state 0, count 8, entry 3, index 2; the bytes 1..8 give the halfwords 0x0201, 0x0403, 0x0605: sums 0x0010 + 0x0201, 0xFFF0 + 0x0403 (wraps), 0x7FFF + 0x0605; fx[0xD] = 0x0B & 3 */
    {0, 0x11, 0x22, 0x0B, 0, 1, 0, 0x0008, 0, 2, {1, 2, 3, 4, 5, 6, 7, 8}, {0x0010, 0xFFF0, 0x7FFF}, 0, 0x11, 0x22, 0x0007, 1, 3, {0x0211, 0x03F3, 0x8604}, "a"},
    /* the same with no effect record: the copy and the countdown still happen */
    {0, 0x11, 0x22, 0x0B, 2, 2, 1, 0x0008, 0, 2, {1, 2, 3, 4, 5, 6, 7, 8}, {0x0010, 0xFFF0, 0x7FFF}, 0, 0x11, 0x22, 0x0007, 1, 3, {0, 0, 0}, "a"},
    /* state 0, count 0x8000 is negative, not zero: the pick runs; entry 7, index 0: sums 0x0000 + 0xF2F1, 0x0001 + 0xF4F3, 0x8000 + 0xF6F5 (wraps) */
    {0, 0x11, 0x22, 0xFF, 1, 2, 0, 0x8000, 0, 0, {0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8}, {0x0000, 0x0001, 0x8000}, 0, 0x11, 0x22, 0x7FFF, 1, 3, {0xF2F1, 0xF4F4, 0x76F5}, "a"},
    /* state 0, count 0x0100: nonzero, so no state step; the pick runs; the count borrows across the byte: 0x00FF; entry 4, index 1 */
    {0, 0x11, 0x22, 0x04, 0, 0, 0, 0x0100, 0, 1, {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x11, 0x22}, {0x1234, 0x5678, 0x9ABC}, 0, 0x11, 0x22, 0x00FF, 1, 0, {0xCDDE, 0x3444, 0x9AAA}, "a"},
    /* the u8 row copy's extremes (P-Q1, m7-pointrow1): selector 0 from 0x08 (the bit above the mask set), point slot 10, the last of the eleven named f180 vectors */
    {0, 0x11, 0x22, 0x08, 0, 1, 0, 0x0004, 0, 10, {0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x00, 0x00}, {0x1000, 0x2000, 0x3000}, 0, 0x11, 0x22, 0x0003, 1, 0, {0x1001, 0x2002, 0x3003}, "a"},
    /* selector 7 from 0x07, point slot 11 (past the named vectors) */
    {0, 0x11, 0x22, 0x07, 1, 0, 0, 0x000C, 0, 11, {0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80}, {0x0101, 0x0202, 0x0303}, 0, 0x11, 0x22, 0x000B, 1, 3, {0x2111, 0x4232, 0x6353}, "a"},
    /* selector 0 from 0xF8, point slot 255 (the full unsigned byte, h + 0x978): every sum wraps to 0 */
    {0, 0x11, 0x22, 0xF8, 0, 2, 0, 0xFFFC, 0, 255, {0xFF, 0xFF, 0x01, 0x00, 0x00, 0x80, 0x00, 0x00}, {0x0001, 0xFFFF, 0x8000}, 0, 0x11, 0x22, 0xFFFB, 1, 0, {0x0000, 0x0000, 0x0000}, "a"},
    /* state 1: the HUD-row removal, Fade_start_task(0xE), then the state byte 2 */
    {1, 0x11, 0x22, 0, 0, 0, 0, 0x1234, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 2, 0x11, 0x22, 0x1234, 0, 0, {0, 0, 0}, "eE"},
    /* state 2, Fade_timer == 0: f00 clears bit 0x02, the state byte 3 */
    {2, 0xFF, 0x22, 0, 0, 0, 0, 0x1234, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 3, 0xFD, 0x22, 0x1234, 0, 0, {0, 0, 0}, ""},
    /* state 2, Fade_timer == 0x100: nothing (the test is the whole halfword) */
    {2, 0xFF, 0x22, 0, 0, 0, 0, 0x1234, 0x0100, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 2, 0xFF, 0x22, 0x1234, 0, 0, {0, 0, 0}, ""},
    /* state 3: Fade_start_task(6), then the state byte 4 */
    {3, 0x11, 0x22, 0, 0, 0, 0, 0x1234, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 4, 0x11, 0x22, 0x1234, 0, 0, {0, 0, 0}, "6"},
    /* state 4, Fade_timer == 0: h[8] = 2 */
    {4, 0x11, 0x22, 0, 0, 0, 0, 0x1234, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 4, 0x11, 0x02, 0x1234, 0, 0, {0, 0, 0}, ""},
    /* state 4, Fade_timer == 0x8000: nothing */
    {4, 0x11, 0x22, 0, 0, 0, 0, 0x1234, 0x8000, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 4, 0x11, 0x22, 0x1234, 0, 0, {0, 0, 0}, ""},
    /* state 5: nothing at all, not even the countdown */
    {5, 0x11, 0x22, 0, 0, 0, 0, 0x0008, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0}, 5, 0x11, 0x22, 0x0008, 0, 0, {0, 0, 0}, ""},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st1d_St1d_step_burst_then_fade(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2B54C01Fu;
    static const u8 sts[] = {0, 0, 0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4, 5, 6, 0xFF};
    static const u16 g4Cs[] = {0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0008, 0x000C, 0x0100, 0x0104, 0x0200, 0x7FFC, 0x8000, 0xFFFC, 0xFFFF, 0xFFFD, 0x0010};
    static const u16 d98s[] = {0x0001, 0x0100, 0x8000, 0xFFFF, 0x7F00};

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
        int bad = 0, nev = (int)strlen(l->ev);

        snprintf(name, sizeof name, "row %u", i);
        memset(&in, 0, sizeof in);
        in.st = l->st;
        in.b00 = l->b00;
        in.b08 = l->b08;
        in.g4C = l->g4C;
        in.g52 = l->g52;
        in.d98 = l->d98;
        in.slot = l->slot;
        in.fxslot = l->fxslot;
        in.fxnull = l->fxnull;
        for (j = 0; j < 80; j++)
            in.tab[j] = (u8)(0xC0 + j);
        in.tab[10 * (l->g52 & 7u)] = l->s;
        for (j = 0; j < 8; j++)
            in.tab[10 * (l->g52 & 7u) + 2 + j] = l->bytes[j];
        for (j = 0; j < 6; j++)
            saved[j] = pat_ram[sv_off + j];
        for (j = 0; j < 3; j++)
            wh(pat_ram, sv_off + 2 * j, l->sv[j]);
        FT_CHECK(run_case(name, &in, NULL));
        if (rb(ps1ram, o + 0x0A) != l->want0A || rb(ps1ram, o) != l->want00 || rb(ps1ram, o + 0x08) != l->want08 || rh(ps1ram, o + 0x42C) != l->want4C)
            bad = 1;
        if (got.n != nev)
            bad = 1;
        for (j = 0; bad == 0 && j < (u32)nev; j++) {
            char c = l->ev[j];

            if (c == 'a' && (got.ev[j].kind != K_ALLOC))
                bad = 1;
            if (c == 'e' && (got.ev[j].kind != K_5D6E8 || got.ev[j].arg != o))
                bad = 1;
            if (c == 'E' && (got.ev[j].kind != K_17C30 || got.ev[j].arg != 0xE))
                bad = 1;
            if (c == '6' && (got.ev[j].kind != K_17C30 || got.ev[j].arg != 6))
                bad = 1;
        }
        if (l->picked) {
            for (j = 0; j < 8; j++)
                if (rb(ps1ram, o + 0x418 + j) != l->bytes[j])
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
            fprintf(stderr, "st1d St1d_step_burst_then_fade (%s): by construction: state %02X want %02X, f00 %02X want %02X, f08 %02X want %02X, count %04X want %04X, calls %d want %d\n", name,
                    rb(ps1ram, o + 0x0A), l->want0A, rb(ps1ram, o), l->want00, rb(ps1ram, o + 0x08), l->want08, rh(ps1ram, o + 0x42C), l->want4C, got.n, nev);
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
        in.st = sts[NEXT() % sizeof sts];
        in.g4C = NEXT() % 3u == 0 ? (u16)NEXT() : g4Cs[NEXT() % (sizeof g4Cs / sizeof g4Cs[0])];
        in.g52 = (u8)NEXT();
        in.b00 = (u8)NEXT();
        in.b08 = (u8)NEXT();
        in.d98 = NEXT() % 2u == 0 ? 0 : d98s[NEXT() % (sizeof d98s / sizeof d98s[0])];
        in.slot = (u8)(NEXT() % 3u);
        in.fxslot = (u8)(NEXT() % 3u);
        in.fxnull = NEXT() % 5u == 0;
        for (e = 0; e < 80; e++)
            in.tab[e] = (u8)NEXT();
        for (e = 0; e < 8; e++)
            in.tab[10 * e] = (u8)NEXT(); /* exercise the full byte index, including beyond f180 */
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d St1d_step_burst_then_fade: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
