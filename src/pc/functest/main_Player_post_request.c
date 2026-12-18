/* DATA-OK: synthetic RAM and request arguments, not game data. */
/* Player_post_request.s: signed Game_work byte must equal 3. The sb/sh/sw
 * instructions then write exactly twelve request bytes; andi flags,2
 * chooses halfword 2 or 0. No calls occur. Compare all RAM, including
 * both neighbours of the record, against those stores. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <string.h>

void __real_Player_post_request(s32 value, s32 flags, s32 arg_a, s32 arg_b);

#define STATE 0xC1B10u
#define REQUEST 0x987B0u
static u8 expected[PS1_RAM_SIZE];

void functest_main_Player_post_request(void) {
    static const s8 states[] = {0, 2, 4, -1, 3};
    static const s32 flags[] = {0, 2, 3, 0xFD, 0x102};
    static const s32 args[][3] = {
        {0, 0, 0}, {-123456789, -1, 0x1234}, {0x76543210, 0x102, -128}
    };
    unsigned s, f, a, i;

    for (s = 0; s < sizeof(states) / sizeof(states[0]); ++s)
        for (f = 0; f < sizeof(flags) / sizeof(flags[0]); ++f)
            for (a = 0; a < sizeof(args) / sizeof(args[0]); ++a) {
                for (i = 0; i < PS1_RAM_SIZE; ++i)
                    ps1ram[i] = (u8)(i * 37u + s * 19u + f * 7u + a);
                ps1ram[STATE] = (u8)states[s];
                memcpy(expected, ps1ram, sizeof(expected));
                if (states[s] == 3) {
                    u32 value = (u32)args[a][0];
                    expected[REQUEST] = 1;
                    expected[REQUEST + 1] = (u8)flags[f];
                    expected[REQUEST + 2] = (flags[f] & 2) ? 2 : 0;
                    expected[REQUEST + 3] = 0;
                    expected[REQUEST + 4] = (u8)args[a][1];
                    expected[REQUEST + 5] = (u8)args[a][2];
                    expected[REQUEST + 6] = expected[REQUEST + 7] = 0;
                    for (i = 0; i < 4; ++i)
                        expected[REQUEST + 8 + i] = (u8)(value >> (8 * i));
                }
                __real_Player_post_request(args[a][0], flags[f], args[a][1], args[a][2]);
                for (i = 0; i < 12; ++i)
                    FT_CHECK(ps1ram[REQUEST + i] == expected[REQUEST + i]);
                FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
            }
}
