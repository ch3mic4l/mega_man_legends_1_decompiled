/* DATA-OK: synthetic record bytes and state boundaries, no game data.
 * Asm state zero: flag, F9EC, attributes, 22A8, reloaded state increment.
 * Nonzero: copy 8 position, 16 fixed-position and 8 rotation bytes before
 * 2488. Complete images at calls/final return check all destination bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__Stg_step_actor_motion_snapshot(StgFx *);
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned phase, state, counter;
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static long long call(int kind,long long a,long long b,long long c) {
    FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && b==0 && c==0);
    FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0);
    if(state==0 && phase==0) {
        FT_CHECK(kind==FTG_F9EC);
        expected[8]=ps1ram[REC+8]=0x71;
        put32(expected+0x158,0x02000200);put32(expected+0x15c,0x42100200);
        phase=1;
    } else if(state==0) {
        FT_CHECK(kind==FTG_22A8 && phase==1);
        expected[8]=ps1ram[REC+8]=(u8)counter;
        phase=2;
    } else {
        FT_CHECK(kind==FTG_2488 && phase==0);
        expected[0x15]=ps1ram[REC+0x15]=0x82;
        phase=1;
    }
    return 0;
}
static void exercise(unsigned flag,unsigned value,unsigned seed) {
    for(unsigned i=0;i<WIN;i++) expected[i]=(u8)(i*37+seed);
    expected[0]=(u8)flag;expected[8]=(u8)value;
    memcpy(ps1ram+REC,expected,WIN);state=value;counter=flag;phase=0;
    if(state==0) expected[0]|=2;
    else {
        memcpy(expected+0x2c,expected+0x14,8);
        memcpy(expected+0x34,expected+0x1c,16);
        memcpy(expected+0x5c,expected+0x54,8);
    }
    st06__Stg_step_actor_motion_snapshot((StgFx *)(ps1ram+REC));
    if(state==0) expected[8]=(u8)(counter+1);
    FT_CHECK(phase==(state==0?2u:1u) && memcmp(ps1ram+REC,expected,WIN)==0);
}
void functest_st06_Stg_step_actor_motion_snapshot(void) {
    static const u8 states[]={0,1,2,127,255};
    u8 saved[WIN];FtGenHook *oldhook=ft_gen_hook,*oldreset=ft_hook_st06_Stg_step_actor_motion_snapshot;
    unsigned flag,j,cases=0;
    memcpy(saved,ps1ram+REC,WIN);ft_gen_hook=call;ft_hook_st06_Stg_step_actor_motion_snapshot=call;
    for(flag=0;flag<256;flag++) for(j=0;j<5;j++) {
        exercise(flag,states[j],flag+j);cases++;
    }
    for(j=0;j<256;j++) { exercise(j^0xa5,j,0x1000+j);cases++; }
    FT_CHECK(cases==1536);
    ft_gen_hook=oldhook;ft_hook_st06_Stg_step_actor_motion_snapshot=oldreset;memcpy(ps1ram+REC,saved,WIN);
}
