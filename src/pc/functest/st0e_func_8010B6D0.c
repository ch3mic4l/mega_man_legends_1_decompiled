/* DATA-OK: synthetic scene-flag results and patterned record guards.
 * Asm B6D0 selects flags 605/606/604 for f05=0/1/2, optionally plays
 * sound, sets the selected flag, then writes the three record fields. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0e__func_8010B6D0(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls, flag;
static s32 query_result;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static s32 query(u32 n) {
    FT_CHECK(n == flag && calls++ == 0); snapshot(); return query_result;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(id == 0x11E && pos == ps1ram + REC + 0x38 && calls++ == 1); snapshot();
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_DA8C && a == flag && b == 0 && c == 0);
    FT_CHECK(calls++ == (query_result ? 1u : 2u)); snapshot(); return 0;
}
void functest_st0e_func_8010B6D0(void) {
    static const s32 returns[] = {0, 1, -1, 0x100};
    u8 saved[sizeof(expected)]; unsigned k, r, i;
    u32 value = 0x10;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_hook_Sce_flag_test = query; ft_hook_func_8001A050 = sound; ft_gen_hook = call;
    for (k = 0; k < 256; k++) for (r = 0; r < 4; r++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + k + r);
        expected[5] = k; memcpy(ps1ram + REC, expected, sizeof(expected));
        flag = k == 0 ? 0x605 : k == 1 ? 0x606 : 0x604;
        calls = 0; query_result = returns[r];
        st0e__func_8010B6D0((StgRec *)(ps1ram + REC));
        memcpy(expected + 0x2C, &value, 4); expected[9] = 2; expected[0xB] = 0x80;
        FT_CHECK(calls == (k < 3 ? (query_result ? 2u : 3u) : 0u)); snapshot();
    }
    ft_hook_Sce_flag_test = NULL; ft_hook_func_8001A050 = NULL; ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
