/* DATA-OK: state-machine model derived from the instructions at 80103438. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
#include <stdint.h>
#include <string.h>
void st06__St06_step_intro(StgRec *);
extern u8 St06_intro_spawn_records[], St06_intro_delayed_spawn_record[];
#define REC 0x1e0000
static int calls[16], count, condition, flag, mutate;
static StgRec *active;
static long long hook(int kind,long long a,long long b,long long c) {
    if (kind == FTG_ST06_338C || kind == FTG_ST06_33F8) FT_CHECK((StgRec *)(intptr_t)a == active);
    if (mutate && (kind == FTG_ST06_338C || kind == FTG_5D7C0)) active->f04 = 9;
    if (kind == FTG_42238) FT_CHECK((u8 *)(intptr_t)a == Player_work);
    if (kind == FTG_ENQ4ID) FT_CHECK((u32)a == 0x2000000b);
    if (kind == FTG_ENQ2) FT_CHECK(a == 0 && b == 1 && c == 0);
    if (kind == FTG_17C30) FT_CHECK(a == 10);
    if (kind == FTG_EE90) FT_CHECK(a == 0x56 && b == 0x80);
    if (kind == FTG_E3F0) FT_CHECK(a == 0x12);
    if (kind == FTG_EAE8) {
        u8 *arg = (u8 *)(intptr_t)a;
        if (active->f04 == 1) FT_CHECK(arg == (count == 2 ? PS1_P(u8, PS1_A(St06_intro_spawn_records) + 0x28) : St06_intro_spawn_records));
        else FT_CHECK(arg == St06_intro_delayed_spawn_record);
    }
    if (count < 16) calls[count++] = kind;
    if (kind == FTG_42238 || kind == FTG_1D878 || kind == FTG_DE84) return condition;
    return 0;
}
static s32 flag_hook(u32 n) { FT_CHECK(n == 0x629); calls[count++]=1000; return flag; }
static s32 ready_hook(void) { return (s32)hook(FTG_1D878, 0, 0, 0); }
static void check_calls(const int *expected, int n) {
    FT_CHECK(count == n);
    if (count == n) FT_CHECK(memcmp(calls, expected, n * sizeof(int)) == 0);
}
void functest_st06_St06_step_intro(void) {
    static const int e0[]={FTG_ST06_338C};
    static const int e1[]={FTG_42238,FTG_EAE8,FTG_EAE8,FTG_ENQ4ID};
    static const int e2[]={FTG_1D878,FTG_5D7C0};
    static const int e3[]={FTG_EAE8};
    static const int e4[]={FTG_DE84,FTG_17C30};
    static const int e4b[]={FTG_DE84,FTG_ST06_33F8,FTG_EC0C,FTG_F070};
    static const int e5[]={FTG_39820,1000,FTG_E3F0};
    static const int e6[]={FTG_ENQ2,FTG_39820,FTG_EE90};
    u8 saved[0x100], player_saved[sizeof(PL_WORK)];
    u8 globals[6]; s16 busy=Fade_timer; u8 other=D_80098788; u32 flags=D_80098A58; s8 camera=D_800A395C;
    FtGenHook *old=ft_gen_hook; FtFlagQuery *oldflag=ft_hook_Sce_flag_test; int oldwrap=ft_st1a_wrap;
    FtCdReady *oldready=ft_hook_cd_ready;
    int oldevent=ft_st06_event_wrap;
    StgRec *r=(StgRec *)(ps1ram+REC); PL_WORK *p=(PL_WORK *)Player_work; unsigned state,mode;
    memcpy(saved,r,sizeof saved); memcpy(player_saved,p,sizeof player_saved);
    globals[0]=D_800C356C; globals[1]=D_800C356D; globals[2]=Stage_request_stage; globals[3]=Stage_request_entry; globals[4]=D_800C3570; globals[5]=D_800C3571;
    ft_gen_hook=hook; ft_hook_Sce_flag_test=flag_hook; ft_st1a_wrap=1; active=r; mutate=0;
    ft_hook_cd_ready=ready_hook;
    ft_st06_event_wrap=1;
    for(state=0;state<8;state++) for(mode=0;mode<2;mode++) {
        memset(r,0,0x100); memset(p,0,sizeof *p); r->f00=0x7f; r->f04=state; r->f08=0; r->state=1; p->f00=3; p->f09=9; p->carry=7; p->f448=5;
        *(u32 *)((u8 *)r+0xc)=31; /* PS1-layout */
        Fade_timer=0; D_80098788=0; D_80098A58=mode?0x08000000:0; D_800A395C=0; condition=mode; flag=0; count=0;
        st06__St06_step_intro(r);
        switch(state) {
        case 0: check_calls(e0,1); FT_CHECK(r->f04==1); break;
        case 1: if(mode) { check_calls(e1,4); FT_CHECK(r->f04==2 && p->f09==0 && p->f448==0 && p->kind==3); } else { FT_CHECK(count==1 && r->f04==1); } break;
        case 2: if(mode) { check_calls(e2,2); FT_CHECK(r->f04==3 && *(u32 *)((u8 *)r+0xc /* PS1-layout: four-byte counter */)==0); } else FT_CHECK(count==1 && r->f04==2); break;
        case 3: check_calls(e3,1); FT_CHECK(r->f04==4 && p->f00==1); break;
        case 4: if(mode) { check_calls(e4,2); FT_CHECK(r->f04==5); } else { check_calls(e4b,4); FT_CHECK(r->f04==4); } break;
        case 5: check_calls(e5,3); FT_CHECK(r->f04==6 && D_800A395C==1); break;
        case 6: if(mode) { FT_CHECK(count==0 && r->f00==0x7f); } else { check_calls(e6,3); FT_CHECK(p->f09==10 && p->carry==0 && p->f00==0 && r->f00==0 && D_800C356C==-1 && D_800C356D==0 && D_800C3571==0xff && Stage_request_stage==6 && Stage_request_entry==5 && D_800C3570==2); } break;
        default: FT_CHECK(count==0 && r->f04==7); break;
        }
    }
    /* Boundary cases: wait gates, the f08 sentinel, and the word counter. */
    for (mode=0; mode<6; mode++) {
        memset(r,0,0x100); r->f00=0x7f; r->f04=(mode<3)?4:((mode<5)?5:3);
        r->f08=(mode==0)?0xff:0; r->state=(mode==1)?0:1;
        *(u32 *)((u8 *)r+0xc)=0xffffffffu; /* PS1-layout */
        condition=1; flag=1; Fade_timer=(mode==2 || mode==3); D_80098788=(mode==4); count=0;
        st06__St06_step_intro(r);
        if (mode==0) { FT_CHECK(count==0 && r->f04==5); }
        if (mode==1 || mode==2) { check_calls(e4b,4); FT_CHECK(r->f04==4); }
        if (mode==3 || mode==4) { FT_CHECK(count==0 && r->f04==5); }
        if (mode==5) { FT_CHECK(count==0 && *(u32 *)((u8 *)r+0xc /* PS1-layout: four-byte counter */)==0 && r->f04==3); }
    }
    memset(r,0,0x100); r->f04=5; Fade_timer=0; D_80098788=0; flag=1; count=0;
    st06__St06_step_intro(r); FT_CHECK(count==2 && calls[0]==FTG_39820 && calls[1]==1000 && r->f04==6);
    /* The assembly reloads f04 after both calls. */
    memset(r,0,0x100); r->f04=0; count=0; mutate=1;
    st06__St06_step_intro(r); FT_CHECK(r->f04==10);
    r->f04=2; condition=1; count=0;
    st06__St06_step_intro(r); FT_CHECK(r->f04==10); mutate=0;
    ft_gen_hook=old; ft_hook_Sce_flag_test=oldflag; ft_st1a_wrap=oldwrap; memcpy(r,saved,sizeof saved); memcpy(p,player_saved,sizeof player_saved);
    ft_hook_cd_ready=oldready;
    ft_st06_event_wrap=oldevent;
    Fade_timer=busy; D_80098788=other; D_80098A58=flags; D_800A395C=camera;
    D_800C356C=globals[0]; D_800C356D=globals[1]; Stage_request_stage=globals[2]; Stage_request_entry=globals[3]; D_800C3570=globals[4]; D_800C3571=globals[5];
}
