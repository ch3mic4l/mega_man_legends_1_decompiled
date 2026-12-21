/* DATA-OK: synthetic record and instruction-derived values. */
/* Equivalence test of the FUNCTIONAL st14 St14_spawn_crossing_fx (src/ovl/st14/boss_and_lake_group.c), the 0x70 body plus
 * the 0x38 tail St14_stop_at_crossing_fx_tail it runs on into. The asm, in order (s0 = rec, s1 = s2 = arg):
 *   fx = Pool_take_small_effect(); when fx is 0 skip to the tail's sound call; else byte 0 = 5, byte 2 = 0x17,
 *   byte 3 = 0, byte 0xC = arg, halfword 0x38 = (arg & 2) ? 0 : -0x400, halfword 0x3A = (lhu rec+0x16) - 0x80,
 *   halfword 0x3C = lhu rec+0x18 (the tail's first word); then Sound_queue_command_at((arg & 1) ? 0x195 : 0x192, rec+0x14).
 * Checked: every fx byte and halfword (and that nothing else of the 0x48-byte fx changes), the sound id and
 * position pointer, alloc before sound, one call each, for arg 0..3 and 0xFF, with fx NULL and not NULL. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st14__St14_spawn_crossing_fx(StgRec *, s32);
#define REC 0x1d0000u
#define FX 0x1d1000u
static int seq, alloc_at, sound_at, fx_live;
static s32 snd_id;
static void *snd_pos;
static long long h_alloc(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    alloc_at = ++seq;
    return fx_live ? (long long)(intptr_t)(ps1ram + FX) : 0;
}
static void h_sound(s16 id, void *pos) { snd_id = id; snd_pos = pos; sound_at = ++seq; }
void functest_st14_St14_spawn_crossing_fx(void) {
    static const s32 args[] = {0, 1, 2, 3, 0xFF};
    u8 saved_r[sizeof(StgRec)], saved_f[0x48], want[0x48];
    StgRec *r = (StgRec *)(ps1ram + REC);
    u8 *f = ps1ram + FX;
    unsigned i, live;
    memcpy(saved_r, r, sizeof saved_r); memcpy(saved_f, f, sizeof saved_f);
    for (i = 0; i < sizeof args / sizeof args[0]; i++) for (live = 0; live < 2; live++) {
        s32 a = args[i];
        u16 y = (u16)(0x1234 + 0x111 * i), z = (u16)(0xFEDC - 0x77 * i);
        memset(r, 0x5A, sizeof *r); memset(f, 0xA5, 0x48);
        r->pos.y = (s16)y; r->pos.z = (s16)z;
        memcpy(want, f, sizeof want);
        if (live) {
            u16 hx = (a & 2) ? 0 : (u16)0xFC00, hy = (u16)(y - 0x80);
            want[0] = 5; want[2] = 0x17; want[3] = 0; want[0xC] = (u8)a;
            memcpy(want + 0x38, &hx, 2); memcpy(want + 0x3A, &hy, 2); memcpy(want + 0x3C, &z, 2);
        }
        seq = alloc_at = sound_at = 0; snd_id = -1; snd_pos = NULL; fx_live = live;
        ft_hook_debris = h_alloc; ft_hook_Sound_queue_command_at = h_sound;
        st14__St14_spawn_crossing_fx(r, a);
        ft_hook_debris = NULL; ft_hook_Sound_queue_command_at = NULL;
        FT_CHECK(seq == 2 && alloc_at == 1 && sound_at == 2);
        FT_CHECK(snd_id == ((a & 1) ? 0x195 : 0x192) && snd_pos == (void *)&r->pos);
        FT_CHECK(memcmp(f, want, sizeof want) == 0);
        FT_CHECK(r->pos.y == (s16)y && r->pos.z == (s16)z);
    }
    memcpy(r, saved_r, sizeof saved_r); memcpy(f, saved_f, sizeof saved_f);
}
