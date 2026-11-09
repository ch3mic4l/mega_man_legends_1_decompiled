/* Native regression test of `func_8002DDA0` (src/main/game_8002D004.c, FUNCTIONAL): copies words 1..3 of row `i` of a 16-byte-row table to a destination that
 * need not be word-aligned, and returns the destination. The expectation comes from the asm: the row is table + i * 16 (signed index, `sll 4; addu`), the words at
 * +4, +8 and +0xC are all loaded and stored to a stack temporary before the first destination byte is written (so a destination overlapping the row still gets the
 * old bytes), then the twelve bytes go out with lwl/lwr/swl/swr; word 0 of the row is never read, and the destination comes back in v0. The data is synthetic, in `ps1ram`. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

typedef struct { u8 b[12]; } Bytes12;
typedef struct { u32 w[4]; } Row16x4;

Bytes12 *func_8002DDA0(Bytes12 *dst, Row16x4 *tbl, s32 i);

#define TABLE_OFF 0x001F0000u /* a synthetic table in ps1ram */
#define ROWS 5
#define ROW_SIZE 16
#define FIRST_ROW 1 /* row 0 of the test's table: rows run -1..ROWS-2 around it */

static void fill(u8 *table) {
    s32 row, word;

    for (row = 0; row < ROWS; row++) {
        for (word = 0; word < 4; word++) {
            u32 v = 0x11223344u * (u32)(word + 1) + 0x01030507u * (u32)row;

            memcpy(table + ROW_SIZE * row + 4 * word, &v, 4); /* PS1-layout: sixteen-byte rows of four words */
        }
    }
}

void functest_func_8002DDA0(void) {
    u8 *table = ps1ram + TABLE_OFF;
    Row16x4 *base = (Row16x4 *)(table + ROW_SIZE * FIRST_ROW); /* PS1-layout: the index may be negative */
    u8 buf[28];
    s32 row, skew;

    /* every row (index -1 included) to every alignment of a separate destination: words 1..3 only, nothing outside the twelve bytes */
    fill(table);
    for (row = -1; row < ROWS - 1; row++) {
        const u8 *words = table + ROW_SIZE * (FIRST_ROW + row) + 4; /* PS1-layout: words 1..3 of the row */

        for (skew = 0; skew < 4; skew++) {
            u8 *dst = buf + 8 + skew;
            Bytes12 *ret;

            memset(buf, 0x5A, sizeof(buf));
            ret = func_8002DDA0((Bytes12 *)dst, base, row);
            FT_CHECK((u8 *)ret == dst);
            FT_CHECK(memcmp(dst, words, 12) == 0);
            FT_CHECK(buf[7 + skew] == 0x5A && buf[20 + skew] == 0x5A && buf[0] == 0x5A && buf[27] == 0x5A);
        }
    }

    /* a destination overlapping the row: the asm reads all three words to the stack first, so the old bytes arrive whatever the overlap */
    for (skew = -3; skew <= 3; skew++) {
        u8 before[12];
        u8 *dst = table + ROW_SIZE * 2 + 4 + skew; /* PS1-layout: over row 2's words 1..3 */

        fill(table);
        memcpy(before, table + ROW_SIZE * 2 + 4, 12); /* PS1-layout: row 2's words 1..3 */
        FT_CHECK((u8 *)func_8002DDA0((Bytes12 *)dst, base, 1) == dst);
        FT_CHECK(memcmp(dst, before, 12) == 0);
    }
    memset(table, 0, ROW_SIZE * ROWS); /* PS1-layout: sixteen-byte rows */
}
