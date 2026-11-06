/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 8010B3F4 ORs 2 into byte +0 (delay slot), calls func_8002F9C4(rec, NULL), stores
 * 0x02000200 at +0x158, word 0x200 at +0x15C then halfword 0x4210 at +0x15E, calls
 * func_800322A8(rec, 1, 0), then stores 1 at +9, 0 at +0xA and bumps byte +0xD (read after
 * the call; the hook changes it to prove that). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__func_8010B3F4(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static u8 bump;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void stores(void) {
    const u32 w158 = 0x02000200u; const u16 h15C = 0x200, h15E = 0x4210;
    memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &h15C, 2); memcpy(expected + 0x15E, &h15E, 2);
}
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    calls++;
    if (calls == 1) {
        FT_CHECK(kind == FTG_F9C4 && a == rec && b == 0 && c == 0);
        snapshot();
        stores();
        return 0;
    }
    FT_CHECK(calls == 2 && kind == FTG_22A8 && a == rec && b == 1 && c == 0);
    snapshot();
    /* the counter byte is read after this call: change it here */
    expected[0xD] = bump; ps1ram[REC + 0xD] = bump;
    return 0;
}
void functest_st0b_func_8010B3F4(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    static const u8 zero[] = {0xA}, one[] = {9};
    u8 saved[sizeof(expected)]; unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 41 + k * 19 + 9);
        expected[0] = (u8)(k & 1 ? expected[0] | 2 : expected[0] & ~2);
        memcpy(ps1ram + REC, expected, sizeof(expected));
        expected[0] |= 2;
        bump = counts[k];
        calls = 0;
        st0b__func_8010B3F4((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 2);
        for (i = 0; i < sizeof(zero); i++) expected[zero[i]] = 0;
        for (i = 0; i < sizeof(one); i++) expected[one[i]] = 1;
        expected[0xD] = (u8)(counts[k] + 1);
        snapshot();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
