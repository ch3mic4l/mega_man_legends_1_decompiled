/* DATA-OK: synthetic fixture and expectations derived from the instructions. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>
#include <stdint.h>
void st18__func_80100AE8(StgRec *rec);
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static int calls;
static long long hook(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_F9C4) {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + 0x150000 && b == 0);
        ps1ram[0x150008] = 0xFF;
        calls++;
    }
    return 0;
}
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st18_func_80100AE8(void) {
    unsigned t, i;
    const u32 r = 0x150000;
    memcpy(saved, ps1ram, sizeof saved);
    ft_gen_hook = hook;
    for (t = 0; t < 256; t++) {
        memset(ps1ram + r, t, 0x574);
        memcpy(expected, ps1ram, sizeof expected);
        expected[r + 8] = 0; /* reset double writes 0xFF, then the handler increments */
        put32(expected + r + 0x158, 0x02000200);
        put32(expected + r + 0x15C, 0x200);
        put32(expected + 0x1078C4, PS1_A(ps1ram + 0x1023C8));
        put32(expected + 0x1078C8, PS1_A(ps1ram + 0x102418));
        for (i = 0; i < 24; i++) put16(expected + r + 0x186 + i * 8, 0x4210);
        put16(expected + r + 0x0E, 0);
        calls = 0;
        st18__func_80100AE8((StgRec *)(ps1ram + r));
        FT_CHECK(calls == 1);
        FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram, saved, sizeof saved);
}
