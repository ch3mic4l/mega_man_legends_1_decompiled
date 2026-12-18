/* DATA-OK: synthetic RAM. Assembly model of tick decay, six masked damage
 * words, sound choice, signed health and warning/threshold branches.
 * Complete images at both possible calls and exit check every record store. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void __real_st14__St14_boss_apply_hits(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
#define PT 0x180000u
#define DB 0x190000u
static u8 expected[SIZE], images[2][SIZE];
static unsigned count, seen;
static int ids[2];
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static u16 u16at(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static s16 s16at(unsigned o) { return (s16)u16at(o); }
static void p32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static u32 u32at(unsigned o) { u32 v; memcpy(&v, expected + o, 4); return v; }
static void logcall(int id) { FT_CHECK(count < 2); ids[count] = id; memcpy(images[count++], expected, SIZE); }
static void sound(s16 id, void *pos) {
    FT_CHECK(seen < count && ids[seen] == id && pos == ps1ram + BASE + 0x14);
    FT_CHECK(memcmp(ps1ram + BASE, images[seen++], SIZE) == 0);
}
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(id == FTG_53A08 && a == 0 && b == 15 && c == 0 && seen < count && ids[seen] == -1);
    FT_CHECK(memcmp(ps1ram + BASE, images[seen++], SIZE) == 0); return 0;
}
static void model(u16 tick) {
    unsigned i; u32 damage = 0;
    p16(0x56E, 0);
    if ((tick & 3) == 0 && u16at(0xB2) != 0) p16(0xB2, (u16)(u16at(0xB2) - 1));
    for (i = 1; i < 6; i++) damage |= u32at(0x51C + i * 8) & ((1u << 24) - 1);
    if (damage) { logcall(0xA3); return; }
    damage = u32at(0x51C) & ((1u << 24) - 1);
    if (!damage) return;
    if (s16at(0x570) != 0) { logcall(0xA3); return; }
    p16(0x6E, (u16)(u16at(0x6E) - damage)); p16(0xB2, (u16)(u16at(0xB2) + damage));
    logcall(0xA0); p16(0x15E, 0x7FFF);
    if (s16at(0x6E) <= 0) { p16(0x6E, 0); p16(0x56E, 0xFFFF); return; }
    if (s16at(0x572) == 0 && (s16at(0xB0) / 4) * 3 >= s16at(0x6E)) { logcall(-1); p16(0x572, 1); }
    if (s16at(0xB2) >= ps1ram[DB + expected[2] * 16 + 9] * 16) p16(0x56E, 1);
}
void functest_st14_St14_boss_apply_hits(void) {
    static const u16 halves[] = {0, 1, 2, 3, 4, 12, 0x7FFF, 0x8000, 0xFFFF};
    static const u32 damages[] = {0, 1, 3, 0x8000, 0xFFFF, 0x10000, (1u << 24) - 1, (0xFFu << 24)};
    u8 saved[SIZE], tables[0x1400], global[4], scratch[2];
    FtGenHook *old = ft_gen_hook; FtSound *oldsound = ft_hook_Sound_queue_command_at;
    unsigned row, d, a, b, g, t, i, j; u16 tick;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(tables, ps1ram + PT, 0x400); memcpy(tables + 0x400, ps1ram + DB, 0x1000);
    memcpy(global, ps1ram + 0x9884C, 4); memcpy(scratch, g_scratch + 2, 2);
    for (i = 0; i < 256; i++) { u32 ptr = PS1_A(ps1ram + DB + i * 16); memcpy(ps1ram + PT + i * 4, &ptr, 4);
        for (j = 0; j < 16; j++) ps1ram[DB + i * 16 + j] = (u8)(i + j); }
    { u32 ptr = PS1_A(ps1ram + PT); memcpy(ps1ram + 0x9884C, &ptr, 4); }
    ft_gen_hook = hook; ft_hook_Sound_queue_command_at = sound;
    for (row = 0; row < 7; row++) for (d = 0; d < 8; d++) for (a = 0; a < 9; a++)
    for (b = 0; b < 9; b++) for (g = 0; g < 4; g++) for (t = 0; t < 4; t++) {
        unsigned seed = row + d + a + b + g + t;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        for (i = 0; i < 7; i++) p32(0x51C + i * 8, 0xA0000000u);
        p32(0x51C + row * 8, damages[d]);
        p16(0x6E, halves[a]); p16(0xB2, halves[b]); p16(0xB0, halves[(a + b) % 9]);
        p16(0x570, (u16)(g & 1)); p16(0x572, (u16)(g >> 1)); expected[2] = (u8)((a * 13 + b * 17) & 255);
        tick = (u16)(0x5AC0 + t); memcpy(g_scratch + 2, &tick, 2);
        memcpy(ps1ram + BASE, expected, SIZE); count = seen = 0; model(tick);
        __real_st14__St14_boss_apply_hits((StgRec *)(ps1ram + BASE));
        FT_CHECK(seen == count && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    /* Exact signed threshold boundaries after the damage increment. */
    for (a = 0; a < 4; a++) for (b = 0; b < 3; b++) {
        static const u8 bytes[] = {0, 1, 127, 255};
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + a * 19 + b);
        for (i = 0; i < 7; i++) p32(0x51C + i * 8, 0);
        expected[2] = (u8)a; ps1ram[DB + a * 16 + 9] = bytes[a];
        p32(0x51C, 1); p16(0x6E, 100); p16(0xB0, 100); p16(0xB2, (u16)(bytes[a] * 16 + b - 2));
        p16(0x570, 0); p16(0x572, 1); tick = 1; memcpy(g_scratch + 2, &tick, 2);
        memcpy(ps1ram + BASE, expected, SIZE); count = seen = 0; model(tick);
        __real_st14__St14_boss_apply_hits((StgRec *)(ps1ram + BASE));
        FT_CHECK(seen == count && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; ft_hook_Sound_queue_command_at = oldsound;
    memcpy(ps1ram + BASE, saved, SIZE); memcpy(ps1ram + PT, tables, 0x400); memcpy(ps1ram + DB, tables + 0x400, 0x1000);
    memcpy(ps1ram + 0x9884C, global, 4); memcpy(g_scratch + 2, scratch, 2);
}
