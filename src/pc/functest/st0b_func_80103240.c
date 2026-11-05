/* DATA-OK: synthetic guarded records and scene-counter boundaries.
 * Asm func_80103240: lbu +A gates animation 3 and the sub-record call;
 * later scene-counter checks use the case map below. Calls are checked in
 * order against whole-record snapshots. Stub mutations exercise post-call
 * reloads, byte wraparound, and the timing of every record store. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0b__func_80103240(StgRec *);
extern s32 D_800C4C58;
extern u8 D_800C4C51;
#define REC 0x140000u
#define SUB FTG_ST0B_33C8
#define SIZE (sizeof(StgRec)+32)
typedef struct { int kind; long long b,c; u8 bytes[SIZE]; } Event;
static Event events[8];
static u8 expected[SIZE];
static unsigned count,seen,mutate;
static s32 model_tick,after_tick;
static void effects(u8 *r) {
    if(mutate) { r[16+10]=255; r[16+13]^=0x81; }
}
static void emit(int kind,long long b,long long c) {
    FT_CHECK(count<8);
    if(count>=8) return;
    events[count].kind=kind;events[count].b=b;events[count].c=c;
    memcpy(events[count++].bytes,expected,SIZE);
    effects(expected);
    if(mutate) model_tick=after_tick;
}
static void subcall(int id) { emit(SUB,(intptr_t)(ps1ram+REC+0x4e0),id); }
static long long hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(a==(intptr_t)(ps1ram+REC));
    FT_CHECK(seen<count);
    if(seen<count) {
        Event *e=&events[seen];
        FT_CHECK(kind==e->kind && b==e->b && c==e->c);
        FT_CHECK(memcmp(ps1ram+REC-16,e->bytes,SIZE)==0);
    }
    seen++; effects(ps1ram+REC-16);
    if(mutate) D_800C4C58=after_tick;
    return 0;
}
void functest_st0b_func_80103240(void) {
    static const u8 states[]={0,1,127,128,255};
    static const s32 ticks[]={-2147483647,-1,0,1,79,80,81,99,100,101,144,145,146,154,155,156,179,180,181,209,210,211,284,285,286,299,300,301,319,320,321,364,365,366,399,400,401,2147483647};
    static const u8 gates[]={0,1,2,255};
    u8 saved[SIZE],saved_gate=D_800C4C51;
    s32 saved_tick=D_800C4C58;
    FtGenHook *saved_hook=ft_gen_hook;
    unsigned s,t,g,n;
    memcpy(saved,ps1ram+REC-16,SIZE);ft_gen_hook=hook;
    for(s=0;s<5;s++) for(t=0;t<sizeof(ticks)/sizeof(ticks[0]);t++)
    for(g=0;g<1;g++) for(mutate=0;mutate<2;mutate++) {
        for(n=0;n<SIZE;n++) expected[n]=(u8)(n*37+s*11+t+g);
        expected[16+10]=states[s];expected[16+13]=(u8)(t*31+255);
        memcpy(ps1ram+REC-16,expected,SIZE);
        model_tick=D_800C4C58=ticks[t];D_800C4C51=gates[g];
        after_tick=ticks[(t+1)%(sizeof(ticks)/sizeof(ticks[0]))];
        count=seen=0;
        if(expected[16+10]==0) {
            emit(FTG_22A8,3,0);
            subcall(5);
            expected[16+13]=0;
            expected[16+10]=(u8)(expected[16+10]+1);
        }
        switch(model_tick) {
        case 100: subcall(6); break;
        case 80: subcall(7); break;
        case 145: subcall(7); break;
        case 155: subcall(12); break;
        case 210: subcall(12); break;
        case 180: subcall(5); break;
        case 285: subcall(5); break;
        case 300: subcall(8); break;
        case 320: subcall(13); break;
        case 365: subcall(14); break;
        case 400: subcall(10); break;
        default: break;
        }
        st0b__func_80103240((StgRec *)(ps1ram+REC));
        FT_CHECK(seen==count);
        FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0);
        FT_CHECK(D_800C4C58==model_tick && D_800C4C51==gates[g]);
    }
    ft_gen_hook=saved_hook;D_800C4C58=saved_tick;D_800C4C51=saved_gate;
    memcpy(ps1ram+REC-16,saved,SIZE);
}
