/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 80101524 calls Table_lookup_entry_stage(rec, NULL), then stores 0x02000200 at +0x158
 * and 0x42100200 at +0x15C
 * and sets the overlay words St15_vertex_schedule_10_11 / St15_vertex_schedule_12_13 to the address St15_vertex_schedules_10_13_entries
 * then calls Actor_anim_select_yaw_pose(rec, 0, 0)
 * and last bumps byte +8 (lbu/addiu/sb, wraps at 0xFF). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st15__St15_init_object_vertex_schedules_10_13(StgRec *);
#define REC 0x140000u
#define G1 0x10851Cu
#define G2 0x108520u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void stores(void) {
    const u32 w158 = 0x02000200u, w15C = 0x42100200u;
    memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
}
static void globals(void) {
    const u32 want1 = PS1_KSEG0_BASE | 0x102E04u, want2 = PS1_KSEG0_BASE | 0x102E04u;
    u32 got1, got2;
    memcpy(&got1, ps1ram + G1, 4); memcpy(&got2, ps1ram + G2, 4);
    FT_CHECK(got1 == want1); FT_CHECK(got2 == want2);
}
static void poisoned(void) {
    u32 got1, got2;
    memcpy(&got1, ps1ram + G1, 4); memcpy(&got2, ps1ram + G2, 4);
    FT_CHECK(got1 == 0xA5A5A5A5u && got2 == 0xA5A5A5A5u);
}
static long long call(int kind, long long a, long long b, long long c) {
    calls++;
    if (calls == 2) {
        FT_CHECK(kind == FTG_22A8 && a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
        stores(); snapshot();
        globals();
        return 0;
    }
    FT_CHECK(calls == 1 && kind == FTG_F9C4);
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
    snapshot();
    poisoned();
    return 0;
}
void functest_st15_St15_init_object_vertex_schedules_10_13(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[sizeof(expected)]; unsigned k, i;
    const u32 poison = 0xA5A5A5A5u; u8 sg[8];
    memcpy(sg, ps1ram + G1, 4); memcpy(sg + 4, ps1ram + G2, 4);
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 43 + k * 13 + 7);
        expected[8] = counts[k]; memcpy(ps1ram + REC, expected, sizeof(expected));
        memcpy(ps1ram + G1, &poison, 4); memcpy(ps1ram + G2, &poison, 4);
        calls = 0;
        st15__St15_init_object_vertex_schedules_10_13((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 2);
        stores(); expected[8] = (u8)(counts[k] + 1); snapshot();
        globals();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
    memcpy(ps1ram + G1, sg, 4); memcpy(ps1ram + G2, sg + 4, 4);
}
