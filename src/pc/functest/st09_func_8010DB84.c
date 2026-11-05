/* DATA-OK: synthetic record bytes, heights and collision return masks.
 * func_8010DB84.s resets FLAG_OFF before collision(), gates ground() on lb +74,
 * compares its full word result to lh +2E, then restores pos/fix from
 * +2C/+34 only when lb +75 is zero. All record stores and call snapshots
 * are checked, including the unusual snap destination SNAP_OFF. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st09__func_8010DB84(StgRec *);
#define REC 0x140000u
#define FLAG_OFF 0x35C
#define SNAP_OFF 0x20
#define RESTORE_F54 0
static u8 before[2][sizeof(StgRec)];
static unsigned calls;
static s32 collision,ground;
static long long probe(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==(calls==0?FTG_B414:FTG_8E6C));
    FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==0 && c==0);
    FT_CHECK(calls<2);
    if(calls<2) FT_CHECK(memcmp(ps1ram+REC,before[calls],sizeof(StgRec))==0);
    return calls++==0?collision:ground;
}
static void put16(u8 *p,u32 v) { u16 h=(u16)v; memcpy(p,&h,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
void functest_st09_func_8010DB84(void) {
    static const u8 bytes[]={0,1,128,255};
    static const s32 heights[]={-32769,-32768,-1,0,1,32767,32768,65536};
    static const s16 targets[]={-32768,-1,0,1,32767};
    static const s32 hits[]={0,0xff,0x100,0x200,0x400,0x800,0xf00,0x1000,-1};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    unsigned a,b,h,t,m,i,needed;
    memcpy(saved,ps1ram+REC,sizeof(saved)); ft_gen_hook=probe;
    for(a=0;a<4;a++) for(b=0;b<4;b++) for(h=0;h<8;h++) for(t=0;t<5;t++) for(m=0;m<9;m++) {
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+a+b+h+t+m);
        initial[0x74]=bytes[a]; initial[0x75]=bytes[b];
        put16(initial+0x2E,(u32)(s32)targets[t]);
        memcpy(expected,initial,sizeof(expected));
        if(RESTORE_F54) put16(expected+0x54,0);
        put32(expected+FLAG_OFF,0);
        memcpy(before[0],expected,sizeof(expected));
        collision=hits[m]; ground=heights[h];
        put32(expected+FLAG_OFF,(collision&0xf00)?1:0);
        memcpy(before[1],expected,sizeof(expected));
        needed=1;
        if(bytes[a]==0) {
            u32 flags=(collision&0xf00)?1:0; needed=2;
            if(ground==(s32)targets[t]) {
                put16(expected+0x16,(u32)ground);
                put32(expected+SNAP_OFF,(u32)ground<<16);
            } else if(bytes[b]==0) {
                memcpy(expected+0x14,initial+0x2C,8);
                memcpy(expected+0x1C,initial+0x34,16); flags|=4;
            }
            put32(expected+FLAG_OFF,flags|2);
        }
        if(RESTORE_F54) memcpy(expected+0x54,initial+0x54,2);
        memcpy(ps1ram+REC,initial,sizeof(initial)); calls=0;
        st09__func_8010DB84((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL; memcpy(ps1ram+REC,saved,sizeof(saved));
}
