/* Equivalence test of the FUNCTIONAL pair `Stack_switch_scratchpad` / `Stack_restore_scratchpad` (src/main/game_800155A4.c): the stack switch to the scratchpad.
 * The original asm (Stack_switch_scratchpad.s, Stack_restore_scratchpad.s of the matching build's split):
 *
 *   - Stack_switch_scratchpad: `sw $sp, Stack_scratchpad_saved_sp`; `$sp = 0x1F800400` (the top of the scratchpad); return;
 *   - Stack_restore_scratchpad: `lw $sp, Stack_scratchpad_saved_sp`; return.
 *
 * No other code reads or writes Stack_scratchpad_saved_sp (asm/us/main holds no other reference), so the saved word is private to the pair, and between
 * the two calls the caller runs on the scratchpad stack. The native build keeps its own stack (C cannot move $sp; the comment in
 * game_800155A4.c, an acknowledged deviation): what is left to prove is that both calls return, keep the caller's frame (a canary in the
 * caller's locals, also across a nested pair) and leave every byte of ps1ram and of the scratchpad as it was (no stray store, in
 * particular none into Stack_scratchpad_saved_sp or the scratchpad stack area, which the native caller does not use). Both are called through their
 * `__real_` aliases (FUNCTEST_DOUBLES: Title_update_scene_frame.c replaces them). Negative control: a perturbed snapshot must compare different. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void __real_Stack_switch_scratchpad(void);
void __real_Stack_restore_scratchpad(void);

static u8 ram_before[PS1_RAM_SIZE];
static u8 sp_before[PS1_SCRATCH_SIZE];

static u32 rng_state = 0x175D8u;

static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static int same_as_before(void) {
    return memcmp(ps1ram, ram_before, sizeof(ram_before)) == 0 && memcmp(g_scratch, sp_before, sizeof(sp_before)) == 0;
}

/* one switch / restore pair (or a nested pair when `nest`) between two canary checks of this frame */
static int run_pair(int nest) {
    volatile u32 canary[8];
    u32 want[8];
    int i, ok = 1;

    for (i = 0; i < 8; i++)
        want[i] = canary[i] = rng();
    __real_Stack_switch_scratchpad();
    for (i = 0; i < 8; i++)
        ok &= canary[i] == want[i];
    if (nest) {
        __real_Stack_switch_scratchpad();
        __real_Stack_restore_scratchpad();
    }
    __real_Stack_restore_scratchpad();
    for (i = 0; i < 8; i++)
        ok &= canary[i] == want[i];
    return ok;
}

void functest_Stack_switch_scratchpad(void) {
    static u8 saved_ram[PS1_RAM_SIZE];
    static u8 saved_sp[PS1_SCRATCH_SIZE];
    u32 i;
    int c;

    memcpy(saved_ram, ps1ram, sizeof(saved_ram));
    memcpy(saved_sp, g_scratch, sizeof(saved_sp));
    for (c = 0; c < 4; c++) {
        /* random RAM around the saved word and the whole scratchpad (the PS1 stack area 0x1F800000..0x1F800400 included) */
        for (i = 0x98B00u; i < 0x98B80u; i++)
            ps1ram[i] = (u8)rng();
        for (i = 0; i < PS1_SCRATCH_SIZE; i++)
            g_scratch[i] = (u8)rng();
        memcpy(ram_before, ps1ram, sizeof(ram_before));
        memcpy(sp_before, g_scratch, sizeof(sp_before));
        FT_CHECK(run_pair(c & 1));
        FT_CHECK(same_as_before());
        /* only the pair's halves alone, as a caller that bails out between them would do: still no byte changes */
        __real_Stack_switch_scratchpad();
        FT_CHECK(same_as_before());
        __real_Stack_restore_scratchpad();
        FT_CHECK(same_as_before());
    }
    /* negative control: a perturbed snapshot is seen (the compare is not vacuous) */
    ram_before[0x98B44u] ^= 1;
    FT_CHECK(!same_as_before());
    ram_before[0x98B44u] ^= 1;
    sp_before[0x3FCu] ^= 1;
    FT_CHECK(!same_as_before());
    sp_before[0x3FCu] ^= 1;
    memcpy(ps1ram, saved_ram, sizeof(saved_ram));
    memcpy(g_scratch, saved_sp, sizeof(saved_sp));
}
