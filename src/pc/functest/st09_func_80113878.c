/* DATA-OK: synthetic halfwords, fixed-point words and patterned record guards.
 * Original func_80113878.s: lhu/add/sh, reload with lh, clamp each axis to
 * [-0x6000,0x6000], then addu velocity<<8 to its fixed-point word.
 * Position halfwords are stored back unchanged. Leaf: no calls to stub.
 * The cases include both clamp edges, 16-bit wrap and 32-bit carry. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st09__func_80113878(StgRec *);
#define REC 0x140000u
static void put16(u8 *p, u32 v) { u16 h=(u16)v; memcpy(p,&h,2); }
static void put32(u8 *p, u32 v) { memcpy(p,&v,4); }
void functest_st09_func_80113878(void) {
    static const s32 values[]={-32768,-24577,-24576,-24575,-1,0,1,24575,24576,24577,32767};
    static const u32 fixed[]={0,0x7fffffff,(1u<<31),0xffffffff};
    u8 saved[sizeof(StgRec)], initial[sizeof(StgRec)], expected[sizeof(StgRec)];
    unsigned a,b,f,axis,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));
    for(a=0;a<11;a++) for(b=0;b<11;b++) for(f=0;f<4;f++) {
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+a+b+f);
        memcpy(expected,initial,sizeof(expected));
        for(axis=0;axis<3;axis++) {
            s32 v=values[(a+axis*3)%11], add=values[(b+axis*5)%11];
            u32 raw=((u32)v+(u32)add)&0xffffu;
            s32 n=raw<0x8000u?(s32)raw:(s32)raw-0x10000;
            u32 base=fixed[(f+axis)%4];
            put16(initial+0x44+axis*2,(u32)v);
            put16(initial+0x4C+axis*2,(u32)add);
            put32(initial+0x1C+axis*4,base);
            if(n < -0x6000) n=-0x6000;
            if(n > 0x6000) n=0x6000;
            put16(expected+0x44+axis*2,(u32)n);
            put16(expected+0x4C+axis*2,(u32)add);
            put32(expected+0x1C+axis*4,base+((u32)n<<8));
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));
        st09__func_80113878((StgRec *)(ps1ram+REC));
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    memcpy(ps1ram+REC,saved,sizeof(saved));
}
