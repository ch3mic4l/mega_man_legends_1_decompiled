/* DATA-OK: synthetic records and dispatch table. Model: st19/text_80112D00/func_80113048.s.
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
void st19__func_80113048(ObjHdr *);
extern u32 D_80119858[];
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
static void handler2(StgRec *r){handler(2,r);}
static void handler3(StgRec *r){handler(3,r);}
_Static_assert(__builtin_types_compatible_p(__typeof__(&handler0),StgFn *),"dispatch type");
static const Ps1FnEntry entries[]={
    {HANDLER,(void (*)(void))handler0},{HANDLER+4,(void (*)(void))handler1},
    {HANDLER+8,(void (*)(void))handler2},{HANDLER+12,(void (*)(void))handler3}
};
static const char *const names[]={"h0","h1","h2","h3"};
static const Ps1FnTable table={entries,names,4,NULL,0};
static long long hook(int k,long long a,long long b,long long c) {
    int want=mode==0?(calls==1?FTG_2488:FTG_ST19_13A2C):(calls==1?FTG_33A28:calls==2?FTG_346C:FTG_ST19_13A2C);
    FT_CHECK(k==want && a==(long long)(uintptr_t)(ps1ram+BASE+16));
    FT_CHECK(b==(k==FTG_ST19_13A2C?(long long)(uintptr_t)(ps1ram+BASE+16+0x4E0):0) && c==0);
    FT_CHECK(calls<(mode==0?3u:4u));observe();
    ps1ram[BASE+16+0x120+calls]^=(u8)(0x51+calls);
    expected[16+0x120+calls]^=(u8)(0x51+calls);
    ++calls;return 0;
}
void functest_st19_func_80113048(void) {
    static const u8 modes[]={0,1,0x80,0xFF};
    u8 saved[SIZE];u32 oldtable[4];unsigned i,m;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(oldtable,D_80119858,sizeof oldtable);
    for(i=0;i<4;i++)D_80119858[i]=HANDLER+4*i;
    pc_r4_install(&table);ft_gen_hook=hook;ft_hook_solsw105=hook;
    for(selected=0;selected<4;selected++)for(m=0;m<4;m++){
        mode=modes[m];for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+m+selected);
        expected[16+9]=(u8)selected;expected[16+0xD]=mode==0?1:0;
        memcpy(ps1ram+BASE,expected,SIZE);calls=0;
        st19__func_80113048((ObjHdr *)(ps1ram+BASE+16));
        FT_CHECK(calls==(mode==0?3u:4u));observe();
    }
    ft_gen_hook=NULL;ft_hook_solsw105=NULL;pc_r4_install(NULL);memcpy(D_80119858,oldtable,sizeof oldtable);memcpy(ps1ram+BASE,saved,SIZE);
}
