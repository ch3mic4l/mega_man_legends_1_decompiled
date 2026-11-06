/* DATA-OK: synthetic PS1-layout records, expectations from the original asm.
 * Complete snapshots verify every store visible before each opaque call and
 * at return, ordered calls and arguments. Adversarial stand-ins alter the
 * record to catch reordered/omitted stores and cached values. Heights cover
 * signed/unsigned halfword limits and upper bits; byte state wraps at 255. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st12__func_801045E4(u8 *);
extern u8 D_80109388[];
#define WIN 0x600
static u8 *active, expected[WIN];
static struct { int kind; long long a, b, c; u8 image[WIN];  } calls[4];
static unsigned count, cursor, mode;
static s32 height;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void effects(u8 *p, unsigned n) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0; i < WIN; i++) p[i] ^= (u8)(i * 17 + n * 31 + mode);
    p[8] = mode == 3 ? 255 : (u8)(182 + n * 73); /* PS1-layout */
}
static void emit(int kind, long long a, long long b, long long c) {
    FT_CHECK(count < 4);
    calls[count].kind = kind; calls[count].a = a; calls[count].b = b; calls[count].c = c;
    memcpy(calls[count].image, expected, WIN);
    effects(expected, count++);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && a == calls[cursor].a && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
    return kind == FTG_8E6C ? height : 0;
}
void functest_st12_func_801045E4(void) {
    static const s32 heights[] = {0, 1, -1, 32767, -32768, 65535, 65536, 0x12348001, (s32)(1u << 31)};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned a, h, i;

    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); ft_gen_hook = call;
    for (a = 0; a < 256; a++) for (h = 0; h < sizeof heights / sizeof heights[0]; h++) for (mode = 0; mode < 4; mode++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + a * 13 + h * 7 + mode);
        expected[8] = (u8)a; expected[0] = (u8)a; height = heights[h];
        memcpy(active, expected, WIN); count = cursor = 0;
        put16(expected + 0x54, 0); put16(expected + 0x58, 0); put16(expected + 0x64, 0x40);
        expected[0] |= 2; emit(FTG_F9C4, (long long)(intptr_t)active, 0, 0);
        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
        put32(expected + 0x78, PS1_A(D_80109388)); emit(FTG_8E6C, (long long)(intptr_t)active, 0, 0);
        put16(expected + 0x16, (u16)height); put32(expected + 0x20, (u32)(u16)height << 16);
        put16(expected + 0x360, 10); put16(expected + 0x44, 0x80);
        put16(expected + 0x6E, 0); put16(expected + 0xB0, 0); put16(expected + 0xB2, 0); put32(expected + 0x10, 0);
        put16(expected + 0x362, 0); put16(expected + 0x364, 0); expected[0x74] = 0;
        put32(expected + 0x348, 0); put32(expected + 0x34C, 0); put16(expected + 0x46, 0); put16(expected + 0x48, 0);
        put32(expected + 0x350, 0); put32(expected + 0x354, 0x80); expected[9] = expected[0xC] = 0;
        st12__func_801045E4(active);
        FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
    }
    ft_gen_hook = oldhook;

    memcpy(active, saved, WIN);
}
