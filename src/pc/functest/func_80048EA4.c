/* Equivalence test of the FUNCTIONAL `func_80048EA4` (src/main/game_800485E4.c), the height probe, at its entry: the 8 bytes at `pos` are copied to scratchpad 0xC0..0xC7.
 * The expectation comes from the original asm (func_80048EA4.s of the matching build's split): two lwl/lwr pairs load **both words of pos before either is stored** to 0xC0 and
 * 0xC4 (the pre-fix C loaded, stored, then loaded the second word: with pos at 0xBC the second word is 0xC0, already overwritten). The rest of the call is made empty by a grid width
 * of 0 (scratchpad halfword 0x44 = 0, so func_8004B1E0 lists no cell and returns 0): func_8004B3C0(NULL) clears the words 0x124, 0x128, 0x12C, the result is 0x7FFF + the halfword at
 * 0x12E (now 0), and nothing else is written. The callees (func_8004B1E0, func_8004B3C0, func_8002FE74) are the real C functions. Expected by construction: the first 0x200 bytes of
 * the scratchpad as they were, the eight bytes at 0xC0 = pos[0..7] as read before the call, the three words zero. Cases: pos on the scratchpad at 0xBC, 0xBD, 0xBE, 0xBF, 0xC0,
 * and pos in ps1ram. Data is synthetic. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);

#define SP_LEN 0x200u
#define POS_RAM 0x000C8000u

static void run_case(const char *what, u8 *pos, u32 sp_off, int on_scratch) {
    u8 before[SP_LEN], want[SP_LEN], posb[8];
    u32 k;
    s32 ret;
    int ok;

    for (k = 0; k < SP_LEN; k++)
        g_scratch[k] = (u8)(((k * 5u + 0x13u) | 1u));
    g_scratch[0x44] = 0; /* the grid width: no cell is listed */
    g_scratch[0x45] = 0;
    if (!on_scratch)
        for (k = 0; k < 8; k++)
            pos[k] = (u8)(0xA0u + k);
    memcpy(before, g_scratch, SP_LEN);
    memcpy(posb, pos, 8); /* the eight bytes as the asm loads them */
    memcpy(want, before, SP_LEN);
    memcpy(want + 0xC0, posb, 8);
    memset(want + 0x124, 0, 12);

    ret = func_80048EA4(pos, NULL, 0, 0);

    ok = ret == 0x7FFF && memcmp(g_scratch, want, SP_LEN) == 0;
    if (!ok) {
        fprintf(stderr, "func_80048EA4(%s): ret 0x%X\n", what, (unsigned)ret);
        for (k = 0; k < SP_LEN; k++)
            if (g_scratch[k] != want[k]) {
                fprintf(stderr, "  scratch byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, g_scratch[k], want[k]);
                break;
            }
    }
    FT_CHECK(ok);
    (void)sp_off;
}

void functest_func_80048EA4(void) {
    u32 o;

    for (o = 0xBCu; o <= 0xC0u; o++)
        run_case("pos on the scratchpad", g_scratch + o, o, 1);
    run_case("pos in ps1ram", ps1ram + POS_RAM, 0, 0);
    memset(g_scratch, 0, SP_LEN);
    memset(ps1ram + POS_RAM, 0, 8);
}
