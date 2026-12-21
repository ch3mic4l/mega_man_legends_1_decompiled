/* DATA-OK: synthetic PS1-layout record and scripted callee replies.
 * Model: st08/walkers_and_painter/func_80107C70.s. Whole guarded images are compared at
 * every ordered call and return, including stores before and after calls. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st08__Stg_leash_obj_init(StgRec *, u32);

#define BASE 0x140000u
#define SIZE 0x620u
#define R 16u
static u8 model[SIZE];
static struct { int kind; unsigned off; long long b,c; s32 reply; u8 before[SIZE],after[SIZE]; } events[6];
static unsigned count,seen,mode;
static void half(unsigned off,u16 v){memcpy(model+R+off,&v,2);}
static void word(unsigned off,u32 v){memcpy(model+R+off,&v,4);}
static void event(int kind,unsigned off,long long b,long long c,s32 reply){
    unsigned n=count++; FT_CHECK(n<6);
    events[n].kind=kind;events[n].off=off;events[n].b=b;events[n].c=c;events[n].reply=reply;
    memcpy(events[n].before,model,SIZE);
    if(mode){
        model[R]^=0xC5;model[R+8]=(u8)(mode==1?0xFF:0x7F);model[R+0xA]=0xD3;model[R+0xB]=0xE7;
        half(0x14,(u16)(0x3456+n));half(0x16,(u16)(mode==1?0:0x8000));half(0x18,(u16)(0x9876+n));
        half(0x1A,0xBCDE);
    }
    memcpy(events[n].after,model,SIZE);
}
static long long call(int k,long long a,long long b,long long c){
    unsigned n=seen++;FT_CHECK(n<count);if(n>=count)return 0;
    FT_CHECK(k==events[n].kind && b==events[n].b && c==events[n].c);
    FT_CHECK(a==(k==FTG_RAND?0:(long long)(uintptr_t)(ps1ram+BASE+R+events[n].off)));
    FT_CHECK(memcmp(ps1ram+BASE,events[n].before,SIZE)==0);
    memcpy(ps1ram+BASE,events[n].after,SIZE);return events[n].reply;
}
void functest_st08_Stg_leash_obj_init(void){
    static const s32 heights[]={-32768,-1,0,1,100,32767,0x12348000,0x12347FFF};
    static const s32 randoms[]={0,1,7,8,15,16,0x7E,0x7F,0x80,0x12345FFF,0x76543008};
    u8 saved[SIZE];unsigned h,q,m,i;
    memcpy(saved,ps1ram+BASE,SIZE);ft_gen_hook=call;
    for(h=0;h<sizeof(heights)/sizeof(heights[0]);h++)for(q=0;q<sizeof(randoms)/sizeof(randoms[0]);q++)for(m=0;m<3;m++){
        s32 height=heights[h],r1=randoms[q],r2=randoms[(q+3)%11];
        for(i=0;i<SIZE;i++)model[i]=(u8)(i*31+h+q*7+m);
        memcpy(ps1ram+BASE,model,SIZE);count=seen=0;mode=m;
        half(0x54,0);half(0x56,0);half(0x58,0);half(0x64,0x80);model[R]|=2;
        event(FTG_RAND,0,0,0,r1);half(0x66,(u16)((r1&15)-8));
        event(FTG_F9C4,0,0,0,0);
        word(0x158,0x01800180);word(0x15C,0x180);half(0x15E,0x4210);word(0x78,0);
        event(FTG_8E6C,0,0,0,height);
        half(0x16,(u16)((u32)height-100));word(0x20,((u32)height-100)<<16);
        memcpy(model+R+0x364,model+R+0x14,8);
        half(0x6E,0);half(0xB0,0);half(0xB2,0);half(0x44,0x10);half(0x46,0);half(0x48,0);
        event(FTG_RAND,0,0,0,r2);half(0x34C,(u16)((r2&0x7F)|1));
        event(FTG_22A8,0,0,0,0);model[R+8]=1;model[R+0xB]=0;
        st08__Stg_leash_obj_init((StgRec *)(ps1ram+BASE+R), 0xF1234567u);
        FT_CHECK(seen==count && memcmp(ps1ram+BASE,model,SIZE)==0);
    }
    ft_gen_hook=NULL;memcpy(ps1ram+BASE,saved,SIZE);
}
