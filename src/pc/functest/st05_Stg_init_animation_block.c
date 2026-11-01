/* DATA-OK: synthetic actor, callback and animation table. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st05__Stg_init_animation_block(StgRec *);
#define REC 0x1a0000u
#define CALLBACK (PS1_KSEG0_BASE + 0x1b0100u)
#define CALLBACK_EVENT 10001
static u8 wanted[sizeof(StgRec)],events[3][sizeof(StgRec)];
static unsigned cursor,mutation,mode;
static u16 get16(const u8 *p,unsigned off){u16 v;memcpy(&v,p+off,2);return v;}
static void put16(u8 *p,unsigned off,u16 v){memcpy(p+off,&v,2);}
static void put32(u8 *p,unsigned off,u32 v){memcpy(p+off,&v,4);}
static void effects(u8 *p,int kind){
    if(mutation&&kind==FTG_F9C4){p[0]=0x82; /* PS1-layout */put16(p,0x54,0xfedc);}
    if(mutation&&kind==FTG_22A8)p[8]=255; /* PS1-layout */
    if(kind==CALLBACK_EVENT){put16(p,0x500,mode?5:1);put16(p,0x502,mode==2?1:mode?5:1);put16(p,0x50a,mode==3?15:3);}
}
static void observe(int kind){
    static const int kinds[]={FTG_F9C4,FTG_22A8,CALLBACK_EVENT};
    FT_CHECK(cursor<3);if(cursor>=3)return;
    FT_CHECK(kind==kinds[cursor]);FT_CHECK(memcmp(ps1ram+REC,events[cursor],sizeof wanted)==0);
    cursor++;effects(ps1ram+REC,kind);
}
static long long generic(int kind,long long a,long long b,long long c){
    FT_CHECK((uintptr_t)a==(uintptr_t)(ps1ram+REC));FT_CHECK(b==0&&c==0);observe(kind);return 0;
}
static void callback(StgRec *p){FT_CHECK(p==(StgRec *)(ps1ram+REC));observe(CALLBACK_EVENT);}
static StgFn *const callback_fn=callback;
static const Ps1FnEntry entry[]={{CALLBACK,(void (*)(void))callback_fn}};
static const char *const names[]={"animation_callback"};
static const Ps1FnTable table={entry,names,1,NULL,0};
/* Independent raw-offset asm model: call images precede each effect. The real
 * dispatcher and frame updater execute, including their typed callback. */
static void model(void){
    unsigned i,n;
    put16(wanted,0x54,0);put16(wanted,0x58,0);put32(wanted,0x64,0);
    put16(wanted,0x502,1);put16(wanted,0x500,1);
    for(i=0;i<4;i++)put32(wanted,0x504+4*i,0);
    wanted[0]|=2;memcpy(events[0],wanted,sizeof wanted);effects(wanted,FTG_F9C4); /* PS1-layout */
    put32(wanted,0x158,0x02000200);put32(wanted,0x15c,0x200);
    memcpy(events[1],wanted,sizeof wanted);effects(wanted,FTG_22A8);
    wanted[8]++;memcpy(events[2],wanted,sizeof wanted);effects(wanted,CALLBACK_EVENT); /* PS1-layout */
    if((get16(wanted,0x500)^get16(wanted,0x502))&4)put16(wanted,0x50a,0);
    if(get16(wanted,0x500)&4){n=get16(wanted,0x50a);if(n%3==0)put16(wanted,0x510,0xa100+n/3);put16(wanted,0x50a,(n+1)&15);}
}
void functest_st05_Stg_init_animation_block(void){
    u8 *saved=malloc(PS1_RAM_SIZE);unsigned state,flags,step,i;FtGenHook *old=ft_gen_hook;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_gen_hook=generic;pc_r4_install(&table);
    for(i=0;i<3;i++)put32(ps1ram,0x131b1c+4*i,CALLBACK);
    put32(ps1ram,0x137f84,(PS1_KSEG0_BASE + 0x1c0000u));put32(ps1ram,0x137f8c,(PS1_KSEG0_BASE + 0x1c0000u));
    for(i=0;i<6;i++)put16(ps1ram,0x1c0000+2*i,0xa100+i);
    for(state=0;state<3;state++)for(flags=0;flags<256;flags++)for(step=0;step<2;step++)for(mode=0;mode<4;mode++)for(mutation=0;mutation<2;mutation++){
        memset(wanted,0xa5,sizeof wanted);wanted[0]=flags;wanted[8]=step?255:0;wanted[9]=state; /* PS1-layout */
        memcpy(ps1ram+REC,wanted,sizeof wanted);model();cursor=0;st05__Stg_init_animation_block((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==3);FT_CHECK(memcmp(ps1ram+REC,wanted,sizeof wanted)==0);
    }
    ft_gen_hook=old;pc_r4_install(NULL);memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
