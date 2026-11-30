/* DATA-OK: synthetic angles, call results, matrix and direction vectors.
 * Asm: flag/F9C4; mask yaw and pitch, add yaw/pitch call results as
 * halfwords; save position, reset four tail words and state, animation,
 * pose, ApplyMatrix(0,0,-0x1000), VectorNormalS into rec+0x44. No branches. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
void st06__Stg_init_contact_approach(StgRec *);
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned case_id,diagnostic;
static unsigned phase,change;
static s32 yaw_result,pitch_result;
static VECTOR *world;
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void check(unsigned want) {
    if(!diagnostic && memcmp(ps1ram+REC,expected,WIN)) { for(unsigned i=0;i<WIN;i++) if(ps1ram[REC+i]!=expected[i]) { fprintf(stderr,"first difference case=%u phase=%u offset=%x expected=%02x actual=%02x\n",case_id,phase,i,expected[i],ps1ram[REC+i]);diagnostic=1;break; } }
    FT_CHECK(phase==want && memcmp(ps1ram+REC,expected,WIN)==0);phase++;
}
static long long generic(int kind,long long a,long long b,long long c) {
    if(phase==0) {
        FT_CHECK(kind==FTG_F9C4 && (u8 *)(intptr_t)a==ps1ram+REC && b==0 && c==0);check(0);
        if(change) { put16(expected+0x14,0x8001);put16(ps1ram+REC+0x14,0x8001); }
        put32(expected+0x78,0);put32(expected+0x10,0);put32(expected+0x158,0x02000200);put32(expected+0x15c,0x42100200);
        put16(expected+0x58,0);put16(expected+0x56,get16(expected+0x56)&0xfff);put16(expected+0x54,get16(expected+0x54)&0xfff);
        return 0;
    }
    if(phase==2) {
        FT_CHECK(kind==FTG_CA4 && (u8 *)(intptr_t)a==ps1ram+REC+0x14 && (u8 *)(intptr_t)b==ps1ram+0xb5558 && c==0x04000c00);
        check(2);
        put16(expected+0x54,(u16)(get16(expected+0x54)+(u32)pitch_result));
        memcpy(expected+0x2c8,expected+0x14,8);
        for(unsigned i=0;i<4;i++) put32(expected+0x2d0+4*i,0);
        expected[0xb]=0;expected[8]++;return pitch_result;
    }
    FT_CHECK(kind==FTG_2304 && (u8 *)(intptr_t)a==ps1ram+REC && b==0 && c==0);check(3);
    expected[8]=ps1ram[REC+8]=0x79;return 0;
}
static s32 yaw(SVECTOR *a,SVECTOR *b,s16 base,s32 limit) {
    FT_CHECK((u8 *)a==ps1ram+REC+0x14 && (u8 *)b==ps1ram+0xb5558 && base==get16(expected+0x56) && limit==0x200);check(1);
    put16(expected+0x56,(u16)(get16(expected+0x56)+(u32)yaw_result));return yaw_result;
}
static void pose(u8 *r) {
    FT_CHECK(r==ps1ram+REC);check(4);
    for(unsigned i=0;i<18;i++) expected[0x160+i]=(u8)(i*7+0x23);
    memcpy(ps1ram+REC+0x160,expected+0x160,18);
}
static VECTOR *apply(MATRIX *m,SVECTOR *v,VECTOR *out) {
    FT_CHECK((u8 *)m==ps1ram+REC+0x160 && v->vx==0 && v->vy==0 && v->vz==-0x1000);check(5);
    out->vx=-1234567;out->vy=7654321;out->vz=-1;out->pad=0;world=out;return out;
}
static void normalize(VECTOR *v,SVECTOR *out) {
    FT_CHECK(v==world && v->vx==-1234567 && v->vy==7654321 && v->vz==-1);
    FT_CHECK((u8 *)out==ps1ram+REC+0x44);check(6);
    put16(expected+0x44,0x8001);put16(expected+0x46,0x7ffe);put16(expected+0x48,0xffff);
    memcpy(out,expected+0x44,6);
}
void functest_st06_Stg_init_contact_approach(void) {
    static const u16 angles[]={0,0xfff,0x1000,0x7fff,0x8000,0xffff};
    static const s32 results[]={-32768,-1,0,1,32767,0x12345678};
    u8 saved[WIN];FtGenHook *oldgen=ft_gen_hook;FtTurn *oldyaw=ft_hook_Bearing_step_yaw;
    FtPoseAngles *oldpose=ft_hook_Actor_pose_build_yxz;FtApplyMatrix *oldapply=ft_hook_ApplyMatrix;FtVectorNormalS *oldnorm=ft_hook_VectorNormalS;
    unsigned flag,a,b,k,i;
    diagnostic=0;memcpy(saved,ps1ram+REC,WIN);ft_gen_hook=generic;ft_hook_Bearing_step_yaw=yaw;
    ft_hook_Actor_pose_build_yxz=pose;ft_hook_ApplyMatrix=apply;ft_hook_VectorNormalS=normalize;
    for(flag=0;flag<256;flag++) for(a=0;a<6;a++) for(b=0;b<6;b++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+flag+a+b+k);
        expected[0]=(u8)flag;expected[8]=(u8)flag;put16(expected+0x56,angles[a]);put16(expected+0x54,angles[b]);
        memcpy(ps1ram+REC,expected,WIN);expected[0]|=6;phase=0;change=k;yaw_result=results[b];pitch_result=results[a];
        case_id=(((flag*6+a)*6+b)*2+k);st06__Stg_init_contact_approach((StgRec *)(ps1ram+REC));FT_CHECK(phase==7 && memcmp(ps1ram+REC,expected,WIN)==0);
    }
    ft_gen_hook=oldgen;ft_hook_Bearing_step_yaw=oldyaw;ft_hook_Actor_pose_build_yxz=oldpose;
    ft_hook_ApplyMatrix=oldapply;ft_hook_VectorNormalS=oldnorm;memcpy(ps1ram+REC,saved,WIN);
}
