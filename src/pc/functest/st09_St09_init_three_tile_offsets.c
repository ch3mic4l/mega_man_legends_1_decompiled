/* DATA-OK: synthetic bytes only. PS1-layout record and IDX images.
 * m7-d16sweep4 r1: st09 St09_init_three_tile_offsets (MATCHING), the three-entry setup whose last record store is the
 * STG_SET_BYTE_QUAD clear of f08, f09, state and f0B. ASM: for i = 0..2: halfword +0xC + 2i := Map_cell_tile(&St09_three_tile_positions[i])
 * (an 8-byte StgPos each), halfword +0x14 + 2i := 0x80, byte +5 + i := i << 6, and the IDX record of that tile (12 bytes
 * at 0x8015C000) gets halfword +2 := 0xFE80; then the word +8 := 0 and byte +4 += 1.
 * The test runs it with Map_cell_tile through its hook (ft_hook_Map_cell_tile: the case's tiles; the three position
 * arguments 8 bytes apart; a fourth call fails the test and gets tile g_tiles[0], so a call-count regression never reads past the
 * fixtures nor indexes the IDX window out of range) and compares the record's bytes +0..+0x3F and the IDX window byte by byte with a model.
 * Negative controls: a model that clears only f08/f09 (two fields), one that spills the clear into +0xC, and one that
 * skips the IDX store must each differ from the image the C produced. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st09__St09_init_three_tile_offsets(StgRec *);

#define REC 0x140000u
#define RWIN 0x40u
#define IDX 0x15C000u /* STAGE_IDX 0x8015C000 */
#define IWIN 0x300u   /* 64 records of 12 bytes */

static u16 g_tiles[3];
static unsigned g_calls;
static s16 *g_first;

static s32 cell_hook(s16 *p) {
    if (g_calls >= 3) { /* a call past the three fixtures: fail and return an in-range tile, never read past g_tiles */
        functest_check(0, "st09 St09_init_three_tile_offsets: more than 3 Map_cell_tile calls", __FILE__, __LINE__);
        g_calls++;
        return g_tiles[0];
    }
    if (g_calls == 0) {
        g_first = p;
    } else {
        FT_CHECK((u8 *)p == (u8 *)g_first + 8 * g_calls); /* PS1-layout */
    }
    return g_tiles[g_calls++];
}

static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* flaw 0: the asm; 1: the clear covers f08/f09 only; 2: the clear spills into +0xC; 3: no IDX store */
static void model(u8 *rec, u8 *idx, int flaw) {
    unsigned i;

    for (i = 0; i < 3; i++) {
        put16(rec + 0xC + 2 * i, g_tiles[i]); /* PS1-layout */
        put16(rec + 0x14 + 2 * i, 0x80); /* PS1-layout */
        rec[5 + i] = (u8)(i << 6);
        if (flaw != 3) {
            put16(idx + 12u * g_tiles[i] + 2, 0xFE80);
        }
    }
    rec[8] = 0; /* PS1-layout */
    rec[9] = 0; /* PS1-layout */
    if (flaw != 1) {
        rec[0xA] = 0; /* PS1-layout */
        rec[0xB] = 0; /* PS1-layout */
    }
    if (flaw == 2) {
        rec[0xC] = 0; /* PS1-layout */
    }
    rec[4]++; /* PS1-layout */
}

void functest_st09_St09_init_three_tile_offsets(void) {
    static u8 save_r[RWIN], save_i[IWIN], er[RWIN], ei[IWIN], fr[RWIN], fi[IWIN];
    FtCell *old = ft_hook_Map_cell_tile;
    unsigned seed, i;
    int flaw;

    memcpy(save_r, ps1ram + REC, RWIN);
    memcpy(save_i, ps1ram + IDX, IWIN);
    ft_hook_Map_cell_tile = cell_hook;
    for (seed = 0; seed < 64; seed++) {
        for (i = 0; i < RWIN; i++) {
            ps1ram[REC + i] = (u8)(i * 41 + seed * 7 + 3) | 0x10; /* every byte non-zero */
        }
        for (i = 0; i < IWIN; i++) {
            ps1ram[IDX + i] = (u8)(i * 13 + seed);
        }
        g_tiles[0] = (u16)(1 + seed % 60);
        g_tiles[1] = (u16)(1 + (seed * 7 + 3) % 63);
        g_tiles[2] = (u16)(seed & 1 ? g_tiles[0] : 1 + (seed * 5 + 9) % 63); /* a repeated tile on odd seeds */
        memcpy(er, ps1ram + REC, RWIN);
        memcpy(ei, ps1ram + IDX, IWIN);
        model(er, ei, 0);
        g_calls = 0;
        st09__St09_init_three_tile_offsets((StgRec *)(ps1ram + REC));
        FT_CHECK(g_calls == 3);
        FT_CHECK(memcmp(ps1ram + REC, er, RWIN) == 0);
        FT_CHECK(memcmp(ps1ram + IDX, ei, IWIN) == 0);
        for (flaw = 1; flaw <= 3; flaw++) { /* the controls: each flawed model differs from the image */
            memcpy(fr, ps1ram + REC, RWIN);
            memcpy(fi, ps1ram + IDX, IWIN);
            for (i = 0; i < RWIN; i++) {
                fr[i] = (u8)(i * 41 + seed * 7 + 3) | 0x10;
            }
            for (i = 0; i < IWIN; i++) {
                fi[i] = (u8)(i * 13 + seed);
            }
            model(fr, fi, flaw);
            FT_CHECK(memcmp(ps1ram + REC, fr, RWIN) != 0 || memcmp(ps1ram + IDX, fi, IWIN) != 0);
        }
    }
    ft_hook_Map_cell_tile = old;
    memcpy(ps1ram + REC, save_r, RWIN);
    memcpy(ps1ram + IDX, save_i, IWIN);
}
