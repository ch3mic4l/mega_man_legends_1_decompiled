/* DATA-OK: synthetic actor records, signed return words and turn results.
 * Stg_ground_obj_mode1_watch.s retains its entry kind decision, narrows damage to a
 * signed byte, then reloads flags/heading and the post-turn sign/mode.
 * Keep the original numeric matrix and add four scripted call scenarios;
 * all arguments, per-call images and final record bytes are compared. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_ground_obj_mode1_watch(StgRec *);
#define REC 0x140000u
#define KTURN 9000
static u8 before[3][sizeof(StgRec)];static int kinds[3];static unsigned calls,needed,effects;
static s32 distance,damage,turn_result;static s16 heading;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static s32 signed16(u32 v){v&=0xffff;return v<0x8000?(s32)v:(s32)v-0x10000;}
static void call_effects(int kind,StgRec *r){
    static const u8 modes[]={255,0,1,254};static const s8 signs[]={-128,-1,0,127};static const u16 flags[]={0,0x20,0xff20,0xffff};
    if(!effects)return;
    r->f03=0;r->f08=modes[kind==KTURN?effects%4:effects-1];r->f09=0xa5;r->anim_id=-128;
    r->fA7=signs[kind==KTURN?(effects+1)%4:effects-1];r->sub.flags=flags[(effects+(unsigned)kind)%4];
    if(kind!=KTURN)r->f56=(s16)(0x1234+effects);
}
static void event(int kind){
    FT_CHECK(calls<needed);if(calls<needed){FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(ps1ram+REC,before[calls],sizeof(StgRec))==0);call_effects(kind,(StgRec *)(ps1ram+REC));}calls++;
}
static long long hook(int kind,long long a,long long b,long long c){
    event(kind);FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC+(kind==FTG_302E4?0x14:0));
    if(kind==FTG_302E4)FT_CHECK((u8 *)(uintptr_t)b==ps1ram+REC+0x398 && c==0);else FT_CHECK(kind==FTG_ST09_F8E8 && b==0 && c==0);
    return kind==FTG_302E4?distance:damage;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 lim){event(KTURN);FT_CHECK((u8 *)a==ps1ram+REC+0x14 && (u8 *)b==(u8 *)Player_work_pos && angle==heading && lim==0x34);return turn_result;}
static void model_call(int kind,StgRec *r){kinds[needed]=kind;memcpy(before[needed++],r,sizeof(*r));call_effects(kind,r);}
void functest_st09_Stg_ground_obj_mode1_watch(void){
    static const u8 types[]={0,1,255},signs[]={0,1,127,128,255};
    static const s32 distances[]={-1,0,10,11,12,0x10000},damages[]={-256,-129,-128,-1,0,1,127,128,255,256,257},turns[]={0,1,-1,0x10000};
    static const s16 headings[]={-32768,-1,0,0xfff};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)];StgRec expected;unsigned t,d,r,f,s,h,v,i,e;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_gen_hook=hook;ft_st09_e94c_wrap=1;ft_hook_Bearing_step_yaw=turn;
    for(e=0;e<5;e++)for(t=0;t<3;t++)for(d=0;d<6;d++)for(r=0;r<11;r++)for(f=0;f<2;f++)for(s=0;s<5;s++)for(h=0;h<4;h++)for(v=0;v<4;v++){
        unsigned raw=(u32)damages[r]&255u;int signed_damage=raw<128?(int)raw:(int)raw-256;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+t+d+r+f+s+h+v+e);
        initial[3]=types[t];initial[0xA7]=signs[s];initial[8]=(u8)(255-h);put16(initial+0x348,f?0xff20:0xff00);
        put16(initial+0x56,(u32)(s32)headings[h]);memcpy(&expected,initial,sizeof(expected));
        distance=distances[d];damage=damages[r];turn_result=turns[v];needed=0;effects=e;
        if(types[t])model_call(FTG_302E4,&expected);
        if(types[t] && distance>=11){expected.f08=6;expected.f09=0;}
        else{
            model_call(FTG_ST09_F8E8,&expected);
            if(signed_damage){expected.f08=signed_damage<0?5:2;expected.f09=0;if(signed_damage>0)expected.anim_id=0;}
            else if(expected.sub.flags&0x20){
                heading=expected.f56;model_call(KTURN,&expected);
                expected.f56=(s16)signed16(((u32)(s32)expected.f56+(u32)turn_result)&0xfff);
                if(expected.fA7<0){expected.anim_id=0;expected.f08++;}
            }
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__Stg_ground_obj_mode1_watch((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,&expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;ft_st09_e94c_wrap=0;ft_hook_Bearing_step_yaw=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
