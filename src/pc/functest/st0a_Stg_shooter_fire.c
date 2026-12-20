/* DATA-OK: synthetic records and instruction-derived constants. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st0a__Stg_shooter_fire(StgRec *);
void st0c__Stg_shooter_fire(StgRec *);
void st10__Stg_shooter_fire(StgRec *);
void st11__Stg_shooter_fire(StgRec *);
#define REC 0x1d0000u
#define SHOT 0x1d1000u
#define FX 0x1d2000u
#define PLAYER 0xb51b0u
#define SIZE 0x400u
static int allocates,hit,hasfx,turns,allocs,sounds,probes,aims,fxcalls,coscalls,sincalls;
static u8 *allocate(void) { allocs++; return allocates?ps1ram+SHOT:NULL; }
static void sound(s16 id, void *pos) { sounds++; FT_CHECK(id==0x148 && pos==ps1ram+REC+0x14); }
static s32 turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    turns++; FT_CHECK(a->vx==100 && a->vy==200 && a->vz==300);
    FT_CHECK(b->vx==400 && b->vy==500 && b->vz==600); FT_CHECK(base==0x35 && lim==0x10); return 7;
}
static s32 probe(u8 *obj,u8 *pl,SVECTOR *a,VECTOR *b,s32 angle) {
    probes++; FT_CHECK(obj==ps1ram+REC && pl==ps1ram+PLAYER && angle==0x3c);
    FT_CHECK(a->vx==2 && a->vy==3 && a->vz==4); b->vx=11; b->vy=-12; b->vz=13; return hit?2:0;
}
static void aim(u8 *obj,PL_WORK *pl,s32 speed,s32 cap,s32 gravity) {
    aims++; FT_CHECK(obj==ps1ram+SHOT && (u8 *)pl==ps1ram+PLAYER);
    FT_CHECK(speed==0 && cap==0 && gravity==0xac);
    FT_CHECK(pl->fC4.x==(hit?400:228) && pl->fC4.y==420 && pl->fC4.z==(hit?600:556));
}
static long long debris(int kind,long long a,long long b,long long c) {
    (void)b; (void)c;
    if(kind==FTG_31618) { fxcalls++; return hasfx?(long long)(intptr_t)(ps1ram+FX):0; }
    if(kind==FTG_RCOS) { coscalls++; FT_CHECK(a==0x83c); return 0x1000; }
    if(kind==FTG_RSIN) { sincalls++; FT_CHECK(a==0x83c); return 0x800; }
    FT_CHECK(0); return 0;
}
static void w16(u8 *p,unsigned x) { u16 v=(u16)x; memcpy(p,&v,2); }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
void functest_st0a_Stg_shooter_fire(void) {
    void (*const f[])(StgRec *)={st0a__Stg_shooter_fire,st0c__Stg_shooter_fire,st10__Stg_shooter_fire,st11__Stg_shooter_fire};
    u8 *saved=malloc(PS1_RAM_SIZE),r[SIZE],s[SIZE],p[0x100],x[0x48]; unsigned n,active,a,h,e;
    FT_CHECK(saved!=NULL); if(!saved) return; memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(n=0;n<4;n++) for(active=0;active<3;active++) for(a=0;a<2;a++) for(h=0;h<2;h++) for(e=0;e<2;e++) {
        memset(ps1ram+REC,0,SIZE); memset(ps1ram+SHOT,0,SIZE); memset(ps1ram+PLAYER,0,0x100); memset(ps1ram+FX,0,0x48);
        w16(ps1ram+REC+0x14,100); w16(ps1ram+REC+0x16,200); w16(ps1ram+REC+0x18,300);
        w16(ps1ram+REC+0x56,0x30); w16(ps1ram+REC+0x322,5); w32(ps1ram+REC+0x80,0x10000);
        w16(ps1ram+REC+0x198,10); w16(ps1ram+REC+0x19a,20); w16(ps1ram+REC+0x19c,30);
        w16(ps1ram+REC+0x34c,2); w16(ps1ram+REC+0x34e,3); w16(ps1ram+REC+0x350,4);
        w32(ps1ram+REC+0x348,h?0x10000:0x100); ps1ram[REC+0x36d]=active==2?255:active;
        w16(ps1ram+PLAYER+0x14,400); w16(ps1ram+PLAYER+0x16,500); w16(ps1ram+PLAYER+0x18,600);
        memcpy(r,ps1ram+REC,SIZE); memcpy(s,ps1ram+SHOT,SIZE); memcpy(p,ps1ram+PLAYER,sizeof p); memcpy(x,ps1ram+FX,sizeof x);
        if(active) {
            w16(r+0x322,12); /* PS1-layout */
            if(a) {
                s[0]=3; s[2]=1; s[4]=0; s[15]=3; w16(s+0x14,10); w16(s+0x16,20); w16(s+0x18,30);
                w32(s+0x1c,10u<<16); w32(s+0x20,20u<<16); w32(s+0x24,30u<<16);
                memcpy(p+0xc4,p+0x14,8); w16(p+0xc4,h?400:228); w16(p+0xc6,420); w16(p+0xc8,h?600:556);
                memcpy(r+0xc4,r+0x190,8); w32(r+0x354,11); w32(r+0x358,(u32)-12); w32(r+0x35c,13);
                if(!h) w32(r+0x80,0x100); /* PS1-layout */
                if(e) { x[0]=3; x[2]=0x83; x[3]=0; w16(x+0x1c,10); w16(x+0x1e,20); w16(x+0x20,30); }
            }
            r[0x36e]=0x46; r[0x36d]--; r[9]=2;
        }
        allocates=a; hit=h; hasfx=e; turns=allocs=sounds=probes=aims=fxcalls=coscalls=sincalls=0;
        ft_hook_Pool_take_class60_actor=allocate; ft_hook_Sound_queue_command_at=sound; ft_hook_Bearing_step_yaw=turn;
        ft_hook_Actor_probe_player_direction=probe; ft_hook_Math_aim_at_target_with_lead=aim; ft_hook_debris=debris;
        f[n]((StgRec *)(ps1ram+REC));
        ft_hook_Pool_take_class60_actor=NULL; ft_hook_Sound_queue_command_at=NULL; ft_hook_Bearing_step_yaw=NULL;
        ft_hook_Actor_probe_player_direction=NULL; ft_hook_Math_aim_at_target_with_lead=NULL; ft_hook_debris=NULL;
        FT_CHECK(turns==(int)(active!=0) && allocs==(int)(active!=0));
        FT_CHECK(sounds==(int)((active!=0)*a) && probes==(int)((active!=0)*a) && aims==(int)((active!=0)*a) && fxcalls==(int)((active!=0)*a));
        FT_CHECK(coscalls==(int)((active!=0)*a*!h) && sincalls==(int)((active!=0)*a*!h));
        FT_CHECK(memcmp(r,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(s,ps1ram+SHOT,SIZE)==0);
        FT_CHECK(memcmp(p,ps1ram+PLAYER,sizeof p)==0); FT_CHECK(memcmp(x,ps1ram+FX,sizeof x)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
