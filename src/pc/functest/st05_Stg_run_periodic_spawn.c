/* DATA-OK: synthetic stage counters, flags and player records. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st05__Stg_run_periodic_spawn(StgRec *);
#define REC 0x1a0000u
#define PLAYER 0xb51b0u
static u8 before_spawn[sizeof(StgRec)],at_probe[sizeof(StgRec)],player_probe[0x5f4];
static unsigned allocations,probes;
static s32 probe_result;
static void put16(u8 *p,unsigned off,u16 v){memcpy(p+off,&v,2);}
static u16 get16(const u8 *p,unsigned off){u16 v;memcpy(&v,p+off,2);return v;}
static u8 *no_child(void){
    allocations++;FT_CHECK(memcmp(ps1ram+REC,before_spawn,sizeof before_spawn)==0);return NULL;
}
static s32 probe(u8 *r,u8 *pl,s16 *a,s32 *b){
    probes++;FT_CHECK(r==ps1ram+REC&&pl==ps1ram+PLAYER);
    FT_CHECK((u8 *)a==r+0x508&&(u8 *)b==r+0x510); /* PS1-layout */
    FT_CHECK(memcmp(r,at_probe,sizeof at_probe)==0);
    FT_CHECK(memcmp(pl,player_probe,sizeof player_probe)==0);return probe_result;
}
/* Model the 252-byte caller in instruction order: initial latch; state-0
 * animation gate; state-1 unsigned increment, periodic spawn and signed reload;
 * then the flag-selected turn step. Both local callees run for real. The child
 * allocator returns NULL; the final probe records its real caller's copies. */
void functest_st05_Stg_run_periodic_spawn(void){
    static const u16 counters[]={0,1,2,3,59,60,61,32766,32767,32768,65534,65535};
    static const u16 flags[]={0,1,0x400,0x401,0xfbfe,0xffff};
    u8 *saved=malloc(PS1_RAM_SIZE),expected[sizeof(StgRec)];
    FtAlloc *old_alloc=ft_hook_Pool_take_class60_actor;FtPlProbe *old_probe=ft_hook_Actor_probe_target_direction;
    unsigned state,latch,gate,ci,fi,ri,i,want_alloc,mode;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_Pool_take_class60_actor=no_child;ft_hook_Actor_probe_target_direction=probe;
    for(state=0;state<256;state++)for(latch=0;latch<2;latch++)for(gate=0;gate<2;gate++)
    for(ci=0;ci<12;ci++)for(fi=0;fi<6;fi++)for(ri=0;ri<4;ri++){
        u8 *r=ps1ram+REC,*pl=ps1ram+PLAYER;unsigned timer;
        memset(r,0xa5,sizeof expected);memset(pl,0x69,sizeof player_probe);
        r[0xa]=state;r[0xb]=latch;r[0xa4]=gate?16:15; /* PS1-layout */
        put16(r,0x440,flags[fi]);put16(r,0x444,counters[ci]);put16(r,0x56,0xfffc);
        for(i=0;i<8;i++){r[0x180+i]=(u8)(0x20+i);pl[0x3a8+i]=(u8)(0x30+i);} /* PS1-layout */
        memcpy(expected,r,sizeof expected);want_alloc=0;
        if(!latch){expected[0xb]=1;expected[0xac]=0x43;}
        else if(state==0&&gate){expected[0xa]=1;put16(expected,0x444,0);}
        else if(state==1){
            timer=(counters[ci]+1u)&65535u;put16(expected,0x444,timer);
            want_alloc=(timer&3u)==0;memcpy(before_spawn,expected,sizeof expected);
            if(timer>=61&&timer<32768)put16(expected,0x440,flags[fi]|1u);
        }
        mode=get16(expected,0x440)&0x400?16:4;
        memcpy(expected+0xc4,expected+0x180,8);
        put16(expected,0x508,2);put16(expected,0x50a,9);put16(expected,0x50c,4);
        memcpy(at_probe,expected,sizeof expected);memcpy(player_probe,pl,sizeof player_probe);
        memcpy(player_probe+0xc4,player_probe+0x3a8,8);
        probe_result=ri;allocations=probes=0;
        st05__Stg_run_periodic_spawn((StgRec *)r);
        if(!(ri&2))put16(expected,0x56,(0xfffcu+(ri&1?-mode:mode))&4095u);
        FT_CHECK(allocations==want_alloc&&probes==1);
        FT_CHECK(memcmp(r,expected,sizeof expected)==0);
        FT_CHECK(memcmp(pl,player_probe,sizeof player_probe)==0);
    }
    ft_hook_Pool_take_class60_actor=old_alloc;ft_hook_Actor_probe_target_direction=old_probe;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
