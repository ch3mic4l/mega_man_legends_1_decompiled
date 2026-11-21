/* DATA-OK: synthetic PS1-layout records, expectations from the original asm.
 * Complete snapshots verify every store visible before each opaque call and
 * at return, ordered calls and arguments. Adversarial stand-ins alter the
 * record to catch reordered/omitted stores and cached values. Adjacent
 * timer guard bytes prove its clear is only 16 bits; state wraps at 255. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void support__Support_model_b_init(void *);
extern u8 Support_state_block[0xA4];
static u8 *timer_window, timer_expected[6];
#define WIN 0x600
static u8 *active, expected[WIN];
static struct { int kind; long long a, b, c; u8 image[WIN]; u8 timer[6]; } calls[4];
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
    memcpy(calls[count].image, expected, WIN); memcpy(calls[count].timer, timer_expected, 6);
    effects(expected, count++); if (mode) timer_expected[2] ^= (u8)(count * 17);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && a == calls[cursor].a && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0); FT_CHECK(memcmp(timer_window, calls[cursor].timer, 6) == 0);
    effects(active, cursor++); if (mode) timer_window[2] ^= (u8)(cursor * 17);
    return kind == FTG_8E6C ? height : 0;
}
void functest_support_Support_model_b_init(void) {
    static const s32 heights[] = {0, 1, -1, 32767, -32768, 65535, 65536, 0x12348001, (s32)(1u << 31)};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned a, h, i;
    u8 saved_timer[6];
    timer_window = Support_state_block + 0x92; /* PS1-layout: timer at state +0x94, guards at +0x92..0x97 */
    memcpy(saved_timer, timer_window, 6);
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); ft_gen_hook = call;
    for (a = 0; a < 256; a++) for (h = 0; h < 1; h++) for (mode = 0; mode < 4; mode++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + a * 13 + h * 7 + mode);
        expected[8] = (u8)a; expected[0] = (u8)a; height = heights[h];
        memcpy(active, expected, WIN); count = cursor = 0; for (i = 0; i < 6; i++) timer_expected[i] = (u8)(a * 7 + i * 31);
        memcpy(timer_window, timer_expected, 6);
        put16(expected + 0x14, 0x40); put16(expected + 0x2C, 0x40);
        put16(expected + 0x16, 0); put16(expected + 0x2E, 0);
        put16(expected + 0x18, 0x60); put16(expected + 0x30, 0x60);
        put16(expected + 0x54, 0); put16(expected + 0x56, 0); put16(expected + 0x58, 0);
        put32(expected + 0x34, 0x00400000); put32(expected + 0x1C, 0x00400000);
        put32(expected + 0x38, 0); put32(expected + 0x20, 0);
        put32(expected + 0x3C, 0x00600000); put32(expected + 0x24, 0x00600000);
        emit(FTG_F9C4, (long long)(intptr_t)active, 0, 0);
        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x42100200);
        emit(FTG_22A8, (long long)(intptr_t)active, 0, 0);
        expected[8]++; put16(timer_expected + 2, 0);
        support__Support_model_b_init(active);
        FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0); FT_CHECK(memcmp(timer_window, timer_expected, 6) == 0);
    }
    ft_gen_hook = oldhook;
    memcpy(timer_window, saved_timer, 6);
    memcpy(active, saved, WIN);
}
