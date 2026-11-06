/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Both outcomes of f03 masks 0x20/0x40 and f0C mask 0x10; type-table
 * byte selection, f0F scaling, height versus raised-position paths. Callback
 * changes exercise table/kind/row reloads; records pin all calls and stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st14__func_80105FC4(u8 *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
static s32 height;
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

#define TBL 0x190000u
#define ALT 0x191000u
#define TYP 0x192000u
static u8 saved[PS1_RAM_SIZE];
static u32 w(u32 p) { u32 v; memcpy(&v,ram+p,4); return v; }
static long long event(int kind,u32 a,u32 b,u32 c) {
    record(kind,a,b,c);
    if(mode) {
        ram[R+3]^=kind==FTG_F9C4?0x20:0;
        ram[R+12]^=0x10; sh(R+0x1A,0xC3A5); ram[R+8]=0xFE;
        if(kind==FTG_6478) {
            sh(R+0x32E,mode==1?(u32)-1:2); sw(0x98844,PS1_KSEG0_BASE+ALT);
            ram[R+2]^=0xFF; ram[R+3]^=0x40; ram[R+15]^=0x80;
        }
    }
    return kind==FTG_8E6C ? height : 0;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,off(a),(u32)b,(u32)c); }
static u32 type(void) {
    u32 table=w(0x98844)&(PS1_RAM_SIZE-1),ptr=w(table+4*ram[R+2])&(PS1_RAM_SIZE-1);
    return (u32)((s32)ptr+(s16)h(R+0x32E)*16);
}
static void model(void) {
    u32 hp,y;
    sh(R+0x54,0); sh(R+0x58,0); sw(R+0x64,0); sw(R+0x44,0); sw(R+0x48,0); ram[R]|=2;
    event(FTG_F9C4,R,0,0); sw(R+0x158,0x02000200); sw(R+0x15C,0x200);
    sh(R+0x328,ram[R+3]&0x20?0:14); sw(R+0x32C,0); if(ram[R+12]&0x10) sh(R+0x32E,1);
    sw(R+0x330,0); sw(R+0x33C,0); sw(R+0x340,0); event(FTG_6478,R+0x34C,ram[type()+15],(u32)-96);
    sh(R+0x35C,0); sh(R+0x35E,0); sh(R+0x360,4); sh(R+0x362,h(R+0x1A));
    sw(R+0x368,0); sh(R+0x36C,0); sw(R+0x370,0);
    hp=((u32)ram[type()+8]<<4)*((ram[R+15]&127)+1);
    sw(R+0x10,0); sw(R+0x78,PS1_KSEG0_BASE+0x115AB8); sh(R+0x6E,hp); sh(R+0xB0,hp); sh(R+0xB2,hp);
    if(ram[R+3]&0x40) {
        ram[R+8]=1; ram[R+9]=8; sh(R+10,0); y=(u32)h(R+0x16)+32; sh(R+0x16,y); sw(R+0x20,y<<16); event(FTG_22A8,R,12,0);
    } else {
        event(FTG_8E6C,R,0,0); sh(R+0x16,(u32)height); sw(R+0x20,(u32)height<<16);
        ram[R+8]=1; ram[R+9]=0; sh(R+10,0); event(FTG_22A8,R,0,0);
    }
    sh(R+0x15E,0x4210);
}
static void exercise(unsigned flags,unsigned f0c,unsigned f0f,unsigned kind,u16 y,s32 ht,unsigned m,unsigned seed) {
    unsigned i;
    for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+seed*17+m*131);
    initial[R+2]=(u8)kind; initial[R+3]=(u8)flags; initial[R+12]=(u8)f0c; initial[R+15]=(u8)f0f;
    ram=initial; sh(R+0x16,y); sw(0x98844,PS1_KSEG0_BASE+TBL);
    memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m; height=ht;
    ram=expected; which=0; count=0; model(); model_count=count;
    ram=ps1ram; which=1; count=0; st14__func_80105FC4(ps1ram+R);
    FT_CHECK(count==model_count && (count==3 || count==4));
    FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
    FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
}
void functest_st14_func_80105FC4(void) {
    static const u8 flags[]={0,0x20,0x40,0x60,0x80,0xFF};
    static const u8 f0cs[]={0,0x10,0xEF,0xFF};
    static const u16 ys[]={0,0x7FDF,0x7FE0,0x7FFF,0x8000,0xFFE0,0xFFFF};
    static const s32 heights[]={0,1,-1,32767,-32768,0x12348001,0x7654FFFF};
    unsigned i,j,m,k; FtGenHook *oldhook=ft_gen_hook;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial); ram=initial;
    for(i=0;i<256;i++) {
        sw(TBL+4*i,PS1_KSEG0_BASE+TYP+64*i+16); sw(ALT+4*i,PS1_KSEG0_BASE+TYP+64*(255-i)+16);
        for(j=0;j<64;j++) initial[TYP+64*i+j]=(u8)(i*17+j*43);
    }
    ft_gen_hook=hook;
    for(m=0;m<3;m++) {
        for(i=0;i<256;i++) for(j=0;j<4;j++) exercise(i,f0cs[j],i,i,ys[i%7],heights[i%7],m,i+j);
        for(i=0;i<256;i++) for(j=0;j<6;j++) exercise(flags[j],i,i,i,ys[i%7],heights[(i+3)%7],m,i+j);
        for(i=0;i<7;i++) for(j=0;j<7;j++) for(k=0;k<6;k++) exercise(flags[k],k&1?0x10:0,0xFF,k,ys[j],heights[i],m,i+j+k);
    }
    ft_gen_hook=oldhook; memcpy(ps1ram,saved,sizeof saved);
}
