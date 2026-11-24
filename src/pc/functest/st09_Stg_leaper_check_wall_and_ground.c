/* DATA-OK: synthetic record bytes, heights and collision return masks.
 * Stg_leaper_check_wall_and_ground.s resets FLAG_OFF before collision(), reloads lb +74 after it,
 * compares the height return with lh +2E after ground(), and reloads +75
 * and all backup motion bytes before restoring. Five scripted callee-effect
 * scenarios also check flag-word reloads and entry-time f54 preservation. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void st09__Stg_leaper_check_wall_and_ground(StgRec *);
#define REC 0x140000u
#define FLAG_OFF 0xEC
#define SNAP_OFF 0x38
#define RESTORE_F54 1
static u8 before[2][sizeof(StgRec)];
static unsigned calls,effects;
static s32 collision,ground;
static void put16(u8 *p,u32 v) {u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v) {memcpy(p,&v,4);}
static u32 word(const u8 *p) {u32 v;memcpy(&v,p,4);return v;}
static s32 half(const u8 *p) {u16 v;memcpy(&v,p,2);return v<0x8000?(s32)v:(s32)v-0x10000;}
/* Controlled stub effects, not the asm model. Apply the same fixed writes
 * to the expected image and the live record at the selected call boundary. */
static void call_effects(u8 *r,unsigned stage) {
    if(!effects)return;
    put16(r+0x54 /* PS1-layout */,stage?0x3579:0x2468);
    put32(r+FLAG_OFF /* PS1-layout */,stage?0x800:(0x10u<<effects));
    if(stage==0) { ((StgRec *)r)->f74=effects==2?255:0;return; }
    ((StgRec *)r)->f75=effects==4?128:0;
    put16(r+0x2C /* PS1-layout */,0x1357);
    put16(r+0x2E /* PS1-layout */,effects==3?(u32)ground:0x1234);
    put32(r+0x30 /* PS1-layout */,0xa1b2c3d4);
    put32(r+0x34 /* PS1-layout */,0x12345678);
    put32(r+0x38 /* PS1-layout */,0x23456789);
    put32(r+0x3C /* PS1-layout */,0x3456789a);
    put32(r+0x40 /* PS1-layout */,0x456789ab);
}
static long long probe(int kind,long long a,long long b,long long c) {
    unsigned stage=calls++;
    FT_CHECK(stage<2 && kind==(stage==0?FTG_B414:FTG_8E6C));
    FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==0 && c==0);
    if(stage<2) {
        FT_CHECK(memcmp(ps1ram+REC,before[stage],sizeof(StgRec))==0);
        call_effects(ps1ram+REC,stage);
    }
    return stage==0?collision:ground;
}
void functest_st09_Stg_leaper_check_wall_and_ground(void) {
    static const u8 bytes[]={0,1,128,255};
    static const s32 heights[]={-32769,-32768,-1,0,1,32767,32768,65536};
    static const s16 targets[]={-32768,-1,0,1,32767};
    static const s32 hits[]={0,0xff,0x100,0x200,0x400,0x800,0xf00,0x1000,-1};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)];
    StgRec expected_record;
    u8 *expected=(u8 *)&expected_record;
    unsigned a,b,h,t,m,e,i,needed;
    memcpy(saved,ps1ram+REC,sizeof(saved));ft_gen_hook=probe;
    for(a=0;a<4;a++)for(b=0;b<4;b++)for(h=0;h<8;h++)for(t=0;t<5;t++)for(m=0;m<9;m++)for(e=0;e<5;e++) {
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+a+b+h+t+m+e);
        initial[0x74]=bytes[a];initial[0x75]=bytes[b];put16(initial+0x2E,(u32)(s32)targets[t]);
        effects=e;collision=hits[m];ground=heights[h];memcpy(expected,initial,sizeof(expected_record));
        /* PS1-layout: byte offsets below view the complete expected_record object. */
        if(RESTORE_F54)put16(expected+0x54,0);
        put32(expected+FLAG_OFF,0);memcpy(before[0],expected,sizeof(expected_record));
        call_effects(expected,0);
        if(collision&0xf00)put32(expected+FLAG_OFF,word(expected+FLAG_OFF)|1);
        memcpy(before[1],expected,sizeof(expected_record));needed=1;
        if(expected[0x74]==0) {
            needed=2;call_effects(expected,1);
            /* PS1-layout: byte offsets below view the complete expected_record object. */
            if(ground==half(expected+0x2E)) {
                /* PS1-layout: byte offsets below view the complete expected_record object. */
                put16(expected+0x16,(u32)ground);put32(expected+SNAP_OFF,(u32)ground<<16);
            } else if(expected[0x75]==0) {
                /* PS1-layout: byte offsets below view the complete expected_record object. */
                memcpy(expected+0x14,expected+0x2C,8);memcpy(expected+0x1C,expected+0x34,16);
                put32(expected+FLAG_OFF,word(expected+FLAG_OFF)|4);
            }
            /* PS1-layout: byte offsets below view the complete expected_record object. */
            put32(expected+FLAG_OFF,word(expected+FLAG_OFF)|2);
        }
        /* PS1-layout: byte offsets below view the complete expected_record object. */
        if(RESTORE_F54)memcpy(expected+0x54,initial+0x54,2);
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;
        st09__Stg_leaper_check_wall_and_ground((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected_record))==0);
    }
    ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));
}
