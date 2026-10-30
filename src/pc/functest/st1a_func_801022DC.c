/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, packet words and constants read from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801022DC(arg0, arg1)` of the st1a overlay (src/ovl/st1a/text.c; the C symbol of the PC build is st1a__func_801022DC): a screen-wide flash. It
 * reads v = D_8012F710[arg1 * 7 + (rand() & 7)] (rows of seven, a random column 0..7: the asm uses the PC's native rand, run for real; the model draws the same value from a second
 * seeding) and does nothing when v is 0. Otherwise it takes two packets from the scratchpad cursor (0x70): a TILE at the cursor (len 3, code 0x60 | 2, rgb = v & 0x7F, x0 = y0 = 0,
 * w = 0x140, h = 0xF0) and 0x28 bytes on a DR_MODE (SetDrawMode(dm, 0, 0, mode)) with mode = ((v >> 7) + 1) << 5 | 0xF, moves the cursor 0x50 on, and links the tile and then the
 * draw-mode packet into the ordering table at +0x74 of the display buffer D_80098934[0]. The model is the asm written out; the whole of ps1ram and the scratchpad must equal the C's
 * afterwards. Model-only controls (each must differ on at least three cases): row stride 8, column mask 0xF, shift 6, no +1, mode low bits 0xE, the draw-mode packet at +0x20, the
 * cursor only 0x28 on, w 0x13F, h 0xEF, len 4, code without |2, |1 for |2, grey mask 0xFF, only r written, the links in the other order, no link of the draw-mode packet, x0 = 1,
 * the tile drawn for v = 0 as well, the table at +0x70. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_801022DC(s32 arg0, s32 arg1);
void psyq_srand(u32 seed);
int psyq_rand(void);

#define TABLE 0x0012F710u /* D_8012F710 */
#define DBPTR 0x00098934u /* D_80098934[0]: the display buffer pointer */
#define DB 0x001F2000u    /* the display buffer fixture */
#define PKOFF 0x001F1000u /* the packet fixture, + 4 * (0..31) */
#define NFLAW 19
#define NCASE 300

static u32 get32(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static void put32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }
static void put16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}

/* tag at p: link to the ordering table word at ot, which then points at p (the length byte stays) */
static void link(u8 *ram, u32 ot, u32 p) {
    put32(ram, p, (get32(ram, p) & ~0x00FFFFFFu) | (get32(ram, ot) & 0x00FFFFFFu));
    put32(ram, ot, (get32(ram, ot) & ~0x00FFFFFFu) | (p & 0x00FFFFFFu));
}

/* the asm written out; flaw 0 = the asm. rseed is the seed that the C's rand started from. */
static void model(u8 *ram, u8 *scr, s32 arg1, u32 rseed, int flaw) {
    u32 cursor, tile, dm, ot, v, mode, grey;
    u32 col;

    psyq_srand(rseed);
    col = (u32)psyq_rand() & (flaw == 2 ? 0xFu : 7u);
    v = ram[TABLE + (u32)arg1 * (flaw == 1 ? 8u : 7u) + col];
    if (v == 0 && flaw != 18) {
        return;
    }
    cursor = get32(scr, 0x70);
    tile = cursor & 0x1FFFFFu;
    dm = (cursor + (flaw == 6 ? 0x20u : 0x28u)) & 0x1FFFFFu;
    ot = get32(ram, DBPTR) + (flaw == 19 ? 0x70u : 0x74u);
    ot &= 0x1FFFFFu;
    mode = (((v >> (flaw == 3 ? 6 : 7)) + (flaw == 4 ? 0u : 1u)) << 5) | (flaw == 5 ? 0xEu : 0xFu);
    grey = v & (flaw == 13 ? 0xFFu : 0x7Fu);

    ram[tile + 3] = (u8)(flaw == 10 ? 4 : 3);
    ram[tile + 4] = (u8)grey;
    if (flaw != 14) {
        ram[tile + 5] = (u8)grey;
        ram[tile + 6] = (u8)grey;
    }
    ram[tile + 7] = (u8)(flaw == 11 ? 0x60 : flaw == 12 ? 0x61 : 0x62);
    put16(ram, tile + 8, flaw == 17 ? 1u : 0u);
    put16(ram, tile + 0xA, 0);
    put16(ram, tile + 0xC, flaw == 7 ? 0x13Fu : 0x140u);
    put16(ram, tile + 0xE, flaw == 8 ? 0xEFu : 0xF0u);
    ram[dm + 3] = 2;
    put32(ram, dm + 4, 0xE1000000u | (mode & 0x9FFu));
    put32(ram, dm + 8, 0);
    if (flaw == 15) {
        link(ram, ot, dm);
        link(ram, ot, tile);
    } else {
        link(ram, ot, tile);
        if (flaw != 16) {
            link(ram, ot, dm);
        }
    }
    put32(scr, 0x70, cursor + (flaw == 9 ? 0x28u : 0x50u));
}

void functest_st1a_func_801022DC(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x1022DCu;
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
        u32 rseed, cursor;
        s32 arg1;

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < 0x80; k += 4) { /* noise over the packet fixture */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, PKOFF + (u32)k, s);
        }
        for (k = 0; k < 0x80; k += 4) { /* and the display buffer */
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, DB + (u32)k, s);
        }
        for (k = 0; k < 40; k++) { /* the table: a third of the entries 0, the rest with and without bit 7 */
            s = s * 1664525u + 1013904223u;
            ps1ram[TABLE + (u32)k] = (s >> 24) % 3u == 0 ? 0 : (u8)(s >> 8);
        }
        s = s * 1664525u + 1013904223u;
        arg1 = (s32)((s >> 16) % 3u);
        rseed = s * 2654435761u + 12345u;
        cursor = PS1_A(ps1ram + PKOFF + 4 * ((s >> 20) & 7u));
        put32(ps1ram, DBPTR, PS1_A(ps1ram + DB));
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = cursor;
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        psyq_srand(rseed);
        st1a__func_801022DC(0x1234, arg1);
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, g_scratch, arg1, rseed, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, g_scratch, arg1, rseed, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                diff[f]++;
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    psyq_srand(0x00AFB97Fu);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
}
