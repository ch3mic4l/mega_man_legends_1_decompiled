/* Test of the MATCHING st09 `Stg_actor_update` (src/ovl/st09/ground_objects.c; was func_8010D6EC).
 * DATA-OK: synthetic actor images, handler addresses and scripted results.
 * Stg_actor_update.s saves motion/rotation/animation before pre-step, loads
 * handler index after collision, compares both animation bytes after the
 * handler, and loads draw flags after hit. The selected path continues
 * across later mode changes. Every call-time/final record image is checked. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_actor_update(StgRec *);
extern u32 St09_chase_actor_modes[];
#define REC 0x140000u
#define K_HANDLER 9001
static u8 snapshots[7][sizeof(StgRec)];static int kinds[7];
static unsigned calls,needed,post_mode,index_,selected_index,new_anim,new_flags,effects;
static s32 collision_result;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static void call_effects(int kind,u8 *r){
    if(kind==FTG_ST09_D838){r[8]=(u8)post_mode;r[9]=(u8)index_;} /* PS1-layout: mode/index bytes in the complete actor image. */
    if(kind==K_HANDLER || kind==K_HANDLER+1){r[0xAC]=(u8)new_anim;r[0]=(u8)new_flags;} /* PS1-layout: animation/flags in the complete actor image. */
    if(!effects)return;
    /* PS1-layout: complete actor image, callback-owned fields and guards. */
    r[0x14]=(u8)(0x31+effects+kind);r[0x2C]=(u8)(0x71+effects+kind);r[0x74]=(u8)(0xa0+effects);r[0x75]=(u8)(0xb0+effects);
    if(kind!=FTG_ST09_D838)r[8]=2;
    if(kind==FTG_3648C)r[9]=(u8)(index_^1);
    if(kind==K_HANDLER || kind==K_HANDLER+1)r[0xAD]=(u8)((effects&1)?new_anim:(new_anim^0x80));
    if(kind==FTG_22A8 || kind==FTG_2488)r[0]=(u8)(new_flags^2);
    if(kind==FTG_ST09_DB84)r[0]=(u8)(new_flags^0x82);
    if(kind==FTG_ST09_DAFC)r[0]=(u8)(new_flags^((effects&1)?2:0));
    if(kind==FTG_C8CC){r[0]=0x55;r[0xAC]=0x80;r[9]=0x81;}
}
static void event(int kind,u8 *rec){
    FT_CHECK(calls<needed && rec==ps1ram+REC);
    if(calls<needed){FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(rec,snapshots[calls],sizeof(StgRec))==0);call_effects(kind,rec);}calls++;
}
static void h0(StgRec *r){event(K_HANDLER,(u8 *)r);FT_CHECK(selected_index==0);}
static void h1(StgRec *r){event(K_HANDLER+1,(u8 *)r);FT_CHECK(selected_index==1);}
static const Ps1FnEntry entries[]={{0x1000u,(void (*)(void))h0},{0x1004u,(void (*)(void))h1}};
static const char *const names[]={"solsw101_h0","solsw101_h1"};static const Ps1FnTable table={entries,names,2,NULL,0};
static long long hook(int kind,long long a,long long b,long long c){
    if(kind==FTG_3648C){FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC+0x348 && (u8 *)(uintptr_t)b==ps1ram+REC && c==0);event(kind,ps1ram+REC);return collision_result;}
    event(kind,(u8 *)(uintptr_t)a);
    if(kind==FTG_22A8)FT_CHECK(b==new_anim && c==0);else if(kind==FTG_C8CC)FT_CHECK(b==0x78 && c==0x200);else FT_CHECK(b==0 && c==0);
    return 0;
}
static void expect(int kind,u8 *record){kinds[needed]=kind;memcpy(snapshots[needed++],record,sizeof(StgRec));call_effects(kind,record);}
void functest_st09_Stg_actor_update(void){
    static const u8 modes[]={0,1,2,255},anims[]={0,127,128,255},flags[]={0,2,255};static const s32 returns[]={0,-1,0x12345678};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];u32 saved_table[2];unsigned m,a,ch,n,f,r,i,e;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(saved_table,St09_chase_actor_modes,sizeof(saved_table));St09_chase_actor_modes[0]=entries[0].addr;St09_chase_actor_modes[1]=entries[1].addr;pc_r4_install(&table);
    ft_gen_hook=hook;ft_st1a_wrap=1;ft_st09_d6ec_wrap=1;
    for(e=0;e<5;e++)for(m=0;m<4;m++)for(a=0;a<4;a++)for(ch=0;ch<2;ch++)for(n=0;n<2;n++)for(f=0;f<3;f++)for(r=0;r<3;r++){
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+m+a+ch+n+f+r+e);
        initial[8]=modes[(m+1)%4];initial[0xAC]=anims[a];initial[9]=7;
        post_mode=modes[m];index_=n;new_anim=ch?(u8)(anims[a]+1):anims[a];new_flags=flags[f];collision_result=returns[r];effects=e;
        memcpy(expected,initial,sizeof(expected));memcpy(expected+0x2C,initial+0x14,8);memcpy(expected+0x34,initial+0x1C,16);memcpy(expected+0x5C,initial+0x54,8);
        put16(expected+0x15E,0x4210);expected[0xAD]=initial[0xAC];expected[0x75]=initial[0x74];needed=0;expect(FTG_ST09_D838,expected);
        if(expected[8]!=2){
            expect(FTG_3648C,expected);put32(expected+0x358,(u32)collision_result);selected_index=expected[9];expect(K_HANDLER+(int)selected_index,expected);
            expect(expected[0xAC]!=expected[0xAD]?FTG_22A8:FTG_2488,expected);expect(FTG_ST09_DB84,expected);expect(FTG_ST09_DAFC,expected);
            if(expected[0]&2)expect(FTG_C8CC,expected);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__Stg_actor_update((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;ft_st1a_wrap=0;ft_st09_d6ec_wrap=0;pc_r4_install(NULL);memcpy(St09_chase_actor_modes,saved_table,sizeof(saved_table));memcpy(ps1ram+REC,saved,sizeof(saved));
}
