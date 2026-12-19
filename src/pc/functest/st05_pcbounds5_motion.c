/* DATA-OK: invented inputs. Literal assembly oracles 8011777C..801178E8
 * and 80118090..80118228. Full call-time/final RAM and scratch images;
 * exact entry/hook restoration. Far controls are synthetic only. */
#include "fullmem.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include <stdint.h>
void st05__St05_step_delayed_waypoint_walk(StgRec *);
void st05__St05_step_paprika_camera_hold(StgRec *);
static FmImg saved,initial,want,got,at[8],control;
static unsigned rec,mutate,ncall,seen,dist;static s32 turnret;
static int kinds[8];static long long aa[8][4],rr[8];static s32 look[3];
enum { BEAR=1, TURN, MOVE, CAM, DIST };
static s32 lh(const u8 *p){return (s16)((unsigned)p[0]|(unsigned)p[1]<<8);} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static u32 lw(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static void sh(u8 *p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static void sw(u8 *p,u32 v){sh(p,v);sh(p+2,v>>16);} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static void effect(u8 *p,int k){
    if(!mutate)return;
    p[rec+9]^=0x73;p[rec+10]^=0x31;p[rec+0x56]^=0x63; /* PS1-layout */
    p[rec+0x14]^=0x19;p[rec+0x18]^=0x29;p[0x131860]^=0x39;p[0x131864]^=0x49; /* PS1-layout */
    p[0xB51C4]^=0x21;p[0xB51C6]^=0x31;p[0xB51C8]^=0x41;p[0xA396C]^=(u8)k; /* PS1-layout */
}
static long long call(int k,long long a,long long b,long long c,long long d){
    long long r=k==BEAR?(ncall==0?-700:1703):k==TURN?turnret:k==DIST?(long long)dist:k==FTG_RCOS?-4095:k==FTG_RSIN?2047:0;
    FT_CHECK(ncall<8);kinds[ncall]=k;aa[ncall][0]=a;aa[ncall][1]=b;aa[ncall][2]=c;aa[ncall][3]=d;rr[ncall]=r;
    fm_copy(&at[ncall++],&want);effect(want.ram,k);return r;
}
static long long hook4(int k,long long a,long long b,long long c,long long d){
    unsigned i=seen++;FT_CHECK(i<ncall);if(i>=ncall)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i][0] && b==aa[i][1] && c==aa[i][2] && d==aa[i][3]);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return rr[i];
}
static unsigned off(const void *p){return (const u8*)p-ps1ram;}
static long long generic(int k,long long a,long long b,long long c){if(k==FTG_22A8)a=off((void*)(uintptr_t)a);return hook4(k,a,b,c,0);}
static s32 bearing(SVECTOR *a,SVECTOR *b){return (s32)hook4(BEAR,off(a),off(b),0,0);}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d){return (s32)hook4(TURN,off(a),off(b),c,d);}
static void move(u8 *p,s32 a,s32 b,s32 c){hook4(MOVE,off(p),a,b,c);}
static void camera(s32 *p,s32 a,s32 b,s32 c){FT_CHECK(p[0]==look[0] && p[1]==look[1] && p[2]==look[2]);hook4(CAM,0,a,b,c);} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static u32 distance(StgPos *a,StgPos *b){return (u32)hook4(DIST,off(a),off(b),0,0);}
static void waypoint(void){
    u8 *p=want.ram;unsigned s=p[rec+10];s32 x,z,t; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    if(s==0){p[rec+10]++;p[rec+0xAC]=0x12;sh(p+rec+0x36C,0x10);} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    else if(s==1){sh(p+rec+0x36C,lh(p+rec+0x36C)-1);if(lh(p+rec+0x36C)<0){p[rec+0xAC]=1;sh(p+rec+0x44,0x38);sh(p+rec+0x64,0x20);p[rec+10]++;}} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    else if(s==2){
        if(p[rec+0xA6])call(FTG_A008,0x111,0,0,0); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        t=(s32)call(TURN,rec+0x14,0x131860,lh(p+rec+0x56),lh(p+rec+0x64)); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        sh(p+rec+0x56,(lh(p+rec+0x56)+t)&0xFFF); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        call(MOVE,rec,lh(p+rec+0x44),lh(p+rec+0x46),lh(p+rec+0x48)); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        x=lh(p+rec+0x14)-lh(p+0x131860);z=lh(p+rec+0x18)-lh(p+0x131864); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        if(x*x+z*z<0x800){p[rec+0xAC]=0;sh(p+rec+0x44,0);p[rec+10]++;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    }
}
static void hold(void){
    u8 *p=want.ram;s32 b,a,t;unsigned i;
    p[0xC4C49]=255;p[0xC4C48]=1; /* PS1-layout */
    for(i=0;i<3;i++)look[i]=(lh(p+rec+0x180+i*2)+lh(p+0xB51C4+i*2))>>1; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    look[1]-=0x60;b=(s32)call(BEAR,0xB51C4,rec+0x14,0,0);a=(s32)call(BEAR,rec+0x14,0xB51C4,0,0);
    call(CAM,0,0x180,b-0x500,(s32)lw(p+0xA396C)); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    t=(s32)call(TURN,rec+0x14,0xB51C4,lh(p+rec+0x56),0x80);sh(p+rec+0xB4,t); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    call(FTG_22A8,rec,0x14,0,0);
    if((u32)call(DIST,0xB51C4,rec+0x14,0,0)<0x80){
        sw(p+rec+0x348,1);t=(s32)call(FTG_RCOS,a,0,0,0);sw(p+0x1380AC,(-(t*0xA8))>>10); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        t=(s32)call(FTG_RSIN,a,0,0,0);sw(p+0x138098,(-(t*0xA8))>>10); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    }else sw(p+rec+0x348,0); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    p[rec+9]++; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
}
static void run(unsigned which){
    static const u8 states[]={0,1,2,3,255};static const u16 timers[]={0,1,0x8000,0xFFFF};
    static const s16 deltas[]={0,45,46,1000};static const u32 distances[]={0,127,128,0xFFFFFFFF};
    static const s32 turns[]={0,-111,0x10007};
    unsigned place,a,b,c,d,cases=0,controls=0,i;
    FtGenHook *oldgen=ft_gen_hook,*oldtrig=ft_hook_debris;FtBearing *oldbear=ft_hook_Bearing_between_svec;
    FtTurn *oldturn=ft_hook_Bearing_step_yaw;FtMove *oldmove=ft_hook_Actor_move_by_heading;
    FtCamHoldHook *oldcam=ft_hook_camera_hold;FtStgDistance *olddist=ft_hook_Stg_distance_3s16;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=generic;ft_hook_debris=generic;
    ft_hook_Bearing_between_svec=bearing;ft_hook_Bearing_step_yaw=turn;ft_hook_Actor_move_by_heading=move;
    ft_hook_camera_hold=camera;ft_hook_Stg_distance_3s16=distance;
    for(place=0;place<2;place++)for(mutate=0;mutate<2;mutate++)for(a=0;a<5;a++)for(b=0;b<4;b++)for(c=0;c<4;c++)for(d=0;d<3;d++){
        rec=0x170000+place*0x10004;fm_load(&initial);ps1ram[rec+10]=states[a];sh(ps1ram+rec+0x36C,timers[b]);
        ps1ram[rec+0xA6]=d==0?0:d==1?1:255;ps1ram[rec+9]=a==0?255:17;
        sh(ps1ram+rec+0x14,200+deltas[c]);sh(ps1ram+rec+0x18,200);
        sh(ps1ram+0x131860,200);sh(ps1ram+0x131864,200);
        for(i=0;i<3;i++){sh(ps1ram+rec+0x180+i*2,a&1?-32768:32767);sh(ps1ram+0xB51C4+i*2,c&1?-301:300);}
        sh(ps1ram+rec+0x56,d?0x8001:0x7FFF);turnret=turns[d];dist=distances[c];
        fm_save(&want);ncall=seen=0;if(which)hold();else waypoint();
        if(which)st05__St05_step_paprika_camera_hold((StgRec*)(ps1ram+rec));else st05__St05_step_delayed_waypoint_walk((StgRec*)(ps1ram+rec));
        FT_CHECK(seen==ncall);fm_save(&got);FT_CHECK(fm_cmp("st05 motion","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==960);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=oldgen;ft_hook_debris=oldtrig;ft_hook_Bearing_between_svec=oldbear;ft_hook_Bearing_step_yaw=oldturn;
    ft_hook_Actor_move_by_heading=oldmove;ft_hook_camera_hold=oldcam;ft_hook_Stg_distance_3s16=olddist;
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st05_St05_step_delayed_waypoint_walk(void){run(0);}
void functest_st05_St05_step_paprika_camera_hold(void){run(1);}
