/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 80107130 stores 0x02000200 at +0x158 and 0x42100200 at +0x15C, ORs 2 into byte +0
 * (the sb sits in the jal delay slot), calls func_8002F9C4(rec, rec + 3), then
 * func_800322A8(rec, 0, 0), and last stores 0 at +0xD, 1 at +9 and 0 at +0xA.
 * The hook scribbles on +9/+0xA/+0xD to prove the stores come after the calls. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__func_80107130(StgRec *, s32 *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void scribble(u8 v) {
    expected[9] = expected[0xA] = expected[0xD] = v;
    ps1ram[REC + 9] = ps1ram[REC + 0xA] = ps1ram[REC + 0xD] = v;
}
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    calls++;
    if (calls == 1) {
        FT_CHECK(kind == FTG_F9C4 && a == rec && b == (long long)(uintptr_t)(ps1ram + REC + 3) && c == 0);
        snapshot(); scribble(0x5A);
        return 0;
    }
    FT_CHECK(calls == 2 && kind == FTG_22A8 && a == rec && b == 0 && c == 0);
    snapshot(); scribble(0xC3);
    return 0;
}
void functest_st0b_func_80107130(void) {
    static const u8 f00s[] = {0, 2, 0xFD, 0xFF};
    const u32 w158 = 0x02000200u, w15C = 0x42100200u;
    u8 saved[sizeof(expected)]; unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(f00s); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 29 + k * 17 + 3);
        expected[0] = f00s[k]; memcpy(ps1ram + REC, expected, sizeof(expected));
        expected[0] = (u8)(f00s[k] | 2);
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
        calls = 0;
        st0b__func_80107130((StgRec *)(ps1ram + REC), (s32 *)(ps1ram + REC + 0x380));
        FT_CHECK(calls == 2);
        expected[0xD] = 0; expected[9] = 1; expected[0xA] = 0;
        snapshot();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
