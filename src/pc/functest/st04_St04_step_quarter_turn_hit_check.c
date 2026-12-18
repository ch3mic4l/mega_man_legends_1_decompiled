/* DATA-OK: invented records. Oracle from 724 B MIPS at 80106F90:
 * state zero rounds heading and seeds 39; signed countdown expiry turns
 * by 400, seeds ((lhu(34A)&3)+1)<<5 and falls through to move/hit calls.
 * Hit overrides expiry, then state three undoes the turn. Halfword stores
 * wrap. Callee writes test reloads; compare call snapshots and all bytes. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st04__St04_step_quarter_turn_hit_check(StgRec *);
static StgRec rec;
static u8 want[sizeof(rec)], at_move[sizeof(rec)], at_hit[sizeof(rec)];
static unsigned calls, mask, hook_timer, flip, expected_calls;
static unsigned h(unsigned o){u16 v;memcpy(&v,want+o,2);return v;}
static void w(unsigned o,unsigned v){u16 x=v;memcpy(want+o,&x,2);}
static int dec(void){w(0x34C,h(0x34C)-1);return h(0x34C)&0x8000;}
static void move(u8 *p,s32 a,s32 b,s32 c){
    u16 v=hook_timer;
    FT_CHECK(p==(u8 *)&rec&&a==(s16)h(0x44)&&b==0&&c==0&&calls==0);
    FT_CHECK(memcmp(p,at_move,sizeof(rec))==0);memcpy(p+0x34C,&v,2);++calls; /* PS1-layout: timer halfword at +0x34C. */
}
static long long hit(int k,long long a,long long b,long long c){
    u16 v;
    (void)b;(void)c;
    FT_CHECK(k==FTG_B414&&(void *)(intptr_t)a==&rec&&calls==1);
    FT_CHECK(memcmp(&rec,at_hit,sizeof(rec))==0);
    memcpy(&v,(u8 *)&rec+0x348,2);v^=flip;memcpy((u8 *)&rec+0x348,&v,2);++calls;return mask;
}
static void model(void){
    unsigned state=want[0xA],flags=h(0x348);
    expected_calls=0;
    if(state>3)return;
    if(state==0){want[0xA]=1;w(0x56,(h(0x56)+0x10)&0xF00);want[0xAC]=flags&0x40?0x12:0x13;w(0x34C,39);w(0x350,0);state=1;}
    if(state==1){
        if(!dec()){w(0x386,h(0x386)+(flags&0x40?-11:11));return;}
        w(0x56,(h(0x56)+(flags&0x40?0x400:-0x400))&0xFFF);w(0x386,flags&0x40?0xE53:0x1AD);
        want[0xA]=2;want[0xAC]=0x14;w(0x44,38);w(0x34E,((h(0x34A)&3)+1)<<5);w(0x34C,h(0x34E));state=2;
    }
    if(state==2){
        expected_calls=2;memcpy(at_move,want,sizeof(rec));w(0x34C,hook_timer);memcpy(at_hit,want,sizeof(rec));
        flags^=flip;w(0x348,flags);
        if(dec()){want[0xA]=3;want[0xAC]=flags&0x40?0x13:0x12;w(0x384,0);w(0x34C,39);}
        if(mask&0xF00){want[0xA]=3;want[0xAC]=flags&0x40?0x13:0x12;w(0x384,flags&0x40?1:2);w(0x34C,39);}
        return;
    }
    if(dec()){want[0xAC]=0;w(0x56,(h(0x56)+(flags&0x40?-0x400:0x400))&0xFFF);w(0x386,0);w(0x348,flags|1);}
    else w(0x386,h(0x386)+(flags&0x40?11:-11));
}
void functest_st04_St04_step_quarter_turn_hit_check(void){
    static const u16 timers[]={0,1,2,39,0x7FFF,0x8000,0x8001,0xFFFF};
    static const u16 angles[]={0,0xFFF,0x7FFF,0x8000,0xFFF5,0xFFFF};
    FtMove *old_move=ft_hook_Actor_move_by_heading;FtGenHook *old_gen=ft_gen_hook;
    unsigned s,t,k,i;
    ft_hook_Actor_move_by_heading=move;ft_gen_hook=hit;
    for(s=0;s<5;++s)for(t=0;t<8;++t)for(k=0;k<256;++k){
        for(i=0;i<sizeof(rec);++i)((u8 *)&rec)[i]=(u8)(i*19+k*7+t);
        rec.state=s;rec.sub.flags=k;rec.sub.f2=k;rec.sub.cnt=255-k;rec.sub.f4=timers[t];
        rec.f56=angles[k%6];
        memcpy(want,&rec,sizeof(rec));w(0x386,angles[(k+1)%6]);memcpy(&rec,want,sizeof(rec));
        mask=(k&3)==0?0:((k&3)==1?0x100:((k&3)==2?0xF00:0xFF));
        hook_timer=timers[(t+1)%8];flip=k&8?0x40:0;calls=0;
        model();st04__St04_step_quarter_turn_hit_check(&rec);
        FT_CHECK(calls==expected_calls);FT_CHECK(memcmp(&rec,want,sizeof(rec))==0);
    }
    ft_hook_Actor_move_by_heading=old_move;ft_gen_hook=old_gen;
    FT_CHECK(ft_hook_Actor_move_by_heading==old_move&&ft_gen_hook==old_gen);
}
