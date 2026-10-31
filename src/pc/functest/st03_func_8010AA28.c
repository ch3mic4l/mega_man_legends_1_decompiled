/* DATA-OK: synthetic state and assembly-derived call sequence. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st03__func_8010AA28(StgRec *);
extern SVECTOR D_8011709C[];
#define REC 0x140000u
#define SIZE 0x400u
static int events[4], n;
static s32 flag_value, turn_value;
static s32 query(u32 id) { FT_CHECK(id==0x609); events[n++]=1; return flag_value; }
static long long generic(int kind, long long a, long long b, long long c) {
    FT_CHECK(b==0 && c==0);
    if (kind==FTG_DCD0) { FT_CHECK(a==0x609); events[n++]=2; }
    else { FT_CHECK(kind==FTG_DA8C && a==0x607); events[n++]=4; }
    return 0;
}
static s32 turn(SVECTOR *a, SVECTOR *b, s16 c, s32 d) {
    FT_CHECK(memcmp(a,&((StgRec *)(ps1ram+REC))->pos,sizeof(*a))==0 && b==D_8011709C && c==(s16)0x8091 && d==0x40);
    events[n++]=3;
    ((StgRec *)(ps1ram+REC))->f56=-1234;
    return turn_value;
}
static void w16(u8 *p, u16 v) { memcpy(p,&v,2); }
void functest_st03_func_8010AA28(void) {
    static const s32 turns[]={0,1,-1,0x10000,0x7fffffff,(s32)(1u << 31)};
    u8 saved[SIZE], expected[SIZE]; unsigned state,flag,neg,t,j; int want[4], count;
    StgRec *r=(StgRec *)(ps1ram+REC);
    memcpy(saved,r,SIZE); ft_hook_Sce_flag_test=query; ft_gen_hook=generic; ft_hook_func_80031BEC=turn;
    for(state=0;state<7;state++) for(flag=0;flag<2;flag++) for(neg=0;neg<2;neg++) for(t=0;t<sizeof(turns)/sizeof(turns[0]);t++) {
        for(j=0;j<SIZE;j++) expected[j]=(u8)(j*19u+state+flag);
        expected[0xA]=state; expected[0xA7]=neg?0x80:0x7f; w16(expected+0x56,0x8091);
        memcpy(r,expected,SIZE); flag_value=flag; turn_value=turns[t]; n=0; count=0;
        if(state==0) expected[0xA]++;
        if(state==0 || state==1 || state==3 || state==4) {
            want[count++]=1;
            if(flag) { want[count++]=2; expected[0xAC]=state<2?0x14:state==3?0x11:1; expected[0xA]++; if(state<2) w16(expected+0x34c,0x46); if(state==3) w16(expected+0x56,0x800); }
        } else if(state==2 && neg) { expected[0xAC]=0x15; expected[0xA]++; }
        else if(state==5) { want[count++]=3; w16(expected+0x56,((u16)-1234+(u16)turn_value)&0xfff); if((u16)turn_value==0) { want[count++]=4; expected[0xAC]=0x11; expected[0xA]++; } }
        st03__func_8010AA28(r);
        FT_CHECK(n==count && memcmp(events,want,count*sizeof(int))==0);
        FT_CHECK(memcmp(r,expected,SIZE)==0);
    }
    ft_hook_Sce_flag_test=NULL; ft_gen_hook=NULL; ft_hook_func_80031BEC=NULL; memcpy(r,saved,SIZE);
}
