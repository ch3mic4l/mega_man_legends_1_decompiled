/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St0e_step_hit_swing_decay` of the st0e overlay (src/ovl/st0e/text_8010148C.c; the C symbol of the PC build is st0e__St0e_step_hit_swing_decay): steps a stage object's heading.
 * The asm (St0e_step_hit_swing_decay.s of the matching build's split, 300 bytes; no calls), on the record R (all halfword loads are lh, signed, unless noted):
 *   - gate: if byte R+0x0A == 0 { if R+0x54 != 0 goto tail } else { if |R+0x5C - R+0x54| < 0x801 goto tail }
 *   - toggle: byte R+0xFA ^= 1; d = R+0x4C - R+0xF4 (halfwords); if |d| < 3 { R+0x54 = 0 (halfword); R+0x09 = 0 (byte); return } else R+0xF4 = R+0x4C (halfword);
 *   - tail: if byte (R+0xCC)+0x2E (the byte just toggled, R+0xFA) != 0 { R+0x4C = R+0x4C - 1 } else { R+0x4C = R+0x4C + 1 } (lhu, halfword store); R+0x5C = R+0x54 (halfword);
 *     R+0x54 = (R+0x54 - R+0x4C) & 0xFFF (lhu loads, halfword store).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram: the whole of ps1ram after the C must equal the model's. (2) By construction (independent of the model): literal rows.
 * Model-only controls (each must differ from the asm model on at least three cases): the gate 0x801 -> 0x800, the gate on state 0 inverted, the |d| limit 3 -> 4, no toggle, a toggle that sets instead of flips, the tail's sign flipped, the mask 0xFFF -> 0xFFFF, f5C taken after f54 is rewritten, f4F4 not updated, abs omitted on the toggle's difference, f09 left alone on the exit. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0e__St0e_step_hit_swing_decay(StgRec *arg0);

#define REC 0x001F2000u /* the record (a synthetic offset in ps1ram) */
#define NFLAW 11

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];

static u32 g16(const u8 *im, u32 off) { u16 v; memcpy(&v, im + REC + off, 2); return v; }
static s32 gs16(const u8 *im, u32 off) { return (s16)g16(im, off); }
static void p16(u8 *im, u32 off, u32 v) { u16 h = (u16)v; memcpy(im + REC + off, &h, 2); }

typedef struct {
    u8 state, f09, fa;
    s16 f4c, f54, f5c, ff4;
} In;

static void setup(u8 *im, const In *in) {
    im[REC + 0x0A] = in->state;
    im[REC + 0x09] = in->f09;
    im[REC + 0xFA] = in->fa;
    p16(im, 0x4C, (u16)in->f4c);
    p16(im, 0x54, (u16)in->f54);
    p16(im, 0x5C, (u16)in->f5c);
    p16(im, 0xF4, (u16)in->ff4);
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, unsigned flaw) {
    s32 d;
    int go = 0, early = 0;
    u32 v;
    u32 limit = flaw == 3 ? 4u : 3u;

    if (im[REC + 0x0A] == 0) {
        go = flaw == 2 ? gs16(im, 0x54) == 0 : gs16(im, 0x54) != 0;
        go = !go;
    } else {
        d = gs16(im, 0x5C) - gs16(im, 0x54);
        if (d < 0)
            d = -d;
        go = d >= (flaw == 1 ? 0x800 : 0x801);
    }
    if (go) {
        if (flaw == 5)
            im[REC + 0xFA] = 1;
        else if (flaw != 4)
            im[REC + 0xFA] ^= 1;
        d = gs16(im, 0x4C) - gs16(im, 0xF4);
        if (d < 0 && flaw != 10)
            d = -d;
        if (d < (s32)limit) {
            p16(im, 0x54, 0);
            if (flaw != 11)
                im[REC + 0x09] = 0;
            early = 1;
        } else if (flaw != 9) {
            p16(im, 0xF4, g16(im, 0x4C));
        }
    }
    if (early)
        return;
    v = g16(im, 0x4C);
    if (im[REC + 0xFA] != 0)
        v = v - (flaw == 6 ? (u32)-1 : 1u);
    else
        v = v + (flaw == 6 ? (u32)-1 : 1u);
    p16(im, 0x4C, v);
    if (flaw == 8) {
        p16(im, 0x54, (g16(im, 0x54) - g16(im, 0x4C)) & 0xFFF);
        p16(im, 0x5C, g16(im, 0x54));
    } else {
        p16(im, 0x5C, g16(im, 0x54));
        p16(im, 0x54, (g16(im, 0x54) - g16(im, 0x4C)) & (flaw == 7 ? 0xFFFFu : 0xFFFu));
    }
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    setup(ps1ram, in);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, 0);

    st0e__St0e_step_hit_swing_decay((StgRec *)(ps1ram + REC));

    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st0e St0e_step_hit_swing_decay (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

/* by construction, from the description above: [state f09 fa f4c f54 f5c ff4] -> [f4c f54 f5c ff4 f09 fa] */
typedef struct {
    In in;
    s16 f4c, f54, f5c, ff4;
    u8 f09, fa;
} Lit;

static const Lit lits[] = {
    /* state 0, f54 == 0: toggle fa to 1; |100-100| < 3: f54 = 0, f09 = 0, nothing else */
    {{0, 7, 0, 100, 0, 55, 100}, 100, 0, 55, 100, 0, 1},
    /* state 0, f54 != 0: no toggle, fa 0: f4c = 101, f5c = 9, f54 = (5 - 101) & 0xFFF = 0xFA0 */
    {{0, 7, 0, 100, 5, 55, 100}, 101, 0xFA0, 5, 100, 7, 0},
    /* state 1, |f5c - f54| = 0x800: no toggle, fa 1: f4c = 99, f5c = 0, f54 = (0 - 99) & 0xFFF = 0xF9D */
    {{1, 7, 1, 100, 0, 0x800, 100}, 99, 0xF9D, 0, 100, 7, 1},
    /* state 1, |f5c - f54| = 0x801, |f4c - ff4| = 3: toggle fa to 0, ff4 = f4c, f4c = 201 */
    {{1, 7, 1, 200, 0, 0x801, 197}, 201, 0xF37, 0, 200, 7, 0},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st0e_St0e_step_hit_swing_decay(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x1B3F6A21u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        const Lit *l = &lits[i];

        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        setup(ps1ram, &l->in);
        st0e__St0e_step_hit_swing_decay((StgRec *)(ps1ram + REC));
        FT_CHECK(gs16(ps1ram, 0x4C) == l->f4c && gs16(ps1ram, 0x54) == l->f54 && gs16(ps1ram, 0x5C) == l->f5c && gs16(ps1ram, 0xF4) == l->ff4
                 && ps1ram[REC + 0x09] == l->f09 && ps1ram[REC + 0xFA] == l->fa);
    }
    for (i = 0; i < 6000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
        in.state = NEXT() % 2u;
        in.f09 = (u8)NEXT();
        in.fa = NEXT() % 2u ? (u8)NEXT() : (u8)(NEXT() % 2u);
        in.f4c = (s16)NEXT();
        in.f54 = NEXT() % 4u == 0 ? 0 : (NEXT() % 2u ? (s16)NEXT() : (s16)(NEXT() % 0x1000u));
        in.f5c = NEXT() % 3u == 0 ? (s16)(in.f54 + 0x7FF + NEXT() % 4u) : (s16)NEXT();
        in.ff4 = NEXT() % 2u ? (s16)(in.f4c + (s32)(NEXT() % 9u) - 4) : (s16)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0e St0e_step_hit_swing_decay: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
