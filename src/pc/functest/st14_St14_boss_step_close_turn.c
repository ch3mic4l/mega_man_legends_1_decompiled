/* DATA-OK: synthetic record. Assembly model of all early exits, unsigned
 * distance/timer gates, countdown/reload stores, frame events and final
 * motion. Each call is recorded with its complete pre-call record image. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st14__St14_boss_step_close_turn(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
#define TURN (-1)
#define MOVE (-2)
#define SOUND (-3)
typedef struct { int id; long long a, b, c, d; u8 image[SIZE]; } Call;
static u8 expected[SIZE]; static Call calls[6];
static unsigned count, seen; static s32 hit, delta;
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static u16 u16at(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static void p32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static u32 u32at(unsigned o) { u32 v; memcpy(&v, expected + o, 4); return v; }
static long long ptr(unsigned off) { return (long long)(intptr_t)(ps1ram + BASE + off); }
static void logcall(int id, long long a, long long b, long long c, long long d) {
    Call *p = &calls[count++]; FT_CHECK(count <= 6); p->id=id; p->a=a; p->b=b; p->c=c; p->d=d; memcpy(p->image,expected,SIZE);
}
static void consume(int id, long long a, long long b, long long c, long long d) {
    FT_CHECK(seen < count);
    if (seen < count) { Call *p=&calls[seen++]; FT_CHECK(id==p->id && a==p->a && b==p->b && c==p->c && d==p->d); FT_CHECK(memcmp(ps1ram+BASE,p->image,SIZE)==0); }
}
static long long hook(int id,long long a,long long b,long long c) { consume(id,a,b,c,0); return hit; }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d) { consume(TURN,(intptr_t)a,(intptr_t)b,c,d); return delta; }
static void move(u8 *a,s32 b,s32 c,s32 d) { consume(MOVE,(intptr_t)a,b,c,d); }
static void sound(s16 a,void *b) { consume(SOUND,a,(intptr_t)b,0,0); }
static void model(void) {
    u16 n, m;
    logcall(FTG_ST14_F934,ptr(0),0,0,0); if (hit) return;
    logcall(TURN,ptr(0x14),(intptr_t)(ps1ram+0xB51C4),(s16)u16at(0x56),0x10);
    p16(0x56,(u16)(((u32)u16at(0x56)+(u32)delta)&0xFFF));
    if (u32at(0x564)>=0x600) { logcall(FTG_ST14_F900,ptr(0),0,0,0); return; }
    n=u16at(0x56A);
    if (n) p16(0x56A,(u16)(n-1));
    else if (u32at(0x80)<=0x15F90) { logcall(FTG_ST14_F8E4,ptr(0),0,0,0); return; }
    m=u16at(0x568);
    if (m==0) {
        if (u16at(0x6E)!=0) { logcall(FTG_ST14_F8B8,ptr(0),0,0,0); return; }
        p16(0x568,0x72);
    } else p16(0x568,(u16)(m-1));
    if (expected[0xA4]==12 || expected[0xA4]==42) {
        logcall(FTG_398F8,ptr(0x14),30,((long long)100<<32)|4000,0);
        logcall(SOUND,0x198,ptr(0x14),0,0);
    }
    logcall(MOVE,ptr(0),(s16)u16at(0x44),(s16)u16at(0x46),(s16)u16at(0x48));
}
void functest_st14_St14_boss_step_close_turn(void) {
    static const s32 hits[]={0,1,-1}, deltas[]={0,1,-1,0x12345678};
    static const u32 distances[]={0,0x15F90,0x15F91,0xFFFFFFFFu}, counters[]={0,0x5FF,0x600,0x601,0xFFFFFFFFu};
    static const u16 timers[]={0,1,0xFFFF}; static const u8 frames[]={0,11,12,13,41,42,43,255};
    u8 saved[SIZE]; FtGenHook *old=ft_gen_hook,*oldfx=ft_hook_debris; FtTurn *oldturn=ft_hook_Bearing_step_yaw;
    FtMove *oldmove=ft_hook_Actor_move_by_heading; FtSound *oldsound=ft_hook_Sound_queue_command_at;
    unsigned h,c,n,d,m,p,k,i;
    memcpy(saved,ps1ram+BASE,SIZE); ft_gen_hook=hook; ft_hook_debris=hook; ft_hook_Bearing_step_yaw=turn; ft_hook_Actor_move_by_heading=move; ft_hook_Sound_queue_command_at=sound;
    for(h=0;h<3;h++) for(c=0;c<5;c++) for(n=0;n<3;n++) for(d=0;d<4;d++) for(m=0;m<3;m++) for(p=0;p<3;p++) for(k=0;k<8;k++) {
        unsigned seed=h+c+n+d+m+p+k;
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43+seed*31+(i>>3));
        hit=hits[h]; delta=deltas[seed&3]; p32(0x564,counters[c]); p32(0x80,distances[d]); p16(0x56A,timers[n]); p16(0x568,timers[m]); p16(0x6E,timers[p]); expected[0xA4]=frames[k];
        memcpy(ps1ram+BASE,expected,SIZE); count=seen=0; model(); st14__St14_boss_step_close_turn((StgRec *)(ps1ram + BASE));
        FT_CHECK(seen==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=old; ft_hook_debris=oldfx; ft_hook_Bearing_step_yaw=oldturn; ft_hook_Actor_move_by_heading=oldmove; ft_hook_Sound_queue_command_at=oldsound; memcpy(ps1ram+BASE,saved,SIZE);
}
