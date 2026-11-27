/* DATA-OK: invented records, map results and callee mutations only.
 * Oracle: expected st06 80100B38..B9C, 80100CE8..D74,
 * 80100D94..E20, E24..EB0, EB4..F40, F44..FD0. LBU +4 gates
 * the whole sequence; 02 stores FF in the first map call's delay slot,
 * 03..07 store it after the last optional slot call. Full-width map
 * return comparisons, pointer/slot arguments, call-time complete RAM and
 * scratch, and exact entry-image restoration are checked. The two far
 * comparison controls are synthetic only, separate from production mutants.
 */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/titlectl.h"
#include <stdint.h>
#define DECL(N) void st06__##N(TitleCtl *)
DECL(St06_spawn_area_list_02_and_start_slot_actor);
DECL(St06_spawn_area_list_03_and_start_slot_actors);
DECL(St06_spawn_area_list_04_and_start_slot_actors);
DECL(St06_spawn_area_list_05_and_start_slot_actors);
DECL(St06_spawn_area_list_06_and_start_slot_actors);
DECL(St06_spawn_area_list_07_and_start_slot_actors);
static FmImg saved,start,want,got,at[5],control;
static unsigned rec,mutate,ncall,seen,nmap;
static int kinds[5];static long long args[5],returns[5];static s32 mapvals[2];
/* PS1-layout: record +4/+0x95; point-list byte 0x12266C. */
static void change(u8 *p,int kind){
    if(!mutate)return;
    p[rec+4]^=kind==FTG_PCBOUNDS5_SPAWN?0x7E:kind==FTG_PCBOUNDS5_MAP?0x31:0x52;
    p[0x12266C]^=0x89;p[rec+0x95]^=0x17; /* PS1-layout */
}
static long long plan(int kind,long long arg){
    long long result=kind==FTG_PCBOUNDS5_MAP?mapvals[nmap++]:0;
    FT_CHECK(ncall<5);kinds[ncall]=kind;args[ncall]=arg;returns[ncall]=result;
    fm_copy(&at[ncall++],&want);change(want.ram,kind);return result;
}
static long long hook(int kind,long long a,long long b,long long c){
    unsigned i=seen++;
    if(kind==FTG_PCBOUNDS5_MAP)a=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<ncall);if(i>=ncall)return 0;
    FT_CHECK(kind==kinds[i] && a==args[i] && b==0 && c==0);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));change(ps1ram,kind);return returns[i];
}
static void model(unsigned list){
    ncall=nmap=0;
    if(want.ram[rec+4]!=0)return;
    plan(FTG_PCBOUNDS5_SPAWN,list);
    if(list==2)want.ram[rec+4]=0xFF;
    if(plan(FTG_PCBOUNDS5_MAP,0x122668)==0x4B)
        plan(FTG_PCBOUNDS5_SLOT,list<=3?3:5);
    else plan(FTG_PCBOUNDS5_SLOT,list<=3?2:1);
    if(list!=2){
        if(plan(FTG_PCBOUNDS5_MAP,list==3?0x122678:0x122680)!=0x4B)
            plan(FTG_PCBOUNDS5_SLOT,list==3?5:3);
        want.ram[rec+4]=0xFF;
    }
}
static void run(unsigned list,void (*body)(TitleCtl *)){
    static const s32 vals[]={0,0x4B,-1,0x1004B};
    static const u8 states[]={0,1,0xFF};
    unsigned a,b,s,place,controls=0,cases=0;FtGenHook *old=ft_hook_pcbounds5;
    fm_save(&saved);fm_pattern();fm_save(&start);ft_hook_pcbounds5=hook;
    for(place=0;place<2;place++)for(mutate=0;mutate<2;mutate++)
    for(s=0;s<3;s++)for(a=0;a<4;a++)for(b=0;b<4;b++){
        fm_load(&start);rec=0x170000+place*0x10004;ps1ram[rec+4]=states[s];
        mapvals[0]=vals[a];mapvals[1]=vals[b];fm_save(&want);model(list);seen=0;
        body((TitleCtl*)(ps1ram+rec));FT_CHECK(seen==ncall);fm_save(&got);
        FT_CHECK(fm_cmp("st06 area spawn","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==192);fm_copy(&control,&got);
    FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_hook_pcbounds5=old;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st06_St06_spawn_area_list_02_and_start_slot_actor(void){run(2,st06__St06_spawn_area_list_02_and_start_slot_actor);}
void functest_st06_St06_spawn_area_list_03_and_start_slot_actors(void){run(3,st06__St06_spawn_area_list_03_and_start_slot_actors);}
void functest_st06_St06_spawn_area_list_04_and_start_slot_actors(void){run(4,st06__St06_spawn_area_list_04_and_start_slot_actors);}
void functest_st06_St06_spawn_area_list_05_and_start_slot_actors(void){run(5,st06__St06_spawn_area_list_05_and_start_slot_actors);}
void functest_st06_St06_spawn_area_list_06_and_start_slot_actors(void){run(6,st06__St06_spawn_area_list_06_and_start_slot_actors);}
void functest_st06_St06_spawn_area_list_07_and_start_slot_actors(void){run(7,st06__St06_spawn_area_list_07_and_start_slot_actors);}
