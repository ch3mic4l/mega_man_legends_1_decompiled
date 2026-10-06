/* Equivalence test of the FUNCTIONAL `func_8004A060` (src/main/game_800485E4.c), the epilogue only (a type byte no shape handles, so the marker t7 is 0): the box's two heights
 * lose the cell's offsets and the marker byte goes to scratchpad 0xFE. The expectation comes from the original asm (func_8004A060.s of the matching build's split):
 *
 *   - box[4] is loaded, the halfword at scratchpad 0x12E is loaded, box[4] = box[4] - it is stored; then **box[5] is loaded and the halfword at 0x12C is loaded BEFORE the
 *     marker byte is stored to scratchpad 0xFE**, then box[5] = box[5] - that is stored;
 *   - with the box at scratchpad 0xF4 (box[5] is the halfword at 0xFE..0xFF) the marker's store lands on box[5]'s low byte: the asm has already read it (the pre-fix C read box[5]
 *     after the marker's store, with its low byte replaced by the marker: the result differed in the low byte).
 * Cases: the box on the scratchpad (box[0..5] at 0xF4..0xFF) and the box in `ps1ram` (the marker 0 lands on the scratchpad byte 0xFE, nothing else). Expected values by construction
 * (the difference of the two halfwords, modulo 0x10000). Data is synthetic. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void func_8004A060(s16 *box, u16 arg1);

#define BOX_RAM 0x000C8000u
#define TYPE 0x30u /* no shape handles it: t7 = 0 */

static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static u32 get16(const u8 *p) {
    u16 h;
    memcpy(&h, p, 2);
    return h;
}

static void run_case(const char *what, u8 *box, u32 b4, u32 b5, u32 o12e, u32 o12c, int on_scratch) {
    u32 k;
    int ok;

    for (k = 0; k < 4; k++)
        put16(box + 2 * k, 0x1111u * (k + 1));
    put16(box + 8, b4);
    put16(box + 10, b5);
    put16(g_scratch + 0x12E, o12e);
    put16(g_scratch + 0x12C, o12c);
    g_scratch[0xFE] = on_scratch ? (u8)b5 : 0x77; /* on the scratchpad this is box[5]'s low byte; elsewhere a sentinel the marker overwrites */
    if (on_scratch)
        put16(box + 10, b5);
    func_8004A060((s16 *)box, TYPE);
    ok = get16(box + 8) == ((b4 - o12e) & 0xFFFFu) && get16(box + 10) == ((b5 - o12c) & 0xFFFFu);
    if (!on_scratch)
        ok = ok && g_scratch[0xFE] == 0;
    if (!ok)
        fprintf(stderr, "func_8004A060(%s): box[4] 0x%04X want 0x%04X, box[5] 0x%04X want 0x%04X, marker 0x%02X\n", what, (unsigned)get16(box + 8), (unsigned)((b4 - o12e) & 0xFFFFu),
                (unsigned)get16(box + 10), (unsigned)((b5 - o12c) & 0xFFFFu), g_scratch[0xFE]);
    FT_CHECK(ok);
}

void functest_func_8004A060(void) {
    static const u32 B5[] = {0x0000u, 0x00ABu, 0x7FFFu, 0x8001u, 0xBBABu, 0xFFFFu, 0x1234u};
    unsigned i;

    for (i = 0; i < sizeof(B5) / sizeof(B5[0]); i++) {
        run_case("box on the scratchpad", g_scratch + 0xF4, 0x0300u + i, B5[i], 0x0020u + i, 0x0010u, 1);
        run_case("box in ps1ram", ps1ram + BOX_RAM, 0x0300u + i, B5[i], 0x0020u + i, 0x0010u, 0);
    }
    memset(g_scratch + 0xF4, 0, 12);
    memset(g_scratch + 0x12C, 0, 4);
    g_scratch[0xFE] = 0;
    memset(ps1ram + BOX_RAM, 0, 12);
}
