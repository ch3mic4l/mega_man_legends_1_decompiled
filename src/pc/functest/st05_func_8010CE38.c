/* DATA-OK: synthetic steering records, collision masks and floor heights. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st05__func_8010CE38(StgRec *);
#define REC 0x1a0000u
static u8 boundary[5][sizeof(StgRec)];
static s32 turn_result, hit_flags, height;
static s16 heading, speed;
static unsigned phase, active, sound_byte;
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static u16 get16(const u8 *p, unsigned off) { u16 v; memcpy(&v, p + off, 2); return v; }
static int signed16(unsigned v) { return v >= 32768 ? (int)v - 65536 : (int)v; }
static void check_call(unsigned expected) {
    FT_CHECK(phase == expected);
    FT_CHECK(memcmp(ps1ram + REC, boundary[expected], sizeof(StgRec)) == 0);
    phase++;
}
static s32 turn(SVECTOR *a, SVECTOR *b, s16 angle, s32 limit) {
    FT_CHECK(a == (SVECTOR *)(ps1ram + 0xb51c4));
    FT_CHECK(b == (SVECTOR *)(ps1ram + REC + 0x14));
    FT_CHECK(angle == heading && limit == 24);
    check_call(0);
    put16(ps1ram + REC, 0x56, 0xfedc);
    return turn_result;
}
static void moved(u8 *r, s32 a, s32 b, s32 c) {
    unsigned i;
    FT_CHECK(r == ps1ram + REC && a == speed && b == 0 && c == 0);
    check_call(1);
    put16(r, 0x14, 123);
    put16(r, 0x18, (u16)-456);
    for (i = 0; i < 4; i++) put32(r, 0x1c + 4 * i, 0x12345670u + i);
}
static s32 probe(u8 *r) { FT_CHECK(r == ps1ram + REC); check_call(2); return hit_flags; }
static s32 floor_height(u8 *r) { FT_CHECK(r == ps1ram + REC); check_call(3); return height; }
static void sound(s16 id, void *p) {
    FT_CHECK(id == 215 && p == ps1ram + REC + 0x14);
    if (!active) phase = 4;
    check_call(4);
}

/* Model the call sequence and signed 17-unit step test independently. A hit
 * or excessive upward step restores all eight position bytes and all sixteen
 * fixed-point bytes; only the low nine tail bits finish the running state. */
void functest_st05_func_8010CE38(void) {
    static const s32 heights[] = {16, 17, -1, -32768, 32767, 0x12348000};
    static const s32 hits[] = {0, 0x100, 0xf00, 0x1000};
    static const u16 masks[] = {0, 1, 0x100, 0x200, 0xffff};
    static const u8 sounds[] = {0, 8, 1, 255};
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    u8 *r = ps1ram + REC;
    FtTurn *saved_turn = ft_hook_func_80031BEC;
    FtMove *saved_move = ft_hook_func_8002FEA4;
    FtProbeRec *saved_probe = ft_hook_func_8004B414, *saved_floor = ft_hook_func_80048E6C;
    FtSound *saved_sound = ft_hook_func_8001A050;
    unsigned state, hi, fi, mi, si, ri, i;
    memcpy(saved, r, sizeof saved);
    ft_hook_func_80031BEC = turn; ft_hook_func_8002FEA4 = moved;
    ft_hook_func_8004B414 = probe; ft_hook_func_80048E6C = floor_height;
    ft_hook_func_8001A050 = sound;
    for (state = 0; state < 256; state++) for (hi = 0; hi < 6; hi++)
    for (fi = 0; fi < 4; fi++) for (mi = 0; mi < 5; mi++)
    for (si = 0; si < 4; si++) for (ri = 0; ri < 2; ri++) {
        memset(r, 0xa5, sizeof saved);
        r[0xa] = state; r[0xa4] = sounds[si]; /* PS1-layout */
        put16(r, 0x56, 0x8001); put16(r, 0x44, (u16)-77);
        put16(r, 0x2e, 0); put16(r, 0x34a, masks[mi]);
        for (i = 0; i < 4; i++) put32(r, 0x34 + 4 * i, 0xfedcba90u + i);
        memcpy(expected, r, sizeof expected);
        active = state == 0 || state == 1;
        sound_byte = sounds[si]; hit_flags = hits[fi]; height = heights[hi];
        turn_result = ri ? 33 : -33;
        if (active) {
            if (!state) {
                expected[0xa] = 1; expected[0xac] = 9;
                put16(expected, 0x44, 192); put16(expected, 0x66, 24);
            }
            heading = signed16(get16(expected, 0x56));
            speed = signed16(get16(expected, 0x44));
            memcpy(boundary[0], expected, sizeof expected);
            put16(expected, 0x56, (0xfedcu + (u32)turn_result) & 4095u);
            memcpy(boundary[1], expected, sizeof expected);
            put16(expected, 0x14, 123); put16(expected, 0x18, (u16)-456);
            for (i = 0; i < 4; i++) put32(expected, 0x1c + 4 * i, 0x12345670u + i);
            memcpy(boundary[2], expected, sizeof expected);
            memcpy(boundary[3], expected, sizeof expected);
            put16(expected, 0x16, (u16)height);
            put32(expected, 0x20, (u32)height << 16);
            if ((hit_flags & 0xf00) || signed16((u16)height) >= 17) {
                memcpy(expected + 0x14, expected + 0x2c, 8);
                memcpy(expected + 0x1c, expected + 0x34, 16);
                put16(expected, 0x56, (get16(expected, 0x56) + 2048u) & 4095u);
            }
            if (!(masks[mi] & 511u)) { expected[9] = 1; put16(expected, 0xa, 0); }
        }
        memcpy(boundary[4], expected, sizeof expected);
        phase = 0;
        st05__func_8010CE38((StgRec *)r);
        FT_CHECK(phase == ((sound_byte == 0 || sound_byte == 8) ? 5u : active * 4u));
        FT_CHECK(memcmp(r, expected, sizeof expected) == 0);
    }
    ft_hook_func_80031BEC = saved_turn; ft_hook_func_8002FEA4 = saved_move;
    ft_hook_func_8004B414 = saved_probe; ft_hook_func_80048E6C = saved_floor;
    ft_hook_func_8001A050 = saved_sound;
    memcpy(r, saved, sizeof saved);
}
