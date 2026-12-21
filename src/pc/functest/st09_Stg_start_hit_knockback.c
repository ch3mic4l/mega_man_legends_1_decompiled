/* DATA-OK: synthetic record patterns, flags and scripted bearing results.
 * st09/Stg_start_hit_knockback.s: byte +9 == 6 or no 0x38000000 hit bits ->
 * no stores/calls. Otherwise clear +108, bearing(), select its low halfword
 * or (result+0x800)&0xFFF, set velocity/flags, move(), then state=0,
 * mode=6 and halfword velocity += acceleration. Four added call-effect
 * scenarios check side-velocity reload, retained entry path, clear timing
 * and all post-move velocity/acceleration loads with wrapping stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st09__Stg_start_hit_knockback(StgRec *);
#define REC 0x140000u
static u8 before[2][sizeof(StgRec)];
static unsigned calls,edit_move,effects;
static s32 result;
static s16 heading,side;
static void put16(u8 *p,u32 v) { u16 h=(u16)v; memcpy(p,&h,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static u32 half(const u8 *p){u16 v;memcpy(&v,p,2);return v;}
static s32 signed16(u32 v){v&=0xffff;return v<0x8000?(s32)v:(s32)v-0x10000;}
static void call_effects(u8 *p,unsigned stage){
    static const u16 values[]={0,0x7fff,0x8000,0xffff};
    if(!effects)return;
    /* PS1-layout: complete actor image, bearing/move effect fields. */
    put16(p+0x48,values[effects-1]);put16(p+0x108,0x1357);put32(p+0xF8,0);p[9]=6;p[0xA]=0xa5;p[0x74]=0x5a;
    if(stage){put16(p+0x46,values[effects-1]);put16(p+0x4E,values[4-effects]);}
}
static s32 bearing(void *p,u8 *sub,s16 angle,s32 flag) {
    FT_CHECK(calls++==0 && p==ps1ram+REC+0x14 && sub==ps1ram+REC+0x100);
    FT_CHECK(angle==heading && flag==0);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0);
    call_effects(ps1ram+REC,0);return result;
}
static void move(u8 *p,s32 a,s32 b,s32 c) {
    FT_CHECK(calls++==1 && p==ps1ram+REC && a==0x80 && b==-0x300 && c==side);
    FT_CHECK(memcmp(p,before[1],sizeof(StgRec))==0);
    call_effects(p,1);if(edit_move) { put16(p+0x46 /* PS1-layout */,0x7fff); put16(p+0x4E /* PS1-layout */,1); }
}
void functest_st09_Stg_start_hit_knockback(void) {
    static const u8 modes[]={5,6,7,255};
    static const u32 flags[]={0,0x07ffffff,0x08000000,0x10000000,0x20000000,0x38000000,0xffffffff};
    static const s32 results[]={0,0xffff,0x10000,-1,-32768,-0x800,0x12345,0x7fff};
    static const s16 halves[]={-32768,-1,0,32767};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    unsigned m,f,r,h,e,i,active,scenario;
    memcpy(saved,ps1ram+REC,sizeof(saved));
    ft_hook_Bearing_turn_quadrant=bearing; ft_hook_Actor_move_by_heading=move;
    for(scenario=0;scenario<5;scenario++) for(m=0;m<4;m++) for(f=0;f<7;f++) for(r=0;r<8;r++) for(h=0;h<4;h++) for(e=0;e<2;e++) {
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+m+f+r+h+e);
        initial[9]=modes[m]; put32(initial+0xF8,flags[f]);
        heading=halves[h];side=halves[(h+1)%4];
        put16(initial+0x56,(u32)(s32)heading);put16(initial+0x48,(u32)(s32)side);
        result=results[r]; edit_move=e;effects=scenario; active=modes[m]!=6 && (flags[f]&0x38000000)!=0;
        memcpy(expected,initial,sizeof(expected));
        if(active) {
            put16(expected+0x108,0);memcpy(before[0],expected,sizeof(expected));call_effects(expected,0);side=(s16)signed16(half(expected+0x48));
            put16(expected+0x56,((u32)result&0xffff0000u)?((u32)result+0x800)&0xfff:(u32)result);
            put16(expected+0x44,0x80); put16(expected+0x46,0xfd00);
            put16(expected+0x4E,0x80); put16(expected+0xD4,8); expected[0x74]=1;
            memcpy(before[1],expected,sizeof(expected));
            call_effects(expected,1);if(e){put16(expected+0x46,0x7fff);put16(expected+0x4E,1);}
            expected[9]=6;expected[0xA]=0;put16(expected+0x46,half(expected+0x46)+half(expected+0x4E));
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st09__Stg_start_hit_knockback((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==(active?2:0));
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_Bearing_turn_quadrant=NULL; ft_hook_Actor_move_by_heading=NULL;
    memcpy(ps1ram+REC,saved,sizeof(saved));
}
