/* DATA-OK: synthetic actor records and scripted distance/damage/turn results.
 * st09/func_8010E94C.s: unsigned +3 gates signed distance >=11; damage
 * result is sign-extended from its LOW BYTE, then flag 0x20 gates turning.
 * Signed +A7 controls animation reset/+8 increment after heading store.
 * All record stores, call order and arguments are checked. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__func_8010E94C(StgRec *);
#define REC 0x140000u
#define KTURN 9000
static u8 before[sizeof(StgRec)];
static int kinds[3];
static unsigned calls,needed;
static s32 distance,damage,turn_result;
static s16 heading;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void event(int kind){FT_CHECK(calls<needed);if(calls<needed)FT_CHECK(kind==kinds[calls]);calls++;FT_CHECK(memcmp(ps1ram+REC,before,sizeof(before))==0);}
static long long hook(int kind,long long a,long long b,long long c){
    event(kind);FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC+(kind==FTG_302E4?0x14:0));
    if(kind==FTG_302E4)FT_CHECK((u8 *)(uintptr_t)b==ps1ram+REC+0x398 && c==0);
    else FT_CHECK(kind==FTG_ST09_F8E8 && b==0 && c==0);
    return kind==FTG_302E4?distance:damage;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 lim){event(KTURN);FT_CHECK((u8 *)a==ps1ram+REC+0x14 && (u8 *)b==(u8 *)D_800B51C4 && angle==heading && lim==0x34);return turn_result;}
void functest_st09_func_8010E94C(void){
    static const u8 types[]={0,1,255},signs[]={0,1,127,128,255};
    static const s32 distances[]={-1,0,10,11,12,0x10000},damages[]={-256,-129,-128,-1,0,1,127,128,255,256,257},turns[]={0,1,-1,0x10000};
    static const s16 headings[]={-32768,-1,0,0xfff};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];unsigned t,d,r,f,s,h,v,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_gen_hook=hook;ft_st09_e94c_wrap=1;ft_hook_func_80031BEC=turn;
    for(t=0;t<3;t++)for(d=0;d<6;d++)for(r=0;r<11;r++)for(f=0;f<2;f++)for(s=0;s<5;s++)for(h=0;h<4;h++)for(v=0;v<4;v++){
        unsigned raw=(u32)damages[r]&255u;int signed_damage=raw<128?(int)raw:(int)raw-256;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+t+d+r+f+s+h+v);
        initial[3]=types[t];initial[0xA7]=signs[s];initial[8]=(u8)(255-h);put16(initial+0x348,f?0xff20:0xff00);
        heading=headings[h];put16(initial+0x56,(u32)(s32)heading);memcpy(before,initial,sizeof(before));memcpy(expected,initial,sizeof(expected));
        distance=distances[d];damage=damages[r];turn_result=turns[v];needed=0;
        if(types[t])kinds[needed++]=FTG_302E4;
        if(types[t] && distance>=11){expected[8]=6;expected[9]=0;}
        else{
            kinds[needed++]=FTG_ST09_F8E8;
            if(signed_damage){expected[8]=signed_damage<0?5:2;expected[9]=0;if(signed_damage>0)expected[0xAC]=0;}
            else if(f){kinds[needed++]=KTURN;put16(expected+0x56,((u32)(s32)heading+(u32)turn_result)&0xfff);if(signs[s]&128){expected[0xAC]=0;expected[8]++;}}
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__func_8010E94C((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;ft_st09_e94c_wrap=0;ft_hook_func_80031BEC=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
