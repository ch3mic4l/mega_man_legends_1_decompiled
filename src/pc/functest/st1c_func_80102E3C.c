/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Two unconditional calls. Tests every clearing/copy store, retained padding,
 * fixed-point words, handler address, post-animation stores and f08 reload/wrap. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1c__func_80102E3C(StgRec *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN]; } Event;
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

static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+8]=mode==1?0xFF:0x7F;
        sh(R+0x14,0x8001); sh(R+0x16,0x7FFF); sh(R+0x18,0xFEDC); sh(R+0x1A,0x1357);
        sh(R+0x54,0xCAFE); sh(R+0x56,0xBEAD); sh(R+0x58,0x1234); sh(R+0x5A,0x5678);
        sw(R+0x10,0x45ACED12); sw(R+0x78,0xA3B4C5D6);
    }
    return 0;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,off(a),(u32)b,(u32)c); }
static void model(void) {
    unsigned i;
    ram[R]|=2; event(FTG_F9C4,R,0,0);
    sw(R+0x64,0); sh(R+0x5C,0); sh(R+0x54,0); sw(R+0x58,0); sw(R+0x60,0);
    sw(R+0x44,0); sw(R+0x48,0); sw(R+0x64,0); sw(R+0x70,0); sw(R+0x74,0);
    sw(R+0x158,0x02000200); sw(R+0x15C,0x42100200);
    memcpy(ram+R+0x5C,ram+R+0x54,8); memcpy(ram+R+0x2C,ram+R+0x14,8);
    for(i=0;i<3;i++) { u32 fixed=(u32)h(R+0x14+2*i)<<16; sw(R+0x1C+4*i,fixed); sw(R+0x34+4*i,fixed); }
    event(FTG_22A8,R,0,0); sw(R+0x78,0); sw(R+0x10,PS1_KSEG0_BASE+0x104460); ram[R+8]++;
}
void functest_st1c_func_80102E3C(void) {
    static const u16 values[]={0,1,0x7FFF,0x8000,0xFFFF,0xFEDC};
    unsigned i,j,k,m; u8 saved[WIN]; FtGenHook *oldhook=ft_gen_hook;
    memcpy(initial,ps1ram,sizeof initial); memcpy(saved,ps1ram+R-16,WIN); ft_gen_hook=hook;
    for(m=0;m<3;m++) for(j=0;j<256;j++) for(k=0;k<6;k++) {
        for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+j*17+k+m*131);
        initial[R+8]=(u8)j; ram=initial;
        sh(R+0x14,values[k]); sh(R+0x16,values[(k+1)%6]); sh(R+0x18,values[(k+2)%6]);
        memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m;
        ram=expected; which=0; count=0; model(); model_count=count;
        ram=ps1ram; which=1; count=0; st1c__func_80102E3C((StgRec *)(ps1ram+R));
        FT_CHECK(count==2 && count==model_count);
        FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
    }
    ft_gen_hook=oldhook; memcpy(ps1ram,initial,sizeof initial); memcpy(ps1ram+R-16,saved,WIN);
}
