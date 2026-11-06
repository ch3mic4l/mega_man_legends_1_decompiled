/* DATA-OK: synthetic PS1-layout records. Assembly sets flag, calls F9C4,
 * initializes colors/animation and two arg2 halfwords, calls 919C(6), 91C4(9),
 * then clears f09 and increments reread f08. Images check every observable store. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_80108B28(StgRec *, void *, void *);
#define BASE 0x140000u
#define SIZE 0x900u
static u8 expected[SIZE];
static unsigned calls, value, sub;
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void poke(unsigned off, u8 v) { expected[16 + off] = rec()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static long long hook(int k, long long a, long long b, long long c) {
    image(); FT_CHECK((void *)(intptr_t)a == rec());
    if (calls == 0) {
        FT_CHECK(k == FTG_F9C4 && b == 0 && c == 0);
        poke(0x15F, 0x87); poke(0x79, 0x98); poke(0xAC, 0x67); poke(0xAD, 0x43);
        poke(sub, 0x34); poke(sub + 3, 0x65);
        word(0x158, 0x02000200); word(0x15C, 0x200); half(0x15E, 0x4210);
        expected[16 + 0xAC] = 9; word(0x78, 0); expected[16 + 0xAD] = 0xFF;
        half(sub, 0); half(sub + 2, 0);
    } else {
        FT_CHECK(calls < 3 && k == (calls == 1 ? FTG_ST17_919C : FTG_ST17_91C4));
        FT_CHECK((void *)(intptr_t)b == rec() + sub && c == (calls == 1 ? 6 : 9));
        poke(sub, (u8)(value + calls)); poke(sub + 3, (u8)(value ^ calls));
        poke(8, (u8)(value + calls)); poke(9, 0x91);
        if (calls == 2) { expected[16 + 9] = 0; expected[16 + 8]++; }
    }
    calls++;
    return 0;
}
void functest_st17_func_80108B28(void) {
    unsigned i;
    ft_gen_hook = hook;
    for (sub = 0x4E0; sub <= 0x700; sub += 0x220) for (value = 0; value < 256; value++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + value);
        memcpy(ps1ram + BASE, expected, SIZE); expected[16] |= 2;
        calls = 0; st17__func_80108B28((StgRec *)rec(), rec() + 0x600, rec() + sub);
        image(); FT_CHECK(calls == 3);
    }
    ft_gen_hook = NULL;
}
