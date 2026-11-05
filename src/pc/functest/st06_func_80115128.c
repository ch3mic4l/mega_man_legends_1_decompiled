/* DATA-OK: synthetic PS1-layout image; 176-byte asm. OR 6 precedes
 * F9C4; size/tint, zeros, and animation 16 precede the f0C == 255 branch.
 * That branch clears the +8 word and writes state 6; its other arm only
 * increments f08. The +0x0C word is always cleared. Call images and opaque
 * effects check both arms, reloads, byte wraparound and preserved neighbors. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__func_80115128(StgRec *);

#define WIN 0x600
static u8 *active, expected[WIN];
static struct { int kind; s32 b, c; u8 image[WIN]; } calls[3];
static unsigned count, cursor, mode;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void effects(u8 *p, unsigned n) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0x158; i < 0x160; i++) p[i] ^= (u8)(0x57 + n);
    for (i = 0x14; i < 0x2C; i++) p[i] ^= (u8)(0x89 + n);
    for (i = 0x54; i < 0x5C; i++) p[i] ^= (u8)(0x39 + n);
    p[0x78] ^= 0x6A; p[0x10] ^= 0x96; p[0x44] ^= 0x31; /* PS1-layout */
    p[0x4C] ^= 0x72; p[0x4E] ^= 0x39; p[0x50] ^= 0x4A; /* PS1-layout */
    p[0x08] = mode == 3 ? 255 : (u8)(182 + n * 73); /* PS1-layout */
    p[0x0C] = mode == 1 ? 255 : 254; /* PS1-layout */
    p[0x0D] ^= 0xAA; p[0xFC] ^= 0xC5; p[0x4E3] ^= 0x69; /* PS1-layout */
}
static void emit(int kind, s32 b, s32 c) {
    FT_CHECK(count < 3);
    calls[count].kind = kind; calls[count].b = b; calls[count].c = c;
    memcpy(calls[count].image, expected, WIN);
    effects(expected, count++);
    
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
    
    return 0;
}
void functest_st06_func_80115128(void) {
    static const u8 states[] = {0, 1, 127, 128, 254, 255};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned a, b, i;
    
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); ft_gen_hook = call;
    for (a = 0; a < sizeof states; a++) for (b = 0; b < 256; b++) for (mode = 0; mode < 4; mode++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + a * 13 + b * 7 + mode);
        expected[8] = states[a]; expected[0xC] = (u8)b;
        memcpy(active, expected, WIN); count = cursor = 0;
        expected[0] |= 6; emit(FTG_F9C4, 0, 0);
        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
        put32(expected + 0x78, 0); put32(expected + 0x10, 0);
        put16(expected + 0x44, 0); put16(expected + 0x46, 0); put16(expected + 0x48, 0);
        put16(expected + 0x4C, 0); put16(expected + 0x4E, 0); put16(expected + 0x50, 0);
        emit(FTG_22A8, 16, 0);
        if (expected[0xC] == 255) { put32(expected + 8, 0); expected[8] = 6; }
        else expected[8]++;
        put32(expected + 0xC, 0);
        st06__func_80115128((StgRec *)active);
        FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        
    }
    ft_gen_hook = oldhook;
    
    memcpy(active, saved, WIN);
}
