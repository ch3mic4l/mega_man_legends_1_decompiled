/* Equivalence test of the FUNCTIONAL pair `Stack_switch_high` / `Stack_restore_high` (src/main/game_80017618.c): the stack switch to 0x80280800.
 * The original asm (Stack_switch_high.s, Stack_restore_high.s of the matching build's split):
 *
 *   - Stack_switch_high: `sw $sp, Stack_high_saved_sp`; when $sp is on the scratchpad (`$sp >> 16 == 0x1F80`), `$sp = 0x80280800` and a tail call
 *     `Memory_copy_blocks32(0x1F800000, 0x80280800 - ($sp & 0xFFFF), 0x20)` (the whole scratchpad, placed so that the old $sp lands on the new
 *     one); else `$sp = 0x80280800` and a tail call `Memory_copy_blocks32(old $sp - 0x800, 0x80280000, 0x80)` (0x1000 bytes around the old $sp);
 *     it returns through Memory_copy_blocks32's `jr $ra`;
 *   - Stack_restore_high: `lw $sp, Stack_high_saved_sp`; return (nothing is copied back).
 *
 * No other code reads or writes Stack_high_saved_sp and no code calls either function (asm/us/main holds no other reference), so the saved word is
 * private to the pair and the copy only duplicates the caller's own stack. The native build keeps its own stack (C cannot move $sp; the
 * comment in game_80017618.c, an acknowledged deviation): what is left to prove is that both calls return, keep the caller's frame (a
 * canary in the caller's locals, also across a nested pair) and leave every byte of ps1ram and of the scratchpad as it was (no stray store,
 * in particular none into Stack_high_saved_sp, the copy target 0x80280000..0x80281000 (its 2 MB mirror 0x80080000..0x80081000) or the scratchpad).
 * Negative control: a perturbed snapshot must compare different. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Stack_switch_high(void);
void Stack_restore_high(void);

static u8 ram_before[PS1_RAM_SIZE];
static u8 sp_before[PS1_SCRATCH_SIZE];

static u32 rng_state = 0x17618u;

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
    Stack_switch_high();
    for (i = 0; i < 8; i++)
        ok &= canary[i] == want[i];
    if (nest) {
        Stack_switch_high();
        Stack_restore_high();
    }
    Stack_restore_high();
    for (i = 0; i < 8; i++)
        ok &= canary[i] == want[i];
    return ok;
}

void functest_Stack_switch_high(void) {
    static u8 saved_ram[PS1_RAM_SIZE];
    static u8 saved_sp[PS1_SCRATCH_SIZE];
    u32 i;
    int c;

    memcpy(saved_ram, ps1ram, sizeof(saved_ram));
    memcpy(saved_sp, g_scratch, sizeof(saved_sp));
    for (c = 0; c < 4; c++) {
        /* random RAM around the saved word, over the copy target's mirror and the whole scratchpad */
        for (i = 0x98B00u; i < 0x98B80u; i++)
            ps1ram[i] = (u8)rng();
        for (i = 0x80000u; i < 0x81000u; i++)
            ps1ram[i] = (u8)rng();
        for (i = 0; i < PS1_SCRATCH_SIZE; i++)
            g_scratch[i] = (u8)rng();
        memcpy(ram_before, ps1ram, sizeof(ram_before));
        memcpy(sp_before, g_scratch, sizeof(sp_before));
        FT_CHECK(run_pair(c & 1));
        FT_CHECK(same_as_before());
        /* only the pair's halves alone, as a caller that bails out between them would do: still no byte changes */
        Stack_switch_high();
        FT_CHECK(same_as_before());
        Stack_restore_high();
        FT_CHECK(same_as_before());
    }
    /* negative control: a perturbed snapshot is seen (the compare is not vacuous) */
    ram_before[0x98B68u] ^= 1;
    FT_CHECK(!same_as_before());
    ram_before[0x98B68u] ^= 1;
    ram_before[0x80800u] ^= 1;
    FT_CHECK(!same_as_before());
    ram_before[0x80800u] ^= 1;
    sp_before[0x3FCu] ^= 1;
    FT_CHECK(!same_as_before());
    sp_before[0x3FCu] ^= 1;
    memcpy(ps1ram, saved_ram, sizeof(saved_ram));
    memcpy(g_scratch, saved_sp, sizeof(saved_sp));
}
