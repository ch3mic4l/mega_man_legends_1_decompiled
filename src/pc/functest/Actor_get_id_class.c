/* Both asm wrappers lbu record+1 then return Pool_class_of_id's v0 unchanged.
 * Its independent class expectation uses intervals from the callee's asm.
 * Check all byte values, unaligned record starts, margins, and full-width returns. */
#include "functest.h"
#include "common.h"
#include <string.h>
s32 Actor_get_id_class(u8 *record);
s32 Actor_get_id_class_b(u8 *record);
static void run(s32 (*fn)(u8 *)) {
    u8 bytes[32], before[32];
    unsigned value, start, j;
    for (value = 0; value < 256; value++) {
        s32 want = value < 16 ? 0 : value < 32 ? 16 :
                   value < 64 ? 32 : value < 96 ? 64 :
                   value < 128 ? 96 : value < 192 ? 128 :
                   value < 224 ? 192 : 224;
        for (start = 0; start < 24; start++) {
            for (j = 0; j < sizeof(bytes); j++) bytes[j] = (u8)(value + j * 7);
            bytes[start + 1] = (u8)value;
            memcpy(before, bytes, sizeof(bytes));
            FT_CHECK(fn(bytes + start) == want);
            FT_CHECK(memcmp(bytes, before, sizeof(bytes)) == 0);
        }
    }
}
void functest_Actor_get_id_class(void) { run(Actor_get_id_class); }
void functest_Actor_get_id_class_b(void) { run(Actor_get_id_class_b); }
