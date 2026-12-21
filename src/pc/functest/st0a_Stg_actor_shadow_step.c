/* DATA-OK: synthetic actor state and fixed callback addresses. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "r4.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
/* The real routines: other tests wrap all five behind the generic hook (wraps.c), so call them by their __real_ names. */
void __real_st0a__Stg_actor_shadow_step(u8 *);
void __real_st06__Stg_actor_shadow_step(StgRec *);
static void st06_tick(u8 *r) { __real_st06__Stg_actor_shadow_step((StgRec *)r); }
void __real_st0c__Stg_actor_shadow_step(u8 *);
void __real_st10__Stg_actor_shadow_step(u8 *);
void __real_st11__Stg_actor_shadow_step(u8 *);
static void st0c_tick(u8 *r) { __real_st0c__Stg_actor_shadow_step(r); }
static void st10_tick(u8 *r) { __real_st10__Stg_actor_shadow_step(r); }
static void st11_tick(u8 *r) { __real_st11__Stg_actor_shadow_step(r); }
#define REC 0x1d0000u

#define TARGET (PS1_KSEG0_BASE + 0x17618u)
static int calls_rand,calls_step,calls_restart,calls_free,calls_effect,calls_collision,calls_damage,changed;
enum { CALL_RAND=1, CALL_DAMAGE, CALL_DISPATCH, CALL_RELEASE, CALL_ANIMATION,
       CALL_COLLISION, CALL_EFFECT };
static u8 effect_arg;
static unsigned call_sequence[8],call_count;
static void record_call(unsigned call) {
    FT_CHECK(call_count<8);
    if(call_count<8) call_sequence[call_count]=call;
    call_count++;
}
static void dispatch(StgRec *r) {
    record_call(CALL_DISPATCH);
    if(changed) { r->anim_id=(u8)r->anim_id+1; r->sub.flags|=1; }
}
static long long generic(int kind,long long a,long long b,long long c) {
    if(kind==FTG_FAMPORT2_DAMAGE) { record_call(CALL_DAMAGE); calls_damage++; FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC); return 0; }
    if(kind==FTG_RAND) { record_call(CALL_RAND); calls_rand++; return 0x55aa; }
    if(kind==FTG_22A8) { record_call(CALL_ANIMATION); calls_restart++; FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC); FT_CHECK(b==0x80 && c==0); return 0; }
    if(kind==FTG_2488) { record_call(CALL_ANIMATION); calls_step++; FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC); return 0; }
    if(kind==FTG_C8CC) { record_call(CALL_COLLISION); calls_collision++; FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC); FT_CHECK(b==0x30 && c==0x200); return 0; }
    FT_CHECK(0); return 0;
}
static void release_actor(u8 *r) { record_call(CALL_RELEASE); FT_CHECK(r==ps1ram+REC); calls_free++; }
static s32 effect(u8 *a,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    StgRec *r=(StgRec *)(ps1ram+REC); record_call(CALL_EFFECT); calls_effect++;
    FT_CHECK(a==(u8 *)&r->f354 && f==(u8 *)&r->f35C);
    FT_CHECK(b==0x28 && c==0 && d==0x8000 && e==effect_arg && g==0x4000000 && h==0x800000 && i==0x80);
    FT_CHECK(r->f354.x==-25 && r->f354.y==-40 && r->f354.z==45 && r->f354.w==99);
    return 0;
}
void functest_st0a_Stg_actor_shadow_step(void) {
    typedef void (*Fn)(void);
    static const Ps1FnEntry entries[]={{TARGET,(Fn)dispatch}};
    static const char *const names[]={"dispatch"};
    static const Ps1FnTable table={entries,names,1,NULL,0};
    const u16 flags[]={0,1,2,3,4,0x100,0x104,0x105,0x106};
    const u8 modes[]={0,1,2,3,4,5,6,0x80,0xff};
    const u32 speeds[]={0x7fffff,0x800000,0x800001,1u<<31};
    u8 *saved=malloc(PS1_RAM_SIZE); unsigned member,f00,m,k,v,s,inhibit;
    void (*const functions[])(u8 *)={__real_st0a__Stg_actor_shadow_step,st06_tick,st0c_tick,st10_tick,st11_tick};
    const u32 tables[]={0x115900u,0x124964u,0x10ce80u,0x113e90u,0x109c28u}; StgRec *r=(StgRec *)(ps1ram+REC);
    FT_CHECK(saved!=NULL); if(!saved) return; memcpy(saved,ps1ram,PS1_RAM_SIZE);
    /* Cross the unsigned speed boundary with zero, expiring and active release timers.
     * A timer of 1 at passing speeds must prevent release before it decrements. */
    for(member=0;member<5;member++) for(f00=0;f00<4;f00++) for(m=0;m<9;m++) for(k=0;k<9;k++) for(v=0;v<2;v++) for(s=0;s<4;s++) for(inhibit=0;inhibit<2;inhibit++) {
        u32 target=TARGET; u8 oldfix[16],oldrot[8]; u16 cooldown=s==0?0:s==1?1:0xffff;
        u16 release_timer=v?((s&1)?1:2):0;
        u16 dispatched_flags=flags[k]|(v?1:0);
        unsigned expect_damage=member>=2 && (flags[k]&0x104)==0x104;
        unsigned expected[8],n=0,j;
        /* Exercise the shadow update with zero and nonzero f01. */
        effect_arg=inhibit?0:0x35;
        memset(r,0,sizeof *r); memcpy(ps1ram+tables[member]+modes[m]*4,&target,4);
        r->f06=inhibit?0x80:0; r->f00=f00; r->f01=effect_arg; r->f09=modes[m]; r->state=7; r->f0B=8; r->anim_id=0x7f;
        r->pos=(StgPos){-25,0,45,99}; r->sub.flags=flags[k]; r->f352=cooldown; r->f37E=release_timer; r->f80=speeds[s];
        memset((u8 *)r+0x1c /* PS1-layout */,0x69,16); memset((u8 *)r+0x54 /* PS1-layout */,0x39,8); /* PS1-layout */
        memcpy(oldfix,(u8 *)r+0x1c /* PS1-layout */,16); memcpy(oldrot,(u8 *)r+0x54 /* PS1-layout */,8); /* PS1-layout */
        changed=v; calls_rand=calls_step=calls_restart=calls_free=calls_effect=calls_collision=calls_damage=0;
        call_count=0; memset(call_sequence,0,sizeof call_sequence);
        ft_famport2_actor_wrap=1; ft_gen_hook=generic; ft_hook_Pool_defer_class20_free=release_actor; ft_hook_Nearobj_append_single=effect;
        pc_r4_install(&table); functions[member]((u8 *)r); pc_r4_install(NULL);
        ft_famport2_actor_wrap=0; ft_gen_hook=NULL; ft_hook_Pool_defer_class20_free=NULL; ft_hook_Nearobj_append_single=NULL;
        FT_CHECK(calls_rand==1 && calls_restart==(int)v && calls_step==!v && calls_collision==((f00&2)!=0));
        FT_CHECK(calls_damage==(int)expect_damage);
        /* The assembly calls rand, optional damage, the state handler, optional
         * release, animation, optional collision, then optional shadow effect. */
        expected[n++]=CALL_RAND;
        if(expect_damage) expected[n++]=CALL_DAMAGE;
        expected[n++]=CALL_DISPATCH;
        if(!release_timer && speeds[s]>0x800000 && !inhibit) expected[n++]=CALL_RELEASE;
        expected[n++]=CALL_ANIMATION;
        if(f00&2) expected[n++]=CALL_COLLISION;
        if((f00&1) && (flags[k]&2)) expected[n++]=CALL_EFFECT;
        FT_CHECK(call_count==n);
        for(j=0;j<n;j++) FT_CHECK(call_sequence[j]==expected[j]);
        FT_CHECK(calls_free==(!release_timer && speeds[s]>0x800000 && !inhibit) && calls_effect==((f00&1)!=0 && (flags[k]&2)!=0));
        FT_CHECK(r->f15E==0x4210 && r->sub.f2==0xaa && r->sub.cnt==0x55);
        FT_CHECK(r->prev_anim_id==0x7f && (u8)r->anim_id==0x7f+v);
        FT_CHECK(r->f09==((dispatched_flags&1)&&(modes[m]<3||modes[m]==4)?4:modes[m]));
        FT_CHECK(r->state==((dispatched_flags&1)?0:7) && r->f0B==((dispatched_flags&1)?0:8));
        FT_CHECK(r->sub.flags==(dispatched_flags&~1));
        FT_CHECK(r->f352==(cooldown? (u16)(cooldown-1):0) && r->f37E==(release_timer?release_timer-1:0));
        FT_CHECK(memcmp((u8 *)r+0x2c /* PS1-layout */,&r->pos,8)==0 && memcmp((u8 *)r+0x34 /* PS1-layout */,oldfix,16)==0 && memcmp((u8 *)r+0x5c /* PS1-layout */,oldrot,8)==0); /* PS1-layout */
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
