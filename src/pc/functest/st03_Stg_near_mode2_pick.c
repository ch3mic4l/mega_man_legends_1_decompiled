/* DATA-OK: synthetic table values and assembly-derived state transitions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__Stg_near_mode2_pick(StgRec *);
void st04__Stg_near_mode2_pick(StgRec *);
void st05__Stg_near_mode2_pick(StgRec *);
void st08__Stg_near_mode2_pick(StgRec *);
void st0b__Stg_near_mode2_pick(StgRec *);
void st19__Stg_near_mode2_pick(StgRec *);
void st06__Stg_near_mode2_pick(StgRec *);
void st0c__Stg_near_mode2_pick(StgRec *);
void st1a__Stg_near_mode2_pick(StgRec *);
void st1b__Stg_near_mode2_pick(StgRec *);
extern u8 St03_near_mode2_action_choices[], St03_near_mode2_delays[][16], St03_near_walk_speeds[];
extern u8 St04_near_mode2_action_choices[], St04_near_mode2_delays[][16], St04_near_walk_speeds[];
extern u8 St05_near_mode2_action_choices[], St05_near_mode2_delays[][16], St05_near_walk_speeds[];
extern u8 St08_near_mode2_action_choices[], St08_near_mode2_delays[][16], St08_near_walk_speeds[];
extern u8 St0b_near_mode2_action_choices[], St0b_near_mode2_delays[][16], St0b_near_walk_speeds[];
extern u8 D_801178CC[], D_801178DC[][16], St19_near_walk_speeds[];
extern u8 St06_near_mode2_action_choices[], St06_near_mode2_delays[][16], St06_near_walk_speeds[];
extern u8 St0c_near_mode2_action_choices[], St0c_near_mode2_delays[][16], St0c_near_walk_speeds[];
extern u8 St1a_near_mode2_action_choices[], St1a_near_mode2_delays[][16], St1a_near_walk_speeds[];
extern u8 Flutter_near_mode2_action_choices[], Flutter_near_mode2_delays[][16], St1b_near_walk_speeds[];
#define REC 0x140000u
#define SIZE 0x400u
/* Two call logs. log_: every call in order, rand (kind FTG_RAND) and the speed/walk/idle helpers of the copies that run
 * their helpers for real (their result is kept). ev: the st19 run, rand (which 0) and its three helper doubles
 * (which = their low address halfword). */
typedef struct { int kind; long long a, b; } Call;
static Call log_[8];
static unsigned calls, rands, nev;
static struct { s32 which; StgRec *rec; s32 arg; } ev[8];
static void note(int kind,long long a,long long b) { if(calls<8) { log_[calls].kind=kind; log_[calls].a=a; log_[calls].b=b; } calls++; }
static void log_ev(s32 which,StgRec *rec,s32 arg) { if(nev<8) { ev[nev].which=which; ev[nev].rec=rec; ev[nev].arg=arg; } nev++; }
static long long rng(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_RAND && a==0 && b==0 && c==0);
    note(FTG_RAND,0,0); log_ev(0,NULL,0);
    return rands++ == 0 ? 0x123 : 0x207;
}
static long long idle_helper(int kind,long long a,long long b,long long c) { note(kind,a,b); return c; }
s32 __real_st05__Stg_near_stand_anim(s32);
static long long st05_idle(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_ST05_ANIM && b==0 && c==0);
    note(FTG_IDLE_IDLE,a,0);
    return __real_st05__Stg_near_stand_anim((s32)a);
}
/* st19 helper doubles: 378C returns 0x500 + mode, 374C 0x14C (the byte store keeps 0x4C), 373C 0x13C. */
static s32 st19_helper(s32 which,StgRec *rec,s32 arg) {
    log_ev(which,rec,arg);
    return which==0x378C ? 0x500+arg : which==0x374C ? 0x14C : 0x13C;
}
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
/* One family member: its own routine, selector table, row table and speed lookup (the st04, st05, st06, st08, st0b, st0c, st19, st1a
 * and st1b copies have byte-identical asm, only the relocations differ). The asm's call order per action:
 * 0, f0D&8: rand, speed(rec,2), rand; 0 else: rand, speed(rec,1), walk(f02), rand; 1: rand, idle(f02), rand;
 * 2: rand, walk(f02), rand; 3: rand, rand. Unlogged copies run their helpers for real and log_ records the sequence
 * (st05 records its Stg_near_stand_anim selector as the idle call). `logged` (st19)
 * swaps in the st19_helper doubles instead (speed = 378C, walk = 374C, idle = 373C): ev records that sequence and
 * log_ only the two rands. run_case restores every hook it installs (generator, idle choice, st05 countdown, st19
 * helper) to the caller's value, never to NULL; run_kept holds sentinels in all four around a run and fails if one
 * comes back changed. */
static void run_case(void (*fn)(StgRec *),u8 *sel_tab,u8 (*rows)[16],u8 *lookup,int logged) {
    u8 save[SIZE], expected[SIZE], save_sel, save_rows[48], save_lookup;
    unsigned sel,flag,nonzero,i,row,n,m; StgRec *r=(StgRec *)(ps1ram+REC); Call want[4];
    struct { s32 which; StgRec *rec; s32 arg; } want_ev[8];
    FtGenHook *old_gen=ft_gen_hook, *old_idle=ft_hook_idle_choice, *old_anim=ft_hook_st05_countdown;
    FtSt19Helper *old_helper=ft_hook_st19_helper;
    memcpy(save,r,SIZE); save_sel=sel_tab[3]; memcpy(save_rows,rows,48); save_lookup=lookup[5]; /* PS1-layout: table bytes */
    for(i=0;i<48;i++) rows[i/16][i%16]=(u8)(i+0x31);
    lookup[5]=0x99; ft_gen_hook=rng; ft_hook_idle_choice=idle_helper; ft_hook_st05_countdown=st05_idle; /* PS1-layout: table bytes */
    if(logged) ft_hook_st19_helper=st19_helper;
    for(sel=0;sel<4;sel++) for(flag=0;flag<2;flag++) for(nonzero=0;nonzero<2;nonzero++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*11u+sel);
        expected[2]=5; expected[0xA]=0xfe; expected[0xD]=flag?8:0; w16(expected+0x35e,nonzero);
        /* PS1-layout: expected +0x56, sel_tab[3] */
        w16(expected+0x56,0x8765); memcpy(r,expected,SIZE); sel_tab[3]=sel; calls=rands=nev=0; row=0;
        memset(want,0,sizeof(want)); n=0; want[n++].kind=FTG_RAND;
        memset(want_ev,0,sizeof(want_ev)); m=0; want_ev[m++].which=0;
        if(sel==0) {
            expected[0xA]+=(nonzero?2:1);
            if(logged) {
                want_ev[m].which=0x378C; want_ev[m].rec=r; want_ev[m++].arg=flag?2:1;
                if(!flag) { want_ev[m].which=0x374C; want_ev[m++].arg=5; }
                w16(expected+0x44,flag?0x502:0x501); expected[0xAC]=flag?2:0x4C;
            } else {
                w16(expected+0x44,flag?0x140:0x99); expected[0xAC]=flag?2:1;
                want[n].kind=FTG_IDLE_SPEED; want[n].a=(long long)(intptr_t)r; want[n++].b=flag?2:1;
                if(!flag) { want[n].kind=FTG_IDLE_WALK; want[n++].a=5; }
            }
        }
        else if(sel==1) {
            expected[0xAC]=logged?0x3C:0; expected[0xA]+=3; row=1;
            if(logged) { want_ev[m].which=0x373C; want_ev[m++].arg=5; } else { want[n].kind=FTG_IDLE_IDLE; want[n++].a=5; }
        }
        else if(sel==2) {
            expected[0xAC]=logged?0x4C:1; expected[0xA]+=4; w16(expected+0x364,(0x8765+0x800)&0xfff); row=2;
            if(logged) { want_ev[m].which=0x374C; want_ev[m++].arg=5; } else { want[n].kind=FTG_IDLE_WALK; want[n++].a=5; }
        }
        want[n++].kind=FTG_RAND; want_ev[m++].which=0;
        w16(expected+0x350,rows[row][7]); fn(r);
        FT_CHECK(rands==2); FT_CHECK(calls==n); FT_CHECK(memcmp(r,expected,SIZE)==0);
        for(i=0;i<n && i<calls;i++) FT_CHECK(log_[i].kind==want[i].kind && log_[i].a==want[i].a && log_[i].b==want[i].b);
        if(logged) {
            FT_CHECK(nev==m);
            for(i=0;i<m && i<nev;i++) FT_CHECK(ev[i].which==want_ev[i].which && ev[i].rec==want_ev[i].rec && ev[i].arg==want_ev[i].arg);
        }
    }
    /* PS1-layout: restore sel_tab[3], lookup[5] and the record */
    ft_gen_hook=old_gen; ft_hook_idle_choice=old_idle; ft_hook_st05_countdown=old_anim; ft_hook_st19_helper=old_helper;
    sel_tab[3]=save_sel; memcpy(rows,save_rows,48); lookup[5]=save_lookup; memcpy(r,save,SIZE);
}
/* Sentinel hooks: installed around each run so a run that drops the caller's hooks fails; never called. */
static long long gen_sentinel(int kind,long long a,long long b,long long c) { (void)kind;(void)a;(void)b;(void)c; FT_CHECK(0); return 0; }
static s32 helper_sentinel(s32 which,StgRec *rec,s32 arg) { (void)which;(void)rec;(void)arg; FT_CHECK(0); return 0; }
static void run_kept(void (*fn)(StgRec *),u8 *sel_tab,u8 (*rows)[16],u8 *lookup,int logged) {
    FtGenHook *old_gen=ft_gen_hook, *old_idle=ft_hook_idle_choice, *old_anim=ft_hook_st05_countdown;
    FtSt19Helper *old_helper=ft_hook_st19_helper;
    ft_gen_hook=gen_sentinel; ft_hook_idle_choice=gen_sentinel; ft_hook_st05_countdown=gen_sentinel; ft_hook_st19_helper=helper_sentinel;
    run_case(fn,sel_tab,rows,lookup,logged);
    FT_CHECK(ft_gen_hook==gen_sentinel && ft_hook_idle_choice==gen_sentinel && ft_hook_st05_countdown==gen_sentinel
             && ft_hook_st19_helper==helper_sentinel); /* every hook restored, not cleared */
    ft_gen_hook=old_gen; ft_hook_idle_choice=old_idle; ft_hook_st05_countdown=old_anim; ft_hook_st19_helper=old_helper;
}
/* One registry row per copy (the census credits a copy by its row: a function pointer passed through run_kept is no credit). */
void functest_st03_Stg_near_mode2_pick(void) {
    run_kept(st03__Stg_near_mode2_pick,St03_near_mode2_action_choices,St03_near_mode2_delays,St03_near_walk_speeds,0);
}
void functest_st04_Stg_near_mode2_pick(void) {
    run_kept(st04__Stg_near_mode2_pick,St04_near_mode2_action_choices,St04_near_mode2_delays,St04_near_walk_speeds,0);
}
void functest_st05_Stg_near_mode2_pick(void) {
    run_kept(st05__Stg_near_mode2_pick,St05_near_mode2_action_choices,St05_near_mode2_delays,St05_near_walk_speeds,0);
}
void functest_st06_Stg_near_mode2_pick(void) {
    run_kept(st06__Stg_near_mode2_pick,St06_near_mode2_action_choices,St06_near_mode2_delays,St06_near_walk_speeds,0);
}
void functest_st0c_Stg_near_mode2_pick(void) {
    run_kept(st0c__Stg_near_mode2_pick,St0c_near_mode2_action_choices,St0c_near_mode2_delays,St0c_near_walk_speeds,0);
}
void functest_st19_Stg_near_mode2_pick(void) {
    run_kept(st19__Stg_near_mode2_pick,D_801178CC,D_801178DC,St19_near_walk_speeds,1);
}
void functest_st1a_Stg_near_mode2_pick(void) {
    run_kept(st1a__Stg_near_mode2_pick,St1a_near_mode2_action_choices,St1a_near_mode2_delays,St1a_near_walk_speeds,0);
}
void functest_st1b_Stg_near_mode2_pick(void) {
    run_kept(st1b__Stg_near_mode2_pick,Flutter_near_mode2_action_choices,Flutter_near_mode2_delays,St1b_near_walk_speeds,0);
}
void functest_st08_Stg_near_mode2_pick(void) {
    run_kept(st08__Stg_near_mode2_pick,St08_near_mode2_action_choices,St08_near_mode2_delays,St08_near_walk_speeds,0);
}
void functest_st0b_Stg_near_mode2_pick(void) {
    run_kept(st0b__Stg_near_mode2_pick,St0b_near_mode2_action_choices,St0b_near_mode2_delays,St0b_near_walk_speeds,0);
}
