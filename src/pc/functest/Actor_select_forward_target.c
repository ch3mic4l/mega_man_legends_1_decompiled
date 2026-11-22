/* Selection oracle gathers the 20 asm candidates then ranks qualifying dot
 * products, preserving the first winner on ties. Shared measured libgte
 * callees normalize each candidate in original order; their final register
 * effects are compared too. Synthetic records cover both full pools. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "../gte/gte_state.h"
#include <stdint.h>
#include <limits.h>
#include <string.h>
u8 *Actor_select_forward_target(u8*,s32,u32,s32);
extern s16 D_80092348[];
#define P0 0x9F108u
#define P1 0xC3580u
#define N0 (16*0x3C0)
#define N1 (4*0x5A4)
#define ACTOR 0x120000u
static u32 seed=0x35C90u;
static u32 rnd(void){seed=seed*1664525u+1013904223u;return seed;}
static void wh(u8*p,s16 v){memcpy(p,&v,2);}
static void ww(u8*p,u32 v){memcpy(p,&v,4);}
static s16 rh(const u8*p){s16 v;memcpy(&v,p,2);return v;}
static u32 rw(const u8*p){u32 v;memcpy(&v,p,4);return v;}
static u8 a[0x140],p0[N0+32],p1[N1+32];
static u8 *record(unsigned i) {return i<16?p0+16+i*0x3C0:p1+16+(i-16)*0x5A4;}
static void setup(void) {
    unsigned i;
    memset(a,0xA7,sizeof(a));memset(p0,0xC3,sizeof(p0));memset(p1,0xD9,sizeof(p1));
    wh(a+0x14,0);wh(a+0x18,0);wh(a+0x56,0);wh(a+0x116,0);
    /* PS1-layout: actor flags +0, XZ +14/+18, distance +80; pool strides 3C0/5A4. */
    for(i=0;i<20;i++){u8*r=record(i);r[0]=0;ww(r+0x80,0);wh(r+0x14,0);wh(r+0x18,-1000);}
}
static void run(s32 turn,u32 limit,s32 threshold) {
    s32 along[20],half[20],best=0;unsigned i;u8 *want=0,*got;
    s32 angle=rh(a+0x56)+rh(a+0x116),side=(s32)((u32)angle+(u32)turn);
    s16 fx=(s16)-rsin(angle),fz=(s16)-rcos(angle),sx=(s16)-rsin(side),sz=(s16)-rcos(side);
    PcGte before=pc_gte,after;
    for(i=0;i<20;i++) {
        u8*r=record(i);VECTOR d={0};SVECTOR n={0};
        along[i]=INT_MIN;half[i]=-1;
        /* PS1-layout: actor flags +0, XZ +14/+18, distance +80; pool strides 3C0/5A4. */
        if(!(r[0]&3)||rw(r+0x80)>limit)continue;
        d.vx=(s32)rh(r+0x14)-rh(a+0x14);d.vz=(s32)rh(r+0x18)-rh(a+0x18);
        VectorNormalS(&d,&n);
        along[i]=(s32)fx*n.vx+(s32)fz*n.vz;
        half[i]=(s32)sx*n.vx+(s32)sz*n.vz;
    }
    after=pc_gte;
    for(i=0;i<20;i++)if(half[i]>=0 && along[i]>=threshold && along[i]>best) {
        best=along[i];want=ps1ram+(i<16?P0+i*0x3C0:P1+(i-16)*0x5A4);
    }
    memcpy(ps1ram+ACTOR,a,sizeof(a));memcpy(ps1ram+P0-16,p0,sizeof(p0));memcpy(ps1ram+P1-16,p1,sizeof(p1));
    pc_gte=before;got=Actor_select_forward_target(ps1ram+ACTOR,turn,limit,threshold);
    FT_CHECK(got==want);
    FT_CHECK(memcmp(&pc_gte,&after,sizeof(after))==0);
    FT_CHECK(memcmp(ps1ram+ACTOR,a,sizeof(a))==0);
    FT_CHECK(memcmp(ps1ram+P0-16,p0,sizeof(p0))==0 && memcmp(ps1ram+P1-16,p1,sizeof(p1))==0);
}
void functest_Actor_select_forward_target(void) {
    unsigned i,j,k;static const s32 turns[]={0,1,1024,2048,3072,-1,INT_MIN,INT_MAX};
    static const s32 thresholds[]={INT_MIN,-1,0,1,0x1000000,INT_MAX};
    for(i=0;i<=1024;i++)D_80092348[i]=(s16)(i*4);
    for(i=0;i<20;i++)for(j=0;j<256;j++) {
        setup();record(i)[0]=(u8)j;ww(record(i)+0x80,(u32)INT_MIN);
        run(0,0x7FFFFFFFu,0);run(0,(u32)INT_MIN,0);run(0,0xFFFFFFFFu,0);
    }
    for(i=0;i<8;i++)for(j=0;j<6;j++) {
        setup();for(k=0;k<20;k++){record(k)[0]=3;wh(record(k)+0x14,(s16)((k%5-2)*1000));wh(record(k)+0x18,(s16)((k/5-2)*1000));}
        run(turns[i],0,thresholds[j]);
    }
    /* Ties within and across pools: earliest record wins. */
    setup();for(i=0;i<20;i++)record(i)[0]=1;run(0,0,0);
    /* Nonzero headings with extreme turns: the heading sum plus turn wraps (addu at 0x80035D20 / 0x80035D44). */
    for(i=0;i<8;i++)for(j=0;j<4;j++) {
        static const s16 h56[]={1,-1,0x7FFF,-0x8000},h116[]={0,0,0x7FFF,-0x8000};
        setup();wh(a+0x56,h56[j]);wh(a+0x116,h116[j]);
        for(k=0;k<20;k++){record(k)[0]=3;wh(record(k)+0x14,(s16)((k%5-2)*1000));wh(record(k)+0x18,(s16)((k/5-2)*1000));}
        run(turns[i],0,0);run(turns[i],0,INT_MIN);
    }
    for(i=0;i<10000;i++) {
        s32 turn,threshold;u32 limit;
        setup();wh(a+0x14,(s16)(rnd()%10001-5000));wh(a+0x18,(s16)(rnd()%10001-5000));
        wh(a+0x56,(s16)rnd());wh(a+0x116,(s16)rnd());
        /* PS1-layout: actor flags +0, XZ +14/+18, distance +80; pool strides 3C0/5A4. */
        for(j=0;j<20;j++){u8*r=record(j);r[0]=(u8)rnd();ww(r+0x80,rnd());wh(r+0x14,(s16)(rnd()%10001-5000));wh(r+0x18,(s16)(rnd()%10001-5000));}
        turn=(s32)rnd();threshold=(s32)(rnd()%40000001)-20000000;limit=rnd();run(turn,limit,threshold);
    }
}
