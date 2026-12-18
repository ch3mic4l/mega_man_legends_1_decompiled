/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: f08 0/1/default; arg1[9] == 5; init constants and f08 reread; unconditional C8CC tail.
 * Compare the complete guarded image at each ordered call and on return.
 * Callee mutations exercise reloads and make overwritten fields observable. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0a__St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *, u8 *, s16 *);
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN], saved[WIN], *mem;
static u8 snapshots[8][WIN];
static long long args[8][4];
static unsigned count, cursor, mode;
static int modeling;
static void sh(unsigned o, u32 v) { u16 x=(u16)v; memcpy(mem+o,&x,2); }
static void sw(unsigned o, u32 v) { memcpy(mem+o,&v,4); }
static long long ptr(unsigned o) { return (long long)(intptr_t)(ps1ram+REC+o); }
static void event(int k,long long a,long long b,long long c) {
    if(modeling) {
        FT_CHECK(count<8);
        memcpy(snapshots[count],mem,WIN);
        args[count][0]=k; args[count][1]=a; args[count][2]=b; args[count][3]=c; count++;
    } else {
        FT_CHECK(cursor<count);
        if(cursor<count) {
            FT_CHECK(args[cursor][0]==k && args[cursor][1]==a && args[cursor][2]==b && args[cursor][3]==c);
            FT_CHECK(memcmp(snapshots[cursor],mem,WIN)==0);
        }
        cursor++;
    }
    if(mode) {
        mem[0x510] ^= (u8)k;
        if(k==FTG_F9C4) { mem[8]=mode==1?0xFF:0x7F; sw(0x158,0xAABBCCDD); sw(0x15C,0x99887766); mem[0xAC]=3; mem[0xAD]=4; sw(0x78,0x12345678); }
        if(k==900) { mem[8]^=0xA5; mem[0xAC]^=0x5A; }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return 0; }
static void move(u8 *p,s32 a,s32 b,s32 c) { FT_CHECK(c==0); event(900,(long long)(intptr_t)p,a,b); }
static void model(void) {
    switch(mem[8]) {
    case 0:
        mem[0]|=2; event(FTG_F9C4,ptr(0),0,0);
        sw(0x158,0x02000200); sw(0x15C,0x200); sh(0x15E,0x4210);
        mem[0xAC]=9; sw(0x78,0); mem[0xAD]=0xFF; mem[8]++;
        break;
    case 1: if(mem[0x409]==5) event(900,ptr(0),0x80,0); break;
    }
    event(FTG_C8CC,ptr(0),0x28,0x200);
}
void functest_st0a_St0a_set_woods_actor_anim_9_move_on_scene_5(void) {
    FtGenHook *old=ft_gen_hook;
    FtMove *oldmove=ft_hook_Actor_move_by_heading;
    unsigned state,other,i,m;
    memcpy(saved,ps1ram+REC,WIN); ft_gen_hook=hook; ft_hook_Actor_move_by_heading=move;
    for(state=0;state<256;state++) for(other=0;other<256;other++) for(m=0;m<3;m++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+state*13+other*17+m*41+(i>>3));
        expected[8]=(u8)state; expected[0x409]=(u8)other;
        memcpy(ps1ram+REC,expected,WIN);
        mode=m; count=cursor=0; modeling=1; mem=expected; model();
        modeling=0; mem=ps1ram+REC;
        st0a__St0a_set_woods_actor_anim_9_move_on_scene_5((StgRec *)mem,mem+0x400,(s16 *)(mem+0x440));
        FT_CHECK(cursor==count && memcmp(mem,expected,WIN)==0);
    }
    ft_gen_hook=old; ft_hook_Actor_move_by_heading=oldmove; memcpy(ps1ram+REC,saved,WIN);
}
