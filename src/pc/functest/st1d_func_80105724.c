/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: all f03 bits; f0C mask 16; signed row index reload, descriptor scaling/f0F mask, airborne versus ground calls and every store.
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
void st1d__func_80105724(StgRec *);
extern u8 D_80114C40[];
static u32 height;
#define REC 0x140000u
#define WIN 0x9000u
static u8 expected[WIN], saved[WIN], *mem;
static u8 snapshots[8][WIN];
static long long args[8][4];
static unsigned count, cursor, mode;
static int modeling;
static void sh(unsigned o, u32 v) { u16 x=(u16)v; memcpy(mem+o,&x,2); }
static void sw(unsigned o, u32 v) { memcpy(mem+o,&v,4); }
static u16 rh(unsigned o) { u16 v; memcpy(&v,mem+o,2); return v; }
static u32 rw(unsigned o) { u32 v; memcpy(&v,mem+o,4); return v; }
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
        mem[0xE10]^=(u8)k;
        if(k==FTG_F9C4) { mem[2]^=0xA5; mem[3]^=0x60; mem[12]^=0x10; sw(0x158,0xAABBCCDD); sw(0x15C,0x99887766); }
        if(k==FTG_6478) { mem[2]^=0x5A; sh(0x32E,mode==1?0xFFFF:2); mem[3]^=0x40; mem[15]^=0x7F; sh(0x1A,rh(0x1A)^0x1234); }
        if(k==FTG_8E6C) { sh(0x16,0x2468); sw(0x20,0xDEADBEEF); mem[8]=0xF2; mem[9]=0xF3; sh(10,0x9876); }
        if(k==FTG_22A8) { sh(0x15E,0xFFFF); mem[8]^=0x55; }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return k==FTG_8E6C?(s32)height:0; }
static u8 descriptor(int index) {
    int base=(int)(rw(0x500+4*mem[2])-PS1_KSEG0_BASE-REC);
    return mem[base+index];
}
static void model(void) {
    u32 v;
    sh(0x54,0); sh(0x58,0); sw(0x64,0); sw(0x44,0); sw(0x48,0); mem[0]|=2;
    event(FTG_F9C4,ptr(0),0,0); sw(0x158,0x02000200); sw(0x15C,0x200);
    sh(0x328,(mem[3]&0x20)?0:14); sw(0x32C,0); if(mem[12]&0x10) sh(0x32E,1);
    sw(0x330,0); sw(0x33C,0); sw(0x340,0);
    event(FTG_6478,ptr(0x34C),descriptor((s16)rh(0x32E)*16+15),(u32)-0x60);
    sh(0x35C,0); sh(0x35E,0); sh(0x360,4); sh(0x362,rh(0x1A)); sw(0x368,0); sh(0x36C,0); sw(0x370,0);
    v=(u32)descriptor((s16)rh(0x32E)*16+8)*16*((mem[15]&127)+1);
    sw(0x10,0); sw(0x78,PS1_A(D_80114C40)); sh(0x6E,v); sh(0xB0,v); sh(0xB2,v);
    if(mem[3]&0x40) {
        mem[8]=1; mem[9]=8; sh(10,0); v=rh(0x16)+32; sh(0x16,v); sw(0x20,v<<16);
        event(FTG_22A8,ptr(0),12,0);
    } else {
        event(FTG_8E6C,ptr(0),0,0); sh(0x16,height); sw(0x20,height<<16);
        mem[8]=1; mem[9]=0; sh(10,0); event(FTG_22A8,ptr(0),0,0);
    }
    sh(0x15E,0x4210);
}
void functest_st1d_func_80105724(void) {
    static const u32 heights[]={0,0x7FFF,0x8000,0xFFFF,0x12345678,0xFFFFFFFFu};
    static const u16 ys[]={0,0x7FDF,0x7FE0,0x7FFF,0xFFE0,0xFFFF};
    static const u8 fcs[]={0,16,0xEF,0xFF};
    static const u8 scales[]={0,1,0x7E,0x7F,0x80,0xFE,0xFF};
    FtGenHook *old=ft_gen_hook; FtProbeRec *oldprobe=ft_hook_func_80048E6C;
    u8 table_saved[4]; u32 table=PS1_KSEG0_BASE+REC+0x500;
    unsigned flag,fc,s,h,m,i,j;
    memcpy(saved,ps1ram+REC,WIN); memcpy(table_saved,ps1ram+0x98844,4); memcpy(ps1ram+0x98844,&table,4);
    ft_gen_hook=hook; ft_hook_func_80048E6C=NULL;
    for(flag=0;flag<256;flag++) for(fc=0;fc<4;fc++) for(s=0;s<7;s++) for(h=0;h<6;h++) for(m=0;m<3;m++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+flag*13+fc*17+s*23+h*29+m*41+(i>>3));
        mem=expected; for(i=0;i<256;i++) {
            sw(0x500+4*i,PS1_KSEG0_BASE+REC+0xA20+i*128);
            for(j=0;j<4;j++) { mem[0xA10+i*128+j*16+8]=(u8)(i*73+j*19+flag*17+s*23); mem[0xA10+i*128+j*16+15]=(u8)(i*47+j*31+flag*13+fc*29); }
        }
        mem[0]=(u8)flag; mem[2]=(u8)(flag+fc+s); mem[3]=(u8)flag; mem[12]=fcs[fc]; mem[15]=scales[s]; sh(0x16,ys[h]);
        memcpy(ps1ram+REC,expected,WIN); height=heights[h]; mode=m; count=cursor=0; modeling=1; model();
        modeling=0; mem=ps1ram+REC; st1d__func_80105724((StgRec *)mem);
        FT_CHECK(cursor==count && memcmp(mem,expected,WIN)==0);
        FT_CHECK(memcmp(ps1ram+0x98844,&table,4)==0);
    }
    ft_gen_hook=old; ft_hook_func_80048E6C=oldprobe;
    memcpy(ps1ram+0x98844,table_saved,4); memcpy(ps1ram+REC,saved,WIN);
}
