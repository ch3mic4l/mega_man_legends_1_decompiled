/* DATA-OK: synthetic three-byte rows and stage records, not game data. */
#include "functest.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>

s32 st04__Stg_pick_weighted_branch(StgRec *);
#define REC 0x1a0000u
#define TABLE 0x10ca9cu

static void put16(u8 *p, unsigned off, u16 value) { memcpy(p + off, &value, 2); }

/* The asm loads an unsigned row index, compares the low nibble at +0x34A
 * against cumulative unsigned byte weights, and changes only +9/+0x348.
 * The oracle uses three explicit interval bounds, independently of the loop. */
void functest_st04_Stg_pick_weighted_branch(void) {
    static const u16 indices[] = {0, 1, 255, 256, 32767, 65535};
    static const u8 weights[][3] = {{0,0,0}, {1,0,0}, {0,1,0}, {0,0,1},
                                   {5,5,6}, {15,0,0}, {16,0,0}, {255,255,255}};
    u8 *saved = malloc(PS1_RAM_SIZE), expected[sizeof(StgRec)];
    u8 *r = ps1ram + REC;
    unsigned ix, row, threshold, flag;
    FT_CHECK(saved != NULL);
    if (!saved) return;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (ix = 0; ix < sizeof indices / sizeof indices[0]; ix++)
    for (row = 0; row < sizeof weights / sizeof weights[0]; row++)
    for (threshold = 0; threshold < 16; threshold++) for (flag = 0; flag < 2; flag++) {
        unsigned a = weights[row][0], b = a + weights[row][1], c = b + weights[row][2];
        unsigned pick = threshold < a ? 0 : threshold < b ? 1 : threshold < c ? 2 : 3;
        u16 flags = flag ? 0xffff : 0x8100;
        memset(r, 0xa5, sizeof expected);
        put16(r, 0x384, indices[ix]);
        put16(r, 0x34a, 0xfed0 | threshold);
        put16(r, 0x348, flags);
        memcpy(ps1ram + TABLE + indices[ix] * 3u, weights[row], 3);
        memcpy(expected, r, sizeof expected);
        if (pick == 0) expected[9] = 3;
        if (pick == 1 || pick == 2) {
            expected[9] = 5;
            put16(expected, 0x348, pick == 1 ? flags | 64u : flags & ~64u);
        }
        FT_CHECK(st04__Stg_pick_weighted_branch((StgRec *)r) == 1);
        FT_CHECK(memcmp(r, expected, sizeof expected) == 0);
        FT_CHECK(memcmp(ps1ram + TABLE + indices[ix] * 3u, weights[row], 3) == 0);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
}
