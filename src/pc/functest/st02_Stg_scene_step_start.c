/* DATA-OK: synthetic fixture; independent byte model of 1CC0..1FD4.
 * Covers all seven steps and out-of-range steps, countdown wrap, both wait
 * outcomes, fade and camera modes, signed table values, and scratch indices.
 * Call-entry snapshots and scripted state/global changes expose reload/order.
 * Queue +0xC is unused by routine 1 (Cd_state_dispatch -> Cd_fade_pause_for_reseek).
 * Its defined fade-mask value is checked; zero elsewhere is the selected
 * unobservable-value policy, not an assembly register-residue prediction.
 * No undefined-a2 states need skipping under this consumer equivalence.
 * Doubles forward to the production callees unless this fixture is active. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
void st02__Stg_scene_step_start(StgHdlRec *);
void __real_st02__Stg_scene_init_script(StgHdlRec *);
void __real_st02__Stg_run_row_handler(StgHdlRec *);
void __real_st02__Stg_draw_color_overlay(u8,u8,u8,u16);
#define REC 0x1D0000u
#define MARK 0x1E0000u
#define PLAYER 0xB51B0u
#define GATE 0x98A72u
#define MODE 0x10A5E0u
#define FADE 0x10A5E4u
#define CAM 0xC3560u
#define OFF 0xBC7D0u
#define SETUP 1001
#define DISPATCH 1002
#define DRAW 1003
#define READY 1004
typedef struct { u32 kind,a,b,c,d; u8 rec[0xB0],player,globals[0x18],camera[0x12],offset[8]; } Call;
typedef struct { unsigned n; Call c[16]; } Log;
static u8 saved[PS1_RAM_SIZE],initial[PS1_RAM_SIZE],image[PS1_RAM_SIZE],scratch[PS1_SCRATCH_SIZE],saved_scratch[PS1_SCRATCH_SIZE];
static Log actual,expected;
static unsigned script,mode,fade;
static unsigned cases, fade_queues, other_queues, killed[4];
static s32 ready;
static int active;
static u16 rd16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static u32 rd32(const u8 *p) { u32 v;memcpy(&v,p,4);return v; }
static void wr16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void wr32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void record(Log *l,const u8 *ram,u32 kind,u32 a,u32 b,u32 c,u32 d) {
    if(l->n<16) { Call *x=&l->c[l->n];x->kind=kind;x->a=a;x->b=b;x->c=c;x->d=d;
        memcpy(x->rec,ram+REC,sizeof x->rec);x->player=ram[PLAYER];
        memcpy(x->globals,ram+MODE,sizeof x->globals);memcpy(x->camera,ram+CAM,sizeof x->camera);memcpy(x->offset,ram+OFF,8); }
    ++l->n;
}
static void effect(u8 *ram,unsigned kind) {
    ram[REC+0x90]^=(u8)kind;
    if((script&1)&&(kind==FTG_42238||kind==FTG_17C30||kind==READY||kind==SETUP)) ram[REC+4]=0xFE;
    if((script&1)&&kind==DISPATCH) ram[REC+4]=6;
    if((script&2)&&kind==DRAW) ram[FADE]^=1;
    if((script&2)&&kind==FTG_EC0C) { ram[MODE]=mode;ram[FADE]=fade; }
    if((script&2)&&kind==FTG_F070) { ram[REC+4]=6;wr16(ram+GATE,0); }
}
static void call(Log *l,u8 *ram,unsigned kind,u32 a,u32 b,u32 c,u32 d) { record(l,ram,kind,a,b,c,d);effect(ram,kind); }
static long long hook(int kind,long long a,long long b,long long c) {
    u32 arg=(kind==FTG_42238||kind==FTG_42314)?(u32)((u8 *)(intptr_t)a-ps1ram):(u32)a;
    call(&actual,ps1ram,kind,arg,(u32)b,(u32)c,0);
    return kind==FTG_42238||kind==FTG_DE84?ready:0;
}
static s32 cd_ready(void) { call(&actual,ps1ram,READY,0,0,0,0);return ready; }
void st02__Stg_scene_init_script(StgHdlRec *r) {
    if(!active) { __real_st02__Stg_scene_init_script(r);return; }
    call(&actual,ps1ram,SETUP,(u32)((u8 *)r-ps1ram),0,0,0);
}
void st02__Stg_run_row_handler(StgHdlRec *r) {
    if(!active) { __real_st02__Stg_run_row_handler(r);return; }
    call(&actual,ps1ram,DISPATCH,(u32)((u8 *)r-ps1ram),0,0,0);
}
void st02__Stg_draw_color_overlay(u8 r,u8 g,u8 b,u16 t) {
    if(!active) { __real_st02__Stg_draw_color_overlay(r,g,b,t);return; }
    call(&actual,ps1ram,DRAW,r,g,b,t);
}
#define MC(k,a,b,c,d) call(&expected,image,k,a,b,c,d)
static void model(int mutant) {
    unsigned step=image[REC+4];u32 timer,extra=0;
    if(step==0) {
        MC(FTG_42238,PLAYER,0,0,0);
        if(ready) { image[PLAYER]&=0xFC;image[REC+4]++; }return;
    }
    if(step==1) { MC(FTG_ENQ4ID,0x20000004u,0,0,0);image[REC+4]++;return; }
    if(step==2) { MC(READY,0,0,0,0);if(ready) { wr32(image+REC+0xC,20);image[REC+4]++; }return; }
    if(step==3) { timer=rd32(image+REC+0xC)-1u;wr32(image+REC+0xC,timer);
        if(timer==0) { MC(FTG_17C30,2,0,0,0);image[REC+4]++; }return; }
    if(step>6) return;
    if(step==4) { MC(SETUP,REC,0,0,0);image[REC+4]++; }
    if(step<6&&rd16(image+GATE)==0) {
        if(image[rd32(image+REC+0xA4)&0x1FFFFFu]==255) { MC(FTG_17C30,10,0,0,0);image[REC+4]++; }
        else { MC(FTG_DE84,0,0,0,0);if(ready) { MC(FTG_17C30,10,0,0,0);image[REC+4]++; } }
    }
    MC(DISPATCH,REC,0,0,0);MC(FTG_EC0C,0,0,0,0);
    if(image[FADE]) {
        MC(DRAW,image[FADE+4],image[FADE+8],image[FADE+12],image[FADE+16]);
        extra=0x00FFFFFFu;
    }
    if(image[MODE]==0) wr32(image+OFF+4,0);
    if(image[MODE]==1) wr32(image+OFF+4,(u32)rd16(image+0x1074B4+2*(rd16(scratch+2)&(mutant==1?1:3)))<<16);
    if(image[MODE]==2) wr32(image+OFF,(u32)rd16(image+0x1074BC+2*(rd16(scratch+2)&1))<<16);
    MC(FTG_F070,0,0,0,0);
    if(image[REC+4]==6&&(mutant==2||rd16(image+GATE)==0)) {
        image[CAM+14]=3;image[CAM+15]=1;image[CAM+12]=2;
        wr16(image+CAM,0);wr16(image+CAM+2,0);wr16(image+CAM+4,0);wr16(image+CAM+10,0);
        image[CAM+13]=0;image[CAM+17]=255;image[CAM+16]=2;
        MC(FTG_DCD0,mutant==3?0:0x600,0,0,0);MC(FTG_DCD0,mutant==3?0x600:0,0,0,0);image[REC]=0;
        MC(FTG_ENQ2,0,1,mutant==0?0:extra,0);image[PLAYER]|=1;MC(FTG_42314,PLAYER,0,0,0);
    }
}
void functest_st02_Stg_scene_step_start(void) {
    static const u8 steps[]={0,1,2,3,4,5,6,7,255};
    static const u32 timers[]={0,1,2,(u32)INT32_MIN,0xFFFFFFFFu};
    static const u16 values[]={0,0x7FFF,0x8000,0xFFFF};
    unsigned st,q,g,idx,i;FtGenHook *old=ft_gen_hook;FtCdReady *oldready=ft_hook_cd_ready;int oldwrap=ft_st1a_wrap;
    memcpy(saved,ps1ram,sizeof saved);memcpy(saved_scratch,g_scratch,sizeof saved_scratch);
    cases=fade_queues=other_queues=0;memset(killed,0,sizeof killed);
    active=1;ft_gen_hook=hook;ft_hook_cd_ready=cd_ready;ft_st1a_wrap=1;
    for(st=0;st<9;++st) for(q=0;q<5;++q) for(g=0;g<3;++g) for(idx=0;idx<4;++idx) for(script=0;script<4;++script) {
        memset(ps1ram,0xA5,PS1_RAM_SIZE);memset(g_scratch,0x73,PS1_SCRATCH_SIZE);wr16(g_scratch+2,0xFFFCu+idx);
        memcpy(scratch,g_scratch,sizeof scratch);mode=q;fade=idx&1;ready=idx<2?0:idx==2?1:-1;
        ps1ram[REC+4]=steps[st];wr32(ps1ram+REC+0xC,timers[q]);wr32(ps1ram+REC+0xA4,PS1_KSEG0_BASE + MARK);
        ps1ram[MARK]=g==2?255:0;wr16(ps1ram+GATE,g==1?0x8000:0);
        ps1ram[MODE]=(script&2)?(mode+1)%5:mode;ps1ram[FADE]=(script&2)?!fade:fade;
        ps1ram[FADE+4]=0x12;ps1ram[FADE+8]=0x34;ps1ram[FADE+12]=0x56;ps1ram[FADE+16]=1+idx;
        for(i=0;i<4;++i) wr16(ps1ram+0x1074B4+2*i,values[(i+q)&3]);
        for(i=0;i<2;++i) wr16(ps1ram+0x1074BC+2*i,values[(i+idx)&3]);
        memcpy(initial,ps1ram,sizeof initial);memcpy(image,initial,sizeof image);memset(&actual,0,sizeof actual);memset(&expected,0,sizeof expected);
        model(-1);st02__Stg_scene_step_start((StgHdlRec *)(ps1ram+REC));
        ++cases;
        for(i=0;i<actual.n&&i<16;++i) if(actual.c[i].kind==FTG_ENQ2) {
            if(actual.c[i].c==0x00FFFFFFu) ++fade_queues;else ++other_queues;
        }
        FT_CHECK(actual.n==expected.n);FT_CHECK(memcmp(&actual,&expected,sizeof actual)==0);
        FT_CHECK(memcmp(ps1ram,image,sizeof image)==0);FT_CHECK(memcmp(g_scratch,scratch,sizeof scratch)==0);
        for(i=0;i<4;++i) {
            memcpy(image,initial,sizeof image);memset(&expected,0,sizeof expected);model((int)i);
            if(memcmp(ps1ram,image,sizeof image)||memcmp(&actual,&expected,sizeof actual)) ++killed[i];
        }
    }
    active=0;ft_gen_hook=old;ft_hook_cd_ready=oldready;ft_st1a_wrap=oldwrap;
    memcpy(ps1ram,saved,sizeof saved);
    memcpy(g_scratch,saved_scratch,sizeof saved_scratch);
    for(i=0;i<4;++i) FT_CHECK(killed[i]>0);
    printf("st02_Stg_scene_step_start: %u cases, %u fade-mask queues, %u zero-policy queues, 0 skipped; mutants %u/%u/%u/%u rejected\n",cases,fade_queues,other_queues,killed[0],killed[1],killed[2],killed[3]);
}
