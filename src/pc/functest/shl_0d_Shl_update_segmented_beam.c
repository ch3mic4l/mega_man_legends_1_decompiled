/* DATA-OK: synthetic beam state and assembly-derived callback trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void shl_0d__Shl_update_segmented_beam(StgRec *rec);
#define REC 0x140000u
#define TIMER 0xB5712u
#define SIZE 0x400u
static int events[8], nevents;
static s32 ret_end, ret_level, ret_light;
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(a == (long long)(intptr_t)(ps1ram + REC) && b == 0 && c == 0);
    events[nevents++] = kind;
    if (kind == FTG_SHL_8A6C) return ret_end;
    if (kind == FTG_SHL_9010) return ret_level;
    if (kind == FTG_SHL_91FC) return ret_light;
    return 0;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(id == 0x137 && pos == ps1ram + REC + 0x14);
    events[nevents++] = -1;
}
static void pool(int kind, long long a) {
    FT_CHECK(kind == FTP_1930 && a == (long long)(intptr_t)(ps1ram + REC));
    events[nevents++] = -2;
}
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static u16 r16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_shl_0d_Shl_update_segmented_beam(void) {
    static const u8 levels[] = {0, 56, 63, 64, 255};
    static const s32 ends[] = {0, 1, 0x100};
    static const u16 timers[] = {0, 1, 0x7FFF, 0x8000};
    u8 saved[SIZE], expected[SIZE]; u16 saved_timer;
    unsigned l, e, t, v, light, i, n; int expected_events[8];
    memcpy(saved, ps1ram + REC, SIZE); saved_timer = r16(ps1ram + TIMER);
    ft_gen_hook = hook; ft_hook_Sound_queue_command_at = sound; ft_hook_pool = pool;
    for (l=0; l<sizeof(levels); l++) for (e=0; e<sizeof(ends)/sizeof(ends[0]); e++)
    for (t=0; t<sizeof(timers)/sizeof(timers[0]); t++) for (v=0; v<2; v++) for (light=0; light<2; light++) {
        for (i=0; i<SIZE; i++) expected[i]=(u8)(i*17u+l+t);
        memcpy(ps1ram + REC, expected, SIZE); ((volatile u8 *)ps1ram)[REC + 0xBD]=levels[l]; w16(ps1ram + TIMER, timers[t]);
        ret_end=ends[e]; ret_level=v ? 0x101 : 0; ret_light=light; nevents=0; n=0;
        expected[0xBD] = levels[l] < 0x40 ? levels[l] + 8 : 0x40;
        expected_events[n++]=FTG_SHL_8A6C;
        if ((ends[e] & 0xFF) == 0) {
            expected_events[n++]=FTG_SHL_9010;
            if (ret_level) expected[0xBD]=(u8)ret_level;
            expected_events[n++]=FTG_SHL_91FC;
            if (ret_light) w32(expected+0xB4, 0x02808080u);
        }
        if ((ends[e] & 0xFF) != 0 || timers[t] == 0) { expected_events[n++]=-1; expected_events[n++]=-2; }
        else { expected_events[n++]=FTG_SHL_8AB8; expected_events[n++]=FTG_SHL_8D08; }
        shl_0d__Shl_update_segmented_beam((StgRec *)(ps1ram + REC));
        FT_CHECK(nevents == (int)n && memcmp(events, expected_events, n*sizeof(int)) == 0);
        {
            volatile const u8 *actual = ps1ram + REC;
            unsigned mismatches = 0;
            for (i = 0; i < SIZE; i++) mismatches += actual[i] != expected[i];
            FT_CHECK(mismatches == 0);
        }
        FT_CHECK(r16(ps1ram + TIMER) == (((ends[e] & 0xFF) == 0 && timers[t] && timers[t] != 0x7FFF) ? (u16)(timers[t]-1) : timers[t]));
    }
    ft_gen_hook = NULL; ft_hook_Sound_queue_command_at = NULL; ft_hook_pool = NULL;
    memcpy(ps1ram + REC, saved, SIZE); w16(ps1ram + TIMER, saved_timer);
}
