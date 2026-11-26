/* DATA-OK: invented guarded parent and class-E0 child slots. Assembly models
 * st13/st14 Stg_obj_init_child: stores and three calls, including NULL allocation,
 * stage rereads and the saved timer address. No game data is embedded. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "stage_id.h"
#include <stdint.h>
#include <string.h>
void st13__Stg_obj_init_child(u8 *);
void st14__Stg_obj_init_child(u8 *);
extern s8 Game_stage[];
#define PAR 0x150010u
#define CHI 0x151010u
#define PW 0x90u
#define CW 0x70u
static u8 parent[PW], child[CW], stage, changed_stage;
static unsigned cursor, expected_cursor, allocated, variant;
static u8 snap_parent[3][PW],snap_child[3][CW],snap_stage[3];
static int snap_kind[3], snap_arg[3];
static void word(u8 *buffer,unsigned offset,u32 value) { memcpy(buffer+offset,&value,4); }
static void half(u8 *buffer,unsigned offset,s16 value) { memcpy(buffer+offset,&value,2); }
static void remember(int kind,int arg) {
    unsigned e=expected_cursor++;
    snap_kind[e]=kind; snap_arg[e]=arg; snap_stage[e]=stage;
    memcpy(snap_parent[e],parent,PW); memcpy(snap_child[e],child,CW);
}
static void model(void) {
    u8 *p=parent+16,*c=child+16;
    word(p,0x18,0x1000); word(p,0x1C,0); word(p,0x20,0x1000);
    word(p,0x24,0); word(p,0x28,0x1000); word(p,0x2C,0); word(p,0x30,0); word(p,0x34,0);
    p[0]|=6; /* PS1-layout */
    remember(FTG_F9C4,stage==STAGE_CARDON_RUINS?3:0xC);
    stage=changed_stage; word(p,0x2C,0xDEADBEEF);
    word(p,0x40,0x2E808080); p[8]=1; p[9]=0; p[0xA]=0; /* PS1-layout */
    word(p,0x2C,variant?0x1001:0x1000);
    remember(-1,0);
    if(allocated) {
        c[0]=1; c[2]=0x16; c[3]=0; c[0xC]=0; c[0xD]=0; c[0xE]=0; c[0xF]=0; /* PS1-layout */
        c[8]=0; c[9]=0; c[0xA]=0; /* PS1-layout */
        half(c,0x38,stage==STAGE_CARDON_RUINS?0x4FE:-0x100);
        half(c,0x3A,stage==STAGE_CARDON_RUINS?-0x256:-0xDC);
        half(c,0x3C,stage==STAGE_CARDON_RUINS?0xB00:0x300);
        word(p,0x48,PS1_KSEG0_BASE+CHI);
    }
    remember(-2,0);
}
static void check_event(int kind) {
    unsigned e=cursor++;
    FT_CHECK(e<expected_cursor); if(e>=expected_cursor) return;
    FT_CHECK(snap_kind[e]==kind); FT_CHECK((u8)Game_stage[0]==snap_stage[e]);
    FT_CHECK(memcmp(ps1ram+PAR-16,snap_parent[e],PW)==0);
    FT_CHECK(memcmp(ps1ram+CHI-16,snap_child[e],CW)==0);
}
static long long generic(int kind,long long a,long long b,long long unused) {
    unsigned e=cursor;
    (void)unused;
    if(kind==FTG_F9C4) {
        check_event(kind); FT_CHECK(a==(long long)(uintptr_t)(ps1ram+PAR));
        FT_CHECK(b==(long long)(uintptr_t)(ps1ram+PAR+snap_arg[e]));
        Game_stage[0]=(s8)changed_stage;
        { u32 value=0xDEADBEEF; memcpy(ps1ram+PAR+0x2C,&value,4); }
    } else {
        FT_CHECK(kind==(variant==2?FTG_ST14_3B10:FTG_ST13_7640));
        check_event(-2); FT_CHECK(a==(long long)(uintptr_t)(ps1ram+PAR));
    }
    return 0;
}
static u8 *allocate(void) { check_event(-1); return allocated?ps1ram+CHI:NULL; }
static void run(unsigned overlay) {
    static const u8 stages[]={STAGE_CARDON_RUINS,0x14,0xFF};
    u8 saved_parent[PW],saved_child[CW],initial_parent[PW],initial_child[CW],want[PW];
    s8 saved_stage=Game_stage[0];
    FtGenHook *saved_generic=ft_gen_hook,*saved_solsw=ft_hook_solsw105;
    FtAlloc *saved_alloc=ft_hook_Pool_take_classE0_object;
    unsigned s,t,k,i,seed,kills=0;
    memcpy(saved_parent,ps1ram+PAR-16,PW); memcpy(saved_child,ps1ram+CHI-16,CW);
    ft_gen_hook=generic; ft_hook_solsw105=generic; ft_hook_Pool_take_classE0_object=allocate;
    for(seed=0;seed<16;seed++) for(s=0;s<3;s++) for(t=0;t<3;t++) for(k=0;k<2;k++) {
        for(i=0;i<PW;i++) initial_parent[i]=(u8)(i*17+seed*11);
        for(i=0;i<CW;i++) initial_child[i]=(u8)(i*23+seed*7);
        memcpy(parent,initial_parent,PW); memcpy(child,initial_child,CW);
        stage=stages[s]; changed_stage=stages[t]; allocated=k; expected_cursor=0; variant=0; model();
        memcpy(want,parent,PW); cursor=0; variant=overlay==14?2:0;
        memcpy(ps1ram+PAR-16,initial_parent,PW); memcpy(ps1ram+CHI-16,initial_child,CW); Game_stage[0]=(s8)stages[s];
        if(overlay==13) st13__Stg_obj_init_child(ps1ram+PAR); else st14__Stg_obj_init_child(ps1ram+PAR);
        FT_CHECK(cursor==3); FT_CHECK(memcmp(ps1ram+PAR-16,parent,PW)==0); FT_CHECK(memcmp(ps1ram+CHI-16,child,CW)==0);
        FT_CHECK((u8)Game_stage[0]==stage);
        memcpy(parent,initial_parent,PW); memcpy(child,initial_child,CW);
        stage=stages[s]; expected_cursor=0; variant=1; model(); if(memcmp(want,parent,PW)) kills++;
    }
    FT_CHECK(kills==16*3*3*2); /* Synthetic-only wrong-timer model control. */
    memcpy(ps1ram+PAR-16,saved_parent,PW); memcpy(ps1ram+CHI-16,saved_child,CW); Game_stage[0]=saved_stage;
    ft_gen_hook=saved_generic; ft_hook_solsw105=saved_solsw; ft_hook_Pool_take_classE0_object=saved_alloc;
    FT_CHECK(memcmp(ps1ram+PAR-16,saved_parent,PW)==0); FT_CHECK(memcmp(ps1ram+CHI-16,saved_child,CW)==0);
    FT_CHECK(Game_stage[0]==saved_stage); FT_CHECK(ft_gen_hook==saved_generic); FT_CHECK(ft_hook_solsw105==saved_solsw); FT_CHECK(ft_hook_Pool_take_classE0_object==saved_alloc);
}
void functest_st13_Stg_obj_init_child(void) { run(13); }
void functest_st14_Stg_obj_init_child(void) { run(14); }
