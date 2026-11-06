/* DATA-OK: synthetic RAM only. PS1-layout offsets model the asm's byte/halfword
 * loads and sequential stores, including output aliases with the input record.
 * No conditional branches: OR flag, F9EC, material/reset stores, six halfwords. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0d__func_8010964C(StgRec *, s16 *);
#define REC 0x140000u
#define WIN 0x500u
static u8 expected[WIN];
static unsigned calls, output, seed;
static void sh(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void sw(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static u16 lh(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static long long hook(int kind, long long a, long long b, long long c) {
    unsigned i;
    FT_CHECK(kind == FTG_F9EC && (u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(calls++ == 0 && memcmp(expected, ps1ram + REC, WIN) == 0);
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 17 + seed);
    expected[0x0C] = (u8)seed; expected[0x0D] = (u8)(seed + 1);
    expected[0x0E] = (u8)(seed ^ 0x80); expected[0x0F] = (u8)(seed ^ 0xFF);
    memcpy(ps1ram + REC, expected, WIN);
    sw(0x158, 0x02000200); sw(0x15C, 0x200); sh(0x15E, 0x4210); sw(0x78, 0);
    sh(output, (u16)((s8)expected[0x0C] * 10));
    sh(output + 2, (u16)((s8)expected[0x0D] * 10));
    sh(output + 4, (u16)((s8)expected[0x0E] * 10));
    /* sh +8 precedes sh +6 in the asm; neither changes the byte at +0x0F in these aliases. */
    { s16 v = (s8)expected[0x0F]; sh(output + 8, 0); sh(output + 6, (u16)v); }
    sh(output + 10, lh(0x16));
    return 0;
}
void functest_st0d_func_8010964C(void) {
    static const unsigned outputs[] = {0x400, 0x348, 0x0C, 0x14, 0x158};
    u8 saved[WIN];
    FtGenHook *old = ft_hook_st06_func_8010C408;
    unsigned i, j;
    memcpy(saved, ps1ram + REC, WIN); ft_hook_st06_func_8010C408 = hook;
    for (seed = 0; seed < 256; seed++) for (j = 0; j < sizeof(outputs)/sizeof(outputs[0]); j++) {
        output = outputs[j]; calls = 0;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(seed * 13 + i * 41 + (i >> 4));
        memcpy(ps1ram + REC, expected, WIN); expected[0] |= 2;
        st0d__func_8010964C((StgRec *)(ps1ram + REC), (s16 *)(ps1ram + REC + output));
        FT_CHECK(calls == 1 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_hook_st06_func_8010C408 = old; memcpy(ps1ram + REC, saved, WIN);
}
