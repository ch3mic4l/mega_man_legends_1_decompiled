/* DATA-OK: synthetic records only. PS1-layout offsets model the asm's stores
 * at each call boundary, including full records and the post-animation tail.
 * There are no conditional branches. Callees perturb subsequent input fields. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0d__St0d_animation_preview_init(StgRec *);
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned phase, seed;
static u32 height;
static void sh(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void sw(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static u16 lh(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static void disturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 17 + seed + phase * 3);
    memcpy(ps1ram + REC, expected, WIN);
}
static long long hook(int kind, long long a, long long b, long long c) {
    static const unsigned zero_words[] = {0x64,0x54,0x58,0x44,0x48,0x64,0x70,0x74};
    unsigned i;
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4); disturb();
        sh(0x14, (u16)-1200); sh(0x18, (u16)-237);
        for (i = 0; i < sizeof(zero_words)/sizeof(zero_words[0]); i++) sw(zero_words[i], 0);
    } else if (phase == 1) {
        FT_CHECK(kind == FTG_8E6C); disturb();
        sh(0x16, (u16)height); sw(0x158, 0x02000200); sh(0x56, 0xC00);
        sw(0x15C, 0x200); sh(0x15E, 0x4210); sh(0x54, 0); sh(0x58, 0); expected[0x360] = 0;
        sw(0x34, (u32)lh(0x14) << 16); sw(0x1C, (u32)lh(0x14) << 16);
        sw(0x3C, (u32)lh(0x18) << 16); sw(0x24, (u32)lh(0x18) << 16);
        sw(0x38, (u32)lh(0x16) << 16); sw(0x20, (u32)lh(0x16) << 16);
    } else {
        FT_CHECK(phase == 2 && kind == FTG_22A8); disturb(); sw(0x350, 0); expected[8]++;
    }
    phase++;
    return (s32)height;
}
void functest_st0d_St0d_animation_preview_init(void) {
    static const u32 heights[] = {0,1,0x7FFF,0x8000,0xFFFF,0x12345678,0xFFFFFEDCu};
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned i, j;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = hook;
    for (seed = 0; seed < 256; seed++) for (j = 0; j < sizeof(heights)/sizeof(heights[0]); j++) {
        height = heights[j]; phase = 0;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(seed * 31 + i * 43);
        memcpy(ps1ram + REC, expected, WIN); expected[0] |= 2;
        st0d__St0d_animation_preview_init((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + REC, saved, WIN);
}
