/* DATA-OK: synthetic records, collision masks and signed ground heights.
 * Model: st13/stage_entry_and_ruins_foes/Stg_leaper_check_wall_and_ground.s. Check both outcomes of each game
 * branch, every record byte, and the record visible at each ordered call.
 * The collision stub writes synthetic flag bits; their preservation is checked.
 * Other callee internals are outside this test. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st13__Stg_leaper_check_wall_and_ground(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
static u8 expected[SIZE];
static unsigned calls;
static s32 collision, ground;
static u32 probe_bits;static u8 after_gate;
static void half(unsigned off, s32 value) {
    u16 v = (u16)value;
    memcpy(expected + 16 + off, &v, 2);
}
static void word(unsigned off, u32 value) {
    memcpy(expected + 16 + off, &value, 4);
}
static long long probe(int kind, long long a, long long b, long long c) {
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + BASE + 16));
    FT_CHECK(b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (calls++ == 0) {
        FT_CHECK(kind == FTG_B414);
        memcpy(ps1ram+BASE+16+0xEC,&probe_bits,4);
        ps1ram[BASE+16+0x74]=expected[16+0x74]=after_gate;
        word(0xEC, probe_bits | ((collision & 0xF00) ? 1u : 0u));
        return collision;
    }
    FT_CHECK(calls == 2 && kind == FTG_8E6C);
    return ground;
}
void functest_st13_Stg_leaper_check_wall_and_ground(void) {
    static const s32 masks[] = {0, 1, 0x100, 0x800, 0xF00, 0x1000, -1};
    static const u32 bits[]={0,(1u<<31),0xA5A50018u,0xFFFFFFFFu};
    static const s16 heights[] = {-32768, -1, 0, 1, 32767};
    static const u8 gates[] = {0, 1, 0x80, 0xFF};
    u8 saved[SIZE], initial[SIZE];
    unsigned m, h, g, r, equal, p, i;
    memcpy(saved, ps1ram + BASE, SIZE);
    ft_gen_hook = probe;
    for (m = 0; m < 7; m++) for (h = 0; h < 5; h++)
    for (g = 0; g < 4; g++) for (r = 0; r < 4; r++)
    for (equal = 0; equal < 2; equal++) for(p=0;p<4;p++) {
        u32 flags;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + h + m);
        half(0x54, 0xA35C);
        half(0x2E, heights[h]);
        expected[16 + 0x74] = gates[g];
        expected[16 + 0x75] = gates[r];
        memcpy(initial, expected, SIZE);
        memcpy(ps1ram + BASE, initial, SIZE);
        collision = masks[m];probe_bits=bits[p];after_gate=p==1?0:p==2?0x80:gates[g];
        ground = equal ? heights[h] : (s32)heights[h] + 1;
        half(0x54, 0);
        word(0xEC, 0);
        calls = 0;
        st13__Stg_leaper_check_wall_and_ground((StgRec *)(ps1ram + BASE + 16));
        FT_CHECK(calls == (after_gate == 0 ? 2u : 1u));
        flags = probe_bits | ((collision & 0xF00) ? 1u : 0u);
        if (after_gate == 0) {
            if (equal) {
                half(0x16, ground);
                word(0x38, (u32)ground << 16);
            } else if (gates[r] == 0) {
                memcpy(expected + 16 + 0x14, initial + 16 + 0x2C, 8);
                memcpy(expected + 16 + 0x1C, initial + 16 + 0x34, 16);
                flags |= 4;
            }
            flags |= 2;
        }
        word(0xEC, flags);
        half(0x54, 0xA35C);
        FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + BASE, saved, SIZE);
}
