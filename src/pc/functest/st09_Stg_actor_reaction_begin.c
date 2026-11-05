/* DATA-OK: synthetic hit flags, headings and patterned record bytes.
 * st09/Stg_actor_reaction_begin.s chooses D/E from lhu +1DA bit 0,
 * stores +AC before anim(), then reads the heading AFTER that call,
 * sets +E and saves it at +380, enters state 1 and sets reaction/tint.
 * The animation stub changes heading to test that reload. Four further
 * scenarios flip the flag and change animation/mode; the selected entry
 * path is retained, callee animation/mode writes survive, and stores keep
 * adjacent bytes intact. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_actor_reaction_begin(u8 *);
#define REC 0x140000u
static u8 before[sizeof(StgRec)];
static unsigned calls,anim,effects;
static u16 after_heading;
static void put16(u8 *p,u32 v) { u16 h=(u16)v;memcpy(p,&h,2); }
static void call_effects(u8 *p){
    u16 bits;
    /* PS1-layout: complete actor image, callback-written fields. */
    put16(p+0x56,after_heading);
    if(!effects)return;
    memcpy(&bits,p+0x1DA,2);put16(p+0x1DA,bits^1);p[0xAC]=(u8)(0x80+effects);p[9]=(u8)(0x90+effects);
    p[0xA]=0xa5;p[0xE]=0xa6;put16(p+0x380,0x1234);p[0x387]=0xa7;p[0x67]=0xa8;
}
static long long animate(int kind,long long a,long long b,long long c) {
    FT_CHECK(calls++==0 && kind==FTG_22A8);
    FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==anim && c==0);
    FT_CHECK(memcmp(ps1ram+REC,before,sizeof(before))==0);
    call_effects(ps1ram+REC);return 0;
}
void functest_st09_Stg_actor_reaction_begin(void) {
    static const u16 flags[]={0,1,2,0x8000,0xfffe,0xffff};
    static const u16 heads[]={0,1,0x7fff,0x8000,0xffff};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    unsigned f,h,i,e;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_gen_hook=animate;
    for(e=0;e<5;e++) for(f=0;f<6;f++) for(h=0;h<5;h++) {
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+f+h);
        put16(initial+0x1DA,flags[f]);put16(initial+0x56,heads[h]);
        memcpy(expected,initial,sizeof(expected));anim=(flags[f]&1)?0xD:0xE;
        expected[0xAC]=(u8)anim;memcpy(before,expected,sizeof(before));
        after_heading=heads[(h+2)%5];effects=e;call_effects(expected);
        put16(expected+0x380,after_heading);expected[0xE]=(flags[f]&1)?0:1;
        expected[0xA]=1;expected[0x387]=1;
        expected[0x64]=expected[0x65]=expected[0x66]=0x10;
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st09__Stg_actor_reaction_begin(ps1ram+REC);
        FT_CHECK(calls==1);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
