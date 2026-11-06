/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: all f03 byte values (0,1,2,default), type-table byte load; animation then tail; case 1 flags reread after animation.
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
void st10__func_80101384(u8 *);
extern u8 D_80113EA4[];
#define REC 0x140000u
#define WIN 0x3000u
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
        if(k==FTG_F9C4) { mem[2]^=0xA5; sw(0x158,0xAABBCCDD); sw(0x15C,0x99887766); sh(0x348,0xFFFF); }
        if(k==FTG_6478) { mem[2]^=0x5A; sh(0x37E,0x9876); mem[0xAC]^=0x22; }
        if(k==FTG_22A8) { sh(0x348,mode==1?0xFFFF:0x0100); mem[3]^=0x80; mem[8]=0xF5; }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return 0; }
static u8 descriptor(unsigned index) {
    unsigned base=rw(0x500+4*mem[2])-PS1_KSEG0_BASE-REC;
    return mem[base+index];
}
static void model(void) {
    mem[0]|=2; event(FTG_F9C4,ptr(0),0,0);
    sw(0x158,0x02000200); sw(0x15C,0x200); sh(0x15E,0x4210);
    sh(0x54,0); sh(0x58,0); sw(0x64,0); sw(0x44,0); sw(0x48,0);
    sh(0x348,0x10E); sw(0x34C,0); sw(0x350,0); sw(0x35C,0); sw(0x360,0); sh(0x37C,0);
    event(FTG_6478,ptr(0x36C),0,(u32)-0x60);
    sh(0x37E,0x12C);
    {u32 v=descriptor(0x18); sw(0x78,PS1_A(D_80113EA4)); sh(0x6E,v); sh(0xB0,v); sh(0xB2,v);}
    sw(0x10,0);
    switch(mem[3]) {
    case 0: mem[8]=1; mem[9]=0; sh(10,0); event(FTG_22A8,ptr(0),0,0); break;
    case 1: mem[8]=1; mem[9]=2; sh(10,0); event(FTG_22A8,ptr(0),0,0); sh(0x348,rh(0x348)&0xFEFF); break;
    case 2: mem[8]=1; mem[9]=3; sh(10,0); event(FTG_22A8,ptr(0),0,0); break;
    }
    event(FTG_ST10_80101510,ptr(0),0,0);
}
void functest_st10_func_80101384(void) {
    FtGenHook *old=ft_gen_hook;
    u8 table_saved[4]; u32 table=PS1_KSEG0_BASE+REC+0x500;
    unsigned kind,branch,i,m;
    memcpy(saved,ps1ram+REC,WIN); memcpy(table_saved,ps1ram+0x98844,4); memcpy(ps1ram+0x98844,&table,4); ft_gen_hook=hook;
    for(branch=0;branch<256;branch++) for(kind=0;kind<256;kind+=17) for(m=0;m<3;m++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+kind*13+branch*17+m*41+(i>>3));
        mem=expected;
        for(i=0;i<256;i++) { sw(0x500+4*i,PS1_KSEG0_BASE+REC+0xA00+i*32); mem[0xA00+i*32+24]=(u8)(i*73+branch*17+m*41); }
        mem[2]=(u8)kind; mem[3]=(u8)branch;
        memcpy(ps1ram+REC,expected,WIN);
        mode=m; count=cursor=0; modeling=1; model();
        modeling=0; mem=ps1ram+REC; st10__func_80101384(mem);
        FT_CHECK(cursor==count && memcmp(mem,expected,WIN)==0);
        FT_CHECK(memcmp(ps1ram+0x98844,&table,4)==0);
    }
    ft_gen_hook=old; memcpy(ps1ram+0x98844,table_saved,4); memcpy(ps1ram+REC,saved,WIN);
}
