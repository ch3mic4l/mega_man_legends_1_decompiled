/* DATA-OK: synthetic inputs and call/field expectations from the assembly. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st03__func_8010AB8C(StgRec *);
extern SVECTOR D_801170A4;
#define REC 0x140000u
#define SIZE 0x400u
static int ev[8], n, flag, sound;
static s16 px, pz;
static s32 flagtest(u32 id) { FT_CHECK(id==0x609); ev[n++]=1; return flag; }
static long long generic(int kind,long long a,long long b,long long c) {
    FT_CHECK(b==0 && c==0);
    if(kind==FTG_DCD0) { FT_CHECK(a==0x609); ev[n++]=2; }
    else if(kind==FTG_DA8C) { FT_CHECK(a==0x607); ev[n++]=5; }
    else { FT_CHECK(kind==FTG_A008 && a==0x10b); ev[n++]=6; }
    return 0;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 limit) {
    FT_CHECK(memcmp(a,&((StgRec *)(ps1ram+REC))->pos,sizeof(*a))==0 && b==(SVECTOR *)(ps1ram+0x1170a4) && angle==(s16)0x8001 && limit==0x50);
    ev[n++]=3; ((StgRec *)(ps1ram+REC))->f56=-1; return 0x7fffffff;
}
static void move(u8 *p,s32 a,s32 b,s32 c) {
    StgRec *r=(StgRec *)p;
    FT_CHECK(p==ps1ram+REC && a==0x140 && b==0 && c==0 && r->f56==0xffe);
    r->pos.x=px; r->pos.z=pz; ev[n++]=4;
}
static s32 probe(u8 *p) { FT_CHECK(p==ps1ram+REC); ((StgRec *)p)->fA6=sound; return 0; }
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
void functest_st03_func_8010AB8C(void) {
    static const s16 xs[]={0,45,46,-32768,32767};
    u8 saved[SIZE], expected[SIZE]; SVECTOR old=D_801170A4;
    unsigned state,f,idx,noise,i; int wanted[8],count; StgRec *r=(StgRec *)(ps1ram+REC);
    memcpy(saved,r,SIZE); D_801170A4.vx=0; D_801170A4.vz=0;
    ft_hook_Sce_flag_test=flagtest; ft_gen_hook=generic; ft_hook_func_80031BEC=turn; ft_hook_func_8002FEA4=move; ft_hook_func_8004B414=probe;
    for(state=0;state<4;state++) for(f=0;f<2;f++) for(idx=0;idx<5;idx++) for(noise=0;noise<2;noise++) {
        for(i=0;i<SIZE;i++) { expected[i]=(u8)(i*23u+state); } expected[0xA]=state; w16(expected+0x56,0x8001);
        memcpy(r,expected,SIZE); flag=f; px=xs[idx]; pz=xs[(idx+1)%5]; sound=noise; n=0; count=0;
        if(state==0) expected[0xA]++;
        if(state<=1) { wanted[count++]=1; if(f) { wanted[count++]=2; expected[0xAC]=2; expected[0xA]++; w16(expected+0x34c,0x5a); } }
        if(state==2) {
            u32 sum=(u32)(s32)px*(u32)(s32)px+(u32)(s32)pz*(u32)(s32)pz;
            wanted[count++]=3; wanted[count++]=4; w16(expected+0x56,0xffe); w16(expected+0x14,(u16)px); w16(expected+0x18,(u16)pz); expected[0xA6]=noise;
            if((s32)sum<0x800) { wanted[count++]=5; expected[0xA]++; }
            if(noise) wanted[count++]=6;
        }
        st03__func_8010AB8C(r);
        FT_CHECK(n==count && memcmp(ev,wanted,count*sizeof(int))==0); FT_CHECK(memcmp(r,expected,SIZE)==0);
    }
    ft_hook_Sce_flag_test=NULL; ft_gen_hook=NULL; ft_hook_func_80031BEC=NULL; ft_hook_func_8002FEA4=NULL; ft_hook_func_8004B414=NULL; D_801170A4=old; memcpy(r,saved,SIZE);
}
