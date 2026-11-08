/* DATA-OK: synthetic table values and assembly-derived state transitions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st03__func_8010885C(StgRec *);
void st04__func_80102E34(StgRec *);
void st05__func_8010E0D8(StgRec *);
void st19__func_80101B4C(StgRec *);
extern u8 D_80116F60[], D_80116F70[][16], D_80116DAC[];
extern u8 D_8010C874[], D_8010C884[][16], D_8010C6C0[];
extern u8 D_80131220[], D_80131230[][16], D_8013106C[];
extern u8 D_801178CC[], D_801178DC[][16], D_80117718[];
#define REC 0x140000u
#define SIZE 0x400u
static unsigned calls, nev;
/* Call log of the st19 run: rand (which 0) and the three helpers (which = their low address halfword). */
static struct { s32 which; StgRec *rec; s32 arg; } ev[8];
static void log_ev(s32 which,StgRec *rec,s32 arg) { if(nev<8) { ev[nev].which=which; ev[nev].rec=rec; ev[nev].arg=arg; } nev++; }
static long long rng(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_RAND && a==0 && b==0 && c==0);
    log_ev(0,NULL,0);
    return calls++ == 0 ? 0x123 : 0x207;
}
/* st19 helper doubles: 378C returns 0x500 + mode, 374C 0x14C (the byte store keeps 0x4C), 373C 0x13C. */
static s32 helper(s32 which,StgRec *rec,s32 arg) {
    log_ev(which,rec,arg);
    return which==0x378C ? 0x500+arg : which==0x374C ? 0x14C : 0x13C;
}
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
/* One family member: its own routine, selector table, row table and speed lookup (the st04, st05 and st19 copies have
 * byte-identical asm, only the relocations differ). `logged` (st19) replaces the helpers with the logging doubles and checks
 * the asm's call sequence: rand; then case 0 with f0D bit 3 set 378C(rec, 2), clear 378C(rec, 1) then 374C(f02); case 1
 * 373C(f02); case 2 374C(f02); then rand for the countdown row. The other copies run their own helpers for real. */
static void run_case(void (*fn)(StgRec *),u8 *sel_tab,u8 (*rows)[16],u8 *lookup,int logged) {
    u8 save[SIZE], expected[SIZE], save_sel, save_rows[48], save_lookup;
    unsigned sel,flag,nonzero,i,row,n; StgRec *r=(StgRec *)(ps1ram+REC);
    struct { s32 which; StgRec *rec; s32 arg; } want[8];
    FtGenHook *old_gen=ft_gen_hook; FtSt19Helper *old_helper=ft_hook_st19_helper;
    memcpy(save,r,SIZE); save_sel=sel_tab[3]; memcpy(save_rows,rows,48); save_lookup=lookup[5]; /* PS1-layout: table bytes */
    for(i=0;i<48;i++) rows[i/16][i%16]=(u8)(i+0x31);
    lookup[5]=0x99; ft_gen_hook=rng; if(logged) ft_hook_st19_helper=helper; /* PS1-layout: table bytes */
    for(sel=0;sel<4;sel++) for(flag=0;flag<2;flag++) for(nonzero=0;nonzero<2;nonzero++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*11u+sel);
        expected[2]=5; expected[0xA]=0xfe; expected[0xD]=flag?8:0; w16(expected+0x35e,nonzero);
        /* PS1-layout: expected +0x56, sel_tab[3] */
        w16(expected+0x56,0x8765); memcpy(r,expected,SIZE); sel_tab[3]=sel; calls=0; nev=0; row=0; n=0;
        want[n].which=0; want[n].rec=NULL; want[n++].arg=0;
        if(sel==0) {
            expected[0xA]+=(nonzero?2:1);
            if(logged) {
                want[n].which=0x378C; want[n].rec=r; want[n++].arg=flag?2:1;
                if(!flag) { want[n].which=0x374C; want[n].rec=NULL; want[n++].arg=5; }
                w16(expected+0x44,flag?0x502:0x501); expected[0xAC]=flag?2:0x4C;
            } else { w16(expected+0x44,flag?0x140:0x99); expected[0xAC]=flag?2:1; }
        }
        else if(sel==1) { expected[0xAC]=logged?0x3C:0; expected[0xA]+=3; row=1; want[n].which=0x373C; want[n].rec=NULL; want[n++].arg=5; }
        else if(sel==2) { expected[0xAC]=logged?0x4C:1; expected[0xA]+=4; w16(expected+0x364,(0x8765+0x800)&0xfff); row=2;
                          want[n].which=0x374C; want[n].rec=NULL; want[n++].arg=5; }
        want[n].which=0; want[n].rec=NULL; want[n++].arg=0;
        w16(expected+0x350,rows[row][7]); fn(r);
        FT_CHECK(calls==2); FT_CHECK(memcmp(r,expected,SIZE)==0);
        if(logged) {
            FT_CHECK(nev==n);
            for(i=0;i<n && i<nev;i++) FT_CHECK(ev[i].which==want[i].which && ev[i].rec==want[i].rec && ev[i].arg==want[i].arg);
        }
    }
    /* PS1-layout: restore sel_tab[3], lookup[5] and the record */
    ft_gen_hook=old_gen; ft_hook_st19_helper=old_helper; sel_tab[3]=save_sel; memcpy(rows,save_rows,48); lookup[5]=save_lookup; memcpy(r,save,SIZE);
}
/* Sentinel hooks: installed around each run so a run that drops the caller's hooks fails; never called. */
static long long gen_sentinel(int kind,long long a,long long b,long long c) { (void)kind;(void)a;(void)b;(void)c; FT_CHECK(0); return 0; }
static s32 helper_sentinel(s32 which,StgRec *rec,s32 arg) { (void)which;(void)rec;(void)arg; FT_CHECK(0); return 0; }
static void run_kept(void (*fn)(StgRec *),u8 *sel_tab,u8 (*rows)[16],u8 *lookup,int logged) {
    FtGenHook *old_gen=ft_gen_hook; FtSt19Helper *old_helper=ft_hook_st19_helper;
    ft_gen_hook=gen_sentinel; ft_hook_st19_helper=helper_sentinel;
    run_case(fn,sel_tab,rows,lookup,logged);
    FT_CHECK(ft_gen_hook==gen_sentinel && ft_hook_st19_helper==helper_sentinel); /* hooks restored, not cleared */
    ft_gen_hook=old_gen; ft_hook_st19_helper=old_helper;
}
void functest_st03_func_8010885C(void) {
    run_kept(st03__func_8010885C,D_80116F60,D_80116F70,D_80116DAC,0);
    run_kept(st04__func_80102E34,D_8010C874,D_8010C884,D_8010C6C0,0);
    run_kept(st05__func_8010E0D8,D_80131220,D_80131230,D_8013106C,0);
    run_kept(st19__func_80101B4C,D_801178CC,D_801178DC,D_80117718,1);
}
