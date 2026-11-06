/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 80102A88 calls func_8002F9C4(rec, NULL), then stores 0x42100200 at +0x15C and
 * 0x02000200 at +0x158, sets the overlay words D_80109910 / D_80109914 to the addresses
 * D_80105164 / D_801051E8, and bumps byte +8 (lbu/addiu/sb, wraps at 0xFF). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1e__func_80102A88(StgRec *);
#define REC 0x140000u
#define G1 0x109910u
#define G2 0x109914u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_F9C4 && calls++ == 0);
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
    snapshot(); return 0;
}
void functest_st1e_func_80102A88(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    const u32 w158 = 0x02000200u, w15C = 0x42100200u, poison = 0xA5A5A5A5u;
    const u32 want1 = PS1_KSEG0_BASE | 0x105164u, want2 = PS1_KSEG0_BASE | 0x1051E8u;
    u8 saved[sizeof(expected)], sg[8]; unsigned k, i; u32 got1, got2;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    memcpy(sg, ps1ram + G1, 4); memcpy(sg + 4, ps1ram + G2, 4);
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 41 + k * 11 + 5);
        expected[8] = counts[k]; memcpy(ps1ram + REC, expected, sizeof(expected));
        memcpy(ps1ram + G1, &poison, 4); memcpy(ps1ram + G2, &poison, 4);
        calls = 0;
        st1e__func_80102A88((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 1);
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
        expected[8] = (u8)(counts[k] + 1); snapshot();
        memcpy(&got1, ps1ram + G1, 4); memcpy(&got2, ps1ram + G2, 4);
        FT_CHECK(got1 == want1); FT_CHECK(got2 == want2);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
    memcpy(ps1ram + G1, sg, 4); memcpy(ps1ram + G2, sg + 4, 4);
}
