/* DATA-OK: synthetic PS1-layout records. Assembly model: f08 zero sets f00|2,
 * calls F9C4, writes colors and f78, calls 22A8(0,0), increments reread f08.
 * Nonzero f08 calls 2488. Compare the entire guarded record at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_80108998(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static unsigned calls, mode;
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[16 + off] = rec()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static long long hook(int k, long long a, long long b, long long c) {
    image();
    FT_CHECK((void *)(intptr_t)a == rec() && b == 0 && c == 0);
    if (k == FTG_F9C4) {
        FT_CHECK(calls++ == 0);
        poke(8, (u8)(mode * 83));
        poke(0x79, 0xCC); poke(0x159, 0xDD); poke(0x15E, 0xEE);
        word(0x158, 0x02000200); word(0x15C, 0x42100200); word(0x78, 0);
    } else if (k == FTG_22A8) {
        FT_CHECK(calls++ == 1);
        poke(8, mode == 0 ? 0 : mode == 1 ? 0x7F : 0xFF);
        poke(0x0D, 0x74); poke(0x15F, 0x51);
        expected[16 + 8]++;
    } else {
        FT_CHECK(k == FTG_2488 && calls++ == 0);
        poke(8, 0xE3); poke(0x79, 0x67);
    }
    return 0;
}
void functest_st17_func_80108998(void) {
    unsigned state, i;
    ft_gen_hook = hook;
    for (mode = 0; mode < 3; mode++) for (state = 0; state < 256; state++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + mode * 41 + state);
        expected[16 + 8] = (u8)state;
        memcpy(ps1ram + BASE, expected, SIZE);
        if (state == 0) expected[16] |= 2;
        calls = 0;
        st17__func_80108998((StgRec *)rec());
        image(); FT_CHECK(calls == (state == 0 ? 2u : 1u));
    }
    ft_gen_hook = NULL;
}
