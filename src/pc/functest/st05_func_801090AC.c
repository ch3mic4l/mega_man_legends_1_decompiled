/* DATA-OK: synthetic record bytes and scripted turn results.
 * st05/func_801090AC.s dispatches states 0/1 only; state 0 initializes
 * animation/state/f350 before the call. Unsigned kind<2 and byte +C==0
 * swap the two position arguments. A zero LOW HALFWORD sets flag 1;
 * otherwise heading=(heading+full return)&0xFFF. Four turn-effect cases
 * verify the post-call heading/flags reload and retained callee stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st05__func_801090AC(StgRec *);
#define REC 0x140000u
static u8 before[sizeof(StgRec)];
static s32 result;
static s16 heading,limit;
static unsigned calls,reverse,effects;
static void put16(u8 *p,u32 v) { u16 h=(u16)v;memcpy(p,&h,2); }
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static void call_effects(u8 *p){
    static const u16 headings[]={0,0x7fff,0x8000,0xffff},flags[]={0,2,0xfffe,0xffff};
    if(!effects)return;
    /* PS1-layout: complete actor image, post-turn fields. */
    put16(p+0x56,headings[effects-1]);put16(p+0x348,flags[effects-1]);put16(p+0x350,0x1357);
    p[3]=255;p[8]=0x81;p[9]=0x82;p[0xA]=0x83;p[0xAC]=0x84;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 lim) {
    FT_CHECK(calls++==0);
    FT_CHECK((u8 *)a==(reverse?(u8 *)D_800B51C4:ps1ram+REC+0x14));
    FT_CHECK((u8 *)b==(reverse?ps1ram+REC+0x14:(u8 *)D_800B51C4));
    FT_CHECK(angle==heading && lim==limit);
    FT_CHECK(memcmp(ps1ram+REC,before,sizeof(before))==0);
    call_effects(ps1ram+REC);return result;
}
void functest_st05_func_801090AC(void) {
    static const u8 states[]={0,1,2,255},kinds[]={0,1,2,255},counts[]={0,1,128,255};
    static const s32 results[]={0,0x10000,-65536,1,-1,32767,-32768,0x12340001};
    static const s16 halves[]={-32768,-1,0,32767};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    unsigned s,k,c,r,h,i,active,e;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_hook_func_80031BEC=turn;
    for(e=0;e<5;e++) for(s=0;s<4;s++) for(k=0;k<4;k++) for(c=0;c<4;c++) for(r=0;r<8;r++) for(h=0;h<4;h++) {
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+s+k+c+r+h);
        initial[0xA]=states[s];initial[3]=kinds[k];initial[0xC]=counts[c];
        heading=halves[h];limit=halves[(h+1)%4]; result=results[r];
        put16(initial+0x56,(u32)(s32)heading);put16(initial+0x66,(u32)(s32)limit);
        memcpy(expected,initial,sizeof(expected));active=states[s]<2;effects=e;
        if(states[s]==0) { expected[0xAC]=1;expected[0xA]=1;put16(expected+0x350,0); }
        memcpy(before,expected,sizeof(before));
        reverse=kinds[k]<2 && counts[c]==0;
        if(active) {
            call_effects(expected);
            if(((u32)result&0xffffu)==0) {
                put16(expected+0x348,half(expected+0x348)|1);
            } else put16(expected+0x56,(half(expected+0x56)+(u32)result)&0xfff);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st05__func_801090AC((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==active);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_func_80031BEC=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
