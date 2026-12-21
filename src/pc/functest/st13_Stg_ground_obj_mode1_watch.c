/* DATA-OK: synthetic actor records and callee responses.
 * Model: st13/objects_and_actors/Stg_ground_obj_mode1_watch.s. Signed distance threshold,
 * low-byte signed hit response, flag and signed animation gates, heading
 * mask and state-byte wrap; ordered calls and every guarded record byte. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__Stg_ground_obj_mode1_watch(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
static u8 expected[SIZE];
static s32 separation,response,delta;
static s16 heading;
static unsigned calls,variant;
static void half(unsigned o,s32 v){u16 h=(u16)v;memcpy(expected+16+o,&h,2);}
static void observe(void){FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);}
static long long hook(int k,long long a,long long b,long long c){
    observe();FT_CHECK(c==0);
    if(variant && calls==0){FT_CHECK(k==FTG_302E4 && a==(long long)(uintptr_t)(ps1ram+BASE+16+0x14) && b==(long long)(uintptr_t)(ps1ram+BASE+16+0x398));++calls;return separation;}
    FT_CHECK(k==FTG_ST13_1043C && calls++==(variant?1u:0u));
    FT_CHECK(a==(long long)(uintptr_t)(ps1ram+BASE+16) && b==0);return response;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 limit){
    FT_CHECK((u8 *)a==ps1ram+BASE+16+0x14 && (u8 *)b==ps1ram+0xB51C4 && angle==heading && limit==0x34);
    FT_CHECK(calls++==(variant?2u:1u));observe();return delta;
}
void functest_st13_Stg_ground_obj_mode1_watch(void){
    static const u8 variants[]={0,1,0xFF},flags[]={0,0x10,0x20,0xFF},anim[]={0,0x7F,0x80,0xFF};
    static const u8 states[]={0,1,0x7F,0x80,0xFE,0xFF};
    static const s32 distances[]={-1,10,11,12},responses[]={0,1,127,128,255,256,257,-129};
    static const s16 headings[]={-32768,-1,0,4095,32767};
    static const s32 deltas[]={-32769,-64,0,64,65535};
    u8 saved[SIZE];unsigned v,d,r,f,a,h,s,i;
    memcpy(saved,ps1ram+BASE,SIZE);ft_hook_solsw105=hook;ft_hook_Bearing_step_yaw=turn;
    for(v=0;v<3;v++)for(d=0;d<4;d++)for(r=0;r<8;r++)for(f=0;f<4;f++)for(a=0;a<4;a++)for(h=0;h<5;h++)for(s=0;s<6;s++){
        unsigned want=variants[v]?1:0; s32 low=((u8)responses[r]<128?(s32)(u8)responses[r]:(s32)(u8)responses[r]-256);
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+r+d);
        variant=variants[v];separation=distances[d];response=responses[r];heading=headings[h];delta=deltas[h];
        expected[16+3]=(u8)variant;expected[16+8]=states[s];expected[16+0xA7]=anim[a];half(0x348,flags[f]);half(0x56,heading);
        memcpy(ps1ram+BASE,expected,SIZE);calls=0;st13__Stg_ground_obj_mode1_watch((StgRec *)(ps1ram+BASE+16));
        if(variant && separation>=11){expected[16+8]=6;expected[16+9]=0;}
        else{
            ++want;
            if(low){expected[16+8]=(u8)(low<0?5:2);expected[16+9]=0;if(low>0)expected[16+0xAC]=0;}
            else if(flags[f]&0x20){++want;half(0x56,((u32)(u16)heading+(u32)delta)&0xFFF);if(anim[a]&0x80){expected[16+0xAC]=0;expected[16+8]=(u8)(states[s]+1);}}
        }
        FT_CHECK(calls==want);observe();
    }
    ft_hook_solsw105=NULL;ft_hook_Bearing_step_yaw=NULL;memcpy(ps1ram+BASE,saved,SIZE);
}
