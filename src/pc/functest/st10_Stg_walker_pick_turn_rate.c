/* DATA-OK: invented records and scratchpad values; no game data.
 * Model of the six identical 124-byte walker helpers (st03, st08, st10, st12, st13, st1b), checked against st10 801096CC..80109744: lhu +66 before the branch; zero mask calls
 * rand, then lhu scratch+2, mult/andi F/addiu -8/sll 2. Otherwise mask 500
 * selects 16 before mask A00 sign-extends and negates. Only the final sh +66
 * writes the record. The rand hook changes scratch+2 to expose read ordering. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "wraps.h"
#include <string.h>
#include <stddef.h>

void st03__Stg_walker_pick_turn_rate(StgRec *, u32);
void st08__Stg_walker_pick_turn_rate(StgRec *, u32);
void st10__Stg_walker_pick_turn_rate(StgRec *, u32);
void st12__Stg_walker_pick_turn_rate(StgRec *, u32);
void st13__Stg_walker_pick_turn_rate(StgRec *, u32);
void st1b__Stg_walker_pick_turn_rate(StgRec *, u32);
#define TURN_REC 0x1F0000u
static unsigned turn_calls, turn_bad;
static u16 turn_initial, turn_scratch;
static s32 turn_rand;

static long long turn_hook(int kind, long long a, long long b, long long c) {
    u16 at;
    (void)a; (void)b; (void)c;
    turn_calls++;
    memcpy(&at, ps1ram + TURN_REC + offsetof(StgRec, f66), 2);
    if (kind != FTG_RAND || at != turn_initial) turn_bad++;
    memcpy(g_scratch + 2, &turn_scratch, 2);
    return turn_rand;
}

void functest_st10_Stg_walker_pick_turn_rate(void) {
    static u8 saved_ram[PS1_RAM_SIZE], want_ram[PS1_RAM_SIZE];
    static u8 saved_sp[PS1_SCRATCH_SIZE], want_sp[PS1_SCRATCH_SIZE];
    static const u32 masks[] = {0, 1, 0x100, 0x400, 0x200, 0x800, 0x500, 0xA00, 0xF00, 0xFFFFFFFFu};
    static const u16 values[] = {0, 1, 16, 0x7FFF, 0x8000, 0xFFFF};
    static const u16 factors[] = {0, 1, 7, 0x8000, 0xFFFF};
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned i, j, k, unit, n = 0;
    static void (*const turns[])(StgRec *, u32) = {
        st03__Stg_walker_pick_turn_rate,
        st08__Stg_walker_pick_turn_rate,
        st10__Stg_walker_pick_turn_rate,
        st12__Stg_walker_pick_turn_rate,
        st13__Stg_walker_pick_turn_rate,
        st1b__Stg_walker_pick_turn_rate,
    };
    u16 output, before_scratch;
    s32 value;

    memcpy(saved_ram, ps1ram, sizeof(saved_ram));
    memcpy(saved_sp, g_scratch, sizeof(saved_sp));
    ft_gen_hook = turn_hook;
    turn_bad = 0;
    for (unit = 0; unit < sizeof(turns) / sizeof(turns[0]); unit++) {
    for (i = 0; i < sizeof(masks) / sizeof(masks[0]); i++) {
        for (j = 0; j < sizeof(values) / sizeof(values[0]); j++) {
            for (k = 0; k < sizeof(factors) / sizeof(factors[0]); k++) {
                /* Every untouched RAM/scratch byte and the shared hook are restored. */
                memcpy(ps1ram, saved_ram, sizeof(saved_ram));
                memcpy(g_scratch, saved_sp, sizeof(saved_sp));
                turn_initial = values[j];
                turn_scratch = factors[k];
                turn_rand = (s32)((j * 6553u + k * 123u + 7u) & 0x7FFFu);
                before_scratch = (u16)(turn_scratch ^ 0x1357u);
                memcpy(ps1ram + TURN_REC + offsetof(StgRec, f66), &turn_initial, 2);
                memcpy(g_scratch + 2, &before_scratch, 2);
                memcpy(want_ram, ps1ram, sizeof(want_ram));
                memcpy(want_sp, g_scratch, sizeof(want_sp));
                value = turn_initial;
                if (masks[i] == 0) {
                    /* Product fits signed 32 bits for the defined PS1 rand range. */
                    value = (((turn_rand * (s32)turn_scratch) & 15) - 8) * 4;
                    memcpy(want_sp + 2, &turn_scratch, 2);
                } else {
                    if (masks[i] & 0x500) value = 16;
                    if (masks[i] & 0xA00) {
                        /* Explicit arithmetic sign extension independent of C narrowing. */
                        if (value >= 0x8000) value -= 0x10000;
                        value = -value;
                    }
                }
                output = (u16)value;
                memcpy(want_ram + TURN_REC + offsetof(StgRec, f66), &output, 2);
                turn_calls = 0;
                turns[unit]((StgRec *)(ps1ram + TURN_REC), masks[i]);
                FT_CHECK(turn_calls == (masks[i] == 0 ? 1u : 0u));
                FT_CHECK(memcmp(ps1ram, want_ram, sizeof(want_ram)) == 0);
                FT_CHECK(memcmp(g_scratch, want_sp, sizeof(want_sp)) == 0);
                n++;
            }
        }
    }
    }
    FT_CHECK(turn_bad == 0 && n == 1800);
    ft_gen_hook = saved_hook;
    memcpy(ps1ram, saved_ram, sizeof(saved_ram));
    memcpy(g_scratch, saved_sp, sizeof(saved_sp));
}
