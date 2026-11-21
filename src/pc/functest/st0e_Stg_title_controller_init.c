/* DATA-OK: synthetic controller records and patterned guards. Asm BAC:
 * zero/nonzero type selects heading; 24 brightness stores; three ordered calls;
 * the final slot/header clears and byte state increment occur after those calls. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0e__Stg_title_controller_init(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static void half(unsigned off,u16 v) { memcpy(expected+off,&v,2); }
static void word(unsigned off,u32 v) { memcpy(expected+off,&v,4); }
static long long call(int kind,long long a,long long b,long long c) {
    static const int kinds[]={FTG_F9C4,FTG_22A8,FTG_ST0E_1090};
    FT_CHECK(calls<3 && kind==kinds[calls<3?calls:0]);
    if(calls==2) FT_CHECK((u32)a==PS1_A(ps1ram+REC) && (u8 *)(intptr_t)b==ps1ram+REC+0x500 && c==0);
    else FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && b==0 && c==0);
    FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0); calls++; return 0;
}
void functest_st0e_Stg_title_controller_init(void) {
    static const u8 kinds[]={0,1,128,255};
    static const u8 ages[]={0,1,254,255};
    u8 saved[sizeof(expected)]; unsigned k,a,i;
    memcpy(saved,ps1ram+REC,sizeof(saved)); ft_st0e_init_wrap=1; ft_gen_hook=call;
    for(k=0;k<4;k++) for(a=0;a<4;a++) {
        u16 flags;
        for(i=0;i<sizeof(expected);i++) expected[i]=(u8)(i*37+k+a);
        expected[0]=(k&1)?255:0;
        expected[3]=kinds[k]; expected[0xD]=ages[a]; memcpy(ps1ram+REC,expected,sizeof(expected));
        expected[0]|=2; half(0x54,0); half(0x56,kinds[k]?0x800:0xC00);
        word(0x158,0x02000200); half(0x58,0); word(0x15C,0x200);
        for(i=0;i<24;i++) half(0x186+i*8,0x4210);
        memcpy(&flags,expected+0x22E,2); half(0x22E,flags|0x8000); calls=0;
        st0e__Stg_title_controller_init((StgRec *)(ps1ram+REC));
        expected[0x10B]=expected[0x117]=0;
        expected[0x143]=expected[0x147]=expected[0x14B]=expected[0x14F]=255;
        expected[0xA]=0; expected[0xD]++;
        FT_CHECK(calls==3); FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL; ft_st0e_init_wrap=0; memcpy(ps1ram+REC,saved,sizeof(saved));
}
