/* DATA-OK: synthetic records, pad bits and assembly-derived expectations. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void shl_0b__Shl_update_timed_effect(u8 *rec);
#define REC 0x140000u
#define SIZE 0x100u
static int events[12], n, hit;
static s32 height;
static long long gen(int kind, long long a, long long b, long long c) {
    FT_CHECK(a == (long long)(intptr_t)(ps1ram + REC));
    FT_CHECK(c == 0);
    if (kind == FTG_SHL0B_8E64) FT_CHECK(b == 0x6000); else FT_CHECK(b == 0);
    events[n++] = kind;
    if (kind == FTG_37694) return hit;
    if (kind == FTG_8E6C) return height;
    return 0;
}
static void pool(int kind, long long p) {
    FT_CHECK(kind == FTP_1930 && p == (long long)(intptr_t)(ps1ram + REC));
    events[n++] = -1;
}
static void sound(s16 id, void *p) {
    FT_CHECK(id == 0x133 && p == ps1ram + REC + 0x14);
    events[n++] = -2;
}
static void w16(u8 *p, u16 x) { memcpy(p, &x, 2); }
static void w32(u8 *p, u32 x) { memcpy(p, &x, 4); }
void functest_shl_0b_Shl_update_timed_effect(void) {
    static const u32 timers[] = {0, 1, 2, (1u << 31)};
    u8 saved[SIZE], expected[SIZE], scratch[2];
    unsigned h, pad, color, t, j, k;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(scratch, g_scratch + 2, 2);
    ft_gen_hook = gen; ft_hook_pool = pool; ft_hook_Sound_queue_command_at = sound;
    for (h = 0; h < 2; h++) for (pad = 0; pad < 4; pad++) for (color = 0; color < 2; color++) for (t = 0; t < 4; t++) {
        int seq[12], count = 0;
        for (j = 0; j < SIZE; j++) expected[j] = (u8)(j * 31u + h + pad);
        w32(expected + 0xcc, timers[t]); w32(expected + 0xd0, color);
        memcpy(ps1ram + REC, expected, SIZE); w16(g_scratch + 2, pad);
        hit = h ? 0x7fff : 0; height = (s32)0xFEDC8123u; n = 0;
        seq[count++] = FTG_37694;
        if (h) { seq[count++] = FTG_SHL0B_8EF4; seq[count++] = -1; }
        else {
            memcpy(expected + 0x34, expected + 0x1c, 16); memcpy(expected + 0x2c, expected + 0x14, 8);
            seq[count++] = FTG_50C2C; seq[count++] = FTG_B414; seq[count++] = FTG_8E6C;
            w16(expected + 0x16, (u16)height); w32(expected + 0x20, (u32)(u16)height << 16);
            memcpy(expected + 0xac, expected + 0x14, 6);
            if (pad == 3) seq[count++] = -2;
            w32(expected + 0xb4, (pad & 2) ? 0xe0e0e0 : color ? 0x8080c0 : 0x808080);
            w32(expected + 0xcc, timers[t] - 1u);
            if (timers[t] == 1) { seq[count++] = FTG_SHL0B_8EF4; seq[count++] = -1; }
            else seq[count++] = FTG_SHL0B_8E64;
        }
        shl_0b__Shl_update_timed_effect(ps1ram + REC);
        FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
        FT_CHECK(n == count);
        for (k = 0; k < (unsigned)n && k < (unsigned)count; k++) FT_CHECK(events[k] == seq[k]);
    }
    ft_gen_hook = NULL; ft_hook_pool = NULL; ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram + REC, saved, SIZE); memcpy(g_scratch + 2, scratch, 2);
}
