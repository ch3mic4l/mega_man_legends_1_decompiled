/* DATA-OK: synthetic RAM only. The 176-byte asm reads the signed count at
 * St08_route_group_counts + f03*8, loads a little-endian word at record+0x14
 * every four iterations, then stores its four bytes low-first at
 * St08_route_group_pool_indices. No calls.
 * The independent expectation copies individual source bytes, never shifts
 * a word. Counts cover both loop edges and every arm through the 16-byte
 * destination's real extent; table indices cover all eleven 8-byte rows. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <string.h>

void st08__Stg_route_group_unpack_slots(StgRec *rec);

#define REC 0x001D0000u
#define COUNTS 0x001141BCu
#define OUT 0x00118588u

static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scratch[PS1_SCRATCH_SIZE];

void functest_st08_Stg_route_group_unpack_slots(void) {
    static const s16 counts[] = {-32768, -1, 0, 1, 2, 3, 4, 5, 7, 8, 9, 12, 15, 16};
    unsigned row, c, seed, i;

    memcpy(saved, ps1ram, sizeof saved);
    memcpy(saved_scratch, g_scratch, sizeof saved_scratch);
    for (seed = 0; seed < 3; ++seed) {
        for (i = 0; i < PS1_RAM_SIZE; ++i)
            initial[i] = (u8)(i * 73u + (i >> 8) * 19u + seed * 53u);
        for (row = 0; row < 11; ++row) {
            for (c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
                s16 count = counts[c];
                memcpy(ps1ram, initial, sizeof initial);
                /* Neighbor counts differ, so a wrong row stride is observable. */
                for (i = 0; i < 11; ++i) {
                    s16 other = (s16)((i + 3) % 17);
                    memcpy(ps1ram + COUNTS + i * 8, &other, 2);
                }
                memcpy(ps1ram + COUNTS + row * 8, &count, 2);
                ps1ram[REC + 3] = (u8)row;
                memcpy(expected, ps1ram, sizeof expected);
                for (i = 0; i < (count > 0 ? (unsigned)count : 0u); ++i)
                    expected[OUT + i] = expected[REC + 0x14 + i];
                st08__Stg_route_group_unpack_slots((StgRec *)(ps1ram + REC));
                FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
                FT_CHECK(memcmp(g_scratch, saved_scratch, sizeof saved_scratch) == 0);
            }
        }
    }
    memcpy(ps1ram, saved, sizeof saved);
    memcpy(g_scratch, saved_scratch, sizeof saved_scratch);
}
