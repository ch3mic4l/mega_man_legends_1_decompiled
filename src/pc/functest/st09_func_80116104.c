/* DATA-OK: synthetic record patterns, flags and scripted bearing results.
 * st09/func_80116104.s: byte +9 == 6 or no 0x38000000 hit bits ->
 * no stores/calls. Otherwise clear +108, bearing(), select its low halfword
 * or (result+0x800)&0xFFF, set velocity/flags, move(), then state=0,
 * mode=6 and halfword velocity += acceleration. Snapshots check call order. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st09__func_80116104(StgRec *);
#define REC 0x140000u
static u8 before[2][sizeof(StgRec)];
static unsigned calls,edit_move;
static s32 result;
static s16 heading,side;
static void put16(u8 *p,u32 v) { u16 h=(u16)v; memcpy(p,&h,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static s32 bearing(void *p,u8 *sub,s16 angle,s32 flag) {
    FT_CHECK(calls++==0 && p==ps1ram+REC+0x14 && sub==ps1ram+REC+0x100);
    FT_CHECK(angle==heading && flag==0);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0);
    return result;
}
static void move(u8 *p,s32 a,s32 b,s32 c) {
    FT_CHECK(calls++==1 && p==ps1ram+REC && a==0x80 && b==-0x300 && c==side);
    FT_CHECK(memcmp(p,before[1],sizeof(StgRec))==0);
    if(edit_move) { put16(p+0x46 /* PS1-layout */,0x7fff); put16(p+0x4E /* PS1-layout */,1); }
}
void functest_st09_func_80116104(void) {
    static const u8 modes[]={5,6,7,255};
    static const u32 flags[]={0,0x07ffffff,0x08000000,0x10000000,0x20000000,0x38000000,0xffffffff};
    static const s32 results[]={0,0xffff,0x10000,-1,-32768,-0x800,0x12345,0x7fff};
    static const s16 halves[]={-32768,-1,0,32767};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    unsigned m,f,r,h,e,i,active;
    memcpy(saved,ps1ram+REC,sizeof(saved));
    ft_hook_func_80031F84=bearing; ft_hook_func_8002FEA4=move;
    for(m=0;m<4;m++) for(f=0;f<7;f++) for(r=0;r<8;r++) for(h=0;h<4;h++) for(e=0;e<2;e++) {
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+m+f+r+h+e);
        initial[9]=modes[m]; put32(initial+0xF8,flags[f]);
        heading=halves[h];side=halves[(h+1)%4];
        put16(initial+0x56,(u32)(s32)heading);put16(initial+0x48,(u32)(s32)side);
        result=results[r]; edit_move=e; active=modes[m]!=6 && (flags[f]&0x38000000)!=0;
        memcpy(expected,initial,sizeof(expected));
        if(active) {
            put16(expected+0x108,0);memcpy(before[0],expected,sizeof(expected));
            put16(expected+0x56,((u32)result&0xffff0000u)?((u32)result+0x800)&0xfff:(u32)result);
            put16(expected+0x44,0x80); put16(expected+0x46,0xfd00);
            put16(expected+0x4E,0x80); put16(expected+0xD4,8); expected[0x74]=1;
            memcpy(before[1],expected,sizeof(expected));
            if(e) put16(expected+0x4E,1);
            expected[9]=6;expected[0xA]=0;put16(expected+0x46,e?0x8000:0xfd80);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st09__func_80116104((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==(active?2:0));
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_func_80031F84=NULL; ft_hook_func_8002FEA4=NULL;
    memcpy(ps1ram+REC,saved,sizeof(saved));
}
