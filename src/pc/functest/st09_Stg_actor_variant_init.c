/* DATA-OK: synthetic descriptors, table addresses and record byte patterns.
 * st09/Stg_actor_variant_init.s has five calls: reset, movement reset,
 * hit setup, animation, first tick. Snapshots compare every intervening
 * store; byte +3 selects the sole branch. Descriptor bytes 8/A/B are
 * unsigned. The full word at +15C is checked, including the high half. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_actor_variant_init(u8 *);
extern u32 D_80098844;
extern u8 D_8011DFF0[];
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
static u8 before[5][sizeof(StgRec)];
static unsigned calls,anim;
static void put16(u8 *p,u32 v) {u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v) {memcpy(p,&v,4);}
static long long log_call(int kind,long long a,long long b,long long c) {
    static const int kinds[]={FTG_3354C,FTG_F9C4,FTG_6478,FTG_22A8,FTG_ST09_B084};
    FT_CHECK(calls<5);
    if(calls<5) {
        FT_CHECK(kind==kinds[calls]);
        FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC+(calls==2?0x368:0));
        FT_CHECK(memcmp(ps1ram+REC,before[calls],sizeof(StgRec))==0);
        if(calls==2) FT_CHECK(b==5 && (u32)c==(u32)-0x60);
        else FT_CHECK(b==(calls==3?anim:0) && c==0);
    }
    calls++;return 0;
}
void functest_st09_Stg_actor_variant_init(void) {
    static const u8 kinds[]={0,1,2,255},indices[]={0,7,255},values[]={0,1,127,128,255};
    u8 saved[sizeof(StgRec)],table_saved[1024],desc_saved[16],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    u32 root=D_80098844;unsigned k,n,v,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(table_saved,ps1ram+TABLE,sizeof(table_saved));memcpy(desc_saved,ps1ram+DESC,sizeof(desc_saved));
    D_80098844=PS1_A(ps1ram+TABLE);ft_gen_hook=log_call;
    for(k=0;k<4;k++) for(n=0;n<3;n++) for(v=0;v<5;v++) {
        memset(ps1ram+TABLE,0,1024);put32(ps1ram+TABLE+indices[n]*4,PS1_A(ps1ram+DESC));
        memset(ps1ram+DESC,0x5a,16);ps1ram[DESC+8]=values[v];ps1ram[DESC+0xA]=values[(v+1)%5];ps1ram[DESC+0xB]=values[(v+2)%5];
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+k+n+v);
        initial[3]=kinds[k];initial[2]=indices[n];memcpy(expected,initial,sizeof(expected));memcpy(before[0],expected,sizeof(expected));
        put16(expected+0x54,0);put16(expected+0x58,0);expected[0]|=2;memcpy(before[1],expected,sizeof(expected));
        put32(expected+0x158,0x01000100);put32(expected+0x15C,0x100);put32(expected+0x78,PS1_A(D_8011DFF0));
        put32(expected+0x64,0);put32(expected+0x70,0);put32(expected+0x74,0);expected[0x386]=0;
        expected[0x73]=values[(v+1)%5];expected[0x1DC]=0;put16(expected+0x1D8,0);expected[0x1DD]=0x1e;
        expected[0x67]=0;expected[0xCA]=0;put16(expected+0xC8,values[(v+2)%5]);memcpy(before[2],expected,sizeof(expected));
        put16(expected+0x6E,values[v]*16);put16(expected+0xB0,values[v]*16);put16(expected+0xB2,values[v]*16);
        expected[8]=kinds[k]?3:1;put16(expected+0x44,kinds[k]?0x1e0:0x50);anim=kinds[k]?0:1;expected[0xAC]=(u8)anim;
        if(!kinds[k])expected[9]=expected[0xA]=expected[0xF]=0;
        expected[0x385]=0x78;expected[0x384]=0;put16(expected+0x15E,0x4210);put16(expected+0x4E,0x30);memcpy(before[3],expected,sizeof(expected));
        put32(expected+0x350,0);memcpy(before[4],expected,sizeof(expected));
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__Stg_actor_variant_init(ps1ram+REC);
        FT_CHECK(calls==5);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;D_80098844=root;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+TABLE,table_saved,sizeof(table_saved));memcpy(ps1ram+DESC,desc_saved,sizeof(desc_saved));
}
