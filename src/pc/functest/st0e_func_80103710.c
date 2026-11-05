/* DATA-OK: synthetic state words, signed turn inputs and byte counters.
 * Asm 3710 gates on type 2 and masked state 060000, then unsigned age < B4.
 * Calls must be turn -> move, with masked heading visible to move. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "playerpos.h"
#include <string.h>
void st0e__func_80103710(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static s32 delta;
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static s32 turn(SVECTOR *p, SVECTOR *target, s16 heading, s32 limit) {
    s16 h, l; memcpy(&h, expected + 0x56, 2); memcpy(&l, expected + 0x382, 2);
    FT_CHECK((u8 *)p == ps1ram + REC + 0x14 && (void *)target == (void *)D_800B51C4);
    FT_CHECK(heading == h && limit == l && calls++ == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    return delta;
}
static void move(u8 *p, s32 x, s32 y, s32 z) {
    u16 h; s16 speed; memcpy(&h, expected + 0x56, 2); memcpy(&speed, expected + 0x44, 2);
    half(0x56, (h + (u32)delta) & 0xFFF);
    FT_CHECK(p == ps1ram + REC && x == speed && y == 0 && z == 0 && calls++ == 1);
    FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
}
void functest_st0e_func_80103710(void) {
    static const u8 kinds[] = {0, 1, 2, 3, 255};
    static const u32 words[] = {0x00060000, 0xAA060055, 0x00060100, 0x00050000, 0x00060001};
    static const u8 ages[] = {0, 1, 0xB3, 0xB4, 0xB5, 255};
    static const u8 reset_flags[] = {0,0x7F,0x80,0xFF};
    static const s16 values[] = {-32768, -1, 0, 1, 0xFFF, 32767};
    u8 saved[sizeof(expected)]; unsigned k, w, a, v, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_hook_func_80031BEC = turn; ft_hook_func_8002FEA4 = move;
    for (k = 0; k < 5; k++) for (w = 0; w < 5; w++) for (a = 0; a < 6; a++) for (v = 0; v < 6; v++) {
        int special = kinds[k] == 2 && (words[w] & 0xFFFF00) == 0x60000;
        int stop = special && ages[a] >= 0xB4;
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + k + w + a);
        memcpy(expected + 8, &words[w], 4); expected[3] = kinds[k]; expected[0xCB] = ages[a]; expected[0xCA]=reset_flags[(k+w+a+v)%4];
        half(0x56, (u16)values[v]); half(0x44, (u16)values[(v+1)%6]); half(0x382, (u16)values[(v+2)%6]);
        memcpy(ps1ram + REC, expected, sizeof(expected)); calls = 0; delta = values[(v+3)%6];
        st0e__func_80103710((StgRec *)(ps1ram + REC));
        if (stop) { expected[0xCB] = 0; expected[9] = 1; expected[0xA] = 0; expected[0xCA] &= 0x7F; }
        else if (special) expected[0xCB]++;
        FT_CHECK(calls == (stop ? 0u : 2u));
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    }
    ft_hook_func_80031BEC = NULL; ft_hook_func_8002FEA4 = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
