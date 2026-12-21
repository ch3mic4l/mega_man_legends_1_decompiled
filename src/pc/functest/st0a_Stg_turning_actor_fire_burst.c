/* DATA-OK: synthetic state records and instruction-derived constants. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st0a__Stg_turning_actor_fire_burst(StgRec *);
void st0c__Stg_turning_actor_fire_burst(StgRec *);
void st10__Stg_turning_actor_fire_burst(StgRec *);
void st11__Stg_turning_actor_fire_burst(StgRec *);
#define REC 0x1d0000u
#define SHOT 0x1d1000u
#define FX 0x1d2000u
#define PLAYER 0xb51b0u
#define SIZE 0x400u
static int has_shot, has_fx, hit, allocs, effects, sounds, moves, probes, anims;
static u8 *allocate(void) { allocs++; return has_shot ? ps1ram+SHOT : NULL; }
static void sound(s16 id, void *pos) { sounds++; FT_CHECK(id==0xdd && pos==ps1ram+REC+0x14); }
static long long generic(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_2304 && (u8 *)(intptr_t)a==ps1ram+REC && c==0);
    FT_CHECK(b==0 || b==1); anims++; return 0;
}
static long long debris(int kind,long long a,long long b,long long c) {
    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_31618); effects++;
    return has_fx ? (long long)(intptr_t)(ps1ram+FX) : 0;
}
static void move(s16 *pos,s32 *fix,s32 angle,s32 a,s32 b,s32 c) {
    FT_CHECK(angle==0x123 && b==0 && c==0);
    FT_CHECK(a==(moves==0?0xc00:0x2000));
    FT_CHECK(pos[0]==10 && pos[1]==20 && pos[2]==30);
    FT_CHECK(fix[0]==10*65536 && fix[1]==20*65536 && fix[2]==30*65536);
    moves++;
}
static s32 probe(u8 *r,u8 *p,SVECTOR *a,VECTOR *b,s32 angle) {
    probes++; FT_CHECK(r==ps1ram+REC && p==ps1ram+PLAYER && angle==0x123);
    FT_CHECK(a->vx==7 && a->vy==8 && a->vz==9); b->vx=0x777; return hit?2:0;
}
static void w16(u8 *p,unsigned n) { u16 v=(u16)n; memcpy(p,&v,2); }
static void w32(u8 *p,u32 n) { memcpy(p,&n,4); }
void functest_st0a_Stg_turning_actor_fire_burst(void) {
    void (*const f[])(StgRec *)={st0a__Stg_turning_actor_fire_burst,st0c__Stg_turning_actor_fire_burst,st10__Stg_turning_actor_fire_burst,st11__Stg_turning_actor_fire_burst};
    u8 *saved=malloc(PS1_RAM_SIZE),r[SIZE],s[SIZE],p[0x100],x[0x48]; unsigned n,mode,a,e,h;
    FT_CHECK(saved!=NULL); if(!saved) return; memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(n=0;n<4;n++) for(mode=0;mode<7;mode++) for(a=0;a<2;a++) for(e=0;e<2;e++) for(h=0;h<2;h++) {
        memset(ps1ram+REC,0,SIZE); memset(ps1ram+SHOT,0,SIZE); memset(ps1ram+PLAYER,0,0x100); memset(ps1ram+FX,0,0x48);
        ps1ram[REC+0x330]=0xaa; ps1ram[REC+0x334]=7; ps1ram[REC+0x335]=8; ps1ram[REC+0x336]=0x10;
        w16(ps1ram+REC+0x56,0x100); w16(ps1ram+REC+0x32c,0x23);
        w16(ps1ram+REC+0x188,10); w16(ps1ram+REC+0x18a,85); w16(ps1ram+REC+0x18c,30);
        w16(ps1ram+REC+0x310,7); w16(ps1ram+REC+0x312,8); w16(ps1ram+REC+0x314,9);
        w16(ps1ram+SHOT+0x1a,0x4567);
        if(mode<3) { ps1ram[REC+0xac]=1; ps1ram[REC+0xad]=0; }
        if(mode==1 || mode==2) ps1ram[REC+0x33b]=1;
        if(mode>=4) ps1ram[REC+0xa7]=255;
        if(mode==6) ps1ram[REC+0x33a]=1;
        memcpy(r,ps1ram+REC,SIZE); memcpy(s,ps1ram+SHOT,SIZE); memcpy(p,ps1ram+PLAYER,sizeof p); memcpy(x,ps1ram+FX,sizeof x);
        r[0x330]=0;
        if(mode==0) {
            r[0xad]=1;
            if(a) {
                s[0]=3; s[2]=1; s[15]=3; w16(s+0x14,10); w16(s+0x16,20); w16(s+0x18,30);
                w32(s+0x1c,10u<<16); w32(s+0x20,20u<<16); w32(s+0x24,30u<<16);
                w16(s+0x44,0); w16(s+0x46,0x3000); w16(s+0x48,0); w16(s+0x4a,1);
                memcpy(p+0xc4,s+0x14,8); w16(p+0xc6,100);
                w32(r+0x318,10u<<16); w32(r+0x31c,20u<<16); w32(r+0x320,30u<<16);
                if(e) { x[0]=3; x[2]=15; x[3]=3; x[12]=1; w16(x+0x1c,10); w16(x+0x1e,20); w16(x+0x20,30); }
            }
        } else if(mode==1 || mode==2 || mode>=4) {
            w32(r+0x318,0x777);
            if(mode<3) r[0x33b]--;
            if((mode<3 && !h) || (mode>=4 && (!h || mode==6))) {
                r[0xac]=r[0xad]=0; r[9]=7; r[10]=8; r[0x33b]=30;
            } else if(mode>=4 && h) { r[0xac]=1; r[0xad]=0; r[0x336]|=4; r[0x33a]--; }
        }
        has_shot=a; has_fx=e; hit=h; allocs=effects=sounds=moves=probes=anims=0;
        ft_hook_Pool_take_class60_actor=allocate; ft_hook_Sound_queue_command_at=sound; ft_hook_Position_add_rotated_offset=move;
        ft_hook_Actor_probe_player_direction=probe; ft_gen_hook=generic; ft_hook_debris=debris;
        f[n]((StgRec *)(ps1ram+REC));
        ft_hook_Pool_take_class60_actor=NULL; ft_hook_Sound_queue_command_at=NULL; ft_hook_Position_add_rotated_offset=NULL;
        ft_hook_Actor_probe_player_direction=NULL; ft_gen_hook=NULL; ft_hook_debris=NULL;
        FT_CHECK(allocs==(mode==0) && sounds==(mode==0 && a) && moves==2*(int)(mode==0 && a));
        FT_CHECK(effects==(mode==0 && a) && probes==(mode==1 || mode==2 || mode>=4));
        FT_CHECK(anims==(mode==0 || ((mode==1 || mode==2) && !h) || (mode>=4 && (!h || mode==6))));
        FT_CHECK(memcmp(r,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(s,ps1ram+SHOT,SIZE)==0);
        FT_CHECK(memcmp(p,ps1ram+PLAYER,sizeof p)==0); FT_CHECK(memcmp(x,ps1ram+FX,sizeof x)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
