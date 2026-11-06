/* DATA-OK: synthetic complete records only. PS1-layout offsets model the asm's
 * material cases and reset stores, with full images at F9C4, animation and step.
 * Every kind byte, optional argument arm, flag bit and state mask is exercised. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st0d__Stg_near_actor_init(StgRec *);
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned phase, kind, flags, input_arg, perturb;
static void sh(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void sw(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static u16 lh(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static void disturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 17 + phase * 13 + kind);
    memcpy(ps1ram + REC, expected, WIN);
}
static long long hook(int id, long long a, long long b, long long c) {
    static const unsigned clear_halves[] = {0x54,0x58,0x44,0x48,0x6E,0xB0,0xB2};
    u32 size, xy;
    unsigned i;
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0);
    if (phase == 0) {
        FT_CHECK(id == FTG_F9C4 && b == (input_arg ? (long long)(intptr_t)(ps1ram + REC + 3) : 0));
        if (perturb) disturb();
        expected[2] = (u8)kind; expected[13] = (u8)flags;
        memcpy(ps1ram + REC, expected, WIN);
        if (kind == 0x26) { xy = 0x01D701D7; size = 0x1D7; }
        else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) { xy = 0x021A021A; size = 0x21A; }
        else if (kind == 0x5E) { xy = 0x020001C0; size = 0x180; }
        else { xy = 0x02000200; size = 0x200; }
        sw(0x158, xy); sw(0x15C, size); sh(0x15E, 0x4210);
        sh(0x348, 2); sh(0x350, 0); sh(0x368, flags & 0x10 ? 10000 : 5000);
        memcpy(expected + 0x354, expected + 0x14, 8); sh(0x352, lh(0x56));
        sw(0x10, PS1_KSEG0_BASE + 0x10E1D8);
        for (i = 0; i < sizeof(clear_halves)/sizeof(clear_halves[0]); i++) sh(clear_halves[i], 0);
        sw(0x78, 0); expected[8] = 1; expected[10] = expected[11] = 0; expected[9] = flags & 7;
    } else if (phase == 1) {
        FT_CHECK(id == FTG_22A8 && b == 0); if (perturb) disturb();
    } else {
        FT_CHECK(phase == 2 && id == FTG_ST0D_NEARSTEP && b == 0); if (perturb) disturb();
    }
    phase++; return 0;
}
void functest_st0d_Stg_near_actor_init(void) {
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned i, j;
    static const unsigned args[] = {0,1,0x80,0xFF};
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = hook;
    for (kind = 0; kind < 256; kind++) for (j = 0; j < 4; j++) for (perturb = 0; perturb < 2; perturb++) {
        flags = (kind + j * 73) & 255; input_arg = args[j]; phase = 0;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(kind * 31 + j * 13 + i * 43);
        expected[2] = (u8)(kind ^ (perturb ? 0x5A : 0)); expected[3] = (u8)input_arg;
        expected[13] = (u8)(flags ^ (perturb ? 0x55 : 0));
        memcpy(ps1ram + REC, expected, WIN); expected[0] |= 2;
        st0d__Stg_near_actor_init((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + REC, saved, WIN);
}
