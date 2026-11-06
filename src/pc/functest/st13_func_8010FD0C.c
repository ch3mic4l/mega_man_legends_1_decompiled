/* DATA-OK: synthetic full record and effect only. PS1-layout offsets model
 * the asm's motion, sign/timer/flag branches, allocator result and stores.
 * The C-only nonnull subrecord pointer test has no corresponding asm branch. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__func_8010FD0C(StgRec *);
#define REC 0x140000u
#define WIN 0xC00u
#define FX 0x800u
static u8 expected[WIN], *ram;
static unsigned model_run, count, cursor, mode, allocated;
static s32 sine_value, cosine_value;
typedef struct { int kind; s32 arg; u8 image[WIN]; } Event;
static Event events[3];
static u16 lh(unsigned o) { u16 v; memcpy(&v, ram + o, 2); return v; }
static u32 lw(unsigned o) { u32 v; memcpy(&v, ram + o, 4); return v; }
static void sh(unsigned o, u16 v) { memcpy(ram + o, &v, 2); }
static void sw(unsigned o, u32 v) { memcpy(ram + o, &v, 4); }
static void event(int kind, s32 arg) {
    if (model_run) { FT_CHECK(count < 3); events[count].kind=kind; events[count].arg=arg; memcpy(events[count++].image,ram,WIN); }
    else { FT_CHECK(cursor < count); if(cursor<count) FT_CHECK(events[cursor].kind==kind && events[cursor].arg==arg && memcmp(events[cursor].image,ram,WIN)==0); cursor++; }
    if (mode && kind==FTG_RSIN) sw(0x354,lw(0x354)^0x1234);
    if (mode && kind==FTG_31618) { sh(0x14,lh(0x14)^0xF345); sh(0x18,lh(0x18)^0x8321); ram[8]^=0x55; ram[9]^=0xA5; }
}
static long long hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(b==0 && c==0 && (kind==FTG_RSIN || kind==FTG_RCOS || kind==FTG_31618));
    event(kind,(s32)a);
    if(kind==FTG_31618) return allocated ? (long long)(intptr_t)(ps1ram+REC+FX) : 0;
    return kind==FTG_RSIN ? sine_value : cosine_value;
}
static s32 scaled(s32 v) { s32 p=v*5; return p>=0 ? p/4096 : -(s32)(((u32)(-p)+4095)/4096); }
static void model(void) {
    event(FTG_RSIN,(s32)(lw(0x354)+0x800)); sh(0x14,(u16)(lh(0x14)+scaled(sine_value)));
    event(FTG_RCOS,(s32)(lw(0x354)+0x800)); sh(0x18,(u16)(lh(0x18)+scaled(cosine_value)));
    if((s8)ram[0xA7]>=0) return;
    if(lh(0x6E)==0) {
        event(FTG_31618,0);
        if(allocated) { ram[FX]=5; ram[FX+2]=0x80; ram[FX+3]=0x41; memcpy(ram+FX+0x38,ram+0x14,8); }
        ram[8]=7; ram[9]=0; return;
    }
    ram[0xAC]=(lh(0x348)&8) ? 15 : 12; sh(0x34C,0); ram[9]++;
}
void functest_st13_func_8010FD0C(void) {
    static const u16 timers[]={0,1,0x7FFF,0x8000,0xFFFF};
    static const u16 flags[]={0,1,7,8,9,0x8000,0xFFF7,0xFFFF};
    static const u8 signs[]={0,0x7F,0x80,0xFF};
    static const s32 trigs[]={0,1,-1,4095,4096,-4096,4097,-4097};
    static const u32 angles[]={0,1,0xFFFF,0x12345678,0x7FFFF000,(1u<<31),0xFFFFFFFEu,0xFFFFFFFFu};
    u8 saved[WIN]; FtGenHook *old=ft_hook_debris;
    unsigned a,b,c,d,i;
    memcpy(saved,ps1ram+REC,WIN); ft_hook_debris=hook;
    for(a=0;a<5;a++) for(b=0;b<8;b++) for(c=0;c<4;c++) for(d=0;d<8;d++) for(mode=0;mode<2;mode++) for(allocated=0;allocated<2;allocated++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*43+a*13+b+c+d);
        expected[0xA7]=signs[c]; expected[9]=(u8)(d ? d : 255);
        ram=expected; sh(0x6E,timers[a]); sh(0x348,flags[b]); sw(0x354,angles[d]); sh(0x14,(u16)(65535-d)); sh(0x18,(u16)(32767+d));
        memcpy(ps1ram+REC,expected,WIN); sine_value=trigs[d]; cosine_value=trigs[7-d];
        model_run=1; count=0; model(); model_run=0; cursor=0; ram=ps1ram+REC;
        st13__func_8010FD0C((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count && memcmp(expected,ps1ram+REC,WIN)==0);
    }
    ft_hook_debris=old; memcpy(ps1ram+REC,saved,WIN);
}
