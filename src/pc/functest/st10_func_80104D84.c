/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: f03 zero/nonzero pointer; 8-byte position and 16-byte temporary fixed-vector copies; signed heading and all six move args; animation then tail.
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
void st10__func_80104D84(StgRec *);
extern u8 D_80114670[];
static u8 fix_expected[16];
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
        if(k==FTG_F9C4) { sw(0x14,rw(0x14)^0x12345678); sw(0x18,rw(0x18)^0xDEADBEEF); sw(0x20,rw(0x20)^0x24681357); sh(0x56,rh(0x56)^0x1234); }
        if(k==900) { sh(0x354,rh(0x354)+7); sh(0x356,rh(0x356)-9); sw(0x20,rw(0x20)^0x99887766); }
        if(k==FTG_22A8) { mem[9]^=0x55; mem[0xAC]^=0xAA; }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return 0; }
static void move(s16 *p,s32 *fix,s32 heading,s32 a,s32 b,s32 c) {
    FT_CHECK(a==0x100 && b==0 && c==0);
    FT_CHECK(memcmp(fix,fix_expected,16)==0);
    event(900,(long long)(intptr_t)p,heading,0x100);
    /* The asm passes a stack copy; changing it must not update obj->fix. */
    { u8 changed[16]; memcpy(changed,fix,16); changed[0]^=0x76; changed[15]^=0x12; memcpy(fix,changed,16); }
}
static void model(void) {
    mem[0]|=2; event(FTG_F9C4,ptr(0),mem[3]?ptr(3):0,0);
    sw(0x158,0x02000200); sw(0x15C,0x200); sh(0x15E,0x4210); sh(0x348,2); sw(0x34C,0); sw(0x350,0);
    memcpy(fix_expected,mem+0x1C,16); memcpy(mem+0x354,mem+0x14,8);
    event(900,ptr(0x354),(s16)rh(0x56),0x100);
    sh(0x6E,0x80); sh(0xB0,0x80); sh(0xB2,0x80); sw(0x10,PS1_A(D_80114670)); sw(0x78,0);
    sh(0x44,0); sh(0x46,0); sh(0x48,0); mem[8]=1; mem[9]=0; sh(10,0);
    event(FTG_22A8,ptr(0),0,0); event(FTG_ST10_4EC4,ptr(0),0,0);
}
void functest_st10_func_80104D84(void) {
    static const u16 headings[]={0,1,0x7FFF,0x8000,0xFFFF,0x1234,0xF234};
    FtGenHook *old=ft_gen_hook; FtPosMove *oldmove=ft_hook_func_8002FFC4;
    unsigned flag,h,m,i;
    memcpy(saved,ps1ram+REC,WIN); ft_gen_hook=hook; ft_hook_func_8002FFC4=move;
    for(flag=0;flag<256;flag++) for(h=0;h<sizeof(headings)/sizeof(headings[0]);h++) for(m=0;m<2;m++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+flag*13+h*17+m*41+(i>>3));
        mem=expected; mem[0]=(u8)flag; mem[3]=(u8)flag; sh(0x56,headings[h]);
        memcpy(ps1ram+REC,expected,WIN); mode=m; count=cursor=0; modeling=1; model();
        modeling=0; mem=ps1ram+REC; st10__func_80104D84((StgRec *)mem);
        FT_CHECK(cursor==count && memcmp(mem,expected,WIN)==0);
    }
    ft_gen_hook=old; ft_hook_func_8002FFC4=oldmove; memcpy(ps1ram+REC,saved,WIN);
}
