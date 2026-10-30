/* DATA-OK: synthetic scene inputs and expectations derived from the PS1 instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "runtime.h"
#include <string.h>
void st0f__func_80103A74(StgRec *);
extern u8 D_800987B0[];
#define REC 0x140000u
#define SIZE 0x400u
static int events[10], n, busy, advance;
static s32 delta;
static StgRec *r;
static long long generic(int k,long long a,long long b,long long c) {
    switch(k) {
    case FTG_ST0F_3C28: FT_CHECK(a==(long long)r && b==0 && c==0); events[n++]=1; r->f09=9; return 0;
    case FTG_ST0F_3CD8: FT_CHECK(a==(long long)r && b==0 && c==0); events[n++]=2; r->f09=9; return advance;
    case FTG_TURN1D5C: FT_CHECK(a==(s16)0xfedc && b==(s16)0x8001 && c==0x30); events[n++]=3; r->f56=-1; return delta;
    case FTG_BUSY3A13C: FT_CHECK(a==0 && b==0 && c==0); events[n++]=4; return busy;
    case FTG_ST0F_3E08: FT_CHECK(a==0 && b==0 && c==0); events[n++]=5; return 7;
    case FTG_63BC8: FT_CHECK(a==(s32)((1u << 31) + 0x140014u) && b==3 && (unsigned long long)c==(7ull<<32)); events[n++]=6; return 0;
    case FTG_22A8: FT_CHECK(a==(long long)r && b==8 && c==0); events[n++]=7; r->f09=9; return 0;
    case FTG_51B68: FT_CHECK(a==(long long)r && b==1 && (unsigned long long)c==0xffffffffu); events[n++]=9; return 0;
    default: FT_CHECK(0); return 0;
    }
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 limit) {
    FT_CHECK(memcmp(a,&r->pos,sizeof(*a))==0 && memcmp(b,&((PL_WORK *)D_800B51B0)->pos,sizeof(*b))==0 && angle==(s16)0x8001 && limit==0x30);
    events[n++]=3; r->f56=-1; return delta;
}
static void camera(void) { events[n++]=8; r->f09=9; }
static u32 busy_hook(void) { return (u32)generic(FTG_BUSY3A13C, 0, 0, 0); }
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
void functest_st0f_func_80103A74(void) {
    static const s32 turns[]={0,1,0x10000,0x7fffffff};
    u8 saved[SIZE], expected[SIZE], old00, oldbd; u8 oldbusy=D_800987B0[0];
    PL_WORK *pl=(PL_WORK *)D_800B51B0; unsigned phase, b, t, i; int want[10], count;
    FtBusyQuery *oldquery=ft_hook_func_8003A13C;
    r=(StgRec *)(ps1ram+REC); memcpy(saved,r,SIZE); old00=pl->f00; oldbd=pl->fBD;
    ft_gen_hook=generic; ft_hook_func_80031BEC=turn; ft_hook_camera_end_restore=camera;
    ft_hook_func_8003A13C=busy_hook;
    for(phase=0;phase<6;phase++) for(b=0;b<2;b++) for(t=0;t<4;t++) {
        for(i=0;i<SIZE;i++) { expected[i]=(u8)(i*11u+phase); }
        expected[9]=phase; w16(expected+0x56,0x8001); w16(expected+0x64,0x30); w16(expected+0x348,0xfedc);
        memcpy(r,expected,SIZE); pl->f00=0x80; pl->fBD=0xff; D_800987B0[0]=b; busy=b; advance=b; delta=turns[t]; n=0; count=0;
        if(phase==0) { want[count++]=1; expected[9]=10; }
        if(phase==1) { want[count++]=2; expected[9]=b?10:9; }
        if(phase==2 || phase==4) {
            want[count++]=3; w16(expected+0x56,((u16)-1+(u32)delta)&0xfff);
            if(((u32)delta<<16)==0) { want[count++]=4; if(!b) {
                if(phase==2) { want[count++]=5; want[count++]=6; want[count++]=7; expected[9]=10; expected[10]=0; }
                else { expected[9]=1; }
            } }
        }
        if(phase==3 && !b) { want[count++]=8; expected[9]=10; }
        want[count++]=9;
        st0f__func_80103A74(r);
        FT_CHECK(n==count && memcmp(events,want,count*sizeof(int))==0); FT_CHECK(memcmp(r,expected,SIZE)==0);
        FT_CHECK(pl->f00==((phase==4 && !b && ((u32)delta<<16)==0)?0x82:0x80));
        FT_CHECK(pl->fBD==((phase==4 && !b && ((u32)delta<<16)==0)?0xbf:0xff));
    }
    ft_gen_hook=NULL; ft_hook_func_80031BEC=NULL; ft_hook_camera_end_restore=NULL; D_800987B0[0]=oldbusy; pl->f00=old00; pl->fBD=oldbd; memcpy(r,saved,SIZE);
    ft_hook_func_8003A13C=oldquery;
}
