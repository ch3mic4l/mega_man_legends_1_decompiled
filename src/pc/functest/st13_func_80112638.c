/* DATA-OK: synthetic record/table bytes. PS1-layout +4E0 group.
 * Assembly phases 0..4 and default; signed post-decrement countdowns,
 * all fallthroughs, wrapped halfword motion, collision/height landing,
 * order HEIGHT or MOVE->HIT->[SOUND], and every store. Scripted callbacks
 * change the fields later reloaded, including the sound-side countdown. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st13__func_80112638(StgRec *);
extern u32 D_8009884C;
#define BASE 0x140000u
#define WIN 0x580u
#define DATA 0x120000u
#define DSIZE 0x4000u
enum { P_HEIGHT, P_MOVE, P_HIT, P_SOUND, P_DONE };
static u8 expected[WIN];
static unsigned pending, change;
static u16 callback_count, callback_speed, callback_accel, callback_ground, callback_y, callback_base;
static s32 height_result, hit_result, saved_y;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void live16(unsigned off, u16 v) { put16(off, v); memcpy(ps1ram + BASE + off, &v, 2); }
static void phase4(void) {
    u16 count = (u16)(get16(0x4E4) - 1); put16(0x4E4, count);
    if ((s16)count < 0) { put16(0x516, 0x78); put16(0x4E0, (u16)(get16(0x4E0) | 1)); }
    pending = P_DONE;
}
static void phase3(void) {
    u16 count = (u16)(get16(0x4E4) - 1); put16(0x4E4, count);
    if ((s16)count < 0) { expected[0xA] = 4; put16(0x4E4, 25); phase4(); }
    else pending = P_DONE;
}
static void phase1(void) {
    u16 count = (u16)(get16(0x4E4) - 1); put16(0x4E4, count);
    if ((s16)count < 0) {
        expected[0xA] = 2; expected[0xAC] = 7;
        put16(0x16, (u16)(get16(0x16) + 200)); put16(0x182, (u16)(get16(0x182) + 200));
        put32(0x20, (u32)get16(0x16) << 16);
    }
    pending = P_DONE;
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (pending == P_HEIGHT) {
        FT_CHECK(kind == FTG_8E6C);
        if (change) live16(0x4E4, callback_count);
        live16(0x51E, 0xBEEF); put16(0x51E, (u16)height_result); phase1(); return height_result;
    }
    FT_CHECK(pending == P_HIT && kind == FTG_B414);
    if (change) {
        live16(0x46, callback_speed); live16(0x4E, callback_accel); live16(0x51E, callback_ground);
        live16(0x16, (u16)(callback_y ^ 0x5A5A));
    }
    put16(0x46, (u16)(get16(0x46) + get16(0x4E)));
    if (((u32)hit_result & 0x1000) || saved_y >= (s16)get16(0x51E)) {
        expected[0xA] = 3; expected[0xAC] = 8;
        put16(0x16, get16(0x51E)); put32(0x20, (u32)get16(0x51E) << 16); put16(0x4E4, 3); pending = P_SOUND;
    } else { put16(0x16, (u16)saved_y); put32(0x20, (u32)(u16)saved_y << 16); pending = P_DONE; }
    return hit_result;
}
static void move(u8 *rec, s32 x, s32 y, s32 z) {
    FT_CHECK(pending == P_MOVE && rec == ps1ram + BASE && x == 0 && y == (s16)get16(0x46) && z == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (change) { live16(0x46, callback_speed); live16(0x16, callback_y); live16(0x182, callback_base); }
    saved_y = (s16)get16(0x16);
    put16(0x16, (u16)(get16(0x182) + ((s16)get16(0x46) >> 4)));
    put32(0x20, (u32)get16(0x16) << 16); pending = P_HIT;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(pending == P_SOUND && id == 0xD3 && pos == ps1ram + BASE + 0x14);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (change) live16(0x4E4, callback_count);
    phase3();
}
static void exercise(unsigned phase, u16 count, u16 y, u16 base_y, u16 ground, u16 speed, u16 accel, s32 hit, unsigned mode, unsigned kind, unsigned selector) {
    unsigned i; u8 table_value;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + phase * 13 + count + speed);
    expected[0xA] = (u8)phase; expected[2] = (u8)kind; expected[0xD] = (u8)selector;
    put16(0x4E4, count); put16(0x16, y); put16(0x182, base_y); put16(0x51E, ground); put16(0x46, speed); put16(0x4E, accel);
    callback_count = count; callback_speed = (u16)(speed ^ 0x81); callback_accel = (u16)(accel ^ 0x8037);
    callback_ground = ground; callback_y = y; callback_base = (u16)(base_y ^ 0x1234);
    height_result = (s32)(0x12340000u | ground); hit_result = hit; change = mode;
    memcpy(ps1ram + BASE, expected, WIN); pending = P_DONE;
    switch (phase) {
    case 0:
        expected[0xA] = 1; expected[0xAC] = 6; put16(0x46, 0x100); put16(0x4E, 0x100); put16(0x4E4, 20);
        table_value = ps1ram[DATA + 0x2000 + kind * 16 + (s8)selector * 16 + 0xA];
        put16(0x4E8, table_value); pending = P_HEIGHT; break;
    case 1: phase1(); break;
    case 2: pending = P_MOVE; break;
    case 3: phase3(); break;
    case 4: phase4(); break;
    }
    st13__func_80112638((StgRec *)(ps1ram + BASE));
    FT_CHECK(pending == P_DONE && memcmp(ps1ram + BASE, expected, WIN) == 0);
    FT_CHECK(D_8009884C == PS1_A(ps1ram + DATA));
}
void functest_st13_func_80112638(void) {
    static const u16 values[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234};
    static const s32 hits[] = {0, 0x1000, 0x2000, -1};
    u8 saved[WIN], data_saved[DSIZE], data_expected[DSIZE]; u32 oldroot = D_8009884C;
    FtGenHook *old = ft_gen_hook; FtMove *oldmove = ft_hook_func_8002FEA4; FtSound *oldsound = ft_hook_func_8001A050;
    FtProbeRec *oldheight = ft_hook_func_80048E6C, *oldhit = ft_hook_func_8004B414;
    unsigned p, a, b, c, d, e, h, m, i, k, s;
    memcpy(saved, ps1ram + BASE, WIN); memcpy(data_saved, ps1ram + DATA, DSIZE);
    for (i = 0; i < DSIZE; i++) ps1ram[DATA + i] = (u8)(i * 29 + (i >> 5) * 17);
    for (k = 0; k < 256; k++) { u32 address = PS1_A(ps1ram + DATA + 0x2000 + k * 16); memcpy(ps1ram + DATA + k * 4, &address, 4); }
    memcpy(data_expected, ps1ram + DATA, DSIZE); D_8009884C = PS1_A(ps1ram + DATA);
    ft_gen_hook = hook; ft_hook_func_8002FEA4 = move; ft_hook_func_8001A050 = sound; ft_hook_func_80048E6C = NULL; ft_hook_func_8004B414 = NULL;
    for (p = 0; p < 256; p++) exercise(p, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    for (k = 0; k < 256; k++) for (s = 0; s < 256; s++) exercise(0, values[s % 6], values[k % 6], values[(k + s) % 6], values[(k + s + 1) % 6], 0, 0, 0, 1, k, s);
    for (p = 1; p < 5; p++) if (p != 2) for (a = 0; a < 6; a++) for (b = 0; b < 6; b++)
        exercise(p, values[a], values[b], values[(b + 1) % 6], 0, 0, 0, 0, 0, 0, 0);
    for (a = 0; a < 6; a++) for (b = 0; b < 6; b++) for (c = 0; c < 6; c++) for (d = 0; d < 6; d++)
    for (e = 0; e < 6; e++) for (h = 0; h < 4; h++) for (m = 0; m < 2; m++)
        exercise(2, values[e], values[a], values[(a + b) % 6], values[b], values[c], values[d], hits[h], m, 0, 0);
    FT_CHECK(memcmp(ps1ram + DATA, data_expected, DSIZE) == 0);
    ft_gen_hook = old; ft_hook_func_8002FEA4 = oldmove; ft_hook_func_8001A050 = oldsound; ft_hook_func_80048E6C = oldheight; ft_hook_func_8004B414 = oldhit;
    D_8009884C = oldroot; memcpy(ps1ram + BASE, saved, WIN); memcpy(ps1ram + DATA, data_saved, DSIZE);
}
