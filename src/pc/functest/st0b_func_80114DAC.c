/* DATA-OK: synthetic effect records. Expectations follow the original loads,
 * byte wrapping, branch, halfword stores and colour bit operations. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st0b__func_80114DAC(StgRec *rec);

static int frees;
static intptr_t freed;
static void pool_hook(int kind, long long arg) {
    if (kind == FTP_1988) {
        frees++;
        freed = (intptr_t)arg;
    }
}

void functest_st0b_func_80114DAC(void) {
    static const u8 ages[] = {0, 1, 127, 254, 255};
    static const u8 kinds[] = {0, 4, 5, 255};
    u8 saved[0x48], expected[0x48];
    u8 *p = ps1ram + 0x140000;
    unsigned i, j, life;
    memcpy(saved, p, sizeof(saved));
    ft_hook_pool = pool_hook;
    for (i = 0; i < sizeof(ages); i++) {
        for (j = 0; j < sizeof(kinds); j++) {
            for (life = 0; life < 256; life++) {
                u8 remaining = (u8)(life - 1);
                u8 age = (u8)(ages[i] + 1);
                u16 scale = (u16)((age + 12) * 64);
                u32 colour = 0x02000000u | ((u32)remaining << 19) |
                             ((u32)remaining << 11) | ((u32)remaining << 3);
                memset(p, 0xA5, sizeof(saved));
                /* PS1-layout: effect kind at +3, age at +9, life at +10. */
                p[3] = kinds[j]; p[9] = ages[i]; p[10] = (u8)life;
                memcpy(expected, p, sizeof(expected));
                expected[9] = age; expected[10] = remaining;
                if (remaining) {
                    if (kinds[j] == 4) {
                        memcpy(expected + 0x28, &scale, 2);
                        memcpy(expected + 0x18, &scale, 2);
                    }
                    memcpy(expected + 0x40, &colour, 4);
                }
                frees = 0; freed = 0;
                st0b__func_80114DAC((StgRec *)p);
                FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
                FT_CHECK(frees == (remaining == 0));
                if (!remaining) FT_CHECK(freed == (intptr_t)p);
            }
        }
    }
    ft_hook_pool = NULL;
    memcpy(p, saved, sizeof(saved));
}
