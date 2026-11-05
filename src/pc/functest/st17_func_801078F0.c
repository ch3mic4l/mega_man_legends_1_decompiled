/* DATA-OK: synthetic PS1-layout record. Assembly stores colors and f00|2,
 * calls F9C4, 22A8(1,0), 7AA4(rec,rec+4E0,6), clears f0D and increments
 * reread f09. Guarded images at each boundary include callee-written data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_801078F0(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static unsigned calls, value;
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[16 + off] = rec()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static long long hook(int k, long long a, long long b, long long c) {
    image(); FT_CHECK((void *)(intptr_t)a == rec());
    switch (calls++) {
    case 0: FT_CHECK(k == FTG_F9C4 && b == 0 && c == 0); break;
    case 1: FT_CHECK(k == FTG_22A8 && b == 1 && c == 0); break;
    case 2:
        FT_CHECK(k == FTG_ST17_7AA4 && (void *)(intptr_t)b == rec() + 0x4E0 && c == 6);
        break;
    default: FT_CHECK(0); break;
    }
    poke(0x09, (u8)(value + calls)); poke(0x0D, (u8)(0x70 + calls));
    poke(0x15E, (u8)(0xE0 + calls)); poke(0x4E0, (u8)(value ^ calls));
    if (calls == 3) { expected[16 + 0x0D] = 0; expected[16 + 9]++; }
    return 0;
}
void functest_st17_func_801078F0(void) {
    unsigned i;
    ft_gen_hook = hook;
    for (value = 0; value < 256; value++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 29 + value);
        memcpy(ps1ram + BASE, expected, SIZE);
        word(0x158, 0x02000200); word(0x15C, 0x42100200); expected[16] |= 2;
        calls = 0; st17__func_801078F0((StgRec *)rec());
        image(); FT_CHECK(calls == 3);
    }
    ft_gen_hook = NULL;
}
