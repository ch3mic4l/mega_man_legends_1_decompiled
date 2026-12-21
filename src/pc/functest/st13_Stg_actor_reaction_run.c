/* DATA-OK: invented actor records and callback effects. The model follows
 * the six reaction-run assembly bodies: unsigned distance test, signed
 * heading comparison, ordered animation/move call, and a heading reload
 * after animation. st1d's alternate actor uses the 0x480000 limit.
 * Callback values are synthetic controls, not authored actor provenance. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_actor_reaction_run(u8 *);
void st0e__Stg_actor_reaction_run(StgRec *);
void st13__Stg_actor_reaction_run(StgRec *);
void st14__Stg_actor_reaction_run(StgRec *);
void st1d__Stg_actor_reaction_run(StgRec *);
void st1d__Subcity_step_actor_choose_turn(StgRec *);
STATIC_ASSERT(STG_OFF(StgRec, sub) == 0x348, reaction_sub_offset);
STATIC_ASSERT(STG_OFF(StgRec, sub) + 0x38 == STG_OFF(StgRec, f380), reaction_heading_offset);
#define R 0x147010u
#define N 0x3B0u
static u8 before[N],want[N],event[N];
static unsigned calls,turning;
static s16 changed_heading,old_speed;
static u8 animation;
static s16 get16(const u8 *p,unsigned at) { s16 v;memcpy(&v,p+at,2);return v; }
static void put16(u8 *p,unsigned at,s16 v) { memcpy(p+at,&v,2); }
static void put32(u8 *p,unsigned at,u32 v) { memcpy(p+at,&v,4); }
static void callback_effect(u8 *p) {
    put16(p,16+0x56,changed_heading);p[16+0xAC]^=0x5A;p[16+0xA]=0xA7;
}
static long long animate(int kind,long long a,long long b,long long c) {
    FT_CHECK(turning);FT_CHECK(calls++==0);FT_CHECK(kind==FTG_22A8);
    FT_CHECK(a==(long long)(uintptr_t)(ps1ram+R));FT_CHECK(b==animation);FT_CHECK(c==0);
    FT_CHECK(memcmp(ps1ram+R-16,event,N)==0);callback_effect(ps1ram+R-16);return 0;
}
static void move_actor(u8 *p,s32 speed,s32 b,s32 c) {
    FT_CHECK(!turning);FT_CHECK(calls++==0);FT_CHECK(p==ps1ram+R);
    FT_CHECK(speed==old_speed);FT_CHECK(b==0&&c==0);
    FT_CHECK(memcmp(ps1ram+R-16,event,N)==0);callback_effect(ps1ram+R-16);
}
static void run(void (*reaction)(StgRec *), u32 limit) {
    static const s16 headings[]={-32768,-4096,-1,0,1,0x7FF,0x800,0xFFF,0x1000,32767};
    static const s16 changes[]={-32768,-1,0,0x800,32767};
    static const u32 masks[]={0,1,0x100,0x800,0xF00,0x1000,(UINT32_C(1) << 31)};
    u8 saved[N];FtGenHook *old_gen=ft_gen_hook;FtMove *old_move=ft_hook_Actor_move_by_heading;
    unsigned seed,h,f,d,k,i;
    u32 distances[]={0,limit-1,limit,limit+1,0x7FFFFFFF,(UINT32_C(1) << 31),0xFFFFFFFFu};
    memcpy(saved,ps1ram+R-16,N);ft_gen_hook=animate;ft_hook_Actor_move_by_heading=move_actor;
    for(seed=0;seed<4;seed++)for(h=0;h<10;h++)for(f=0;f<7;f++)for(d=0;d<7;d++)for(k=0;k<5;k++) {
        u8 *p=want+16;s16 opposite=(s16)(((u16)headings[h]+0x800)&0xFFF);
        for(i=0;i<N;i++)before[i]=(u8)(i*13+seed*57);
        put16(before,16+0x56,headings[h]);put16(before,16+0x44,(s16)(seed*20000-30000));
        put32(before,16+0xC4,masks[f]);put32(before,16+0x80,distances[d]);
        memcpy(want,before,N);changed_heading=changes[k];old_speed=get16(before,16+0x44);
        turning=(masks[f]&0xF00)||distances[d]>limit;calls=0;
        if(turning) {
            put16(p,0x380,opposite);animation=opposite<headings[h]?0xE:0xD;p[0xAC]=animation; /* PS1-layout */
        }
        memcpy(event,want,N);callback_effect(want);
        if(turning) { p[0xA]=4;put16(p,0x380,(s16)(((u16)changed_heading+0x800)&0xFFF)); } /* PS1-layout */
        memcpy(ps1ram+R-16,before,N);
        reaction((StgRec *)(ps1ram+R));
        FT_CHECK(calls==1);FT_CHECK(memcmp(ps1ram+R-16,want,N)==0);
    }
    memcpy(ps1ram+R-16,saved,N);ft_gen_hook=old_gen;ft_hook_Actor_move_by_heading=old_move;
    FT_CHECK(memcmp(ps1ram+R-16,saved,N)==0);FT_CHECK(ft_gen_hook==old_gen);FT_CHECK(ft_hook_Actor_move_by_heading==old_move);
}
static void run_st09(StgRec *rec) { st09__Stg_actor_reaction_run((u8 *)rec); }
void functest_st09_Stg_actor_reaction_run(void) { run(run_st09, 0x200000U); }
void functest_st0e_Stg_actor_reaction_run(void) { run(st0e__Stg_actor_reaction_run, 0x200000U); }
void functest_st13_Stg_actor_reaction_run(void) { run(st13__Stg_actor_reaction_run, 0x200000U); }
void functest_st14_Stg_actor_reaction_run(void) { run(st14__Stg_actor_reaction_run, 0x200000U); }
void functest_st1d_Stg_actor_reaction_run(void) { run(st1d__Stg_actor_reaction_run, 0x200000U); }
void functest_st1d_Subcity_step_actor_choose_turn(void) { run(st1d__Subcity_step_actor_choose_turn, 0x480000U); }
