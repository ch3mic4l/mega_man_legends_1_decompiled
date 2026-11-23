/* DATA-OK: synthetic record bytes, no game data.
 * st0a Stg_step_woods_actor_turn_entry (asm). f09 0: f00 |= 2; F9C4(r, 0); word +0x158 = 0x02000200, word +0x15C = 0x200, halfword
 * +0x15E = 0x4210, fAC = 9, fAD = 0xFF, word +0x78 = 0, f110 = 7, arg2[1] = 0, f09 = (f09 reread after F9C4) + 1.
 * f09 1: f56 += 0x80; f09 + 1 when arg1[6] == 3. f09 2: f56 += 0x80; when (f56 & 0xFFF) > 0xC00, f56 = 0xC00 and
 * f09 + 1. f09 3: when arg1[6] == 4, f09 = 0 and f08 + 1. Other f09: nothing. No other call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_step_woods_actor_turn_entry(StgRec *, u8 *, s16 *);
#define REC 0x140000u
#define WIN 0x600u
#define ARG1 0x400u
#define ARG2 0x500u
static u8 expected[WIN];
static unsigned phase;
static u8 reread;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_F9C4 && phase == 0 && image_ok() && (u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    /* f09 is reread after this call; every later store lands on a changed byte */
    poke(9, reread);
    poke(0x158, 0x81); poke(0x15B, 0x82); poke(0x15C, 0x83); poke(0x15D, 0x84); poke(0x15F, 0x85);
    poke(0xAC, 0x86); poke(0xAD, 0x87); poke(0x79, 0x88); poke(0x7B, 0x89); poke(0x110, 0x8A);
    poke(ARG2 + 2, 0x8B); poke(ARG2 + 3, 0x8C);
    put32(expected + 0x158, 0x02000200u); put32(expected + 0x15C, 0x200u); put16(expected + 0x15E, 0x4210);
    expected[0xAC] = 9; expected[0xAD] = 0xFF; put32(expected + 0x78, 0); expected[0x110] = 7;
    put16(expected + ARG2 + 2, 0); expected[9] = (u8)(reread + 1);
    phase = 1;
    return 0;
}
static void exercise(unsigned f09, unsigned a6, unsigned f56, unsigned seed) {
    unsigned i;
    u16 n;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + seed * 17 + (i >> 3));
    expected[9] = (u8)f09; expected[ARG1 + 6] = (u8)a6; put16(expected + 0x56, (u16)f56);
    reread = (u8)(seed * 23 + 9);
    memcpy(ps1ram + REC, expected, WIN);
    phase = 1;
    n = (u16)(f56 + 0x80);
    switch (f09) {
    case 0: expected[0] |= 2; phase = 0; break;
    case 1: put16(expected + 0x56, n); if (a6 == 3) expected[9] = 2; break;
    case 2:
        put16(expected + 0x56, n);
        if ((n & 0xFFF) > 0xC00) { put16(expected + 0x56, 0xC00); expected[9] = 3; }
        break;
    case 3: if (a6 == 4) { expected[9] = 0; expected[8]++; } break;
    }
    st0a__Stg_step_woods_actor_turn_entry((StgRec *)(ps1ram + REC), ps1ram + REC + ARG1, (s16 *)(ps1ram + REC + ARG2));
    FT_CHECK(phase == 1 && image_ok());
}
void functest_st0a_Stg_step_woods_actor_turn_entry(void) {
    static const u8 a6s[] = {0, 2, 3, 4, 5, 0x83, 0xFF};
    static const u16 f56s[] = {0, 0xB7F, 0xB80, 0xB81, 0xF7F, 0xF80, 0x7F80, 0x8B81, 0xFF80, 0xFFFF, 0x1234};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned f09, j, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (f09 = 0; f09 < 256; f09++) for (j = 0; j < 7; j++) for (k = 0; k < 11; k += 5) {
        exercise(f09, a6s[j], f56s[k], f09 * 7 + j + k * 3); cases++;
    }
    for (j = 0; j < 7; j++) for (k = 0; k < 11; k++) { exercise(1, a6s[j], f56s[k], j * 11 + k); exercise(2, a6s[j], f56s[k], j + k * 5); cases += 2; }
    for (k = 0; k < 0x10000; k += 0x3F) { exercise(2, 3, k, k); cases++; }
    for (k = 0xB78; k < 0xB90; k++) { exercise(2, 0, k, k); exercise(2, 0, k + 0x5000, k); cases += 2; }
    FT_CHECK(cases == 256 * 7 * 3 + 7 * 11 * 2 + 1041 + 48);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
