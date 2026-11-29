/* DATA-OK: invented RAM. Original MIPS: lw +10 selects reset/ramp;
 * reset clears globals and the f30 actor before EE90(40,80). Signed frame
 * >=73 adds B/21 to the two halfwords. Scratch halfword low bits gate the
 * five-argument emitter. Models byte writes and verifies every RAM byte. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#define REC 0x140000u
#define ACT 0x150000u
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static unsigned calls, wanted_calls;
static int active;
void st02__St02_step_flight_reset_and_effect_ramp(StgHdlRec *);
StgFx *__real_st02__Stg_fx7_spawn(u32,s32,s32,s32,u8);
static void w16(u8 *p,unsigned v){u16 x=v;memcpy(p,&x,2);}
static void w32(u8 *p,u32 v){memcpy(p,&v,4);}
static unsigned r16(u8 *p){u16 x;memcpy(&x,p,2);return x;}
static void at_call(void){FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0);++calls;}
static long long gen(int k,long long a,long long b,long long c){
    FT_CHECK(k==FTG_EE90&&a==0x40&&b==0x80&&c==0);at_call();
    /* Mutations force the later condition and f30 argument to be reloaded. */
    w32(ps1ram+REC+0x10,0x73);w32(expected+REC+0x10,0x73);
    w16(expected+0xBBC00,r16(expected+0xBBC00)+11);w16(expected+0xBBC02,r16(expected+0xBBC02)+33);
    return 0;
}
StgFx *st02__Stg_fx7_spawn(u32 a,s32 x,s32 y,s32 z,u8 kind){
    if(!active)return __real_st02__Stg_fx7_spawn(a,x,y,z,kind);
    FT_CHECK(a==PS1_A(ps1ram+ACT)&&x==400&&y==-100&&z==300&&kind==1);at_call();return NULL;
}
void functest_st02_St02_step_flight_reset_and_effect_ramp(void){
    static const u32 frames[]={0,1,0x72,0x73,0x74,0xFFFFFFFFu,(u32)INT32_MIN};
    static const u16 values[]={0,0x7FFF,0x8000,0xFFF5,0xFFFF};
    FtGenHook *old=ft_gen_hook;
    u8 scratch[PS1_SCRATCH_SIZE], expected_scratch[PS1_SCRATCH_SIZE];unsigned f,v,k,i;
    memcpy(saved,ps1ram,sizeof(saved));memcpy(scratch,g_scratch,sizeof(scratch));
    ft_gen_hook=gen;active=1;
    for(f=0;f<7;++f)for(v=0;v<5;++v)for(k=0;k<16;++k){
        for(i=0;i<0x600;++i){ps1ram[REC+i]=(u8)(i*11+k);ps1ram[ACT+i]=(u8)(i*7+v);}
        w32(ps1ram+REC+0x10,frames[f]);w32(ps1ram+REC+0x30,PS1_A(ps1ram+ACT));
        w16(ps1ram+0xBBC00,values[v]);w16(ps1ram+0xBBC02,values[4-v]);w16(g_scratch+2,k);
        memcpy(expected_scratch,g_scratch,sizeof(expected_scratch));
        memcpy(expected,ps1ram,sizeof(expected));calls=0;wanted_calls=0;
        if(frames[f]==0){
            w32(expected+0xBBBE8,0);w32(expected+0xBBBE4,0);w16(expected+0xBBC02,0);w16(expected+0xBBC00,0xFC00);
            w32(expected+ACT+0x1C,0);w32(expected+ACT+0x20,0);w32(expected+ACT+0x24,0);
            expected[ACT+9]=expected[ACT+0xA]=0;w16(expected+ACT+0x56,0);
            ++wanted_calls;
        }
        /* The reset call is checked before its side effects; its ramp is checked by the emitter or at return. */
        if(frames[f]!=0&&(s32)frames[f]>=0x73){
            w16(expected+0xBBC00,r16(expected+0xBBC00)+11);w16(expected+0xBBC02,r16(expected+0xBBC02)+33);
        }
        if((k&7)==7)++wanted_calls;
        st02__St02_step_flight_reset_and_effect_ramp((StgHdlRec *)(ps1ram+REC));
        FT_CHECK(calls==wanted_calls);FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0);
        FT_CHECK(memcmp(g_scratch,expected_scratch,sizeof(expected_scratch))==0);
    }
    active=0;ft_gen_hook=old;memcpy(ps1ram,saved,sizeof(saved));memcpy(g_scratch,scratch,sizeof(scratch));
    FT_CHECK(memcmp(ps1ram,saved,sizeof(saved))==0&&memcmp(g_scratch,scratch,sizeof(scratch))==0&&ft_gen_hook==old);
}
