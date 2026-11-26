/* DATA-OK: invented RAM. Oracle: st02 0x80101B2C, 340 bytes.
 * Five ordered spawn requests; nullable effect allocation; five first-free C0
 * allocations, with the initial node and four indexed nodes stored separately.
 * The C0 allocator's independently tested six clears are modelled bytewise. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void __real_st02__Stg_scene_init_script(StgHdlRec *);
#define SCENE 0x1e0000u
#define EFFECT 0x1e1000u
static u8 *want;
static unsigned calls, effect_ok;
static void w16(u8 *r, unsigned o, unsigned v) { r[o]=v; r[o+1]=v>>8; }
static void w32(u8 *r, unsigned o, u32 v) { w16(r,o,v);w16(r,o+2,v>>16); }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(!memcmp(want,ps1ram,PS1_RAM_SIZE));
    if(calls==0) FT_CHECK(kind==FTG_E6C0 && a==0 && b==0 && c==0);
    else if(calls<=5) FT_CHECK(kind==FTG_EAE8 && (uintptr_t)a==(uintptr_t)(ps1ram+0x107328+(calls-1)*0x14) && b==0 && c==0);
    else FT_CHECK(calls==6 && kind==FTG_31618);
    calls++;
    /* A callback may change this byte; the final store must overwrite it. */
    want[0x10a5e0]=ps1ram[0x10a5e0]=0x5a;
    if(kind==FTG_E6C0) w32(want,0xbc7f0,(PS1_KSEG0_BASE+0x106c30u));
    return kind==FTG_31618 && effect_ok ? (long long)(uintptr_t)(ps1ram+EFFECT) : 0;
}
static unsigned take(u32 *bits) {
    unsigned i,o;
    for(i=0;i<16;i++) if(!(*bits&((1u<<31)>>i))) {
        *bits|=(1u<<31)>>i;
        w32(want,0x987ec,*bits);
        o=0xa2d08+i*0x24;memset(want+o+2,0,0x12);want[o+6]=3;return o;
    }
    return 0;
}
void functest_st02_Stg_scene_init_script(void) {
    u8 *saved=malloc(PS1_RAM_SIZE);
    FtGenHook *old_hook=ft_gen_hook,*old_debris=ft_hook_debris;
    int old_wrap=ft_st1a_wrap;
    unsigned free_count,pattern,i,k,o;
    want=malloc(PS1_RAM_SIZE);FT_CHECK(saved && want);
    if(!saved||!want) {free(saved);free(want);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_gen_hook=hook;ft_hook_debris=hook;ft_st1a_wrap=1;
    for(free_count=0;free_count<=16;free_count++) for(pattern=0;pattern<2;pattern++) for(effect_ok=0;effect_ok<2;effect_ok++) {
        u32 bits=pattern?0xffffu:0x5aa5u;
        for(i=0;i<16-free_count;i++) bits|=(1u<<31)>>(pattern?(15-i):i);
        for(i=0;i<16*0x24;i++) ps1ram[0xa2d08+i]=(u8)(i*37+free_count);
        for(i=0;i<sizeof(StgHdlRec);i++) ps1ram[SCENE+i]=(u8)(i*19+pattern);
        for(i=0;i<sizeof(StgFx);i++) ps1ram[EFFECT+i]=(u8)(i*11+free_count);
        w32(ps1ram,0x987ec,bits);w32(ps1ram,0x10a5d4,0x81234567u);
        memcpy(want,ps1ram,PS1_RAM_SIZE);calls=0;
        __real_st02__Stg_scene_init_script((StgHdlRec *)(ps1ram+SCENE));
        if(effect_ok) {
            w32(want,0x10a5d4,PS1_KSEG0_BASE+EFFECT);
            want[EFFECT]=want[EFFECT+2]=want[EFFECT+0xc]=want[EFFECT+0xd]=1;
            w16(want,EFFECT+0x1c,0x50);w16(want,EFFECT+0x1e,0x40);
        }
        for(k=0;k<5;k++) if((o=take(&bits))!=0) {
            want[o]=1;want[o+2]=k?4:6;
            if(k) want[o+3]=k+9; else want[o+0xf]=0;
            want[o+6]|=0x20;
        }
        want[0x10a5e0]=0;w32(want,SCENE+0xa4,(PS1_KSEG0_BASE+0x10738cu));
        FT_CHECK(calls==7);FT_CHECK(!memcmp(want,ps1ram,PS1_RAM_SIZE));
    }
    ft_gen_hook=old_hook;ft_hook_debris=old_debris;ft_st1a_wrap=old_wrap;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);
    FT_CHECK(ft_gen_hook==old_hook && ft_hook_debris==old_debris && ft_st1a_wrap==old_wrap);
    FT_CHECK(!memcmp(saved,ps1ram,PS1_RAM_SIZE));
    free(saved);free(want);want=NULL;
}
