/* DATA-OK: synthetic tables and records. Assembly-derived countdown model:
 * unsigned timer +568 decrements, or unsigned count +56A decrements before the
 * effect call (signed table halfword at 115E20, position +14). Reload count AFTER
 * the call for unsigned timer table 115E28. Then reread pointer +574 and byte A7.
 * Doubles change count, pointer and flags; complete RAM, call snapshots and
 * scratchpad are compared. Every branch and signed table edge is exercised. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st14__Stg_countdown_gate_step(StgRec *);
void __real_st14__St14_boss_enter_state_1(StgRec *);
#define REC 0x1E0000u
#define GATE 0x1F0000u
#define SIZE 0x580u
#define AMP 0x115E20u
#define TIMER 0x115E28u
typedef struct { u32 kind, pos, power; uint64_t packed; u8 rec[SIZE]; } Call;
typedef struct { unsigned n; Call c[2]; } Log;
static u8 saved[PS1_RAM_SIZE], image[PS1_RAM_SIZE], initial[PS1_RAM_SIZE];
static u8 scratch[PS1_SCRATCH_SIZE];
static Log actual, expected;
static unsigned script;
static int active;
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void record(Log *l, u8 *ram, u32 kind, u32 pos, u32 power, uint64_t packed) {
    if (l->n < 2) {
        Call *c = &l->c[l->n];
        c->kind = kind; c->pos = pos; c->power = power; c->packed = packed;
        memcpy(c->rec, ram + REC, SIZE);
    }
    ++l->n;
}
static void effect(u8 *ram) {
    if (script) {
        wr16(ram + REC + 0x56A, 3);
        wr32(ram + REC + 0x574, PS1_KSEG0_BASE + GATE + 1);
        ram[REC + 0xA7] ^= 0x80;
    }
}
static long long hook(int kind, long long a, long long b, long long c) {
    record(&actual, ps1ram, kind == FTG_398F8 ? 1 : 99,
           (u32)((u8 *)(intptr_t)a - ps1ram), (u32)b, (uint64_t)c);
    effect(ps1ram);
    return 0;
}
void st14__St14_boss_enter_state_1(StgRec *r) {
    if (!active) { __real_st14__St14_boss_enter_state_1(r); return; }
    record(&actual, ps1ram, 2, (u32)((u8 *)r - ps1ram), 0, 0);
    ps1ram[REC + 0x510] ^= 0x5A;
}
static void model(unsigned flaw) {
    u8 *r = image + REC;
    u16 timer = rd16(r + 0x568); /* PS1-layout */
    u16 n = rd16(r + 0x56A); /* PS1-layout */
    if (timer == 0) {
        if (n != 0) {
            --n;
            wr16(r + 0x56A, n); /* PS1-layout */
            record(&expected, image, 1, REC + 0x14, 30,
                   ((uint64_t)100 << 32) | (u32)(s32)(s16)rd16(image + AMP + 2 * n));
            effect(image);
        }
        if (flaw != 1) n = rd16(r + 0x56A); /* PS1-layout */
        wr16(r + 0x568, rd16(image + TIMER + 2 * n)); /* PS1-layout */
    } else wr16(r + 0x568, timer - (flaw == 2 ? 2 : 1)); /* PS1-layout */
    if (image[rd32(r + 0x574) & 0x1FFFFFu] == 0 && r[0xA7] != 0) { /* PS1-layout */
        record(&expected, image, 2, REC, 0, 0);
        r[0x510] ^= 0x5A; /* PS1-layout */
    }
}
void functest_st14_Stg_countdown_gate_step(void) {
    static const u16 timers[] = {0, 1, 0x8000, 0xFFFF};
    static const u16 amplitudes[] = {0x8000, 0xFFFF, 0, 0x7FFF};
    static const u16 reloads[] = {0, 1, 0x8000, 0xFFFF};
    static const u8 bytes[] = {0, 1, 0x80, 0xFF};
    unsigned t, n, gate, flag, i, flaw, kills[3] = {0};
    FtGenHook *old_hook = ft_hook_debris;
    memcpy(saved, ps1ram, sizeof saved); memcpy(scratch, g_scratch, sizeof scratch);
    ft_hook_debris = hook; active = 1;
    for (t = 0; t < 4; ++t) for (n = 0; n <= 4; ++n)
    for (gate = 0; gate < 4; ++gate) for (flag = 0; flag < 4; ++flag)
    for (script = 0; script < 2; ++script) {
        memset(ps1ram, 0x6D, PS1_RAM_SIZE);
        for (i = 0; i < 4; ++i) {
            wr16(ps1ram + AMP + 2 * i, amplitudes[i]);
            wr16(ps1ram + TIMER + 2 * i, reloads[i]);
        }
        wr16(ps1ram + REC + 0x568, timers[t]); wr16(ps1ram + REC + 0x56A, n);
        wr32(ps1ram + REC + 0x574, PS1_KSEG0_BASE + GATE);
        ps1ram[GATE] = bytes[gate]; ps1ram[GATE + 1] = bytes[(gate + 1) % 4];
        ps1ram[REC + 0xA7] = bytes[flag];
        memcpy(initial, ps1ram, sizeof initial);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected);
        memcpy(image, initial, sizeof image); model(0);
        st14__Stg_countdown_gate_step((StgRec *)(ps1ram + REC));
        FT_CHECK(memcmp(&actual, &expected, sizeof actual) == 0);
        FT_CHECK(memcmp(ps1ram, image, sizeof image) == 0);
        FT_CHECK(memcmp(g_scratch, scratch, sizeof scratch) == 0);
        /* Independent literal checks for timer/count behavior in the no-effect paths. */
        if (t != 0) {
            FT_CHECK(rd16(ps1ram + REC + 0x568) == (u16)(timers[t] - 1));
            FT_CHECK(rd16(ps1ram + REC + 0x56A) == n);
        } else if (!script || n == 0) {
            FT_CHECK(rd16(ps1ram + REC + 0x568) == reloads[n ? n - 1 : 0]);
        }
        for (flaw = 1; flaw <= 2; ++flaw) {
            memcpy(image, initial, sizeof image); memset(&expected, 0, sizeof expected); model(flaw);
            if (memcmp(&actual, &expected, sizeof actual) || memcmp(ps1ram, image, sizeof image)) ++kills[flaw];
        }
    }
    FT_CHECK(kills[1] > 0 && kills[2] > 0);
    active = 0; ft_hook_debris = old_hook;
    memcpy(ps1ram, saved, sizeof saved); memcpy(g_scratch, scratch, sizeof scratch);
}
