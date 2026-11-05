/* DATA-OK: synthetic ground-probe matrix and record guards. Asm models the
 * collision mask, signed saved height, movement/fallback gates and exact copies.
 * Call snapshots verify clear -> collision -> optional height -> final stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>
void st0e__func_8010645C(StgRec *);
#define REC 0x140000u
#define FLAGS 0xEC
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static s32 collision, height;
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static s32 probe(u8 *p) {
    FT_CHECK(p == ps1ram + REC && calls++ == 0);
    FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
    /* Flags written by the callee must be preserved by the caller's OR. */
    word(FLAGS, 0x80); memcpy(p, expected, sizeof(expected));
    return collision;
}
static s32 ground(u8 *p) {
    FT_CHECK(p == ps1ram + REC && calls++ == 1);
    word(FLAGS, 0x80 | ((collision & 0xF00) != 0));
    FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
    return height;
}
void functest_st0e_func_8010645C(void) {
    static const s32 masks[] = {0, 0xFF, 0x100, 0x200, 0x400, 0x800, 0xF00, 0x1000, -1};
    static const s32 heights[] = {-32768, -1, 0, 32767, 65535};
    static const u8 gates[] = {0, 1, 0x80, 0xFF};
    static const u16 copies[] = {0,1,0x7FFF,0x8000,0xFFFF};
    static const u32 fixed[] = {0,1,0x7FFFFFFF,1u<<31,~0u};
    static const u16 saved_values[] = {0,1,0x8000,0xFFFF,0xDEAD};
    u8 saved[sizeof(expected)];
    unsigned i, c, h, g, f, equal;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_hook_func_8004B414 = probe; ft_hook_func_80048E6C = ground;
    for (c = 0; c < sizeof(masks)/sizeof(masks[0]); c++) for (h = 0; h < 5; h++)
    for (g = 0; g < 4; g++) for (f = 0; f < 4; f++) for (equal = 0; equal < 2; equal++) {
        u32 bits;
        u16 initial_f54=saved_values[(c+h+g+f+equal)%5];
        s16 target = (s16)(heights[h] + (equal ? 0 : 1));
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + c + h + f);
        for(i=0;i<4;i++) {
            if(i!=1) half(0x2C+2*i,copies[(c+h+g+f+equal+i)%5]);
            word(0x34+4*i,fixed[(c+h+g+f+equal+i)%5]);
        }
        half(0x2E, (u16)target); half(0x54, initial_f54);
        expected[0x74] = gates[g]; expected[0x75] = gates[f];
        memcpy(ps1ram + REC, expected, sizeof(expected));
        half(0x54, 0);
        word(FLAGS, 0); collision = masks[c]; height = heights[h]; calls = 0;
        st0e__func_8010645C((StgRec *)(ps1ram + REC));
        bits = 0x80 | ((collision & 0xF00) != 0);
        if (gates[g] == 0) {
            if (height == target) {
                half(0x16, (u16)height); word(0x38, (u32)height << 16);
            } else if (gates[f] == 0) {
                memcpy(expected + 0x14, expected + 0x2C, 8);
                memcpy(expected + 0x1C, expected + 0x34, 16); bits |= 4;
            }
            bits |= 2;
        }
        word(FLAGS, bits); half(0x54, initial_f54);
        FT_CHECK(calls == (gates[g] == 0 ? 2u : 1u));
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    }
    ft_hook_func_8004B414 = NULL; ft_hook_func_80048E6C = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
