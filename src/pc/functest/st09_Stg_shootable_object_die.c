/* DATA-OK: synthetic actor/child images, lifecycle states and scale words.
 * Stg_shootable_object_die.s retains its selected state path across calls, reloads
 * position after allocation and kind after release, and reads the flag
 * argument/mode at their separate call sites. Signed byte scaling wraps
 * at 32 bits. Compare every call image and complete final object images.
 * Four focused other-kind cases keep nibble bits 2/3 from aliasing 1/2. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_shootable_object_die(StgRec *);
extern VECTOR St09_shootable_die_scale[];
#define REC 0x140000u
#define CHILD 0x148000u
#define KALLOC 9000
#define KEFFECT 9001
#define KSCALE 9002
static u8 actors[3][sizeof(StgRec)],children[3][sizeof(StgFx)],vectors[3][sizeof(VECTOR)];
static int kinds[3];static unsigned calls,needed,allocate,scenario;static s32 effect_mode;static u32 flag_arg;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static void call_effects(int kind,StgRec *r,StgFx *child,VECTOR *v){
    static const u8 types[]={1,2,0,0x11};static const s8 counts[]={1,2,0,-128};
    static const s16 flags[]={-32768,-1,0,32767};unsigned i;
    if(!scenario)return;
    r->f03=types[scenario-1];r->f0C=counts[scenario-1];r->state=0x9e;r->vel_y=flags[(scenario+kind)%4];
    /* PS1-layout: complete record byte view of the position and flag pair. */
    for(i=0;i<8;i++)((u8 *)r)[0x38+i]=(u8)(0x21+scenario+i+kind);
    put16((u8 *)r+0x2E,(scenario+(unsigned)kind)&1);
    if(kind==KALLOC)for(i=0;i<sizeof(*child);i++)((u8 *)child)[i]=(u8)(i*11+scenario);
    if(kind==KSCALE){
        /* PS1-layout: ScaleMatrix receives the matrix at record +18. */
        for(i=0;i<sizeof(MATRIX);i++)((u8 *)r)[0x18+i]=(u8)(0xd0+i+scenario);
        v->pad=(s32)(0x12340000u+scenario);
    }
}
static void event(int kind){
    FT_CHECK(calls<needed);if(calls<needed){
        FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(ps1ram+REC,actors[calls],sizeof(StgRec))==0);
        FT_CHECK(memcmp(ps1ram+CHILD,children[calls],sizeof(StgFx))==0);FT_CHECK(memcmp(St09_shootable_die_scale,vectors[calls],sizeof(VECTOR))==0);
        call_effects(kind,(StgRec *)(ps1ram+REC),(StgFx *)(ps1ram+CHILD),St09_shootable_die_scale);
    }calls++;
}
static void pool(int kind,long long a){event(kind);if(kind==FTP_REF)FT_CHECK((u32)a==PS1_A(ps1ram+REC));else FT_CHECK(kind==FTP_1A4C && (u8 *)(uintptr_t)a==ps1ram+REC);}
static long long alloc_hook(int kind,long long a,long long b,long long c){event(KALLOC);FT_CHECK(kind==FTG_31618 && a==0 && b==0 && c==0);return allocate?(long long)(uintptr_t)(ps1ram+CHILD):0;}
static void effect(void *r,void *pos,s32 mode){event(KEFFECT);FT_CHECK(r==ps1ram+REC && pos==ps1ram+REC+0x38 && mode==effect_mode);}
static MATRIX *scale(MATRIX *m,VECTOR *v){event(KSCALE);FT_CHECK((u8 *)m==ps1ram+REC+0x18 && v==St09_shootable_die_scale);return m;}
static long long flag(int kind,long long a,long long b,long long c){event(kind);FT_CHECK(kind==FTG_DA8C && (u32)a==flag_arg && b==0 && c==0);return 0;}
static void expect(int kind,StgRec *r,StgFx *e,VECTOR *v){
    kinds[needed]=kind;memcpy(actors[needed],r,sizeof(*r));memcpy(children[needed],e,sizeof(*e));memcpy(vectors[needed++],v,sizeof(*v));call_effects(kind,r,e,v);
}
void functest_st09_Stg_shootable_object_die(void){
    static const u8 states[]={0,1,2,3,255},counts[]={0,1,2,3,4,5,127,128,254,255},types[]={0,1,2,3,0x11,0x12,0xff,5,6,9,10};
    static const u16 flags[]={0,1,0xffff};static const u32 scales[]={0,0x7fffffff,(1u<<31),0xffffffff};static const s16 halves[]={-32768,-1,0,32767};
    u8 saved[sizeof(StgRec)],cs[sizeof(StgFx)],vs[sizeof(VECTOR)],initial[sizeof(StgRec)],ci[sizeof(StgFx)],vi[sizeof(VECTOR)];
    StgRec expected;StgFx ce;VECTOR ve;u8 *r=(u8 *)&expected,*child=(u8 *)&ce;unsigned s,c,a,t,f,v,h,i,e;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(cs,ps1ram+CHILD,sizeof(cs));memcpy(vs,St09_shootable_die_scale,sizeof(vs));
    ft_hook_pool=pool;ft_hook_debris=alloc_hook;ft_hook_Stage_pickup_drop_row=effect;ft_hook_ScaleMatrix=scale;ft_gen_hook=flag;
    for(e=0;e<5;e++)for(s=0;s<5;s++)for(c=0;c<10;c++)for(a=0;a<2;a++)for(t=0;t<11;t++)for(f=0;f<3;f++)for(v=0;v<4;v++)for(h=0;h<4;h++){
        unsigned state=states[s],count,subtype;
        if(t>=7 && (e || s!=2 || c!=4 || a || f || v || h))continue;
        if(e && state!=0 && state!=2)continue;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+s+c+a+t+f+v+h+e);
        for(i=0;i<sizeof(ci);i++)ci[i]=(u8)(i*53+s+c+a+t+f+v+h+e);
        for(i=0;i<sizeof(vi);i++)vi[i]=(u8)(i*71+s+c+a+t+f+v+h+e);
        initial[0xA]=(u8)state;initial[0xC]=counts[c];initial[3]=types[t];put16(initial+0x2E,flags[f]);put16(initial+0x3A,(u32)(s32)halves[h]);put16(initial+0x46,(u32)(s32)halves[h]);put32(vi,scales[v]);
        memcpy(r,initial,sizeof(expected));memcpy(child,ci,sizeof(ce));memcpy(&ve,vi,sizeof(ve));needed=0;allocate=a;scenario=e;
        if(state==0){
            /* PS1-layout: full expected record byte view of the flag pair. */
            expected.state=1;expected.f0C=1;expected.f40=0x808080;put16(r+0x2C,half(r+0x2C)&0xfff7);
            expect(FTP_REF,&expected,&ce,&ve);expect(KALLOC,&expected,&ce,&ve);
            if(a){
                /* PS1-layout: complete expected child/actor byte views. */
                child[0]=5;child[2]=0x80;child[3]=0x42;memcpy(child+0x38,r+0x38,8);put16(child+0x3A,half(child+0x3A)-0x80);
            }
            state=1;
        }
        count=(u8)expected.f0C;
        if(state==1){count=(count-1)&255;expected.f0C=(s8)(count<128?(s32)count:(s32)count-256);if(count==0){state=2;expected.state=2;expected.f0C=1;count=1;expected.f40=0x2e808080;}}
        if(state==2){
            count=(count+1)&255;expected.f0C=(s8)(count<128?(s32)count:(s32)count-256);
            if(count==5){
                expect(FTP_1A4C,&expected,&ce,&ve);subtype=expected.f03&15;
                if(subtype==1){effect_mode=2;expect(KEFFECT,&expected,&ce,&ve);flag_arg=(u32)(s32)expected.vel_y;expect(FTG_DA8C,&expected,&ce,&ve);}
                else{
                    if(subtype==2){flag_arg=(u32)(s32)expected.vel_y;expect(FTG_DA8C,&expected,&ce,&ve);}
                    /* PS1-layout: flag halfword in the full expected record. */
                    effect_mode=(s32)(half(r+0x2E)&1);expect(KEFFECT,&expected,&ce,&ve);
                }
            }else{
                s32 signed_count=count<128?(s32)count:(s32)count-256;u32 n=(u32)ve.vx+(u32)(signed_count*20);
                expected.f40+=0xffdfdfe0u;ve.vx=ve.vy=ve.vz=(s32)n;expect(KSCALE,&expected,&ce,&ve);
            }
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));memcpy(ps1ram+CHILD,ci,sizeof(ci));memcpy(St09_shootable_die_scale,vi,sizeof(vi));calls=0;st09__Stg_shootable_object_die((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,r,sizeof(expected))==0);FT_CHECK(memcmp(ps1ram+CHILD,child,sizeof(ce))==0);FT_CHECK(memcmp(St09_shootable_die_scale,&ve,sizeof(ve))==0);
    }
    ft_hook_pool=NULL;ft_hook_debris=NULL;ft_hook_Stage_pickup_drop_row=NULL;ft_hook_ScaleMatrix=NULL;ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+CHILD,cs,sizeof(cs));memcpy(St09_shootable_die_scale,vs,sizeof(vs));
}
