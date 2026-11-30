/* Test of the MATCHING st1a `Stg_actor_update` (src/ovl/st1a/text_8010C530.c; was func_8010D914).
 * DATA-OK: synthetic actor, private nine-entry R4 dispatch and callee effects.
 * Asm D914 copies motion/rotation before DA60, tests mode after that call,
 * stores the probe result before dispatch, compares unsigned animation bytes,
 * then ground -> follow-up -> conditional draw. Callees also change the live
 * dispatch index and comparison byte; all call snapshots are checked. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_actor_update(StgRec *);
extern u32 St1a_chase_actor_modes[];
#define REC 0x140000u
#define HANDLER 50000
#define CODE (PS1_KSEG0_BASE | 0x12340u)
static u8 expected[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static int sequence[7];
static unsigned calls, count, next_mode, animation, draw, table_index;
static s32 probe_result;
static unsigned callee_mode,after_motion_index;
static u8 after_motion_ad,compare_animation;
static void word(unsigned off,u32 v) { memcpy(expected+REC+off,&v,4); }
static void half(unsigned off,u16 v) { memcpy(expected+REC+off,&v,2); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0); }
static void event(int kind) { FT_CHECK(calls<count && kind==sequence[calls<count?calls:0]); calls++; }
static long long call(int kind,long long a,long long b,long long c) {
    event(kind);
    if(kind==FTG_3648C) FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC+0x348 && (u8 *)(intptr_t)b==ps1ram+REC && c==0);
    else if(kind==FTG_C8CC) FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && b==0x78 && c==0x200);
    else if(kind==FTG_22A8) FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && b==animation && c==0);
    else FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && b==0 && c==0);
    snapshot();
    if(kind==FTG_ST1A_DA60) {
        expected[REC+8]=next_mode; ps1ram[REC+8]=next_mode;
        if(callee_mode&1) {
            expected[REC+9]=after_motion_index;ps1ram[REC+9]=after_motion_index;
            expected[REC+0xAD]=after_motion_ad;ps1ram[REC+0xAD]=after_motion_ad;
        }
    }
    if(kind==FTG_3648C && (callee_mode&2)) {expected[REC+9]=table_index;ps1ram[REC+9]=table_index;}
    if(kind==FTG_ST1A_DD24) { expected[REC]=draw; ps1ram[REC]=draw; }
    return kind==FTG_3648C?probe_result:0;
}
static void handler(StgRec *rec,unsigned index) {
    event(HANDLER+index); FT_CHECK((u8 *)rec==ps1ram+REC && index==table_index);
    word(0x358,(u32)probe_result); snapshot();
    expected[REC+0xAC]=animation; ps1ram[REC+0xAC]=animation;
    if(callee_mode&2) {expected[REC+0xAD]=compare_animation;ps1ram[REC+0xAD]=compare_animation;}
}
static void h0(StgRec *r) { handler(r,0); }
static void h1(StgRec *r) { handler(r,1); }
static void h2(StgRec *r) { handler(r,2); }
static void h3(StgRec *r) { handler(r,3); }
static void h4(StgRec *r) { handler(r,4); }
static void h5(StgRec *r) { handler(r,5); }
static void h6(StgRec *r) { handler(r,6); }
static void h7(StgRec *r) { handler(r,7); }
static void h8(StgRec *r) { handler(r,8); }

/* St1a_chase_actor_modes has nine entries: its original ELF symbol is 0x24 bytes. */
static const Ps1FnEntry entries[]={{CODE+0,(void (*)(void))h0},{CODE+4,(void (*)(void))h1},{CODE+8,(void (*)(void))h2},{CODE+12,(void (*)(void))h3},{CODE+16,(void (*)(void))h4},{CODE+20,(void (*)(void))h5},{CODE+24,(void (*)(void))h6},{CODE+28,(void (*)(void))h7},{CODE+32,(void (*)(void))h8}};
static const char *const names[]={"h0","h1","h2","h3","h4","h5","h6","h7","h8"};
static const Ps1FnTable table={entries,names,9,NULL,0};
void functest_st1a_Stg_actor_update(void) {
    static const u8 modes[]={0,2,255}; static const u8 anims[]={0,1,128,255};
    static const u8 flags[]={0,1,2,4,8,16,32,64,128,255};
    static const u8 byte_copies[]={0,1,0x80,0xFF};
    static const u16 half_copies[]={0,1,0x7FFF,0x8000,0xFFFF};
    static const u32 word_copies[]={0,1,0x7FFFFFFF,1u<<31,~0u};
    unsigned m,n,old,new_anim,d,idx,i; unsigned taboff=(u8 *)St1a_chase_actor_modes-ps1ram;
    memcpy(saved,ps1ram,sizeof(saved)); ft_st1a_motion_wrap=1; ft_gen_hook=call; ft_st1a_wrap=1; pc_r4_install(&table);
    for(m=0;m<3;m++) for(n=0;n<3;n++) for(old=0;old<4;old++) for(new_anim=0;new_anim<4;new_anim++) for(d=0;d<sizeof(flags)/sizeof(flags[0]);d++) for(idx=0;idx<9;idx++) {
        u16 tint=0x4210;
        memcpy(expected,saved,sizeof(expected));
        for(i=0;i<sizeof(StgRec)+32;i++) expected[REC-16+i]=(u8)(i*37+m+n+old);
        for(i=0;i<9;i++) { u32 addr=CODE+i*4; memcpy(expected+taboff+i*4,&addr,4); }
        for(i=0;i<4;i++) {
            half(0x14+i*2,half_copies[(m+n+old+new_anim+idx+i)%5]);
            half(0x54+i*2,half_copies[(m+n+old+idx+d+i)%5]);
            word(0x1C+i*4,word_copies[(idx+d+i)%5]);
        }
        expected[REC+0x74]=byte_copies[(m+n+old+idx+d)%4];
        expected[REC+8]=modes[m]; expected[REC+9]=idx; expected[REC+0xAC]=anims[old];
        memcpy(ps1ram,expected,sizeof(expected));
        memcpy(expected+REC+0x2C,expected+REC+0x14,8); memcpy(expected+REC+0x34,expected+REC+0x1C,16);
        memcpy(expected+REC+0x5C,expected+REC+0x54,8); memcpy(expected+REC+0x15E,&tint,2);
        expected[REC+0xAD]=anims[old]; expected[REC+0x75]=expected[REC+0x74];
        next_mode=modes[n]; animation=anims[new_anim]; draw=flags[d];
        callee_mode=(m+n+old+new_anim+d+idx)%4;after_motion_index=(idx+1)%9;
        table_index=(idx+((callee_mode&1)?1:0)+((callee_mode&2)?2:0))%9;
        after_motion_ad=anims[(old+1)%4];
        compare_animation=(callee_mode&2)?anims[(new_anim+1)%4]:(callee_mode&1)?after_motion_ad:anims[old];
        probe_result=idx==0?0:idx==1?-1:0x12345678; calls=0; count=1; sequence[0]=FTG_ST1A_DA60;
        if(next_mode!=2) {
            sequence[count++]=FTG_3648C; sequence[count++]=HANDLER+table_index;
            sequence[count++]=animation==compare_animation?FTG_2488:FTG_22A8;
            sequence[count++]=FTG_ST1A_DDAC; sequence[count++]=FTG_ST1A_DD24;
            if(draw&2) sequence[count++]=FTG_C8CC;
        }
        st1a__Stg_actor_update((StgRec *)(ps1ram+REC)); FT_CHECK(calls==count); snapshot();
    }
    pc_r4_install(NULL); ft_st1a_wrap=0; ft_gen_hook=NULL; ft_st1a_motion_wrap=0; memcpy(ps1ram,saved,sizeof(saved));
}
