/* Native regression test of `Table_copy_row8` (src/main/game_8002D004.c): copies row `i` of an 8-byte-row table to a destination that need not
 * be word-aligned, and returns the destination. The overlay callers hand it the table address as they read it from a record: a stored PS1 address. The
 * expectation comes from the asm (two word loads at table + 8 * i and + 8 * i + 4, stored to the stack, copied to the destination byte-aligned with
 * lwl/lwr/swl/swr, the destination returned in v0); the data is synthetic, in `ps1ram`.
 *
 * It fails on the old definition, which took a host `Row8 *` and read it directly: a PS1 address (0x80xxxxxx) used as a host pointer is not in ps1ram. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

u8 *Table_copy_row8(u8 *dst, u32 table, s32 i);

#define TABLE_OFF 0x001F0000u /* a synthetic table in ps1ram */
#define ROWS 5

static void put_word(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

void functest_Table_copy_row8(void) {
    u8 *table = ps1ram + TABLE_OFF;
    u32 table_addr = PS1_A(table); /* what a record stores: the PS1 address (an s32 in the callers) */
    u8 saved[8 * ROWS]; /* PS1-layout: eight bytes per table row */
    u8 buf[24];
    s32 row, skew;

    memcpy(saved, table, sizeof(saved));
    for (row = 0; row < ROWS; row++) {
        put_word(table + 8 * row, 0x11223344u + 0x01010101u * (u32)row); /* PS1-layout: eight-byte rows, word at 0 */
        put_word(table + 8 * row + 4, 0xA1B2C3D4u ^ (0x00010203u * (u32)row)); /* PS1-layout: word at 4 */
    }
    for (row = 0; row < ROWS; row++) {
        for (skew = 0; skew < 4; skew++) { /* every alignment of the destination */
            u8 *dst = buf + 8 + skew;
            u8 *ret;

            memset(buf, 0x5A, sizeof(buf));
            ret = Table_copy_row8(dst, table_addr, row);
            FT_CHECK(ret == dst);
            FT_CHECK(memcmp(dst, table + 8 * row, 8) == 0); /* PS1-layout: the row's eight bytes */
            /* nothing outside the eight destination bytes changed */
            FT_CHECK(buf[7 + skew] == 0x5A && buf[16 + skew] == 0x5A && buf[0] == 0x5A && buf[23] == 0x5A);
        }
    }
    /* Restore the borrowed table from the entry snapshot. */
    memcpy(table, saved, sizeof(saved));
}
