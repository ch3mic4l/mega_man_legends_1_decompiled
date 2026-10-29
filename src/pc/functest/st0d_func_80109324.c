/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets, packet constants and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `st0d:func_80109324` (src/ovl/st0d/text_80104C9C.c; the C symbol of the PC build is st0d__func_80109324): the spark packet (164 bytes, family of 5).
 * func_8002D464 is REAL (same-build plain C): it takes the primitive at the cursor (scratchpad 0x70), queues it in D_800BE6D8 at the count D_800988FC, moves the cursor on by 0x28 and
 * returns it; with 0x100 or more queued it returns 0 and the function then writes the words at low RAM 4..0x27. The asm, in order of effect (the stores' order is not observable):
 *   - packet = func_8002D464(); word 1 = color - step * 0x10101 (step = spark byte +5); word 2 = (u16)spark halfword +0xA | (spark halfword +0xC, signed) << 16;
 *   - word 3 = 0x3D480040, word 4 = spark halfword +0xE (signed), word 5 = 0x4E005F, word 6 = spark halfword +8 (unsigned), word 7 = 0x1F40, word 8 = 8, word 9 = 0x1F5F; word 0 untouched.
 * Expectation: `expect()` applies this to an image of the touched RAM (low RAM words 0..9, the primitive, the cursor, the count, the queue and the spark) by construction. The C's whole image
 * afterwards must equal it. Model-only controls (each must differ from the asm model on at least three cases): halfword +0xE unsigned, +8 signed, +0xC read from +0xE (an unsigned read of it is no control: the shift by 16 drops the sign bits), +0xA signed, the step
 * factor 0x10100 / 0x10001, color + step, the constants of words 3, 5, 7, 8, 9 swapped or off by one, word 0 written, words 4 and 6 swapped, the packet not queued. */
#include "functest.h"

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stgpos.h"

#include <string.h>

void st0d__func_80109324(StgPos *h, s32 color);

#define COUNT 0x000988FCu /* D_800988FC */
#define LIST 0x000BE6D8u  /* D_800BE6D8 */
#define CURSOR_PS1 SCRATCHPAD(0x70)
#define PRIM_OFF 0x001F1000u /* the primitive: a synthetic offset in ps1ram */
#define SPK_OFF 0x001F0000u
#define LOW_SZ 0x28u
#define LIST_SZ 0x400u
#define NMUT 16

typedef struct {
    u8 low[LOW_SZ];
    u8 prim[LOW_SZ];
    u8 cursor[4];
    u8 count[4];
    u8 list[LIST_SZ];
    u8 spk[0x10];
} Img;

static u32 rng_state = 0x3C9D5127u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void get_img(Img *g) {
    memcpy(g->low, ps1ram, LOW_SZ);
    memcpy(g->prim, ps1ram + PRIM_OFF, LOW_SZ);
    memcpy(g->cursor, MEMMAP_PTR(CURSOR_PS1), 4);
    memcpy(g->count, ps1ram + COUNT, 4);
    memcpy(g->list, ps1ram + LIST, LIST_SZ);
    memcpy(g->spk, ps1ram + SPK_OFF, 0x10);
}

static void put_img(const Img *g) {
    memcpy(ps1ram, g->low, LOW_SZ);
    memcpy(ps1ram + PRIM_OFF, g->prim, LOW_SZ);
    memcpy(MEMMAP_PTR(CURSOR_PS1), g->cursor, 4);
    memcpy(ps1ram + COUNT, g->count, 4);
    memcpy(ps1ram + LIST, g->list, LIST_SZ);
    memcpy(ps1ram + SPK_OFF, g->spk, 0x10);
}

static u32 ld32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static void st32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static s32 ldh(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}
static u32 ldhu(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}

/* the asm on an image; `mut` != 0 is a hand mutant of it */
static void expect(Img *g, int mut, s32 color) {
    u32 n = ld32(g->count), cur = ld32(g->cursor);
    u8 *pk;
    u32 step = g->spk[5];

    if (n < 0x100u) {
        if (mut != 15)
            st32(g->list + 4 * n, cur);
        st32(g->count, n + 1);
        st32(g->cursor, cur + 0x28);
        pk = g->prim; /* the cursor always points at the synthetic primitive */
    } else {
        pk = g->low;
    }
    if (mut == 11)
        st32(pk, 0xFFFFFFFFu);
    st32(pk + 4, mut == 5 ? (u32)color - step * 0x10100u : mut == 6 ? (u32)color - step * 0x10001u : mut == 7 ? (u32)color + step : (u32)color - step * 0x10101u); /* PS1-layout */
    st32(pk + 8, (mut == 4 ? (u32)ldh(g->spk + 0xA) : ldhu(g->spk + 0xA)) | (((u32)ldh(g->spk + (mut == 3 ? 0xE : 0xC))) << 16)); /* PS1-layout */
    st32(pk + 0xC, mut == 8 ? 0x3D480000u : 0x3D480040u); /* PS1-layout */
    st32(pk + 0x10, mut == 1 ? ldhu(g->spk + 0xE) : mut == 14 ? ldhu(g->spk + 8) : (u32)ldh(g->spk + 0xE)); /* PS1-layout */
    st32(pk + 0x14, mut == 9 ? 0x4E0000u : 0x4E005Fu); /* PS1-layout */
    st32(pk + 0x18, mut == 2 ? (u32)ldh(g->spk + 8) : mut == 14 ? (u32)ldh(g->spk + 0xE) : ldhu(g->spk + 8)); /* PS1-layout */
    st32(pk + 0x1C, mut == 10 ? 0x1F5Fu : 0x1F40u); /* PS1-layout */
    st32(pk + 0x20, mut == 12 ? 7u : 8u); /* PS1-layout */
    st32(pk + 0x24, mut == 13 ? 0x1F40u : 0x1F5Fu); /* PS1-layout */
}

void functest_st0d_func_80109324(void) {
    static const u32 counts[] = {0, 1, 0x7F, 0xFF, 0x100, 0x101, 0xFFFFFFFFu};
    Img keep, in, want, got, mutimg;
    int killed[NMUT] = {0}, i, m, n = 0, q;

    get_img(&keep);
    for (i = 0; i < (int)(sizeof(counts) / sizeof(counts[0])); i++) {
        for (m = 0; m < 24; m++, n++) {
            u32 cnt = counts[i];
            s32 color = m < 4 ? (s32[]){0, -1, 0x7FFFFFFF, (s32)SIGN_BIT}[m] : (s32)rng();
            u32 cursor = PS1_A(ps1ram + PRIM_OFF);
            u8 spk[0x10];
            int k;

            for (k = 0; k < 0x10; k++)
                spk[k] = (u8)rng();
            if (m < 6) { /* boundary halfwords: the sign bit and zero */
                static const u16 hv[] = {0x0000, 0x8000, 0x7FFF, 0xFFFF, 0x0001, 0x8001};

                memcpy(spk + 8, &hv[m], 2);
                memcpy(spk + 0xA, &hv[(m + 1) % 6], 2);
                memcpy(spk + 0xC, &hv[(m + 2) % 6], 2);
                memcpy(spk + 0xE, &hv[(m + 3) % 6], 2);
                spk[5] = (u8)(m == 0 ? 0 : m == 1 ? 0xFF : rng());
            }
            memset(ps1ram, 0x11, LOW_SZ);
            memset(ps1ram + PRIM_OFF, 0x22, LOW_SZ);
            memset(ps1ram + LIST, 0x33, LIST_SZ);
            memcpy(MEMMAP_PTR(CURSOR_PS1), &cursor, 4);
            memcpy(ps1ram + COUNT, &cnt, 4);
            memcpy(ps1ram + SPK_OFF, spk, 0x10);
            get_img(&in);

            want = in;
            expect(&want, 0, color);
            st0d__func_80109324((StgPos *)(ps1ram + SPK_OFF), color);
            get_img(&got);
            FT_CHECK(memcmp(&got, &want, sizeof(Img)) == 0);

            for (q = 1; q < NMUT; q++) {
                mutimg = in;
                expect(&mutimg, q, color);
                if (memcmp(&mutimg, &want, sizeof(Img)) != 0)
                    killed[q]++;
            }
        }
    }
    for (q = 1; q < NMUT; q++)
        FT_CHECK(killed[q] >= 3);
    put_img(&keep);
}
