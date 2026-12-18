/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 801019D0 calls Table_lookup_entry_stage(rec, NULL), then stores 0x02000200 at +0x158
 * and 0x42100200 at +0x15C
 * and last bumps byte +8 (lbu/addiu/sb, wraps at 0xFF). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st15__St15_init_actor_model_a(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void stores(void) {
    const u32 w158 = 0x02000200u, w15C = 0x42100200u;
    memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
}
static long long call(int kind, long long a, long long b, long long c) {
    calls++;
    FT_CHECK(calls == 1 && kind == FTG_F9C4);
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
    snapshot();
    return 0;
}
void functest_st15_St15_init_actor_model_a(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[sizeof(expected)]; unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 47 + k * 13 + 7);
        expected[8] = counts[k]; memcpy(ps1ram + REC, expected, sizeof(expected));
        calls = 0;
        st15__St15_init_actor_model_a((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 1);
        stores(); expected[8] = (u8)(counts[k] + 1); snapshot();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
