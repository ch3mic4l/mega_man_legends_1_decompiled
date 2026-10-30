/* DATA-OK: synthetic RAM images and expectations derived from the original instructions. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>
void st07__func_80100ED0(StgHdlRec *h);
_Static_assert(FT_SAME_TYPE(st07__func_80100ED0, StgHdlFn), "title handler signature");
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st07_func_80100ED0(void) {
    const u32 ctl = 0x150000, obj = 0x151000;
    static const u32 records[] = {0xBBA90, 0xBBB00, 0xBBB70, 0xBBBA8, 0xBBBE0};
    unsigned state, byte, i;
    memcpy(saved, ps1ram, sizeof saved);
    for (state = 0; state < 3; state++) for (byte = 0; byte < 256; byte++) {
        memset(ps1ram + ctl, 0xA5, 0xA8);
        put32(ps1ram + ctl + 0x10, state == 0 ? 0 : state == 1 ? 1 : 0xFFFFFFFF);
        put32(ps1ram + ctl + 0x24, PS1_A(ps1ram + obj));
        ps1ram[obj] = byte;
        for (i = 0; i < 5; i++) ps1ram[records[i]] = (byte + 41 * i) & 0xFF;
        memset(ps1ram + 0xC3560, 0xA5, 0x12);
        memcpy(expected, ps1ram, sizeof expected);
        if (state == 0) {
            expected[obj] &= 0xFD;
            for (i = 0; i < 5; i++) expected[records[i]] &= 0xFC;
            expected[0xC3560] = expected[0xC3561] = 0;
            expected[0xC3562] = expected[0xC3563] = 0;
            expected[0xC3564] = expected[0xC3565] = 0;
            expected[0xC356A] = expected[0xC356B] = 0;
            expected[0xC356C] = 0xFF; expected[0xC356D] = 0;
            expected[0xC356E] = 7; expected[0xC356F] = 5;
            expected[0xC3570] = expected[0xC3571] = 0xFF;
        }
        st07__func_80100ED0((StgHdlRec *)(ps1ram + ctl));
        FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    }
    memcpy(ps1ram, saved, sizeof saved);
}
