/* DATA-OK: invented RAM patterns and record offsets, no game data.
 * Assembly-derived contract of st00 80115DF4 (64 B): lbu +0B, subtract
 * one, sb +0B, mask to a byte, branch when nonzero; otherwise lbu +08,
 * add one, sb +08. Finally re-read +0B, shift left eight, sh +20 in
 * the return delay slot. No calls, globals or scratchpad accesses.
 * Exhaust all countdown bytes at two aligned records and three state
 * boundaries. Compare the entire RAM and scratchpad, then restore both
 * shared resources. A real decrement-to-increment mutant must fail. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st00__St00_step_shrink_y_scale_to_zero(StgRec *obj);
static u8 saved_ram[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scratch[PS1_SCRATCH_SIZE], scratch_before[PS1_SCRATCH_SIZE];

void functest_st00_St00_step_shrink_y_scale_to_zero(void) {
    static const u8 states[] = {0, 0x7F, 0xFF};
    static const u32 bases[] = {0x00126000u, 0x00126004u};
    u32 i, b, s, countdown;
    memcpy(saved_ram, ps1ram, sizeof saved_ram);
    memcpy(saved_scratch, g_scratch, sizeof saved_scratch);
    for (b = 0; b < 2; b++) {
        for (s = 0; s < 3; s++) {
            for (countdown = 0; countdown < 256; countdown++) {
                u32 base = bases[b];
                u32 next = (countdown + 255u) & 255u;
                for (i = 0; i < PS1_RAM_SIZE; i++)
                    ps1ram[i] = (u8)((i * 13u + 5u) >> 4);
                for (i = 0; i < PS1_SCRATCH_SIZE; i++)
                    g_scratch[i] = (u8)(i * 7u + 3u);
                ps1ram[base + 8] = states[s];
                ps1ram[base + 11] = (u8)countdown;
                memcpy(expected, ps1ram, sizeof expected);
                memcpy(scratch_before, g_scratch, sizeof scratch_before);
                expected[base + 11] = (u8)next;
                if (countdown == 1)
                    expected[base + 8] = (u8)(states[s] + 1u);
                expected[base + 32] = 0;
                expected[base + 33] = (u8)next;
                st00__St00_step_shrink_y_scale_to_zero((StgRec *)(ps1ram + base));
                FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
                FT_CHECK(memcmp(g_scratch, scratch_before, sizeof scratch_before) == 0);
            }
        }
    }
    memcpy(ps1ram, saved_ram, sizeof saved_ram);
    memcpy(g_scratch, saved_scratch, sizeof saved_scratch);
}
