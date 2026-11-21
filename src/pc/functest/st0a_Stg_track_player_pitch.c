/* DATA-OK: synthetic boundary values and record offsets, not game data. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st0a__Stg_track_player_pitch(StgRec *);
void st0c__Stg_track_player_pitch(StgRec *);
void st10__Stg_track_player_pitch(StgRec *);
void st11__Stg_track_player_pitch(StgRec *);
#define REC 0x1d0000u
#define PLAYER 0x0b51b0u
#define SIZE 0x400u
static void w16(u8 *p, unsigned v) { u16 h=(u16)v; memcpy(p,&h,2); }
static void w32(u8 *p, u32 v) { memcpy(p,&v,4); }
static u16 h16(const u8 *p) { u16 h; memcpy(&h,p,2); return h; }
/* The assembly's helper calls, reduced to their independently read halfword stores. */
static u16 helper(unsigned target, unsigned current, int reverse, int second) {
    int delta=(int)target-(int)current;
    if (delta<0) delta=-delta;
    if (delta<33) return (u16)(second ? current : target);
    if (second) return (u16)(target + ((current<target) != reverse ? 32 : -32));
    return (u16)(current + ((current<target) != reverse ? -32 : 32));
}
static void model(u8 *r, u8 *pl, int different, unsigned pitch) {
    unsigned a,b; u32 v;
    /* PS1-layout: assembly-selected bytes and halfwords of record and player. */
    if (!different) {
        if ((s16)h16(r+0x368)!=(s16)h16(r+0x328)) { /* PS1-layout */
            a=h16(r+0x368)&0xfff; b=h16(r+0x328)&0xfff; /* PS1-layout */
            if (a<0x800) w16(r+0x328,helper(a,b,!(b>=0x800 && b<0xfff),0)); /* PS1-layout */
            if (a>=0x800 && a<0xfff) w16(r+0x328,helper(a,b,!(b<0x800),0)); /* PS1-layout */
        }
    } else {
        memcpy(pl+0xc4 /* PS1-layout */,pl+0x14 /* PS1-layout */,8);
        a=h16(r+0x328)&0xfff; b=pitch; /* PS1-layout */
        w16(r+0x368 /* PS1-layout */,b); w16(r+0x328 /* PS1-layout */,b);
        if (a<0x800) w16(r+0x328,helper(a,b,!(b>=0x800 && b<0xfff),1)); /* PS1-layout */
        if (a>=0x800 && a<0xfff) w16(r+0x328,helper(a,b,!(b<0x800),1)); /* PS1-layout */
    }
    memcpy(&v,r+0x80 /* PS1-layout */,4); w32(r+0x348 /* PS1-layout */,v);
}
void functest_st0a_Stg_track_player_pitch(void) {
    static const u16 values[]={0,1,0x1f,0x20,0x21,0x7ff,0x800,0x801,0xffe,0xfff,0x1000,0xffff};
    void (*const funcs[])(StgRec *)={st0a__Stg_track_player_pitch,st0c__Stg_track_player_pitch,st10__Stg_track_player_pitch,st11__Stg_track_player_pitch};
    u8 *saved=malloc(PS1_RAM_SIZE), want[SIZE], player[0x100]; unsigned f,i,j,d,k,p;
    FT_CHECK(saved!=NULL); if(!saved) return;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for(f=0;f<4;f++) for(d=0;d<2;d++) for(p=0;p<3;p++) for(i=0;i<sizeof(values)/sizeof(values[0]);i++) for(j=0;j<sizeof(values)/sizeof(values[0]);j++) {
        for(k=0;k<SIZE;k++) ps1ram[REC+k]=(u8)(k*31u+i+j);
        for(k=0;k<0x100;k++) ps1ram[PLAYER+k]=(u8)(k*17u+j);
        w16(ps1ram+REC+0x328,values[i]); w16(ps1ram+REC+0x368,values[j]); w16(ps1ram+REC+0x366,0);
        /* Coincident horizontal coordinates give known vertical angles. */
        w16(ps1ram+REC+0x198,0); w16(ps1ram+REC+0x19a,0); w16(ps1ram+REC+0x19c,0);
        w16(ps1ram+PLAYER+0x14,0); w16(ps1ram+PLAYER+0x16,p==1?1:0xffff); w16(ps1ram+PLAYER+0x18,0);
        w16(ps1ram+REC+0x366,p==0?0:1);
        w32(ps1ram+REC+0x80,0x12345678); w32(ps1ram+REC+0x348,d?0:0x12345678);
        memcpy(want,ps1ram+REC,SIZE); memcpy(player,ps1ram+PLAYER,sizeof player);
        model(want,player,d,p==0?0:(p==1?0x400:0xc00)); funcs[f]((StgRec *)(ps1ram+REC));
        FT_CHECK(memcmp(want,ps1ram+REC,SIZE)==0);
        FT_CHECK(memcmp(player,ps1ram+PLAYER,sizeof player)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
