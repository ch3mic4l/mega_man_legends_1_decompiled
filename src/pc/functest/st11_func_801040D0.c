/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: straight-line initializer: F9C4 then signed ground probe; halfword/word widths, ground return truncation and every store.
 * Compare the complete guarded image at each ordered call and on return.
 * Callee mutations exercise reloads and make overwritten fields observable. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st11__func_801040D0(StgRec *);
extern u8 D_8010A404[];
static u32 height;
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN], saved[WIN], *mem;
static u8 snapshots[8][WIN];
static long long args[8][4];
static unsigned count, cursor, mode;
static int modeling;
static void sh(unsigned o, u32 v) { u16 x=(u16)v; memcpy(mem+o,&x,2); }
static void sw(unsigned o, u32 v) { memcpy(mem+o,&v,4); }
static long long ptr(unsigned o) { return (long long)(intptr_t)(ps1ram+REC+o); }
static void event(int k,long long a,long long b,long long c) {
    if(modeling) {
        FT_CHECK(count<8);
        memcpy(snapshots[count],mem,WIN);
        args[count][0]=k; args[count][1]=a; args[count][2]=b; args[count][3]=c; count++;
    } else {
        FT_CHECK(cursor<count);
        if(cursor<count) {
            FT_CHECK(args[cursor][0]==k && args[cursor][1]==a && args[cursor][2]==b && args[cursor][3]==c);
            FT_CHECK(memcmp(snapshots[cursor],mem,WIN)==0);
        }
        cursor++;
    }
    if(mode) {
        mem[0x510]^=(u8)k;
        if(k==FTG_F9C4) { sh(0x54,0x1234); sw(0x158,0xAABBCCDD); sw(0x15C,0x99887766); sw(0x78,0x12345678); }
        if(k==FTG_8E6C) { sh(0x16,0x2468); sw(0x20,0xDEADBEEF); sh(0x360,0x1111); sw(0x354,0xA5A55A5A); mem[9]=0xF2; mem[12]=0xF3; }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return k==FTG_8E6C?(s32)height:0; }
static void model(void) {
    sh(0x54,0); sh(0x58,0); sh(0x64,0x40); mem[0]|=2;
    event(FTG_F9C4,ptr(0),0,0);
    sw(0x158,0x02000200); sw(0x15C,0x200); sh(0x15E,0x4210); sw(0x78,PS1_A(D_8010A404));
    event(FTG_8E6C,ptr(0),0,0);
    sh(0x16,height); sw(0x20,height<<16); sh(0x360,10); sh(0x44,0x80);
    sh(0x6E,0); sh(0xB0,0); sh(0xB2,0); sw(0x10,0); sh(0x362,0); sh(0x364,0);
    mem[0x74]=0; sw(0x348,0); sw(0x34C,0); sh(0x46,0); sh(0x48,0); sw(0x350,0); sw(0x354,0x80); mem[9]=0; mem[12]=0;
}
void functest_st11_func_801040D0(void) {
    static const u32 heights[]={0,1,0x7FFF,0x8000,0xFFFF,0x10000,0x12345678,(1u << 31),0xFFFFFFFFu};
    FtGenHook *old=ft_gen_hook;
    FtProbeRec *oldprobe=ft_hook_func_80048E6C;
    unsigned f0,h,m,i;
    memcpy(saved,ps1ram+REC,WIN); ft_gen_hook=hook; ft_hook_func_80048E6C=NULL;
    for(f0=0;f0<256;f0++) for(h=0;h<sizeof(heights)/sizeof(heights[0]);h++) for(m=0;m<2;m++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+f0*13+h*17+m*41+(i>>3));
        expected[0]=(u8)f0; memcpy(ps1ram+REC,expected,WIN);
        height=heights[h]; mode=m; count=cursor=0; modeling=1; mem=expected; model();
        modeling=0; mem=ps1ram+REC; st11__func_801040D0((StgRec *)mem);
        FT_CHECK(cursor==count && memcmp(mem,expected,WIN)==0);
    }
    ft_gen_hook=old; ft_hook_func_80048E6C=oldprobe; memcpy(ps1ram+REC,saved,WIN);
}
