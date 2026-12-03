/* DATA-OK: synthetic PS1-layout record and four-byte animation rows.
 * The 364-byte asm branches on f09. Zero initializes flags/size/tint,
 * probes height, stores y/fixed y, uses row f08, resets f0D..f0F and
 * increments reloaded f09. Nonzero copies 8/16/8 bytes before 32488,
 * then scene byte 1 resets f09 and increments f08. C8CC always ends it.
 * Complete images at each call check stores and order. The height query
 * leaves position unchanged, consistent with its real read-only query. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__St06_init_scene_actor_wait_selector_1(StgRec *);
extern u8 St06_scene_actor_anim_rows[];
extern u8 D_800C4C51;
#define WIN 0x600
static u8 *active, expected[WIN], table[1024];
static struct { int kind; long long b, c; u8 scene, image[WIN]; } calls[4];
static unsigned count, cursor, mode;
static u8 scene;
static s32 height;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 get16(u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static u8 effects(u8 *p, u8 event, int kind) {
    unsigned i;
    if (mode == 0) return event;
    for (i = 0; i < WIN; i++) {
        /* Height does not write the position used by the following add. */
        if (kind != FTG_8E6C || i < 0x14 || i >= 0x1C) p[i] ^= (u8)(i * 17 + mode * 31);
    }
    p[8] = (u8)(mode == 3 ? 255 : 129); /* PS1-layout */
    p[9] = (u8)(mode == 3 ? 255 : 182); /* PS1-layout */
    event = mode == 2 ? 1 : 2;
    return event;
}
static void emit(int kind, long long b, long long c) {
    FT_CHECK(count < 4);
    calls[count].kind = kind; calls[count].b = b; calls[count].c = c;
    calls[count].scene = scene; memcpy(calls[count++].image, expected, WIN);
    scene = effects(expected, scene, kind);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(D_800C4C51 == calls[cursor].scene && memcmp(active, calls[cursor].image, WIN) == 0);
    FT_CHECK(memcmp(St06_scene_actor_anim_rows, table, sizeof table) == 0);
    D_800C4C51 = effects(active, D_800C4C51, kind); cursor++;
    return kind == FTG_8E6C ? height : 0;
}
void functest_st06_St06_init_scene_actor_wait_selector_1(void) {
    static const s32 heights[] = {0, 1, -1, 32767, -32768, 65535, 65536, 0x12348001, (s32)(1u << 31)};
    static const u16 ys[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    static const u8 scenes[] = {0, 1, 2, 127, 128, 255};
    u8 saved[WIN], saved_table[sizeof table], oldscene = D_800C4C51;
    FtGenHook *oldhook = ft_gen_hook;
    unsigned state, row, h, y, e, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); memcpy(saved_table, St06_scene_actor_anim_rows, sizeof table);
    for (i = 0; i < sizeof table; i++) table[i] = (u8)(i * 73 + (i / 4) * 31 + 17);
    memcpy(St06_scene_actor_anim_rows, table, sizeof table); ft_gen_hook = call;
    for (state = 0; state < 256; state++) for (row = 0; row < (state == 0 ? 256u : 1u); row++)
        for (h = 0; h < (state == 0 ? sizeof heights / sizeof heights[0] : 1u); h++)
            for (y = 0; y < (state == 0 ? sizeof ys / sizeof ys[0] : 1u); y++)
                for (e = 0; e < sizeof scenes; e++) for (mode = 0; mode < 4; mode++) {
                    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + state * 13 + row + h * 7 + mode);
                    expected[8] = state == 0 ? (u8)row : (u8)(state * 13); expected[9] = (u8)state;
                    put16(expected + 0x16, ys[y]);
                    memcpy(active, expected, WIN); count = cursor = 0;
                    D_800C4C51 = scene = scenes[e]; height = heights[h];
                    if (state == 0) {
                        u16 sum;
                        expected[0] |= 2; emit(FTG_F9C4, 0, 0);
                        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
                        put32(expected + 0x78, 0); emit(FTG_8E6C, 0, 0);
                        sum = (u16)(get16(expected + 0x16) + (u32)height);
                        put16(expected + 0x16, sum); put32(expected + 0x20, (u32)sum << 16);
                        emit(FTG_22A8, table[expected[8] * 4], table[expected[8] * 4 + 1]);
                        expected[0xD] = 0; expected[0xE] = 1; expected[0xF] = 0; expected[9]++;
                    } else {
                        memcpy(expected + 0x2C, expected + 0x14, 8); memcpy(expected + 0x34, expected + 0x1C, 16);
                        memcpy(expected + 0x5C, expected + 0x54, 8); emit(FTG_2488, 0, 0);
                        if (scene == 1) { expected[9] = 0; expected[8]++; }
                    }
                    emit(FTG_C8CC, 0x30, 0x200);
                    st06__St06_init_scene_actor_wait_selector_1((StgRec *)active);
                    FT_CHECK(cursor == count && D_800C4C51 == scene && memcmp(active, expected, WIN) == 0);
                }
    ft_gen_hook = oldhook; D_800C4C51 = oldscene;
    memcpy(active, saved, WIN); memcpy(St06_scene_actor_anim_rows, saved_table, sizeof table);
}
