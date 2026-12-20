/* DATA-OK: invented RAM records and call answers, no game data.
 * st00 801161D4..801164A4: the asm loads the low 24 damage bits, selects
 * the flash/countdown path, clears selected-player state on flags, then takes
 * the hit/forced-kill or surviving path. The final lwl/lwr copies all eight
 * position bytes, lhu/subtract 0x28/sh changes only its Y halfword before the
 * nine-argument effect call. This model uses the asm offsets, independent of
 * StgRec member expressions. It covers both bytes, borrow, wrap, both cells,
 * all prefix branches and call order; the bearing answer is synthetic. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st00__Stg_step_breakable_ruin_hit(StgRec *);
#define REC 0x1F0000u
#define CELL 0x122620u
#define SOUND 1001
#define FLAG 1002
#define EFFECT 1003
#define LOW_24_BITS ((1u << 24) - 1u)
static unsigned want[16], seen, count;
static u8 pos[8];
static unsigned key, flag_answer, selected_call;
static u8 *r;
static void event(unsigned k) { FT_CHECK(seen < count && want[seen] == k); seen++; }
static long long generic(int k, long long a, long long b, long long c) {
    event((unsigned)k);
    if (k == FTG_RAND) return 8;
    if (k == FTG_ATAN2) { FT_CHECK(a == 7 && b == 9); return 0x123; }
    if (k == FTG_DA8C) { FT_CHECK((unsigned)a == (selected_call ? 0x60Eu : (key & 31 ? 0x609u : 0x608u))); selected_call=0; }
    if (k == FTG_51B68) FT_CHECK(a == (long long)(intptr_t)r && b == 5 && (unsigned long long)c == 0xFFFFFFFFu);
    return 0;
}
static s32 flag(u32 n) { event(FLAG); FT_CHECK(n == 0x61D); return (s32)flag_answer; }
static void sound(s16 n, void *p) { event(SOUND + (unsigned)(u16)n); FT_CHECK(p == &((StgRec *)r)->f38); }
static s32 effect(u8 *a,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    event(EFFECT);
    FT_CHECK(memcmp(a,pos,8)==0);
    FT_CHECK(b==0x50 && c==0 && d==0x8000 && e==0xA7);
    FT_CHECK(f==ps1ram+CELL+(key&1)*16 && g==0x4000000 && h==0x800000 && i==0);
    return 0;
}
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
void functest_st00_Stg_step_breakable_ruin_hit(void) {
    static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
    static const u16 ys[]={0,1,0x27,0x28,0x29,0x100,0x8000,0xFFFF};
    FtGenHook *old_math=ft_hook_st00_Stg_breakable_tip_over; FtGenHook *old_gen=ft_gen_hook; FtFlagQuery *old_flag=ft_hook_Sce_flag_test;
    FtSound *old_sound=ft_hook_Sound_queue_command_at; FtEffect41BC *old_effect=ft_hook_Nearobj_append_single;
    unsigned y,mode,k,selected,fc,bearing;
    memcpy(saved,ps1ram,sizeof(saved));r=ps1ram+REC;
    ft_hook_st00_Stg_breakable_tip_over=generic;ft_gen_hook=generic;ft_hook_Sce_flag_test=flag;ft_hook_Sound_queue_command_at=sound;ft_hook_Nearobj_append_single=effect;
    for(y=0;y<sizeof(ys)/sizeof(ys[0]);y++)for(mode=0;mode<5;mode++)for(k=0;k<2;k++)
    for(selected=0;selected<2;selected++)for(fc=0;fc<2;fc++)for(bearing=0;bearing<2;bearing++) {
        u8 *er,*cell;u32 hit,w,sel;u16 v; unsigned kill;
        memcpy(ps1ram,saved,sizeof(saved));
        memset(r,0xA5,sizeof(StgRec));key=k;flag_answer=fc;selected_call=selected;
        r[1]=0xA7;r[3]=(u8)key;r[8]=3;r[9]=(u8)(mode==0?1:2);r[0xA]=5;
        put16(r+0x38,0x2345);put16(r+0x3A,ys[y]);put32(r+0x3C,0x98765432);
        cell=ps1ram+CELL+k*16;memset(ps1ram+CELL,0,32);
        w=mode==2?3u:mode==3?7u:mode==4?0x20000000u:0u;put32(cell,w);
        put16(cell+8,7);put16(cell+12,(u16)-9);put16(cell+14,(u16)bearing);
        ((PL_WORK *)Player_work)->f184=selected?PS1_A(r):0x12345678u;
        memcpy(expected,ps1ram,sizeof(expected));er=expected+REC;cell=expected+CELL+k*16;
        count=seen=0;hit=w&LOW_24_BITS;
        if(hit)put32(er+0x40,LOW_24_BITS);
        else { er[9]--;if(!er[9]) { want[count++]=FTG_RAND;er[9]=18;put32(er+0x40,0xFFC080);want[count++]=SOUND+0x11C;}else put32(er+0x40,0x808080); }
        /* Player selection resides in the same PS1 RAM image. */
        sel=(unsigned)((u8 *)&((PL_WORK *)Player_work)->f184-ps1ram);
        if(selected) {want[count++]=FTG_DA8C;put32(expected+sel,0);put32(er+0x10,0);}
        want[count++]=FLAG;if(fc){put32(expected+sel,0);put32(er+0x10,0);}
        kill=((s32)(5u-hit)<0)||(w&0x20000000u);
        if(kill) {if(!bearing){want[count++]=FTG_ATAN2;put32(er+0x30,(u32)-0x123);}er[0xB]=16;put32(er+0x40,0x808080);er[8]++;want[count++]=SOUND+0xA2;want[count++]=FTG_DA8C;}
        else {er[0xA]=(u8)(5u-hit);put32(cell,0);if(hit)want[count++]=SOUND+0xA0;}
        memcpy(pos,er+0x38,8);v=(u16)((u16)(pos[2]|pos[3]<<8)-0x28u);pos[2]=(u8)v;pos[3]=(u8)(v>>8);
        want[count++]=EFFECT;want[count++]=FTG_51B68;
        st00__Stg_step_breakable_ruin_hit((StgRec *)r);
        FT_CHECK(seen==count);FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0);
    }
    ft_hook_st00_Stg_breakable_tip_over=old_math;ft_gen_hook=old_gen;ft_hook_Sce_flag_test=old_flag;ft_hook_Sound_queue_command_at=old_sound;ft_hook_Nearobj_append_single=old_effect;
    memcpy(ps1ram,saved,sizeof(saved));
}
