/* DATA-OK: synthetic table values and assembly-derived state transitions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__func_8010885C(StgRec *);
void st04__func_80102E34(StgRec *);
void st05__func_8010E0D8(StgRec *);
void st08__func_8010386C(StgRec *);
void st0b__func_80107F78(StgRec *);
extern u8 D_80116F60[], D_80116F70[][16], D_80116DAC[];
extern u8 D_8010C874[], D_8010C884[][16], D_8010C6C0[];
extern u8 D_80131220[], D_80131230[][16], D_8013106C[];
extern u8 D_801139AC[], D_801139BC[][16], D_801137F8[];
extern u8 D_8011B2A8[], D_8011B2B8[][16], D_8011B0F4[];
#define REC 0x140000u
#define SIZE 0x400u
/* Every call in order: rand (kind FTG_RAND) and the speed/walk/idle helpers (the real helper runs, its result is kept). */
typedef struct { int kind; long long a, b; } Call;
static Call log_[8];
static unsigned calls, rands;
static void note(int kind,long long a,long long b) { if(calls<8) { log_[calls].kind=kind; log_[calls].a=a; log_[calls].b=b; } calls++; }
static long long rng(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_RAND && a==0 && b==0 && c==0);
    note(FTG_RAND,0,0);
    return rands++ == 0 ? 0x123 : 0x207;
}
static long long helper(int kind,long long a,long long b,long long c) { note(kind,a,b); return c; }
s32 __real_st05__func_8010FCC8(s32);
static long long st05_idle(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_ST05_ANIM && b==0 && c==0);
    note(FTG_IDLE_IDLE,a,0);
    return __real_st05__func_8010FCC8((s32)a);
}
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
/* One family member: its own routine, selector table, row table and speed lookup (the st04 and st05 copies have
 * byte-identical asm, only the relocations differ). The asm's call order per action:
 * 0, f0D&8: rand, speed(rec,2), rand; 0 else: rand, speed(rec,1), walk(f02), rand; 1: rand, idle(f02), rand;
 * 2: rand, walk(f02), rand; 3: rand, rand. */
static void run_case(void (*fn)(StgRec *),u8 *sel_tab,u8 (*rows)[16],u8 *lookup) {
    u8 save[SIZE], expected[SIZE], save_sel, save_rows[48], save_lookup;
    unsigned sel,flag,nonzero,i,row,n; StgRec *r=(StgRec *)(ps1ram+REC); Call want[4];
    FtGenHook *oldidle=ft_hook_idle_choice, *oldanim=ft_hook_st05_countdown;
    memcpy(save,r,SIZE); save_sel=sel_tab[3]; memcpy(save_rows,rows,48); save_lookup=lookup[5]; /* PS1-layout: table bytes */
    for(i=0;i<48;i++) rows[i/16][i%16]=(u8)(i+0x31);
    lookup[5]=0x99; ft_gen_hook=rng; ft_hook_idle_choice=helper; ft_hook_st05_countdown=st05_idle; /* PS1-layout: table bytes */
    for(sel=0;sel<4;sel++) for(flag=0;flag<2;flag++) for(nonzero=0;nonzero<2;nonzero++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*11u+sel);
        expected[2]=5; expected[0xA]=0xfe; expected[0xD]=flag?8:0; w16(expected+0x35e,nonzero);
        /* PS1-layout: expected +0x56, sel_tab[3] */
        w16(expected+0x56,0x8765); memcpy(r,expected,SIZE); sel_tab[3]=sel; calls=rands=0; row=0;
        memset(want,0,sizeof(want)); n=0; want[n++].kind=FTG_RAND;
        if(sel==0) {
            expected[0xA]+=(nonzero?2:1); w16(expected+0x44,flag?0x140:0x99); expected[0xAC]=flag?2:1;
            want[n].kind=FTG_IDLE_SPEED; want[n].a=(long long)(intptr_t)r; want[n++].b=flag?2:1;
            if(!flag) { want[n].kind=FTG_IDLE_WALK; want[n++].a=5; }
        }
        else if(sel==1) { expected[0xAC]=0; expected[0xA]+=3; row=1; want[n].kind=FTG_IDLE_IDLE; want[n++].a=5; }
        else if(sel==2) { expected[0xAC]=1; expected[0xA]+=4; w16(expected+0x364,(0x8765+0x800)&0xfff); row=2; want[n].kind=FTG_IDLE_WALK; want[n++].a=5; }
        want[n++].kind=FTG_RAND;
        w16(expected+0x350,rows[row][7]); fn(r);
        FT_CHECK(rands==2); FT_CHECK(calls==n);
        for(i=0;i<n && i<calls;i++) FT_CHECK(log_[i].kind==want[i].kind && log_[i].a==want[i].a && log_[i].b==want[i].b);
        FT_CHECK(memcmp(r,expected,SIZE)==0);
    }
    /* PS1-layout: restore sel_tab[3], lookup[5] and the record */
    ft_gen_hook=NULL; ft_hook_idle_choice=oldidle; ft_hook_st05_countdown=oldanim; sel_tab[3]=save_sel; memcpy(rows,save_rows,48); lookup[5]=save_lookup; memcpy(r,save,SIZE);
}
void functest_st03_func_8010885C(void) {
    run_case(st03__func_8010885C,D_80116F60,D_80116F70,D_80116DAC);
    run_case(st04__func_80102E34,D_8010C874,D_8010C884,D_8010C6C0);
    run_case(st05__func_8010E0D8,D_80131220,D_80131230,D_8013106C);
}
void functest_st08_func_8010386C(void) {
    run_case(st08__func_8010386C,D_801139AC,D_801139BC,D_801137F8);
}
void functest_st0b_func_80107F78(void) {
    run_case(st0b__func_80107F78,D_8011B2A8,D_8011B2B8,D_8011B0F4);
}
