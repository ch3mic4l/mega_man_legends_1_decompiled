/* DATA-OK: synthetic PS1-layout records; expectations from the 172-byte asm.
 * Flag -> F9EC -> size/tint, timer clear -> height probe -> wrapping y add,
 * timer y, fixed y, f09 clear and f08 increment. Full images at calls/return
 * check all writes, ignored arg1, byte/halfword limits and pointer aliases.
 * The height stand-in leaves position unchanged, like the real query. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__St06_init_scene_actor_flight(StgRec *, u8 *, u8 *);
#define WIN 0x800
static u8 *active, expected[WIN];
static struct { int kind; u8 image[WIN]; } calls[2];
static unsigned count, cursor, mode;
static s32 height;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 get16(u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void effects(u8 *p, unsigned n) {
    if (mode == 0) return;
    p[0] ^= 0x69; p[8] = (u8)(mode == 3 ? 255 : 182 + n * 73); /* PS1-layout */
    p[9] ^= 0xA5; p[0x158] ^= 0x39; p[0x15E] ^= 0x87; /* PS1-layout */
    p[0x20] ^= 0x72; p[0x78] ^= 0x19; p[0x440] ^= 0x81; /* PS1-layout */
    /* The first call may replace the position before the query reads it. */
    if (n == 0) put16(p + 0x16 /* PS1-layout */, (u16)(get16(p + 0x16 /* PS1-layout */) ^ 0x9275));
}
static void emit(int kind) {
    FT_CHECK(count < 2);
    calls[count].kind = kind; memcpy(calls[count].image, expected, WIN);
    effects(expected, count++);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == 0 && c == 0);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
    return kind == FTG_8E6C ? height : 0;
}
void functest_st06_St06_init_scene_actor_flight(void) {
    static const u16 ys[] = {0, 1, 0x7FFF, 0x8000, 0xFFFE, 0xFFFF};
    static const s32 heights[] = {0, 1, -1, 32767, -32768, 65535, 65536, 0x12348001, (s32)(1u << 31)};
    static const unsigned timers[] = {0x440, 0x640, 0x08, 0x14};
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook, *oldreset = ft_hook_st06_Stg_step_actor_motion_snapshot;
    unsigned y, h, state, t, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN);
    ft_gen_hook = ft_hook_st06_Stg_step_actor_motion_snapshot = call;
    for (y = 0; y < sizeof ys / sizeof ys[0]; y++) for (h = 0; h < sizeof heights / sizeof heights[0]; h++)
        for (state = 0; state < 256; state += 51) for (t = 0; t < sizeof timers / sizeof timers[0]; t++) for (mode = 0; mode < 4; mode++) {
            u16 sum;
            unsigned timer = timers[t];
            /* The callee casts arg2 to a four-byte-aligned St06FlightTab. */
            FT_CHECK((uintptr_t)(active + timer) % _Alignof(St06FlightTab) == 0);
            for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + y * 13 + h * 7 + mode);
            expected[8] = (u8)state; put16(expected + 0x16, ys[y]);
            memcpy(active, expected, WIN); count = cursor = 0; height = heights[h];
            expected[0] |= 2; emit(FTG_F9EC);
            put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
            put32(expected + 0x78, 0); expected[0xAC] = 0; expected[0xAD] = 255; put16(expected + timer, 0);
            emit(FTG_8E6C);
            sum = (u16)(get16(expected + 0x16) + (u32)height);
            put16(expected + 0x16, sum); put16(expected + timer + 2, sum);
            /* The asm reloads y after the potentially aliased timer store. */
            expected[9] = 0; put32(expected + 0x20, (u32)get16(expected + 0x16) << 16);
            expected[8]++;
            st06__St06_init_scene_actor_flight((StgRec *)active, active + 0x740, active + timer);
            FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        }
    ft_gen_hook = old; ft_hook_st06_Stg_step_actor_motion_snapshot = oldreset;
    memcpy(active, saved, WIN);
}
