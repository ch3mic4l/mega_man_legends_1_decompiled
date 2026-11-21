/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_player_in_box` of the st1a overlay (src/ovl/st1a/text_8012B97C.c; the C symbol of the PC build is st1a__Stg_player_in_box): a box test of the player's
 * position against the four bytes of a blob (a1). The asm (Stg_player_in_box.s of the matching build's split), step by step:
 *   - v1 = lhu D_800B51C4 [the player's x]; a0 = lbu 0(a1), then a0 = (a0 << 24) >> 24 arithmetic [signed byte b0]; v1 = (v1 << 16) >> 25 arithmetic [= the signed halfword >> 9];
 *     v1 = (v1 - a0) & 0xFFFF; a0 = lbu 2(a1) [b2]; v1 = v1 < a0 (unsigned); when v1 is 0 the result v0 is 0 and the function returns;
 *   - else v0 = lhu D_800B51C8 [the player's z]; v1 = signed byte lbu 1(a1) [b1]; v0 = ((v0 << 16) >> 25) - b1, & 0xFFFF; v1 = lbu 3(a1) [b3]; v0 = v0 < v1 (unsigned).
 * So the result is 1 or 0, nothing is stored (the function is a leaf with no frame), a0 is unused.
 *
 * Expectations. (1) `lits`: literal rows (x, z, the blob -> result) written by hand from the description above. (2) `model()`: the asm above on a register copy; the C's result must equal the model's,
 * and the whole of ps1ram and the scratchpad must be as they were. Model-only controls (each must differ from the asm model on at least three cases): b0 read unsigned, b1 read unsigned, the shift 8
 * instead of 9, the x extent from b3 and the z extent from b2, "<=" for the x test, "<=" for the z test, the z test also when x fails (and-ed with it dropped: the z result alone), the x result alone. */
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

typedef struct { u8 b[4]; } StgBlob4;
s32 st1a__Stg_player_in_box(StgRec *arg0, StgBlob4 *arg1);

#define O_X 0x000B51C4u /* D_800B51C4 */
#define O_Z 0x000B51C8u /* D_800B51C8 */
#define O_BLOB 0x001F0000u
#define O_REC 0x001F0100u

static void bx_wr16(u32 off, u32 v) { ps1ram[off] = (u8)v; ps1ram[off + 1] = (u8)(v >> 8); }

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

/* the asm on a register copy; flaw 0 is the asm, 1.. the model-only controls */
static s32 bx_model(u32 x, u32 z, const u8 *b, unsigned flaw) {
    s32 v0 = 0, v1, a0;

    v1 = (s32)((u32)(x & 0xFFFFu) << 16) >> 25;
    a0 = (s32)((u32)b[0] << 24) >> 24; /* PS1-layout */
    if (flaw == 1)
        a0 = b[0]; /* PS1-layout */
    if (flaw == 3)
        v1 = (s32)((u32)(x & 0xFFFFu) << 16) >> 24;
    v1 = (s32)(((u32)v1 - (u32)a0) & 0xFFFFu);
    a0 = b[flaw == 4 ? 3 : 2];
    v1 = flaw == 5 ? (u32)v1 <= (u32)a0 : (u32)v1 < (u32)a0;
    if (flaw == 8)
        return v1;
    if (v1 || flaw == 7) {
        s32 w;

        v0 = (s32)((u32)(z & 0xFFFFu) << 16) >> (flaw == 3 ? 24 : 25);
        w = (s32)((u32)b[1] << 24) >> 24; /* PS1-layout */
        if (flaw == 2)
            w = b[1]; /* PS1-layout */
        v0 = (s32)(((u32)v0 - (u32)w) & 0xFFFFu);
        w = b[flaw == 4 ? 2 : 3];
        v0 = flaw == 6 ? (u32)v0 <= (u32)w : (u32)v0 < (u32)w;
        if (flaw == 7 && !v1)
            return v0;
    }
    return v0;
}

#define NFLAW 8

typedef struct {
    u32 x, z;
    u8 b[4];
    s32 want;
} Lit;

/* written by hand: the player's cell is the signed halfword >> 9 (x = 0x0400 is cell 2, 0xFE00 is cell -1) */
static const Lit lits[] = {
    {0x0400, 0x0600, {0, 0, 4, 4}, 1},          /* cell (2, 3) in the box from (0, 0) of 4 x 4 */
    {0x0400, 0x0600, {3, 0, 4, 4}, 0},          /* x cell 2 is 2 - 3 = -1 = 0xFFFF: outside */
    {0x0400, 0x0600, {2, 3, 1, 1}, 1},          /* exactly the corner cell */
    {0x0400, 0x0600, {2, 3, 0, 1}, 0},          /* an extent of 0 admits nothing */
    {0xFE00, 0x0000, {0xFF, 0, 1, 1}, 1},       /* cell (-1, 0), corner (-1, 0) */
    {0xFE00, 0x0000, {0xFE, 0, 2, 1}, 1},       /* corner -2, extent 2: -1 - -2 = 1 < 2 */
    {0xFE00, 0x0000, {0xFE, 0, 1, 1}, 0},       /* the same with extent 1 */
    {0x0400, 0x0600, {2, 3, 1, 0}, 0},          /* x passes, z extent 0 */
    {0x0400, 0xFA00, {2, 0xFD, 1, 1}, 1},       /* z cell -3, corner -3 */
    {0x8000, 0x7E00, {0xC0, 0x3F, 1, 1}, 1},    /* x cell -64 (0x8000), z cell 63 */
};

static int bx_run(const char *what, u32 x, u32 z, const u8 *b, s32 want, unsigned seen[NFLAW + 1]) {
    s32 got, w0;
    int ok = 1;
    unsigned f;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    bx_wr16(O_X, x);
    bx_wr16(O_Z, z);
    memcpy(ps1ram + O_BLOB, b, 4);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    w0 = bx_model(x, z, b, 0);
    got = st1a__Stg_player_in_box((StgRec *)(ps1ram + O_REC), (StgBlob4 *)(ps1ram + O_BLOB));
    if (got != w0 || (want >= 0 && got != want)) {
        unsigned c0 = b[0]; /* PS1-layout */
        unsigned c1 = b[1]; /* PS1-layout */
        unsigned c2 = b[2]; /* PS1-layout */
        unsigned c3 = b[3]; /* PS1-layout */

        fprintf(stderr, "st1a Stg_player_in_box(%s) x %04X z %04X b %02X %02X %02X %02X: got %d, model %d, row %d\n", what, x, z, c0, c1, c2, c3, got, w0, want);
        ok = 0;
    }
    if (memcmp(keep_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st1a Stg_player_in_box(%s): a store\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++)
            if (bx_model(x, z, b, f) != w0)
                seen[f]++;
    return ok;
}

void functest_st1a_Stg_player_in_box(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x2545F491u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(bx_run(name, lits[i].x, lits[i].z, lits[i].b, lits[i].want, NULL));
    }
    for (i = 0; i < 6000; i++) {
        u8 b[4];
        u32 x, z;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        x = NEXT() & 0xFFFFu;
        z = NEXT() & 0xFFFFu;
        for (k = 0; k < 4; k++)
            b[k] = (u8)NEXT();
        if (NEXT() & 1u) { /* a box around the player's cell, so that the tests pass often */
            b[0] = (u8)((s32)((u32)(x << 16) >> 25) - (s32)(NEXT() % 4u));
            b[1] = (u8)((s32)((u32)(z << 16) >> 25) - (s32)(NEXT() % 4u));
            b[2] = (u8)(NEXT() % 6u);
            b[3] = (u8)(NEXT() % 6u);
        }
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(bx_run(name, x, z, b, -1, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1a Stg_player_in_box: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
