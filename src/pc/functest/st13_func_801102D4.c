/* DATA-OK: synthetic RAM, no game data. PS1-layout offsets independently model
 * asm branches, signed loads, truncation, call order and complete record images.
 * Callee changes probe heading/timer/flag reloads without changing operands
 * whose evaluation relative to a C call is unspecified. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__func_801102D4(StgRec *);
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN], *ram;
static unsigned model_run, count, cursor, mode;
static s32 sine_value, cosine_value;
typedef struct { int kind; s32 arg; u8 image[WIN]; } Event;
static Event events[3];
static u16 lh(unsigned o) { u16 v; memcpy(&v, ram + o, 2); return v; }
static void sh(unsigned o, u16 v) { memcpy(ram + o, &v, 2); }
static void event(int kind, s32 arg) {
    if (model_run) { FT_CHECK(count < 3); events[count].kind = kind; events[count].arg = arg; memcpy(events[count++].image, ram, WIN); }
    else { FT_CHECK(cursor < count); if (cursor < count) { FT_CHECK(events[cursor].kind == kind && events[cursor].arg == arg && memcmp(events[cursor].image, ram, WIN) == 0); } cursor++; }
    if (mode && kind == FTG_RSIN) { sh(0x56, lh(0x56) ^ 0x819); sh(0x34C, (u16)(lh(0x34C) ^ 1)); }
    if (mode && kind == FTG_RCOS) { ram[0xA4] = mode == 1 ? 5 : 0x14; }
    if (kind == 1000 && mode) { ram[0xA7] ^= 0x80; sh(0x34C, mode == 1 ? 0 : 1); ram[9] ^= 0xFF; }
}
static long long trig(int kind, long long a, long long b, long long c) {
    FT_CHECK((kind == FTG_RSIN || kind == FTG_RCOS) && b == 0 && c == 0);
    event(kind, (s32)a); return kind == FTG_RSIN ? sine_value : cosine_value;
}
static void sound(s16 id, void *p) { FT_CHECK((u8 *)p == ps1ram + REC + 0x14); event(1000, id); }
static s32 scaled(s32 v) { s32 product = v * 6; return product >= 0 ? product / 4096 : -(s32)(((u32)(-product) + 4095) / 4096); }
static void model(void) {
    if (!ram[3] || lh(0x34C)) {
        event(FTG_RSIN, (s16)lh(0x56) + 0x800);
        sh(0x14, (u16)(lh(0x14) + scaled(sine_value)));
        event(FTG_RCOS, (s16)lh(0x56) + 0x800);
        sh(0x18, (u16)(lh(0x18) + scaled(cosine_value)));
        if (lh(0x34C)) sh(0x34C, (u16)(lh(0x34C) - 1));
    }
    if (ram[0xA4] == 5 || ram[0xA4] == 0x14) event(1000, 0x1B6);
    if ((s8)ram[0xA7] < 0 && lh(0x34C) == 0) { ram[0xAC] = 7; ram[9]++; }
}
void functest_st13_func_801102D4(void) {
    static const u16 timers[] = {0,1,2,0x7FFF,0x8000,0xFFFF};
    static const u8 anims[] = {0,4,5,6,0x13,0x14,0x15,0xFF};
    static const s32 trigs[] = {0,1,-1,4095,4096,-4096,4097,-4097};
    static const u8 signs[] = {0,0x7F,0x80,0xFF};
    u8 saved[WIN];
    FtGenHook *old = ft_hook_debris;
    FtSound *oldsound = ft_hook_func_8001A050;
    unsigned a,b,c,d,e,i;
    memcpy(saved, ps1ram + REC, WIN); ft_hook_debris = trig; ft_hook_func_8001A050 = sound;
    for (a=0;a<6;a++) for (b=0;b<8;b++) for (c=0;c<4;c++) for (d=0;d<4;d++) for (e=0;e<8;e++) for(mode=0;mode<3;mode++) {
        for (i=0;i<WIN;i++) expected[i]=(u8)(i*43+a*13+b+c+d+e);
        expected[3]=(u8)(d == 0 ? 0 : d == 1 ? 1 : d == 2 ? 0x80 : 0xFF);
        expected[0xA4]=anims[b]; expected[0xA7]=signs[c]; expected[9]=(u8)(e == 0 ? 255 : e);
        ram=expected; sh(0x34C,timers[a]); sh(0x56,(u16)(e*10001)); sh(0x14,(u16)(65535-e)); sh(0x18,(u16)(32767+e));
        memcpy(ps1ram+REC,expected,WIN); sine_value=trigs[e]; cosine_value=trigs[7-e];
        model_run=1; count=0; model(); model_run=0; cursor=0; ram=ps1ram+REC;
        st13__func_801102D4((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count && memcmp(expected,ps1ram+REC,WIN)==0);
    }
    ft_hook_debris=old; ft_hook_func_8001A050=oldsound; memcpy(ps1ram+REC,saved,WIN);
}
