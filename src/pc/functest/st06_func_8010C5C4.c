/* DATA-OK: synthetic record. Assembly model has two ordered calls and no data
 * branches: bank setup sees the first stores; the height probe sees draw words.
 * Position takes the low half of its result; fixed-point Y is shifted by 16. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st06__func_8010C5C4(StgRec *);
extern u8 D_80125178[];
#define REC 0x140000u
#define SIZE 0x580u
static u8 expected[SIZE];
static unsigned calls;
static s32 height;
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void p32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    unsigned i;
    FT_CHECK((void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    FT_CHECK(kind == (calls == 0 ? FTG_F9C4 : FTG_8E6C) && calls < 2);
    /* Callee writes canaries: verify later stores replace exactly their widths. */
    for (i = 0; i < SIZE; i += 7) expected[i] = ps1ram[REC + i] = (u8)(i * 31 + calls + 0x93);
    if (calls++ == 0) {
        p32(0x158, 0x02000200); p32(0x15C, 0x200); p16(0x15E, 0x4210);
        p32(0x78, PS1_A(D_80125178));
        return 0;
    }
    p16(0x16, (u16)height); p32(0x20, (u32)height << 16);
    p16(0x360, 10); p16(0x44, 0x80); p16(0x6E, 0); p16(0xB0, 0); p16(0xB2, 0);
    p32(0x10, 0); p16(0x362, 0); p16(0x364, 0); expected[0x74] = 0;
    p32(0x348, 0); p32(0x34C, 0); p16(0x46, 0); p16(0x48, 0);
    p32(0x350, 0); p32(0x354, 0x80); expected[9] = 0; expected[0xC] = 0;
    return height;
}
void functest_st06_func_8010C5C4(void) {
    static const s32 heights[] = {0, 1, -1, 0x7FFF, -32768, 0x10001, -65537, 0x12345678};
    u8 saved[SIZE]; unsigned h, seed, i;
    memcpy(saved, ps1ram + REC, SIZE); ft_gen_hook = hook;
    for (h = 0; h < sizeof(heights)/sizeof(*heights); h++) for (seed = 0; seed < 4; seed++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 41 + seed * 73);
        memcpy(ps1ram + REC, expected, SIZE);
        p16(0x54, 0); p16(0x58, 0); p16(0x64, 0x40); expected[0] |= 2;
        height = heights[h]; calls = 0;
        st06__func_8010C5C4((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 2 && memcmp(ps1ram + REC, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL; memcpy(ps1ram + REC, saved, SIZE);
}
