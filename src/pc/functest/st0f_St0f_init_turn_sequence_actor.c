/* DATA-OK: formula records and hand-derived call effects only.
 * PS1-layout: no conditional branches. Check the full record, including guards,
 * before every jal and at return; callee writes distinguish pre/post-call stores.
 * Height results include sign boundaries and nonzero upper halfwords. */
#include "ftcov.h"
#include "ovl/stgrec.h"
#include "memmap.h"
void __real_st0f__St0f_init_turn_sequence_actor(StgRec *);
#define REC 0x140010u
#define START (REC - 16u)
#define WIN 0x400u
static u8 expected[WIN];
static unsigned step, seed;
static s32 height;
static void put16(unsigned o, u32 v) { ftc_put16(expected, 16 + o, v); }
static void put32(unsigned o, u32 v) { ftc_put32(expected, 16 + o, v); }
static void effect16(unsigned o, u32 v) {
    put16(o, v); ftc_put16(ps1ram + REC, o, v);
}
static void effect8(unsigned o, u8 v) { expected[16 + o] = ps1ram[REC + o] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(expected, ps1ram + START, WIN) == 0);
    FT_CHECK(a == ftc_p(REC));
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
        effect8(0, (u8)(seed ^ 0x5B)); effect16(0x64, 0xCAFE);
        effect16(0x56, ~seed);
        put32(0x158, 0x02000200); put32(0x15C, 0x42100200); put32(0x78, 0);
    } else if (step == 1) {
        FT_CHECK(kind == FTG_8E6C && b == 0 && c == 0);
        effect16(0x14, 0x8123 + seed); effect16(0x18, 0xFF00 + seed);
        put16(0x16, (u32)height); put32(0x20, (u32)height << 16);
        put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0); put32(0x10, (PS1_KSEG0_BASE | 0x1060F8));
    } else {
        FT_CHECK(step == 2 && kind == FTG_22A8 && b == 0 && c == 0);
        effect8(9, 0xD5); effect8(10, 0xF1); effect16(0x6E, seed + 0x8000);
        expected[16 + 10] = 0;
    }
    step++;
    return kind == FTG_8E6C ? height : 0;
}
void functest_st0f_St0f_init_turn_sequence_actor(void) {
    static const u32 heights[] = {0, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, 0xFFFF8001};
    u8 saved[WIN];
    FtGenHook *saved_hook = ft_gen_hook;
    memcpy(saved, ps1ram + START, WIN); ft_gen_hook = call;
    for (seed = 0; seed < 256; seed++) {
        height = (s32)heights[seed % (sizeof(heights) / sizeof(heights[0]))];
        ftc_fill(expected, WIN, seed);
        memcpy(ps1ram + START, expected, WIN);
        put16(0x64, 0x80); put16(0x54, 0); put16(0x58, 0); put16(0x348, ftc_get16(expected, 16 + 0x56));
        expected[16] |= 2; step = 0;
        __real_st0f__St0f_init_turn_sequence_actor((StgRec *)(ps1ram + REC));
        FT_CHECK(step == 3);
        FT_CHECK(memcmp(expected, ps1ram + START, WIN) == 0);
    }
    ft_gen_hook = saved_hook; memcpy(ps1ram + START, saved, WIN);
}
