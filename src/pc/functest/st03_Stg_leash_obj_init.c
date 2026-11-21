/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * No conditional branches: both random draws, signed-height offset, position copy,
 * every initialization store and five ordered call boundaries. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st03__Stg_leash_obj_init(StgRec *);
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

static u32 randoms[2];
static unsigned random_index;
static long long event(int kind,u32 a,u32 b,u32 c) {
    u32 result=0;
    record(kind,a,b,c);
    if(kind==FTG_RAND) { FT_CHECK(random_index<2); result=randoms[random_index++ & 1]; }
    if(mode) {
        ram[R+8]=0xFE; ram[R+11]=0xD3;
        sh(R+0x14,0xA123); sh(R+0x18,0xB234); sh(R+0x1A,0xCAFE);
        sh(R+0x54,0xA321); sh(R+0x56,0xB432); sh(R+0x58,0xC543);
        sw(R+0x158,0xA3B4C5D6); sw(R+0x15C,0xA5B6C7D8); sw(R+0x78,0xD00D1357);
    }
    return kind==FTG_8E6C ? height : (s32)result;
}
static long long hook(int kind,long long a,long long b,long long c) {
    return event(kind,kind==FTG_RAND?0:off(a),(u32)b,(u32)c);
}
static void model(void) {
    u32 result,y;
    sh(R+0x54,0); sh(R+0x56,0); sh(R+0x58,0); sh(R+0x64,0x80); ram[R]|=2;
    result=(u32)event(FTG_RAND,0,0,0); sh(R+0x66,(result&15)-8);
    event(FTG_F9C4,R,0,0);
    sw(R+0x158,0x01800180); sw(R+0x15C,0x180); sh(R+0x15E,0x4210); sw(R+0x78,0);
    y=(u32)event(FTG_8E6C,R,0,0)-100;
    sh(R+0x16,y); sw(R+0x20,y<<16); memcpy(ram+R+0x364,ram+R+0x14,8);
    sh(R+0x6E,0); sh(R+0xB0,0); sh(R+0xB2,0); sh(R+0x44,16); sh(R+0x46,0); sh(R+0x48,0);
    result=(u32)event(FTG_RAND,0,0,0); sh(R+0x34C,(result&127)|1);
    event(FTG_22A8,R,0,0); ram[R+8]=1; ram[R+11]=0;
}
void functest_st03_Stg_leash_obj_init(void) {
    static const s32 heights[]={0,100,-1,32767,-32768,0x12348001,0x7654FFFF};
    unsigned i,j,k,m;
    u8 saved[WIN]; FtGenHook *oldhook=ft_gen_hook;
    memcpy(initial,ps1ram,sizeof initial); memcpy(saved,ps1ram+R-16,WIN);
    ft_gen_hook=hook;
    for(m=0;m<2;m++) for(j=0;j<sizeof heights/sizeof heights[0];j++) for(k=0;k<128;k++) {
        for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+j*17+k+m*131);
        memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial);
        memset(logs,0,sizeof logs); mode=m; height=heights[j];
        randoms[0]=0x45670000u+k; randoms[1]=(1u<<31)+0x12340000u+(127-k);
        ram=expected; which=0; count=0; random_index=0; model(); model_count=count;
        ram=ps1ram; which=1; count=0; random_index=0; st03__Stg_leash_obj_init((StgRec *)(ps1ram+R));
        FT_CHECK(random_index==2 && count==5 && count==model_count);
        FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
    }
    ft_gen_hook=oldhook;
    memcpy(ps1ram,initial,sizeof initial); memcpy(ps1ram+R-16,saved,WIN);
}
