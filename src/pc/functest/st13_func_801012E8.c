/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Contact timer/cooldown and unsigned-distance gates; random threshold 7;
 * timer underflow/reset/early return; signed angle branches and sound ==2.
 * All six cone arguments and four move arguments are logged with call images;
 * helper-written velocities and move-written sound state exercise reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__func_801012E8(StgRec *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c, d, e, f; u8 image[WIN]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
static u16 h(u32 p) { u16 v; memcpy(&v, ram+p, 2); return v; }
static void sh(u32 p, u32 v) { u16 x=(u16)v; memcpy(ram+p, &x, 2); }
static void sw(u32 p, u32 v) { memcpy(ram+p, &v, 4); }
static u32 off(long long p) { return p ? (u32)((u8 *)(intptr_t)p-ps1ram) : 0; }
static void record(int kind, u32 a, u32 b, u32 c) {
    FT_CHECK(count < MAXEV);
    if (count < MAXEV) {
        Event *e=&logs[which][count]; e->kind=kind; e->a=a; e->b=b; e->c=c;
        memcpy(e->image, ram+R-16, WIN);
    }
    count++;
}

#define PL 0xB51B0u
#define TURN 5000
#define CONE 5001
#define MOVE 5002
#define SOUND 5003
static u8 saved[PS1_RAM_SIZE];
static s32 turn_result,cone_result;
static u32 random_result;
static u8 sound_after;
static u32 w(u32 p) { u32 v; memcpy(&v,ram+p,4); return v; }
static long long event(int kind,u32 a,u32 b,u32 c,u32 d,u32 e,u32 f) {
    record(kind,a,b,c);
    if(count<=MAXEV) { Event *v=&logs[which][count-1]; v->d=d; v->e=e; v->f=f; }
    if(mode) {
        if(kind==TURN) sh(PL+0x56,0x8001);
        if(kind==FTG_ST13_1B28 || kind==FTG_ST13_1BF8) { sh(R+0x44,0x8000); sh(R+0x46,0x7FFF); sh(R+0x48,0xFFFF); }
        if(kind==MOVE) { ram[R+0xA4]=sound_after; sh(R+0x16,h(R+0x16)^0x1234); }
        if(kind==FTG_ST13_1C4C || kind==FTG_ST13_1C94) { ram[R+8]^=0xA5; sh(R+0x514,0xC3A5); }
    }
    return kind==TURN?turn_result:kind==CONE?cone_result:kind==FTG_RAND?(s32)random_result:0;
}
#define EV(k,a,b,c) event(k,a,b,c,0,0,0)
static long long hook(int kind,long long a,long long b,long long c) { return EV(kind,kind==FTG_RAND?0:off(a),(u32)b,(u32)c); }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d) { return (s32)event(TURN,off((intptr_t)a),off((intptr_t)b),(u32)(s32)c,(u32)d,0,0); }
static s32 cone(VECTOR *a,s32 b,s32 c,VECTOR *d,s32 e,s32 f) { return (s32)event(CONE,off((intptr_t)a),(u32)b,(u32)c,off((intptr_t)d),(u32)e,(u32)f); }
static void move(u8 *a,s32 b,s32 c,s32 d) { event(MOVE,off((intptr_t)a),(u32)b,(u32)c,(u32)d,0,0); }
static void sound(s16 a,void *b) { EV(SOUND,(u32)(s32)a,off((intptr_t)b),0); }
static void model_move(void) { event(MOVE,R,(u32)(s32)(s16)h(R+0x44),(u32)(s32)(s16)h(R+0x46),(u32)(s32)(s16)h(R+0x48),0,0); }
static void model(void) {
    u32 angle,other,timer; s16 diff,mag;
    event(TURN,R+0x14,PL+0x14,(u32)(s32)(s16)h(R+0x56),32,0,0);
    angle=(h(R+0x56)+(u32)turn_result)&4095; sh(R+0x56,angle);
    event(CONE,R+0x1C,angle,1024,PL+0x1C,(u32)(s32)(s16)h(PL+0x56),2048);
    if(ram[R+6]&0x80) { if(h(R+0x518)<30) sh(R+0x518,h(R+0x518)+1); }
    else sh(R+0x518,0);
    if(h(R+0x516)!=0) sh(R+0x516,h(R+0x516)-1);
    else if(h(R+0x518)>=30 && w(R+0x80)<=640000 && cone_result!=0) {
        EV(FTG_RAND,0,0,0); EV((random_result&15)<7?FTG_ST13_1C4C:FTG_ST13_1C94,R,0,0); return;
    }
    timer=(h(R+0x514)-1)&65535; sh(R+0x514,timer);
    if(timer==0) {
        if(w(R+0x4F0)==0) { EV(FTG_ST13_1BF8,R,0,0); model_move(); return; }
        sh(R+0x514,60);
    }
    angle=h(R+0x56); other=h(R+0x5E); diff=(s16)(angle-other); mag=diff<0?(s16)-diff:diff;
    EV(FTG_ST13_1B28,R,mag<17?2:(s16)angle>(s16)other?7:8,0); model_move();
    if(ram[R+0xA4]==2) EV(SOUND,0x1B8,R+0x14,0);
}
static void exercise(unsigned flags,u16 contact,u16 cool,u32 distance,s32 near,u32 rng,u16 timer,u32 busy,u16 angle,u16 other,s32 delta,unsigned a4,unsigned m,unsigned seed) {
    unsigned i;
    for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+seed*17+m*131);
    initial[R+6]=(u8)flags; initial[R+0xA4]=(u8)a4; ram=initial;
    sh(R+0x518,contact); sh(R+0x516,cool); sh(R+0x514,timer); sw(R+0x4F0,busy); sw(R+0x80,distance);
    sh(R+0x56,angle); sh(R+0x5E,other); sh(PL+0x56,seed&1?0x7FFF:0xFFFF);
    memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs);
    mode=m; turn_result=delta; cone_result=near; random_result=rng; sound_after=seed&1?2:0x82;
    ram=expected; which=0; count=0; model(); model_count=count;
    ram=ps1ram; which=1; count=0; st13__func_801012E8((StgRec *)(ps1ram+R));
    FT_CHECK(count==model_count); FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0); FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
}
void functest_st13_func_801012E8(void) {
    static const u8 flags[]={0,0x7F,0x80,0xFF},a4s[]={0,2,255};
    static const u16 contact[]={0,1,28,29,30,31,0x7FFF,0x8000,0xFFFF},cool[]={0,1,0xFFFF},timers[]={0,1,2,0xFFFF};
    static const u32 distances[]={0,639999,640000,640001,0x7FFFFFFF,(1u<<31),(u32)-1},busy[]={0,1,(1u<<31)};
    static const s32 cones[]={0,1,-1},deltas[]={-32768,-1,0,1,32767,0x12345678};
    static const u16 pairs[][2]={{0,0},{16,0},{17,0},{0,16},{0,17},{4095,0},{0,4095},{0,0x8000},{4095,0x8FFF},{0,0x7FFF},{4095,0xFFFF},{0,65520},{16,65535},{0xFFFF,0x7FFF}};
    unsigned i,j,k,l,n,t,m,seed=0; FtGenHook *oldhook=ft_gen_hook; FtTurn *oldturn=ft_hook_func_80031BEC; FtCone *oldcone=ft_hook_func_80031DCC; FtMove *oldmove=ft_hook_func_8002FEA4; FtSound *oldsound=ft_hook_func_8001A050;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial);
    ft_gen_hook=hook; ft_hook_func_80031BEC=turn; ft_hook_func_80031DCC=cone; ft_hook_func_8002FEA4=move; ft_hook_func_8001A050=sound;
    for(m=0;m<2;m++) {
        for(i=0;i<4;i++) for(j=0;j<9;j++) for(k=0;k<3;k++) for(l=0;l<7;l++) for(n=0;n<3;n++) {
            exercise(flags[i],contact[j],cool[k],distances[l],cones[n],seed&15,2,1,0xFFFF,0x8000,0,2,m,seed); seed++;
        }
        for(i=0;i<16;i++) exercise(0x80,29,0,640000,1,0x12340000u+i,1,0,4095,0,0,2,m,i);
        for(i=0;i<4;i++) for(j=0;j<3;j++) for(k=0;k<14;k++) for(l=0;l<3;l++) exercise(0,0,0,0,0,0,timers[i],busy[j],pairs[k][0],pairs[k][1],0,a4s[l],m,i+j+k+l);
        for(i=0;i<6;i++) for(t=0;t<14;t++) exercise(0,0,1,0,0,0,2,1,pairs[t][0],pairs[t][1],deltas[i],2,m,i+t);
    }
    ft_gen_hook=oldhook; ft_hook_func_80031BEC=oldturn; ft_hook_func_80031DCC=oldcone; ft_hook_func_8002FEA4=oldmove; ft_hook_func_8001A050=oldsound; memcpy(ps1ram,saved,sizeof saved);
}
