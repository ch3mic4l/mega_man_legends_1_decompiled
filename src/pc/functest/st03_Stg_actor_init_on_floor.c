/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * No conditional branches: three ordered calls, halfword truncation, fixed-point y,
 * reset fields and final state byte; snapshots also pin pre-call stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st03__Stg_actor_init_on_floor(StgRec *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
static s32 height;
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

static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+8]=(u8)(kind+241); ram[R+10]=0xD3;
        sh(R+0x16,0xBCDE); sh(R+0x54,0xA123); sh(R+0x58,0xB234);
        sw(R+0x158,0xA3B4C5D6); sw(R+0x15C,0xA5B6C7D8); sw(R+0x78,0xD00D1357);
    }
    return kind==FTG_8E6C ? height : 0;
}
static long long hook(int kind,long long a,long long b,long long c) {
    return event(kind,off(a),(u32)b,(u32)c);
}
static void model(void) {
    sh(R+0x54,0); sh(R+0x58,0); sh(R+0x64,0x80); ram[R]|=2;
    event(FTG_F9C4,R,0,0);
    sw(R+0x158,0x02000200); sw(R+0x15C,0x200); sh(R+0x15E,0x4210); sw(R+0x78,0);
    event(FTG_8E6C,R,0,0);
    sh(R+0x16,(u32)height); sw(R+0x20,(u32)height<<16);
    sh(R+0x6E,0); sh(R+0xB0,0); sh(R+0xB2,0); sw(R+0x10,PS1_KSEG0_BASE+0x11716C);
    event(FTG_22A8,R,3,0); ram[R+10]=0;
}
void functest_st03_Stg_actor_init_on_floor(void) {
    static const s32 heights[]={0,1,-1,32767,-32768,0x12348001,0x7654FFFF};
    unsigned i,j,m;
    u8 saved[WIN];
    FtGenHook *oldhook=ft_gen_hook;
    memcpy(initial,ps1ram,sizeof initial);
    memcpy(saved,ps1ram+R-16,WIN);
    ft_gen_hook=hook;
    for(m=0;m<2;m++) for(j=0;j<sizeof heights/sizeof heights[0];j++) {
        for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+j*17+m*131);
        initial[R]=(u8)(j==0?0:j==1?2:j==2?0xFD:0xFF);
        memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial);
        memset(logs,0,sizeof logs); mode=m; height=heights[j];
        ram=expected; which=0; count=0; model(); model_count=count;
        ram=ps1ram; which=1; count=0; st03__Stg_actor_init_on_floor((StgRec *)(ps1ram+R));
        FT_CHECK(count==3 && count==model_count);
        FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
    }
    ft_gen_hook=oldhook;
    memcpy(ps1ram,initial,sizeof initial); memcpy(ps1ram+R-16,saved,WIN);
}
