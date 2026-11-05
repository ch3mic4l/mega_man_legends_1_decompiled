/* DATA-OK: synthetic signed halfwords and patterned record guards.
 * Asm st09/func_8011661C: lh +56 and +D6, equal -> one tail-handler call;
 * otherwise lh +54, zero skips easing, signed >=0x800 adds 0x20 else
 * subtracts it; halfword stores and andi 0xFFF. Signed target < heading
 * subtracts 0x40, otherwise adds it; another halfword store and andi.
 * Snapshots prove equality calls before any write; four scripted callback
 * effects must survive the equal-return path. The matrix covers signed equality/order, zero easing, the 0x800 threshold,
 * halfword wrap and 12-bit masking. A compiled hand mutant changes
 * the positive heading step from 0x40 to 0x41 (temporary build copy). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st09__func_8011661C(StgRec *);
#define REC 0x140000u
static u8 snapshot[sizeof(StgRec)];
static unsigned calls,effects;
static void call_effects(u8 *p){
    static const u8 modes[]={0,1,254,255};
    if(!effects)return;
    /* PS1-layout: complete actor image, halfword fields and state bytes. */
    {u16 h=(u16)(0xa123u+effects);memcpy(p+0x54,&h,2);h=(u16)(0xb234u+effects);memcpy(p+0x56,&h,2);}
    p[0]=(u8)(0xc0+effects);p[9]=modes[effects-1];p[0xA]=(u8)(0xd0+effects);
}
static long long record_call(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_ST09_600C && (StgRec *)(uintptr_t)a==(StgRec *)(ps1ram+REC));
    FT_CHECK(b==0 && c==0); calls++;
    memcpy(snapshot,ps1ram+REC,sizeof(snapshot));
    call_effects(ps1ram+REC);
    return 0;
}
static void put16(u8 *p,s32 v) { u16 h=(u16)v; memcpy(p,&h,2); }
void functest_st09_func_8011661C(void) {
    static const s16 values[]={-32768,-1,0,1,31,32,63,64,0x7ff,0x800,0xfff,32767};
    u8 saved[sizeof(StgRec)], initial[sizeof(StgRec)], expected[sizeof(StgRec)];
    unsigned h,t,e,i,scenario;
    memcpy(saved,ps1ram+REC,sizeof(saved)); ft_gen_hook=record_call;
    for(scenario=0;scenario<5;scenario++) for(h=0;h<12;h++) for(t=0;t<12;t++) for(e=0;e<12;e++) {
        s32 heading=values[h],target=values[t],ease=values[e],next;
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+h+t+e);
        put16(initial+0x56,heading); put16(initial+0xD6,target); put16(initial+0x54,ease);
        memcpy(expected,initial,sizeof(expected));effects=scenario;
        if(heading!=target) {
            if(ease) put16(expected+0x54,(ease+(ease>=0x800?32:-32))&0xfff);
            next=(heading+(target<heading?-64:64))&0xfff;
            put16(expected+0x56,next);
        }
        if(heading==target)call_effects(expected);
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st09__func_8011661C((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==(heading==target));
        if(calls) FT_CHECK(memcmp(snapshot,initial,sizeof(initial))==0);
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
