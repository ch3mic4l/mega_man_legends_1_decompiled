/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 801030BC stores 0x02000200 at +0x158 and 0x42100200 at +0x15C, ORs 2 into byte +0
 * (the sb sits in the jal delay slot), calls func_8002F9C4(rec, NULL), func_800322A8(rec, 2, 0)
 * and func_801033C8(rec, rec + 0x4E0, 0xB), then reads +0xD, stores 3 at +9, 0 at +0xA and
 * +0xD + 1 at +0xD. The hooks scribble on +9/+0xA/+0xD to prove the reads and stores follow the calls. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__func_801030BC(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static u8 last_d, final_d;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void scribble(u8 v, u8 d) {
    expected[9] = expected[0xA] = v; expected[0xD] = d;
    ps1ram[REC + 9] = ps1ram[REC + 0xA] = v; ps1ram[REC + 0xD] = d;
    last_d = d;
}
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    calls++;
    FT_CHECK(a == rec);
    snapshot();
    if (calls == 1) {
        FT_CHECK(kind == FTG_F9C4 && b == 0);
        scribble(0x5A, (u8)(last_d ^ 0x11));
    } else if (calls == 2) {
        FT_CHECK(kind == FTG_22A8 && b == 2 && c == 0);
        scribble(0xC3, (u8)(last_d ^ 0x22));
    } else {
        FT_CHECK(calls == 3 && kind == FTG_ST0B_33C8 && b == (long long)(uintptr_t)(ps1ram + REC + 0x4E0) && c == 0xB);
        scribble(0x96, final_d);
    }
    return 0;
}
void functest_st0b_func_801030BC(void) {
    static const u8 f00s[] = {0, 2, 0xFD, 0xFF};
    static const u8 ds[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    const u32 w158 = 0x02000200u, w15C = 0x42100200u;
    u8 saved[sizeof(expected)]; unsigned k, i;
    FtGenHook *saved_hook = ft_gen_hook;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(ds); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 29 + k * 17 + 3);
        expected[0] = f00s[k % sizeof(f00s)]; last_d = (u8)(ds[k] ^ 0x3C); final_d = ds[k];
        memcpy(ps1ram + REC, expected, sizeof(expected));
        expected[0] = (u8)(expected[0] | 2);
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
        calls = 0;
        st0b__func_801030BC((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 3);
        expected[9] = 3; expected[0xA] = 0; expected[0xD] = (u8)(last_d + 1);
        snapshot();
    }
    ft_gen_hook = saved_hook;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
