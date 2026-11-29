/* DATA-OK: invented source records, allocation addresses, and initial RAM. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st06__St06_spawn_actor_pair_from_sources(u8 *);

enum {
    SOURCE = 0x1C0000,
    ACTOR = 0x1C1000,
    SLOT = 0x12BEC8,
    SOURCE_STRIDE = 0x14,
};

static u8 *expected;
static unsigned allocations[2];
static unsigned allocation_count;

static u32 load_word(const u8 *bytes) {
    u32 value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

static u16 load_halfword(const u8 *bytes) {
    u16 value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

static void store_word(u8 *bytes, u32 value) {
    memcpy(bytes, &value, sizeof(value));
}

static void store_halfword(u8 *bytes, u16 value) {
    memcpy(bytes, &value, sizeof(value));
}

static void model_spawn(unsigned index, unsigned destination) {
    u8 *source = expected + SOURCE + index * SOURCE_STRIDE;
    u8 *actor = expected + destination;

    /* PS1-layout: consecutive loads and stores from the original actor-pair routine.
     * Later source loads can observe earlier writes when the records overlap. */
    store_word(expected + SLOT + index * 4, PS1_KSEG0_BASE + destination);
    actor[0x00] = 1;
    actor[0x02] = source[0x01];
    actor[0x03] = 1;
    actor[0x04] = source[0x02];
    store_word(actor + 0x14, load_word(source + 0x0C));
    store_word(actor + 0x0C, load_word(source + 0x08));
    store_halfword(actor + 0x18, load_halfword(source + 0x10));
    store_halfword(actor + 0x56, load_halfword(source + 0x12));
    store_word(actor + 0x1C, (u32)load_halfword(source + 0x0C) << 16);
    store_word(actor + 0x20, (u32)load_halfword(source + 0x0E) << 16);
    store_word(actor + 0x24, (u32)load_halfword(source + 0x10) << 16);
}

static long long allocate_actor(int kind, long long a, long long b, long long c) {
    unsigned index = allocation_count++;
    unsigned destination;
    (void)a;
    (void)b;
    (void)c;

    FT_CHECK(kind == FTG_ST08_31418);
    FT_CHECK(index < 2);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    if (index >= 2)
        return 0;

    /* A source byte written during allocation must be read after the call. */
    ps1ram[SOURCE + index * SOURCE_STRIDE + 1] ^= 0x54;
    expected[SOURCE + index * SOURCE_STRIDE + 1] ^= 0x54;
    destination = allocations[index];
    if (destination == 0)
        return 0;
    model_spawn(index, destination);
    return (long long)(intptr_t)(ps1ram + destination);
}

void functest_st06_St06_spawn_actor_pair_from_sources(void) {
    static const unsigned cases[][2] = {
        {0, 0}, {ACTOR, 0}, {0, ACTOR}, {ACTOR, ACTOR + 0x600},
        {SOURCE, ACTOR}, {SOURCE + 4, SOURCE + SOURCE_STRIDE},
        {ACTOR, SOURCE + SOURCE_STRIDE - 4},
    };
    FtGenHook *old_hook = ft_hook_st08_hit;
    u8 *saved = malloc(PS1_RAM_SIZE);
    unsigned seed;
    unsigned test_case;
    unsigned pos;

    expected = malloc(PS1_RAM_SIZE);
    FT_CHECK(saved != NULL && expected != NULL);
    if (saved == NULL || expected == NULL) {
        free(saved);
        free(expected);
        expected = NULL;
        return;
    }

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_hook_st08_hit = allocate_actor;
    for (seed = 0; seed < 16; seed++) {
        for (test_case = 0; test_case < sizeof(cases) / sizeof(cases[0]); test_case++) {
            for (pos = SOURCE; pos < ACTOR + 0xC00; pos++)
                ps1ram[pos] = (u8)(pos * 17 + seed * 29);
            store_word(ps1ram + SLOT, 0xA5A5A5A5u);
            store_word(ps1ram + SLOT + 4, 0x5A5A5A5Au);
            memcpy(expected, ps1ram, PS1_RAM_SIZE);
            allocation_count = 0;
            allocations[0] = cases[test_case][0];
            allocations[1] = cases[test_case][1];

            st06__St06_spawn_actor_pair_from_sources(ps1ram + SOURCE);

            FT_CHECK(allocation_count == 2);
            FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
        }
    }

    ft_hook_st08_hit = old_hook;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(ft_hook_st08_hit == old_hook);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    free(expected);
    free(saved);
    expected = NULL;
}
