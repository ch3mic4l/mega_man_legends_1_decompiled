/* DATA-OK: synthetic PS1-layout image; 280-byte asm. f08 == 0 performs
 * F9C4, size/tint/heading stores, animation 3 and a reloaded byte increment.
 * Every path chooses fFC from (scene & 7), copies all 8/16/8 bytes of the
 * three saved ranges, then calls 32488. Full snapshots cover every f08,
 * both mask results, high event bits and changed callee output. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__St06_step_scene_effect_model(StgFx *);
extern s32 D_800C4C58;
static s32 scene;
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
    if (mode != 0) scene = mode == 2 ? 4 : 3;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
    if (mode != 0) D_800C4C58 = mode == 2 ? 4 : 3;
    return 0;
}
void functest_st06_St06_step_scene_effect_model(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned a, b, i;
    s32 oldscene = D_800C4C58;
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); ft_gen_hook = call;
    for (a = 0; a < 256; a++) for (b = 0; b < 32; b++) for (mode = 0; mode < 4; mode++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + a * 13 + b * 7 + mode);
        expected[8] = (u8)a; D_800C4C58 = scene = (s32)(b < 16 ? b : (1u << 31) | b);
        memcpy(active, expected, WIN); count = cursor = 0;
        if (a == 0) {
            expected[0] |= 2; emit(FTG_F9C4, 0, 0);
            put32(expected + 0x158, 0x04000400); put32(expected + 0x15C, 0x400); put16(expected + 0x15E, 0x4210);
            put16(expected + 0x56, 0x8C0); emit(FTG_22A8, 3, 0); expected[8]++;
        }
        expected[0xFC] = ((u32)scene % 8) < 4 ? 1 : 11;
        memcpy(expected + 0x2C, expected + 0x14, 8);
        memcpy(expected + 0x34, expected + 0x1C, 16);
        memcpy(expected + 0x5C, expected + 0x54, 8);
        emit(FTG_2488, 0, 0);
        st06__St06_step_scene_effect_model((StgFx *)active);
        FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        FT_CHECK(D_800C4C58 == scene);
    }
    ft_gen_hook = oldhook;
    D_800C4C58 = oldscene;
    memcpy(active, saved, WIN);
}
