/* DATA-OK: synthetic descriptors, health/counters and scripted bearings.
 * Stg_enemy_hit_step.s saves the descriptor limit before calls, but reloads
 * counter/health after bearing and the hit word/flags after sound.
 * Five callee-effect modes distinguish those lifetimes. Sound IDs are
 * recorded as full words, matching the callee's s32 parameter. The root
 * and every descriptor-table entry are guarded against extra writes.
 * Eight focused high-only step cases prove all 24 bits gate the reaction,
 * even when the low halfword contributes no health/counter change. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
s32 st09__Stg_enemy_hit_step(StgRec *);
extern u32 D_80098844;
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
static u8 before[2][sizeof(StgRec)],desc_before[2][16];
static unsigned calls,effects,entry_limit;
static s32 sound_id,bearing_result;
static s16 heading;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static u32 word(const u8 *p){u32 v;memcpy(&v,p,4);return v;}
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static void call_effects(u8 *r,u8 descriptor_bytes[16],unsigned stage){
    if(!effects)return;
    if(stage==0){
        put16(r+0x35A /* PS1-layout */,effects==1?entry_limit+1:effects==3?0:entry_limit);
        put16(r+0x6E /* PS1-layout */,effects==3?0:1);
        put16(r+0x348 /* PS1-layout */,0x400);
        put32(r+0x354 /* PS1-layout */,0xdeadbeef);
        descriptor_bytes[9]=(u8)(entry_limit^255u);
    }else{
        put32(r+0x354 /* PS1-layout */,effects<=2?0xfffffff0u:0xffffu);
        put16(r+0x348 /* PS1-layout */,2);put16(r+0x35A /* PS1-layout */,0x1357);
        put16(r+0x6E /* PS1-layout */,0x2468);descriptor_bytes[9]=0x5a;
    }
}
static s32 bearing(void *p,u8 *sub,s16 angle,s32 flag){
    FT_CHECK(calls++==0 && p==ps1ram+REC+0x14 && sub==ps1ram+REC+0x370);
    FT_CHECK(angle==heading && flag==0);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0 && memcmp(ps1ram+DESC,desc_before[0],16)==0);
    call_effects(ps1ram+REC,ps1ram+DESC,0);return bearing_result;
}
static void sound(s32 id,void *p){
    FT_CHECK(calls++==1 && id==sound_id && p==ps1ram+REC+0x14);
    FT_CHECK(memcmp(ps1ram+REC,before[1],sizeof(StgRec))==0 && memcmp(ps1ram+DESC,desc_before[1],16)==0);
    call_effects(ps1ram+REC,ps1ram+DESC,1);
}
void functest_st09_Stg_enemy_hit_step(void){
    static const u32 steps[]={0,1,0x100,((1u<<24)-1u),0x10000,0x20000,0x40000,0x80000,0x100000,0x200000,0x400000,0x800000},masks[]={0,0x04000000,0x08000000,0x10000000,0x20000000,0x38000000,(1u<<31),0x09000000,0x0a000000,0x0c000000,0x48000000,((1u<<31)|0x08000000u)};
    static const u16 halves[]={0,1,32767,32768,65535};
    static const u8 limits[]={0,1,255},indices[]={0,255};
    static const s32 bearings[]={0,0xffff,-1,0x10000,-32768,0x12345678};
    u8 saved[sizeof(StgRec)],ts[1024],ds[16],initial[sizeof(StgRec)],expected[sizeof(StgRec)],desc_expected[16],table_expected[1024];
    u32 root=D_80098844;unsigned s,m,h,c,l,b,n,e,i,active;int want,actual;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(ts,ps1ram+TABLE,sizeof(ts));memcpy(ds,ps1ram+DESC,sizeof(ds));
    D_80098844=PS1_A(ps1ram+TABLE);ft_hook_Bearing_turn_quadrant=bearing;ft_hook_Sound_queue_command_at_word=sound;
    for(s=0;s<12;s++)for(m=0;m<12;m++)for(h=0;h<5;h++)for(c=0;c<5;c++)for(l=0;l<3;l++)for(b=0;b<6;b++)for(n=0;n<2;n++)for(e=0;e<5;e++){
        if(m>=7 && (s || h!=1 || c || l!=1 || b || n || e))continue;
        if(s>=4 && (m!=2 || h!=1 || c || l!=1 || b || n || e))continue;
        memset(ps1ram+TABLE,0,1024);put32(ps1ram+TABLE+indices[n]*4,PS1_A(ps1ram+DESC));memcpy(table_expected,ps1ram+TABLE,sizeof(table_expected));
        memset(desc_expected,0x5a,16);entry_limit=limits[l];desc_expected[9]=(u8)entry_limit;memcpy(ps1ram+DESC,desc_expected,16);
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+s+m+h+c+l+b+n+e);
        initial[2]=indices[n];put32(initial+0x368,masks[m]|steps[s]);put16(initial+0x6E,halves[h]);put16(initial+0x35A,halves[c]);
        heading=(s16)(h*0x2001u);put16(initial+0x56,(u32)(s32)heading);bearing_result=bearings[b];effects=e;
        memcpy(expected,initial,sizeof(expected));active=steps[s] && (masks[m]&0x38000000);want=0;
        if(active){
            u32 left=(halves[h]-steps[s])&0xffffu,hit;
            if(left&0x8000)left=0;
            put16(expected+0x35A,(halves[c]+steps[s])&0xffffu);put16(expected+0xB2,halves[h]);put16(expected+0x6E,left);
            memcpy(before[0],expected,sizeof(expected));memcpy(desc_before[0],desc_expected,16);call_effects(expected,desc_expected,0);
            put32(expected+0x354,(u32)bearing_result);put16(expected+0x15E,0x7fff);
            want=half(expected+0x35A)>entry_limit || half(expected+0x6E)==0?-1:1;sound_id=want<0?0xA2:0xA0;
            if(want<0)put16(expected+0x35A,0);
            memcpy(before[1],expected,sizeof(expected));memcpy(desc_before[1],desc_expected,16);call_effects(expected,desc_expected,1);
            hit=word(expected+0x354);
            if(want<0)put16(expected+0x348,half(expected+0x348)|((hit&0xffff0000u)?0x10:8));
            if(hit&0xffff0000u)hit+=0x800;
            put32(expected+0x354,hit&0xffffu);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;actual=st09__Stg_enemy_hit_step((StgRec *)(ps1ram+REC));
        FT_CHECK(actual==want && calls==(active?2:0));
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0 && memcmp(ps1ram+DESC,desc_expected,16)==0);
        FT_CHECK(D_80098844==PS1_A(ps1ram+TABLE) && memcmp(ps1ram+TABLE,table_expected,sizeof(table_expected))==0);
    }
    ft_hook_Bearing_turn_quadrant=NULL;ft_hook_Sound_queue_command_at_word=NULL;D_80098844=root;
    memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+TABLE,ts,sizeof(ts));memcpy(ps1ram+DESC,ds,sizeof(ds));
}
