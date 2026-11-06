/* DATA-OK: patterned synthetic record and scene byte; offsets read from the asm.
 * Asm 8010522C (and its twin 801074A4) does nothing unless byte +0xA is 0. Then: 0x02000200 at
 * +0x158, word 0x200 at +0x15C, half 0x4210 at +0x15E, half 0x400 at +0x56, byte +0 |= 2 (in the
 * jal delay slot); func_8002F9C4(rec, rec + 3), func_800322A8(rec, 8, 0), func_80032538(rec),
 * func_800334C4(rec); then +0xD and +0xA (both read after the calls) are incremented and, if the
 * byte D_800C4C50 (read last) is 5, +9 = 4 and +0xA = 0. The hooks rewrite the bytes read later. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__func_8010522C(StgRec *);
void st19__func_801074A4(StgRec *);
extern u8 D_800C4C50;
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static u8 mode, final_d, final_a;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static void scramble(void) { /* bytes read after the calls: changed by every callee */
    poke(9, (u8)(0x40 + calls)); poke(0xA, (u8)(0x50 + calls)); poke(0xD, (u8)(0x60 + calls));
    D_800C4C50 = (u8)(mode ^ 5);
}
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    FT_CHECK(calls < 3 && a == rec && c == 0);
    snapshot();
    if (calls == 0) FT_CHECK(kind == FTG_F9C4 && b == (long long)(uintptr_t)(ps1ram + REC + 3));
    else if (calls == 1) FT_CHECK(kind == FTG_22A8 && b == 8);
    else FT_CHECK(kind == FTG_2538 && b == 0);
    scramble();
    calls++;
    return 0;
}
static void pose(u8 *r) {
    FT_CHECK(calls == 3 && r == ps1ram + REC);
    snapshot();
    poke(9, 0x77); poke(0xA, final_a); poke(0xD, (u8)final_d);
    D_800C4C50 = mode;
    calls++;
}
static void run(void (*fn)(StgRec *)) {
    static const u8 states[] = {0, 1, 0x80, 0xFF};
    static const u8 modes[] = {0, 4, 5, 6, 0xFF};
    static const u8 vals[] = {0, 1, 0x7F, 0xFF};
    unsigned s, m, k, i;
    for (s = 0; s < sizeof(states); s++) for (m = 0; m < sizeof(modes); m++) for (k = 0; k < sizeof(vals); k++) {
        mode = modes[m]; final_d = vals[k]; final_a = vals[(k + m) % sizeof(vals)];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 31 + s * 5 + m * 7 + k * 17 + 1);
        expected[0xA] = states[s];
        memcpy(ps1ram + REC, expected, sizeof(expected));
        D_800C4C50 = (u8)(mode ^ 5); /* the entry mode is never the final one */
        calls = 0;
        if (states[s] == 0) { /* the stores before the first call */
            const u32 w158 = 0x02000200u, w15C = 0x42100200u;
            const u16 h56 = 0x400;
            memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
            memcpy(expected + 0x56, &h56, 2); expected[0] |= 2;
        }
        fn((StgRec *)(ps1ram + REC));
        if (states[s] != 0) { FT_CHECK(calls == 0); snapshot(); continue; }
        FT_CHECK(calls == 4);
        expected[0xD] = (u8)(final_d + 1);
        expected[0xA] = mode == 5 ? 0 : (u8)(final_a + 1);
        if (mode == 5) expected[9] = 4;
        snapshot();
    }
}
static void with_hooks(void (*fn)(StgRec *)) {
    u8 saved[sizeof(expected)];
    const u8 saved_mode = D_800C4C50;
    FtGenHook *saved_hook = ft_gen_hook;
    FtPoseAngles *saved_pose = ft_hook_func_800334C4;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call; ft_hook_func_800334C4 = pose;
    run(fn);
    ft_gen_hook = saved_hook; ft_hook_func_800334C4 = saved_pose;
    D_800C4C50 = saved_mode;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
void functest_st19_func_8010522C(void) { with_hooks(st19__func_8010522C); }
void functest_st19_func_801074A4(void) { with_hooks(st19__func_801074A4); }
