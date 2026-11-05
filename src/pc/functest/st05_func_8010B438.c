/* DATA-OK: synthetic records, collision masks and ground/turn results.
 * st05/func_8010B438.s initializes state 0, shares state-1 steering,
 * then move/collision/ground in that order. Ground is narrowed to s16;
 * a hit or signed height difference >=17 restores ALL 24 motion bytes
 * and half-turns. Low nine bits at +34A gate the final state reset. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st05__func_8010B438(StgRec *);
#define REC 0x140000u
static u8 before[2][sizeof(StgRec)];
static unsigned calls;
static s32 turn_result,collision,ground;
static s16 heading,forward;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 lim){
    FT_CHECK(calls++==0 && (u8 *)a==(u8 *)D_800B51C4 && (u8 *)b==ps1ram+REC+0x14 && angle==heading && lim==0x18);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0);return turn_result;
}
static void move(u8 *p,s32 a,s32 b,s32 c){FT_CHECK(calls++==1 && p==ps1ram+REC && a==forward && b==0 && c==0);FT_CHECK(memcmp(p,before[1],sizeof(StgRec))==0);}
static long long probe(int kind,long long a,long long b,long long c){
    FT_CHECK(calls==2 || calls==3);FT_CHECK(kind==(calls==2?FTG_B414:FTG_8E6C));
    FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==0 && c==0);FT_CHECK(memcmp(ps1ram+REC,before[1],sizeof(StgRec))==0);
    return calls++==2?collision:ground;
}
void functest_st05_func_8010B438(void){
    static const u8 states[]={0,1,2,255};static const s16 heights[]={-32768,-1,0,1,32767};
    static const s32 grounds[]={-32769,-32768,-17,-16,-1,0,1,16,17,32767,32768},hits[]={0,0xff,0x100,0x800,0xf00,0x1000,-1},turns[]={0,1,-1,0x10000};
    static const u16 flags[]={0,1,0x1ff,0x200,0xfe00,0xffff};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];unsigned s,h,g,f,m,v,i,active;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_hook_func_80031BEC=turn;ft_hook_func_8002FEA4=move;ft_gen_hook=probe;
    for(s=0;s<4;s++)for(h=0;h<5;h++)for(g=0;g<11;g++)for(f=0;f<6;f++)for(m=0;m<7;m++)for(v=0;v<4;v++){
        u32 raw=(u32)grounds[g]&0xffffu,angle; s32 height=raw<0x8000?(s32)raw:(s32)raw-0x10000,diff=height-heights[h];
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+s+h+g+f+m+v);
        initial[0xA]=states[s];put16(initial+0x2E,(u32)(s32)heights[h]);put16(initial+0x34A,flags[f]);
        heading=heights[h];put16(initial+0x56,(u32)(s32)heading);put16(initial+0x44,(u32)(s32)heights[(h+1)%5]);
        turn_result=turns[v];collision=hits[m];ground=grounds[g];active=states[s]<2;memcpy(expected,initial,sizeof(expected));
        if(active){
            if(states[s]==0){expected[0xA]=1;put16(expected+0x44,0xc0);put16(expected+0x66,0x18);expected[0xAC]=9;}
            forward=states[s]==0?0xc0:heights[(h+1)%5];memcpy(before[0],expected,sizeof(expected));
            angle=((u32)(s32)heading+(u32)turn_result)&0xfff;put16(expected+0x56,angle);memcpy(before[1],expected,sizeof(expected));
            put16(expected+0x16,raw);put32(expected+0x20,(u32)ground<<16);
            if((collision&0xf00) || diff>=17 || diff<=-17){memcpy(expected+0x14,initial+0x2C,8);memcpy(expected+0x1C,initial+0x34,16);put16(expected+0x56,(angle+0x800)&0xfff);}
            if((flags[f]&0x1ff)==0){expected[9]=1;put16(expected+0xA,0);}
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st05__func_8010B438((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==(active?4:0));FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_func_80031BEC=NULL;ft_hook_func_8002FEA4=NULL;ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
