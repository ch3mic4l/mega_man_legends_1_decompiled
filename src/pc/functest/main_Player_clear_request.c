/* DATA-OK: synthetic RAM and sentinel bytes, not game data. */
/* Player_clear_request.s: three word stores of $zero at D_800987B0 +0, +4 and +8 (the request record, include/reqrec.h), no calls. The real
 * function (no hook) runs over RAM where all 12 record bytes are nonzero and sentinel words sit on both sides; after it the 12 bytes are
 * zero, both sentinels are intact and no other RAM byte changed (m7-ubfree2fix r1, review finding 2). */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include <string.h>

void __real_Player_clear_request(void);

#define REQUEST 0x987B0u
#define REQN 12u
static u8 expected[PS1_RAM_SIZE];

void functest_main_Player_clear_request(void) {
    static const u8 fills[] = {0x01, 0x5A, 0x8F, 0xF3};
    static const u8 sentinel_lo[4] = {0xA5, 0x5A, 0xC3, 0x3C};
    static const u8 sentinel_hi[4] = {0x96, 0x69, 0xE1, 0x1E};
    unsigned f, i;

    for (f = 0; f < sizeof(fills) / sizeof(fills[0]); ++f) {
        for (i = 0; i < PS1_RAM_SIZE; ++i)
            ps1ram[i] = (u8)(i * 29u + f * 11u + 1u);
        for (i = 0; i < REQN; ++i)
            ps1ram[REQUEST + i] = (u8)(fills[f] ^ (i << 4)); /* every byte nonzero: the low nibble of each fill is nonzero */
        memcpy(&ps1ram[REQUEST - 4], sentinel_lo, 4);
        memcpy(&ps1ram[REQUEST + REQN], sentinel_hi, 4);
        for (i = 0; i < REQN; ++i)
            FT_CHECK(ps1ram[REQUEST + i] != 0);
        memcpy(expected, ps1ram, sizeof(expected));
        memset(&expected[REQUEST], 0, REQN);

        __real_Player_clear_request();

        for (i = 0; i < REQN; ++i)
            FT_CHECK(ps1ram[REQUEST + i] == 0);
        FT_CHECK(memcmp(&ps1ram[REQUEST - 4], sentinel_lo, 4) == 0);
        FT_CHECK(memcmp(&ps1ram[REQUEST + REQN], sentinel_hi, 4) == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
    }
}
