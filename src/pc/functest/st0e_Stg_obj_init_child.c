/* DATA-OK: synthetic parent/child records and stage bytes. Asm B89C:
 * stage-dependent parameter and child coordinates, null allocation, three
 * ordered calls, all parent/child stores; stage is re-read after allocation. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "startscr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0e__Stg_obj_init_child(StgRec *);
#define REC 0x140000u
#define CHILD 0x142000u
static u8 expected[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static unsigned calls, initial_stage, later_stage, allocated;
static u8 *stage_byte(void) {
    return (u8 *)D_800C1B10 + 0x50; /* PS1-layout: stage byte in Game_work (0x210 bytes). */
}
static void word(unsigned off,u32 v) { memcpy(expected+off,&v,4); }
static void half(unsigned off,u16 v) { memcpy(expected+off,&v,2); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram,expected,sizeof(expected))==0); }
static u8 *allocate(void) {
    FT_CHECK(calls++==1);
    word(REC+0x40,0x2E808080); expected[REC+8]=1; expected[REC+9]=expected[REC+0xA]=0; word(REC+0x2C,0x1000); snapshot();
    expected[stage_byte()-ps1ram]=later_stage; *stage_byte()=(u8)later_stage;
    return allocated?ps1ram+CHILD:NULL;
}
static long long call(int kind,long long a,long long b,long long c) {
    FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && c==0);
    if(calls==0) {
        FT_CHECK(kind==FTG_F9C4 && (u8 *)(intptr_t)b==ps1ram+REC+(initial_stage==0xE?3:0xC)); calls++;
    } else {
        FT_CHECK(kind==FTG_ST0E_B9D0 && calls++==2 && b==0);
        if(allocated) {
            expected[CHILD]=1; expected[CHILD+2]=0x16; expected[CHILD+3]=0;
            memset(expected+CHILD+0xC,0,4); expected[CHILD+8]=expected[CHILD+9]=expected[CHILD+0xA]=0;
            half(CHILD+0x38,later_stage==0xE?0x4FE:(u16)-0x100);
            half(CHILD+0x3A,later_stage==0xE?(u16)-0x256:(u16)-0xDC);
            half(CHILD+0x3C,later_stage==0xE?0xB00:0x300);
            word(REC+0x48,PS1_A(ps1ram+CHILD));
        }
    }
    snapshot(); return 0;
}
void functest_st0e_Stg_obj_init_child(void) {
    static const u8 stages[]={0,0xD,0xE,0xF,255};
    unsigned s,l,a,i;
    memcpy(saved,ps1ram,sizeof(saved)); ft_st0e_init_wrap=1; ft_gen_hook=call; ft_hook_func_80031734=allocate;
    for(s=0;s<5;s++) for(l=0;l<5;l++) for(a=0;a<2;a++) {
        memcpy(expected,saved,sizeof(expected));
        for(i=0;i<sizeof(StgRec)+32;i++) { expected[REC-16+i]=(u8)(i*37+s+l); expected[CHILD-16+i]=(u8)(i*29+a+l); }
        expected[REC]=a?255:0;
        initial_stage=stages[s]; later_stage=stages[l]; allocated=a;
        expected[stage_byte()-ps1ram]=initial_stage;
        memcpy(ps1ram,expected,sizeof(expected));
        word(REC+0x18,0x1000); word(REC+0x1C,0); word(REC+0x20,0x1000); word(REC+0x24,0);
        word(REC+0x28,0x1000); word(REC+0x2C,0); word(REC+0x30,0); word(REC+0x34,0); expected[REC]|=6;
        calls=0; st0e__Stg_obj_init_child((StgRec *)(ps1ram+REC)); FT_CHECK(calls==3); snapshot();
    }
    ft_gen_hook=NULL; ft_st0e_init_wrap=0; ft_hook_func_80031734=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
