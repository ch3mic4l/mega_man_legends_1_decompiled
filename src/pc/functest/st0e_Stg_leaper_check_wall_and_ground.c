/* DATA-OK: synthetic ground-probe matrix and record guards. Asm models the
 * collision mask, signed saved height, movement/fallback gates and exact copies.
 * Call snapshots verify clear -> collision -> optional height -> final stores.
 * Scripted callee writes test the gates, saved height, copies and flags reloaded on return. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>
void st0e__Stg_leaper_check_wall_and_ground(StgRec *);
#define REC 0x140000u
#define FLAGS 0xEC
static u8 expected[sizeof(StgRec)];
static unsigned calls,callee_mode;
static u32 probe_flags,ground_flags;
static s32 collision, height;
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static s32 probe(u8 *p) {
    FT_CHECK(p == ps1ram + REC && calls++ == 0);
    FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
    /* Flags written by the callee must be preserved by the caller's OR. */
    word(FLAGS, probe_flags);
    if(callee_mode==1) expected[0x74]=(expected[0x74]==0);
    if(callee_mode==7) half(0x54,0x1234);
    memcpy(p, expected, sizeof(expected));
    return collision;
}
static s32 ground(u8 *p) {
    FT_CHECK(p == ps1ram + REC && calls++ == 1);
    word(FLAGS, probe_flags | ((collision & 0xF00) != 0));
    FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
    /* These fields are loaded after this callee, independently of its return. */
    if(callee_mode==2) expected[0x75]=(expected[0x75]==0);
    if(callee_mode==3) expected[0x2F]^=0x80;
    if(callee_mode==5) word(FLAGS,ground_flags);
    if(callee_mode==6) for(unsigned i=0x2C;i<0x44;i++) expected[i]^=0xFF;
    memcpy(p,expected,sizeof(expected));
    return height;
}
void functest_st0e_Stg_leaper_check_wall_and_ground(void) {
    static const s32 masks[] = {0, 0xFF, 0x100, 0x200, 0x400, 0x800, 0xF00, 0x1000, -1};
    static const s32 heights[] = {-32768, -1, 0, 32767, 65535};
    static const u8 gates[] = {0, 1, 0x80, 0xFF};
    static const u16 copies[] = {0,1,0x7FFF,0x8000,0xFFFF};
    static const u32 fixed[] = {0,1,0x7FFFFFFF,1u<<31,~0u};
    static const u16 saved_values[] = {0,1,0x8000,0xFFFF,0xDEAD};
    u8 saved[sizeof(expected)];
    unsigned i, c, h, g, f, equal,mode;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_hook_Contact_move_actor = probe; ft_hook_Record_height_probe = ground;
    for (c = 0; c < sizeof(masks)/sizeof(masks[0]); c++) for (h = 0; h < 5; h++)
    for (g = 0; g < 4; g++) for (f = 0; f < 4; f++) for (equal = 0; equal < 2; equal++)
    for(mode=0;mode<8;mode++) {
        u32 bits;
        s16 final_target;
        u8 gate=mode==1?(gates[g]==0):gates[g];
        u16 initial_f54=saved_values[(c+h+g+f+equal)%5];
        s16 target = (s16)(heights[h] + (equal ? 0 : 1));
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + c + h + f);
        for(i=0;i<4;i++) {
            if(i!=1) half(0x2C+2*i,copies[(c+h+g+f+equal+i)%5]);
            word(0x34+4*i,fixed[(c+h+g+f+equal+i)%5]);
        }
        half(0x2E, (u16)target); half(0x54, initial_f54);
        expected[0x74] = gates[g]; expected[0x75] = gates[f];
        callee_mode=mode;probe_flags=mode==4?fixed[(c+h+g+f+equal)%5]:0x80;
        ground_flags=fixed[(c+h+g+f+equal+1)%5];
        memcpy(ps1ram + REC, expected, sizeof(expected));
        half(0x54, 0);
        word(FLAGS, 0); collision = masks[c]; height = heights[h]; calls = 0;
        st0e__Stg_leaper_check_wall_and_ground((StgRec *)(ps1ram + REC));
        bits = probe_flags | ((collision & 0xF00) != 0);
        if(gate==0 && mode==5) bits=ground_flags;
        memcpy(&final_target,expected+0x2E,2);
        if (gate == 0) {
            if (height == final_target) {
                half(0x16, (u16)height); word(0x38, (u32)height << 16);
            } else if (expected[0x75] == 0) {
                memcpy(expected + 0x14, expected + 0x2C, 8);
                memcpy(expected + 0x1C, expected + 0x34, 16); bits |= 4;
            }
            bits |= 2;
        }
        word(FLAGS, bits); half(0x54, initial_f54);
        FT_CHECK(calls == (gate == 0 ? 2u : 1u));
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    }
    ft_hook_Contact_move_actor = NULL; ft_hook_Record_height_probe = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
