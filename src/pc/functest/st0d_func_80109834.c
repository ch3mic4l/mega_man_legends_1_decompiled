/* DATA-OK: synthetic full records only. PS1-layout offsets follow the asm's
 * copies, initialization branch, call-boundary stores and animation tail.
 * Both branch outcomes, byte wraparound and post-callee reloads are checked. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st0d__func_80109834(ObjHdr *);
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned phase, state, seed;
static void sw(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    unsigned i;
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0);
        for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 17 + seed);
        expected[8] = (u8)seed;
        memcpy(ps1ram + REC, expected, WIN);
        sw(0x15C, 0x42100200); sw(0x158, 0x02000200); sw(0x78, 0);
        expected[0xAC] = 0; expected[0xAD] = 0xFF; expected[8]++;
        phase = 1;
    } else {
        FT_CHECK(phase == 1 && kind == (state == 0 ? FTG_22A8 : FTG_2488));
        FT_CHECK(b == (state == 0 ? expected[0xAC] : 0));
        expected[0xAC] ^= 0x55; expected[0xAD] ^= 0xAB; expected[8] ^= 0xCC;
        memcpy(ps1ram + REC, expected, WIN); phase = 2;
    }
    return 0;
}
void functest_st0d_func_80109834(void) {
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned i;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = hook;
    for (state = 0; state < 256; state++) for (seed = 0; seed < 256; seed += 17) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(seed + state * 13 + i * 43);
        expected[8] = (u8)state; expected[0xAC] = (u8)seed; expected[0xAD] = (u8)~seed;
        memcpy(ps1ram + REC, expected, WIN);
        memcpy(expected + 0x2C, expected + 0x14, 8);
        memcpy(expected + 0x34, expected + 0x1C, 16);
        memcpy(expected + 0x5C, expected + 0x54, 8);
        expected[0xAD] = expected[0xAC]; phase = 1;
        if (state == 0) { expected[0] |= 2; phase = 0; }
        st0d__func_80109834((ObjHdr *)(ps1ram + REC));
        FT_CHECK(phase == 2 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + REC, saved, WIN);
}
