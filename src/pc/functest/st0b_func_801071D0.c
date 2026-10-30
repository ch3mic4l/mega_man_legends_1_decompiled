/* DATA-OK: synthetic record offsets and constants from the target instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st0b__func_801071D0(void *, s32 *);
#define REC 0x1e0000u
#define TAB 0x1e1000u
static int calls;
static long long hook(int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && (u8 *)(intptr_t)a == r && (u8 *)(intptr_t)b == r + 3); /* PS1-layout */
        FT_CHECK(r[0] & 2); /* PS1-layout */
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_22A8 && (u8 *)(intptr_t)a == r && b == 0 && c == 0);
    } else if (calls == 2) {
        FT_CHECK(kind == FTG_ST0B_ROWTAB && (u8 *)(intptr_t)a == r && b == 3);
        FT_CHECK((u32)c == PS1_KSEG0_BASE + 0x11ABFCu);
        FT_CHECK(r[9] == 3 && r[10] == 0); /* PS1-layout */
        return calls++, (long long)(intptr_t)(ps1ram + TAB);
    } else FT_CHECK(0);
    calls++;
    return 0;
}
void functest_st0b_func_801071D0(void) {
    u8 save[0x200], before[0x200], want[0x200], tab_save[16];
    s32 out = 0;
    u32 i;
    u8 *r = ps1ram + REC;
    memcpy(save, r, sizeof save);
    memcpy(tab_save, ps1ram + TAB, sizeof tab_save);
    for (i = 0; i < sizeof before; i++) before[i] = (u8)(i * 37u + 11u);
    memcpy(r, before, sizeof before);
    memcpy(want, before, sizeof want);
    want[0] |= 2; want[9] = 3; want[10] = 0; want[13]++;
    want[0x158] = 0; want[0x159] = 2; want[0x15a] = 0; want[0x15b] = 2;
    want[0x15c] = 0; want[0x15d] = 2; want[0x15e] = 0x10; want[0x15f] = 0x42;
    for (i = 0; i < 6; i++) want[0x107 + 4 * i] = 0xff;
    calls = 0; ft_gen_hook = hook;
    st0b__func_801071D0(r, &out);
    ft_gen_hook = NULL;
    FT_CHECK(calls == 3);
    FT_CHECK((u32)out == PS1_KSEG0_BASE + TAB);
    FT_CHECK(ps1ram[TAB + 12] == 7);
    FT_CHECK(memcmp(r, want, sizeof want) == 0);
    memcpy(r, save, sizeof save);
    memcpy(ps1ram + TAB, tab_save, sizeof tab_save);
}
