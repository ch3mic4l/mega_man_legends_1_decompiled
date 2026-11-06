/* DATA-OK: patterned synthetic record.
 * Asm 1CB8 stores 0x02000200 at +0x158 and 0x42100200 at +0x15C, bumps
 * byte +8 (in the call's delay slot), then calls func_80101E3C(rec). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1e__func_80101CB8(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_ST1E_1E3C && calls++ == 0);
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
    snapshot(); return 0;
}
void functest_st1e_func_80101CB8(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    const u32 w158 = 0x02000200u, w15C = 0x42100200u;
    u8 saved[sizeof(expected)]; unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 29 + k * 7 + 3);
        expected[8] = counts[k]; memcpy(ps1ram + REC, expected, sizeof(expected));
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
        expected[8] = (u8)(counts[k] + 1);
        calls = 0;
        st1e__func_80101CB8((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 1); snapshot();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
