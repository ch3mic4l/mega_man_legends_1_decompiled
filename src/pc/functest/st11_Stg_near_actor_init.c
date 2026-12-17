/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: F9C4 optional f03 pointer; all 256 kinds and f0D bytes, four size cases, box flag, low-three-bit mode and ordered animation/step.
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
void st11__Stg_near_actor_init(StgRec *);
extern u8 St11_near_actor_reach_box[];
#define REC 0x140000u
#define WIN 0x600u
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
        mem[0x510]^=(u8)k;
        if(k==FTG_F9C4) { mem[2]^=0xA5; mem[13]^=0xF7; sh(0x56,rh(0x56)^0x9876); sw(0x14,rw(0x14)^0x12345678); sw(0x18,rw(0x18)^0x76543210); }
        if(k==FTG_22A8) { mem[9]^=0xA5; sh(0x348,rh(0x348)^0x1234); }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return 0; }
static void model(void) {
    unsigned kind;
    mem[0]|=2; event(FTG_F9C4,ptr(0),mem[3]?ptr(3):0,0);
    kind=mem[2];
    if(kind==0x26) {sw(0x158,0x01D701D7); sw(0x15C,0x1D7);}
    else if(kind==0x24||kind==0x30||kind==0x42||kind==0x53||kind==0x5C||kind==0x44) {sw(0x158,0x021A021A); sw(0x15C,0x21A);}
    else if(kind==0x5E) {sw(0x158,0x020001C0); sw(0x15C,0x180);}
    else {sw(0x158,0x02000200); sw(0x15C,0x200);}
    sh(0x15E,0x4210); sh(0x348,2); sh(0x350,0); sh(0x368,(mem[13]&16)?10000:5000);
    memcpy(mem+0x354,mem+0x14,8); sh(0x352,rh(0x56));
    sw(0x10,PS1_A(St11_near_actor_reach_box)); sh(0x54,0); sh(0x58,0); sh(0x44,0); sh(0x48,0);
    sh(0x6E,0); sh(0xB0,0); sh(0xB2,0); sw(0x78,0); mem[8]=1; mem[10]=0; mem[11]=0; mem[9]=mem[13]&7;
    event(FTG_22A8,ptr(0),0,0); event(FTG_ST11_NEAR_STEP,ptr(0),0,0);
}
void functest_st11_Stg_near_actor_init(void) {
    FtGenHook *old=ft_gen_hook;
    unsigned kind,flags,i,m;
    memcpy(saved,ps1ram+REC,WIN); ft_gen_hook=hook;
    for(kind=0;kind<256;kind++) for(flags=0;flags<256;flags++) for(m=0;m<2;m++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+kind*13+flags*17+m*41+(i>>3));
        expected[0]=(u8)flags; expected[2]=(u8)kind; expected[3]=(u8)flags; expected[13]=(u8)flags;
        memcpy(ps1ram+REC,expected,WIN); mode=m; count=cursor=0; modeling=1; mem=expected; model();
        modeling=0; mem=ps1ram+REC; st11__Stg_near_actor_init((StgRec *)mem);
        FT_CHECK(cursor==count && memcmp(mem,expected,WIN)==0);
    }
    ft_gen_hook=old; memcpy(ps1ram+REC,saved,WIN);
}
