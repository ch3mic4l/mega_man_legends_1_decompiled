/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, packet words and fixture addresses read from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80129714(rec)` of the st1a overlay (src/ovl/st1a/text_80127AE4.c; the C symbol of the PC build is st1a__func_80129714), a filler of nine
 * primitive packets. Each of the nine rounds i = 0..8 takes the next primitive from the real `func_8002D464` (cursor at scratchpad 0x70, count at 0x988FC, queue at 0xBE6D8: not doubled; its
 * effect on the count, the queue and the cursor is part of the expectation, so nine packets at consecutive 0x28-byte steps) and fills its words 1..9 (word 0 is left alone):
 * [1] = 0x2E202020, [2] = (u16)(i * 50 - 200) | u16 at rec+0x1E << 16, [3] = 0x3D480040, [4] = 0x200 (the asm leaves the upper halfword of that stack word unwritten: the C stores 0, so
 * the model has 0), [5] = 0x2E005F, [6] = 0x40, [7] = 0x1F40, [8] = 0, [9] = 0x1F5F. The expectation is that model over the fixtures; the whole of ps1ram (so a store anywhere else is
 * seen) and the scratchpad are compared. Model-only controls (each must differ from the asm model on at least three cases): the x step 49, the x base -199, y dropped, the halves of
 * [2] swapped, x sign-extended, [4] = 0x100, each of the constants [1] [3] [5] [6] [7] [8] [9] changed, only eight rounds, ten rounds, word 0 also written, word 10 also written. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_80129714(void *rec);

#define COUNT 0x000988FCu
#define LIST 0x000BE6D8u
#define REC 0x001F0000u   /* the record: f1E at +0x1E */
#define PKOFF 0x001F1000u /* the first packet fixture, + 4 * (0..63) */
#define NFLAW 17
#define NCASE 300

static u32 get32(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static void put32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }

/* the asm written out around the allocator's bookkeeping; flaw 0 = the asm */
static void model(u8 *ram, u8 *scr, int flaw) {
    u32 y = (u16)((u32)ram[REC + 0x1E] | (u32)ram[REC + 0x1F] << 8);
    u32 cursor = get32(scr, 0x70), count = get32(ram, COUNT);
    int rounds = flaw == 13 ? 8 : flaw == 14 ? 10 : 9;
    int i;

    for (i = 0; i < rounds; i++) {
        u32 p = (cursor & 0x1FFFFFu) + 0x28u * (u32)i; /* a PS1 address in ps1ram: its offset */
        s32 x = i * (flaw == 1 ? 49 : 50) - (flaw == 2 ? 199 : 200);
        u32 w2 = (flaw == 5 ? (u32)x : (u32)(u16)x) | (flaw == 3 ? 0u : y << 16);

        if (flaw == 4) {
            w2 = (y & 0xFFFFu) | ((u32)(u16)x << 16);
        }
        put32(ram, LIST + 4 * (count + (u32)i), cursor + 0x28u * (u32)i);
        put32(ram, p + 4, flaw == 7 ? 0x2E202021u : 0x2E202020u);
        put32(ram, p + 8, w2);
        put32(ram, p + 12, flaw == 8 ? 0x3D480041u : 0x3D480040u);
        put32(ram, p + 16, flaw == 6 ? 0x100u : 0x200u);
        put32(ram, p + 20, flaw == 9 ? 0x2E005Eu : 0x2E005Fu);
        put32(ram, p + 24, flaw == 10 ? 0x41u : 0x40u);
        put32(ram, p + 28, flaw == 11 ? 0x1F41u : 0x1F40u);
        put32(ram, p + 32, flaw == 12 ? 1u : 0u);
        put32(ram, p + 36, flaw == 15 ? 0x1F5Eu : 0x1F5Fu);
        if (flaw == 16) {
            put32(ram, p, 0);
        }
        if (flaw == 17) {
            put32(ram, p + 40, 0x55AA55AAu);
        }
    }
    put32(ram, COUNT, count + 9u);
    put32(scr, 0x70, cursor + 0x28u * 9u);
}

void functest_st1a_func_80129714(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x129714u;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        static const u16 ys[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
        u32 pkoff, cursor;

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < 0x400; k += 4) { /* noise over the queue */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, LIST + (u32)k, s);
        }
        for (k = 0; k < 0x200; k += 4) { /* and the packet fixtures */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, PKOFF + (u32)k, s);
        }
        for (k = 0; k < 0x40; k += 4) { /* and the record */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, REC + (u32)k, s);
        }
        s = s * 1664525u + 1013904223u;
        if (c < 5) {
            ps1ram[REC + 0x1E] = (u8)ys[c];
            ps1ram[REC + 0x1F] = (u8)(ys[c] >> 8);
        }
        pkoff = PKOFF + 4 * ((s >> 20) & 0x1Fu);
        cursor = PS1_A(ps1ram + pkoff);
        put32(ps1ram, COUNT, c == 0 ? 0u : c == 1 ? 0xF7u : (s >> 8) % 0xF8u); /* count + 9 stays within the queue's 0x100 */
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = cursor;
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        st1a__func_80129714(ps1ram + REC);
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, g_scratch, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, g_scratch, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                diff[f]++;
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
}
