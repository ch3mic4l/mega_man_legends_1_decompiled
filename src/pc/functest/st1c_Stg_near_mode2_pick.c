/* DATA-OK: synthetic table values and assembly-derived state transitions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st1c__Stg_near_mode2_pick(StgRec *);
extern u8 Museum_near_mode2_action_choices[], Museum_near_mode2_delays[][16], Museum_near_walk_speeds[];
#define REC 0x140000u
#define SIZE 0x400u
static unsigned calls;
static long long rng(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_RAND && a==0 && b==0 && c==0);
    return calls++ == 0 ? 0x123 : 0x207;
}
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
void functest_st1c_Stg_near_mode2_pick(void) {
    u8 save[SIZE], expected[SIZE], save_sel, save_rows[48], save_lookup;
    unsigned sel,flag,nonzero,i,row; StgRec *r=(StgRec *)(ps1ram+REC);
    memcpy(save,r,SIZE); save_sel=Museum_near_mode2_action_choices[3]; memcpy(save_rows,Museum_near_mode2_delays,48); save_lookup=Museum_near_walk_speeds[5];
    for(i=0;i<48;i++) Museum_near_mode2_delays[i/16][i%16]=(u8)(i+0x31);
    Museum_near_walk_speeds[5]=0x99; ft_gen_hook=rng;
    for(sel=0;sel<4;sel++) for(flag=0;flag<2;flag++) for(nonzero=0;nonzero<2;nonzero++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*11u+sel);
        expected[2]=5; expected[0xA]=0xfe; expected[0xD]=flag?8:0; w16(expected+0x35e,nonzero);
        w16(expected+0x56,0x8765); memcpy(r,expected,SIZE); Museum_near_mode2_action_choices[3]=sel; calls=0; row=0;
        if(sel==0) { expected[0xA]+=(nonzero?2:1); w16(expected+0x44,flag?0x140:0x99); expected[0xAC]=flag?2:1; }
        else if(sel==1) { expected[0xAC]=0; expected[0xA]+=3; row=1; }
        else if(sel==2) { expected[0xAC]=1; expected[0xA]+=4; w16(expected+0x364,(0x8765+0x800)&0xfff); row=2; }
        w16(expected+0x350,Museum_near_mode2_delays[row][7]); st1c__Stg_near_mode2_pick(r);
        FT_CHECK(calls==2); FT_CHECK(memcmp(r,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; Museum_near_mode2_action_choices[3]=save_sel; memcpy(Museum_near_mode2_delays,save_rows,48); Museum_near_walk_speeds[5]=save_lookup; memcpy(r,save,SIZE);
}
