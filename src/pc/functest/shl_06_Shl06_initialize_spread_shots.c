/* DATA-OK: synthetic projectile, allocation failures, and callback trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void shl_06__Shl06_initialize_spread_shots(StgHdlRec *);
#define REC 0x140000u
#define CHILD 0x141000u
#define LEVEL 0xB56D8u
static int events[40], n, allocations, draws, mask, change_level;
static int args[8], aims;
static long long hook(int k, long long a, long long b, long long c) {
    StgRec *r=(StgRec *)(ps1ram+REC);
    if(k==FTG_NEARCLEAR) { FT_CHECK(a==-9 && b==0 && c==0); events[n++]=1; }
    else if(k==FTG_39B80) { FT_CHECK(a==0 && b==0 && c==0); events[n++]=2; return 0x18003; }
    else if(k==FTG_SHL06_8DD8) {
        FT_CHECK(a==(long long)(intptr_t)r && b==(long long)(intptr_t)(ps1ram+CHILD+0x400*(allocations-1)) && c==0);
        events[n++]=4;
    } else if(k==FTG_RAND) {
        events[n++]=5; r->f64=(u16)(1000+draws*37); return 0x21+draws++;
    } else {
        FT_CHECK(k==FTG_SHL06_8E44 && b==(s16)0x8003);
        FT_CHECK(a==(long long)(intptr_t)(aims ? ps1ram+CHILD+0x400*(allocations-1) : ps1ram+REC));
        events[n++]=3; args[aims++]=(int)c;
    }
    return 0;
}
static u8 *alloc(void) {
    int i=allocations++; events[n++]=6;
    if(change_level && allocations==4) ps1ram[LEVEL]=0;
    return (mask & (1<<i)) ? ps1ram+CHILD+0x400*i : NULL;
}
static void sound(s16 id, void *pos) { FT_CHECK(id==0x12a && pos==ps1ram+REC+0x14); events[n++]=7; }
void functest_shl_06_Shl06_initialize_spread_shots(void) {
    static const int offsets[]={128,-128,256,-256,384,-384};
    static const s8 levels[]={-1,0,1,2,127};
    u8 save[0x400], oldlevel=ps1ram[LEVEL]; unsigned l,m,ch,i; int want[40], wn, wa[8], an, count,d;
    memcpy(save,ps1ram+REC,sizeof(save));
    ft_gen_hook=hook; ft_hook_Pool_take_child_effect_slot=alloc; ft_hook_Sound_queue_command_at=sound;
    for(l=0;l<5;l++) for(m=0;m<8;m++) for(ch=0;ch<2;ch++) {
        StgRec *r=(StgRec *)(ps1ram+REC); memset(r,0,0x400); r->f0D=-9; r->f64=777; ps1ram[LEVEL]=(u8)levels[l];
        mask=(m*9)&63; change_level=ch; n=allocations=draws=aims=0;
        wn=an=d=0; want[wn++]=1; want[wn++]=2; want[wn++]=3; wa[an++]=777;
        count=levels[l]>0 ? (levels[l]>=2 && !ch ? 6 : 4) : 2;
        for(i=0;i<(unsigned)count;i++) { want[wn++]=6; if(mask&(1<<i)) { want[wn++]=4; want[wn++]=5; want[wn++]=3; wa[an++]=1000+d*37+offsets[i]+((0x21+d)&31); d++; } }
        want[wn++]=7; shl_06__Shl06_initialize_spread_shots((StgHdlRec *)r);
        FT_CHECK(n==wn && memcmp(events,want,wn*sizeof(int))==0); FT_CHECK(aims==an && memcmp(args,wa,an*sizeof(int))==0); FT_CHECK(allocations==count && draws==d);
    }
    ft_gen_hook=NULL; ft_hook_Pool_take_child_effect_slot=NULL; ft_hook_Sound_queue_command_at=NULL; memcpy(ps1ram+REC,save,sizeof(save)); ps1ram[LEVEL]=oldlevel;
}
