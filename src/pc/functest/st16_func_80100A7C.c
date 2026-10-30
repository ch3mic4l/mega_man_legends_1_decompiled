/* DATA-OK: synthetic RAM and expectations derived from the original instructions. */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>
void st16__func_80100A7C(StgHdlRec *h);
_Static_assert(FT_SAME_TYPE(st16__func_80100A7C, StgHdlFn), "title handler signature");
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st16_func_80100A7C(void) {
    const u32 ctl = 0x150000, a = 0x151000, b = 0x152000, c = 0x153000;
    unsigned state, value;
    memcpy(saved, ps1ram, sizeof saved);
    for (state = 0; state < 3; state++) for (value = 0; value < 256; value++) {
        memset(ps1ram + ctl, 0xA5, 0xA8);
        memset(ps1ram + a, value, 16); memset(ps1ram + b, value ^ 0x5A, 16); memset(ps1ram + c, value ^ 0xA5, 16);
        ps1ram[0xB51B0] = value;
        put32(ps1ram + ctl + 0x10, state == 0 ? 0 : state == 1 ? 1 : 0xFFFFFFFF);
        put32(ps1ram + ctl + 0x24, PS1_A(ps1ram + a));
        put32(ps1ram + ctl + 0x28, PS1_A(ps1ram + b));
        put32(ps1ram + ctl + 0x2C, PS1_A(ps1ram + c));
        memset(ps1ram + 0xC3560, 0xA5, 0x12);
        memcpy(expected, ps1ram, sizeof expected);
        if (state == 0) {
            expected[0xC3560] = expected[0xC3561] = 0;
            expected[0xC3562] = expected[0xC3563] = 0;
            expected[0xC3564] = expected[0xC3565] = 0;
            expected[0xC356A] = expected[0xC356B] = 0;
            expected[0xC356C] = 0xFF; expected[0xC356D] = 0;
            expected[0xC356E] = 10; expected[0xC356F] = 2;
            expected[0xC3570] = expected[0xC3571] = 0xFF;
            expected[a] |= 3; expected[a + 9] = 2; expected[a + 10] = 0;
            expected[b] &= 0xFD; expected[c] &= 0xFD; expected[0xB51B0] &= 0xFE;
        }
        st16__func_80100A7C((StgHdlRec *)(ps1ram + ctl));
        FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    }
    memcpy(ps1ram, saved, sizeof saved);
}
