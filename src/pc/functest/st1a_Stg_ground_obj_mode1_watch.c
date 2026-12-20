/* DATA-OK: synthetic distance, damage and turn results. Asm EB74:
 * signed distance >=11 early exit, signed low-byte damage triage, flag 20,
 * signed fA7 gate, heading mask and wrapping mode increment. Callee writes
 * change the damage flags, live mode and signed turn gate before their reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_ground_obj_mode1_watch(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls, kind_byte,callee_mode;
static u8 after_damage_mode;
static s32 distance, damage, delta;
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static long long call(int kind, long long a, long long b, long long c) {
    if (kind_byte && calls == 0) {
        FT_CHECK(kind == FTG_302E4 && (u8 *)(intptr_t)a == ps1ram + REC + 0x14 && (u8 *)(intptr_t)b == ps1ram + REC + 0x398 && c == 0);
        calls++; snapshot(); return distance;
    }
    FT_CHECK(kind == FTG_ST1A_FB10 && calls++ == (kind_byte ? 1u : 0u));
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0); snapshot();
    if(callee_mode==1) { expected[0x348]^=0x20;ps1ram[REC+0x348]=expected[0x348]; }
    if(callee_mode==2) { expected[8]=after_damage_mode;ps1ram[REC+8]=after_damage_mode; }
    return damage;
}
static s32 turn(SVECTOR *a, SVECTOR *b, s16 heading, s32 limit) {
    s16 old; memcpy(&old, expected + 0x56, 2);
    FT_CHECK((u8 *)a == ps1ram + REC + 0x14 && (void *)b == (void *)Player_work_pos);
    FT_CHECK(heading == old && limit == 0x34 && calls++ == (kind_byte ? 2u : 1u));
    snapshot();
    if(callee_mode==3) { expected[0xA7]^=0x80;ps1ram[REC+0xA7]=expected[0xA7]; }
    return delta;
}
void functest_st1a_Stg_ground_obj_mode1_watch(void) {
    static const u8 modes[]={0,1,127,128,254,255};
    static const s32 distances[] = {-1, 10, 11, 12, 0x7FFFFFFF};
    static const s32 damages[] = {0, 1, 127, 128, 255, 256, -256};
    static const u16 flags[] = {0, 0x20, 0xFFDF, 0xFFFF};
    static const s8 signs[] = {-128, -1, 0, 127};
    static const s16 headings[] = {-32768, -1, 0, 0xFFF, 32767};
    u8 saved[sizeof(expected)]; unsigned k,d,r,f,s,h,i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); ft_st1a_damage_step_wrap=1; ft_gen_hook=call; ft_hook_Bearing_step_yaw = turn;
    for (k=0;k<2;k++) for(d=0;d<5;d++) for(r=0;r<7;r++) for(f=0;f<4;f++) for(s=0;s<4;s++) for(h=0;h<5;h++) {
        u8 initial_mode=modes[(k+d+r+f+s+h)%6];
        unsigned effective_flags=flags[f];
        int early = k && distances[d] >= 11; s8 result = (s8)damages[r];
        for(i=0;i<sizeof(expected);i++) expected[i]=(u8)(i*37+d+r+s);
        kind_byte = k ? 255 : 0; expected[3]=kind_byte; expected[8]=initial_mode;
        half(0x348,flags[f]); expected[0xA7]=(u8)signs[s]; half(0x56,(u16)headings[h]);
        memcpy(ps1ram+REC,expected,sizeof(expected)); calls=0;
        distance=distances[d]; damage=damages[r]; delta=headings[(h+2)%5];
        callee_mode=(d+r+f+s+h)%4;after_damage_mode=modes[(k+d+r+f+s+h+1)%6];
        if(callee_mode==1) effective_flags^=0x20;
        st1a__Stg_ground_obj_mode1_watch((StgRec *)(ps1ram+REC));
        if(early) { expected[8]=6; expected[9]=0; }
        else if(result) { expected[8]=result<0?5:2; expected[9]=0; if(result>0) expected[0xAC]=0; }
        else if(effective_flags&0x20) {
            half(0x56,((u16)headings[h]+(u32)delta)&0xFFF);
            if(expected[0xA7]&0x80) { expected[0xAC]=0; expected[8]++; }
        }
        FT_CHECK(calls==(early?1u:(k+1u+((result==0 && (effective_flags&0x20))?1u:0u)))); snapshot();
    }
    ft_gen_hook=NULL; ft_st1a_damage_step_wrap=0; ft_hook_Bearing_step_yaw=NULL; memcpy(ps1ram+REC,saved,sizeof(saved));
}
