/* DATA-OK: synthetic inputs and assembly-derived trace and whole-record checks. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "runtime.h"
#include <string.h>
void st10__func_80101F5C(StgRec *);
#define REC 0x140000u
#define SIZE 0x400u
static int events[4], n, hit;
static s16 height;
static s32 turn(SVECTOR *a, SVECTOR *b, s16 c, s32 d) {
    StgRec *r=(StgRec *)(ps1ram+REC);
    FT_CHECK(memcmp(a,&((PL_WORK *)D_800B51B0)->pos,sizeof(*a))==0 && memcmp(b,&r->pos,sizeof(*b))==0 && c==(s16)0x8091 && d==0x18);
    events[n++]=1; r->f56=-1234; return 0x7fffffff;
}
static void move(u8 *p,s32 a,s32 b,s32 c) {
    StgRec *r=(StgRec *)p; FT_CHECK(p==ps1ram+REC && a==r->f44 && b==0 && c==0 && r->f56==(((u16)-1234+0x7fffffffu)&0xfff)); events[n++]=2;
}
static s32 probe(u8 *p) { FT_CHECK(p==ps1ram+REC); events[n++]=3; return hit; }
static s32 floor_height(u8 *p) { FT_CHECK(p==ps1ram+REC); events[n++]=4; return height; }
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
void functest_st10_func_80101F5C(void) {
    static const s16 deltas[]={-17,-16,0,16,17};
    u8 saved[SIZE], expected[SIZE]; StgRec *r=(StgRec *)(ps1ram+REC); unsigned state,h,d,zero,i;
    memcpy(saved,r,SIZE); ft_hook_func_80031BEC=turn; ft_hook_func_8002FEA4=move; ft_hook_func_8004B414=probe; ft_hook_func_80048E6C=floor_height;
    for(state=0;state<3;state++) for(h=0;h<2;h++) for(d=0;d<5;d++) for(zero=0;zero<2;zero++) {
        for(i=0;i<SIZE;i++) { expected[i]=(u8)(i*29u+state); } expected[0xA]=state; w16(expected+0x56,0x8091); w16(expected+0x2e,100); w16(expected+0x34a,zero?0:0x101);
        memcpy(r,expected,SIZE); hit=h?0x100:0; height=100+deltas[d]; n=0;
        if(state<2) {
            if(state==0) { expected[0xA]=1; w16(expected+0x44,0xc0); w16(expected+0x66,0x18); expected[0xAC]=9; }
            w16(expected+0x56,((u16)-1234+0x7fffffffu)&0xfff); w16(expected+0x16,(u16)height); w32(expected+0x20,(u32)(s32)height<<16);
            if(h || deltas[d]<=-17 || deltas[d]>=17) { memcpy(expected+0x14,expected+0x2c,0x18); w16(expected+0x56,(((u16)-1234+0x7fffffffu)+0x800)&0xfff); }
            if(zero) { expected[9]=1; expected[0xA]=0; expected[0xB]=0; }
        }
        st10__func_80101F5C(r); FT_CHECK(n==(state<2?4:0)); if(state<2) { static const int want[]={1,2,3,4}; FT_CHECK(memcmp(events,want,sizeof(want))==0); } FT_CHECK(memcmp(r,expected,SIZE)==0);
    }
    ft_hook_func_80031BEC=NULL; ft_hook_func_8002FEA4=NULL; ft_hook_func_8004B414=NULL; ft_hook_func_80048E6C=NULL; memcpy(r,saved,SIZE);
}
