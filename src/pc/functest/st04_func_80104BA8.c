/* DATA-OK: synthetic PS1-layout bytes, no game data.
 * ASM: f00 mask, f03 bank-pointer branch; draw words, sub-record constants
 * and actor resets before 22A8(r,2,0), DA8C(15), then overlay step.
 * Exhaust f03, vary f00, compare whole record/guards at each call and return. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st04__func_80104BA8(StgRec *);
#define REC 0x140010u
#define WIN 0x420u
static u8 expected[WIN];
static unsigned phase;
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 v) { expected[16 + off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    static const int order[] = {FTG_F9C4, FTG_22A8, FTG_DA8C, FTG_ST04_4CB8};
    FT_CHECK(phase < 4 && kind == order[phase] && image_ok());
    FT_CHECK(a == (phase == 2 ? 0xF : (long long)(intptr_t)(ps1ram + REC)) && c == 0);
    FT_CHECK(b == (phase == 0 && expected[19] ? (long long)(intptr_t)(ps1ram + REC + 3) : phase == 1 ? 2 : 0));
    if (phase++ == 0) {
        for (unsigned i = 0; i < 0x400; i++) poke(i, (u8)(i * 43 + expected[19]));
        word(0x158, 0x02000200); word(0x15C, 0x42100200);
        half(0x368, 0); word(0x36C, 0);
        half(0x374, (u16)-0xDFC); half(0x378, 0xB90); half(0x376, 0);
        half(0x54, 0); half(0x58, 0); word(0x44, 0); word(0x48, 0);
        half(0x6E, 0); half(0xB0, 0); half(0xB2, 0); word(0x78, 0); word(0x10, 0);
        expected[16 + 8] = 1; expected[16 + 9] = 0; half(0xA, 0);
    } else {
        poke(8, (u8)(0x90 + phase)); poke(0x158, (u8)(0xA0 + phase));
        poke(0x368, (u8)(0xB0 + phase));
    }
    return 0;
}
void functest_st04_func_80104BA8(void) {
    ft_gen_hook = call; ft_hook_solsw118 = call;
    for (unsigned bank = 0; bank < 256; bank++) for (unsigned f = 0; f < 256; f++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + f * 13 + bank);
        expected[16] = (u8)f; expected[19] = (u8)bank;
        memcpy(ps1ram + REC - 16, expected, WIN); expected[16] |= 2; phase = 0;
        st04__func_80104BA8((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 4 && image_ok());
    }
    ft_gen_hook = NULL; ft_hook_solsw118 = NULL;
}
