/* DATA-OK: synthetic state and instruction-derived values. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>

void st0a__Stg_turning_actor_step(StgRec *);
void st0c__Stg_turning_actor_step(StgRec *);
void st10__Stg_turning_actor_step(StgRec *);
void st11__Stg_turning_actor_step(StgRec *);
#define REC 0x1d0000u
#define PLAYER 0xb51b0u
static int nturn, nsound, nmove, nprobe, nground, nstep, flags;
static int angle[3], limit[3], result[3], sound_id[4], expected_turns;
static s32 turn(SVECTOR *a, SVECTOR *b, s16 ang, s32 lim) {
    int i=nturn++;
    FT_CHECK(i<expected_turns);
    if(i>=expected_turns) return 0;
    FT_CHECK((u8 *)a==ps1ram+REC+0x14 && a->vx==11 && a->vy==-12 && a->vz==13);
    FT_CHECK((u8 *)b==ps1ram+PLAYER+0x14 && b->vx==-21 && b->vy==22 && b->vz==-23);
    FT_CHECK(ang==angle[i] && lim==limit[i]);
    return result[i];
}
static void sound(s16 id, void *p) { FT_CHECK(nsound<4 && id==sound_id[nsound]); FT_CHECK(p==ps1ram+REC+0x14); nsound++; }
static void move(u8 *p,s32 x,s32 y,s32 z) { FT_CHECK(p==ps1ram+REC && x==160 && y==0 && z==0); nmove++; }
static s32 probe(u8 *p) { FT_CHECK(p==ps1ram+REC); nprobe++; return flags; }
static s32 ground(u8 *p) { FT_CHECK(p==ps1ram+REC); nground++; return -123; }
static void step(StgRec *p) { FT_CHECK((u8 *)p==ps1ram+REC); nstep++; }
static u16 r16(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static void w16(u8 *p,int v) { u16 n=(u16)v; memcpy(p,&n,2); }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void timer(u8 *p,int value,int reload,int id) {
    if(value) { if(*p==0) { sound_id[nsound++]=id; *p=reload; } else --*p; }
    else *p=0;
}
static void tick(u8 *p,int reload,int id) {
    if(*p==0) { sound_id[nsound++]=id; *p=reload; } else --*p;
}
void functest_st0a_Stg_turning_actor_step(void) {
    void (*const f[])(StgRec *)={st0a__Stg_turning_actor_step,st0c__Stg_turning_actor_step,st10__Stg_turning_actor_step,st11__Stg_turning_actor_step};
    const int turns[][3]={{0,0,0},{3,4,-2},{-3,4,2},{3,-4,-1}};
    const int collisions[]={0,0xf00,0x3000};
    u8 *saved=malloc(PS1_RAM_SIZE), model[sizeof(StgRec)];
    unsigned n, mode, enabled, lock, t, timer_case, collision;
    FT_CHECK(saved!=NULL); if(!saved) return; memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(n=0;n<4;n++) for(mode=0;mode<4;mode++) for(enabled=0;enabled<2;enabled++)
    for(lock=0;lock<2;lock++) for(t=0;t<4;t++) for(timer_case=0;timer_case<3;timer_case++)
    for(collision=0;collision<3;collision++) {
        u8 *r=ps1ram+REC; int yaw=0xffa, off=0x17, a=0, b=0, count=0, exsound, exmove=0, exprobe=0, exground=0, exstep=0;
        memset(r,0,sizeof(StgRec)); memset(ps1ram+PLAYER,0,0x100);
        w16(r+0x14 /* PS1-layout */,11); w16(r+0x16 /* PS1-layout */,-12); w16(r+0x18 /* PS1-layout */,13);
        w16(ps1ram+PLAYER+0x14,-21); w16(ps1ram+PLAYER+0x16,22); w16(ps1ram+PLAYER+0x18,-23);
        r[3] /* PS1-layout */=(u8)mode; r[0xe] /* PS1-layout */=0xfd; w16(r+0x56 /* PS1-layout */,yaw); w16(r+0x32c /* PS1-layout */,off);
        r[0x330] /* PS1-layout */=timer_case==0?0:timer_case==1?1:128; r[0x331] /* PS1-layout */=r[0x330] /* PS1-layout */;
        r[0x332] /* PS1-layout */=enabled?0x10:0; r[0x336] /* PS1-layout */=lock?8:0;
        memcpy(model,r,sizeof model); flags=collisions[collision]; nsound=0;
        result[0]=turns[t][0]; result[1]=turns[t][1]; result[2]=turns[t][2];
        if((mode==0 || mode==1) && enabled) {
            if(mode==0 || !lock) { a=result[count]; angle[count]=yaw; limit[count++]=mode==0?6:12; }
            if(mode==1) yaw=(yaw+a)&0xfff;
            b=result[count]; angle[count]=(yaw+off)&0xfff; limit[count++]=12;
            if(mode==0) yaw=(yaw+a)&0xfff;
            w16(model+0x56,yaw); timer(model+0x330,a,24,0xdb); timer(model+0x331,b,8,0xdc);
            if(mode==0 || a) { angle[count]=(yaw+off)&0xfff; limit[count]=(a*b>0)?6:24; b=result[count++]; }
            off=(off+b)&0xfff; w16(model+0x32c,off);
            if(mode==1) {
                w16(model+0x44,160); tick(model+0x330,16,0xdb); exmove=exprobe=1;
                if(!(flags&0x3000)) { w16(model+0x16,-123); w32(model+0x20,(u32)-123<<16); exground=1; }
                if(flags&0xf00) { model[9]=4; w16(model+0x32e,60); } else exstep=1;
            } else exstep=1;
        } else if(mode==2) {
            yaw=(yaw-3)&0xfff; w16(model+0x56,yaw);
            b=result[count]; angle[count]=(yaw+off)&0xfff; limit[count++]=12;
            timer(model+0x331,b,8,0xdc);
            angle[count]=(yaw+off)&0xfff; limit[count]=(b*(-3)>0)?6:24; b=result[count++];
            off=(off+b)&0xfff; w16(model+0x32c,off); w16(model+0x44,160);
            tick(model+0x330,24,0xdb); exmove=exstep=1;
        }
        exsound=nsound; nsound=nturn=nmove=nprobe=nground=nstep=0; expected_turns=count;
        ft_hook_Bearing_step_yaw=turn; ft_hook_Sound_queue_command_at=sound; ft_hook_Actor_move_by_heading=move;
        ft_hook_Contact_move_actor=probe; ft_hook_Record_height_probe=ground; ft_hook_stage34_step=step;
        f[n]((StgRec *)r);
        ft_hook_Bearing_step_yaw=NULL; ft_hook_Sound_queue_command_at=NULL; ft_hook_Actor_move_by_heading=NULL;
        ft_hook_Contact_move_actor=NULL; ft_hook_Record_height_probe=NULL; ft_hook_stage34_step=NULL;
        FT_CHECK(nturn==count && nsound==exsound && nmove==exmove && nprobe==exprobe && nground==exground && nstep==exstep);
        FT_CHECK(memcmp(r,model,sizeof model)==0);
        FT_CHECK(r16(r+0x56 /* PS1-layout */)==r16(model+0x56));
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
