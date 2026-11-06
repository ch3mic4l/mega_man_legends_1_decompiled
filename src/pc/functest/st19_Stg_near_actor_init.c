/* DATA-OK: synthetic records and symbol addresses, no game data.
 * Asm model: optional +3 pointer; kind-dependent display dimensions;
 * +D mask 0x10 radius and low-three-bit mode; sub-record position/yaw,
 * resets and table word, followed by animation zero then near-step.
 * Every kind byte and all branch/mask outcomes; recording callbacks
 * alter inputs before their reloads. Complete PS1-layout call/return
 * images include guards and every untouched byte. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st19__Stg_near_actor_init(StgRec *);
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
#define STEP FTG_SOLSW109_ST19_NEAR
static u8 expected[SIZE];
static unsigned seen, mutation;
static long long first_b;
static void half(unsigned off, u16 value) { memcpy(expected + 16 + off, &value, 2); }
static void word(unsigned off, u32 value) { memcpy(expected + 16 + off, &value, 4); }
static void effect(u8 *p, unsigned event) {
    static const unsigned fields[] = {0, 2, 3, 8, 9, 10, 11, 13, 0x14, 0x18, 0x56, 0x158, 0x15C, 0x348, 0x368, 0xB1};
    unsigned i;
    if (!mutation) return;
    for (i = 0; i < sizeof(fields) / sizeof(fields[0]); i++) p[16 + fields[i]] ^= (u8)(0x97 + event * 37);
}
static long long hook(int kind, long long a, long long b, long long c) {
    static const int order[] = {FTG_F9C4, FTG_22A8, STEP};
    FT_CHECK(seen < 3); if (seen >= 3) return 0;
    FT_CHECK(kind == order[seen] && a == (intptr_t)(ps1ram + REC) && c == 0);
    FT_CHECK(b == (seen == 0 ? first_b : 0));
    FT_CHECK(memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
    effect(expected, seen); effect(ps1ram + REC - 16, seen);
    if (seen == 0) {
        u8 kind_byte = expected[16 + 2];
        u32 first = 0x02000200, second = 0x200;
        if (kind_byte == 0x26) { first = 0x01D701D7; second = 0x1D7; }
        else if (kind_byte == 0x24 || kind_byte == 0x30 || kind_byte == 0x42 || kind_byte == 0x53 || kind_byte == 0x5C || kind_byte == 0x44) { first = 0x021A021A; second = 0x21A; }
        else if (kind_byte == 0x5E) { first = 0x020001C0; second = 0x180; }
        word(0x158, first); word(0x15C, second); half(0x15E, 0x4210);
        half(0x348, 2); half(0x350, 0); half(0x368, (expected[16 + 13] & 0x10) ? 10000 : 5000);
        memcpy(expected + 16 + 0x354, expected + 16 + 0x14, 8);
        memcpy(expected + 16 + 0x352, expected + 16 + 0x56, 2);
        word(0x10, PS1_KSEG0_BASE + 0x117788u);
        half(0x54, 0); half(0x58, 0); half(0x44, 0); half(0x48, 0); half(0x6E, 0); half(0xB0, 0); half(0xB2, 0); word(0x78, 0);
        expected[16 + 8] = 1; expected[16 + 10] = expected[16 + 11] = 0; expected[16 + 9] = expected[16 + 13] & 7;
    }
    seen++;
    return 0;
}
void functest_st19_Stg_near_actor_init(void) {
    static const u8 flags[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0x10, 0x17, 0x80, 0x8F, 0x90, 0xFF};
    static const u8 optional[] = {0, 1, 128, 255};
    u8 saved[SIZE]; FtGenHook *old = ft_gen_hook;
    unsigned k, d, o, i;
    int old_wrap = ft_solsw109_wrap;
    memcpy(saved, ps1ram + REC - 16, SIZE); ft_gen_hook = hook; ft_solsw109_wrap = 1;
    for (mutation = 0; mutation < 2; mutation++) for (k = 0; k < 256; k++) for (d = 0; d < sizeof(flags); d++) for (o = 0; o < sizeof(optional); o++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + k * 71 + d * 13 + o * 7 + (i >> 4) * 11);
        expected[16] = flags[d]; expected[16 + 2] = (u8)k; expected[16 + 3] = optional[o]; expected[16 + 13] = flags[d];
        memcpy(ps1ram + REC - 16, expected, SIZE); expected[16] |= 2;
        first_b = optional[o] ? (intptr_t)(ps1ram + REC + 3) : 0; seen = 0;
        st19__Stg_near_actor_init((StgRec *)(ps1ram + REC));
        FT_CHECK(seen == 3 && memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
    }
    ft_solsw109_wrap = old_wrap; ft_gen_hook = old; memcpy(ps1ram + REC - 16, saved, SIZE);
}
