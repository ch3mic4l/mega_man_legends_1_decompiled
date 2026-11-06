/* DATA-OK: synthetic PS1-layout record. Assembly snapshots 8/16/8 bytes of
 * pos/fix/rot before every state; 0 initializes and calls F9C4,22A8(1,0),
 * then increments reread f08; 2 calls 2488; all other byte states only copy. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_80108864(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static unsigned calls, value;
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void poke(unsigned off, u8 v) { expected[16 + off] = rec()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static long long hook(int k, long long a, long long b, long long c) {
    image(); FT_CHECK((void *)(intptr_t)a == rec());
    if (k == FTG_F9C4) {
        FT_CHECK(calls++ == 0 && b == 0 && c == 0);
        poke(0x159, 0xCD); poke(0x15F, 0xBA); poke(0x79, 0x87); poke(0x0C, 0x76);
        word(0x158, 0x02000200); word(0x15C, 0x200); half(0x15E, 0x4210);
        word(0x78, 0); half(0x44, 0); half(0x46, 0); half(0x48, 0);
        expected[16 + 0xC] = expected[16 + 0xD] = 0;
    } else if (k == FTG_22A8) {
        FT_CHECK(calls++ == 1 && b == 1 && c == 0);
        poke(8, (u8)value); expected[16 + 8]++;
    } else {
        FT_CHECK(k == FTG_2488 && calls++ == 0 && b == 0 && c == 0);
        poke(8, (u8)value);
    }
    poke(0x14, 0xA9); poke(0x54, 0xCB); /* snapshots must retain pre-call values */
    return 0;
}
void functest_st17_func_80108864(void) {
    unsigned state, i;
    ft_gen_hook = hook;
    for (value = 0; value < 256; value++) for (state = 0; state < 256; state++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 31 + value);
        expected[16 + 8] = (u8)state; memcpy(ps1ram + BASE, expected, SIZE);
        memcpy(expected + 16 + 0x2C, expected + 16 + 0x14, 8);
        memcpy(expected + 16 + 0x34, expected + 16 + 0x1C, 16);
        memcpy(expected + 16 + 0x5C, expected + 16 + 0x54, 8);
        if (state == 0) expected[16] |= 2;
        calls = 0; st17__func_80108864((StgRec *)rec());
        image(); FT_CHECK(calls == (state == 0 ? 2u : state == 2 ? 1u : 0u));
    }
    ft_gen_hook = NULL;
}
