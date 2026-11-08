/* DATA-OK: synthetic records and descriptor tables; no game data.
 * PS1-layout: the 412-byte family has no conditional branch. Its four calls
 * are F9C4, 8E6C, 6478, then the overlay's five-argument rotation helper.
 * Compare the entire record at each call and after return. Callees alter the
 * position, heading, extents and descriptor index to test the asm's reloads. */
#include "ftcov.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
extern u32 D_80098844;
#define REC 0x140000u
#define WIN 0x2400u
static u8 expected[WIN];
static unsigned step, seed, copy_index;
static s32 height;
static int active;
static const u16 rotated[4] = {0xFFF1, 0x8003, 0x7FFD, 0xA169};
static void put16(unsigned o, u32 v) { ftc_put16(expected, o, v); }
static void put32(unsigned o, u32 v) { ftc_put32(expected, o, v); }
static void effect16(unsigned o, u32 v) {
    put16(o, v); ftc_put16(ps1ram + REC, o, v);
}
static void effect8(unsigned o, u8 v) { expected[o] = ps1ram[REC + o] = v; }
static void compare(void) { FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0); }
static void *rotation(unsigned which, void *out, s32 yaw, s16 x, s16 y, s32 z) {
    FT_CHECK(active && which == copy_index && step == 3);
    compare();
    FT_CHECK(yaw == (s16)(0x8000u + seed));
    FT_CHECK(x == (s16)(0xFFE0u + seed) && y == (s16)(0x8001u + seed));
    FT_CHECK(z == (s16)(0xFFFFu - seed));
    effect16(0x14, 0xFFF0u + seed); effect16(0x16, 0x7FF0u + seed);
    effect16(0x18, 0x8000u + seed); effect8(2, (u8)(255 - seed));
    memcpy(out, rotated, sizeof(rotated));
    memcpy(expected + 0x310, rotated, sizeof(rotated));
    put16(0x310, rotated[0] + ftc_get16(expected, 0x14));
    put16(0x312, rotated[1] + ftc_get16(expected, 0x16));
    put16(0x314, rotated[2] + ftc_get16(expected, 0x18));
    expected[9] = 0;
    put16(0x6E, expected[0x1000 + expected[2] * 16 + 8]);
    put16(0xB0, ftc_get16(expected, 0x6E)); put16(0xB2, ftc_get16(expected, 0x6E));
    step++;
    return out;
}
void __real_st00__func_80106974(StgRec *);
StgPos *__real_st00__func_801074F0(StgPos *, s32, s16, s16, s16);
StgPos *st00__func_801074F0(StgPos *out, s32 yaw, s16 x, s16 y, s16 z) {
    return active ? rotation(0, out, yaw, x, y, z) : __real_st00__func_801074F0(out, yaw, x, y, z);
}
void __real_st09__func_80109FA0(StgRec *);
void *__real_st09__func_8010AB1C(void *, s32, s16, s16, s32);
void *st09__func_8010AB1C(void *out, s32 yaw, s16 x, s16 y, s32 z) {
    return active ? rotation(1, out, yaw, x, y, z) : __real_st09__func_8010AB1C(out, yaw, x, y, z);
}
void __real_st0e__func_801012F0(StgRec *);
void *__real_st0e__func_80101E6C(void *, s32, s16, s16, s32);
void *st0e__func_80101E6C(void *out, s32 yaw, s16 x, s16 y, s32 z) {
    return active ? rotation(2, out, yaw, x, y, z) : __real_st0e__func_80101E6C(out, yaw, x, y, z);
}
void __real_st13__func_8010B9F0(StgRec *);
void *__real_st13__func_8010C56C(void *, s32, s16, s16, s32);
void *st13__func_8010C56C(void *out, s32 yaw, s16 x, s16 y, s32 z) {
    return active ? rotation(3, out, yaw, x, y, z) : __real_st13__func_8010C56C(out, yaw, x, y, z);
}
void __real_st14__func_801080F4(StgRec *);
void *__real_st14__func_80108C70(void *, s32, s16, s16, s32);
void *st14__func_80108C70(void *out, s32 yaw, s16 x, s16 y, s32 z) {
    return active ? rotation(4, out, yaw, x, y, z) : __real_st14__func_80108C70(out, yaw, x, y, z);
}
void __real_st1a__func_8010CA38(StgRec *);
void *__real_st1a__func_8010D5B4(void *, s32, s16, s16, s32);
void *st1a__func_8010D5B4(void *out, s32 yaw, s16 x, s16 y, s32 z) {
    return active ? rotation(5, out, yaw, x, y, z) : __real_st1a__func_8010D5B4(out, yaw, x, y, z);
}
void __real_st1d__func_8011309C(StgRec *);
void *__real_st1d__func_80113C18(void *, s32, s16, s16, s32);
void *st1d__func_80113C18(void *out, s32 yaw, s16 x, s16 y, s32 z) {
    return active ? rotation(6, out, yaw, x, y, z) : __real_st1d__func_80113C18(out, yaw, x, y, z);
}
/* Each copy's own descriptor table and script address, by copy index. */
typedef struct { u32 table, script; } Copy;
static const Copy copies[] = {
    {(PS1_KSEG0_BASE | 0x11C048), (PS1_KSEG0_BASE | 0x11C03C)},
    {(PS1_KSEG0_BASE | 0x11DFE4), (PS1_KSEG0_BASE | 0x11DFD8)},
    {(PS1_KSEG0_BASE | 0x1102BC), (PS1_KSEG0_BASE | 0x1102B0)},
    {(PS1_KSEG0_BASE | 0x118468), (PS1_KSEG0_BASE | 0x11845C)},
    {(PS1_KSEG0_BASE | 0x115B1C), (PS1_KSEG0_BASE | 0x115B10)},
    {(PS1_KSEG0_BASE | 0x131E38), (PS1_KSEG0_BASE | 0x131E2C)},
    {(PS1_KSEG0_BASE | 0x1155EC), (PS1_KSEG0_BASE | 0x1155E0)},
};
static long long call(int kind, long long a, long long b, long long c) {
    compare();
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4 && a == ftc_p(REC) && b == 0 && c == 0);
        effect8(0, (u8)(seed ^ 0x5B)); effect16(0x54, 0x1234);
        put32(0x158, 0x02000200); put32(0x15C, 0x42100200);
    } else if (step == 1) {
        FT_CHECK(kind == FTG_8E6C && a == ftc_p(REC) && b == 0 && c == 0);
        effect16(0x14, 0x8123 + seed); effect16(0x18, 0xFF00 + seed);
        put16(0x16, (u32)height); put32(0x20, (u32)height << 16);
        put32(0x78, copies[copy_index].table); put32(0x10, copies[copy_index].script);
        put16(0x44, 10); put16(0x46, 0); put16(0x48, 0);
        expected[0x74] = 0; put16(0x308, 0);
        memcpy(expected + 0x310, expected + 0x14, 8);
        put16(0x318, -0x30); put16(0x31A, -0x48); put16(0x31E, 0x48);
        put16(0x31C, 0); put32(0x30C, 0x08880000); put16(0x30A, 0);
    } else {
        FT_CHECK(step == 2 && kind == FTG_6478 && a == ftc_p(REC + 0x328) && b == 0 && (s32)c == -0x60);
        effect16(0x56, 0x8000u + seed);
        effect16(0x318, 0xFFE0u + seed); effect16(0x31A, 0x8001u + seed);
        effect16(0x31C, 0xFFFFu - seed);
    }
    step++;
    return kind == FTG_8E6C ? height : 0;
}
static void run_case(unsigned which, void (*run)(StgRec *)) {
    static const u32 heights[] = {0, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, 0xFFFF8001};
    u8 saved[WIN];
    u32 saved_root = D_80098844;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned i;
    memcpy(saved, ps1ram + REC, WIN);
    copy_index = which; ft_gen_hook = call; active = 1;
    for (seed = 0; seed < 256; seed++) {
        height = (s32)heights[seed % (sizeof(heights) / sizeof(heights[0]))];
        ftc_fill(expected, WIN, seed);
        for (i = 0; i < 256; i++) {
            put32(0x800 + i * 4, PS1_KSEG0_BASE | (REC + 0x1000 + i * 16));
            expected[0x1000 + i * 16 + 8] = (u8)(i ^ 0xA7);
        }
        D_80098844 = PS1_KSEG0_BASE | (REC + 0x800);
        memcpy(ps1ram + REC, expected, WIN);
        put16(0x54, 0); put16(0x58, 0); put16(0x64, 0x40); expected[0] |= 6;
        step = 0;
        run((StgRec *)(ps1ram + REC));
        FT_CHECK(step == 4); compare();
    }
    active = 0; ft_gen_hook = saved_hook; D_80098844 = saved_root;
    memcpy(ps1ram + REC, saved, WIN);
}
/* The six other copies have the st00 asm word for word (relocations aside). */
void functest_st00_func_80106974(void) {
    run_case(0, __real_st00__func_80106974);
    run_case(1, __real_st09__func_80109FA0);
    run_case(2, __real_st0e__func_801012F0);
    run_case(3, __real_st13__func_8010B9F0);
    run_case(4, __real_st14__func_801080F4);
    run_case(5, __real_st1a__func_8010CA38);
    run_case(6, __real_st1d__func_8011309C);
}
