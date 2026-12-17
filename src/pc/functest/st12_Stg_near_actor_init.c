/* DATA-OK: synthetic PS1-layout image; model of the 448-byte asm.
 * Covers f03 zero/nonzero, every kind byte through all scale comparisons,
 * every f0D mode/radius bit pattern, complete eight-byte position copy,
 * all init stores and F9C4 -> animation 0 -> near-step call order. Callback
 * changes force post-call kind/position/heading reads and preserved effects. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st12__Stg_near_actor_init(StgRec *);
extern u8 St12_near_actor_reach_box[];
#define WIN 0x600
static u8 *active, expected[WIN];
static struct { int kind; long long b; u8 image[WIN]; } calls[3];
static unsigned count, cursor, mode;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void effects(u8 *p, unsigned n) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0; i < WIN; i++) p[i] ^= (u8)(i * 17 + n * 31 + mode);
}
static void emit(int kind, long long b) {
    FT_CHECK(count < 3);
    calls[count].kind = kind; calls[count].b = b;
    memcpy(calls[count].image, expected, WIN); effects(expected, count++);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == calls[cursor].b && c == 0);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
    return 0;
}
void functest_st12_Stg_near_actor_init(void) {
    static const u8 models[] = {0, 1, 127, 128, 255};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned kind, m, bits, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); ft_gen_hook = call;
    for (kind = 0; kind < 256; kind++) for (m = 0; m < sizeof models; m++)
        for (bits = 0; bits < 256; bits++) for (mode = 0; mode < 4; mode++) {
            unsigned k;
            u32 size_a, size_b;
            for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + kind * 13 + m * 7 + bits + mode);
            expected[2] = (u8)kind; expected[3] = models[m]; expected[0xD] = (u8)bits;
            memcpy(active, expected, WIN); count = cursor = 0;
            expected[0] |= 2;
            emit(FTG_F9C4, models[m] ? (long long)(intptr_t)(active + 3) : 0);
            k = expected[2];
            switch (k) {
            case 0x26: size_a = 0x01D701D7; size_b = 0x1D7; break;
            case 0x24: case 0x30: case 0x42: case 0x53: case 0x5C: case 0x44:
                size_a = 0x021A021A; size_b = 0x21A; break;
            case 0x5E: size_a = 0x020001C0; size_b = 0x180; break;
            default: size_a = 0x02000200; size_b = 0x200; break;
            }
            put32(expected + 0x158, size_a); put32(expected + 0x15C, size_b); put16(expected + 0x15E, 0x4210);
            put16(expected + 0x348, 2); put16(expected + 0x350, 0);
            put16(expected + 0x368, expected[0xD] & 16 ? 10000 : 5000);
            memcpy(expected + 0x354, expected + 0x14, 8); memcpy(expected + 0x352, expected + 0x56, 2);
            put32(expected + 0x10, PS1_A(St12_near_actor_reach_box));
            put16(expected + 0x54, 0); put16(expected + 0x58, 0); put16(expected + 0x44, 0); put16(expected + 0x48, 0);
            put16(expected + 0x6E, 0); put16(expected + 0xB0, 0); put16(expected + 0xB2, 0); put32(expected + 0x78, 0);
            expected[8] = 1; expected[0xA] = 0; expected[0xB] = 0; expected[9] = expected[0xD] & 7;
            emit(FTG_22A8, 0); emit(FTG_ST12_NEAR_STEP, 0);
            st12__Stg_near_actor_init((StgRec *)active);
            FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        }
    ft_gen_hook = oldhook;
    memcpy(active, saved, WIN);
}
