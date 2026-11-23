/* Stack_test_below_limit (src/main/game_80017618.c) through PS1_SP_BELOW (include/ps1ops.h): the asm is `sltu v0, sp, a0`, 1 when the stack
 * pointer is below the limit. On the PC the game runs on the host's stack, which no PS1 address limits, so the native value is 0
 * ("not below") for every limit, the lowest and the highest included, and the call writes nothing. The negative control is the
 * PS1 rule itself on a stack pointer at the bottom of RAM: it says 1 for limits above it, which the check would reject. */
#include "functest.h"
#include "common.h"
#include "memmap.h"

#include <string.h>

u32 Stack_test_below_limit(u32 limit);

static u32 rng_state = 0x17820u;
static u32 rng(void) {
    rng_state = rng_state * 1103515245u + 12345u;
    return rng_state;
}

/* the asm's rule for a given $sp: the unsigned compare */
static u32 asm_rule(u32 sp, u32 limit) {
    return sp < limit ? 1u : 0u;
}

void functest_Stack_test_below_limit(void) {
    static const u32 edge[] = {0u, 1u, 0x7FFFFFFFu, PS1_KSEG0_BASE, PS1_KSEG0_BASE + 1u,
                               PS1_KSEG0_BASE + PS1_RAM_SIZE - 0x100u, PS1_KSEG0_BASE + PS1_RAM_SIZE - 0x10u,
                               PS1_KSEG0_BASE + PS1_RAM_SIZE, SCRATCHPAD(0x400u), 0xFFFFFFFEu, 0xFFFFFFFFu};
    u8 sentinel[64], before[64];
    unsigned i;
    int rejected = 0;

    memset(sentinel, 0xA5, sizeof(sentinel));
    memcpy(before, sentinel, sizeof(sentinel));
    for (i = 0; i < sizeof(edge) / sizeof(edge[0]); i++) {
        FT_CHECK(Stack_test_below_limit(edge[i]) == 0u);
        /* negative control: a PS1 stack at the bottom of KSEG0 RAM is below every limit above it */
        if (asm_rule(PS1_KSEG0_BASE, edge[i]) != Stack_test_below_limit(edge[i]))
            rejected++;
    }
    for (i = 0; i < 100000; i++)
        FT_CHECK(Stack_test_below_limit(rng()) == 0u);
    FT_CHECK(memcmp(sentinel, before, sizeof(sentinel)) == 0);
    FT_CHECK(rejected == 6);
}
