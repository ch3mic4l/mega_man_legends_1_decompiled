/* DATA-OK: synthetic scene records, camera words and callback responses. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
void st0d__Stg_camera_scene_step(void *, void *);
#define REC 0x1d0000u
#define PLAYER 0xb51b0u
#define ENTRY 0x1c0000u
#define NONE 0x7fffffffu
static s32 turns[2], bearing_result;
static int turn_count, busy_count, flag_count, hold_count, restore_count, free_count;
static int message_count, set_flag_count, fade_count, busy_result, flag_result;
static s16 expected_base, expected_limit;
static void put16(void *p,u16 v) { memcpy(p,&v,2); }
static void put32(void *p,u32 v) { memcpy(p,&v,4); }
static s32 sign16(u32 v) { return (v&0x8000)?(s32)(v&0xffff)-65536:(s32)(v&0xffff); }
static s32 turn_hook(SVECTOR *a,SVECTOR *b,s16 base,s32 limit) {
    FT_CHECK(memcmp(a,ps1ram+REC+0x14,8)==0 && memcmp(b,ps1ram+PLAYER+0x14,8)==0);
    FT_CHECK(base==expected_base && limit==expected_limit && turn_count<2);
    return turns[turn_count++];
}
static s32 bearing_hook(SVECTOR *a,SVECTOR *b) {
    FT_CHECK(memcmp(a,ps1ram+PLAYER+0x14,8)==0 && memcmp(b,ps1ram+REC+0x14,8)==0);
    return bearing_result;
}
static u32 busy_hook(void) { busy_count++; return busy_result; }
static s32 flag_hook(u32 n) { FT_CHECK(n==0x4321); flag_count++; return flag_result; }
static void hold_hook(s32 *v,s32 distance,s32 yaw,s32 pitch) {
    hold_count++; FT_CHECK(v[0]==-123 && v[1]==456-32 && v[2]==-789);
    FT_CHECK(distance==0x100 && (u32)yaw==(u32)bearing_result+0x800u);
    FT_CHECK(pitch==-2026); /* v[3] is original stack residue and is deliberately not checked. */
}
static void restore_hook(void) { restore_count++; }
static void free_hook(u8 *r) { FT_CHECK(r==ps1ram+REC); free_count++; }
static long long generic(int kind,long long a,long long b,long long c) {
    (void)c;
    if(kind==FTG_53A08) { FT_CHECK(a==0 && b==0x3456); message_count++; return 0; }
    if(kind==FTG_DA8C) { FT_CHECK(a==0x5678); set_flag_count++; return 0; }
    if(kind==FTG_17C30) { FT_CHECK(a==10); fade_count++; return 0; }
    FT_CHECK(0); return 0;
}
void functest_st0d_Stg_camera_scene_step(void) {
    static const s32 responses[]={-32768,-9,-1,0,1,0x10000,INT_MIN,INT_MAX};
    u8 *saved=malloc(PS1_RAM_SIZE);
    unsigned state,mode,bits,t;
    FT_CHECK(saved!=NULL); if(!saved) return;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(state=0;state<8;state++) for(mode=0;mode<5;mode++) for(bits=0;bits<64;bits++) for(t=0;t<8;t++) {
        StgRec *r=(StgRec *)(ps1ram+REC); PL_WORK *p=(PL_WORK *)(ps1ram+PLAYER);
        u8 expected[sizeof *r], player[sizeof *p], camera[20];
        u32 args[]={bits&1?NONE:0x3456,bits&2?NONE:0x5678,bits&4?NONE:0x4321,bits&8?1:7,bits&16?NONE:PS1_KSEG0_BASE+ENTRY};
        int et=0,eb=0,ef=0,eh=0,er=0,ed=0,em=0,es=0,ea=0;
        int attached=(bits&32)!=0, wait=(bits&32)!=0;
        s32 low, second;
        memset(r,0x39,sizeof *r); memset(p,0xa6,sizeof *p); memset(ps1ram+0xc3560,0x59,20);
        r->f09=state; r->f0E=mode==4?0xff:mode; r->f56=-17; r->f64=-123;
        r->pos=(StgPos){-19,20,21,22}; p->pos=(StgPos){23,-24,25,26};
        r->f180[0]=(SVECTOR){-123,456,-789,9}; p->f184=attached?PS1_KSEG0_BASE+REC:0;
        memcpy((u8 *)r+0x348,args,sizeof args); /* PS1-layout: actual caller's argument group */
        put16(ps1ram+ENTRY,0x8123); put16(ps1ram+ENTRY+2,0x4567); put16(ps1ram+ENTRY+4,0xfedc);
        put16(ps1ram+ENTRY+6,0x9876); ps1ram[ENTRY+8]=0xfe; ps1ram[ENTRY+9]=0x91; ps1ram[ENTRY+10]=0x27;
        put32(ps1ram+0x98a58,wait?0x08000000u:0); put16(ps1ram+0x98a72,wait?1:0);
        put32(ps1ram+0xa396c,(u32)-2026);
        busy_result=(bits>>4)&1; flag_result=(bits>>3)&1;
        turns[0]=responses[t]; turns[1]=responses[(t+3)%8]; bearing_result=responses[(t+5)%8];
        expected_base=r->f56; expected_limit=state==0?0x800:r->f64;
        memcpy(expected,r,sizeof expected); memcpy(player,p,sizeof player); memcpy(camera,ps1ram+0xc3560,20);
        /* Model the assembly's state transitions using byte offsets and call counts.
         * The low-halfword branch result and the full-width angle sum are separate. */
        if(state==0 && attached) {
            et=2; low=sign16((u32)turns[0]); second=sign16((u32)turns[1]);
            put16(expected+0x64,low<0?(0u-(u32)second)/8:(u32)(second>=0?second/8:-((-second+7)/8)));
            put32(player+0x184,0); player[0]&=0xfd; player[0xbd]|=0x80; eh=1; expected[9]=1;
        }
        if(state==1) {
            et=1; put16(expected+0x56,((u32)-17+(u32)turns[0])%4096);
            if(sign16((u32)turns[0])==0) { eb=1; if(!busy_result) { expected[9]=2; if(args[0]!=NONE) { em=1; expected[0xac]=8; } } }
        }
        if(state==2 && !(args[0]!=NONE && wait)) {
            if(mode==0) { er=1; expected[9]=4; }
            if(mode==1) { ea=1; expected[9]=3; }
            if(mode==2) {
                ef=args[2]!=NONE;
                if(args[2]!=NONE && flag_result) { ea=1; expected[9]=3; }
                else { if(args[2]!=NONE) put32(expected+0x354,0); er=1; expected[9]=4; }
            }
        }
        if(state==3 && !wait) { er=1; expected[9]=4; }
        if(state==4) { eb=1; if(!busy_result) { player[0xbd]&=0x7f; player[0]|=2; expected[9]=5; } }
        if(state==5) {
            if(args[1]!=NONE) { ef=args[2]!=NONE; es=args[2]==NONE || flag_result; }
            if(args[3]!=1) { put32(expected+0x354,1); expected[9]=0; }
            else { ed=1; if(args[4]!=NONE) {
                memcpy(camera,ps1ram+ENTRY,6); memcpy(camera+10,ps1ram+ENTRY+6,2);
                camera[12]=0xfe; camera[13]=0; camera[14]=0x91; camera[15]=0x27; camera[16]=2; camera[17]=0xff;
            } }
        }
        turn_count=busy_count=flag_count=hold_count=restore_count=free_count=message_count=set_flag_count=fade_count=0;
        ft_hook_Bearing_step_yaw=turn_hook; ft_hook_Bearing_between_svec=bearing_hook; ft_hook_Camera_is_blending=busy_hook;
        ft_hook_Sce_flag_test=flag_hook; ft_hook_camera_hold=hold_hook; ft_hook_camera_end_restore=restore_hook;
        ft_hook_Pool_defer_class20_free=free_hook; ft_gen_hook=generic;
        st0d__Stg_camera_scene_step(r,(u8 *)r+0x348); /* PS1-layout */
        ft_hook_Bearing_step_yaw=NULL; ft_hook_Bearing_between_svec=NULL; ft_hook_Camera_is_blending=NULL;
        ft_hook_Sce_flag_test=NULL; ft_hook_camera_hold=NULL; ft_hook_camera_end_restore=NULL;
        ft_hook_Pool_defer_class20_free=NULL; ft_gen_hook=NULL;
        FT_CHECK(turn_count==et && busy_count==eb && flag_count==ef && hold_count==eh && restore_count==er);
        FT_CHECK(free_count==ed && message_count==em && set_flag_count==es && fade_count==ea);
        FT_CHECK(memcmp(expected,r,sizeof expected)==0 && memcmp(player,p,sizeof player)==0);
        FT_CHECK(memcmp(camera,ps1ram+0xc3560,20)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
