/* DATA-OK: synthetic actor and patterned guards. Asm st0e/4A80:
 * flag bit 0 selects animation D/E; only fAC changes before the call.
 * Heading is loaded after the call, then state/tint/reaction stores follow. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0e__Stg_actor_reaction_begin(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls, animation;
static u16 returned_heading;
static void half(u8 *p, u16 v) { memcpy(p, &v, 2); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_22A8 && (u8 *)(intptr_t)a == ps1ram + REC);
    FT_CHECK(b == animation && c == 0 && calls++ == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    /* A callee may change heading: the asm reads it on return. */
    half(expected + 0x56, returned_heading);
    memcpy(ps1ram + REC, expected, sizeof(expected));
    return 0;
}
void functest_st0e_Stg_actor_reaction_begin(void) {
    static const u16 flags[] = {0, 1, 2, 0x8000, 0xFFFE, 0xFFFF};
    static const u16 headings[] = {0,1,0x7FFF,0x8000,0xFFFF,0xFEDC};
    u8 saved[sizeof(expected)];
    unsigned n, h, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (n = 0; n < sizeof(flags)/sizeof(flags[0]); n++)
    for (h = 0; h < sizeof(headings)/sizeof(headings[0]); h++) {
        returned_heading=headings[h];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + n);
        half(expected + 0x1DA, flags[n]);
        memcpy(ps1ram + REC, expected, sizeof(expected));
        animation = flags[n] & 1 ? 0xD : 0xE;
        expected[0xAC] = animation; calls = 0;
        st0e__Stg_actor_reaction_begin((StgRec *)(ps1ram + REC));
        expected[0xE] = (flags[n] & 1) ? 0 : 1;
        half(expected + 0x380, returned_heading);
        expected[0xA] = expected[0x387] = 1;
        expected[0x64] = expected[0x65] = expected[0x66] = 0x10;
        FT_CHECK(calls == 1);
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
