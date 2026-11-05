/* DATA-OK: synthetic PS1-layout image; 212-byte asm. Zero state calls
 * animation 12, sets pos=(20,0,-70), clears rotation, calls row 23 then
 * 32488, and increments reloaded state. Scene 0x8E calls row 26, then
 * reloaded scene 0xA5 calls row 23. Full call images check stores and order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__func_8011680C(StgRec *);
extern s32 D_800C4C58;
#define WIN 0x600
static u8 *active, expected[WIN];
static struct { int kind; long long b, c; s32 scene; u8 image[WIN]; } calls[5];
static unsigned count, cursor, mode;
static s32 scene;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
/* Deterministic opaque-call effects, shared only by the model and its stand-in. */
static s32 effects(u8 *p, s32 event, unsigned n) {
    if (mode == 0) return event;
    p[0xA] = (u8)(mode == 4 ? 255 : 182 + n * 73); /* PS1-layout */
    p[0xD] = (u8)(mode == 4 ? 255 : mode + n * 91); /* PS1-layout */
    p[0x118] ^= 0xA9; p[0x4E3] ^= 0x5A; /* PS1-layout */
    p[0x14] ^= 0x69; p[0x54] ^= 0x96; /* PS1-layout */
    if (mode == 2) event = n == 3 ? 0xA5 : 0x8E;
    if (mode == 3) event = 0xA5;
    if (mode == 1) event = n == 0 ? 0xA5 : 0;
    return event;
}
static void emit(int kind, long long b, long long c) {
    FT_CHECK(count < 5);
    calls[count].kind = kind; calls[count].b = b; calls[count].c = c;
    calls[count].scene = scene; memcpy(calls[count].image, expected, WIN);
    scene = effects(expected, scene, count++);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(D_800C4C58 == calls[cursor].scene && memcmp(active, calls[cursor].image, WIN) == 0);
    D_800C4C58 = effects(active, D_800C4C58, cursor++);
    return 0;
}
void functest_st06_func_8011680C(void) {
    static const s32 events[] = {0, 0x8D, 0x8E, 0x8F, 0xA4, 0xA5, 0xA6, 0x1008E, 0x100A5, -0x8E};
    u8 saved[WIN];
    s32 oldscene = D_800C4C58;
    FtGenHook *oldhook = ft_gen_hook;
    unsigned state, e, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN);
    ft_gen_hook = call;
    for (state = 0; state < 256; state++) for (e = 0; e < sizeof events / sizeof events[0]; e++) for (mode = 0; mode < 5; mode++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + state * 13 + e * 7 + mode);
        expected[0xA] = (u8)state;
        memcpy(active, expected, WIN);
        D_800C4C58 = scene = events[e]; count = cursor = 0;
        if (state == 0) {
            emit(FTG_22A8, 12, 0);
            put16(expected + 0x14, 20); put16(expected + 0x16, 0); put16(expected + 0x18, (u16)-70);
            put16(expected + 0x54, 0); put16(expected + 0x56, 0); put16(expected + 0x58, 0);
            emit(FTG_ST06_6A8C, (long long)(intptr_t)(active + 0x4E0), 23);
            emit(FTG_2488, 0, 0); expected[0xA]++;
        }
        if (scene == 0x8E) emit(FTG_ST06_6A8C, (long long)(intptr_t)(active + 0x4E0), 26);
        if (scene == 0xA5) emit(FTG_ST06_6A8C, (long long)(intptr_t)(active + 0x4E0), 23);
        st06__func_8011680C((StgRec *)active);
        FT_CHECK(cursor == count && D_800C4C58 == scene && memcmp(active, expected, WIN) == 0);
    }
    ft_gen_hook = oldhook; D_800C4C58 = oldscene;
    memcpy(active, saved, WIN);
}
