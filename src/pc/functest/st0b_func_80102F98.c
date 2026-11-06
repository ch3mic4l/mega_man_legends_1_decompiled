/* DATA-OK: synthetic records, no game data.
 * Asm: two display words and flag mask precede F9C4, 22A8, then the
 * sub-record call. Afterwards +9=1, +A=0 and the reread +D increments.
 * No conditional branches. Complete PS1-layout images at each call and
 * on return check stores, untouched bytes and writes left by callees. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0b__func_80102F98(StgRec *);
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned seen, mode;
static void word(unsigned off, u32 value) { memcpy(expected + 16 + off, &value, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    static const int order[] = {FTG_F9C4, FTG_22A8, FTG_ST0B_33C8};
    u8 *actual = ps1ram + REC - 16; /* PS1-layout: complete record with guards */
    FT_CHECK(seen < 3);
    if (seen >= 3) return 0;
    FT_CHECK(kind == order[seen] && a == (intptr_t)(ps1ram + REC) && c == 0);
    FT_CHECK(b == (seen == 0 ? 0 : seen == 1 ? 1 : (intptr_t)(ps1ram + REC + 0x4E0)));
    FT_CHECK(memcmp(actual, expected, SIZE) == 0);
    if (mode) {
        unsigned i;
        static const unsigned offsets[] = {0, 9, 10, 13, 0x158, 0x15C, 0x4E0};
        for (i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
            unsigned p = 16 + offsets[i];
            actual[p] = expected[p] = (u8)(expected[p] ^ (0x51 + seen * 33));
        }
        actual[16 + 13] = expected[16 + 13] = seen == 2 ? 255 : 127;
    }
    seen++;
    return 0;
}
void functest_st0b_func_80102F98(void) {
    static const u8 bytes[] = {0, 1, 2, 0x7F, 0x80, 0xFD, 0xFE, 0xFF};
    u8 saved[SIZE];
    FtGenHook *old = ft_gen_hook;
    unsigned i, j, k;
    memcpy(saved, ps1ram + REC - 16, SIZE);
    ft_gen_hook = hook;
    for (mode = 0; mode < 2; mode++) for (j = 0; j < sizeof(bytes); j++) for (k = 0; k < sizeof(bytes); k++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + j * 13 + k * 71);
        expected[16] = bytes[j]; expected[16 + 13] = bytes[k];
        memcpy(ps1ram + REC - 16, expected, SIZE);
        word(0x158, 0x02000200); word(0x15C, 0x42100200); expected[16] |= 2;
        seen = 0;
        st0b__func_80102F98((StgRec *)(ps1ram + REC));
        expected[16 + 9] = 1; expected[16 + 10] = 0; expected[16 + 13]++;
        FT_CHECK(seen == 3 && memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
    }
    ft_gen_hook = old;
    memcpy(ps1ram + REC - 16, saved, SIZE);
}
