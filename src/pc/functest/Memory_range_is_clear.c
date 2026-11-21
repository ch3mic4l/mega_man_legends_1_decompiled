/* The asm checks a word before comparing its pointer with the inclusive end;
 * any non-FFFFFFFF word returns -1 (not the loaded word). It never writes. */
#include "functest.h"
#include "common.h"
#include <string.h>
#include <limits.h>
s32 Memory_range_is_clear(s32 *first, s32 *last);

void functest_Memory_range_is_clear(void) {
    static const s32 values[] = {0, 1, -2, 0x7FFFFFFF, INT_MIN, 0x12345678};
    s32 words[132], before[132];
    unsigned len, at, v, j;
    for (len = 1; len <= 128; len++) {
        for (at = 0; at <= len; at++) {
            for (v = 0; v < sizeof(values)/sizeof(values[0]); v++) {
                for (j = 0; j < 132; j++) words[j] = -1;
                words[0] = 0; words[len + 1] = 0;
                if (at < len) words[at + 1] = values[v];
                memcpy(before, words, sizeof(words));
                FT_CHECK(Memory_range_is_clear(words + 1, words + len) == (at < len ? -1 : 0));
                FT_CHECK(memcmp(words, before, sizeof(words)) == 0);
            }
        }
    }
}
