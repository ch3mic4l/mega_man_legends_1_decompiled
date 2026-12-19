/* DATA-OK: synthetic actor images and collision/ground/turn results.
 * Stg_hopper_chase_player.s (st10; the same asm as st05 Stg_hopper_chase_player.s, this test copied from st05_Stg_hopper_chase_player.c) calls turn, move, collision and ground in order.
 * It loads the saved height/motion, heading and final sub flags after
 * those calls. Preserve the full numeric matrix and add four scripted
 * movement/collision/ground effect scenarios; compare all call images.
 * Focused zero-height-step cases isolate every collision-mask and sub-flag
 * bit so an individual dropped bit cannot hide behind other set bits. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st10__Stg_hopper_chase_player(StgRec *);
#define REC 0x140000u
static u8 before[4][sizeof(StgRec)];
static unsigned calls,effects;
static s32 turn_result,collision,ground;
static s16 heading,forward;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static s32 signed16(u32 v){v&=0xffff;return v<0x8000?(s32)v:(s32)v-0x10000;}
static void call_effects(u8 *p,unsigned stage){
    static const s32 deltas[]={16,-16,17,-17};static const u16 flags[]={0,0x100,0x200,0xffff};unsigned i;
    if(!effects || !stage)return;
    /* PS1-layout: complete actor image; current and saved 24-byte motion. */
    for(i=0;i<24;i++){p[0x14+i]=(u8)(0x10+i+effects+stage);p[0x2C+i]=(u8)(0x80+i+effects+stage);}
    put16(p+0x2E,(u32)ground+(u32)deltas[effects-1]);put16(p+0x56,0x1234u+effects*0x100u+stage);
    put16(p+0x34A,flags[(effects+stage-1)%4]);p[9]=(u8)(0xa0+stage);p[0xA]=(u8)(0xb0+stage);p[0xB]=(u8)(0xc0+stage);
}
static void observe(unsigned stage){
    FT_CHECK(calls++==stage);FT_CHECK(memcmp(ps1ram+REC,before[stage],sizeof(StgRec))==0);call_effects(ps1ram+REC,stage);
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 lim){
    observe(0);FT_CHECK((u8 *)a==(u8 *)Player_work_pos && (u8 *)b==ps1ram+REC+0x14 && angle==heading && lim==0x18);return turn_result;
}
static void move(u8 *p,s32 a,s32 b,s32 c){observe(1);FT_CHECK(p==ps1ram+REC && a==forward && b==0 && c==0);}
static long long probe(int kind,long long a,long long b,long long c){
    unsigned stage=calls;FT_CHECK(stage==2 || stage==3);FT_CHECK(kind==(stage==2?FTG_B414:FTG_8E6C));
    FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==0 && c==0);if(stage<4)observe(stage);return stage==2?collision:ground;
}
void functest_st10_Stg_hopper_chase_player(void){
    static const u8 states[]={0,1,2,255};static const s16 heights[]={-32768,-1,0,1,32767};
    static const s32 grounds[]={-32769,-32768,-17,-16,-1,0,1,16,17,32767,32768},hits[]={0,0xff,0x100,0x800,0xf00,0x1000,-1,0x200,0x400},turns[]={0,1,-1,0x10000};
    static const u16 flags[]={0,1,0x100,0x1ff,0x200,0xfe00,0xffff,2,4,8,0x10,0x20,0x40,0x80};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];unsigned s,h,g,f,m,v,i,active,e,stage;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_hook_Bearing_step_yaw=turn;ft_hook_Actor_move_by_heading=move;ft_gen_hook=probe;
    for(e=0;e<5;e++)for(s=0;s<4;s++)for(h=0;h<5;h++)for(g=0;g<11;g++)for(f=0;f<14;f++)for(m=0;m<9;m++)for(v=0;v<4;v++){
        u32 raw=(u32)grounds[g]&0xffffu; s32 diff;
        if(f>=7 && (e || h!=2 || g!=5 || m || v))continue;
        if(m>=7 && (e || h!=2 || g!=5 || f || v))continue;
        if(e && states[s]>1)continue;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+s+h+g+f+m+v+e);
        initial[0xA]=states[s];put16(initial+0x2E,(u32)(s32)heights[h]);put16(initial+0x34A,flags[f]);
        heading=heights[h];put16(initial+0x56,(u32)(s32)heading);put16(initial+0x44,(u32)(s32)heights[(h+1)%5]);
        turn_result=turns[v];collision=hits[m];ground=grounds[g];active=states[s]<2;effects=e;memcpy(expected,initial,sizeof(expected));
        if(active){
            if(states[s]==0){expected[0xA]=1;put16(expected+0x44,0xc0);put16(expected+0x66,0x18);expected[0xAC]=9;}
            forward=states[s]==0?0xc0:heights[(h+1)%5];memcpy(before[0],expected,sizeof(expected));
            put16(expected+0x56,((u32)(s32)heading+(u32)turn_result)&0xfff);
            for(stage=1;stage<4;stage++){memcpy(before[stage],expected,sizeof(expected));call_effects(expected,stage);}
            put16(expected+0x16,raw);put32(expected+0x20,(u32)ground<<16);
            diff=signed16(raw)-signed16(half(expected+0x2E));
            if((collision&0xf00) || diff>=17 || diff<=-17){memcpy(expected+0x14,expected+0x2C,8);memcpy(expected+0x1C,expected+0x34,16);put16(expected+0x56,(half(expected+0x56)+0x800)&0xfff);}
            if((half(expected+0x34A)&0x1ff)==0){expected[9]=1;put16(expected+0xA,0);}
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st10__Stg_hopper_chase_player((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==(active?4:0));FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_Bearing_step_yaw=NULL;ft_hook_Actor_move_by_heading=NULL;ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
