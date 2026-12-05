/* DATA-OK: synthetic PS1-layout records, lookup rows and callee replies.
 * Model: st00/text_8010A9C8/func_8010F674.s, the same asm as st06 Stg_throwable_fly (the 628 B family): a copy of that
 * one's test with st00's tables and its three same-overlay callees doubled in wraps.c (ft_hook_st00_fm3). Contact priority, state masks,
 * flags, lifetime, allocation, both size tables, signed low-halfword result,
 * byte timer threshold, copied motion and every ordered call/store. */
/* m7-fakematch4: a copy of st00_Stg_throwable_fly.c (the same asm) with st09's tables and same-overlay callees renamed by position. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_throwable_fly(StgRec *);
/* Six four-byte rows each: [C81C,C834) and [C834,C84C). */
extern u16 St09_launched_shape_u[],St09_launched_mask80_shape_u[];
extern s16 D_800B5206[];
#define BASE 0x140000u
#define SIZE 0x620u
#define R 16u
#define EFFECT (R+0x500u)
static u8 model[SIZE];
static struct {int kind;long long a,b,c,reply;s16 angle;u8 before[SIZE],after[SIZE];} events[8];
static unsigned count,seen,mode;
static s16 angle;
static void half(unsigned off,u16 v){memcpy(model+R+off,&v,2);}
static void word(unsigned off,u32 v){memcpy(model+R+off,&v,4);}
static u16 gethalf(unsigned off){u16 v;memcpy(&v,model+R+off,2);return v;}
static long long ptr(unsigned off){return (long long)(uintptr_t)(ps1ram+BASE+off);}
static void event(int kind,long long a,long long b,long long c,long long reply){
    unsigned n=count++;FT_CHECK(n<8);
    events[n].kind=kind;events[n].a=a;events[n].b=b;events[n].c=c;events[n].reply=reply;
    events[n].angle=angle;memcpy(events[n].before,model,SIZE);
    model[R+0x120+n]^=(u8)(0x50+n);
    if(mode){
        model[R+8]=0xE3;model[R+0xD]=0xD7;
        if(kind==FTG_RSIN)angle=-2345;
        if(kind==FTG_RCOS){model[R+3]^=0x81;half(0x7C,(u16)(gethalf(0x7C)^1));}
        if(kind==FTG_ST09_35DC)model[R+0xC]^=0x80;
        if(kind==FTG_30150){
            unsigned out=(unsigned)(b-ptr(R));
            half(out,0x8F01);half(out+2,0x8008);half(out+4,0x7FED);half(out+6,0xD5E7);
        }
    }
    memcpy(events[n].after,model,SIZE);
}
static long long call(int k,long long a,long long b,long long c){
    unsigned n=seen++;FT_CHECK(n<count);if(n>=count)return 0;
    FT_CHECK(k==events[n].kind && a==events[n].a && b==events[n].b && c==events[n].c);
    FT_CHECK(D_800B5206[0]==events[n].angle && memcmp(ps1ram+BASE,events[n].before,SIZE)==0);
    memcpy(ps1ram+BASE,events[n].after,SIZE);
    if(mode && k==FTG_RSIN)D_800B5206[0]=-2345;
    return events[n].reply;
}
static void release(int k,long long a){FT_CHECK(k==FTP_18D8);call(-1,a,0,0);}
static void exercise(u32 contact,u8 state,u8 flags,u16 life,unsigned allocated,unsigned row,s32 result,u8 timer,unsigned mutation){
    unsigned i;int dead=0;
    s32 sine=(row&1)?-0x2345:0x12345,cosine=(row&1)?0x3456:-0x4567;
    for(i=0;i<SIZE;i++)model[i]=(u8)(i*37+row*19+timer+mutation);
    model[R+0xA]=state;model[R+3]=flags;model[R+0xF]=(u8)row;model[R+0xC]=timer;
    half(0x7C,life);word(0x9C,contact);
    memcpy(ps1ram+BASE,model,SIZE);count=seen=0;mode=mutation;angle=D_800B5206[0]=-1234;
    if(contact&0x20000000u){
        event(FTG_RSIN,angle,0,0,sine);half(0x44,(u16)((s32)((0u-(u32)sine)<<5)>>4));half(0x46,(u16)-0x1000);
        event(FTG_RCOS,angle,0,0,cosine);half(0x48,(u16)((s32)((0u-(u32)cosine)<<5)>>4));model[R+0xA]=1;word(0x9C,0);
    }else dead=(contact&(state==0?0x1A000000u:0x1C000000u))!=0;
    flags=model[R+3];life=gethalf(0x7C);
    if(!dead){word(0x9C,0);if(!(flags&1))dead=life!=0;else half(0x7C,0);}
    if(dead){
        word(0x9C,0);event(FTG_31618,0,0,0,allocated?ptr(EFFECT):0);
        if(allocated)event(FTG_ST09_396C,ptr(R),ptr(EFFECT),0,0);
        model[R]=0;event(-1,ptr(R),0,0,0);
    }else{
        memcpy(model+R+0x34,model+R+0x1C,16);memcpy(model+R+0x2C,model+R+0x14,8);word(0x8C,0x2C808080);
        model[R+0x96]=(u8)((flags&0x80?St09_launched_mask80_shape_u:St09_launched_shape_u)[row*2]);
        model[R+0x97]=(u8)((flags&0x80?St09_launched_mask80_shape_u:St09_launched_shape_u)[row*2+1]);
        event(FTG_ST09_3878,ptr(R),0,0,0);
        event(FTG_30150,ptr(R+0x34),ptr(R+0x2C),0,0);
        event(FTG_30150,ptr(R+0x1C),ptr(R+0x14),0,0);
        event(FTG_ST09_35DC,ptr(R),0,0,result);
        if((u16)result!=0){model[R+8]=3;model[R+0xD]=0;}
        if(model[R+0xC]>=0x96){model[R+8]=3;model[R+0xD]=0;}else model[R+0xC]++;
        half(0x90,gethalf(0x14));half(0x92,(u16)(gethalf(0x16)-0x10));half(0x94,gethalf(0x18));model[R+0x76]=0;
    }
    st09__Stg_throwable_fly((StgRec *)(ps1ram+BASE+R));
    FT_CHECK(seen==count && memcmp(ps1ram+BASE,model,SIZE)==0);
}
void functest_st09_Stg_throwable_fly(void){
    static const u32 contacts[]={0,1,0x02000000,0x04000000,0x08000000,0x10000000,0x20000000,0x3E000000,(1u<<31),0xDEADBEEF};
    static const u8 states[]={0,1,0x80,0xFF},flags[]={0,1,0x80,0x81},timers[]={0,0x7F,0x95,0x96,0xFF};
    static const u16 lives[]={0,1,0x8000};static const s32 replies[]={0,1,-1,0x10000,0x18000};
    u8 saved[SIZE];u16 saved_e278[12],saved_e290[12];s16 saved_angle=D_800B5206[0];unsigned c,s,f,l,a,r,v,t,m;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(saved_e278,St09_launched_shape_u,sizeof saved_e278);memcpy(saved_e290,St09_launched_mask80_shape_u,sizeof saved_e290);
    for(r=0;r<12;r++){St09_launched_shape_u[r]=(u16)(0xA100+r*7);St09_launched_mask80_shape_u[r]=(u16)(0xB180+r*11);}
    ft_gen_hook=call;ft_hook_debris=call;ft_hook_pool=release;
    for(c=0;c<10;c++)for(s=0;s<4;s++)for(f=0;f<4;f++)for(l=0;l<3;l++)for(a=0;a<2;a++)
        exercise(contacts[c],states[s],flags[f],lives[l],a,c%6,0,0x95,a);
    for(r=0;r<6;r++)for(v=0;v<5;v++)for(t=0;t<5;t++)for(m=0;m<2;m++)for(f=0;f<2;f++)
        exercise(0,1,(u8)(1|f*0x80),0,0,r,replies[v],timers[t],m);
    ft_gen_hook=NULL;ft_hook_debris=NULL;ft_hook_pool=NULL;
    memcpy(ps1ram+BASE,saved,SIZE);memcpy(St09_launched_shape_u,saved_e278,sizeof saved_e278);memcpy(St09_launched_mask80_shape_u,saved_e290,sizeof saved_e290);D_800B5206[0]=saved_angle;
}
