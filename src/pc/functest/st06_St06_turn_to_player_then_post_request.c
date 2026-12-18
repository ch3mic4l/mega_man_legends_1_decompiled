/* DATA-OK: synthetic PS1-layout record, no game data.
 * st06 St06_turn_to_player_then_post_request (168 B asm, MATCHING; m7-stgapply68 r1): t = 1D5C(lh St06_talker_5418_player_bearing, lh +0x56, lh +0x64);
 * lhu +0x56 (after the call) + t, & 0xFFF, sh +0x56. When t << 16 is 0 and A13C() is 0: 63BC8(rec + 0x14 as a
 * PS1 address, 1, 0, lb +0xC (after A13C)), 22A8(rec, 8, 0), sb 1 to +9, lbu +8 (after the call) + 1, sb +8.
 * Else 2488(rec). Every callee rewrites the record, so each reload after a call shows; images at each call check order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>

void st06__St06_turn_to_player_then_post_request(StgRec *);
extern s16 St06_talker_5418_player_bearing;
#define REC 0x140000u
#define WIN 0x200
static u8 *active, expected[WIN];
static struct { int kind; long long a, b, c; u8 image[WIN]; } calls[5];
static unsigned count, cursor, mode;
static s32 turn;
static u32 busy;
static u16 get16(u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void effects(u8 *p) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0; i < WIN; i++) p[i] ^= (u8)(i * 23 + mode * 41);
}
static void emit(int kind, long long a, long long b, long long c) {
    FT_CHECK(count < 5);
    if (count >= 5) return;
    calls[count].kind = kind; calls[count].a = a; calls[count].b = b; calls[count].c = c;
    memcpy(calls[count++].image, expected, WIN);
    effects(expected);
}
static long long take(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && a == calls[cursor].a && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active); cursor++;
    return kind == FTG_TURN1D5C ? turn : 0;
}
static long long call(int kind, long long a, long long b, long long c) { return take(kind, a, b, c); }
static u32 busy_call(void) { take(FTG_BUSY3A13C, 0, 0, 0); return busy; }
void functest_st06_St06_turn_to_player_then_post_request(void) {
    static const s32 turns[] = {0, 1, -1, 0x10000, (s32)0xFFFF0000, 0x7FF, -0x800, 0x12345678};
    static const u32 busys[] = {0, 1, 1u << 31}; /* the top bit alone */
    static const u16 angles[] = {0, 0xFFF, 0x1000, 0x8000, 0xFFFF, 0x0123};
    u8 saved[WIN];
    s16 oldtarget = St06_talker_5418_player_bearing;
    FtGenHook *oldhook = ft_gen_hook;
    FtBusyQuery *oldbusy = ft_hook_Camera_is_blending;
    unsigned t, b, an, tg, i;
    active = ps1ram + REC;
    memcpy(saved, active, WIN);
    ft_gen_hook = call; ft_hook_Camera_is_blending = busy_call;
    for (t = 0; t < 8; t++) for (b = 0; b < 3; b++) for (an = 0; an < 6; an++) for (tg = 0; tg < 3; tg++)
        for (mode = 0; mode < 3; mode++) {
            u8 *e = expected;
            for (i = 0; i < WIN; i++) e[i] = (u8)(i * 37 + t * 13 + b * 5 + an * 3 + tg + mode * 7);
            put16(e + 0x56 /* PS1-layout */, angles[an]); put16(e + 0x64 /* PS1-layout */, angles[(an + tg + 1) % 6]);
            St06_talker_5418_player_bearing = (s16)(tg == 0 ? 0 : tg == 1 ? 0x7FFF : -0x1234);
            memcpy(active, e, WIN); count = cursor = 0; turn = turns[t]; busy = busys[b];
            emit(FTG_TURN1D5C, St06_talker_5418_player_bearing, (s16)get16(e + 0x56 /* PS1-layout */), (s16)get16(e + 0x64 /* PS1-layout */));
            put16(e + 0x56 /* PS1-layout */, (u16)((get16(e + 0x56 /* PS1-layout */) + (u32)turn) & 0xFFF));
            if (((u32)turn << 16) == 0) {
                emit(FTG_BUSY3A13C, 0, 0, 0);
                if (busy == 0) {
                    emit(FTG_63BC8, (s32)(PS1_KSEG0_BASE | (REC + 0x14)), 1,
                         (long long)((unsigned long long)(u32)(s32)(s8)e[0xC] << 32)); /* PS1-layout */
                    emit(FTG_22A8, (long long)(intptr_t)active, 8, 0);
                    e[9] = 1; /* PS1-layout */
                    e[8] = (u8)(e[8] + 1); /* PS1-layout */
                    goto run;
                }
            }
            emit(FTG_2488, (long long)(intptr_t)active, 0, 0);
        run:
            st06__St06_turn_to_player_then_post_request((StgRec *)active);
            FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        }
    ft_gen_hook = oldhook; ft_hook_Camera_is_blending = oldbusy; St06_talker_5418_player_bearing = oldtarget;
    memcpy(active, saved, WIN);
}
