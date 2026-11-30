/* DATA-OK: synthetic records and dispatch table. Model: st19/text_801141F4/St19_group_actor_frame_update.s.
 * The selected handler changes the motion sources and animation mode before
 * the assembly copies them. Every call observes the full guarded record;
 * both animation arms, their order and the final sub-record argument are checked. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__St19_group_actor_frame_update(ObjHdr *);
/* The dispatch table ends at D_80119D70: exactly two entries. */
extern u32 St19_group_actor_phases[2];
#define BASE 0x140000u
#define SIZE 0x620u
#define HANDLER (PS1_KSEG0_BASE + 0x12340u)
static u8 expected[SIZE];
static unsigned selected, mode, calls;
static void observe(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static void handler(unsigned index,StgRec *r) {
    unsigned i;
    FT_CHECK(index==selected && calls++==0 && (u8 *)r==ps1ram+BASE+16);observe();
    /* PS1-layout: motion at +0x14..+0x2B, rotation +0x54..+0x5B, mode +0x0D. */
    for(i=0x14;i<0x2C;i++)((u8 *)r)[i]=expected[16+i]=(u8)(i*13+selected);
    for(i=0x54;i<0x5C;i++)((u8 *)r)[i]=expected[16+i]=(u8)(i*19+selected);
    ((u8 *)r)[0xD]=expected[16+0xD]=(u8)mode;
    memcpy(expected+16+0x2C,expected+16+0x14,8);
    memcpy(expected+16+0x34,expected+16+0x1C,16);
    memcpy(expected+16+0x5C,expected+16+0x54,8);
}
static void handler0(StgRec *r){handler(0,r);}
static void handler1(StgRec *r){handler(1,r);}
_Static_assert(__builtin_types_compatible_p(__typeof__(&handler0),StgFn *),"dispatch type");
static const Ps1FnEntry entries[]={
    {HANDLER,(void (*)(void))handler0},{HANDLER+4,(void (*)(void))handler1},
};
static const char *const names[]={"h0","h1"};
static const Ps1FnTable table={entries,names,2,NULL,0};
static long long hook(int k,long long a,long long b,long long c) {
    int want=mode==0?(calls==1?FTG_2488:FTG_ST19_15008):(calls==1?FTG_33A28:calls==2?FTG_346C:FTG_ST19_15008);
    FT_CHECK(k==want && a==(long long)(uintptr_t)(ps1ram+BASE+16));
    FT_CHECK(b==(k==FTG_ST19_15008?(long long)(uintptr_t)(ps1ram+BASE+16+0x4E0):0) && c==0);
    FT_CHECK(calls<(mode==0?3u:4u));observe();
    ps1ram[BASE+16+0x120+calls]^=(u8)(0x51+calls);
    expected[16+0x120+calls]^=(u8)(0x51+calls);
    ++calls;return 0;
}
void functest_st19_St19_group_actor_frame_update(void) {
    static const u8 modes[]={0,1,0x80,0xFF};
    u8 saved[SIZE];u32 oldtable[2];unsigned i,m;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(oldtable,St19_group_actor_phases,sizeof oldtable);
    for(i=0;i<2;i++)St19_group_actor_phases[i]=HANDLER+4*i;
    pc_r4_install(&table);ft_gen_hook=hook;ft_hook_solsw105=hook;
    for(selected=0;selected<2;selected++)for(m=0;m<4;m++){
        mode=modes[m];for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+m+selected);
        expected[16+9]=(u8)selected;expected[16+0xD]=mode==0?1:0;
        memcpy(ps1ram+BASE,expected,SIZE);calls=0;
        st19__St19_group_actor_frame_update((ObjHdr *)(ps1ram+BASE+16));
        FT_CHECK(calls==(mode==0?3u:4u));observe();
    }
    ft_gen_hook=NULL;ft_hook_solsw105=NULL;pc_r4_install(NULL);memcpy(St19_group_actor_phases,oldtable,sizeof oldtable);memcpy(ps1ram+BASE,saved,SIZE);
}
