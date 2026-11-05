/* DATA-OK: synthetic records. The assembly chooses size words by kind, passes
 * either NULL or the +3 byte to the bank call, copies position/heading into
 * +348, then starts animation and steps once. Full call/return byte images. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st03__Stg_near_actor_init(StgRec *);
extern u8 D_80116E1C[];
#define REC 0x140000u
#define SIZE 0x580u
static u8 expected[SIZE];
static unsigned calls, mode, next_kind, next_flags;
static long long bank_arg;
static void put16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void put32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static void change(unsigned o, u8 v) { expected[o] = ps1ram[REC + o] = v; }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((void *)(intptr_t)a == ps1ram + REC);
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    if (calls == 0) {
        static const unsigned wide_kinds[] = {0x24, 0x30, 0x42, 0x53, 0x5C, 0x44};
        unsigned i; u32 sizes = 0x02000200, second = 0x200;
        FT_CHECK(kind == FTG_F9C4 && b == bank_arg && c == 0);
        /* The selector, flags, position and heading are all read after this call. */
        change(2, (u8)next_kind); change(0xD, (u8)next_flags);
        for (i = 0x14; i < 0x1C; i++) change(i, (u8)(i * 41 + mode));
        change(0x56, 0xA7); change(0x57, 0xF3);
        change(0xA, 0xEE); change(0x9, 0xDD); change(0xB, 0xCC);
        if (next_kind == 0x26) { sizes = 0x01D701D7; second = 0x1D7; }
        for (i = 0; i < sizeof(wide_kinds)/sizeof(*wide_kinds); i++)
            if (next_kind == wide_kinds[i]) { sizes = 0x021A021A; second = 0x21A; }
        if (next_kind == 0x5E) { sizes = 0x020001C0; second = 0x180; }
        put32(0x158, sizes); put32(0x15C, second); put16(0x15E, 0x4210);
        put16(0x348, 2); put16(0x350, 0); put16(0x368, next_flags & 0x10 ? 10000 : 5000);
        memcpy(expected + 0x354, expected + 0x14, 8); /* PS1-layout */
        memcpy(expected + 0x352, expected + 0x56, 2);
        put32(0x10, PS1_A(D_80116E1C));
        put16(0x54, 0); put16(0x58, 0); put16(0x44, 0); put16(0x48, 0);
        put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0); put32(0x78, 0);
        expected[8] = 1; expected[0xA] = 0; expected[0xB] = 0; expected[9] = next_flags & 7;
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_22A8 && b == 0 && c == 0);
        change(8, 0xEF); change(9, 0xAF); change(0x350, 0x71);
    } else {
        FT_CHECK(calls == 2 && kind == FTG_ST03_NEAR_STEP && b == 0 && c == 0);
        change(0xA, 0xBB); change(0x15E, 0xC2);
    }
    calls++;
    return 0;
}
void functest_st03_Stg_near_actor_init(void) {
    static const u8 flags[] = {0, 1, 7, 8, 0x10, 0x17, 0x80, 0xFF};
    static const u8 bank[] = {0, 1, 0x80, 0xFF};
    u8 saved[SIZE]; unsigned k, f, b, i;
    memcpy(saved, ps1ram + REC, SIZE); ft_gen_hook = hook;
    for (k = 0; k < 256; k++) for (f = 0; f < sizeof(flags); f++) for (b = 0; b < sizeof(bank); b++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 17 + k * 13 + f * 71);
        expected[2] = (u8)(k ^ 0x7D); expected[3] = bank[b]; expected[0xD] = flags[f] ^ 0xFF;
        memcpy(ps1ram + REC, expected, SIZE); expected[0] |= 2;
        bank_arg = bank[b] ? (long long)(intptr_t)(ps1ram + REC + 3) : 0;
        next_kind = k; next_flags = flags[f]; mode = f; calls = 0;
        st03__Stg_near_actor_init((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 3 && memcmp(ps1ram + REC, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL; memcpy(ps1ram + REC, saved, SIZE);
}
