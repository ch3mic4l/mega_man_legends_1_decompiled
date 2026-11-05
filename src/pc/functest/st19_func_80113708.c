/* DATA-OK: synthetic records and timers only.
 * Model derived from st19/text_80112D00/func_80113708.s. Each call checks the
 * complete guarded record, arguments and order; callback changes exercise
 * post-call reloads, byte wrap and timer dispatch. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__func_80113708(StgRec *);
extern s32 D_800C4C58;
#define BASE 0x140000u
#define SIZE 0x620u
#define R 16u
static u8 model[SIZE];
static struct { int kind, arg; s32 timer; u8 before[SIZE], after[SIZE]; } events[5];
static unsigned count, seen, mode;
static s32 timer;
static void half(unsigned off, u16 v) { memcpy(model+R+off,&v,2); }
static void event(int kind, int arg) {
    unsigned n=count++;
    FT_CHECK(n<5);
    events[n].kind=kind; events[n].arg=arg;
    memcpy(events[n].before,model,SIZE);
    if(mode) {
        model[R+0xA]=(u8)(mode==1?0xFF:0x7F);
        model[R+0xD]=0xA5; model[R+0xE]=0xFF; model[R+9]=0xFF;
        timer=mode==1?0x50:0x1234;
    }
    events[n].timer=timer;
    memcpy(events[n].after,model,SIZE);
}
static void observe(int kind, void *a, int arg) {
    unsigned n=seen++;
    FT_CHECK(n<count);
    if(n>=count)return;
    FT_CHECK(kind==events[n].kind && arg==events[n].arg && a==ps1ram+BASE+R);
    FT_CHECK(memcmp(ps1ram+BASE,events[n].before,SIZE)==0);
    memcpy(ps1ram+BASE,events[n].after,SIZE); D_800C4C58=events[n].timer;
}
static long long call(int k,long long a,long long b,long long c) {
    FT_CHECK(k==FTG_22A8 || k==FTG_F9C4);
    if(k==FTG_F9C4) { FT_CHECK(b==(long long)(uintptr_t)(ps1ram+BASE+R+3)); }
    else FT_CHECK(c==0);
    observe(k,(void *)(uintptr_t)a,k==FTG_F9C4?0:(int)b); return 0;
}
static void substep(void *a,void *b,s32 arg) {
    FT_CHECK(b==ps1ram+BASE+R+0x4E0); observe(0,a,arg);
}
void functest_st19_func_80113708(void) {
    static const s32 times[]={-2147483647-1,-1,0,9,0xA,0xB,0x4F,0x50,0x51,0x68,0x69,0x6A,0xA9,0xAA,0xAB,2147483647};
    static const u8 states[]={0,1,0x80,0xFF};
    u8 saved[SIZE]; s32 saved_timer=D_800C4C58;
    unsigned s,t,m,i;
    memcpy(saved,ps1ram+BASE,SIZE);
    ft_gen_hook=call; ft_hook_st19_func_801139E4=substep;
    for(s=0;s<4;s++)for(t=0;t<sizeof(times)/sizeof(times[0]);t++)for(m=0;m<3;m++) {
        for(i=0;i<SIZE;i++)model[i]=(u8)(i*29+s*13+t*7+m);
        model[R+0xA]=states[s];
        memcpy(ps1ram+BASE,model,SIZE);
        mode=m; count=seen=0; timer=D_800C4C58=times[t];
        if(states[s]==0){event(FTG_22A8,9);event(0,0x18);half(0x18,0x64);model[R+0xD]=0;model[R+0xA]++;}
        s32 selected=timer;
        if(selected==0xA || selected==0x69)event(0,0x19);
        else if(selected==0x50)event(0,0x1A);
        else if(selected==0xAA)event(0,0x18);
        st19__func_80113708((StgRec *)(ps1ram+BASE+R));
        FT_CHECK(seen==count && D_800C4C58==timer);
        FT_CHECK(memcmp(ps1ram+BASE,model,SIZE)==0);
    }
    ft_gen_hook=NULL; ft_hook_st19_func_801139E4=NULL;
    memcpy(ps1ram+BASE,saved,SIZE); D_800C4C58=saved_timer;
}
