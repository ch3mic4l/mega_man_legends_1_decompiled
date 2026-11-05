/* DATA-OK: synthetic records and integer boundaries.
 * Asm: lhu/addu/sh first wrap each velocity to 16 bits, lh then clamps
 * below -0x6000 / above 0x6000. Signed velocity <<8 is added modulo 2^32
 * to +1C/+20/+24. The three position halfwords are stored unchanged.
 * Whole-record guards check all observable stores; there are no calls. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st0b__func_80111558(StgRec *);
#define REC 0x140000u
static u16 load16(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static u32 load32(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static void store16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void store32(u8 *p,u32 v) { memcpy(p,&v,4); }
void functest_st0b_func_80111558(void) {
    static const u16 values[]={0,1,0x5fff,0x6000,0x6001,0x7fff,0x8000,0x9fff,0xa000,0xa001,0xfffe,0xffff};
    static const u32 positions[]={0,0x7fffffffu,(1u<<31),0xffffffffu};
    u8 saved[sizeof(StgRec)+32],expected[sizeof(saved)],*actual=ps1ram+REC-16;
    unsigned i,j,k,axis,n;
    memcpy(saved,actual,sizeof(saved));
    for(i=0;i<12;i++) for(j=0;j<12;j++) for(k=0;k<4;k++) {
        for(n=0;n<sizeof(expected);n++) expected[n]=(u8)(n*37+i+3*j+k);
        for(axis=0;axis<3;axis++) {
            store16(expected+16+0x44+axis*2,values[(i+axis)%12]);
            store16(expected+16+0x4c+axis*2,values[(j+3*axis)%12]);
            store32(expected+16+0x1c+axis*4,positions[(k+axis)%4]);
        }
        memcpy(actual,expected,sizeof(expected));
        for(axis=0;axis<3;axis++) {
            u8 *r=expected+16;
            u16 sum=(u16)(load16(r+0x44+axis*2)+load16(r+0x4c+axis*2));
            s32 velocity=sum<0x8000 ? (s32)sum : (s32)sum-65536;
            if(velocity < -24576) velocity=-24576;
            if(velocity > 24576) velocity=24576;
            store16(r+0x44+axis*2,(u16)velocity);
            store32(r+0x1c+axis*4,load32(r+0x1c+axis*4)+(u32)velocity*256u);
        }
        st0b__func_80111558((StgRec *)(ps1ram+REC));
        FT_CHECK(memcmp(actual,expected,sizeof(expected))==0);
    }
    memcpy(actual,saved,sizeof(saved));
}
