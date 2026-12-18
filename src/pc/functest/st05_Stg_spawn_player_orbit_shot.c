/* DATA-OK: synthetic actor/player/child records, offsets and masks. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st05__Stg_spawn_player_orbit_shot(StgRec *);
void Math_aim_at_target(u8 *,u8 *,s32,s32);
s32 rcos(s32);s32 rsin(s32);
#define REC 0x1a0000u
#define CHILD 0x1b0000u
#define PLAYER 0xb51b0u
static u8 want_rec[sizeof(StgRec)],want_child[sizeof(StgRec)],want_player[0x5f4];
static unsigned allocations,sounds,available;
static void put16(u8 *p,unsigned n,u16 v){memcpy(p+n,&v,2);}
static u16 get16(const u8 *p,unsigned n){u16 v;memcpy(&v,p+n,2);return v;}
static void put32(u8 *p,unsigned n,u32 v){memcpy(p+n,&v,4);}
static u8 *allocate(void){allocations++;return available?ps1ram+CHILD:NULL;}
static void sound(s16 id,void *pos){
    sounds++;FT_CHECK(id==0xce&&pos==ps1ram+REC+0x14);
    FT_CHECK(memcmp(ps1ram+REC,want_rec,sizeof want_rec)==0);
    FT_CHECK(memcmp(ps1ram+CHILD,want_child,sizeof want_child)==0);
    FT_CHECK(memcmp(ps1ram+PLAYER,want_player,sizeof want_player)==0);
}
/* Instruction-derived caller model: allocate, initialize child, form the
 * player's radial target from the packed heading/radius, shift the three
 * signed source halfwords to 16.16, then aim and request sound. The real pure
 * trig and aim helpers run in both executions; no target C is used as oracle. */
void functest_st05_Stg_spawn_player_orbit_shot(void){
    static const s16 positions[][3]={{0,0,0},{-1000,-999,-998},{1000,999,998},{-1,0,1},{257,-260,-511}};
    u8 *saved=malloc(PS1_RAM_SIZE),*initial=malloc(PS1_RAM_SIZE);
    FtAlloc *old_alloc=ft_hook_Pool_take_class60_actor;FtSound *old_sound=ft_hook_Sound_queue_command_at;
    unsigned hi,pi,i;u16 heading;u8 *r=ps1ram+REC,*e=ps1ram+CHILD,*pl=ps1ram+PLAYER;
    FT_CHECK(saved!=NULL&&initial!=NULL);if(!saved||!initial){free(saved);free(initial);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_hook_Pool_take_class60_actor=allocate;ft_hook_Sound_queue_command_at=sound;
    for(available=0;available<2;available++)for(hi=0;hi<520;hi++)for(pi=0;pi<5;pi++){
        heading=hi<512?(u16)(hi*129u):(u16)(hi==512?0:hi==513?15:hi==514?16:hi==515?4095:hi==516?4096:hi==517?16383:hi==518?32768:65535);
        memset(r,0xa5,sizeof want_rec);memset(e,0x69,sizeof want_child);memset(pl,0x35,sizeof want_player);
        put16(r,0x442,heading);
        for(i=0;i<3;i++){put16(r,0x180+2*i,positions[pi][i]);put16(pl,0x14+2*i,positions[(pi+1)%5][i]);} /* PS1-layout */
        memcpy(initial,ps1ram,PS1_RAM_SIZE);
        if(available){
            s32 cosine=rcos(heading&4095),sine=rsin(heading&4095);unsigned radius=((heading&0x3fff)>>4)+128;
            e[0]=3;e[2]=1;e[4]=0;e[15]=1; /* PS1-layout */
            put16(r,0xc4,get16(pl,0x14)+((sine*(s32)radius)>>12));
            put16(r,0xc6,get16(pl,0x16));put16(r,0xc8,get16(pl,0x18)+((cosine*(s32)radius)>>12));
            for(i=0;i<3;i++){
                u32 value=(u32)(s32)(s16)get16(r,0x180+2*i)-(i==1?260u:0u);
                put32(e,0x1c+4*i,value<<16);put16(e,0x14+2*i,value);
            }
            memcpy(pl+0xc4 /* PS1-layout */,r+0xc4 /* PS1-layout */,6);
            Math_aim_at_target(e,pl,50,0);
        }
        memcpy(want_rec,r,sizeof want_rec);memcpy(want_child,e,sizeof want_child);memcpy(want_player,pl,sizeof want_player);
        memcpy(ps1ram,initial,PS1_RAM_SIZE);allocations=sounds=0;
        st05__Stg_spawn_player_orbit_shot((StgRec *)r);
        FT_CHECK(allocations==1&&sounds==available);
        FT_CHECK(memcmp(r,want_rec,sizeof want_rec)==0);FT_CHECK(memcmp(e,want_child,sizeof want_child)==0);
        FT_CHECK(memcmp(pl,want_player,sizeof want_player)==0);
    }
    ft_hook_Pool_take_class60_actor=old_alloc;ft_hook_Sound_queue_command_at=old_sound;memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);free(initial);
}
