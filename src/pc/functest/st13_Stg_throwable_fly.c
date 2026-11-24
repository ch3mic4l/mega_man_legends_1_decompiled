/* DATA-OK: synthetic records and assembly-derived offsets, no game bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st13__Stg_throwable_fly(StgRec *);
#define REC 0x1a0000u
#define CHILD 0x1b0000u
#define SIZE 0x358u
#define RELEASE 5201
static u8 model[SIZE], child[SIZE];
static unsigned count, cursor, available, result;
static s32 sine, cosine;
typedef struct { int kind; long long a,b; u8 rec[SIZE],child[SIZE]; } Event;
static Event events[12];
static void h(u8 *p,unsigned o,u16 v){memcpy(p+o,&v,2);}
static u16 rh(const u8 *p,unsigned o){u16 v;memcpy(&v,p+o,2);return v;}
static void w(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static u32 rw(const u8 *p,unsigned o){u32 v;memcpy(&v,p+o,4);return v;}
static long long off(long long p){return (u8 *)(intptr_t)p-ps1ram;}
static void expect(int k,long long a,long long b){
    Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;
    memcpy(e->rec,model,SIZE);memcpy(e->child,child,SIZE);
}
static void observe(int k,long long a,long long b){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(e->kind==k&&e->a==a&&e->b==b);
    FT_CHECK(!memcmp(e->rec,ps1ram+REC,SIZE));FT_CHECK(!memcmp(e->child,ps1ram+CHILD,SIZE));
}
/* These effects are possible real-callee behavior: zero acceleration, a
 * floor hit that stops the actor, and the hit helper's documented child copy. */
static void effect(int k,u8 *r,u8 *c){
    unsigned j;
    if(k==FTG_ST13_MOVE)for(j=0;j<3;j++)w(r,0x1c+j*4,rw(r,0x1c+j*4)+((u32)(s32)(s16)rh(r,0x44+j*2)<<8));
    if(k==FTG_ST13_CHECK&&result)for(j=0;j<3;j++){h(r,0x44+j*2,0);h(r,0x4c+j*2,0);}
    if(k==FTG_ST13_HIT){
        c[0] /* PS1-layout */ =5;
        c[2] /* PS1-layout */ =0x80;
        c[3] /* PS1-layout */ =r[10] /* PS1-layout */ ?2:0x42;
        memcpy(c+0x38 /* PS1-layout */,r+0x14 /* PS1-layout */,8);
    }
}
static long long local(int k,long long a,long long b,long long c){
    (void)c;observe(k,off(a),k==FTG_ST13_HIT?off(b):0);effect(k,ps1ram+REC,ps1ram+CHILD);return k==FTG_ST13_CHECK?result:0;
}
static long long debris(int k,long long a,long long b,long long c){
    (void)b;(void)c;observe(k,a,0);return k==FTG_31618?(available?(intptr_t)(ps1ram+CHILD):0):k==FTG_RSIN?sine:cosine;
}
static long long convert(int k,long long a,long long b,long long c){
    unsigned j;(void)c;observe(k,off(a),off(b));
    for(j=0;j<3;j++)h((u8 *)(intptr_t)b,j*2,rw((u8 *)(intptr_t)a,j*4)>>16);
    return 0;
}
static void release_rec(int k,long long a){FT_CHECK(k==FTP_18D8);observe(RELEASE,off(a),0);}
/* Independent byte-level model of the assembly's branch masks, call order,
 * history copies, unsigned lifetime gate, and final screen-position stores. */
void functest_st13_Stg_throwable_fly(void){
    static const u32 flags[]={0,0x02000000,0x04000000,0x08000000,0x10000000,0x20000000,0x24000000,(1u << 31)};
    static const u8 modes[]={0,1,0x80,0x81}, lives[]={0,149,150,255};
    static const s16 angles[]={-32768,-1,0,1,4095,32767};
    static const s32 waves[]={-4096,-1,0,1,4096};
    unsigned f,m,state,contact,l,i,j,idx,hit;u8 initial[SIZE],initial_child[SIZE];
    u8 *saved=malloc(PS1_RAM_SIZE);FtGenHook *od=ft_hook_debris,*og=ft_gen_hook,*oh=ft_hook_st13_hit;FtPoolHook *op=ft_hook_pool;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_debris=debris;ft_gen_hook=convert;ft_hook_st13_hit=local;ft_hook_pool=release_rec;
    for(i=0;i<48;i++)ps1ram[0x11754c+i]=(u8)(i*17+31);
    for(f=0;f<8;f++)for(m=0;m<4;m++)for(state=0;state<2;state++)for(contact=0;contact<2;contact++)for(l=0;l<4;l++)for(available=0;available<2;available++)for(idx=0;idx<6;idx++){
        for(i=0;i<SIZE;i++){model[i]=(u8)(i*37+f*13+l);child[i]=(u8)(i*11+0x59);}
        model[3]=modes[m];model[10]=state;model[12]=lives[l];model[15]=idx; /* PS1-layout */
        h(model,0x7c,contact);w(model,0x9c,flags[f]);
        for(i=0;i<3;i++){h(model,0x44+2*i,0);h(model,0x4c+2*i,0);}
        result=(l&1)&&!(flags[f]&0x20000000);sine=waves[idx%5];cosine=waves[4-idx%5];
        h(ps1ram,0xb51b0+0x56,angles[idx]);count=cursor=0;
        memcpy(initial,model,SIZE);memcpy(initial_child,child,SIZE);
        hit=flags[f]&(state?0x1c000000u:0x1a000000u);
        if(flags[f]&0x20000000u){
            expect(FTG_RSIN,angles[idx],0);h(model,0x44,(-sine*32)>>4);h(model,0x46,0xf000);
            expect(FTG_RCOS,angles[idx],0);h(model,0x48,(-cosine*32)>>4);model[10]=1;w(model,0x9c,0);hit=0; /* PS1-layout */
        }
        if(!hit){w(model,0x9c,0);if(!(modes[m]&1))hit=contact;else h(model,0x7c,0);}
        if(hit){
            w(model,0x9c,0);expect(FTG_31618,0,0);
            if(available){expect(FTG_ST13_HIT,REC,CHILD);effect(FTG_ST13_HIT,model,child);}
            model[0]=0;expect(RELEASE,REC,0); /* PS1-layout */
        }else{
            memcpy(model+0x34,model+0x1c,16);memcpy(model+0x2c,model+0x14,8);w(model,0x8c,0x2c808080);
            i=(modes[m]&0x80)?0x117564:0x11754c;
            model[0x96]=ps1ram[i+4*idx];model[0x97]=ps1ram[i+2+4*idx]; /* PS1-layout */
            expect(FTG_ST13_MOVE,REC,0);effect(FTG_ST13_MOVE,model,child);
            for(j=0;j<2;j++){
                unsigned a=j?0x1c:0x34,b=j?0x14:0x2c;expect(FTG_30150,REC+a,REC+b);
                for(i=0;i<3;i++)h(model,b+2*i,rw(model,a+4*i)>>16);
            }
            expect(FTG_ST13_CHECK,REC,0);effect(FTG_ST13_CHECK,model,child);
            if(result){model[8]=3;model[13]=0;} /* PS1-layout */
            if(lives[l]>=150){model[8]=3;model[13]=0;}else model[12]=lives[l]+1; /* PS1-layout */
            h(model,0x90,rh(model,0x14));h(model,0x92,rh(model,0x16)-16);h(model,0x94,rh(model,0x18));model[0x76]=0;
        }
        memcpy(ps1ram+REC,initial,SIZE);memcpy(ps1ram+CHILD,initial_child,SIZE);
        st13__Stg_throwable_fly((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count);FT_CHECK(!memcmp(ps1ram+REC,model,SIZE));FT_CHECK(!memcmp(ps1ram+CHILD,child,SIZE));
    }
    ft_hook_debris=od;ft_gen_hook=og;ft_hook_st13_hit=oh;ft_hook_pool=op;memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
