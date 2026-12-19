/* DATA-OK: synthetic record. Assembly model of the animation gate, frame events,
 * six collision-mask words, descriptor stores and final steering/motion. Each call is recorded with its complete pre-call record image. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st14__St14_boss_step_charge(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
#define PT 0x180000u
#define DB 0x190000u
#define TURN (-1)
#define MOVE (-2)
#define SOUND (-3)
typedef struct { int id; long long a, b, c, d; u8 image[SIZE]; } Call;
static u8 expected[SIZE]; static Call calls[6];
static unsigned count, seen; static s32 delta;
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
static long long hook(int id,long long a,long long b,long long c) { consume(id,a,b,c,0); return 0; }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d) { consume(TURN,(intptr_t)a,(intptr_t)b,c,d); return delta; }
static void move(u8 *a,s32 b,s32 c,s32 d) { consume(MOVE,(intptr_t)a,b,c,d); }
static void sound(s16 a,void *b) { consume(SOUND,a,(intptr_t)b,0,0); }
static void model(void) {
    unsigned i; u32 blocked=0;
    if (expected[0xA7]) { logcall(FTG_ST14_F888_FORWARD,ptr(0),0,0,0); return; }
    if (expected[0xA4]==0x12) p16(0x44,0x400);
    if (expected[0xA4]==0x15) {
        logcall(SOUND,0x19C,ptr(0x14),0,0);
        p16(0x44,(u16)((u16at(0x56C)+1)*0x140));
        p32(0x54C,ps1ram[DB+expected[2]*16+10]|0x01000000u);
        p32(0x550,ps1ram[DB+expected[2]*16+10]|0x01000000u);
    }
    if (expected[0xA4]==0x20) {
        logcall(SOUND,0x19D,ptr(0x14),0,0);
        logcall(FTG_398F8,ptr(0x14),30,((long long)100<<32)|5000,0);
    }
    for(i=0;i<6;i++) blocked |= u32at(0x51C+i*8)&0x02000000u;
    if (expected[0xA4]==0x28 || blocked) { p16(0x44,0); p32(0x54C,0); p32(0x550,0); }
    if (u16at(0x44)) {
        logcall(TURN,ptr(0x14),(intptr_t)(ps1ram+0xB51C4),(s16)u16at(0x56),0x30);
        p16(0x56,(u16)(((u32)u16at(0x56)+(u32)delta)&0xFFF));
        logcall(MOVE,ptr(0),(s16)u16at(0x44),(s16)u16at(0x46),(s16)u16at(0x48));
    }
}
void functest_st14_St14_boss_step_charge(void) {
    static const u8 gates[]={0,1,0x80,0xFF};
    static const u16 speeds[]={0,1,0x7FFF,0x8000,0xFFFF}, timers[]={0,1,0xFF,0x7FFF,0xFFFF};
    static const s32 deltas[]={0,1,-1,0x12345678};
    u8 saved[SIZE],tables[0x1400],global[4];
    FtGenHook *old=ft_gen_hook,*oldfx=ft_hook_debris; FtTurn *oldturn=ft_hook_Bearing_step_yaw;
    FtMove *oldmove=ft_hook_Actor_move_by_heading; FtSound *oldsound=ft_hook_Sound_queue_command_at;
    unsigned g,k,row,bit,v,t,i,j;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(tables,ps1ram+PT,0x400); memcpy(tables+0x400,ps1ram+DB,0x1000); memcpy(global,ps1ram+0x9884C,4);
    for(i=0;i<256;i++) { u32 p=PS1_A(ps1ram+DB+i*16); memcpy(ps1ram+PT+i*4,&p,4); for(j=0;j<16;j++) ps1ram[DB+i*16+j]=(u8)(i*37+j*19); }
    { u32 p=PS1_A(ps1ram+PT); memcpy(ps1ram+0x9884C,&p,4); }
    ft_gen_hook=hook; ft_hook_debris=hook; ft_hook_Bearing_step_yaw=turn; ft_hook_Actor_move_by_heading=move; ft_hook_Sound_queue_command_at=sound;
    for(g=0;g<4;g++) for(k=0;k<256;k++) for(row=0;row<7;row++) for(bit=0;bit<2;bit++) for(v=0;v<5;v++) {
        unsigned seed=g+k+row+bit+v; t=seed%5;
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43+seed*31+(i>>3));
        for(i=0;i<7;i++) p32(0x51C+i*8,0x01000000u);
        p32(0x51C+row*8,bit?0x02000000u:0x04000000u);
        expected[0xA7]=gates[g]; expected[0xA4]=(u8)k; expected[2]=(u8)(seed*73); p16(0x44,speeds[v]); p16(0x56C,timers[t]); delta=deltas[seed&3];
        memcpy(ps1ram+BASE,expected,SIZE); count=seen=0; model(); st14__St14_boss_step_charge((StgRec *)(ps1ram + BASE));
        FT_CHECK(seen==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=old; ft_hook_debris=oldfx; ft_hook_Bearing_step_yaw=oldturn; ft_hook_Actor_move_by_heading=oldmove; ft_hook_Sound_queue_command_at=oldsound;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+PT,tables,0x400); memcpy(ps1ram+DB,tables+0x400,0x1000); memcpy(ps1ram+0x9884C,global,4);
}
