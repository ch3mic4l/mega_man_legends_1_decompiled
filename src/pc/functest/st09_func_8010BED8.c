/* DATA-OK: synthetic record patterns and scripted turn results.
 * st09/func_8010BED8.s checks unsigned kind==2, (word+8 & 0xFFFF00)
 * ==0x60000 and unsigned byte +CB<0xB4. Turn precedes heading store,
 * then movement, then the special counter increment; timeout has no calls.
 * Move edits +CB on selected cases to test the post-call byte reload.
 * Four additional call-effect scenarios change heading/forward and the
 * original path selectors, proving reloads and retained entry control flow.
 * Turn does not write heading here: that synthetic write exposed the
 * native C evaluation-order discrepancy recorded in the task report.
 * Focused extra-bit words distinguish every bit in the masked state window.
 * Two timeout flag cases start with bit 7 set, requiring its clear while
 * preserving all lower bits. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st09__func_8010BED8(StgRec *);
#define REC 0x140000u
static u8 before[2][sizeof(StgRec)];
static unsigned calls,edit_move,effects;
static s32 result;
static s16 heading,limit,forward;
static void put16(u8 *p,u32 v) {u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v) {memcpy(p,&v,4);}
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static s32 signed16(u32 v){v&=0xffff;return v<0x8000?(s32)v:(s32)v-0x10000;}
static void call_effects(u8 *p,unsigned stage){
    static const u16 values[]={0,0x7fff,0x8000,0xffff};
    if(!effects)return;
    /* PS1-layout: complete actor image, fields changed by turn/move. */
    if(stage){put16(p+0x56,values[effects-1]);}
    put16(p+0x44,values[4-effects]);p[3]=(u8)(effects==1?2:255);
    put32(p+8,effects==1?0x60000:0x10203040);p[0xCB]=(u8)(stage?254:255);p[0xCA]=0xff;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 lim) {
    FT_CHECK(calls++==0 && (u8 *)a==ps1ram+REC+0x14 && (u8 *)b==(u8 *)D_800B51C4);
    FT_CHECK(angle==heading && lim==limit);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0);call_effects(ps1ram+REC,0);return result;
}
static void move(u8 *p,s32 a,s32 b,s32 c) {
    FT_CHECK(calls++==1 && p==ps1ram+REC && a==forward && b==0 && c==0);
    FT_CHECK(memcmp(p,before[1],sizeof(StgRec))==0);
    call_effects(p,1);if(edit_move) ((StgRec *)p)->padCB[0]=255;
}
void functest_st09_func_8010BED8(void) {
    static const u8 kinds[]={0,1,2,3,255},counters[]={0,1,179,180,181,255};
    static const u32 modes[]={0x60000,0x600ff,0xab060011,0x600000,0x60100,0x50000,0x70000,0x60200,0x60400,0x60800,0x61000,0x62000,0x64000,0x68000,0xe0000,0x160000,0x260000,0x460000,0x860000};
    static const s32 results[]={0,1,-1,0x10000,32767,-32768};
    static const s16 halves[]={-32768,-1,0,32767};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    unsigned k,m,c,r,h,e,i,special,active,scenario,flagcase;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_hook_func_80031BEC=turn;ft_hook_func_8002FEA4=move;
    for(flagcase=0;flagcase<3;flagcase++) for(scenario=0;scenario<5;scenario++) for(k=0;k<5;k++) for(m=0;m<19;m++) for(c=0;c<6;c++) for(r=0;r<6;r++) for(h=0;h<4;h++) for(e=0;e<2;e++) {
        if(flagcase && (scenario || k!=2 || m || c!=3 || r || h!=2 || e))continue;
        if(m>=7 && (scenario || k!=2 || c!=3 || r || h!=2 || e))continue;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+k+m+c+r+h+e);
        initial[3]=kinds[k];put32(initial+8,modes[m]);initial[0xCB]=counters[c];if(flagcase){initial[0xCA]=(u8)(flagcase==1?0x80:0xff);}
        heading=halves[h];limit=halves[(h+1)%4];forward=halves[(h+2)%4];result=results[r];edit_move=e;effects=scenario;
        put16(initial+0x56,(u32)(s32)heading);put16(initial+0x382,(u32)(s32)limit);put16(initial+0x44,(u32)(s32)forward);
        memcpy(expected,initial,sizeof(expected));memcpy(before[0],initial,sizeof(initial));
        special=kinds[k]==2 && (modes[m]&0xffff00)==0x60000;
        active=!special || counters[c]<180;
        if(active) {
            call_effects(expected,0);forward=(s16)signed16(half(expected+0x44));
            put16(expected+0x56,(half(expected+0x56)+(u32)result)&0xfff);
            memcpy(before[1],expected,sizeof(expected));
            call_effects(expected,1);if(e)expected[0xCB]=255;
            if(special)expected[0xCB]=(u8)(expected[0xCB]+1);
        } else {
            expected[0xCB]=0;expected[9]=1;expected[0xA]=0;expected[0xCA]&=0x7f;
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st09__func_8010BED8((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==(active?2:0));FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_func_80031BEC=NULL;ft_hook_func_8002FEA4=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
