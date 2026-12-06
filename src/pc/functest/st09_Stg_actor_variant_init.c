/* DATA-OK: synthetic descriptors, table addresses and record patterns.
 * Stg_actor_variant_init.s reloads descriptor root/index after movement
 * reset, and again after hit setup for life. It reads kind after hit setup.
 * Scripted effects check those reloads, reset/OR timing, animation effects,
 * and the full +350 clear before (and no clear after) the final tick. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_actor_variant_init(u8 *);
extern u32 D_80098844;
extern u8 St09_actor_variant_collision_bounds[];
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
#define TABLE2 0x152000u
static u8 before[5][sizeof(StgRec)];
static u32 roots[5];
static unsigned calls,anim,effects;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static void call_effects(u8 *bytes,u32 *root,unsigned stage){
    StgRec *r=(StgRec *)bytes;
    if(!effects)return;
    switch(stage){
    case 0:r->f00=(u8)(0x40u+effects);r->rot_x=0x1111;r->rot_z=0x2222;break;
    case 1:r->f02=effects&1?7:255;*root=PS1_A(ps1ram+TABLE2);break;
    case 2:r->f02=effects&1?255:7;*root=PS1_A(ps1ram+TABLE);
        r->f03=effects&1?0:255;r->f09=0xe1;r->state=0xe2;r->f0F=0xe3;break;
    case 3:r->rot_x=0x1357;r->anim_id=-1;put32(bytes+0x350 /* PS1-layout */,0x89abcdef);break;
    case 4:r->f00=0x5a;put32(bytes+0x350 /* PS1-layout */,0x98765432);break;
    }
}
static long long log_call(int kind,long long a,long long b,long long c){
    static const int kinds[]={FTG_3354C,FTG_F9C4,FTG_6478,FTG_22A8,FTG_ST09_B084};
    unsigned stage=calls++;
    FT_CHECK(stage<5);
    if(stage<5){
        FT_CHECK(kind==kinds[stage]);
        FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC+(stage==2?0x368:0));
        FT_CHECK(memcmp(ps1ram+REC,before[stage],sizeof(StgRec))==0 && D_80098844==roots[stage]);
        if(stage==2)FT_CHECK(b==5 && (u32)c==(u32)-0x60);
        else FT_CHECK(b==(stage==3?anim:0) && c==0);
        {u32 root=D_80098844;call_effects(ps1ram+REC,&root,stage);D_80098844=root;}
    }
    return 0;
}
static const u8 *descriptor(u32 root,u8 index,const u32 *a,const u32 *b,const u8 *d){
    u32 address=(root==PS1_A(ps1ram+TABLE)?a:b)[index];
    return d+(address-PS1_A(ps1ram+DESC));
}
static void snapshot(unsigned stage,const u8 *r,u32 root){memcpy(before[stage],r,sizeof(StgRec));roots[stage]=root;}
void functest_st09_Stg_actor_variant_init(void){
    static const u8 kinds[]={0,1,2,255},indices[]={0,7,255},values[]={0,1,127,128,255};
    u8 saved[sizeof(StgRec)],as[1024],bs[1024],ds[48],initial[sizeof(StgRec)],descs[48];
    StgRec expected_record;
    u8 *expected=(u8 *)&expected_record;
    u32 root=D_80098844,table_a[256],table_b[256],model_root;unsigned k,n,v,e,i,j;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(as,ps1ram+TABLE,sizeof(as));memcpy(bs,ps1ram+TABLE2,sizeof(bs));memcpy(ds,ps1ram+DESC,sizeof(ds));ft_gen_hook=log_call;
    for(k=0;k<4;k++)for(n=0;n<3;n++)for(v=0;v<5;v++)for(e=0;e<5;e++){
        const u8 *d;u32 life;
        for(i=0;i<256;i++){table_a[i]=PS1_A(ps1ram+DESC+(e?i%3:0)*16);table_b[i]=PS1_A(ps1ram+DESC+((i+1)%3)*16);}
        memset(descs,0x5a,sizeof(descs));
        for(j=0;j<3;j++){descs[j*16+8]=values[(v+j)%5];descs[j*16+0xA]=values[(v+j+1)%5];descs[j*16+0xB]=values[(v+j+2)%5];}
        memcpy(ps1ram+TABLE,table_a,sizeof(table_a));memcpy(ps1ram+TABLE2,table_b,sizeof(table_b));memcpy(ps1ram+DESC,descs,sizeof(descs));
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+k+n+v+e);
        initial[3]=kinds[k];initial[2]=indices[n];effects=e;model_root=PS1_A(ps1ram+TABLE);
        memcpy(expected,initial,sizeof(expected_record));snapshot(0,expected,model_root);call_effects(expected,&model_root,0);
        /* PS1-layout: byte offsets below view the complete expected_record object. */
        put16(expected+0x54,0);put16(expected+0x58,0);expected[0]|=2;snapshot(1,expected,model_root);call_effects(expected,&model_root,1);
        put32(expected+0x158,0x01000100);put32(expected+0x15C,0x100);put32(expected+0x78,PS1_A(St09_actor_variant_collision_bounds));
        put32(expected+0x64,0);put32(expected+0x70,0);put32(expected+0x74,0);expected[0x386]=0;
        d=descriptor(model_root,expected[2],table_a,table_b,descs);expected[0x73]=d[0xA] /* PS1-layout */;
        expected[0x1DC]=0;put16(expected+0x1D8,0);expected[0x1DD]=0x1e;expected[0x67]=0;expected[0xCA]=0;put16(expected+0xC8,d[0xB] /* PS1-layout */);
        snapshot(2,expected,model_root);call_effects(expected,&model_root,2);
        d=descriptor(model_root,expected[2],table_a,table_b,descs);
        life=d[8] /* PS1-layout */;life*=16;
        put16(expected+0x6E,life);put16(expected+0xB0,life);put16(expected+0xB2,life);
        anim=expected[3]?0:1;expected[8] /* PS1-layout */=expected[3]?3:1;put16(expected+0x44,expected[3]?0x1e0:0x50);expected[0xAC]=(u8)anim;
        if(!expected[3])expected[9]=expected[0xA] /* PS1-layout */=expected[0xF]=0;
        expected[0x385]=0x78;expected[0x384]=0;put16(expected+0x15E,0x4210);put16(expected+0x4E,0x30);
        snapshot(3,expected,model_root);call_effects(expected,&model_root,3);put32(expected+0x350,0);
        snapshot(4,expected,model_root);call_effects(expected,&model_root,4);
        D_80098844=PS1_A(ps1ram+TABLE);memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__Stg_actor_variant_init(ps1ram+REC);
        FT_CHECK(calls==5 && D_80098844==model_root);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected_record))==0);
        FT_CHECK(memcmp(ps1ram+TABLE,table_a,sizeof(table_a))==0 && memcmp(ps1ram+TABLE2,table_b,sizeof(table_b))==0 && memcmp(ps1ram+DESC,descs,sizeof(descs))==0);
    }
    ft_gen_hook=NULL;D_80098844=root;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+TABLE,as,sizeof(as));memcpy(ps1ram+TABLE2,bs,sizeof(bs));memcpy(ps1ram+DESC,ds,sizeof(ds));
}
