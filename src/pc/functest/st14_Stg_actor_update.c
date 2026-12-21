/* Test of the MATCHING st14 `Stg_actor_update` (src/ovl/st14/interactive_and_patrol_actors.c; was func_8010B840).
 * DATA-OK: synthetic record and handler table. Asm's mode-2 early exit,
 * unsigned dispatch, animation-change branch, and draw bit are covered.
 * Each stub checks the complete record and logs its position in the call order. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_actor_update(StgRec *);
extern u32 St14_chase_actor_modes[];
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
#define HANDLER (PS1_KSEG0_BASE + 0x70000u)
static u8 expected[SIZE];
static unsigned calls, stopped, anim_change, draw, desired, mode_change, index_change;
static s32 collision;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static void p32(unsigned o,u32 v) { memcpy(expected+16+o,&v,4); }
static void handler(unsigned index,StgRec *rec) {
    FT_CHECK(index==desired && calls++==2 && (void *)rec==ps1ram+BASE+16);
    p32(0x358,(u32)collision); snapshot();
    if(anim_change) expected[16+0xAC]^=0x80;
    memcpy(ps1ram+BASE,expected,SIZE);
}
static void h0(StgRec *r) { handler(0,r); }
static void h1(StgRec *r) { handler(1,r); }
static void h2(StgRec *r) { handler(255,r); }
static const Ps1FnEntry entries[]={{HANDLER,(void (*)(void))h0},{HANDLER+0x40,(void (*)(void))h1},{HANDLER+0x80,(void (*)(void))h2}};
static const char *const names[]={"h0","h1","h2"};
static const Ps1FnTable table={entries,names,3,NULL,0};
static long long record_call(int kind,long long a,long long b,long long c) {
    int wanted=calls==0?FTG_ST14_B98C:calls==1?FTG_3648C:calls==3?(anim_change?FTG_22A8:FTG_2488):calls==4?FTG_ST14_BCD8:calls==5?FTG_ST14_BC50:FTG_C8CC;
    FT_CHECK(kind==wanted);
    FT_CHECK((void *)(uintptr_t)a==ps1ram+BASE+16+(calls==1?0x348:0));
    if(calls==1) FT_CHECK((void *)(uintptr_t)b==ps1ram+BASE+16 && c==0);
    else if(calls==3 && anim_change) FT_CHECK(b==expected[16+0xAC] && c==0);
    else if(calls==6) FT_CHECK(b==0x78 && c==0x200);
    else FT_CHECK(b==0 && c==0);
    snapshot();
    if(calls==0) {
        if(mode_change) expected[16+8]=expected[16+8]==2?1:2;
        stopped=expected[16+8]==2; memcpy(ps1ram+BASE,expected,SIZE);
    } else if(calls==1 && index_change) {
        desired=desired==0?1:desired==1?255:0; expected[16+9]=(u8)desired; memcpy(ps1ram+BASE,expected,SIZE);
    } else if(calls==5) {
        expected[16]=(expected[16]&~2u)|(draw?2:0); memcpy(ps1ram+BASE,expected,SIZE);
    }
    calls++; return kind==FTG_3648C?collision:0;
}
void functest_st14_Stg_actor_update(void) {
    static const u8 modes[]={0,1,2,255}, indices[]={0,1,255};
    static const s32 hits[]={0,1,-1,0x12345678};
    static const u8 animations[]={0,127,128,255};
    static const u16 halves[]={0,0x7FFF,0x8000,0xFFFF};
    static const u32 words[]={0,0x7FFFFFFF,(1u<<31),0xFFFFFFFF};
    u8 saved[SIZE]; u32 table_saved[256]; unsigned m,idx,hit,i,av,axis; u16 color=0x4210;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(table_saved,St14_chase_actor_modes,sizeof(table_saved));
    for(i=0;i<256;i++) St14_chase_actor_modes[i]=HANDLER;
    St14_chase_actor_modes[1]=HANDLER+0x40; St14_chase_actor_modes[255]=HANDLER+0x80;
    pc_r4_install(&table); ft_gen_hook=record_call; ft_hook_st14_B840=record_call; ft_st1a_wrap=1;
    for(m=0;m<4;m++) for(idx=0;idx<3;idx++) for(hit=0;hit<4;hit++) for(av=0;av<4;av++)
    for(index_change=0;index_change<2;index_change++) for(mode_change=0;mode_change<2;mode_change++) for(anim_change=0;anim_change<2;anim_change++) for(draw=0;draw<2;draw++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+m+idx+hit+anim_change+draw);
        for(axis=0;axis<4;axis++) {
            u16 half=halves[(av+axis)%4];
            memcpy(expected+16+0x14+axis*2,&half,2);
            memcpy(expected+16+0x54+axis*2,&half,2);
            p32(0x1C+axis*4,words[(av+axis)%4]);
        }
        expected[16]=animations[av]; expected[16+0xAC]=animations[av];
        expected[16+8]=modes[m]; expected[16+9]=indices[idx]; desired=indices[idx]; collision=hits[hit];
        memcpy(ps1ram+BASE,expected,SIZE);
        memcpy(expected+16+0x2C,expected+16+0x14,24);
        memcpy(expected+16+0x5C,expected+16+0x54,8);
        memcpy(expected+16+0x15E,&color,2); expected[16+0xAD]=expected[16+0xAC]; expected[16+0x75]=expected[16+0x74];
        calls=0; st14__Stg_actor_update((StgRec *)(ps1ram+BASE+16));
        FT_CHECK(calls==(stopped?1u:draw?7u:6u)); snapshot();
    }
    ft_gen_hook=NULL; ft_hook_st14_B840=NULL; ft_st1a_wrap=0; pc_r4_install(NULL);
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(St14_chase_actor_modes,table_saved,sizeof(table_saved));
}
