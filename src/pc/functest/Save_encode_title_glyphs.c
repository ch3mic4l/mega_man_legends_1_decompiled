/* Equivalence test of `Save_encode_title_glyphs` (src/main/game_80064060.c, FAKEMATCH(frame-pad)). DATA-OK: synthetic tables and index bytes only.
 * The expectation comes from Save_encode_title_glyphs.s, read instruction by instruction: each index is a `lbu` (0..255, no sign), doubled, and
 * a `lhu` from the halfword table; seven `sh` stores: Save_title_slot_glyph = Save_title_slot_glyphs[Save_selected_slot] (entry n + 1 of Save_title_digit_glyphs), then
 * Save_title_seconds_ones_glyph / FA94 / FA90 / FA8E / FA8A / FA88 = Save_title_digit_glyphs[the bytes Play_time_digit_seconds_ones / _seconds_tens / _minutes_ones / _minutes_tens / _hours_ones / _hours_tens]. The 0x30-byte frame
 * holds nothing. No other byte of either window changes. Random tables and indices (0 and 0xFF forced in some rounds) so a wrong
 * index, table, width or sign reads a different value. */
#include "functest.h"

#include "common.h"
#include "runtime.h"

#include <string.h>

void Save_encode_title_glyphs(void);

#define TAB 0x00098124u  /* Save_title_digit_glyphs; Save_title_slot_glyphs is its entry 1 */
#define IDX 0x00098800u  /* Play_time_digit_hours_tens..Play_time_digit_seconds_ones */
#define SEL 0x00098A04u  /* Save_selected_slot */
#define SRC_LO 0x00098100u
#define SRC_LEN 0x00920u /* the table (up to entry 256), the six digit bytes and Save_selected_slot */
#define DST_LO 0x0008FA70u
#define DST_LEN 0x40u

static u8 saved_src[SRC_LEN], saved_dst[DST_LEN], want_src[SRC_LEN], want_dst[DST_LEN];
static u32 rng_state = 0x67D10u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u16 tab(u32 n) { u16 v; memcpy(&v, ps1ram + TAB + n * 2u, 2); return v; }
static void put(u32 addr, u16 v) { memcpy(want_dst + (addr - DST_LO), &v, 2); }

void functest_Save_encode_title_glyphs(void) {
    static const u32 dst[6] = {0x0008FA96u, 0x0008FA94u, 0x0008FA90u, 0x0008FA8Eu, 0x0008FA8Au, 0x0008FA88u};
    unsigned round, i;

    memcpy(saved_src, ps1ram + SRC_LO, SRC_LEN);
    memcpy(saved_dst, ps1ram + DST_LO, DST_LEN);
    for (round = 0; round < 64; round++) {
        for (i = 0; i < SRC_LEN; i++) ps1ram[SRC_LO + i] = (u8)rng();
        for (i = 0; i < DST_LEN; i++) ps1ram[DST_LO + i] = (u8)rng();
        if (round == 1) { memset(ps1ram + IDX, 0, 6); ps1ram[SEL] = 0; }
        if (round == 2) { memset(ps1ram + IDX, 0xFF, 6); ps1ram[SEL] = 0xFF; }
        memcpy(want_src, ps1ram + SRC_LO, SRC_LEN);
        memcpy(want_dst, ps1ram + DST_LO, DST_LEN);
        put(0x0008FA84u, tab(1u + ps1ram[SEL]));
        for (i = 0; i < 6; i++) put(dst[i], tab(ps1ram[IDX + 5u - i]));
        Save_encode_title_glyphs();
        FT_CHECK(memcmp(ps1ram + DST_LO, want_dst, DST_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + SRC_LO, want_src, SRC_LEN) == 0);
    }
    memcpy(ps1ram + SRC_LO, saved_src, SRC_LEN);
    memcpy(ps1ram + DST_LO, saved_dst, DST_LEN);
}
