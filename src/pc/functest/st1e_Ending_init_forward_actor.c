/* DATA-OK: patterned synthetic record.
 * Asm 1AF0 calls Table_lookup_entry_stage(rec, 0), stores 0x02000200 at +0x158 and
 * 0x42100200 at +0x15C (the second in the delay slot of
 * Actor_anim_select_yaw_pose(rec, 0, 0)), then bumps byte +8 after that call. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1e__Ending_init_forward_actor(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static u8 count;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static long long call(int kind, long long a, long long b, long long c) {
    const u32 w158 = 0x02000200u, w15C = 0x42100200u;
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4); snapshot();
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
    } else {
        FT_CHECK(kind == FTG_22A8 && calls == 1); snapshot();
        expected[8] = (u8)(count + 1);
    }
    calls++; return 0;
}
void functest_st1e_Ending_init_forward_actor(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[sizeof(expected)]; unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 31 + k * 5 + 1);
        count = counts[k]; expected[8] = count;
        memcpy(ps1ram + REC, expected, sizeof(expected));
        calls = 0;
        st1e__Ending_init_forward_actor((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 2); snapshot();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
