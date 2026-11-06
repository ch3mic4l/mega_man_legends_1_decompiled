/* DATA-OK: synthetic PS1-layout records only, no game data.
 * Asm-derived model: three signed-byte link lookups, stored first-link reread, descriptor bytes at 15/8, all ordered calls and every store.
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
void st09__Stg_obj_init_links(StgRec *);
extern u8 D_8011DE20[];
static unsigned lookups;
static unsigned returns[3];
#define REC 0x140000u
#define WIN 0x5000u
static u8 expected[WIN], saved[WIN], *mem;
static u8 snapshots[8][WIN];
static long long args[8][4];
static unsigned count, cursor, mode;
static int modeling;
static void sh(unsigned o, u32 v) { u16 x=(u16)v; memcpy(mem+o,&x,2); }
static void sw(unsigned o, u32 v) { memcpy(mem+o,&v,4); }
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
        if(k==FTG_F9C4) { mem[2]^=0xA5; sw(0x158,0xAABBCCDD); sw(0x15C,0x99887766); }
        if(k==FTG_6478) { mem[13]^=0x80; sh(0x360,0x9876); }
        if(k==900) {
            mem[0x300D]^=0x5A; mem[0x300E]^=0xA5; mem[0x380D]^=0x22; mem[0x380E]^=0x44;
            if(lookups==1) sw(0x368,PS1_KSEG0_BASE+REC+0x3800);
            mem[2]^=0x17;
        }
        if(k==FTG_22A8) { sh(0x15E,0xFFFF); mem[8]^=0x55; }
    }
}
static long long hook(int k,long long a,long long b,long long c) { event(k,a,b,c); return 0; }
static u8 *lookup(s32 id) {
    unsigned out; FT_CHECK(lookups<3); out=returns[lookups<3?lookups:0]; event(900,id,0,0); lookups++;
    return ps1ram+REC+out;
}
static u8 descriptor(unsigned index) { return mem[rw(0x500+4*mem[2])-PS1_KSEG0_BASE-REC+index]; }
static void model(void) {
    u32 link,v;
    sh(0x54,0); sh(0x58,0); sw(0x64,0); sw(0x44,0); sw(0x48,0); mem[0]|=2;
    event(FTG_F9C4,ptr(0),0,0); sw(0x158,0x02000200); sw(0x15C,0x200);
    sh(0x328,0x26); sw(0x32C,0); sw(0x330,0); sw(0x33C,0); sw(0x340,0);
    event(FTG_6478,ptr(0x34C),descriptor(15),(u32)-0x60);
    sh(0x35C,0); sh(0x35E,0); sh(0x364,0); sh(0x360,4);
    link=returns[0]; event(900,(s8)mem[13],0,0); lookups++; sw(0x368,PS1_KSEG0_BASE+REC+link);
    event(900,(s8)mem[link+13],0,0); lookups++; sw(0x36C,PS1_KSEG0_BASE+REC+returns[1]);
    link=rw(0x368)-PS1_KSEG0_BASE-REC;
    event(900,(s8)mem[link+14],0,0); lookups++; sw(0x370,PS1_KSEG0_BASE+REC+returns[2]);
    v=descriptor(8)*16; sw(0x78,PS1_A(D_8011DE20)); sw(0x10,0); mem[8]=1; mem[9]=0; sh(10,0);
    sh(0x6E,v); sh(0xB0,v); sh(0xB2,v); event(FTG_22A8,ptr(0),0,0); sh(0x15E,0x4210);
}
void functest_st09_Stg_obj_init_links(void) {
    FtGenHook *old=ft_gen_hook; FtObjectLookup *oldlookup=ft_hook_func_80036294;
    u8 table_saved[4]; u32 table=PS1_KSEG0_BASE+REC+0x500;
    static const u8 ids[]={0,1,0x7F,0x80,0xFE,0xFF};
    unsigned id,a,b,m,i,alias;
    memcpy(saved,ps1ram+REC,WIN); memcpy(table_saved,ps1ram+0x98844,4); memcpy(ps1ram+0x98844,&table,4);
    ft_gen_hook=hook; ft_hook_func_80036294=lookup;
    for(id=0;id<256;id++) for(a=0;a<6;a++) for(b=0;b<6;b++) for(m=0;m<2;m++) for(alias=0;alias<3;alias++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+id*13+a*17+b*23+m*41+alias*19+(i>>3));
        mem=expected; for(i=0;i<256;i++) { sw(0x500+4*i,PS1_KSEG0_BASE+REC+0xA00+i*32); mem[0xA00+i*32+8]=(u8)(i*73+id*17+a*23); mem[0xA00+i*32+15]=(u8)(i*47+id*13+b*29); }
        mem[0]=(u8)id; mem[2]=(u8)id; mem[13]=(u8)id; mem[0x300D]=ids[a]; mem[0x300E]=ids[b]; mem[0x380E]=ids[b]^0x55;
        returns[0]=0x3000; returns[1]=alias==0?0x3800:alias==1?0x3000:0; returns[2]=alias==2?0:0x4000;
        memcpy(ps1ram+REC,expected,WIN); mode=m; count=cursor=lookups=0; modeling=1; model();
        modeling=0; lookups=0; mem=ps1ram+REC; st09__Stg_obj_init_links((StgRec *)mem);
        FT_CHECK(lookups==3 && cursor==count && memcmp(mem,expected,WIN)==0);
        FT_CHECK(memcmp(ps1ram+0x98844,&table,4)==0);
    }
    ft_gen_hook=old; ft_hook_func_80036294=oldlookup;
    memcpy(ps1ram+0x98844,table_saved,4); memcpy(ps1ram+REC,saved,WIN);
}
