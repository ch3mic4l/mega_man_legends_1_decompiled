/* DATA-OK: synthetic PS1-layout records. Shared snapshot/recording machinery
 * for the st17 pool B fixtures; each source file supplies its asm model. */
#ifndef ST17_FTCOV1O_H
#define ST17_FTCOV1O_H
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
#define O_REC 0x1D0000u
#define O_SIZE 0x600
#define O_MOVE 99001
#define O_POSE 99002
static u8 o_expected[O_SIZE], o_initial[O_SIZE];
static struct { int kind; long long a,b,c; u8 snapshot[O_SIZE]; } o_calls[12];
static unsigned o_count, o_seen;
static int o_effects;
static unsigned o_motion_tail;
static inline u8 *o_rec(void) { return ps1ram + O_REC; }
/* PS1-layout: byte operations model the asm's sb/sh/sw without native views. */
static inline unsigned o_h(const u8 *p, unsigned off) { return p[off] | (unsigned)p[off+1] << 8; }
static inline void o_sh(u8 *p, unsigned off, unsigned v) { p[off]=v; p[off+1]=v>>8; }
static inline void o_sw(u8 *p, unsigned off, unsigned v) { o_sh(p,off,v); o_sh(p,off+2,v>>16); }
static inline void o_addh(unsigned off, int v) { o_sh(o_expected,off,o_h(o_expected,off)+v); }
static inline long long o_ptr(void *p) { return (intptr_t)p; }
static inline void o_effect(u8 *p, int kind) {
    if (!o_effects) return;
    if (kind==FTG_F9EC || kind==FTG_F9C4) {
        /* The asm increments a fresh lbu +8 after these opaque calls. */
        p[8]+=0x40;
        o_sh(p,0x14,0x8123); o_sh(p,0x16,0xFF91); o_sh(p,0x18,0x2234);
    }
    if (kind==FTG_22A8) { p[8]+=0x40; p[0xAC]=0xE7; }
    /* F10 reloads AC/AD and then +8 after motion: unequal, equal/state 4,
     * and equal/changed-state tails use values distinct from entry AC/AD. */
    if (kind==O_MOVE && o_motion_tail) {
        p[0xAC]=0x31; p[0xAD]=o_motion_tail==1?0x32:0x31;
        p[8]=o_motion_tail==2?4:0x44;
    }
    if (kind==FTG_ST17_ROW) p[8]=0xFE;
}
static inline void o_emit(int kind,long long a,long long b,long long c) {
    FT_CHECK(o_count<12);
    if (o_count>=12) return;
    o_calls[o_count].kind=kind; o_calls[o_count].a=a; o_calls[o_count].b=b; o_calls[o_count].c=c;
    memcpy(o_calls[o_count++].snapshot,o_expected,O_SIZE);
    o_effect(o_expected,kind);
}
static inline long long o_hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(o_seen<o_count);
    if (o_seen>=o_count) return 0;
    unsigned i=o_seen++;
    FT_CHECK(kind==o_calls[i].kind);
    FT_CHECK(a==o_calls[i].a && b==o_calls[i].b && c==o_calls[i].c);
    FT_CHECK(memcmp(o_rec(),o_calls[i].snapshot,O_SIZE)==0);
    o_effect(o_rec(),kind);
    return 0;
}
static inline void o_move(u8 *p,s32 x,s32 y,s32 z) {
    o_hook(O_MOVE,o_ptr(p),x,((unsigned long long)(u32)y)|((unsigned long long)(u32)z<<32));
}
static inline void o_pose(u8 *p) { o_hook(O_POSE,o_ptr(p),0,0); }
static inline void o_call(int kind,long long b,long long c) { o_emit(kind,o_ptr(o_rec()),b,c); }
static inline void o_motion_call(void) {
    o_call(O_MOVE,(s16)o_h(o_expected,0x44),(unsigned long long)(u32)(s32)(s16)o_h(o_expected,0x48)<<32);
}
static inline void o_copy(void) {
    memcpy(o_expected+0x2C,o_expected+0x14,8);
    memcpy(o_expected+0x34,o_expected+0x1C,16);
    memcpy(o_expected+0x5C,o_expected+0x54,8);
}
static inline void o_scale(unsigned scale) {
    o_sw(o_expected,0x158,scale|(scale<<16));
    o_sw(o_expected,0x15C,scale|(0x4210u<<16)); o_sw(o_expected,0x78,0);
}
static inline void o_begin(unsigned state,int effects) {
    for(unsigned i=0;i<O_SIZE;i++) o_expected[i]=(u8)(i*37+91);
    o_expected[0]=0x95; /* Both init flag bits start clear; preserve other bits. */
    o_expected[8]=state; o_expected[0xAC]=0x91; o_expected[0xAD]=0x91;
    o_sh(o_expected,0x14,0x7FFB); o_sh(o_expected,0x16,0xFFED); o_sh(o_expected,0x18,0x2345);
    o_count=o_seen=0; o_effects=effects; o_motion_tail=0;
    memset(o_rec()-16,0xA6,O_SIZE+32);
}
static inline void o_start(void) {
    memcpy(o_initial,o_expected,O_SIZE); memcpy(o_rec(),o_initial,O_SIZE);
    ft_st17_ftcov1o_wrap=1;
    ft_gen_hook=o_hook; ft_hook_st06_Stg_step_actor_motion_snapshot=o_hook;
    ft_hook_Actor_move_by_heading=o_move; ft_hook_Actor_pose_build_yxz=o_pose;
}
static inline void o_finish(void) {
    FT_CHECK(o_seen==o_count); FT_CHECK(memcmp(o_rec(),o_expected,O_SIZE)==0);
    for(unsigned i=0;i<16;i++) { FT_CHECK(o_rec()[-16+(int)i]==0xA6); FT_CHECK(o_rec()[O_SIZE+i]==0xA6); }
    ft_gen_hook=NULL; ft_hook_st06_Stg_step_actor_motion_snapshot=NULL;
    ft_hook_Actor_move_by_heading=NULL; ft_hook_Actor_pose_build_yxz=NULL;
    ft_st17_ftcov1o_wrap=0;
}
#endif
