/* DATA-OK: synthetic PS1-layout record. Assembly: f0A != 0 has no effects;
 * zero initializes rotation/colors/flag, calls F9C4, 22A8(1,0), 14FC4(sub,1),
 * clears f0D, increments reread f09/f0A. Check guarded images at each call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st19__St19_init_group_actor_script_cursors(StgRec *);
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
    switch (calls++) {
    case 0: FT_CHECK(k == FTG_F9C4 && b == 0 && c == 0); break;
    case 1: FT_CHECK(k == FTG_22A8 && b == 1 && c == 0); break;
    case 2: FT_CHECK(k == FTG_ST19_4FC4 && (void *)(intptr_t)b == rec() + 0x4E0 && c == 1); break;
    default: FT_CHECK(0); break;
    }
    poke(9, (u8)(value + calls)); poke(0xA, (u8)(value ^ calls));
    poke(0xD, 0x76); poke(0x15E, (u8)calls); poke(0x4E0, (u8)value);
    if (calls == 3) { expected[16 + 0xD] = 0; expected[16 + 9]++; expected[16 + 0xA]++; }
    return 0;
}
void functest_st19_St19_init_group_actor_script_cursors(void) {
    unsigned state, i;
    ft_gen_hook = hook;
    for (value = 0; value < 256; value++) for (state = 0; state < 256; state++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 19 + value);
        expected[16 + 0xA] = (u8)state;
        memcpy(ps1ram + BASE, expected, SIZE);
        if (state == 0) {
            half(0x54, 0); half(0x56, 0x400); half(0x58, 0);
            word(0x158, 0x02000200); word(0x15C, 0x42100200); expected[16] |= 2;
        }
        calls = 0; st19__St19_init_group_actor_script_cursors((StgRec *)rec());
        image(); FT_CHECK(calls == (state == 0 ? 3u : 0u));
    }
    ft_gen_hook = NULL;
}
