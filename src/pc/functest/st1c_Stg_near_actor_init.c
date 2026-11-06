/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Both f03 registration arguments, every kind comparison and default, both
 * near-box widths and all mode bits. Verifies the three calls in order, every
 * record store, callback reloads, and state presented to the immediate step. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1c__Stg_near_actor_init(StgRec *);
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

static u8 saved[PS1_RAM_SIZE];
static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+2]^=0x26; ram[R+3]^=0x80; ram[R+13]^=0x97;
        sh(R+0x14,0x8001); sh(R+0x16,0x7FFF); sh(R+0x18,0xFEDC); sh(R+0x1A,0x1357); sh(R+0x56,0xA5C3);
        ram[R+8]=0xFE; ram[R+9]=0xFD; ram[R+10]=0xFC; ram[R+11]=0xFB;
        sw(R+0x158,0xA3B4C5D6); sw(R+0x15C,0xA5B6C7D8);
    }
    return 0;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,off(a),kind==FTG_F9C4?off(b):(u32)b,(u32)c); }
static void model(void) {
    u32 a,b; unsigned kind;
    ram[R]|=2; event(FTG_F9C4,R,ram[R+3]?R+3:0,0); kind=ram[R+2];
    if(kind==0x26) { a=0x1D701D7; b=0x1D7; }
    else if(kind==0x24 || kind==0x30 || kind==0x42 || kind==0x53 || kind==0x5C || kind==0x44) { a=0x21A021A; b=0x21A; }
    else if(kind==0x5E) { a=0x20001C0; b=0x180; }
    else { a=0x2000200; b=0x200; }
    sw(R+0x158,a); sw(R+0x15C,b); sh(R+0x15E,0x4210);
    sh(R+0x348,2); sh(R+0x350,0); sh(R+0x368,ram[R+13]&0x10?10000:5000);
    memcpy(ram+R+0x354,ram+R+0x14,8); sh(R+0x352,h(R+0x56));
    sw(R+0x10,PS1_KSEG0_BASE+0x10421C); sh(R+0x54,0); sh(R+0x58,0); sh(R+0x44,0); sh(R+0x48,0);
    sh(R+0x6E,0); sh(R+0xB0,0); sh(R+0xB2,0); sw(R+0x78,0);
    ram[R+8]=1; ram[R+10]=0; ram[R+11]=0; ram[R+9]=ram[R+13]&7;
    event(FTG_22A8,R,0,0); event(FTG_ST1C_NEAR_STEP,R,0,0);
}
static void exercise(unsigned kind,unsigned flag,unsigned f03,unsigned m,unsigned seed) {
    unsigned i;
    for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+seed*17+m*131);
    initial[R+2]=(u8)kind; initial[R+3]=(u8)f03; initial[R+13]=(u8)flag;
    memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m;
    ram=expected; which=0; count=0; model(); model_count=count;
    ram=ps1ram; which=1; count=0; st1c__Stg_near_actor_init((StgRec *)(ps1ram+R));
    FT_CHECK(count==3 && count==model_count);
    FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
    FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
}
void functest_st1c_Stg_near_actor_init(void) {
    static const u8 kinds[]={0x26,0x24,0x30,0x42,0x53,0x5C,0x44,0x5E,0xFF};
    static const u8 flags[]={0,7,8,0x10,0x17,0x80,0xFF};
    static const u8 args[]={0,1,128,255};
    unsigned j,k,t,m; FtGenHook *oldhook=ft_gen_hook;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial); ft_gen_hook=hook;
    for(m=0;m<2;m++) {
        for(j=0;j<256;j++) for(k=0;k<7;k++) for(t=0;t<4;t++) exercise(j,flags[k],args[t],m,j+k+t);
        for(j=0;j<9;j++) for(k=0;k<256;k++) exercise(kinds[j],k,args[k%4],m,j+k);
    }
    ft_gen_hook=oldhook; memcpy(ps1ram,saved,sizeof saved);
}
