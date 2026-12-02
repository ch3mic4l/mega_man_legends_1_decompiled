/* Equivalence test of the FUNCTIONAL `Game_reset_start_work` (src/main/game_80064060.c): resets the start state of Game_work and chooses the mode byte at
 * D_800C3570. Boot rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Game_reset_start_work.s of the matching build's split), with Game_work at G =
 * D_800C1B10 (offsets from G below):
 *
 *   - stores, in this order: halfword 0x80 at +0x60; byte -1 at +0x79 and at +0x7A; byte 1 at +0x5A; (then the signed byte at +0x82 is loaded, after
 *     those stores and before the next ones: none of the stored places is +0x82); word 0 at +0x0C; words 0 at +0x1C, +0x20, ... +0x3C (nine words); halfwords 0
 *     at +0x40, +0x42, ... +0x4A (six); word 0 at +0x4C; byte 0 at +0x78, +0x7B, +0x7C, +0x7D; halfword 0 at +0x62; word 0 at +0x64. +0x50 (the stage
 *     halfword) is not written;
 *   - the mode: the loaded byte is tested with 0x80 (its sign): set: mode 0xFF; clear: the stage, an UNSIGNED halfword at +0x50, nonzero: mode 2, zero: 0xFF;
 *   - then D_800C3570 (a byte) = mode, and the byte at Stage_request + 0x15 = 1. The stage and the byte at +0x82 are read after the stores above but
 *     no store touches them, so they are the caller's values.
 *
 * Two independent expectations per case: (1) by construction: the zeroed ranges of the record and the four constants, as lists (+0x0C word, +0x1C..+0x4F, +0x62..+0x67,
 * the bytes +0x78 and +0x7B..+0x7D), and the mode from "flag byte negative, or stage zero, gives 0xFF, else 2"; (2) `asm_model()`, the asm's stores in the asm's
 * order on a shadow image. Neither calls the C. Synthetic data in `ps1ram`: the whole 0x210 bytes of Game_work random, margins before and after it,
 * Stage_request's neighbourhood and D_800C3570's random; every byte must be as predicted. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Game_reset_start_work(void);

#define GW 0x000C1B10u /* Game_work */
#define GW_LEN 0x210u
#define REC 0x000C3558u /* Stage_request */
#define MODE 0x000C3570u /* D_800C3570 */
#define MARGIN 0x40u
#define O_STAGE 0x50u
#define O_FLAGS 0x82u

typedef struct {
    u32 lo, len;
} Win;

static const Win W[2] = {
    {GW - MARGIN, GW_LEN + 2u * MARGIN},
    {REC - MARGIN, 0xC0u},
};
#define WMAX 0x300u
static u8 before[2][WMAX], want_c[2][WMAX], want_m[2][WMAX];

static u32 rng_state = 0x664BCu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u8 *at(u8 img[2][WMAX], u32 off) {
    u32 w;

    for (w = 0; w < 2; w++)
        if (off >= W[w].lo && off < W[w].lo + W[w].len)
            return img[w] + (off - W[w].lo);
    return NULL;
}

static void st8(u8 img[2][WMAX], u32 off, u8 v) {
    u8 *p = at(img, off);

    FT_CHECK(p != NULL);
    if (p)
        *p = v;
}

static void st16(u8 img[2][WMAX], u32 off, u16 v) {
    st8(img, off, (u8)v);
    st8(img, off + 1, (u8)(v >> 8));
}

static void st32(u8 img[2][WMAX], u32 off, u32 v) {
    st16(img, off, (u16)v);
    st16(img, off + 2, (u16)(v >> 16));
}

/* the asm's stores, in its order */
static void asm_model(u8 img[2][WMAX]) {
    u32 v0, i;
    s32 flag = (s8)*at(img, GW + O_FLAGS);
    u32 stage = (u32)*at(img, GW + O_STAGE) | ((u32)*at(img, GW + O_STAGE + 1) << 8);

    st16(img, GW + 0x60, 0x80);
    st8(img, GW + 0x79, 0xFF);
    st8(img, GW + 0x7A, 0xFF);
    st8(img, GW + 0x5A, 1);
    st32(img, GW + 0x0C, 0);
    for (i = 0x1C; i <= 0x3C; i += 4)
        st32(img, GW + i, 0);
    for (i = 0x40; i <= 0x4A; i += 2)
        st16(img, GW + i, 0);
    st32(img, GW + 0x4C, 0);
    st8(img, GW + 0x78, 0);
    st8(img, GW + 0x7B, 0);
    st8(img, GW + 0x7C, 0);
    st8(img, GW + 0x7D, 0);
    st16(img, GW + 0x62, 0);
    st32(img, GW + 0x64, 0);
    v0 = (u32)flag & 0x80u;
    if (v0 != 0)
        v0 = 0xFF;
    else if (stage != 0)
        v0 = 2;
    else
        v0 = 0xFF;
    st8(img, MODE, (u8)v0);
    st8(img, REC + 0x15, 1);
}

/* by construction */
static void by_construction(u8 img[2][WMAX]) {
    u32 i, mode;
    u8 flags = *at(img, GW + O_FLAGS);
    u16 stage = (u16)(*at(img, GW + O_STAGE) | (*at(img, GW + O_STAGE + 1) << 8));
    u8 *g = at(img, GW);

    /* PS1-layout: Game_work bytes +0x0C..0x0F, +0x1C..0x4F, +0x62..0x67 and +0x78..0x7D. */
    memset(g + 0x0C, 0, 4);
    memset(g + 0x1C, 0, 0x34); /* 0x1C .. 0x4F: nine words, six halfwords, one word */
    memset(g + 0x62, 0, 6);
    g[0x78] = 0;
    for (i = 0x7B; i <= 0x7D; i++)
        g[i] = 0;
    /* PS1-layout: Game_work bytes +0x60, +0x61, +0x79, +0x7A and +0x5A. */
    g[0x60] = 0x80;
    g[0x61] = 0;
    g[0x79] = 0xFF;
    g[0x7A] = 0xFF;
    g[0x5A] = 1;
    mode = ((flags & 0x80) != 0 || stage == 0) ? 0xFF : 2;
    *at(img, MODE) = (u8)mode;
    *at(img, REC + 0x15) = 1;
}

static int ncalls, nmode2, nmodeff_flag, nmodeff_stage;

static void run_case(u8 flags, u16 stage) {
    u32 w, i;
    int ok = 1;

    for (w = 0; w < 2; w++)
        for (i = 0; i < W[w].len; i++)
            before[w][i] = (u8)rng();
    *at(before, GW + O_FLAGS) = flags;
    *at(before, GW + O_STAGE) = (u8)stage;
    *at(before, GW + O_STAGE + 1) = (u8)(stage >> 8);
    memcpy(want_c, before, sizeof(before));
    memcpy(want_m, before, sizeof(before));
    by_construction(want_c);
    asm_model(want_m);
    for (w = 0; w < 2; w++)
        FT_CHECK(memcmp(want_c[w], want_m[w], W[w].len) == 0);

    for (w = 0; w < 2; w++)
        memcpy(ps1ram + W[w].lo, before[w], W[w].len);
    Game_reset_start_work();
    ncalls++;
    if (*at(want_c, MODE) == 2)
        nmode2++;
    else if (flags & 0x80)
        nmodeff_flag++;
    else
        nmodeff_stage++;
    for (w = 0; w < 2; w++)
        if (memcmp(ps1ram + W[w].lo, want_c[w], W[w].len) != 0)
            ok = 0;
    if (!ok)
        fprintf(stderr, "Game_reset_start_work: flags 0x%02X stage 0x%04X: memory differs\n", flags, stage);
    FT_CHECK(ok);
}

void functest_Game_reset_start_work(void) {
    static const u8 FL[] = {0x00, 0x80, 0x7F, 0xFF, 0x01, 0x40, 0x81, 0xFE, 0x02, 0x20};
    static const u16 ST[] = {0, 1, 2, 0x100, 0x8000, 0xFFFF, 0x00FF, 0x0101, 0x7FFF};
    u32 a, b, i;

    ncalls = nmode2 = nmodeff_flag = nmodeff_stage = 0;
    for (a = 0; a < sizeof(FL); a++)
        for (b = 0; b < sizeof(ST) / sizeof(ST[0]); b++)
            run_case(FL[a], ST[b]);
    /* every flag byte against stage 0 and stage 1, and every bit of the stage word alone */
    for (a = 0; a < 256; a++) {
        run_case((u8)a, 0);
        run_case((u8)a, 1);
    }
    for (b = 0; b < 16; b++) {
        run_case(0, (u16)(1u << b));
        run_case(0x7F, (u16)(1u << b));
    }
    for (i = 0; i < 3000; i++) {
        u32 r = rng();

        run_case((u8)(r >> 16), (r & 3) == 0 ? 0 : (u16)r);
    }
    FT_CHECK(ncalls > 3000);
    FT_CHECK(nmode2 > 500);
    FT_CHECK(nmodeff_flag > 500);
    FT_CHECK(nmodeff_stage > 50);
}
