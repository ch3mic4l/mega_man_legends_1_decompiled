/* DATA-OK: synthetic record. Asm switches unsigned +5 over 0/1/2,
 * queries 605/606/604, optionally sounds, then sets the flag before stores.
 * Every call boundary and the complete final record are compared. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__func_80103810(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned calls, selected;
static s32 answer;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram+BASE, expected, SIZE) == 0); }
static s32 query(u32 flag) {
    FT_CHECK(calls++ == 0 && flag == selected); snapshot(); return answer;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(calls++ == 1 && id == 0x11E && pos == ps1ram+BASE+16+0x38); snapshot();
}
static long long set_flag(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_DA8C && a == selected && b == 0 && c == 0);
    FT_CHECK(calls++ == (answer ? 1u : 2u)); snapshot(); return 0;
}
void functest_st14_func_80103810(void) {
    static const u32 mapping[] = {0x605, 0x606, 0x604};
    static const s32 answers[] = {0, 1, -1, 0x100};
    u8 saved[SIZE]; unsigned k, r, i; u32 word = 0x10;
    memcpy(saved, ps1ram+BASE, SIZE);
    ft_hook_Sce_flag_test = query; ft_hook_func_8001A050 = sound; ft_gen_hook = set_flag;
    for (k = 0; k < 256; k++) for (r = 0; r < 4; r++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(37*i+k+r);
        expected[16+5] = (u8)k; memcpy(ps1ram+BASE, expected, SIZE);
        selected = k < 3 ? mapping[k] : 0; answer = answers[r]; calls = 0;
        st14__func_80103810((StgRec *)(ps1ram+BASE+16));
        memcpy(expected+16+0x2C, &word, 4); expected[16+9] = 2; expected[16+0xB] = 0x80;
        FT_CHECK(calls == (k < 3 ? (answer ? 2u : 3u) : 0u)); snapshot();
    }
    ft_hook_Sce_flag_test = NULL; ft_hook_func_8001A050 = NULL; ft_gen_hook = NULL;
    memcpy(ps1ram+BASE, saved, SIZE);
}
